// The Draw members (element slot 10) of the UI controls that show a GFX
// image, sprite or animation frame (Dirk\dialog.cpp, wip/dialog-r9). All
// thiscall, (surface, clip rect, b) ret 0xc. Layouts in re/ui_classes.md.
//
// Shared shape: the element's top-left as a Point16 (0x5fdab0; the rect
// from CScreenElement::Rect 0x4156d0, read twice, top first); a zeroed
// DDSURFACEDESC (dwSize 0x6c) locked with CSurface::Lock 0x5bf050(0, &desc,
// 0) (its result not checked); a flag "nothing drawn" = 0; inside a try
// block the drawing (below); then IDirectDrawSurface::Unlock (COM slot
// 0x80 of surface+8) with desc.lpSurface, checked by CSurface::CheckResult
// 0x5bf2e0(hr, "CSurface::DDUnlock") and repeated once when that returns
// DDERR_SURFACELOST. With the flag set: the fallback (below). EAX = the
// fallback's, else the last CheckResult's with AL = 0 (the flag byte). The
// try block's catch (...) unlocks the same way and rethrows; ours unlocks
// in a __finally during the unwind (the same order for any handler above).
//
// CStaticImage::Draw (0x0041d7d0; this = the element): GUI image +0x20; -1:
//   flag. Else CGraphicsData::GuiImagePointer 0x5fac70(&tmp, image) of
//   Dialog::GraphicsData 0x4168c0, then GfxDword::DrawGuiImage 0x5f64c0 on
//   it with (&desc, the point by value, the clip rect by value, 0xff).
//   Fallback: CScreenElement::DrawRect 0x415af0(surface, clip, b).
// CStaticFrame::Draw (0x0041d9e0): file +0x20 and frame +0x24, either -1:
//   flag. Else the animation (AnimationPointer 0x5faaf0(&tmp, file); a
//   pointer to its table): the frame's offset (dword +8 + 4 * frame when 0
//   <= frame < the count byte +7, else the first one at +8) added to the
//   table gives the sprite, GfxDword::DrawSprite 0x5fadb0 on a local
//   holding it with (&desc, &point, clip, 0xff, 0x10000). Fallback:
//   DrawRect.
// CStaticColorIndexedFrame::Draw (0x0041dbe0): two GfxDword locals
//   constructed (0x5fc540 with 0) before the lock; inside: PalettePointer
//   0x5fac10(+0x28, 0xff) (its result unused); flag when +0x20 or +0x24 is
//   -1. Nothing is drawn (the drawing was left out of this build).
//   Fallback: DrawRect.
// CAnimatedButton::Draw (0x0041b2b0; this = a subobject, the element through
//   the vbptr at this-0x64): the current sequence's GFX id (the dword at
//   this-0x14 + 4 * the index at this-0x1c) and the frame (this-0x18),
//   either -1: flag. Else CGraphicsData::GetSequenceFrame 0x5fad50(&tmp,
//   id, frame), SequenceFrame::BodyImage 0x5fd9a0(&tmp2) on its result,
//   DrawSprite on that with (&desc, &point, clip, 0xff, 0x10000). Fallback:
//   0x41abd0 (an empty `ret 0Ch`) on this-0x18, so EAX = the clip
//   rect's address (loaded for its arguments).
// CImageButton::Draw (0x0041ad70; this = a subobject, element vbptr this-0x5c,
//   the CButton part this-0x60; GFX file this-0x14, frames normal
//   this-0x10, pressed this-0xc, hover this-8): pressed (CButton::IsPressed
//   0x41a990 or IsChecked 0x41a9a0) with file and pressed frame: the
//   pressed frame; else neither pressed nor checked (asked again), the
//   mouse inside the element (+0x1d), file and hover frame: the hover
//   frame; else neither (asked again), file and normal frame: the normal
//   frame; else flag. A frame is drawn as in CStaticFrame. Fallback: the
//   empty 0x41abd0 on this-0x10 (EAX = the clip rect's address).

#include "game/graphics/gfx_records.h"
#include "game/framework/surface_access.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/gfx_draw.cpp
void __fastcall GfxDword_DrawSprite(const void* self, void*, const gfx::SurfaceDesc* desc, const std::uint32_t* pos,
                                   const gfx::ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);
void __fastcall GfxDword_DrawGuiImage(const void* self, void*, const gfx::SurfaceDesc* desc, std::uint32_t pos,
                                     gfx::ClipRect clip, std::uint32_t brightness);
// framework/directx_draw.cpp
// framework/framework_constant_slots.cpp
void CMessageQueue_vf02();
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_AnimationPointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
// graphics/gfx_images.cpp
std::uint32_t __fastcall CGraphicsData_GetSequenceFrame(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id,
                                                        std::uint32_t frame);
std::uint32_t __fastcall SequenceFrame_BodyImage(s3re::game::gfx::SequenceFrame* self, void*, std::uint32_t out);
// graphics/graphics_helpers.cpp
void* __fastcall GfxDword_Construct(s3re::game::gfx::GfxDword* self, void*, std::uint32_t value);
void* __fastcall Point16_Construct(s3re::game::gfx::Point16* self, void*, std::uint32_t x, std::uint32_t y);
// ui/screen_element.cpp
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(CButton* self, void*);

namespace {

using gfx::Point16;
constexpr std::uintptr_t kPoint16 = 0x005fdab0;          // Point16::Point16 (ours)
constexpr std::uintptr_t kGraphicsData = 0x004168c0;     // Dialog::GraphicsData (ours)
S3RE_CODE_CONSTANT std::uintptr_t kBodyImage = S3RE_CODE(0x005fd9a0, SequenceFrame_BodyImage);        // SequenceFrame::BodyImage (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDrawGuiImage = S3RE_CODE(0x005f64c0, GfxDword_DrawGuiImage);     // GfxDword::DrawGuiImage (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDrawSprite = S3RE_CODE(0x005fadb0, GfxDword_DrawSprite);       // GfxDword::DrawSprite (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGfxConstruct = S3RE_CODE(0x005fc540, GfxDword_Construct);     // GfxDword::Construct (ours)
constexpr std::uintptr_t kEmptyFallback = 0x0041abd0;    // Win32::CMessageQueue::vf02: `ret 0Ch`

using ddraw::kSurfaceLost;
constexpr std::uint32_t kOpaque = 0xff;             // the draws' alpha (or palette) argument
constexpr std::uint32_t kSpriteScale = 0x10000;     // DrawSprite's last argument (1.0 in 16.16, probably)
constexpr std::int32_t kNone = -1;
constexpr std::uint32_t kNoPicture = 0xffffffff;  // the same, as the controls keep it

using gfx::SurfaceDesc;
using ui::CAnimatedButton;
using ui::CImageButton;
using ui::CStaticColorIndexedFrame;
using ui::CStaticFrame;
using ui::CStaticImage;
using ui::ElementPlace;
using ui::ObjectFromElement;

#pragma pack(push, 1)

// The animation table AnimationPointer leads to: a count byte at +7 and
// the frames' offsets (from the table) at +8.
struct AnimationTable {
    std::uint8_t unk00[7];
    std::uint8_t frame_count;  // +0x07
    std::uint32_t offsets[1];  // +0x08
};
#pragma pack(pop)

struct ClipRect {  // passed by value to DrawGuiImage
    RECT rect;
};

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Thiscall5 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d, std::uint32_t e);
using DrawGuiImageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, SurfaceDesc* desc, Point16 point,
                                                  ClipRect clip, std::uint32_t alpha);

// One Draw call's state: what the drawing inside the try block needs.
struct DrawState {
    void* control;  // the object drawn
    framework::CSurface* surface;
    const RECT* clip;
    SurfaceDesc desc;
    Point16 point;
    std::uint32_t scratch[2];  // the callees' out locals
    std::uint32_t sprite;      // the GfxDword local DrawSprite runs on
    bool nothingDrawn;
};

void BeginDraw(DrawState& state, ui::CScreenElement* element) {
    const RECT* rect = element->Rect();
    const auto top = static_cast<std::uint16_t>(rect->top);
    rect = element->Rect();
    S3RE_CALL(kPoint16, Point16_Construct)(&state.point, nullptr, static_cast<std::uint16_t>(rect->left), top);
}

void LockSurface(DrawState& state) {
    std::memset(&state.desc, 0, sizeof(state.desc));
    state.nothingDrawn = false;
    state.desc.size = sizeof(state.desc);
    state.surface->Lock(nullptr, &state.desc, 0);
}

std::uint32_t Unlock(const DrawState& state) {
    return static_cast<std::uint32_t>(ddraw::UnlockChecked(state.surface, state.desc.surface));
}

using BodyFn = void (*)(DrawState& state);

// The try block: the body, unlocking when an exception leaves it.
void GuardedBody(DrawState& state, BodyFn body) {
    __try {
        body(state);
    } __finally {
        if (AbnormalTermination()) {
            Unlock(state);
        }
    }
}

gfx::CGraphicsData& GraphicsData() {
    using Fn = gfx::CGraphicsData*(__stdcall*)();
    return *S3RE_CALL_AS(kGraphicsData, Dialog_GraphicsData, Fn)();
}

// The sprite of frame `frame` of animation `file`, drawn (CStaticFrame,
// CImageButton).
void DrawAnimationFrame(DrawState& state, std::uint32_t file, std::int32_t frame) {
    const std::uint32_t tableAddress =
        GraphicsData().AnimationPointer(AddressOf(&state.scratch[0]), file);
    const std::uint32_t table = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(tableAddress));
    const auto* animation = reinterpret_cast<const AnimationTable*>(static_cast<std::uintptr_t>(table));
    const std::uint32_t offset =
        frame >= 0 && frame < animation->frame_count ? animation->offsets[frame] : animation->offsets[0];
    state.sprite = offset + table;
    S3RE_CALL_AS(kDrawSprite, GfxDword_DrawSprite, Thiscall5)(AddressOf(&state.sprite), nullptr, AddressOf(&state.desc),
                                             AddressOf(&state.point), AddressOf(state.clip), kOpaque, kSpriteScale);
}

std::uint32_t EndStatic(DrawState& state, std::uint32_t b) {
    const std::uint32_t result = Unlock(state);
    if (!state.nothingDrawn) {
        return result & 0xffffff00u;
    }
    return static_cast<ui::CScreenElement*>(state.control)
        ->DrawRect(reinterpret_cast<s3re::game::framework::CSurface*>(AddressOf(state.surface)), state.clip,
                   reinterpret_cast<const RECT*>(b));
}

// The buttons' fallback is an empty function (`ret 0Ch`, called on
// the CButton part): EAX keeps what the call's setup left in it, the clip
// rect's address.
std::uint32_t EndButton(DrawState& state, CButton* button, std::uint32_t b) {
    const std::uint32_t result = Unlock(state);
    if (!state.nothingDrawn) {
        return result & 0xffffff00u;
    }
    using EmptyFn = void(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface, std::uint32_t clip,
                                      std::uint32_t b);
    S3RE_CALL_AS(kEmptyFallback, CMessageQueue_vf02, EmptyFn)(
        ElementPlace(button), nullptr, AddressOf(state.surface), AddressOf(state.clip), b);
    return AddressOf(state.clip);
}

void StaticImageBody(DrawState& state) {
    const auto image = static_cast<std::int32_t>(static_cast<const CStaticImage*>(state.control)->image);
    if (image == kNone) {
        state.nothingDrawn = true;
        return;
    }
    const std::uint32_t gfx = GraphicsData().GuiImagePointer(AddressOf(&state.scratch[0]), static_cast<std::uint32_t>(image));
    ClipRect clip{*state.clip};
    S3RE_CALL_AS(kDrawGuiImage, GfxDword_DrawGuiImage, DrawGuiImageFn)(gfx, nullptr, &state.desc, state.point, clip, kOpaque);
}

void StaticFrameBody(DrawState& state) {
    const auto& picture = *static_cast<const CStaticFrame*>(state.control);
    const auto file = static_cast<std::int32_t>(picture.file);
    const auto frame = static_cast<std::int32_t>(picture.frame);
    if (file == kNone || frame == kNone) {
        state.nothingDrawn = true;
        return;
    }
    DrawAnimationFrame(state, static_cast<std::uint32_t>(file), frame);
}

void ColorIndexedFrameBody(DrawState& state) {
    const auto& picture = *static_cast<const CStaticColorIndexedFrame*>(state.control);
    GraphicsData().PalettePointer(picture.colour, kOpaque);
    if (picture.file == kNoPicture || picture.frame == kNoPicture) {
        state.nothingDrawn = true;
    }
}

void AnimatedButtonBody(DrawState& state) {
    const auto& button = *static_cast<const CAnimatedButton*>(state.control);
    const std::uint32_t sequence = button.sequences[static_cast<std::int32_t>(button.state)];
    const std::uint32_t frame = button.frame;
    if (sequence == kNoPicture || frame == kNoPicture) {
        state.nothingDrawn = true;
        return;
    }
    const std::uint32_t sequenceFrame =
        GraphicsData().GetSequenceFrame(AddressOf(&state.scratch[1]), sequence, frame);
    const std::uint32_t body = S3RE_CALL(kBodyImage, SequenceFrame_BodyImage)(reinterpret_cast<s3re::game::gfx::SequenceFrame*>(sequenceFrame),
                                                                              nullptr, AddressOf(&state.scratch[0]));
    S3RE_CALL_AS(kDrawSprite, GfxDword_DrawSprite, Thiscall5)(body, nullptr, AddressOf(&state.desc), AddressOf(&state.point),
                                             AddressOf(state.clip), kOpaque, kSpriteScale);
}

bool PressedOrChecked(CButton& button) {
    return static_cast<std::uint8_t>(button.IsPressed()) != 0 || static_cast<std::uint8_t>(button.IsChecked()) != 0;
}

void ImageButtonBody(DrawState& state) {
    CImageButton& button = *static_cast<CImageButton*>(state.control);
    if (PressedOrChecked(button) && button.file != kNoPicture && button.pressed != kNoPicture) {
        DrawAnimationFrame(state, button.file, static_cast<std::int32_t>(button.pressed));
        return;
    }
    if (!PressedOrChecked(button) && button.Element()->mouse_inside != 0 && button.file != kNoPicture &&
        button.hover != kNoPicture) {
        DrawAnimationFrame(state, button.file, static_cast<std::int32_t>(button.hover));
        return;
    }
    if (!PressedOrChecked(button) && button.file != kNoPicture && button.normal != kNoPicture) {
        DrawAnimationFrame(state, button.file, static_cast<std::int32_t>(button.normal));
        return;
    }
    state.nothingDrawn = true;
}

}  // namespace

using DrawFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, framework::CSurface* surface, const RECT* clip,
                                          const RECT* b);

// Purpose: Draws a static GUI image (a picture in a menu or dialog).
std::uint32_t __fastcall CStaticImage_Draw(s3re::game::ui::CScreenElement* self, void*, framework::CSurface* surface, const RECT* clip,
                                           const RECT* b) {
    DrawState state{reinterpret_cast<void*>(self), surface, clip};
    BeginDraw(state, self);
    LockSurface(state);
    GuardedBody(state, &StaticImageBody);
    return EndStatic(state, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b)));
}

// Purpose: Draws one frame of a GFX animation as a static picture.
std::uint32_t __fastcall CStaticFrame_Draw(s3re::game::ui::CScreenElement* self, void*, framework::CSurface* surface, const RECT* clip,
                                           const RECT* b) {
    DrawState state{reinterpret_cast<void*>(self), surface, clip};
    BeginDraw(state, self);
    LockSurface(state);
    GuardedBody(state, &StaticFrameBody);
    return EndStatic(state, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b)));
}

// Purpose: The colour-indexed (player-coloured) frame picture; in this
// build it draws nothing but its fallback.
std::uint32_t __fastcall CStaticColorIndexedFrame_Draw(s3re::game::ui::CScreenElement* self, void*, framework::CSurface* surface,
                                                       const RECT* clip, const RECT* b) {
    DrawState state{reinterpret_cast<void*>(self), surface, clip};
    BeginDraw(state, self);
    state.nothingDrawn = false;
    S3RE_CALL(kGfxConstruct, GfxDword_Construct)(reinterpret_cast<s3re::game::gfx::GfxDword*>(&state.scratch[0]), nullptr, 0);
    S3RE_CALL(kGfxConstruct, GfxDword_Construct)(reinterpret_cast<s3re::game::gfx::GfxDword*>(&state.scratch[1]), nullptr, 0);
    LockSurface(state);
    GuardedBody(state, &ColorIndexedFrameBody);
    return EndStatic(state, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b)));
}

// Purpose: Draws an animated button's current animation frame.
std::uint32_t __fastcall CAnimatedButton_Draw(std::uintptr_t self, void*, framework::CSurface* surface, const RECT* clip,
                                              const RECT* b) {
    auto* const button = ObjectFromElement<CAnimatedButton>(self);
    DrawState state{button, surface, clip};
    BeginDraw(state, button->Element());
    LockSurface(state);
    GuardedBody(state, &AnimatedButtonBody);
    return EndButton(state, button, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b)));
}

// Purpose: Draws an image button: its pressed, hover or normal frame.
std::uint32_t __fastcall CImageButton_Draw(std::uintptr_t self, void*, framework::CSurface* surface, const RECT* clip,
                                           const RECT* b) {
    auto* const button = ObjectFromElement<CImageButton>(self);
    DrawState state{button, surface, clip};
    BeginDraw(state, button->Element());
    LockSurface(state);
    GuardedBody(state, &ImageButtonBody);
    return EndButton(state, button, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b)));
}

S3RE_HOOK(0x0041d7d0, CStaticImage_Draw, decltype(&CStaticImage_Draw), Original_CStaticImage_Draw, CStaticImage_Draw);
S3RE_HOOK(0x0041d9e0, CStaticFrame_Draw, decltype(&CStaticFrame_Draw), Original_CStaticFrame_Draw, CStaticFrame_Draw);
S3RE_HOOK(0x0041dbe0, CStaticColorIndexedFrame_Draw, decltype(&CStaticColorIndexedFrame_Draw), Original_CStaticColorIndexedFrame_Draw,
          CStaticColorIndexedFrame_Draw);
S3RE_HOOK(0x0041b2b0, CAnimatedButton_Draw, DrawFn, Original_CAnimatedButton_Draw, CAnimatedButton_Draw);
S3RE_HOOK(0x0041ad70, CImageButton_Draw, DrawFn, Original_CImageButton_Draw,
          CImageButton_Draw);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): `this` at kThis (the buttons' element
// behind its vbptr), the surface at kSurface with a fake COM object at +8
// (Unlock recorded), the clip rect at kClip. Rect and Point16 run (ours);
// the other callees are recording stubs. Callees whose pointer arguments
// are uninitialized stack locals record only their values; DrawSprite and
// DrawGuiImage record the sprite (DrawSprite's `this` is a stack local
// holding it), the locked surface pointer of the description and the
// point's value. Lock writes a surface pointer into the description,
// CheckResult answers DDERR_SURFACELOST now and then, AnimationPointer
// leads to an animation table in the buffer. The catch (...) paths are not
// reached here (no callee throws).
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kIsChecked = 0x0041a9a0;        // CButton::IsChecked (ours)

constexpr std::uintptr_t kIsPressed = 0x0041a990;        // CButton::IsPressed (ours)

S3RE_CODE_CONSTANT std::uintptr_t kSequenceFrame = S3RE_CODE(0x005fad50, CGraphicsData_GetSequenceFrame);    // CGraphicsData::GetSequenceFrame (ours)

constexpr std::uintptr_t kPalettePointer = 0x005fac10;   // CGraphicsData::PalettePointer (ours)

S3RE_CODE_CONSTANT std::uintptr_t kAnimationPointer = S3RE_CODE(0x005faaf0, CGraphicsData_AnimationPointer);  // CGraphicsData::AnimationPointer (ours)

S3RE_CODE_CONSTANT std::uintptr_t kGuiImagePointer = S3RE_CODE(0x005fac70, CGraphicsData_GuiImagePointer);  // CGraphicsData::GuiImagePointer (ours)

S3RE_CODE_CONSTANT std::uintptr_t kCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSurface_CheckResult);      // DirectX::CSurface::CheckResult (ours)

constexpr std::uintptr_t kSurfaceLock = 0x005bf050;      // DirectX::CSurface::Lock (ours)

constexpr std::uintptr_t kElementDrawRect = 0x00415af0;  // CScreenElement::DrawRect (ours)

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: fields before a virtual base, see the header
    return *reinterpret_cast<T*>(self + offset);
}

std::uintptr_t ElementBehind(std::uintptr_t self, std::int32_t vbptr) {
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(self + vbptr);
    return self + vbptr + vbtable[1];
}

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kSurface = 0x2000;
constexpr std::size_t kCom = 0x2100;
constexpr std::size_t kClip = 0x2200;
constexpr std::size_t kTablePointer = 0x2300;  // what AnimationPointer returns
constexpr std::size_t kTable = 0x2400;         // the animation table
constexpr std::uint32_t kSpriteId = 0xc0000100u;
constexpr std::uint32_t kGuiImageId = 0xc0000200u;

std::uint32_t Hash(const kit::Call& call) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    return hash ^ call.self ^ (hash >> 11);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    const std::uint32_t hash = Hash(call);
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    if (call.callee == kSurfaceLock) {
        reinterpret_cast<SurfaceDesc*>(static_cast<std::uintptr_t>(raw[1]))->surface =
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(hash));
        return hash;
    }
    if (call.callee == kCheckResult) {
        return hash % 3 == 0 ? kSurfaceLost : hash;
    }
    if (call.callee == kAnimationPointer) {
        return base + static_cast<std::uint32_t>(kTablePointer);
    }
    if (call.callee == kIsPressed || call.callee == kIsChecked) {
        // AL from a random byte of the button (false two times in three).
        const std::uint8_t flag = *reinterpret_cast<const std::uint8_t*>(
            kit::Current().base + (call.self - 0xbe000000u) + (call.callee == kIsPressed ? 0x49 : 0x4a));
        return flag % 3 == 0 ? hash | 1 : hash & 0xffffff00u;
    }
    return hash;
}

template <std::size_t>
using Dword = std::uint32_t;

// thiscall callee whose arguments are not followed (output locals).
template <std::uint32_t Id, std::size_t... I>
std::uint32_t __fastcall ValueStub(std::uint32_t self, void*, Dword<I>... args) {
    const std::uint32_t values[sizeof...(I) + 1] = {args..., 0};
    return kit::Record(Id, self, values, sizeof...(I), false);
}

template <std::uint32_t Id, std::size_t... I>
const void* ValueStubFor(std::index_sequence<I...>) {
    return reinterpret_cast<const void*>(&ValueStub<Id, I...>);
}

std::uint32_t SpriteOf(std::uint32_t self) {
    return kit::OnStack(self) ? *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(self)) : self;
}

std::uint32_t __fastcall SpriteStub(std::uint32_t self, void*, const SurfaceDesc* desc, const Point16* point,
                                    std::uint32_t clip, std::uint32_t alpha, std::uint32_t scale) {
    std::uint32_t pointValue;
    std::memcpy(&pointValue, point, 4);
    const std::uint32_t values[6] = {
        desc->size, reinterpret_cast<std::uint32_t>(desc->surface), pointValue, clip, alpha, scale};
    return kit::Record(kSpriteId, SpriteOf(self), values, 6, false);
}

std::uint32_t __fastcall GuiImageStub(std::uint32_t self, void*, const SurfaceDesc* desc, Point16 point,
                                      ClipRect clip, std::uint32_t alpha) {
    std::uint32_t pointValue;
    std::memcpy(&pointValue, &point, 4);
    const std::uint32_t values[8] = {desc->size,
                                     reinterpret_cast<std::uint32_t>(desc->surface),
                                     pointValue,
                                     static_cast<std::uint32_t>(clip.rect.left),
                                     static_cast<std::uint32_t>(clip.rect.top),
                                     static_cast<std::uint32_t>(clip.rect.right),
                                     static_cast<std::uint32_t>(clip.rect.bottom),
                                     alpha};
    return kit::Record(kGuiImageId, self, values, 8, false);
}

std::uint32_t SmallOrNone(test::Rng& r) {
    return r.Chance(1, 4) ? 0xffffffffu : r.Chance(1, 8) ? r.Next32() & 0x7fffffffu : r.Below(6);
}

void CommonSetup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kSurface + 8, kCom);
    kit::FakeComObject(b, kCom);
    kit::Link(b, kTablePointer, kTable);
    b[kTable + 7] = static_cast<std::uint8_t>(r.Below(6));
    for (int k = 0; k < 6; ++k) {
        kit::Put(b, kTable + 8 + 4 * k, r.Below(0x100));
    }
}

void StaticSetup(test::Rng& r, std::uint8_t* b) {
    CommonSetup(r, b);
    for (int offset : {0x20, 0x24, 0x28}) {
        kit::Put(b, kThis + offset, SmallOrNone(r));
    }
}

void ButtonSetup(test::Rng& r, std::uint8_t* b, std::int32_t vbptr) {
    CommonSetup(r, b);
    const std::size_t element = kit::VbPtr(b, kThis + vbptr, 0x400, 0);
    b[element + offsetof(ui::CScreenElement, mouse_inside)] = static_cast<std::uint8_t>(r.Below(2));
    kit::Put(b, kThis - 0x1c, r.Below(4));
    for (int offset = -0x18; offset < 0; offset += 4) {
        kit::Put(b, kThis + offset, SmallOrNone(r));
    }
}

struct Members {
    DrawFn draws[5] = {test::AnyFunction(&CStaticImage_Draw), test::AnyFunction(&CStaticFrame_Draw), test::AnyFunction(&CStaticColorIndexedFrame_Draw), &CAnimatedButton_Draw,
                       &CImageButton_Draw};
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kSurfaceLock, 3>()
        .This<kCheckResult, 2>()
        .Std<kGraphicsData, 0>()
        .This<kPalettePointer, 2>()
        .This<kElementDrawRect, 3>()
        .This<kIsPressed, 0>()
        .This<kIsChecked, 0>();
    const std::pair<std::uintptr_t, const void*> valueStubs[] = {
        {kGuiImagePointer, ValueStubFor<kGuiImagePointer>(std::make_index_sequence<2>{})},
        {kAnimationPointer, ValueStubFor<kAnimationPointer>(std::make_index_sequence<2>{})},
        {kSequenceFrame, ValueStubFor<kSequenceFrame>(std::make_index_sequence<3>{})},
        {kBodyImage, ValueStubFor<kBodyImage>(std::make_index_sequence<1>{})},
        {kGfxConstruct, ValueStubFor<kGfxConstruct>(std::make_index_sequence<1>{})},
        {kDrawSprite, reinterpret_cast<const void*>(&SpriteStub)},
        {kDrawGuiImage, reinterpret_cast<const void*>(&GuiImageStub)},
    };
    for (const auto& stub : valueStubs) {
        test::PatchJump(static_cast<std::uint32_t>(stub.first), stub.second);
    }
    const DrawFn originals[5] = {test::AnyFunction(Original_CStaticImage_Draw), test::AnyFunction(Original_CStaticFrame_Draw),
                                 test::AnyFunction(Original_CStaticColorIndexedFrame_Draw), Original_CAnimatedButton_Draw,
                                 Original_CImageButton_Draw};
    const char* names[5] = {"CStaticImage", "CStaticFrame", "CStaticColorIndexedFrame", "CAnimatedButton",
                            "CImageButton"};
    for (int k = 0; k < 5; ++k) {
        auto setup = [k](test::Rng& r, std::uint8_t* b) {
            if (k < 3) {
                StaticSetup(r, b);
            } else {
                ButtonSetup(r, b, k == 3 ? -0x64 : -0x5c);
            }
        };
        auto call = [](DrawFn draw) {
            return [draw](std::uintptr_t base, test::Rng& r) {
                return draw(base + kThis, nullptr, reinterpret_cast<s3re::game::framework::CSurface*>(base + kSurface), reinterpret_cast<const RECT*>(base + kClip),
                            reinterpret_cast<const RECT*>(r.Next32()));
            };
        };
        kit::Compare(ctx, names[k], cases, setup, call(originals[k]), call(ours.draws[k]), 0xffffffffu, &Effect);
    }
    for (const auto& stub : valueStubs) {
        test::UnpatchJump(static_cast<std::uint32_t>(stub.first));
    }
}

std::uint32_t __fastcall WrongStaticFrame(s3re::game::ui::CScreenElement* self, void* edx, framework::CSurface* surface, const RECT* clip,
                                          const RECT* b) {
    Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), 0x24) += 1;  // the next frame
    const std::uint32_t result = CStaticFrame_Draw(self, edx, surface, clip, b);
    Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), 0x24) -= 1;
    return result;
}
std::uint32_t __fastcall WrongStaticImage(s3re::game::ui::CScreenElement* self, void* edx, framework::CSurface* surface, const RECT* clip,
                                          const RECT* b) {
    return CStaticImage_Draw(self, edx, surface, clip,
                             reinterpret_cast<const RECT*>(reinterpret_cast<std::uintptr_t>(b) ^ 1));  // b passed on wrongly
}
std::uint32_t __fastcall WrongColorIndexed(s3re::game::ui::CScreenElement* self, void* edx, framework::CSurface* surface, const RECT* clip,
                                           const RECT* b) {
    CStaticColorIndexedFrame_Draw(self, edx, surface, clip, b);
    return 0;
}
std::uint32_t __fastcall WrongAnimated(std::uintptr_t self, void* edx, framework::CSurface* surface, const RECT* clip,
                                       const RECT* b) {
    Field<std::int32_t>(self, -0x1c) ^= 1;  // the other sequence
    const std::uint32_t result = CAnimatedButton_Draw(self, edx, surface, clip, b);
    Field<std::int32_t>(self, -0x1c) ^= 1;
    return result;
}
std::uint32_t __fastcall WrongImageButton(std::uintptr_t self, void* edx, framework::CSurface* surface, const RECT* clip,
                                          const RECT* b) {
    std::swap(Field<std::int32_t>(self, -8), Field<std::int32_t>(self, -0x10));  // hover and normal frames swapped
    const std::uint32_t result = CImageButton_Draw(self, edx, surface, clip, b);
    std::swap(Field<std::int32_t>(self, -8), Field<std::int32_t>(self, -0x10));
    return result;
}

}  // namespace

S3RE_TEST(UiImageDraws_MatchOriginal) {
    CompareAll(ctx, Members{}, 800);
}

S3RE_TEST(UiImageDraws_ComparisonDetectsWrongImplementation) {
    const DrawFn wrongs[5] = {test::AnyFunction(&WrongStaticImage), test::AnyFunction(&WrongStaticFrame), test::AnyFunction(&WrongColorIndexed), test::AnyFunction(&WrongAnimated),
                              test::AnyFunction(&WrongImageButton)};
    for (int k = 0; k < 5; ++k) {
        Members wrong;
        wrong.draws[k] = wrongs[k];
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong Draw %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
