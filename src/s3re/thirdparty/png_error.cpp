// libpng 1.0.2's error handling (pngerror.c), statically linked into S3.EXE
// for PaintLib's PNG decoder (re/picture_code.md). All cdecl.
//
// png_error (0x005a9e20): png_error(png_ptr, message): calls error_fn
//   (+0x40) if set, then the default handler: fprintf(stderr, "libpng error:
//   %s\n") and longjmp(png_ptr->jmpbuf, 1). Never returns (unless error_fn
//   doesn't return either, as PaintLib's throws).
// png_warning (0x005a9e60): png_warning(png_ptr, message): warning_fn (+0x44)
//   if set, else fprintf(stderr, "libpng warning: %s\n") when png_ptr isn't
//   null (warning_fn is read before that check).
// png_format_buffer (0x005a9ef0): (png_ptr, buffer, message): the chunk name
//   (+0x114, four bytes) with non-letters as "[XX]" hex, then ": " and the
//   first 64 bytes of the message (always 64 are copied, whatever its length;
//   byte 63 becomes the terminator), or just a terminator for a null message.
// png_chunk_error (0x005a9ea0) / png_chunk_warning (0x005a9f80): the message
//   prefixed by png_format_buffer into a stack buffer, then the body of
//   png_error / png_warning (inlined in the original; ours shares it).
//   Known difference (docs/known_differences.md): the original's buffer
//   is 0x50 bytes but png_format_buffer writes up to 82 (four non-letter
//   chunk name bytes give 18 + 64), so the last two bytes overwrite the low
//   half of the return address; png_chunk_warning then returns to a wrong
//   address (png_chunk_error longjmps and never returns). Ours has room for
//   82 bytes. Real chunk names are letters, so a valid PNG never gets there.
// png_set_error_fn (0x005a9fe0): (png_ptr, error_ptr, error_fn, warning_fn).

#include "common/word_size.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::thirdparty {

using game::g_crtStderr;
using game::g_pngHexDigits;

namespace {

constexpr std::size_t kMessageCopy = 64;              // bytes of the message png_format_buffer copies
constexpr std::size_t kChunkMessageBytes = 18 + 64;   // what png_format_buffer can write (the original has 0x50)

// libpng's isnonalpha(): not a letter, by the 1.0.2 definition (41..122
// without 91..96).
bool IsNonAlpha(std::uint8_t c) {
    return c < 41 || c > 122 || (c > 90 && c < 97);
}

// png_error's body: the user's handler, then the default one (0x5a9e2a..).
void RaiseError(PngStruct* png, const char* message) {
    if (png->error_fn != nullptr) {
        png->error_fn(png, message);
    }
    S3RE_CALL(calls::kFprintf, msvc6::HostCrt_Fprintf)(&g_crtStderr, game::texts::kPngErrorFormat,
                                                                            message);
    longjmp(png->jmpbuf, 1);
}

// png_warning's body (0x5a9e64..).
void RaiseWarning(PngStruct* png, const char* message) {
    if (png->warning_fn != nullptr) {
        png->warning_fn(png, message);
        return;
    }
    if (png != nullptr) {
        S3RE_CALL(calls::kFprintf, msvc6::HostCrt_Fprintf)(
            &g_crtStderr, game::texts::kPngWarningFormat, message);
    }
}

}  // namespace

void __cdecl png_error(PngStruct* png, const char* message);
void __cdecl png_warning(PngStruct* png, const char* message);
void __cdecl png_format_buffer(PngStruct* png, char* buffer, const char* message);
void __cdecl png_chunk_error(PngStruct* png, const char* message);
void __cdecl png_chunk_warning(PngStruct* png, const char* message);
void __cdecl png_set_error_fn(PngStruct* png, void* errorPtr, PngMessageFn errorFn, PngMessageFn warningFn);

S3RE_HOOK(0x005a9e20, png_error, decltype(&png_error), Original_png_error, png_error);
S3RE_HOOK(0x005a9e60, png_warning, decltype(&png_warning), Original_png_warning, png_warning);
using PngFormatBufferFn = decltype(&png_format_buffer);
S3RE_HOOK(0x005a9ef0, png_format_buffer, PngFormatBufferFn, Original_png_format_buffer, png_format_buffer);
S3RE_HOOK(0x005a9ea0, png_chunk_error, decltype(&png_chunk_error), Original_png_chunk_error, png_chunk_error);
S3RE_HOOK(0x005a9f80, png_chunk_warning, decltype(&png_chunk_warning), Original_png_chunk_warning, png_chunk_warning);
using PngSetErrorFn = decltype(&png_set_error_fn);
S3RE_HOOK(0x005a9fe0, png_set_error_fn, PngSetErrorFn, Original_png_set_error_fn, png_set_error_fn);

// Purpose: libpng's fatal error: reports the message and jumps back to the
// decoder's setjmp (PaintLib's handler throws a CTextException first).
void __cdecl png_error(PngStruct* png, const char* message) {
    RaiseError(png, message);
}

// Purpose: libpng's non-fatal warning (PaintLib ignores them).
void __cdecl png_warning(PngStruct* png, const char* message) {
    RaiseWarning(png, message);
}

// Purpose: Builds "<chunk name>: <message>" for the chunk error and warning
// messages.
void __cdecl png_format_buffer(PngStruct* png, char* buffer, const char* message) {
    std::size_t out = 0;
    for (std::size_t in = 0; in < 4; ++in) {
        const std::uint8_t c = png->chunk_name[in];
        if (IsNonAlpha(c)) {
            buffer[out++] = '[';
            buffer[out++] = g_pngHexDigits[(c >> 4) & 0x0f];
            buffer[out++] = g_pngHexDigits[c & 0x0f];
            buffer[out++] = ']';
        } else {
            buffer[out++] = static_cast<char>(c);
        }
    }
    if (message == nullptr) {
        buffer[out] = '\0';
        return;
    }
    buffer[out++] = ':';
    buffer[out++] = ' ';
    std::strncpy(buffer + out, message, kMessageCopy);  // (zeros after a shorter message)
    buffer[out + kMessageCopy - 1] = '\0';
}

// Purpose: A fatal error about the current chunk.
void __cdecl png_chunk_error(PngStruct* png, const char* message) {
    char buffer[kChunkMessageBytes];
    S3RE_CALL(calls::kPngFormatBuffer, png_format_buffer)(png, buffer, message);
    RaiseError(png, buffer);
}

// Purpose: A warning about the current chunk.
void __cdecl png_chunk_warning(PngStruct* png, const char* message) {
    char buffer[kChunkMessageBytes];
    S3RE_CALL(calls::kPngFormatBuffer, png_format_buffer)(png, buffer, message);
    RaiseWarning(png, buffer);
}

// Purpose: Installs the decoder's own error and warning handlers (PaintLib's
// CPNGDecoder does).
void __cdecl png_set_error_fn(PngStruct* png, void* errorPtr, PngMessageFn errorFn, PngMessageFn warningFn) {
    png->error_ptr = errorPtr;
    png->error_fn = errorFn;
    png->warning_fn = warningFn;
}

}  // namespace s3re::thirdparty
