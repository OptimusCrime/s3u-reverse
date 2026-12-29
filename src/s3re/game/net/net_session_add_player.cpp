// CNetSession::OnCreatePlayer (0x00470490; was CNetSession::vf03; Dirk\Net.cpp
// or MenuShared.cpp, r20-part3): thiscall (DirectPlay player*) ret 4, the
// override of DirectX::CGameNetSession::OnCreatePlayer (vtable slot 3; its
// log calls it "OnAddPlayer"). EAX: callers ignore it (the vtable call in
// the session's message handling); left over from the last DebugLog here.
//
//   Joining closed (+0x100): as the host (GameSettings::IsHost 0x4318a0, AL)
//   the base OnCreatePlayer 0x5bc950, DebugLog "NET: Sende KillPlayer during
//   GameStart" and SendKillPlayer 0x471800(GetPlayer 0x5bd080(id), -1, 1)
//   (catch (...): DebugLog "NET: GetPlayerFromId in OnAddPlayer.1",
//   rethrow); nothing as a client.
//   Otherwise: DebugLog "NET: OnAddPlayer mit Id %x", the base
//   OnCreatePlayer, the id's entry in the add-sync dictionary (+0x928, key
//   slot +0x9a0; base_find 0x60bab0, base_remove 0x60be20) removed with
//   DebugLog "NET: Deleting Add-Sync entry for dpid %x".
//   - A client: GameSettings::AttachNetPlayerToSlot 0x434690(GetPlayer(id))
//     (catch (...): "LOB: GetPlayerFromId.1.5").
//   - The host: ok = IsSavegame 0x4373c0 (AL) or else AddNetPlayer 0x4342a0(
//     GetPlayer(id), -1) (AL) (catch (...): "LOB: GetPlayerFromId.2"). Not ok
//     (the game is full): DebugLog "NET: Sende KillPlayer wegen GameFull",
//     SendKillPlayer(GetPlayer(id), -1, 2) (catch (...): "LOB:
//     GetPlayerFromId.4"). Ok: the game setup packet (type 0x19, 0x13b bytes,
//     GameSetupPacket below) built from the game settings and sent to the
//     player (+0xf8, slot 4 (GetPlayer(id), 1 = guaranteed, packet, size);
//     catch (...): "LOB: GetPlayerFromId.3") after DebugLog "NET: Sending
//     GameSetup".
//   DebugLog "NET: Leaving OnAddPlayer".
//
// The catch (...) blocks only log and rethrow: a __finally that logs while
// the exception unwinds. The packet: bytes 1 and 3, the map name's bytes
// after its terminating zero, and the random-map values RandomMapParams
// leaves unwritten (no random-map chunk: the first four) are uninitialized
// stack bytes in the original; ours sends zeros there (known difference).
// The map name is copied without a length check (strcpy), as in the
// original; a name over 255 characters would overrun the packet in both
// (different neighbours on the stack). The original destroys the map-name
// string with the destructor inlined (erase, then _Tidy(true)); ours calls
// the string destructor 0x401b60, which does the same. A map-name string
// isn't destroyed when a later call throws (no unwinding; known
// difference, can't happen: the calls after it don't throw).

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/lobby_frames.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall GameSettings_TeamCount(::s3re::game::GameSettings* self,
                                                void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_StartGoods(const GameSettings* self, void*);  // game/ui/game_settings.cpp
std::uint32_t __fastcall GameSettings_ValueC8(::s3re::game::GameSettings* self,
                                              void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_NgoTimeout(const ::s3re::game::GameSettings* self,
                                                 void*);  // game/ui/game_settings.cpp
std::uint32_t __fastcall GameSettings_IsHost(::s3re::game::GameSettings* self,
                                             void*);  // game/ui/game_settings_load.cpp
}  // namespace s3re::game
namespace s3re::game {
std::uint32_t __fastcall DirkPlayer_RequestedRace(DirkPlayer* self, void*);  // game/net/net_player_setup.cpp
fileformats::CMapFile* __fastcall GameSettings_MapFile(const GameSettings* self, void*);  // game/framework/game_config_fields.cpp
}  // namespace s3re::game
namespace s3re::game {
}  // namespace s3re::game
namespace s3re::watcom {
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kIsHost = 0x004318a0;              // GameSettings::IsHost (AL)
constexpr std::uintptr_t kSkipListFind = 0x0060bab0;        // WCSkipNonTempBase::base_find
constexpr std::uintptr_t kSkipListRemove = 0x0060be20;      // WCSkipNonTempBase::base_remove
S3RE_CODE_CONSTANT std::uintptr_t kIsSavegame = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);          // GameSettings::IsSavegame (AL)
S3RE_CODE_CONSTANT std::uintptr_t kOption2A = S3RE_CODE(0x00435aa0, GameSettings_Option2A);            // GameSettings::Option2A (AL)
S3RE_CODE_CONSTANT std::uintptr_t kByClan = S3RE_CODE(0x00435ab0, GameSettings_ByClan);              // GameSettings::ByClan (AL)
constexpr std::uintptr_t kTeamCount = 0x00435660;           // GameSettings::TeamCount (AL)
constexpr std::uintptr_t kStartGoods = 0x00412300;          // GameSettings::StartGoods (AL)
constexpr std::uintptr_t kPlayerCount = 0x0049f540;       // GameSettings::PlayerCount
constexpr std::uintptr_t kMapFile = 0x00412340;             // GetMemberDword84 as GameSettings_MapFile (the settings' map file)
constexpr std::uintptr_t kValueC8 = 0x00436f70;             // GameSettings::ValueC8 (AL)
S3RE_CODE_CONSTANT std::uintptr_t kRandomRaceAmazons = S3RE_CODE(0x00437450, GameSettings_RandomRaceAmazons);   // GameSettings::RandomRaceAmazons (AL)
S3RE_CODE_CONSTANT std::uintptr_t kGoodsObjective = S3RE_CODE(0x00437460, GameSettings_GoodsObjective);      // GameSettings::GoodsObjective (AL)
constexpr std::uintptr_t kNgoTimeout = 0x00437470;          // GameSettings::NgoTimeout (AL)

constexpr std::uint32_t kAllPlayers = 0xffffffffu;  // SendKillPlayer's "to everyone" / AddNetPlayer's any slot
constexpr std::uint32_t kKillReasonGameStart = 1;
constexpr std::uint32_t kKillReasonGameFull = 2;
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint8_t kPacketGameSetup = 0x19;
constexpr std::uint8_t kToEveryone = 0xff;
constexpr std::size_t kMapNameBytes = 256;

// The game setup the host sends a joining player (type 0x19).
#pragma pack(push, 1)
struct GameSetupPacket {
    std::uint8_t type;           // +0x00 0x19
    std::uint8_t unk01;          // uninitialized in the original
    std::uint8_t to;             // +0x02 0xff
    std::uint8_t unk03;          // uninitialized in the original
    std::uint8_t alliances;      // +0x04 0: Option2A off, 1: on, 2: on and by clan
    std::uint8_t team_count;     // +0x05
    char map_name[kMapNameBytes];  // +0x06
    std::uint8_t start_goods;    // +0x106
    std::uint32_t random_map[5];  // +0x107 RandomMapParams' five values
    std::uint32_t player_count;  // +0x11b (GameSettings::PlayerCount)
    std::uint32_t map_checksum;  // +0x11f
    std::uint8_t game_guid[16];  // +0x123
    std::uint32_t saved_tick;    // +0x133
    std::uint16_t saved_seed;    // +0x137
    std::uint8_t flags;          // +0x139 bit 0 savegame, 1 random race amazons, 2 goods objective, 3.. ValueC8
    std::uint8_t ngo_timeout;    // +0x13a
};
#pragma pack(pop)
static_assert(offsetof(GameSetupPacket, start_goods) == 0x106);
static_assert(offsetof(GameSetupPacket, player_count) == 0x11b);
static_assert(offsetof(GameSetupPacket, game_guid) == 0x123);
static_assert(offsetof(GameSetupPacket, flags) == 0x139);
static_assert(sizeof(GameSetupPacket) == 0x13b);

// The catch (...) blocks: log, then let the exception go on.
int LogAndPass(const GameText& text) {
    GameDebugLog(text);
    return msvc6::kNotCaught;
}

// 0x4704f2..0x470506: as the host while the game starts.
void KillJoiningPlayer(net::NetSession* self, std::uint32_t id, std::uint32_t reason, const GameText& catchText) {
    S3RE_TRY {
        (self)->SendKillPlayer(self->GetPlayer(id), kAllPlayers, reason);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            LogAndPass(catchText);
        }
    } S3RE_END;
}

void AttachPlayerGuarded(framework::CGameNetSession* self, std::uint32_t id) {
    S3RE_TRY {
        g_gameSettings->AttachNetPlayerToSlot((self)->GetPlayer(id));
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            LogAndPass(texts::kLobGetPlayerFromId1_5);
        }
    } S3RE_END;
}

// 0x4705d1..0x4705fe: AL 1 for a savegame, else AddNetPlayer's AL.
std::uint8_t AddPlayerGuarded(framework::CGameNetSession* self, std::uint32_t id) {
    std::uint8_t added = 1;
    S3RE_TRY {
        if (g_gameSettings->IsSavegame() == 0) {
            added = static_cast<std::uint8_t>(g_gameSettings->AddNetPlayer(
                (self)->GetPlayer(id), kAllPlayers));
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            LogAndPass(texts::kLobGetPlayerFromId2);
        }
    } S3RE_END;
    return added;
}

void SendSetupGuarded(net::NetSession* self, std::uint32_t id, const GameSetupPacket* packet) {
    S3RE_TRY {
        framework::CPlayer* const player = self->GetPlayer(id);
        self->local_player->Send(player, kSendGuaranteed, packet,
                                                                     sizeof(GameSetupPacket));
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            LogAndPass(texts::kLobGetPlayerFromId3);
        }
    } S3RE_END;
}

// 0x470610..0x4708a8: the game setup from the settings.
void BuildGameSetup(GameSetupPacket* packet) {
    std::memset(packet, 0, sizeof(*packet));  // the original's uninitialized bytes: 0 here
    g_gameSettings->IsSavegame();  // called once more, the result unused
    std::uint32_t values[5] = {};
    g_gameSettings->RandomMapParams(
        &values[0], &values[1],
        &values[2], &values[3],
        &values[4]);
    packet->type = kPacketGameSetup;
    packet->to = kToEveryone;
    if (g_gameSettings->Option2A() != 0) {
        packet->alliances = static_cast<std::uint8_t>(g_gameSettings->ByClan() != 0 ? 2 : 1);
    } else {
        packet->alliances = 0;
    }
    packet->team_count =
        static_cast<std::uint8_t>(S3RE_CALL(kTeamCount, GameSettings_TeamCount)(&g_gameSettings, nullptr));
    packet->start_goods =
        static_cast<std::uint8_t>(S3RE_CALL(kStartGoods, GameSettings_StartGoods)(&g_gameSettings, nullptr));
    std::memcpy(packet->random_map, values, sizeof(values));
    packet->player_count = g_gameSettings->PlayerCount();
    msvc6::String name{};
    const auto* const result =
        g_gameSettings->MapName(&name);
    std::strcpy(packet->map_name, result->ptr != nullptr ? result->ptr : g_stringNullBuffer.get());
    msvc6::String_Destroy(&name, nullptr);
    packet->map_checksum = S3RE_CALL(kMapFile, GameSettings_MapFile)(&g_gameSettings.get(), nullptr)->GetChecksum();
    const std::uint8_t savegame = g_gameSettings->IsSavegame() & 1;
    std::uint32_t guid[4];
    std::memcpy(packet->game_guid, g_gameSettings->GameGuid(guid), sizeof(packet->game_guid));
    g_gameSettings->SavedTickAndSeed(&packet->saved_tick, &packet->saved_seed);
    std::uint8_t flags =
        static_cast<std::uint8_t>(static_cast<std::uint8_t>(S3RE_CALL(kValueC8, GameSettings_ValueC8)(&g_gameSettings, nullptr)) << 3) | savegame;
    flags = static_cast<std::uint8_t>((flags & ~0x02) | ((g_gameSettings->RandomRaceAmazons() & 1) << 1));
    flags = static_cast<std::uint8_t>((flags & ~0x04) | ((g_gameSettings->GoodsObjective() & 1) << 2));
    packet->flags = flags;
    packet->ngo_timeout =
        static_cast<std::uint8_t>(S3RE_CALL(kNgoTimeout, GameSettings_NgoTimeout)(&g_gameSettings, nullptr));
}

}  // namespace

std::uint32_t __fastcall DirectX_CGameNetSession_OnCreatePlayer(
    framework::CGameNetSession* self, void* edx, const framework::CreatePlayerMessage* message);  // game/framework/directx_netsession_game.cpp
using OnCreatePlayerFn = std::uint32_t(__fastcall*)(net::NetSession* self, void* edx,
                                                    const framework::CreatePlayerMessage* message);
std::uint32_t __fastcall CNetSession_OnCreatePlayer(net::NetSession* self, void* edx,
                                                    const framework::CreatePlayerMessage* message);

S3RE_HOOK(0x00470490, CNetSession_OnCreatePlayer, decltype(&CNetSession_OnCreatePlayer), Original_CNetSession_OnCreatePlayer,
          CNetSession_OnCreatePlayer);

std::uint32_t net::NetSession::OnCreatePlayer(const framework::CreatePlayerMessage* message) {
    return CNetSession_OnCreatePlayer(this, nullptr, message);
}

// Purpose: A player has joined the network session. While the game is
// starting the host throws the newcomer out again; otherwise the client
// gives the player its slot, and the host adds the player to the game
// settings and sends it the game setup (map, options), or throws it out
// when the game is full.
std::uint32_t __fastcall CNetSession_OnCreatePlayer(net::NetSession* self, void*,
                                                    const framework::CreatePlayerMessage* message) {
    const std::uint32_t id = message->id;
    if (self->closed != 0) {
        if (static_cast<std::uint8_t>(S3RE_CALL(kIsHost, GameSettings_IsHost)(&g_gameSettings, nullptr)) != 0) {
            S3RE_CALL(0x005bc950, DirectX_CGameNetSession_OnCreatePlayer)(self, nullptr, message);
            GameDebugLog(texts::kNetKillPlayerDuringGameStart);
            KillJoiningPlayer(self, id, kKillReasonGameStart, texts::kNetGetPlayerFromIdOnAddPlayer1);
        }
    } else {
        GameDebugLog(texts::kNetOnAddPlayer, id);
        S3RE_CALL(0x005bc950, DirectX_CGameNetSession_OnCreatePlayer)(self, nullptr, message);
        net::SyncInfoDictionary* const sync = self->sync_list.get();
        sync->last.key = id;
        if (sync->Plain()->BaseFind(&sync->last.key) != nullptr) {
            sync->last.key = id;
            sync->Plain()->BaseRemove(&sync->last.key);
            GameDebugLog(texts::kNetDeletingAddSync, id);
        }
        if (static_cast<std::uint8_t>(S3RE_CALL(kIsHost, GameSettings_IsHost)(&g_gameSettings, nullptr)) == 0) {
            AttachPlayerGuarded(self, id);
        } else if (AddPlayerGuarded(self, id) == 0) {
            GameDebugLog(texts::kNetKillPlayerGameFull);
            KillJoiningPlayer(self, id, kKillReasonGameFull, texts::kLobGetPlayerFromId4);
        } else {
            GameSetupPacket packet;
            BuildGameSetup(&packet);
            GameDebugLog(texts::kNetSendingGameSetup);
            SendSetupGuarded(self, id, &packet);
        }
    }
    GameDebugLog(texts::kNetLeavingOnAddPlayer);
    return 0;
}

}  // namespace s3re::game
