// Destructors of the lobby screens (lobbydialogs-r15): the dialogs of
// Dirk\LobbyDialogs.cpp and the lobby manager (Dirk\LobbyManager.cpp).
// Like the controls' destructors (ui_control_destructors.cpp) they are the
// compiler's chains of member destructors; "this" of a dialog's is the
// address the virtual base's thunk passes (the members lie below it), and
// each ends with the CGroupControl part (~CScreenGroup 0x416da0 on that
// part's "this", 0x80 for a part at address 0xb8; then ~CControl 0x4180a0
// on this - 0x7c), whose EAX they return.
//
// The dialogs are real C++ classes: the compiler destroys their members and
// bases. The members (offsets relative to "this"; "element" is the
// CScreenElement part):
//   text button   ~string 0x401b60(element - 0x18), ~CButton 0x41a900(element
//                 - 0x24), ~CScreenElement 0x4156b0(element)
//   static text   its text (element + 0x28): erase 0x407b10(0, npos), tidy
//                 0x402170(1); then ~CScreenElement
//   edit control  0x4286d0(element - 0x24, 1), ~CControl 0x4180a0(element -
//                 0x34), ~CScreenElement
//
// 0x0044ec50 CCreatePlayerDialog: buttons -0x40, -0xd4; texts -0x18c, -0x1d0,
//   -0x214; edits -0x234, -0x2c4, -0x354; the CGroupControl part at -0x3d4.
// 0x0044efc0 CCreateGroupDialog: buttons -0x54, -0xe8, -0x17c; texts -0x234,
//   -0x278, -0x2bc; edits -0x2dc, -0x36c, -0x3fc; the part at -0x47c.
// 0x0044f340 CLogonDialog: buttons -0x88, -0x11c, -0x1b0, -0x244; edits
//   -0x2d8, -0x368; text -0x41c; texts -0x460, -0x4a4 (their text through
//   ~string 0x401b60); strings -0x4b4, -0x4c4 (erase, tidy); the part at
//   -0x4dc.
// 0x0044f780 CLogonStatusDialog: a button at -0x58 whose string is erased
//   and tidied (instead of ~string); text -0x110; the string at -0x120 (an
//   inlined ~string: split 0x4020a0, erase by memmove 0x61e860 / grow
//   0x401f80 / eos 0x401f60, tidy 0x402170); the string at -0x130 (erase
//   0x407b10, inlined tidy); the WCVectorBase<String> at -0x150 (vtable
//   0x655a24, destructor 0x414770); the part at -0x16c.
// 0x0043d090 CDownloadDialog: restores its vtables (-0x10c, -0xd4, the
//   virtual base through the vbptr at -0x108 and its vtordisp), calls slot
//   0 (5000, 1) of the object at -0x40 (on its virtual base: object + the
//   vbtable's displacement), deletes the objects at -0x38 (vbptr at +4),
//   -0x3c (plain) and -0x40 (vbptr at +0) through slot 0 (1) when set, then
//   the part at -0x54.
// 0x00450c10 Menus::priv::CLobbyManager::~CLobbyManager (plain this): vtable
//   0x657194, +4 = 0; the skip lists +0xe90 (with the String vector at +0x7c,
//   0x40a280; 0x457cb0) and +0xe04 (with the string at +0x7c; 0x457bb0); the
//   vectors +0xde4 (0x458590), +0xdc4 (0x44dd10); the string +0xdb4; the
//   CGroups (~CGroup 0x5dac50) and group vectors (0x458770) from +0xc98 down
//   to +0x20; the string at +0x10 (erase, inlined tidy). EAX undefined.

#include "game/net/lobby_client_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/dictionary_lifetime.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/crt_strings.cpp
void* Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game {
using namespace ui;

namespace {

namespace callee {
}  // namespace callee

constexpr std::uint32_t kStopTimeout = 5000;

}  // namespace

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;  // (the helpers above)

CCreatePlayerDialog::~CCreatePlayerDialog() noexcept(false) {
}

CCreateGroupDialog::~CCreateGroupDialog() noexcept(false) {
}

CLogonDialog::~CLogonDialog() noexcept(false) {
}

CLogonStatusDialog::~CLogonStatusDialog() noexcept(false) {
}

CDownloadDialog::~CDownloadDialog() noexcept(false) {
    thread->Stop(kStopTimeout, 1);
    delete button;
    delete text;
    if (thread != nullptr) {
        thread->Delete();
    }
}

}  // namespace s3re::game

namespace s3re::game::ui {

}  // namespace s3re::game::ui
