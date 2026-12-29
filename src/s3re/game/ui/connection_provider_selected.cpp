// CConnectionDialog::OnProviderSelected (0x0047db90; Dirk\netdialogs.cpp;
// b3-part8): thiscall (sender, index) ret 8, the CSelectFunctor (+0x170)
// of the "Type of Network" list (+0x144).
//
// The dialog: the shared data (CMenuSharedData) +0xc0, the draw thread
// +0xc4, the graphics data +0xc8, its group part +0x38 (CScreenGroup), the
// address edit +0x154 (CEditControl*) and the control +0x168 (a
// CScreenElement*, probably the address label).
// - busy (shared +0x14, a DirectPlay task runs): the text 0x900b3 in a
//   message box (inline_message_kit.h: the text's temporary by _Tidy(false)
//   + assign, its copy by string(x, 0, -1) 0x4078a0, erase and _Tidy(true);
//   EAX = _Tidy's).
// - otherwise under the shared data's lock (GetLock 0x4672d0, CLock
//   0x60da00): unless the chosen connection shortcut (list +0x18,
//   IndexCheck 0x4684c0 (index), 0x40 bytes each) is the current one
//   (SameConnection 0x5ba970 on +0x7c):
//   - the element [index] of the list (the inlined
//     WCValOrderedVector::operator[]: an index outside 0..length-1 clamped
//     with the error hook 0x59f200; an empty list: the hook twice, grown to
//     one element through resize(1) 0x4685b0 (capacity 0; on failure element
//     0 as it is) and its vtable slot 1 (0), length 1): when its service
//     provider (GetServiceProvider 0x5bac80) is DPSPGUID_TCPIP (0x65b4f8) the
//     address edit's element (vbptr +4; null for a null edit) and +0x168 are
//     shown (CScreenGroup::ShowChild 0x417090 (1, element) on +0x38), else
//     hidden (0, element);
//   - the current shortcut +0x7c = a default CConnectionShortcut (0x5ba300,
//     operator= 0x5ba9c0, ~ 0x5ba7b0); requested state +0xc = 1;
//   - VERIFY(PulseEvent(net_to_event->hHandle)) inlined (on failure the
//     location string "" (_Tidy(false) + assign(ptr, n) 0x4021c0, copy by
//     0x4078a0) and Win32::ThrowWin32Error 0x610de0 ("PulseEvent (hHandle)",
//     "Win32\synchronize.ipp", 289, GetLastError(), &location); after its
//     (impossible) return the location erased and freed).
//   ~CLock 0x60da20: EAX.
// Unwinding (funcinfo 0x677cc8, 12 states): the message (0..4, the kit),
// the lock (5), the local shortcut (6), the location string and its two
// temporaries (7..9 _Tidy_free; 10 ~string when built; 11 _Tidy_free while
// erased).

#include "game/framework/critical_section.h"
#include "game/framework/running_session.h"
#include "game/framework/critical_section.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
// ai/ai_constant_slots.cpp
void NoOp();
// framework/directx_netsession.cpp
// framework/win32_locks.cpp
// framework/win32_throwers.cpp
void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const msvc6::String* location);
std::uint32_t WCValOrderedVector_CConnectionShortcut_resize(watcom::VectorBase* self,
                                                            std::uint32_t n);
// ui/ui_group_members.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uint32_t kTextBusy = 0x900b3;  // raw-ok: a text id
constexpr std::int32_t kRequestedState = 1;     // probably "close / pick a connection"

bool IsTcpIp(framework::CConnectionShortcut& shortcut) {
    return std::memcmp(shortcut.GetServiceProvider(), g_dpspGuidTcpip.get(), 16) == 0;
}

// The address controls shown for TCP/IP, hidden otherwise (0x47dd8f).
void ShowAddressControls(CConnectionDialog* self, bool show) {
    const std::uint32_t flag = show ? 1u : 0u;
    self->ShowChild(flag, self->address_edit == nullptr ? nullptr : self->address_edit->Element());
    self->ShowChild(flag, self->address_label);
}

// The part under the lock (0x47dcca..0x47df40).
void SelectProvider(CConnectionDialog* self, std::int32_t index) {
    MenuSharedData& shared = *self->shared;
    framework::CConnectionShortcut chosen = shared.shortcuts.Nearest(index);
    if (shared.shortcut.SameConnection(chosen)) {
        return;
    }
    ShowAddressControls(self, IsTcpIp(chosen));
    shared.shortcut = framework::CConnectionShortcut();
    shared.requested_state = kRequestedState;
    shared.net_to_event->Pulse();
}

}  // namespace

// Purpose: The connection dialog's network type list: when another
// connection type is picked, shows the IP address field only for TCP/IP and
// tells the menu's net thread to drop the current connection (refused while
// a network task runs).
void CConnectionDialog::OnProviderSelected(ui::CScreenElement*/*sender*/, std::int32_t index) {
    if (shared->busy != 0) {
        ui::message::ShowTextMessage(graphics, draw_thread, kTextBusy);
        return;
    }
    const GameLock locked(shared->GetLock());
    SelectProvider(this, index);
}

S3RE_METHOD(0x0047db90, CConnectionDialog::OnProviderSelected);

}  // namespace s3re::game
