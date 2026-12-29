// CMapFileStream, the file stream of Dirk::CMapFile (CMapFile + 8; layout
// in map_file.h). A Win32::CFile (Win32\Mapping.cpp, called at its S3.EXE
// addresses) whose errors are caught: every member runs the CFile call in
// a try block with `catch (Win32::CHResult* e)` that stores e's code
// (GetCode, the folded getter 0x613900: +0x18) in `error`, then rethrows
// if the constructor's `rethrow` flag is set, else deletes e (vtable slot
// 0 with 1). Every caller in S3.EXE passes 0 for that flag.
//
// CMapFileStream::CMapFileStream (0x004a55e0): (rethrow) ret 4: +0 =
//   rethrow (byte), Win32::CFile::CFile (0x6195c0) at +4, error = 0.
//   EAX = this.
// CMapFileStream::Open (0x004a5600): (const string& path, mode) ret 8: if
//   no error is pending, CFile::Open (0x619610) with the path's text ("" if
//   empty), access GENERIC_READ (mode bit 1) | GENERIC_WRITE (bit 2), share
//   FILE_SHARE_READ for reading only, no security attributes, OPEN_EXISTING
//   (read) or CREATE_ALWAYS (write; the later bit wins), attributes
//   FILE_ATTRIBUTE_NORMAL, no template. A second catch clause, before the
//   CHResult one, takes Win32::CFileNotFound* and sets error 2 (no GetCode).
//   EAX = (error == 0).
// CMapFileStream::Close (0x004a5710): () if no error is pending, the
//   CFile's vtable slot 1 (Close); then error = 0. EAX: the error from
//   before clearing with its low byte replaced by (error == 0) (sete al).
// CMapFileStream::Read (0x004a57b0): (buffer, size) ret 8: if no error is
//   pending, CFile::Read (0x6198d0: ReadFile, bytes read into a local that
//   starts at 0). EAX = -1 if an error is pending afterwards, else the
//   bytes read.
// CMapFileStream::Write (0x004a5870): (buffer, size) ret 8: the same with
//   CFile::Write (0x619b10, WriteFile).
// CMapFileStream::Seek (0x004a5930): (offset, origin) ret 8: CFile::Seek
//   (0x619d50: SetFilePointer without a high dword), also with an error
//   pending. EAX = the new position.
// CMapFileStream::GetSize (0x004a59d0): () CFile::GetSize (0x61a080:
//   GetFileSize without a high dword), also with an error pending. EAX =
//   -1 if an error is pending afterwards, else the size.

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

namespace s3re::game {

// Our replacements called here.
std::uint32_t Win32_CFile_GetSize(s3re::game::framework::CFile* self, std::uint32_t* high);  // framework/win32_mapping.cpp
void* Win32_CFile_Open(s3re::game::framework::CFile* self, const char* name, std::uint32_t access,
                                          std::uint32_t share, void* security, std::uint32_t disposition,
                                          std::uint32_t flags, void* templateFile);  // framework/win32_mapping.cpp
std::uint32_t Win32_CFile_Read(framework::CFile* self, void* buffer, std::uint32_t size,
                               std::uint32_t* transferred, void* overlapped);  // framework/win32_mapping.cpp
std::uint32_t Win32_CFile_Write(framework::CFile* self, const void* buffer, std::uint32_t size,
                                std::uint32_t* transferred, void* overlapped);  // framework/win32_mapping.cpp
std::uint32_t Win32_CFile_Seek(s3re::game::framework::CFile* self, std::int32_t low, std::int32_t* high,
                               std::uint32_t method);  // framework/win32_mapping.cpp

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
        delete exception;
    }
}

enum class Direction { Read, Write };

std::int32_t Transfer(CMapFileStream* stream, Direction direction, void* buffer, std::uint32_t size) {
    std::uint32_t transferred = 0;
    if (stream->error == 0) {
        KeepError(stream, [&] {
            if (direction == Direction::Read) {
                Win32_CFile_Read(stream->file.get(), buffer, size, &transferred, nullptr);
            } else {
                Win32_CFile_Write(stream->file.get(), buffer, size, &transferred, nullptr);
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

// Purpose: sets up the file stream of a map or savegame file object.
CMapFileStream* CMapFileStream_Construct(CMapFileStream* self, std::uint32_t rethrow) {
    self->rethrow = static_cast<std::uint8_t>(rethrow);
    ::new (self->file.get()) framework::CFile();
    self->error = 0;
    return self;
}

// Purpose: opens a map or savegame file for reading (loading, the map and
// savegame lists) or writing (saving); a missing file becomes error 2.
std::uint32_t fileformats::CMapFileStream::Open(const msvc6::String* path,
                                                std::uint32_t mode) {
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
        const char* name = path->ptr != nullptr ? path->ptr : static_cast<const char*>(g_stringNullBuffer);
        KeepError(this, [&] {
            try {
                Win32_CFile_Open(file.get(), name, access, share, nullptr, creation, kFileNormal, nullptr);
            } catch (framework::CFileNotFound* exception) {
                error = kFileNotFoundError;
                if (rethrow != 0) {
                    throw;
                }
                delete exception;
            }
        });
    }
    return error == 0 ? 1 : 0;
}

// Purpose: closes the file of a map or savegame and forgets a pending
// error.
std::uint32_t fileformats::CMapFileStream::Close() {
    if (this->error == 0) {
        KeepError(this, [&] { file->Close(); });
    }
    const std::uint32_t error = this->error;
    this->error = 0;
    return (error & 0xffffff00u) | (error == 0 ? 1 : 0);  // sete al over the error in EAX
}

// Purpose: reads bytes of a map or savegame (chunk headers and chunks,
// the checksum pass); -1 once an error is pending.
std::int32_t fileformats::CMapFileStream::Read(void* buffer, std::uint32_t size) {
    return Transfer(this, Direction::Read, buffer, size);
}

// Purpose: writes bytes of a savegame (header and chunks); -1 once an
// error is pending.
std::int32_t fileformats::CMapFileStream::Write(const void* buffer,
                                                std::uint32_t size) {
    return Transfer(this, Direction::Write, const_cast<void*>(buffer), size);
}

// Purpose: moves within a map or savegame file (over chunk headers and
// chunks, back to the start for the checksum).
std::uint32_t fileformats::CMapFileStream::Seek(std::int32_t offset,
                                                std::uint32_t origin) {
    std::uint32_t position = 0;
    KeepError(this, [&] { position = Win32_CFile_Seek(file.get(), offset, nullptr, origin); });
    return position;
}

// Purpose: the size of a map or savegame file, which bounds the checksum
// pass.
std::uint32_t fileformats::CMapFileStream::GetSize() {
    std::uint32_t size = 0;
    KeepError(this, [&] { size = Win32_CFile_GetSize(file.get(), nullptr); });
    if (error != 0) {
        return 0xffffffffu;  // -1: also for an error pending before the call
    }
    return size;
}

S3RE_FUNCTION(0x004a55e0, CMapFileStream_Construct);
S3RE_METHOD(0x004a5600, fileformats::CMapFileStream::Open);
S3RE_METHOD(0x004a5710, fileformats::CMapFileStream::Close);
S3RE_METHOD(0x004a57b0, fileformats::CMapFileStream::Read);
S3RE_METHOD(0x004a5870, fileformats::CMapFileStream::Write);
S3RE_METHOD(0x004a5930, fileformats::CMapFileStream::Seek);
S3RE_METHOD(0x004a59d0, fileformats::CMapFileStream::GetSize);

}  // namespace s3re::game
