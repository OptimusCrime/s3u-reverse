// CNetSession::ReceiveSetupMessage (0x00470e10; was Net_sub_470e10;
// Dirk\Net.cpp, r20-part3): thiscall () ret 0 -> a status for the menu
// thread (Menus::CNetThread::Step 0x45f4c0 reads EAX).
//
// Receives one message of the game-setup phase (the DirectPlay wrapper
// +0xf8, slot 7 (buffer of 0x400 bytes, &size, &from): AL) and handles it
// by type (byte 0):
//   5     KillPlayer: DebugLog "NET: KillPlayer received"; +0x102 = 1, +0x103
//         = (reason byte 1 == 0), +0x104 = (reason == 2).
//   0x10  ping (for an assigned sender, GameSettings::NetIdOfPlayer
//         0x434ec0(from->id) != -1): addressed to the local player (byte 4
//         == LocalPlayerId 0x434cb0): the sender's setup (PlayerSetupById
//         0x435390) AddPing 0x49fae0(dword +8); otherwise unless player
//         byte 4's setup says so (0x5ff4d0, AL) the message is sent back
//         (Send(from, 0, message, size byte 2)).
//   0x14  the final player list: RememberRemotePlayer 0x4714d0(from),
//         SyncPlayerList 0x471a60(message), result 1; then with the sync
//         flags' bit 0 (CombinedSyncFlags 0x471df0) +0x105 = 1, else joining
//         closed (+0x100 = 1, the empty hook 0x59f200 on the settings and on
//         this).
//   0x19  GameSetup (CNetSession::OnCreatePlayer's packet): DebugLog "NET:
//         Received GameSetup", RememberRemotePlayer, the map name as a
//         string (through two temporaries, as the original), and
//         GameSettings::RemoteSetup 0x4322e0 with the packet's values (19
//         arguments). Refused (AL 0): +0x107 = 1 for a savegame, else +0x106
//         = 1. Accepted for a savegame: DebugLog "NET: Requesting NetId %i"
//         and the message {0x1c, -, 8, -, LocalNetId 0x4373f0} sent to the
//         host (+0xfc, guaranteed).
//   0x1a  a player list update: RememberRemotePlayer; unless joining closed,
//         SyncPlayerList.
//   0x1b  chat keys (assigned senders): every word from +4 on (size - 4) / 2
//         of them) typed into the sender's setup (TypeChatKey 0x49f750).
//   0x1c  LoadGameInfo: DebugLog "NET: LoadGameInfo received", AddNetPlayer
//         0x4342a0(from, dword +4); refused (AL 0): SendKillPlayer(from, -1,
//         2).
// Then, while joining is open: as the host with the FTP flag (0x4653c0,
// AL) DebugLog "NET: Send Slotinfos" and SendPlayerSetups 0x4718b0(0); with
// a local player its setup's value +0x58 = CombinedSyncFlags (0x49f4f0).
// Status: +0x105 -> 6, +0x104 -> 7, +0x103 -> 5, +0x102 -> 3, +0x101 -> 2,
// +0x106 -> 4, +0x107 -> 8, else the result (1 after message 0x14, else 0).
//
// Uninitialized bytes in the original: the strings' allocator bytes (all
// copied from one stack byte), bytes 1 and 3 of message 0x1c, and the upper
// bytes of three arguments (RemoteSetup's bools 17 and 18, TypeChatKey's
// key: register leftovers): ours passes zeros there; the callees read only
// the low byte / word (known difference).
// Unwinding (EH map 0x676478, handler 0x63b2c7): the map name and its two
// temporaries (_Tidy_free 0x401d20 while built or erased: states 0, 1, 2,
// 4; ~string 0x401b60 during RemoteSetup: 3); ours: framework::UndoOnUnwind
// per state (c5).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CNetSession_RememberRemotePlayer(std::uintptr_t self, void*,
                                                          std::uint32_t player);  // game/net/net_small.cpp
std::uint32_t __fastcall GameSettings_RemoteSetup(
    ::s3re::game::GameSettings* self, void*, std::uint32_t playerCount, std::uint32_t option2a,
    std::uint32_t byClan, const ::s3re::msvc6::String* mapName, std::uint32_t checksum, std::uint32_t startGoods,
    std::uint32_t seed, std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry,
    std::uint32_t mapSeed, std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter,
    std::uint32_t savedSeed, std::uint32_t valueC8, std::uint32_t amazons, std::uint32_t goodsObjective,
    std::uint32_t ngoTimeout);  // game/ui/game_settings_remote_setup.cpp
std::uint8_t __fastcall GameSettings_IsSavegame(const ::s3re::game::GameSettings* self,
                                                void*);                        // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_LocalNetId(std::uintptr_t self, void*);  // game/ui/game_settings_net.cpp
std::uint32_t __fastcall GameSettings_NetIdOfPlayer(::s3re::game::GameSettings* self, void*,
                                                    std::uint32_t id);  // game/ui/game_settings_player_update.cpp
std::uint32_t __fastcall GameSettings_LocalPlayerId(::s3re::game::GameSettings* self,
                                                    void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall DirkPlayer_AddPing(std::uintptr_t self, void*,
                                            std::uint32_t sent);  // game/net/net_player_setup.cpp
::s3re::game::DirkPlayer* __fastcall GameSettings_PlayerSetupById(
    ::s3re::game::GameSettings* self, void*, std::uint32_t id);          // game/ui/game_settings_players.cpp
std::uint32_t __fastcall CSoundData_IsEnabled(const void* self, void*);  // game/sound/sound_data.cpp
std::uint32_t __fastcall DirkPlayer_TypeChatKey(std::uintptr_t self, void*,
                                                std::uint32_t ch);  // game/net/net_player_setup_chat.cpp
std::uint32_t __fastcall GameSettings_IsHost(::s3re::game::GameSettings* self,
                                             void*);                  // game/ui/game_settings_load.cpp
std::uint32_t __fastcall Menu_FtpByte8C(std::uintptr_t self, void*);  // game/net/net_small.cpp
std::uint32_t __fastcall CNetSession_SendPlayerSetups(std::uintptr_t self, void*,
                                                      std::uint32_t closed);  // game/net/net_session_setups.cpp
std::uint32_t __fastcall CNetSession_CombinedSyncFlags(std::uintptr_t self,
                                                       void*);  // game/net/net_session_small.cpp
std::uint32_t __fastcall DirkPlayer_SetValue58(std::uintptr_t self, void*,
                                               std::uint32_t value);  // game/net/net_player_setup.cpp
std::uint32_t __fastcall CNetSession_SyncPlayerList(
    std::uintptr_t self, void*, std::uint32_t records);  // game/net/net_session_sync_players.cpp
void NoOp();                                             // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall GameSettings_AddNetPlayer(
    ::s3re::game::GameSettings* self, void*, std::uintptr_t player,
    std::uint32_t netId);  // game/ui/game_settings_player_update.cpp
std::uint32_t __fastcall CNetSession_SendKillPlayer(std::uintptr_t self, void*, std::uint32_t to,
                                                    std::uint32_t target,
                                                    std::uint32_t reason);  // game/net/net_small.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kRememberRemotePlayer = 0x004714d0;  // CNetSession::RememberRemotePlayer(player)
constexpr std::uintptr_t kSyncPlayerList = 0x00471a60;        // CNetSession::SyncPlayerList(message)
constexpr std::uintptr_t kCombinedSyncFlags = 0x00471df0;     // CNetSession::CombinedSyncFlags
constexpr std::uintptr_t kEmptyHook = 0x0059f200;             // the library's empty error hook
constexpr std::uintptr_t kRemoteSetup = 0x004322e0;           // GameSettings::RemoteSetup (19 arguments; AL)
constexpr std::uintptr_t kIsSavegame = 0x004373c0;            // GameSettings::IsSavegame (AL)
constexpr std::uintptr_t kLocalNetId = 0x004373f0;            // GameSettings::LocalNetId
constexpr std::uintptr_t kNetIdOfPlayer = 0x00434ec0;         // GameSettings::NetIdOfPlayer(id) (-1: none)
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;         // GameSettings::LocalPlayerId (-1: none)
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;       // GameSettings::PlayerSetupById(index)
constexpr std::uintptr_t kAddPing = 0x0049fae0;               // Dirk::CPlayer::AddPing(value)
constexpr std::uintptr_t kSetupNoEcho = 0x005ff4d0;           // (named CSoundData::IsEnabled; AL)
constexpr std::uintptr_t kTypeChatKey = 0x0049f750;           // Dirk::CPlayer::TypeChatKey(key)
constexpr std::uintptr_t kAddNetPlayer = 0x004342a0;          // GameSettings::AddNetPlayer(player, slot) (AL)
constexpr std::uintptr_t kSendKillPlayer = 0x00471800;        // CNetSession::SendKillPlayer(player, to, reason)
constexpr std::uintptr_t kIsHost = 0x004318a0;                // GameSettings::IsHost (AL)
constexpr std::uintptr_t kFtpFlag = 0x004653c0;               // Menu_FtpByte8C (on the settings; AL)
constexpr std::uintptr_t kSendPlayerSetups = 0x004718b0;      // CNetSession::SendPlayerSetups(0)
constexpr std::uintptr_t kSetValue58 = 0x0049f4f0;            // Dirk::CPlayer::SetValue58(flags)

constexpr std::uint32_t kSlotSend = 4;     // Send(to, flags, data, size)
constexpr std::uint32_t kSlotReceive = 7;  // Receive(buffer, &size, &from) (AL)
constexpr std::uint32_t kBufferBytes = 0x400;
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kKillReasonGameFull = 2;

enum : std::uint8_t {
    kMessageKillPlayer = 5,
    kMessagePing = 0x10,
    kMessageFinalPlayerList = 0x14,
    kMessageGameSetup = 0x19,
    kMessagePlayerList = 0x1a,
    kMessageChatKeys = 0x1b,
    kMessageLoadGameInfo = 0x1c,
};

enum Status : std::uint32_t {
    kStatusOpponentKilled = 2,   // +0x101
    kStatusKilled = 3,           // +0x102
    kStatusSetupRefused = 4,     // +0x106
    kStatusKilledReason0 = 5,    // +0x103
    kStatusComplete = 6,         // +0x105
    kStatusKilledReason2 = 7,    // +0x104
    kStatusSaveRefused = 8,      // +0x107
};

#pragma pack(push, 1)
struct NetSessionReceiveView {
    std::uint8_t unk000[0xf8];
    std::uint32_t direct_play;   // +0xf8 the DirectPlay wrapper
    std::uint32_t host;          // +0xfc the host's player record
    std::uint8_t closed;         // +0x100 joining closed
    std::uint8_t flag101;        // +0x101
    std::uint8_t killed;         // +0x102 KillPlayer received
    std::uint8_t killed_reason0;  // +0x103
    std::uint8_t killed_reason2;  // +0x104
    std::uint8_t complete;       // +0x105 the final player list arrived
    std::uint8_t setup_refused;  // +0x106
    std::uint8_t save_refused;   // +0x107
};
struct DirectPlayPlayerView {
    std::uint8_t unk000[8];
    std::uint32_t id;  // +8
};
// Message 0x19 (CNetSession::OnCreatePlayer's GameSetupPacket).
struct GameSetupView {
    std::uint8_t type;
    std::uint8_t unk01[3];
    std::uint8_t alliances;      // +0x04
    std::uint8_t team_count;     // +0x05
    char map_name[256];          // +0x06
    std::int8_t start_goods;     // +0x106
    std::uint32_t random_map[5];  // +0x107
    std::uint32_t race;          // +0x11b
    std::uint32_t map_checksum;  // +0x11f
    std::uint8_t game_guid[16];  // +0x123
    std::uint32_t saved_tick;    // +0x133
    std::uint32_t saved_seed;    // +0x137 (a word; read as a dword with the next two bytes)
};
struct NetIdMessage {
    std::uint8_t header[4];
    std::uint32_t net_id;
};
#pragma pack(pop)
static_assert(offsetof(NetSessionReceiveView, closed) == 0x100);
static_assert(offsetof(NetSessionReceiveView, save_refused) == 0x107);
static_assert(offsetof(GameSetupView, start_goods) == 0x106);
static_assert(offsetof(GameSetupView, race) == 0x11b);
static_assert(offsetof(GameSetupView, saved_seed) == 0x137);
constexpr std::size_t kSetupFlags = 0x139;   // bit 0 savegame, 1 amazons, 2 goods objective, 3.. ValueC8
constexpr std::size_t kSetupNgoTimeout = 0x13a;

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Settings() { return static_cast<std::uint32_t>(g_gameSettings.address()); }
bool Flag(std::uint32_t eax) { return (eax & 0xff) != 0; }
std::uint32_t Virtual(std::uint32_t object, std::uint32_t slot) {
    return reinterpret_cast<const std::uint32_t*>(
        static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(object))))[slot];
}
std::uint32_t Send(const NetSessionReceiveView* session, std::uint32_t to, std::uint32_t flags, const void* data,
                   std::uint32_t size) {
    return reinterpret_cast<Member4>(Virtual(session->direct_play, kSlotSend))(session->direct_play, nullptr, to,
                                                                               flags, Word(data), size);
}
std::uint32_t PlayerIdOf(std::uint32_t from) {
    return reinterpret_cast<const DirectPlayPlayerView*>(static_cast<std::uintptr_t>(from))->id;
}

// 0x470f04..0x47120f: message 0x19.
void HandleGameSetup(NetSessionReceiveView* session, std::uint32_t self, std::uint32_t from,
                     const std::uint8_t* message) {
    GameDebugLog(texts::kNetReceivedGameSetup);
    S3RE_CALL(kRememberRemotePlayer, CNetSession_RememberRemotePlayer)(self, nullptr, from);
    const auto* const setup = reinterpret_cast<const GameSetupView*>(message);
    // The map name: built in a temporary, copied through a second one.
    String name{};
    msvc6::String_Tidy(&name, nullptr, 0);
    framework::UndoOnUnwind(  // state 0
        [&] {
            String text{};
            msvc6::String_Tidy(&text, nullptr, 0);
            msvc6::String_AssignChars(&text, nullptr, setup->map_name,
                                      static_cast<std::uint32_t>(std::strlen(setup->map_name)));
            framework::UndoOnUnwind(  // state 1
                [&] {
                    String copy{};
                    msvc6::String_Tidy(&copy, nullptr, 0);
                    msvc6::String_AssignSubstr(&copy, nullptr, &text, 0, kNone);
                    framework::UndoOnUnwind(  // state 2
                        [&] { msvc6::String_AssignSubstr(&name, nullptr, &copy, 0, kNone); },
                        [&] { msvc6::String_TidyFree(&copy, nullptr); });
                    msvc6::String_Tidy(&copy, nullptr, 1);
                    // 0x470fcd: text's buffer released (_Tidy(true) inlined).
                    if (text.ptr != nullptr) {
                        auto* const count = reinterpret_cast<std::uint8_t*>(text.ptr - 1);
                        if (*count == 0 || *count == 0xff) {
                            msvc6::GameOperatorDelete(count);
                        } else {
                            --*count;
                        }
                    }
                },
                [&] { msvc6::String_TidyFree(&text, nullptr); });
        },
        [&] { msvc6::String_TidyFree(&name, nullptr); });
    const std::uint8_t flags = message[kSetupFlags];
    const std::uint8_t alliances = setup->alliances;
    // Arguments 2, 3 and 12: a bool in the low byte of a register that
    // still holds the neighbouring value (the checksum, the sign-extended
    // start goods, the flags' dword with the bytes after it).
    std::uint32_t flagsDword = 0;
    std::memcpy(&flagsDword, message + kSetupFlags, 4);
    const std::uint32_t startGoods = static_cast<std::uint32_t>(static_cast<std::int32_t>(setup->start_goods));
    std::uint32_t accepted = 0;
    framework::UndoOnUnwind(  // state 3
        [&] {
            accepted = S3RE_CALL(kRemoteSetup, GameSettings_RemoteSetup)(
                reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, setup->race,
                (setup->map_checksum & 0xffffff00u) | (alliances != 0 ? 1u : 0u),
                (startGoods & 0xffffff00u) | (alliances == 2 ? 1u : 0u),
                reinterpret_cast<const msvc6::String*>(&name), setup->map_checksum, startGoods,
                setup->random_map[4], setup->random_map[0], setup->random_map[1], setup->random_map[2],
                setup->random_map[3], flagsDword & 0xffffff01u,
                reinterpret_cast<const std::uint32_t*>(setup->game_guid), setup->saved_tick, setup->saved_seed,
                static_cast<std::uint32_t>(flags >> 3), (flags >> 1) & 1u, (flags >> 2) & 1u,
                static_cast<std::uint32_t>(message[kSetupNgoTimeout]));
        },
        [&] { msvc6::String_Destroy(&name, nullptr); });
    // State 4: the inline destructor's erase, _Tidy_free if it throws.
    framework::UndoOnUnwind([&] { msvc6::String_Destroy(&name, nullptr); },
                            [&] { msvc6::String_TidyFree(&name, nullptr); });
    if (!Flag(accepted)) {
        if ((flags & 1) != 0) {
            session->save_refused = 1;
        } else {
            session->setup_refused = 1;
        }
        return;
    }
    if (!Flag(static_cast<std::uint32_t>(S3RE_CALL(kIsSavegame, GameSettings_IsSavegame)(
            reinterpret_cast<const GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr)))) {
        return;
    }
    GameDebugLog(texts::kNetRequestingNetId, S3RE_CALL(kLocalNetId, GameSettings_LocalNetId)(Settings(), nullptr));
    NetIdMessage request{{kMessageLoadGameInfo, 0, 8, 0}, 0};
    request.net_id = S3RE_CALL(kLocalNetId, GameSettings_LocalNetId)(Settings(), nullptr);
    Send(session, session->host, kSendGuaranteed, &request, sizeof(request));
}

// 0x471214..0x4712af: message 0x10.
void HandlePing(const NetSessionReceiveView* session, std::uint32_t from, const std::uint8_t* message) {
    if (S3RE_CALL(kNetIdOfPlayer, GameSettings_NetIdOfPlayer)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, PlayerIdOf(from)) ==
        kNone) {
        return;
    }
    const std::uint32_t player = message[4];
    if (player == S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId)(
                      reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr)) {
        const std::uint32_t index = S3RE_CALL(kNetIdOfPlayer, GameSettings_NetIdOfPlayer)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, PlayerIdOf(from));
        std::uint32_t value = 0;
        std::memcpy(&value, message + 8, 4);
        S3RE_CALL(kAddPing, DirkPlayer_AddPing)(
            Word(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById)(
                reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, index)),
            nullptr, value);
        return;
    }
    if (!Flag(S3RE_CALL(kSetupNoEcho, CSoundData_IsEnabled)(
            reinterpret_cast<const void*>(
                static_cast<std::uintptr_t>(Word(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById)(
                    reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, player)))),
            nullptr))) {
        Send(session, from, 0, message, message[2]);
    }
}

// 0x4712b4..0x471323: message 0x1b.
void HandleChatKeys(std::uint32_t from, const std::uint8_t* message, std::uint32_t size) {
    if (S3RE_CALL(kNetIdOfPlayer, GameSettings_NetIdOfPlayer)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, PlayerIdOf(from)) ==
        kNone) {
        return;
    }
    const std::uint32_t index = S3RE_CALL(kNetIdOfPlayer, GameSettings_NetIdOfPlayer)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, PlayerIdOf(from));
    if (((size - 4) & ~1u) == 0) {
        return;
    }
    for (std::uint32_t k = 0; k < (size - 4) >> 1; ++k) {
        std::uint16_t key = 0;
        std::memcpy(&key, message + 4 + 2 * k, 2);
        S3RE_CALL(kTypeChatKey, DirkPlayer_TypeChatKey)(
            Word(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById)(
                reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, index)),
            nullptr, key);
    }
}

// 0x47138b..0x4713ff: while joining is open.
void UpdateWhileOpen(const NetSessionReceiveView* session, std::uint32_t self) {
    if (session->closed != 0) {
        return;
    }
    if (Flag(S3RE_CALL(kIsHost, GameSettings_IsHost)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr)) &&
        Flag(S3RE_CALL(kFtpFlag, Menu_FtpByte8C)(Settings(), nullptr))) {
        GameDebugLog(texts::kNetSendSlotinfos);
        S3RE_CALL(kSendPlayerSetups, CNetSession_SendPlayerSetups)(self, nullptr, 0);
    }
    if (session->closed != 0 ||
        S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr) == kNone) {
        return;
    }
    const std::uint32_t flags = S3RE_CALL(kCombinedSyncFlags, CNetSession_CombinedSyncFlags)(self, nullptr);
    S3RE_CALL(kSetValue58, DirkPlayer_SetValue58)(
        Word(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr,
            S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId)(
                reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr))),
        nullptr, flags);
}

}  // namespace

using ReceiveSetupMessageFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
std::uint32_t __fastcall CNetSession_ReceiveSetupMessage(std::uint32_t self, void* edx);

S3RE_HOOK(0x00470e10, CNetSession_ReceiveSetupMessage, ReceiveSetupMessageFn,
          Original_CNetSession_ReceiveSetupMessage, CNetSession_ReceiveSetupMessage);

// Purpose: In the network game lobby, takes one message of the game setup
// phase (setup, player lists, kicks, pings, chat keys) and reports to the
// menu whether the setup is complete, refused or the player was thrown out.
std::uint32_t __fastcall CNetSession_ReceiveSetupMessage(std::uint32_t self, void*) {
    auto* const session = reinterpret_cast<NetSessionReceiveView*>(static_cast<std::uintptr_t>(self));
    std::uint32_t from = 0;
    std::uint32_t size = kBufferBytes;
    std::uint32_t result = 0;
    std::uint8_t message[kBufferBytes];
    const std::uint32_t received = reinterpret_cast<Member3>(Virtual(session->direct_play, kSlotReceive))(
        session->direct_play, nullptr, Word(message), Word(&size), Word(&from));
    bool openUpdate = true;
    if (Flag(received)) {
        switch (message[0]) {
        case kMessageKillPlayer:
            GameDebugLog(texts::kNetKillPlayerReceived);
            session->killed = 1;
            session->killed_reason0 = message[1] == 0 ? 1 : 0;
            session->killed_reason2 = message[1] == 2 ? 1 : 0;
            break;
        case kMessagePing:
            HandlePing(session, from, message);
            break;
        case kMessageFinalPlayerList:
            S3RE_CALL(kRememberRemotePlayer, CNetSession_RememberRemotePlayer)(self, nullptr, from);
            S3RE_CALL(kSyncPlayerList, CNetSession_SyncPlayerList)(self, nullptr, Word(message));
            result = 1;
            if ((S3RE_CALL(kCombinedSyncFlags, CNetSession_CombinedSyncFlags)(self, nullptr) & 1) != 0) {
                session->complete = 1;
            } else {
                S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(Settings(), nullptr);
                session->closed = 1;
                S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(self, nullptr);
            }
            break;
        case kMessageGameSetup:
            HandleGameSetup(session, self, from, message);
            break;
        case kMessagePlayerList:
            S3RE_CALL(kRememberRemotePlayer, CNetSession_RememberRemotePlayer)(self, nullptr, from);
            if (session->closed != 0) {
                openUpdate = false;
            } else {
                S3RE_CALL(kSyncPlayerList, CNetSession_SyncPlayerList)(self, nullptr, Word(message));
            }
            break;
        case kMessageChatKeys:
            HandleChatKeys(from, message, size);
            break;
        case kMessageLoadGameInfo: {
            GameDebugLog(texts::kNetLoadGameInfoReceived);
            std::uint32_t slot = 0;
            std::memcpy(&slot, message + 4, 4);
            if (!Flag(S3RE_CALL(kAddNetPlayer, GameSettings_AddNetPlayer)(
                    reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, from,
                    slot))) {
                S3RE_CALL(kSendKillPlayer, CNetSession_SendKillPlayer)(self, nullptr, from, kNone,
                                                                       kKillReasonGameFull);
            }
            break;
        }
        default:
            break;
        }
    }
    if (openUpdate) {
        UpdateWhileOpen(session, self);
    }
    // 0x471404: the status.
    if (session->complete != 0) return kStatusComplete;
    if (session->killed_reason2 != 0) return kStatusKilledReason2;
    if (session->killed_reason0 != 0) return kStatusKilledReason0;
    if (session->killed != 0) return kStatusKilled;
    if (session->flag101 != 0) return kStatusOpponentKilled;
    if (session->setup_refused != 0) return kStatusSetupRefused;
    if (session->save_refused != 0) return kStatusSaveRefused;
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the scene kit. The session at kThis; the DirectPlay wrapper a fake
// object whose Receive (slot 7) copies the case's message from the scene
// (kMessage, its size and AL from the plan) and whose Send logs the bytes;
// the callees are stubs answering from the plan (RemoteSetup, with its 19
// arguments, a jump to RecordRemoteSetup; TypeChatKey's key masked). The string code runs on the
// scene heap. In some cases (c5) RecordRemoteSetup throws a game exception
// (scene::Run catches it): the map name's unwinding shows in the heap.
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kThis = 0x400;
constexpr std::size_t kDirectPlay = 0x100;
constexpr std::size_t kFrom = 0x120;
constexpr std::size_t kMessage = 0x1000;  // 0x400 bytes

struct SetupPlan {
    std::uint32_t values[64];
    std::uint32_t next;
    std::uint32_t size;
    std::uint32_t received;
};
SetupPlan g_setup{};
bool g_remoteSetupThrows = false;  // RemoteSetup throws a game exception (the map name's unwinding; c5)

std::uint32_t SetupAnswer() { return g_setup.values[g_setup.next++ & 63]; }

std::uint32_t Hash(const void* data, std::size_t n) {
    std::uint32_t hash = 2166136261u;
    for (std::size_t k = 0; k < n; ++k) {
        hash = (hash ^ static_cast<const std::uint8_t*>(data)[k]) * 16777619u;
    }
    return hash;
}

std::uint32_t __fastcall RecordRemoteSetup(std::uint32_t self, void*, std::uint32_t a1, std::uint32_t a2,
                                           std::uint32_t a3, std::uint32_t name, std::uint32_t a5, std::uint32_t a6,
                                           std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10,
                                           std::uint32_t a11, std::uint32_t a12, std::uint32_t guid,
                                           std::uint32_t a14, std::uint32_t a15, std::uint32_t a16,
                                           std::uint32_t a17, std::uint32_t a18, std::uint32_t a19) {
    const auto* const text = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(name));
    test::scene::Log({0x4e5e7000u, self, a1, a2, a3, text->len,
                      text->ptr != nullptr ? Hash(text->ptr, text->len) : 0, a5, a6, a7, a8, a9, a10, a11, a12,
                      Hash(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(guid)), 16), a14, a15, a16,
                      a17 & 0xff, a18 & 0xff, a19});
    if (g_remoteSetupThrows) {
        static std::uint32_t value = 0x7e57;
        using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
        S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&value, throw_info::kInt);
    }
    return SetupAnswer();
}

// The key's upper half is a register leftover in the original: not compared.
std::uint32_t __fastcall RecordTypeChatKey(std::uint32_t self, void*, std::uint32_t key) {
    test::scene::Log({0xc4a70000u, self, key & 0xffff});
    return 0;
}

void InstallSetupStubs(test::CalleeStubs& stubs) {
    const auto answer = [](game::CGameData*, std::uint32_t, const std::uint32_t*) { return SetupAnswer(); };
    const auto index = [](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        const std::uint32_t value = SetupAnswer();
        return value % 4 == 0 ? kNone : value % 20;
    };
    stubs.Install<1, kRememberRemotePlayer>();
    stubs.Install<1, kSyncPlayerList>();
    stubs.Install<0, kCombinedSyncFlags>(answer);
    stubs.Install<0, kEmptyHook>();
    stubs.Install<0, kIsSavegame>(answer);
    stubs.Install<0, kLocalNetId>(answer);
    stubs.Install<1, kNetIdOfPlayer>(index);
    stubs.Install<0, kLocalPlayerId>(index);
    stubs.Install<1, kPlayerSetupById>(answer);
    stubs.Install<1, kAddPing>();
    stubs.Install<0, kSetupNoEcho>(answer);
    stubs.Install<2, kAddNetPlayer>(answer);
    stubs.Install<3, kSendKillPlayer>();
    stubs.Install<0, kIsHost>(answer);
    stubs.Install<0, kFtpFlag>(answer);
    stubs.Install<1, kSendPlayerSetups>();
    stubs.Install<1, kSetValue58>();
}

int CompareSetup(test::Context& ctx, ReceiveSetupMessageFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x10, 4);
    test::scene::ThisSlot(0x1c, 3);
    state.thisResult = [](int slot, std::uint32_t, std::uint32_t* args) -> std::uint32_t {
        if (slot == 0x1c) {  // noqa-style: vtable offsets
            std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(args[0])), ScenePtr(kMessage),
                        kBufferBytes);
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[1])) = g_setup.size;
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[2])) = SceneAt(kFrom);
            return g_setup.received;
        }
        if (slot == 0x10) {  // noqa-style: vtable offsets
            std::uint8_t data[kBufferBytes] = {};
            const std::uint32_t n = args[3] < kBufferBytes ? args[3] : kBufferBytes;
            std::memcpy(data, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(args[2])), n);
            if (n == 8 && data[0] == kMessageLoadGameInfo) {
                data[1] = data[3] = 0;  // uninitialized in the original
            }
            test::scene::Log({0x5e7d0000u, test::scene::Norm(args[0]), args[1], n, Hash(data, n)});
        }
        return 0;
    };
    const std::uint8_t types[] = {kMessageKillPlayer, kMessagePing,       kMessageFinalPlayerList, kMessageGameSetup,
                                  kMessagePlayerList, kMessageChatKeys,   kMessageLoadGameInfo,    0x42};
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        auto* const session = reinterpret_cast<NetSessionReceiveView*>(ScenePtr(kThis));
        session->direct_play = SceneAt(kDirectPlay);
        Put32(kDirectPlay, test::scene::ThisVtableAddress());
        for (std::uint8_t* flag = &session->closed; flag <= &session->save_refused; ++flag) {
            *flag = static_cast<std::uint8_t>(rng.Chance(1, 10) ? 1 + rng.Below(255) : 0);
        }
        std::uint8_t* const message = static_cast<std::uint8_t*>(ScenePtr(kMessage));
        message[0] = types[rng.Below(8)];
        message[1] = static_cast<std::uint8_t>(rng.Below(4));
        message[4] = static_cast<std::uint8_t>(rng.Below(4));
        const std::uint32_t nameLength = rng.Chance(1, 6) ? 0 : rng.Below(255);
        for (std::uint32_t k = 0; k < nameLength; ++k) {
            message[6 + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
        }
        message[6 + nameLength] = 0;
        SetupPlan plan{};
        for (std::uint32_t& value : plan.values) {
            value = rng.Chance(1, 2) ? rng.Next32() : rng.Next32() & 0xffffff00u;
        }
        // Below 4 the chat-key loop runs off the stack in both (an unsigned underflow).
        const std::uint32_t sizes[] = {0x13b, 8, 4, 5, 6, 4 + rng.Below(0x40), 4 + rng.Below(0x3fc)};
        plan.size = sizes[rng.Below(7)];
        plan.received = rng.Chance(1, 8) ? 0x77777700u : 0x77777701u;
        const bool remoteThrows = rng.Chance(1, 6);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](ReceiveSetupMessageFn fn) {
            test::CalleeStubs stubs;
            InstallSetupStubs(stubs);
            test::ScopedJump remote(kRemoteSetup, reinterpret_cast<const void*>(&RecordRemoteSetup));
            test::ScopedJump chat(kTypeChatKey, reinterpret_cast<const void*>(&RecordTypeChatKey));
            g_setup = plan;
            g_remoteSetupThrows = remoteThrows;
            return test::scene::Run(initial.data(), options, [&] { return fn(SceneAt(kThis), nullptr); }, &stubs);
        };
        const test::scene::Result a = run(Original_CNetSession_ReceiveSetupMessage);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "ReceiveSetupMessage", i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

// Wrong: a KillPlayer with reason 2 reported as reason 0.
std::uint32_t __fastcall WrongReceiveSetup(std::uint32_t self, void* edx) {
    const std::uint32_t status = CNetSession_ReceiveSetupMessage(self, edx);
    return status == kStatusKilledReason2 ? kStatusKilledReason0 : status;
}

}  // namespace

S3RE_TEST(NetSessionReceiveSetup_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareSetup(ctx, &CNetSession_ReceiveSetupMessage, 3000), 0);
}

S3RE_TEST(NetSessionReceiveSetup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareSetup(probe, &WrongReceiveSetup, 1000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
