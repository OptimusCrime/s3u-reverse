// What the T_ECONOMY_AGENT does besides asking for buildings (computer
// players; re/computer_players.md "The economy agent"). Both run from the
// agent's Run 0x567890 (thiscall on the agent, no arguments; EAX is not
// used).
//
//   0x0056a000 T_ECONOMY_AGENT::DemolishSurplusResidence(): with more than
//              10 free beds (Player::population_limit - population of
//              g_aiPlayerNumber in g_aiWorld, signed) a residence is torn
//              down (SendDestroyBuilding 0x58e5c0): above 100 free beds a
//              large one (the first found; else the last medium one, else
//              the last small one), above 30 a medium one (the first; else
//              the last small one), else a small one (the first). Only
//              finished residences of the player (owner byte) with no
//              births pending (BuildingResidenceBytes::births) count; the
//              building high-water mark is read once.
//   0x0056a0f0 T_ECONOMY_AGENT::PromoteSoldiers(): when the computer
//              player's step count (ComputerPlayer +0x764, signed) is above
//              14 times its setup's promotion interval (AiPlayerSetup
//              +0xc4), it has made fewer than 3 promotions (+0x768) and
//              the agent's area has barracks and a small temple: the step
//              count restarts, the promotion count goes up and
//              SendPromoteSoldiers 0x58e850 is sent for the kinds 0x81,
//              0x82, 0x83 (probably the three soldier kinds with bit 7
//              set; ExecuteCommands' PromoteSoldiers handler reads them).

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "hooks.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall AI_SendDestroyBuilding(const void* building, const void* player);  // ai/ai_commands.cpp
void __fastcall AI_SendPromoteSoldiers(const void* player, const void* kind);  // ai/ai_commands.cpp

namespace {

constexpr std::uintptr_t kSendDestroyBuilding = 0x0058e5c0;  // AI::SendDestroyBuilding (fastcall pointers)
constexpr std::uintptr_t kSendPromoteSoldiers = 0x0058e850;  // AI::SendPromoteSoldiers (fastcall pointers)

constexpr std::int32_t kSpareBeds = 10;        // more free beds than this: a residence goes
constexpr std::int32_t kManySpareBeds = 30;    // more: a medium one
constexpr std::int32_t kVeryManySpareBeds = 100;  // more: a large one
constexpr std::uint32_t kStepsPerInterval = 14;
constexpr std::uint8_t kMostPromotions = 3;
constexpr std::uint8_t kPromotionKinds[] = {0x81, 0x82, 0x83};

enum class ResidenceSize { Small = 1, Medium = 2, Large = 3 };

void DestroyBuilding(std::uint32_t building) {
    S3RE_CALL(kSendDestroyBuilding, AI_SendDestroyBuilding)(&building, &g_aiPlayerNumber.get());
}

}  // namespace

using AgentFn = void(__fastcall*)(EconomyAgent* self, void* edx);

void __fastcall T_ECONOMY_AGENT_DemolishSurplusResidence(EconomyAgent* self, void* edx);
void __fastcall T_ECONOMY_AGENT_PromoteSoldiers(EconomyAgent* self, void* edx);

S3RE_HOOK(0x0056a000, T_ECONOMY_AGENT_DemolishSurplusResidence, decltype(&T_ECONOMY_AGENT_DemolishSurplusResidence),
          Original_T_ECONOMY_AGENT_DemolishSurplusResidence, T_ECONOMY_AGENT_DemolishSurplusResidence);
S3RE_HOOK(0x0056a0f0, T_ECONOMY_AGENT_PromoteSoldiers, decltype(&T_ECONOMY_AGENT_PromoteSoldiers), Original_T_ECONOMY_AGENT_PromoteSoldiers,
          T_ECONOMY_AGENT_PromoteSoldiers);

// Purpose: Tears down one of a computer player's residences when there are
// many more beds than settlers (the larger the surplus, the larger the
// house).
void __fastcall T_ECONOMY_AGENT_DemolishSurplusResidence(EconomyAgent* /*self*/, void* /*edx*/) {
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
        default:
            break;
        }
    }
    const std::uint32_t chosen = medium != 0 ? medium : small;
    if (chosen != 0) {
        DestroyBuilding(chosen);
    }
}

// Purpose: Lets a computer player promote its soldiers now and then (up to
// three times a game), once it has barracks and a small temple.
void __fastcall T_ECONOMY_AGENT_PromoteSoldiers(EconomyAgent* self, void* /*edx*/) {
    ComputerPlayer* computer = g_aiPlayer;
    const std::uint32_t interval = g_aiPlayerSetup.get()->promotion_interval * kStepsPerInterval;
    if (static_cast<std::int32_t>(computer->steps) <= static_cast<std::int32_t>(interval) ||
        computer->promotions >= kMostPromotions || self->barracks == 0 || self->small_temples == 0) {
        return;
    }
    computer->steps = 0;
    g_aiPlayer.get()->promotions += 1;
    for (const std::uint8_t kind : kPromotionKinds) {
        S3RE_CALL(kSendPromoteSoldiers, AI_SendPromoteSoldiers)(&g_aiPlayerNumber.get(), &kind);
    }
}

}  // namespace s3re::game
