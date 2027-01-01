#include "containers/dictionary.h"

#include "game/globals.h"
#include "msvc6/random.h"

#include <cstdint>

namespace s3re::containers {

using game::g_skipListRandomBits;
using game::g_skipListRandomBitsLeft;

// The original's WCSkipNonTempBase::base_random_level 0x60bca0: a level more as long as two random bits are both 0
// (one of four); a random number has bits for seven such steps.
void DrawEntryLevel() {
    constexpr std::uint32_t kStepMask = 3;
    constexpr std::uint32_t kStepBits = 2;
    constexpr std::int32_t kStepsPerNumber = 7;
    std::uint32_t step = 0;
    do {
        step = g_skipListRandomBits & kStepMask;
        g_skipListRandomBits = g_skipListRandomBits >> kStepBits;
        g_skipListRandomBitsLeft = g_skipListRandomBitsLeft - 1;
        if (g_skipListRandomBitsLeft <= 0) {  // (below 0 only without the game's start, in a unit test)
            g_skipListRandomBits = msvc6::Rand();
            g_skipListRandomBitsLeft = kStepsPerNumber;
        }
    } while (step == 0);
}

}  // namespace s3re::containers
