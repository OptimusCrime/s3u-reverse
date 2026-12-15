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
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/net/lobby_frames.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall GameSettings_TeamCount(::s3re::game::GameSettings* self,
                                                void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_StartGoods(const ::s3re::game::GameSettings* self,
                                                 void*);  // game/ui/game_settings.cpp
std::uint32_t __fastcall GameSettings_ValueC8(::s3re::game::GameSettings* self,
                                              void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_NgoTimeout(const ::s3re::game::GameSettings* self,
                                                 void*);  // game/ui/game_settings.cpp
std::uint32_t __fastcall GameSettings_IsHost(::s3re::game::GameSettings* self,
                                             void*);  // game/ui/game_settings_load.cpp
}  // namespace s3re::game
namespace s3re::game {
std::uint32_t __fastcall DirkPlayer_RequestedRace(std::uintptr_t self, void*);  // game/net/net_player_setup.cpp
std::uint32_t __fastcall GetMemberDword84(const void* self, void*);  // game/framework/game_config_fields.cpp
}  // namespace s3re::game
namespace s3re::game {
std::uint32_t __fastcall CNetSession_SendKillPlayer(std::uintptr_t self, void*, std::uint32_t to,
                                                    std::uint32_t target,
                                                    std::uint32_t reason);  // game/net/net_small.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_GetPlayer(
    void* self, void*, std::uint32_t id);  // game/framework/directx_netsession_game.cpp
std::uint32_t __fastcall GameSettings_AttachNetPlayerToSlot(
    ::s3re::game::GameSettings* self, void*, std::uintptr_t player);  // game/ui/game_settings_player_update.cpp
std::uint32_t __fastcall GameSettings_AddNetPlayer(
    ::s3re::game::GameSettings* self, void*, std::uintptr_t player,
    std::uint32_t netId);  // game/ui/game_settings_player_update.cpp
void __fastcall GameSettings_RandomMapParams(const ::s3re::game::GameSettings* self, void*, std::uint32_t* mapSize,
                                             std::uint32_t* field0c, std::uint32_t* symmetry,
                                             std::uint32_t* mapSeed,
                                             std::uint32_t* settingsSeed);  // game/ui/game_settings_access.cpp
msvc6::String* __fastcall GameSettings_MapName(const ::s3re::game::GameSettings* self, void*,
                                               msvc6::String* result);  // game/ui/game_settings.cpp
std::uint32_t __fastcall CMapFile_GetChecksum(::s3re::game::fileformats::CMapFile* self,
                                              void*);                           // game/fileformats/map_file.cpp
void* __fastcall GameSettings_GameGuid(void* self, void*, std::uint32_t* out);  // game/framework/misc_helpers.cpp
std::uint32_t __fastcall GameSettings_SavedTickAndSeed(std::uintptr_t self, void*, std::uint32_t tick,
                                                       std::uint32_t seed);  // game/ui/game_settings_net.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_OnCreatePlayer(
    void* self, void*, std::uint32_t message);  // game/framework/directx_netsession_game.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void*,
                                                    std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kIsHost = 0x004318a0;              // GameSettings::IsHost (AL)
constexpr std::uintptr_t kBaseOnCreatePlayer = 0x005bc950;  // DirectX::CGameNetSession::OnCreatePlayer
constexpr std::uintptr_t kGetPlayer = 0x005bd080;           // DirectX::CGameNetSession::GetPlayer(id)
constexpr std::uintptr_t kSendKillPlayer = 0x00471800;      // CNetSession::SendKillPlayer(player, to, reason)
constexpr std::uintptr_t kSkipListFind = 0x0060bab0;        // WCSkipNonTempBase::base_find
constexpr std::uintptr_t kSkipListRemove = 0x0060be20;      // WCSkipNonTempBase::base_remove
constexpr std::uintptr_t kAttachNetPlayer = 0x00434690;     // GameSettings::AttachNetPlayerToSlot(player)
S3RE_CODE_CONSTANT std::uintptr_t kIsSavegame = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);          // GameSettings::IsSavegame (AL)
constexpr std::uintptr_t kAddNetPlayer = 0x004342a0;        // GameSettings::AddNetPlayer(player, slot) (AL)
constexpr std::uintptr_t kRandomMapParams = 0x00436f80;     // GameSettings::RandomMapParams(5 out dwords)
S3RE_CODE_CONSTANT std::uintptr_t kOption2A = S3RE_CODE(0x00435aa0, GameSettings_Option2A);            // GameSettings::Option2A (AL)
S3RE_CODE_CONSTANT std::uintptr_t kByClan = S3RE_CODE(0x00435ab0, GameSettings_ByClan);              // GameSettings::ByClan (AL)
constexpr std::uintptr_t kTeamCount = 0x00435660;           // GameSettings::TeamCount (AL)
constexpr std::uintptr_t kStartGoods = 0x00412300;          // GameSettings::StartGoods (AL)
constexpr std::uintptr_t kRequestedRace = 0x0049f540;       // Dirk::CPlayer::RequestedRace (on the settings)
constexpr std::uintptr_t kMapName = 0x00436a60;             // GameSettings::MapName(String* out)
constexpr std::uintptr_t kMapFile = 0x00412340;             // GetMemberDword84 (the settings' map file)
constexpr std::uintptr_t kMapChecksum = 0x004a6a30;         // Dirk::CMapFile::GetChecksum
constexpr std::uintptr_t kGameGuid = 0x00437400;            // GameSettings::GameGuid(out) -> out
constexpr std::uintptr_t kSavedTickAndSeed = 0x00437430;    // GameSettings::SavedTickAndSeed(tick*, seed*)
constexpr std::uintptr_t kValueC8 = 0x00436f70;             // GameSettings::ValueC8 (AL)
S3RE_CODE_CONSTANT std::uintptr_t kRandomRaceAmazons = S3RE_CODE(0x00437450, GameSettings_RandomRaceAmazons);   // GameSettings::RandomRaceAmazons (AL)
S3RE_CODE_CONSTANT std::uintptr_t kGoodsObjective = S3RE_CODE(0x00437460, GameSettings_GoodsObjective);      // GameSettings::GoodsObjective (AL)
constexpr std::uintptr_t kNgoTimeout = 0x00437470;          // GameSettings::NgoTimeout (AL)

constexpr std::uint32_t kAllPlayers = 0xffffffffu;  // SendKillPlayer's "to everyone" / AddNetPlayer's any slot
constexpr std::uint32_t kKillReasonGameStart = 1;
constexpr std::uint32_t kKillReasonGameFull = 2;
constexpr std::uint32_t kSlotSend = 4;            // the DirectPlay wrapper's Send(to, flags, data, size)
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint8_t kPacketGameSetup = 0x19;
constexpr std::uint8_t kToEveryone = 0xff;
constexpr std::size_t kMapNameBytes = 256;

#pragma pack(push, 1)
struct DirectPlayPlayerView {
    std::uint8_t unk000[8];
    std::uint32_t id;  // +8 the DirectPlay id
};
struct AddSyncDictionaryView {  // WCValSkipListDict<unsigned long, ...>
    std::uint8_t unk000[0x78];
    std::uint32_t key;  // +0x78 the key the lookups take
};
struct NetSessionAddView {
    std::uint8_t unk000[0xf8];
    std::uint32_t direct_play;  // +0xf8 the DirectPlay wrapper (vtable)
    std::uint8_t unk0fc[4];
    std::uint8_t closed;        // +0x100 joining closed (the game starts)
    std::uint8_t unk101[0x928 - 0x101];
    AddSyncDictionaryView add_sync;  // +0x928
};
// The game setup the host sends a joining player (type 0x19).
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
    std::uint32_t race;          // +0x11b
    std::uint32_t map_checksum;  // +0x11f
    std::uint8_t game_guid[16];  // +0x123
    std::uint32_t saved_tick;    // +0x133
    std::uint16_t saved_seed;    // +0x137
    std::uint8_t flags;          // +0x139 bit 0 savegame, 1 random race amazons, 2 goods objective, 3.. ValueC8
    std::uint8_t ngo_timeout;    // +0x13a
};
#pragma pack(pop)
static_assert(offsetof(NetSessionAddView, direct_play) == 0xf8);
static_assert(offsetof(NetSessionAddView, closed) == 0x100);
static_assert(offsetof(NetSessionAddView, add_sync) == 0x928);
static_assert(offsetof(GameSetupPacket, start_goods) == 0x106);
static_assert(offsetof(GameSetupPacket, race) == 0x11b);
static_assert(offsetof(GameSetupPacket, game_guid) == 0x123);
static_assert(offsetof(GameSetupPacket, flags) == 0x139);
static_assert(sizeof(GameSetupPacket) == 0x13b);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call0(std::uintptr_t fn, std::uint32_t self) {
    return reinterpret_cast<Member0>(fn)(self, nullptr);
}
std::uint32_t Settings0(std::uintptr_t fn) { return Call0(fn, static_cast<std::uint32_t>(g_gameSettings.address())); }
std::uint8_t SettingsFlag(std::uintptr_t fn) { return static_cast<std::uint8_t>(Settings0(fn)); }
// The same through our replacement, named at the call site with S3RE_CALL
// (game/call.h); EAX as a dword (lobby_frames.h).
template <typename R, typename Self>
std::uint32_t Settings0(R(__fastcall* fn)(Self, void*)) {
    static_assert(sizeof(R) == sizeof(std::uint32_t), "EAX: the replacement returns a dword");
    return lobby_frames::ToDword(
        fn(lobby_frames::FromDword<Self>(static_cast<std::uint32_t>(g_gameSettings.address())), nullptr));
}
template <typename R, typename Self>
std::uint8_t SettingsFlag(R(__fastcall* fn)(Self, void*)) {
    return static_cast<std::uint8_t>(Settings0(fn));
}

// The catch (...) blocks: log, then let the exception go on.
int LogAndPass(const GameText& text) {
    GameDebugLog(text);
    return EXCEPTION_CONTINUE_SEARCH;
}

// 0x4704f2..0x470506: as the host while the game starts.
void KillJoiningPlayer(std::uint32_t self, std::uint32_t id, std::uint32_t reason, const GameText& catchText) {
    __try {
        S3RE_CALL(kSendKillPlayer, CNetSession_SendKillPlayer)(
            self, nullptr,
            S3RE_CALL(kGetPlayer, DirectX_CGameNetSession_GetPlayer)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, id),
            kAllPlayers, reason);
    } __finally {
        if (AbnormalTermination()) {
            LogAndPass(catchText);
        }
    }
}

void AttachPlayerGuarded(std::uint32_t self, std::uint32_t id) {
    __try {
        S3RE_CALL(kAttachNetPlayer, GameSettings_AttachNetPlayerToSlot)(
            reinterpret_cast<GameSettings*>(
                static_cast<std::uintptr_t>(static_cast<std::uint32_t>(g_gameSettings.address()))),
            nullptr,
            S3RE_CALL(kGetPlayer, DirectX_CGameNetSession_GetPlayer)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, id));
    } __finally {
        if (AbnormalTermination()) {
            LogAndPass(texts::kLobGetPlayerFromId1_5);
        }
    }
}

// 0x4705d1..0x4705fe: AL 1 for a savegame, else AddNetPlayer's AL.
std::uint8_t AddPlayerGuarded(std::uint32_t self, std::uint32_t id) {
    std::uint8_t added = 1;
    __try {
        if (SettingsFlag(kIsSavegame) == 0) {
            added = static_cast<std::uint8_t>(S3RE_CALL(kAddNetPlayer, GameSettings_AddNetPlayer)(
                reinterpret_cast<GameSettings*>(
                    static_cast<std::uintptr_t>(static_cast<std::uint32_t>(g_gameSettings.address()))),
                nullptr,
                S3RE_CALL(kGetPlayer, DirectX_CGameNetSession_GetPlayer)(
                    reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, id),
                kAllPlayers));
        }
    } __finally {
        if (AbnormalTermination()) {
            LogAndPass(texts::kLobGetPlayerFromId2);
        }
    }
    return added;
}

void SendSetupGuarded(std::uint32_t self, std::uint32_t id, const GameSetupPacket* packet) {
    __try {
        const std::uint32_t player = S3RE_CALL(kGetPlayer, DirectX_CGameNetSession_GetPlayer)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, id);
        const std::uint32_t dp = reinterpret_cast<const NetSessionAddView*>(static_cast<std::uintptr_t>(self))->direct_play;
        const auto* const vtable = reinterpret_cast<const std::uint32_t*>(
            static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(dp))));
        reinterpret_cast<Member4>(vtable[kSlotSend])(dp, nullptr, player, kSendGuaranteed, Word(packet),
                                                     sizeof(GameSetupPacket));
    } __finally {
        if (AbnormalTermination()) {
            LogAndPass(texts::kLobGetPlayerFromId3);
        }
    }
}

// 0x470610..0x4708a8: the game setup from the settings.
void BuildGameSetup(GameSetupPacket* packet) {
    std::memset(packet, 0, sizeof(*packet));  // the original's uninitialized bytes: 0 here
    const auto settings = static_cast<std::uint32_t>(g_gameSettings.address());
    Settings0(kIsSavegame);  // called once more, the result unused
    std::uint32_t values[5] = {};
    S3RE_CALL(kRandomMapParams, GameSettings_RandomMapParams)(
        reinterpret_cast<const GameSettings*>(static_cast<std::uintptr_t>(settings)), nullptr,
        reinterpret_cast<std::uint32_t*>(&values[0]), reinterpret_cast<std::uint32_t*>(&values[1]),
        reinterpret_cast<std::uint32_t*>(&values[2]), reinterpret_cast<std::uint32_t*>(&values[3]),
        reinterpret_cast<std::uint32_t*>(&values[4]));
    packet->type = kPacketGameSetup;
    packet->to = kToEveryone;
    if (SettingsFlag(kOption2A) != 0) {
        packet->alliances = static_cast<std::uint8_t>(SettingsFlag(kByClan) != 0 ? 2 : 1);
    } else {
        packet->alliances = 0;
    }
    packet->team_count = SettingsFlag(S3RE_CALL(kTeamCount, GameSettings_TeamCount));
    packet->start_goods = SettingsFlag(S3RE_CALL(kStartGoods, GameSettings_StartGoods));
    std::memcpy(packet->random_map, values, sizeof(values));
    packet->race = Settings0(S3RE_CALL(kRequestedRace, DirkPlayer_RequestedRace));
    msvc6::String name{};
    const auto* const result = reinterpret_cast<const msvc6::String*>(
        static_cast<std::uintptr_t>(Word(S3RE_CALL(kMapName, GameSettings_MapName)(
            reinterpret_cast<const GameSettings*>(static_cast<std::uintptr_t>(settings)), nullptr,
            reinterpret_cast<msvc6::String*>(&name)))));
    std::strcpy(packet->map_name, result->ptr != nullptr ? result->ptr : g_stringNullBuffer.get());
    msvc6::String_Destroy(&name, nullptr);
    packet->map_checksum = S3RE_CALL(kMapChecksum, CMapFile_GetChecksum)(
        reinterpret_cast<fileformats::CMapFile*>(
            static_cast<std::uintptr_t>(Settings0(S3RE_CALL(kMapFile, GetMemberDword84)))),
        nullptr);
    const std::uint8_t savegame = SettingsFlag(kIsSavegame) & 1;
    std::uint8_t guid[16];
    const auto* const guidResult = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(Word(
        S3RE_CALL(kGameGuid, GameSettings_GameGuid)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(settings)),
                                                    nullptr, reinterpret_cast<std::uint32_t*>(guid)))));
    std::memcpy(packet->game_guid, guidResult, sizeof(packet->game_guid));
    S3RE_CALL(kSavedTickAndSeed, GameSettings_SavedTickAndSeed)(settings, nullptr, Word(&packet->saved_tick),
                                                                Word(&packet->saved_seed));
    std::uint8_t flags =
        static_cast<std::uint8_t>(SettingsFlag(S3RE_CALL(kValueC8, GameSettings_ValueC8)) << 3) | savegame;
    flags = static_cast<std::uint8_t>((flags & ~0x02) | ((SettingsFlag(kRandomRaceAmazons) & 1) << 1));
    flags = static_cast<std::uint8_t>((flags & ~0x04) | ((SettingsFlag(kGoodsObjective) & 1) << 2));
    packet->flags = flags;
    packet->ngo_timeout = SettingsFlag(S3RE_CALL(kNgoTimeout, GameSettings_NgoTimeout));
}

}  // namespace

using OnCreatePlayerFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t player);
std::uint32_t __fastcall CNetSession_OnCreatePlayer(std::uint32_t self, void* edx, std::uint32_t player);

S3RE_HOOK(0x00470490, CNetSession_OnCreatePlayer, OnCreatePlayerFn, Original_CNetSession_OnCreatePlayer,
          CNetSession_OnCreatePlayer);

// Purpose: A player has joined the network session. While the game is
// starting the host throws the newcomer out again; otherwise the client
// gives the player its slot, and the host adds the player to the game
// settings and sends it the game setup (map, options), or throws it out
// when the game is full.
std::uint32_t __fastcall CNetSession_OnCreatePlayer(std::uint32_t self, void*, std::uint32_t player) {
    auto* const session = reinterpret_cast<NetSessionAddView*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t id = reinterpret_cast<const DirectPlayPlayerView*>(static_cast<std::uintptr_t>(player))->id;
    if (session->closed != 0) {
        if (SettingsFlag(S3RE_CALL(kIsHost, GameSettings_IsHost)) != 0) {
            S3RE_CALL(kBaseOnCreatePlayer, DirectX_CGameNetSession_OnCreatePlayer)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, player);
            GameDebugLog(texts::kNetKillPlayerDuringGameStart);
            KillJoiningPlayer(self, id, kKillReasonGameStart, texts::kNetGetPlayerFromIdOnAddPlayer1);
        }
    } else {
        GameDebugLog(texts::kNetOnAddPlayer, id);
        S3RE_CALL(kBaseOnCreatePlayer, DirectX_CGameNetSession_OnCreatePlayer)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, player);
        AddSyncDictionaryView* const sync = &session->add_sync;
        sync->key = id;
        if (S3RE_CALL(kSkipListFind, watcom::WCSkipNonTempBase_BaseFind)(sync, nullptr, Word(&sync->key)) != 0) {
            sync->key = id;
            S3RE_CALL(kSkipListRemove, watcom::WCSkipNonTempBase_BaseRemove)(sync, nullptr, Word(&sync->key));
            GameDebugLog(texts::kNetDeletingAddSync, id);
        }
        if (SettingsFlag(S3RE_CALL(kIsHost, GameSettings_IsHost)) == 0) {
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the scene kit. The session at kThis, the joining player at kJoining,
// the DirectPlay wrapper a fake object (scene::ThisVtable; its Send logs a
// hash of the packet with the original's uninitialized bytes masked). The
// callees are stubs answering from the case's plan in call order; MapName
// builds a real string on the scene heap (shared or frozen sometimes, so
// the destructor's paths run). Exceptions: the emulator spec.
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kThis = 0x400;
constexpr std::size_t kJoining = 0x100;
constexpr std::size_t kDirectPlay = 0x140;
constexpr std::size_t kPlayerRecords = 0x180;

struct AddPlan {
    std::uint32_t values[64];
    std::uint32_t next;
    std::uint32_t nameLength;
    std::uint8_t refcount;
    bool wroteRandomMap;
};
AddPlan g_add{};

std::uint32_t Answer() { return g_add.values[g_add.next++ & 63]; }

void InstallAddStubs(test::CalleeStubs& stubs) {
    const auto answer = [](game::CGameData*, std::uint32_t, const std::uint32_t*) { return Answer(); };
    stubs.Install<0, kIsHost>(answer);
    stubs.Install<1, kBaseOnCreatePlayer>();
    stubs.Install<1, kGetPlayer>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        return SceneAt(kPlayerRecords + 4 * (args[0] & 7));
    });
    stubs.Install<3, kSendKillPlayer>();
    stubs.Install<1, kSkipListFind>(answer);
    stubs.Install<1, kSkipListRemove>();
    stubs.Install<1, kAttachNetPlayer>();
    stubs.Install<0, kIsSavegame>(answer);
    stubs.Install<2, kAddNetPlayer>(answer);
    stubs.Install<5, kRandomMapParams>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        g_add.wroteRandomMap = (Answer() & 1) != 0;
        for (int k = g_add.wroteRandomMap ? 0 : 4; k < 5; ++k) {
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[k])) = Answer();
        }
        return 0u;
    });
    stubs.Install<0, kOption2A>(answer);
    stubs.Install<0, kByClan>(answer);
    stubs.Install<0, kTeamCount>(answer);
    stubs.Install<0, kStartGoods>(answer);
    stubs.Install<0, kRequestedRace>(answer);
    stubs.Install<1, kMapName>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        auto* const out = reinterpret_cast<msvc6::String*>(static_cast<std::uintptr_t>(args[0]));
        char name[64];
        for (std::uint32_t k = 0; k < g_add.nameLength; ++k) {
            name[k] = static_cast<char>('a' + (Answer() % 26));
        }
        name[g_add.nameLength] = 0;
        msvc6::String_FromChars(out, nullptr, name, g_add.nameLength);
        if (out->ptr != nullptr) {
            out->ptr[-1] = static_cast<char>(g_add.refcount);
        }
        return args[0];
    });
    stubs.Install<0, kMapFile>(answer);
    stubs.Install<0, kMapChecksum>(answer);
    stubs.Install<1, kGameGuid>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        auto* const guid = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0]));
        for (int k = 0; k < 4; ++k) {
            guid[k] = Answer();
        }
        return args[0];
    });
    stubs.Install<2, kSavedTickAndSeed>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0])) = Answer();
        *reinterpret_cast<std::uint16_t*>(static_cast<std::uintptr_t>(args[1])) = static_cast<std::uint16_t>(Answer());
        return 0u;
    });
    stubs.Install<0, kValueC8>(answer);
    stubs.Install<0, kRandomRaceAmazons>(answer);
    stubs.Install<0, kGoodsObjective>(answer);
    stubs.Install<0, kNgoTimeout>(answer);
}

// The packet with the original's uninitialized bytes cleared, as a hash.
std::uint32_t PacketHash(std::uint32_t address) {
    GameSetupPacket packet;
    std::memcpy(&packet, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(address)), sizeof(packet));
    packet.unk01 = 0;
    packet.unk03 = 0;
    const std::size_t length = strnlen(packet.map_name, kMapNameBytes);
    std::memset(packet.map_name + length, 0, kMapNameBytes - length);
    if (!g_add.wroteRandomMap) {
        std::memset(packet.random_map, 0, 4 * sizeof(std::uint32_t));
    }
    std::uint32_t hash = 2166136261u;
    for (std::size_t k = 0; k < sizeof(packet); ++k) {
        hash = (hash ^ reinterpret_cast<const std::uint8_t*>(&packet)[k]) * 16777619u;
    }
    return hash;
}

int CompareAdd(test::Context& ctx, OnCreatePlayerFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x10, 4);
    state.thisResult = [](int slot, std::uint32_t, std::uint32_t* args) -> std::uint32_t {
        if (slot == 0x10) {  // noqa-style: vtable offsets
            test::scene::Log({0x5e7d0000u, test::scene::Norm(args[0]), args[1], PacketHash(args[2]), args[3]});
        }
        return 0;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        auto* const session = reinterpret_cast<NetSessionAddView*>(ScenePtr(kThis));
        session->closed = static_cast<std::uint8_t>(rng.Chance(1, 4) ? 1 + rng.Below(255) : 0);
        session->direct_play = SceneAt(kDirectPlay);
        Put32(kDirectPlay, test::scene::ThisVtableAddress());
        AddPlan plan{};
        for (std::uint32_t& value : plan.values) {
            value = rng.Chance(1, 2) ? rng.Next32() : rng.Next32() & 0xffffff00u;
        }
        plan.nameLength = rng.Chance(1, 8) ? 0 : rng.Below(60);
        const std::uint8_t refcounts[] = {0, 0, 1, 2, 0xff};
        plan.refcount = refcounts[rng.Below(5)];
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](OnCreatePlayerFn fn) {
            test::CalleeStubs stubs;
            InstallAddStubs(stubs);
            g_add = plan;
            return test::scene::Run(initial.data(), options,
                                    [&] { return fn(SceneAt(kThis), nullptr, SceneAt(kJoining)); }, &stubs);
        };
        const test::scene::Result a = run(Original_CNetSession_OnCreatePlayer);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "OnCreatePlayer", i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

// Wrong: the add-sync dictionary's key slot left at 0.
std::uint32_t __fastcall WrongOnCreatePlayer(std::uint32_t self, void* edx, std::uint32_t player) {
    const std::uint32_t eax = CNetSession_OnCreatePlayer(self, edx, player);
    auto* const session = reinterpret_cast<NetSessionAddView*>(static_cast<std::uintptr_t>(self));
    if (session->closed == 0) {
        session->add_sync.key = 0;
    }
    return eax;
}

}  // namespace

S3RE_TEST(NetSessionAddPlayer_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAdd(ctx, &CNetSession_OnCreatePlayer, 3000), 0);
}

S3RE_TEST(NetSessionAddPlayer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAdd(probe, &WrongOnCreatePlayer, 1000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
