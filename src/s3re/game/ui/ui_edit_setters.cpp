// An edit field's text and maximum length (Dirk\dialog.cpp, wip/dialog-r12).
// The text is a std::wstring at +0x4c (msvc6/wstring.h); this = the edit
// control's start, its CScreenElement behind the vbptr at +4.
//
// CEditControl::SetTextW (0x00418d40): thiscall (const std::wstring& text)
//   ret 4. When the text differs (compare(0, length, text's characters (the
//   static empty string 0x655dc8 without buffer), text's length) 0x429980
//   is not 0): text member = text (assign(x, 0, npos) 0x428400, npos from
//   0x655dcc); longer than the maximum length (+0x68, unsigned): only the
//   LAST maximum characters stay (a local tmp.assign(text member, length -
//   maximum, -1), then text member = tmp (0x428400 again), the local's
//   destructor inlined: a count byte 0 or 0xff frees the block (ptr - 2),
//   otherwise one reference less); the cursor (+0x60) = the length, the
//   first visible character (+0x5c) = 0, ScrollToCursor 0x419630 and the
//   element's Invalidate (slot 7). EAX: Invalidate's; an equal text 0 (the
//   compare's).
// CEditControl::SetMaxLength (0x00418e50): thiscall (n) ret 4. An unchanged
//   maximum does nothing; otherwise +0x68 = n and a text longer than n
//   keeps its LAST n characters: a local tmp.assign(text, length - n, -1)
//   0x428400, then text = tmp as the inlined
//   operator= (assign(tmp, 0, npos): its self-assignment branch can't run
//   for a local; a whole buffer with a count byte below 0xfe is shared:
//   _Tidy(true) 0x4286d0, the pointer, length and capacity taken, the count
//   byte incremented; otherwise _Grow(count, true) 0x4288a0 and, when it
//   returns true, the characters copied by UI_CopyWords 0x418fb0, the length
//   and the terminating zero), then the local's destructor inlined. Void:
//   every caller overwrites EAX (asm_tools eax-use: 14 of 14).

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

using msvc6::WString;

// Purpose: Sets an edit field's (wide) text, cut to its maximum length, and
// puts the cursor at the end.
std::uint32_t ui::CEditControl::SetTextW(const WString* text) {
    WString& current = this->text;
    if (current == *text) {
        return 0;
    }
    current = *text;
    if (current.size() > max_length) {
        current = current.substr(current.size() - max_length);
    }
    cursor = static_cast<std::uint32_t>(current.size());
    first_visible = 0;
    ScrollToCursor();
    ui::CScreenElement* const element = Element();
    return element->Invalidate();
}

// Purpose: Sets how many characters an edit field takes (player names, the
// logon dialog); a longer text keeps its last characters.
void ui::CEditControl::SetMaxLength(std::uint32_t n) {
    std::uint32_t& maximum = max_length;
    if (maximum == n) {
        return;
    }
    maximum = n;
    WString& text = this->text;
    if (text.size() <= n) {
        return;
    }
    text = text.substr(text.size() - n);
}

S3RE_METHOD(0x00418d40, ui::CEditControl::SetTextW);
S3RE_METHOD(0x00418e50, ui::CEditControl::SetMaxLength);

}  // namespace s3re::game
