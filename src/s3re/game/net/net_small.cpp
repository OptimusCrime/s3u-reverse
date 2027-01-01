// Small members of the in-game network threads, the network session and the menus' network thread (Dirk\Net.cpp,
// Dirk\MenuNetThread.cpp).

#include "game/framework/folded_getters.h"
#include "game/framework/win32_timer.h"
#include "game/net/net_small.h"
#include "game/net/message_bytes.h"
#include "game/net/ftp_thread_layout.h"
#include "game/framework/win32_internet_layout.h"
#include "game/net/event_file_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_bounce_thread_layout.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/directx_drawer.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/net/net_thread_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {}  // namespace s3re::game
namespace s3re::game::framework {
struct CTimer;
}  // namespace s3re::game::framework

namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
}  // namespace s3re::msvc6
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti
namespace s3re::game {
s3re::game::framework::CPlayer* NetPlayerOfId(std::uint32_t id);  // game/net/net_small.cpp
}  // namespace s3re::game
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::game {

namespace {

using net::NetThread;

constexpr std::int32_t kStatusIntervalMs = 2500;  // NetThread::PostStatus's minimum interval
constexpr std::uint32_t kStatusDwords = 22;       // its message (0x58 bytes)

constexpr std::uint32_t kBounceHeaderExtra = 5;  // CNetBounceThread writes step + 5
constexpr std::uint32_t kCrcPolynomial = 0xedb88320u;
constexpr std::uint32_t kLocalPlayerType = 1;     // DirkPlayer +0x5c
constexpr std::uint32_t kSharedStateLeaving = 6;  // CMenuSharedData +8 (net state)

constexpr std::uint8_t kMessageKillPlayer = 5;  // the KillPlayer message's first byte
constexpr std::uint8_t kKillPlayerSize = 8;     // its third byte and its size

using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);
using Member2 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using Std1 = std::uint32_t (*)(std::uint32_t a);
using Std2 = std::uint32_t (*)(std::uint32_t a, std::uint32_t b);

// The end of the two in-game network threads: the event file is closed.
void FinishEventFile(std::uint8_t recording, std::uint8_t playing, net::CEventFile* file, std::uint32_t headerValue) {
    if (recording != 0) {
        file->SetHeaderValue(headerValue);
        file->Close();
    } else if (playing != 0) {
        file->Close();
    }
}

}  // namespace

// --- CNetThread / CNetBounceThread

void net::NetThread::OnExit() {
    framework::CGameThread::OnExit();
    FinishEventFile(recording, playing, event_file, last_step);
}

void net::BounceThread::OnExit() {
    framework::CGameThread::OnExit();
    FinishEventFile(recording, playing, event_file, execute_step + kBounceHeaderExtra);
}

// Marks the packet's player (probably as having answered) and re-evaluates the thread's state.
void net::NetThread::MarkPlayerAndUpdate(const std::uint8_t* packet) {
    const std::uint8_t player = packet[1];
    player_marks[player] = 1;
    UpdatePlayerPresence();
}

// Hands a packet to the logic thread's message queue.
void net::NetThread::PassToLogic(const std::uint8_t* packet, std::uint32_t) {
    const std::uint32_t dwords = packet[2] >> 2;
    // The queue takes the message as dwords.
    replay::Hooked_MessageQueue_Push(from_net_queue, packet, static_cast<int>(dwords), 1);
}

// Builds the CRC-32 lookup table the thread checks packets with.
void net::NetThread::InitCrcTable() {
    std::uint32_t value = 0;
    for (std::uint32_t index = 0; index < 256; ++index) {
        value = index;
        for (int bit = 0; bit < 8; ++bit) {
            value = (value & 1) != 0 ? (value >> 1) ^ kCrcPolynomial : value >> 1;
        }
        crc_table[index] = value;
    }
}

// The CRC-32 of a packet (given in dwords).
std::uint32_t net::NetThread::Crc32(const void* data, std::int32_t dwords) {
    const NetThread* const thread = this;
    const auto* const bytes = static_cast<const std::uint8_t*>(data);  // the CRC runs over the bytes
    const std::int32_t size = static_cast<std::int32_t>(static_cast<std::uint32_t>(dwords) * 4);
    std::uint32_t crc = 0xffffffffu;
    for (std::int32_t i = 0; i < size; ++i) {
        crc = (crc >> 8) ^ thread->crc_table[(bytes[i] ^ crc) & 0xff];
    }
    return ~crc;
}

// --- CNetSession

// The session's remote player (the game's other side), if known.
framework::CPlayer* net::NetSession::RemotePlayer() { return remote_player; }

// Forgets the remote player; probably the session's reaction to a lost connection (the host side tells the game
// settings).
void net::NetSession::OnHost() {
    remote_player = nullptr;
    if (closed == 0) {
        became_host = 1;
    } else {
        GameSettings_SetIsHost(&g_gameSettings.get(), 1);
    }
}

// Remembers the first remote game player the session hears from.
void net::NetSession::RememberRemotePlayer(s3re::game::framework::CPlayer* player) {
    if (remote_player == nullptr) {
        remote_player = dynamic_cast<framework::CPlayer*>(player);
    }
}

// Sends a KillPlayer message (a player is thrown out of the game) to one network player.
void net::NetSession::SendKillPlayer(s3re::game::framework::CPlayer* to, std::uint32_t target, std::uint32_t reason) {
    std::uint8_t message[kKillPlayerSize] = {};
    message[0] = kMessageKillPlayer;
    message[1] = static_cast<std::uint8_t>(reason);
    message[2] = kKillPlayerSize;
    message[4] = static_cast<std::uint8_t>(target);
    DebugLog(texts::kNetSendKillPlayer, reason, target);
    local_player->Send(to, AsBytes(message, kKillPlayerSize));
}

// Throws a player out of the network game.
void net::NetSession::KillPlayer(std::uint32_t target, std::uint32_t reason) {
    framework::CPlayer* const to = NetPlayerOfId(target);
    SendKillPlayer(to, target, reason);
}

// The network player object of the game setup with this id.
s3re::game::framework::CPlayer* NetPlayerOfId(std::uint32_t id) {
    auto* setup = g_gameSettings->PlayerSetupById(id);
    return (setup)->NetPlayer();
}

// Whether a player of the game has this network id.
std::uint32_t Net_IsLocalPlayerId(std::uint32_t id) {
    const std::uint32_t player = id & 0xff;
    if ((g_gameSettings->HasPlayerId(player) & 0xff) == 0) {
        return 0;
    }
    DirkPlayer* const setup = g_gameSettings->PlayerSetupById(player);
    return setup->Type() == kLocalPlayerType ? 1 : 0;
}

std::uint32_t CNetSession_IsNetPlayer(net::NetSession*, std::uint32_t id) { return Net_IsLocalPlayerId(id); }

S3RE_METHOD(0x00470e00, net::NetSession::IsTimeServer);
std::uint32_t net::NetSession::IsTimeServer() { return g_gameSettings->IsHost(); }

framework::CPlayer* net::NetSession::PlayerOfId(std::uint32_t id) { return NetPlayerOfId(id); }

// The session's own player.
framework::CLocalPlayer* net::NetSession::LocalPlayer() { return local_player; }

// Marks our game as the session's host.
void GameSettings_SetIsHost(GameSettings* self, std::uint32_t) { self->is_host = 1; }

// --- Menus::CNetThread and the FTP thread

void menus::CNetThread::OnExit() {
    waits.Clear();
    Win32_CTimer_Stop(timer);
    framework::CGameThread::OnExit();
}

// Leaves the network session for the menus (net state 6).
void Menu_LeaveSessionState(s3re::game::menus::CNetThread* self) {
    const menus::CNetThread* const thread = self;
    thread->shared->BeginNetOperation(0);
    thread->session->CloseJoining();
    {
        framework::CLock lock{};
        lock.Lock(thread->shared->GetLock());
        thread->shared->net_state = kSharedStateLeaving;
        lock.Unlock();
    }
    thread->shared->EndNetOperation(0);
}

// How much the FTP transfer has received, with the start offset.
std::uint32_t menus::CFTPThread::Position() { return CFTPSession_BytesReceived(&session) + progress; }

// Whether the FTP transfer is done.
std::uint8_t menus::CFTPThread::IsDone() { return done; }

// Closes the FTP transfer's internet handle if it is open.
void menus::CFTPThread::CloseConnection() {
    framework::CInternetHandle* const handle = &connection;
    const void* const open = handle->GetHandle();
    if (open == nullptr) {
        return;
    }
    handle->Close();
}

// Handles a player's "current step" network message: raises that player's step and notes when the step all players
// reached moved on.
void net::NetThread::OnNetCurrentStep(const s3re::game::net::CurrentStepMessage* message, std::uint32_t player) {
    if (ttp_refused != 0) {
        if (debug_log != 0) {
            DebugLog(texts::kNetCurrentStepRefused);
        }
        return;
    }
    const std::uint32_t step = message->step;
    if (debug_log != 0) {
        DebugLog(texts::kNetOnNetCurrentStep, step, player_steps[player]);
    }
    const std::uint32_t before = MinActivePlayerStep();
    if (player_steps[player] <= step) {
        player_steps[player] = step;
    }
    if (MinActivePlayerStep() != before) {
        step_changed = 1;
    }
}

// Passes a network status message on to the logic thread, at most every 2.5 seconds, with the reported player's step
// and delay filled in.
void net::NetThread::PostStatus(const net::PingInfoMessage* message) {
    alignas(4) net::PingInfoMessage copy = *message;
    if (static_cast<std::int32_t>(now - last_status - kStatusIntervalMs) < 0) {
        return;
    }
    if (is_host != 0) {
        copy.host = {0, 0};
    } else {
        const std::uint32_t player = host_index;
        copy.host.average_ping = static_cast<std::uint16_t>(average_ping[player]);
        copy.host.silence = static_cast<std::uint16_t>(now - player_times[player]);
    }
    replay::Hooked_MessageQueue_Push(from_net_queue, &copy, kStatusDwords, 0);
    last_status = now;
}

S3RE_METHOD(0x0046d610, net::NetThread::OnNetCurrentStep);
S3RE_METHOD(0x0046db40, net::NetThread::PostStatus);
S3RE_METHOD(0x0046c6c0, net::NetThread::MarkPlayerAndUpdate);
S3RE_METHOD(0x0046c8b0, net::NetThread::PassToLogic);
S3RE_METHOD(0x0046dc20, net::NetThread::InitCrcTable);
S3RE_METHOD(0x0046dbd0, net::NetThread::Crc32);
S3RE_METHOD(0x00470df0, net::NetSession::RemotePlayer);
S3RE_METHOD(0x00470b10, net::NetSession::OnHost);
S3RE_METHOD(0x004714d0, net::NetSession::RememberRemotePlayer);
S3RE_METHOD(0x00471800, net::NetSession::SendKillPlayer);
S3RE_METHOD(0x004717e0, net::NetSession::KillPlayer);
S3RE_FUNCTION(0x00471590, NetPlayerOfId);
S3RE_FUNCTION(0x00470440, Net_IsLocalPlayerId);
S3RE_FUNCTION(0x004619d0, Menu_LeaveSessionState);
S3RE_METHOD(0x004653a0, menus::CFTPThread::Position);
S3RE_METHOD(0x004653c0, menus::CFTPThread::IsDone);
S3RE_METHOD(0x004653d0, menus::CFTPThread::CloseConnection);

}  // namespace s3re::game
