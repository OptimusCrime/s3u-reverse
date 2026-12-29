// The computer players' settler census (Rainer\Cevaland.cpp;
// re/computer_players.md "Census"): AI::RunMilitary 0x58f990 calls it
// every so many steps; it counts the settlers of every player in slices.
//
//   0x0055b880 AI::Census::CountSettlers() thiscall (on g_aiCensus): one
//              step of a nine-step state machine (g_aiCensusStep 0x7e06e0;
//              the slice cursor g_aiCensusCursor 0x7e0578; slice = (settler
//              high-water mark + 1) / 8, unsigned):
//              step 0 clears the counts (soldiers[20][9], other settlers,
//              pioneers, geologists, thieves, all settlers) and empties the
//              catapult vectors (g_aiCatapultVectors: end = begin), sets
//              settlers_counted (+0) to 0 and goes to step 1 (no counting);
//              step 1 counts settlers 1..slice, steps 2..7 the next slice
//              each, step 8 the rest up to the high-water mark, then sets
//              +2 and settlers_counted to 1 and goes back to step 0. A map
//              with a high-water mark below 49 is counted in one go every
//              time (clear, step 0, count all, +2 and +0 = 1). Counted are
//              settlers whose owner is below 20: by type into the soldier
//              kinds (Bowman1..3, Pikeman1..3, Swordsman1..3), geologists
//              (22), thieves (23), pioneers (40) or the other settlers; a
//              catapult (41) is appended to its owner's vector instead
//              (std::vector<u32>::insert at the end, MSVC 6: in place when
//              (capacity - end) >> 2, signed then unsigned, allows; else a
//              new block of size + max(size, 1) entries from operator new
//              0x61efb9, the old block freed with operator delete 0x61e4ef);
//              every counted settler also counts in all_settlers. A step
//              number above 8 (never written by the game) makes the
//              original count a range from uninitialized stack values; ours
//              counts nothing then (unless the small-map path applies,
//              which is defined). EAX is not used by the caller.
//   0x0055c020 AI::UninitializedFillPtrs(first, n, const u32* value)
//              stdcall, ret 0xc: stores *value into n dwords from `first`
//              (n unsigned, 0 does nothing: EAX = 0), skipping a store at
//              address 0 (the check is per element, so a null range writes
//              from address 4 on; std::uninitialized_fill_n). EAX = first +
//              4 * n.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

namespace {

constexpr std::uint32_t kSlices = 8;
constexpr std::uint32_t kLastStep = 8;
constexpr std::uint32_t kSmallMap = 50;             // fewer settler slots (high-water mark + 1): counted at once
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;

// The census soldier kind of a settler type (soldiers[owner][kind]), or -1.
int SoldierKind(SettlerType type) {
    switch (type) {
    case SettlerType::Bowman1: return 0;
    case SettlerType::Bowman2: return 1;
    case SettlerType::Bowman3: return 2;
    case SettlerType::Pikeman1: return 3;
    case SettlerType::Pikeman2: return 4;
    case SettlerType::Pikeman3: return 5;
    case SettlerType::Swordsman1: return 6;
    case SettlerType::Swordsman2: return 7;
    case SettlerType::Swordsman3: return 8;
    default: return -1;
    }
}

// 0x55b8ad..0x55b92e (and 0x55b9ba..0x55ba45): the counts cleared, the
// catapult vectors emptied.
void ClearCounts(AiAgentData* census) {
    std::memset(census->soldiers, 0, sizeof(census->soldiers));
    std::memset(census->other_settlers, 0, sizeof(census->other_settlers));
    std::memset(census->pioneers, 0, sizeof(census->pioneers));
    std::memset(census->geologists, 0, sizeof(census->geologists));
    std::memset(census->thieves, 0, sizeof(census->thieves));
    std::memset(census->all_settlers, 0, sizeof(census->all_settlers));
    for (AiCatapultVector& catapults : g_aiCatapultVectors.get()) {
        catapults.end = catapults.begin;  // erase(begin, end): nothing moves
    }
    census->settlers_counted = 0;
}

// 0x55bbac..0x55bd18: the vector's insert(end(), 1, settler).
void AppendCatapult(AiCatapultVector& vector, std::uint32_t settler) {
    std::uint32_t* const end = vector.end;
    const auto room = static_cast<std::uint32_t>(vector.capacity_end - end);
    if (room >= 1) {
        if (end != nullptr) {
            *end = settler;  // UninitializedFillPtrs 0x55c020
        }
        ++vector.end;
        return;
    }
    std::uint32_t* const begin = vector.begin;
    const auto size = [&]() {  // AI::PtrVector::size 0x55bfc0
        return vector.begin == nullptr ? 0u : static_cast<std::uint32_t>(vector.end - vector.begin);
    };
    std::uint32_t grow = 1;
    if (begin != nullptr) {
        const auto used = static_cast<std::uint32_t>(end - begin);
        if (used > 1) {
            grow = used;
        }
    }
    const auto capacity = static_cast<std::int32_t>(size() + grow);
    auto* const block = static_cast<std::uint32_t*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(
        static_cast<std::uint32_t>(capacity < 0 ? 0 : capacity) * sizeof(std::uint32_t)));
    std::uint32_t* out = block;
    for (const std::uint32_t* in = begin; in != end; ++in, ++out) {  // UninitializedCopyPtrs 0x55bff0
        if (out != nullptr) {
            *out = *in;
        }
    }
    if (out != nullptr) {
        *out = settler;
    }
    msvc6::GameOperatorDelete(begin);
    vector.capacity_end = block + capacity;
    const std::uint32_t oldSize = size();
    vector.begin = block;
    vector.end = block + oldSize + 1;
}

void CountSettler(AiAgentData* census, std::uint32_t id) {
    const layout::Settler& settler = g_aiMapWorld.get()->settlers[id];
    const std::uint8_t owner = settler.owner;
    if (owner >= kPlayers) {
        return;
    }
    const int kind = SoldierKind(settler.art);
    if (kind >= 0) {
        ++census->soldiers[owner][kind];
    } else {
        switch (settler.art) {
        case SettlerType::Geologist: ++census->geologists[owner]; break;
        case SettlerType::Thief: ++census->thieves[owner]; break;
        case SettlerType::Pioneer: ++census->pioneers[owner]; break;
        case SettlerType::Catapult: AppendCatapult(g_aiCatapultVectors.get()[owner], id); break;
        default: ++census->other_settlers[owner]; break;
        }
    }
    ++census->all_settlers[g_aiMapWorld.get()->settlers[id].owner];
}

}  // namespace

std::uint32_t __fastcall AI_Census_CountSettlers(AiAgentData* self, void* edx);
std::uint32_t* __stdcall AI_UninitializedFillPtrs(std::uint32_t* first, std::uint32_t n, const std::uint32_t* value);

using CountSettlersFn = decltype(&AI_Census_CountSettlers);
S3RE_HOOK(0x0055b880, AI_Census_CountSettlers, CountSettlersFn, Original_AI_Census_CountSettlers,
          AI_Census_CountSettlers);
using FillFn = decltype(&AI_UninitializedFillPtrs);
S3RE_HOOK(0x0055c020, AI_UninitializedFillPtrs, FillFn, Original_AI_UninitializedFillPtrs, AI_UninitializedFillPtrs);

// Purpose: Counts the settlers of every player for the computer players
// (soldiers by kind, geologists, thieves, pioneers, catapults), a slice of
// the settler array per call.
std::uint32_t __fastcall AI_Census_CountSettlers(AiAgentData* self, void* /*edx*/) {
    const std::uint32_t slice = (g_aiMapWorld.get()->settler_high_water + 1) >> 3;
    std::uint32_t& step = g_aiCensusStep.get();
    std::uint32_t& cursor = g_aiCensusCursor.get();
    std::int32_t first = 0;
    std::int32_t end = 0;
    bool defined = true;
    switch (step) {
    case 0:
        ClearCounts(self);
        ++step;
        return 0;
    case 1:
        cursor = slice + 1;
        step = 2;
        first = 1;
        end = static_cast<std::int32_t>(cursor);
        break;
    case kLastStep:
        step = 0;
        first = static_cast<std::int32_t>(cursor + 1);
        end = static_cast<std::int32_t>(g_aiMapWorld.get()->settler_high_water + 1);
        self->unk002 = 1;
        self->settlers_counted = 1;
        break;
    default:
        if (step < kLastStep) {  // steps 2..7
            ++step;
            first = static_cast<std::int32_t>(cursor + 1);
            cursor = slice + cursor + 1;
            end = static_cast<std::int32_t>(cursor);
        } else {
            defined = false;  // the original's range is uninitialized stack (see the header)
        }
        break;
    }
    static_assert(kSlices == 8);
    if (g_aiMapWorld.get()->settler_high_water + 1 < kSmallMap) {
        step = 0;
        ClearCounts(self);
        first = 1;
        self->unk002 = 1;
        end = static_cast<std::int32_t>(g_aiMapWorld.get()->settler_high_water + 1);
        self->settlers_counted = 1;
        defined = true;
    }
    if (!defined) {
        return 0;
    }
    for (std::int32_t id = first; id < end; ++id) {
        CountSettler(self, static_cast<std::uint32_t>(id));
    }
    return 0;
}

// Purpose: std::uninitialized_fill_n for 4-byte elements, used by the
// computer players' vector code.
std::uint32_t* __stdcall AI_UninitializedFillPtrs(std::uint32_t* first, std::uint32_t n, const std::uint32_t* value) {
    if (n == 0) {
        return nullptr;  // EAX = n
    }
    // The null check is made per element on the advancing address (so only
    // the first store of a null range is skipped, like the original).
    std::uint32_t* at = first;
    for (std::uint32_t k = 0; k < n; ++k, ++at) {
        if (at != nullptr) {
            *at = *value;
        }
    }
    return at;
}

}  // namespace s3re::game
