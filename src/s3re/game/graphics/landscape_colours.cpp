#include "game/graphics/landscape_colours.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "msvc6/virtual_class.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using framework::CLandscapeSurface;

namespace {

constexpr std::uint32_t kSlots = 256;  // colours in the landscape colour table
constexpr std::uint32_t kLastSlot = kSlots - 1;

}  // namespace

// Builds a palette for drawing the landscape: returns the palette slot of a colour, adding the colour if it isn't in
// the palette yet (at most 255 colours).
std::uint32_t Landscape_FindOrAddColour(CLandscapeSurface* self, std::uint32_t colour) {
    const auto wanted = static_cast<std::uint16_t>(colour);
    if (wanted == 0) {
        return 0;
    }
    std::vector<std::uint16_t>& table = self->colours;
    for (std::uint32_t slot = 1; slot < kSlots; ++slot) {
        if (table[slot] == wanted) {
            return slot;
        }
    }
    std::uint32_t slot = 1;
    while (slot < kSlots && table[slot] != 0) {
        ++slot;
    }
    if (slot == kSlots) {
        DebugLog(texts::kTooManyColours);
        slot = kLastSlot;  // the table is full: the last slot is overwritten
    }
    table[slot] = wanted;
    return slot;
}

S3RE_FUNCTION(0x0054c940, Landscape_FindOrAddColour);

}  // namespace s3re::game
