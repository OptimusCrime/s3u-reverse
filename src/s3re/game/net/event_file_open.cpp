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
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
void __fastcall Host_Fstream_Open(Fstream* self, void*, const char* name, std::int32_t mode,
                                  std::int32_t prot);  // msvc6/host_crt_iostream.cpp
void __cdecl Host_MtLock(void* lock);                  // msvc6/host_crt_streambuf.cpp
void __cdecl Host_MtUnlock(void* lock);                // msvc6/host_crt_streambuf.cpp
::s3re::msvc6::old_ios::Istream* __fastcall Host_Istream_Read(::s3re::msvc6::old_ios::Istream* self, void*,
                                                              char* out,
                                                              std::int32_t count);  // msvc6/host_crt_iostream.cpp
std::int32_t __fastcall Host_Istream_Tellg(::s3re::msvc6::old_ios::Istream* self,
                                           void*);  // msvc6/host_crt_iostream.cpp
::s3re::msvc6::old_ios::Istream* __fastcall Host_Istream_SeekgOff(
    ::s3re::msvc6::old_ios::Istream* self, void*, std::int32_t offset,
    std::int32_t direction);  // msvc6/host_crt_iostream.cpp
::s3re::msvc6::old_ios::Istream* __fastcall Host_Istream_SeekgPos(
    ::s3re::msvc6::old_ios::Istream* self, void*, std::int32_t position);  // msvc6/host_crt_iostream.cpp
void __fastcall Host_Fstream_Close(Fstream* self, void*);                  // msvc6/host_crt_iostream.cpp
::s3re::msvc6::old_ios::Ostream* __fastcall Host_Ostream_Write(::s3re::msvc6::old_ios::Ostream* self, void*,
                                                               const char* data,
                                                               std::int32_t count);  // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios
namespace s3re::game {
s3re::game::framework::CFileNotFound* __fastcall Win32_CFileNotFound_Construct(s3re::game::framework::CFileNotFound* self, void*, const char* name,
                                               std::uint32_t mostDerived);  // game/framework/win32_describe.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::CEventFile;
constexpr std::uintptr_t kFstreamOpen = 0x0061d29f;    // fstream::open(name, mode, prot) (MSVCIRT, platform)
constexpr std::uintptr_t kIstreamRead = 0x0061d500;    // istream::read(buffer, n)
constexpr std::uintptr_t kIstreamTellg = 0x0061d496;   // istream::tellg()
constexpr std::uintptr_t kIstreamSeekgDir = 0x0061d42a;  // istream::seekg(offset, dir)
constexpr std::uintptr_t kIstreamSeekg = 0x0061d3c2;   // istream::seekg(pos)
constexpr std::uintptr_t kFstreamClose = 0x0061d2f2;   // fstream::close()
constexpr std::uintptr_t kOstreamWrite = 0x0061d34a;   // ostream::write(buffer, n)
constexpr std::uintptr_t kMtLock = 0x0061d1b5;         // _mtlock (CRT)
constexpr std::uintptr_t kMtUnlock = 0x0061d1c0;       // _mtunlock (CRT)
constexpr std::uintptr_t kConcatString = 0x004077f0;   // string(left + right), __fastcall helper
constexpr std::uintptr_t kCFileNotFoundConstruct = 0x00611db0;  // Win32::CFileNotFound(name, kind)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;        // Win32::ThrowOutOfMemory
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;   // Win32::ThrowAssertmentFailed

constexpr std::uint32_t kReadMode = 0;           // -play
constexpr std::uint32_t kWriteMode = 1;          // -record
constexpr std::uint32_t kOpenRead = 0xa1;        // ios::in | ios::nocreate | ios::binary
constexpr std::uint32_t kOpenWrite = 0x82;       // ios::out | ios::binary
constexpr std::uint32_t kSeekEnd = 2;            // ios::end
constexpr std::uint32_t kHeaderBytes = 8;
constexpr std::uint32_t kFileNotFoundKind = 1;
constexpr std::int32_t kOutOfMemoryLine = 270;
constexpr std::int32_t kWrongModeLine = 289;

using msvc6::old_ios::Fstream;
using msvc6::old_ios::Ios;

bool Failed(CEventFile* file) {
    return file->stream->state != 0;
}

void Open(CEventFile* file, const char* name, std::uint32_t mode) {
    S3RE_CALL(kFstreamOpen, msvc6::old_ios::Host_Fstream_Open)(file->stream.get(), nullptr, name, mode,
                                                               g_filebufOpenprot.get());
}

// 0x49db75..0x49dba2: ios::clear(0), inlined.
void ClearState(CEventFile* file) {
    Ios* const ios = file->stream.get();
    if (ios->lockFlag < 0) {
        S3RE_CALL(kMtLock, msvc6::old_ios::Host_MtLock)(ios->lock);
    }
    ios->state = 0;
    if (ios->lockFlag < 0) {
        S3RE_CALL(kMtUnlock, msvc6::old_ios::Host_MtUnlock)(ios->lock);
    }
}

// 0x49dba2..0x49dc45: open(g_gameFolder + path), the temporary erased and freed.
void OpenInGameFolder(CEventFile* file, const msvc6::String* path) {
    msvc6::String joined;
    msvc6::Join(&joined, &g_gameFolder.get(), path);
    framework::UndoOnUnwind([&] { Open(file, msvc6::detail::CStr(&joined), kOpenRead); },
                            [&] { msvc6::String_Destroy(&joined, nullptr); });
    framework::UndoOnUnwind([&] { msvc6::detail::Erase(&joined, 0, msvc6::detail::Npos()); },
                            [&] { msvc6::String_TidyFree(&joined, nullptr); });
    msvc6::String_Tidy(&joined, nullptr, 1);
}

// 0x49dc56..0x49dca0: throw new Win32::CFileNotFound(path, 1).
[[noreturn]] void ThrowFileNotFound(const msvc6::String* path) {
    void* const thrown = framework::ConstructThrownObject(sizeof(framework::CFileNotFound), [&](void* block) {
        return S3RE_CALL(kCFileNotFoundConstruct, Win32_CFileNotFound_Construct)(
            static_cast<framework::CFileNotFound*>(block), nullptr, msvc6::detail::CStr(path), kFileNotFoundKind);
    });
    framework::ThrowPointer(thrown, throw_info::kCFileNotFoundPointer);
}

// 0x49dca5..0x49dd31: the header, then the rest of the file into a buffer.
void ReadWholeFile(CEventFile* file) {
    Fstream* const stream = file->stream.get();
    msvc6::old_ios::ReadBlock(stream, file->header, kHeaderBytes);
    const std::uint32_t start =
        static_cast<std::uint32_t>(S3RE_CALL(kIstreamTellg, msvc6::old_ios::Host_Istream_Tellg)(stream, nullptr));
    S3RE_CALL(kIstreamSeekgDir, msvc6::old_ios::Host_Istream_SeekgOff)(stream, nullptr, 0, kSeekEnd);
    file->size = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(S3RE_CALL(kIstreamTellg, msvc6::old_ios::Host_Istream_Tellg)(stream, nullptr)) -
        kHeaderBytes);
    S3RE_CALL(kIstreamSeekg, msvc6::old_ios::Host_Istream_SeekgPos)(stream, nullptr, start);
    file->buffer = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(file->size)));
    if (file->buffer == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kFilebufText.c_str(),
                                                             texts::kNetHelpSourceFile.c_str(), kOutOfMemoryLine);
    }
    msvc6::old_ios::ReadBlock(stream, file->buffer, file->size);
    GameDebugLog(texts::kEventFileSizesLog, stream->gcount, file->size);
    S3RE_CALL(kFstreamClose, msvc6::old_ios::Host_Fstream_Close)(stream, nullptr);
    file->position = 0;
}

}  // namespace

// Purpose: Opens the event file of a recorded game: for -play the whole
// file is read into memory (from the game folder if not found as given),
// for -record a new file is started with its header.
std::uint32_t __fastcall CEventFile_Open(s3re::game::net::CEventFile* self, void*, const msvc6::String* path, std::uint32_t mode) {
    CEventFile* const file = self;
    if (mode == kReadMode) {
        Open(file, msvc6::detail::CStr(path), kOpenRead);
        if (Failed(file)) {
            ClearState(file);
            OpenInGameFolder(file, path);
        }
        if (Failed(file)) {
            ThrowFileNotFound(path);
        }
        ReadWholeFile(file);
    } else if (mode == kWriteMode) {
        Open(file, msvc6::detail::CStr(path), kOpenWrite);
        msvc6::old_ios::WriteBlock(file->stream.get(), file->header, kHeaderBytes);
    } else {
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kWrongEventFileMode.c_str(), texts::kNetHelpSourceFile.c_str(), kWrongModeLine);
    }
    file->mode = mode;
    return mode;
}

using EventFileOpenFn = std::uint32_t(__fastcall*)(s3re::game::net::CEventFile* self, void* edx, const msvc6::String* path,
                                                   std::uint32_t mode);
S3RE_HOOK(0x0049db10, CEventFile_Open, decltype(&CEventFile_Open), Original_CEventFile_Open, CEventFile_Open);

}  // namespace s3re::game
