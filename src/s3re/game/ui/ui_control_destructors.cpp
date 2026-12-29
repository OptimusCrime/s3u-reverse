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
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct IsvSList;
// watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
void __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void*);

using namespace ui;

void __fastcall CGroupControl_Destroy(ui::ElementThis<ui::CGroupControl>* self, void* edx);
void __fastcall CDialog_Destroy(ui::ElementThis<ui::CDialog>* self, void* edx);
void __fastcall CScreen_Destroy(ui::ElementThis<ui::CScreen>* self, void* edx);
void __fastcall CVScrollBar_Destroy(ui::ElementThis<CVScrollBar>* self, void* edx);
void __fastcall CProgressBar_Destroy(ui::ElementThis<ui::CProgressBar>* self, void* edx);
void __fastcall CUpDown_Destroy(ui::ElementThis<CUpDown>* self, void* edx);
void __fastcall CTextView_Destroy(ui::ElementThis<ui::CTextView>* self, void* edx);

S3RE_HOOK(0x0041e210, CGroupControl_Destroy, decltype(&CGroupControl_Destroy), Original_CGroupControl_Destroy, CGroupControl_Destroy);
S3RE_HOOK(0x0042a0a0, CDialog_Destroy, decltype(&CDialog_Destroy), Original_CDialog_Destroy, CDialog_Destroy);
S3RE_HOOK(0x0042a750, CScreen_Destroy, decltype(&CScreen_Destroy), Original_CScreen_Destroy, CScreen_Destroy);
S3RE_HOOK(0x0041f010, CVScrollBar_Destroy, decltype(&CVScrollBar_Destroy), Original_CVScrollBar_Destroy, CVScrollBar_Destroy);
S3RE_HOOK(0x00429c70, CProgressBar_Destroy, decltype(&CProgressBar_Destroy), Original_CProgressBar_Destroy, CProgressBar_Destroy);
S3RE_HOOK(0x0042b100, CUpDown_Destroy, decltype(&CUpDown_Destroy), Original_CUpDown_Destroy, CUpDown_Destroy);
S3RE_HOOK(0x0042a380, CTextView_Destroy, decltype(&CTextView_Destroy), Original_CTextView_Destroy, CTextView_Destroy);

// The group part, then the control part, by their destructors.
ui::CGroupControl::~CGroupControl() noexcept(false) {
    S3RE_PART_FUNCTION(CGroupControl_DestroyPart, 4);
}

S3RE_DESTROY_PART(ui::ElementThis<ui::CGroupControl>, CGroupControl_DestroyPart);

// Purpose: Destructor of a control that contains other elements (buttons
// of a scroll bar, a list's rows...).
void __fastcall CGroupControl_Destroy(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/) {
    CGroupControl_DestroyPart(self);
}

// The control, by its destructor.
ui::CDialog::~CDialog() noexcept(false) {
    S3RE_PART_FUNCTION(CDialog_DestroyPart, 4);
}

S3RE_DESTROY_PART(ui::ElementThis<ui::CDialog>, CDialog_DestroyPart);

// Purpose: Destructor of a dialog window of the menus.
void __fastcall CDialog_Destroy(ui::ElementThis<ui::CDialog>* self, void* /*edx*/) {
    CDialog_DestroyPart(self);
}

// The queued messages; then the container, by its destructor.
ui::CScreen::~CScreen() noexcept(false) {
    S3RE_PART_FUNCTION(CScreen_DestroyPart, 4);
    watcom::DestroyInPlace(messages.get());
}

S3RE_DESTROY_PART(ui::ElementThis<ui::CScreen>, CScreen_DestroyPart);

// Purpose: Destructor of a whole menu screen: its queued messages, then the
// container.
void __fastcall CScreen_Destroy(ui::ElementThis<ui::CScreen>* self, void* /*edx*/) {
    CScreen_DestroyPart(self);
}

// The members (the buttons from the last to the first), then the control, by
// their destructors.
CVScrollBar::~CVScrollBar() noexcept(false) {
    S3RE_PART_FUNCTION(CVScrollBar_DestroyPart, 4);
}
ui::CProgressBar::~CProgressBar() noexcept(false) {
    S3RE_PART_FUNCTION(CProgressBar_DestroyPart, 4);
}
CUpDown::~CUpDown() noexcept(false) {
    S3RE_PART_FUNCTION(CUpDown_DestroyPart, 4);
}

ui::CTextView::~CTextView() noexcept(false) {
    S3RE_PART_FUNCTION(CTextView_DestroyPart, 4);
    text.Destroy();
}

S3RE_DESTROY_PART(ui::ElementThis<ui::CTextView>, CTextView_DestroyPart);
S3RE_DESTROY_PART(ui::ElementThis<CVScrollBar>, CVScrollBar_DestroyPart);
S3RE_DESTROY_PART(ui::ElementThis<ui::CProgressBar>, CProgressBar_DestroyPart);
S3RE_DESTROY_PART(ui::ElementThis<CUpDown>, CUpDown_DestroyPart);

// Purpose: Destructor of a scroll bar: its four buttons, then the control.
void __fastcall CVScrollBar_Destroy(ui::ElementThis<CVScrollBar>* self, void* /*edx*/) {
    CVScrollBar_DestroyPart(self);
}

// Purpose: Destructor of a progress bar: its number label, then the control.
void __fastcall CProgressBar_Destroy(ui::ElementThis<ui::CProgressBar>* self, void* /*edx*/) {
    CProgressBar_DestroyPart(self);
}

// Purpose: Destructor of a number spinner: its two buttons and its label,
// then the control.
void __fastcall CUpDown_Destroy(ui::ElementThis<CUpDown>* self, void* /*edx*/) {
    CUpDown_DestroyPart(self);
}

// Purpose: Destructor of a multi-line text view: its text, its scroll bar,
// then the control.
void __fastcall CTextView_Destroy(ui::ElementThis<ui::CTextView>* self, void* /*edx*/) {
    CTextView_DestroyPart(self);
}

}  // namespace s3re::game
