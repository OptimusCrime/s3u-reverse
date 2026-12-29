// CNetThread::SendStepMessages (0x0046b270, Dirk\Net.cpp; was
// Net_sub_46b270; r18-part3). thiscall (), EAX unused by the only caller
// (0x46ac39). Name provisional: it sends the step message to the players.
//
//   A local WCValSortedVector<int> (0x4376b0(10, 5), vtable 0x655a0c), a
//   local message {0x11, 0, 8, 1, dword value = 0} followed by a flag byte
//   (0) and a 0x58-byte status buffer.
//   Without the byte +0xa4: when CheckPlayersOverdue 0x46bd40: FillPingInfo
//   0x46bfe0(&buffer) and PostStatus 0x46db40(&buffer); then CNetThread::BundleNetDataClient 0x46b940
//   (0, &buffer).
//   With it (the host): value = +0x224 when that is above Net_sub_46dc60()
//   + +0x228, else Net_sub_46dc60() + +0x228 (called again); when the
//   vector +0x198 is not empty and value >= (first entry: **data[0] dword
//   +6) - 1, value = that - 1 (IndexCheck 0x428ee0 for each access). When
//   CheckPlayersOverdue: FillPingInfo(&buffer) and the flag = 1. Without the
//   byte +0x30c Net_sub_46d370(&message). With the flag PostStatus(&buffer).
//   The local vector assigned from GameSettings::SortedPlayerIdsOfType1
//   0x434cd0 (resize 0x437fe0(0), DwordVector_Assign 0x463ab0; the
//   temporary: vtable 0x6559f8, 0x414590). For each index i < length: id
//   (IndexCheck); when +0x23d[id] is set, +0x251[id] is not and id !=
//   +0x9c: CNetThread::BundleNetDataServer 0x46b5d0(id, &message, flag dword, &buffer). (Inlined
//   bounds checks with unreachable fallbacks, as in CheckPlayersOverdue.)
//   Finally the local vector destroyed inline (vtable 0x655a5c, the empty
//   hook 0x59f200 and operator delete of a block).
//
// Known difference (uninitialized stack data): the flag is passed as a
// dword whose upper three bytes are uninitialized frame bytes in the
// original (ours 0); 0x46b5d0 reads it as a bool (byte test at 0x46b61e),
// so they are never used. Masked in the test (docs/known_differences.md).

#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_help_layout.h"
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
void NoOp();                      // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::game {

namespace {

constexpr std::uintptr_t kSortedIds = 0x00434cd0;           // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kCheckOverdue = 0x0046bd40;        // CNetThread::CheckPlayersOverdue
constexpr std::uintptr_t kFillPingInfo = 0x0046bfe0;        // CNetThread::FillPingInfo(buffer)
constexpr std::uintptr_t kPostStatus = 0x0046db40;          // CNetThread::PostStatus(buffer)
constexpr std::uintptr_t kStepBase = 0x0046dc60;            // Net_sub_46dc60
constexpr std::uintptr_t kSendMessage46d370 = 0x0046d370;   // Net_sub_46d370(message)
constexpr std::uintptr_t kSendToPlayer = 0x0046b5d0;        // CNetThread::BundleNetDataServer(id, message, flag, buffer)
constexpr std::uintptr_t kSendClient = 0x0046b940;          // CNetThread::BundleNetDataClient(0, buffer)

struct StepMessage : net::ExecuteToMessage {  // header {0x11, 0, 8, 1}
    std::uint32_t flag;      // low byte only (see the known difference)
};

// The first pending entry's dword +6, through IndexCheck.
std::uint32_t FirstPendingValue(net::NetThread* thread) {
    const std::uint32_t index = thread->pending.Plain()->Index(0);
    const std::uint8_t* const record = thread->pending.At(index)->data;
    std::uint32_t value;
    std::memcpy(&value, record + 6, 4);
    return value;
}

}  // namespace

using SendStepMessagesFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx);

void __fastcall CNetThread_SendStepMessages(net::NetThread* self, void* edx);

S3RE_HOOK(0x0046b270, CNetThread_SendStepMessages,decltype(&CNetThread_SendStepMessages), Original_CNetThread_SendStepMessages,
          CNetThread_SendStepMessages);

// Purpose: Probably the net thread's regular send: the host tells every
// other player up to which step the game may run (with ping information
// when players are overdue); a client reports to the host.
void __fastcall CNetThread_SendStepMessages(net::NetThread* self, void*) {
    watcom::WCValSortedVector<int> ids;
    StepMessage message{{{0x11, 0, 8, 1}, 0}, 0};
    alignas(4) net::PingInfoMessage status;
    std::memset(&status, 0, sizeof(status));  // filled by FillPingInfo when used

    if (self->is_host == 0) {
        if ((self->CheckPlayersOverdue() & 0xff) != 0) {
            self->FillPingInfo(&status);
            self->PostStatus(&status);
        }
        self->BundleNetDataClient(0, &status);
    } else {
        // 0x46b2db: the step the others may run to.
        const std::uint32_t limit = self->last_step;
        if (limit > self->MinActivePlayerStep() +
                        self->ping_steps228) {
            message.step = limit;
        } else {
            message.step =
                self->MinActivePlayerStep() +
                self->ping_steps228;
        }
        if (self->pending.length != 0 && message.step >= FirstPendingValue(self) - 1) {
            message.step = FirstPendingValue(self) - 1;
        }
        bool overdue = false;
        if ((self->CheckPlayersOverdue() & 0xff) != 0) {
            self->FillPingInfo(&status);
            overdue = true;
            message.flag = 1;
        }
        if (self->ttp_refused == 0) {
            self->OnNetExecuteTo(&message);
        }
        if (overdue) {
            self->PostStatus(&status);
        }
        // 0x46b393: the players.
        watcom::AssignDwordsClamped(&ids, SortedPlayerIds(&g_gameSettings.get()).get());
        const std::uint32_t flag = message.flag;
        const auto at = [&](std::uint32_t i) { return ids.Plain()->Index(static_cast<std::int32_t>(i)); };
        for (std::uint32_t i = 0; i < ids.length; ++i) {
            const int id = ids[at(i)];
            if (self->player_active[id] == 0) {
                continue;
            }
            if (self->player_marks[ids[at(i)]] != 0) {
                continue;
            }
            if (static_cast<std::uint32_t>(ids[i]) == self->local_index) {
                continue;
            }
            self->BundleNetDataServer(static_cast<std::uint32_t>(ids[i]), &message, flag, &status);
        }
    }
}

}  // namespace s3re::game
