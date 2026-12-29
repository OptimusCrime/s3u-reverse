// Destructors of the grouped controls (Dirk\dialog.cpp), now that
// CScreenGroup::~CScreenGroup (ui_group_members.cpp) is ours. They are the
// compiler's chains of member and base destructors; "this" is the address
// the virtual base's thunks pass (the fields are relative to it).
//
// The CGroupControl part (CControl at -0xb8, CScreenGroup's element at
// "this") ends every chain: ~CScreenGroup 0x416da0(this; 0x80 for an object
// at address 0xb8, the compiler's null check of the base pointer), then
// ~CControl 0x4180a0(this - 0x7c). EAX = ~CControl's.
//
// CGroupControl::~CGroupControl (0x0041e210): the CGroupControl part.
// CDialog::~CDialog (0x0042a0a0): the CGroupControl part at this - 0xc.
// CScreen::~CScreen (0x0042a750): its message list (this-0x1c,
//   WCValListBase<MsgConsole> 0x656a4c -> WCIsvSListBase<MsgConsole>
//   0x656a40: with entries (+8) the exception hook NoOp 0x59f200 and
//   clearAndDestroy 0x60b560, then ~WCIsvListBase 0x60b5a0), then
//   ~CScreenGroup(this - 0x18). EAX = its.
// CVScrollBar::~CVScrollBar (0x0041f010): its four buttons (elements at
//   this-0x5c, -0xdc, -0x15c, -0x1dc: ~CButton 0x41a900 on element-0x10,
//   then ~CScreenElement 0x4156b0 on the element), then the CGroupControl
//   part at this-0x23c.
// CProgressBar::~CProgressBar (0x00429c70): its CStaticText (this-0x58:
//   the text's ~string inlined, then ~CScreenElement), then the
//   CGroupControl part at this-0x54.
// CUpDown::~CUpDown (0x0042b100): the up and down buttons (elements at
//   this-0x48, this-0xc8), the CStaticText at this-0x16c (~string,
//   ~CScreenElement), then the CGroupControl part at this-0x16c.
// CTextView::~CTextView (0x0042a380): its text (std::string at this-0x24,
//   ~string inlined), its scroll bar (~CVScrollBar inlined with this-0x80,
//   followed by ~CScreenElement on this-0x80), then the CGroupControl part
//   at this-0x37c.
// The inlined ~string is the one of 0x401b60 (split, erase, release).

#include "watcom/isv_slist.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/vtables.h"
#include "registration.h"
#include "msvc6/string.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

namespace s3re::watcom {
// Our replacements called here.
struct IsvSList;
// watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
void WCIsvListBase_Destroy(s3re::watcom::IsvSList* self);

using namespace ui;



// The group part, then the control part, by their destructors.
ui::CGroupControl::~CGroupControl() noexcept(false) {
}

// The control, by its destructor.
ui::CDialog::~CDialog() noexcept(false) {
}

// The queued messages; then the container, by its destructor.
ui::CScreen::~CScreen() noexcept(false) {
    watcom::DestroyInPlace(messages.get());
}

// The members (the buttons from the last to the first), then the control, by
// their destructors.
CVScrollBar::~CVScrollBar() noexcept(false) {
}
ui::CProgressBar::~CProgressBar() noexcept(false) {
}
CUpDown::~CUpDown() noexcept(false) {
}

ui::CTextView::~CTextView() noexcept(false) {
    text.Destroy();
}

}  // namespace s3re::game
