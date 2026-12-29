// More of PaintLib (paintlib.cpp has the bitmap classes and CDataSource):
// the PNG decoder's own class, the exception's constructor and the file
// source (libs-r7). Member functions are __thiscall (written as __fastcall
// with the dummy EDX).
//
// CTextException::CTextException (0x005a4230): (code, text) ret 8: vtable,
//   SetErrorMode(0) (sic: PaintLib's), +8 = a heap copy of the text
//   (strlen + 1 bytes, no null check), +4 = code. EAX = this.
// CTextException::CTextException(const CTextException&) (0x005a42c0; b2-part2,
//   a start Ghidra missed, used by the throw info's catchable type and the
//   catch by value in the lobby's banner): ret 4: vtable, +4 = the other's
//   GetCode (slot 1), the text block sized from its GetText (slot 2) and
//   filled from a second GetText call (strlen + 1 bytes each time). EAX =
//   this.
// The PNG read callback (0x005a4610; b2-part2, a start Ghidra missed; cdecl
//   (png_ptr, data, length), set by CPNGDecoder::DoDecode with
//   png_set_read_fn): the CDataSource from png_get_io_ptr; its +4 advances
//   by length; when (+4 - +8) is then above the size (signed): throws
//   CTextException(11, "End of file reached while decoding.\n") by value
//   (throw info 0x680e88); else copies length bytes from the old +4 to data.
//   EAX: the data source (no caller reads it).
// CPNGDecoder (vtable 0x65c0fc), derived from CPicDecoder:
//   CPNGDecoder (0x005a45c0): CPicDecoder's constructor, then the vtable.
//   ~CPNGDecoder (0x005a4600): the vtable, then ~CPicDecoder (a tail jump;
//     EAX is ~CPicDecoder's).
//   scalar_deleting_destructor (0x005a45e0): ~CPNGDecoder, then operator
//     delete if bit 0 of the flags is set. EAX = this.
// CFileSource (vtable 0x65c1a4), derived from CDataSource: +0x18 the file
//   handle, +0x1c the file mapping. A real C++ virtual class
//   (paintlib_layout.h); the hooked functions below call its members.
//   CFileSource (0x005a9b90): CDataSource's constructor, the vtable, both
//     handles 0.
//   ~CFileSource (0x005a9bd0): the vtable; with a file open, Close inlined;
//     then ~CDataSource.
//   scalar_deleting_destructor (0x005a9bb0): as CPNGDecoder's.
//   Close (0x005a9de0, vtable slot 2): UnmapViewOfFile(+8, the read
//     cursor, not +4: after reading, the view is not unmapped; kept),
//     CDataSource::Close, CloseHandle(mapping), CloseHandle(file), both
//     handles 0. EAX = 0.
//   Open (0x005a9c60, slot 3): (path) ret 4: CreateFileA(path, GENERIC_READ,
//     FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL |
//     FILE_FLAG_SEQUENTIAL_SCAN, 0) into +0x18; failing: 3 for
//     ERROR_PATH_NOT_FOUND, 5 for ERROR_ACCESS_DENIED / SHARING_VIOLATION,
//     else 4. Then GetFileSize, CreateFileMappingA(PAGE_READONLY) into +0x1c
//     and MapViewOfFile(FILE_MAP_READ): either failing returns 5 (the
//     handles stay open; kept). Else CDataSource::Attach(path, view, size),
//     0. If Attach throws, the view and handles are released and the
//     exception passed on.

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/exception_data.h"
#include "msvc6/game_heap.h"
#include "system/program.h"
#include "system/threads.h"
#include "system/files.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/paintlib_layout.h"
#include "msvc6/throw.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <typeinfo>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint8_t* __fastcall CDataSource_Attach(s3re::thirdparty::CDataSource* self, void*, const char* name, std::uint8_t* data,
                                            std::uint32_t size);  // paintlib.cpp
std::uint32_t __fastcall CDataSource_Close(s3re::thirdparty::CDataSource* self, void*);    // paintlib.cpp

namespace {

}  // namespace

using ThisFn = void*(__fastcall*)(void* self, void* edx);
using DeletingFn = void*(__fastcall*)(s3re::thirdparty::CPicDecoder* self, void* edx, std::uint32_t flags);
using ResultFn = std::uint32_t(__fastcall*)(s3re::thirdparty::CPicDecoder* self, void* edx);
using ExceptionConstructFn = void*(__fastcall*)(s3re::thirdparty::CTextException* self, void* edx, std::int32_t code, const char* text);
using OpenFn = std::uint32_t(__fastcall*)(s3re::thirdparty::CFileSource* self, void* edx, const char* path);

CTextException* __fastcall CTextException_Construct(s3re::thirdparty::CTextException* self, void* edx, std::int32_t code, const char* text);
CPNGDecoder* __fastcall CPNGDecoder_Construct(s3re::thirdparty::CPNGDecoder* self, void* edx);
void __fastcall CPNGDecoder_Destroy(s3re::thirdparty::CPNGDecoder* self, void* edx);
CPNGDecoder* __fastcall CPNGDecoder_DeletingDestructor(s3re::thirdparty::CPNGDecoder* self, void* edx, std::uint32_t flags);
s3re::thirdparty::CFileSource* __fastcall CFileSource_Construct(s3re::thirdparty::CFileSource* self, void* edx);
void __fastcall CFileSource_Destroy(s3re::thirdparty::CFileSource* self, void* edx);
CFileSource* __fastcall CFileSource_DeletingDestructor(s3re::thirdparty::CFileSource* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall CFileSource_Close(s3re::thirdparty::CFileSource* self, void* edx);
std::uint32_t __fastcall CFileSource_Open(s3re::thirdparty::CFileSource* self, void* edx, const char* path);
CTextException* __fastcall CTextException_CopyConstruct(s3re::thirdparty::CTextException* self, void* edx,
                                                        const s3re::thirdparty::CTextException* other);
void* __cdecl CPNGDecoder_ReadData(PngStruct* png, std::uint8_t* data, std::uint32_t length);

S3RE_HOOK(0x005a4230, CTextException_Construct, decltype(&CTextException_Construct), Original_CTextException_Construct,
          CTextException_Construct);
S3RE_HOOK(0x005a45c0, CPNGDecoder_Construct, decltype(&CPNGDecoder_Construct), Original_CPNGDecoder_Construct, CPNGDecoder_Construct);
S3RE_HOOK(0x005a4600, CPNGDecoder_Destroy,decltype(&CPNGDecoder_Destroy), Original_CPNGDecoder_Destroy, CPNGDecoder_Destroy);
S3RE_HOOK(0x005a45e0, CPNGDecoder_DeletingDestructor, decltype(&CPNGDecoder_DeletingDestructor), Original_CPNGDecoder_DeletingDestructor,
          CPNGDecoder_DeletingDestructor);
S3RE_HOOK(0x005a9b90, CFileSource_Construct, decltype(&CFileSource_Construct), Original_CFileSource_Construct, CFileSource_Construct);
S3RE_HOOK(0x005a9bd0, CFileSource_Destroy, decltype(&CFileSource_Destroy), Original_CFileSource_Destroy, CFileSource_Destroy);
S3RE_HOOK(0x005a9bb0, CFileSource_DeletingDestructor, decltype(&CFileSource_DeletingDestructor), Original_CFileSource_DeletingDestructor,
          CFileSource_DeletingDestructor);
S3RE_HOOK(0x005a9de0, CFileSource_Close, decltype(&CFileSource_Close), Original_CFileSource_Close, CFileSource_Close);
S3RE_HOOK(0x005a9c60, CFileSource_Open, decltype(&CFileSource_Open), Original_CFileSource_Open, CFileSource_Open);

using CopyConstructFn = decltype(&CTextException_CopyConstruct);

S3RE_HOOK(0x005a42c0, CTextException_CopyConstruct, decltype(&CTextException_CopyConstruct), Original_CTextException_CopyConstruct,
          CTextException_CopyConstruct);
using ReadDataFn = decltype(&CPNGDecoder_ReadData);
S3RE_HOOK(0x005a4610, CPNGDecoder_ReadData, ReadDataFn, Original_CPNGDecoder_ReadData, CPNGDecoder_ReadData);

namespace {

constexpr std::uint32_t kDeleteSelf = 1;
constexpr std::uintptr_t kDataSourceAttach = 0x005b04a0;     // CDataSource::Attach (ours)
constexpr std::uintptr_t kDataSourceClose = 0x005b0500;      // CDataSource::Close (ours)

constexpr std::uint32_t kGenericRead = 0x80000000;
constexpr std::uint32_t kFileShareRead = 1;
constexpr std::uint32_t kOpenExisting = 3;
constexpr std::uint32_t kNormalSequential = 0x08000080;  // FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL
constexpr std::uint32_t kPageReadonly = 2;
constexpr std::uint32_t kFileMapRead = 4;
constexpr std::uint32_t kErrorPathNotFound = 3;
constexpr std::uint32_t kErrorAccessDenied = 5;
constexpr std::uint32_t kErrorSharingViolation = 32;

// CFileSource::Open's results.
constexpr std::uint32_t kOpenOk = 0;
constexpr std::uint32_t kOpenPathNotFound = 3;
constexpr std::uint32_t kOpenFailed = 4;
constexpr std::uint32_t kOpenNoAccess = 5;  // also a mapping failure

// The handles and the view released (Close's body, inlined in the
// destructor).
void ReleaseFile(CFileSource* source) {
    CloseFileView(source->cursor);
    S3RE_CALL(kDataSourceClose, CDataSource_Close)(source, nullptr);
    CloseObject(source->mapping);
    CloseObject(source->file);
    source->mapping = nullptr;
    source->file = nullptr;
}

}  // namespace

// Purpose: Constructs PaintLib's exception (an error code and a copy of the
// message).
CTextException::CTextException(std::int32_t code, const char* text) {
    S3RE_ORIGINAL_VTABLE(this, kCTextException);
    SetErrorWindows(0);
    const auto size = static_cast<std::uint32_t>(std::strlen(text) + 1);
    this->text = static_cast<char*>(msvc6::GameOperatorNew(size));
    std::memcpy(this->text, text, size);
    this->code = code;
}

// The hooked constructor (PaintLib's throws).
CTextException* __fastcall CTextException_Construct(s3re::thirdparty::CTextException* self, void*, std::int32_t code, const char* text) {
    return ::new (self) CTextException(code, text);
}

namespace {

constexpr std::int32_t kEndOfFileCode = 11;
constexpr std::uintptr_t kPngGetIoPtr = 0x005a5020;          // png_get_io_ptr (ours)
constexpr std::uintptr_t kTextExceptionConstruct = 0x005a4230;  // CTextException(code, text) (ours)

}  // namespace

// Purpose: Copies PaintLib's exception (the runtime copies a thrown
// CTextException into a catch by value, e.g. the lobby's banner). The other's
// code and text through its virtual functions, the text read twice.
CTextException::CTextException(const CTextException& other) {
    S3RE_ORIGINAL_VTABLE(this, kCTextException);
    code = other.GetCode();
    text = static_cast<char*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(std::strlen(other.GetText()) + 1)));
    const char* const from = other.GetText();
    std::memcpy(text, from, std::strlen(from) + 1);
}

// The hooked copy constructor (the throw info's catchable type, the
// lobby's banner).
CTextException* __fastcall CTextException_CopyConstruct(s3re::thirdparty::CTextException* self, void*,
                                                        const s3re::thirdparty::CTextException* other) {
    return ::new (self) CTextException(*other);
}

// Slots 1 and 2 (in the original, functions shared with other classes).
std::int32_t CTextException::GetCode() const {
    return code;
}

const char* CTextException::GetText() const {
    return text;
}

// Purpose: libpng's read function for the PNG decoder: hands libpng the
// next bytes of the file in memory, and throws when the file ends early.
void* __cdecl CPNGDecoder_ReadData(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    auto* const source =
        static_cast<CFileSource*>(S3RE_CALL(kPngGetIoPtr, png_get_io_ptr)(png));
    const std::uint8_t* const from = source->data;
    source->data += length;
    if (static_cast<std::int32_t>(source->data - source->cursor) > static_cast<std::int32_t>(source->size)) {
        msvc6::ObjectBytes<CTextException> exception;  // destroyed through the throw info
        S3RE_CALL(kTextExceptionConstruct, CTextException_Construct)(exception.get(), nullptr, kEndOfFileCode,
                                                                     game::texts::kPaintlibEndOfFile.c_str());
        msvc6::ThrowObject(exception.get(), game::throw_info::kCTextException);
    }
    std::memcpy(data, from, length);
    return source;
}

// Purpose: Constructs the PNG decoder object (the lobby's banner).
CPNGDecoder::CPNGDecoder() {
    S3RE_ORIGINAL_VTABLE(this, kCPNGDecoder);
}

// The hooked constructor (the lobby's banner calls it).
CPNGDecoder* __fastcall CPNGDecoder_Construct(s3re::thirdparty::CPNGDecoder* self, void*) {
    return ::new (self) CPNGDecoder();
}

// Purpose: The PNG decoder's destructor.
CPNGDecoder::~CPNGDecoder() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCPNGDecoder);
}

// The hooked destructor.
void __fastcall CPNGDecoder_Destroy(s3re::thirdparty::CPNGDecoder* self, void*) {
    self->CPNGDecoder::~CPNGDecoder();
}

// Purpose: Destroys the PNG decoder and frees it if asked to.
CPNGDecoder* __fastcall CPNGDecoder_DeletingDestructor(s3re::thirdparty::CPNGDecoder* self, void*, std::uint32_t flags) {
    self->CPNGDecoder::~CPNGDecoder();
    if ((flags & kDeleteSelf) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Constructs the decoder's file source (no file open yet).
CFileSource::CFileSource() {
    S3RE_ORIGINAL_VTABLE(this, kCFileSource);
    file = nullptr;
    mapping = nullptr;
}

// The hooked constructor (PaintLib's MakeBmpFromFile calls it).
s3re::thirdparty::CFileSource* __fastcall CFileSource_Construct(s3re::thirdparty::CFileSource* self, void*) {
    return ::new (self) CFileSource();
}

// Purpose: The file source's destructor: closes an open file.
CFileSource::~CFileSource() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCFileSource);
    if (file != nullptr) {
        ReleaseFile(this);
    }
}

// The hooked destructor.
void __fastcall CFileSource_Destroy(s3re::thirdparty::CFileSource* self, void*) {
    self->CFileSource::~CFileSource();
}

// Purpose: Destroys the file source and frees it if asked to (vtable slot
// 0; the compiler's own deleting destructor does the same).
CFileSource* __fastcall CFileSource_DeletingDestructor(s3re::thirdparty::CFileSource* self, void*, std::uint32_t flags) {
    self->CFileSource::~CFileSource();
    if ((flags & kDeleteSelf) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Closes the mapped file (unmaps it, detaches the data, closes
// the handles).
std::uint32_t CFileSource::Close() {
    ReleaseFile(this);
    return 0;
}

std::uint32_t __fastcall CFileSource_Close(s3re::thirdparty::CFileSource* self, void*) {
    return self->CFileSource::Close();
}

// Purpose: Opens a file for the decoder by mapping all of it into memory.
std::uint32_t CFileSource::Open(const char* path) {
    CFileSource* const source = this;
    source->file = OpenFileHandle(path, kGenericRead, kFileShareRead, nullptr, kOpenExisting,
                                                   kNormalSequential, nullptr);
    if (source->file == NoFile()) {
        switch (LastSystemError()) {
            case kErrorPathNotFound: return kOpenPathNotFound;
            case kErrorAccessDenied:
            case kErrorSharingViolation: return kOpenNoAccess;
            default: return kOpenFailed;
        }
    }
    const std::uint32_t size = SizeOfFile(source->file, nullptr);
    source->mapping = MapFileIntoMemory(source->file, nullptr, kPageReadonly, 0, 0, nullptr);
    if (source->mapping == nullptr) {
        return kOpenNoAccess;
    }
    void* const view = ViewMappedFile(source->mapping, kFileMapRead, 0, 0, 0);
    if (view == nullptr) {
        return kOpenNoAccess;
    }
    try {
        S3RE_CALL(kDataSourceAttach, CDataSource_Attach)(source, nullptr, path, static_cast<std::uint8_t*>(view), size);
    } catch (...) {
        CloseFileView(view);
        if (source->mapping != nullptr) {
            CloseObject(source->mapping);
        }
        if (source->file != nullptr) {
            CloseObject(source->file);
        }
        throw;
    }
    return kOpenOk;
}

std::uint32_t __fastcall CFileSource_Open(s3re::thirdparty::CFileSource* self, void*, const char* path) {
    return self->CFileSource::Open(path);
}

}  // namespace s3re::thirdparty
