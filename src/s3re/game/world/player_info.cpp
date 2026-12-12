// The player info table (g_playerInfo 0x7acfa8: 20 records of 0x44 bytes,
// globals.h PlayerInfo), filled when a world has been built from a map.
// Tests in player_info_tests.cpp.
//
// CGameData::InitPlayerInfo (0x004fd0d0): () thiscall on the world, no
//   result; called by InitAfterMapLoad 0x4fd020 only. g_activePlayerCount
//   (0x7acfa4, the active player count) = 0; then for each player p:
//   record +0x00, +0x04 = 0; the name +0x08 = "" (std::string::operator=
//   of the static "" inlined: a local string from it, assign(local, 0,
//   npos), the local freed); then by the type of g_gameSettings'
//   setup p (PlayerSetup 0x4351e0, the getter 0x49f350):
//     1 (the local player): in multiplayer (IsMultiplayer 0x4318d0) the
//       lobby's player name (0x5db260 into a local, network code called as
//       the original; assign(name, 0, npos); the local destroyed: erase(0,
//       npos) 0x407b10, _Tidy(true)); else text 0x900c1 (TextAddress
//       0x5faaa0, language -1);
//     3: "(" + the lobby name + ")" (0x408e50, 0x401c70; the temporaries
//       destroyed in the original's order, one _Tidy(true) inlined);
//     2 (computer): text 0x90053;
//     other: the name stays "".
//   A text that TextAddress doesn't have (null) assigns "" directly
//   (assign_cstr_n 0x4021c0, once inlined); otherwise through a local as
//   above. Then +0x18 = the world player's +0x0c (team), +0x1c = p,
//   +0x20..+0x38 = 0; a playing player (its +0x00 non-zero) gets
//   LogPlayerLandResources(p) 0x507f60, +0x88 = 1 and one more in
//   g_activePlayerCount, any other +0x88 = 0. Last g_gameOutcome = -1.
//
// Status: verified (in-process test; emulator spec with the setups, lobby
// names and texts probed, wip/logic-r4).
//
// Known difference: the local strings' allocator bytes are uninitialized
// stack bytes of the original's frame; ours are 0 (the strings are freed
// in the function, docs/reimplementation_notes.md case b).

#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/world.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; msvc6/string.cpp).
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// world/player_queries.cpp
std::uint32_t __fastcall CGameData_LogPlayerLandResources(CGameData* world, void*, std::uint32_t player);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
std::uint32_t __fastcall GameSettings_IsMultiplayer(GameSettings* self, void*);  // ui/game_settings_load.cpp
// ui/game_settings_players.cpp
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);
std::uint32_t __fastcall LobbyClient_CGroup_GetText(void* self, void*, std::uint32_t result);  // net/lobby_group.cpp

namespace {

using msvc6::String;

constexpr std::uint32_t kTypeLocalPlayer = 1;  // Dirk::CPlayer::type
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kType3 = 3;            // shown as "(name)"
constexpr std::uint32_t kTextLocalPlayer = 0x900c1;  // the single player's name (a text id, raw-ok)
constexpr std::uint32_t kTextComputer = 0x90053;     // a computer player's name (a text id, raw-ok)
constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::int32_t kOutcomeUndecided = -1;

constexpr std::uintptr_t kStringTidy = 0x00402170;
constexpr std::uintptr_t kStringAssignChars = 0x004021c0;
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;
constexpr std::uintptr_t kStringErase = 0x00407b10;
constexpr std::uintptr_t kConcatCharsLeft = 0x00408e50;  // text + string
constexpr std::uintptr_t kConcatChars = 0x00401c70;      // string + text
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;      // GameSettings::PlayerSetup
constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;
constexpr std::uintptr_t kLobbyPlayerName = 0x005db260;  // (std::string* out) -> out, network code
constexpr std::uintptr_t kTextAddress = 0x005faaa0;      // CGraphicsData::TextAddress
constexpr std::uintptr_t kLogPlayerLand = 0x00507f60;    // CGameData::LogPlayerLandResources

template <typename T>
std::uint32_t AddressOf(const T* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t Npos() {
    return g_stringNpos;
}

void AssignString(String* name, const String* from) {
    S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(name, nullptr, from, 0, Npos());
}

// std::string::operator=(const char*) as inlined here: a null text assigns
// "" directly, any other through a local copy.
void AssignText(String* name, const char* text) {
    if (text == nullptr) {
        S3RE_CALL(kStringAssignChars, msvc6::String_AssignChars)(
            name, nullptr, texts::kEmpty.c_str(), static_cast<std::uint32_t>(std::strlen(texts::kEmpty)));
        return;
    }
    String local{};
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(&local, nullptr, 0);
    S3RE_CALL(kStringAssignChars, msvc6::String_AssignChars)(&local, nullptr, text,
                                                             static_cast<std::uint32_t>(std::strlen(text)));
    AssignString(name, &local);
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(&local, nullptr, 1);
}

// ~std::string as compiled here: erase(0, npos), then _Tidy(true).
void DestroyString(String* s) {
    S3RE_CALL(kStringErase, msvc6::String_Erase)(s, nullptr, 0, Npos());
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(s, nullptr, 1);
}

const DirkPlayer* SetupOf(std::uint32_t player) {
    return S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup)(&g_gameSettings.get(), nullptr, player);
}

const char* Text(std::uint32_t id) {
    return reinterpret_cast<const char*>(static_cast<std::uintptr_t>(
        S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(g_gfxData.get(), nullptr, id, kCurrentLanguage)));
}

// The lobby's name of setup `player` into `out`; the returned string.
String* LobbyName(std::uint32_t player, String* out) {
    return reinterpret_cast<String*>(
        static_cast<std::uintptr_t>(S3RE_CALL(kLobbyPlayerName, LobbyClient_CGroup_GetText)(
            const_cast<DirkPlayer*>(SetupOf(player)), nullptr, AddressOf(out))));
}

void SetName(String* name, std::uint32_t player) {
    const std::uint32_t type = SetupOf(player)->type;  // (the getter 0x49f350)
    if (type == kTypeLocalPlayer) {
        if ((S3RE_CALL(kIsMultiplayer, GameSettings_IsMultiplayer)(&g_gameSettings.get(), nullptr) & 0xff) != 0) {
            String lobby;
            AssignString(name, LobbyName(player, &lobby));
            DestroyString(&lobby);
        } else {
            AssignText(name, Text(kTextLocalPlayer));
        }
    } else if (type == kType3) {
        String lobby;
        String* got = LobbyName(player, &lobby);
        String open;
        S3RE_CALL(kConcatCharsLeft, msvc6::String_ConcatCharsLeft)(
            &open, texts::kOpenParenthesisOnly.c_str(), got);
        String closed;
        S3RE_CALL(kConcatChars, msvc6::String_ConcatChars)(
            &closed, &open, texts::kCloseParenthesis.c_str());
        AssignString(name, &closed);
        DestroyString(&closed);
        DestroyString(&open);  // (its _Tidy inlined in the original)
        DestroyString(&lobby);
    } else if (type == kTypeComputer) {
        AssignText(name, Text(kTextComputer));
    }
}

}  // namespace

using WorldFn = void(__fastcall*)(CGameData* world, void* edx);
void __fastcall CGameData_InitPlayerInfo(CGameData* world, void* edx);
S3RE_HOOK(0x004fd0d0, CGameData_InitPlayerInfo, WorldFn, Original_CGameData_InitPlayerInfo, CGameData_InitPlayerInfo);

// Purpose: Fills the table of player names and values that the statistics
// and the end-of-game screen show (human, lobby or computer names), and
// counts the players taking part.
void __fastcall CGameData_InitPlayerInfo(CGameData* world, void*) {
    g_activePlayerCount = 0;
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        PlayerInfo& info = g_playerInfo[p];
        info.unk00 = 0;
        info.rank = 0;
        AssignText(&info.name, texts::kEmpty.c_str());
        SetName(&info.name, p);
        layout::Player& player = world->players[p];
        info.stats.team = player.team;
        info.stats.player = static_cast<std::int32_t>(p);
        for (std::int32_t* counter = &info.stats.score; counter <= &info.stats.kills; ++counter) {
            *counter = 0;
        }
        if (player.active != 0) {
            S3RE_CALL(kLogPlayerLand, CGameData_LogPlayerLandResources)(world, nullptr, p);
            player.chat_recipient = 1;
            g_activePlayerCount = g_activePlayerCount + 1;
        } else {
            player.chat_recipient = 0;
        }
    }
    g_gameOutcome = kOutcomeUndecided;
}

}  // namespace s3re::game
