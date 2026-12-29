// CNetThread::BroadcastCorrectExecuteTo (0x0046f250; was Net_sub_46f250;
// Dirk\Net.cpp, wip/r18-part4). thiscall () ret 0. Callers:
// CNetThread::OnMaxExecuteTo 0x46d7c0 (net message 0x17) and 0x46e290.
//
// A CorrectExecuteTo message {0x18, 0, 8, 0; step 0} on the stack; a local
// WCValVector<int> (0x4376b0(10, 5), vtable 0x655a0c) assigned the game
// settings' player ids of type 1 (0x434cd0 into a temporary; unless it is
// the local itself: resize 0x429a00(0), on success a non-zero length set
// to 0; assign 0x463ab0), the temporary destroyed (vtable 0x6559f8,
// 0x414590). For each id (operator[]'s check 0x428ee0 for the first read,
// inlined for the others; the length re-read): a player without
// max_execute_received (+0x364) clears the "all reported" flag, which ends
// the walk at the next step; otherwise step = the largest max_execute_to
// (+0x314, unsigned). When all reported (also with no ids):
// CorrectExecuteTo(&message) 0x46d820 with step, then the message (as it
// is after that call) behind its CRC (0x46dbd0 over 2 dwords) sent through
// the local player (+0x98) slot 4 (to 0, flags 1, packet, 12). The local
// destroyed the same way. EAX: its destructor's (0x414590).
//
// The inlined operator[] paths for an index outside 0 .. length - 1 (the
// empty vector's resize(1) 0x437fe0, the clamp) are left out: the loop
// index is always inside.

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

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CNetThread_CorrectExecuteTo(
    net::NetThread* self, void* edx, const net::ExecuteToMessage* message);  // game/net/net_thread_correct_execute.cpp
}  // namespace s3re::game
namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;
constexpr std::uintptr_t kCorrectExecuteTo = 0x0046d820;    // CNetThread::CorrectExecuteTo(message)
constexpr std::uint8_t kMessageCorrectExecuteTo = 0x18;
constexpr std::uint8_t kMessageBytes = 8;
constexpr std::uint32_t kMessageDwords = 2;
constexpr std::uint32_t kPacketBytes = 12;  // CRC + the message
constexpr framework::CPlayer* kSendToAll = nullptr;
constexpr std::uint32_t kSendGuaranteed = 1;

}  // namespace

void __fastcall CNetThread_BroadcastCorrectExecuteTo(NetThread* self, void* edx);
using BroadcastFn = decltype(&CNetThread_BroadcastCorrectExecuteTo);

S3RE_HOOK(0x0046f250, CNetThread_BroadcastCorrectExecuteTo, decltype(&CNetThread_BroadcastCorrectExecuteTo), Original_CNetThread_BroadcastCorrectExecuteTo,
          CNetThread_BroadcastCorrectExecuteTo);

// Purpose: Once every network player has reported how far it may execute,
// fixes the step all may run to (the largest reported) and announces it
// to everyone.
void __fastcall CNetThread_BroadcastCorrectExecuteTo(NetThread* self, void*) {
    bool allReported = true;
    net::ExecuteToMessage message{{kMessageCorrectExecuteTo, 0, kMessageBytes, 0}, 0};
    watcom::WCValSortedVector<int> ids;
    watcom::AssignDwords(&ids, SortedPlayerIds(&g_gameSettings.get()).get());
    std::uint32_t step = 0;
    for (std::uint32_t i = 0; i < ids.length && allReported; ++i) {
        const std::uint32_t at = ids.Plain()->Index(static_cast<std::int32_t>(i));
        if (self->max_execute_received[ids[at]] == 0) {
            allReported = false;
            continue;
        }
        if (step <= self->max_execute_to[ids[i]]) {
            step = self->max_execute_to[ids[i]];
        }
    }
    if (allReported) {
        message.step = step;
        S3RE_CALL(kCorrectExecuteTo, CNetThread_CorrectExecuteTo)(self, nullptr, &message);
        std::uint32_t packet[1 + kMessageDwords];
        std::memcpy(&packet[1], &message, sizeof(message));
        packet[0] = self->Crc32(&packet[1], kMessageDwords);
        self->local_player->Send(kSendToAll, kSendGuaranteed, packet, kPacketBytes);
    }
}

}  // namespace s3re::game
