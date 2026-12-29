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
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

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

}  // namespace s3re::game
