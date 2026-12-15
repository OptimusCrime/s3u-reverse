// The surface copy benchmark of DirectX\Dsound.cpp (its code range; it is
// about DirectDraw surfaces): CPU detection, five ways to copy rectangles
// between two surfaces, a timing loop and the choice of the fastest.
// CDrawer::InitSurfaces calls SurfaceCopy_SelectFastest (0x42eb36,
// 0x42f288) and keeps the routine it returns.
//
// Cpu_GetSignature (0x005c3900): cpuid(1) EAX & 0x3fff inside
//   __try/__except(1); 0 when the instruction faults (a CPU without cpuid).
// Cpu_HasMmx (0x005c3970): cpuid(1) inside __try. Quirk kept: the success
//   flag (1, or 0 after a fault) is compared with ECX as it is afterwards,
//   which after cpuid holds cpuid's ECX feature bits (the compiler assumed
//   its `xor ecx, ecx` survived): when they are equal (a fault: 0 == 0, or
//   cpuid ECX == 1) g_cpuidUsable 0x7a12ac = that value and 0 is returned.
//   Otherwise, without the MMX bit (EDX bit 23) 0; with it, emms inside a
//   second __try: 1, or 0 when emms faults.
// Cpu_Detect (0x005c3810): g_cpuSignature 0x7e8c10 = Cpu_GetSignature,
//   g_cpuHasMmx 0x7e8c20 = Cpu_HasMmx; family 5: g_cpuIsPentium = 1, name
//   "Intel Pentium"; family 6 model 1 / 3: g_cpuIsPentiumPro /
//   g_cpuIsPentiumII = 1 and their names; otherwise the signature & 0xff0
//   picks an AMD name (0x400 "AMD 486/Am5x86"; the K5 / K6 values 0x500..
//   0x560 are family 5, which returned before, so those names are never
//   set). The name pointer g_cpuName 0x7a12b0 keeps "Unknown CPU" else.
//   EAX: leftovers (the only caller ignores it); ours 0.
// SurfaceCopy_CopyRectsMovs / CopyRectsFpu / CopyRectsMmx (0x005c3a60 /
//   0x5c3d60 / 0x5c3f00): fastcall (srcBits, srcPitch, dstBits, dstPitch,
//   bytesPerPixel, count, srcRects, dstRects) ret 0x18: per rectangle pair
//   (16 bytes each) the source rectangle's rows, (right - left) *
//   bytesPerPixel bytes each, go to the destination rectangle's top left
//   corner (the destination's right and bottom are not read; rows and the
//   row length are unsigned, as the original's counters). Movs: rep movsd
//   + rep movsb per row. Fpu / Mmx: rows shorter than 46 bytes the same;
//   longer rows a byte head up to 16-byte alignment of the first row's
//   destination (C's signed remainder; at most the row), then 16-byte
//   blocks through fild/fistp qword pairs (Fpu) or 8-byte blocks through
//   movq (Mmx), then a byte tail; the head, block and tail counts of the
//   first row are used for every row. Quirk kept: those loops are guarded
//   with jcxz, which tests CX only, so a block count that is a multiple of
//   65536 copies no blocks (the tail then follows the head directly; a head
//   or tail is always below 16). The integer loads and stores of the Fpu
//   copy are exact, so ours moves the same qwords (both loads of a block
//   before its stores, as fild/fild/fistp/fistp, so overlapping buffers
//   behave alike; the byte runs are rep movs too); Mmx ends with emms (also
//   for count 0). EAX: 0xffffffff for count 0, else 0.
// SurfaceCopy_LockedCopy (0x005c3b40): fastcall (src, dst CSurface*,
//   count, srcRects, dstRects, rowCopy) ret 0x10: CSurface::Lock(0, desc,
//   0) of dst, then of src; rowCopy(src bits, src pitch, dst bits, dst
//   pitch, dst bit count / 8, count, srcRects, dstRects); then
//   IDirectDrawSurface::Unlock(bits) of src and of dst, each checked by
//   CSurface::CheckResult(hr, "CSurface::DDUnlock") and repeated once when
//   that returns DDERR_SURFACELOST. try/catch(...) { unlock; throw; } around
//   the src part and the copy: ours through msvc6::CatchAllCleanUpRethrow
//   (the inner frames unwind first, then the unlock, then the same
//   exception goes on, as in the original; b2-part4, were SEH filters).
//   EAX = the last CheckResult's.
// SurfaceCopy_Movs / Fpu / Mmx (0x005c3a40 / 0x5c3d40 / 0x5c3ee0):
//   fastcall (src, dst, count, srcRects, dstRects) ret 0xc: LockedCopy with
//   the routine above. EAX = LockedCopy's.
// SurfaceCopy_Blt (0x005c4070): the same arguments; per pair
//   CSurface::DDBlt on dst (dstRect, src, srcRect, DDBLT_ROP | DDBLT_DDFX,
//   fx: a zeroed DDBLTFX with dwSize 100, dwDDFX DDBLTFX_NOTEARING, dwROP
//   SRCCOPY). EAX = the last DDBlt's (count 0: 0).
// SurfaceCopy_BltFast (0x005c40f0): per pair CSurface::DDBltFast on dst
//   (dstRect's left and top, src, srcRect, DDBLTFAST_WAIT). EAX likewise.
// SurfaceCopy_MeasureTime (0x005c4140): fastcall (routine, src, dst,
//   double* out) ret 8: locks (DDLOCK_WAIT) and unlocks src, then dst (the
//   unlocks as above, with a null rectangle), to read their sizes; Sleep(0)
//   then DDGetBltStatus(DDGBS_CANBLT) of src until it returns 0, the same
//   for dst; the rectangle (0, 0, smaller width, smaller height). With a
//   performance counter (QueryPerformanceFrequency) each call
//   routine(src, dst, 1, &rect, &rect) is timed by two
//   QueryPerformanceCounter reads (the 64-bit difference / the frequency,
//   as x87 fild/fdiv: exact while both stay below 2^53), else by two
//   GetTickCount reads (the 32-bit difference * 0.001); the sum of seconds
//   grows until it reaches 0.2 s (or NaN never does) or 50 calls; *out =
//   sum / calls. EAX = 0.
// SurfaceCopy_SelectFastest (0x005c3740): fastcall (src, dst): Cpu_Detect,
//   then MeasureTime for Movs, Fpu, Blt, BltFast and (only with MMX) Mmx,
//   in this order (a missing routine's time is 0.0); the first routine
//   and then every later one that is strictly faster is chosen (ties keep
//   the earlier; the x87 compare is false for NaN). EAX = the chosen
//   routine's address (BltFast if none, which can't happen).

#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/framework_layout.h"

#include <intrin.h>
#include <mmintrin.h>
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall DirectX_CSurface_DDBlt(framework::CSurface* self, void* /*edx*/, const RECT* dst, void* src,
                                                const RECT* srcRect, std::uint32_t flags,
                                                void* fx);  // graphics/directx_surface.cpp
std::uint32_t __fastcall DirectX_CSurface_DDBltFast(framework::CSurface* self, void* /*edx*/, std::uint32_t x, std::uint32_t y,
                                                    void* src, const RECT* srcRect,
                                                    std::uint32_t flags);  // graphics/directx_surface.cpp

// A RECT of the rectangle lists (shared with the tests).
struct SurfaceCopyRect {
    std::int32_t left, top, right, bottom;
};
static_assert(sizeof(SurfaceCopyRect) == 16);

namespace {

using CopyRect = SurfaceCopyRect;

#pragma pack(push, 1)
struct SurfaceCopyDesc {  // DDSURFACEDESC (0x6c bytes)
    std::uint32_t size;        // +0x00 dwSize
    std::uint8_t unk04[4];
    std::uint32_t height;      // +0x08 dwHeight
    std::uint32_t width;       // +0x0c dwWidth
    std::int32_t pitch;        // +0x10 lPitch
    std::uint8_t unk14[0x24 - 0x14];
    std::uint8_t* bits;        // +0x24 lpSurface
    std::uint8_t unk28[0x54 - 0x28];
    std::uint32_t bitCount;    // +0x54 ddpfPixelFormat.dwRGBBitCount
    std::uint8_t unk58[0x6c - 0x58];
};
struct SurfaceView {  // DirectX::CSurface
    std::uint8_t unk00[8];
    void* interface;  // +0x08 the IDirectDrawSurface
};
struct BltFx {  // DDBLTFX (100 bytes)
    std::uint32_t size;  // +0x00 dwSize
    std::uint32_t ddfx;  // +0x04 dwDDFX
    std::uint32_t rop;   // +0x08 dwROP
    std::uint8_t unk0c[100 - 0x0c];
};
#pragma pack(pop)
static_assert(offsetof(SurfaceCopyDesc, pitch) == 0x10);
static_assert(offsetof(SurfaceCopyDesc, bits) == 0x24);
static_assert(offsetof(SurfaceCopyDesc, bitCount) == 0x54);
static_assert(sizeof(SurfaceCopyDesc) == 0x6c);
static_assert(offsetof(SurfaceView, interface) == 8);
static_assert(sizeof(BltFx) == 100);

constexpr std::uintptr_t kCpuDetect = 0x005c3810;
constexpr std::uintptr_t kCpuGetSignature = 0x005c3900;
constexpr std::uintptr_t kCpuHasMmx = 0x005c3970;
S3RE_CODE_CONSTANT std::uintptr_t kCopyMovs = S3RE_CODE(0x005c3a40, SurfaceCopy_Movs);
S3RE_CODE_CONSTANT std::uintptr_t kCopyRectsMovs = S3RE_CODE(0x005c3a60, SurfaceCopy_CopyRectsMovs);
constexpr std::uintptr_t kLockedCopy = 0x005c3b40;
S3RE_CODE_CONSTANT std::uintptr_t kCopyFpu = S3RE_CODE(0x005c3d40, SurfaceCopy_Fpu);
S3RE_CODE_CONSTANT std::uintptr_t kCopyRectsFpu = S3RE_CODE(0x005c3d60, SurfaceCopy_CopyRectsFpu);
S3RE_CODE_CONSTANT std::uintptr_t kCopyMmx = S3RE_CODE(0x005c3ee0, SurfaceCopy_Mmx);
S3RE_CODE_CONSTANT std::uintptr_t kCopyRectsMmx = S3RE_CODE(0x005c3f00, SurfaceCopy_CopyRectsMmx);
S3RE_CODE_CONSTANT std::uintptr_t kCopyBlt = S3RE_CODE(0x005c4070, SurfaceCopy_Blt);
S3RE_CODE_CONSTANT std::uintptr_t kCopyBltFast = S3RE_CODE(0x005c40f0, SurfaceCopy_BltFast);
constexpr std::uintptr_t kMeasureTime = 0x005c4140;
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;     // CSurface::Lock(rect, desc, flags)
constexpr std::uintptr_t kSurfaceBlt = 0x005bf0c0;      // CSurface::DDBlt(dstRect, src, srcRect, flags, fx)
constexpr std::uintptr_t kSurfaceBltFast = 0x005bf130;  // CSurface::DDBltFast(x, y, src, srcRect, flags)
constexpr std::uintptr_t kGetBltStatus = 0x005bf1a0;    // CSimpleSurface::DDGetBltStatus(flags)
S3RE_CODE_CONSTANT std::uintptr_t kCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSurface_CheckResult);     // CSurface::CheckResult(hr, where)

constexpr std::uint32_t kCpuidFeatures = 1;          // cpuid leaf: signature and feature bits
constexpr std::uint32_t kSignatureMask = 0x3fff;
constexpr std::uint32_t kMmxBit = 1u << 23;          // cpuid(1) EDX: MMX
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

constexpr std::uint32_t kSurfaceLost = 0x887601c2;   // DDERR_SURFACELOST
constexpr std::uint32_t kUnlockSlot = 0x80 / 4;      // IDirectDrawSurface::Unlock
constexpr std::uint32_t kDescBytes = sizeof(SurfaceCopyDesc);
constexpr std::uint32_t kLockWait = 1;               // DDLOCK_WAIT
constexpr std::uint32_t kCanBlt = 1;                 // DDGBS_CANBLT
constexpr std::uint32_t kBltFlags = 0x20200;         // DDBLT_ROP | DDBLT_DDFX
constexpr std::uint32_t kBltFxNoTearing = 8;         // DDBLTFX_NOTEARING
constexpr std::uint32_t kRopSourceCopy = 0xcc0020;   // SRCCOPY (a raster operation code, raw-ok)
constexpr std::uint32_t kBltFastWait = 0x10;         // DDBLTFAST_WAIT
constexpr std::int32_t kShortRow = 46;               // rows below this many bytes: rep movs only
constexpr std::int32_t kAlignment = 16;
constexpr std::uint32_t kFpuBlock = 16;              // two fild/fistp qwords
constexpr std::uint32_t kMmxBlock = 8;               // one movq
constexpr std::uint32_t kRoutineCount = 5;
constexpr double kMeasureSeconds = 0.2;              // 0x65cfc0
constexpr std::uint32_t kMaxMeasureCalls = 50;
constexpr double kSecondsPerTick = 0.001;            // 0x65c5e8

using LockFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* rect, SurfaceCopyDesc* desc,
                                          std::uint32_t flags);
using CheckResultFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t hr, const char* where);
using UnlockFn = std::uint32_t(__stdcall*)(void* self, void* bits);
using GetBltStatusFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using BltFn = std::uint32_t(__fastcall*)(void* self, void* edx, const SurfaceCopyRect* dstRect, void* src,
                                         const SurfaceCopyRect* srcRect, std::uint32_t flags, BltFx* fx);
using BltFastFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::int32_t x, std::int32_t y, void* src,
                                             const SurfaceCopyRect* srcRect, std::uint32_t flags);

std::uint8_t* ByteAt(std::uint8_t* base, std::int32_t offset) { return base + offset; }

// IDirectDrawSurface::Unlock(bits), checked as "CSurface::DDUnlock";
// repeated once when the surface was lost.
std::uint32_t UnlockChecked(void* surface, void* bits) {
    auto* const view = static_cast<SurfaceView*>(surface);
    const auto check = reinterpret_cast<CheckResultFn>(kCheckResult);
    auto unlock = [&] {
        void* const object = view->interface;
        return (*static_cast<UnlockFn* const*>(object))[kUnlockSlot](object, bits);
    };
    std::uint32_t result = check(surface, nullptr, unlock(), texts::kDDUnlock.c_str());
    if (result == kSurfaceLost) {
        result = check(surface, nullptr, unlock(), texts::kDDUnlock.c_str());
    }
    return result;
}


void LockWhole(void* surface, SurfaceCopyDesc* desc, std::uint32_t flags) {
    std::memset(desc, 0, sizeof(*desc));
    desc->size = kDescBytes;
    S3RE_CALL_AS(kSurfaceLock, DirectX_CSurface_Lock, LockFn)(surface, nullptr, nullptr, desc, flags);
}

// rep movsd + rep movsb (forward, as the original; the intrinsics are the
// same instructions, so overlapping buffers behave alike).
void CopyBytes(std::uint8_t*& dst, const std::uint8_t*& src, std::uint32_t bytes) {
    __movsd(reinterpret_cast<unsigned long*>(dst), reinterpret_cast<const unsigned long*>(src), bytes >> 2);
    dst += bytes & ~3u;
    src += bytes & ~3u;
    __movsb(dst, src, bytes & 3);
    dst += bytes & 3;
    src += bytes & 3;
}

// rep movsb.
void CopyByteRun(std::uint8_t*& dst, const std::uint8_t*& src, std::uint32_t bytes) {
    __movsb(dst, src, bytes);
    dst += bytes;
    src += bytes;
}

// `count` blocks of 16 bytes (Fpu: two qwords loaded, then both stored) or
// 8 bytes (Mmx: one qword).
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
                 std::int32_t bytesPerPixel, const SurfaceCopyRect& srcRect, const SurfaceCopyRect& dstRect) {
    RectCopy copy;
    copy.src = ByteAt(srcBits, srcRect.top * srcPitch + srcRect.left * bytesPerPixel);
    copy.dst = ByteAt(dstBits, dstRect.top * dstPitch + dstRect.left * bytesPerPixel);
    copy.rowBytes = static_cast<std::uint32_t>((srcRect.right - srcRect.left) * bytesPerPixel);
    copy.rows = static_cast<std::uint32_t>(srcRect.bottom - srcRect.top);
    return copy;
}

// The rows of one pair with rep movs (0x5c3ad4.., 0x5c3e7f..).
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

// The rows of one pair as head, blocks of `block` bytes and tail
// (0x5c3dce.., 0x5c3f6e..). The loops test CX only (jcxz).
void CopyRowsBlocks(const RectCopy& copy, std::int32_t srcPitch, std::int32_t dstPitch, std::uint32_t block) {
    const auto rowBytes = static_cast<std::int32_t>(copy.rowBytes);
    const std::int32_t misalignment = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(copy.dst)) % kAlignment;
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

// The rectangle loop of the three row copies; block 0: rep movs only.
std::uint32_t CopyRects(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits, std::int32_t dstPitch,
                        std::int32_t bytesPerPixel, std::uint32_t count, const SurfaceCopyRect* srcRects,
                        const SurfaceCopyRect* dstRects, std::uint32_t block) {
    if (count == 0) {
        return 0xffffffffu;  // the decremented counter
    }
    for (std::uint32_t i = 0; i != count; ++i) {
        const RectCopy copy =
            StartOf(srcBits, srcPitch, dstBits, dstPitch, bytesPerPixel, srcRects[i], dstRects[i]);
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

using CopyRectsFn = std::uint32_t(__fastcall*)(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                               std::int32_t dstPitch, std::int32_t bytesPerPixel,
                                               std::uint32_t count, const SurfaceCopyRect* srcRects,
                                               const SurfaceCopyRect* dstRects);
using LockedCopyFn = std::uint32_t(__fastcall*)(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                                const SurfaceCopyRect* dstRects, std::uintptr_t rowCopy);

// 0x5c3bd4..0x5c3c0e: the source locked, the copy, the source unlocked.
void CopyWithSourceLocked(void* src, const SurfaceCopyDesc& dstDesc, std::uint32_t count, const SurfaceCopyRect* srcRects,
                          const SurfaceCopyRect* dstRects, std::uintptr_t rowCopy) {
    SurfaceCopyDesc srcDesc;
    LockWhole(src, &srcDesc, 0);
    std::uint8_t* const srcBits = srcDesc.bits;
    msvc6::CatchAllCleanUpRethrow(
        [&] {
            reinterpret_cast<CopyRectsFn>(rowCopy)(srcBits, srcDesc.pitch, dstDesc.bits, dstDesc.pitch,
                                                   static_cast<std::int32_t>(dstDesc.bitCount >> 3), count, srcRects,
                                                   dstRects);
        },
        [&] { UnlockChecked(src, srcBits); });
    UnlockChecked(src, srcBits);
}

void ProtectedCopy(void* src, void* dst, const SurfaceCopyDesc& dstDesc, std::uint32_t count,
                   const SurfaceCopyRect* srcRects, const SurfaceCopyRect* dstRects, std::uintptr_t rowCopy) {
    msvc6::CatchAllCleanUpRethrow([&] { CopyWithSourceLocked(src, dstDesc, count, srcRects, dstRects, rowCopy); },
                                  [&] { UnlockChecked(dst, dstDesc.bits); });
}

// Waits until the surface can blit again (0x5c4226..).
void WaitUntilIdle(void* surface) {
    do {
        g_importSleep.get()(0);
    } while (S3RE_CALL_AS(kGetBltStatus, DirectX_CSimpleSurface_DDGetBltStatus, GetBltStatusFn)(surface, nullptr,
                                                                                                kCanBlt) != 0);
}

}  // namespace

using CpuFn = std::uint32_t(__cdecl*)();
using CopyRoutineFn = std::uint32_t(__fastcall*)(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                                 const SurfaceCopyRect* dstRects);
using RowCopyFn = CopyRectsFn;
using LockedCopyHookFn = LockedCopyFn;
using MeasureTimeFn = std::uint32_t(__fastcall*)(std::uintptr_t routine, void* src, void* dst, double* out);
using SelectFastestFn = std::uintptr_t(__fastcall*)(void* src, void* dst);

std::uint32_t __cdecl Cpu_GetSignature();
std::uint32_t __cdecl Cpu_HasMmx();
std::uint32_t __cdecl Cpu_Detect();
std::uint32_t __fastcall SurfaceCopy_CopyRectsMovs(std::uint8_t* srcBits, std::int32_t srcPitch,
                                                   std::uint8_t* dstBits, std::int32_t dstPitch,
                                                   std::int32_t bytesPerPixel, std::uint32_t count,
                                                   const SurfaceCopyRect* srcRects, const SurfaceCopyRect* dstRects);
std::uint32_t __fastcall SurfaceCopy_CopyRectsFpu(std::uint8_t* srcBits, std::int32_t srcPitch,
                                                  std::uint8_t* dstBits, std::int32_t dstPitch,
                                                  std::int32_t bytesPerPixel, std::uint32_t count,
                                                  const SurfaceCopyRect* srcRects, const SurfaceCopyRect* dstRects);
std::uint32_t __fastcall SurfaceCopy_CopyRectsMmx(std::uint8_t* srcBits, std::int32_t srcPitch,
                                                  std::uint8_t* dstBits, std::int32_t dstPitch,
                                                  std::int32_t bytesPerPixel, std::uint32_t count,
                                                  const SurfaceCopyRect* srcRects, const SurfaceCopyRect* dstRects);
std::uint32_t __fastcall SurfaceCopy_LockedCopy(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                                const SurfaceCopyRect* dstRects, std::uintptr_t rowCopy);
std::uint32_t __fastcall SurfaceCopy_Movs(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                          const SurfaceCopyRect* dstRects);
std::uint32_t __fastcall SurfaceCopy_Fpu(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                         const SurfaceCopyRect* dstRects);
std::uint32_t __fastcall SurfaceCopy_Mmx(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                         const SurfaceCopyRect* dstRects);
std::uint32_t __fastcall SurfaceCopy_Blt(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                         const SurfaceCopyRect* dstRects);
std::uint32_t __fastcall SurfaceCopy_BltFast(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                             const SurfaceCopyRect* dstRects);
std::uint32_t __fastcall SurfaceCopy_MeasureTime(std::uintptr_t routine, void* src, void* dst, double* out);
std::uintptr_t __fastcall SurfaceCopy_SelectFastest(void* src, void* dst);

S3RE_HOOK(0x005c3900, Cpu_GetSignature, CpuFn, Original_Cpu_GetSignature, Cpu_GetSignature);

// Purpose: the CPU's family / model / stepping (0 without cpuid), for the
// CPU name and the copy benchmark.
std::uint32_t __cdecl Cpu_GetSignature() {
    std::uint32_t signature = 0;
    __try {
        int registers[4];
        __cpuid(registers, kCpuidFeatures);
        signature = static_cast<std::uint32_t>(registers[0]) & kSignatureMask;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        signature = 0;
    }
    return signature;
}

S3RE_HOOK(0x005c3970, Cpu_HasMmx, CpuFn, Original_Cpu_HasMmx, Cpu_HasMmx);

// Purpose: whether the CPU has MMX (and emms runs), so that the benchmark
// may try the MMX copy.
std::uint32_t __cdecl Cpu_HasMmx() {
    std::uint32_t succeeded = 1;
    std::uint32_t ecxAfter = 0;  // ECX after the cpuid block: cpuid's ECX, or 0 after a fault
    std::uint32_t features = 0;
    __try {
        int registers[4];
        __cpuid(registers, kCpuidFeatures);
        features = static_cast<std::uint32_t>(registers[3]);
        ecxAfter = static_cast<std::uint32_t>(registers[2]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ecxAfter = 0;
        succeeded = 0;
    }
    if (succeeded == ecxAfter) {
        g_cpuidUsable.get() = ecxAfter;
        return 0;
    }
    if ((features & kMmxBit) == 0) {
        return 0;
    }
    __try {
        _mm_empty();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        succeeded = 0;
    }
    return succeeded;
}

S3RE_HOOK(0x005c3810, Cpu_Detect, CpuFn, Original_Cpu_Detect, Cpu_Detect);

// Purpose: identifies the CPU (signature, MMX, a name for Intel Pentium /
// Pentium Pro / Pentium II and some AMD models) before the copy benchmark.
std::uint32_t __cdecl Cpu_Detect() {
    g_cpuSignature.get() = S3RE_CALL_AS(kCpuGetSignature, Cpu_GetSignature, CpuFn)();
    g_cpuHasMmx.get() = S3RE_CALL_AS(kCpuHasMmx, Cpu_HasMmx, CpuFn)();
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

S3RE_HOOK(0x005c3a60, SurfaceCopy_CopyRectsMovs, RowCopyFn, Original_SurfaceCopy_CopyRectsMovs,
          SurfaceCopy_CopyRectsMovs);

// Purpose: copies rectangles between two locked surfaces row by row with
// rep movs (one of the benchmarked copies).
std::uint32_t __fastcall SurfaceCopy_CopyRectsMovs(std::uint8_t* srcBits, std::int32_t srcPitch,
                                                   std::uint8_t* dstBits, std::int32_t dstPitch,
                                                   std::int32_t bytesPerPixel, std::uint32_t count,
                                                   const SurfaceCopyRect* srcRects, const SurfaceCopyRect* dstRects) {
    return CopyRects(srcBits, srcPitch, dstBits, dstPitch, bytesPerPixel, count, srcRects, dstRects, 0);
}

S3RE_HOOK(0x005c3d60, SurfaceCopy_CopyRectsFpu, RowCopyFn, Original_SurfaceCopy_CopyRectsFpu,
          SurfaceCopy_CopyRectsFpu);

// Purpose: the same copy with 16-byte blocks through the FPU's 64-bit
// integer loads and stores (a fast copy on Pentium-era CPUs).
std::uint32_t __fastcall SurfaceCopy_CopyRectsFpu(std::uint8_t* srcBits, std::int32_t srcPitch,
                                                  std::uint8_t* dstBits, std::int32_t dstPitch,
                                                  std::int32_t bytesPerPixel, std::uint32_t count,
                                                  const SurfaceCopyRect* srcRects, const SurfaceCopyRect* dstRects) {
    return CopyRects(srcBits, srcPitch, dstBits, dstPitch, bytesPerPixel, count, srcRects, dstRects, kFpuBlock);
}

S3RE_HOOK(0x005c3f00, SurfaceCopy_CopyRectsMmx, RowCopyFn, Original_SurfaceCopy_CopyRectsMmx,
          SurfaceCopy_CopyRectsMmx);

// Purpose: the same copy with 8-byte MMX moves.
std::uint32_t __fastcall SurfaceCopy_CopyRectsMmx(std::uint8_t* srcBits, std::int32_t srcPitch,
                                                  std::uint8_t* dstBits, std::int32_t dstPitch,
                                                  std::int32_t bytesPerPixel, std::uint32_t count,
                                                  const SurfaceCopyRect* srcRects, const SurfaceCopyRect* dstRects) {
    const std::uint32_t result =
        CopyRects(srcBits, srcPitch, dstBits, dstPitch, bytesPerPixel, count, srcRects, dstRects, kMmxBlock);
    _mm_empty();
    return result;
}

S3RE_HOOK(0x005c3b40, SurfaceCopy_LockedCopy, LockedCopyHookFn, Original_SurfaceCopy_LockedCopy,
          SurfaceCopy_LockedCopy);

// Purpose: locks both surfaces, runs a row copy on their pixels and
// unlocks them again (also when the copy throws).
std::uint32_t __fastcall SurfaceCopy_LockedCopy(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                                const SurfaceCopyRect* dstRects, std::uintptr_t rowCopy) {
    SurfaceCopyDesc dstDesc;
    LockWhole(dst, &dstDesc, 0);
    ProtectedCopy(src, dst, dstDesc, count, srcRects, dstRects, rowCopy);
    return UnlockChecked(dst, dstDesc.bits);
}

S3RE_HOOK(0x005c3a40, SurfaceCopy_Movs, CopyRoutineFn, Original_SurfaceCopy_Movs, SurfaceCopy_Movs);

// Purpose: copies rectangles from one surface to another with rep movs.
std::uint32_t __fastcall SurfaceCopy_Movs(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                          const SurfaceCopyRect* dstRects) {
    return S3RE_CALL_AS(kLockedCopy, SurfaceCopy_LockedCopy, LockedCopyFn)(src, dst, count, srcRects, dstRects,
                                                                           kCopyRectsMovs);
}

S3RE_HOOK(0x005c3d40, SurfaceCopy_Fpu, CopyRoutineFn, Original_SurfaceCopy_Fpu, SurfaceCopy_Fpu);

// Purpose: copies rectangles from one surface to another through the FPU.
std::uint32_t __fastcall SurfaceCopy_Fpu(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                         const SurfaceCopyRect* dstRects) {
    return S3RE_CALL_AS(kLockedCopy, SurfaceCopy_LockedCopy, LockedCopyFn)(src, dst, count, srcRects, dstRects,
                                                                           kCopyRectsFpu);
}

S3RE_HOOK(0x005c3ee0, SurfaceCopy_Mmx, CopyRoutineFn, Original_SurfaceCopy_Mmx, SurfaceCopy_Mmx);

// Purpose: copies rectangles from one surface to another with MMX.
std::uint32_t __fastcall SurfaceCopy_Mmx(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                         const SurfaceCopyRect* dstRects) {
    return S3RE_CALL_AS(kLockedCopy, SurfaceCopy_LockedCopy, LockedCopyFn)(src, dst, count, srcRects, dstRects,
                                                                           kCopyRectsMmx);
}

S3RE_HOOK(0x005c4070, SurfaceCopy_Blt, CopyRoutineFn, Original_SurfaceCopy_Blt, SurfaceCopy_Blt);

// Purpose: copies rectangles from one surface to another with DirectDraw's
// Blt (SRCCOPY, no tearing).
std::uint32_t __fastcall SurfaceCopy_Blt(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                         const SurfaceCopyRect* dstRects) {
    std::uint32_t result = 0;
    for (std::uint32_t i = 0; i != count; ++i) {
        BltFx fx;
        std::memset(&fx, 0, sizeof(fx));
        fx.size = sizeof(BltFx);
        fx.ddfx = kBltFxNoTearing;
        fx.rop = kRopSourceCopy;
        result = S3RE_CALL_AS(kSurfaceBlt, DirectX_CSurface_DDBlt, BltFn)(dst, nullptr, &dstRects[i], src, &srcRects[i],
                                                                          kBltFlags, &fx);
    }
    return result;
}

S3RE_HOOK(0x005c40f0, SurfaceCopy_BltFast, CopyRoutineFn, Original_SurfaceCopy_BltFast,
          SurfaceCopy_BltFast);

// Purpose: copies rectangles from one surface to another with DirectDraw's
// BltFast.
std::uint32_t __fastcall SurfaceCopy_BltFast(void* src, void* dst, std::uint32_t count, const SurfaceCopyRect* srcRects,
                                             const SurfaceCopyRect* dstRects) {
    std::uint32_t result = 0;
    for (std::uint32_t i = 0; i != count; ++i) {
        result = S3RE_CALL_AS(kSurfaceBltFast, DirectX_CSurface_DDBltFast, BltFastFn)(
            dst, nullptr, dstRects[i].left, dstRects[i].top, src, &srcRects[i], kBltFastWait);
    }
    return result;
}

S3RE_HOOK(0x005c4140, SurfaceCopy_MeasureTime, MeasureTimeFn, Original_SurfaceCopy_MeasureTime,
          SurfaceCopy_MeasureTime);

// Purpose: times a copy routine on the common area of two surfaces (about
// 0.2 s or 50 runs) and gives the mean time per copy in seconds.
std::uint32_t __fastcall SurfaceCopy_MeasureTime(std::uintptr_t routine, void* src, void* dst, double* out) {
    SurfaceCopyDesc srcDesc;
    SurfaceCopyDesc dstDesc;
    LockWhole(src, &srcDesc, kLockWait);
    UnlockChecked(src, nullptr);
    LockWhole(dst, &dstDesc, kLockWait);
    UnlockChecked(dst, nullptr);
    WaitUntilIdle(src);
    WaitUntilIdle(dst);
    SurfaceCopyRect rect{0, 0, 0, 0};
    rect.bottom = static_cast<std::int32_t>(srcDesc.height < dstDesc.height ? srcDesc.height : dstDesc.height);
    rect.right = static_cast<std::int32_t>(srcDesc.width < dstDesc.width ? srcDesc.width : dstDesc.width);
    const auto copy = reinterpret_cast<CopyRoutineFn>(routine);
    double seconds = 0.0;
    std::uint32_t calls = 0;
    std::int64_t frequency = 0;
    if (g_importQueryPerformanceFrequency.get()(&frequency) != 0) {
        do {
            std::int64_t before = 0;
            std::int64_t after = 0;
            g_importQueryPerformanceCounter.get()(&before);
            copy(src, dst, 1, &rect, &rect);
            g_importQueryPerformanceCounter.get()(&after);
            ++calls;
            seconds = static_cast<double>(after - before) / static_cast<double>(frequency) + seconds;
        } while (!(seconds >= kMeasureSeconds) && calls < kMaxMeasureCalls);
    } else {
        do {
            const std::uint32_t before = g_importGetTickCount.get()();
            copy(src, dst, 1, &rect, &rect);
            const std::uint32_t after = g_importGetTickCount.get()();
            ++calls;
            seconds = static_cast<double>(after - before) * kSecondsPerTick + seconds;
        } while (!(seconds >= kMeasureSeconds) && calls < kMaxMeasureCalls);
    }
    *out = seconds / static_cast<double>(static_cast<std::int32_t>(calls));
    return 0;
}

S3RE_HOOK(0x005c3740, SurfaceCopy_SelectFastest, SelectFastestFn, Original_SurfaceCopy_SelectFastest,
          SurfaceCopy_SelectFastest);

// Purpose: picks the fastest way to copy between the drawer's surfaces on
// this machine (rep movs, FPU, MMX, Blt or BltFast) by timing each.
std::uintptr_t __fastcall SurfaceCopy_SelectFastest(void* src, void* dst) {
    S3RE_CALL_AS(kCpuDetect, Cpu_Detect, CpuFn)();
    const std::uintptr_t routines[kRoutineCount] = {kCopyMovs, kCopyFpu, kCopyBlt, kCopyBltFast,
                                                    g_cpuHasMmx.get() != 0 ? kCopyMmx : 0};
    double times[kRoutineCount];
    for (std::uint32_t i = 0; i != kRoutineCount; ++i) {
        if (routines[i] != 0) {
            S3RE_CALL_AS(kMeasureTime, SurfaceCopy_MeasureTime, MeasureTimeFn)(routines[i], src, dst, &times[i]);
        } else {
            times[i] = 0.0;
        }
    }
    std::uintptr_t chosen = 0;
    double best = 0.0;
    for (std::uint32_t i = 0; i != kRoutineCount; ++i) {
        if (routines[i] != 0 && (chosen == 0 || best > times[i])) {
            best = times[i];
            chosen = routines[i];
        }
    }
    return chosen != 0 ? chosen : kCopyBltFast;
}

}  // namespace s3re::game
