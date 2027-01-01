// The file and file-mapping wrappers the graphics and sound loaders map their data files with (re/win32_framework.md,
// re/graphics_formats.md).

#include "game/framework/win32_mapping.h"
#include "game/framework/win32_throwers.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "system/files.h"
#include "system/program.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <string>
#include <utility>

namespace s3re::game {

namespace {

using framework::CFileMapping;
using framework::CWin32Handle;
using framework::ViewVector;

constexpr std::uint32_t kInvalidSize = 0xffffffff;  // INVALID_FILE_SIZE / INVALID_SET_FILE_POINTER
constexpr std::uint32_t kErrorFileNotFound = 2;
constexpr std::uint32_t kErrorPathNotFound = 3;

// Source lines of the VERIFY checks (Win32\Mapping.cpp).
constexpr std::uint32_t kLineOpen = 46;
constexpr std::uint32_t kLineRead = 60;
constexpr std::uint32_t kLineWrite = 68;
constexpr std::uint32_t kLineSeek = 77;
constexpr std::uint32_t kLineSeekHigh = 79;
constexpr std::uint32_t kLineGetSize = 90;
constexpr std::uint32_t kLineGetSizeHigh = 92;
constexpr std::uint32_t kLineCreateMapping = 135;
constexpr std::uint32_t kLineMapView = 168;

void ThrowWin32Error(const char* expression, std::uint32_t line) {
    std::string message;
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression, texts::kMappingFile, line, error, &message);
}

[[noreturn]] void ThrowFileNotFound(const char* name) { throw new framework::CFileNotFound(name); }

// The checks of Seek and GetSize: without a high dword only -1 fails; with one, VERIFY((r != -1) && (GetLastError() !=
// NO_ERROR)).
void CheckSizeResult(std::uint32_t result, bool withHigh, std::uint32_t line, std::uint32_t highLine) {
    if (!withHigh) {
        if (result == kInvalidSize) {
            ThrowWin32Error(texts::kRetvalValid, line);
        }
        return;
    }
    if (result == kInvalidSize || LastSystemError() == 0) {
        ThrowWin32Error(texts::kRetvalValidHigh, highLine);
    }
}

}  // namespace

void* Win32_CFile_Open(s3re::game::framework::CFile* self, const char* name, std::uint32_t access, std::uint32_t share,
                       void* security, std::uint32_t disposition, std::uint32_t flags, void* templateFile);
std::uint32_t Win32_CFile_Read(s3re::game::framework::CFile* self, void* buffer, std::uint32_t size,
                               std::uint32_t* done, void* overlapped);
std::uint32_t Win32_CFile_Write(s3re::game::framework::CFile* self, const void* buffer, std::uint32_t size,
                                std::uint32_t* done, void* overlapped);
std::uint32_t Win32_CFile_Seek(s3re::game::framework::CFile* self, std::int32_t low, std::int32_t* high,
                               std::uint32_t method);
std::uint32_t Win32_CFile_GetSize(s3re::game::framework::CFile* self, std::uint32_t* high);

S3RE_FUNCTION(0x00619610, Win32_CFile_Open);

// Opens a file (CreateFileA); a missing file or folder throws CFileNotFound, other errors a Win32 error.
void* Win32_CFile_Open(s3re::game::framework::CFile* self, const char* name, std::uint32_t access, std::uint32_t share,
                       void* security, std::uint32_t disposition, std::uint32_t flags, void* templateFile) {
    void* const handle = OpenFileHandle(name, access, share, security, disposition, flags, templateFile);
    if (handle == NoFile()) {
        if (LastSystemError() == kErrorFileNotFound || LastSystemError() == kErrorPathNotFound) {
            ThrowFileNotFound(name);
        }
        ThrowWin32Error(texts::kFileHandleValid, kLineOpen);
    }
    self->handle = handle;  // CWin32Handle::Set(handle, 1) 0x60bf00
    self->owned = 1;
    return handle;
}

S3RE_FUNCTION(0x006198d0, Win32_CFile_Read);

// Reads from the file (ReadFile); a failure throws a Win32 error.
std::uint32_t Win32_CFile_Read(s3re::game::framework::CFile* self, void* buffer, std::uint32_t size,
                               std::uint32_t* done, void* overlapped) {
    const int result = ReadFromFile(self->handle, buffer, size, done, overlapped);
    if (result == 0) {
        ThrowWin32Error(texts::kRetvalNotFalse, kLineRead);
    }
    return static_cast<std::uint32_t>(result);
}

S3RE_FUNCTION(0x00619b10, Win32_CFile_Write);

// Writes to the file (WriteFile); a failure throws a Win32 error.
std::uint32_t Win32_CFile_Write(s3re::game::framework::CFile* self, const void* buffer, std::uint32_t size,
                                std::uint32_t* done, void* overlapped) {
    const int result = WriteToFile(self->handle, buffer, size, done, overlapped);
    if (result == 0) {
        ThrowWin32Error(texts::kRetvalNotFalse, kLineWrite);
    }
    return static_cast<std::uint32_t>(result);
}

S3RE_FUNCTION(0x00619d50, Win32_CFile_Seek);

// Moves the file position (SetFilePointer).
std::uint32_t Win32_CFile_Seek(s3re::game::framework::CFile* self, std::int32_t low, std::int32_t* high,
                               std::uint32_t method) {
    const std::uint32_t result = MoveInFile(self->handle, low, high, method);
    CheckSizeResult(result, high != nullptr, kLineSeek, kLineSeekHigh);
    return result;
}

S3RE_FUNCTION(0x0061a080, Win32_CFile_GetSize);

// The file's size (GetFileSize); the graphics loader records each data file's size with it.
std::uint32_t Win32_CFile_GetSize(s3re::game::framework::CFile* self, std::uint32_t* high) {
    const std::uint32_t result = SizeOfFile(self->handle, high);
    CheckSizeResult(result, high != nullptr, kLineGetSize, kLineGetSizeHigh);
    return result;
}

S3RE_METHOD(0x0061a3a0, framework::CFileMapping::CFileMapping);

// Constructor of a file mapping (no mapping object yet, an empty list of views).
framework::CFileMapping::CFileMapping() : CWin32Handle(nullptr, 0) {}

S3RE_METHOD(0x0061a460, framework::CFileMapping::~CFileMapping);

// Destructor of a file mapping: closes the mapping and its file and frees the view list (the views themselves stay
// mapped).
framework::CFileMapping::~CFileMapping() noexcept(false) { CFileMapping::Close(); }

S3RE_METHOD(0x0061a7a0, framework::CFileMapping::Close);

// Closes a file mapping and deletes the file it maps (when the graphics are released).
std::uint32_t framework::CFileMapping::Close() {
    if (file == nullptr) {
        return 0;
    }
    framework::CWin32Handle::Close();  // the base class's
    file.reset();
    return 0;
}

S3RE_METHOD(0x0061a520, framework::CFileMapping::Create);

// Creates the mapping object of a file (or of the paging file without one); the mapping owns the file from now on.
void* framework::CFileMapping::Create(std::unique_ptr<framework::CFile> mapped, void* security, std::uint32_t protect,
                                      std::uint32_t sizeHigh, std::uint32_t sizeLow, const char* name) {
    CFileMapping* const mapping = this;
    mapping->file = std::move(mapped);
    // The file's handle, or the paging file.
    void* const fileHandle = file != nullptr ? file->handle : NoFile();
    void* const object = MapFileIntoMemory(fileHandle, security, protect, sizeHigh, sizeLow, name);
    if (object == nullptr) {
        ThrowWin32Error(texts::kMappingNotNull, kLineCreateMapping);
    }
    mapping->handle = object;  // CWin32Handle::Set(handle, 1) 0x60bf00
    mapping->owned = 1;
    return object;
}

S3RE_METHOD(0x0061a7d0, framework::CFileMapping::MapView);

// Maps a view of the file into memory and remembers it; the graphics loader draws straight from these views.
std::uint8_t* framework::CFileMapping::MapView(std::uint32_t access, std::uint32_t offsetHigh, std::uint32_t offsetLow,
                                               std::uint32_t size) {
    void* const address = ViewMappedFile(handle, access, offsetHigh, offsetLow, size);
    if (address == nullptr) {
        ThrowWin32Error(texts::kBaseAddressNotNull, kLineMapView);
    }
    auto* const view = static_cast<std::uint8_t*>(address);
    views.Append(view);
    return view;
}

S3RE_METHOD(0x0061aa40, framework::CFileMapping::UnmapView);

// Unmaps a view and forgets it.
std::uint32_t framework::CFileMapping::UnmapView(std::uint8_t* view) {
    CloseFileView(view);
    for (std::uint32_t i = 0; i < views.size(); ++i) {
        if (views[i] == view) {
            views.RemoveAt(i);
            break;
        }
    }
    return views.size();
}

}  // namespace s3re::game
