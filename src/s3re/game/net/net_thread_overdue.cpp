// CNetThread::CheckPlayersOverdue (0x0046bd40, Dirk\Net.cpp; was
// Net_sub_46bd40; r18-part3). thiscall () -> bool (AL); called twice by
// CNetThread::SendStepMessages 0x46b270. Name provisional.
//
//   A local WCValSortedVector<int> (0x4376b0(10, 5), vtable 0x655a0c).
//   With the byte +0xa4: the local assigned from
//   GameSettings::SortedPlayerIdsOfType1 0x434cd0 (a temporary; the inlined
//   operator=: resize(0) 0x429a00 and on success a positive length set to 0,
//   DwordVector_Assign 0x463ab0; the temporary destroyed: vtable 0x6559f8,
//   ~WCBareVectorBase<int> 0x414590). For each index i < length
//   (IndexCheck 0x428ee0): id = data[i]; when the byte +0x23d[id] is set
//   and id != +0x9c and now (+0x378) - +0x268[id] >= 5000 (unsigned): the
//   result is set. (The ids are read again through an inlined bounds check
//   whose out-of-range paths cannot run: i < length.) Then (int)(now -
//   +0xe70 - 30000) >= 0 sets it too.
//   Without +0xa4: with the byte +0x30c, (int)(now - +0x310) >= 5000; else
//   now - +0x268[+0xa8] >= 5000 (unsigned) sets the result.
//   Finally: (int)(now - +0xe70) <= 5000 clears it; else a set result
//   stores now in +0xe70. The local destroyed (vtable 0x6559f8, 0x414590).
//   EAX: the result in AL, the upper bytes from 0x414590 (compared as AL).

#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kSortedIds = 0x00434cd0;           // GameSettings::SortedPlayerIdsOfType1(result)

constexpr std::uint32_t kSilenceMs = 5000;   // a player silent this long is overdue
constexpr std::uint32_t kRepeatMs = 30000;   // the check's own repeat interval

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

}  // namespace

using CheckPlayersOverdueFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx);

std::uint32_t __fastcall CNetThread_CheckPlayersOverdue(net::NetThread* self, void* edx);

S3RE_HOOK(0x0046bd40, CNetThread_CheckPlayersOverdue, decltype(&CNetThread_CheckPlayersOverdue), Original_CNetThread_CheckPlayersOverdue,
          CNetThread_CheckPlayersOverdue);

// Purpose: Probably decides whether some player has not been heard from
// for five seconds (at most once every five seconds), so the net thread can
// react to a stalled game.
std::uint32_t __fastcall CNetThread_CheckPlayersOverdue(net::NetThread* self, void*) {
    watcom::WCValSortedVector<int> ids;
    bool overdue = false;
    const std::uint32_t now = self->now;
    if (self->is_host != 0) {
        watcom::AssignDwords(&ids, SortedPlayerIds(&g_gameSettings.get()).get());
        for (std::uint32_t i = 0; i < ids.length; ++i) {
            const auto id = static_cast<std::uint32_t>(ids[ids.Plain()->Index(static_cast<std::int32_t>(i))]);
            if (self->player_active[id] == 0) {
                continue;
            }
            if (static_cast<std::uint32_t>(ids[i]) == self->local_index) {
                continue;
            }
            if (self->now - self->player_times[ids[i]] >= kSilenceMs) {
                overdue = true;
            }
        }
        if (static_cast<std::int32_t>(self->now - self->last_overdue - kRepeatMs) >= 0) {
            overdue = true;
        }
    } else if (self->ttp_refused != 0) {
        if (static_cast<std::int32_t>(now - self->new_host_time) >= static_cast<std::int32_t>(kSilenceMs)) {
            overdue = true;
        }
    } else if (now - self->player_times[self->host_index] >= kSilenceMs) {
        overdue = true;
    }
    const std::uint32_t at = self->now;
    if (static_cast<std::int32_t>(at - self->last_overdue) <= static_cast<std::int32_t>(kSilenceMs)) {
        overdue = false;
    } else if (overdue) {
        self->last_overdue = at;
    }
    return overdue ? 1 : 0;  // (AL; the callers test only that)
}

}  // namespace s3re::game
