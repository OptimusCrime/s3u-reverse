// Per-player data in the world object.
//
// Player records: 20 records of 0x148 bytes at world+0x11943dc (world.h).
// At record+0xdc (world+0x11944b8) is an array of 16-bit counters, indexed
// by a small number (goods or settler types; not settled yet).
//
// CGameData::AddPlayerCounter (0x004ffb00): (player, index,
// amount) adds the low 16 bits of `amount` to counter[index] of `player`.
// Does nothing for player 0xFF ("nobody") or while the byte flag at
// world+0x2d250 is set.
// CGameData::SubtractPlayerCounter (0x004ffb40): same arguments and
// conditions; subtracts `amount`, but stores 0 if `amount` (compared as an
// unsigned 32-bit value) is larger than the counter.
// Both: thiscall, three stack arguments, ret 0xc. Some callers only overwrite
// AL after the call, so EAX is reproduced exactly (see the functions).
//
// CGameData::ClearPlayerListLengths (0x0050c9c0): zeroes 200 int32 at
// world+0x11940bc: the lengths of 20 players x 10 lists whose entries
// (uint16, up to 100 each) are at world+0x118a47c; ExecuteCommands sets them
// (command 3). thiscall, no arguments, plain ret; EAX ends up 0.

#include "game/world.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Player;

constexpr std::uint32_t kNoPlayer = 0xff;

// The original's index arithmetic: index + player * 164 (164 words = 0x148
// bytes per record), 32-bit. The low 16 bits of the result show up in
// SubtractPlayerCounter's EAX.
std::uint32_t CounterIndex(std::uint32_t player, std::uint32_t index) {
    return index + player * static_cast<std::uint32_t>(sizeof(Player) / 2);
}

// Player::goods[index] of `player`: the same 32-bit address as the original's
// world + 0x11944b8 + CounterIndex(player, index) * 2 (index is not checked).
std::uint16_t* Counter(CGameData* world, std::uint32_t player, std::uint32_t index) {
    return &world->players[player].goods[index];
}

bool CountersFrozen(CGameData* world, std::uint32_t player) {
    return player == kNoPlayer || world->counters_disabled != 0;
}

}  // namespace

using PlayerCounterFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx,
                                                   std::uint32_t player, std::uint32_t index,
                                                   std::uint32_t amount);
using ClearFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx);

// EAX: `player` when nothing is done, else the counter's address.
// Purpose: Adds to one of a player's per-goods counters (how much of each kind of goods the player has).
// Used when goods are produced or picked up.
void __fastcall CGameData_AddPlayerCounter(CGameData* world, void* /*edx*/,
                                                    std::uint32_t player, std::uint32_t index,
                                                    std::uint32_t amount) {
    if (CountersFrozen(world, player)) {
        return;
    }
    std::uint16_t* counter = Counter(world, player, index);
    *counter = static_cast<std::uint16_t>(*counter + amount);
}

// EAX: `player` when nothing is done; otherwise the original has the slot
// number in EAX with its low 16 bits replaced by the old counter value, minus
// `amount` if that was subtracted.
// Purpose: Takes away from one of a player's per-goods counters, never going below zero. Used when goods
// are used up.
std::uint32_t __fastcall CGameData_SubtractPlayerCounter(CGameData* world, void* /*edx*/,
                                                         std::uint32_t player,
                                                         std::uint32_t index,
                                                         std::uint32_t amount) {
    if (CountersFrozen(world, player)) {
        return player;
    }
    const std::uint32_t slot = CounterIndex(player, index);
    std::uint16_t* counter = Counter(world, player, index);
    const std::uint32_t eax = (slot & 0xffff0000u) | *counter;
    if (amount > *counter) {
        *counter = 0;
        return eax;
    }
    *counter = static_cast<std::uint16_t>(*counter - amount);
    return eax - amount;
}

// Purpose: Empties the ten per-player lists of settlers (probably lists of settlers assigned to tasks) for
// all players, at the start of a game.
void __fastcall CGameData_ClearPlayerListLengths(CGameData* world, void* /*edx*/) {
    std::memset(world->active_settler_counts, 0, sizeof(world->active_settler_counts));
}

S3RE_HOOK(0x004ffb00, CGameData_AddPlayerCounter, decltype(&CGameData_AddPlayerCounter),
          Original_CGameData_AddPlayerCounter, CGameData_AddPlayerCounter);
S3RE_HOOK(0x004ffb40, CGameData_SubtractPlayerCounter, PlayerCounterFn,
          Original_CGameData_SubtractPlayerCounter, CGameData_SubtractPlayerCounter);
S3RE_HOOK(0x0050c9c0, CGameData_ClearPlayerListLengths, decltype(&CGameData_ClearPlayerListLengths),
          Original_CGameData_ClearPlayerListLengths, CGameData_ClearPlayerListLengths);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kTestCounters = 64;  // indices tried per player
// Player 0's counters, start of the compared window.
constexpr std::size_t kPlayerCounters = offsetof(CGameData, players) + offsetof(Player, goods);
constexpr std::size_t kCountersWorld =
    kPlayerCounters + 19 * sizeof(Player) + kTestCounters * 2 + 0x100;

void ComparePlayerCounter(test::Context& ctx, PlayerCounterFn original,
                          PlayerCounterFn candidate, int cases) {
    test::WorldPair worlds(ctx, kCountersWorld);
    for (int i = 0; i < cases; ++i) {
        std::uint32_t player = ctx.rng().Below(20);
        if (ctx.rng().Chance(1, 10)) {
            player = kNoPlayer;
        }
        const std::uint32_t index = ctx.rng().Below(kTestCounters);
        std::uint32_t amount;
        switch (ctx.rng().Below(4)) {
        case 0:
            amount = ctx.rng().Next32();
            break;
        case 1:
            amount = 0x10000u + ctx.rng().Below(4);  // only the low 16 bits are added
            break;
        default:
            amount = ctx.rng().Below(200);
            break;
        }
        const std::uint8_t disabled = ctx.rng().Chance(1, 8) ? 1 : 0;
        worlds.Both([&](CGameData* w) { w->counters_disabled = disabled; });
        // Small counters half the time, so subtraction hits the floor.
        if (player != kNoPlayer && ctx.rng().Chance(1, 2)) {
            const auto value = static_cast<std::uint16_t>(ctx.rng().Below(300));
            worlds.Both([&](CGameData* w) { *Counter(w, player, index) = value; });
        }
        // Return values that are addresses differ between the two buffers;
        // compare them relative to the buffer.
        auto relative = [](std::uint32_t value, CGameData* world) {
            const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));
            return value - base;
        };
        const std::uint32_t expected = original(worlds.original(), nullptr, player, index, amount);
        const std::uint32_t actual = candidate(worlds.ours(), nullptr, player, index, amount);
        const bool isAddress = expected > 0x10000u && actual > 0x10000u &&
                               relative(expected, worlds.original()) < kCountersWorld;
        bool same = isAddress ? S3RE_EXPECT_EQ(relative(expected, worlds.original()),
                                               relative(actual, worlds.ours()))
                              : S3RE_EXPECT_EQ(expected, actual);
        same &= (i % 128 == 127) ? worlds.Checkpoint(ctx)
                                 : worlds.Same(ctx, kPlayerCounters, kCountersWorld -
                                                                         kPlayerCounters);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: player %u, index %u, amount 0x%08x", i,
                     player, index, amount);
            return;
        }
    }
    worlds.Checkpoint(ctx);
}

// Wrong: ignores the "world update disabled" flag.
std::uint32_t __fastcall WrongAddPlayerCounter(CGameData* world, void* edx, std::uint32_t player,
                                               std::uint32_t index, std::uint32_t amount) {
    const std::uint8_t flag = world->counters_disabled;
    world->counters_disabled = 0;
    CGameData_AddPlayerCounter(world, edx, player, index, amount);
    const std::uint32_t result = 0;
    world->counters_disabled = flag;
    return result;
}

// Wrong: lets the counter wrap instead of stopping at 0.
std::uint32_t __fastcall WrongSubtractPlayerCounter(CGameData* world, void* /*edx*/,
                                                    std::uint32_t player, std::uint32_t index,
                                                    std::uint32_t amount) {
    if (CountersFrozen(world, player)) {
        return player;
    }
    const std::uint32_t slot = CounterIndex(player, index);
    std::uint16_t* counter = Counter(world, player, index);
    const std::uint32_t eax = (slot & 0xffff0000u) | *counter;
    *counter = static_cast<std::uint16_t>(*counter - amount);
    return eax - amount;
}

void CompareClearLists(test::Context& ctx, ClearFn candidate, int cases) {
    constexpr std::size_t kLengths = offsetof(CGameData, active_settler_counts);
    const std::size_t size = kLengths + sizeof(CGameData::active_settler_counts) + 0x100;
    test::WorldPair worlds(ctx, size);
    for (int i = 0; i < cases; ++i) {
        // Random bytes around the lengths (0x40 before to 0x100 after).
        ctx.rng().Fill(worlds.originalBytes() + kLengths - 0x40, 0x400);
        std::memcpy(worlds.oursBytes() + kLengths - 0x40, worlds.originalBytes() + kLengths - 0x40,
                    0x400);
        bool same = S3RE_EXPECT_EQ((Original_CGameData_ClearPlayerListLengths(worlds.original(),
                                                                             nullptr), 0u),
                                   candidate(worlds.ours(), nullptr));
        same &= worlds.Checkpoint(ctx);
        if (!same) {
            return;
        }
    }
}

// Wrong: clears one entry too few.
std::uint32_t __fastcall WrongClearPlayerListLengths(CGameData* world, void* /*edx*/) {
    std::memset(world->active_settler_counts, 0,
                sizeof(world->active_settler_counts) - sizeof(std::int32_t));
    return 0;
}

}  // namespace

S3RE_TEST(CGameData_AddPlayerCounter_MatchesOriginal) {
    ComparePlayerCounter(ctx, test::AnyFunction(Original_CGameData_AddPlayerCounter), test::AnyFunction(&CGameData_AddPlayerCounter),
                         20000);
}

S3RE_TEST(CGameData_AddPlayerCounter_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ComparePlayerCounter(probe, test::AnyFunction(Original_CGameData_AddPlayerCounter), &WrongAddPlayerCounter,
                         2000);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(CGameData_SubtractPlayerCounter_MatchesOriginal) {
    ComparePlayerCounter(ctx, Original_CGameData_SubtractPlayerCounter,
                         &CGameData_SubtractPlayerCounter, 20000);
}

S3RE_TEST(CGameData_SubtractPlayerCounter_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ComparePlayerCounter(probe, Original_CGameData_SubtractPlayerCounter,
                         &WrongSubtractPlayerCounter, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(CGameData_ClearPlayerListLengths_MatchesOriginal) {
    CompareClearLists(ctx, test::AnyFunction(&CGameData_ClearPlayerListLengths), 20);
}

S3RE_TEST(CGameData_ClearPlayerListLengths_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareClearLists(probe, &WrongClearPlayerListLengths, 3);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
