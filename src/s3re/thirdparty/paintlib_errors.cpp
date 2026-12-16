// PaintLib's CPicDecoder::raiseError (0x005a4c40; libs-r13): static, cdecl
// (code, text), never returns. Formats "Decoder error: %s" into a 256-byte
// buffer (sprintf 0x61f27e), appends it to PaintLib's trace file when the
// trace level (0x7e8bb8) is >= 0 and a trace file name (0x7e8bbc) is set
// (fopen(name, "a+t") 0x621543, fprintf(file, message) 0x6214d6 (the
// message as the format, as in the original), fclose 0x621459), then
// throws CTextException(code, message) (constructor 0x5a4230, throw info
// 0x680e88). Its caller is the PNG error callback 0x5a4970 (code 2).
//
// The PNG error callback (0x005a4970; b2-part2, a start Ghidra missed):
// cdecl (png_ptr, message), libpng's error function of CPNGDecoder::DoDecode
// (png_create_read_struct's error_fn): raiseError(2, message). Never
// returns.

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
void __cdecl Crt_sprintf();                                                 // msvc6/crt_format.cpp, a naked function
struct Msvc6File;
Msvc6File* __cdecl HostCrt_Fopen(const char* name, const char* mode);            // msvc6/host_crt_stdio.cpp
std::int32_t __cdecl HostCrt_Fprintf(Msvc6File* file, const char* format, ...);  // msvc6/host_crt_stdio.cpp
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file);                            // msvc6/host_crt_stdio.cpp
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

// Our replacements called here (S3RE_CALL, game/call.h).
void* __fastcall CTextException_Construct(s3re::thirdparty::CTextException* self, void*, std::int32_t code, const char* text);  // paintlib2.cpp

namespace {

using game::g_paintlibTraceFile;
using game::g_paintlibTraceLevel;

using SprintfFn = int(__cdecl*)(char* buffer, const char* format, ...);
using FopenFn = void*(__cdecl*)(const char* name, const char* mode);
using FprintfFn = int(__cdecl*)(void* file, const char* format, ...);
using FcloseFn = int(__cdecl*)(void* file);
using ExceptionConstructFn = void*(__fastcall*)(void* self, void* edx, std::int32_t code, const char* text);
using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);

const auto CrtSprintf = reinterpret_cast<SprintfFn>(0x0061f27e);
const auto CTextExceptionConstruct = reinterpret_cast<ExceptionConstructFn>(0x005a4230);
const auto CxxThrowException = reinterpret_cast<ThrowFn>(0x0061f027);

struct CTextExceptionObject {
    std::uint32_t vtable;
    std::int32_t code;
    char* text;
};
static_assert(sizeof(CTextExceptionObject) == 12);

// Appends the message to PaintLib's trace file, if tracing is on.
void TraceMessage(const char* message) {
    if (g_paintlibTraceLevel < 0 || g_paintlibTraceFile == nullptr) {
        return;
    }
    void* file =
        S3RE_CALL_AS(0x00621543, msvc6::HostCrt_Fopen, FopenFn)(g_paintlibTraceFile, game::texts::kPaintlibTraceMode);
    if (file == nullptr) {
        return;
    }
    S3RE_CALL_AS(0x006214d6, msvc6::HostCrt_Fprintf, FprintfFn)(file, message);
    S3RE_CALL_AS(0x00621459, msvc6::HostCrt_Fclose, FcloseFn)(file);
}

}  // namespace

using RaiseErrorFn = void(__cdecl*)(std::int32_t code, const char* text);

// Purpose: Reports an error of the picture decoder (a bad PNG, e.g. the
// online lobby's banner): logs it to PaintLib's trace file and throws it as a
// CTextException.
void __cdecl CPicDecoder_raiseError(std::int32_t code, const char* text) {
    char message[256];
    S3RE_CALL_AS(0x0061f27e, msvc6::Crt_sprintf, SprintfFn)(message, game::texts::kPaintlibDecoderError, text);
    TraceMessage(message);
    CTextExceptionObject exception;
    S3RE_CALL(0x005a4230, CTextException_Construct)(reinterpret_cast<CTextException*>(&exception), nullptr, code, message);
    S3RE_CALL(0x0061f027, msvc6::Crt_CxxThrowException)(
        &exception, reinterpret_cast<const void*>(game::throw_info::kCTextException));
}

S3RE_HOOK(0x005a4c40, CPicDecoder_raiseError, RaiseErrorFn, Original_CPicDecoder_raiseError, CPicDecoder_raiseError);

namespace {
constexpr std::int32_t kPngErrorCode = 2;
constexpr std::uintptr_t kRaiseError = 0x005a4c40;  // CPicDecoder::raiseError (ours)
}  // namespace

using PngErrorFn = void(__cdecl*)(void* png, const char* message);

// Purpose: libpng's error function for the PNG decoder: reports a broken
// PNG (e.g. the lobby's banner) as a PaintLib exception.
void __cdecl CPNGDecoder_PngError(void*, const char* message) {
    S3RE_CALL(kRaiseError, CPicDecoder_raiseError)(kPngErrorCode, message);
}

S3RE_HOOK(0x005a4970, CPNGDecoder_PngError, PngErrorFn, Original_CPNGDecoder_PngError, CPNGDecoder_PngError);

#if S3RE_WITH_TESTS
// Tests: random codes and texts (up to 200 characters, with '%' signs that
// the trace's fprintf reads as conversions: only "%%"), trace level below or
// at / above 0, trace file null or a temporary file (removed afterwards).
// Compared: the exception code, its record's parameters (magic, throw info),
// the thrown object's vtable, code and text, and the trace file's contents.
namespace {

struct RaiseResult {
    bool raised = false;
    std::uint32_t exceptionCode = 0;
    std::uint32_t magic = 0;
    std::uint32_t throwInfo = 0;
    std::uint32_t vtable = 0;
    std::int32_t code = 0;
    std::vector<char> text;
    std::vector<char> trace;
    char* textBlock = nullptr;  // the thrown object's heap copy of the text
};

int CaptureRaise(EXCEPTION_POINTERS* pointers, RaiseResult* result) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    result->exceptionCode = record->ExceptionCode;
    if (record->NumberParameters >= 3) {
        result->magic = static_cast<std::uint32_t>(record->ExceptionInformation[0]);
        result->throwInfo = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
        const auto* object = reinterpret_cast<const CTextExceptionObject*>(record->ExceptionInformation[1]);
        result->vtable = object->vtable;
        result->code = object->code;
        if (object->text != nullptr) {
            result->text.assign(object->text, object->text + std::strlen(object->text));
            result->textBlock = object->text;
        }
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

bool Raise(RaiseErrorFn fn, std::int32_t code, const char* text, RaiseResult* result) {
    __try {
        fn(code, text);
    } __except (CaptureRaise(GetExceptionInformation(), result)) {
        result->raised = true;
    }
    // The thrown object's text copy (result->textBlock) is already freed: when
    // an __except of our DLL catches a C++ exception, the DLL's runtime
    // (__except_handler4 -> __DestructExceptionObject) runs the thrown
    // object's destructor, CTextException::~CTextException 0x5a4330, which
    // deletes the text. Freeing it here too was a double free in the game's
    // small-block heap that crashed a later test (CStaticText_MatchOriginal
    // in the filter "Static|Watcom|Png|Paintlib|UiControlMembers"; found
    // with S3RE_TEST_HEAPCHECK).
    return result->raised;
}

std::vector<char> ReadAll(const char* path) {
    std::vector<char> data;
    if (FILE* file = std::fopen(path, "rb")) {
        char buffer[512];
        std::size_t n;
        while ((n = std::fread(buffer, 1, sizeof(buffer), file)) > 0) {
            data.insert(data.end(), buffer, buffer + n);
        }
        std::fclose(file);
    }
    return data;
}

bool CompareRaise(test::Context& ctx, RaiseErrorFn original, RaiseErrorFn ours, int cases) {
    char directory[MAX_PATH];
    GetTempPathA(MAX_PATH, directory);
    char path[MAX_PATH];
    std::snprintf(path, sizeof(path), "%ss3re_paintlib_trace_%lu.txt", directory, GetCurrentProcessId());
    char* const savedFile = g_paintlibTraceFile;
    const std::int32_t savedLevel = g_paintlibTraceLevel;
    bool same = true;
    for (int i = 0; i < cases && same; ++i) {
        test::Rng& rng = ctx.rng();
        const std::int32_t code = static_cast<std::int32_t>(rng.Next32());
        char text[201];
        const std::uint32_t length = rng.Below(201);
        for (std::uint32_t k = 0; k < length; ++k) {
            text[k] = static_cast<char>(rng.Chance(1, 20) ? '%' : 32 + rng.Below(95));
            if (text[k] == '%') {
                if (k + 1 < length) {
                    text[++k] = '%';
                } else {
                    text[k] = '.';
                }
            }
        }
        text[length] = '\0';
        g_paintlibTraceLevel = rng.Chance(1, 4) ? -1 - static_cast<std::int32_t>(rng.Below(3))
                                                : static_cast<std::int32_t>(rng.Below(3));
        const bool withFile = !rng.Chance(1, 4);
        g_paintlibTraceFile = withFile ? path : nullptr;
        RaiseResult a;
        RaiseResult b;
        DeleteFileA(path);
        same &= S3RE_EXPECT(Raise(original, code, text, &a));
        a.trace = ReadAll(path);
        DeleteFileA(path);
        same &= S3RE_EXPECT(Raise(ours, code, text, &b));
        b.trace = ReadAll(path);
        DeleteFileA(path);
        same = same && S3RE_EXPECT_EQ(a.exceptionCode, b.exceptionCode) && S3RE_EXPECT_EQ(a.magic, b.magic) &&
               S3RE_EXPECT_EQ(a.throwInfo, b.throwInfo) && S3RE_EXPECT_EQ(a.vtable, b.vtable) &&
               S3RE_EXPECT_EQ(a.code, b.code) && S3RE_EXPECT(a.text == b.text) && S3RE_EXPECT(a.trace == b.trace);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: level %d, file %d, text \"%s\"", i,
                     static_cast<int>(g_paintlibTraceLevel), withFile, text);
        }
    }
    g_paintlibTraceFile = savedFile;
    g_paintlibTraceLevel = savedLevel;
    return same;
}

// Wrong: traces only above level 0.
void __cdecl WrongRaiseError(std::int32_t code, const char* text) {
    char message[256];
    CrtSprintf(message, game::texts::kPaintlibDecoderError, text);
    if (g_paintlibTraceLevel > 0) {
        TraceMessage(message);
    }
    CTextExceptionObject exception;
    CTextExceptionConstruct(&exception, nullptr, code, message);
    CxxThrowException(&exception, reinterpret_cast<const void*>(game::throw_info::kCTextException));
}

// The PNG error callback through CompareRaise (its code argument unused:
// the callback always raises code 2).
void __cdecl OriginalPngErrorAdapter(std::int32_t, const char* text) { Original_CPNGDecoder_PngError(nullptr, text); }
void __cdecl OurPngErrorAdapter(std::int32_t, const char* text) { CPNGDecoder_PngError(nullptr, text); }
// Wrong: raises code 1.
void __cdecl WrongPngErrorAdapter(std::int32_t, const char* text) {
    S3RE_CALL(kRaiseError, CPicDecoder_raiseError)(1, text);
}

}  // namespace

S3RE_TEST(PaintlibRaiseError_MatchOriginal) {
    CompareRaise(ctx, Original_CPicDecoder_raiseError, &CPicDecoder_raiseError, 300);
    CompareRaise(ctx, &OriginalPngErrorAdapter, &OurPngErrorAdapter, 100);
}

S3RE_TEST(PaintlibRaiseError_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareRaise(probe, Original_CPicDecoder_raiseError, &WrongRaiseError, 100);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareRaise(probe2, &OriginalPngErrorAdapter, &WrongPngErrorAdapter, 50);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::thirdparty
