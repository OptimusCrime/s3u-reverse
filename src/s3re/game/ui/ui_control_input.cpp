// Mouse and timer handlers of two controls (Dirk\dialog.cpp, wip/dialog-r8).
// Both thiscall on the element part (their own fields before it); layouts
// in re/ui_classes.md.
//
// CVScrollBar::OnLButtonDown (0x0041e470; slot 12): (message by value) ret
//   0x14: CControl::OnLButtonDown 0x418380 (this - 0x2b8) with the message;
//   then, if the click (x, y: the words at message + 8 / + 10) is in the
//   track (this - 0x24; PtInRect) and the range (this - 0x14) is not 0: the
//   new position = _ftol((y - track top) / (track bottom - track top) *
//   range) (x87: the int difference divided by the int height, times the
//   int range, each step rounded to double), minus half the page (this -
//   0xc, halved toward zero), at most range - page, at least 0. If that
//   differs from the position (this - 0x10): store it, call the listener
//   (this - 0x240) slot 0 with (the element (vbptr this - 0x2f0), position)
//   and Invalidate. EAX: outside the track 0; else AL = 1 over the last
//   value in EAX (PtInRect's 1, the position, or Invalidate's).
// CAnimatedButton::OnTimer (0x0041b1b0; slot 21): steps the frame countdown
//   (this - 0x18); when it runs out the state (this - 0x1c: 0 idle, 1 hot,
//   2/3 their "returning" variants) drops by 2 (if >= 2) and the frames
//   restart. States 0/2 become 3 when the button (its CButton part, this -
//   0x68) is pressed or checked (CButton::IsPressed 0x41a990, IsChecked
//   0x41a9a0; restart); 1/3 become 2 when it is neither (no restart). A
//   state whose sequence id (this - 0x14 + 4 * state) is -1 falls back by 2
//   (if >= 2; restart). On a restart: a sequence of -1 sets the countdown to
//   -1, otherwise countdown = (CGraphicsData::SequenceFrameCount 0x5fad20(
//   sequence) & 0xffff) - 1 (Dialog::GraphicsData 0x4168c0). Always
//   Invalidate (vbptr this - 0x64); AL = 1 over its EAX.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/ui_message.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CControl_OnLButtonDown(ui::ElementThis<ui::CControl>* self, void* edx, ui::Message message);  // ui/screen_element.cpp
// graphics/graphics_helpers.cpp
// ui/screen_element.cpp
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();
// ui/ui_dialog_setters.cpp

namespace {

constexpr std::uintptr_t kControlOnLButtonDown = 0x00418380;  // CControl::OnLButtonDown (ours)
constexpr std::uintptr_t kButtonIsPressed = 0x0041a990;       // CButton::IsPressed (ours)
constexpr std::uintptr_t kButtonIsChecked = 0x0041a9a0;       // CButton::IsChecked (ours)
constexpr std::uintptr_t kGraphicsData = 0x004168c0;          // Dialog::GraphicsData (ours)
constexpr std::uintptr_t kSequenceFrameCount = 0x005fad20;    // CGraphicsData::SequenceFrameCount (ours)

constexpr std::int32_t kNoSequence = -1;

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;

std::uint32_t WithAlOne(std::uint32_t eax) {
    return (eax & 0xffffff00u) | 1;  // mov al, 1
}

// The CRT's _ftol (0x61fe98): truncation through a 64-bit integer; EAX is
// the low dword (NaN and values outside the int64 range: 0).
std::uint32_t Ftol(double value) {
    if (!(value > -9223372036854775808.0 && value < 9223372036854775808.0)) {
        return 0;
    }
    return static_cast<std::uint32_t>(static_cast<std::int64_t>(value));
}

}  // namespace

// Purpose: Jumps a scroll bar to where its track was clicked and tells the listener.
std::uint32_t __fastcall CVScrollBar_OnLButtonDown(ui::ElementThis<CVScrollBar>* self, void*, Message message) {
    auto* const bar = ui::ObjectFromElement<CVScrollBar>(self);
    const auto x = static_cast<std::int32_t>(message.x);
    const auto y = static_cast<std::int32_t>(message.y);
    bar->CControl::OnLButtonDown(message);
    const bool inside = PointInside(bar->track, PixelPoint{x, y});
    if (inside == 0) {
        return 0;
    }
    const std::int32_t range = bar->range;
    if (range == 0) {
        return WithAlOne(static_cast<std::uint32_t>(inside));
    }
    const PixelRect& track = bar->track;
    const std::int32_t page = bar->page;
    // fild / fidiv / fimul: the int operands exactly, each result rounded to double.
    const double fraction = static_cast<double>(y - track.top) / static_cast<double>(track.bottom - track.top);
    auto position = static_cast<std::int32_t>(Ftol(fraction * static_cast<double>(range)));
    position -= page / 2;
    if (position >= range - page) {
        position = range - page;
    }
    if (position <= 0) {
        position = 0;
    }
    if (position == bar->position) {
        return WithAlOne(static_cast<std::uint32_t>(position));
    }
    bar->position = position;
    if (bar->scroll_functor != nullptr) {
        bar->scroll_functor->Invoke(bar->Element(), static_cast<std::uint32_t>(position));
    }
    return WithAlOne(bar->Element()->Invalidate());
}

// Purpose: Animates a button: steps its frames and switches between the
// idle and the pressed/hot animation.
std::uint32_t __fastcall CAnimatedButton_OnTimer(ui::ElementThis<ui::CAnimatedButton>* self, void*) {
    auto* const button = ui::ObjectFromElement<ui::CAnimatedButton>(self);
    std::int32_t& state = button->state;
    std::int32_t& countdown = button->frame;
    auto sequenceOf = [&](std::int32_t s) {  // the original indexes without a bounds check
        return static_cast<std::int32_t>(static_cast<const std::uint32_t*>(button->sequences)[s]);
    };
    auto pressedOrChecked = [&] {
        return static_cast<std::uint8_t>(button->IsPressed()) != 0 || button->IsChecked() != 0;
    };

    bool restart = false;
    countdown = static_cast<std::int32_t>(static_cast<std::uint32_t>(countdown) - 1);
    if (countdown < 0) {
        if (state >= 2) {
            state -= 2;
        }
        restart = true;
    }
    switch (static_cast<std::uint32_t>(state)) {
    case 0:
    case 2:
        if (pressedOrChecked()) {
            state = 3;
            restart = true;
        }
        break;
    case 1:
    case 3:
        if (!pressedOrChecked()) {
            state = 2;
            restart = false;
        }
        break;
    default: break;
    }
    if (sequenceOf(state) == kNoSequence && state >= 2) {
        state -= 2;
        restart = true;
    }
    if (restart) {
        const std::int32_t sequence = sequenceOf(state);
        if (sequence == kNoSequence) {
            countdown = kNoSequence;
        } else {
            using GraphicsDataFn = std::uint32_t(__stdcall*)();
            auto* graphics = S3RE_CALL(kGraphicsData, Dialog_GraphicsData)();
            countdown = graphics->SequenceFrameCount(static_cast<std::uint32_t>(sequence)) - 1;
        }
    }
    return WithAlOne(button->Element()->Invalidate());
}

using OnLButtonDownFn = decltype(&CVScrollBar_OnLButtonDown);
S3RE_HOOK(0x0041e470, CVScrollBar_OnLButtonDown, OnLButtonDownFn, Original_CVScrollBar_OnLButtonDown,
          CVScrollBar_OnLButtonDown);
using OnTimerFn = decltype(&CAnimatedButton_OnTimer);
S3RE_HOOK(0x0041b1b0, CAnimatedButton_OnTimer, OnTimerFn, Original_CAnimatedButton_OnTimer, CAnimatedButton_OnTimer);

}  // namespace s3re::game
