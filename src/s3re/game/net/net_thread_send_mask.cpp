// CNetThread::SendToPlayerMask (0x0046c6e0, Dirk\Net.cpp; was Net_sub_46c6e0;
// r18-part3). thiscall (const message*) ret 4; only caller Net_sub_46ac80.
//
//   A local WCValSortedVector<int> (WCBareVectorBase<int>(10) 0x437730,
//   length 0, grow 5, vtable 0x655a0c). The message (its size is the byte
//   at +2) copied behind a dword in a 0x400-byte frame buffer, the dword =
//   CNetThread::Crc32(copy, size / 4) 0x46dbd0. The local assigned from
//   GameSettings::SortedPlayerIdsOfType1 0x434cd0 (a temporary; the inlined
//   operator=: resize(0) 0x429a00 and on success a positive length set to
//   0, DwordVector_Assign 0x463ab0; the temporary destroyed inline: the
//   WCBareVectorBase<int> vtable, with a block the empty hook 0x59f200 and
//   operator delete). Then for each player i < 20 whose bit is set in the
//   message's dword +8, when the local is not empty and contains i (its
//   slot 3 find(&i, 0, &found)): the object +0x98's slot 4 (NetPlayer
//   0x49fbb0 of GameSettings::PlayerSetupById(i) 0x435390, 0, &crc, size +
//   4): probably sends the checksummed message to that player. The local
//   destroyed inline at the end. EAX: unused by the caller (not compared).

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::game {

namespace {

constexpr int kPlayers = 20;
constexpr std::size_t kFrameBuffer = 0x400;

using net::NetMessageHead;

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

}  // namespace

using SendToPlayerMaskFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, const NetMessageHead* message);

void __fastcall CNetThread_SendToPlayerMask(net::NetThread* self, void* edx, const NetMessageHead* message);

S3RE_HOOK(0x0046c6e0, CNetThread_SendToPlayerMask,decltype(&CNetThread_SendToPlayerMask), Original_CNetThread_SendToPlayerMask,
          CNetThread_SendToPlayerMask);

// Purpose: Probably sends a message, with a checksum in front, to each
// player named in its player mask who is a network player of the game.
void __fastcall CNetThread_SendToPlayerMask(net::NetThread* self, void*, const NetMessageHead* message) {
    watcom::WCValSortedVector<int> ids;

    // 0x46c730: the checksummed copy.
    struct {
        std::uint32_t crc;
        std::uint8_t bytes[kFrameBuffer];
    } packet;
    const std::uint32_t size = message->size;
    std::memcpy(packet.bytes, message, size);
    packet.crc = self->Crc32(packet.bytes, size >> 2);

    // 0x46c759: ids = GameSettings::SortedPlayerIdsOfType1().
    watcom::AssignDwords(&ids, SortedPlayerIds(&g_gameSettings.get()).get());

    // 0x46c7dd: the players in the mask.
    const net::NetThread* const thread = self;
    std::uint32_t bit = 1;
    for (int player = 0; player < kPlayers; ++player, bit <<= 1) {
        if ((message->players & bit) == 0) {
            continue;
        }
        std::int32_t where = 0;
        if (ids.length == 0) {
            continue;
        }
        if (ids.Find(&player, watcom::FindMode::First, &where) == 0) {
            continue;
        }
        DirkPlayer* const setup = g_gameSettings->PlayerSetupById(static_cast<std::uint32_t>(player));
        framework::CPlayer* const netPlayer = setup->NetPlayer();
        thread->local_player->Send(netPlayer, 0, &packet, size + 4);
    }
}

}  // namespace s3re::game
