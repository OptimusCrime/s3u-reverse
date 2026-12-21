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
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/paintlib_layout.h"
#include "msvc6/throw.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint8_t* __fastcall CDataSource_Attach(s3re::thirdparty::CDataSource* self, void*, const char* name, std::uint8_t* data,
                                            std::uint32_t size);  // paintlib.cpp
void __fastcall CPicDecoder_Destroy(s3re::thirdparty::CPicDecoder* self, void*);           // paintlib.cpp
std::uint32_t __fastcall CDataSource_Close(s3re::thirdparty::CDataSource* self, void*);    // paintlib.cpp
CPicDecoder* __fastcall CPicDecoder_Construct(CPicDecoder* self, void*);        // paintlib.cpp

namespace {


}  // namespace

using ThisFn = void*(__fastcall*)(void* self, void* edx);
using DeletingFn = void*(__fastcall*)(s3re::thirdparty::CPicDecoder* self, void* edx, std::uint32_t flags);
using ResultFn = std::uint32_t(__fastcall*)(s3re::thirdparty::CPicDecoder* self, void* edx);
using ExceptionConstructFn = void*(__fastcall*)(s3re::thirdparty::CTextException* self, void* edx, std::int32_t code, const char* text);
using OpenFn = std::uint32_t(__fastcall*)(s3re::thirdparty::CFileSource* self, void* edx, const char* path);

CTextException* __fastcall CTextException_Construct(s3re::thirdparty::CTextException* self, void* edx, std::int32_t code, const char* text);
CPicDecoder* __fastcall CPNGDecoder_Construct(s3re::thirdparty::CPicDecoder* self, void* edx);
void __fastcall CPNGDecoder_Destroy(s3re::thirdparty::CPicDecoder* self, void* edx);
CPicDecoder* __fastcall CPNGDecoder_DeletingDestructor(s3re::thirdparty::CPicDecoder* self, void* edx, std::uint32_t flags);
s3re::thirdparty::CFileSource* __fastcall CFileSource_Construct(s3re::thirdparty::CFileSource* self, void* edx);
void __fastcall CFileSource_Destroy(s3re::thirdparty::CFileSource* self, void* edx);
CFileSource* __fastcall CFileSource_DeletingDestructor(s3re::thirdparty::CFileSource* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall CFileSource_Close(s3re::thirdparty::CFileSource* self, void* edx);
std::uint32_t __fastcall CFileSource_Open(s3re::thirdparty::CFileSource* self, void* edx, const char* path);
void* __fastcall CTextException_CopyConstruct(s3re::thirdparty::CTextException* self, void* edx, const void* other);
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

using CopyConstructFn = void*(__fastcall*)(s3re::thirdparty::CTextException* self, void* edx, const void* other);

S3RE_HOOK(0x005a42c0, CTextException_CopyConstruct, decltype(&CTextException_CopyConstruct), Original_CTextException_CopyConstruct,
          CTextException_CopyConstruct);
using ReadDataFn = decltype(&CPNGDecoder_ReadData);
S3RE_HOOK(0x005a4610, CPNGDecoder_ReadData, ReadDataFn, Original_CPNGDecoder_ReadData, CPNGDecoder_ReadData);

namespace {

constexpr std::uint32_t kDeleteSelf = 1;
constexpr std::uintptr_t kPicDecoderConstruct = 0x005a4980;  // CPicDecoder::CPicDecoder (ours)
constexpr std::uintptr_t kPicDecoderDestroy = 0x005a49d0;    // CPicDecoder::~CPicDecoder (ours)
constexpr std::uintptr_t kDataSourceAttach = 0x005b04a0;     // CDataSource::Attach (ours)
constexpr std::uintptr_t kDataSourceClose = 0x005b0500;      // CDataSource::Close (ours)
constexpr std::uintptr_t kPngDecoderDestroy = 0x005a4600;

constexpr std::uint32_t kGenericRead = 0x80000000;
constexpr std::uint32_t kFileShareRead = 1;
constexpr std::uint32_t kOpenExisting = 3;
constexpr std::uint32_t kNormalSequential = 0x08000080;  // FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL
constexpr std::uint32_t kPageReadonly = 2;
constexpr std::uint32_t kFileMapRead = 4;
const auto kInvalidHandle = reinterpret_cast<void*>(~std::uintptr_t{0});  // INVALID_HANDLE_VALUE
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
    game::g_importUnmapViewOfFile.get()(source->cursor);
    S3RE_CALL(kDataSourceClose, CDataSource_Close)(source, nullptr);
    game::g_importCloseHandle.get()(source->mapping);
    game::g_importCloseHandle.get()(source->file);
    source->mapping = nullptr;
    source->file = nullptr;
}

}  // namespace

// Purpose: Constructs PaintLib's exception (an error code and a copy of the
// message).
CTextException* __fastcall CTextException_Construct(s3re::thirdparty::CTextException* self, void*, std::int32_t code, const char* text) {
    auto* exception = self;
    exception->vtable = game::vtables::kCTextException;
    game::g_importSetErrorMode.get()(0);
    const std::size_t size = std::strlen(text) + 1;
    exception->text = static_cast<char*>(msvc6::GameOperatorNew(size));
    std::memcpy(exception->text, text, size);
    exception->code = code;
    return self;
}

namespace {

constexpr std::int32_t kEndOfFileCode = 11;
constexpr std::uintptr_t kPngGetIoPtr = 0x005a5020;          // png_get_io_ptr (ours)
constexpr std::uintptr_t kTextExceptionConstruct = 0x005a4230;  // CTextException(code, text) (ours)

const char* TextOf(const void* exception) {
    return static_cast<const TextExceptionVirtuals*>(exception)->GetText();
}

}  // namespace

// Purpose: Copies PaintLib's exception (the runtime copies a thrown
// CTextException into a catch by value, e.g. the lobby's banner).
void* __fastcall CTextException_CopyConstruct(s3re::thirdparty::CTextException* self, void*, const void* other) {
    auto* exception = self;
    exception->vtable = game::vtables::kCTextException;
    exception->code = static_cast<const TextExceptionVirtuals*>(other)->GetCode();
    exception->text = static_cast<char*>(msvc6::GameOperatorNew(std::strlen(TextOf(other)) + 1));
    const char* const text = TextOf(other);
    std::memcpy(exception->text, text, std::strlen(text) + 1);
    return self;
}

// Purpose: libpng's read function for the PNG decoder: hands libpng the
// next bytes of the file in memory, and throws when the file ends early.
void* __cdecl CPNGDecoder_ReadData(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    auto* const source =
        static_cast<CFileSource*>(S3RE_CALL(kPngGetIoPtr, png_get_io_ptr)(png));
    const std::uint8_t* const from = source->data;
    source->data += length;
    if (static_cast<std::int32_t>(source->data - source->cursor) > static_cast<std::int32_t>(source->size)) {
        CTextException exception;
        S3RE_CALL(kTextExceptionConstruct, CTextException_Construct)(&exception, nullptr, kEndOfFileCode,
                                                                     game::texts::kPaintlibEndOfFile.c_str());
        msvc6::ThrowObject(&exception, game::throw_info::kCTextException);
    }
    std::memcpy(data, from, length);
    return source;
}

// Purpose: Constructs the PNG decoder object (the lobby's banner).
CPicDecoder* __fastcall CPNGDecoder_Construct(s3re::thirdparty::CPicDecoder* self, void*) {
    S3RE_CALL(kPicDecoderConstruct, CPicDecoder_Construct)(self, nullptr);
    self->vtable = game::vtables::kCPNGDecoder;
    return self;
}

// Purpose: The PNG decoder's destructor.
void __fastcall CPNGDecoder_Destroy(s3re::thirdparty::CPicDecoder* self, void*) {
    self->vtable = game::vtables::kCPNGDecoder;
    S3RE_CALL(kPicDecoderDestroy, CPicDecoder_Destroy)(self, nullptr);
}

// Purpose: Destroys the PNG decoder and frees it if asked to.
CPicDecoder* __fastcall CPNGDecoder_DeletingDestructor(s3re::thirdparty::CPicDecoder* self, void*, std::uint32_t flags) {
    S3RE_CALL(kPngDecoderDestroy, CPNGDecoder_Destroy)(self, nullptr);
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
    source->file = game::g_importCreateFileA.get()(path, kGenericRead, kFileShareRead, nullptr, kOpenExisting,
                                                   kNormalSequential, nullptr);
    if (source->file == kInvalidHandle) {
        switch (game::g_importGetLastError.get()()) {
            case kErrorPathNotFound: return kOpenPathNotFound;
            case kErrorAccessDenied:
            case kErrorSharingViolation: return kOpenNoAccess;
            default: return kOpenFailed;
        }
    }
    const std::uint32_t size = game::g_importGetFileSize.get()(source->file, nullptr);
    source->mapping = game::g_importCreateFileMappingA.get()(source->file, nullptr, kPageReadonly, 0, 0, nullptr);
    if (source->mapping == nullptr) {
        return kOpenNoAccess;
    }
    void* const view = game::g_importMapViewOfFile.get()(source->mapping, kFileMapRead, 0, 0, 0);
    if (view == nullptr) {
        return kOpenNoAccess;
    }
    try {
        S3RE_CALL(kDataSourceAttach, CDataSource_Attach)(source, nullptr, path, static_cast<std::uint8_t*>(view), size);
    } catch (...) {
        game::g_importUnmapViewOfFile.get()(view);
        if (source->mapping != nullptr) {
            game::g_importCloseHandle.get()(source->mapping);
        }
        if (source->file != nullptr) {
            game::g_importCloseHandle.get()(source->file);
        }
        throw;
    }
    return kOpenOk;
}

std::uint32_t __fastcall CFileSource_Open(s3re::thirdparty::CFileSource* self, void*, const char* path) {
    return self->CFileSource::Open(path);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Objects are random 0x40-byte buffers. The callees (CPicDecoder's and
// CDataSource's members) are recording stubs, except CDataSource's
// constructor and destructor: CFileSource is a real C++ class
// (msvc6/virtual_class.h), whose constructor and destructor run its base's
// directly (the original's run calls them through their hooks); the file functions' imports
// are test::FakeWin32 (the same scripted results for both runs), and
// SetErrorMode's import slot points at a logger. Heap blocks (the
// exception's text) are compared by contents and freed. Compared: the
// buffers, EAX, the stub calls and the import logs.

namespace {

std::vector<std::uint32_t>* g_errorModeLog = nullptr;

std::uint32_t __stdcall FakeSetErrorMode(std::uint32_t mode) {
    g_errorModeLog->push_back(mode);
    return 0x8001;
}

constexpr std::uint32_t kAllFileImports = test::kFakeCreateFile | test::kFakeGetLastError | test::kFakeGetFileSize |
                                          test::kFakeCreateFileMapping | test::kFakeMapView | test::kFakeUnmapView |
                                          test::kFakeCloseHandle;

struct Functions {
    ExceptionConstructFn exceptionConstruct;
    ThisFn decoderConstruct;
    ResultFn decoderDestroy;
    DeletingFn decoderDeleting;
    ThisFn sourceConstruct;
    ResultFn sourceDestroy;
    DeletingFn sourceDeleting;
    ResultFn sourceClose;
    OpenFn sourceOpen;
};

// Read when the test runs: at namespace scope this would copy the Original_
// pointers at DLL start-up, before the hooks are installed (the hooked
// addresses, i.e. ours).
Functions Originals() {
    return Functions{test::AnyFunction(Original_CTextException_Construct), test::AnyFunction(Original_CPNGDecoder_Construct),
                     test::AnyFunction(Original_CPNGDecoder_Destroy),      test::AnyFunction(Original_CPNGDecoder_DeletingDestructor),
                     test::AnyFunction(Original_CFileSource_Construct),    test::AnyFunction(Original_CFileSource_Destroy),
                     test::AnyFunction(Original_CFileSource_DeletingDestructor), test::AnyFunction(Original_CFileSource_Close),
                     test::AnyFunction(Original_CFileSource_Open)};
}
const Functions kOurs{test::AnyFunction(&CTextException_Construct), test::AnyFunction(&CPNGDecoder_Construct), test::AnyFunction(&CPNGDecoder_Destroy),
                      test::AnyFunction(&CPNGDecoder_DeletingDestructor), test::AnyFunction(&CFileSource_Construct), test::AnyFunction(&CFileSource_Destroy),
                      test::AnyFunction(&CFileSource_DeletingDestructor), test::AnyFunction(&CFileSource_Close), test::AnyFunction(&CFileSource_Open)};

struct Run {
    std::uint32_t eax = 0;
    std::uint8_t object[0x40] = {};
    std::string text;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> imports;
    std::vector<std::uint32_t> errorModes;
};

Run RunOne(const Functions& f, int op, const std::uint8_t* initial, std::int32_t code, const char* text,
           std::uint32_t flags, std::uint64_t seed) {
    Run run;
    std::memcpy(run.object, initial, sizeof(run.object));
    // CFileSource's destructor runs ~CDataSource for real (a C++ base
    // destructor, not a stubbed call), which frees the name when data is
    // set: then the name is a block of this run's own.
    auto* const fileSource = reinterpret_cast<CFileSource*>(run.object);
    if ((op == 5 || op == 6) && fileSource->data != nullptr) {
        fileSource->name = static_cast<char*>(msvc6::GameOperatorNew(8));
    }
    test::FakeWin32Config config;
    test::FakeWin32 fake(seed, kAllFileImports, config);
    g_errorModeLog = &run.errorModes;
    game::SetErrorModeImport fakeMode = &FakeSetErrorMode;
    test::PatchBytes(game::g_importSetErrorMode.address(), &fakeMode, sizeof(fakeMode));
    fake.Install();
    {
        test::CalleeStubs stubs;
        const auto self = [](game::CGameData*, std::uint32_t self, const std::uint32_t*) { return self; };
        stubs.Install<0, kPicDecoderConstruct>(self);
        stubs.Install<0, kPicDecoderDestroy>(self);
        stubs.Install<0, kDataSourceClose>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return 0u; });
        stubs.Install<3, kDataSourceAttach>(
            [](game::CGameData*, std::uint32_t, const std::uint32_t* args) { return args[1]; });
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(run.object));
        void* const object = run.object;
        const auto rel = [&](std::uint32_t eax) { return eax - reinterpret_cast<std::uint32_t>(object); };
        switch (op) {
            case 0: run.eax = rel(reinterpret_cast<std::uint32_t>(f.exceptionConstruct(static_cast<s3re::thirdparty::CTextException*>(object), nullptr, code, text))); break;
            case 1: run.eax = rel(reinterpret_cast<std::uint32_t>(f.decoderConstruct(object, nullptr))); break;
            case 2: run.eax = f.decoderDestroy(static_cast<s3re::thirdparty::CPicDecoder*>(object), nullptr); break;
            case 3: run.eax = rel(reinterpret_cast<std::uint32_t>(f.decoderDeleting(static_cast<s3re::thirdparty::CPicDecoder*>(object), nullptr, flags & ~1u))); break;
            case 4: run.eax = rel(reinterpret_cast<std::uint32_t>(f.sourceConstruct(object, nullptr))); break;
            case 5: f.sourceDestroy(static_cast<s3re::thirdparty::CPicDecoder*>(object), nullptr); break;
            case 6: run.eax = rel(reinterpret_cast<std::uint32_t>(f.sourceDeleting(static_cast<s3re::thirdparty::CPicDecoder*>(object), nullptr, flags & ~1u))); break;
            case 7: run.eax = f.sourceClose(static_cast<s3re::thirdparty::CPicDecoder*>(object), nullptr); break;
            default: run.eax = f.sourceOpen(static_cast<s3re::thirdparty::CFileSource*>(object), nullptr, text); break;
        }
        run.calls = stubs.Take();
    }
    fake.Uninstall();
    test::UnpatchBytes(game::g_importSetErrorMode.address());
    g_errorModeLog = nullptr;
    run.imports = fake.log();
    if (op == 0) {  // the heap copy of the text, compared by contents
        auto* exception = reinterpret_cast<CTextException*>(run.object);
        run.text = exception->text;
        msvc6::GameOperatorDelete(exception->text);
        exception->text = nullptr;
    }
    return run;
}

bool Compare(test::Context& ctx, const Functions& candidate, int cases) {
    static const char* const kTexts[] = {"", "x", "Decoder error", "C:\\Games\\S3\\Banner\\Banner.png"};
    for (int i = 0; i < cases; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(9));
        std::uint8_t initial[0x40];
        ctx.rng().Fill(initial, sizeof(initial));
        auto* source = reinterpret_cast<CFileSource*>(initial);
        if (ctx.rng().Chance(1, 2)) {
            source->file = nullptr;
        }
        const std::int32_t code = static_cast<std::int32_t>(ctx.rng().Next32());
        const char* text = kTexts[ctx.rng().Below(4)];
        const std::uint32_t flags = ctx.rng().Next32();
        const std::uint64_t seed = ctx.rng().Next64();
        const Run a = RunOne(Originals(), op, initial, code, text, flags, seed);
        const Run b = RunOne(candidate, op, initial, code, text, flags, seed);
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT_MEM_EQ(a.object, b.object, sizeof(a.object)) ||
            !S3RE_EXPECT(a.text == b.text) || !S3RE_EXPECT(a.calls == b.calls) || !S3RE_EXPECT(a.imports == b.imports) ||
            !S3RE_EXPECT(a.errorModes == b.errorModes)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d", i, op);
            return false;
        }
    }
    return true;
}

// Wrong: Open reports a missing path like any other error.
std::uint32_t __fastcall WrongOpen(s3re::thirdparty::CFileSource* self, void* edx, const char* path) {
    const std::uint32_t result = CFileSource_Open(self, edx, path);
    return result == kOpenPathNotFound ? kOpenFailed : result;
}

// The copy constructor and the read callback (b2-part2). The copy: a source
// CTextException (the game's vtable, random code, a text) copied; compared:
// EAX, vtable, code and the copied text, which is then freed. The read
// callback: a png_struct whose io_ptr (+0x5c) is a CFileSource over a
// 320-byte buffer (cursor +8 at its start, +4 up to 256 bytes in, size up
// to 256, length up to 64); compared: the source record, the 64-byte
// destination with 16 guard bytes, EAX, and a throw (code, magic, throw
// info, the thrown object's vtable, code and text, read in the filter:
// the unwinding after our __except destroys the object).
struct PngRecord {
    std::uint8_t unk00[0x5c];
    void* io;  // +0x5c png_get_io_ptr's io_ptr
};

// A CFileSource's bytes, filled at random: a CFileSource local would run
// the real class's constructor and destructor on them (paintlib_layout.h).
struct SourceBytes {
    alignas(4) std::uint8_t bytes[sizeof(CFileSource)];
    CFileSource* get() { return reinterpret_cast<CFileSource*>(bytes); }
    CFileSource* operator->() { return get(); }
};

struct ReadOutcome {
    std::uint32_t eax = 0;
    bool thrown = false;
    std::uint32_t throwInfo = 0;
    CTextException object{};
    std::string text;
    SourceBytes source{};
    std::uint8_t data[80] = {};
};

int CaptureThrow(EXCEPTION_POINTERS* pointers, ReadOutcome* out) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    out->thrown = true;
    if (record->ExceptionCode == 0xE06D7363 && record->NumberParameters >= 3) {
        out->throwInfo = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
        const auto* object = reinterpret_cast<const CTextException*>(record->ExceptionInformation[1]);
        out->object = *object;
        out->object.text = nullptr;
        out->text = object->text != nullptr ? object->text : "";
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

void ReadGuarded(ReadDataFn fn, PngRecord* png, ReadOutcome* out, std::uint32_t length) {
    __try {
        out->eax = reinterpret_cast<std::uint32_t>(fn(reinterpret_cast<PngStruct*>(png), out->data, length));
    } __except (CaptureThrow(GetExceptionInformation(), out)) {
    }
}

bool CompareCallbacks(test::Context& ctx, CopyConstructFn copy, ReadDataFn read, int cases) {
    static const char* const kTexts[] = {"", "x", "End of file reached while decoding.\n", "Decoder error: 42"};
    alignas(4) static std::uint8_t file[320];
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        if (rng.Chance(1, 2)) {
            CTextException other{game::vtables::kCTextException, static_cast<std::int32_t>(rng.Next32()),
                                const_cast<char*>(kTexts[rng.Below(4)])};
            CTextException a{};
            CTextException b{};
            rng.Fill(&a, sizeof(a));
            b = a;
            const auto eaxA = reinterpret_cast<std::uintptr_t>(Original_CTextException_CopyConstruct(&a, nullptr, &other));
            const auto eaxB = reinterpret_cast<std::uintptr_t>(copy(&b, nullptr, &other));
            const std::string textA = a.text;
            const std::string textB = b.text;
            msvc6::GameOperatorDelete(a.text);
            msvc6::GameOperatorDelete(b.text);
            if (!S3RE_EXPECT_EQ(eaxA - reinterpret_cast<std::uintptr_t>(&a), eaxB - reinterpret_cast<std::uintptr_t>(&b)) ||
                !S3RE_EXPECT_EQ(a.vtable, b.vtable) || !S3RE_EXPECT_EQ(a.code, b.code) ||
                !S3RE_EXPECT(textA == textB)) {
                ctx.Fail(__FILE__, __LINE__, "  copy case %d", i);
                return false;
            }
            continue;
        }
        rng.Fill(file, sizeof(file));
        SourceBytes initial{};
        rng.Fill(initial.bytes, sizeof(initial.bytes));
        initial->cursor = file;
        initial->data = file + rng.Below(257);
        initial->size = rng.Chance(1, 8) ? rng.Next32() | 0x80000000u : rng.Below(257);
        const std::uint32_t length = rng.Below(65);
        std::uint8_t fill[80];
        rng.Fill(fill, sizeof(fill));
        PngRecord png{};
        ReadOutcome a;
        ReadOutcome b;
        std::memcpy(a.data, fill, sizeof(fill));
        std::memcpy(b.data, fill, sizeof(fill));
        SourceBytes source = initial;
        png.io = source.get();
        ReadGuarded(Original_CPNGDecoder_ReadData, &png, &a, length);
        a.source = source;
        source = initial;
        ReadGuarded(read, &png, &b, length);
        b.source = source;
        if (!S3RE_EXPECT_EQ(a.thrown, b.thrown) || !S3RE_EXPECT_EQ(a.eax, b.eax) ||
            !S3RE_EXPECT_EQ(a.throwInfo, b.throwInfo) || !S3RE_EXPECT_EQ(a.object.vtable, b.object.vtable) ||
            !S3RE_EXPECT_EQ(a.object.code, b.object.code) || !S3RE_EXPECT(a.text == b.text) ||
            !S3RE_EXPECT_MEM_EQ(a.source.bytes, b.source.bytes, sizeof(a.source.bytes)) ||
            !S3RE_EXPECT_MEM_EQ(a.data, b.data, sizeof(a.data))) {
            ctx.Fail(__FILE__, __LINE__, "  read case %d: offset %d, size %u, length %u", i,
                     static_cast<int>(initial->data - file), initial->size, length);
            return false;
        }
    }
    return true;
}

// Wrong: the read callback checks the end unsigned.
void* __cdecl WrongReadData(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    auto* const source = static_cast<CFileSource*>(reinterpret_cast<thirdparty::PngRecord*>(png)->io);
    if (static_cast<std::int32_t>(source->size) < 0) {
        const std::uint8_t* const from = source->data;
        source->data += length;
        std::memcpy(data, from, length);
        return source;
    }
    return CPNGDecoder_ReadData(png, data, length);
}

}  // namespace

S3RE_TEST(Paintlib2Callbacks_MatchOriginal) {
    CompareCallbacks(ctx, &CTextException_CopyConstruct, &CPNGDecoder_ReadData, 3000);
}

S3RE_TEST(Paintlib2Callbacks_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareCallbacks(probe, &CTextException_CopyConstruct, &WrongReadData, 3000);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(Paintlib2_MatchOriginal) {
    Compare(ctx, kOurs, 4000);
}

S3RE_TEST(Paintlib2_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Functions wrong = kOurs;
    wrong.sourceOpen = &WrongOpen;
    Compare(probe, wrong, 4000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::thirdparty
