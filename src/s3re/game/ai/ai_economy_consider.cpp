// The T_ECONOMY_AGENT's round of building conditions (Rainer\
// CompDoBuildHouseReq.cpp; re/computer_players.md "The economy agent"; the
// conditions themselves are in ai_economy_conditions.cpp).
//
//   0x0056a1a0 T_ECONOMY_AGENT::ConsiderBuildings() thiscall: for each
//              entry of a fixed list (kCommonConditions, then the list of
//              the agent's race, +8; a race above 3, compared unsigned,
//              has none) calls the entry's condition (thiscall on the
//              agent, no arguments) unless one of its building types has a
//              running countdown (g_aiPlayerData->value.candidate_values[type]
//              != 0) or is blocked (type_blocked[type] != 0); the
//              residences' entry needs all three types (26, 27, 28) free.
//              g_aiPlayerData is re-read after every call. Some entries
//              call NoOp 0x59f200 (types without a condition: the donkey
//              farm, marketplace, shipyard, harbour, the war workshops,
//              the Asian / Amazon / Egyptian temples' second slots, ...).
//              EAX: left over (Run 0x567890 doesn't use it).

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here.
void __fastcall T_ECONOMY_AGENT_ConsiderLargeTemple(ai::EconomyAgent* agent, void* edx);  // ai/ai_economy_conditions.cpp
void __fastcall T_ECONOMY_AGENT_ConsiderResidences(ai::EconomyAgent* agent, void*);  // ai/ai_economy_conditions.cpp
void __cdecl NoOp();  // ai/ai_constant_slots.cpp
void __fastcall T_ECONOMY_AGENT_ConsiderWoodcutter(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderStonecutter(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderSawmill(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderForester(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderCoalMine(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderIronMine(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderIronSmelter(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderToolsmith(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderWeaponsmith(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderFishery(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderFarm(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderMill(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderBakery(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderWaterworks(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderPigFarm(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderSlaughterhouse(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderBarracks(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderGoldMine(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderGoldSmelter(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderStorehouse(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderHospital(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderCharcoalBurner(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderDrinkBuilding(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderSmallTemple(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderLargeTemple(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderGemMine(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderSulfurMine(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderPowderMaker(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderRiceFarm(ai::EconomyAgent* agent, void*);
void __fastcall T_ECONOMY_AGENT_ConsiderApiary(ai::EconomyAgent* agent, void*);

namespace {

using B = BuildingType;

// The types without a condition: the original calls the shared empty function.
void __fastcall NoCondition(EconomyAgent* /*agent*/, void* /*edx*/) {}
S3RE_FOLDED(0x0059f200, NoOp, NoCondition);

using ConditionFn = decltype(&T_ECONOMY_AGENT_ConsiderResidences);

constexpr B kResidenceTypes[] = {B::SmallResidence, B::MediumResidence, B::LargeResidence};

bool TypeFree(B type) {
    const AiAreaNode* data = g_aiPlayerData;
    return data->value.candidate_values[Value(type)] == 0 && data->value.type_blocked[Value(type)] == 0;
}

void Consider(EconomyAgent* agent, B type, ConditionFn condition) {
    if (TypeFree(type)) {
        condition(agent, nullptr);
    }
}

// 0x56a1a8..0x56a510, in the original's order (the residences' entry
// 0x56a228 is checked separately: it needs all three types free).
void ConsiderCommonBeforeResidences(EconomyAgent* agent) {
    Consider(agent, B::Woodcutter, &T_ECONOMY_AGENT_ConsiderWoodcutter);
    Consider(agent, B::Stonecutter, &T_ECONOMY_AGENT_ConsiderStonecutter);
    Consider(agent, B::Sawmill, &T_ECONOMY_AGENT_ConsiderSawmill);
    Consider(agent, B::Forester, &T_ECONOMY_AGENT_ConsiderForester);
}

void ConsiderCommonAfterResidences(EconomyAgent* agent) {
    Consider(agent, B::CoalMine, &T_ECONOMY_AGENT_ConsiderCoalMine);
    Consider(agent, B::IronMine, &T_ECONOMY_AGENT_ConsiderIronMine);
    Consider(agent, B::IronSmelter, &T_ECONOMY_AGENT_ConsiderIronSmelter);
    Consider(agent, B::Toolsmith, &T_ECONOMY_AGENT_ConsiderToolsmith);
    Consider(agent, B::Weaponsmith, &T_ECONOMY_AGENT_ConsiderWeaponsmith);
    Consider(agent, B::Fishery, &T_ECONOMY_AGENT_ConsiderFishery);
    Consider(agent, B::Farm, &T_ECONOMY_AGENT_ConsiderFarm);
    Consider(agent, B::Mill, &T_ECONOMY_AGENT_ConsiderMill);
    Consider(agent, B::Bakery, &T_ECONOMY_AGENT_ConsiderBakery);
    Consider(agent, B::Waterworks, &T_ECONOMY_AGENT_ConsiderWaterworks);
    Consider(agent, B::PigFarm, &T_ECONOMY_AGENT_ConsiderPigFarm);
    Consider(agent, B::Slaughterhouse, &T_ECONOMY_AGENT_ConsiderSlaughterhouse);
    Consider(agent, B::DonkeyFarm, &NoCondition);
    Consider(agent, B::Barracks, &T_ECONOMY_AGENT_ConsiderBarracks);
    Consider(agent, B::GoldMine, &T_ECONOMY_AGENT_ConsiderGoldMine);
    Consider(agent, B::GoldSmelter, &T_ECONOMY_AGENT_ConsiderGoldSmelter);
    Consider(agent, B::Storehouse, &T_ECONOMY_AGENT_ConsiderStorehouse);
    Consider(agent, B::Hospital, &T_ECONOMY_AGENT_ConsiderHospital);
    Consider(agent, B::Harbour, &NoCondition);
    Consider(agent, B::Shipyard, &NoCondition);
    Consider(agent, B::Marketplace, &NoCondition);
}

// The races' own buildings (jump table 0x56a830).
void ConsiderRoman(EconomyAgent* agent) {
    Consider(agent, B::CharcoalBurner, &T_ECONOMY_AGENT_ConsiderCharcoalBurner);
    Consider(agent, B::Vineyard, &T_ECONOMY_AGENT_ConsiderDrinkBuilding);
    Consider(agent, B::SmallTemple, &T_ECONOMY_AGENT_ConsiderSmallTemple);
    Consider(agent, B::LargeTemple, &T_ECONOMY_AGENT_ConsiderLargeTemple);
    Consider(agent, B::CatapultWorkshop, &NoCondition);
}

void ConsiderEgyptian(EconomyAgent* agent) {
    Consider(agent, B::GemMine, &T_ECONOMY_AGENT_ConsiderGemMine);
    Consider(agent, B::Brewery, &T_ECONOMY_AGENT_ConsiderDrinkBuilding);
    Consider(agent, B::Sphinx, &T_ECONOMY_AGENT_ConsiderSmallTemple);
    Consider(agent, B::Pyramid, &T_ECONOMY_AGENT_ConsiderLargeTemple);
    Consider(agent, B::BallistaWorkshop, &NoCondition);
}

void ConsiderAsian(EconomyAgent* agent) {
    Consider(agent, B::SulfurMine, &T_ECONOMY_AGENT_ConsiderSulfurMine);
    Consider(agent, B::PowderMaker, &T_ECONOMY_AGENT_ConsiderPowderMaker);
    Consider(agent, B::RiceFarm, &T_ECONOMY_AGENT_ConsiderRiceFarm);
    Consider(agent, B::Distillery, &T_ECONOMY_AGENT_ConsiderDrinkBuilding);
    Consider(agent, B::SmallPagoda, &T_ECONOMY_AGENT_ConsiderSmallTemple);
    Consider(agent, B::Pyramid, &T_ECONOMY_AGENT_ConsiderLargeTemple);
    Consider(agent, B::CannonWorkshop, &NoCondition);
}

void ConsiderAmazon(EconomyAgent* agent) {
    Consider(agent, B::AmazonSulfurMine, &T_ECONOMY_AGENT_ConsiderSulfurMine);
    Consider(agent, B::Meadery, &T_ECONOMY_AGENT_ConsiderDrinkBuilding);
    Consider(agent, B::Laboratory, &NoCondition);
    Consider(agent, B::Apiary, &T_ECONOMY_AGENT_ConsiderApiary);
    Consider(agent, B::AmazonSmallTemple, &T_ECONOMY_AGENT_ConsiderSmallTemple);
    Consider(agent, B::AmazonLargeTemple, &T_ECONOMY_AGENT_ConsiderLargeTemple);
    Consider(agent, B::LargeGong, &NoCondition);
}

}  // namespace

void __fastcall T_ECONOMY_AGENT_ConsiderBuildings(EconomyAgent* self, void* edx);

using ConsiderBuildingsFn = decltype(&T_ECONOMY_AGENT_ConsiderBuildings);
S3RE_HOOK(0x0056a1a0, T_ECONOMY_AGENT_ConsiderBuildings, ConsiderBuildingsFn,
          Original_T_ECONOMY_AGENT_ConsiderBuildings, T_ECONOMY_AGENT_ConsiderBuildings);

// Purpose: The economy agent's look at every building type its race can
// use: each type that isn't waiting (countdown) or blocked gets its
// condition, which may ask for that building.
void __fastcall T_ECONOMY_AGENT_ConsiderBuildings(EconomyAgent* self, void* /*edx*/) {
    ConsiderCommonBeforeResidences(self);
    bool residencesFree = true;
    for (B type : kResidenceTypes) {
        residencesFree = residencesFree && TypeFree(type);
    }
    if (residencesFree) {
        T_ECONOMY_AGENT_ConsiderResidences(self, nullptr);
    }
    ConsiderCommonAfterResidences(self);
    switch (static_cast<std::uint32_t>(self->race)) {
    case Value(Race::Roman): ConsiderRoman(self); break;
    case Value(Race::Egyptian): ConsiderEgyptian(self); break;
    case Value(Race::Asian): ConsiderAsian(self); break;
    case Value(Race::Amazon): ConsiderAmazon(self); break;
    default: break;
    }
}

}  // namespace s3re::game
