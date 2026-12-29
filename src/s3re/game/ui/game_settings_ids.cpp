// The sorted list of the local players' network ids (g_gameSettings,
// game_settings_layout.h; Dirk\GameParams.cpp).
//
// GameSettings::SortedPlayerIdsOfType1 (0x00434cd0): (WCValSortedVector<int>*
//   result) ret 4 -> result, thiscall, under the settings' lock. A local
//   WCValSortedVector<int> (WCValVector<int>(10, 5) 0x4376b0, its own
//   vtable) collects, for each player setup i (0..length-1; the vector's
//   index check 0x437950 picks the element) whose type (getter 0x49f350)
//   is 1, the setup's network id (getter 0x49f4d0, +0x10) of element i
//   through the inlined operator[] (growth of an empty vector through
//   resize_clamp_length(1) 0x438070, dead here since i < length), inserted
//   at the position the sorted find (slot 3, occurrence 3) gives
//   (watcom::PtrVector::insertAt 0x428d10). The result is built as
//   WCBareVectorBase<int>(0) 0x437730 with length and grow 0 and the
//   sorted vector's vtable, gets the local's elements (base_copy 0x4732f0),
//   then length = the local's when it has a block (else 0) and grow = the
//   local's; the local is destroyed inline (WCBareVectorBase<int>'s vtable,
//   its block freed when there is one, WCExcept's vtable). Callers: the
//   drawer's peer messages, CNetThread::OnStart and the network code.

#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/skiplist_nodes2.cpp
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void*, const VectorBase* from);
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
// framework/framework_small.cpp
watcom::IntVector* __fastcall WCIntVector_Construct(watcom::IntVector* self, void*, std::uint32_t capacity, std::uint32_t b);
watcom::VectorBase* __fastcall WCIntVector_ConstructBare(watcom::VectorBase* self, void*, std::uint32_t capacity);
// ui/game_settings_vectors.cpp
std::int32_t __fastcall PlayerVector_Index(PlayerSetupVector* self, void*, std::int32_t index);
std::uint32_t __fastcall PlayerVector_ResizeClampLength(PlayerSetupVector* self, void*, std::uint32_t n);

namespace {

constexpr std::uintptr_t kIndexCheck = 0x00437950;          // WCValOrderedVector<CPlayer>::IndexCheck (verified)
constexpr std::uintptr_t kResizeClamp = 0x00438070;         // WCValOrderedVector<CPlayer>::resize_clamp_length
constexpr std::uint32_t kTypeLocal = 1;  // Dirk::CPlayer::type of the local player(s)

// The inlined operator[] of this function (0x434d5a..0x434db1): growth of
// an empty vector through resize_clamp_length(1).
DirkPlayer* InlinedAt(PlayerSetupVector* vector, std::int32_t index) {
    const std::uint32_t length = vector->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return &(*vector)[index];
    }
    if (length != 0) {
        return &(*vector)[index < 0 ? 0 : last];
    }
    if (vector->capacity == 0 && S3RE_CALL(kResizeClamp, PlayerVector_ResizeClampLength)(
                                     vector, nullptr, 1) == 0) {
        return &(*vector)[0];
    }
    vector->InitUpTo(0);
    vector->length = 1;
    return &(*vector)[0];
}

}  // namespace

// Purpose: Lists the network ids of the local player setups, sorted (for
// the network threads and the drawer's connection messages).
watcom::WCValSortedVector<int>* __fastcall GameSettings_SortedPlayerIdsOfType1(
    GameSettings* self, void*, watcom::WCValSortedVector<int>* result) {
    GameLock lock(&self->lock);
    watcom::WCValSortedVector<int> local;
    PlayerSetupVector* setups = self->player_setups.get();
    for (std::uint32_t i = 0; i < self->player_setups->length; ++i) {
        const std::int32_t checked = S3RE_CALL(kIndexCheck, PlayerVector_Index)(
            setups, nullptr, static_cast<std::int32_t>(i));
        if ((*setups)[checked].Type() !=
            kTypeLocal) {
            continue;
        }
        const auto id = static_cast<int>(InlinedAt(setups, static_cast<std::int32_t>(i))->PlayerId());
        std::int32_t position = 0;
        if (local.length != 0) {
            local.Find(&id, watcom::FindMode::AfterLast, &position);
        }
        watcom::IntVectorOf(&local)->InsertAt(position, &id);
    }
    return ::new (static_cast<void*>(result))
        watcom::WCValSortedVector<int>(local);
}

using SortedIdsFn = decltype(&GameSettings_SortedPlayerIdsOfType1);
S3RE_HOOK(0x00434cd0, GameSettings_SortedPlayerIdsOfType1, SortedIdsFn, Original_GameSettings_SortedPlayerIdsOfType1,
          GameSettings_SortedPlayerIdsOfType1);

}  // namespace s3re::game
