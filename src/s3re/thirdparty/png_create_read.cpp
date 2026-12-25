// libpng 1.0.2's png_create_read_struct (pngread.c), statically linked into
// S3.EXE for PaintLib's PNG decoder (re/picture_code.md). cdecl.
//
//   0x005a5030 png_create_read_struct(user_png_ver, error_ptr, error_fn,
//              warn_fn) -> png_struct* (null when png_create_struct fails or
//              an error came back through the setjmp):
//              png_create_struct(PNG_STRUCT_PNG); setjmp(png->jmpbuf)
//              (_setjmp3 0x621d18 with count 0); png_set_error_fn; the
//              version check (user_png_ver null, its first character not
//              png_libpng_ver's (0x7335d4, "1.0.2"), or a "0" major version
//              with a third character below '9' (signed): png_error
//              "Incompatible libpng version in application and library");
//              zbuf_size 8192 and zbuf = png_malloc; zstream.zalloc /
//              zfree / opaque = png_zalloc 0x5a4e30, png_zfree 0x5a4ea0,
//              png; inflateInit_(&zstream, "1.1.3", 0x38): Z_MEM_ERROR and
//              Z_STREAM_ERROR -> png_error "zlib memory error",
//              Z_VERSION_ERROR -> "zlib version error", any other non-zero
//              -> "Unknown zlib error"; zstream.next_out / avail_out = zbuf /
//              zbuf_size; png_set_read_fn(png, null, null).
//              When png_error longjmps back (an error function that returns,
//              or none: png_error's default handler), setjmp returns 1:
//              png_free(png, zbuf), png_destroy_struct(png), return null.
//
// The setjmp has to stay in a frame that is still alive when png_error's
// longjmp comes back, and that frame has to read everything it needs after
// the jump from memory (longjmp restores EBP, EBX, ESI, EDI and ESP only).
// So the function itself is assembly with the original's frame (EBP frame,
// the png_struct at [ebp-4], ESI saved: the jump buffer then holds the same
// registers and stack pointer as the original's), and the two parts after
// the setjmp are plain C++ helpers: an error coming back from inside the
// set-up helper abandons its frame, like png_error's own.
// Calls go through the S3.EXE addresses (our replacements behind the hooks;
// the tests stub some of them).

#include "common/word_size.h"
#include "game/texts.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::thirdparty {

namespace {

constexpr std::uint32_t kZbufSize = 8192;        // PNG_ZBUF_SIZE
constexpr std::int32_t kZStreamSize = sizeof(ZStream);  // 0x38; inflateInit_'s check
constexpr char kOldMajorVersion = '0';
constexpr char kLowestOldMinor = '9';             // "0.9" and later 0.x versions are compatible

// zlib's return codes (zlib.h 1.1.3).
constexpr std::int32_t kZOk = 0;
constexpr std::int32_t kZStreamError = -2;
constexpr std::int32_t kZMemError = -4;
constexpr std::int32_t kZVersionError = -6;

// After the setjmp returned 0 (0x5a507a..0x5a5150): everything else.
PngStruct* __cdecl SetUpReadStruct(PngStruct* png, const char* version, void* errorPtr, PngMessageFn errorFn,
                                   PngMessageFn warnFn) {
    S3RE_CALL(calls::kPngSetErrorFn, png_set_error_fn)(png, errorPtr, errorFn, warnFn);
    const char* const libraryVersion = game::texts::kPngLibpngVersion;
    if (version == nullptr || version[0] != libraryVersion[0] ||
        (version[0] == kOldMajorVersion && static_cast<signed char>(version[2]) < kLowestOldMinor)) {
        S3RE_CALL(calls::kPngError, png_error)(png, game::texts::kPngIncompatibleVersion);
    }
    png->zbuf_size = kZbufSize;
    png->zbuf = static_cast<std::uint8_t*>(S3RE_CALL(calls::kPngMalloc, png_malloc)(png, kZbufSize));
    png->zstream.zalloc = S3RE_CALL(calls::kPngZalloc, png_zalloc);
    png->zstream.zfree = S3RE_CALL(calls::kPngZfree, png_zfree);
    png->zstream.opaque = png;
    switch (S3RE_CALL(calls::kInflateInit, zlib_inflateInit_)(&png->zstream, game::texts::kZlibVersion, kZStreamSize)) {
        case kZOk:
            break;
        case kZMemError:
        case kZStreamError:
            S3RE_CALL(calls::kPngError, png_error)(png, game::texts::kZlibMemoryError);
            break;
        case kZVersionError:
            S3RE_CALL(calls::kPngError, png_error)(png, game::texts::kZlibVersionError);
            break;
        default:
            S3RE_CALL(calls::kPngError, png_error)(png, game::texts::kZlibUnknownError);
            break;
    }
    png->zstream.next_out = png->zbuf;
    png->zstream.avail_out = png->zbuf_size;
    S3RE_CALL(calls::kPngSetReadFn, png_set_read_fn)(png, nullptr, nullptr);
    return png;
}

// After an error came back through the setjmp (0x5a505a..0x5a5070).
void __cdecl FreeAfterError(PngStruct* png) {
    S3RE_CALL(calls::kPngFree, game::png_free)(png, png->zbuf);
    S3RE_CALL(calls::kPngDestroyStruct, png_destroy_struct)(png);
}

}  // namespace

PngStruct* __cdecl png_create_read_struct(const char* version, void* errorPtr, PngMessageFn errorFn, PngMessageFn warnFn);

using CreateReadStructFn = decltype(&png_create_read_struct);
S3RE_HOOK(0x005a5030, png_create_read_struct, CreateReadStructFn, Original_png_create_read_struct,
          png_create_read_struct);

static S3RE_CODE_CONSTANT std::uintptr_t kCreateStruct = S3RE_CODE(0x005aa000, png_create_struct);
#if !S3RE_64BIT()
static S3RE_CODE_CONSTANT std::uintptr_t kSetjmp3 = S3RE_CODE(0x00621d18, Crt_setjmp3);
#endif

// Purpose: Creates libpng's read state for one PNG decode (PaintLib's PNG
// decoder, the lobby's banner), with the recovery point png_error jumps
// back to.
#if S3RE_64BIT()
PngStruct* __cdecl png_create_read_struct(const char* version, void* errorPtr, PngMessageFn errorFn,
                                          PngMessageFn warnFn) {
    auto* const png = static_cast<PngStruct*>(S3RE_CALL(kCreateStruct, png_create_struct)(kPngStructPng));
    if (png == nullptr) {
        return nullptr;
    }
    // (C4611: no frame between here and png_error's longjmp has a destructor.)
#pragma warning(suppress : 4611)
    if (setjmp(png->jmpbuf) != 0) {  // png_error came back here
        FreeAfterError(png);
        return nullptr;
    }
    return SetUpReadStruct(png, version, errorPtr, errorFn, warnFn);
}
#else
__declspec(naked) PngStruct* __cdecl png_create_read_struct(const char* /*version*/, void* /*errorPtr*/,
                                                            PngMessageFn /*errorFn*/, PngMessageFn /*warnFn*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx                        // [ebp-4] the png_struct (read from memory after a longjmp)
        push esi                        // saved as in the original (the same frame layout)
        push 1                          // kPngStructPng
        call dword ptr [kCreateStruct]
        add esp, 4
        mov dword ptr [ebp-4], eax
        test eax, eax
        jne created
        pop esi                         // out of memory: null
        mov esp, ebp
        pop ebp
        ret
    created:
        push 0                          // setjmp(png->jmpbuf): the jump buffer is at +0
        push eax
        call dword ptr [kSetjmp3]
        add esp, 8
        test eax, eax
        je set_up
        push dword ptr [ebp-4]          // png_error came back here
        call FreeAfterError
        add esp, 4
        xor eax, eax
        jmp done
    set_up:
        push dword ptr [ebp+20]         // warn_fn
        push dword ptr [ebp+16]         // error_fn
        push dword ptr [ebp+12]         // error_ptr
        push dword ptr [ebp+8]          // user_png_ver
        push dword ptr [ebp-4]
        call SetUpReadStruct
        add esp, 20
    done:
        pop esi
        mov esp, ebp
        pop ebp
        ret
    }
}
#endif

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the original and ours called from one call instruction with the
// same registers and stack (so their jump buffers agree but for the return
// address), with
//  - versions that pass and fail the check, also with png_libpng_ver's
//    first character patched to '0' (the old-version branch is otherwise
//    unreachable) and third characters around '9' and above 0x7f;
//  - no error function (png_error's default handler longjmps back), one
//    that records the message and returns (then png_error longjmps back),
//    and one that records it and raises an SEH exception (caught around the
//    call; the png_struct is still alive then);
//  - png_create_struct, png_free, png_destroy_struct and inflateInit_
//    stubbed: they record their calls (pointers as relations to the
//    png_struct) and do the real work, except that png_create_struct fails
//    now and then and inflateInit_ returns a forced code (every case of the
//    switch) about half the time.
// Compared: the result (null or not), the call log, the error messages and
// the png_struct's bytes (the jump buffer's return address left out; zbuf,
// zstream.next_out / state / opaque compared as relations).

// Our verified png_create_struct (png_mem.cpp) and inflateInit_
// (zlib_inflate_setup.cpp): the stubs do the real work with them.
void* __cdecl png_create_struct(std::int32_t type);
std::int32_t __cdecl zlib_inflateInit_(ZStream* z, const char* version, std::int32_t streamSize);

namespace {

constexpr DWORD kTestError = 0xE0504E43;  // raised by the throwing error function
constexpr std::size_t kMessageBytes = 80;
constexpr std::size_t kMaxMessages = 4;
constexpr std::size_t kMaxCalls = 16;
constexpr std::size_t kJmpbufReturnAddress = 0x14;

enum CallKind : std::uint32_t { kCallCreate = 1, kCallFree, kCallDestroy, kCallInflateInit };

struct CreateRun {
    // in
    bool createFails;
    std::int32_t forcedInflateCode;  // used when forceInflate
    bool forceInflate;
    // out
    PngStruct* created;
    std::uint32_t calls[kMaxCalls][4];
    std::uint32_t callCount;
    char messages[kMaxMessages][kMessageBytes];
    std::uint32_t messageFromCreated[kMaxMessages];  // the error function's png_ptr was the png_struct
    std::uint32_t messageCount;
    bool raised;
    bool returnedNull;
    std::uint8_t png[sizeof(PngStruct)];
    bool havePng;
};

CreateRun* g_run = nullptr;

void Log(std::uint32_t kind, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    if (g_run->callCount < kMaxCalls) {
        std::uint32_t* const call = g_run->calls[g_run->callCount];
        call[0] = kind;
        call[1] = a;
        call[2] = b;
        call[3] = c;
    }
    ++g_run->callCount;
}

std::uint32_t IsCreated(const void* png) {
    return png == g_run->created ? 1 : 0;
}

void* __cdecl StubCreateStruct(std::int32_t type) {
    Log(kCallCreate, static_cast<std::uint32_t>(type), 0, 0);
    if (g_run->createFails) {
        return nullptr;
    }
    g_run->created = static_cast<PngStruct*>(png_create_struct(type));
    return g_run->created;
}

void __cdecl StubFree(PngStruct* png, void* block) {
    const bool isZbuf = g_run->created != nullptr && block == g_run->created->zbuf;
    Log(kCallFree, IsCreated(png), block == nullptr ? 0 : (isZbuf ? 1 : 2), 0);
    if (png != nullptr && block != nullptr) {
        S3RE_CALL(calls::kFree, msvc6::HostCrt_Free)(block);
    }
}

void __cdecl StubDestroyStruct(void* block) {
    Log(kCallDestroy, IsCreated(block), 0, 0);
    // Kept alive for the comparison; freed by the test.
}

std::int32_t __cdecl StubInflateInit(ZStream* stream, const char* version, std::int32_t size) {
    Log(kCallInflateInit, stream == &g_run->created->zstream ? 1 : 0,
        version == game::texts::kZlibVersion.c_str() ? 1 : 0, static_cast<std::uint32_t>(size));
    if (g_run->forceInflate) {
        return g_run->forcedInflateCode;
    }
    return zlib_inflateInit_(stream, version, size);
}

void RecordMessage(PngStruct* png, const char* message) {
    if (g_run->messageCount < kMaxMessages) {
        char* const to = g_run->messages[g_run->messageCount];
        std::size_t i = 0;
        for (; message != nullptr && i + 1 < kMessageBytes && message[i] != 0; ++i) {
            to[i] = message[i];
        }
        to[i] = 0;
        g_run->messageFromCreated[g_run->messageCount] = IsCreated(png);
    }
    ++g_run->messageCount;
}

void __cdecl ReturningErrorFn(PngStruct* png, const char* message) {
    RecordMessage(png, message);
}

void __cdecl RaisingErrorFn(PngStruct* png, const char* message) {
    RecordMessage(png, message);
    RaiseException(kTestError, EXCEPTION_NONCONTINUABLE, 0, nullptr);
}

// One call with fixed EBX, ESI, EDI; the caller's stack is the same for
// both functions (CompareCreate calls this from one place).
PngStruct* CallCreate(CreateReadStructFn fn, const char* version, void* errorPtr, PngMessageFn errorFn, PngMessageFn warnFn) {
    PngStruct* result;
    __asm {
        push ebx
        push esi
        push edi
        push warnFn
        push errorFn
        push errorPtr
        push version
        mov eax, fn
        mov ebx, 0x13572468
        mov esi, 0x24681357
        mov edi, 0x0badf00d
        call eax
        add esp, 16
        mov result, eax
        pop edi
        pop esi
        pop ebx
    }
    return result;
}

bool CallGuarded(CreateReadStructFn fn, const char* version, void* errorPtr, PngMessageFn errorFn, PngMessageFn warnFn,
                 PngStruct** result) {
    __try {
        *result = CallCreate(fn, version, errorPtr, errorFn, warnFn);
    } __except (GetExceptionCode() == kTestError ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return true;
    }
    return false;
}

// The png_struct with the run-specific pointers replaced by relations.
void Snapshot(CreateRun* run, PngStruct* png) {
    PngStruct copy;
    std::memcpy(&copy, png, sizeof(copy));
    std::memset(copy.jmpbuf + kJmpbufReturnAddress, 0, 4);
    const std::uintptr_t zbuf = reinterpret_cast<std::uintptr_t>(png->zbuf);
    copy.zbuf = reinterpret_cast<std::uint8_t*>(zbuf == 0 ? 0 : 1);
    copy.zstream.next_out = reinterpret_cast<std::uint8_t*>(png->zstream.next_out == png->zbuf ? 1 : 2);
    copy.zstream.opaque = reinterpret_cast<void*>(png->zstream.opaque == png ? 1 : 2);
    copy.zstream.state = reinterpret_cast<InflateState*>(png->zstream.state == nullptr ? 0 : 1);
    std::memcpy(run->png, &copy, sizeof(copy));
    run->havePng = true;
}

using DestroyReadStructFn = void(__cdecl*)(PngStruct** png, PngInfo** info, PngInfo** endInfo);
constexpr std::uintptr_t kPngDestroyReadStruct = 0x005a5b00;

void RunCreate(CreateRun* run, CreateReadStructFn fn, const char* version, void* errorPtr, PngMessageFn errorFn,
               PngMessageFn warnFn) {
    g_run = run;
    PngStruct* result = nullptr;
    {
        const test::ScopedJump create(calls::kPngCreateStruct, reinterpret_cast<const void*>(&StubCreateStruct));
        const test::ScopedJump freeStub(calls::kPngFree, reinterpret_cast<const void*>(&StubFree));
        const test::ScopedJump destroy(calls::kPngDestroyStruct, reinterpret_cast<const void*>(&StubDestroyStruct));
        const test::ScopedJump inflate(calls::kInflateInit, reinterpret_cast<const void*>(&StubInflateInit));
        run->raised = CallGuarded(fn, version, errorPtr, errorFn, warnFn, &result);
    }
    run->returnedNull = !run->raised && result == nullptr;
    PngStruct* const png = run->created;
    if (png != nullptr) {
        Snapshot(run, png);
        // Free everything: png_destroy_read_struct (inflateEnd, zbuf, the
        // struct) unless the struct is already freed (destroy was stubbed:
        // then only it is left).
        bool destroyed = false;
        for (std::uint32_t i = 0; i < run->callCount && i < kMaxCalls; ++i) {
            destroyed = destroyed || run->calls[i][0] == kCallDestroy;
        }
        if (destroyed) {
            S3RE_CALL(calls::kFree, msvc6::HostCrt_Free)(png);
        } else {
            PngStruct* doomed = png;
            calls::At<DestroyReadStructFn>(kPngDestroyReadStruct)(&doomed, nullptr, nullptr);
        }
    }
    g_run = nullptr;
}

const char* const kVersions[] = {
    "1.0.2", "1.0.2", "1.0.2", "1.0.3", "1", "1.5", "", "0.99", "0.9", "0.8", "0.88", "0.5.3", "0.:",
    "0.\x80", "0.\x7f", "0.8z", "0", "2.0", "\x80", "0.\xff", nullptr,
};

const std::int32_t kInflateCodes[] = {-6, -5, -4, -3, -2, -1, 1, 2, 7, -7, 0};

// The libpng version's first character (0x7335d4) as '0' while it lives.
class OldLibraryVersion {
public:
    OldLibraryVersion() {
        const char zero = '0';
        test::PatchBytes(game::texts::kPngLibpngVersion.address(), &zero, 1);
    }
    ~OldLibraryVersion() { test::UnpatchBytes(game::texts::kPngLibpngVersion.address()); }
    OldLibraryVersion(const OldLibraryVersion&) = delete;
    OldLibraryVersion& operator=(const OldLibraryVersion&) = delete;
};

void CompareCreate(test::Context& ctx, CreateReadStructFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    int longjmps = 0;
    int raises = 0;
    int successes = 0;
    for (int i = 0; i < cases; ++i) {
        const char* const version = kVersions[rng.Below(sizeof(kVersions) / sizeof(kVersions[0]))];
        void* const errorPtr = reinterpret_cast<void*>(static_cast<std::uintptr_t>(rng.Next32()));
        const auto warnFn = reinterpret_cast<PngMessageFn>(static_cast<std::uintptr_t>(rng.Next32()));
        PngMessageFn errorFn = nullptr;
        switch (rng.Below(3)) {
            case 0: errorFn = nullptr; break;
            case 1: errorFn = &ReturningErrorFn; break;
            default: errorFn = &RaisingErrorFn; break;
        }
        const bool oldLibrary = rng.Chance(1, 4);
        CreateRun runs[2];
        std::memset(runs, 0, sizeof(runs));
        runs[0].createFails = rng.Chance(1, 12);
        runs[0].forceInflate = rng.Chance(1, 2);
        runs[0].forcedInflateCode = kInflateCodes[rng.Below(sizeof(kInflateCodes) / sizeof(kInflateCodes[0]))];
        runs[1].createFails = runs[0].createFails;
        runs[1].forceInflate = runs[0].forceInflate;
        runs[1].forcedInflateCode = runs[0].forcedInflateCode;
        {
            OldLibraryVersion* patch = oldLibrary ? new OldLibraryVersion() : nullptr;
            for (int k = 0; k < 2; ++k) {  // the same call site for both
                RunCreate(&runs[k], k == 0 ? Original_png_create_read_struct : ours, version, errorPtr, errorFn,
                          warnFn);
            }
            delete patch;
        }
        CreateRun& a = runs[0];
        CreateRun& b = runs[1];
        a.created = b.created = nullptr;
        if (!S3RE_EXPECT_EQ(a.returnedNull, b.returnedNull) || !S3RE_EXPECT_EQ(a.raised, b.raised) ||
            !S3RE_EXPECT_EQ(a.callCount, b.callCount) || !S3RE_EXPECT_MEM_EQ(a.calls, b.calls, sizeof(a.calls)) ||
            !S3RE_EXPECT_EQ(a.messageCount, b.messageCount) ||
            !S3RE_EXPECT_MEM_EQ(a.messages, b.messages, sizeof(a.messages)) ||
            !S3RE_EXPECT_MEM_EQ(a.messageFromCreated, b.messageFromCreated, sizeof(a.messageFromCreated)) ||
            !S3RE_EXPECT_EQ(a.havePng, b.havePng) || !S3RE_EXPECT_MEM_EQ(a.png, b.png, sizeof(a.png))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: version \"%s\", error fn %p, old library %d, create fails %d, "
                     "inflate %d (%d)", i, version != nullptr ? version : "(null)", errorFn, oldLibrary ? 1 : 0,
                     a.createFails ? 1 : 0, a.forceInflate ? 1 : 0, a.forcedInflateCode);
            return;
        }
        if (a.raised) {
            ++raises;
        } else if (a.returnedNull && a.messageCount + (errorFn == nullptr ? 1 : 0) > 0 && !a.createFails) {
            ++longjmps;
        } else if (!a.returnedNull) {
            ++successes;
        }
    }
    if (cases >= 200) {
        S3RE_EXPECT(longjmps > cases / 10);  // the setjmp was returned to
        S3RE_EXPECT(raises > cases / 10);
        S3RE_EXPECT(successes > cases / 20);
    }
}

// Deliberately wrong: a null version is taken for "1.0.2" (the stack is
// left as it is, so the jump buffer still matches).
const char kWrongVersion[] = "1.0.2";
__declspec(naked) PngStruct* __cdecl WrongCreateReadStruct(const char*, void*, PngMessageFn, PngMessageFn) {
    __asm {
        mov eax, dword ptr [esp + 4]
        test eax, eax
        jne fine
        mov dword ptr [esp + 4], offset kWrongVersion
    fine:
        jmp png_create_read_struct
    }
}

}  // namespace

S3RE_TEST(PngCreateReadStruct_MatchOriginal) {
    CompareCreate(ctx, &png_create_read_struct, 1500);
}

S3RE_TEST(PngCreateReadStruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5A503001, true);
    CompareCreate(probe, &WrongCreateReadStruct, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::thirdparty
