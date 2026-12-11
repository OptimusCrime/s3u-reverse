// --spell-test <tick> (S3RE_SPELL_TEST): a scripted test of every spell in a
// real game, for the whole-game checks (tools/check_spells.py). Players get
// priests and mana only late in a game (big temple, small temples with
// wine), so no recorded game reached the spells; this tooling gives them to
// every player at once and then casts each spell of the player's race the
// way a human player does, with CastSpell (21) commands.
//
// It changes the game state, identically in original and ours mode (it runs
// on the logic thread after a step, in original mode too, and only reads
// the deterministic world): at the first step that ends with g_gameTick >=
// <tick>, for every active player with a castle:
//   - mana (Player +0x8c) = 1,000,000, so that every cast is paid for;
//   - two priests (SettlerType::Mage 36) made with the game's own
//     CGameData::CreateSettler 0x50c9e0 (as SpawnSettlersAround and the
//     temples do): the "home" priest on the first free tile 4..14 tiles
//     from its own castle, the "forward" priest on the first free tile 4..14
//     tiles from the castle of the next player with a castle (cyclic; a
//     tile is free when it is on the map, has no settler, no object, none of
//     the tile flags 0x0f and land terrain, class != water).
// A spell that needs the forward priest gets a new one made the same way
// just before its cast (the first one is often dead by then: it stands in
// enemy land). Then, at <tick> + 10 + 30 * slot for slot 0..7, every such player sends
// CastSpell for that slot (message [0x21, 21, 12, 0, player, slot, x, y,
// priest], words high byte first, as AI::SendCastSpell 0x590990), pushed on
// the logic thread's queue to the network thread (+0x3c4) like the UI's
// commands, so in single player it runs in the step after (the recorder
// records it like any command). Targets, by the spell (enums/spells.h):
//   - spells on enemies around the target (10 and 24 mark enemy soldiers,
//     11 converts units, 15 disarms bowmen): the forward priest at the
//     enemy castle;
//   - 13 (TeleportEnemies: enemies around the priest to the target) and 28
//     (GoodsBan: piles around the priest to the target): the forward
//     priest, target the own castle;
//   - 7 AddFish: the home priest, the nearest water tile (terrain class 0)
//     within 300 ring offsets of the own castle; 6 BurnTrees: the nearest
//     tree (objects 0x44..0x51); 9 GrowCrops: the nearest crop (0x55..0x6f);
//     the castle if there is none;
//   - every other spell: the home priest, target the own castle.
// The spells' ranges (g_spellCastRange, 25 tiles or unlimited) hold for
// these places. Log lines "spell-test:" in s3re.log.

#include "tooling/spell_test.h"

#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/objects.h"
#include "game/enums/settler_types.h"
#include "game/enums/spells.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "log.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>

namespace s3re::tooling {

namespace {

using game::Spell;
using game::Value;
using U = std::uint32_t;

constexpr std::uintptr_t kPush = 0x004309c0;           // MessageQueue::Push
constexpr std::uintptr_t kCreateSettler = 0x0050c9e0;  // CGameData::CreateSettler(x, y, type, player)
constexpr std::uint8_t kNoOwner = 0xff;
constexpr std::uint8_t kCommandBytes = 12;
constexpr U kSignal = 1;

constexpr std::int32_t kMana = 1000000;
constexpr U kFirstCastDelay = 10;  // ticks after the set-up
constexpr U kCastInterval = 30;    // ticks between a player's casts
constexpr U kSpellSlots = 8;
// Priests stand 4..14 tiles from a castle: outside its footprint, well
// within the spells' range of 25 tiles.
constexpr std::int32_t kPriestMinDistance = 4;
constexpr std::int32_t kPriestMaxDistance = 14;
constexpr U kPriestSearchOffsets = 2000;
constexpr U kTargetSearchOffsets = 300;  // about 10 tiles around the castle
constexpr std::uint8_t kTileFlagsTaken = 0x0f;
// SpellBurnTrees (spells.cpp) sets the trees 0x44..0x51 on fire.
constexpr std::uint8_t kLastBurningTree = 0x51;

// S3RE_SPELL_TEST, or 0 if unset.
U SpellTestTick() {
    static const U value = [] {
        char text[32] = {};
        const DWORD length = GetEnvironmentVariableA("S3RE_SPELL_TEST", text, sizeof(text));
        return (length > 0 && length < sizeof(text)) ? static_cast<U>(std::strtoul(text, nullptr, 10)) : 0U;
    }();
    return value;
}

struct Caster {
    bool active = false;
    U castleX = 0, castleY = 0;
    U enemy = 0;  // the player whose castle the forward priest stands at
    U homePriest = 0, forwardPriest = 0;
};

// Only touched by the logic thread.
bool g_setUp = false;
U g_slotsCast = 0;
Caster g_casters[game::layout::kPlayers];

bool OnMap(const game::CGameData* world, std::int32_t x, std::int32_t y) {
    const auto size = static_cast<std::int32_t>(world->map_size);
    return x >= 0 && y >= 0 && x < size && y < size;
}

// The first ring offset (world+0x110a588, sorted by distance) around (x, y)
// among the first `count` whose tile is on the map and passes `test`; false
// if there is none.
template <typename Test>
bool FindNear(const game::CGameData* world, U x, U y, U count, Test test, U& foundX, U& foundY) {
    for (U i = 0; i < count; ++i) {
        const game::layout::MapOffset& offset = world->offsets[i];
        const std::int32_t tx = static_cast<std::int32_t>(x) + offset.dx;
        const std::int32_t ty = static_cast<std::int32_t>(y) + offset.dy;
        if (!OnMap(world, tx, ty) || !test(offset, world->tiles[tx][ty])) {
            continue;
        }
        foundX = static_cast<U>(tx);
        foundY = static_cast<U>(ty);
        return true;
    }
    return false;
}

bool IsFreeForPriest(const game::layout::MapOffset& offset, const game::layout::Tile& tile) {
    return offset.distance >= kPriestMinDistance && offset.distance <= kPriestMaxDistance && tile.settler == 0 &&
           tile.object == game::kObjectNone && (tile.flags & kTileFlagsTaken) == 0 &&
           (tile.terrain & game::kTerrainClassMask) != game::kTerrainClassWater;
}

// A new priest of `player` on a free tile near (x, y); 0 if none was made.
U MakePriest(game::CGameData* world, U player, U x, U y) {
    U px = 0, py = 0;
    if (!FindNear(world, x, y, kPriestSearchOffsets, IsFreeForPriest, px, py)) {
        return 0;
    }
    using CreateFn = U(__fastcall*)(game::CGameData*, void*, U, U, U, U);
    const U settler =
        reinterpret_cast<CreateFn>(kCreateSettler)(world, nullptr, px, py, Value(game::SettlerType::Mage), player);
    S3RE_LOG("spell-test: player %u: priest %u at %u,%u", player, settler, px, py);
    return settler;
}

// The player's home: its castle, else its first military building, else
// its start position (Player +0x10 / +0x14) if that is on the map.
bool FindHome(const game::CGameData* world, U player, U& x, U& y) {
    bool military = false;
    for (U n = 1; n <= world->building_high_water; ++n) {
        const game::layout::Building& building = world->buildings[n];
        if (building.owner != player || building.owner == kNoOwner) {
            continue;
        }
        const game::BuildingType type = game::TypeOf(building);
        if (type == game::BuildingType::Castle) {
            x = building.x;
            y = building.y;
            return true;
        }
        if (!military && (type == game::BuildingType::SmallTower || type == game::BuildingType::LargeTower)) {
            military = true;
            x = building.x;
            y = building.y;
        }
    }
    if (military) {
        return true;
    }
    const game::layout::Player& record = world->players[player];
    if (OnMap(world, record.start_x, record.start_y)) {
        x = static_cast<U>(record.start_x);
        y = static_cast<U>(record.start_y);
        return true;
    }
    return false;
}

void SetUp(game::CGameData* world) {
    S3RE_LOG("spell-test: set-up at tick %lu", static_cast<unsigned long>(game::g_gameTick));
    for (U n = 1; n <= world->building_high_water; ++n) {
        const game::layout::Building& building = world->buildings[n];
        S3RE_LOG("spell-test: building %u: owner %u, type %u at %u,%u", n, building.owner, building.art, building.x,
                 building.y);
    }
    for (U p = 0; p < game::layout::kPlayers; ++p) {
        Caster& caster = g_casters[p];
        caster.active =
            world->players[p].active != 0 && FindHome(world, p, caster.castleX, caster.castleY);
    }
    for (U p = 0; p < game::layout::kPlayers; ++p) {
        Caster& caster = g_casters[p];
        if (!caster.active) {
            continue;
        }
        caster.enemy = p;
        for (U step = 1; step < game::layout::kPlayers; ++step) {
            const U other = (p + step) % game::layout::kPlayers;
            if (g_casters[other].active) {
                caster.enemy = other;
                break;
            }
        }
        world->players[p].mana = kMana;
        caster.homePriest = MakePriest(world, p, caster.castleX, caster.castleY);
        const Caster& enemy = g_casters[caster.enemy];
        caster.forwardPriest = MakePriest(world, p, enemy.castleX, enemy.castleY);
        S3RE_LOG("spell-test: player %u (race %d): castle %u,%u, mana %d, enemy %u (castle %u,%u)", p,
                 world->players[p].race, caster.castleX, caster.castleY, kMana, caster.enemy, enemy.castleX,
                 enemy.castleY);
    }
}

void PushCast(game::CLogicThread* self, U player, U slot, U x, U y, U priest) {
    alignas(4) std::uint8_t message[kCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::CastSpell);
    message[2] = kCommandBytes;
    message[4] = static_cast<std::uint8_t>(player);
    message[5] = static_cast<std::uint8_t>(slot);
    message[6] = static_cast<std::uint8_t>(x >> 8);
    message[7] = static_cast<std::uint8_t>(x);
    message[8] = static_cast<std::uint8_t>(y >> 8);
    message[9] = static_cast<std::uint8_t>(y);
    message[10] = static_cast<std::uint8_t>(priest >> 8);
    message[11] = static_cast<std::uint8_t>(priest);
    using Fn = void(__fastcall*)(void* queue, void* edx, const std::uint8_t* dwords, U count, U signal);
    reinterpret_cast<Fn>(kPush)(self->toNet, nullptr, message, kCommandBytes / 4, kSignal);
}

// Where to cast `spell` for `caster`, and with which priest.
void ChooseTarget(const game::CGameData* world, const Caster& caster, Spell spell, U& x, U& y, U& priest,
                  bool& forward) {
    const Caster& enemy = g_casters[caster.enemy];
    x = caster.castleX;
    y = caster.castleY;
    priest = caster.homePriest;
    forward = false;
    switch (spell) {
    case Spell::Spell10:
    case Spell::Spell11:
    case Spell::Spell15:
    case Spell::Spell24:
        x = enemy.castleX;
        y = enemy.castleY;
        priest = caster.forwardPriest;
        forward = true;
        return;
    case Spell::Spell13:
    case Spell::GoodsBan:
        priest = caster.forwardPriest;
        forward = true;
        return;
    case Spell::AddFish:
        FindNear(world, caster.castleX, caster.castleY, kTargetSearchOffsets,
                 [](const game::layout::MapOffset&, const game::layout::Tile& tile) {
                     return (tile.terrain & game::kTerrainClassMask) == game::kTerrainClassWater;
                 },
                 x, y);
        return;
    case Spell::BurnTrees:
        FindNear(world, caster.castleX, caster.castleY, kTargetSearchOffsets,
                 [](const game::layout::MapOffset&, const game::layout::Tile& tile) {
                     return tile.object >= game::kObjectFirstTree && tile.object <= kLastBurningTree;
                 },
                 x, y);
        return;
    case Spell::GrowCrops:
        FindNear(world, caster.castleX, caster.castleY, kTargetSearchOffsets,
                 [](const game::layout::MapOffset&, const game::layout::Tile& tile) {
                     return tile.object >= game::kObjectGrainSown && tile.object <= game::kObjectRiceDone;
                 },
                 x, y);
        return;
    default:
        return;
    }
}

void CastSlot(game::CLogicThread* self, U slot) {
    game::CGameData* world = self->world;
    for (U p = 0; p < game::layout::kPlayers; ++p) {
        Caster& caster = g_casters[p];
        if (!caster.active) {
            continue;
        }
        const auto race = static_cast<U>(world->players[p].race);
        const Spell spell = static_cast<Spell>(game::g_raceSpells[race][slot]);
        U x = 0, y = 0, priest = 0;
        bool forward = false;
        ChooseTarget(world, caster, spell, x, y, priest, forward);
        if (forward) {
            // A priest in enemy land doesn't live long (soldiers, the enemy's
            // spells): a new one for each cast that needs it.
            const Caster& enemy = g_casters[caster.enemy];
            caster.forwardPriest = MakePriest(world, p, enemy.castleX, enemy.castleY);
            priest = caster.forwardPriest;
        }
        PushCast(self, p, slot, x, y, priest);
        S3RE_LOG("spell-test: tick %lu: player %u casts slot %u (spell %u) at %u,%u with priest %u (mana %d)",
                 static_cast<unsigned long>(game::g_gameTick), p, slot, Value(spell), x, y, priest,
                 world->players[p].mana);
    }
}

}  // namespace

void SpellTestIfDue(game::CLogicThread* self) {
    const U at = SpellTestTick();
    if (at == 0 || self->world == nullptr || g_slotsCast >= kSpellSlots || game::g_gameTick < at) {
        return;
    }
    if (!g_setUp) {
        g_setUp = true;
        SetUp(self->world);
        return;
    }
    if (game::g_gameTick >= at + kFirstCastDelay + kCastInterval * g_slotsCast) {
        CastSlot(self, g_slotsCast);
        ++g_slotsCast;
    }
}

}  // namespace s3re::tooling
