// Dirk\nethelp.cpp (b3-part3): CEventFile::Open, the opening of the event
// file of the game's `-record` / `-play` options (re/commands_lockstep.md;
// the other CEventFile members are in net/net_player_setup.cpp).
//
// CEventFile::Open (0x0049db10): thiscall (const string* path, mode) ret 8.
//   The object is an fstream (MSVCIRT, old iostream) with the istream part
//   at +4, the ostream part at +0x10 and a virtual ios base (its offset in
//   the istream's vbtable, entry 1).
//   Mode 0 (read, -play): fstream::open(path, in | nocreate | binary
//     (0xa1), filebuf::openprot). When that fails (ios state != 0): the
//     state is cleared (ios::clear(0) inlined: under the ios lock when
//     LockFlg < 0), then the game folder is tried: tmp = g_gameFolder +
//     path (0x4077f0), open(tmp) again, tmp erased and freed (the inlined
//     erase(0, npos), _Tidy(true)). EH states: 0 while open runs (~string
//     0x401b60 on tmp), 1 during the erase (_Tidy_free 0x401d20). When it
//     still fails: throw new Win32::CFileNotFound(path, 1) (0x611db0; the
//     block freed if the constructor throws, EH state 2; a failed new
//     throws a null pointer), throw info 0x67b828.
//     Then: read(+0x6c, 8) (the header), pos = tellg(), seekg(0, end),
//     +0x78 = tellg() - 8, seekg(pos), +0x74 = operator new(+0x78) (null:
//     Win32::ThrowOutOfMemory("filebuf", nethelp.cpp, 270)), read(+0x74,
//     +0x78), DebugLog("%u, %u", istream gcount (+0xc), +0x78), close,
//     +0x7c = 0.
//   Mode 1 (write, -record): open(path, out | binary (0x82), openprot),
//     ostream::write(+0x6c, 8) on the ostream part (+0x10).
//   Other modes: Win32::ThrowAssertmentFailed("Falscher EventFileMode",
//     nethelp.cpp, 289) (0x6119b0; returns only from a test stub).
//   Finally +0x68 = mode. EAX: not read by the callers (CNetThread::OnStart
//   0x46a710); ours returns the mode.

#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
void Win32_ThrowOutOfMemory(const char* text, const char* file,
                            std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::CEventFile;

constexpr std::uint32_t kReadMode = 0;           // -play
constexpr std::uint32_t kWriteMode = 1;          // -record
constexpr std::uint32_t kHeaderBytes = 8;
constexpr std::int32_t kOutOfMemoryLine = 270;
constexpr std::int32_t kWrongModeLine = 289;

using framework::GameFile;

// 0x49dba2..0x49dc45: open(g_gameFolder + path), the temporary erased and freed.
void OpenInGameFolder(CEventFile* file, const msvc6::String* path) {
    msvc6::String joined;
    msvc6::Join(&joined, &g_gameFolder.get(), path);
    framework::UndoOnUnwind([&] { file->stream.Open(msvc6::detail::CStr(&joined), GameFile::Mode::kRead, false); },
                            [&] { joined.Destroy(); });
    framework::UndoOnUnwind([&] { msvc6::detail::Erase(&joined, 0, msvc6::detail::Npos()); },
                            [&] { joined.TidyFree(); });
    joined.Tidy(1);
}

// 0x49dc56..0x49dca0: throw new Win32::CFileNotFound(path, 1).
[[noreturn]] void ThrowFileNotFound(const msvc6::String* path) {
    void* const thrown = framework::ConstructThrownObject(sizeof(framework::CFileNotFound), [&](void* block) {
        return ::new (block) framework::CFileNotFound(msvc6::detail::CStr(path));
    });
    framework::ThrowPointer(thrown, throw_info::kCFileNotFoundPointer);
}

// 0x49dca5..0x49dd31: the header, then the rest of the file into a buffer.
void ReadWholeFile(CEventFile* file) {
    GameFile& stream = file->stream;
    stream.Read(file->header, kHeaderBytes);
    file->size = stream.Size() - static_cast<std::int32_t>(kHeaderBytes);
    stream.MoveTo(kHeaderBytes);
    file->buffer = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(file->size)));
    if (file->buffer == nullptr) {
        Win32_ThrowOutOfMemory(texts::kFilebufText.c_str(),
                               texts::kNetHelpSourceFile.c_str(), kOutOfMemoryLine);
    }
    const std::int32_t bytesRead = stream.Read(file->buffer, static_cast<std::uint32_t>(file->size));
    DebugLog(texts::kEventFileSizesLog, bytesRead, file->size);
    stream.Close();
    file->position = 0;
}

}  // namespace

// Purpose: Opens the event file of a recorded game: for -play the whole
// file is read into memory (from the game folder if not found as given),
// for -record a new file is started with its header.
std::uint32_t net::CEventFile::Open(const msvc6::String* path, std::uint32_t mode) {
    CEventFile* const file = this;
    if (mode == kReadMode) {
        if (!file->stream.Open(msvc6::detail::CStr(path), GameFile::Mode::kRead, false)) {
            OpenInGameFolder(file, path);
        }
        if (!file->stream.IsOpen()) {
            ThrowFileNotFound(path);
        }
        ReadWholeFile(file);
    } else if (mode == kWriteMode) {
        file->stream.Open(msvc6::detail::CStr(path), GameFile::Mode::kWrite, false);
        file->stream.Write(file->header, kHeaderBytes);
    } else {
        Win32_ThrowAssertmentFailed(
            texts::kWrongEventFileMode.c_str(), texts::kNetHelpSourceFile.c_str(), kWrongModeLine);
    }
    file->mode = mode;
    return mode;
}

S3RE_METHOD(0x0049db10, net::CEventFile::Open);

}  // namespace s3re::game
