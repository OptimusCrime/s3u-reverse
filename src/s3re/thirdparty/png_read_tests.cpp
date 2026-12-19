// In-process tests of libpng 1.0.2's reading API as a whole decode
// (png_read.cpp: png_read_info / row / image / end; png_rutil_rows.cpp:
// png_read_start_row / finish_row): PNG files made by the test (every colour
// type and bit depth, interlaced or not, random filters, the image data as
// stored deflate blocks split over several IDAT chunks, ancillary chunks
// before and after it, and broken files), decoded by the game's libpng once
// with the six originals and once with ours. Compared: the pixels written
// to the rows (and the progressive display rows), the row callback's calls,
// the error or warning messages and the scalar state of png_struct /
// png_info at the end.
//
// Why the first version of this test hung (wip/libs-r7): the six hooks were
// S3RE_HOOK_UNVERIFIED and not installed in a plain `--test` run, so their
// Original_ pointers still hold the function's own address, and the
// ScopedJump "to the original" wrote a jump to itself over the function's
// first bytes (an endless loop on the first call). Here the original run
// only patches hooks that are installed, and the run of ours sends the
// addresses of hooks that are not installed to our functions.
//
// Errors: the test's error function raises an SEH exception (code
// kPngTestError), caught around the decode; png_error never returns into
// libpng (it would longjmp into png_create_read_struct's dead frame).

#include "test/callee_stub.h"
#include "test/difftest.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace s3re::thirdparty {

using PngInfoFn = void(__cdecl*)(PngStruct* png, PngInfo* info);
using ReadRowFn = void(__cdecl*)(PngStruct* png, std::uint8_t* row, std::uint8_t* dspRow);
using ReadImageFn = void(__cdecl*)(PngStruct* png, std::uint8_t** image);
using PngRowFn = void(__cdecl*)(PngStruct* png);

// Declared by the hooks in png_read.cpp / png_rutil_rows.cpp.
extern PngInfoFn Original_png_read_info;
extern ReadRowFn Original_png_read_row;
extern ReadImageFn Original_png_read_image;
extern PngInfoFn Original_png_read_end;
extern PngRowFn Original_png_read_start_row;
extern PngRowFn Original_png_read_finish_row;
void __cdecl png_read_info(PngStruct* png, PngInfo* info);
void __cdecl png_read_row(PngStruct* png, std::uint8_t* row, std::uint8_t* dspRow);
void __cdecl png_read_image(PngStruct* png, std::uint8_t** image);
void __cdecl png_read_end(PngStruct* png, PngInfo* info);
void __cdecl png_read_start_row(PngStruct* png);
void __cdecl png_read_finish_row(PngStruct* png);
void* __cdecl png_malloc(PngStruct* png, std::uint32_t size);

namespace {

constexpr std::uintptr_t kPngCreateReadStruct = 0x005a5030;
constexpr std::uintptr_t kPngCreateInfoStruct = 0x005a4f30;
constexpr std::uintptr_t kPngSetReadFn = 0x005a9af0;
constexpr std::uintptr_t kPngDestroyReadStruct = 0x005a5b00;
constexpr std::uintptr_t kPngSetExpand = 0x005a6200;
constexpr std::uintptr_t kPngSetStrip16 = 0x005a61f0;
constexpr std::uintptr_t kPngSetPacking = 0x005a5dd0;
constexpr std::uintptr_t kPngSetBgr = 0x005a5dc0;
constexpr std::uintptr_t kPngSetGrayToRgb = 0x005a6210;
constexpr std::uintptr_t kPngSetFiller = 0x005a5e20;
constexpr std::uintptr_t kPngSetInterlaceHandling = 0x005a5df0;
constexpr std::uintptr_t kPngReadInfo = 0x005a5180;
constexpr std::uintptr_t kPngReadRow = 0x005a5440;
constexpr std::uintptr_t kPngReadImage = 0x005a5890;
constexpr std::uintptr_t kPngReadEnd = 0x005a58f0;
constexpr std::uintptr_t kPngReadStartRow = 0x005b01c0;
constexpr std::uintptr_t kPngReadFinishRow = 0x005afe20;

constexpr DWORD kPngTestError = 0xE0504E47;  // 'PNG'
constexpr std::size_t kMaxRows = 64;
constexpr std::size_t kRowStride = 48 * 8 + 16;  // 48 pixels of up to 8 bytes, plus guard bytes
constexpr std::size_t kMaxCallbacks = 1024;
constexpr std::size_t kMessageBytes = 96;

using CreateReadStructFn = PngStruct*(__cdecl*)(const char* version, void* errorPtr, void* errorFn, void* warnFn);
using CreateInfoFn = PngInfo*(__cdecl*)(PngStruct* png);
using SetReadFn = void(__cdecl*)(PngStruct* png, void* io, void* readFn);
using DestroyReadStructFn = void(__cdecl*)(PngStruct** png, PngInfo** info, PngInfo** endInfo);
using SetFillerFn = void(__cdecl*)(PngStruct* png, std::uint32_t filler, std::int32_t location);
using InterlaceHandlingFn = std::int32_t(__cdecl*)(PngStruct* png);

// --- PNG files --------------------------------------------------------------

std::uint32_t Crc32(const std::uint8_t* data, std::size_t size, std::uint32_t crc = 0xFFFFFFFF) {
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
        }
    }
    return crc;
}

void PutBig32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) {
        out.push_back(static_cast<std::uint8_t>(value >> shift));
    }
}

void PutChunk(std::vector<std::uint8_t>& out, const char* name, const std::vector<std::uint8_t>& data,
              bool badCrc = false) {
    PutBig32(out, static_cast<std::uint32_t>(data.size()));
    const std::size_t start = out.size();
    out.insert(out.end(), name, name + 4);
    out.insert(out.end(), data.begin(), data.end());
    std::uint32_t crc = ~Crc32(out.data() + start, out.size() - start);
    if (badCrc) {
        crc ^= 0x10;
    }
    PutBig32(out, crc);
}

std::uint32_t Adler32(const std::vector<std::uint8_t>& data) {
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (std::uint8_t byte : data) {
        a = (a + byte) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

// A zlib stream of stored blocks (the game has inflate only).
std::vector<std::uint8_t> StoredZlib(std::mt19937& rng, const std::vector<std::uint8_t>& raw) {
    std::vector<std::uint8_t> out = {0x78, 0x01};
    std::size_t pos = 0;
    do {
        std::size_t size = raw.size() - pos;
        if (size > 1 && rng() % 2 == 0) {
            size = 1 + rng() % size;  // split into several blocks
        }
        const bool last = pos + size == raw.size();
        out.push_back(last ? 1 : 0);
        out.push_back(static_cast<std::uint8_t>(size));
        out.push_back(static_cast<std::uint8_t>(size >> 8));
        out.push_back(static_cast<std::uint8_t>(~size));
        out.push_back(static_cast<std::uint8_t>(~size >> 8));
        out.insert(out.end(), raw.begin() + pos, raw.begin() + pos + size);
        pos += size;
    } while (pos < raw.size());
    PutBig32(out, Adler32(raw));
    return out;
}

struct Header {
    std::uint32_t width;
    std::uint32_t height;
    std::uint8_t depth;
    std::uint8_t colorType;
    bool interlaced;
};

std::uint32_t Channels(std::uint8_t colorType) {
    switch (colorType) {
        case 2: return 3;
        case 4: return 2;
        case 6: return 4;
        default: return 1;
    }
}

// The filtered image data: a filter byte and random bytes per row of every
// pass (Adam7 when interlaced; passes without pixels have no rows).
std::vector<std::uint8_t> RawImage(std::mt19937& rng, const Header& h, bool badFilter) {
    static const std::uint32_t kStartX[7] = {0, 4, 0, 2, 0, 1, 0};
    static const std::uint32_t kStepX[7] = {8, 8, 4, 4, 2, 2, 1};
    static const std::uint32_t kStartY[7] = {0, 0, 4, 0, 2, 0, 1};
    static const std::uint32_t kStepY[7] = {8, 8, 8, 4, 4, 2, 2};
    const std::uint32_t bits = h.depth * Channels(h.colorType);
    std::vector<std::uint8_t> raw;
    for (int pass = 0; pass < (h.interlaced ? 7 : 1); ++pass) {
        const std::uint32_t width =
            h.interlaced ? (h.width + kStepX[pass] - 1 - kStartX[pass]) / kStepX[pass] : h.width;
        const std::uint32_t height =
            h.interlaced ? (h.height + kStepY[pass] - 1 - kStartY[pass]) / kStepY[pass] : h.height;
        if (width == 0 || height == 0 || (h.interlaced && (h.width <= kStartX[pass] || h.height <= kStartY[pass]))) {
            continue;
        }
        const std::uint32_t rowBytes = (width * bits + 7) / 8;
        for (std::uint32_t y = 0; y < height; ++y) {
            raw.push_back(static_cast<std::uint8_t>(rng() % 5));
            for (std::uint32_t i = 0; i < rowBytes; ++i) {
                raw.push_back(static_cast<std::uint8_t>(rng() % 3 == 0 ? rng() % 4 : rng()));
            }
        }
    }
    if (badFilter && !raw.empty()) {
        raw[0] = static_cast<std::uint8_t>(5 + rng() % 200);  // the first row's filter byte (a row start)
    }
    return raw;
}

std::vector<std::uint8_t> RandomBytes(std::mt19937& rng, std::size_t size) {
    std::vector<std::uint8_t> out(size);
    for (std::uint8_t& byte : out) {
        byte = static_cast<std::uint8_t>(rng());
    }
    return out;
}

std::vector<std::uint8_t> Big16s(std::mt19937& rng, int count, std::uint32_t limit) {
    std::vector<std::uint8_t> out;
    for (int i = 0; i < count; ++i) {
        const std::uint32_t value = rng() % limit;
        out.push_back(static_cast<std::uint8_t>(value >> 8));
        out.push_back(static_cast<std::uint8_t>(value));
    }
    return out;
}

// How a file is broken (none most of the time).
enum class Damage { None, Truncated, BadSignature, BadIdatCrc, ExtraData, MissingData, ExtraIdat, IdatFirst, BadFilter };

std::vector<std::uint8_t> MakePng(std::mt19937& rng, Header& h, Damage damage) {
    static const std::uint8_t kColorTypes[] = {0, 2, 3, 4, 6};
    h.colorType = kColorTypes[rng() % 5];
    switch (h.colorType) {
        case 0: h.depth = static_cast<std::uint8_t>(1u << (rng() % 5)); break;  // 1..16
        case 3: h.depth = static_cast<std::uint8_t>(1u << (rng() % 4)); break;  // 1..8
        default: h.depth = rng() % 2 == 0 ? 8 : 16; break;
    }
    h.width = 1 + rng() % (rng() % 4 == 0 ? 48 : 12);
    h.height = 1 + rng() % (rng() % 4 == 0 ? kMaxRows : 10);
    h.interlaced = rng() % 2 == 0;

    std::vector<std::uint8_t> out = {137, 80, 78, 71, 13, 10, 26, 10};
    if (damage == Damage::BadSignature) {
        out[rng() % 8] ^= static_cast<std::uint8_t>(1 + rng() % 255);
    }
    std::vector<std::uint8_t> ihdr;
    PutBig32(ihdr, h.width);
    PutBig32(ihdr, h.height);
    ihdr.push_back(h.depth);
    ihdr.push_back(h.colorType);
    ihdr.push_back(0);
    ihdr.push_back(0);
    ihdr.push_back(h.interlaced ? 1 : 0);

    std::vector<std::uint8_t> raw = RawImage(rng, h, damage == Damage::BadFilter);
    if (damage == Damage::ExtraData) {
        raw.push_back(static_cast<std::uint8_t>(rng()));
    } else if (damage == Damage::MissingData && !raw.empty()) {
        raw.resize(rng() % raw.size());
    }
    const std::vector<std::uint8_t> z = StoredZlib(rng, raw);

    if (damage == Damage::IdatFirst) {
        PutChunk(out, "IDAT", z);
    }
    PutChunk(out, "IHDR", ihdr);
    if (rng() % 3 == 0) {
        PutChunk(out, "gAMA", {0, 0, 0xB1, 0x8F});
    }
    if (rng() % 4 == 0) {
        PutChunk(out, "tEXt", {'K', 'e', 'y', 0, 'v', 'a', 'l'});
    }
    if (rng() % 4 == 0) {
        PutChunk(out, "prVt", RandomBytes(rng, rng() % 9));  // unknown, ancillary
    }
    // A full palette for palette images: libpng 1.0.2 doesn't check the
    // indices, png_do_expand_palette would read past a short one (heap
    // contents, the same in the original).
    const std::uint32_t paletteSize = h.colorType == 3 ? 1u << h.depth : 1 + rng() % 256;
    if (h.colorType == 3 || (h.colorType == 2 && rng() % 4 == 0) || (h.colorType == 6 && rng() % 4 == 0)) {
        PutChunk(out, "PLTE", RandomBytes(rng, 3 * paletteSize));
    }
    if (rng() % 3 == 0) {  // tRNS (not allowed with alpha: a warning)
        if (h.colorType == 3) {
            PutChunk(out, "tRNS", RandomBytes(rng, 1 + rng() % paletteSize));
        } else if (h.colorType == 0) {
            PutChunk(out, "tRNS", Big16s(rng, 1, 1u << h.depth));
        } else if (h.colorType == 2) {
            PutChunk(out, "tRNS", Big16s(rng, 3, 1u << h.depth));
        }
    }
    if (rng() % 3 == 0) {
        if (h.colorType == 3) {
            PutChunk(out, "bKGD", {static_cast<std::uint8_t>(rng() % paletteSize)});
        } else if (h.colorType == 0 || h.colorType == 4) {
            PutChunk(out, "bKGD", Big16s(rng, 1, 1u << h.depth));
        } else {
            PutChunk(out, "bKGD", Big16s(rng, 3, 1u << h.depth));
        }
    }
    // The image data over 1..4 IDAT chunks.
    const int idats = 1 + static_cast<int>(rng() % 4);
    std::size_t pos = 0;
    for (int i = 0; i < idats && pos < z.size(); ++i) {
        // Chunks of at least one byte: an empty IDAT after the end of the
        // stream is "Too many IDAT's found" (Damage::ExtraIdat).
        const std::size_t left = z.size() - pos;
        const std::size_t size = i == idats - 1 || left <= 1 ? left : 1 + rng() % (left - 1);
        PutChunk(out, "IDAT", std::vector<std::uint8_t>(z.begin() + pos, z.begin() + pos + size),
                 damage == Damage::BadIdatCrc && i == 0);
        pos += size;
    }
    if (damage == Damage::ExtraIdat) {
        PutChunk(out, "IDAT", rng() % 2 == 0 ? std::vector<std::uint8_t>{} : RandomBytes(rng, 3));
    }
    if (rng() % 3 == 0) {
        PutChunk(out, "tIME", {7, 208, 3, 31, 12, 0, 0});
    }
    if (rng() % 4 == 0) {
        PutChunk(out, "zzZz", RandomBytes(rng, rng() % 5));
    }
    PutChunk(out, "IEND", {});
    if (damage == Damage::Truncated) {
        out.resize(8 + rng() % (out.size() - 8));
    }
    return out;
}

// --- the decode ---------------------------------------------------------------

enum Transform : std::uint32_t {
    kExpand = 1,
    kStrip16 = 2,
    kPacking = 4,
    kBgr = 8,
    kGrayToRgb = 16,
    kFillerBefore = 32,
    kFillerAfter = 64,
};

enum class ReadMode { Image, Rows, RowsAndDisplay, DisplayOnly };

// Everything one decode reads and writes (plain data: the decode runs under
// __try, which allows no C++ objects with destructors).
struct DecodeJob {
    // in
    const std::uint8_t* file;
    std::uint32_t fileSize;
    std::uint32_t transforms;
    ReadMode mode;
    std::uint32_t zbufSize;  // 0: libpng's 8192
    bool rowCallback;
    // the file position
    std::uint32_t pos;
    // out
    std::uint8_t (*rows)[kRowStride];
    std::uint8_t (*displayRows)[kRowStride];
    std::uint32_t callbacks[kMaxCallbacks];  // row_number | pass << 16 per callback
    std::uint32_t callbackCount;
    char error[kMessageBytes];
    char warning[kMessageBytes];
    std::uint32_t warnings;
    int stage;  // how far the decode got: 1 info, 2 rows, 3 end
    std::uint32_t state[40];
    std::uint8_t info[0x20];
};

DecodeJob* g_job = nullptr;

void CopyMessage(char* to, const char* message) {
    const char* const text = message != nullptr ? message : "(null)";
    std::size_t i = 0;
    for (; i + 1 < kMessageBytes && text[i] != 0; ++i) {
        to[i] = text[i];
    }
    to[i] = 0;
}

void __cdecl TestError(PngStruct* /*png*/, const char* message) {
    CopyMessage(g_job->error, message);
    RaiseException(kPngTestError, EXCEPTION_NONCONTINUABLE, 0, nullptr);
}

void __cdecl TestWarning(PngStruct* /*png*/, const char* message) {
    if (g_job->warnings++ == 0) {
        CopyMessage(g_job->warning, message);
    }
}

void __cdecl TestRead(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    auto* const job = static_cast<DecodeJob*>(png->io_ptr);
    if (length > job->fileSize - job->pos) {
        calls::At<calls::PngMessageFn>(calls::kPngError)(png, "Read Error");  // libpng's own text
    }
    std::memcpy(data, job->file + job->pos, length);
    job->pos += length;
}

void __cdecl TestRowCallback(PngStruct* /*png*/, std::uint32_t rowNumber, std::int32_t pass) {
    if (g_job->callbackCount < kMaxCallbacks) {
        g_job->callbacks[g_job->callbackCount] = rowNumber | (static_cast<std::uint32_t>(pass) << 16);
    }
    ++g_job->callbackCount;
}

// png_malloc / png_free with spare bytes before and after each block, all
// filled with a fixed pattern. libpng 1.0.2 reads bytes of its row buffer
// it never wrote (interlaced images with a filler after the pixels), so
// without the pattern the original differs from itself between two runs;
// and for some transformation combinations (fillers and gray to RGB on
// 16-bit images, damaged files) it writes outside the row buffer it sized
// in png_read_start_row (in the original as well: the heap broke in the
// original run), which the spare bytes absorb. The game itself only uses
// the combinations of CPNGDecoder::DoDecode.
constexpr std::uint32_t kSpareBytes = 1024;

void* __cdecl SpacedMalloc(PngStruct* png, std::uint32_t size) {
    if (size == 0) {
        return png_malloc(png, size);  // null
    }
    auto* const block = static_cast<std::uint8_t*>(png_malloc(png, size + 2 * kSpareBytes));
    if (block == nullptr) {
        return nullptr;
    }
    std::memset(block, 0xA7, size + 2 * kSpareBytes);
    return block + kSpareBytes;
}

// png_free 0x5aa0a0: free() of a block when both pointers are set.
void __cdecl SpacedFree(PngStruct* png, void* block) {
    if (png != nullptr && block != nullptr) {
        S3RE_CALL(calls::kFree, msvc6::HostCrt_Free)(static_cast<std::uint8_t*>(block) - kSpareBytes);
    }
}

void ApplyTransforms(PngStruct* png, std::uint32_t transforms) {
    using VoidFn = void(__cdecl*)(PngStruct*);
    if ((transforms & kExpand) != 0) calls::At<VoidFn>(kPngSetExpand)(png);
    if ((transforms & kStrip16) != 0) calls::At<VoidFn>(kPngSetStrip16)(png);
    if ((transforms & kPacking) != 0) calls::At<VoidFn>(kPngSetPacking)(png);
    if ((transforms & kBgr) != 0) calls::At<VoidFn>(kPngSetBgr)(png);
    if ((transforms & kGrayToRgb) != 0) calls::At<VoidFn>(kPngSetGrayToRgb)(png);
    if ((transforms & kFillerBefore) != 0) calls::At<SetFillerFn>(kPngSetFiller)(png, 0xA5, 0);
    if ((transforms & kFillerAfter) != 0) calls::At<SetFillerFn>(kPngSetFiller)(png, 0x5A, 1);
}

void ReadRows(DecodeJob* job, PngStruct* png) {
    if (job->mode == ReadMode::Image) {
        std::uint8_t* pointers[kMaxRows];
        for (std::size_t i = 0; i < kMaxRows; ++i) {
            pointers[i] = job->rows[i];
        }
        calls::At<ReadImageFn>(kPngReadImage)(png, pointers);
        return;
    }
    const std::int32_t passes =
        png->interlaced != 0 ? calls::At<InterlaceHandlingFn>(kPngSetInterlaceHandling)(png) : 1;
    for (std::int32_t pass = 0; pass < passes; ++pass) {
        for (std::uint32_t y = 0; y < png->height; ++y) {
            std::uint8_t* const row = job->mode == ReadMode::DisplayOnly ? nullptr : job->rows[y];
            std::uint8_t* const display = job->mode == ReadMode::Rows ? nullptr : job->displayRows[y];
            calls::At<ReadRowFn>(kPngReadRow)(png, row, display);
        }
    }
}

void Snapshot(DecodeJob* job, const PngStruct* png, const PngInfo* info) {
    const std::uint32_t values[] = {
        png->mode, png->flags, png->transformations, png->zstream.avail_in, png->zstream.total_in,
        png->zstream.avail_out, png->zstream.total_out, png->zstream.adler, png->zbuf_size, png->width,
        png->height, png->num_rows, png->usr_width, png->rowbytes, png->irowbytes, png->iwidth, png->row_number,
        png->row_info.width, png->row_info.rowbytes,
        static_cast<std::uint32_t>(png->row_info.color_type | png->row_info.bit_depth << 8 |
                                   png->row_info.channels << 16 | png->row_info.pixel_depth << 24),
        png->idat_size, png->crc, png->num_palette | static_cast<std::uint32_t>(png->num_trans) << 16,
        static_cast<std::uint32_t>(png->interlaced | png->pass << 8 | png->color_type << 16 | png->bit_depth << 24),
        static_cast<std::uint32_t>(png->usr_bit_depth | png->pixel_depth << 8 | png->channels << 16 |
                                   png->usr_channels << 24),
        png->sig_bytes, png->filler,
        png->zstream.next_in != nullptr ? static_cast<std::uint32_t>(png->zstream.next_in - png->zbuf) : 0xFFFFFFFF,
    };
    static_assert(sizeof(values) <= sizeof(job->state));
    std::memcpy(job->state, values, sizeof(values));
    std::memcpy(job->info, info, sizeof(job->info));  // width .. spare byte (the palette pointer cleared below)
    std::memset(job->info + offsetof(PngInfo, palette), 0, sizeof(void*));
}

// The decode itself; returns the SEH code that ended it (0: none).
DWORD DecodeGuarded(DecodeJob* job, PngStruct** png, PngInfo** info) {
    __try {
        *png = calls::At<CreateReadStructFn>(kPngCreateReadStruct)("1.0.2", nullptr, reinterpret_cast<void*>(&TestError),
                                                           reinterpret_cast<void*>(&TestWarning));
        *info = calls::At<CreateInfoFn>(kPngCreateInfoStruct)(*png);
        calls::At<SetReadFn>(kPngSetReadFn)(*png, job, reinterpret_cast<void*>(&TestRead));
        if (job->zbufSize != 0) {
            (*png)->zbuf_size = job->zbufSize;  // the 8192-byte buffer, used in smaller parts
        }
        if (job->rowCallback) {
            (*png)->read_row_fn = reinterpret_cast<void*>(&TestRowCallback);
        }
        job->stage = 1;
        calls::At<PngInfoFn>(kPngReadInfo)(*png, *info);
        ApplyTransforms(*png, job->transforms);
        job->stage = 2;
        ReadRows(job, *png);
        job->stage = 3;
        calls::At<PngInfoFn>(kPngReadEnd)(*png, *info);
        job->stage = 4;
    } __except (GetExceptionCode() == kPngTestError ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return kPngTestError;
    }
    return 0;
}

struct DecodeResult {
    std::vector<std::uint8_t> rows;
    std::vector<std::uint8_t> displayRows;
    std::vector<std::uint32_t> callbacks;
    std::uint32_t callbackCount = 0;
    std::string error;
    std::string warning;
    std::uint32_t warnings = 0;
    int stage = 0;
    std::vector<std::uint32_t> state;
    std::vector<std::uint8_t> info;
    bool operator==(const DecodeResult& o) const {
        return rows == o.rows && displayRows == o.displayRows && callbacks == o.callbacks &&
               callbackCount == o.callbackCount && error == o.error && warning == o.warning &&
               warnings == o.warnings && stage == o.stage && state == o.state && info == o.info;
    }
};

struct DecodeOptions {
    std::uint32_t transforms;
    ReadMode mode;
    std::uint32_t zbufSize;
    bool rowCallback;
};

DecodeResult Decode(const std::vector<std::uint8_t>& file, const DecodeOptions& options) {
    auto job = std::make_unique<DecodeJob>();
    auto rows = std::make_unique<std::uint8_t[][kRowStride]>(kMaxRows);
    auto display = std::make_unique<std::uint8_t[][kRowStride]>(kMaxRows);
    std::memset(rows.get(), 0xCD, kMaxRows * kRowStride);
    std::memset(display.get(), 0x3C, kMaxRows * kRowStride);
    job->file = file.data();
    job->fileSize = static_cast<std::uint32_t>(file.size());
    job->transforms = options.transforms;
    job->mode = options.mode;
    job->zbufSize = options.zbufSize;
    job->rowCallback = options.rowCallback;
    job->rows = rows.get();
    job->displayRows = display.get();
    g_job = job.get();

    const test::ScopedJump spacedMalloc(calls::kPngMalloc, reinterpret_cast<const void*>(&SpacedMalloc));
    const test::ScopedJump spacedFree(calls::kPngFree, reinterpret_cast<const void*>(&SpacedFree));
    PngStruct* png = nullptr;
    PngInfo* info = nullptr;
    DecodeGuarded(job.get(), &png, &info);
    if (png != nullptr) {
        Snapshot(job.get(), png, info);
        calls::At<DestroyReadStructFn>(kPngDestroyReadStruct)(&png, info != nullptr ? &info : nullptr, nullptr);
    }
    g_job = nullptr;

    DecodeResult result;
    result.rows.assign(rows.get()[0], rows.get()[0] + kMaxRows * kRowStride);
    result.displayRows.assign(display.get()[0], display.get()[0] + kMaxRows * kRowStride);
    const std::uint32_t kept = job->callbackCount < kMaxCallbacks ? job->callbackCount : kMaxCallbacks;
    result.callbacks.assign(job->callbacks, job->callbacks + kept);
    result.callbackCount = job->callbackCount;
    result.error = job->error;
    result.warning = job->warning;
    result.warnings = job->warnings;
    result.stage = job->stage;
    result.state.assign(std::begin(job->state), std::end(job->state));
    result.info.assign(std::begin(job->info), std::end(job->info));
    return result;
}

// --- original against ours ------------------------------------------------------

struct ReadFunction {
    std::uintptr_t address;
    const void* const* original;  // the Original_ pointer (the trampoline once hooked)
    const void* ours;
};

std::vector<ReadFunction> ReadFunctions() {
    return {
        {kPngReadInfo, reinterpret_cast<const void* const*>(&Original_png_read_info),
         reinterpret_cast<const void*>(&png_read_info)},
        {kPngReadRow, reinterpret_cast<const void* const*>(&Original_png_read_row),
         reinterpret_cast<const void*>(&png_read_row)},
        {kPngReadImage, reinterpret_cast<const void* const*>(&Original_png_read_image),
         reinterpret_cast<const void*>(&png_read_image)},
        {kPngReadEnd, reinterpret_cast<const void* const*>(&Original_png_read_end),
         reinterpret_cast<const void*>(&png_read_end)},
        {kPngReadStartRow, reinterpret_cast<const void* const*>(&Original_png_read_start_row),
         reinterpret_cast<const void*>(&png_read_start_row)},
        {kPngReadFinishRow, reinterpret_cast<const void* const*>(&Original_png_read_finish_row),
         reinterpret_cast<const void*>(&png_read_finish_row)},
    };
}

bool HookInstalled(const ReadFunction& f) {
    return reinterpret_cast<std::uintptr_t>(*f.original) != f.address;
}

// The six functions as the original's (installed hooks sent to their
// trampolines) or as ours (addresses of hooks that are not installed sent to
// our functions), while it lives.
class ReadFunctionsAs {
public:
    explicit ReadFunctionsAs(bool original) {
        for (const ReadFunction& f : ReadFunctions()) {
            if (original && HookInstalled(f)) {
                jumps_.push_back(std::make_unique<test::ScopedJump>(f.address, *f.original));
            } else if (!original && !HookInstalled(f)) {
                jumps_.push_back(std::make_unique<test::ScopedJump>(f.address, f.ours));
            }
        }
    }

private:
    std::vector<std::unique_ptr<test::ScopedJump>> jumps_;
};

// A wrong png_read_finish_row for the detection test: the original's, then
// one more row counted.
PngRowFn g_realFinishRow = nullptr;
void __cdecl WrongFinishRow(PngStruct* png) {
    g_realFinishRow(png);
    if (png->row_number == 1) {
        png->row_number = 2;
    }
}

void CompareDecodes(test::Context& ctx, int cases, std::uint32_t seed, bool wrong) {
    std::mt19937 rng(seed);
    int failures = 0;
    int errors = 0;
    int interlaced = 0;
    for (int n = 0; n < cases; ++n) {
        Damage damage = Damage::None;
        if (rng() % 6 == 0) {
            damage = static_cast<Damage>(1 + rng() % 8);
        }
        Header header{};
        const std::vector<std::uint8_t> file = MakePng(rng, header, damage);
        DecodeOptions options{};
        options.transforms = rng() % 3 == 0 ? 0 : rng() % 128;
        if ((options.transforms & kFillerBefore) != 0) {
            options.transforms &= ~static_cast<std::uint32_t>(kFillerAfter);
        }
        options.mode = static_cast<ReadMode>(rng() % 4);
        options.zbufSize = rng() % 2 == 0 ? 0 : 1 + rng() % 40;
        options.rowCallback = rng() % 2 == 0;
        DecodeResult expected;
        {
            ReadFunctionsAs as(true);
            expected = Decode(file, options);
        }
        {
            ReadFunctionsAs as(true);
            const DecodeResult again = Decode(file, options);
            if (!(again == expected)) {
                ctx.Fail(__FILE__, __LINE__, "  case %d: the original differs from itself", n);
                ++failures;
            }
        }
        DecodeResult actual;
        {
            ReadFunctionsAs as(false);
            std::unique_ptr<test::ScopedJump> wrongJump;
            if (wrong) {
                g_realFinishRow = &png_read_finish_row;
                wrongJump = std::make_unique<test::ScopedJump>(kPngReadFinishRow, reinterpret_cast<const void*>(
                                                                                      &WrongFinishRow));
            }
            actual = Decode(file, options);
        }
        errors += expected.error.empty() ? 0 : 1;
        interlaced += header.interlaced ? 1 : 0;
        if (!(expected == actual)) {
            if (++failures <= 3) {
                ctx.Fail(__FILE__, __LINE__,
                         "  case %d: %ux%u depth %u type %u interlaced %d damage %d transforms 0x%x mode %d: "
                         "stage %d/%d, error \"%s\" / \"%s\", callbacks %u/%u",
                         n, header.width, header.height, header.depth, header.colorType, header.interlaced ? 1 : 0,
                         static_cast<int>(damage), options.transforms, static_cast<int>(options.mode),
                         expected.stage, actual.stage, expected.error.c_str(), actual.error.c_str(),
                         expected.callbackCount, actual.callbackCount);
            }
        }
    }
    S3RE_EXPECT(failures == 0);
    if (!wrong) {
        S3RE_EXPECT(errors > cases / 20);       // the broken files reached the error paths
        S3RE_EXPECT(interlaced > cases / 4);
    }
}

}  // namespace

S3RE_TEST(PngReadDecode_MatchesOriginal) {
    CompareDecodes(ctx, 3000, 20261128, false);
}

S3RE_TEST(PngReadDecode_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDecodes(probe, 60, 7, true);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::thirdparty
