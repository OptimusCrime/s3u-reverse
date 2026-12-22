// The T_ECONOMY_AGENT's round of building conditions (Rainer\
// CompDoBuildHouseReq.cpp; re/computer_players.md "The economy agent"; the
// conditions themselves are in ai_economy_conditions.cpp).
//
//   0x0056a1a0 T_ECONOMY_AGENT::ConsiderBuildings() thiscall: for each
//              entry of a fixed list (kCommonConditions, then the list of
//              the agent's race, +8; a race above 3, compared unsigned,
//              has none) calls the entry's condition (thiscall on the
//              agent, no arguments) unless one of its building types has a
//              running countdown (g_aiPlayerData->candidate_values[type]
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

namespace {

using B = BuildingType;

// The conditions (thiscall on the agent), by their S3.EXE addresses.
S3RE_CODE_CONSTANT std::uintptr_t kWoodcutter = S3RE_CODE(0x00567e00, T_ECONOMY_AGENT_ConsiderWoodcutter);
S3RE_CODE_CONSTANT std::uintptr_t kStonecutter = S3RE_CODE(0x00568420, T_ECONOMY_AGENT_ConsiderStonecutter);
S3RE_CODE_CONSTANT std::uintptr_t kSawmill = S3RE_CODE(0x00568250, T_ECONOMY_AGENT_ConsiderSawmill);
S3RE_CODE_CONSTANT std::uintptr_t kForester = S3RE_CODE(0x005682b0, T_ECONOMY_AGENT_ConsiderForester);
constexpr std::uintptr_t kResidences = 0x00568890;
S3RE_CODE_CONSTANT std::uintptr_t kCoalMine = S3RE_CODE(0x00568bc0, T_ECONOMY_AGENT_ConsiderCoalMine);
S3RE_CODE_CONSTANT std::uintptr_t kIronMine = S3RE_CODE(0x00568d80, T_ECONOMY_AGENT_ConsiderIronMine);
S3RE_CODE_CONSTANT std::uintptr_t kIronSmelter = S3RE_CODE(0x00568f40, T_ECONOMY_AGENT_ConsiderIronSmelter);
S3RE_CODE_CONSTANT std::uintptr_t kToolsmith = S3RE_CODE(0x00569160, T_ECONOMY_AGENT_ConsiderToolsmith);
S3RE_CODE_CONSTANT std::uintptr_t kWeaponsmith = S3RE_CODE(0x005691b0, T_ECONOMY_AGENT_ConsiderWeaponsmith);
S3RE_CODE_CONSTANT std::uintptr_t kFishery = S3RE_CODE(0x005693c0, T_ECONOMY_AGENT_ConsiderFishery);
S3RE_CODE_CONSTANT std::uintptr_t kFarm = S3RE_CODE(0x00569430, T_ECONOMY_AGENT_ConsiderFarm);
S3RE_CODE_CONSTANT std::uintptr_t kMill = S3RE_CODE(0x00569490, T_ECONOMY_AGENT_ConsiderMill);
S3RE_CODE_CONSTANT std::uintptr_t kBakery = S3RE_CODE(0x005694f0, T_ECONOMY_AGENT_ConsiderBakery);
S3RE_CODE_CONSTANT std::uintptr_t kWaterworks = S3RE_CODE(0x005695e0, T_ECONOMY_AGENT_ConsiderWaterworks);
S3RE_CODE_CONSTANT std::uintptr_t kPigFarm = S3RE_CODE(0x00569520, T_ECONOMY_AGENT_ConsiderPigFarm);
S3RE_CODE_CONSTANT std::uintptr_t kSlaughterhouse = S3RE_CODE(0x00569590, T_ECONOMY_AGENT_ConsiderSlaughterhouse);
S3RE_CODE_CONSTANT std::uintptr_t kBarracks = S3RE_CODE(0x00569640, T_ECONOMY_AGENT_ConsiderBarracks);
S3RE_CODE_CONSTANT std::uintptr_t kGoldMine = S3RE_CODE(0x005696d0, T_ECONOMY_AGENT_ConsiderGoldMine);
S3RE_CODE_CONSTANT std::uintptr_t kGoldSmelter = S3RE_CODE(0x00569860, T_ECONOMY_AGENT_ConsiderGoldSmelter);
S3RE_CODE_CONSTANT std::uintptr_t kStorehouse = S3RE_CODE(0x00569900, T_ECONOMY_AGENT_ConsiderStorehouse);
S3RE_CODE_CONSTANT std::uintptr_t kHospital = S3RE_CODE(0x005699d0, T_ECONOMY_AGENT_ConsiderHospital);
S3RE_CODE_CONSTANT std::uintptr_t kCharcoalBurner = S3RE_CODE(0x00569b00, T_ECONOMY_AGENT_ConsiderCharcoalBurner);
S3RE_CODE_CONSTANT std::uintptr_t kDrinkBuilding = S3RE_CODE(0x00569d20, T_ECONOMY_AGENT_ConsiderDrinkBuilding);
S3RE_CODE_CONSTANT std::uintptr_t kSmallTemple = S3RE_CODE(0x00569b30, T_ECONOMY_AGENT_ConsiderSmallTemple);
S3RE_CODE_CONSTANT std::uintptr_t kLargeTemple = S3RE_CODE(0x00569c00, T_ECONOMY_AGENT_ConsiderLargeTemple);
S3RE_CODE_CONSTANT std::uintptr_t kGemMine = S3RE_CODE(0x00569a00, T_ECONOMY_AGENT_ConsiderGemMine);
S3RE_CODE_CONSTANT std::uintptr_t kSulfurMine = S3RE_CODE(0x00569a30, T_ECONOMY_AGENT_ConsiderSulfurMine);
S3RE_CODE_CONSTANT std::uintptr_t kPowderMaker = S3RE_CODE(0x00569aa0, T_ECONOMY_AGENT_ConsiderPowderMaker);
S3RE_CODE_CONSTANT std::uintptr_t kRiceFarm = S3RE_CODE(0x00569330, T_ECONOMY_AGENT_ConsiderRiceFarm);
S3RE_CODE_CONSTANT std::uintptr_t kApiary = S3RE_CODE(0x00569c90, T_ECONOMY_AGENT_ConsiderApiary);
S3RE_CODE_CONSTANT std::uintptr_t kNoOp = S3RE_CODE(0x0059f200, NoOp);  // types without a condition

struct Condition {
    B type;
    std::uintptr_t function;
};

// 0x56a1a8..0x56a510, in the original's order (the residences' entry
// 0x56a228 is checked separately: it needs all three types free).
S3RE_CODE_CONSTANT Condition kCommonBefore[] = {
    {B::Woodcutter, kWoodcutter}, {B::Stonecutter, kStonecutter}, {B::Sawmill, kSawmill},
    {B::Forester, kForester},
};
constexpr B kResidenceTypes[] = {B::SmallResidence, B::MediumResidence, B::LargeResidence};
S3RE_CODE_CONSTANT Condition kCommonAfter[] = {
    {B::CoalMine, kCoalMine},       {B::IronMine, kIronMine},     {B::IronSmelter, kIronSmelter},
    {B::Toolsmith, kToolsmith},     {B::Weaponsmith, kWeaponsmith}, {B::Fishery, kFishery},
    {B::Farm, kFarm},               {B::Mill, kMill},             {B::Bakery, kBakery},
    {B::Waterworks, kWaterworks},   {B::PigFarm, kPigFarm},       {B::Slaughterhouse, kSlaughterhouse},
    {B::DonkeyFarm, kNoOp},         {B::Barracks, kBarracks},     {B::GoldMine, kGoldMine},
    {B::GoldSmelter, kGoldSmelter}, {B::Storehouse, kStorehouse}, {B::Hospital, kHospital},
    {B::Harbour, kNoOp},            {B::Shipyard, kNoOp},         {B::Marketplace, kNoOp},
};
// The races' own buildings (jump table 0x56a830).
S3RE_CODE_CONSTANT Condition kRoman[] = {
    {B::CharcoalBurner, kCharcoalBurner}, {B::Vineyard, kDrinkBuilding}, {B::SmallTemple, kSmallTemple},
    {B::LargeTemple, kLargeTemple},       {B::CatapultWorkshop, kNoOp},
};
S3RE_CODE_CONSTANT Condition kEgyptian[] = {
    {B::GemMine, kGemMine},  {B::Brewery, kDrinkBuilding}, {B::Sphinx, kSmallTemple},
    {B::Pyramid, kLargeTemple}, {B::BallistaWorkshop, kNoOp},
};
S3RE_CODE_CONSTANT Condition kAsian[] = {
    {B::SulfurMine, kSulfurMine},   {B::PowderMaker, kPowderMaker}, {B::RiceFarm, kRiceFarm},
    {B::Distillery, kDrinkBuilding}, {B::SmallPagoda, kSmallTemple}, {B::Pyramid, kLargeTemple},
    {B::CannonWorkshop, kNoOp},
};
S3RE_CODE_CONSTANT Condition kAmazon[] = {
    {B::AmazonSulfurMine, kSulfurMine}, {B::Meadery, kDrinkBuilding},       {B::Laboratory, kNoOp},
    {B::Apiary, kApiary},               {B::AmazonSmallTemple, kSmallTemple}, {B::AmazonLargeTemple, kLargeTemple},
    {B::LargeGong, kNoOp},
};

bool TypeFree(B type) {
    const AiPlayerData* data = g_aiPlayerData;
    return data->candidate_values[Value(type)] == 0 && data->type_blocked[Value(type)] == 0;
}

void Consider(EconomyAgent* agent, const Condition& condition) {
    if (TypeFree(condition.type)) {
        reinterpret_cast<void(__fastcall*)(EconomyAgent*, void*)>(condition.function)(agent, nullptr);
    }
}

template <std::size_t N>
void ConsiderAll(EconomyAgent* agent, const Condition (&conditions)[N]) {
    for (const Condition& condition : conditions) {
        Consider(agent, condition);
    }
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
    ConsiderAll(self, kCommonBefore);
    bool residencesFree = true;
    for (B type : kResidenceTypes) {
        residencesFree = residencesFree && TypeFree(type);
    }
    if (residencesFree) {
        S3RE_CALL(kResidences, T_ECONOMY_AGENT_ConsiderResidences)(self, nullptr);
    }
    ConsiderAll(self, kCommonAfter);
    switch (static_cast<std::uint32_t>(self->race)) {
    case Value(Race::Roman): ConsiderAll(self, kRoman); break;
    case Value(Race::Egyptian): ConsiderAll(self, kEgyptian); break;
    case Value(Race::Asian): ConsiderAll(self, kAsian); break;
    case Value(Race::Amazon): ConsiderAll(self, kAmazon); break;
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
AiPlayerData* g_otherData = nullptr;
std::uint32_t g_effect = 0;

template <std::uintptr_t Address>
void __fastcall RecordCondition(EconomyAgent*, void*) {
    g_considered->push_back(Address);
    g_effect = g_effect * 1103515245u + 12345u;
    if ((g_effect >> 16) % 9 == 0) {
        g_aiPlayerData.get()->candidate_values[(g_effect >> 8) % kBuildingTypeCount] = 1;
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
    AiPlayerData* const savedData = g_aiPlayerData;
    Stubs stubs;
    std::vector<std::uint8_t> start(sizeof(AiPlayerData)), other(sizeof(AiPlayerData));
    std::vector<std::uint8_t> data[2], others[2];
    msvc6::ObjectBytes<EconomyAgent> agent{};
    int calls = 0;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        rng.Fill(other.data(), other.size());
        for (std::vector<std::uint8_t>* bytes : {&start, &other}) {
            auto* d = reinterpret_cast<AiPlayerData*>(bytes->data());
            const std::uint32_t busy = rng.Below(4);
            for (std::uint32_t t = 0; t < kBuildingTypeCount; ++t) {
                d->candidate_values[t] = static_cast<std::uint16_t>(rng.Below(8) < busy ? rng.Next32() : 0);
                d->type_blocked[t] = static_cast<std::uint8_t>(rng.Below(8) < busy ? rng.Next32() : 0);
            }
        }
        agent->race = static_cast<std::int32_t>(rng.Chance(1, 10) ? rng.Next32() : rng.Below(4));
        const std::uint32_t effect = rng.Next32();
        std::vector<std::uintptr_t> considered[2];
        const ConsiderBuildingsFn fns[2] = {Original_T_ECONOMY_AGENT_ConsiderBuildings, ours};
        for (int side = 0; side < 2; ++side) {
            data[side] = start;
            others[side] = other;
            g_aiPlayerData = reinterpret_cast<AiPlayerData*>(data[side].data());
            g_otherData = reinterpret_cast<AiPlayerData*>(others[side].data());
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
