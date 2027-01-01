// The opening of the event file of the game's -record / -play options.

#include "game/framework/win32_errors.h"
#include "game/framework/exceptions.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::CEventFile;

constexpr std::uint32_t kReadMode = 0;   // -play
constexpr std::uint32_t kWriteMode = 1;  // -record
constexpr std::uint32_t kHeaderBytes = 8;
constexpr std::int32_t kOutOfMemoryLine = 270;
constexpr std::int32_t kWrongModeLine = 289;

using framework::GameFile;

// Opens the file in the game's folder.
void OpenInGameFolder(CEventFile* file, const std::string* path) {
    const std::string joined = g_gameFolder.get() + *path;
    file->stream.Open(joined.c_str(), GameFile::Mode::kRead, false);
}

[[noreturn]] void ThrowFileNotFound(const std::string* path) { throw new framework::CFileNotFound(path->c_str()); }

// The header, then the rest of the file into a buffer.
void ReadWholeFile(CEventFile* file) {
    GameFile& stream = file->stream;
    stream.Read(file->header, kHeaderBytes);
    file->size = stream.Size() - static_cast<std::int32_t>(kHeaderBytes);
    stream.MoveTo(kHeaderBytes);
    file->buffer = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(file->size)));
    if (file->buffer == nullptr) {
        Win32_ThrowOutOfMemory(texts::kFilebufText.c_str(), texts::kNetHelpSourceFile.c_str(), kOutOfMemoryLine);
    }
    const std::int32_t bytesRead = stream.Read(file->buffer, static_cast<std::uint32_t>(file->size));
    DebugLog(texts::kEventFileSizesLog, bytesRead, file->size);
    stream.Close();
    file->position = 0;
}

}  // namespace

// Opens the event file of a recorded game: for -play the whole file is read into memory (from the game folder if not
// found as given), for -record a new file is started with its header.
std::uint32_t net::CEventFile::Open(const std::string* path, std::uint32_t mode) {
    CEventFile* const file = this;
    if (mode == kReadMode) {
        if (!file->stream.Open(path->c_str(), GameFile::Mode::kRead, false)) {
            OpenInGameFolder(file, path);
        }
        if (!file->stream.IsOpen()) {
            ThrowFileNotFound(path);
        }
        ReadWholeFile(file);
    } else if (mode == kWriteMode) {
        file->stream.Open(path->c_str(), GameFile::Mode::kWrite, false);
        file->stream.Write(file->header, kHeaderBytes);
    } else {
        Win32_ThrowAssertmentFailed(texts::kWrongEventFileMode.c_str(), texts::kNetHelpSourceFile.c_str(),
                                    kWrongModeLine);
    }
    file->mode = mode;
    return mode;
}

S3RE_METHOD(0x0049db10, net::CEventFile::Open);

}  // namespace s3re::game
