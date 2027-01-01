// The computer players' settler census (Rainer\Cevaland.cpp; re/computer_players.md "Census"): AI::RunMilitary calls it
// every so many steps; it counts the settlers of every player in slices.

#include "game/ai/ai_census_settlers.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

std::vector<std::uint32_t> g_aiCatapultVectors[20];
using layout::kPlayers;

namespace {

constexpr std::uint32_t kSlices = 8;
constexpr std::uint32_t kLastStep = 8;
constexpr std::uint32_t kSmallMap = 50;  // fewer settler slots (high-water mark + 1): counted at once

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
    for (std::vector<std::uint32_t>& catapults : g_aiCatapultVectors) {
        catapults.clear();
    }
    census->settlers_counted = 0;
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
        case SettlerType::Catapult: g_aiCatapultVectors[owner].push_back(id); break;
        default: ++census->other_settlers[owner]; break;
        }
    }
    ++census->all_settlers[g_aiMapWorld.get()->settlers[id].owner];
}

}  // namespace

std::uint32_t AI_Census_CountSettlers(AiAgentData* self);

S3RE_FUNCTION(0x0055b880, AI_Census_CountSettlers);

// 0x55b880: Counts the settlers of every player for the computer players (soldiers by kind, geologists, thieves,
// pioneers, catapults), one step of nine per call: step 0 clears the counts, steps 1..7 count a slice of an eighth of
// the settler array each, step 8 the rest and marks the counts as valid. A small map is counted in one go every time.
std::uint32_t AI_Census_CountSettlers(AiAgentData* self) {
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
            defined = false;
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

}  // namespace s3re::game
