// The edit field's keyboard handling, scrolling and drawing.

#include "game/ui/screen_element.h"
#include "game/strings.h"
#include "game/ui/controls_layout.h"
#include "game/framework/framework_layout.h"
#include "game/ui/ui_message.h"
#include "game/tables.h"
#include "game/ui/ui_dialog_gdi.h"
#include "msvc6/characters.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "system/drawing.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr char16_t kFirstNonAscii = 0x80;
constexpr std::uint8_t kBackspace = 8;

constexpr int kKeyEnd = 0x23;
constexpr int kKeyHome = 0x24;
constexpr int kKeyLeft = 0x25;
constexpr int kKeyRight = 0x27;
constexpr int kKeyDelete = 0x2e;

void NotifyChange(ui::CEditControl* self) {
    if (self->change_functor != nullptr) {
        self->change_functor->Invoke(self->Element());
    }
}

void Refresh(ui::CEditControl* self) {
    self->ScrollToCursor();
    self->Element()->Invalidate();
}

constexpr std::uint32_t kLineDrawFont = 0x56b;
constexpr std::uint32_t kLineDrawColour = 0x56c;
constexpr std::uint32_t kLineDrawBkMode = 0x56f;
constexpr std::uint32_t kLineCursorExtent = 0x577;
constexpr std::uint32_t kLinePen = 0x57a;
constexpr std::uint32_t kLineSelectPen = 0x57b;
constexpr std::uint32_t kLineMoveTo = 0x57e;
constexpr std::uint32_t kLineLineTo = 0x581;
constexpr char kPasswordChar = '*';
constexpr std::uint32_t kEditFormat = 0x24;  // DT_VCENTER | DT_SINGLELINE
constexpr int kCursorGap = 2;                // the cursor line is this far right of the text before it

constexpr std::uint32_t kEditFont = 1;
constexpr std::uint32_t kLineEditFont = 0x528;
constexpr std::uint32_t kLineExtent = 0x539;
constexpr int kScrollStep = 3;  // characters per step

// How many characters of text[first..] fit the width.
int FittingChars(DeviceContext dc, const std::u16string& text, int width, std::uint32_t first) {
    const std::u16string visible = text.substr(first);
    const std::string draw = WideToNarrowString(visible);
    if (draw.empty()) {
        return 0;
    }
    int fit = 0;
    PixelSize size;
    if (MeasureTextThatFits(dc, draw.c_str(), static_cast<int>(draw.size()), width, &fit, nullptr, &size) == 0) {
        ui::gdi::ThrowVerify(texts::kGetTextExtentExPoint, kLineExtent);
    }
    return fit;
}

}  // namespace

// Scrolls the edit control's text so that the cursor is visible, in steps of three characters.
void ui::CEditControl::ScrollToCursor() {
    using namespace ui::gdi;
    DeviceContext dc = nullptr;
    framework::CSurface* surface = Dialog_Surface();
    while (surface->DDGetDC(&dc) != 0) {
    }
    if (UseForDrawing(dc, Dialog_Font(kEditFont)) == nullptr) {
        ThrowVerify(texts::kSelectEditFont, kLineEditFont);
    }
    std::int32_t& first = first_visible;
    const auto cursor = [this] { return static_cast<int>(this->cursor); };
    if (first > cursor()) {
        const int back = cursor() - kScrollStep;
        first = back < 0 ? 0 : back;
    }
    if (text.empty()) {
        first = 0;
    } else {
        const PixelRect& rect = Element()->rect;
        bool again = true;
        while (again) {
            const int width = rect.right - rect.left;
            const int fit = FittingChars(dc, text, width, static_cast<std::uint32_t>(first));
            const int at = cursor();
            int distance = at - first;
            distance = distance < 0 ? -distance : distance;
            if (distance <= fit) {
                again = false;
            } else if (at > first) {
                first = at < first + kScrollStep ? at : first + kScrollStep;
            } else {
                const int back = first - kScrollStep;
                first = back < 0 ? 0 : back;
            }
        }
    }
    ddraw::ReleaseDCChecked(Dialog_Surface(), dc);
}

// Draws an edit control: its frame, the visible part of its text (as '*' for a password), and the cursor line while it
// has the focus.
void ui::CEditControl::Draw(framework::CSurface* surface, const PixelRect& area, const PixelRect& b) {
    using namespace ui::gdi;
    const std::u16string visible = text.substr(static_cast<std::uint32_t>(first_visible));
    const std::string shown = password == 0 ? WideToNarrowString(visible) : std::string(visible.size(), kPasswordChar);

    CControl::Draw(surface, area, b);
    ui::CScreenElement* const element = Element();
    const DeviceContext dc = ui::gdi::GetClippedDC(element, surface, area);
    if (UseForDrawing(dc, Dialog_Font(kEditFont)) == nullptr) {
        ThrowVerify(texts::kSelectEditFont, kLineDrawFont);
    }
    if (SetTextColour(dc, Dialog_Color(kEditFont)) == kClrInvalid) {
        ThrowVerify(texts::kEditTextColor, kLineDrawColour);
    }
    if (SetPaperMode(dc, kTransparent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineDrawBkMode);
    }
    DrawTextInside(dc, shown.c_str(), static_cast<int>(shown.size()), const_cast<PixelRect*>(&area), kEditFormat);

    if (Element()->has_focus != 0) {
        const std::uint32_t before = cursor - first_visible;
        std::string head = shown.substr(0, before);
        PixelSize extent;
        const std::uint32_t count = cursor - first_visible;
        const int measured = MeasureText(dc, head.c_str(), static_cast<int>(count), &extent);
        if (measured == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineCursorExtent);
        }
        void* const pen = Dialog_Pen();
        if (pen == nullptr) {
            ThrowVerify(texts::kPenNotNull, kLinePen);
        }
        if (UseForDrawing(dc, pen) == nullptr) {
            ThrowVerify(texts::kSelectPen, kLineSelectPen);
        }
        const auto x = static_cast<int>(static_cast<std::uint32_t>(area.left) +
                                        static_cast<std::uint32_t>(extent.width) + kCursorGap);
        if (MovePen(dc, x, area.top, nullptr) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineMoveTo);
        }
        if (DrawLineTo(dc, x, area.bottom) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineLineTo);
        }
    }
    element->ReleaseDC(surface, dc);
}

// Moves the edit control's cursor with End/Home/Left/Right and deletes the character under it (or the whole text) with
// Delete.
bool ui::CEditControl::OnKeyDown(ui::Message message) {
    const int key = static_cast<std::int8_t>(message.key);
    auto& cursor = this->cursor;
    auto* text = &this->text;
    const bool cursorKeys = cursor_keys != 0;
    switch (key) {
    case kKeyEnd:
        if (cursorKeys) {
            cursor = static_cast<std::uint32_t>(text->size());
        }
        break;
    case kKeyHome:
        if (cursorKeys) {
            cursor = 0;
        }
        break;
    case kKeyLeft:
        if (cursorKeys) {
            const auto back = static_cast<int>(cursor - 1);
            cursor = back < 0 ? 0 : static_cast<std::uint32_t>(back);
        }
        break;
    case kKeyRight:
        if (cursorKeys) {
            cursor = std::min(cursor + 1, static_cast<std::uint32_t>(text->size()));
        }
        break;
    case kKeyDelete:
        if (disabled != 0) {
            break;
        }
        if (clear_on_delete != 0) {
            cursor = 0;
            *text = std::u16string();
        } else if (cursor < text->size()) {
            text->erase(cursor, 1);
        } else {
            break;
        }
        NotifyChange(this);
        break;
    default: return false;
    }
    Refresh(this);
    return true;
}

// Types a character into the edit control at the cursor (if the control accepts it and there is room), or removes the
// one before the cursor on Backspace.
bool ui::CEditControl::OnChar(ui::Message message) {
    bool handled = false;
    if (disabled == 0) {
        // The 32 bits at +6 of the message (a character message keeps its code there).
        const std::uint32_t c = message.character[0] | static_cast<std::uint32_t>(message.character[1]) << 8 |
                                static_cast<std::uint32_t>(message.x) << 16;
        const auto typed = static_cast<char16_t>(c);
        if (msvc6::IsPrintable(typed)) {
            if (ascii_only != 0 && typed >= kFirstNonAscii) {
                NotifyRejectedChar();
            } else {
                handled = true;
                if (text.size() < max_length) {
                    text.insert(cursor, 1, typed);
                    ++cursor;
                }
                NotifyChange(this);
            }
        } else {
            if (message.key != kBackspace) {
                return false;
            }
            if (static_cast<int>(cursor) > 0) {
                --cursor;
                text.erase(cursor, 1);
                handled = true;
                NotifyChange(this);
            }
        }
    }
    Refresh(this);
    return handled;
}

S3RE_METHOD(0x00419b80, ui::CEditControl::Draw);
S3RE_METHOD(0x00419630, ui::CEditControl::ScrollToCursor);
S3RE_METHOD(0x00419280, ui::CEditControl::OnChar);
S3RE_METHOD(0x00418fe0, ui::CEditControl::OnKeyDown);

}  // namespace s3re::game
