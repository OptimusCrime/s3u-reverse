// The scroll bar's track and the animated button's frames.

#include "game/ui/screen_element.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/ui_message.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/truncate.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::int32_t kNoSequence = -1;

using Thiscall0 = std::uint32_t (*)(std::uintptr_t);
using Thiscall2 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b);

using Message = ui::Message;

std::uint32_t WithAlOne(std::uint32_t eax) {
    return (eax & 0xffffff00u) | 1;  // mov al, 1
}

}  // namespace

// Jumps a scroll bar to where its track was clicked and tells the listener.
std::uint32_t CVScrollBar::OnLButtonDown(Message message) {
    const auto x = static_cast<std::int32_t>(message.x);
    const auto y = static_cast<std::int32_t>(message.y);
    CControl::OnLButtonDown(message);
    const bool inside = PointInside(this->track, PixelPoint{x, y});
    if (inside == 0) {
        return 0;
    }
    const std::int32_t range = this->range;
    if (range == 0) {
        return WithAlOne(static_cast<std::uint32_t>(inside));
    }
    const PixelRect& track = this->track;
    const std::int32_t page = this->page;
    // fild / fidiv / fimul: the int operands exactly, each result rounded to double.
    const double fraction = static_cast<double>(y - track.top) / static_cast<double>(track.bottom - track.top);
    auto position = msvc6::Truncated(fraction * static_cast<double>(range));
    position -= page / 2;
    if (position >= range - page) {
        position = range - page;
    }
    if (position <= 0) {
        position = 0;
    }
    if (position == this->position) {
        return WithAlOne(static_cast<std::uint32_t>(position));
    }
    this->position = position;
    if (scroll_functor != nullptr) {
        scroll_functor->Invoke(Element(), static_cast<std::uint32_t>(position));
    }
    return WithAlOne(Element()->Invalidate());
}

// Animates a button: steps its frames and switches between the idle and the pressed/hot animation.
std::uint32_t ui::CAnimatedButton::OnTimer() {
    std::int32_t& state = this->state;
    std::int32_t& countdown = frame;
    auto sequenceOf = [&](std::int32_t s) {  // the original indexes without a bounds check
        return static_cast<std::int32_t>(static_cast<const std::uint32_t*>(sequences)[s]);
    };
    auto pressedOrChecked = [&] { return static_cast<std::uint8_t>(IsPressed()) != 0 || IsChecked() != 0; };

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
            auto* graphics = Dialog_GraphicsData();
            countdown = graphics->SequenceFrameCount(static_cast<std::uint32_t>(sequence)) - 1;
        }
    }
    return WithAlOne(Element()->Invalidate());
}

S3RE_METHOD(0x0041e470, CVScrollBar::OnLButtonDown);
S3RE_METHOD(0x0041b1b0, ui::CAnimatedButton::OnTimer);

}  // namespace s3re::game
