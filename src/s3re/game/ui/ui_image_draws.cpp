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
#include "game/graphics/gfx_lookup.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "game/graphics/gfx_lookup.h"
#include "msvc6/leftover_register.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/gfx_draw.cpp
void __fastcall GfxDword_DrawSprite(s3re::game::gfx::GfxDword* self, void*, const gfx::SurfaceDesc* desc, const s3re::game::gfx::Point16* pos,
                                   const gfx::ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);
void __fastcall GfxDword_DrawGuiImage(s3re::game::gfx::GfxDword* self, void*, const gfx::SurfaceDesc* desc, s3re::game::gfx::Point16 pos,
                                     gfx::ClipRect clip, std::uint32_t brightness);
// framework/directx_draw.cpp
// framework/framework_constant_slots.cpp
void CMessageQueue_vf02();
// framework/framework_small.cpp
s3re::game::gfx::GfxDword* __fastcall CGraphicsData_AnimationPointer(gfx::CGraphicsData* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t id);
s3re::game::gfx::GfxDword* __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t id);
// graphics/gfx_images.cpp
s3re::game::gfx::SequenceFrame* __fastcall CGraphicsData_GetSequenceFrame(gfx::CGraphicsData* self, void*, s3re::game::gfx::SequenceFrame* out, std::uint32_t id,
                                                        std::uint32_t frame);
s3re::game::gfx::GfxDword* __fastcall SequenceFrame_BodyImage(s3re::game::gfx::SequenceFrame* self, void*, s3re::game::gfx::GfxDword* out);
// graphics/graphics_helpers.cpp
s3re::game::gfx::GfxDword* __fastcall GfxDword_Construct(s3re::game::gfx::GfxDword* self, void*, const std::uint8_t* value);
// ui/screen_element.cpp
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(CButton* self, void*);

namespace {

using gfx::Point16;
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

// One Draw call's state: what the drawing inside the try block needs.
struct DrawState {
    framework::CSurface* surface;
    const PixelRect* clip;
    SurfaceDesc desc;
    Point16 point;
    gfx::GfxDword sprite;      // the local DrawSprite runs on
    bool nothingDrawn;
};

// ... and the control drawn.
template <class Control>
struct ControlDrawState : DrawState {
    Control* control;
};

void BeginDraw(DrawState& state, ui::CScreenElement* element) {
    const PixelRect* rect = element->Rect();
    const auto top = static_cast<std::uint16_t>(rect->top);
    rect = element->Rect();
    static_cast<gfx::Point16*>(&state.point)->Construct(static_cast<std::uint16_t>(rect->left), top);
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

// The try block: the body, unlocking when an exception leaves it.
template <class Control>
void GuardedBody(ControlDrawState<Control>& state, void (*body)(ControlDrawState<Control>& state)) {
    S3RE_TRY {
        body(state);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unlock(state);
        }
    } S3RE_END;
}

gfx::CGraphicsData& GraphicsData() {
    return *S3RE_CALL(kGraphicsData, Dialog_GraphicsData)();
}

// The sprite of frame `frame` of animation `file`, drawn (CStaticFrame,
// CImageButton).
void DrawAnimationFrame(DrawState& state, std::uint32_t file, std::int32_t frame) {
    gfx::GfxDword slot{};
    state.sprite = gfx::FrameOf(*GraphicsData().AnimationPointer(&slot, file), frame);
    state.sprite.DrawSprite(&state.desc, &state.point, state.clip, kOpaque, kSpriteScale);
}

std::uint32_t EndStatic(DrawState& state, ui::CScreenElement* element, const PixelRect* b) {
    const std::uint32_t result = Unlock(state);
    if (!state.nothingDrawn) {
        return result & 0xffffff00u;
    }
    return element->CScreenElement::Draw(state.surface, state.clip, b);
}

// CButton's own Draw: the shared empty function 0x41abd0 (`ret 0Ch`).
void __fastcall CButton_DrawNothing(ui::ElementThis<CButton>*, void*, framework::CSurface*, const PixelRect*, const PixelRect*) {}
S3RE_FOLDED(0x0041abd0, CMessageQueue_vf02, CButton_DrawNothing);

// The buttons' fallback is an empty function (`ret 0Ch`, called on
// the CButton part): EAX keeps what the call's setup left in it, the clip
// rect's address.
std::uint32_t EndButton(DrawState& state, CButton* button, const PixelRect* b) {
    const std::uint32_t result = Unlock(state);
    if (!state.nothingDrawn) {
        return result & 0xffffff00u;
    }
    S3RE_CALL(kEmptyFallback, CButton_DrawNothing)(ElementPlace(button), nullptr, state.surface, state.clip, b);
    return msvc6::PointerLeftover(state.clip);
}

void StaticImageBody(ControlDrawState<CStaticImage>& state) {
    const auto image = static_cast<std::int32_t>(state.control->image);
    if (image == kNone) {
        state.nothingDrawn = true;
        return;
    }
    gfx::GfxDword slot{};
    gfx::GfxDword* const picture =
        GraphicsData().GuiImagePointer(&slot, static_cast<std::uint32_t>(image));
    picture->DrawGuiImage(&state.desc, state.point, *state.clip, kOpaque);
}

void StaticFrameBody(ControlDrawState<CStaticFrame>& state) {
    const CStaticFrame& picture = *state.control;
    const auto file = static_cast<std::int32_t>(picture.file);
    const auto frame = static_cast<std::int32_t>(picture.frame);
    if (file == kNone || frame == kNone) {
        state.nothingDrawn = true;
        return;
    }
    DrawAnimationFrame(state, static_cast<std::uint32_t>(file), frame);
}

void ColorIndexedFrameBody(ControlDrawState<CStaticColorIndexedFrame>& state) {
    const CStaticColorIndexedFrame& picture = *state.control;
    GraphicsData().PalettePointer(picture.colour, kOpaque);
    if (picture.file == kNoPicture || picture.frame == kNoPicture) {
        state.nothingDrawn = true;
    }
}

void AnimatedButtonBody(ControlDrawState<CAnimatedButton>& state) {
    const CAnimatedButton& button = *state.control;
    const std::uint32_t sequence = button.sequences[static_cast<std::int32_t>(button.state)];
    const std::uint32_t frame = button.frame;
    if (sequence == kNoPicture || frame == kNoPicture) {
        state.nothingDrawn = true;
        return;
    }
    gfx::SequenceFrame slot;
    gfx::GfxDword image{};
    GraphicsData()
        .GetSequenceFrame(&slot, sequence, frame)
        ->BodyImage(&image)
        ->DrawSprite(&state.desc, &state.point, state.clip, kOpaque, kSpriteScale);
}

bool PressedOrChecked(CButton& button) {
    return static_cast<std::uint8_t>(button.IsPressed()) != 0 || static_cast<std::uint8_t>(button.IsChecked()) != 0;
}

void ImageButtonBody(ControlDrawState<CImageButton>& state) {
    CImageButton& button = *state.control;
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

using DrawFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, framework::CSurface* surface, const PixelRect* clip,
                                          const PixelRect* b);

// Purpose: Draws a static GUI image (a picture in a menu or dialog).
std::uint32_t __fastcall CStaticImage_Draw(s3re::game::ui::CStaticImage* self, void*, framework::CSurface* surface, const PixelRect* clip,
                                           const PixelRect* b) {
    ControlDrawState<CStaticImage> state{{surface, clip}, self};
    BeginDraw(state, self);
    LockSurface(state);
    GuardedBody(state, &StaticImageBody);
    return EndStatic(state, self, b);
}

// Purpose: Draws one frame of a GFX animation as a static picture.
std::uint32_t __fastcall CStaticFrame_Draw(s3re::game::ui::CStaticFrame* self, void*, framework::CSurface* surface, const PixelRect* clip,
                                           const PixelRect* b) {
    ControlDrawState<CStaticFrame> state{{surface, clip}, self};
    BeginDraw(state, self);
    LockSurface(state);
    GuardedBody(state, &StaticFrameBody);
    return EndStatic(state, self, b);
}

// Purpose: The colour-indexed (player-coloured) frame picture; in this
// build it draws nothing but its fallback.
std::uint32_t __fastcall CStaticColorIndexedFrame_Draw(s3re::game::ui::CStaticColorIndexedFrame* self, void*, framework::CSurface* surface,
                                                       const PixelRect* clip, const PixelRect* b) {
    ControlDrawState<CStaticColorIndexedFrame> state{{surface, clip}, self};
    BeginDraw(state, self);
    state.nothingDrawn = false;
    gfx::GfxDword unused[2];  // two locals of the original, never drawn
    unused[0].Construct(0);
    unused[1].Construct(0);
    LockSurface(state);
    GuardedBody(state, &ColorIndexedFrameBody);
    return EndStatic(state, self, b);
}

// Purpose: Draws an animated button's current animation frame.
std::uint32_t __fastcall CAnimatedButton_Draw(ui::ElementThis<ui::CAnimatedButton>* self, void*, framework::CSurface* surface, const PixelRect* clip,
                                              const PixelRect* b) {
    auto* const button = ObjectFromElement<CAnimatedButton>(self);
    ControlDrawState<CAnimatedButton> state{{surface, clip}, button};
    BeginDraw(state, button->Element());
    LockSurface(state);
    GuardedBody(state, &AnimatedButtonBody);
    return EndButton(state, button, b);
}

// Purpose: Draws an image button: its pressed, hover or normal frame.
std::uint32_t __fastcall CImageButton_Draw(ui::ElementThis<ui::CImageButton>* self, void*, framework::CSurface* surface, const PixelRect* clip,
                                           const PixelRect* b) {
    auto* const button = ObjectFromElement<CImageButton>(self);
    ControlDrawState<CImageButton> state{{surface, clip}, button};
    BeginDraw(state, button->Element());
    LockSurface(state);
    GuardedBody(state, &ImageButtonBody);
    return EndButton(state, button, b);
}

S3RE_HOOK(0x0041d7d0, CStaticImage_Draw, decltype(&CStaticImage_Draw), Original_CStaticImage_Draw, CStaticImage_Draw);
S3RE_HOOK(0x0041d9e0, CStaticFrame_Draw, decltype(&CStaticFrame_Draw), Original_CStaticFrame_Draw, CStaticFrame_Draw);
S3RE_HOOK(0x0041dbe0, CStaticColorIndexedFrame_Draw, decltype(&CStaticColorIndexedFrame_Draw), Original_CStaticColorIndexedFrame_Draw,
          CStaticColorIndexedFrame_Draw);
S3RE_HOOK(0x0041b2b0, CAnimatedButton_Draw, decltype(&CAnimatedButton_Draw), Original_CAnimatedButton_Draw, CAnimatedButton_Draw);
S3RE_HOOK(0x0041ad70, CImageButton_Draw, decltype(&CImageButton_Draw), Original_CImageButton_Draw,
          CImageButton_Draw);

}  // namespace s3re::game
