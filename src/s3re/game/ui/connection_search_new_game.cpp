// CConnectionDialog::OnSearchGames (0x0047df70) and OnNewGame (0x0047efd0),
// Dirk\netdialogs.cpp; starts Ghidra missed (wip/b1-part3:
// re/extra_functions.tsv). thiscall (sender) ret 4: the functors of the
// connection dialog's "search games" and "new game" buttons.
//
// The dialog: the shared data (CMenuSharedData) +0xc0 (its busy flag +0x14,
// net state +0xc, the game name string +0x13c), the draw thread +0xc4, the
// graphics data +0xc8; the connection list +0x144 (a CListBox*), the
// player name edit +0x150 and the address edit +0x154 (CEditControl*).
// The messages (TextAddress 0x5faaa0 (id, -1), ShowMessageBox 0x496d50
// (&message, 1) on the draw thread) are built and destroyed inline
// (inline_message_kit.h; the allocator bytes are uninitialized frame bytes,
// ours 0):
// OnSearchGames:
// - busy: the text 0x900b3 (temporaries by _Tidy(false) + assign), the
//   message erased (0x407b10) and released inline: EAX as that release;
// - no connection selected (CListBox::GetSelection 0x41f3a0 == -1): the
//   text 0x90018 (the copy by string(x, 0, -1) 0x4078a0), erase and
//   _Tidy(true) 0x402170 (EAX = its);
// - otherwise CMenuSharedData::RequestOpenConnection 0x467390 (selection,
//   &address) with the address edit's text (CEditControl::GetText
//   0x418a10); the text erased and released inline (EAX as that release).
// OnNewGame:
// - busy: the text 0x900b3; no connection: 0x90018 (both temporaries by
//   their constructors 0x407a50 / 0x4078a0; erase, _Tidy(true): EAX);
// - an empty player name (compare_cstr 0x40a0e0 with ""): the text 0x90070;
// - otherwise, under the shared data's lock (GetLock 0x4672d0, CLock
//   0x60da00): in net state 1 RequestOpenConnection as above; the
//   configuration's player name (g_config, SetStringMember14_412130
//   0x412130) and the shared data's string +0x13c (assign_substr 0x401d60)
//   = the name edit's text (each read by its own GetText); the dialog's
//   element (vbptr +4) gets PostCommand 0x416140 (12, 0); ~CLock 0x60da20,
//   EAX = its.
// Unwinding (funcinfos 0x677d48 / 0x677f88): the lock, each live string by
// ~string 0x401b60, _Tidy_free 0x401d20 while one is built or erased.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/string_members.cpp
void __fastcall SetStringMember14_412130(s3re::game::GameConfig* self, void*, const msvc6::String* x);
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// net/menu_shared_requests.cpp
std::uint32_t __fastcall CMenuSharedData_RequestOpenConnection(MenuSharedData* self, void*, std::uint32_t providerIndex,
                                                               const msvc6::String* address);
// ui/ui_dialog_setters.cpp
// ui/ui_group_children.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using msvc6::String;
using ui::message::CopyBy;
using ui::message::End;
using ui::message::HeldBy;
using ui::message::MessageForm;

S3RE_CODE_CONSTANT std::uintptr_t kSetPlayerName = S3RE_CODE(0x00412130, SetStringMember14_412130);     // SetStringMember14_412130 (the string +0x14)

constexpr std::uint32_t kTextBusy = 0x900b3;        // raw-ok: a text id
constexpr std::uint32_t kTextNoConnection = 0x90018;  // raw-ok: a text id
constexpr std::uint32_t kTextNoName = 0x90070;      // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::uint32_t kCommandNewGame = 12;  // PostCommand's command: probably "continue to the game setup"

void TidyFree(String* s) { ui::message::TidyFree(s); }
void Destroy(String* s) { s->Destroy(); }

void ShowText(CConnectionDialog* self, std::uint32_t textId, std::uint32_t race, MessageForm form) {
    ui::message::ShowTextMessage(self->graphics, self->draw_thread, textId, race, 0, form);
}

bool Busy(CConnectionDialog* self) { return self->shared->busy != 0; }

std::uint32_t Selection(CConnectionDialog* self) {
    return self->provider_list->GetSelection();
}

// `body` while the edit's text is live (~string on unwinding), then the
// text erased (_Tidy_free on unwinding).
template <typename F>
void WithText(ui::CEditControl* edit, String* text, F&& body) {
    edit->GetText(text);
    S3RE_TRY {
        body();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Destroy(text);
        }
    } S3RE_END;
    S3RE_TRY {
        msvc6::String_Erase(text, nullptr, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            TidyFree(text);
        }
    } S3RE_END;
}

void OpenConnection(CConnectionDialog* self, String* address) {
    self->shared->RequestOpenConnection(Selection(self), address);
}

// OnNewGame's part under the lock (0x47f33e..0x47f453).
void StartNewGame(CConnectionDialog* self) {
    if (self->shared->requested_state == static_cast<std::int32_t>(MenuNetState::kIdle)) {
        String address;
        WithText(self->address_edit, &address, [&] { OpenConnection(self, &address); });
        msvc6::String_Tidy(&address, nullptr, 1);
    }
    String name;
    WithText(self->name_edit, &name,
             [&] { g_config->SetPlayerName(&name); });
    msvc6::String_Tidy(&name, nullptr, 1);
    String again;
    WithText(self->name_edit, &again,
             [&] { msvc6::String_AssignSubstr(&self->shared->player_name, nullptr, &again, 0, g_stringNpos.get()); });
    msvc6::String_Tidy(&again, nullptr, 1);
    self->Element()->PostCommand(kCommandNewGame, 0u);
}

}  // namespace

void __fastcall CConnectionDialog_OnSearchGames(CConnectionDialog* self, void* edx, std::uintptr_t sender);
void __fastcall CConnectionDialog_OnNewGame(CConnectionDialog* self, void* edx, std::uintptr_t sender);
using ConnectionButtonFn = decltype(&CConnectionDialog_OnSearchGames);

S3RE_HOOK(0x0047df70, CConnectionDialog_OnSearchGames, decltype(&CConnectionDialog_OnSearchGames), Original_CConnectionDialog_OnSearchGames,
          CConnectionDialog_OnSearchGames);
S3RE_HOOK(0x0047efd0, CConnectionDialog_OnNewGame,decltype(&CConnectionDialog_OnNewGame), Original_CConnectionDialog_OnNewGame,
          CConnectionDialog_OnNewGame);

// Purpose: The connection dialog's "search games" button: opens the chosen
// connection (with the address typed in) so that the running games can be
// listed; refused while another network task runs or without a connection.
void __fastcall CConnectionDialog_OnSearchGames(CConnectionDialog* self, void*, std::uintptr_t) {
    if (Busy(self)) {
        MessageForm form;
        form.end = End::kRelease;
        ShowText(self, kTextBusy, kAnyRace, form);
        return;
    }
    const std::uint32_t selection = Selection(self);
    if (selection == kNoSelection) {
        MessageForm form;
        form.copy = CopyBy::kConstruct;
        ShowText(self, kTextNoConnection, selection, form);
        return;
    }
    String address;
    WithText(self->address_edit, &address, [&] { OpenConnection(self, &address); });
    ui::message::ReleaseInline(&address);
}

// Purpose: The connection dialog's "new game" button: with a connection
// and a player name, stores the name, opens the connection if needed and
// moves on to the game setup.
void __fastcall CConnectionDialog_OnNewGame(CConnectionDialog* self, void*, std::uintptr_t) {
    MessageForm form;
    form.held = HeldBy::kConstruct;
    form.copy = CopyBy::kConstruct;
    if (Busy(self)) {
        ShowText(self, kTextBusy, kAnyRace, form);
        return;
    }
    const std::uint32_t selection = Selection(self);
    if (selection == kNoSelection) {
        ShowText(self, kTextNoConnection, selection, form);
        return;
    }
    String name;
    bool empty = false;
    WithText(self->name_edit, &name,
             [&] { empty = static_cast<std::uint32_t>(name.CompareText(texts::kEmpty.c_str())) == 0; });
    msvc6::String_Tidy(&name, nullptr, 1);
    if (empty) {
        ShowText(self, kTextNoName, kAnyRace, form);
        return;
    }
    framework::CLock lock{};  // a Win32::CLock
    lock.Lock(self->shared->GetLock());
    S3RE_TRY {
        StartNewGame(self);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

}  // namespace s3re::game
