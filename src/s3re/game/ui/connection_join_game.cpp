// CConnectionDialog::OnJoinGame (0x0047f480; Dirk\netdialogs.cpp;
// b3-part8): thiscall (sender) ret 4, the functor (+0x1e8) of the "Join
// Game" button (+0x13c).
//
// The dialog: the shared data (CMenuSharedData) +0xc0, the draw thread
// +0xc4, the graphics data +0xc8, the game list +0x148 (CListBox*), the
// player name edit +0x150 (CEditControl*).
// A local CRunningSession (0x5bb040; 0x60 bytes: the description, its name
// string +0x50) lives through the whole function.
// - The configuration's player name (g_config, SetStringMember14_412130
//   0x412130) = the name edit's text (GetText 0x418a10; erased 0x407b10,
//   _Tidy(true)).
// - busy (shared +0x14): the text 0x900b3 in a message box (the messages:
//   inline_message_kit.h, text and copy by their constructors 0x407a50 /
//   0x4078a0, erase and _Tidy(true)).
// - Under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00): the
//   local session = the shared data's (+0xcc, 0x50 bytes copied, its name
//   +0x11c assigned 0x401d60); the shared data's player name +0x13c = the
//   name edit's text (a second GetText). ~CLock.
// - No game selected (CListBox::GetSelection 0x41f3a0 on +0x148 == -1): the
//   text 0x90019 (race argument: the selection, -1).
// - Unless g_debugSwitch: the session's build values (+0x40, +0x44) must
//   be g_buildInfo, else the text 0x9001a ("other patch level").
// - An Amazons game (the session's flags +0x4c bit 0) without the Amazons
//   installed (GameConfig::HasAmazons 0x413bd0): the text 0x9015d.
// - An empty player name (a third GetText, compare_cstr 0x40a0e0 with ""):
//   the text 0x90070.
// - PromptForCD 0x497040 on the draw thread (CD 8, or 9 for an Amazons
//   game; 0) into a temporary; when it is not "" (compare 0x40a0e0): under
//   the lock again: requested state +0xc = 4 (join); the shared data's game
//   name +0x12c = the session's name (+0x30, char*; through a temporary
//   string(chars) 0x407a50, or "" assigned by assign(ptr, n) 0x4021c0 for a
//   null name); CEvent::Pulse 0x47fc80 on lpNetToEvent; PostCommand(9, 0)
//   on the dialog's element (vbptr +4); ~CLock.
// Then the session's name erased and freed (_Tidy(true): EAX).
// Unwinding (funcinfo 0x678068, 38 states): the session (~CRunningSession
// 0x45f060, state 0), each text by ~string 0x401b60 while used, _Tidy_free
// 0x401d20 while built or erased, the messages as the kit does, the locks
// (~CLock 0x60da20). The session's name _Tidy_free while erased (37).
// Known differences: the strings' allocator bytes and the session's bytes
// the default constructor leaves alone are uninitialized frame bytes in the
// original (ours 0; the description is overwritten before it is read).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/framework/running_session.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_helpers.cpp
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructEmpty(s3re::game::framework::CRunningSession* self, void*);
// framework/game_config.cpp
// framework/string_members.cpp
void __fastcall DestroyStringMember50_45f060(s3re::game::framework::CRunningSession* self, void*);
void __fastcall SetStringMember14_412130(s3re::game::GameConfig* self, void*, const msvc6::String* x);
// framework/win32_locks.cpp
// framework/win32_synchronize.cpp
// net/menu_shared_data.cpp
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall MenuDrawThread_PromptForCD(menus::CDrawThread* self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_dialog_setters.cpp
// ui/ui_group_children.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using framework::CRunningSession;
using msvc6::String;
using ui::message::CopyBy;
using ui::message::HeldBy;
using ui::message::MessageForm;

constexpr std::uintptr_t kSessionDestroy = 0x0045f060;   // ~CRunningSession (DestroyStringMember50_45f060)
S3RE_CODE_CONSTANT std::uintptr_t kSetPlayerName = S3RE_CODE(0x00412130, SetStringMember14_412130);    // SetStringMember14_412130 (the string +0x14)
constexpr std::uintptr_t kStringTidy = 0x00402170;       // string::_Tidy

// The local CRunningSession.
constexpr std::uint32_t kFlagAmazons = 1;

constexpr std::uint32_t kTextBusy = 0x900b3;         // raw-ok: a text id
constexpr std::uint32_t kTextNoGame = 0x90019;       // raw-ok: a text id
constexpr std::uint32_t kTextOtherBuild = 0x9001a;   // raw-ok: a text id
constexpr std::uint32_t kTextNoAmazons = 0x9015d;    // raw-ok: a text id
constexpr std::uint32_t kTextNoName = 0x90070;       // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::uint32_t kCdNormal = 8;              // PromptForCD's CD argument
constexpr std::uint32_t kCdAmazons = 9;
constexpr std::int32_t kRequestJoin = 4;            // the requested net state: join a game
constexpr std::uint32_t kCommandJoin = 9;           // PostCommand's command (probably "continue to the game launch")

void ShowText(CConnectionDialog* self, std::uint32_t textId, std::uint32_t race) {
    MessageForm form;
    form.held = HeldBy::kConstruct;
    form.copy = CopyBy::kConstruct;
    ui::message::ShowTextMessage(self->graphics, self->draw_thread, textId, race, 0, form);
}

// `body` while `text` is live (~string on unwinding), then the text erased
// (_Tidy_free on unwinding) and freed.
template <typename F>
void UseThenFree(String* text, F&& body) {
    S3RE_TRY {
        body();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            text->Destroy();
        }
    } S3RE_END;
    S3RE_TRY {
        msvc6::String_Erase(text, nullptr, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            ui::message::TidyFree(text);
        }
    } S3RE_END;
    msvc6::String_Tidy(text, nullptr, 1);
}

// `body` with the name edit's text.
template <typename F>
void WithName(CConnectionDialog* self, F&& body) {
    String text;
    const auto* got = self->name_edit->GetText(&text);
    UseThenFree(&text, [&] { body(got); });
}

// `body` under the shared data's lock.
template <typename F>
void Locked(CConnectionDialog* self, F&& body) {
    framework::CLock lock{};  // a Win32::CLock
    lock.Lock(self->shared->GetLock());
    S3RE_TRY {
        body();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

bool AmazonsGame(const CRunningSession& session) { return (session.desc.options & kFlagAmazons) != 0; }

// The local session = the shared data's (0x47f5f7..0x47f630), the player name stored.
void TakeSession(CConnectionDialog* self, CRunningSession& session) {
    session.desc = self->shared->session.desc;
    msvc6::String_AssignSubstr(&session.name, nullptr, &self->shared->session.name, 0, g_stringNpos.get());
    WithName(self, [&](const String* name) {
        msvc6::String_AssignSubstr(&self->shared->player_name, nullptr, name, 0, g_stringNpos.get());
    });
}

bool CdPresent(CConnectionDialog* self, const CRunningSession& session) {
    const std::uint32_t cd = AmazonsGame(session) ? kCdAmazons : kCdNormal;
    String text;
    const auto* got = self->draw_thread->PromptForCD(&text, cd, 0u);
    bool present = false;
    UseThenFree(&text, [&] {
        present = static_cast<std::uint32_t>(got->CompareText(texts::kEmpty.c_str())) != 0;
    });
    return present;
}

// The join request (0x47fb6c..0x47fc16), under the lock.
void RequestJoin(CConnectionDialog* self, const CRunningSession& session) {
    MenuSharedData& shared = *self->shared;
    shared.requested_state = kRequestJoin;
    const char* const name = session.desc.name;
    if (name != nullptr) {
        String temporary;
        const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
        msvc6::String_FromText(&temporary, nullptr, name, &allocator);
        S3RE_TRY {
            msvc6::String_AssignSubstr(&shared.game_name, nullptr, &temporary, 0, g_stringNpos.get());
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                ui::message::TidyFree(&temporary);
            }
        } S3RE_END;
        msvc6::String_Tidy(&temporary, nullptr, 1);
    } else {
        const char* empty = texts::kEmpty.c_str();
        msvc6::String_AssignChars(&shared.game_name, nullptr, empty, msvc6::detail::Length(empty));
    }
    shared.net_to_event->Pulse();
    self->Element()->PostCommand(kCommandJoin, 0u);
}

// Everything between the session's construction and its destruction.
void JoinGame(CConnectionDialog* self, CRunningSession& session) {
    WithName(self, [&](const String* name) {
        g_config->SetPlayerName(name);
    });
    if (self->shared->busy != 0) {
        ShowText(self, kTextBusy, kAnyRace);
        return;
    }
    Locked(self, [&] { TakeSession(self, session); });
    const std::uint32_t selection = self->game_list->GetSelection();
    if (selection == kNoSelection) {
        ShowText(self, kTextNoGame, selection);
        return;
    }
    if (g_debugSwitch.get() == 0 && (session.desc.build[0] != g_buildInfo.get()[0] ||
                                     session.desc.build[1] != g_buildInfo.get()[1])) {
        ShowText(self, kTextOtherBuild, kAnyRace);
        return;
    }
    if (AmazonsGame(session) &&
        (g_config.get().HasAmazons() & 0xff) == 0) {
        ShowText(self, kTextNoAmazons, kAnyRace);
        return;
    }
    bool empty = false;
    WithName(self, [&](const String* name) {
        empty = static_cast<std::uint32_t>(name->CompareText(texts::kEmpty.c_str())) == 0;
    });
    if (empty) {
        ShowText(self, kTextNoName, kAnyRace);
        return;
    }
    if (!CdPresent(self, session)) {
        return;
    }
    Locked(self, [&] { RequestJoin(self, session); });
}

}  // namespace

// Purpose: The connection dialog's "Join Game" button: stores the player
// name, takes the selected game's session and, if the game can be joined
// (same build, the Amazons if the game uses them, a player name, the CD),
// asks the menu's net thread to join it.
void __fastcall CConnectionDialog_OnJoinGame(CConnectionDialog* self, void* /*edx*/, std::uintptr_t /*sender*/) {
    CRunningSession session{};  // frame leftovers in the original (see the header)
    session.ConstructEmpty();
    String* const name = &session.name;
    S3RE_TRY {
        JoinGame(self, session);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            S3RE_CALL(kSessionDestroy, DestroyStringMember50_45f060)(&session, nullptr);
        }
    } S3RE_END;
    S3RE_TRY {
        msvc6::String_Erase(name, nullptr, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            ui::message::TidyFree(name);
        }
    } S3RE_END;
    name->Tidy(1u);
}

using JoinGameFn = std::uint32_t(__fastcall*)(CConnectionDialog* self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x0047f480, CConnectionDialog_OnJoinGame,decltype(&CConnectionDialog_OnJoinGame), Original_CConnectionDialog_OnJoinGame,
          CConnectionDialog_OnJoinGame);

}  // namespace s3re::game
