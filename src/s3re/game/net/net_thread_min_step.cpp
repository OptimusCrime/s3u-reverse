// CNetThread::MinActivePlayerStep (0x0046dc60; was Net_sub_46dc60;
// Dirk\Net.cpp, wip/r18-part4). thiscall () ret 0. Callers:
// CNetThread::PlayEventsFromFile, Net_sub_46b270, 0x46c8d0, 0x46d610.
//
// A local WCValVector<int> (0x4376b0(10, 5), vtable 0x655a0c) is assigned
// the game settings' player ids of type 1 (SortedPlayerIdsOfType1 0x434cd0
// into a temporary; unless it is the local itself: resize 0x429a00(0), on
// success a non-zero length set to 0, then assign 0x463ab0); the temporary
// destroyed (vtable 0x6559f8 WCVectorBase<int>, then 0x414590). Then for
// each id (operator[]'s check 0x428ee0 for the first read, inlined for the
// two others) whose player_active byte (+0x23d) is set: the smallest
// player_steps (+0x1d4) entry (unsigned; start -1). The local destroyed
// the same way. EAX: the smallest step, -1 for none.
//
// The inlined operator[] paths for an index outside 0 .. length - 1 (the
// empty vector's resize(1) 0x437fe0, the clamp) are left out: the loop
// index is always inside (length below 0x80000000).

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

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorResize = 0x00429a00;     // resize (verified)
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;     // DwordVector_Assign (verified)
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;          // operator[]'s index check (verified)
constexpr std::uint32_t kNoStep = 0xFFFFFFFFu;

}  // namespace

std::uint32_t __fastcall CNetThread_MinActivePlayerStep(NetThread* self, void* edx);
using MinStepFn = decltype(&CNetThread_MinActivePlayerStep);

S3RE_HOOK(0x0046dc60, CNetThread_MinActivePlayerStep, MinStepFn, Original_CNetThread_MinActivePlayerStep,
          CNetThread_MinActivePlayerStep);

// Purpose: The lowest step any active network player has reached (the
// lockstep's limit for how far the game may run).
std::uint32_t __fastcall CNetThread_MinActivePlayerStep(NetThread* self, void*) {
    watcom::WCValSortedVector<int> ids;
    watcom::AssignDwords(&ids, SortedPlayerIds(&g_gameSettings.get()).get());
    std::uint32_t lowest = kNoStep;
    for (std::uint32_t i = 0; i < ids.length; ++i) {
        const std::uint32_t at = ids.Plain()->Index(static_cast<std::int32_t>(i));
        if (self->player_active[ids[at]] == 0) {
            continue;
        }
        if (lowest >= self->player_steps[ids[i]]) {
            lowest = self->player_steps[ids[i]];
        }
    }
    return lowest;
}

}  // namespace s3re::game
