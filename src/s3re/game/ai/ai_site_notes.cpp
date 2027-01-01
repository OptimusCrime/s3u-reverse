// Whether a computer player already plans a building near a position (Rainer\compGlobs.cpp; re/computer_players.md). The
// same for an economy area: AI_HasSiteNoteInArea (ai_site_queries.cpp).

#include "game/ai/ai_site_notes.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

// Callees, called through their S3.EXE addresses.

constexpr std::uint16_t kGroundRequestNote = 2;  // HOUSE_GROUND_REQUEST_NOTE
constexpr std::uint16_t kBuildHouseNote = 4;     // T_DO_BUILD_HOUSE_NOTE

}  // namespace

std::uint32_t AI_HasSiteNoteNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance);

S3RE_FUNCTION(0x00571c40, AI_HasSiteNoteNear);

// 0x571c40: Whether the computer player already has a building order for this type (or a ground request for another
// type) near a position, so that it doesn't plan two sites close together.
std::uint32_t AI_HasSiteNoteNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance) {
    WrappedPos position;  // (the constructor sets every field)
    position.ConstructXywh(x, y, g_aiMapSizeX, g_aiMapSizeY);
    const auto buildingType = static_cast<std::uint16_t>(type);
    const auto limit = static_cast<std::uint16_t>(distance);
    for (std::size_t id = 0; id < kMaxNotes; ++id) {
        const auto* note = static_cast<const RequestNote*>(g_aiPlayer.get()->notes[id].get());
        if (note == nullptr) {
            continue;
        }
        const bool sameType = note->building_type == buildingType;
        const bool candidate =
            (note->type == kBuildHouseNote && sameType) || (note->type == kGroundRequestNote && !sameType);
        if (candidate && position.Distance(note->x, note->y) <= limit) {
            return 1;
        }
    }
    return 0;
}

}  // namespace s3re::game
