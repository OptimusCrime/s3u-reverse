// DirectDraw error handling and DirectX::CSurface::DDBlt (DirectX\*.cpp;
// RTTI and string names).
//
// DirectX::ThrowIfDDFailed (0x00405d10): (hr, where) stdcall, ret 8. For a
//   failed HRESULT (hr < 0) it builds a DirectX::CDirectDrawException (0x20
//   bytes from the game's operator new; constructor 0x5be180 with (hr,
//   where, 1)) and throws it with _CxxThrowException (ThrowInfo 0x66a698).
//   If operator new returns null the null pointer is thrown. Otherwise EAX
//   = 0. `where` is the name of the failing call (e.g. "CSurface::DDBlt").
// DirectX::CSurface::CheckResult (0x005bf2e0): (hr, where) thiscall, ret 8.
//   DDERR_SURFACELOST (0x887601c2): calls virtual slot 0x0c of the object
//   at this+0xc (no arguments; probably the DirectDraw owner restoring its
//   surfaces); otherwise ThrowIfDDFailed(hr, where). EAX = hr.
// DirectX::CSurface::DDBlt (0x005bf0c0): (dstRect, src CSurface* or null,
//   srcRect, flags, fx) thiscall, ret 0x14. Calls IDirectDrawSurface::Blt
//   (COM slot 0x14 of the interface at this+8) with src's interface (+8),
//   flags | DDBLT_WAIT | 0x200, until it returns DD_OK: on
//   DDERR_WASSTILLDRAWING (0x8876021c) after Sleep(0), on any other result
//   after CheckResult (which throws for failures and restores lost
//   surfaces). EAX = 0.
//
// DirectX::CSurface::DDBltFast (0x005bf130): (x, y, src CSurface*, srcRect,
//   flags) thiscall, ret 0x14: the same loop around IDirectDrawSurface::
//   BltFast (COM slot 0x1c) with src's interface (src is not checked for
//   null) and flags | DDBLTFAST_WAIT (0x10); errors named
//   "CSurface::DDBltFast". EAX = 0.
// DirectX::ThrowIfDPFailed (0x005bb890): (hr, where) stdcall, ret 8: like
//   ThrowIfDDFailed for DirectPlay: any hr other than 0 throws a
//   DirectX::CDirectPlayException (constructor 0x5bfdb0, ThrowInfo
//   0x681e60). EAX = 0.
//
// CSurface fields used: +0x08 the IDirectDrawSurface, +0x0c the owner
// (framework::CSimpleSurface in game/framework/framework_layout.h).
//
// Both originals have an exception frame (unwind funclets 0x62f480 /
// 0x6464d0) that frees the 0x20-byte block with operator delete 0x61e4ef if
// the constructor throws (e.g. out of memory in its string members), after
// the constructor's own frames are unwound; ours does the same with a
// __finally around the constructor call.

#include "game/graphics/direct_draw.h"
#include "game/call.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/raw.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "system/exceptions.h"
#include "system/threads.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl JmpThunk_54be60();                                             // msvc6/thunks_adjustor.cpp, naked
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::framework::CDirectDrawException* __fastcall DirectX_CDirectDrawException_Construct(s3re::game::framework::CDirectDrawException* self, void*, std::int32_t hr, const char* where, std::uint32_t mostDerived);  // framework/directx_input.cpp
s3re::game::framework::CDirectPlayException* __fastcall DirectX_CDirectPlayException_Construct(s3re::game::framework::CDirectPlayException* self, void*, std::int32_t hr, const char* where, std::uint32_t mostDerived);  // framework/directx_input.cpp

namespace {

constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);
constexpr std::int32_t kWasStillDrawing = static_cast<std::int32_t>(0x8876021c);
constexpr std::uint32_t kDDBltWaitAsync = 0x01000200;  // raw-ok: DDBLT flag bits, not an offset
constexpr std::uintptr_t kDirectDrawExceptionCtor = 0x005be180;
constexpr std::uint32_t kDDBltFastWait = 0x10;
// The game's DirectDraw/DirectPlay exception objects are 0x20 bytes.
constexpr std::uint32_t kGameExceptionBytes = 0x20;
constexpr std::uintptr_t kDirectPlayExceptionCtor = 0x005bfdb0;

using framework::CLandscapeSurface;
using framework::CSimpleSurface;

}  // namespace

using ThrowIfFailedFn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
using CheckResultFn = std::int32_t(__fastcall*)(framework::CSimpleSurface* self, void* edx, std::int32_t hr, const char* where);
using DDBltFn = std::uint32_t(__fastcall*)(framework::CSimpleSurface* self, void* edx, const PixelRect* dst, framework::CSimpleSurface* src,
                                           const PixelRect* srcRect, std::uint32_t flags, void* fx);

using DDBltFastFn = std::uint32_t(__fastcall*)(framework::CSimpleSurface* self, void* edx, std::uint32_t x, std::uint32_t y,
                                               framework::CSimpleSurface* src, const PixelRect* srcRect, std::uint32_t flags);

std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr, const char* where);
std::uint32_t __fastcall DirectX_CSimpleSurface_DDBltFast(framework::CSimpleSurface* self, void* edx, std::uint32_t x, std::uint32_t y, s3re::game::framework::CSimpleSurface* src,
                                                    const PixelRect* srcRect, std::uint32_t flags);
std::int32_t __fastcall DirectX_CSimpleSurface_CheckResult(framework::CSimpleSurface* self, void* edx, std::int32_t hr, const char* where);
std::uint32_t __fastcall DirectX_CSimpleSurface_DDBlt(framework::CSimpleSurface* self, void* edx, const PixelRect* dst, s3re::game::framework::CSimpleSurface* src,
                                                const PixelRect* srcRect, std::uint32_t flags, void* fx);

namespace {

// constructor(hr, where, 1) on the block; if it throws, the block is freed
// while the exception unwinds (the originals' EH state 0), after the frames
// inside the constructor.
template <typename Exception>
using ExceptionCtor = Exception*(__fastcall*)(Exception* self, void* edx, std::int32_t hr, const char* where,
                                              std::uint32_t mostDerived);

template <typename Exception>
Exception* ConstructGameException(ExceptionCtor<Exception> ctor, void* block, std::int32_t hr, const char* where) {
    Exception* exception = nullptr;
    bool constructed = false;
    S3RE_TRY {
        exception = ctor(static_cast<Exception*>(block), nullptr, hr, where, 1);
        constructed = true;
    } S3RE_FINALLY {
        if (!constructed) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return exception;
}

// new + constructor(hr, where, 1) + _CxxThrowException, as both throw
// helpers do.
template <typename Exception>
void ThrowGameException(ExceptionCtor<Exception> ctor, const msvc6::ThrowInfo* throwInfo, std::int32_t hr, const char* where) {
    void* const block = msvc6::GameOperatorNew(sizeof(Exception));
    Exception* exception = nullptr;
    if (block != nullptr) {
        exception = ConstructGameException(ctor, block, hr, where);
    }
    msvc6::ThrowObject(&exception, throwInfo);
}

}  // namespace

S3RE_HOOK(0x00405d10, DirectX_ThrowIfDDFailed, decltype(&DirectX_ThrowIfDDFailed), Original_DirectX_ThrowIfDDFailed,
          DirectX_ThrowIfDDFailed);

// Purpose: Turns a failed DirectDraw call into the game's C++ exception
// (CDirectDrawException with the error code and the name of the call); the
// framework catches it and reports the error.
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where) {
    if (hr < 0) {
        ThrowGameException<framework::CDirectDrawException>(S3RE_CALL(kDirectDrawExceptionCtor, DirectX_CDirectDrawException_Construct), throw_info::kDirectDrawException, hr, where);
    }
    return 0;
}

S3RE_HOOK(0x005bb890, DirectX_ThrowIfDPFailed, decltype(&DirectX_ThrowIfDPFailed), Original_DirectX_ThrowIfDPFailed,
          DirectX_ThrowIfDPFailed);

// Purpose: Turns a failed DirectPlay call (network play) into the game's
// C++ exception (CDirectPlayException); unlike the DirectDraw check, any
// result other than 0 counts as failed.
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr, const char* where) {
    if (hr != 0) {
        ThrowGameException<framework::CDirectPlayException>(S3RE_CALL(kDirectPlayExceptionCtor, DirectX_CDirectPlayException_Construct), throw_info::kDirectPlayException, hr, where);
    }
    return 0;
}

S3RE_HOOK(0x005bf2e0, DirectX_CSimpleSurface_CheckResult, decltype(&DirectX_CSimpleSurface_CheckResult), Original_DirectX_CSimpleSurface_CheckResult,
          DirectX_CSimpleSurface_CheckResult);

// Purpose: Checks the result of a DirectDraw call on a surface: a lost
// surface is restored through its owner, other failures become the game's
// DirectDraw exception.
std::int32_t __fastcall DirectX_CSimpleSurface_CheckResult(framework::CSimpleSurface* self, void* /*edx*/, std::int32_t hr, const char* where) {
    if (hr == kSurfaceLost) {
        self->owner->RestoreLostSurfaces();  // CDirectDraw's slot 3 (+0x0c)
        return hr;
    }
    DirectX_ThrowIfDDFailed(hr, where);
    return hr;
}

S3RE_HOOK(0x005bf0c0, DirectX_CSimpleSurface_DDBlt, decltype(&DirectX_CSimpleSurface_DDBlt), Original_DirectX_CSimpleSurface_DDBlt, DirectX_CSimpleSurface_DDBlt);

// Purpose: Copies or fills a rectangle on a DirectDraw surface (the game's
// basic drawing call for the menus and the map), waiting while the card is
// busy and restoring lost surfaces.
std::uint32_t __fastcall DirectX_CSimpleSurface_DDBlt(framework::CSimpleSurface* self, void* /*edx*/, const PixelRect* dst, s3re::game::framework::CSimpleSurface* src,
                                                const PixelRect* srcRect, std::uint32_t flags, void* fx) {
    std::int32_t hr;
    do {
        ddraw::Surface* source = src != nullptr ? src->surface : nullptr;
        hr = self->surface->Blt(dst, source, srcRect, flags | kDDBltWaitAsync, fx);
        if (hr != 0 && hr != kWasStillDrawing) {
            hr = DirectX_CSimpleSurface_CheckResult(self, nullptr, hr, texts::kDDBltName.c_str());
        }
        if (hr == kWasStillDrawing) {
            PauseThread(0);
        }
    } while (hr != 0);
    return 0;
}

S3RE_HOOK(0x005bf130, DirectX_CSimpleSurface_DDBltFast, decltype(&DirectX_CSimpleSurface_DDBltFast), Original_DirectX_CSimpleSurface_DDBltFast,
          DirectX_CSimpleSurface_DDBltFast);

// Purpose: Copies a rectangle of one surface to a position on another
// without scaling (DirectDraw's fast blit), with the same waiting and error
// handling as DDBlt.
std::uint32_t __fastcall DirectX_CSimpleSurface_DDBltFast(framework::CSimpleSurface* self, void* /*edx*/, std::uint32_t x, std::uint32_t y,
                                                    s3re::game::framework::CSimpleSurface* src, const PixelRect* srcRect, std::uint32_t flags) {
    std::int32_t hr;
    do {
        hr = self->surface->BltFast(x, y, src->surface, srcRect, flags | kDDBltFastWait);
        if (hr != 0 && hr != kWasStillDrawing) {
            hr = DirectX_CSimpleSurface_CheckResult(self, nullptr, hr, texts::kDDBltFastName.c_str());
        }
        if (hr == kWasStillDrawing) {
            PauseThread(0);
        }
    } while (hr != 0);
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// A fake CSurface whose +8 is a fake COM surface (slot 0x14 Blt records its
// arguments and returns scripted results) and whose +0xc is a fake owner
// (slot 0x0c records the call). Failures throw the game's C++ exception;
// the test catches it with SEH and compares the thrown object's vtable and
// ThrowInfo. Both versions must make the same calls in the same order.

namespace {

struct BltLog {
    std::vector<std::uint32_t> words;
    std::vector<std::int32_t> results;  // what Blt returns, in order
    std::size_t next = 0;
    std::uint8_t* base = nullptr;       // pointers are logged relative to it
};
BltLog* g_bltLog = nullptr;

std::uint32_t Relative(const void* p) {
    return p == nullptr ? 0xffffffffu
                        : static_cast<std::uint32_t>(static_cast<const std::uint8_t*>(p) - g_bltLog->base);
}

std::int32_t __stdcall FakeBlt(void* surface, const PixelRect* dst, void* src, const PixelRect* srcRect, std::uint32_t flags,
                               void* fx) {
    BltLog& log = *g_bltLog;
    log.words.insert(log.words.end(), {0xb17u, Relative(surface), Relative(dst), Relative(src), Relative(srcRect),
                                       flags, Relative(fx)});
    if (fx != nullptr) {
        const auto* const blt = static_cast<const ddraw::BltFx*>(fx);
        log.words.push_back(blt->size);
        log.words.push_back(blt->fill_colour);
    }
    return log.next < log.results.size() ? log.results[log.next++] : 0;
}

std::int32_t __stdcall FakeBltFast(void* surface, std::uint32_t x, std::uint32_t y, void* src, const PixelRect* srcRect,
                                   std::uint32_t flags) {
    BltLog& log = *g_bltLog;
    log.words.insert(log.words.end(), {0xb1f7u, Relative(surface), x, y, Relative(src), Relative(srcRect), flags});
    return log.next < log.results.size() ? log.results[log.next++] : 0;
}

void __fastcall FakeRestore(void* owner, void*) {
    g_bltLog->words.insert(g_bltLog->words.end(), {0x7e57u, Relative(owner)});
}

void* g_comVtable[8] = {};
void* g_ownerVtable[8] = {};

struct Outcome {
    std::uint32_t eax = 0;
    bool threw = false;
    std::uint32_t thrownVtable = 0;
    std::uint32_t throwInfo = 0;
    std::uint32_t thrownNull = 0;
};

int Filter(EXCEPTION_POINTERS* info, Outcome* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    const auto* object = reinterpret_cast<void* const*>(record->ExceptionInformation[1]);
    // The thrown value is a pointer (CDirectDrawException*): the record
    // holds the address of that pointer.
    const auto* thrown = object != nullptr ? static_cast<const std::uint32_t*>(*object) : nullptr;
    out->thrownNull = thrown == nullptr;
    out->thrownVtable = thrown != nullptr ? *thrown : 0;
    out->throwInfo = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    return EXCEPTION_EXECUTE_HANDLER;
}

// Calls through plain function pointers (no C++ objects in the __try frame).
struct Args {
    int op;
    framework::CSimpleSurface* self;
    std::int32_t hr;
    const char* where;
    const PixelRect* dst;
    framework::CSimpleSurface* src;
    const PixelRect* srcRect;
    std::uint32_t flags;
    void* fx;
};

std::uint32_t RunThrow(ThrowIfFailedFn fn, const Args* a) { return fn(a->hr, a->where); }
std::uint32_t RunCheck(CheckResultFn fn, const Args* a) {
    return static_cast<std::uint32_t>(fn(a->self, nullptr, a->hr, a->where));
}
std::uint32_t RunBlt(DDBltFn fn, const Args* a) {
    return fn(a->self, nullptr, a->dst, a->src, a->srcRect, a->flags, a->fx);
}
std::uint32_t RunBltFast(DDBltFastFn fn, const Args* a) {
    return fn(a->self, nullptr, a->flags >> 16, a->flags & 0xffff, a->src, a->srcRect, a->flags);
}

Outcome GuardedThrow(ThrowIfFailedFn fn, const Args* a) {
    Outcome out;
    __try {
        out.eax = RunThrow(fn, a);
    } __except (Filter(GetExceptionInformation(), &out)) {
    }
    return out;
}
Outcome GuardedCheck(CheckResultFn fn, const Args* a) {
    Outcome out;
    __try {
        out.eax = RunCheck(fn, a);
    } __except (Filter(GetExceptionInformation(), &out)) {
    }
    return out;
}
Outcome GuardedBlt(DDBltFn fn, const Args* a) {
    Outcome out;
    __try {
        out.eax = RunBlt(fn, a);
    } __except (Filter(GetExceptionInformation(), &out)) {
    }
    return out;
}
Outcome GuardedBltFast(DDBltFastFn fn, const Args* a) {
    Outcome out;
    __try {
        out.eax = RunBltFast(fn, a);
    } __except (Filter(GetExceptionInformation(), &out)) {
    }
    return out;
}

struct Functions {
    ThrowIfFailedFn throwIfFailed;
    CheckResultFn checkResult;
    DDBltFn ddblt;
    DDBltFastFn ddbltFast;
    ThrowIfFailedFn throwIfDPFailed;
};

Outcome Run(const Functions& f, int op, const Args* args) {
    switch (op) {
        case 0: return GuardedThrow(f.throwIfFailed, args);
        case 1: return GuardedCheck(f.checkResult, args);
        case 2: return GuardedBlt(f.ddblt, args);
        case 3: return GuardedBltFast(f.ddbltFast, args);
        default: return GuardedThrow(f.throwIfDPFailed, args);
    }
}

std::int32_t RandomResult(test::Rng& rng, bool allowFailure) {
    switch (rng.Below(allowFailure ? 6 : 4)) {
        case 0: return 0;
        case 1: return kWasStillDrawing;
        case 2: return kSurfaceLost;
        case 3: return static_cast<std::int32_t>(1 + rng.Below(0x7fffffff));
        case 4: return static_cast<std::int32_t>(0x80000000u | rng.Next32());
        default: return static_cast<std::int32_t>(0x88760000u | rng.Below(0x10000));
    }
}

// The memory the calls see: the surface, a source surface, their fake COM
// interfaces and owner, the rectangles and the DDBLTFX.
struct SurfaceScene {
    msvc6::ObjectBytes<framework::CSurface> self;            // +0x000
    std::uint8_t unk04c[0x50 - 0x4c];
    msvc6::ObjectBytes<framework::CSurface> source;          // +0x050
    std::uint8_t unk09c[0x100 - 0x9c];
    void* const* comVtable;              // +0x100 self's COM interface (vtable at +0)
    std::uint8_t unk104[0x140 - 0x104];
    void* const* ownerVtable;            // +0x140 self's owner
    std::uint8_t unk144[0x180 - 0x144];
    std::uint8_t sourceCom[0x200 - 0x180];  // +0x180 the source's interface (only passed on)
    PixelRect dst;                            // +0x200
    std::uint8_t unk210[0x220 - 0x210];
    PixelRect srcRect;                        // +0x220
    std::uint8_t unk230[0x280 - 0x230];
    std::uint8_t fx[0x400 - 0x280];      // +0x280
};
static_assert(offsetof(SurfaceScene, comVtable) == 0x100 && offsetof(SurfaceScene, dst) == 0x200 &&
              sizeof(SurfaceScene) == 0x400);

void CompareSurface(test::Context& ctx, const Functions& candidate, int cases) {
    const Functions original{Original_DirectX_ThrowIfDDFailed, Original_DirectX_CSimpleSurface_CheckResult,
                             Original_DirectX_CSimpleSurface_DDBlt, Original_DirectX_CSimpleSurface_DDBltFast,
                             Original_DirectX_ThrowIfDPFailed};
    for (int i = 0; i < 8; ++i) {
        g_comVtable[i] = i == 7 ? reinterpret_cast<void*>(&FakeBltFast) : reinterpret_cast<void*>(&FakeBlt);
        g_ownerVtable[i] = reinterpret_cast<void*>(&FakeRestore);
    }
    std::vector<SurfaceScene> scenes(1);
    SurfaceScene& scene = scenes[0];
    for (int i = 0; i < cases; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(5));
        ctx.rng().Fill(&scene, sizeof(scene));
        scene.self->surface = reinterpret_cast<ddraw::Surface*>(&scene.comVtable);  // fake objects: vtable at +0
        scene.self->owner = reinterpret_cast<game::framework::CDirectDraw*>(&scene.ownerVtable);
        scene.comVtable = g_comVtable;
        scene.ownerVtable = g_ownerVtable;
        scene.source->surface = reinterpret_cast<ddraw::Surface*>(scene.sourceCom);
        const bool allowFailure = ctx.rng().Chance(1, 3);
        BltLog logA, logB;
        logA.base = logB.base = reinterpret_cast<std::uint8_t*>(&scene);
        const int results = static_cast<int>(ctx.rng().Below(6));
        for (int k = 0; k < results; ++k) {
            logA.results.push_back(RandomResult(ctx.rng(), allowFailure && k == results - 1));
        }
        logB.results = logA.results;
        Args args{};
        args.op = op;
        args.self = scene.self.get();
        args.hr = RandomResult(ctx.rng(), true);
        args.where = texts::kDDBltName.c_str();
        args.dst = ctx.rng().Chance(1, 4) ? nullptr : &scene.dst;
        args.src = ctx.rng().Chance(1, 3) && op != 3 ? nullptr : scene.source.get();
        args.srcRect = ctx.rng().Chance(1, 4) ? nullptr : &scene.srcRect;
        args.flags = ctx.rng().Chance(1, 2) ? 0x400 : ctx.rng().Next32();
        args.fx = ctx.rng().Chance(1, 3) ? nullptr : scene.fx;
        const SurfaceScene snapshot = scene;
        g_bltLog = &logA;
        const Outcome a = Run(original, op, &args);
        const SurfaceScene afterA = scene;
        scene = snapshot;
        g_bltLog = &logB;
        const Outcome o = Run(candidate, op, &args);
        g_bltLog = nullptr;
        bool same = S3RE_EXPECT_EQ(a.threw, o.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, o.eax);
        } else {
            same &= S3RE_EXPECT_EQ(a.thrownNull, o.thrownNull);
            same &= S3RE_EXPECT_EQ(a.thrownVtable, o.thrownVtable);
            same &= S3RE_EXPECT_EQ(a.throwInfo, o.throwInfo);
        }
        same &= S3RE_EXPECT(logA.words == logB.words);
        same &= S3RE_EXPECT_MEM_EQ(&afterA, &scene, sizeof(scene));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d, hr 0x%x", i, op, static_cast<unsigned>(args.hr));
            return;
        }
    }
}

// Wrong: a lost surface is not restored.
std::int32_t __fastcall WrongCheckResult(framework::CSimpleSurface* self, void* edx, std::int32_t hr, const char* where) {
    if (hr == kSurfaceLost) {
        return hr;
    }
    return DirectX_CSimpleSurface_CheckResult(self, edx, hr, where);
}

}  // namespace

S3RE_TEST(DirectXSurface_MatchOriginal) {
    CompareSurface(ctx, {&DirectX_ThrowIfDDFailed, &DirectX_CSimpleSurface_CheckResult, &DirectX_CSimpleSurface_DDBlt,
                         &DirectX_CSimpleSurface_DDBltFast, &DirectX_ThrowIfDPFailed},
                   20000);
}

S3RE_TEST(DirectXSurface_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSurface(probe, {&DirectX_ThrowIfDDFailed, &WrongCheckResult, &DirectX_CSimpleSurface_DDBlt,
                           &DirectX_CSimpleSurface_DDBltFast, &DirectX_ThrowIfDPFailed},
                   2000);
    S3RE_EXPECT(probe.failures() > 0);
}

// The exception's constructor throwing (an allocation failure inside it):
// the scene heap records operator new / delete, the stubbed constructor
// logs a marker from a __finally while its own frame unwinds, so the order
// "constructor unwound, then the block freed" is compared too. Also the
// failed operator new (a null pointer is thrown).

namespace {

constexpr std::uint32_t kCtorRaise = 0xE0005151;
constexpr std::uint32_t kCtorUnwound = 0xc7040000u;
bool g_ctorThrows = false;

std::uint32_t CtorBody(std::uint32_t self) {
    __try {
        if (g_ctorThrows) {
            RaiseException(kCtorRaise, 0, 0, nullptr);
        }
    } __finally {
        if (g_ctorThrows) {
            test::scene::Log({kCtorUnwound});
        }
    }
    return self;
}

void CompareThrowCleanup(test::Context& ctx, ThrowIfFailedFn ddOurs, ThrowIfFailedFn dpOurs, int cases) {
    static std::uint8_t initial[test::scene::kSceneBytes] = {};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const bool directPlay = rng.Chance(1, 2);
        g_ctorThrows = rng.Chance(1, 2);
        test::scene::RunOptions options;
        options.failAllocation = rng.Chance(1, 5) ? 0 : -1;
        const std::int32_t hr = rng.Chance(1, 6) ? 0 : static_cast<std::int32_t>(0x88770000u | rng.Below(0x100));
        const char* where = texts::kDDBltName.c_str();
        const auto run = [&](ThrowIfFailedFn fn) {
            test::CalleeStubs stubs;
            const auto effect = [](CGameData* world, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
                return CtorBody(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world)) + self);
            };
            if (directPlay) {
                stubs.Install<3, kDirectPlayExceptionCtor>(effect);
            } else {
                stubs.Install<3, kDirectDrawExceptionCtor>(effect);
            }
            return test::scene::Run(initial, options, [&] { return fn(hr, where); }, &stubs);
        };
        const test::scene::Result a =
            run(directPlay ? Original_DirectX_ThrowIfDPFailed : Original_DirectX_ThrowIfDDFailed);
        const test::scene::Result b = run(directPlay ? dpOurs : ddOurs);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, directPlay ? "ThrowIfDPFailed" : "ThrowIfDDFailed", i)) {
            return;
        }
    }
    g_ctorThrows = false;
}

// Wrong: the block is not freed when the constructor throws (the old code).
std::uint32_t __stdcall LeakingThrowIfDDFailed(std::int32_t hr, const char* where) {
    if (hr < 0) {
        void* exception = msvc6::GameOperatorNew(kGameExceptionBytes);
        if (exception != nullptr) {
            exception = S3RE_CALL(kDirectDrawExceptionCtor, DirectX_CDirectDrawException_Construct)(static_cast<framework::CDirectDrawException*>(exception), nullptr, hr, where, 1);
        }
        msvc6::ThrowObject(&exception, throw_info::kDirectDrawException);
    }
    return 0;
}

}  // namespace

S3RE_TEST(DirectXThrowCleanup_MatchOriginal) {
    CompareThrowCleanup(ctx, &DirectX_ThrowIfDDFailed, &DirectX_ThrowIfDPFailed, 400);
}

S3RE_TEST(DirectXThrowCleanup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareThrowCleanup(probe, &LeakingThrowIfDDFailed, &DirectX_ThrowIfDPFailed, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

// ---------------------------------------------------------------------------
// Batch 26: releasing and destroying surfaces
// ---------------------------------------------------------------------------
//
// DirectX::CSurface::vf01 (0x005bf2c0), our DirectX_CSurface_Release: ()
//   IUnknown::Release (COM slot 8) of the interface at +4 (not checked for
//   null; the destructor checks), then +4, +8, +0x18, +0x14 = 0. EAX = 0.
//   (+4 is the interface the surface was created with, +8 the one DDBlt
//   uses; probably IDirectDrawSurface and a later version of it.)
// DirectX::CSurface::~CSurface (0x005bf240): vtable 0x65cda8; if +4 is not
//   0, vf01 (called directly); ~CObject. EAX = 0 (vf01's result or the null
//   it tested; the original ~CObject leaves EAX alone, ours may not;
//   callers don't use it).
// DirectX::CSurface scalar deleting destructor (0x005bf220): (flags)
//   ~CSurface, operator delete if flags bit 0; EAX = this. ret 4.
// CLandscapeSurface::~CLandscapeSurface (0x0054be70): vtable 0x65a520;
//   operator delete of the blocks at +0x94, +0x9c, +0xa0, +0xa4 (not
//   +0x98); ~CSurface. EAX = 0. (The map's terrain surface; probably its
//   shading tables.)
// CLandscapeSurface scalar deleting destructor (0x0054be40): the same shape.

using SurfaceFn = std::uint32_t(__fastcall*)(s3re::game::framework::CSurface* self, void* edx);

std::uint32_t __fastcall DirectX_CSurface_Release(framework::CSurface* self, void* edx);
void __fastcall DirectX_CSurface_Destroy(s3re::game::framework::CSurface* self, void* edx);
framework::CSurface* __fastcall DirectX_CSurface_DeletingDestroy(s3re::game::framework::CSurface* self, void* edx, std::uint32_t flags);
void __fastcall CLandscapeSurface_Destroy(s3re::game::framework::CLandscapeSurface* self, void* edx);
framework::CLandscapeSurface* __fastcall CLandscapeSurface_DeletingDestroy(s3re::game::framework::CLandscapeSurface* self, void* edx, std::uint32_t flags);

namespace {

}  // namespace

S3RE_HOOK(0x005bf2c0, DirectX_CSurface_Release, decltype(&DirectX_CSurface_Release), Original_DirectX_CSurface_Release,
          DirectX_CSurface_Release);

// Purpose: Releases a surface's DirectDraw interface and forgets it (when
// the surface is destroyed or recreated, e.g. after a mode change).
std::uint32_t __fastcall DirectX_CSurface_Release(framework::CSurface* self, void* /*edx*/) {
    return self->CSurface::Release();
}

std::uint32_t framework::CSurface::Release() {
    createdInterface->Release();
    createdInterface = nullptr;
    surface = nullptr;
    pixelFormat[0] = 0;  // no pixel format
    caps = 0;
    return 0;
}

S3RE_HOOK(0x005bf240, DirectX_CSurface_Destroy, decltype(&DirectX_CSurface_Destroy), Original_DirectX_CSurface_Destroy,
          DirectX_CSurface_Destroy);

// Purpose: Destructor of a DirectDraw surface wrapper: releases the
// interface if there is one.
void __fastcall DirectX_CSurface_Destroy(s3re::game::framework::CSurface* self, void* /*edx*/) {
    self->CSurface::~CSurface();
}

framework::CSurface::~CSurface() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCSurface);
    if (createdInterface != nullptr) {
        CSurface::Release();
    }
}

using SurfaceDeletingFn = decltype(&DirectX_CSurface_DeletingDestroy);
S3RE_HOOK(0x005bf220, DirectX_CSurface_DeletingDestroy, SurfaceDeletingFn,
          Original_DirectX_CSurface_DeletingDestroy, DirectX_CSurface_DeletingDestroy);

// Purpose: The compiler's deleting destructor of a surface wrapper
// (destroys it and frees it when bit 0 of flags is set).
framework::CSurface* __fastcall DirectX_CSurface_DeletingDestroy(s3re::game::framework::CSurface* self, void* /*edx*/, std::uint32_t flags) {
    DirectX_CSurface_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

S3RE_HOOK(0x0054be70, CLandscapeSurface_Destroy,decltype(&CLandscapeSurface_Destroy), Original_CLandscapeSurface_Destroy,
          CLandscapeSurface_Destroy);

// Purpose: Destructor of the landscape surface (the map terrain drawing
// surface): frees its four tables, then the surface.
void __fastcall CLandscapeSurface_Destroy(s3re::game::framework::CLandscapeSurface* self, void* /*edx*/) {
    self->CLandscapeSurface::~CLandscapeSurface();
}

framework::CLandscapeSurface::~CLandscapeSurface() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCLandscapeSurface);
    msvc6::GameOperatorDelete(table94);
    msvc6::GameOperatorDelete(table9c);
    msvc6::GameOperatorDelete(colours);
    msvc6::GameOperatorDelete(tableA4);
}

// (The original's slot 2 is a jump to the base class's function, 0x54cbc0,
// hooked in framework/forwarding_thunks.cpp.)
std::uint32_t framework::CLandscapeSurface::RestoreIfLost() { return COffscreenSurface::RestoreIfLost(); }

S3RE_HOOK(0x0054be40, CLandscapeSurface_DeletingDestroy, decltype(&CLandscapeSurface_DeletingDestroy),
          Original_CLandscapeSurface_DeletingDestroy, CLandscapeSurface_DeletingDestroy);

// Purpose: The compiler's deleting destructor of the landscape surface.
framework::CLandscapeSurface* __fastcall CLandscapeSurface_DeletingDestroy(s3re::game::framework::CLandscapeSurface* self, void* /*edx*/, std::uint32_t flags) {
    CLandscapeSurface_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

#if S3RE_WITH_TESTS
namespace {

// Tests: a fake COM interface whose Release logs the call; the surface's
// blocks are fresh game heap blocks per side (so both free real memory);
// the deleting destructors get heap-allocated objects when they delete.

std::vector<std::uint32_t>* g_releaseLog = nullptr;
std::uint8_t* g_releaseBase = nullptr;

std::uint32_t __stdcall FakeRelease(void* surface) {
    g_releaseLog->push_back(0x2e1u);
    g_releaseLog->push_back(static_cast<std::uint32_t>(static_cast<std::uint8_t*>(surface) - g_releaseBase));
    return 7;
}

void* g_releaseVtable[4] = {};

struct DestroyFunctions {
    SurfaceFn release;
    SurfaceFn destroy;
    SurfaceDeletingFn deleting;
    SurfaceFn landscape;
    SurfaceDeletingFn landscapeDeleting;
};

constexpr std::size_t kSurfaceObject = 0xb0;

// A landscape surface with guard bytes after it.
struct GuardedLandscape {
    msvc6::ObjectBytes<CLandscapeSurface> surface;
    std::uint8_t after[kSurfaceObject - sizeof(CLandscapeSurface)];
};
static_assert(sizeof(GuardedLandscape) == kSurfaceObject);

// Runs op on a surface object at `object` (heap memory when it is deleted).
// (The deleting destructors' results as their distance from the object.)
std::uint32_t RunDestroy(const DestroyFunctions& f, int op, GuardedLandscape* object, std::uint32_t flags) {
    framework::CSurface* const surface = object->surface.get();
    switch (op) {
        case 0: return f.release(surface, nullptr);
        case 1: return f.destroy(surface, nullptr);
        case 2: return static_cast<std::uint32_t>(f.deleting(surface, nullptr, flags) - surface);
        case 3: return f.landscape(surface, nullptr);
        default: return static_cast<std::uint32_t>(f.landscapeDeleting(surface, nullptr, flags) - surface);
    }
}

void CompareDestroy(test::Context& ctx, const DestroyFunctions& candidate, int cases) {
    const DestroyFunctions original{reinterpret_cast<SurfaceFn>(Original_DirectX_CSurface_Release), test::AnyFunction(Original_DirectX_CSurface_Destroy),
                                    Original_DirectX_CSurface_DeletingDestroy, test::AnyFunction(Original_CLandscapeSurface_Destroy),
                                    test::AnyFunction(Original_CLandscapeSurface_DeletingDestroy)};
    for (void*& slot : g_releaseVtable) {
        slot = reinterpret_cast<void*>(&FakeRelease);
    }
    std::uint8_t pattern[kSurfaceObject];
    std::uint8_t iface[2][16];
    for (int i = 0; i < cases; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(5));
        const std::uint32_t flags = ctx.rng().Next32();
        const bool deletes = (op == 2 || op == 4) && (flags & 1) != 0;
        const bool noInterface = op != 0 && ctx.rng().Chance(1, 3);
        const bool nullBlocks = ctx.rng().Chance(1, 4);
        ctx.rng().Fill(pattern, sizeof(pattern));
        GuardedLandscape* objects[2];
        GuardedLandscape stackObjects[2];
        std::vector<std::uint32_t> logs[2];
        for (int side = 0; side < 2; ++side) {
            if (deletes) {
                objects[side] = static_cast<GuardedLandscape*>(msvc6::GameOperatorNew(kSurfaceObject));
            } else {
                objects[side] = &stackObjects[side];
            }
            std::memcpy(objects[side], pattern, kSurfaceObject);
            *reinterpret_cast<void**>(iface[side]) = g_releaseVtable;  // fake COM object: vtable at +0
            CLandscapeSurface* const object = objects[side]->surface.get();
            object->createdInterface =
                reinterpret_cast<ddraw::Surface*>(noInterface ? nullptr : iface[side]);
            for (void** table : {&object->table94, &object->table9c, &object->colours, &object->tableA4}) {
                *table = nullBlocks ? nullptr : msvc6::GameOperatorNew(16);
            }
        }
        std::uint32_t results[2];
        for (int side = 0; side < 2; ++side) {
            g_releaseLog = &logs[side];
            g_releaseBase = iface[side];
            results[side] = RunDestroy(side == 0 ? original : candidate, op, objects[side], flags);
        }
        g_releaseLog = nullptr;
        if (op == 1 || op == 3) {
            results[0] = results[1] = 0;
        }
        bool same = S3RE_EXPECT_EQ(results[0], results[1]);
        same &= S3RE_EXPECT(logs[0] == logs[1]);
        if (!deletes) {
            for (int side = 0; side < 2; ++side) {
                CLandscapeSurface* const object = objects[side]->surface.get();
                object->createdInterface = nullptr;  // interface pointers differ per side
                for (void** table : {&object->table94, &object->table9c, &object->colours, &object->tableA4}) {
                    *table = nullptr;  // blocks differ per side
                }
            }
            same &= S3RE_EXPECT_MEM_EQ(objects[0], objects[1], kSurfaceObject);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d", i, op);
            return;
        }
    }
}

std::uint32_t __fastcall WrongRelease(framework::CSurface* self, void* edx) {
    const std::uint32_t r = DirectX_CSurface_Release(self, edx);
    self->pixelFormat[0] = 1;  // wrong: +0x18 not cleared
    return r;
}

}  // namespace

S3RE_TEST(DirectXSurfaceDestroy_MatchOriginal) {
    CompareDestroy(ctx, {reinterpret_cast<SurfaceFn>(&DirectX_CSurface_Release), test::AnyFunction(&DirectX_CSurface_Destroy), &DirectX_CSurface_DeletingDestroy,
                         test::AnyFunction(&CLandscapeSurface_Destroy), test::AnyFunction(&CLandscapeSurface_DeletingDestroy)},
                   5000);
}

S3RE_TEST(DirectXSurfaceDestroy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDestroy(probe, {test::AnyFunction(&WrongRelease), test::AnyFunction(&DirectX_CSurface_Destroy), &DirectX_CSurface_DeletingDestroy,
                           test::AnyFunction(&CLandscapeSurface_Destroy), test::AnyFunction(&CLandscapeSurface_DeletingDestroy)},
                   500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

// ---------------------------------------------------------------------------
// wip/logic-r4: CLandscapeSurface::CLandscapeSurface (0x0054bd30)
// ---------------------------------------------------------------------------
//
// (graphics) thiscall, ret 4, EAX = this: the COffscreenSurface base
//   (0x5bfab0); +0x50, +0x54, +0x84, +0x88, +0x8c, +0x9c = 0, +0x90 = the
//   CGraphicsData; vtable 0x65a520; then its four tables from operator new,
//   each checked with ThrowOutOfMemory (Volker\landscape.cpp): +0x94 0x364
//   bytes ("patternpointer", line 31), +0x9c 1,000,000 ("patterndata", 33),
//   +0xa0 0x202 ("palette", 35), +0xa4 0x10000 ("palettenarray", 37).
//   When a check throws, the unwinding destroys the base (in the original
//   CSurface::~CSurface through the thunk 0x54be60).

namespace {

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;           // fastcall (expression, file; line)
constexpr std::uintptr_t kOperatorNewAddress = 0x0061efb9;

struct LandscapeTable {
    std::size_t field;    // offset in CLandscapeSurface
    std::uint32_t bytes;
    std::uintptr_t name;  // GameText address
    std::uint32_t line;
};

void* GameNew(std::uint32_t bytes) {
    return S3RE_CALL(kOperatorNewAddress, msvc6::Crt_OperatorNew)(bytes);
}

}  // namespace

// Purpose: Creates the landscape surface (the off-screen surface the map's
// terrain is drawn into) and allocates its pattern and palette tables.
s3re::game::framework::CLandscapeSurface* __fastcall CLandscapeSurface_Construct(s3re::game::framework::CLandscapeSurface* self, void* /*edx*/, s3re::game::gfx::CGraphicsData* graphics) {
    return ::new (self) CLandscapeSurface(graphics);
}

framework::CLandscapeSurface::CLandscapeSurface(gfx::CGraphicsData* graphicsData) {
    width = 0;
    height = 0;
    blit = nullptr;
    unk88 = 0;
    unk8c = 0;
    graphics = graphicsData;
    table9c = nullptr;
    S3RE_ORIGINAL_VTABLE(this, kCLandscapeSurface);
    constexpr std::uint32_t kTextureStartsBytes = 217 * sizeof(void*);
    static_assert(sizeof(void*) != 4 || kTextureStartsBytes == 0x364);
    static constexpr LandscapeTable kTables[] = {
        {offsetof(CLandscapeSurface, table94), kTextureStartsBytes, texts::kPatternPointer.original(), 31},
        {offsetof(CLandscapeSurface, table9c), 1000000, texts::kPatternData.original(), 33},
        {offsetof(CLandscapeSurface, colours), 0x202, texts::kPalette.original(), 35},
        {offsetof(CLandscapeSurface, tableA4), 0x10000, texts::kPalettenArray.original(), 37},
    };
    for (const LandscapeTable& table : kTables) {
        void* const block = GameNew(table.bytes);
        RawAt<void*>(this, table.field) = block;
        if (block == nullptr) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(GameText(table.name).c_str(), texts::kLandscapeFile.c_str(),
                                                                 static_cast<std::int32_t>(table.line));
        }
    }
}

using LandscapeConstructFn = decltype(&CLandscapeSurface_Construct);
S3RE_HOOK(0x0054bd30, CLandscapeSurface_Construct, LandscapeConstructFn, Original_CLandscapeSurface_Construct,
          CLandscapeSurface_Construct);

#if S3RE_WITH_TESTS
namespace {

// Tests: operator new is a fake that hands out static blocks (null for the
// chosen calls) and records the sizes; ThrowOutOfMemory a recording fake
// that returns (so both sides go on); the base constructor runs (verified).
// Compared: the object (block pointers as "which call", null or not), the
// log, EAX.

std::vector<std::uint32_t>* g_landscapeLog = nullptr;
std::uint32_t g_failMask = 0;
std::uint32_t g_newCalls = 0;
alignas(16) std::uint8_t g_landscapeBlocks[4][16];

void* __cdecl FakeLandscapeNew(std::uint32_t bytes) {
    const std::uint32_t call = g_newCalls++;
    g_landscapeLog->insert(g_landscapeLog->end(), {0x4e3u, bytes});
    if ((g_failMask >> call & 1) != 0 || call >= 4) {
        return nullptr;
    }
    return g_landscapeBlocks[call];
}

void __fastcall FakeThrowOutOfMemory(const char* expression, const char* file, std::uint32_t line) {
    g_landscapeLog->insert(g_landscapeLog->end(), {0x7e0u, reinterpret_cast<std::uint32_t>(expression),
                                                    reinterpret_cast<std::uint32_t>(file), line});
}

void CompareLandscapeConstruct(test::Context& ctx, LandscapeConstructFn candidate, int cases) {
    std::uint8_t pattern[kSurfaceObject];
    for (int i = 0; i < cases; ++i) {
        ctx.rng().Fill(pattern, sizeof(pattern));
        const std::uint32_t failMask = ctx.rng().Chance(1, 2) ? 0 : ctx.rng().Below(16);
        auto* const graphics = reinterpret_cast<gfx::CGraphicsData*>(static_cast<std::uintptr_t>(ctx.rng().Next32()));
        GuardedLandscape objects[2];
        std::vector<std::uint32_t> logs[2];
        std::uint32_t results[2];
        test::PatchJump(kOperatorNewAddress, reinterpret_cast<const void*>(&FakeLandscapeNew));
        test::PatchJump(kThrowOutOfMemory, reinterpret_cast<const void*>(&FakeThrowOutOfMemory));
        for (int side = 0; side < 2; ++side) {
            std::memcpy(&objects[side], pattern, kSurfaceObject);
            g_landscapeLog = &logs[side];
            g_failMask = failMask;
            g_newCalls = 0;
            const LandscapeConstructFn f = side == 0 ? Original_CLandscapeSurface_Construct : candidate;
            CLandscapeSurface* const object = objects[side].surface.get();
            results[side] = static_cast<std::uint32_t>(f(object, nullptr, graphics) - object);
        }
        test::UnpatchJump(kThrowOutOfMemory);
        test::UnpatchJump(kOperatorNewAddress);
        g_landscapeLog = nullptr;
        bool same = S3RE_EXPECT_EQ(results[0], results[1]);
        same &= S3RE_EXPECT(logs[0] == logs[1]);
        same &= S3RE_EXPECT_MEM_EQ(&objects[0], &objects[1], kSurfaceObject);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, fail mask %u", i, failMask);
            return;
        }
    }
}

// Wrong: +0x9c is not cleared before the allocations (shows when they fail).
framework::CLandscapeSurface* __fastcall WrongLandscapeConstruct(framework::CLandscapeSurface* self, void* edx, s3re::game::gfx::CGraphicsData* graphics) {
    framework::CLandscapeSurface* const result = CLandscapeSurface_Construct(self, edx, graphics);
    self->unk8c = 1;
    return result;
}

}  // namespace

S3RE_TEST(CLandscapeSurface_Construct_MatchesOriginal) {
    CompareLandscapeConstruct(ctx, &CLandscapeSurface_Construct, 2000);
}

S3RE_TEST(CLandscapeSurface_Construct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareLandscapeConstruct(probe, &WrongLandscapeConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
