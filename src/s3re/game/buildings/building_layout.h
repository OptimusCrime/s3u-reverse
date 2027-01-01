#pragma once

// Building layouts. The game's data holds one layout per race and building type (types 1..56 are filled for all four
// races): a header followed by lists of (dx, dy) tile offsets from the building's position, each list ended by a marker:
//   [0]          the number of builders
//   [1]          construction materials: high byte boards, low byte stones
//   ...          (a list not used here)
//   0x80000005   the builders' spots: (dx, dy, the builder's animation)
//   0x80000004   the door, then more tiles that some types clear of their object (see AddBuildingSite)
//   0x80000000   footprint: the tiles the building stands on; they are levelled to one height. First those it blocks ...
//   0x80000001   ... then those that can still be walked on
//   0x80000002   border: tiles around the footprint that must be free but keep their height
//   0x80000003   end
// The offsets are added to a position in 32 bits, so that negative ones wrap.

#include "game/enums/buildings.h"
#include "game/enums/races.h"
#include "game/tables.h"

#include <cstdint>

namespace s3re::game {

class BuildingLayout {
public:
    static constexpr std::uint32_t kFootprint = 0x80000000;
    static constexpr std::uint32_t kBlockedEnd = 0x80000001;
    static constexpr std::uint32_t kBorder = 0x80000002;
    static constexpr std::uint32_t kEnd = 0x80000003;
    static constexpr std::uint32_t kDoor = 0x80000004;
    static constexpr std::uint32_t kBuilderSpots = 0x80000005;

    // (The numbers are not range-checked.)
    BuildingLayout(std::uint32_t race, std::uint32_t type)
        : entries_(g_buildingLayouts[race * kBuildingTypeCount + type]) {}
    BuildingLayout(Race race, BuildingType type) : BuildingLayout(Value(race), Value(type)) {}

    std::uint32_t Builders() const { return entries_[0]; }
    std::uint32_t Boards() const { return entries_[1] >> 8 & 0xff; }
    std::uint32_t Stones() const { return entries_[1] & 0xff; }

    // The list that starts after the first `marker`.
    const std::uint32_t* After(std::uint32_t marker) const {
        const std::uint32_t* entry = entries_;
        while (*entry++ != marker) {
        }
        return entry;
    }

    // visit(dx, dy) for each tile the building blocks.
    template <typename Visit>
    void ForBlockedTiles(Visit visit) const {
        Until(kBlockedEnd, After(kFootprint), visit);
    }

    // visit(dx, dy) for the rest of the footprint and the border.
    template <typename Visit>
    void ForOtherTiles(Visit visit) const {
        Until(kEnd, After(kBlockedEnd), visit);
    }

    // visit(dx, dy) for the whole footprint.
    template <typename Visit>
    void ForFootprint(Visit visit) const {
        Until(kBorder, After(kFootprint), visit);
    }

    // visit(dx, dy) for the border.
    template <typename Visit>
    void ForBorder(Visit visit) const {
        Until(kEnd, After(kBorder), visit);
    }

private:
    // The pairs up to the marker `last`; a marker between two parts is skipped.
    template <typename Visit>
    static void Until(std::uint32_t last, const std::uint32_t* entry, Visit visit) {
        for (; *entry != last; entry += 2) {
            if (*entry == kBlockedEnd || *entry == kBorder) {
                ++entry;
            }
            visit(entry[0], entry[1]);
        }
    }

    const std::uint32_t* entries_;
};

}  // namespace s3re::game
