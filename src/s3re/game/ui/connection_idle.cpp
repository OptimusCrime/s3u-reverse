// Menus::priv::CConnectionDialog::OnIdle (0x0047e270; Dirk\netdialogs.cpp,
// r20-part4). thiscall (unused) ret 4; EAX left over (ours 0; the caller,
// the dialog's idle dispatch, ignores it).
//
// The shared data (CMenuSharedData) is +0xc0, the draw thread +0xc4, the
// graphics data +0xc8; the lists: connections +0x144, games +0x148,
// players +0x14c; the status text +0x16c; the dialog's copy of the running
// sessions +0x200 (a Watcom vector of 0x60-byte CRunningSession records,
// buffer +8, count +0x14).
//
//   strings `message` and `line`;
//   the error flag (+0x70) and code (+0x6c) read under the lock;
//   when flagged: unless the code is 0x88770118 (DPERR_USERCANCEL) or
//     0x88770136, the message "DirectPlay error: " + ErrorCodeToString
//     0x5c0430 (concat 0x408e50) in a message box; then under the lock
//     the flag cleared, the net state +0xc = the requested one +8, the
//     shared event pulsed (PulseEvent; ThrowWin32Error 0x610de0 with an
//     empty string on failure);
//   under the lock (state 9):
//     an empty connection list in net state >= 1 (+8, signed) gets the
//       connection shortcuts' (+0x18, 64-byte records, count +0x2c) short
//       names; a TCP/IP service provider (+0x7c, GetServiceProvider
//       0x5bac80 == DPSPGUID_TCPIP) shows the address controls (group
//       slot 0 on the element of +0x154 and on +0x168), selects nothing,
//       then the first TCP/IP shortcut; otherwise the shortcut equal to
//       +0x7c (the vector's find, vtable slot 3) or nothing;
//     the session copy = shared +0x34 (Resize(0) 0x463bc0, Assign
//       0x463b80) unless it's the same object;
//     the game list cleared and refilled: each session's name
//       (CRunningSession::GetName 0x5bb210), for the same build
//       (+0x40/+0x44 == g_buildInfo) " " + text 0x9016b appended when its
//       +0x4c bit 0 is set, otherwise " (" + version / 100 + "." +
//       version % 100 + ")" (+0x48; _itoa 0x621380 radix 10); AddItem;
//     the game list's selection: the session equal to shared +0xcc (find)
//       or none;
//     the player list cleared and refilled with the players' names
//       (shared +0x50, a pointer vector, count +0x64; CPlayer::GetName
//       0x5c0f20);
//     the status text = text shared +0x78 (CStaticText::SetText 0x41c810,
//       a string by value built in the argument area);
//   `line` erased and released inline (fields cleared), `message` erased
//   and freed. The strings only go to the
// callees by contents.
// Unwinding: funcinfo of 0x63cf03 (37 states, table below).

#include "game/ui/controls_layout.h"
#include "game/framework/critical_section.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_convert.cpp
char* Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/string.cpp
String* String_ConcatChars(String* self, const String* left, const char* right);
String* String_ConcatChars2(String* self, const String* left, const char* right);
String* String_ConcatCharsLeft(String* self, const char* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// framework/directx_drawer.cpp
void* ReturnThis(void* self);
// framework/directx_input.cpp
msvc6::String* DirectX_CDirectPlayException_ErrorCodeToString(msvc6::String* result, std::int32_t code);
// framework/directx_play.cpp
// framework/win32_locks.cpp
// framework/win32_throwers.cpp
void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const msvc6::String* location);
// ui/ui_dialog_setters.cpp
// ui/ui_group_members.cpp
// ui/ui_list_items.cpp
// ui/ui_list_selection.cpp
// ui/ui_static_text.cpp
void CStaticText_SetText(ui::CStaticText* self, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uint32_t kUserCancelled = 0x88770118u;  // DPERR_USERCANCEL
constexpr std::uint32_t kSessionLost = 0x88770136u;    // DPERR_SESSIONLOST
constexpr std::uint32_t kTextOtherBuild = 0x9016b;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kScrollTo = 0;
constexpr std::uint32_t kSelect = 1;

// 0x47e2fc: the connection error, then the flag cleared and the thread woken.
void ReportError(CConnectionDialog* self, std::uint32_t code) {
    if (code != kUserCancelled && code != kSessionLost) {
        String name;
        DirectX_CDirectPlayException_ErrorCodeToString(&name, static_cast<std::int32_t>(code));
        const String message = String(texts::kDirectPlayErrorPrefix.c_str()) + name;
        self->draw_thread->ShowMessageBox(&message, kButtonsOk);
    }
    const GameLock locked(self->shared->GetLock());
    self->shared->error_flag = 0;
    self->shared->requested_state = self->shared->net_state;
    self->shared->net_to_event->Pulse();
}

bool IsTcpIp(framework::CConnectionShortcut& shortcut) {
    return std::memcmp(shortcut.GetServiceProvider(), &g_dpspGuidTcpip.get()[0], sizeof(framework::Guid)) == 0;
}

// The place of `value` in a list, or kNone.
template <typename Vector, typename Value>
std::uint32_t Find(Vector& list, const Value& value) {
    std::int32_t index = 0;
    return list.length != 0 && list.Find(&value, watcom::FindMode::Any, &index) != 0 ? static_cast<std::uint32_t>(index)
                                                                                    : kNone;
}

// 0x47e4b3: an empty connection list filled.
void FillConnections(CConnectionDialog* self) {
    MenuSharedData* const shared = self->shared;
    for (framework::CConnectionShortcut& connection : shared->shortcuts) {
        self->provider_list->AddItem(connection.GetShortName(), kScrollTo);
    }
    if (!IsTcpIp(shared->shortcut)) {
        self->provider_list->SetSelection(Find(shared->shortcuts, shared->shortcut), kSelect);
        return;
    }
    // 0x47e524: the address controls, then the first TCP/IP connection.
    self->AddChild(ElementOf(self->address_edit));
    self->AddChild(self->address_label);
    self->provider_list->SetSelection(kNone, kSelect);
    for (std::uint32_t i = 0; i < shared->shortcuts.length; ++i) {
        if (IsTcpIp(shared->shortcuts[i])) {
            self->provider_list->SetSelection(i, kSelect);
            return;
        }
    }
}

// What the game list shows for a session: its name, for an Amazons game of
// the same build a note, for another build its version " (1.60)".
String GameLine(CConnectionDialog* self, framework::CRunningSession& session) {
    String line = session.name;
    const std::uint32_t* const build = g_buildInfo.get();
    if (session.desc.build[0] == build[0] && session.desc.build[1] == build[1]) {
        if ((session.desc.options & 1) != 0) {
            line += texts::kSpace.c_str();
            line += self->graphics->TextAddress(kTextOtherBuild, kAnyVariant);
        }
        return line;
    }
    char number[36];
    line += texts::kOpenParenthesis.c_str();
    line += msvc6::Crt_itoa(session.desc.version / 100, number, 10u);
    line += texts::kFullStop.c_str();
    line += msvc6::Crt_itoa(session.desc.version % 100, number, 10u);
    line += texts::kCloseParenthesis.c_str();
    return line;
}

// 0x47e5f4: the session copy and the game list.
void FillGames(CConnectionDialog* self) {
    self->sessions = self->shared->sessions;
    self->game_list->Clear();
    for (framework::CRunningSession& session : self->sessions) {
        const String line = GameLine(self, session);
        self->game_list->AddItem(&line, kScrollTo);
    }
    self->game_list->SetSelection(Find(self->sessions, self->shared->session), kSelect);
}

// 0x47eafb: the players and the status text.
void FillPlayers(CConnectionDialog* self) {
    self->player_list->Clear();
    for (std::uint32_t i = 0; i < self->shared->players.length; ++i) {
        self->player_list->AddItem(self->shared->players.At(i)->GetName(), kScrollTo);
    }
    const char* const text = self->graphics->TextAddress(self->shared->status_text, kAnyVariant);
    CStaticText_SetText(self->status_text, text != nullptr ? String(text) : String());
}

}  // namespace

S3RE_METHOD(0x0047e270, CConnectionDialog::OnIdle);

// Purpose: Keeps the network connection dialog up to date while it is
// open: reports a DirectPlay error, fills the list of connection types
// once, and refreshes the lists of running games and players and the
// status line from what the network thread found.
std::uint32_t CConnectionDialog::OnIdle(ui::CScreenElement*) {
    bool failed = false;
    std::uint32_t code = 0;
    {
        const GameLock locked(shared->GetLock());
        failed = shared->error_flag != 0;
        code = static_cast<std::uint32_t>(shared->last_error);
    }
    if (failed) {
        ReportError(this, code);
    }
    const GameLock locked(shared->GetLock());
    if (provider_list->GetItems()->length == 0 &&
        shared->net_state >= static_cast<std::int32_t>(MenuNetState::kIdle)) {
        FillConnections(this);
    }
    FillGames(this);
    FillPlayers(this);
    return 0;
}

}  // namespace s3re::game
