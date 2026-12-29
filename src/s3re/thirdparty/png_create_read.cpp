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
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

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

// Purpose: Creates libpng's read state for one PNG decode (PaintLib's PNG
// decoder, the lobby's banner), with the recovery point png_error jumps
// back to.
PngStruct* __cdecl png_create_read_struct(const char* version, void* errorPtr, PngMessageFn errorFn,
                                          PngMessageFn warnFn) {
    auto* const png = static_cast<PngStruct*>(S3RE_CALL(kCreateStruct, png_create_struct)(kPngStructPng));
    if (png == nullptr) {
        return nullptr;
    }
    // (No frame between here and png_error's longjmp has a destructor.)
    if (setjmp(png->jmpbuf) != 0) {  // png_error came back here
        FreeAfterError(png);
        return nullptr;
    }
    return SetUpReadStruct(png, version, errorPtr, errorFn, warnFn);
}

}  // namespace s3re::thirdparty
