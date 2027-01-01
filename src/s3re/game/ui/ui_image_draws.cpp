// Drawing the controls that show a GUI image, a sprite or an animation's frame. Each locks the dialogs' surface around
// the drawing; one whose image isn't there draws its fallback.

#include "game/ui/screen_element.h"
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
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

namespace s3re::game {

namespace {

using gfx::Point16;

constexpr std::uint32_t kOpaque = 0xff;          // the draws' alpha (or palette) argument
constexpr std::uint32_t kSpriteScale = 0x10000;  // DrawSprite's last argument (1.0 in 16.16, probably)
constexpr std::int32_t kNone = -1;
constexpr std::uint32_t kNoPicture = 0xffffffff;  // the same, as the controls keep it

using gfx::SurfaceDesc;
using ui::CAnimatedButton;
using ui::CImageButton;
using ui::CStaticColorIndexedFrame;
using ui::CStaticFrame;
using ui::CStaticImage;

// One Draw call's state: what the drawing inside the try block needs.
struct DrawState {
    framework::CSurface* surface;
    const PixelRect* clip;
    SurfaceDesc desc;
    Point16 point;
    gfx::GfxDword sprite;  // the local DrawSprite runs on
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
    try {
        body(state);
    } catch (...) {
        Unlock(state);
        throw;
    }
}

gfx::CGraphicsData& GraphicsData() { return *Dialog_GraphicsData(); }

// The sprite of frame `frame` of animation `file`, drawn (CStaticFrame,
// CImageButton).
void DrawAnimationFrame(DrawState& state, std::uint32_t file, std::int32_t frame) {
    gfx::GfxDword slot{};
    state.sprite = gfx::FrameOf(*GraphicsData().AnimationPointer(&slot, file), frame);
    state.sprite.DrawSprite(&state.desc, &state.point, state.clip, kOpaque, kSpriteScale);
}

std::uint32_t EndStatic(DrawState& state, ui::CScreenElement* element, const PixelRect* b) {
    Unlock(state);
    if (!state.nothingDrawn) {
        return 0;
    }
    return element->CScreenElement::Draw(state.surface, state.clip, b);
}

// CButton's own Draw: nothing.
void CButton_DrawNothing(CButton*, framework::CSurface*, const PixelRect*, const PixelRect*) {}

std::uint32_t EndButton(DrawState& state, CButton* button, const PixelRect* b) {
    Unlock(state);
    if (!state.nothingDrawn) {
        return 0;
    }
    CButton_DrawNothing(button, state.surface, state.clip, b);
    return 0;
}

void StaticImageBody(ControlDrawState<CStaticImage>& state) {
    const auto image = static_cast<std::int32_t>(state.control->image);
    if (image == kNone) {
        state.nothingDrawn = true;
        return;
    }
    gfx::GfxDword slot{};
    gfx::GfxDword* const picture = GraphicsData().GuiImagePointer(&slot, static_cast<std::uint32_t>(image));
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
    return static_cast<std::uint8_t>(button.IsPressed()) != 0 || button.IsChecked() != 0;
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

// Draws a static GUI image (a picture in a menu or dialog).
std::uint32_t ui::CStaticImage::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) {
    ControlDrawState<CStaticImage> state{{surface, clip}, this};
    BeginDraw(state, this);
    LockSurface(state);
    GuardedBody(state, &StaticImageBody);
    return EndStatic(state, this, b);
}

// Draws one frame of a GFX animation as a static picture.
std::uint32_t ui::CStaticFrame::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) {
    ControlDrawState<CStaticFrame> state{{surface, clip}, this};
    BeginDraw(state, this);
    LockSurface(state);
    GuardedBody(state, &StaticFrameBody);
    return EndStatic(state, this, b);
}

// The colour-indexed (player-coloured) frame picture; in this build it draws nothing but its fallback.
std::uint32_t ui::CStaticColorIndexedFrame::Draw(framework::CSurface* surface, const PixelRect* clip,
                                                 const PixelRect* b) {
    ControlDrawState<CStaticColorIndexedFrame> state{{surface, clip}, this};
    BeginDraw(state, this);
    state.nothingDrawn = false;
    gfx::GfxDword unused[2];  // two locals of the original, never drawn
    unused[0].Construct(nullptr);
    unused[1].Construct(nullptr);
    LockSurface(state);
    GuardedBody(state, &ColorIndexedFrameBody);
    return EndStatic(state, this, b);
}

// Draws an animated button's current animation frame.
std::uint32_t ui::CAnimatedButton::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) {
    ControlDrawState<CAnimatedButton> state{{surface, clip}, this};
    BeginDraw(state, Element());
    LockSurface(state);
    GuardedBody(state, &AnimatedButtonBody);
    return EndButton(state, this, b);
}

// Draws an image button: its pressed, hover or normal frame.
std::uint32_t ui::CImageButton::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) {
    ControlDrawState<CImageButton> state{{surface, clip}, this};
    BeginDraw(state, Element());
    LockSurface(state);
    GuardedBody(state, &ImageButtonBody);
    return EndButton(state, this, b);
}

S3RE_METHOD(0x0041d7d0, ui::CStaticImage::Draw);
S3RE_METHOD(0x0041d9e0, ui::CStaticFrame::Draw);
S3RE_METHOD(0x0041dbe0, ui::CStaticColorIndexedFrame::Draw);
S3RE_METHOD(0x0041b2b0, ui::CAnimatedButton::Draw);
S3RE_METHOD(0x0041ad70, ui::CImageButton::Draw);

}  // namespace s3re::game
