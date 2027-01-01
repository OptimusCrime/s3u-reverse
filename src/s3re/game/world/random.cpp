// CGameData::Random: the simulation's random number generator.
//
// Its three 16-bit words of state live inside the world object, so the sequence is part of the game state, which is what makes
// lockstep multiplayer and replays possible. Only the low 16 bits of a seed are used.
//
// The tooling logs every seed with its caller. If the environment variable S3RE_SEED is set (`--seed N`), every seed is
// replaced by N so that two games can start from the same random state.

#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/world/random.h"
#include "game/raw.h"
#include "game/world.h"
#include "registration.h"
#include "log.h"
#include "system/compiler.h"
#include "system/environment_variables.h"

#include <atomic>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

std::uint16_t Ror16(std::uint16_t value) { return static_cast<std::uint16_t>((value >> 1) | (value << 15)); }

}  // namespace

// 0x4feb70: The simulation's random number generator. Everything random in the game world (settler decisions, map
// generation, animations that affect play) draws from it, and because its state lives inside the world object, two
// games with the same seed and the same commands play out identically. That is what makes multiplayer lockstep and our
// replays work.
std::uint16_t CGameData::Random() {
    std::uint16_t* state = random_state;
    const std::uint16_t a = state[0];
    const std::uint16_t b = state[1];
    const std::uint16_t c = state[2];

    const auto result = static_cast<std::uint16_t>((a + b) ^ c);
    const auto t = static_cast<std::uint16_t>(c + b);
    state[0] = result;
    state[1] = Ror16(static_cast<std::uint16_t>(b ^ t));
    state[2] = Ror16(t);
    return result;
}

S3RE_METHOD(0x004feb70, CGameData::Random);

// 0x503880: A random number from 0 to 5, i.e. a random direction on the six-sided tile grid (the low byte of Random() % 6).
// Used when settlers pick a direction to face or wander, and by the landscape update.
std::uint32_t CGameData::RandomBelow6() { return (this->Random() & 0xffu) % 6u; }

S3RE_METHOD(0x00503880, CGameData::RandomBelow6);

// Starts the random number generator from a seed at the beginning of a game (each game gets a different seed).
void CGameData_SeedRandom_Impl(CGameData* world, std::uint32_t seed) {
    std::uint16_t* state = world->random_state;
    state[0] = static_cast<std::uint16_t>(seed);
    state[1] = static_cast<std::uint16_t>(seed + 1000);
    state[2] = static_cast<std::uint16_t>(seed + 2000);
}

namespace {

// S3RE_SEED as a number, or -1 if unset or invalid.
std::int32_t SeedOverride() {
    static const std::int32_t value = [] {
        char text[32] = {};
        const std::uint32_t length = LauncherOption("S3RE_SEED", text, sizeof(text));
        if (length == 0 || length >= sizeof(text)) {
            return -1;
        }
        char* end = nullptr;
        const unsigned long parsed = std::strtoul(text, &end, 0);
        return (end != text && *end == '\0' && parsed <= 0xFFFF) ? static_cast<std::int32_t>(parsed) : -1;
    }();
    return value;
}

}  // namespace

namespace {
std::atomic<std::int32_t> g_lastSeed{-1};
}  // namespace

std::int32_t LastSeed() { return g_lastSeed.load(); }

// With the tooling: logs the seed, applies the override, then seeds.
void CGameData_SeedRandom(CGameData* world, std::uint32_t seed) {
    const std::int32_t forced = SeedOverride();
    if (forced >= 0) {
        S3RE_LOG("CGameData::SeedRandom(world=%p, seed=%u) called from %p; forced to %d", static_cast<void*>(world),
                 seed & 0xFFFF, S3RE_RETURN_ADDRESS(), forced);
        seed = static_cast<std::uint32_t>(forced);
    } else {
        S3RE_LOG("CGameData::SeedRandom(world=%p, seed=%u) called from %p", static_cast<void*>(world), seed & 0xFFFF,
                 S3RE_RETURN_ADDRESS());
    }
    // Settings that change the start of a game besides the seed: whether a random race is drawn from four (Amazons included) or
    // three.
    S3RE_LOG("game settings: random race includes Amazons=%u (config byte %u)",
             static_cast<unsigned>(g_gameSettings->randomRaceAmazons), static_cast<unsigned>(g_config->has_amazons));
    g_lastSeed = static_cast<std::int32_t>(seed & 0xFFFF);
    CGameData_SeedRandom_Impl(world, seed);
}

S3RE_FUNCTION(0x004feb40, CGameData_SeedRandom);

}  // namespace s3re::game
