// What the economy agent does besides asking for buildings (re/computer_players.md "The economy agent").

#include "game/ai/ai_commands.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::int32_t kSpareBeds = 10;           // more free beds than this: a residence goes
constexpr std::int32_t kManySpareBeds = 30;       // more: a medium one
constexpr std::int32_t kVeryManySpareBeds = 100;  // more: a large one
constexpr std::uint32_t kStepsPerInterval = 14;
constexpr std::uint8_t kMostPromotions = 3;
constexpr std::uint8_t kPromotionKinds[] = {0x81, 0x82, 0x83};

enum class ResidenceSize { Small = 1, Medium = 2, Large = 3 };

void DestroyBuilding(std::uint32_t building) { AI_SendDestroyBuilding(&building, &g_aiPlayerNumber.get()); }

}  // namespace

S3RE_METHOD(0x0056a000, ai::EconomyAgent::DemolishSurplusResidence);
S3RE_METHOD(0x0056a0f0, ai::EconomyAgent::PromoteSoldiers);

// 0x56a000: Tears down one of a computer player's residences when there are many more beds than settlers: above 100
// free beds a large one (else the last medium one, else the last small one), above 30 a medium one (else the last small
// one), above 10 a small one. Residences with births pending don't count.
void ai::EconomyAgent::DemolishSurplusResidence() {
    const CGameData* world = g_aiWorld;
    const layout::Player& player = world->players[g_aiPlayerNumber];
    const auto spare = static_cast<std::int32_t>(player.population_limit - player.population);
    if (spare <= kSpareBeds) {
        return;
    }
    const ResidenceSize wanted = spare > kVeryManySpareBeds ? ResidenceSize::Large
                                 : spare > kManySpareBeds   ? ResidenceSize::Medium
                                                            : ResidenceSize::Small;
    std::uint32_t small = 0;
    std::uint32_t medium = 0;
    const std::uint32_t end = world->building_high_water + 1;
    bool found = false;  // the first residence of the wanted size ends the search
    for (std::uint32_t id = 1; id < end && !found; ++id) {
        const layout::Building& building = (&world->buildings[0])[id];
        if (building.owner != g_aiPlayerNumber || building.buildup != 0 || building.residence.births != 0) {
            continue;
        }
        switch (building.art) {
        case BuildingType::SmallResidence:
            small = id;
            found = wanted == ResidenceSize::Small;
            break;
        case BuildingType::MediumResidence:
            if (wanted >= ResidenceSize::Medium) {
                medium = id;
                found = wanted == ResidenceSize::Medium;
            }
            break;
        case BuildingType::LargeResidence:
            if (wanted == ResidenceSize::Large) {
                DestroyBuilding(id);
                return;
            }
            break;
        default: break;
        }
    }
    const std::uint32_t chosen = medium != 0 ? medium : small;
    if (chosen != 0) {
        DestroyBuilding(chosen);
    }
}

// 0x56a0f0: Lets a computer player promote its soldiers now and then (up to three times a game), once it has barracks
// and a small temple.
void ai::EconomyAgent::PromoteSoldiers() {
    ComputerPlayer* computer = g_aiPlayer;
    const std::uint32_t interval = g_aiPlayerSetup.get()->promotion_interval * kStepsPerInterval;
    if (static_cast<std::int32_t>(computer->steps) <= static_cast<std::int32_t>(interval) ||
        computer->promotions >= kMostPromotions || barracks == 0 || small_temples == 0) {
        return;
    }
    computer->steps = 0;
    g_aiPlayer.get()->promotions += 1;
    for (const std::uint8_t kind : kPromotionKinds) {
        AI_SendPromoteSoldiers(&g_aiPlayerNumber.get(), &kind);
    }
}

}  // namespace s3re::game
