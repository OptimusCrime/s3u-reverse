// The surface copy benchmark (the original's DirectX\Dsound.cpp): the CPU's abilities, five ways to copy rectangles
// between two surfaces, a timing loop and the choice of the fastest. CDrawer::InitSurfaces calls
// SurfaceCopy_SelectFastest and keeps the routine it returns.
//
// The three row copies differ only in the size of the blocks they move. All copy upwards in memory, so overlapping
// surfaces behave as in the original; the block copies first align the destination to 16 bytes, by the first row's
// address for all rows.

#include "game/framework/directx_surface_copy.h"
#include "game/framework/surface_access.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/framework_layout.h"
#include "game/framework/surface_copy.h"
#include "msvc6/address_number.h"
#include "system/clock.h"
#include "system/compiler.h"
#include "system/threads.h"

#if defined(__x86_64__) || defined(__i386__)
#include <cpuid.h>
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCpuidFeatures = 1;  // cpuid leaf: signature and feature bits
constexpr std::uint32_t kSignatureMask = 0x3fff;
constexpr std::uint32_t kMmxBit = 1u << 23;  // cpuid(1): MMX
constexpr std::uint32_t kFamilyPentium = 5;
constexpr std::uint32_t kFamilyPentiumPro = 6;
constexpr std::uint32_t kModelPentiumPro = 1;
constexpr std::uint32_t kModelPentiumII = 3;
constexpr std::uint32_t kFamilyModelMask = 0xff0;
constexpr std::uint32_t kAmd486 = 0x400;
constexpr std::uint32_t kAmdK5Model0 = 0x500;
constexpr std::uint32_t kAmdK5Model1 = 0x510;
constexpr std::uint32_t kAmdK5Model2 = 0x520;
constexpr std::uint32_t kAmdK5Model3 = 0x530;
constexpr std::uint32_t kAmdK6 = 0x560;

constexpr std::uint32_t kLockWait = 1;              // DDLOCK_WAIT
constexpr std::uint32_t kCanBlt = 1;                // DDGBS_CANBLT
constexpr std::uint32_t kBltFlags = 0x20200;        // DDBLT_ROP | DDBLT_DDFX
constexpr std::uint32_t kBltFxNoTearing = 8;        // DDBLTFX_NOTEARING
constexpr std::uint32_t kRopSourceCopy = 0xcc0020;  // SRCCOPY (a raster operation code, raw-ok)
constexpr std::uint32_t kBltFastWait = 0x10;        // DDBLTFAST_WAIT
constexpr std::int32_t kShortRow = 46;              // rows below this many bytes: without blocks
constexpr std::int32_t kAlignment = 16;
constexpr std::uint32_t kFpuBlock = 16;
constexpr std::uint32_t kMmxBlock = 8;
constexpr std::uint32_t kRoutineCount = 5;
constexpr double kMeasureSeconds = 0.2;
constexpr std::uint32_t kMaxMeasureCalls = 50;
constexpr double kSecondsPerTick = 0.001;

std::uint8_t* ByteAt(std::uint8_t* base, std::int32_t offset) { return base + offset; }

std::uint32_t UnlockChecked(framework::CSimpleSurface* surface, void* bits) {
    return static_cast<std::uint32_t>(ddraw::UnlockChecked(surface, bits));
}

void LockWhole(framework::CSimpleSurface* surface, ddraw::SurfaceDesc* desc, std::uint32_t flags) {
    std::memset(desc, 0, sizeof(*desc));
    desc->size = sizeof(*desc);
    surface->Lock(nullptr, desc, flags);
}

// Upwards, 4 bytes at a time.
void CopyBytes(std::uint8_t*& dst, const std::uint8_t*& src, std::uint32_t bytes) {
    CopyDwordsUpwards(dst, src, bytes >> 2);
    dst += bytes & ~3u;
    src += bytes & ~3u;
    CopyBytesUpwards(dst, src, bytes & 3);
    dst += bytes & 3;
    src += bytes & 3;
}

// Upwards, byte by byte.
void CopyByteRun(std::uint8_t*& dst, const std::uint8_t*& src, std::uint32_t bytes) {
    CopyBytesUpwards(dst, src, bytes);
    dst += bytes;
    src += bytes;
}

// `count` blocks of 16 bytes (Fpu: both halves are read before either is written) or 8 bytes (Mmx).
void CopyBlocks(std::uint8_t*& dst, const std::uint8_t*& src, std::uint32_t count, std::uint32_t block) {
    for (std::uint32_t i = 0; i != count; ++i) {
        std::uint64_t low;
        std::memcpy(&low, src, 8);
        if (block == kFpuBlock) {
            std::uint64_t high;
            std::memcpy(&high, src + 8, 8);
            std::memcpy(dst, &low, 8);
            std::memcpy(dst + 8, &high, 8);
        } else {
            std::memcpy(dst, &low, 8);
        }
        dst += block;
        src += block;
    }
}

// One rectangle pair's start pointers, row length and row count.
struct RectCopy {
    const std::uint8_t* src;
    std::uint8_t* dst;
    std::uint32_t rowBytes;
    std::uint32_t rows;
};

RectCopy StartOf(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits, std::int32_t dstPitch,
                 std::int32_t bytesPerPixel, const PixelRect& srcRect, const PixelRect& dstRect) {
    RectCopy copy;
    copy.src = ByteAt(srcBits, srcRect.top * srcPitch + srcRect.left * bytesPerPixel);
    copy.dst = ByteAt(dstBits, dstRect.top * dstPitch + dstRect.left * bytesPerPixel);
    copy.rowBytes = static_cast<std::uint32_t>((srcRect.right - srcRect.left) * bytesPerPixel);
    copy.rows = static_cast<std::uint32_t>(srcRect.bottom - srcRect.top);
    return copy;
}

void CopyRowsMovs(const RectCopy& copy, std::int32_t srcPitch, std::int32_t dstPitch) {
    const std::uint8_t* srcRow = copy.src;
    std::uint8_t* dstRow = copy.dst;
    std::uint32_t rows = copy.rows;
    do {
        const std::uint8_t* s = srcRow;
        std::uint8_t* d = dstRow;
        CopyBytes(d, s, copy.rowBytes);
        srcRow += srcPitch;
        dstRow += dstPitch;
    } while (--rows != 0);
}

// The rows of one pair as head, blocks of `block` bytes and tail. A quirk of the original, kept: its loops look at the
// low 16 bits of the count only, so a multiple of 65536 blocks copies none.
void CopyRowsBlocks(const RectCopy& copy, std::int32_t srcPitch, std::int32_t dstPitch, std::uint32_t block) {
    const auto rowBytes = static_cast<std::int32_t>(copy.rowBytes);
    const std::int32_t misalignment = static_cast<std::int32_t>(msvc6::AddressNumber(copy.dst)) % kAlignment;
    std::int32_t head = (kAlignment - misalignment) % kAlignment;
    if (head > rowBytes) {
        head = rowBytes;
    }
    const std::int32_t rest = rowBytes - head;
    const std::int32_t blocks = rest / static_cast<std::int32_t>(block);
    const std::int32_t tail = rest - blocks * static_cast<std::int32_t>(block);
    const auto runs = [](std::int32_t count) { return (count & 0xffff) != 0; };
    const std::uint8_t* srcRow = copy.src;
    std::uint8_t* dstRow = copy.dst;
    std::uint32_t rows = copy.rows;
    do {
        const std::uint8_t* s = srcRow;
        std::uint8_t* d = dstRow;
        if (runs(head)) {
            CopyByteRun(d, s, static_cast<std::uint32_t>(head));
        }
        if (runs(blocks)) {
            CopyBlocks(d, s, static_cast<std::uint32_t>(blocks), block);
        }
        if (runs(tail)) {
            CopyByteRun(d, s, static_cast<std::uint32_t>(tail));
        }
        srcRow += srcPitch;
        dstRow += dstPitch;
    } while (--rows != 0);
}

// Every rectangle pair: the source rectangle's rows go to the destination rectangle's top left corner (its right and
// bottom are not read). Block 0: without blocks.
std::uint32_t CopyRects(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits, std::int32_t dstPitch,
                        std::int32_t bytesPerPixel, std::uint32_t count, const PixelRect* srcRects,
                        const PixelRect* dstRects, std::uint32_t block) {
    if (count == 0) {
        return 0xffffffffu;
    }
    for (std::uint32_t i = 0; i != count; ++i) {
        const RectCopy copy = StartOf(srcBits, srcPitch, dstBits, dstPitch, bytesPerPixel, srcRects[i], dstRects[i]);
        if (copy.rows == 0) {
            continue;
        }
        if (block == 0 || static_cast<std::int32_t>(copy.rowBytes) < kShortRow) {
            CopyRowsMovs(copy, srcPitch, dstPitch);
        } else {
            CopyRowsBlocks(copy, srcPitch, dstPitch, block);
        }
    }
    return 0;
}

using CopyRectsFn = std::uint32_t (*)(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                      std::int32_t dstPitch, std::int32_t bytesPerPixel, std::uint32_t count,
                                      const PixelRect* srcRects, const PixelRect* dstRects);
void CopyWithSourceLocked(framework::CSimpleSurface* src, const ddraw::SurfaceDesc& dstDesc, std::uint32_t count,
                          const PixelRect* srcRects, const PixelRect* dstRects, CopyRectsFn rowCopy) {
    ddraw::SurfaceDesc srcDesc;
    LockWhole(src, &srcDesc, 0);
    auto* const srcBits = static_cast<std::uint8_t*>(srcDesc.surface);
    try {
        rowCopy(srcBits, srcDesc.pitch, static_cast<std::uint8_t*>(dstDesc.surface), dstDesc.pitch,
                static_cast<std::int32_t>(dstDesc.pixel_format.bit_count >> 3), count, srcRects, dstRects);
    } catch (...) {
        UnlockChecked(src, srcBits);
        throw;
    }
    UnlockChecked(src, srcBits);
}

void ProtectedCopy(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, const ddraw::SurfaceDesc& dstDesc,
                   std::uint32_t count, const PixelRect* srcRects, const PixelRect* dstRects, CopyRectsFn rowCopy) {
    try {
        CopyWithSourceLocked(src, dstDesc, count, srcRects, dstRects, rowCopy);
    } catch (...) {
        UnlockChecked(dst, dstDesc.surface);
        throw;
    }
}

// Waits until the surface can blit again.
void WaitUntilIdle(framework::CSimpleSurface* surface) {
    do {
        PauseThread(0);
    } while (static_cast<std::uint32_t>(surface->DDGetBltStatus(kCanBlt)) != 0);
}

}  // namespace

std::uint32_t Cpu_GetSignature();
std::uint32_t Cpu_HasMmx();
std::uint32_t Cpu_Detect();
std::uint32_t SurfaceCopy_CopyRectsMovs(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                        std::int32_t dstPitch, std::int32_t bytesPerPixel, std::uint32_t count,
                                        const PixelRect* srcRects, const PixelRect* dstRects);
std::uint32_t SurfaceCopy_CopyRectsFpu(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                       std::int32_t dstPitch, std::int32_t bytesPerPixel, std::uint32_t count,
                                       const PixelRect* srcRects, const PixelRect* dstRects);
std::uint32_t SurfaceCopy_CopyRectsMmx(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                       std::int32_t dstPitch, std::int32_t bytesPerPixel, std::uint32_t count,
                                       const PixelRect* srcRects, const PixelRect* dstRects);
std::uint32_t SurfaceCopy_LockedCopy(framework::CSimpleSurface* src, framework::CSimpleSurface* dst,
                                     std::uint32_t count, const PixelRect* srcRects, const PixelRect* dstRects,
                                     CopyRectsFn rowCopy);
std::uint32_t SurfaceCopy_Movs(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                               const PixelRect* srcRects, const PixelRect* dstRects);
std::uint32_t SurfaceCopy_Fpu(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                              const PixelRect* srcRects, const PixelRect* dstRects);
std::uint32_t SurfaceCopy_Mmx(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                              const PixelRect* srcRects, const PixelRect* dstRects);
std::uint32_t SurfaceCopy_Blt(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                              const PixelRect* srcRects, const PixelRect* dstRects);
std::uint32_t SurfaceCopy_BltFast(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                                  const PixelRect* srcRects, const PixelRect* dstRects);
void SurfaceCopy_MeasureTime(framework::SurfaceCopyFn routine, framework::CSimpleSurface* src,
                             framework::CSimpleSurface* dst, double* out);
framework::SurfaceCopyFn SurfaceCopy_SelectFastest(framework::CSimpleSurface* src, framework::CSimpleSurface* dst);

namespace {

struct Cpuid {
    std::uint32_t eax, ecx, edx;
};

// The CPU's signature and feature bits; false when it is no x86 CPU.
bool ReadCpuid(Cpuid* out) {
#if defined(__x86_64__) || defined(__i386__)
    std::uint32_t ebx = 0;
    return __get_cpuid(kCpuidFeatures, &out->eax, &ebx, &out->ecx, &out->edx) != 0;
#else
    (void)out;
    return false;
#endif
}

}  // namespace

S3RE_FUNCTION(0x005c3900, Cpu_GetSignature);

// The CPU's family / model / stepping (0 without cpuid), for the CPU name and the copy benchmark.
std::uint32_t Cpu_GetSignature() {
    Cpuid cpu;
    return ReadCpuid(&cpu) ? cpu.eax & kSignatureMask : 0;
}

S3RE_FUNCTION(0x005c3970, Cpu_HasMmx);

// Whether the CPU has MMX, so that the benchmark may try the MMX copy. A quirk of the original, kept: a CPU whose second set of
// feature bits are exactly 1 counts as one without.
std::uint32_t Cpu_HasMmx() {
    Cpuid cpu{};  // all 0 when there is no cpuid
    std::uint32_t succeeded = ReadCpuid(&cpu) ? 1 : 0;
    const std::uint32_t ecxAfter = cpu.ecx;
    if (succeeded == ecxAfter) {
        g_cpuidUsable.get() = ecxAfter;
        return 0;
    }
    if ((cpu.edx & kMmxBit) == 0) {
        return 0;
    }
    return succeeded;
}

S3RE_FUNCTION(0x005c3810, Cpu_Detect);

// Identifies the CPU (signature, MMX, a name for Intel Pentium / Pentium Pro / Pentium II and some AMD models) before
// the copy benchmark.
std::uint32_t Cpu_Detect() {
    g_cpuSignature.get() = Cpu_GetSignature();
    g_cpuHasMmx.get() = Cpu_HasMmx();
    const std::uint32_t signature = g_cpuSignature.get();
    const std::uint32_t family = (signature >> 8) & 0xf;
    const std::uint32_t model = (signature >> 4) & 0xf;
    if (family == kFamilyPentium) {
        g_cpuIsPentium.get() = 1;
        g_cpuName.get() = texts::kCpuIntelPentium.c_str();
        return 0;
    }
    if (family == kFamilyPentiumPro) {
        if (model == kModelPentiumPro) {
            g_cpuIsPentiumPro.get() = 1;
            g_cpuName.get() = texts::kCpuIntelPentiumPro.c_str();
            return 0;
        }
        if (model == kModelPentiumII) {
            g_cpuIsPentiumII.get() = 1;
            g_cpuName.get() = texts::kCpuIntelPentiumII.c_str();
            return 0;
        }
    }
    switch (signature & kFamilyModelMask) {
    case kAmd486: g_cpuName.get() = texts::kCpuAmd486.c_str(); break;
    case kAmdK5Model0: g_cpuName.get() = texts::kCpuAmdK5Model0.c_str(); break;
    case kAmdK5Model1: g_cpuName.get() = texts::kCpuAmdK5Model1.c_str(); break;
    case kAmdK5Model2: g_cpuName.get() = texts::kCpuAmdK5Model2.c_str(); break;
    case kAmdK5Model3: g_cpuName.get() = texts::kCpuAmdK5Model3.c_str(); break;
    case kAmdK6: g_cpuName.get() = texts::kCpuAmdK6.c_str(); break;
    default: break;
    }
    return 0;
}

S3RE_FUNCTION(0x005c3a60, SurfaceCopy_CopyRectsMovs);

// Row by row (one of the benchmarked copies).
std::uint32_t SurfaceCopy_CopyRectsMovs(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                        std::int32_t dstPitch, std::int32_t bytesPerPixel, std::uint32_t count,
                                        const PixelRect* srcRects, const PixelRect* dstRects) {
    return CopyRects(srcBits, srcPitch, dstBits, dstPitch, bytesPerPixel, count, srcRects, dstRects, 0);
}

S3RE_FUNCTION(0x005c3d60, SurfaceCopy_CopyRectsFpu);

// With 16-byte blocks (the original moved them through the FPU, a fast copy on Pentium-era CPUs).
std::uint32_t SurfaceCopy_CopyRectsFpu(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                       std::int32_t dstPitch, std::int32_t bytesPerPixel, std::uint32_t count,
                                       const PixelRect* srcRects, const PixelRect* dstRects) {
    return CopyRects(srcBits, srcPitch, dstBits, dstPitch, bytesPerPixel, count, srcRects, dstRects, kFpuBlock);
}

S3RE_FUNCTION(0x005c3f00, SurfaceCopy_CopyRectsMmx);

// With 8-byte blocks (the original's MMX moves).
std::uint32_t SurfaceCopy_CopyRectsMmx(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                       std::int32_t dstPitch, std::int32_t bytesPerPixel, std::uint32_t count,
                                       const PixelRect* srcRects, const PixelRect* dstRects) {
    const std::uint32_t result =
        CopyRects(srcBits, srcPitch, dstBits, dstPitch, bytesPerPixel, count, srcRects, dstRects, kMmxBlock);
    return result;
}

S3RE_FUNCTION(0x005c3b40, SurfaceCopy_LockedCopy);

// Locks both surfaces, runs a row copy on their pixels and unlocks them again (also when the copy throws).
std::uint32_t SurfaceCopy_LockedCopy(framework::CSimpleSurface* src, framework::CSimpleSurface* dst,
                                     std::uint32_t count, const PixelRect* srcRects, const PixelRect* dstRects,
                                     CopyRectsFn rowCopy) {
    ddraw::SurfaceDesc dstDesc;
    LockWhole(dst, &dstDesc, 0);
    ProtectedCopy(src, dst, dstDesc, count, srcRects, dstRects, rowCopy);
    return UnlockChecked(dst, dstDesc.surface);
}

S3RE_FUNCTION(0x005c3a40, SurfaceCopy_Movs);

std::uint32_t SurfaceCopy_Movs(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                               const PixelRect* srcRects, const PixelRect* dstRects) {
    return SurfaceCopy_LockedCopy(src, dst, count, srcRects, dstRects, &SurfaceCopy_CopyRectsMovs);
}

S3RE_FUNCTION(0x005c3d40, SurfaceCopy_Fpu);

std::uint32_t SurfaceCopy_Fpu(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                              const PixelRect* srcRects, const PixelRect* dstRects) {
    return SurfaceCopy_LockedCopy(src, dst, count, srcRects, dstRects, &SurfaceCopy_CopyRectsFpu);
}

S3RE_FUNCTION(0x005c3ee0, SurfaceCopy_Mmx);

std::uint32_t SurfaceCopy_Mmx(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                              const PixelRect* srcRects, const PixelRect* dstRects) {
    return SurfaceCopy_LockedCopy(src, dst, count, srcRects, dstRects, &SurfaceCopy_CopyRectsMmx);
}

S3RE_FUNCTION(0x005c4070, SurfaceCopy_Blt);

// With DirectDraw's Blt (a plain copy, no tearing).
std::uint32_t SurfaceCopy_Blt(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                              const PixelRect* srcRects, const PixelRect* dstRects) {
    std::uint32_t result = 0;
    for (std::uint32_t i = 0; i != count; ++i) {
        ddraw::BltFx fx;
        std::memset(&fx, 0, sizeof(fx));
        fx.size = sizeof(fx);
        fx.ddfx = kBltFxNoTearing;
        fx.rop = kRopSourceCopy;
        result = dst->DDBlt(&dstRects[i], src, &srcRects[i], kBltFlags, &fx);
    }
    return result;
}

S3RE_FUNCTION(0x005c40f0, SurfaceCopy_BltFast);

// With DirectDraw's BltFast.
std::uint32_t SurfaceCopy_BltFast(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                                  const PixelRect* srcRects, const PixelRect* dstRects) {
    std::uint32_t result = 0;
    for (std::uint32_t i = 0; i != count; ++i) {
        result = dst->DDBltFast(static_cast<std::uint32_t>(dstRects[i].left),
                                static_cast<std::uint32_t>(dstRects[i].top), src, &srcRects[i], kBltFastWait);
    }
    return result;
}

S3RE_FUNCTION(0x005c4140, SurfaceCopy_MeasureTime);

// Times a copy routine on the common area of two surfaces (about 0.2 s or 50 runs) and gives the mean time per copy in
// seconds.
void SurfaceCopy_MeasureTime(framework::SurfaceCopyFn routine, framework::CSimpleSurface* src,
                             framework::CSimpleSurface* dst, double* out) {
    ddraw::SurfaceDesc srcDesc;
    ddraw::SurfaceDesc dstDesc;
    LockWhole(src, &srcDesc, kLockWait);
    UnlockChecked(src, nullptr);
    LockWhole(dst, &dstDesc, kLockWait);
    UnlockChecked(dst, nullptr);
    WaitUntilIdle(src);
    WaitUntilIdle(dst);
    PixelRect rect{0, 0, 0, 0};
    rect.bottom = static_cast<std::int32_t>(srcDesc.height < dstDesc.height ? srcDesc.height : dstDesc.height);
    rect.right = static_cast<std::int32_t>(srcDesc.width < dstDesc.width ? srcDesc.width : dstDesc.width);
    double seconds = 0.0;
    std::uint32_t calls = 0;
    std::int64_t frequency = 0;
    if (FineCounterRate(&frequency) != 0) {
        do {
            std::int64_t before = 0;
            std::int64_t after = 0;
            FineCounter(&before);
            routine(src, dst, 1, &rect, &rect);
            FineCounter(&after);
            ++calls;
            seconds = static_cast<double>(after - before) / static_cast<double>(frequency) + seconds;
        } while (!(seconds >= kMeasureSeconds) && calls < kMaxMeasureCalls);
    } else {
        do {
            const std::uint32_t before = MillisecondsSinceStart();
            routine(src, dst, 1, &rect, &rect);
            const std::uint32_t after = MillisecondsSinceStart();
            ++calls;
            seconds = static_cast<double>(after - before) * kSecondsPerTick + seconds;
        } while (!(seconds >= kMeasureSeconds) && calls < kMaxMeasureCalls);
    }
    *out = seconds / static_cast<double>(static_cast<std::int32_t>(calls));
}

S3RE_FUNCTION(0x005c3740, SurfaceCopy_SelectFastest);

// Picks the fastest way to copy between the drawer's surfaces on this machine by timing each.
framework::SurfaceCopyFn SurfaceCopy_SelectFastest(framework::CSimpleSurface* src, framework::CSimpleSurface* dst) {
    Cpu_Detect();
    const framework::SurfaceCopyFn routines[kRoutineCount] = {&SurfaceCopy_Movs, &SurfaceCopy_Fpu, &SurfaceCopy_Blt,
                                                              &SurfaceCopy_BltFast,
                                                              g_cpuHasMmx.get() != 0 ? &SurfaceCopy_Mmx : nullptr};
    double times[kRoutineCount];
    for (std::uint32_t i = 0; i != kRoutineCount; ++i) {
        if (routines[i] != nullptr) {
            SurfaceCopy_MeasureTime(routines[i], src, dst, &times[i]);
        } else {
            times[i] = 0.0;
        }
    }
    framework::SurfaceCopyFn chosen = nullptr;
    double best = 0.0;
    for (std::uint32_t i = 0; i != kRoutineCount; ++i) {
        if (routines[i] != nullptr && (chosen == nullptr || best > times[i])) {
            best = times[i];
            chosen = routines[i];
        }
    }
    return chosen != nullptr ? chosen : &SurfaceCopy_BltFast;
}

}  // namespace s3re::game
