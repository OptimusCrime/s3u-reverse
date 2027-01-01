// How the request agents answer notes, and the agent that asks for small towers (re/computer_players.md "Requests").

#include "game/ai/ai_helpers.h"
#include "game/ai/ai_small_helpers.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <memory>
#include <utility>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::uint16_t kSucceeded = 100;  // the result of a successful request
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

void ActivateNote(BlackBoardNote* note) { g_aiPlayer->ActivateNoteOf(note); }

void SetFlags(BlackBoardNote* note, std::uint32_t bits) { note->SetFlags(bits); }

void Report(BlackBoardNote* note, std::uint32_t result, std::uint32_t value) { note->ReportToRequester(result, value); }

}  // namespace

S3RE_METHOD(0x00576530, HouseGroundRequestAgent::WorkOnNote);
S3RE_METHOD(0x005846a0, ComputerPlayerAgent::Run);

void DoBuildHouseAgent::NoteReported(BlackBoardNote* parentNote, BlackBoardNote* /*child*/, std::uint32_t result,
                                     std::uint32_t value) {
    auto* const parent = static_cast<DoBuildHouseNote*>(parentNote);
    ActivateNote(parent);
    if (static_cast<std::uint16_t>(result) == kSucceeded) {
        parent->state = kBuildPlaced;
        return;
    }
    parent->state = (value & 1) != 0 ? kBuildSiteFound : kBuildNoSite;
}

void HouseRequestAgent::NoteReported(BlackBoardNote* parentNote, BlackBoardNote* child, std::uint32_t result,
                                     std::uint32_t value) {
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
            parent->state |= kGroundOk;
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

// The ground request agent's turn: checks the next few positions of its spiral around the wanted place and reports the
// first acceptable site (x | y << 16, or that there is none) to the house request.
std::uint32_t HouseGroundRequestAgent::WorkOnNote(BlackBoardNote* activeNote) {
    auto* const note = static_cast<HouseGroundRequestNote*>(activeNote);
    for (std::uint16_t step = 0; step < g_aiPlayerSetup.get()->positions_per_turn; ++step) {
        if (note->skip_check == 0) {
            const std::uint32_t x = static_cast<std::uint16_t>(note->spiral.x);
            const std::uint32_t y = static_cast<std::uint16_t>(note->spiral.y);
            if (static_cast<std::uint16_t>(AI_TileOwner(ai::LowWord(x), ai::LowWord(y))) == g_aiPlayerNumber &&
                note->CheckAndImproveSite() != 0) {
                note->found = 1;
                g_aiPlayer->DeactivateNoteOf(note);
                SetFlags(note, kNoteFlagReported);
                const std::uint32_t site =
                    (static_cast<std::uint32_t>(static_cast<std::int32_t>(note->spiral.y)) << 16) +
                    static_cast<std::uint32_t>(static_cast<std::int32_t>(note->spiral.x));
                Report(note, kSucceeded, site);
                return kSucceeded;
            }
        } else {
            note->skip_check = 0;
        }
        if (note->NextSpiralPosition() == 0) {
            SetFlags(note, kNoteFlagReported);
            Report(note, 0, 0);
            return kSucceeded;
        }
    }
    return kSucceeded;
}

// 0x5846a0: Every so many runs (by the player's setup, staggered by player number) the computer player asks for a new
// small tower, to expand.
void ComputerPlayerAgent::Run() {
    ++runs;
    const std::int32_t limit =
        g_aiPlayerSetup.get()->small_tower_interval * kRunsPerInterval + static_cast<std::int32_t>(g_aiPlayerNumber);
    if (static_cast<std::int32_t>(runs) <= limit) {
        return;
    }
    runs = 0;
    AI_RecordBestCandidate(Value(BuildingType::SmallTower), kSmallTowerPriority, kAnyPlace, kAnyPlace);
}

// ---------------------------------------------------------------- taking a note

S3RE_METHOD(0x005787c0, HouseRequestAgent::TakeNote);

namespace {

constexpr std::uint32_t kNoteFlagTaken = 2;  // kNoteTaken
// The source lines of the out-of-memory checks (Rainer\CompDoBuildHouseReq.cpp, CompHouseReq.cpp).

std::uint32_t AddNoteUnder(std::unique_ptr<BlackBoardNote> child, RequestNote* parent, const BlackBoardAgent* agent) {
    return g_aiPlayer.get()->AddNoteUnder(std::move(child), parent, agent);
}

void MarkTaken(const BlackBoardAgent* self, RequestNote* note) {
    SetFlags(note, kNoteFlagTaken);
    note->handler = self->kind;
}

}  // namespace

std::uint32_t DoBuildHouseAgent::TakeNote(BlackBoardNote* order) {
    auto* const note = static_cast<DoBuildHouseNote*>(order);
    MarkTaken(this, note);
    auto request = std::make_unique<HouseRequestNote>(note->building_type, note->x, note->y, note->value22);
    const std::uint32_t added = AddNoteUnder(std::move(request), note, this);
    return (added & 0xffff0000u) | kSucceeded;
}

// 0x5787c0: The house request agent takes a house request and asks for the ground (a HOUSE_GROUND_REQUEST_NOTE) and the
// worker's tool (a LOCAL_WARE_REQUEST_NOTE) under it.
std::uint32_t HouseRequestAgent::TakeNote(BlackBoardNote* houseRequest) {
    auto* const note = static_cast<HouseRequestNote*>(houseRequest);
    MarkTaken(this, note);
    auto ground = std::make_unique<HouseGroundRequestNote>(note->building_type, note->x, note->y, note->value22);
    AddNoteUnder(std::move(ground), note, this);
    auto ware = std::make_unique<LocalWareRequestNote>(note->building_type, note->x, note->y);
    const std::uint32_t added = AddNoteUnder(std::move(ware), note, this);
    return (added & 0xffff0000u) | kSucceeded;
}

// ---------------------------------------------------------------- the build agent's turn on its order

S3RE_METHOD(0x005655c0, DoBuildHouseAgent::WorkOnNote);

namespace {

// TrackedRequestNote::reports: takes of the note before giving up
constexpr std::uint16_t kMaxTries = 5;

// 0x565617: the order's building type may be tried again in the area.
void UnblockTypeInArea(const RequestNote* note) {
    const auto area = static_cast<std::uint16_t>(ai::AreaAlongRow(note->x, note->y));
    for (AiArea& record : g_aiLandEvaluation->areas[g_aiPlayerNumber]) {
        if (record.area == area) {
            record.type_blocked[note->building_type] = 0;
        }
    }
}

}  // namespace

// The build agent's turn on a build order: carries it out once the house request found and placed a site; else asks
// again (up to five times) and finally gives the order up, letting the area try that building type again.
std::uint32_t DoBuildHouseAgent::WorkOnNote(BlackBoardNote* order) {
    auto* const note = static_cast<DoBuildHouseNote*>(order);
    g_aiPlayer->DeactivateNoteOf(note);
    bool success = false;
    if ((note->state & kBuildPlaced) != 0 && static_cast<std::uint16_t>(Execute(note)) != 0) {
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
    g_aiPlayer->DoomNoteOf(note);
    const std::uint32_t result = success ? kSucceeded : 0;
    Report(note, result, 0);
    return result;
}

}  // namespace s3re::game
