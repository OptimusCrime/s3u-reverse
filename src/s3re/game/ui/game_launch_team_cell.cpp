// CGameLaunchDialog::OnTeamCell (0x0048d9e0; Dirk\netdialogs.cpp;
// wip/b1-part3, a start Ghidra missed: re/extra_functions.tsv). thiscall,
// (column, row, c) ret 0xc: the functor of the team column of the launch
// dialog's player list (its constructor 0x48b8d0 stores it at +0xc98).
//
// Only when GameSettings::FirstSetupHasParty 0x431900 (on g_gameSettings
// 0x7a7a18; AL; else EAX = its): the shared data's (+0xc4) state +8 read
// under its lock (CMenuSharedData::GetLock 0x4672d0, a Win32::CLock
// 0x60da00 / ~CLock 0x60da20 around the read); state 4 or 5 only (else EAX
// = ~CLock's). Then:
// - the host (GameSettings::IsHost 0x4318a0), a savegame (IsSavegame
//   0x4373c0) or GameSettings::Option2A 0x435aa0 set: the text 0x900b1,
//   0x9012a or 0x90144 (CGraphicsData::TextAddress 0x5faaa0 on +0xc8, (id,
//   -1)) in a message box: a string `message` (allocator byte: the row's
//   low byte, the original's argument slot; _Tidy(false) 0x402170); for a
//   non-null text s1 = text (allocator the same, _Tidy(false), assign(text,
//   strlen) 0x4021c0), a copy string(s1, 0, -1, &row) 0x4078a0, message =
//   assign(copy, 0, npos) 0x401d60, the copy and s1 _Tidy(true);
//   ShowMessageBox 0x496d50 on +0xc0 (&message, 1), erase(0, npos)
//   0x407b10, _Tidy(true). EAX: _Tidy's.
// - otherwise: id = PlayerIdForRow(row) 0x4916d0 (-1: EAX = -1); local =
//   GameSettings::LocalPlayerId 0x434cb0; team = GetMemberDword14 0x49f590
//   of GameSettings::PlayerSetup(id) 0x4351e0; when the local player's
//   (PlayerSetupById(local) 0x435390) team differs, its SetFlag54(0)
//   0x49f610 (not ready any more); then its RequestParty(team) 0x49f5a0.
//   EAX: RequestParty's.
// Unwinding: only the stubbed-out callees could throw; ours destroys the
// live strings like the original's states (~string 0x401b60).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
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
// framework/win32_locks.cpp
// framework/win32_locks.cpp
// graphics/graphics_helpers.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/game_launch_player_row.cpp
// ui/game_settings_access.cpp
// ui/game_settings_players.cpp
// ui/menu_thread_members.cpp

namespace {

using msvc6::String;

constexpr std::int32_t kStateSetup = 4;  // the shared data's states in which teams can change
constexpr std::int32_t kStateSetupToo = 5;
constexpr std::uint32_t kTextHost = 0x900b1;      // raw-ok: a text id
constexpr std::uint32_t kTextSavegame = 0x9012a;  // raw-ok: a text id
constexpr std::uint32_t kTextOption2A = 0x90144;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;   // TextAddress's second argument
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;     // a literal length, not npos
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint32_t kNoPlayer = 0xFFFFFFFFu;  // PlayerIdForRow: no player in the row
constexpr std::uint32_t kNotReady = 0;

GameSettings& Settings() { return g_gameSettings.get(); }
void Tidy(String* s, std::uint32_t built) {
    s->Tidy(built);
}

// The text in a message box (0x48da56..0x48db37 and its two copies).
void ShowText(CGameLaunchDialog* self, std::uint32_t textId, std::uint8_t rowByte) {
    const char* text = self->graphics->TextAddress(textId, kAnyRace);
    const std::uint8_t* const allocator = &rowByte;
    String message;
    message.allocator = *allocator;
    Tidy(&message, 0);
    S3RE_TRY {
        if (text != nullptr) {
            String first;
            first.allocator = *allocator;
            Tidy(&first, 0);
            S3RE_TRY {
                first.AssignChars(text,
                                                                   static_cast<std::uint32_t>(std::strlen(text)));
                String copy;
                copy.FromSubstr(&first, 0, kWhole, allocator);
                S3RE_TRY {
                    message.AssignSubstr(&copy, 0,
                                                                         g_stringNpos.get());
                } S3RE_FINALLY {
                    if (S3RE_UNWINDING) {
                        copy.Destroy();
                    }
                } S3RE_END;
                Tidy(&copy, 1);
            } S3RE_FINALLY {
                if (S3RE_UNWINDING) {
                    first.Destroy();
                }
            } S3RE_END;
            Tidy(&first, 1);
        }
        self->draw_thread->ShowMessageBox(
            &message, kMessageBoxOk);
        message.Erase(0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message.Destroy();
        }
    } S3RE_END;
    Tidy(&message, 1);
}

// The local player joins the row's player's team (leaving "ready" when the
// team changes).
void JoinTeamOfRow(CGameLaunchDialog* self, std::uint32_t row) {
    const std::uint32_t id = static_cast<std::uint32_t>(self->PlayerIdForRow(row));
    if (id == kNoPlayer) {
        return;
    }
    const std::uint32_t local = Settings().LocalPlayerId();
    const std::uint32_t team = Settings().PlayerSetup(id)->Party();
    if (Settings().PlayerSetupById(local)->Party() != team) {
        Settings().PlayerSetupById(local)->SetFlag54(kNotReady);
    }
    Settings().PlayerSetupById(local)->RequestParty(team);
}

}  // namespace

// Purpose: A click on a player's team cell in the game launch dialog: the
// local player asks to join that player's team, unless the game's settings
// don't allow team changes (host, savegame, fixed teams: then a message
// says so).
void __fastcall CGameLaunchDialog_OnTeamCell(CGameLaunchDialog* self, void* /*edx*/, std::uintptr_t /*column*/,
                                                      std::uint32_t row, std::uint32_t /*c*/) {
    const std::uint32_t party = Settings().FirstSetupHasParty();
    if ((party & 0xff) == 0) {
        return;
    }
    framework::CLock lock{};  // a Win32::CLock (one pointer)
    lock.Lock(self->shared->GetLock());
    const std::int32_t state = self->shared->net_state;
    lock.Unlock();
    if (state != kStateSetup && state != kStateSetupToo) {
        return;
    }
    const auto rowByte = static_cast<std::uint8_t>(row);  // the allocator bytes: the low byte of `row`'s slot
    if ((Settings().IsHost() & 0xff) != 0) {
        ShowText(self, kTextHost, rowByte);
        return;
    }
    if (Settings().IsSavegame() != 0) {
        ShowText(self, kTextSavegame, rowByte);
        return;
    }
    if (Settings().Option2A() != 0) {
        ShowText(self, kTextOption2A, rowByte);
        return;
    }
    JoinTeamOfRow(self, row);
}

using OnTeamCellFn = std::uint32_t(__fastcall*)(CGameLaunchDialog* self, void* edx, std::uint32_t column,
                                                std::uint32_t row, std::uint32_t c);
S3RE_HOOK(0x0048d9e0, CGameLaunchDialog_OnTeamCell,decltype(&CGameLaunchDialog_OnTeamCell), Original_CGameLaunchDialog_OnTeamCell,
          CGameLaunchDialog_OnTeamCell);

}  // namespace s3re::game
