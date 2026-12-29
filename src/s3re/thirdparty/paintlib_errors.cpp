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
#include "thirdparty/paintlib_layout.h"
#include "msvc6/throw.h"
#include "msvc6/format.h"
#include "thirdparty/png_struct.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
struct Msvc6File;
Msvc6File* __cdecl HostCrt_Fopen(const char* name, const char* mode);            // msvc6/host_crt_stdio.cpp
std::int32_t __cdecl HostCrt_Fprintf(Msvc6File* file, const char* format, ...);  // msvc6/host_crt_stdio.cpp
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file);                            // msvc6/host_crt_stdio.cpp
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

// Our replacements called here (S3RE_CALL, game/call.h).
CTextException* __fastcall CTextException_Construct(s3re::thirdparty::CTextException* self, void*, std::int32_t code, const char* text);  // paintlib2.cpp

namespace {

using game::g_paintlibTraceFile;
using game::g_paintlibTraceLevel;

// Appends the message to PaintLib's trace file, if tracing is on.
void TraceMessage(const char* message) {
    if (g_paintlibTraceLevel < 0 || g_paintlibTraceFile == nullptr) {
        return;
    }
    msvc6::Msvc6File* file =
        S3RE_CALL(0x00621543, msvc6::HostCrt_Fopen)(g_paintlibTraceFile, game::texts::kPaintlibTraceMode);
    if (file == nullptr) {
        return;
    }
    S3RE_CALL(0x006214d6, msvc6::HostCrt_Fprintf)(file, message);
    S3RE_CALL(0x00621459, msvc6::HostCrt_Fclose)(file);
}

}  // namespace

// Purpose: Reports an error of the picture decoder (a bad PNG, e.g. the
// online lobby's banner): logs it to PaintLib's trace file and throws it as a
// CTextException.
void __cdecl CPicDecoder_raiseError(std::int32_t code, const char* text) {
    char message[256];
    msvc6::Sprintf(message, game::texts::kPaintlibDecoderError, text);
    TraceMessage(message);
    msvc6::ObjectBytes<CTextException> exception;  // destroyed through the throw info
    S3RE_CALL(0x005a4230, CTextException_Construct)(exception.get(), nullptr, code, message);
    msvc6::ThrowObject(exception.get(), game::throw_info::kCTextException);
}

using RaiseErrorFn = decltype(&CPicDecoder_raiseError);
S3RE_HOOK(0x005a4c40, CPicDecoder_raiseError, RaiseErrorFn, Original_CPicDecoder_raiseError, CPicDecoder_raiseError);

namespace {
constexpr std::int32_t kPngErrorCode = 2;
constexpr std::uintptr_t kRaiseError = 0x005a4c40;  // CPicDecoder::raiseError (ours)
}  // namespace

// Purpose: libpng's error function for the PNG decoder: reports a broken
// PNG (e.g. the lobby's banner) as a PaintLib exception.
void __cdecl CPNGDecoder_PngError(PngStruct*, const char* message) {
    S3RE_CALL(kRaiseError, CPicDecoder_raiseError)(kPngErrorCode, message);
}

using PngErrorFn = decltype(&CPNGDecoder_PngError);
S3RE_HOOK(0x005a4970, CPNGDecoder_PngError, PngErrorFn, Original_CPNGDecoder_PngError, CPNGDecoder_PngError);

}  // namespace s3re::thirdparty
