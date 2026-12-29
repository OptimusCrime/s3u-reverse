// Whether a computer player already plans a building near a position
// (computer players A2, session 53; Rainer\compGlobs.cpp;
// re/computer_players.md). The distance variant of AI_HasSiteNoteInArea
// 0x571d00 (ai_site_queries.cpp).
//
//   0x00571c40 AI::HasSiteNoteNear(type, x, y, distance) fastcall (CX = the
//              building type, EDX = x; stack y, distance), ret 8: an
//              AI::WrappedPos on the AI's map size (constructor 0x597090
//              with x, y, g_aiMapSizeX, g_aiMapSizeY) measures the
//              distance; over the current computer player's 300 notes
//              (g_aiPlayer): a build-house note (type 4) of the same
//              building type, or a ground request (type 2) for another
//              type, whose position (+0x1e / +0x20) is at most `distance`
//              away (WrappedPos::Distance 0x5971f0, AX; 16-bit unsigned
//              compare with the distance's low word) -> 1. Else 0.
//              Callers MakeBuildOrders 0x56cd90 / 0x57ce90 and
//              T_SAFETY_AGENT 0x5868a0.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

// Callees, called through their S3.EXE addresses.

constexpr std::uint16_t kGroundRequestNote = 2;  // HOUSE_GROUND_REQUEST_NOTE
constexpr std::uint16_t kBuildHouseNote = 4;     // T_DO_BUILD_HOUSE_NOTE

}  // namespace

std::uint32_t __fastcall AI_HasSiteNoteNear(std::uint32_t type, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t distance);

using HasNoteNearFn = decltype(&AI_HasSiteNoteNear);
S3RE_HOOK(0x00571c40, AI_HasSiteNoteNear, HasNoteNearFn, Original_AI_HasSiteNoteNear, AI_HasSiteNoteNear);

// Purpose: Whether the computer player already has a building order for
// this type (or a ground request for another type) near a position, so that
// it doesn't plan two sites close together.
std::uint32_t __fastcall AI_HasSiteNoteNear(std::uint32_t type, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t distance) {
    WrappedPos position;  // (the constructor sets every field)
    position.ConstructXywh(x, y, g_aiMapSizeX, g_aiMapSizeY);
    const auto buildingType = static_cast<std::uint16_t>(type);
    const auto limit = static_cast<std::uint16_t>(distance);
    for (std::size_t id = 0; id < kMaxNotes; ++id) {
        const auto* note = static_cast<const RequestNote *>(g_aiPlayer.get()->notes[id]);
        if (note == nullptr) {
            continue;
        }
        const bool sameType = note->building_type == buildingType;
        const bool candidate = (note->type == kBuildHouseNote && sameType) ||
                               (note->type == kGroundRequestNote && !sameType);
        if (candidate && position.Distance(note->x, note->y) <= limit) {
            return 1;
        }
    }
    return 0;
}

}  // namespace s3re::game
