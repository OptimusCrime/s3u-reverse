// Slot functions of the request agents and the COMPUTER_PLAYER_AGENT
// (computer players, session 55; re/computer_players.md "Requests";
// agent_slot in ai_layout.h).
//
//   0x005656a0 T_DO_BUILD_HOUSE_AGENT::NoteReported(parent, child, result,
//              value), slot 9, ret 0x10: CComputerPlayer::ActivateNoteOf
//              (g_aiPlayer, parent); then parent->state = 2 if the (word)
//              result is 100, else 8 if bit 0 of value is set, else 4.
//   0x00578920 HOUSE_REQUEST_AGENT::NoteReported(parent, child, result,
//              value), slot 9, ret 0x10: by the child's type: a ware
//              request (0) that succeeded (result word != 0) sets bit 1 of
//              parent->state, a ground request (1) bit 0 and stores value
//              in parent->site; both count in parent->reports. After two
//              reports: BLACK_BOARD_NOTE::SetFlags(parent, 8) and
//              ReportToRequester(parent, 100, site) if both succeeded
//              (state 3), else (0, state).
//   0x00576530 HOUSE_GROUND_REQUEST_AGENT::WorkOnNote(note), slot 4, ret 4:
//              up to g_aiPlayerSetup->positions_per_turn spiral positions
//              (re-read every step): unless skip_check (cleared instead),
//              a position on the player's ground (AI::TileOwner, AX) that
//              HOUSE_GROUND_REQUEST_NOTE::CheckAndImproveSite 0x575df0
//              accepts ends the search: found = 1, DeactivateNoteOf,
//              SetFlags(8), ReportToRequester(100, x | y << 16, both signed
//              words added). Otherwise NextSpiralPosition 0x5763a0; when it
//              runs out: SetFlags(8), ReportToRequester(0, 0). AX = 100.
//   0x005846a0 COMPUTER_PLAYER_AGENT::Run(), slot 8: ++runs (word); when it
//              exceeds g_aiPlayerSetup->small_tower_interval * 14 +
//              g_aiPlayerNumber (signed): runs = 0 and
//              AI::RecordBestCandidate(small tower, 20000, -1, -1). EAX:
//              that call's, else the limit.
//
// The slot 9 results only reach the upper halves of the slot 4 results
// (the reporters overwrite AX), which CComputerPlayer::WorkOnNote ignores;
// so EAX of NoteReported is not used (the emulator specs leave it out).

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CComputerPlayer_ActivateNoteOf(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note);  // ai/ai_computer_player.cpp
std::uint32_t __fastcall AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_small_helpers.cpp
void __fastcall CComputerPlayer_DeactivateNoteOf(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note);  // ai/ai_computer_player.cpp
std::uint32_t __fastcall AI_RecordBestCandidate(std::uint32_t index, std::uint32_t score, std::uint32_t a, std::uint32_t b);  // ai/ai_helpers.cpp
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_CheckAndImproveSite(s3re::game::ai::HouseGroundRequestNote* self, void*);  // ai/ai_ground_request.cpp
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_NextSpiralPosition(s3re::game::ai::HouseGroundRequestNote* self, void*);  // ai/ai_ground_request.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
void __fastcall CComputerPlayer_DoomNoteOf(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* record);  // ai/ai_small_helpers.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kActivateNoteOf = 0x005515c0;     // CComputerPlayer::ActivateNoteOf (thiscall)
constexpr std::uintptr_t kDeactivateNoteOf = 0x00551610;   // CComputerPlayer::DeactivateNoteOf (thiscall)
constexpr std::uintptr_t kSetFlags = 0x00582440;           // BLACK_BOARD_NOTE::SetFlags (thiscall)
constexpr std::uintptr_t kReportToRequester = 0x00582480;  // BLACK_BOARD_NOTE::ReportToRequester (thiscall)
constexpr std::uintptr_t kTileOwner = 0x00599570;          // AI::TileOwner (fastcall, pointers)
constexpr std::uintptr_t kCheckAndImproveSite = 0x00575df0;  // HOUSE_GROUND_REQUEST_NOTE::CheckAndImproveSite
constexpr std::uintptr_t kNextSpiralPosition = 0x005763a0;   // HOUSE_GROUND_REQUEST_NOTE::NextSpiralPosition
constexpr std::uintptr_t kRecordBestCandidate = 0x0058ec50;  // AI::RecordBestCandidate (fastcall)

constexpr std::uint16_t kSucceeded = 100;   // the result of a successful request
constexpr std::uint16_t kNoteFlagReported = 8;
// T_DO_BUILD_HOUSE_NOTE states (TrackedRequestNote::state).
constexpr std::uint16_t kBuildPlaced = 2;
constexpr std::uint16_t kBuildNoSite = 4;
constexpr std::uint16_t kBuildSiteFound = 8;
// HOUSE_REQUEST_NOTE state bits and the reports it waits for.
constexpr std::uint16_t kGroundOk = 1;
constexpr std::uint16_t kWareOk = 2;
constexpr std::uint16_t kBothOk = kGroundOk | kWareOk;
constexpr std::uint16_t kExpectedReports = 2;
// COMPUTER_PLAYER_AGENT.
constexpr std::int32_t kRunsPerInterval = 14;
constexpr std::uint32_t kSmallTowerPriority = 20000;
constexpr std::uint32_t kAnyPlace = 0xffffffff;

void ActivateNote(BlackBoardNote* note) {
    using Fn = std::uint32_t(__fastcall*)(ComputerPlayer* player, void* edx, BlackBoardNote* note);
    S3RE_CALL(kActivateNoteOf, CComputerPlayer_ActivateNoteOf)(g_aiPlayer, nullptr, note);
}

void SetFlags(BlackBoardNote* note, std::uint32_t bits) {
    note->SetFlags(bits);
}

void Report(BlackBoardNote* note, std::uint32_t result, std::uint32_t value) {
    note->ReportToRequester(result, value);
}

}  // namespace

void __fastcall T_DO_BUILD_HOUSE_AGENT_NoteReported(ai::DoBuildHouseAgent* self, void* edx, DoBuildHouseNote* parent, BlackBoardNote* child,
                                                    std::uint32_t result, std::uint32_t value);
void __fastcall HOUSE_REQUEST_AGENT_NoteReported(ai::HouseRequestAgent* self, void* edx, HouseRequestNote* parent, BlackBoardNote* child,
                                                 std::uint32_t result, std::uint32_t value);
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_WorkOnNote(ai::HouseGroundRequestAgent* self, void* edx, HouseGroundRequestNote* note);
void __fastcall COMPUTER_PLAYER_AGENT_Run(ComputerPlayerAgent* self, void* edx);

S3RE_HOOK(0x005656a0, T_DO_BUILD_HOUSE_AGENT_NoteReported, decltype(&T_DO_BUILD_HOUSE_AGENT_NoteReported), Original_T_DO_BUILD_HOUSE_AGENT_NoteReported,
          T_DO_BUILD_HOUSE_AGENT_NoteReported);
S3RE_HOOK(0x00578920, HOUSE_REQUEST_AGENT_NoteReported, decltype(&HOUSE_REQUEST_AGENT_NoteReported), Original_HOUSE_REQUEST_AGENT_NoteReported,
          HOUSE_REQUEST_AGENT_NoteReported);
using GroundWorkFn = decltype(&HOUSE_GROUND_REQUEST_AGENT_WorkOnNote);
S3RE_HOOK(0x00576530, HOUSE_GROUND_REQUEST_AGENT_WorkOnNote, GroundWorkFn,
          Original_HOUSE_GROUND_REQUEST_AGENT_WorkOnNote, HOUSE_GROUND_REQUEST_AGENT_WorkOnNote);
using RunFn = decltype(&COMPUTER_PLAYER_AGENT_Run);
S3RE_HOOK(0x005846a0, COMPUTER_PLAYER_AGENT_Run, RunFn, Original_COMPUTER_PLAYER_AGENT_Run, COMPUTER_PLAYER_AGENT_Run);

void DoBuildHouseAgent::NoteReported(BlackBoardNote* parentNote, BlackBoardNote* /*child*/, std::uint32_t result, std::uint32_t value) {
    auto* const parent = static_cast<DoBuildHouseNote*>(parentNote);
    ActivateNote(parent);
    if (static_cast<std::uint16_t>(result) == kSucceeded) {
        parent->state = kBuildPlaced;
        return;
    }
    parent->state = (value & 1) != 0 ? kBuildSiteFound : kBuildNoSite;
}

// Purpose: The build agent hears back from its house request: puts the
// build order back on the active list with the outcome (placed, site found
// but not placed, no site).
void __fastcall T_DO_BUILD_HOUSE_AGENT_NoteReported(ai::DoBuildHouseAgent* self, void* /*edx*/, DoBuildHouseNote* parent,
                                                    BlackBoardNote* child, std::uint32_t result,
                                                    std::uint32_t value) {
    self->DoBuildHouseAgent::NoteReported(parent, child, result, value);
}

void HouseRequestAgent::NoteReported(BlackBoardNote* parentNote, BlackBoardNote* child, std::uint32_t result, std::uint32_t value) {
    auto* const parent = static_cast<HouseRequestNote*>(parentNote);
    switch (child->type) {
    case Value(NoteType::LocalWareRequest):
        if (static_cast<std::uint16_t>(result) != 0) {
            parent->state |= kWareOk;
        }
        ++parent->reports;
        break;
    case Value(NoteType::HouseGroundRequest):
        if (static_cast<std::uint16_t>(result) != 0) {
            parent->state |= kGroundOk;  // (a byte `or` in the original: the same)
        }
        ++parent->reports;
        parent->site = value;  // stored either way
        break;
    default: break;
    }
    if (parent->reports != kExpectedReports) {
        return;
    }
    SetFlags(parent, kNoteFlagReported);
    if (parent->state == kBothOk) {
        Report(parent, kSucceeded, parent->site);
    } else {
        Report(parent, 0, parent->state);
    }
}

// Purpose: The house request agent collects the reports of its ground and
// ware requests; once both are in, it reports to the build agent (success
// with the site only if both succeeded).
void __fastcall HOUSE_REQUEST_AGENT_NoteReported(ai::HouseRequestAgent* self, void* /*edx*/, HouseRequestNote* parent,
                                                 BlackBoardNote* child, std::uint32_t result, std::uint32_t value) {
    self->HouseRequestAgent::NoteReported(parent, child, result, value);
}

std::uint32_t HouseGroundRequestAgent::WorkOnNote(BlackBoardNote* activeNote) {
    auto* const note = static_cast<HouseGroundRequestNote*>(activeNote);
    for (std::uint16_t step = 0; step < g_aiPlayerSetup.get()->positions_per_turn; ++step) {
        if (note->skip_check == 0) {
            const std::uint32_t x = static_cast<std::uint16_t>(note->spiral.x);
            const std::uint32_t y = static_cast<std::uint16_t>(note->spiral.y);
            using OwnerFn = std::uint32_t(__fastcall*)(const std::uint32_t* x, const std::uint32_t* y);
            if (static_cast<std::uint16_t>(S3RE_CALL(kTileOwner, AI_TileOwner)(ai::LowWord(x), ai::LowWord(y))) == g_aiPlayerNumber &&
                S3RE_CALL(kCheckAndImproveSite, HOUSE_GROUND_REQUEST_NOTE_CheckAndImproveSite)(note, nullptr) != 0) {
                note->found = 1;
                S3RE_CALL(kDeactivateNoteOf, CComputerPlayer_DeactivateNoteOf)(g_aiPlayer, nullptr,
                                                                               note);
                SetFlags(note, kNoteFlagReported);
                const std::uint32_t site = (static_cast<std::uint32_t>(static_cast<std::int32_t>(note->spiral.y)) << 16) +
                                           static_cast<std::uint32_t>(static_cast<std::int32_t>(note->spiral.x));
                Report(note, kSucceeded, site);
                return kSucceeded;
            }
        } else {
            note->skip_check = 0;
        }
        if (S3RE_CALL(kNextSpiralPosition, HOUSE_GROUND_REQUEST_NOTE_NextSpiralPosition)(note, nullptr) == 0) {
            SetFlags(note, kNoteFlagReported);
            Report(note, 0, 0);
            return kSucceeded;  // (AX 100 either way: the handler is done with the note)
        }
    }
    return kSucceeded;
}

// Purpose: The ground request agent's turn: checks the next few positions
// of its spiral around the wanted place and reports the first acceptable
// site (or that there is none) to the house request.
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_WorkOnNote(ai::HouseGroundRequestAgent* self, void* /*edx*/,
                                                               HouseGroundRequestNote* note) {
    return self->HouseGroundRequestAgent::WorkOnNote(note);
}

void ComputerPlayerAgent::Run() {
    ++runs;
    const std::int32_t limit =
        g_aiPlayerSetup.get()->small_tower_interval * kRunsPerInterval + static_cast<std::int32_t>(g_aiPlayerNumber);
    if (static_cast<std::int32_t>(runs) <= limit) {
        return;
    }
    runs = 0;
    S3RE_CALL(kRecordBestCandidate, AI_RecordBestCandidate)(Value(BuildingType::SmallTower), kSmallTowerPriority, kAnyPlace,
                                                            kAnyPlace);
}

// Purpose: Every so many runs (by the player's setup, staggered by player
// number) the computer player asks for a new small tower, to expand.
void __fastcall COMPUTER_PLAYER_AGENT_Run(ComputerPlayerAgent* self, void* /*edx*/) {
    self->ComputerPlayerAgent::Run();
}

// ---------------------------------------------------------------------------
// Taking a note: the build agent and the house request agent (slot 3)
// ---------------------------------------------------------------------------
//
//   0x005654d0 T_DO_BUILD_HOUSE_AGENT::TakeNote(note), ret 4: marks the
//              note taken (BLACK_BOARD_NOTE::SetFlags(2), handler = the
//              agent's kind), makes a HOUSE_REQUEST_NOTE (operator new
//              0x2c, vtable 0x65a558, Init 0x578760 with the note's type,
//              x, y and value words) and adds it under the note
//              (CComputerPlayer::AddNoteUnder 0x551230). Out of memory:
//              Win32::ThrowOutOfMemory(0x731b44, 0x731b4c, line 176). AX =
//              100 (the upper half is AddNoteUnder's).
//   0x005787c0 HOUSE_REQUEST_AGENT::TakeNote(note), ret 4: the same with
//              two children: a HOUSE_GROUND_REQUEST_NOTE (0x4c bytes;
//              vtable 0x65a56c, the WrappedPos constructor 0x597070 on
//              +0x2c, vtable 0x65a598, Init 0x575d60 with type, x, y and
//              the value word as the search radius; line 177) and a
//              LOCAL_WARE_REQUEST_NOTE (0x24 bytes; vtable 0x65a5ac, Init
//              0x57ab20 with type, x, y; line 182), each added under the
//              note. The Init arguments are pushed as dwords whose upper
//              halves are register or stack leftovers; every Init reads
//              only the low words.
// The SEH frames of the originals only delete the new note when its Init
// throws (they don't).

std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_TakeNote(ai::DoBuildHouseAgent* self, void* edx, DoBuildHouseNote* note);
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_TakeNote(ai::HouseRequestAgent* self, void* edx, HouseRequestNote* note);

S3RE_HOOK(0x005654d0, T_DO_BUILD_HOUSE_AGENT_TakeNote, decltype(&T_DO_BUILD_HOUSE_AGENT_TakeNote), Original_T_DO_BUILD_HOUSE_AGENT_TakeNote,
          T_DO_BUILD_HOUSE_AGENT_TakeNote);
using TakeNoteFn = decltype(&HOUSE_REQUEST_AGENT_TakeNote);
S3RE_HOOK(0x005787c0, HOUSE_REQUEST_AGENT_TakeNote, TakeNoteFn, Original_HOUSE_REQUEST_AGENT_TakeNote,
          HOUSE_REQUEST_AGENT_TakeNote);

namespace {

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;      // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kAddNoteUnder = 0x00551230;          // CComputerPlayer::AddNoteUnder (thiscall)
constexpr std::uintptr_t kHouseRequestInit = 0x00578760;      // HOUSE_REQUEST_NOTE::Init
constexpr std::uintptr_t kGroundRequestInit = 0x00575d60;     // HOUSE_GROUND_REQUEST_NOTE::Init
constexpr std::uintptr_t kLocalWareRequestInit = 0x0057ab20;  // LOCAL_WARE_REQUEST_NOTE::Init
constexpr std::uintptr_t kWrappedPosConstruct = 0x00597070;   // AI::WrappedPos::WrappedPos
constexpr std::uint32_t kNoteFlagTaken = 2;                   // kNoteTaken
// The source lines of the out-of-memory checks (Rainer\CompDoBuildHouseReq.cpp, CompHouseReq.cpp).
constexpr std::uint32_t kBuildHouseNewLine = 176;
constexpr std::uint32_t kGroundRequestNewLine = 177;
constexpr std::uint32_t kWareRequestNewLine = 182;

void ThrowOutOfMemory(const GameText& file, std::uint32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kNotePtr.c_str(), file.c_str(),
                                                         static_cast<std::int32_t>(line));
}

std::uint32_t AddNoteUnder(BlackBoardNote* child, RequestNote* parent, const BlackBoardAgent* agent) {
    return g_aiPlayer.get()->AddNoteUnder(child, parent, agent);
}

void MarkTaken(const BlackBoardAgent* self, RequestNote* note) {
    SetFlags(note, kNoteFlagTaken);
    note->handler = self->kind;
}

}  // namespace

std::uint32_t DoBuildHouseAgent::TakeNote(BlackBoardNote* order) {
    auto* const note = static_cast<DoBuildHouseNote*>(order);
    MarkTaken(this, note);
    auto* const request = new HouseRequestNote(note->building_type, note->x, note->y, note->value22);
    if (request == nullptr) {
        ThrowOutOfMemory(texts::kBuildHouseSourceFile, kBuildHouseNewLine);
    }
    const std::uint32_t added = AddNoteUnder(request, note, this);
    return (added & 0xffff0000u) | kSucceeded;
}

// Purpose: The build agent takes an order to build a house and asks for
// the house (a HOUSE_REQUEST_NOTE under it).
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_TakeNote(ai::DoBuildHouseAgent* self, void* /*edx*/, DoBuildHouseNote* note) {
    return self->DoBuildHouseAgent::TakeNote(note);
}

std::uint32_t HouseRequestAgent::TakeNote(BlackBoardNote* houseRequest) {
    auto* const note = static_cast<HouseRequestNote*>(houseRequest);
    MarkTaken(this, note);
    auto* const ground = new HouseGroundRequestNote(note->building_type, note->x, note->y, note->value22);
    if (ground == nullptr) {
        ThrowOutOfMemory(texts::kHouseRequestSourceFile, kGroundRequestNewLine);
    }
    AddNoteUnder(ground, note, this);
    auto* const ware = new LocalWareRequestNote(note->building_type, note->x, note->y);
    if (ware == nullptr) {
        ThrowOutOfMemory(texts::kHouseRequestSourceFile, kWareRequestNewLine);
    }
    const std::uint32_t added = AddNoteUnder(ware, note, this);
    return (added & 0xffff0000u) | kSucceeded;
}

// Purpose: The house request agent takes a house request and asks for the
// ground (a HOUSE_GROUND_REQUEST_NOTE) and the worker's tool (a
// LOCAL_WARE_REQUEST_NOTE) under it.
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_TakeNote(ai::HouseRequestAgent* self, void* /*edx*/, HouseRequestNote* note) {
    return self->HouseRequestAgent::TakeNote(note);
}

// ---------------------------------------------------------------------------
// The build agent's turn on its order (slot 4)
// ---------------------------------------------------------------------------
//
//   0x005655c0 T_DO_BUILD_HOUSE_AGENT::WorkOnNote(note), ret 4:
//              CComputerPlayer::DeactivateNoteOf(g_aiPlayer, note) (EDX is
//              the caller's in the original and only reaches the upper
//              half of the id, of which the list search uses the word;
//              ours passes 0); with state bit 2 (the
//              house was placed, NoteReported 0x5656a0) the agent's own
//              slot 10 (Execute, the note): AX != 0 is success. Otherwise,
//              unless state bit 4 (no site), ++reports and while it is not
//              5 the agent takes the note again (its slot 3) and returns AX
//              = 100. Giving up (no site, or the fifth try): the area at
//              the note's place (AI::AreaAlongRow 0x5996c0, x / y words)
//              and in every node of g_aiLandEvaluation's list of
//              g_aiPlayerNumber with that area (word compare)
//              type_blocked[building type] = 0. Then (also after a success)
//              DoomNoteOf(g_aiPlayer, note) and ReportToRequester(note,
//              success ? 100 : 0, 0); AX = that result. (The upper halves
//              of EAX come from the last callee; CComputerPlayer::WorkOnNote
//              doesn't use EAX. The upper half of EDX that DoomNoteOf puts
//              into the id is never stored: only the word goes into the
//              list; ours passes 0.)

std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_WorkOnNote(ai::DoBuildHouseAgent* self, void* edx, DoBuildHouseNote* note);

using BuildWorkFn = decltype(&T_DO_BUILD_HOUSE_AGENT_WorkOnNote);
S3RE_HOOK(0x005655c0, T_DO_BUILD_HOUSE_AGENT_WorkOnNote, BuildWorkFn, Original_T_DO_BUILD_HOUSE_AGENT_WorkOnNote,
          T_DO_BUILD_HOUSE_AGENT_WorkOnNote);

namespace {

constexpr std::uintptr_t kDoomNoteOf = 0x00551760;    // CComputerPlayer::DoomNoteOf (thiscall)
constexpr std::uintptr_t kAreaAlongRow = 0x005996c0;  // AI::AreaAlongRow (fastcall, values)
constexpr std::uint16_t kMaxTries = 5;                // TrackedRequestNote::reports: takes of the note before giving up

// 0x565617: the order's building type may be tried again in the area.
void UnblockTypeInArea(const RequestNote* note) {
    const auto area = static_cast<std::uint16_t>(ai::AreaAlongRow(note->x, note->y));
    const auto* land = g_aiLandEvaluation.get();
    for (AiAreaNode* node = land->lists[g_aiPlayerNumber].head->next; node != land->lists[g_aiPlayerNumber].head;
         node = node->next) {
        if (node->value.area == area) {
            node->value.type_blocked[note->building_type] = 0;
        }
    }
}

}  // namespace

std::uint32_t DoBuildHouseAgent::WorkOnNote(BlackBoardNote* order) {
    auto* const note = static_cast<DoBuildHouseNote*>(order);
    S3RE_CALL(kDeactivateNoteOf, CComputerPlayer_DeactivateNoteOf)(g_aiPlayer, nullptr, note);
    bool success = false;
    if ((note->state & kBuildPlaced) != 0 &&
        static_cast<std::uint16_t>(Execute(note)) != 0) {
        success = true;
    } else {
        if ((note->state & kBuildNoSite) == 0) {
            ++note->reports;
            if (note->reports != kMaxTries) {
                TakeNote(note);
                return kSucceeded;
            }
        }
        UnblockTypeInArea(note);
    }
    S3RE_CALL(kDoomNoteOf, CComputerPlayer_DoomNoteOf)(g_aiPlayer, nullptr, note);
    const std::uint32_t result = success ? kSucceeded : 0;
    Report(note, result, 0);
    return result;
}

// Purpose: The build agent's turn on a build order: carries it out once
// the house request found and placed a site; else asks again (up to five
// times) and finally gives the order up, letting the area try that
// building type again.
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_WorkOnNote(ai::DoBuildHouseAgent* self, void* /*edx*/, DoBuildHouseNote* note) {
    return self->DoBuildHouseAgent::WorkOnNote(note);
}

}  // namespace s3re::game
