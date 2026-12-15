// Small GameSettings members the network code uses, and the team vector's
// resize (Dirk\GameParams.cpp's neighbourhood, before LobbyDialogs.cpp;
// wip/netdialogs-r15). thiscall; layout in game_settings_layout.h.
//
// GameSettings_ClearSlotInfosRequested (0x004373b0; was Net_sub_4373b0):
//   slot_infos_requested (+0x8c) = 0 (Net_sub_4718b0 after sending them).
//   EAX: the caller's.
// GameSettings_LocalNetId (0x004373f0; was Net_sub_4373f0): +0xac.
// GameSettings_SavedTickAndSeed (0x00437430; was Net_sub_437430): (dword*
//   tick, word* seed) ret 8: *tick = +0xc0, *seed = +0xc4 (CNetSession::OnCreatePlayer 0x470490).
//   EAX: the low word is the seed, the rest from the tick.
// TeamVector_ResizeClampLength (0x004382a0; was GameSetup_sub_4382a0): (n) ret 4: the
//   Watcom vector's base resize 0x437d00(n); when it succeeds, a length
//   (+0x14) above n (unsigned) is clamped to n. EAX: the base resize's.

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/game_settings_vectors.cpp
std::uint32_t __fastcall TeamVector_Resize(watcom::VectorBase* self, void*, std::uint32_t n);

namespace {

constexpr std::uintptr_t kTeamVectorBaseResize = 0x00437d00;  // WCValSortedVector<Dirk::CTeam>::resize (ours)

using Member0 = std::uint32_t(__fastcall*)(GameSettings* self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t a, std::uint32_t b);

GameSettings* Settings(std::uintptr_t self) {
    return reinterpret_cast<GameSettings*>(self);
}

}  // namespace

// Purpose: Clears the "slot infos requested" flag after they were sent.
std::uint32_t __fastcall GameSettings_ClearSlotInfosRequested(GameSettings* self, void*) {
    self->slot_infos_requested = 0;
    return 0;  // EAX: the caller's in the original (no caller reads it)
}

// Purpose: The local player's network id.
std::uint32_t __fastcall GameSettings_LocalNetId(GameSettings* self, void*) {
    return self->local_net_id;
}

// Purpose: A loaded savegame's tick and random word, for the network
// session's start.
std::uint32_t __fastcall GameSettings_SavedTickAndSeed(GameSettings* self, void*, std::uint32_t tick,
                                                       std::uint32_t seed) {
    const GameSettings* const settings = self;
    const std::uint32_t savedTick = settings->saved_tick;
    *reinterpret_cast<std::uint32_t*>(tick) = savedTick;
    const std::uint16_t savedSeed = settings->saved_seed;
    *reinterpret_cast<std::uint16_t*>(seed) = savedSeed;
    return (savedTick & 0xffff0000u) | savedSeed;
}

// Purpose: Resizes the team vector, shortening its length when it shrinks.
std::uint32_t __fastcall TeamVector_ResizeClampLength(std::uintptr_t self, void*, std::uint32_t n) {
    const std::uint32_t resized =
        S3RE_CALL(kTeamVectorBaseResize, TeamVector_Resize)(reinterpret_cast<watcom::VectorBase*>(self), nullptr, n);
    watcom::VectorBase* const vector = reinterpret_cast<watcom::VectorBase*>(self);
    if (resized != 0 && vector->length > n) {
        vector->length = n;
    }
    return resized;
}

S3RE_HOOK(0x004373b0, GameSettings_ClearSlotInfosRequested, decltype(&GameSettings_ClearSlotInfosRequested), Original_GameSettings_ClearSlotInfosRequested,
          GameSettings_ClearSlotInfosRequested);
S3RE_HOOK(0x004373f0, GameSettings_LocalNetId, decltype(&GameSettings_LocalNetId), Original_GameSettings_LocalNetId, GameSettings_LocalNetId);
S3RE_HOOK(0x00437430, GameSettings_SavedTickAndSeed, decltype(&GameSettings_SavedTickAndSeed), Original_GameSettings_SavedTickAndSeed,
          GameSettings_SavedTickAndSeed);
S3RE_HOOK(0x004382a0, TeamVector_ResizeClampLength, Member1, Original_TeamVector_ResizeClampLength,
          TeamVector_ResizeClampLength);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis in a random buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kOther = 0x2800;

void NoSetup(test::Rng&, std::uint8_t*) {}

template <typename Fn, typename Call>
void Pair(test::Context& ctx, const char* name, int cases, void (*setup)(test::Rng&, std::uint8_t*), Fn original,
          Fn ours, Call call, std::uint32_t mask = 0xffffffffu, kit::Effect effect = nullptr) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, effect);
}

struct Functions {
    Member2 savedTick = &GameSettings_SavedTickAndSeed;
    Member1 resize = &TeamVector_ResizeClampLength;
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(test::AnyPointer(base + kThis), nullptr); };
    Pair(ctx, "ClearSlotInfosRequested", cases, NoSetup, Original_GameSettings_ClearSlotInfosRequested,
         Member0{&GameSettings_ClearSlotInfosRequested}, m0, 0);
    Pair(ctx, "LocalNetId", cases, NoSetup, Original_GameSettings_LocalNetId, Member0{&GameSettings_LocalNetId}, m0);
    Pair(ctx, "SavedTickAndSeed", cases, NoSetup, Original_GameSettings_SavedTickAndSeed, f.savedTick,
         [](Member2 fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t at = static_cast<std::uint32_t>(base + kOther + r.Below(8));
             return fn(test::AnyPointer(base + kThis), nullptr, at, at + 5 + r.Below(3));
         });
    kit::Stubs stubs;
    stubs.This<kTeamVectorBaseResize, 1>();
    const kit::Effect sometimesFails = [](const kit::Call& call, const std::uint32_t*) -> std::uint32_t {
        return (call.args[0] & 3) == 0 ? 0 : call.args[0] * 7 + 1;
    };
    Pair(ctx, "TeamVector_ResizeClampLength", cases,
         [](test::Rng& r, std::uint8_t* b) { kit::Put(b, kThis + 0x14, static_cast<std::uint32_t>(r.Range(-2, 40))); },
         Original_TeamVector_ResizeClampLength, f.resize,
         [](Member1 fn, std::uintptr_t base, test::Rng& r) {
             return fn(base + kThis, nullptr, static_cast<std::uint32_t>(r.Range(-2, 40)));
         },
         0xffffffffu, sometimesFails);
}

std::uint32_t __fastcall WrongSavedTick(std::uintptr_t self, void* edx, std::uint32_t tick, std::uint32_t seed) {
    GameSettings_SavedTickAndSeed(test::AnyPointer(self), edx, tick, seed);
    return Settings(self)->saved_tick;
}
std::uint32_t __fastcall WrongResize(GameSettings* self, void*, std::uint32_t n) {
    const std::uint32_t resized = S3RE_CALL(kTeamVectorBaseResize, TeamVector_Resize)(reinterpret_cast<watcom::VectorBase*>(self), nullptr, n);
    watcom::VectorBase* const vector = reinterpret_cast<watcom::VectorBase*>(self);
    if (resized != 0 && static_cast<std::int32_t>(vector->length) > static_cast<std::int32_t>(n)) {
        vector->length = n;
    }
    return resized;
}

}  // namespace

S3RE_TEST(GameSettingsNet_MatchOriginal) {
    CompareAll(ctx, Functions{}, 300);
}

S3RE_TEST(GameSettingsNet_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 2; ++k) {
        Functions wrong;
        if (k == 0) {
            wrong.savedTick = test::AnyFunction(&WrongSavedTick);
        } else {
            wrong.resize = test::AnyFunction(&WrongResize);
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
