// The military AI's battle-spell casters (Rainer\CompMapWorkerAgent.cpp; re/computer_players.md). AI_CastBattleSpells
// calls one of them per mage of a computer player, with the number of enemy soldiers near the mage and a minimum. Each
// picks a target and casts the battle-spell slot k (0..2) of the player's race; InitBattleSpellSlots maps it to the spell.
//
// The "settler near the mage" is the first wanted one on the first 500 map offsets around the mage; the spell is cast at
// its position.
//
// Spell meanings (re/computer_players_naming.md): 10 enemy soldiers deal half damage, 11 enemy units change sides, 12 own
// soldiers double damage, 13 teleports enemies, 14 gathers own units, 15 enemy bowmen become pioneers, 16 own soldiers'
// damage * 3/4, 17 the strong hit.

#include "game/ai/ai_battle_spells.h"
#include "game/ai/ai_enemy_search.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;

namespace {

// The casters, called through their S3.EXE addresses by CastBattleSpells.

constexpr std::int32_t kMissionWithoutRomanSpells = 67;  // campaign mission in which the Romans cast nothing
constexpr std::size_t kSearchOffsets = 500;              // map offsets tried around the mage
constexpr std::int32_t kManyEnemies = 5;                 // 0x595910, AI::CastAmazonSpell24: enemies needed
constexpr std::int32_t kTeleportEnemies = 4;             // 0x595bb0: enemies needed
constexpr std::int32_t kHealthShareDivisor = 3;          // 0x595fd0: cast at a third of the health
constexpr std::size_t kFirstGroup = 1;                   // 0x595fd0 sums the groups 1..9

constexpr std::uint32_t kEnemySearchDistance = 20;  // 0x5955b8: enemy soldiers counted within 20 of the mage
constexpr std::uint16_t kCastDrawAbove = 25000;     // 0x5955ee: a cast needs a draw above it (about 24 %)
constexpr std::int32_t kNoMinimum = 0;              // CastBattleSpells passes minimum 0

enum class Slot : std::uint32_t { First = 0, Second = 1, Third = 2 };
enum class Side { Own, Enemy };

bool IsSoldier(SettlerType type) {
    switch (type) {
    case SettlerType::Swordsman1:
    case SettlerType::Bowman1:
    case SettlerType::Pikeman1:
    case SettlerType::Bowman2:
    case SettlerType::Pikeman2:
    case SettlerType::Swordsman2:
    case SettlerType::Bowman3:
    case SettlerType::Pikeman3:
    case SettlerType::Swordsman3: return true;
    default: return false;
    }
}

bool IsBowman(SettlerType type) {
    return type == SettlerType::Bowman1 || type == SettlerType::Bowman2 || type == SettlerType::Bowman3;
}

void CastAt(std::uint32_t player, std::uint32_t mage, Slot slot, std::uint32_t x, std::uint32_t y) {
    g_aiCommandSender->SendCastSpell(player, mage, Value(slot), x, y);
}

// The search shared by seven casters: the first settler of the wanted side
// and types among the first 500 map offsets around the mage; 0 if none.
std::uint32_t FindSettlerNear(std::uint32_t player, std::uint32_t mage, Side side, bool (*wanted)(SettlerType)) {
    const CGameData* world = g_aiMapWorld;
    const layout::Settler& caster = world->settlers[mage];  // (not range-checked)
    const std::int32_t mageX = caster.x, mageY = caster.y;
    for (std::size_t i = 0; i < kSearchOffsets; ++i) {
        world = g_aiMapWorld;
        const std::int32_t x = world->offsets[i].dx + mageX;
        const std::int32_t y = world->offsets[i].dy + mageY;
        if (!AI_IsOnMap(x) || !AI_IsOnMap(y)) {
            continue;
        }
        world = g_aiMapWorld;
        const std::uint32_t id = (&world->tiles[0][0])[x * kMapRowTiles + y].settler;
        if (id == 0) {
            continue;
        }
        const layout::Settler& settler = world->settlers[id];
        if ((settler.owner == player) != (side == Side::Own)) {
            continue;
        }
        if (wanted(settler.art)) {
            return id;
        }
    }
    return 0;
}

// Casts the slot's spell at the first wanted settler near the mage.
void CastAtSettlerNear(std::uint32_t player, std::uint32_t mage, Side side, bool (*wanted)(SettlerType), Slot slot) {
    const std::uint32_t target = FindSettlerNear(player, mage, side, wanted);
    if (target == 0) {
        return;
    }
    const layout::Settler& settler = g_aiMapWorld.get()->settlers[target];
    CastAt(player, mage, slot, settler.x, settler.y);
}

}  // namespace

void AI_CastRomanSpell10(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum);
void AI_CastRomanSpell11(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum);
void AI_CastEgyptianSpell12(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                            std::int32_t minimum);
void AI_CastEgyptianSpell13(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                            std::int32_t minimum);
void AI_CastEgyptianSpell15(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                            std::int32_t minimum);
void AI_CastAsianSpell16(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum);
void AI_CastAsianSpell17(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum);
void AI_CastAsianSpell14(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum);
void AI_CastAmazonSpell24(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                          std::int32_t minimum);
void AI_CastAmazonSpell25(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                          std::int32_t minimum);

S3RE_FUNCTION(0x005957c0, AI_CastRomanSpell10);
S3RE_FUNCTION(0x00595910, AI_CastRomanSpell11);
S3RE_FUNCTION(0x00595a60, AI_CastEgyptianSpell12);
S3RE_FUNCTION(0x00595bb0, AI_CastEgyptianSpell13);
S3RE_FUNCTION(0x00595c10, AI_CastEgyptianSpell15);
S3RE_FUNCTION(0x00595d30, AI_CastAsianSpell16);
S3RE_FUNCTION(0x00595e80, AI_CastAsianSpell17);
S3RE_FUNCTION(0x00595fd0, AI_CastAsianSpell14);
S3RE_FUNCTION(0x005960d0, AI_CastAmazonSpell24);
S3RE_FUNCTION(0x00596210, AI_CastAmazonSpell25);

// 0x5957c0: A Roman computer player's mage weakens nearby enemy soldiers (they deal half damage) when enough enemies
// are close.
void AI_CastRomanSpell10(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum) {
    if (g_campaignMission == kMissionWithoutRomanSpells || enemies <= minimum) {
        return;
    }
    CastAtSettlerNear(player, mage, Side::Enemy, &IsSoldier, Slot::First);
}

// 0x595910: A Roman computer player's mage turns nearby enemy units to its side when at least five enemies are close.
void AI_CastRomanSpell11(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t /*minimum*/) {
    if (g_campaignMission == kMissionWithoutRomanSpells || enemies < kManyEnemies) {
        return;
    }
    CastAtSettlerNear(player, mage, Side::Enemy, &IsSoldier, Slot::Second);
}

// 0x595a60: An Egyptian computer player's mage doubles the damage of its own soldiers near it when enough enemies are
// close.
void AI_CastEgyptianSpell12(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                            std::int32_t minimum) {
    if (enemies <= minimum) {
        return;
    }
    CastAtSettlerNear(player, mage, Side::Own, &IsSoldier, Slot::First);
}

// 0x595bb0: An Egyptian computer player's mage casts its teleport spell at a random map position when at least four
// enemies are close (probably meant to scatter them).
void AI_CastEgyptianSpell13(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                            std::int32_t /*minimum*/) {
    if (enemies < kTeleportEnemies) {
        return;
    }
    // Each draw: (Random & 0xffff) % map size, signed.
    const auto draw = [&] {
        const auto value = static_cast<std::int32_t>(g_aiMapWorld->Random() & 0xffff);
        return static_cast<std::uint32_t>(value % static_cast<std::int32_t>(g_aiMapWorld.get()->map_size));
    };
    const std::uint32_t y = draw();  // the first draw is y
    const std::uint32_t x = draw();
    CastAt(player, mage, Slot::Second, x, y);
}

// 0x595c10: An Egyptian computer player's mage turns a nearby enemy bowman into a pioneer when enough enemies are
// close.
void AI_CastEgyptianSpell15(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                            std::int32_t minimum) {
    if (enemies <= minimum) {
        return;
    }
    CastAtSettlerNear(player, mage, Side::Enemy, &IsBowman, Slot::Third);
}

// 0x595d30: An Asian computer player's mage strengthens its own soldiers near it when enough enemies are close.
void AI_CastAsianSpell16(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum) {
    if (enemies <= minimum) {
        return;
    }
    CastAtSettlerNear(player, mage, Side::Own, &IsSoldier, Slot::First);
}

// 0x595e80: An Asian computer player's mage gives its own soldiers near it the strong hit when enough enemies are
// close.
void AI_CastAsianSpell17(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum) {
    if (enemies <= minimum) {
        return;
    }
    CastAtSettlerNear(player, mage, Side::Own, &IsSoldier, Slot::Second);
}

// 0x595fd0: An Asian computer player's mage gathers its units at the start position when enough enemies are close and
// its unit groups have lost two thirds of their health.
void AI_CastAsianSpell14(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                         std::int32_t minimum) {
    const CGameData* world = g_aiMapWorld;
    std::uint32_t startHealth = 0;  // (both sums wrap)
    std::uint32_t health = 0;
    for (std::size_t group = kFirstGroup; group < kUnitGroups; ++group) {
        // (player not range-checked: the rows run on through the world)
        const std::int32_t length = (&world->active_settler_counts[0][0])[player * kUnitGroups + group];
        const std::uint16_t* members = &world->active_settlers[0][0][0] + (player * kUnitGroups + group) * 100;
        for (std::int32_t i = 0; i < length; ++i) {
            const layout::Settler& settler = world->settlers[members[i]];
            startHealth += static_cast<std::uint32_t>((&g_settlerTypeStartHealth[0])[Value(settler.art)]);
            health += settler.health;
        }
    }
    if (enemies <= minimum ||
        static_cast<std::int32_t>(health) > static_cast<std::int32_t>(startHealth) / kHealthShareDivisor) {
        return;
    }
    const layout::Player& owner = (&world->players[0])[player];
    CastAt(player, mage, Slot::Third, static_cast<std::uint32_t>(owner.start_x),
           static_cast<std::uint32_t>(owner.start_y));
}

// 0x5960d0: An Amazon computer player's mage casts its first battle spell at a nearby enemy soldier when at least five
// enemies are close.
void AI_CastAmazonSpell24(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                          std::int32_t /*minimum*/) {
    if (enemies < kManyEnemies) {
        return;
    }
    CastAtSettlerNear(player, mage, Side::Enemy, &IsSoldier, Slot::First);
}

// 0x596210: An Amazon computer player's mage casts its second battle spell at a nearby enemy bowman when enough enemies
// are close.
void AI_CastAmazonSpell25(AiGroupOrders* /*self*/, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                          std::int32_t minimum) {
    if (enemies <= minimum) {
        return;
    }
    CastAtSettlerNear(player, mage, Side::Enemy, &IsBowman, Slot::Second);
}

namespace {

enum class Caster : std::uint8_t {
    RomanSpell10,
    RomanSpell11,
    EgyptianSpell12,
    EgyptianSpell13,
    EgyptianSpell15,
    AsianSpell16,
    AsianSpell17,
    AsianSpell14,
    AmazonSpell24,
    AmazonSpell25
};

// Lets a mage cast one of the race's spells (the casters ignore `self`).
void StartCaster(Caster caster, AiGroupOrders* self, std::uint32_t player, std::uint32_t mage, std::int32_t enemies,
                 std::int32_t minimum) {
    switch (caster) {
    case Caster::RomanSpell10: AI_CastRomanSpell10(self, player, mage, enemies, minimum); break;
    case Caster::RomanSpell11: AI_CastRomanSpell11(self, player, mage, enemies, minimum); break;
    case Caster::EgyptianSpell12: AI_CastEgyptianSpell12(self, player, mage, enemies, minimum); break;
    case Caster::EgyptianSpell13: AI_CastEgyptianSpell13(self, player, mage, enemies, minimum); break;
    case Caster::EgyptianSpell15: AI_CastEgyptianSpell15(self, player, mage, enemies, minimum); break;
    case Caster::AsianSpell16: AI_CastAsianSpell16(self, player, mage, enemies, minimum); break;
    case Caster::AsianSpell17: AI_CastAsianSpell17(self, player, mage, enemies, minimum); break;
    case Caster::AsianSpell14: AI_CastAsianSpell14(self, player, mage, enemies, minimum); break;
    case Caster::AmazonSpell24: AI_CastAmazonSpell24(self, player, mage, enemies, minimum); break;
    case Caster::AmazonSpell25: AI_CastAmazonSpell25(self, player, mage, enemies, minimum); break;
    }
}

// A caster CastBattleSpells may start, with the mana bit that allows it.
struct CastOption {
    std::uint32_t bit;
    Caster caster;
};

// Per race, in the order tried.
constexpr CastOption kRomanOptions[] = {{2, Caster::RomanSpell11}, {1, Caster::RomanSpell10}};
constexpr CastOption kEgyptianOptions[] = {
    {2, Caster::EgyptianSpell13}, {4, Caster::EgyptianSpell15}, {1, Caster::EgyptianSpell12}};
constexpr CastOption kAsianOptions[] = {
    {4, Caster::AsianSpell14}, {2, Caster::AsianSpell17}, {1, Caster::AsianSpell16}};
// Original bug, kept: the mana check of slot 1 starts the caster of slot 0 and the other way round.
constexpr CastOption kAmazonOptions[2] = {{2, Caster::AmazonSpell24}, {1, Caster::AmazonSpell25}};

struct RaceOptions {
    const CastOption* options;
    std::size_t count;
    std::size_t slots;  // battle-spell slots whose mana is checked
};

constexpr RaceOptions kRaceOptions[kRaces] = {
    {kRomanOptions, 2, 2}, {kEgyptianOptions, 3, 3}, {kAsianOptions, 3, 3}, {kAmazonOptions, 2, 2}};

// Bit k: the player's mana pays the spell of battle-spell slot k.
std::uint32_t AffordableSlots(const layout::Player& owner, std::uint8_t race, std::size_t slots) {
    const AiCommandSender& sender = g_aiCommandSender;
    const auto mana = static_cast<std::uint32_t>(owner.mana);
    std::uint32_t bits = 0;
    for (std::size_t k = 0; k < slots; ++k) {
        // (the spell number is not range-checked)
        const auto cost = static_cast<std::uint32_t>((&owner.spell_mana[0])[sender.battle_spells[race][k]]);
        if (mana >= cost) {
            bits |= 1u << k;
        }
    }
    return bits;
}

// One mage's turn.
void CastWithMage(AiGroupOrders* self, std::uint32_t player, std::uint32_t mage) {
    const CGameData* world = g_aiMapWorld;
    const layout::Settler& caster = world->settlers[mage];
    const std::uint32_t x = caster.x, y = caster.y;
    const std::uint8_t race = Value(caster.race);
    if (race >= kRaces) {
        return;
    }
    const RaceOptions& raceOptions = kRaceOptions[race];
    const std::uint32_t bits = AffordableSlots((&world->players[0])[player], race, raceOptions.slots);
    if (bits == 0) {
        return;
    }
    const std::int32_t enemies = AI_CountEnemySoldiersNear(&g_aiEnemySearch.get(), x, y, kEnemySearchDistance, player);
    for (std::size_t i = 0; i < raceOptions.count; ++i) {
        const CastOption& option = raceOptions.options[i];
        if ((bits & option.bit) == 0) {
            continue;
        }
        if (static_cast<std::uint16_t>(g_aiMapWorld->Random()) > kCastDrawAbove) {
            StartCaster(option.caster, self, player, mage, enemies, kNoMinimum);
            return;
        }
    }
}

// Which spell each byte of AiCommandSender::battle_spells looks up.
struct SlotSpell {
    std::size_t race;
    std::size_t slot;
    std::uint32_t spell;
};

constexpr SlotSpell kSlotSpells[] = {
    {0, 0, 10}, {0, 1, 11},              // Romans
    {1, 0, 12}, {1, 1, 13}, {1, 2, 15},  // Egyptians
    {2, 0, 16}, {2, 1, 17}, {2, 2, 14},  // Asians
    {3, 0, 24}, {3, 1, 25},              // Amazons
};

constexpr std::size_t kSpellsPerRace = 8;

}  // namespace

void AI_CastBattleSpells(AiGroupOrders* self, std::uint32_t player);

S3RE_FUNCTION(0x005953b0, AI_CastBattleSpells);
S3RE_METHOD(0x00590870, ai::AiCommandSender::InitBattleSpellSlots);

// 0x5953b0: Lets every mage of a computer player cast one of its race's battle spells that the player can pay for, now
// and then (each try about one in four), when enemies are near.
void AI_CastBattleSpells(AiGroupOrders* self, std::uint32_t player) {
    const CGameData* world = g_aiMapWorld;
    std::uint32_t mage = (&world->players[0])[player].settler_lists[Value(SettlerType::Mage)];
    while (mage != 0) {
        CastWithMage(self, player, mage);
        world = g_aiMapWorld;
        mage = world->settlers[mage].next;
    }
}

// 0x590870: Finds, per race, where its battle spells stand in the race's spell list (the index the CastSpell command
// takes); run when the military AI starts or loads its state.
void ai::AiCommandSender::InitBattleSpellSlots() {
    for (const SlotSpell& entry : kSlotSpells) {
        for (std::size_t i = 0; i < kSpellsPerRace; ++i) {
            if (g_raceSpells[entry.race][i] == entry.spell) {
                battle_spells[entry.race][entry.slot] = static_cast<std::uint8_t>(i);
                break;
            }
        }
    }
}

}  // namespace s3re::game
