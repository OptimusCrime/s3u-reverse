// The computer players' military AI, its entry (Rainer\CompMapWorkerAgent.cpp;
// re/computer_players.md "Army"). T_ATTACK_AGENT::Run calls RunMilitary
// once per turn of a computer player; each call does one task, chosen by
// step counters (AiArmyState, g_aiCatapultHuntSteps).
//
//   0x0055ec10 T_ATTACK_AGENT::Run() thiscall (agent slot 8, `this`
//              unused): RunMilitary(g_aiWorld, g_aiPlayerNumber,
//              g_aiPlayer->message_queue, the reset byte 0x7e3410), then
//              the reset byte is cleared. The original wraps the call in
//              catch (...) { DebugLog("Marcus: FOE ATTACK EXCEPTION!");
//              throw; } (a C++ handler; VC6's catch (...) also catches
//              structured exceptions): ours through
//              msvc6::CatchAllCleanUpRethrow (the inner frames unwind, then
//              the log, then the same exception goes on; b2-part4, was an
//              SEH filter). EAX =
//              RunMilitary's (not used by CComputerPlayer).
//   0x0058f990 AI::RunMilitary(world ECX, player EDX, queue, reset byte)
//              fastcall, ret 8. With the reset byte: unless
//              g_aiSkipMilitaryReset is set (then it is cleared), the
//              army, the army state and the census are reset
//              (0x591e00, 0x593f50, 0x55b770), the battle-spell slots set
//              (0x590870), all hunter and catapult vectors emptied and
//              0x7e7ccc / 0x7e7cd0 cleared. Otherwise g_aiMapWorld = world,
//              g_aiMilitaryQueue = queue, ProcessWorldEvents 0x590da0, then
//              the first counter past its limit does its task and the call
//              ends (each counter counts every call it is reached, and
//              restarts at 0 when it fires): the player's catapult hunt
//              (> 50, AttackEnemyCatapults), thief hunt (> 420), mage hunt
//              (> 550); then the player's military steps (> 150) choose:
//              the attack part (below) or the upkeep: PruneHunters, then
//              the shared disband counter (> 1100, DisbandWeakGroups), the
//              player's spell counter (> 75, CastBattleSpells), the shared
//              rebuild counter (> 2000, or g_aiRebuildSettlersPending:
//              RebuildAssignedSettlers and the flag cleared), the recruit
//              counter (> 2800 and the census settlers counted:
//              RecruitGeologistsAndThieves), the settler census counter
//              (> 1900: CountSettlers; while the pass isn't done the
//              counter becomes 1895 so that the next slice follows), the
//              building census counter (> 700: CountBuildings), else
//              ComputeTeamStrength once both counts and census byte +2 are
//              set (then +2 = 0).
//              The attack part: ratio = (float)(Player::soldier_strength /
//              256) (x87 fild qword, fmul float 1/256, fstp float);
//              TickAttackDelays; the gather countdown: at 0 the gather
//              building is dropped, else the groups with members and a
//              target are sent there again ("Gathering ..."). Only once the
//              census team strengths are valid: CheckGroupTargets(ratio);
//              without a gather building, groups with a target that steal
//              or of which at most 22 % fight (GroupFightingShareAbove) are
//              sent to it again ("Attack or Steal ..."); StartAttack(ratio);
//              the garrison check of the player's finished military
//              buildings (g_aiGarrisonedBuildings): one with a garrison, or
//              soldiers on the way (bytes +0x19 / +0x1b / +0x1f), is
//              marked; for one without, every group of at least two
//              members whose first swordsman or bowman (a member of a
//              group, in list order) is within 64 tiles asks for its
//              garrison (QueueChangeGarrison op 5 for a swordsman, 3 for a
//              bowman) and marks it; one still unmarked logs "Eine Turm ist
//              nicht besetzt" and makes the patrols below prefer it.
//              AssignIdleUnits; groups 1..9 with members and no target:
//              patrol point 0 without point 1 is renewed (sent there when
//              no enemy bowmen are within 30 of the first member,
//              CountEnemyBowmenOnTerritoryNear 0x58a610), otherwise without
//              a prey the group returns home (ReturnGroupHome);
//              SendThieves; SendGeologists. Then the patrols of groups
//              1..highest group (re-read) with members, no target and no
//              delay, by the group's step counter (AiGroupOrders +0x1c48):
//              while it runs, the group goes (bowmen check) to patrol point
//              0 or 1 by its two low bits (logged "Next Step ...";
//              original quirk, kept: the point-1 text names point 0) and the
//              counter goes down, clearing both points when it reaches 0;
//              at 0 the group's first member's tile area 0 sends it home
//              (delay + 35 - (r & 7)) and ends the call; a missing point 0
//              is set (the free interior building near an unmanned tower,
//              else for groups above 1 on a Random draw below 5000
//              FreeInteriorMilitaryBuildingNear_AlwaysNone, else
//              NearestFreeInteriorMilitaryBuilding) and, when set, the delay
//              grows (500 - r % 125 for a tower, else v - r2 % (v / 4) with
//              v = 10 + r1 % 16) and the group goes there unless enemy
//              bowmen are near ("New Patrouilie point 0 ..."), ending the
//              call; a missing point 1 is set to the nearest free interior
//              building and, when found, the counter becomes 5 + Random % 4
//              (the only unlogged draw). EAX is not used by the caller.

#include "game/world.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Bitset_Xran_58b520(const void*, void*);  // msvc6/exceptions.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __fastcall AI_CountEnemyBowmenOnTerritoryNear(void*, void*, std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);  // ai/ai_enemy_search.cpp
void __fastcall AI_Army_CheckGroupTargets(std::uint32_t player, void*, float ratio);  // ai/ai_army_orders.cpp
void __fastcall AI_StartAttack(std::uint32_t player, void*, float ratio);  // ai/ai_army_attack.cpp
void __fastcall AI_SendThieves(std::uint32_t player, void*);  // ai/ai_army_orders.cpp
void __fastcall AI_SendGeologists(std::uint32_t player, void*);  // ai/ai_army_orders.cpp
ai::AiGroupOrders* __fastcall AI_Army_Reset(ai::AiGroupOrders* self, void*);  // ai/ai_army.cpp
s3re::game::ai::AiArmyState* __fastcall AI_ArmyState_Reset(ai::AiArmyState* self, void*);  // ai/ai_site_queries.cpp
std::uint32_t __fastcall AI_ResetAgentData(s3re::game::ai::AiAgentData* self, void*);  // ai/ai_helpers.cpp
void __fastcall AI_CastBattleSpells(ai::AiGroupOrders* self, void*, std::uint32_t player);  // ai/ai_battle_spells.cpp
void __fastcall AI_RecruitGeologistsAndThieves(ai::AiGroupOrders*, void*);  // ai/ai_army_attack.cpp
std::uint32_t __fastcall AI_Census_CountSettlers(ai::AiAgentData* self, void*);  // ai/ai_census_settlers.cpp
std::uint32_t __fastcall AI_Census_CountBuildings(s3re::game::ai::AiAgentData* self, void*);  // ai/ai_census.cpp
ai::AiAgentData* __fastcall AI_Census_ComputeTeamStrength(s3re::game::ai::AiAgentData* self, void*);  // ai/ai_census.cpp
std::uint32_t __fastcall AI_FreeInteriorMilitaryBuildingNear_AlwaysNone(void*, void*, std::uint32_t player, std::uint32_t x, std::uint32_t y);  // ai/ai_army_orders.cpp
std::uint32_t __fastcall AI_NearestFreeInteriorMilitaryBuilding(void*, void*, std::uint32_t player, std::uint32_t x, std::uint32_t y);  // ai/ai_army_orders.cpp
std::uint32_t __fastcall AI_FirstUnassignedMilitaryBuilding(void*, void*, std::uint32_t player);  // ai/ai_army_orders.cpp
void __fastcall AI_ArmyState_TickAttackDelays(ai::AiArmyState* self, void*);  // ai/ai_army_attack.cpp
void __fastcall AI_ProcessWorldEvents(void*, void*);  // ai/ai_world_events.cpp

namespace {

constexpr std::uint32_t kGroupSlots = 100;
constexpr std::uint32_t kFirstGroup = 1;
constexpr std::uint32_t kLastGroup = 9;
constexpr std::uint32_t kGarrisonBits = 4000;
constexpr std::size_t kTextBytes = 256;

// The counters' limits (the task runs when the old value is above them).
constexpr std::int32_t kCatapultHuntSteps = 50;
constexpr std::int32_t kThiefHuntSteps = 420;
constexpr std::int32_t kMageHuntSteps = 550;
constexpr std::int32_t kMilitarySteps = 150;
constexpr std::int32_t kDisbandSteps = 1100;
constexpr std::int32_t kSpellSteps = 75;
constexpr std::int32_t kRebuildSteps = 2000;
constexpr std::int32_t kRecruitSteps = 2800;
constexpr std::int32_t kSettlerCensusSteps = 1900;
constexpr std::uint32_t kSettlerCensusNextSlice = 1895;  // the counter while a census pass is not done
constexpr std::int32_t kBuildingCensusSteps = 700;

constexpr float kStrengthScale = 0.00390625f;   // 0x65a8dc: 1 / 256
constexpr std::int32_t kFightingPercent = 22;   // GroupFightingShareAbove: a group fights when more do
constexpr std::uint32_t kGarrisonReach = 65;    // a soldier below this distance asks for the garrison
constexpr std::uint32_t kSwordsmanGarrison = 5;  // QueueChangeGarrison op for a swordsman
constexpr std::uint32_t kBowmanGarrison = 3;
constexpr std::uint8_t kMilitarySite = 3;       // AI::SiteKindOf
constexpr std::uint32_t kBowmenDistance = 30;
constexpr std::uint16_t kPatrolSkipDraw = 5000;
constexpr std::uint32_t kStrayDelay = 35;       // - (r & 7)
constexpr std::uint32_t kTowerDelay = 500;      // - r % 125
constexpr std::uint32_t kTowerDelaySpread = 125;
constexpr std::int32_t kPatrolDelay = 10;       // + r1 % 16
constexpr std::uint8_t kPatrolSteps = 5;        // + r % 4

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kArmyReset = 0x00591e00;
constexpr std::uintptr_t kArmyStateReset = 0x00593f50;
constexpr std::uintptr_t kResetAgentData = 0x0055b770;
constexpr std::uintptr_t kProcessWorldEvents = 0x00590da0;
constexpr std::uintptr_t kTickAttackDelays = 0x00594000;
constexpr std::uintptr_t kCheckGroupTargets = 0x00594a10;
constexpr std::uintptr_t kStartAttack = 0x00594080;
constexpr std::uintptr_t kGarrisonXran = 0x0058b520;
constexpr std::uintptr_t kQueueChangeGarrison = 0x00590bb0;
constexpr std::uintptr_t kSendMoveGroup = 0x00590c80;
constexpr std::uintptr_t kCountEnemyBowmen = 0x0058a610;
constexpr std::uintptr_t kSendThieves = 0x00594e70;
constexpr std::uintptr_t kSendGeologists = 0x00595050;
constexpr std::uintptr_t kFirstUnassigned = 0x0058ae90;
constexpr std::uintptr_t kNearestFree = 0x0058aa70;
constexpr std::uintptr_t kAlwaysNone = 0x0058af60;
constexpr std::uintptr_t kCastBattleSpells = 0x005953b0;
constexpr std::uintptr_t kRecruit = 0x00592e60;
constexpr std::uintptr_t kCountSettlers = 0x0055b880;
constexpr std::uintptr_t kCountBuildings = 0x0055be00;
constexpr std::uintptr_t kComputeTeamStrength = 0x0055bea0;
constexpr std::uintptr_t kTileDistance = 0x004ff320;
constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::uintptr_t kRunMilitary = 0x0058f990;

ai::AiGroupOrders* Army() { return &g_aiGroupOrders.get(); }
ai::AiAgentData* Census() { return &g_aiCensus.get(); }
void* EnemySearch() { return &g_aiEnemySearch.get(); }
ai::AiCommandSender* Sender() { return &g_aiCommandSender.get(); }

std::uint32_t Random() {
    return g_aiMapWorld->Random();
}

template <typename... Args>
void Format(char* text, const GameText& format, Args... args) {
    msvc6::Sprintf(text, format.c_str(), args...);
}

template <typename... Args>
void LogDebugString(const GameText& format, Args... args) {
    char text[kTextBytes];
    Format(text, format, args...);
    TellDebugger(text);
}

std::uint32_t LoggedRandom() {
    const std::uint32_t draw = Random() & 0xffff;
    char text[kTextBytes];
    Format(text, texts::kRandom55, draw);
    S3RE_CALL(kDebugLog, Hooked_DebugLog)(text);
    return draw;
}

const layout::Building& BuildingAt(std::uint32_t id) { return (&g_aiMapWorld.get()->buildings[0])[id]; }
const layout::Settler& SettlerAt(std::uint32_t id) { return (&g_aiMapWorld.get()->settlers[0])[id]; }
std::int32_t ListLength(std::uint32_t index) { return (&g_aiMapWorld.get()->active_settler_counts[0][0])[index]; }
std::uint16_t Member(std::uint32_t index, std::uint32_t k) {
    return (&g_aiMapWorld.get()->active_settlers[0][0][0])[index * kGroupSlots + k];
}
std::uint16_t& CensusTarget(std::uint32_t index) { return (&g_aiCensus.get().group_target_buildings[0][0])[index]; }
std::uint32_t& AttackDelay(std::uint32_t index) { return (&g_aiArmyState.get().attack_delays[0][0])[index]; }
AiGroupTarget& GroupTarget(std::uint32_t index) { return (&g_aiGroupOrders.get().group_targets[0][0])[index]; }

void SendToBuilding(std::uint32_t player, std::uint32_t group, std::uint32_t building) {
    const layout::Building& record = BuildingAt(building);
    using Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player, std::uint32_t group,
                                          std::uint32_t x, std::uint32_t y);
    Sender()->SendMoveGroup(player, group, record.x, record.y);
}

std::int32_t EnemyBowmenNear(const layout::Settler& settler, std::uint32_t player) {
    return S3RE_CALL(kCountEnemyBowmen, AI_CountEnemyBowmenOnTerritoryNear)(EnemySearch(), nullptr, settler.x, settler.y, kBowmenDistance,
                                                   player);
}

std::uint32_t NearestFreeInteriorBuilding(std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    return S3RE_CALL(kNearestFree, AI_NearestFreeInteriorMilitaryBuilding)(EnemySearch(), nullptr, player, x, y);
}

// Counts a step counter up; true (and the counter restarted) when its old
// value was above the limit.
bool Fires(std::uint32_t& counter, std::int32_t limit) {
    const auto old = static_cast<std::int32_t>(counter);
    counter = static_cast<std::uint32_t>(old + 1);
    if (old <= limit) {
        return false;
    }
    counter = 0;
    return true;
}

// 0x58f9aa..0x58fa78: the reset request.
void ResetMilitary() {
    if (g_aiSkipMilitaryReset != 0) {
        g_aiSkipMilitaryReset = 0;
        return;
    }
    S3RE_CALL(kArmyReset, AI_Army_Reset)(Army(), nullptr);
    S3RE_CALL(kArmyStateReset, AI_ArmyState_Reset)(&g_aiArmyState.get(), nullptr);
    S3RE_CALL(kResetAgentData, AI_ResetAgentData)(Census(), nullptr);
    Sender()->InitBattleSpellSlots();
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        AiHunterVector& hunters = g_aiHunterVectors.get()[p];
        hunters.end = hunters.begin;  // erase(begin, end): nothing moves
        AiCatapultVector& catapults = g_aiCatapultVectors.get()[p];
        catapults.end = catapults.begin;
    }
    g_aiUnk7e7ccc = 0;
    g_aiUnk7e7cd0 = 0;
}

// 0x5906ba..0x590866: the upkeep.
void Upkeep(std::uint32_t player) {
    Army()->PruneHunters(player);
    AiArmyState& state = g_aiArmyState.get();
    if (Fires(state.disband_steps, kDisbandSteps)) {
        Army()->DisbandWeakGroups();
        return;
    }
    if (Fires(state.spell_steps[player], kSpellSteps)) {
        S3RE_CALL(kCastBattleSpells, AI_CastBattleSpells)(Army(), nullptr, player);
        return;
    }
    if (Fires(state.rebuild_steps, kRebuildSteps) || g_aiRebuildSettlersPending != 0) {
        Army()->RebuildAssignedSettlers();
        g_aiRebuildSettlersPending = 0;
        return;
    }
    const auto recruit = static_cast<std::int32_t>(state.recruit_steps);
    state.recruit_steps = static_cast<std::uint32_t>(recruit + 1);
    const std::uint8_t settlersCounted = g_aiCensus.get().settlers_counted;
    if (recruit > kRecruitSteps) {
        state.recruit_steps = 0;
        if (settlersCounted != 0) {
            S3RE_CALL(kRecruit, AI_RecruitGeologistsAndThieves)(Army(), nullptr);
            return;
        }
    }
    if (Fires(state.settler_census_steps, kSettlerCensusSteps)) {
        S3RE_CALL(kCountSettlers, AI_Census_CountSettlers)(Census(), nullptr);
        if (g_aiCensus.get().settlers_counted == 0) {
            state.settler_census_steps = kSettlerCensusNextSlice;
        }
        return;
    }
    if (Fires(state.building_census_steps, kBuildingCensusSteps)) {
        S3RE_CALL(kCountBuildings, AI_Census_CountBuildings)(Census(), nullptr);
        return;
    }
    AiAgentData& census = g_aiCensus.get();
    if (census.buildings_counted != 0 && settlersCounted != 0 && census.unk002 != 0) {
        S3RE_CALL(kComputeTeamStrength, AI_Census_ComputeTeamStrength)(Census(), nullptr);
        census.unk002 = 0;
    }
}

std::uint32_t& GarrisonWord(std::uint32_t building) {
    return g_aiGarrisonedBuildings.get()[building >> 5];
}

void CheckGarrisonIndex(std::uint32_t building) {
    if (building >= kGarrisonBits) {
        S3RE_CALL(kGarrisonXran, msvc6::Bitset_Xran_58b520)(&g_aiGarrisonedBuildings.get(), nullptr);
    }
}

// 0x58fe2c..0x58ff70: groups with a swordsman or bowman near the building
// ask for its garrison.
void CallGarrison(std::uint32_t player, std::uint32_t building) {
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = player * kUnitGroups + group;
        const std::int32_t length = ListLength(index);
        if (length < 2) {
            continue;
        }
        // the group's first swordsman or bowman
        std::int32_t found = -1;
        bool bowman = false;
        for (std::uint32_t k = 0; k < static_cast<std::uint32_t>(length); ++k) {
            const std::uint16_t member = Member(index, k);
            const std::uint8_t type = Value(SettlerAt(member).art);
            switch (type) {
            case Value(SettlerType::Swordsman1):
            case Value(SettlerType::Swordsman2):
            case Value(SettlerType::Swordsman3):
                found = member;
                break;
            case Value(SettlerType::Bowman1):
            case Value(SettlerType::Bowman2):
            case Value(SettlerType::Bowman3):
                found = member;
                bowman = true;
                break;
            default:
                continue;
            }
            break;
        }
        if (found < 0) {
            continue;
        }
        const layout::Settler& soldier = SettlerAt(static_cast<std::uint32_t>(found));
        const layout::Building& record = BuildingAt(building);
        if (S3RE_CALL(kTileDistance, TileDistance)(record.x, record.y, soldier.x, soldier.y) >= kGarrisonReach) {
            continue;
        }
        using QueueFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player, std::uint32_t building,
                                                   std::uint32_t op);
        Sender()->QueueChangeGarrison(player, building, bowman ? kBowmanGarrison : kSwordsmanGarrison);
        CheckGarrisonIndex(building);
        GarrisonWord(building) |= 1u << (building & 31);
    }
}

// 0x58fd33..0x58ffeb: the garrison check; true if a tower is unmanned.
bool CheckGarrisons(std::uint32_t player) {
    bool unmanned = false;
    for (std::uint32_t id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
        const layout::Building& building = BuildingAt(id);
        if (building.owner != player || building.buildup != 0) {
            continue;
        }
        if (ai::SiteKindOf(Value(building.art)) != kMilitarySite) {
            continue;
        }
        CheckGarrisonIndex(id);
        const std::uint32_t bit = 1u << (id & 31);
        if ((GarrisonWord(id) & bit) != 0) {
            continue;
        }
        const layout::Building& record = BuildingAt(id);
        if (record.garrison != 0) {
            CheckGarrisonIndex(id);
            GarrisonWord(id) |= bit;
            continue;
        }
        if (record.military.class1_coming != 0 || record.military.class2_coming != 0 ||
            record.military.class3_coming != 0) {
            CheckGarrisonIndex(id);
            GarrisonWord(id) |= bit;
        } else {
            CallGarrison(player, id);
        }
        CheckGarrisonIndex(id);
        if ((GarrisonWord(id) & bit) == 0) {
            unmanned = true;
            TellDebugger(texts::kAiTowerUnoccupied.c_str());
        }
    }
    return unmanned;
}

// 0x58fffc..0x590150: groups without a target renew their patrol point 0
// or go home.
void RenewPatrols(std::uint32_t player) {
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = player * kUnitGroups + group;
        if (ListLength(index) == 0 || CensusTarget(index) != 0) {
            continue;
        }
        const AiGroupTarget& target = GroupTarget(index);
        if (target.patrol0 != 0 && target.patrol1 == 0) {
            if (EnemyBowmenNear(SettlerAt(Member(index, 0)), player) != 0) {
                continue;
            }
            LogDebugString(texts::kAiRenewPatrolPoint0, player, group, target.patrol0);
            SendToBuilding(player, group, GroupTarget(index).patrol0);
        } else if (target.prey == 0) {
            using HomeFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player, std::uint32_t group);
            Army()->ReturnGroupHome(player, group);
        }
    }
}

// 0x590373..0x59046d: a group on patrol takes its next step.
void PatrolStep(std::uint32_t player, std::uint32_t group, std::uint8_t& steps) {
    const std::uint32_t index = player * kUnitGroups + group;
    const AiGroupTarget& target = GroupTarget(index);
    const auto flags = static_cast<std::int32_t>(static_cast<std::int8_t>(steps));
    char text[kTextBytes];
    std::uint32_t destination = 0;
    if ((flags & 1) != 0 && (flags & 2) != 0) {
        destination = target.patrol0;
        Format(text, texts::kAiNextPatrolPoint0Both, player, group, destination);
    } else if ((flags & 1) == 0 && (flags & 2) != 0) {
        destination = target.patrol0;
        Format(text, texts::kAiNextPatrolPoint0, player, group, destination);
    } else {
        destination = target.patrol1;
        Format(text, texts::kAiNextPatrolPoint1, player, group, static_cast<std::uint32_t>(target.patrol0));  // (quirk)
    }
    if (static_cast<std::int32_t>(destination) > 0 && EnemyBowmenNear(SettlerAt(Member(index, 0)), player) == 0) {
        TellDebugger(text);
        SendToBuilding(player, group, destination);
    }
    steps = static_cast<std::uint8_t>(flags - 1);
    if (flags - 1 == 0) {
        GroupTarget(index).patrol0 = 0;
        GroupTarget(index).patrol1 = 0;
    }
}

// 0x59023b..0x590473 (and 0x5904bf, 0x59052d..0x5906b7) for a group whose
// step counter is 0; true if the call ends here.
bool StartPatrol(std::uint32_t player, std::uint32_t group, std::uint32_t towerTarget, std::uint8_t& steps) {
    const std::uint32_t index = player * kUnitGroups + group;
    const layout::Settler& first = SettlerAt(Member(index, 0));
    const std::uint32_t x = first.x;
    const std::uint32_t y = first.y;
    if ((&g_aiMapWorld.get()->tiles[0][0])[x * layout::kMapRowTiles + y].area == 0) {
        // 0x5904bf: off its land, the group goes home
        using HomeFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player, std::uint32_t group);
        Army()->ReturnGroupHome(player, group);
        const std::uint32_t draw = LoggedRandom();
        AttackDelay(index) += kStrayDelay - (draw & 7);
        return true;
    }
    AiGroupTarget& target = GroupTarget(index);
    if (target.patrol0 == 0) {
        if (target.patrol1 != 0) {
            return false;
        }
        if (static_cast<std::int32_t>(towerTarget) > 0) {
            target.patrol0 = static_cast<std::uint16_t>(towerTarget);
            TellDebugger(texts::kAiSendTroopToTower.c_str());
        } else if (group > 1 && (Random() & 0xffff) < kPatrolSkipDraw) {
            target.patrol0 = static_cast<std::uint16_t>(S3RE_CALL(kAlwaysNone, AI_FreeInteriorMilitaryBuildingNear_AlwaysNone)(EnemySearch(), nullptr, player, x, y));
        } else {
            target.patrol0 = static_cast<std::uint16_t>(NearestFreeInteriorBuilding(player, x, y));
        }
        if (target.patrol0 != 0) {
            // 0x59052d..0x5906b7: the new patrol point, then the call ends
            if (static_cast<std::int32_t>(towerTarget) > 0) {
                const std::uint32_t draw = LoggedRandom();
                AttackDelay(index) += kTowerDelay - draw % kTowerDelaySpread;
            } else {
                const std::int32_t span = static_cast<std::int32_t>((Random() & 0xffff) % 16) + kPatrolDelay;
                const std::uint32_t draw = LoggedRandom();
                AttackDelay(index) +=
                    static_cast<std::uint32_t>(span) - draw % static_cast<std::uint32_t>(span / 4);
            }
            if (EnemyBowmenNear(first, player) != 0) {
                return true;
            }
            LogDebugString(texts::kAiNewPatrolPoint0, player, group, static_cast<std::uint32_t>(GroupTarget(index).patrol0));
            SendToBuilding(player, group, GroupTarget(index).patrol0);
            return true;
        }
    }
    if (target.patrol1 != 0) {
        return false;
    }
    target.patrol1 = static_cast<std::uint16_t>(NearestFreeInteriorBuilding(player, x, y));
    if (target.patrol1 != 0) {
        steps = static_cast<std::uint8_t>((Random() & 0xffff & 3) + kPatrolSteps);
    }
    return false;
}

// 0x590164..0x5904bc: the patrols of groups 1..highest group.
void Patrol(std::uint32_t player, bool unmanned) {
    AiGroupOrders& orders = g_aiGroupOrders.get();
    for (std::int32_t g = 1; g <= orders.highest_group[player]; ++g) {
        const auto group = static_cast<std::uint32_t>(g);
        const std::uint32_t index = player * kUnitGroups + group;
        if (ListLength(index) == 0 || CensusTarget(index) != 0 || AttackDelay(index) != 0) {
            continue;
        }
        std::uint32_t towerTarget = 0;
        if (unmanned) {
            const auto tower = static_cast<std::int32_t>(S3RE_CALL(kFirstUnassigned, AI_FirstUnassignedMilitaryBuilding)(EnemySearch(), nullptr, player));
            if (tower > 0) {
                const layout::Building& record = BuildingAt(static_cast<std::uint32_t>(tower));
                towerTarget = NearestFreeInteriorBuilding(player, record.x, record.y);
                TellDebugger(texts::kAiUnoccupiedTowerFound.c_str());
            }
        }
        std::uint8_t& steps = (&orders.patrol_steps[0][0])[index];
        if (steps != 0) {
            PatrolStep(player, group, steps);
        } else if (StartPatrol(player, group, towerTarget, steps)) {
            return;
        }
    }
}

// 0x58fb57..0x5904bc: the attack part.
void AttackPart(std::uint32_t player) {
    AiArmyState& state = g_aiArmyState.get();
    state.military_steps[player] = 0;
    // x87: fild qword (the strength as unsigned), fmul float, fstp float
    const auto ratio = static_cast<float>(static_cast<double>(g_aiMapWorld.get()->players[player].soldier_strength) *
                                          static_cast<double>(kStrengthScale));
    S3RE_CALL(kTickAttackDelays, AI_ArmyState_TickAttackDelays)(&state, nullptr);
    AiGroupOrders& orders = g_aiGroupOrders.get();
    std::uint32_t& countdown = state.gather_countdowns[player];
    if (static_cast<std::int32_t>(countdown) > 0) {
        --countdown;
    }
    if (countdown == 0) {
        orders.gather_buildings[player] = 0;
    } else if (static_cast<std::int32_t>(orders.gather_buildings[player]) > 0) {
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const std::uint32_t index = player * kUnitGroups + group;
            if (ListLength(index) == 0 || CensusTarget(index) == 0) {
                continue;
            }
            LogDebugString(texts::kAiGathering, player, group, orders.gather_buildings[player]);
            SendToBuilding(player, group, orders.gather_buildings[player]);
        }
    }
    if (g_aiCensus.get().team_strength_valid == 0) {
        return;
    }
    S3RE_CALL(kCheckGroupTargets, AI_Army_CheckGroupTargets)(player, nullptr, ratio);
    if (orders.gather_buildings[player] == 0) {
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const std::uint32_t index = player * kUnitGroups + group;
            const std::uint32_t target = CensusTarget(index);
            if (target == 0) {
                continue;
            }
            if ((&orders.group_flags[0][0])[index] == 0) {
                using ShareFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player,
                                                           std::uint32_t group, std::int32_t percent);
                if ((Army()->GroupFightingShareAbove(player, group, kFightingPercent) & 0xff) != 0) {
                    continue;
                }
            }
            LogDebugString(texts::kAiAttackOrSteal, player, group, target);
            SendToBuilding(player, group, target);
        }
    }
    S3RE_CALL(kStartAttack, AI_StartAttack)(player, nullptr, ratio);
    const bool unmanned = CheckGarrisons(player);
    Army()->AssignIdleUnits(player);
    RenewPatrols(player);
    S3RE_CALL(kSendThieves, AI_SendThieves)(player, nullptr);
    S3RE_CALL(kSendGeologists, AI_SendGeologists)(player, nullptr);
    Patrol(player, unmanned);
}

}  // namespace

void __fastcall AI_RunMilitary(CGameData* world, std::uint32_t player, s3re::game::MessageQueue* queue,
                                        std::uint32_t reset);
void __fastcall T_ATTACK_AGENT_Run(ai::AttackAgent* self, void* edx);

using RunMilitaryFn = decltype(&AI_RunMilitary);
S3RE_HOOK(0x0058f990, AI_RunMilitary, RunMilitaryFn, Original_AI_RunMilitary, AI_RunMilitary);
using AgentRunFn = decltype(&T_ATTACK_AGENT_Run);
S3RE_HOOK(0x0055ec10, T_ATTACK_AGENT_Run, AgentRunFn, Original_T_ATTACK_AGENT_Run, T_ATTACK_AGENT_Run);

// Purpose: The computer players' military turn: reacts to the world's
// events, then does one military task (hunts, attacks, garrisons, patrols,
// or upkeep such as counting the settlers), chosen by step counters.
void __fastcall AI_RunMilitary(CGameData* world, std::uint32_t player, s3re::game::MessageQueue* queue,
                                        std::uint32_t reset) {
    if ((reset & 0xff) != 0) {
        ResetMilitary();
        return;
    }
    g_aiMapWorld = world;
    g_aiMilitaryQueue = queue;
    S3RE_CALL(kProcessWorldEvents, AI_ProcessWorldEvents)(Sender(), nullptr);
    AiArmyState& state = g_aiArmyState.get();
    if (Fires(g_aiCatapultHuntSteps.get()[player], kCatapultHuntSteps)) {
        Army()->AttackEnemyCatapults(player);
        return;
    }
    if (Fires(state.thief_hunt_steps[player], kThiefHuntSteps)) {
        Army()->HuntEnemyThieves(player);
        return;
    }
    if (Fires(state.mage_hunt_steps[player], kMageHuntSteps)) {
        Army()->HuntEnemyMages(player);
        return;
    }
    const auto steps = static_cast<std::int32_t>(state.military_steps[player]);
    state.military_steps[player] = static_cast<std::uint32_t>(steps + 1);
    if (steps > kMilitarySteps) {
        AttackPart(player);
    } else {
        Upkeep(player);
    }
}

namespace {

// T_ATTACK_AGENT::Run's catch (...): log, then the exception goes on.
void RunMilitaryGuarded(MessageQueue* queue, std::uint32_t reset) {
    msvc6::CatchAllCleanUpRethrow(
        [&] { S3RE_CALL(kRunMilitary, AI_RunMilitary)(g_aiWorld, g_aiPlayerNumber, queue, reset); },
        [] {
            S3RE_CALL(kDebugLog, Hooked_DebugLog)(texts::kAiFoeAttackException.c_str());
        });
}

}  // namespace

void AttackAgent::Run() {
    RunMilitaryGuarded(g_aiPlayer.get()->message_queue, g_aiMilitaryResetRequest);
    g_aiMilitaryResetRequest = 0;
}

// Purpose: The attack agent's turn: runs the military AI for the current
// computer player.
void __fastcall T_ATTACK_AGENT_Run(ai::AttackAgent* self, void* /*edx*/) {
    self->AttackAgent::Run();
}

}  // namespace s3re::game
