// The request agents' constructors and the request notes' set-up and
// destruction (computer players, package A3 batch 2; re/computer_players.md).
// The request notes (HOUSE_REQUEST_NOTE, HOUSE_GROUND_REQUEST_NOTE,
// LOCAL_WARE_REQUEST_NOTE, T_DO_BUILD_HOUSE_NOTE; RTTI) derive from
// BLACK_BOARD_NOTE; each note type is handled by the request agent of the
// same number (ai::NoteType, ai::AgentKind).
//
// Request agents (made by AI::CreateAgent 0x56f6d0, which stores the
// vtable first): the constructor only sets the kind (BLACK_BOARD_AGENT_Init); EAX is
// not used (the factory returns the object).
//   0x57ab50 LOCAL_WARE_REQUEST_AGENT (kind 0), 0x5764f0
//   HOUSE_GROUND_REQUEST_AGENT (1), 0x5787a0 HOUSE_REQUEST_AGENT (2),
//   0x5654b0 T_DO_BUILD_HOUSE_AGENT (4).
// Request note set-up (thiscall; the callers store the vtable first):
//   0x57ab20 LOCAL_WARE_REQUEST_NOTE (type, x, y) ret 0xc: BLACK_BOARD_NOTE
//     Init(0), +0x1c/+0x1e/+0x20 = the low words. EAX = the first argument's
//     low word (left over from loading it).
//   0x578760 HOUSE_REQUEST_NOTE (type, x, y, value) ret 0x10: Init(2), the
//     four words at +0x1c..+0x22, +0x24 = +0x26 = 0. EAX = 0.
//   0x565470 T_DO_BUILD_HOUSE_NOTE (the same with Init(4)).
//   0x575d60 HOUSE_GROUND_REQUEST_NOTE (type, x, y, radius) ret 0x10 (session
//     53): Init(1) (through 0x5823e0), +0x1c/+0x1e/+0x20 = the low words,
//     +0x22..+0x26 = 0xffff; the spiral position +0x2c gets the AI's map
//     size (WrappedPos::SetSize 0x5970f0 with g_aiMapSizeX, g_aiMapSizeY)
//     and (x, y) (SetPosition 0x5970c0); +0x42 = radius, +0x3c = +0x28 = 0
//     (words), +0x44 = 0; +0x48 = 1 if AI_SiteKindOf(type) (0x58ed70) is 3
//     (a military site), else 0. EAX (AI_SiteKindOf's) is not used by the
//     caller HOUSE_REQUEST_AGENT::TakeNote 0x5787c0.
//   0x5801c0 T_DO_BUILD_HOUSE_NOTE::T_DO_BUILD_HOUSE_NOTE(type, x, y, value)
//     ret 0x10: vtable 0x65a584, then 0x565470. EAX = this. (Its exception
//     frame has nothing to unwind.)
// BLACK_BOARD_NOTE:
//   0x5801b0 constructor: vtable 0x65a56c; EAX = this.
//   0x565590 destructor: vtable 0x65a56c (EAX: the caller's, unused).
//   0x5655a0 scalar deleting destructor (flags) ret 4: vtable 0x65a56c,
//     operator delete if bit 0; EAX = this.
//   0x56f6b0 the request notes' scalar deleting destructor (flags): the
//     same through 0x565590 (shared by all four subclasses' vtables).

#include "game/ai/ai_layout.h"
#include "game/ai/ai_map_access.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// ai_helpers.cpp, ai_computer_player.cpp
void __fastcall BLACK_BOARD_AGENT_Init(s3re::game::ai::BlackBoardAgent* self, void* edx, std::uint32_t value);
void __fastcall BLACK_BOARD_NOTE_Init(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t type);

using namespace ai;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DeletingFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using Init3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t type, std::uint32_t x,
                                           std::uint32_t y);
using Init4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t type, std::uint32_t x,
                                           std::uint32_t y, std::uint32_t value);

std::uint32_t __fastcall LOCAL_WARE_REQUEST_AGENT_Init(ai::LocalWareRequestAgent* self, void* edx);
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_Init(ai::HouseGroundRequestAgent* self, void* edx);
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_Init(ai::HouseRequestAgent* self, void* edx);
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_Init(ai::DoBuildHouseAgent* self, void* edx);
void __fastcall LOCAL_WARE_REQUEST_NOTE_Init(ai::LocalWareRequestNote* self, void* edx, std::uint32_t type, std::uint32_t x,
                                                     std::uint32_t y);
void __fastcall HOUSE_REQUEST_NOTE_Init(ai::HouseRequestNote* self, void* edx, std::uint32_t type, std::uint32_t x,
                                                std::uint32_t y, std::uint32_t value);
void __fastcall T_DO_BUILD_HOUSE_NOTE_Init(ai::DoBuildHouseNote* self, void* edx, std::uint32_t type, std::uint32_t x,
                                                   std::uint32_t y, std::uint32_t value);
ai::DoBuildHouseNote* __fastcall T_DO_BUILD_HOUSE_NOTE_Construct(ai::DoBuildHouseNote* self, void* edx, std::uint32_t type,
                                                        std::uint32_t x, std::uint32_t y, std::uint32_t value);
void __fastcall HOUSE_GROUND_REQUEST_NOTE_Init(s3re::game::ai::HouseGroundRequestNote* self, void* edx, std::uint32_t buildingType, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t radius);
s3re::game::ai::BlackBoardNote* __fastcall BLACK_BOARD_NOTE_Construct(s3re::game::ai::BlackBoardNote* self, void* edx);
void __fastcall BLACK_BOARD_NOTE_Destroy(s3re::game::ai::BlackBoardNote* self, void* edx);
ai::BlackBoardNote* __fastcall BLACK_BOARD_NOTE_DeletingDestroy(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t flags);
ai::BlackBoardNote* __fastcall RequestNote_DeletingDestroy(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t flags);

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall BLACK_BOARD_NOTE_Init(s3re::game::ai::BlackBoardNote* self, void*, std::uint32_t type);  // ai/ai_computer_player.cpp

namespace {

constexpr std::uintptr_t kLocalWareRequestAgentInit = 0x0057ab50;
constexpr std::uintptr_t kHouseGroundRequestAgentInit = 0x005764f0;
constexpr std::uintptr_t kHouseRequestAgentInit = 0x005787a0;
constexpr std::uintptr_t kDoBuildHouseAgentInit = 0x005654b0;
constexpr std::uintptr_t kLocalWareRequestNoteInit = 0x0057ab20;
constexpr std::uintptr_t kHouseRequestNoteInit = 0x00578760;
constexpr std::uintptr_t kDoBuildHouseNoteInit = 0x00565470;

void SetKind(BlackBoardAgent* self, AgentKind kind) { BLACK_BOARD_AGENT_Init(self, nullptr, Value(kind)); }

// 0x578760 / 0x565470: the four words and two cleared ones after Init.
void SetRequest(TrackedRequestNote* note, NoteType type, std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                std::uint32_t value) {
    BLACK_BOARD_NOTE_Init(note, nullptr, Value(type));
    note->building_type = static_cast<std::uint16_t>(buildingType);
    note->x = static_cast<std::uint16_t>(x);
    note->y = static_cast<std::uint16_t>(y);
    note->value22 = static_cast<std::uint16_t>(value);
    note->state = 0;
    note->reports = 0;
}

}  // namespace

// ---------------------------------------------------------------- request agents

S3RE_HOOK(0x0057ab50, LOCAL_WARE_REQUEST_AGENT_Init, decltype(&LOCAL_WARE_REQUEST_AGENT_Init), Original_LOCAL_WARE_REQUEST_AGENT_Init,
          LOCAL_WARE_REQUEST_AGENT_Init);

// Purpose: Sets up the agent that handles requests for goods at a
// building site, probably (kind 0, handles LOCAL_WARE_REQUEST_NOTEs).
std::uint32_t __fastcall LOCAL_WARE_REQUEST_AGENT_Init(ai::LocalWareRequestAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::LocalWareRequest);
    return 0;
}

S3RE_HOOK(0x005764f0, HOUSE_GROUND_REQUEST_AGENT_Init, decltype(&HOUSE_GROUND_REQUEST_AGENT_Init), Original_HOUSE_GROUND_REQUEST_AGENT_Init,
          HOUSE_GROUND_REQUEST_AGENT_Init);

// Purpose: Sets up the agent that finds ground for a requested
// building, probably (kind 1).
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_Init(ai::HouseGroundRequestAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::HouseGroundRequest);
    return 0;
}

S3RE_HOOK(0x005787a0, HOUSE_REQUEST_AGENT_Init, decltype(&HOUSE_REQUEST_AGENT_Init), Original_HOUSE_REQUEST_AGENT_Init,
          HOUSE_REQUEST_AGENT_Init);

// Purpose: Sets up the agent that handles building requests (kind 2;
// it asks for ground and goods with sub-notes).
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_Init(ai::HouseRequestAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::HouseRequest);
    return 0;
}

S3RE_HOOK(0x005654b0, T_DO_BUILD_HOUSE_AGENT_Init, decltype(&T_DO_BUILD_HOUSE_AGENT_Init), Original_T_DO_BUILD_HOUSE_AGENT_Init,
          T_DO_BUILD_HOUSE_AGENT_Init);

// Purpose: Sets up the agent that carries out "build this house"
// orders (kind 4; it turns them into building requests).
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_Init(ai::DoBuildHouseAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::DoBuildHouse);
    return 0;
}

// The agents' constructors, inlined in the factory AI::CreateAgent 0x56f6d0:
// the vtable (over the base class's), then the agent's Init.
LocalWareRequestAgent::LocalWareRequestAgent() {
    S3RE_ORIGINAL_VTABLE(this, kLocalWareRequestAgent);
    S3RE_CALL(kLocalWareRequestAgentInit, LOCAL_WARE_REQUEST_AGENT_Init)(this, nullptr);
}
HouseGroundRequestAgent::HouseGroundRequestAgent() {
    S3RE_ORIGINAL_VTABLE(this, kHouseGroundRequestAgent);
    S3RE_CALL(kHouseGroundRequestAgentInit, HOUSE_GROUND_REQUEST_AGENT_Init)(this, nullptr);
}
HouseRequestAgent::HouseRequestAgent() {
    S3RE_ORIGINAL_VTABLE(this, kHouseRequestAgent);
    S3RE_CALL(kHouseRequestAgentInit, HOUSE_REQUEST_AGENT_Init)(this, nullptr);
}
DoBuildHouseAgent::DoBuildHouseAgent() {
    S3RE_ORIGINAL_VTABLE(this, kDoBuildHouseAgent);
    S3RE_CALL(kDoBuildHouseAgentInit, T_DO_BUILD_HOUSE_AGENT_Init)(this, nullptr);
}

// ---------------------------------------------------------------- request notes

S3RE_HOOK(0x0057ab20, LOCAL_WARE_REQUEST_NOTE_Init,decltype(&LOCAL_WARE_REQUEST_NOTE_Init), Original_LOCAL_WARE_REQUEST_NOTE_Init,
          LOCAL_WARE_REQUEST_NOTE_Init);

// Purpose: Sets up a request for goods for a building (made by the house
// request agent's slot 3 from its house request).
void __fastcall LOCAL_WARE_REQUEST_NOTE_Init(ai::LocalWareRequestNote* self, void* /*edx*/, std::uint32_t buildingType,
                                                     std::uint32_t x, std::uint32_t y) {
    BLACK_BOARD_NOTE_Init(self, nullptr, Value(NoteType::LocalWareRequest));
    self->building_type = static_cast<std::uint16_t>(buildingType);
    self->x = static_cast<std::uint16_t>(x);
    self->y = static_cast<std::uint16_t>(y);
}

S3RE_HOOK(0x00578760, HOUSE_REQUEST_NOTE_Init, decltype(&HOUSE_REQUEST_NOTE_Init), Original_HOUSE_REQUEST_NOTE_Init, HOUSE_REQUEST_NOTE_Init);

// Purpose: Sets up a building request (made by the build-house agent's slot
// 3 from its order).
void __fastcall HOUSE_REQUEST_NOTE_Init(ai::HouseRequestNote* self, void* /*edx*/, std::uint32_t buildingType,
                                                std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    SetRequest(self, NoteType::HouseRequest, buildingType, x, y, value);
}

S3RE_HOOK(0x00565470, T_DO_BUILD_HOUSE_NOTE_Init,decltype(&T_DO_BUILD_HOUSE_NOTE_Init), Original_T_DO_BUILD_HOUSE_NOTE_Init,
          T_DO_BUILD_HOUSE_NOTE_Init);

// Purpose: Sets up an order to build a house (e.g. a small tower to expand
// the land, 0x56d510).
void __fastcall T_DO_BUILD_HOUSE_NOTE_Init(ai::DoBuildHouseNote* self, void* /*edx*/, std::uint32_t buildingType,
                                                   std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    SetRequest(self, NoteType::DoBuildHouse, buildingType, x, y, value);
}

S3RE_HOOK(0x005801c0, T_DO_BUILD_HOUSE_NOTE_Construct, decltype(&T_DO_BUILD_HOUSE_NOTE_Construct), Original_T_DO_BUILD_HOUSE_NOTE_Construct,
          T_DO_BUILD_HOUSE_NOTE_Construct);

// Purpose: Constructor of an order to build a house.
ai::DoBuildHouseNote* __fastcall T_DO_BUILD_HOUSE_NOTE_Construct(ai::DoBuildHouseNote* self, void* /*edx*/, std::uint32_t buildingType,
                                                        std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    return ::new (self) DoBuildHouseNote(buildingType, x, y, value);
}

namespace {

constexpr std::uint8_t kMilitarySite = 3;                // AI_SiteKindOf's kind for military buildings
constexpr std::uint16_t kNoValue = 0xffff;

}  // namespace

using GroundInitFn = decltype(&HOUSE_GROUND_REQUEST_NOTE_Init);
S3RE_HOOK(0x00575d60, HOUSE_GROUND_REQUEST_NOTE_Init, GroundInitFn, Original_HOUSE_GROUND_REQUEST_NOTE_Init,
          HOUSE_GROUND_REQUEST_NOTE_Init);

// Purpose: Sets up a request for ground for a building (made by the house
// request agent's slot 3): where the search for a site starts, how far it
// may go, and whether the building needs a military site.
void __fastcall HOUSE_GROUND_REQUEST_NOTE_Init(HouseGroundRequestNote* note, void* /*edx*/, std::uint32_t buildingType,
                                               std::uint32_t x, std::uint32_t y, std::uint32_t radius) {
    note->BlackBoardNote::Init(Value(NoteType::HouseGroundRequest));
    note->building_type = static_cast<std::uint16_t>(buildingType);
    note->x = static_cast<std::uint16_t>(x);
    note->y = static_cast<std::uint16_t>(y);
    note->value22 = kNoValue;
    note->state = kNoValue;
    note->reports = kNoValue;
    note->spiral.SetSize(g_aiMapSizeX, g_aiMapSizeY);
    note->spiral.SetPosition(note->x, note->y);
    note->max_radius = static_cast<std::uint16_t>(radius);
    note->spiral_ring = 0;
    note->found = 0;
    note->skip_check = 0;
    note->military = ai::SiteKindOf(note->building_type) == kMilitarySite ? 1 : 0;
}

// ---------------------------------------------------------------- the note classes

BlackBoardNote::BlackBoardNote() { S3RE_ORIGINAL_VTABLE(this, kBlackBoardNote); }
BlackBoardNote::~BlackBoardNote() noexcept(false) { S3RE_ORIGINAL_VTABLE(this, kBlackBoardNote); }

// The slots (the injected build calls the shared originals' replacements,
// ai_small_helpers.cpp).
void BlackBoardNote::DeleteThis() { delete this; }
void BlackBoardNote::Unknown2(std::uint32_t /*value*/) {}
void BlackBoardNote::Unknown3(std::uint32_t /*value*/) {}

// The requests' constructors: the vtable, then the class's Init. All but
// T_DO_BUILD_HOUSE_NOTE's 0x5801c0 are inlined where the notes are made.
LocalWareRequestNote::LocalWareRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y) {
    S3RE_ORIGINAL_VTABLE(this, kLocalWareRequestNote);
    S3RE_CALL(kLocalWareRequestNoteInit, LOCAL_WARE_REQUEST_NOTE_Init)(this, nullptr, buildingType, x, y);
}
HouseRequestNote::HouseRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    S3RE_ORIGINAL_VTABLE(this, kHouseRequestNote);
    S3RE_CALL(kHouseRequestNoteInit, HOUSE_REQUEST_NOTE_Init)(this, nullptr, buildingType, x, y, value);
}
DoBuildHouseNote::DoBuildHouseNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    S3RE_ORIGINAL_VTABLE(this, kDoBuildHouseNote);
    S3RE_CALL(kDoBuildHouseNoteInit, T_DO_BUILD_HOUSE_NOTE_Init)(this, nullptr, buildingType, x, y, value);
}
HouseGroundRequestNote::HouseGroundRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                                               std::uint32_t radius) {
    // The original stores the class's vtable after the member's constructor
    // (0x57880f..0x57882d of HOUSE_REQUEST_AGENT::TakeNote): until then it is the base's.
    S3RE_ORIGINAL_VTABLE(this, kBlackBoardNote);
    spiral.Construct();
    S3RE_ORIGINAL_VTABLE(this, kHouseGroundRequestNote);
    Init(buildingType, x, y, radius);
}

// ---------------------------------------------------------------- BLACK_BOARD_NOTE

S3RE_HOOK(0x005801b0, BLACK_BOARD_NOTE_Construct, decltype(&BLACK_BOARD_NOTE_Construct), Original_BLACK_BOARD_NOTE_Construct,
          BLACK_BOARD_NOTE_Construct);

// Purpose: The base notes' constructor (only the vtable).
s3re::game::ai::BlackBoardNote* __fastcall BLACK_BOARD_NOTE_Construct(BlackBoardNote* self, void* /*edx*/) {
    return ::new (self) BlackBoardNote();
}

using VoidThisFn = decltype(&BLACK_BOARD_NOTE_Destroy);
S3RE_HOOK(0x00565590, BLACK_BOARD_NOTE_Destroy, VoidThisFn, Original_BLACK_BOARD_NOTE_Destroy,
          BLACK_BOARD_NOTE_Destroy);

// Purpose: The base notes' destructor (only the vtable).
void __fastcall BLACK_BOARD_NOTE_Destroy(BlackBoardNote* self, void* /*edx*/) {
    self->BlackBoardNote::~BlackBoardNote();
}

S3RE_HOOK(0x005655a0, BLACK_BOARD_NOTE_DeletingDestroy, decltype(&BLACK_BOARD_NOTE_DeletingDestroy), Original_BLACK_BOARD_NOTE_DeletingDestroy,
          BLACK_BOARD_NOTE_DeletingDestroy);

// Purpose: "Delete this note" of a plain BLACK_BOARD_NOTE (vtable slot 0;
// CComputerPlayer::DeleteNote calls it).
ai::BlackBoardNote* __fastcall BLACK_BOARD_NOTE_DeletingDestroy(s3re::game::ai::BlackBoardNote* self, void* /*edx*/, std::uint32_t flags) {
    self->BlackBoardNote::~BlackBoardNote();  // inlined in the original
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

S3RE_HOOK(0x0056f6b0, RequestNote_DeletingDestroy, decltype(&RequestNote_DeletingDestroy), Original_RequestNote_DeletingDestroy,
          RequestNote_DeletingDestroy);

// Purpose: "Delete this note" of the four request notes (their vtables
// share it): they add nothing to destroy.
ai::BlackBoardNote* __fastcall RequestNote_DeletingDestroy(s3re::game::ai::BlackBoardNote* self, void* /*edx*/, std::uint32_t flags) {
    BLACK_BOARD_NOTE_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

}  // namespace s3re::game
