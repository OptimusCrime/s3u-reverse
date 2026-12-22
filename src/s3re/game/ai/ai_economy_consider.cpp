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
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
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

// The conditions (thiscall on the agent), by their S3.EXE addresses.
constexpr std::uintptr_t kWoodcutter = 0x00567e00;
constexpr std::uintptr_t kStonecutter = 0x00568420;
constexpr std::uintptr_t kSawmill = 0x00568250;
constexpr std::uintptr_t kForester = 0x005682b0;
constexpr std::uintptr_t kResidences = 0x00568890;
constexpr std::uintptr_t kCoalMine = 0x00568bc0;
constexpr std::uintptr_t kIronMine = 0x00568d80;
constexpr std::uintptr_t kIronSmelter = 0x00568f40;
constexpr std::uintptr_t kToolsmith = 0x00569160;
constexpr std::uintptr_t kWeaponsmith = 0x005691b0;
constexpr std::uintptr_t kFishery = 0x005693c0;
constexpr std::uintptr_t kFarm = 0x00569430;
constexpr std::uintptr_t kMill = 0x00569490;
constexpr std::uintptr_t kBakery = 0x005694f0;
constexpr std::uintptr_t kWaterworks = 0x005695e0;
constexpr std::uintptr_t kPigFarm = 0x00569520;
constexpr std::uintptr_t kSlaughterhouse = 0x00569590;
constexpr std::uintptr_t kBarracks = 0x00569640;
constexpr std::uintptr_t kGoldMine = 0x005696d0;
constexpr std::uintptr_t kGoldSmelter = 0x00569860;
constexpr std::uintptr_t kStorehouse = 0x00569900;
constexpr std::uintptr_t kHospital = 0x005699d0;
constexpr std::uintptr_t kCharcoalBurner = 0x00569b00;
constexpr std::uintptr_t kDrinkBuilding = 0x00569d20;
constexpr std::uintptr_t kSmallTemple = 0x00569b30;
constexpr std::uintptr_t kLargeTemple = 0x00569c00;
constexpr std::uintptr_t kGemMine = 0x00569a00;
constexpr std::uintptr_t kSulfurMine = 0x00569a30;
constexpr std::uintptr_t kPowderMaker = 0x00569aa0;
constexpr std::uintptr_t kRiceFarm = 0x00569330;
constexpr std::uintptr_t kApiary = 0x00569c90;
constexpr std::uintptr_t kNoOp = 0x0059f200;  // types without a condition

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
    Consider(agent, B::Woodcutter, S3RE_CALL(kWoodcutter, T_ECONOMY_AGENT_ConsiderWoodcutter));
    Consider(agent, B::Stonecutter, S3RE_CALL(kStonecutter, T_ECONOMY_AGENT_ConsiderStonecutter));
    Consider(agent, B::Sawmill, S3RE_CALL(kSawmill, T_ECONOMY_AGENT_ConsiderSawmill));
    Consider(agent, B::Forester, S3RE_CALL(kForester, T_ECONOMY_AGENT_ConsiderForester));
}

void ConsiderCommonAfterResidences(EconomyAgent* agent) {
    Consider(agent, B::CoalMine, S3RE_CALL(kCoalMine, T_ECONOMY_AGENT_ConsiderCoalMine));
    Consider(agent, B::IronMine, S3RE_CALL(kIronMine, T_ECONOMY_AGENT_ConsiderIronMine));
    Consider(agent, B::IronSmelter, S3RE_CALL(kIronSmelter, T_ECONOMY_AGENT_ConsiderIronSmelter));
    Consider(agent, B::Toolsmith, S3RE_CALL(kToolsmith, T_ECONOMY_AGENT_ConsiderToolsmith));
    Consider(agent, B::Weaponsmith, S3RE_CALL(kWeaponsmith, T_ECONOMY_AGENT_ConsiderWeaponsmith));
    Consider(agent, B::Fishery, S3RE_CALL(kFishery, T_ECONOMY_AGENT_ConsiderFishery));
    Consider(agent, B::Farm, S3RE_CALL(kFarm, T_ECONOMY_AGENT_ConsiderFarm));
    Consider(agent, B::Mill, S3RE_CALL(kMill, T_ECONOMY_AGENT_ConsiderMill));
    Consider(agent, B::Bakery, S3RE_CALL(kBakery, T_ECONOMY_AGENT_ConsiderBakery));
    Consider(agent, B::Waterworks, S3RE_CALL(kWaterworks, T_ECONOMY_AGENT_ConsiderWaterworks));
    Consider(agent, B::PigFarm, S3RE_CALL(kPigFarm, T_ECONOMY_AGENT_ConsiderPigFarm));
    Consider(agent, B::Slaughterhouse, S3RE_CALL(kSlaughterhouse, T_ECONOMY_AGENT_ConsiderSlaughterhouse));
    Consider(agent, B::DonkeyFarm, S3RE_CALL(kNoOp, NoCondition));
    Consider(agent, B::Barracks, S3RE_CALL(kBarracks, T_ECONOMY_AGENT_ConsiderBarracks));
    Consider(agent, B::GoldMine, S3RE_CALL(kGoldMine, T_ECONOMY_AGENT_ConsiderGoldMine));
    Consider(agent, B::GoldSmelter, S3RE_CALL(kGoldSmelter, T_ECONOMY_AGENT_ConsiderGoldSmelter));
    Consider(agent, B::Storehouse, S3RE_CALL(kStorehouse, T_ECONOMY_AGENT_ConsiderStorehouse));
    Consider(agent, B::Hospital, S3RE_CALL(kHospital, T_ECONOMY_AGENT_ConsiderHospital));
    Consider(agent, B::Harbour, S3RE_CALL(kNoOp, NoCondition));
    Consider(agent, B::Shipyard, S3RE_CALL(kNoOp, NoCondition));
    Consider(agent, B::Marketplace, S3RE_CALL(kNoOp, NoCondition));
}

// The races' own buildings (jump table 0x56a830).
void ConsiderRoman(EconomyAgent* agent) {
    Consider(agent, B::CharcoalBurner, S3RE_CALL(kCharcoalBurner, T_ECONOMY_AGENT_ConsiderCharcoalBurner));
    Consider(agent, B::Vineyard, S3RE_CALL(kDrinkBuilding, T_ECONOMY_AGENT_ConsiderDrinkBuilding));
    Consider(agent, B::SmallTemple, S3RE_CALL(kSmallTemple, T_ECONOMY_AGENT_ConsiderSmallTemple));
    Consider(agent, B::LargeTemple, S3RE_CALL(kLargeTemple, T_ECONOMY_AGENT_ConsiderLargeTemple));
    Consider(agent, B::CatapultWorkshop, S3RE_CALL(kNoOp, NoCondition));
}

void ConsiderEgyptian(EconomyAgent* agent) {
    Consider(agent, B::GemMine, S3RE_CALL(kGemMine, T_ECONOMY_AGENT_ConsiderGemMine));
    Consider(agent, B::Brewery, S3RE_CALL(kDrinkBuilding, T_ECONOMY_AGENT_ConsiderDrinkBuilding));
    Consider(agent, B::Sphinx, S3RE_CALL(kSmallTemple, T_ECONOMY_AGENT_ConsiderSmallTemple));
    Consider(agent, B::Pyramid, S3RE_CALL(kLargeTemple, T_ECONOMY_AGENT_ConsiderLargeTemple));
    Consider(agent, B::BallistaWorkshop, S3RE_CALL(kNoOp, NoCondition));
}

void ConsiderAsian(EconomyAgent* agent) {
    Consider(agent, B::SulfurMine, S3RE_CALL(kSulfurMine, T_ECONOMY_AGENT_ConsiderSulfurMine));
    Consider(agent, B::PowderMaker, S3RE_CALL(kPowderMaker, T_ECONOMY_AGENT_ConsiderPowderMaker));
    Consider(agent, B::RiceFarm, S3RE_CALL(kRiceFarm, T_ECONOMY_AGENT_ConsiderRiceFarm));
    Consider(agent, B::Distillery, S3RE_CALL(kDrinkBuilding, T_ECONOMY_AGENT_ConsiderDrinkBuilding));
    Consider(agent, B::SmallPagoda, S3RE_CALL(kSmallTemple, T_ECONOMY_AGENT_ConsiderSmallTemple));
    Consider(agent, B::Pyramid, S3RE_CALL(kLargeTemple, T_ECONOMY_AGENT_ConsiderLargeTemple));
    Consider(agent, B::CannonWorkshop, S3RE_CALL(kNoOp, NoCondition));
}

void ConsiderAmazon(EconomyAgent* agent) {
    Consider(agent, B::AmazonSulfurMine, S3RE_CALL(kSulfurMine, T_ECONOMY_AGENT_ConsiderSulfurMine));
    Consider(agent, B::Meadery, S3RE_CALL(kDrinkBuilding, T_ECONOMY_AGENT_ConsiderDrinkBuilding));
    Consider(agent, B::Laboratory, S3RE_CALL(kNoOp, NoCondition));
    Consider(agent, B::Apiary, S3RE_CALL(kApiary, T_ECONOMY_AGENT_ConsiderApiary));
    Consider(agent, B::AmazonSmallTemple, S3RE_CALL(kSmallTemple, T_ECONOMY_AGENT_ConsiderSmallTemple));
    Consider(agent, B::AmazonLargeTemple, S3RE_CALL(kLargeTemple, T_ECONOMY_AGENT_ConsiderLargeTemple));
    Consider(agent, B::LargeGong, S3RE_CALL(kNoOp, NoCondition));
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
        S3RE_CALL(kResidences, T_ECONOMY_AGENT_ConsiderResidences)(self, nullptr);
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Every condition is replaced by a recorder (ScopedJump; NoOp runs: a bare
// `ret`, too short to patch); g_aiPlayerData is a buffer with random
// countdowns (mostly 0) and blocked flags; the race 0..3, sometimes
// another value. A condition sometimes changes a later type's countdown
// (as a real one restarts its own), and sometimes g_aiPlayerData itself,
// so the re-reads matter. Compared: the calls in order, the data.

namespace {

std::vector<std::uintptr_t>* g_considered = nullptr;
AiAreaNode* g_otherData = nullptr;
std::uint32_t g_effect = 0;

template <std::uintptr_t Address>
void __fastcall RecordCondition(EconomyAgent*, void*) {
    g_considered->push_back(Address);
    g_effect = g_effect * 1103515245u + 12345u;
    if ((g_effect >> 16) % 9 == 0) {
        g_aiPlayerData.get()->value.candidate_values[(g_effect >> 8) % kBuildingTypeCount] = 1;
    } else if ((g_effect >> 16) % 23 == 0) {
        g_aiPlayerData = g_otherData;
    }
}

struct Stubs {
    template <std::uintptr_t... A>
    struct List {
        test::ScopedJump jumps[sizeof...(A)] = {test::ScopedJump(A, reinterpret_cast<void*>(&RecordCondition<A>))...};
    };
    List<kWoodcutter, kStonecutter, kSawmill, kForester, kResidences, kCoalMine, kIronMine, kIronSmelter, kToolsmith,
         kWeaponsmith, kFishery, kFarm, kMill, kBakery, kWaterworks, kPigFarm, kSlaughterhouse, kBarracks, kGoldMine,
         kGoldSmelter, kStorehouse, kHospital, kCharcoalBurner, kDrinkBuilding, kSmallTemple, kLargeTemple, kGemMine,
         kSulfurMine, kPowderMaker, kRiceFarm, kApiary>
        list;
};

void CompareConsider(test::Context& ctx, ConsiderBuildingsFn ours, int cases) {
    AiAreaNode* const savedData = g_aiPlayerData;
    Stubs stubs;
    std::vector<std::uint8_t> start(sizeof(AiAreaNode)), other(sizeof(AiAreaNode));
    std::vector<std::uint8_t> data[2], others[2];
    msvc6::ObjectBytes<EconomyAgent> agent{};
    int calls = 0;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        rng.Fill(other.data(), other.size());
        for (std::vector<std::uint8_t>* bytes : {&start, &other}) {
            auto* d = reinterpret_cast<AiAreaNode*>(bytes->data());
            const std::uint32_t busy = rng.Below(4);
            for (std::uint32_t t = 0; t < kBuildingTypeCount; ++t) {
                d->value.candidate_values[t] = static_cast<std::uint16_t>(rng.Below(8) < busy ? rng.Next32() : 0);
                d->value.type_blocked[t] = static_cast<std::uint8_t>(rng.Below(8) < busy ? rng.Next32() : 0);
            }
        }
        agent->race = static_cast<std::int32_t>(rng.Chance(1, 10) ? rng.Next32() : rng.Below(4));
        const std::uint32_t effect = rng.Next32();
        std::vector<std::uintptr_t> considered[2];
        const ConsiderBuildingsFn fns[2] = {Original_T_ECONOMY_AGENT_ConsiderBuildings, ours};
        for (int side = 0; side < 2; ++side) {
            data[side] = start;
            others[side] = other;
            g_aiPlayerData = reinterpret_cast<AiAreaNode*>(data[side].data());
            g_otherData = reinterpret_cast<AiAreaNode*>(others[side].data());
            g_considered = &considered[side];
            g_effect = effect;
            fns[side](agent.get(), nullptr);
        }
        calls += static_cast<int>(considered[0].size());
        bool same = S3RE_EXPECT(considered[0] == considered[1]);
        same &= S3RE_EXPECT(data[0] == data[1]);
        same &= S3RE_EXPECT(others[0] == others[1]);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, race %d: %u / %u calls", i, agent->race,
                     static_cast<unsigned>(considered[0].size()), static_cast<unsigned>(considered[1].size()));
        }
    }
    g_aiPlayerData = savedData;
    S3RE_EXPECT(calls > cases * 5);
}

void __fastcall WrongConsider(EconomyAgent* self, void* edx) {
    // Wrong: the Asians' second temple slot is the small pagoda's.
    if (self->race == Value(Race::Asian) && TypeFree(B::SmallPagoda) && !TypeFree(B::Pyramid)) {
        S3RE_CALL(kLargeTemple, T_ECONOMY_AGENT_ConsiderLargeTemple)(self, nullptr);
    }
    T_ECONOMY_AGENT_ConsiderBuildings(self, edx);
}

}  // namespace

S3RE_TEST(AiConsiderBuildings_MatchOriginal) {
    CompareConsider(ctx, &T_ECONOMY_AGENT_ConsiderBuildings, 3000);
}

S3RE_TEST(AiConsiderBuildings_ComparisonDetectsWrongImplementation) {
    test::Context quiet(ctx.name(), 1, /*quiet=*/true);
    CompareConsider(quiet, &WrongConsider, 1000);
    S3RE_EXPECT(quiet.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
