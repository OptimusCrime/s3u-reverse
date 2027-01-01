// The request agents' and request notes' constructors (re/computer_players.md). Each note type is handled by the request
// agent of the same number (ai::NoteType, ai::AgentKind).

#include "game/ai/ai_layout.h"
#include "game/ai/ai_map_access.h"
#include "game/call.h"
#include "game/globals.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

using namespace ai;

// ---------------------------------------------------------------- request agents

S3RE_METHOD(0x0057ab50, ai::LocalWareRequestAgent::LocalWareRequestAgent);
S3RE_METHOD(0x005764f0, ai::HouseGroundRequestAgent::HouseGroundRequestAgent);
S3RE_METHOD(0x005787a0, ai::HouseRequestAgent::HouseRequestAgent);
S3RE_METHOD(0x005654b0, ai::DoBuildHouseAgent::DoBuildHouseAgent);

// 0x57ab50: The agent that handles requests for the worker or tool of a building.
ai::LocalWareRequestAgent::LocalWareRequestAgent() : BlackBoardAgent(AgentKind::LocalWareRequest) {}

// 0x5764f0: The agent that finds ground for a requested building.
ai::HouseGroundRequestAgent::HouseGroundRequestAgent() : BlackBoardAgent(AgentKind::HouseGroundRequest) {}

// 0x5787a0: The agent that handles building requests (it asks for ground and goods with sub-notes).
ai::HouseRequestAgent::HouseRequestAgent() : BlackBoardAgent(AgentKind::HouseRequest) {}

// 0x5654b0: The agent that carries out "build this house" orders (it turns them into building requests).
ai::DoBuildHouseAgent::DoBuildHouseAgent() : BlackBoardAgent(AgentKind::DoBuildHouse) {}

// ---------------------------------------------------------------- request notes

namespace {

constexpr std::uint16_t kNoValue = 0xffff;

}  // namespace

S3RE_METHOD(0x00575d60, ai::HouseGroundRequestNote::Init);

// 0x575d60: Sets up a request for ground for a building (made by the house request agent): where the search for a site
// starts, how far it may go, and whether the building needs a military site.
void ai::HouseGroundRequestNote::Init(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                                      std::uint32_t radius) {
    BlackBoardNote::Init(Value(NoteType::HouseGroundRequest));
    building_type = static_cast<std::uint16_t>(buildingType);
    this->x = static_cast<std::uint16_t>(x);
    this->y = static_cast<std::uint16_t>(y);
    value22 = kNoValue;
    state = kNoValue;
    reports = kNoValue;
    spiral.SetSize(g_aiMapSizeX, g_aiMapSizeY);
    spiral.SetPosition(this->x, this->y);
    max_radius = static_cast<std::uint16_t>(radius);
    spiral_ring = 0;
    found = 0;
    skip_check = 0;
    military = AI_SiteKindOf(building_type) == GroundKind::Military ? 1 : 0;
}

// ---------------------------------------------------------------- the note classes

ai::BlackBoardNote::BlackBoardNote() = default;
ai::BlackBoardNote::~BlackBoardNote() noexcept(false) = default;

void BlackBoardNote::Unknown2(std::uint32_t /*value*/) {}
void BlackBoardNote::Unknown3(std::uint32_t /*value*/) {}

S3RE_METHOD(0x0057ab20, ai::LocalWareRequestNote::LocalWareRequestNote);
S3RE_METHOD(0x00578760, ai::HouseRequestNote::HouseRequestNote);
S3RE_METHOD(0x00565470, ai::DoBuildHouseNote::DoBuildHouseNote);

// 0x57ab20: A request for a building's worker or tool (made by the house request agent from its house request).
ai::LocalWareRequestNote::LocalWareRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y) {
    Init(Value(NoteType::LocalWareRequest));
    building_type = static_cast<std::uint16_t>(buildingType);
    this->x = static_cast<std::uint16_t>(x);
    this->y = static_cast<std::uint16_t>(y);
}

// What a house request and a build order have in common.
ai::TrackedRequestNote::TrackedRequestNote(NoteType type, std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                                           std::uint32_t value) {
    Init(Value(type));
    building_type = static_cast<std::uint16_t>(buildingType);
    this->x = static_cast<std::uint16_t>(x);
    this->y = static_cast<std::uint16_t>(y);
    value22 = static_cast<std::uint16_t>(value);
    state = 0;
    reports = 0;
}

// 0x578760: A building request (made by the build-house agent from its order).
ai::HouseRequestNote::HouseRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                                       std::uint32_t value)
    : TrackedRequestNote(NoteType::HouseRequest, buildingType, x, y, value) {}

// 0x565470: An order to build a house (e.g. a small tower to expand the land).
ai::DoBuildHouseNote::DoBuildHouseNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                                       std::uint32_t value)
    : TrackedRequestNote(NoteType::DoBuildHouse, buildingType, x, y, value) {}

ai::HouseGroundRequestNote::HouseGroundRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t radius) {
    Init(buildingType, x, y, radius);
}

// ---------------------------------------------------------------- BLACK_BOARD_NOTE

S3RE_METHOD(0x00565590, BlackBoardNote::~BlackBoardNote);

}  // namespace s3re::game
