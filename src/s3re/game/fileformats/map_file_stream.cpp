// The file stream of CMapFile: a CFile whose errors are caught and kept as a code.

#include "game/framework/win32_mapping.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"
#include "system/files.h"

#include "game/tables.h"
#include "registration.h"
#include "game/framework/framework_layout.h"

#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {

using fileformats::CMapFileStream;

namespace fileformats {
namespace {

constexpr std::uint32_t kFileNotFoundError = 2;  // ERROR_FILE_NOT_FOUND

// A call on the file; an error is kept in the stream (and passed on, if the stream was built for that).
template <typename Call>
void KeepError(CMapFileStream* stream, Call call) {
    try {
        call();
    } catch (framework::CHResult* exception) {
        stream->error = exception->GetCode();
        if (stream->rethrow != 0) {
            throw;
        }
        const std::unique_ptr<framework::CHResult> owned(exception);
    }
}

enum class Direction { Read, Write };

std::int32_t Transfer(CMapFileStream* stream, Direction direction, void* buffer, std::uint32_t size) {
    std::uint32_t transferred = 0;
    if (stream->error == 0) {
        KeepError(stream, [&] {
            if (direction == Direction::Read) {
                Win32_CFile_Read(&stream->file, buffer, size, &transferred, nullptr);
            } else {
                Win32_CFile_Write(&stream->file, buffer, size, &transferred, nullptr);
            }
        });
    }
    if (stream->error != 0) {
        return -1;
    }
    return static_cast<std::int32_t>(transferred);
}

}  // namespace
}  // namespace fileformats

using namespace fileformats;

// Sets up the file stream of a map or savegame file object.
fileformats::CMapFileStream::CMapFileStream(std::uint32_t rethrow)
    : rethrow(static_cast<std::uint8_t>(rethrow)), error(0) {}

// Opens a map or savegame file for reading (loading, the map and savegame lists) or writing (saving); a missing file
// becomes error 2. Returns whether it worked; nothing happens while an error is pending.
std::uint32_t fileformats::CMapFileStream::Open(const std::string* path, std::uint32_t mode) {
    if (error == 0) {
        std::uint32_t access = 0;
        std::uint32_t creation = 0;
        std::uint32_t share = 0;
        if ((mode & kOpenRead) != 0) {
            access = kFileReadAccess;
            creation = kFileOpenExisting;
            share = kFileShareRead;
        }
        if ((mode & kOpenWrite) != 0) {
            access |= kFileWriteAccess;
            creation = kFileCreateAlways;
            share = 0;
        }
        const char* name = path->c_str();
        KeepError(this, [&] {
            try {
                Win32_CFile_Open(&file, name, access, share, nullptr, creation, kFileNormal, nullptr);
            } catch (framework::CFileNotFound* exception) {
                error = kFileNotFoundError;
                if (rethrow != 0) {
                    throw;
                }
                const std::unique_ptr<framework::CFileNotFound> owned(exception);
            }
        });
    }
    return error == 0 ? 1 : 0;
}

// Closes the file of a map or savegame and forgets a pending error.
std::uint32_t fileformats::CMapFileStream::Close() {
    if (this->error == 0) {
        KeepError(this, [&] { file.Close(); });
    }
    const std::uint32_t error = this->error;
    this->error = 0;
    return (error & 0xffffff00u) | (error == 0 ? 1 : 0);
}

// Reads bytes of a map or savegame (chunk headers and chunks, the checksum pass); -1 once an error is pending.
std::int32_t fileformats::CMapFileStream::Read(void* buffer, std::uint32_t size) {
    return Transfer(this, Direction::Read, buffer, size);
}

// Writes bytes of a savegame (header and chunks); -1 once an error is pending.
std::int32_t fileformats::CMapFileStream::Write(const void* buffer, std::uint32_t size) {
    return Transfer(this, Direction::Write, const_cast<void*>(buffer), size);
}

// Moves within a map or savegame file (over chunk headers and chunks, back to the start for the checksum).
std::uint32_t fileformats::CMapFileStream::Seek(std::int32_t offset, std::uint32_t origin) {
    std::uint32_t position = 0;
    KeepError(this, [&] { position = Win32_CFile_Seek(&file, offset, nullptr, origin); });
    return position;
}

// The size of a map or savegame file, which bounds the checksum pass.
std::uint32_t fileformats::CMapFileStream::GetSize() {
    std::uint32_t size = 0;
    KeepError(this, [&] { size = Win32_CFile_GetSize(&file, nullptr); });
    if (error != 0) {
        return 0xffffffffu;  // -1: also for an error pending before the call
    }
    return size;
}

S3RE_METHOD(0x004a55e0, fileformats::CMapFileStream::CMapFileStream);
S3RE_METHOD(0x004a5600, fileformats::CMapFileStream::Open);
S3RE_METHOD(0x004a5710, fileformats::CMapFileStream::Close);
S3RE_METHOD(0x004a57b0, fileformats::CMapFileStream::Read);
S3RE_METHOD(0x004a5870, fileformats::CMapFileStream::Write);
S3RE_METHOD(0x004a5930, fileformats::CMapFileStream::Seek);
S3RE_METHOD(0x004a59d0, fileformats::CMapFileStream::GetSize);

}  // namespace s3re::game
