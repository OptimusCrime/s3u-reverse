// CNetSession::SendAliveToPlayers (0x004715b0; was Net_sub_4715b0;
// Dirk\Net.cpp, wip/r18-part4). thiscall () ret 0; the only caller is
// Menus::CNetThread::PollSession 0x4625e0 (in the join/create states, every
// 2.5 s), so probably a keep-alive of the game setup.
//
// A 12-byte message on the stack: +0 type 0x10, +2 size 12, +4 the local
// player id's low byte (GameSettings::LocalPlayerId 0x434cb0), +8 the time;
// bytes +1, +3 and +5..+7 are never written. With a local player (the
// id's low byte not 0xff): a local WCValVector<int> (0x4376b0(10, 5),
// vtable 0x655a0c) assigned the settings' player ids of type 1 (0x434cd0
// into a temporary; unless it is the local itself: resize 0x429a00(0), on
// success a non-zero length set to 0; assign 0x463ab0), the temporary
// destroyed (vtable 0x6559f8, 0x414590). For each id (the length re-read)
// other than LocalPlayerId() (asked again each time, all 32 bits): +8 =
// timeGetTime(), and the message sent through the local player (+0xf8;
// its vtable read before the lookup, the object after) slot 4 (to the
// player's record NetPlayerOfId(id) 0x471590, flags 0, message, 12). The
// local destroyed the same way. EAX: its destructor's (0x414590).
//
// The inlined operator[] paths for an index outside 0 .. length - 1 are
// left out (unreachable, as in net_thread_min_step.cpp).
//
// Known difference (uninitialized stack data, docs/reimplementation_notes.md):
// the original sends five bytes of its own frame (+1, +3, +5..+7); ours
// sends 0 there. The receiver reads the type, the player byte and the time.

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "system/clock.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::framework::CPlayer* __stdcall NetPlayerOfId(std::uint32_t id);                   // game/net/net_small.cpp
}  // namespace s3re::game
namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;
constexpr std::uint8_t kMessageAlive = 0x10;
constexpr std::uint32_t kMessageBytes = 12;
constexpr std::uint8_t kNoPlayerByte = 0xff;
constexpr std::uint32_t kSendFlags = 0;

struct AliveMessage {
    std::uint8_t type;    // +0
    std::uint8_t unk1;    // never written
    std::uint8_t size;    // +2
    std::uint8_t unk3;    // never written
    std::uint8_t player;  // +4 the local player id's low byte
    std::uint8_t unk5[3];  // never written
    std::uint32_t time;   // +8 timeGetTime()
};
static_assert(sizeof(AliveMessage) == kMessageBytes);

}  // namespace

void __fastcall CNetSession_SendAliveToPlayers(net::NetSession* self, void* edx);
using SendAliveFn = decltype(&CNetSession_SendAliveToPlayers);

S3RE_HOOK(0x004715b0, CNetSession_SendAliveToPlayers, decltype(&CNetSession_SendAliveToPlayers), Original_CNetSession_SendAliveToPlayers,
          CNetSession_SendAliveToPlayers);

// Purpose: Sends every other player of the network game setup a small
// timestamped message from the local player (probably a keep-alive).
void __fastcall CNetSession_SendAliveToPlayers(net::NetSession* self, void*) {
    watcom::WCValSortedVector<int> ids;
    AliveMessage message{};
    message.type = kMessageAlive;
    message.size = static_cast<std::uint8_t>(kMessageBytes);
    message.player = static_cast<std::uint8_t>(
        g_gameSettings->LocalPlayerId());
    if (message.player != kNoPlayerByte) {
        watcom::AssignDwords(&ids, SortedPlayerIds(&g_gameSettings.get()).get());
        for (std::uint32_t i = 0; i < ids.length; ++i) {
            const std::uint32_t local =
                g_gameSettings->LocalPlayerId();
            if (static_cast<std::uint32_t>(ids[i]) == local) {
                continue;
            }
            message.time = Milliseconds();
            framework::CPlayer* const to = self->PlayerOfId(static_cast<std::uint32_t>(ids[i]));
            self->local_player->Send(to, kSendFlags, &message, kMessageBytes);
        }
    }
}

}  // namespace s3re::game
