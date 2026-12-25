// Differential tests of directx_surface_copy.cpp.
//
// SurfaceCopy_RowCopies_MatchOriginal: the three row copies on random
// rectangles in two heap buffers (sometimes one buffer, overlapping),
// original (through its trampoline) against ours; compared: both buffers
// and EAX.
// SurfaceCopy_LockedCopy_MatchOriginal: LockedCopy on two fake surfaces
// (CSurface views whose IDirectDrawSurface fakes log Lock / Unlock) with a
// fake row copy that logs its arguments and in some cases throws a game
// C++ exception (Win32::ThrowWin32Error 0x610de0), caught here with SEH:
// the catch (...) handlers (original) and SEH filters (ours) must unlock
// the same surfaces in the same order. Compared: the log and whether the
// exception came out.
// SurfaceCopy_Cpu_MatchOriginal: Cpu_GetSignature / HasMmx / Detect on this
// machine's CPU from random CPU globals (the emulator spec varies cpuid).
// SurfaceCopy_Routines_MatchOriginal: the five copy routines on fake
// surfaces (Lock / Unlock / Blt / BltFast fakes log; the pixels compared).
// SurfaceCopy_MeasureTime_MatchOriginal: fake clocks (QueryPerformance*,
// GetTickCount, Sleep through their import slots), a logging routine.
// SurfaceCopy_SelectFastest_MatchOriginal: Cpu_Detect and MeasureTime are
// stubs giving the MMX flag and the times (ties, NaN, negative).

#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/surface_copy.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/unwind_marker.h"

#include <intrin.h>
#include <windows.h>

#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

using CopyRect = PixelRect;
using RowCopyTestFn = std::uint32_t(__fastcall*)(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                                 std::int32_t dstPitch, std::int32_t bytesPerPixel,
                                                 std::uint32_t count, const CopyRect* srcRects,
                                                 const CopyRect* dstRects);
using LockedCopyTestFn = std::uint32_t(__fastcall*)(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count,
                                                    const CopyRect* srcRects, const CopyRect* dstRects,
                                                    RowCopyTestFn rowCopy);

std::uint32_t __fastcall SurfaceCopy_CopyRectsMovs(std::uint8_t*, std::int32_t, std::uint8_t*, std::int32_t,
                                                   std::int32_t, std::uint32_t, const CopyRect*, const CopyRect*);
std::uint32_t __fastcall SurfaceCopy_CopyRectsFpu(std::uint8_t*, std::int32_t, std::uint8_t*, std::int32_t,
                                                  std::int32_t, std::uint32_t, const CopyRect*, const CopyRect*);
std::uint32_t __fastcall SurfaceCopy_CopyRectsMmx(std::uint8_t*, std::int32_t, std::uint8_t*, std::int32_t,
                                                  std::int32_t, std::uint32_t, const CopyRect*, const CopyRect*);
using CopyRectsFn = decltype(&SurfaceCopy_CopyRectsMovs);
std::uint32_t __fastcall SurfaceCopy_LockedCopy(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count, const CopyRect* srcRects,
                                                const CopyRect* dstRects, CopyRectsFn rowCopy);
extern RowCopyTestFn Original_SurfaceCopy_CopyRectsMovs;
extern RowCopyTestFn Original_SurfaceCopy_CopyRectsFpu;
extern RowCopyTestFn Original_SurfaceCopy_CopyRectsMmx;
extern LockedCopyTestFn Original_SurfaceCopy_LockedCopy;

namespace {

constexpr std::uint32_t kBufferBytes = 0x8000;
constexpr std::uint32_t kRects = 3;

struct Rect {
    std::int32_t left, top, right, bottom;
};

struct RowCase {
    std::vector<std::uint8_t> a, b;
    Rect src[kRects], dst[kRects];
    std::uint32_t srcOffset, dstOffset, count, bpp;
    std::int32_t srcPitch, dstPitch;
    bool sameBuffer;
};

struct RowOutcome {
    std::uint32_t eax;
    std::vector<std::uint8_t> a, b;
};

RowOutcome RunRows(RowCopyTestFn f, RowCase c) {
    std::uint8_t* const srcBase = c.a.data();
    std::uint8_t* const dstBase = c.sameBuffer ? c.a.data() : c.b.data();
    RowOutcome out;
    out.eax = f(srcBase + c.srcOffset, c.srcPitch, dstBase + c.dstOffset, c.dstPitch,
                static_cast<std::int32_t>(c.bpp), c.count, reinterpret_cast<const CopyRect*>(c.src),
                reinterpret_cast<const CopyRect*>(c.dst));
    out.a = c.a;
    out.b = c.b;
    return out;
}

int CompareRows(test::Context& ctx, RowCopyTestFn movs, RowCopyTestFn fpu, RowCopyTestFn mmx, int cases) {
    const RowCopyTestFn originals[3] = {Original_SurfaceCopy_CopyRectsMovs, Original_SurfaceCopy_CopyRectsFpu,
                                        Original_SurfaceCopy_CopyRectsMmx};
    const RowCopyTestFn candidates[3] = {movs, fpu, mmx};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        RowCase c;
        c.a.resize(kBufferBytes);
        c.b.resize(kBufferBytes);
        rng.Fill(c.a.data(), c.a.size());
        rng.Fill(c.b.data(), c.b.size());
        c.bpp = 1 + rng.Below(4);
        c.count = rng.Below(kRects + 1);
        static const std::int32_t kPitches[] = {64, 96, 128, 200, 256, 512, -128, -256};
        c.srcPitch = kPitches[rng.Below(8)];
        c.dstPitch = kPitches[rng.Below(8)];
        c.sameBuffer = rng.Chance(1, 6);
        c.srcOffset = 0x3000 + rng.Below(16);
        c.dstOffset = c.sameBuffer ? c.srcOffset + rng.Below(49) - 24 : 0x3000 + rng.Below(16);
        for (std::uint32_t k = 0; k < kRects; ++k) {
            const std::int32_t left = static_cast<std::int32_t>(rng.Below(41));
            const std::int32_t top = static_cast<std::int32_t>(rng.Below(11));
            c.src[k] = {left, top, left + static_cast<std::int32_t>(rng.Below(101)),
                        top + static_cast<std::int32_t>(rng.Below(7))};
            c.dst[k] = {static_cast<std::int32_t>(rng.Below(41)), static_cast<std::int32_t>(rng.Below(11)),
                        static_cast<std::int32_t>(rng.Next32()), static_cast<std::int32_t>(rng.Next32())};
        }
        const std::uint32_t which = rng.Below(3);
        const RowOutcome expected = RunRows(originals[which], c);
        const RowOutcome actual = RunRows(candidates[which], c);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(expected.a == actual.a) && same;
        same = S3RE_EXPECT(expected.b == actual.b) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: routine %u count %u bpp %u", i, which, c.count, c.bpp);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the FPU copy without its quirk-free head (whole rows by memmove).
std::uint32_t __fastcall WrongFpu(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                  std::int32_t dstPitch, std::int32_t bpp, std::uint32_t count, const CopyRect* s,
                                  const CopyRect* d) {
    const auto* src = reinterpret_cast<const Rect*>(s);
    const auto* dst = reinterpret_cast<const Rect*>(d);
    for (std::uint32_t k = 0; k < count; ++k) {
        for (std::int32_t row = 0; row < src[k].bottom - src[k].top; ++row) {
            std::memmove(dstBits + (dst[k].top + row) * dstPitch + dst[k].left * bpp,
                         srcBits + (src[k].top + row) * srcPitch + src[k].left * bpp,
                         static_cast<std::size_t>((src[k].right - src[k].left) * bpp));
        }
    }
    return count == 0 ? 0xffffffffu : 0;
}

// --- LockedCopy with fake surfaces ------------------------------------------

std::vector<std::uint32_t>* g_copyLog = nullptr;
bool g_throwInCopy = false;
std::uint8_t g_pixels[2][0x100];

struct FakeIface {
    void* const* vtable;
    std::uint32_t index;
};

std::uint32_t __stdcall FakeLock(FakeIface* self, void* rect, std::uint8_t* desc, std::uint32_t flags, void* event) {
    g_copyLog->insert(g_copyLog->end(), {1, self->index, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(rect)),
                                         flags, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(event))});
    std::uint8_t* const bits = g_pixels[self->index];
    const std::int32_t pitch = 16 + 16 * static_cast<std::int32_t>(self->index);
    const std::uint32_t bitCount = 16 + 8 * self->index;
    std::memcpy(desc + 0x24, &bits, 4);
    std::memcpy(desc + 0x10, &pitch, 4);
    std::memcpy(desc + 0x54, &bitCount, 4);
    return 0;
}

std::uint32_t __stdcall FakeUnlock(FakeIface* self, void* bits) {
    g_copyLog->insert(g_copyLog->end(),
                      {2, self->index, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(bits) -
                                                                  reinterpret_cast<std::uintptr_t>(g_pixels))});
    return 0;
}

std::uint32_t __fastcall FakeRowCopy(std::uint8_t* srcBits, std::int32_t srcPitch, std::uint8_t* dstBits,
                                     std::int32_t dstPitch, std::int32_t bpp, std::uint32_t count, const CopyRect* s,
                                     const CopyRect* d) {
    const auto offset = [](const void* p) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p) -
                                          reinterpret_cast<std::uintptr_t>(g_pixels));
    };
    g_copyLog->insert(g_copyLog->end(), {3, offset(srcBits), static_cast<std::uint32_t>(srcPitch), offset(dstBits),
                                         static_cast<std::uint32_t>(dstPitch), static_cast<std::uint32_t>(bpp), count,
                                         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(s)),
                                         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(d))});
    if (g_throwInCopy) {
        static const msvc6::String location{};
        // From a frame whose unwinding is logged: both unlocks must follow it.
        test::ThrowUnwinding(
            [] { S3RE_CALL(0x00610de0, Win32_ThrowWin32Error)("test", "test", 1, 5, &location); },
            [] { g_copyLog->push_back(9); });
    }
    return 0x1234;
}

struct FakeSurfaces {
    void* vtable[0x84 / 4] = {};
    FakeIface ifaces[2];
    msvc6::ObjectBytes<framework::CSimpleSurface> surfaces[2] = {};
    FakeSurfaces() {
        vtable[0x64 / 4] = reinterpret_cast<void*>(&FakeLock);
        vtable[0x80 / 4] = reinterpret_cast<void*>(&FakeUnlock);
        for (std::uint32_t k = 0; k < 2; ++k) {
            ifaces[k] = {vtable, k};
            void* const iface = &ifaces[k];
            std::memcpy(&surfaces[k]->surface, &iface, 4);
            surfaces[k]->version = 1;
        }
    }
};

struct LockedOutcome {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<std::uint32_t> log;
};

int CatchGameException(unsigned code) { return code == 0xE06D7363 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH; }

bool CallLocked(LockedCopyTestFn f, FakeSurfaces& fakes, std::uint32_t count, std::uint32_t* eax) {
    __try {
        *eax = f(fakes.surfaces[0].get(), fakes.surfaces[1].get(), count, reinterpret_cast<const CopyRect*>(0x5ec00010),
                 reinterpret_cast<const CopyRect*>(0x5ec00020), &FakeRowCopy);
        return false;
    } __except (CatchGameException(GetExceptionCode())) {
        return true;
    }
}

LockedOutcome RunLocked(LockedCopyTestFn f, std::uint32_t count, bool throws) {
    LockedOutcome out;
    FakeSurfaces fakes;
    g_copyLog = &out.log;
    g_throwInCopy = throws;
    out.threw = CallLocked(f, fakes, count, &out.eax);
    g_copyLog = nullptr;
    return out;
}

int g_lockedThrows = 0;  // cases in which the exception came out with both surfaces unlocked

int CompareLocked(test::Context& ctx, LockedCopyTestFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint32_t count = rng.Below(4);
        const bool throws = rng.Chance(1, 2);
        const LockedOutcome expected = RunLocked(Original_SurfaceCopy_LockedCopy, count, throws);
        const LockedOutcome actual = RunLocked(candidate, count, throws);
        bool same = S3RE_EXPECT_EQ(expected.threw, actual.threw);
        if (!throws) {
            same = S3RE_EXPECT_EQ(expected.eax, actual.eax) && same;
        }
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        if (expected.threw && expected.log.size() >= 3 && expected.log[expected.log.size() - 3] == 2 &&
            expected.log[expected.log.size() - 3 + 1] == 1) {
            ++g_lockedThrows;  // ...the last unlock was of the destination (interface 1)
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: count %u throws %d", i, count, throws ? 1 : 0);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the destination is not unlocked when the copy throws.
std::uint32_t __fastcall WrongLockedCopy(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count, const CopyRect* srcRects,
                                         const CopyRect* dstRects, CopyRectsFn rowCopy) {
    if (g_throwInCopy) {
        // run the copy without any unlock on the way out
        ddraw::SurfaceDesc desc{};
        dst->Lock(nullptr, &desc, 0);
        desc = {};
        src->Lock(nullptr, &desc, 0);
        return reinterpret_cast<RowCopyTestFn>(rowCopy)(nullptr, 0, nullptr, 0, 0, count, srcRects, dstRects);
    }
    return SurfaceCopy_LockedCopy(src, dst, count, srcRects, dstRects, rowCopy);
}

}  // namespace

S3RE_TEST(SurfaceCopy_RowCopies_MatchOriginal) {
    CompareRows(ctx, &SurfaceCopy_CopyRectsMovs, &SurfaceCopy_CopyRectsFpu, &SurfaceCopy_CopyRectsMmx, 3000);
}

S3RE_TEST(SurfaceCopy_RowCopies_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareRows(probe, &SurfaceCopy_CopyRectsMovs, &WrongFpu, &SurfaceCopy_CopyRectsMmx, 600) > 0);
}

S3RE_TEST(SurfaceCopy_LockedCopy_MatchOriginal) {
    g_lockedThrows = 0;
    CompareLocked(ctx, &SurfaceCopy_LockedCopy, 400);
    S3RE_EXPECT(g_lockedThrows > 0);  // the catch (...) handlers ran
}

S3RE_TEST(SurfaceCopy_LockedCopy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareLocked(probe, &WrongLockedCopy, 100) > 0);
}

// --- The CPU detection on this machine's CPU -------------------------------

using CpuTestFn = std::uint32_t(__cdecl*)();
std::uint32_t __cdecl Cpu_GetSignature();
std::uint32_t __cdecl Cpu_HasMmx();
std::uint32_t __cdecl Cpu_Detect();
extern CpuTestFn Original_Cpu_GetSignature;
extern CpuTestFn Original_Cpu_HasMmx;
extern decltype(&Cpu_Detect) Original_Cpu_Detect;

namespace {

// The CPU globals (g_cpuSignature .. g_cpuHasMmx 0x7e8c10..0x7e8c20,
// g_cpuidUsable 0x7a12ac, g_cpuName 0x7a12b0) after a call, from a given
// start; restored afterwards.
struct CpuOutcome {
    std::uint32_t eax = 0;
    std::uint32_t globals[7] = {};
};

CpuOutcome RunCpu(CpuTestFn f, const std::uint32_t start[7], bool compareEax) {
    std::uint32_t saved[7] = {g_cpuSignature.get(), g_cpuIsPentium.get(), g_cpuIsPentiumPro.get(),
                              g_cpuIsPentiumII.get(), g_cpuHasMmx.get(), g_cpuidUsable.get(),
                              static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_cpuName.get()))};
    auto set = [](const std::uint32_t v[7]) {
        g_cpuSignature.get() = v[0];
        g_cpuIsPentium.get() = v[1];
        g_cpuIsPentiumPro.get() = v[2];
        g_cpuIsPentiumII.get() = v[3];
        g_cpuHasMmx.get() = v[4];
        g_cpuidUsable.get() = v[5];
        g_cpuName.get() = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(v[6]));
    };
    set(start);
    CpuOutcome out;
    const std::uint32_t eax = f();
    out.eax = compareEax ? eax : 0;
    out.globals[0] = g_cpuSignature.get();
    out.globals[1] = g_cpuIsPentium.get();
    out.globals[2] = g_cpuIsPentiumPro.get();
    out.globals[3] = g_cpuIsPentiumII.get();
    out.globals[4] = g_cpuHasMmx.get();
    out.globals[5] = g_cpuidUsable.get();
    out.globals[6] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_cpuName.get()));
    set(saved);
    return out;
}

int CompareCpu(test::Context& ctx, CpuTestFn signature, CpuTestFn mmx, CpuTestFn detect, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::uint32_t start[7];
        for (std::uint32_t& v : start) {
            v = rng.Next32();
        }
        const CpuTestFn originals[3] = {test::AnyFunction(Original_Cpu_GetSignature), test::AnyFunction(Original_Cpu_HasMmx), test::AnyFunction(Original_Cpu_Detect)};
        const CpuTestFn ours[3] = {signature, mmx, detect};
        const std::uint32_t which = static_cast<std::uint32_t>(i % 3);
        const CpuOutcome expected = RunCpu(originals[which], start, which != 2);
        const CpuOutcome actual = RunCpu(ours[which], start, which != 2);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(std::memcmp(expected.globals, actual.globals, sizeof(expected.globals)) == 0) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: function %u", i, which);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the signature without the mask.
std::uint32_t __cdecl WrongSignature() {
    int registers[4];
    __cpuid(registers, 1);
    return static_cast<std::uint32_t>(registers[0]) | 0x10000000u;
}

}  // namespace

S3RE_TEST(SurfaceCopy_Cpu_MatchOriginal) {
    CompareCpu(ctx, &Cpu_GetSignature, &Cpu_HasMmx, test::AnyFunction(&Cpu_Detect), 60);
}

S3RE_TEST(SurfaceCopy_Cpu_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareCpu(probe, test::AnyFunction(&WrongSignature), &Cpu_HasMmx, test::AnyFunction(&Cpu_Detect), 6) > 0);
}

// --- The five copy routines and the timing on fake surfaces ----------------

using CopyRoutineTestFn = std::uint32_t(__fastcall*)(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count, const CopyRect* srcRects,
                                                     const CopyRect* dstRects);
using MeasureTimeTestFn = std::uint32_t(__fastcall*)(framework::SurfaceCopyFn routine, framework::CSimpleSurface* src, framework::CSimpleSurface* dst, double* out);
using SelectFastestTestFn = framework::SurfaceCopyFn(__fastcall*)(framework::CSimpleSurface* src, framework::CSimpleSurface* dst);
std::uint32_t __fastcall SurfaceCopy_Movs(framework::CSimpleSurface*, framework::CSimpleSurface*, std::uint32_t, const CopyRect*, const CopyRect*);
std::uint32_t __fastcall SurfaceCopy_Fpu(framework::CSimpleSurface*, framework::CSimpleSurface*, std::uint32_t, const CopyRect*, const CopyRect*);
std::uint32_t __fastcall SurfaceCopy_Mmx(framework::CSimpleSurface*, framework::CSimpleSurface*, std::uint32_t, const CopyRect*, const CopyRect*);
std::uint32_t __fastcall SurfaceCopy_Blt(framework::CSimpleSurface*, framework::CSimpleSurface*, std::uint32_t, const CopyRect*, const CopyRect*);
std::uint32_t __fastcall SurfaceCopy_BltFast(framework::CSimpleSurface*, framework::CSimpleSurface*, std::uint32_t, const CopyRect*, const CopyRect*);
void __fastcall SurfaceCopy_MeasureTime(framework::SurfaceCopyFn routine, framework::CSimpleSurface* src, framework::CSimpleSurface* dst, double* out);
framework::SurfaceCopyFn __fastcall SurfaceCopy_SelectFastest(framework::CSimpleSurface* src, framework::CSimpleSurface* dst);
extern CopyRoutineTestFn Original_SurfaceCopy_Movs;
extern CopyRoutineTestFn Original_SurfaceCopy_Fpu;
extern CopyRoutineTestFn Original_SurfaceCopy_Mmx;
extern CopyRoutineTestFn Original_SurfaceCopy_Blt;
extern CopyRoutineTestFn Original_SurfaceCopy_BltFast;
extern decltype(&SurfaceCopy_MeasureTime) Original_SurfaceCopy_MeasureTime;
extern SelectFastestTestFn Original_SurfaceCopy_SelectFastest;

namespace {

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

void LogRect(const void* rect) {
    if (rect == nullptr) {
        g_copyLog->push_back(0xdead);
        return;
    }
    const auto* r = static_cast<const std::uint32_t*>(rect);
    g_copyLog->insert(g_copyLog->end(), {r[0], r[1], r[2], r[3]});
}

std::uint32_t g_bltStatusBusy = 0;  // GetBltStatus answers "still drawing" this many more times

std::uint32_t __stdcall FakeBlt(FakeIface* self, const void* dstRect, FakeIface* src, const void* srcRect,
                                std::uint32_t flags, const std::uint32_t* fx) {
    g_copyLog->insert(g_copyLog->end(), {4, self->index, src->index, flags, fx[0], fx[1], fx[2]});
    LogRect(dstRect);
    LogRect(srcRect);
    return 0;
}

std::uint32_t __stdcall FakeBltFast(FakeIface* self, std::uint32_t x, std::uint32_t y, FakeIface* src,
                                    const void* srcRect, std::uint32_t flags) {
    g_copyLog->insert(g_copyLog->end(), {5, self->index, x, y, src->index, flags});
    LogRect(srcRect);
    return 0;
}

std::uint32_t __stdcall FakeGetBltStatus(FakeIface* self, std::uint32_t flags) {
    g_copyLog->insert(g_copyLog->end(), {6, self->index, flags});
    if (g_bltStatusBusy != 0) {
        --g_bltStatusBusy;
        return 0x8876021cu;  // DDERR_WASSTILLDRAWING
    }
    return 0;
}

// Lock with a size (for MeasureTime): FakeLock plus height / width.
std::uint32_t __stdcall FakeSizedLock(FakeIface* self, void* rect, std::uint8_t* desc, std::uint32_t flags,
                                      void* event) {
    FakeLock(self, rect, desc, flags, event);
    const std::uint32_t height = 3 + self->index * 2;
    const std::uint32_t width = 6 - self->index;
    std::memcpy(desc + 8, &height, 4);
    std::memcpy(desc + 0xc, &width, 4);
    return 0;
}

struct TimedSurfaces : FakeSurfaces {
    TimedSurfaces() {
        vtable[0x14 / 4] = reinterpret_cast<void*>(&FakeBlt);
        vtable[0x1c / 4] = reinterpret_cast<void*>(&FakeBltFast);
        vtable[0x34 / 4] = reinterpret_cast<void*>(&FakeGetBltStatus);
        vtable[0x64 / 4] = reinterpret_cast<void*>(&FakeSizedLock);
    }
};

struct RoutineOutcome {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> log;
    std::vector<std::uint8_t> pixels;
};

RoutineOutcome RunRoutine(CopyRoutineTestFn f, std::uint32_t count, const Rect* src, const Rect* dst,
                          const std::uint8_t* pixels) {
    RoutineOutcome out;
    TimedSurfaces fakes;
    std::memcpy(g_pixels, pixels, sizeof(g_pixels));
    g_copyLog = &out.log;
    g_throwInCopy = false;
    out.eax = f(fakes.surfaces[0].get(), fakes.surfaces[1].get(), count, reinterpret_cast<const CopyRect*>(src),
                reinterpret_cast<const CopyRect*>(dst));
    g_copyLog = nullptr;
    out.pixels.assign(&g_pixels[0][0], &g_pixels[0][0] + sizeof(g_pixels));
    return out;
}

int CompareRoutines(test::Context& ctx, const CopyRoutineTestFn ours[5], int cases) {
    const CopyRoutineTestFn originals[5] = {Original_SurfaceCopy_Movs, Original_SurfaceCopy_Fpu,
                                            Original_SurfaceCopy_Mmx, Original_SurfaceCopy_Blt,
                                            Original_SurfaceCopy_BltFast};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::uint8_t pixels[sizeof(g_pixels)];
        rng.Fill(pixels, sizeof(pixels));
        Rect src[kRects];
        Rect dst[kRects];
        for (std::uint32_t k = 0; k < kRects; ++k) {
            const auto left = static_cast<std::int32_t>(rng.Below(3));
            const auto top = static_cast<std::int32_t>(rng.Below(3));
            src[k] = {left, top, left + static_cast<std::int32_t>(rng.Below(5)),
                      top + static_cast<std::int32_t>(rng.Below(4))};
            dst[k] = {static_cast<std::int32_t>(rng.Below(3)), static_cast<std::int32_t>(rng.Below(3)),
                      static_cast<std::int32_t>(rng.Next32()), static_cast<std::int32_t>(rng.Next32())};
        }
        const std::uint32_t count = rng.Below(kRects + 1);
        const std::uint32_t which = rng.Below(5);
        const RoutineOutcome expected = RunRoutine(originals[which], count, src, dst, pixels);
        const RoutineOutcome actual = RunRoutine(ours[which], count, src, dst, pixels);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.pixels == actual.pixels) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: routine %u count %u", i, which, count);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: BltFast at the source rectangle's corner.
std::uint32_t __fastcall WrongBltFast(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count, const CopyRect* srcRects,
                                      const CopyRect* dstRects) {
    static_cast<void>(dstRects);
    return SurfaceCopy_BltFast(src, dst, count, srcRects, srcRects);
}

// MeasureTime: fake clocks (QueryPerformanceFrequency fails in some
// cases), Sleep, GetBltStatus busy for a few calls, a fake routine.
std::int64_t g_frequency = 0;
bool g_hasCounter = false;
std::int64_t g_clock = 0;
std::uint32_t g_clockStep = 0;
std::uint32_t g_clockCalls = 0;

int __stdcall FakeQueryFrequency(std::int64_t* value) {
    g_copyLog->push_back(7);
    if (!g_hasCounter) {
        return 0;
    }
    *value = g_frequency;
    return 1;
}
std::int64_t NextClock() {
    ++g_clockCalls;
    g_clock += g_clockStep + (g_clockCalls * 2654435761u) % (g_clockStep + 1);
    return g_clock;
}
int __stdcall FakeQueryCounter(std::int64_t* value) {
    g_copyLog->push_back(8);
    *value = NextClock();
    return 1;
}
std::uint32_t __stdcall FakeGetTickCount() {
    g_copyLog->push_back(9);
    return static_cast<std::uint32_t>(NextClock());
}
void __stdcall FakeSleep(std::uint32_t ms) { g_copyLog->insert(g_copyLog->end(), {10, ms}); }

std::uint32_t __fastcall FakeRoutine(framework::CSimpleSurface* src, framework::CSimpleSurface* dst, std::uint32_t count, const CopyRect* a, const CopyRect* b) {
    g_copyLog->insert(g_copyLog->end(), {11, Word(src), Word(dst), count});
    LogRect(a);
    LogRect(b);
    return 0;
}

struct MeasureOutcome {
    std::uint32_t eax = 0;
    std::uint64_t out = 0;
    std::vector<std::uint32_t> log;
};

struct ImportPatches {
    ImportPatches() {
        const void* fakes[4] = {reinterpret_cast<const void*>(&FakeQueryFrequency),
                                reinterpret_cast<const void*>(&FakeQueryCounter),
                                reinterpret_cast<const void*>(&FakeGetTickCount),
                                reinterpret_cast<const void*>(&FakeSleep)};
        test::PatchBytes(g_importQueryPerformanceFrequency.address(), &fakes[0], 4);
        test::PatchBytes(g_importQueryPerformanceCounter.address(), &fakes[1], 4);
        test::PatchBytes(g_importGetTickCount.address(), &fakes[2], 4);
        test::PatchBytes(g_importSleep.address(), &fakes[3], 4);
    }
    ~ImportPatches() {
        test::UnpatchBytes(g_importSleep.address());
        test::UnpatchBytes(g_importGetTickCount.address());
        test::UnpatchBytes(g_importQueryPerformanceCounter.address());
        test::UnpatchBytes(g_importQueryPerformanceFrequency.address());
    }
};

struct MeasureScript {
    bool hasCounter;
    std::int64_t frequency;
    std::uint32_t step;
    std::uint32_t busy;
};

MeasureOutcome RunMeasure(MeasureTimeTestFn f, const MeasureScript& script, TimedSurfaces& fakes) {
    MeasureOutcome out;
    g_copyLog = &out.log;
    g_hasCounter = script.hasCounter;
    g_frequency = script.frequency;
    g_clock = 1000;
    g_clockStep = script.step;
    g_clockCalls = 0;
    g_bltStatusBusy = script.busy;
    double result = 0.0;
    {
        ImportPatches patches;
        out.eax = f(&FakeRoutine, fakes.surfaces[0].get(), fakes.surfaces[1].get(), &result);
    }
    std::memcpy(&out.out, &result, 8);
    g_copyLog = nullptr;
    return out;
}

int CompareMeasure(test::Context& ctx, MeasureTimeTestFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        MeasureScript script;
        script.hasCounter = rng.Chance(3, 4);
        script.frequency = rng.Chance(1, 10) ? 0 : 1000 + rng.Below(10000000);
        script.step = script.hasCounter ? static_cast<std::uint32_t>(script.frequency / (5 + rng.Below(400)))
                                        : rng.Below(60);
        script.busy = rng.Below(3);
        TimedSurfaces fakes;
        const MeasureOutcome expected = RunMeasure(test::AnyFunction(Original_SurfaceCopy_MeasureTime), script, fakes);
        const MeasureOutcome actual = RunMeasure(candidate, script, fakes);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT_EQ(expected.out, actual.out) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: counter %d step %u", i, script.hasCounter ? 1 : 0,
                     script.step);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the mean over one call more.
std::uint32_t __fastcall WrongMeasure(framework::SurfaceCopyFn routine, framework::CSimpleSurface* src, framework::CSimpleSurface* dst, double* out) {
    SurfaceCopy_MeasureTime(routine, src, dst, out);
    const std::uint32_t eax = 0;
    *out = *out * 0.5;
    return eax;
}

// SelectFastest: Cpu_Detect and MeasureTime are stubs (the MMX flag and
// the times come from the case).
double g_times[5];
std::uint32_t g_timeIndex = 0;
std::uint32_t g_mmx = 0;

std::uintptr_t RunSelect(SelectFastestTestFn f, TimedSurfaces& fakes, std::vector<test::StubCall>* calls) {
    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    stubs.Install<0, 0x005c3810>([](CGameData*, std::uint32_t, const std::uint32_t*) {
        g_cpuHasMmx.get() = g_mmx;
        return 0u;
    });
    stubs.Install<2, 0x005c4140>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(args[1])), &g_times[g_timeIndex++ % 5], 8);
        return 0u;
    });
    const std::uint32_t savedMmx = g_cpuHasMmx.get();
    g_timeIndex = 0;
    const auto eax = reinterpret_cast<std::uintptr_t>(f(fakes.surfaces[0].get(), fakes.surfaces[1].get()));
    g_cpuHasMmx.get() = savedMmx;
    *calls = stubs.Take();
    for (test::StubCall& c : *calls) {
        if (c.callee == 0x005c4140) {
            c.args[1] = 0;  // the time's stack slot
        }
    }
    return eax;
}

int CompareSelect(test::Context& ctx, SelectFastestTestFn candidate, int cases) {
    int failures = 0;
    static const double kTimes[] = {0.001, 0.002, 0.002, 0.0005, 1.0, 0.0, -1.0};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        for (double& t : g_times) {
            t = rng.Chance(1, 12) ? std::numeric_limits<double>::quiet_NaN() : kTimes[rng.Below(7)];
        }
        g_mmx = rng.Below(2);
        TimedSurfaces fakes;  // (one for both: the calls are compared with the surfaces' addresses)
        std::vector<test::StubCall> expectedCalls;
        std::vector<test::StubCall> actualCalls;
        const std::uintptr_t expected = RunSelect(Original_SurfaceCopy_SelectFastest, fakes, &expectedCalls);
        const std::uintptr_t actual = RunSelect(candidate, fakes, &actualCalls);
        bool same = S3RE_EXPECT_EQ(static_cast<std::uint32_t>(expected), static_cast<std::uint32_t>(actual));
        same = S3RE_EXPECT(expectedCalls == actualCalls) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: mmx %u", i, g_mmx);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: ties go to the later routine.
framework::SurfaceCopyFn __fastcall WrongSelect(framework::CSimpleSurface* src, framework::CSimpleSurface* dst) {
    const framework::SurfaceCopyFn chosen = SurfaceCopy_SelectFastest(src, dst);
    const framework::SurfaceCopyFn movs = S3RE_CALL(0x005c3a40, SurfaceCopy_Movs);
    return g_times[0] == g_times[1] && chosen == movs ? S3RE_CALL(0x005c3d40, SurfaceCopy_Fpu) : chosen;
}

}  // namespace

S3RE_TEST(SurfaceCopy_Routines_MatchOriginal) {
    const CopyRoutineTestFn ours[5] = {&SurfaceCopy_Movs, &SurfaceCopy_Fpu, &SurfaceCopy_Mmx, &SurfaceCopy_Blt,
                                       &SurfaceCopy_BltFast};
    CompareRoutines(ctx, ours, 1000);
}

S3RE_TEST(SurfaceCopy_Routines_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    const CopyRoutineTestFn wrong[5] = {&SurfaceCopy_Movs, &SurfaceCopy_Fpu, &SurfaceCopy_Mmx, &SurfaceCopy_Blt,
                                        &WrongBltFast};
    S3RE_EXPECT(CompareRoutines(probe, wrong, 300) > 0);
}

S3RE_TEST(SurfaceCopy_MeasureTime_MatchOriginal) {
    CompareMeasure(ctx, test::AnyFunction(&SurfaceCopy_MeasureTime), 400);
}

S3RE_TEST(SurfaceCopy_MeasureTime_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareMeasure(probe, &WrongMeasure, 50) > 0);
}

S3RE_TEST(SurfaceCopy_SelectFastest_MatchOriginal) {
    CompareSelect(ctx, &SurfaceCopy_SelectFastest, 1000);
}

S3RE_TEST(SurfaceCopy_SelectFastest_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareSelect(probe, &WrongSelect, 300) > 0);
}

}  // namespace s3re::game
