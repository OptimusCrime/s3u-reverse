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
// Known differences: the strings' allocator bytes are uninitialized frame
// bytes in the original, ours 0.

#include "game/framework/running_session.h"
#include "game/net/session_lists.h"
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
#include "hooks.h"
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
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/directx_netsession.cpp
// framework/win32_locks.cpp
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_resize(watcom::VectorBase* self, void*,
                                                                       std::uint32_t n);
// ui/ui_group_members.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;
using ui::message::CopyBy;
using ui::message::MessageForm;

constexpr std::uintptr_t kSameConnection = 0x005ba970;       // CConnectionShortcut::SameConnection
constexpr std::uintptr_t kErrorHook = 0x0059f200;            // the containers' error hook (`ret`)
constexpr std::uintptr_t kShortcutResize = 0x004685b0;       // WCValOrderedVector<CConnectionShortcut>::resize
constexpr std::uintptr_t kShortcutAssign = 0x005ba9c0;       // CConnectionShortcut::operator=
S3RE_CODE_CONSTANT std::uintptr_t kThrowWin32Error = S3RE_CODE(0x00610de0, Win32_ThrowWin32Error);      // Win32::ThrowWin32Error

constexpr std::uint32_t kTextBusy = 0x900b3;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kAllChars = 0xffffffffu;
constexpr std::uint32_t kLinePulseEvent = 289;  // Win32\synchronize.ipp, CEvent::Pulse
constexpr std::int32_t kRequestedState = 1;     // probably "close / pick a connection"

watcom::VectorBase* Addr(watcom::VectorBase* p) { return p; }

// The inlined WCValOrderedVector<CConnectionShortcut>::operator[](index)
// (0x47dd1a..0x47dd72): the element's index.
std::uint32_t ShortcutIndex(watcom::VectorBase& list, std::int32_t index) {
    const auto lastIndex = static_cast<std::int32_t>(list.length - 1);
    if (index >= 0 && index <= lastIndex) {
        return static_cast<std::uint32_t>(index);
    }
    watcom::VectorBase* const self = Addr(&list);
    if (list.length != 0) {
        const std::int32_t clamped = index < 0 ? 0 : lastIndex;
        watcom::ErrorHook(self);
        return static_cast<std::uint32_t>(clamped);
    }
    watcom::ErrorHook(self);
    watcom::ErrorHook(self);
    if (list.capacity == 0 &&
        S3RE_CALL(kShortcutResize, WCValOrderedVector_CConnectionShortcut_resize)(self, nullptr, 1u) == 0) {
        return 0;
    }
    self->Virtual().LengthChanged(0);
    list.length = 1;
    return 0;
}

bool IsTcpIp(framework::CConnectionShortcut& shortcut) {
    return std::memcmp(shortcut.GetServiceProvider(), g_dpspGuidTcpip.get(), 16) == 0;
}

// The address controls shown for TCP/IP, hidden otherwise (0x47dd8f).
void ShowAddressControls(CConnectionDialog* self, bool show) {
    const std::uint32_t flag = show ? 1u : 0u;
    self->ShowChild(flag, self->address_edit == nullptr ? nullptr : self->address_edit->Element());
    self->ShowChild(flag, self->address_label);
}

// The current shortcut = a default one (states 6 / 5).
void ResetCurrentShortcut(MenuSharedData& shared) {
    msvc6::ObjectBytes<framework::CConnectionShortcut> local;
    const auto* const made = local->ConstructEmpty();
    S3RE_TRY {
        shared.shortcut->Assign(made);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            local->Destroy();
        }
    } S3RE_END;
    local->Destroy();
}

// location = string(string("")), the text by _Tidy(false) + assign(ptr, n)
// and the copy by string(x, 0, -1) (states 8, 9).
void BuildLocation(String* location) {
    const std::uint8_t allocator = 0;  // uninitialized frame bytes in the original
    const char* const empty = texts::kEmpty.c_str();
    if (empty == nullptr) {  // never (a static text)
        return;
    }
    String text;
    ui::message::StartEmpty(&text, allocator);
    msvc6::String_AssignChars(&text, nullptr, empty, msvc6::detail::Length(empty));
    S3RE_TRY {
        String copy;
        msvc6::String_FromSubstr(&copy, nullptr, &text, 0, kAllChars, &allocator);
        S3RE_TRY {
            msvc6::String_AssignSubstr(location, nullptr, &copy, 0, msvc6::detail::Npos());
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                ui::message::TidyFree(&copy);
            }
        } S3RE_END;
        msvc6::String_Tidy(&copy, nullptr, 1);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            ui::message::TidyFree(&text);
        }
    } S3RE_END;
    msvc6::String_Tidy(&text, nullptr, 1);
}

// VERIFY(PulseEvent(lpNetToEvent->hHandle)) (0x47de22..0x47df3b).
void PulseNetThread(MenuSharedData& shared) {
    std::uint32_t flags = 0;  // bit 0: the location is built
    String location;
    void* const handle = shared.net_to_event->handle;
    if (PulseSignal(handle) == 0) {
        ui::message::StartEmpty(&location, 0);
        S3RE_TRY {
            BuildLocation(&location);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                ui::message::TidyFree(&location);
            }
        } S3RE_END;
        flags = 1;
        S3RE_TRY {
            const std::uint32_t error = LastSystemError();
            S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
                texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(), kLinePulseEvent, error, &location);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING && (flags & 1) != 0) {
                location.Destroy();
            }
        } S3RE_END;
    }
    if ((flags & 1) != 0) {  // only after ThrowWin32Error returned
        S3RE_TRY {
            msvc6::String_Erase(&location, nullptr, 0, msvc6::detail::Npos());
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                ui::message::TidyFree(&location);
            }
        } S3RE_END;
        msvc6::String_Tidy(&location, nullptr, 1);
    }
}

// The part under the lock (0x47dcca..0x47df40).
void SelectProvider(CConnectionDialog* self, std::int32_t index) {
    MenuSharedData& shared = *self->shared;
    const framework::CConnectionShortcut& chosen = ShortcutAt(*shared.shortcuts, static_cast<std::uint32_t>(index));
    if (shared.shortcut->SameConnection(&chosen)) {
        return;
    }
    const std::uint32_t element = ShortcutIndex(*shared.shortcuts->Plain(), index);
    ShowAddressControls(self, IsTcpIp((*shared.shortcuts)[element]));
    ResetCurrentShortcut(shared);
    shared.requested_state = kRequestedState;
    PulseNetThread(shared);
}

}  // namespace

// Purpose: The connection dialog's network type list: when another
// connection type is picked, shows the IP address field only for TCP/IP and
// tells the menu's net thread to drop the current connection (refused while
// a network task runs).
void __fastcall CConnectionDialog_OnProviderSelected(CConnectionDialog* self, void* /*edx*/,
                                                              std::uintptr_t /*sender*/, std::int32_t index) {
    if (self->shared->busy != 0) {
        MessageForm form;
        form.copy = CopyBy::kConstruct;
        ui::message::ShowTextMessage(self->graphics, self->draw_thread, kTextBusy, kAnyRace, 0, form);
        return;
    }
    framework::CLock lock{};  // a Win32::CLock
    lock.Lock(self->shared->GetLock());
    S3RE_TRY {
        SelectProvider(self, index);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

using ProviderSelectedFn = std::uint32_t(__fastcall*)(CConnectionDialog* self, void* edx, std::uint32_t sender,
                                                      std::int32_t index);
S3RE_HOOK(0x0047db90, CConnectionDialog_OnProviderSelected,decltype(&CConnectionDialog_OnProviderSelected),
          Original_CConnectionDialog_OnProviderSelected, CConnectionDialog_OnProviderSelected);

}  // namespace s3re::game
