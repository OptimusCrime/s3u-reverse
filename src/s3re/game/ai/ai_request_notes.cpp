// The request agents' and request notes' constructors (re/computer_players.md). Each note type is handled by the request
// agent of the same number (ai::NoteType, ai::AgentKind).

#include "game/ai/ai_helpers.h"
#include "game/ai/ai_layout.h"
#include "game/ai/ai_map_access.h"
#include "game/call.h"
#include "game/globals.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// ai_helpers.cpp, ai_computer_player.cpp

using namespace ai;

std::uint32_t LOCAL_WARE_REQUEST_AGENT_Init(ai::LocalWareRequestAgent* self);
std::uint32_t HOUSE_GROUND_REQUEST_AGENT_Init(ai::HouseGroundRequestAgent* self);
std::uint32_t HOUSE_REQUEST_AGENT_Init(ai::HouseRequestAgent* self);
std::uint32_t T_DO_BUILD_HOUSE_AGENT_Init(ai::DoBuildHouseAgent* self);
void LOCAL_WARE_REQUEST_NOTE_Init(ai::LocalWareRequestNote* self, std::uint32_t type, std::uint32_t x, std::uint32_t y);
void HOUSE_REQUEST_NOTE_Init(ai::HouseRequestNote* self, std::uint32_t type, std::uint32_t x, std::uint32_t y,
                             std::uint32_t value);
void T_DO_BUILD_HOUSE_NOTE_Init(ai::DoBuildHouseNote* self, std::uint32_t type, std::uint32_t x, std::uint32_t y,
                                std::uint32_t value);

namespace {

void SetKind(BlackBoardAgent* self, AgentKind kind) { BLACK_BOARD_AGENT_Init(self, Value(kind)); }

// 0x578760 / T_DO_BUILD_HOUSE_NOTE::Init: the four words and two cleared ones after Init.
void SetRequest(TrackedRequestNote* note, NoteType type, std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                std::uint32_t value) {
    note->BlackBoardNote::Init(Value(type));
    note->building_type = static_cast<std::uint16_t>(buildingType);
    note->x = static_cast<std::uint16_t>(x);
    note->y = static_cast<std::uint16_t>(y);
    note->value22 = static_cast<std::uint16_t>(value);
    note->state = 0;
    note->reports = 0;
}

}  // namespace

// ---------------------------------------------------------------- request agents

S3RE_FUNCTION(0x0057ab50, LOCAL_WARE_REQUEST_AGENT_Init);

// 0x57ab50: Sets up the agent that handles requests for goods at a building site, probably.
std::uint32_t LOCAL_WARE_REQUEST_AGENT_Init(ai::LocalWareRequestAgent* self) {
    SetKind(self, AgentKind::LocalWareRequest);
    return 0;
}

S3RE_FUNCTION(0x005764f0, HOUSE_GROUND_REQUEST_AGENT_Init);

// 0x5764f0: Sets up the agent that finds ground for a requested building, probably.
std::uint32_t HOUSE_GROUND_REQUEST_AGENT_Init(ai::HouseGroundRequestAgent* self) {
    SetKind(self, AgentKind::HouseGroundRequest);
    return 0;
}

S3RE_FUNCTION(0x005787a0, HOUSE_REQUEST_AGENT_Init);

// 0x5787a0: Sets up the agent that handles building requests (it asks for ground and goods with sub-notes).
std::uint32_t HOUSE_REQUEST_AGENT_Init(ai::HouseRequestAgent* self) {
    SetKind(self, AgentKind::HouseRequest);
    return 0;
}

S3RE_FUNCTION(0x005654b0, T_DO_BUILD_HOUSE_AGENT_Init);

// 0x5654b0: Sets up the agent that carries out "build this house" orders (it turns them into building requests).
std::uint32_t T_DO_BUILD_HOUSE_AGENT_Init(ai::DoBuildHouseAgent* self) {
    SetKind(self, AgentKind::DoBuildHouse);
    return 0;
}

// The agents' constructors.
LocalWareRequestAgent::LocalWareRequestAgent() { LOCAL_WARE_REQUEST_AGENT_Init(this); }
HouseGroundRequestAgent::HouseGroundRequestAgent() { HOUSE_GROUND_REQUEST_AGENT_Init(this); }
HouseRequestAgent::HouseRequestAgent() { HOUSE_REQUEST_AGENT_Init(this); }
DoBuildHouseAgent::DoBuildHouseAgent() { T_DO_BUILD_HOUSE_AGENT_Init(this); }

// ---------------------------------------------------------------- request notes

S3RE_FUNCTION(0x0057ab20, LOCAL_WARE_REQUEST_NOTE_Init);

// 0x57ab20: Sets up a request for goods for a building (made by the house request agent from its house request).
void LOCAL_WARE_REQUEST_NOTE_Init(ai::LocalWareRequestNote* self, std::uint32_t buildingType, std::uint32_t x,
                                  std::uint32_t y) {
    self->BlackBoardNote::Init(Value(NoteType::LocalWareRequest));
    self->building_type = static_cast<std::uint16_t>(buildingType);
    self->x = static_cast<std::uint16_t>(x);
    self->y = static_cast<std::uint16_t>(y);
}

S3RE_FUNCTION(0x00578760, HOUSE_REQUEST_NOTE_Init);

// 0x578760: Sets up a building request (made by the build-house agent from its order).
void HOUSE_REQUEST_NOTE_Init(ai::HouseRequestNote* self, std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                             std::uint32_t value) {
    SetRequest(self, NoteType::HouseRequest, buildingType, x, y, value);
}

S3RE_FUNCTION(0x00565470, T_DO_BUILD_HOUSE_NOTE_Init);

// 0x565470: Sets up an order to build a house (e.g. a small tower to expand the land).
void T_DO_BUILD_HOUSE_NOTE_Init(ai::DoBuildHouseNote* self, std::uint32_t buildingType, std::uint32_t x,
                                std::uint32_t y, std::uint32_t value) {
    SetRequest(self, NoteType::DoBuildHouse, buildingType, x, y, value);
}

namespace {

constexpr std::uint8_t kMilitarySite = 3;  // AI_SiteKindOf's kind for military buildings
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
    military = ai::SiteKindOf(building_type) == kMilitarySite ? 1 : 0;
}

// ---------------------------------------------------------------- the note classes

BlackBoardNote::BlackBoardNote() = default;
BlackBoardNote::~BlackBoardNote() noexcept(false) = default;

void BlackBoardNote::Unknown2(std::uint32_t /*value*/) {}
void BlackBoardNote::Unknown3(std::uint32_t /*value*/) {}

// The requests' constructors.
LocalWareRequestNote::LocalWareRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y) {
    LOCAL_WARE_REQUEST_NOTE_Init(this, buildingType, x, y);
}
HouseRequestNote::HouseRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    HOUSE_REQUEST_NOTE_Init(this, buildingType, x, y, value);
}
DoBuildHouseNote::DoBuildHouseNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    T_DO_BUILD_HOUSE_NOTE_Init(this, buildingType, x, y, value);
}
HouseGroundRequestNote::HouseGroundRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                                               std::uint32_t radius) {
    spiral.Construct();
    Init(buildingType, x, y, radius);
}

// ---------------------------------------------------------------- BLACK_BOARD_NOTE

S3RE_METHOD(0x00565590, BlackBoardNote::~BlackBoardNote);

}  // namespace s3re::game
