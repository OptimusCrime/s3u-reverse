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
#include "hooks.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/game_settings_vectors.cpp
std::uint32_t __fastcall TeamVector_Resize(TeamVector* self, void*, std::uint32_t n);

namespace {

constexpr std::uintptr_t kTeamVectorBaseResize = 0x00437d00;  // WCValSortedVector<Dirk::CTeam>::resize (ours)

using Member0 = std::uint32_t(__fastcall*)(GameSettings* self, void* edx);
using Member2 = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t a, std::uint32_t b);

GameSettings* Settings(GameSettings* self) {
    return self;
}

}  // namespace

// Purpose: Clears the "slot infos requested" flag after they were sent.
void __fastcall GameSettings_ClearSlotInfosRequested(GameSettings* self, void*) {
    self->slot_infos_requested = 0;
}

// Purpose: The local player's network id.
std::uint32_t __fastcall GameSettings_LocalNetId(GameSettings* self, void*) {
    return self->local_net_id;
}

// Purpose: A loaded savegame's tick and random word, for the network
// session's start.
void __fastcall GameSettings_SavedTickAndSeed(GameSettings* self, void*, std::uint32_t* tick,
                                                       std::uint16_t* seed) {
    const GameSettings* const settings = self;
    const std::uint32_t savedTick = settings->saved_tick;
    *tick = savedTick;
    const std::uint16_t savedSeed = settings->saved_seed;
    *seed = savedSeed;
}

// Purpose: Resizes the team vector, shortening its length when it shrinks.
std::uint32_t __fastcall TeamVector_ResizeClampLength(TeamVector* vector, void*, std::uint32_t n) {
    const std::uint32_t resized =
        S3RE_CALL(kTeamVectorBaseResize, TeamVector_Resize)(vector, nullptr, n);
    if (resized != 0 && vector->length > n) {
        vector->length = n;
    }
    return resized;
}

S3RE_HOOK(0x004373b0, GameSettings_ClearSlotInfosRequested,decltype(&GameSettings_ClearSlotInfosRequested), Original_GameSettings_ClearSlotInfosRequested,
          GameSettings_ClearSlotInfosRequested);
S3RE_HOOK(0x004373f0, GameSettings_LocalNetId, decltype(&GameSettings_LocalNetId), Original_GameSettings_LocalNetId, GameSettings_LocalNetId);
S3RE_HOOK(0x00437430, GameSettings_SavedTickAndSeed,decltype(&GameSettings_SavedTickAndSeed), Original_GameSettings_SavedTickAndSeed,
          GameSettings_SavedTickAndSeed);
using Member1 = decltype(&TeamVector_ResizeClampLength);
S3RE_HOOK(0x004382a0, TeamVector_ResizeClampLength, Member1, Original_TeamVector_ResizeClampLength,
          TeamVector_ResizeClampLength);

}  // namespace s3re::game
