// The economy agent's round of building conditions (Rainer\CompDoBuildHouseReq.cpp; re/computer_players.md "The economy
// agent"); the conditions themselves are in ai_economy_conditions.cpp.

#include "game/ai/ai_economy_conditions.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

using B = BuildingType;

using Condition = void (EconomyAgent::*)();

constexpr B kResidenceTypes[] = {B::SmallResidence, B::MediumResidence, B::LargeResidence};

bool TypeFree(B type) {
    const AiArea* data = g_aiPlayerData;
    return data->candidate_values[Value(type)] == 0 && data->type_blocked[Value(type)] == 0;
}

void Consider(EconomyAgent* agent, B type, Condition condition) {
    if (TypeFree(type)) {
        (agent->*condition)();
    }
}

// The order counts. (The residences' entry is checked separately: it needs all three types free.)
void ConsiderCommonBeforeResidences(EconomyAgent* agent) {
    Consider(agent, B::Woodcutter, &EconomyAgent::ConsiderWoodcutter);
    Consider(agent, B::Stonecutter, &EconomyAgent::ConsiderStonecutter);
    Consider(agent, B::Sawmill, &EconomyAgent::ConsiderSawmill);
    Consider(agent, B::Forester, &EconomyAgent::ConsiderForester);
}

void ConsiderCommonAfterResidences(EconomyAgent* agent) {
    Consider(agent, B::CoalMine, &EconomyAgent::ConsiderCoalMine);
    Consider(agent, B::IronMine, &EconomyAgent::ConsiderIronMine);
    Consider(agent, B::IronSmelter, &EconomyAgent::ConsiderIronSmelter);
    Consider(agent, B::Toolsmith, &EconomyAgent::ConsiderToolsmith);
    Consider(agent, B::Weaponsmith, &EconomyAgent::ConsiderWeaponsmith);
    Consider(agent, B::Fishery, &EconomyAgent::ConsiderFishery);
    Consider(agent, B::Farm, &EconomyAgent::ConsiderFarm);
    Consider(agent, B::Mill, &EconomyAgent::ConsiderMill);
    Consider(agent, B::Bakery, &EconomyAgent::ConsiderBakery);
    Consider(agent, B::Waterworks, &EconomyAgent::ConsiderWaterworks);
    Consider(agent, B::PigFarm, &EconomyAgent::ConsiderPigFarm);
    Consider(agent, B::Slaughterhouse, &EconomyAgent::ConsiderSlaughterhouse);
    Consider(agent, B::Barracks, &EconomyAgent::ConsiderBarracks);
    Consider(agent, B::GoldMine, &EconomyAgent::ConsiderGoldMine);
    Consider(agent, B::GoldSmelter, &EconomyAgent::ConsiderGoldSmelter);
    Consider(agent, B::Storehouse, &EconomyAgent::ConsiderStorehouse);
    Consider(agent, B::Hospital, &EconomyAgent::ConsiderHospital);
}

// The races' own buildings (jump table 0x56a830).
void ConsiderRoman(EconomyAgent* agent) {
    Consider(agent, B::CharcoalBurner, &EconomyAgent::ConsiderCharcoalBurner);
    Consider(agent, B::Vineyard, &EconomyAgent::ConsiderDrinkBuilding);
    Consider(agent, B::SmallTemple, &EconomyAgent::ConsiderSmallTemple);
    Consider(agent, B::LargeTemple, &EconomyAgent::ConsiderLargeTemple);
}

void ConsiderEgyptian(EconomyAgent* agent) {
    Consider(agent, B::GemMine, &EconomyAgent::ConsiderGemMine);
    Consider(agent, B::Brewery, &EconomyAgent::ConsiderDrinkBuilding);
    Consider(agent, B::Sphinx, &EconomyAgent::ConsiderSmallTemple);
    Consider(agent, B::Pyramid, &EconomyAgent::ConsiderLargeTemple);
}

void ConsiderAsian(EconomyAgent* agent) {
    Consider(agent, B::SulfurMine, &EconomyAgent::ConsiderSulfurMine);
    Consider(agent, B::PowderMaker, &EconomyAgent::ConsiderPowderMaker);
    Consider(agent, B::RiceFarm, &EconomyAgent::ConsiderRiceFarm);
    Consider(agent, B::Distillery, &EconomyAgent::ConsiderDrinkBuilding);
    Consider(agent, B::SmallPagoda, &EconomyAgent::ConsiderSmallTemple);
    Consider(agent, B::Pyramid, &EconomyAgent::ConsiderLargeTemple);
}

void ConsiderAmazon(EconomyAgent* agent) {
    Consider(agent, B::AmazonSulfurMine, &EconomyAgent::ConsiderSulfurMine);
    Consider(agent, B::Meadery, &EconomyAgent::ConsiderDrinkBuilding);
    Consider(agent, B::Apiary, &EconomyAgent::ConsiderApiary);
    Consider(agent, B::AmazonSmallTemple, &EconomyAgent::ConsiderSmallTemple);
    Consider(agent, B::AmazonLargeTemple, &EconomyAgent::ConsiderLargeTemple);
}

}  // namespace

S3RE_METHOD(0x0056a1a0, ai::EconomyAgent::ConsiderBuildings);

// 0x56a1a0: The economy agent's look at every building type its race can use: each type that isn't waiting (countdown)
// or blocked gets its condition, which may ask for that building.
void ai::EconomyAgent::ConsiderBuildings() {
    ConsiderCommonBeforeResidences(this);
    bool residencesFree = true;
    for (B type : kResidenceTypes) {
        residencesFree = residencesFree && TypeFree(type);
    }
    if (residencesFree) {
        ConsiderResidences();
    }
    ConsiderCommonAfterResidences(this);
    switch (static_cast<std::uint32_t>(race)) {
    case Value(Race::Roman): ConsiderRoman(this); break;
    case Value(Race::Egyptian): ConsiderEgyptian(this); break;
    case Value(Race::Asian): ConsiderAsian(this); break;
    case Value(Race::Amazon): ConsiderAmazon(this); break;
    default: break;
    }
}

}  // namespace s3re::game
