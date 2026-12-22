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
#include "game/call.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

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

// Callees of HOUSE_GROUND_REQUEST_NOTE's Init, called through their S3.EXE addresses.
S3RE_CODE_CONSTANT std::uintptr_t kSiteKindOf = S3RE_CODE(0x0058ed70, AI_SiteKindOf);       // AI_SiteKindOf (fastcall)
constexpr std::uint8_t kMilitarySite = 3;                // AI_SiteKindOf's kind for military buildings
constexpr std::uint16_t kNoValue = 0xffff;

using SiteKindFn = std::uint32_t(__fastcall*)(std::uint32_t type);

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
    const auto siteKindOf = reinterpret_cast<SiteKindFn>(kSiteKindOf);
    const auto kind = static_cast<std::uint8_t>(siteKindOf(note->building_type));
    note->military = kind == kMilitarySite ? 1 : 0;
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// An object of 0x40 bytes (random, with guard bytes) per side; every
// function on random arguments; compared: the bytes and EAX (where the
// callers use it). The deleting destructors run without bit 0 (the buffer
// is ours; the emulator specs cover the free).

namespace {

constexpr std::size_t kObjectBytes = 0x40;

struct RequestFunctions {
    ThisFn agents[4];
    Init3Fn localWare;
    Init4Fn houseRequest;
    Init4Fn doBuildInit;
    Init4Fn doBuildConstruct;
    ThisFn noteConstruct;
    VoidThisFn noteDestroy;
    DeletingFn noteDeleting;
    DeletingFn requestDeleting;
};

RequestFunctions OriginalRequests() {
    return {{test::AnyFunction(Original_LOCAL_WARE_REQUEST_AGENT_Init), test::AnyFunction(Original_HOUSE_GROUND_REQUEST_AGENT_Init),
             test::AnyFunction(Original_HOUSE_REQUEST_AGENT_Init), test::AnyFunction(Original_T_DO_BUILD_HOUSE_AGENT_Init)},
            test::AnyFunction(Original_LOCAL_WARE_REQUEST_NOTE_Init),
            test::AnyFunction(Original_HOUSE_REQUEST_NOTE_Init),
            test::AnyFunction(Original_T_DO_BUILD_HOUSE_NOTE_Init),
            test::AnyFunction(Original_T_DO_BUILD_HOUSE_NOTE_Construct),
            test::AnyFunction(Original_BLACK_BOARD_NOTE_Construct),
            test::AnyFunction(Original_BLACK_BOARD_NOTE_Destroy),
            test::AnyFunction(Original_BLACK_BOARD_NOTE_DeletingDestroy),
            test::AnyFunction(Original_RequestNote_DeletingDestroy)};
}

RequestFunctions OurRequests() {
    return {{test::AnyFunction(&LOCAL_WARE_REQUEST_AGENT_Init), test::AnyFunction(&HOUSE_GROUND_REQUEST_AGENT_Init),
             test::AnyFunction(&HOUSE_REQUEST_AGENT_Init), test::AnyFunction(&T_DO_BUILD_HOUSE_AGENT_Init)},
            test::AnyFunction(&LOCAL_WARE_REQUEST_NOTE_Init),
            test::AnyFunction(&HOUSE_REQUEST_NOTE_Init),
            test::AnyFunction(&T_DO_BUILD_HOUSE_NOTE_Init),
            test::AnyFunction(&T_DO_BUILD_HOUSE_NOTE_Construct),
            test::AnyFunction(&BLACK_BOARD_NOTE_Construct),
            test::AnyFunction(&BLACK_BOARD_NOTE_Destroy),
            test::AnyFunction(&BLACK_BOARD_NOTE_DeletingDestroy),
            test::AnyFunction(&RequestNote_DeletingDestroy)};
}

void CompareRequests(test::Context& ctx, const RequestFunctions& candidate, int cases) {
    const RequestFunctions original = OriginalRequests();
    std::vector<std::uint8_t> a(kObjectBytes), b(kObjectBytes);
    constexpr int kOps = 12;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(kOps));
        ctx.rng().Fill(a.data(), a.size());
        b = a;
        std::uint32_t args[4];
        for (std::uint32_t& arg : args) {
            arg = ctx.rng().Chance(1, 2) ? ctx.rng().Below(64) : ctx.rng().Next32();
        }
        const std::uint32_t flags = ctx.rng().Next32() & ~1u;
        std::uint32_t eaxMask = 0xffffffffu;
        auto run = [&](const RequestFunctions& f, std::uint8_t* object) -> std::uint32_t {
            const auto base = reinterpret_cast<std::uint32_t>(object);
            switch (op) {
                case 0: case 1: case 2: case 3: return f.agents[op](object, nullptr);
                case 4: return f.localWare(object, nullptr, args[0], args[1], args[2]);
                case 5: return f.houseRequest(object, nullptr, args[0], args[1], args[2], args[3]);
                case 6: return f.doBuildInit(object, nullptr, args[0], args[1], args[2], args[3]);
                case 7: return f.doBuildConstruct(object, nullptr, args[0], args[1], args[2], args[3]) - base;
                case 8: return f.noteConstruct(object, nullptr) - base;
                case 9: f.noteDestroy(reinterpret_cast<s3re::game::ai::BlackBoardNote*>(object), nullptr); return 0;
                case 10: return reinterpret_cast<std::uint32_t>(f.noteDeleting(object, nullptr, flags)) - base;
                default: return reinterpret_cast<std::uint32_t>(f.requestDeleting(object, nullptr, flags)) - base;
            }
        };
        if (op < 4 || op == 9) {
            eaxMask = 0;  // the agents' constructors: the caller's upper half (unused); the destructor: unchanged
        }
        const std::uint32_t ra = run(original, a.data());
        const std::uint32_t rb = run(candidate, b.data());
        bool same = S3RE_EXPECT_EQ(ra & eaxMask, rb & eaxMask);
        same &= S3RE_EXPECT_MEM_EQ(a.data(), b.data(), a.size());
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d", i, op);
        }
    }
}

// Wrong: HOUSE_REQUEST_NOTE's init forgets to clear +0x26.
std::uint32_t __fastcall WrongHouseRequestInit(ai::HouseRequestNote* self, void* /*edx*/, std::uint32_t type, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t value) {
    const std::uint16_t keep = self->reports;
    HOUSE_REQUEST_NOTE_Init(self, nullptr, type, x, y, value);
    self->reports = keep;
    return 0;
}

// Wrong: the HOUSE_REQUEST agent's kind.
std::uint32_t __fastcall WrongAgentKind(BlackBoardAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::HouseGroundRequest);
    return 0;
}

// HOUSE_GROUND_REQUEST_NOTE's Init: a 0x4c-byte object (random, with guard
// bytes), random AI map sizes and arguments (building types 0..70: military
// and others); its callees run (verified).
constexpr std::size_t kGroundNoteBytes = sizeof(HouseGroundRequestNote) + 8;

void CompareGroundInit(test::Context& ctx, GroundInitFn candidate, int cases) {
    const std::uint16_t sizeX = g_aiMapSizeX, sizeY = g_aiMapSizeY;
    std::vector<std::uint8_t> a(kGroundNoteBytes), b(kGroundNoteBytes);
    int military = 0;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(a.data(), a.size());
        b = a;
        g_aiMapSizeX = static_cast<std::uint16_t>(rng.Chance(1, 10) ? rng.Next32() : 1 + rng.Below(500));
        g_aiMapSizeY = static_cast<std::uint16_t>(rng.Chance(1, 10) ? rng.Next32() : 1 + rng.Below(500));
        std::uint32_t args[4];
        for (std::uint32_t& arg : args) {
            arg = rng.Chance(1, 2) ? rng.Below(600) : rng.Next32();
        }
        args[0] = rng.Below(71) | (rng.Chance(1, 4) ? rng.Next32() & 0xffff0000u : 0);
        Original_HOUSE_GROUND_REQUEST_NOTE_Init(reinterpret_cast<s3re::game::ai::HouseGroundRequestNote*>(a.data()), nullptr, args[0], args[1], args[2], args[3]);
        candidate(reinterpret_cast<s3re::game::ai::HouseGroundRequestNote*>(b.data()), nullptr, args[0], args[1], args[2], args[3]);
        military += reinterpret_cast<const HouseGroundRequestNote*>(a.data())->military;
        if (!S3RE_EXPECT_MEM_EQ(a.data(), b.data(), a.size())) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, type %08x", i, args[0]);
        }
    }
    g_aiMapSizeX = sizeX;
    g_aiMapSizeY = sizeY;
    if (cases >= 1000 && !S3RE_EXPECT(military > 10)) {
        ctx.Fail(__FILE__, __LINE__, "  only %d military sites", military);
    }
}

void __fastcall WrongGroundInit(HouseGroundRequestNote* note, void* edx, std::uint32_t buildingType, std::uint32_t x,
                                std::uint32_t y, std::uint32_t radius) {
    // Wrong: the spiral's size is height x width.
    HOUSE_GROUND_REQUEST_NOTE_Init(note, edx, buildingType, x, y, radius);
    note->spiral.SetSize(g_aiMapSizeY, g_aiMapSizeX);
    note->spiral.SetPosition(note->x, note->y);
}

}  // namespace

S3RE_TEST(AiGroundRequestInit_MatchesOriginal) {
    CompareGroundInit(ctx, &HOUSE_GROUND_REQUEST_NOTE_Init, 3000);
}

S3RE_TEST(AiGroundRequestInit_ComparisonDetectsWrongImplementation) {
    test::Context quiet(ctx.name(), 1, /*quiet=*/true);
    CompareGroundInit(quiet, &WrongGroundInit, 3000);
    S3RE_EXPECT(quiet.failures() > 0);
}

S3RE_TEST(AiRequestNotes_MatchOriginal) {
    CompareRequests(ctx, OurRequests(), 20000);
}

S3RE_TEST(AiRequestNotes_ComparisonDetectsWrongImplementation) {
    const auto probe = [&](auto change) {
        test::Context quiet(ctx.name(), 1, /*quiet=*/true);
        RequestFunctions wrong = OurRequests();
        change(wrong);
        CompareRequests(quiet, wrong, 5000);
        S3RE_EXPECT(quiet.failures() > 0);
    };
    probe([](RequestFunctions& f) { f.houseRequest = test::AnyFunction(&WrongHouseRequestInit); });
    probe([](RequestFunctions& f) { f.agents[2] = test::AnyFunction(&WrongAgentKind); });
    probe([](RequestFunctions& f) { f.doBuildInit = test::AnyFunction(&HOUSE_REQUEST_NOTE_Init); });  // type 2 instead of 4
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
