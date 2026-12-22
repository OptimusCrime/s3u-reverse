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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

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
void __fastcall HOUSE_REQUEST_NOTE_Init(s3re::game::ai::RequestNote* self, void* edx, std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t value);  // ai/ai_request_notes.cpp
void __fastcall LOCAL_WARE_REQUEST_NOTE_Init(s3re::game::ai::RequestNote* self, void* edx, std::uint32_t type, std::uint32_t x, std::uint32_t y);  // ai/ai_request_notes.cpp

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
// T_DO_BUILD_HOUSE_NOTE states (RequestNote::state).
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

void __fastcall T_DO_BUILD_HOUSE_AGENT_NoteReported(ai::DoBuildHouseAgent* self, void* edx, RequestNote* parent, BlackBoardNote* child,
                                                    std::uint32_t result, std::uint32_t value);
void __fastcall HOUSE_REQUEST_AGENT_NoteReported(ai::HouseRequestAgent* self, void* edx, RequestNote* parent, BlackBoardNote* child,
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
    auto* const parent = static_cast<RequestNote*>(parentNote);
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
void __fastcall T_DO_BUILD_HOUSE_AGENT_NoteReported(ai::DoBuildHouseAgent* self, void* /*edx*/, RequestNote* parent,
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
void __fastcall HOUSE_REQUEST_AGENT_NoteReported(ai::HouseRequestAgent* self, void* /*edx*/, RequestNote* parent,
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
            if (static_cast<std::uint16_t>(S3RE_CALL(kTileOwner, AI_TileOwner)(ai::LowWord(&x), ai::LowWord(&y))) == g_aiPlayerNumber &&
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Notes in buffers with random bytes; ActivateNoteOf, DeactivateNoteOf,
// SetFlags, ReportToRequester, CheckAndImproveSite and NextSpiralPosition
// stubbed (recorded; the last two answer at random, NextSpiralPosition
// sometimes runs out). TileOwner runs on a small world whose tiles belong
// to players 0..2. RecordBestCandidate runs on a player data buffer.
// Compared: the buffers, the stub calls, AX (WorkOnNote).

namespace {

constexpr std::uint32_t kTestMap = 32;

struct StubCall {
    std::uint32_t callee, self, args[2];
    bool operator==(const StubCall& other) const {
        return callee == other.callee && self == other.self && args[0] == other.args[0] && args[1] == other.args[1];
    }
};

struct AgentFunctions {
    decltype(&T_DO_BUILD_HOUSE_AGENT_NoteReported) build;
    decltype(&HOUSE_REQUEST_AGENT_NoteReported) house;
    GroundWorkFn ground;
    RunFn run;
};

void CompareAgents(test::Context& ctx, const AgentFunctions& candidate, int cases) {
    const AgentFunctions original{Original_T_DO_BUILD_HOUSE_AGENT_NoteReported, Original_HOUSE_REQUEST_AGENT_NoteReported,
                                  Original_HOUSE_GROUND_REQUEST_AGENT_WorkOnNote, Original_COMPUTER_PLAYER_AGENT_Run};
    CGameData* const savedWorld = g_aiWorld;
    ComputerPlayer* const savedPlayer = g_aiPlayer;
    AiPlayerSetup* const savedSetup = g_aiPlayerSetup;
    AiPlayerData* const savedData = g_aiPlayerData;
    const std::uint8_t savedNumber = g_aiPlayerNumber;
    const std::uint16_t savedX = g_aiMapSizeX, savedY = g_aiMapSizeY;
    test::WorldBuffer buffer(sizeof(CGameData));
    CGameData* world = buffer.world();
    g_aiWorld = world;
    g_aiMapSizeX = static_cast<std::uint16_t>(kTestMap);
    g_aiMapSizeY = static_cast<std::uint16_t>(kTestMap);
    std::vector<std::uint8_t> setupBytes(sizeof(AiPlayerSetup));
    auto* setup = reinterpret_cast<AiPlayerSetup*>(setupBytes.data());
    g_aiPlayerSetup = setup;

    std::vector<StubCall>* log = nullptr;
    test::Rng* stubRng = nullptr;
    std::uint32_t checkOdds = 2, nextOdds = 8;
    const auto record = [&](std::uintptr_t callee, std::uint32_t self, const std::uint32_t* args, int count) {
        StubCall call{static_cast<std::uint32_t>(callee), self, {0, 0}};
        for (int k = 0; k < count; ++k) {
            call.args[k] = args[k];
        }
        log->push_back(call);
    };
    // The answers come from a sequence per case, replayed for the second run.
    std::vector<std::uint32_t> answers;
    std::size_t answerIndex = 0;
    const auto answer = [&](std::uint32_t odds) -> std::uint32_t {
        if (answerIndex == answers.size()) {
            answers.push_back(stubRng->Chance(1, odds) ? 0 : 1 + stubRng->Below(5));
        }
        return answers[answerIndex++];
    };
    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    stubs.Install<1, kActivateNoteOf>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        record(kActivateNoteOf, self, args, 1);
        return 0u;
    });
    stubs.Install<1, kDeactivateNoteOf>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        record(kDeactivateNoteOf, self, args, 1);
        return 0u;
    });
    stubs.Install<1, kSetFlags>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        record(kSetFlags, self, args, 1);
        return 0u;
    });
    stubs.Install<2, kReportToRequester>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        record(kReportToRequester, self, args, 2);
        return 0u;
    });
    stubs.Install<0, kCheckAndImproveSite>([&](CGameData*, std::uint32_t self, const std::uint32_t*) {
        record(kCheckAndImproveSite, self, nullptr, 0);
        return answer(checkOdds) % 2;
    });
    stubs.Install<0, kNextSpiralPosition>([&](CGameData*, std::uint32_t self, const std::uint32_t*) {
        record(kNextSpiralPosition, self, nullptr, 0);
        // the stub moves the spiral like the real one would (both runs alike)
        auto* note = reinterpret_cast<HouseGroundRequestNote*>(self);
        note->spiral.x = static_cast<std::int16_t>((note->spiral.x + 3) % (kTestMap + 2));
        note->spiral.y = static_cast<std::int16_t>((note->spiral.y + 5) % (kTestMap + 2));
        return answer(nextOdds);
    });
    for (std::uint32_t x = 0; x < kTestMap; ++x) {
        for (std::uint32_t y = 0; y < kTestMap; ++y) {
            world->tiles[x][y].owner = static_cast<std::uint8_t>((x / 8 + y / 8) % 4 == 3 ? 0xff : (x / 8 + y / 8) % 3);
        }
    }
    constexpr std::size_t kBytes = 0x60;
    std::vector<std::uint8_t> dataA(sizeof(AiPlayerData) + 16), dataB(sizeof(AiPlayerData) + 16);
    int reports = 0;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        stubRng = &rng;
        answers.clear();
        std::uint8_t a[kBytes], b[kBytes], childA[kBytes], childB[kBytes];
        rng.Fill(a, kBytes);
        rng.Fill(childA, kBytes);
        g_aiPlayer = reinterpret_cast<ComputerPlayer*>(rng.Next32());
        g_aiPlayerNumber = static_cast<std::uint8_t>(rng.Below(3));
        rng.Fill(dataA.data(), dataA.size());
        dataB = dataA;
        setup->positions_per_turn = static_cast<std::uint16_t>(rng.Chance(1, 10) ? 0 : 1 + rng.Below(6));
        setup->small_tower_interval = static_cast<std::uint16_t>(rng.Chance(1, 10) ? rng.Next32() : rng.Below(8));
        checkOdds = 1 + rng.Below(4);
        nextOdds = 1 + rng.Below(10);
        const int op = static_cast<int>(rng.Below(4));
        const std::uint32_t result = rng.Chance(1, 2) ? 100 | (rng.Chance(1, 3) ? rng.Next32() & 0xffff0000u : 0)
                                                      : rng.Below(3);
        const std::uint32_t value = rng.Next32();
        auto* noteA = reinterpret_cast<HouseGroundRequestNote*>(a);
        auto* childNote = reinterpret_cast<BlackBoardNote*>(childA);
        switch (op) {
        case 1:
            childNote->type = static_cast<std::uint16_t>(rng.Chance(1, 8) ? rng.Below(5) : rng.Below(2));
            reinterpret_cast<RequestNote*>(a)->reports = static_cast<std::uint16_t>(rng.Below(3));
            reinterpret_cast<RequestNote*>(a)->state = static_cast<std::uint16_t>(rng.Below(4));
            break;
        case 2:
            noteA->spiral.x = static_cast<std::int16_t>(rng.Below(kTestMap + 2));
            noteA->spiral.y = static_cast<std::int16_t>(rng.Chance(1, 20) ? rng.Next32() : rng.Below(kTestMap));
            noteA->skip_check = rng.Chance(1, 4) ? rng.Next32() : 0;
            break;
        case 3: {
            auto* agent = reinterpret_cast<ComputerPlayerAgent*>(a);
            const std::int32_t limit = setup->small_tower_interval * kRunsPerInterval + g_aiPlayerNumber;
            if (rng.Chance(1, 2)) {
                agent->runs = static_cast<std::uint16_t>(limit + static_cast<std::int32_t>(rng.Below(3)) - 1);
            }
            break;
        }
        default: break;
        }
        std::memcpy(b, a, kBytes);
        std::memcpy(childB, childA, kBytes);
        std::vector<StubCall> logA, logB;
        std::uint32_t ra = 0, rb = 0;
        const auto run = [&](const AgentFunctions& f, std::uint8_t* note, std::uint8_t* child) -> std::uint32_t {
            switch (op) {
            case 0:
                f.build(nullptr, nullptr, reinterpret_cast<RequestNote*>(note), reinterpret_cast<BlackBoardNote*>(child),
                        result, value);
                return 0;
            case 1:
                f.house(nullptr, nullptr, reinterpret_cast<RequestNote*>(note), reinterpret_cast<BlackBoardNote*>(child),
                        result, value);
                return 0;
            case 2: return f.ground(nullptr, nullptr, reinterpret_cast<HouseGroundRequestNote*>(note)) & 0xffff;
            default: f.run(reinterpret_cast<ComputerPlayerAgent*>(note), nullptr); return 0;
            }
        };
        log = &logA;
        answerIndex = 0;
        g_aiPlayerData = reinterpret_cast<AiPlayerData*>(dataA.data());
        ra = run(original, a, childA);
        log = &logB;
        answerIndex = 0;
        g_aiPlayerData = reinterpret_cast<AiPlayerData*>(dataB.data());
        rb = run(candidate, b, childB);
        // The notes live in different buffers: compare the recorded `this`
        // relative to each buffer.
        for (StubCall& call : logA) {
            call.self -= call.self - reinterpret_cast<std::uint32_t>(a) < kBytes ? reinterpret_cast<std::uint32_t>(a) : 0;
            call.args[0] -= call.args[0] - reinterpret_cast<std::uint32_t>(a) < kBytes ? reinterpret_cast<std::uint32_t>(a) : 0;
        }
        for (StubCall& call : logB) {
            call.self -= call.self - reinterpret_cast<std::uint32_t>(b) < kBytes ? reinterpret_cast<std::uint32_t>(b) : 0;
            call.args[0] -= call.args[0] - reinterpret_cast<std::uint32_t>(b) < kBytes ? reinterpret_cast<std::uint32_t>(b) : 0;
        }
        for (const StubCall& call : logA) {
            reports += call.callee == kReportToRequester ? 1 : 0;
        }
        bool same = S3RE_EXPECT_EQ(ra, rb);
        same &= S3RE_EXPECT_MEM_EQ(a, b, kBytes);
        same &= S3RE_EXPECT_MEM_EQ(childA, childB, kBytes);
        same &= S3RE_EXPECT_MEM_EQ(dataA.data(), dataB.data(), dataA.size());
        same &= S3RE_EXPECT(logA == logB);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d (%u vs %u calls)", i, op, static_cast<unsigned>(logA.size()),
                     static_cast<unsigned>(logB.size()));
        }
        stubs.Take();
    }
    if (cases >= 1000 && !S3RE_EXPECT(reports >= cases / 10)) {
        ctx.Fail(__FILE__, __LINE__, "  only %d reports", reports);
    }
    g_aiWorld = savedWorld;
    g_aiPlayer = savedPlayer;
    g_aiPlayerSetup = savedSetup;
    g_aiPlayerData = savedData;
    g_aiPlayerNumber = savedNumber;
    g_aiMapSizeX = savedX;
    g_aiMapSizeY = savedY;
}

void __fastcall WrongHouseReported(ai::HouseRequestAgent* self, void* edx, RequestNote* parent, BlackBoardNote* child,
                                   std::uint32_t result, std::uint32_t value) {
    // Wrong: the ground request's site only on success.
    auto* request = static_cast<HouseRequestNote *>(parent);
    const std::uint32_t site = request->site;
    HOUSE_REQUEST_AGENT_NoteReported(self, edx, parent, child, result, value);
    if (child->type == Value(NoteType::HouseGroundRequest) && static_cast<std::uint16_t>(result) == 0) {
        request->site = site;
    }
}

void __fastcall WrongRun(ComputerPlayerAgent* self, void* edx) {
    // Wrong: the limit counts as reached.
    const std::int32_t limit =
        g_aiPlayerSetup.get()->small_tower_interval * kRunsPerInterval + static_cast<std::int32_t>(g_aiPlayerNumber);
    if (static_cast<std::int32_t>(static_cast<std::uint16_t>(self->runs + 1)) == limit) {
        self->runs = static_cast<std::uint16_t>(limit);  // one more, then the original's path
    }
    COMPUTER_PLAYER_AGENT_Run(self, edx);
}

}  // namespace

S3RE_TEST(AiRequestAgents_MatchOriginal) {
    CompareAgents(ctx,
                  {&T_DO_BUILD_HOUSE_AGENT_NoteReported, &HOUSE_REQUEST_AGENT_NoteReported,
                   &HOUSE_GROUND_REQUEST_AGENT_WorkOnNote, &COMPUTER_PLAYER_AGENT_Run},
                  4000);
}

S3RE_TEST(AiRequestAgents_ComparisonDetectsWrongImplementation) {
    const AgentFunctions wrongs[] = {
        {&T_DO_BUILD_HOUSE_AGENT_NoteReported, &WrongHouseReported, &HOUSE_GROUND_REQUEST_AGENT_WorkOnNote,
         &COMPUTER_PLAYER_AGENT_Run},
        {&T_DO_BUILD_HOUSE_AGENT_NoteReported, &HOUSE_REQUEST_AGENT_NoteReported, &HOUSE_GROUND_REQUEST_AGENT_WorkOnNote,
         &WrongRun},
    };
    for (const AgentFunctions& wrong : wrongs) {
        test::Context quiet(ctx.name(), 1, /*quiet=*/true);
        CompareAgents(quiet, wrong, 4000);
        S3RE_EXPECT(quiet.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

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

std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_TakeNote(ai::DoBuildHouseAgent* self, void* edx, RequestNote* note);
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_TakeNote(ai::HouseRequestAgent* self, void* edx, RequestNote* note);

S3RE_HOOK(0x005654d0, T_DO_BUILD_HOUSE_AGENT_TakeNote, decltype(&T_DO_BUILD_HOUSE_AGENT_TakeNote), Original_T_DO_BUILD_HOUSE_AGENT_TakeNote,
          T_DO_BUILD_HOUSE_AGENT_TakeNote);
using TakeNoteFn = decltype(&HOUSE_REQUEST_AGENT_TakeNote);
S3RE_HOOK(0x005787c0, HOUSE_REQUEST_AGENT_TakeNote, TakeNoteFn, Original_HOUSE_REQUEST_AGENT_TakeNote,
          HOUSE_REQUEST_AGENT_TakeNote);

namespace {

constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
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
// The sizes of the new notes.
constexpr std::uint32_t kHouseRequestNoteBytes = 0x2c;
constexpr std::uint32_t kGroundRequestNoteBytes = 0x4c;
constexpr std::uint32_t kWareRequestNoteBytes = 0x24;  // (RequestNote without +0x24..+0x27)
static_assert(sizeof(HouseRequestNote) == kHouseRequestNoteBytes);
static_assert(sizeof(HouseGroundRequestNote) == kGroundRequestNoteBytes);

void* NewNote(std::uint32_t size) {
    return S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(size);
}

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
    auto* const note = static_cast<RequestNote*>(order);
    MarkTaken(this, note);
    auto* const request = static_cast<RequestNote*>(NewNote(kHouseRequestNoteBytes));
    if (request != nullptr) {
        request->vtable = vtables::kHouseRequestNote;
        S3RE_CALL(kHouseRequestInit, HOUSE_REQUEST_NOTE_Init)(request, nullptr, note->building_type, note->x, note->y,
                                                              note->value22);
    } else {
        ThrowOutOfMemory(texts::kBuildHouseSourceFile, kBuildHouseNewLine);
    }
    const std::uint32_t added = AddNoteUnder(request, note, this);
    return (added & 0xffff0000u) | kSucceeded;
}

// Purpose: The build agent takes an order to build a house and asks for
// the house (a HOUSE_REQUEST_NOTE under it).
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_TakeNote(ai::DoBuildHouseAgent* self, void* /*edx*/, RequestNote* note) {
    return self->DoBuildHouseAgent::TakeNote(note);
}

std::uint32_t HouseRequestAgent::TakeNote(BlackBoardNote* houseRequest) {
    auto* const note = static_cast<RequestNote*>(houseRequest);
    MarkTaken(this, note);
    auto* const ground = static_cast<HouseGroundRequestNote*>(NewNote(kGroundRequestNoteBytes));
    if (ground != nullptr) {
        ground->vtable = vtables::kBlackBoardNote;  // the base constructor, inlined
        ground->spiral.Construct();
        ground->vtable = vtables::kHouseGroundRequestNote;
        ground->Init(note->building_type, note->x, note->y, note->value22);
    } else {
        ThrowOutOfMemory(texts::kHouseRequestSourceFile, kGroundRequestNewLine);
    }
    AddNoteUnder(ground, note, this);
    auto* const ware = static_cast<RequestNote*>(NewNote(kWareRequestNoteBytes));
    if (ware != nullptr) {
        ware->vtable = vtables::kLocalWareRequestNote;
        S3RE_CALL(kLocalWareRequestInit, LOCAL_WARE_REQUEST_NOTE_Init)(ware, nullptr, note->building_type, note->x,
                                                                       note->y);
    } else {
        ThrowOutOfMemory(texts::kHouseRequestSourceFile, kWareRequestNewLine);
    }
    const std::uint32_t added = AddNoteUnder(ware, note, this);
    return (added & 0xffff0000u) | kSucceeded;
}

// Purpose: The house request agent takes a house request and asks for the
// ground (a HOUSE_GROUND_REQUEST_NOTE) and the worker's tool (a
// LOCAL_WARE_REQUEST_NOTE) under it.
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_TakeNote(ai::HouseRequestAgent* self, void* /*edx*/, RequestNote* note) {
    return self->HouseRequestAgent::TakeNote(note);
}

#if S3RE_WITH_TESTS
// Tests: the callees stubbed (SetFlags, the Inits, the WrappedPos
// constructor, AddNoteUnder; recorded), operator new real (the new notes
// are compared byte for byte up to the stubs, relative to their own
// address). The out-of-memory path is covered by the emulator specs.

namespace {

struct TakeCall {
    std::uint32_t callee, self, args[5];
    bool operator==(const TakeCall& other) const {
        return callee == other.callee && self == other.self && std::memcmp(args, other.args, sizeof(args)) == 0;
    }
};

void CompareTakeNote(test::Context& ctx, TakeNoteFn candidate, TakeNoteFn original, int cases) {
    ComputerPlayer* const savedPlayer = g_aiPlayer;
    std::vector<TakeCall>* log = nullptr;
    std::vector<std::uint32_t> newBlocks;
    std::uint32_t addResult = 0;
    const auto record = [&](std::uintptr_t callee, std::uint32_t self, const std::uint32_t* args, int count) {
        TakeCall call{static_cast<std::uint32_t>(callee), self, {0, 0, 0, 0, 0}};
        // The Inits' arguments: only their low words (the originals push
        // register leftovers in the upper halves; every Init reads words).
        const bool words = callee == kHouseRequestInit || callee == kGroundRequestInit ||
                           callee == kLocalWareRequestInit;
        for (int k = 0; k < count; ++k) {
            call.args[k] = words ? args[k] & 0xffff : args[k];
        }
        log->push_back(call);
    };
    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    stubs.Install<1, kSetFlags>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        record(kSetFlags, self, args, 1);
        return 0u;
    });
    stubs.Install<4, kHouseRequestInit>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        record(kHouseRequestInit, *reinterpret_cast<const std::uint32_t*>(self), args, 4);  // (its vtable)
        return 0u;
    });
    stubs.Install<4, kGroundRequestInit>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        record(kGroundRequestInit, *reinterpret_cast<const std::uint32_t*>(self), args, 4);
        return 0u;
    });
    stubs.Install<3, kLocalWareRequestInit>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        record(kLocalWareRequestInit, *reinterpret_cast<const std::uint32_t*>(self), args, 3);
        return 0u;
    });
    stubs.Install<0, kWrappedPosConstruct>([&](CGameData*, std::uint32_t self, const std::uint32_t*) {
        // the note's vtable at the time, relative position
        record(kWrappedPosConstruct, *reinterpret_cast<const std::uint32_t*>(self - 0x2c), nullptr, 0);
        return 0u;
    });
    stubs.Install<3, kAddNoteUnder>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        newBlocks.push_back(args[0]);
        const std::uint32_t relative[3] = {*reinterpret_cast<const std::uint32_t*>(args[0]), args[1], args[2]};
        record(kAddNoteUnder, self, relative, 3);
        return addResult;
    });
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        std::uint8_t a[0x30], b[0x30];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        g_aiPlayer = reinterpret_cast<ComputerPlayer*>(rng.Next32());
        addResult = rng.Next32();
        std::uint8_t bytes[8];  // the agent and two bytes after it
        rng.Fill(bytes, sizeof(bytes));
        auto* const agent = reinterpret_cast<HouseRequestAgent*>(bytes);
        std::vector<TakeCall> logA, logB;
        log = &logA;
        const std::uint32_t ra = original(agent, nullptr, reinterpret_cast<RequestNote*>(a));
        log = &logB;
        const std::uint32_t rb = candidate(agent, nullptr, reinterpret_cast<RequestNote*>(b));
        // Relative note addresses in the logs (args[1] = the parent note).
        for (TakeCall& call : logA) {
            for (std::uint32_t& arg : call.args) {
                arg -= arg == reinterpret_cast<std::uint32_t>(a) ? arg : 0;
            }
            call.self -= call.self == reinterpret_cast<std::uint32_t>(a) ? call.self : 0;
        }
        for (TakeCall& call : logB) {
            for (std::uint32_t& arg : call.args) {
                arg -= arg == reinterpret_cast<std::uint32_t>(b) ? arg : 0;
            }
            call.self -= call.self == reinterpret_cast<std::uint32_t>(b) ? call.self : 0;
        }
        bool same = S3RE_EXPECT_EQ(ra, rb);
        same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        same &= S3RE_EXPECT(logA == logB);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
        }
        for (std::uint32_t block : newBlocks) {
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(block));
        }
        newBlocks.clear();
        stubs.Take();
    }
    g_aiPlayer = savedPlayer;
}

std::uint32_t __fastcall WrongHouseTakeNote(ai::HouseRequestAgent* self, void* edx, RequestNote* note) {
    // Wrong: the radius is the note's y.
    const std::uint16_t value = note->value22;
    note->value22 = note->y;
    const std::uint32_t result = HOUSE_REQUEST_AGENT_TakeNote(self, edx, note);
    note->value22 = value;
    return result;
}

}  // namespace

S3RE_TEST(AiTakeNote_MatchOriginal) {
    CompareTakeNote(ctx, test::AnyFunction(&T_DO_BUILD_HOUSE_AGENT_TakeNote), test::AnyFunction(Original_T_DO_BUILD_HOUSE_AGENT_TakeNote), 300);
    CompareTakeNote(ctx, &HOUSE_REQUEST_AGENT_TakeNote, Original_HOUSE_REQUEST_AGENT_TakeNote, 300);
}

S3RE_TEST(AiTakeNote_ComparisonDetectsWrongImplementation) {
    test::Context quiet(ctx.name(), 1, /*quiet=*/true);
    CompareTakeNote(quiet, &WrongHouseTakeNote, Original_HOUSE_REQUEST_AGENT_TakeNote, 300);
    S3RE_EXPECT(quiet.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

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

std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_WorkOnNote(ai::DoBuildHouseAgent* self, void* edx, RequestNote* note);

using BuildWorkFn = decltype(&T_DO_BUILD_HOUSE_AGENT_WorkOnNote);
S3RE_HOOK(0x005655c0, T_DO_BUILD_HOUSE_AGENT_WorkOnNote, BuildWorkFn, Original_T_DO_BUILD_HOUSE_AGENT_WorkOnNote,
          T_DO_BUILD_HOUSE_AGENT_WorkOnNote);

namespace {

constexpr std::uintptr_t kDoomNoteOf = 0x00551760;    // CComputerPlayer::DoomNoteOf (thiscall)
constexpr std::uintptr_t kAreaAlongRow = 0x005996c0;  // AI::AreaAlongRow (fastcall, values)
constexpr std::uint16_t kMaxTries = 5;                // RequestNote::reports: takes of the note before giving up

// 0x565617: the order's building type may be tried again in the area.
void UnblockTypeInArea(const RequestNote* note) {
    const auto area = static_cast<std::uint16_t>(ai::AreaAlongRow(note->x, note->y));
    const auto* land = g_aiLandEvaluation.get();
    const AiListNode* head = land->lists[g_aiPlayerNumber].head;
    for (auto* node = reinterpret_cast<AiPlayerData*>(head->next);
         reinterpret_cast<const AiListNode*>(node) != land->lists[g_aiPlayerNumber].head;
         node = node->next) {
        if (node->area == area) {
            node->type_blocked[note->building_type] = 0;
        }
    }
}

}  // namespace

std::uint32_t DoBuildHouseAgent::WorkOnNote(BlackBoardNote* order) {
    auto* const note = static_cast<RequestNote*>(order);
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
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_WorkOnNote(ai::DoBuildHouseAgent* self, void* /*edx*/, RequestNote* note) {
    return self->DoBuildHouseAgent::WorkOnNote(note);
}

#if S3RE_WITH_TESTS
// ---- tests
//
// The agent with a fake vtable whose slots 3 and 10 record (slot 10
// answers at random, sometimes with only the upper half set); the note
// with random bytes (state bits 2 / 4, reports around 4); DeactivateNoteOf,
// DoomNoteOf and ReportToRequester stubbed, AreaAlongRow replaced by a
// recorder answering one of the areas 0..3; a CEvaLand per side whose list
// of the player has 0..3 nodes (areas 0..3). Compared: AX, the note, the
// calls and every node's type_blocked.

namespace {

struct BuildWorkCall {
    std::uint32_t callee, a, b;
    bool operator==(const BuildWorkCall& o) const { return callee == o.callee && a == o.a && b == o.b; }
};

struct BuildWorkState {
    std::vector<BuildWorkCall>* calls = nullptr;
    std::uint32_t executeAnswer = 0;
    std::uint32_t area = 0;
    std::uintptr_t note = 0;
};
BuildWorkState g_buildWork;

// The note's address as 1 (the sides' notes are in different buffers).
std::uint32_t Relative(std::uint32_t pointer) {
    return pointer == g_buildWork.note ? 1 : pointer;
}

std::uint32_t __fastcall RecordTakeAgain(ai::DoBuildHouseAgent*, void*, RequestNote* note) {
    g_buildWork.calls->push_back({agent_slot::kTakeNote, Relative(reinterpret_cast<std::uint32_t>(note)), 0});
    return 0x12340000;
}

std::uint32_t __fastcall RecordExecute(ai::DoBuildHouseAgent*, void*, RequestNote* note) {
    g_buildWork.calls->push_back({agent_slot::kExecute, Relative(reinterpret_cast<std::uint32_t>(note)), 0});
    return g_buildWork.executeAnswer;
}

std::uint32_t __fastcall RecordAreaAlongRow(std::uint32_t x, std::uint32_t y) {
    g_buildWork.calls->push_back({kAreaAlongRow, x & 0xffff, y & 0xffff});
    return g_buildWork.area;
}

// A CEvaLand whose list of `player` holds nodes with the given areas.
struct TestNodes {
    AiLandEvaluation land{};
    std::vector<std::vector<std::uint8_t>> buffers;
    TestNodes(std::uint32_t player, const std::vector<std::uint16_t>& areas, std::uint32_t seed) {
        buffers.resize(areas.size() + 1, std::vector<std::uint8_t>(sizeof(AiPlayerData)));
        test::Rng fill(seed);
        for (auto& b : buffers) {
            fill.Fill(b.data(), b.size());
        }
        for (std::size_t k = 0; k < buffers.size(); ++k) {
            auto* node = reinterpret_cast<AiPlayerData*>(buffers[k].data());
            node->next = reinterpret_cast<ai::AiPlayerData*>(buffers[(k + 1) % buffers.size()].data());
            if (k > 0) {
                node->area = areas[k - 1];
            }
        }
        land.lists[player].head = reinterpret_cast<AiListNode*>(buffers[0].data());
        land.lists[player].count = static_cast<std::uint32_t>(areas.size());
    }
    std::vector<std::uint8_t> Blocked() const {
        std::vector<std::uint8_t> out;
        for (std::size_t k = 1; k < buffers.size(); ++k) {
            const auto* node = reinterpret_cast<const AiPlayerData*>(buffers[k].data());
            out.insert(out.end(), std::begin(node->type_blocked), std::end(node->type_blocked));
        }
        return out;
    }
};

void CompareBuildWork(test::Context& ctx, BuildWorkFn ours, int cases) {
    ComputerPlayer* const savedPlayer = g_aiPlayer;
    const std::uint8_t savedNumber = g_aiPlayerNumber;
    ai::AiLandEvaluation* const savedLand = g_aiLandEvaluation;
    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    stubs.Install<1, kDeactivateNoteOf>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        g_buildWork.calls->push_back({kDeactivateNoteOf, self, Relative(args[0])});
        return 0u;
    });
    stubs.Install<1, kDoomNoteOf>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        g_buildWork.calls->push_back({kDoomNoteOf, self, Relative(args[0])});
        return 0u;
    });
    stubs.Install<2, kReportToRequester>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        g_buildWork.calls->push_back({kReportToRequester, Relative(self), args[0] * 2 + (args[1] != 0 ? 1 : 0)});
        return 0xabcd0000u;
    });
    test::ScopedJump area(kAreaAlongRow, reinterpret_cast<void*>(&RecordAreaAlongRow));
    const void* vtable[16] = {};
    vtable[agent_slot::kTakeNote] = reinterpret_cast<const void*>(&RecordTakeAgain);
    vtable[agent_slot::kExecute] = reinterpret_cast<const void*>(&RecordExecute);
    msvc6::ObjectBytes<DoBuildHouseAgent> agent{};
    msvc6::StoreVtableWord(agent.get(), reinterpret_cast<std::uint32_t>(vtable));
    agent->kind = Value(AgentKind::DoBuildHouse);
    int givenUp = 0, retried = 0, executed = 0;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint32_t player = rng.Below(3);
        std::vector<std::uint16_t> areas(rng.Below(4));
        for (std::uint16_t& a : areas) {
            a = static_cast<std::uint16_t>(rng.Below(4));
        }
        const std::uint32_t seed = rng.Next32();
        TestNodes nodes[2] = {TestNodes(player, areas, seed), TestNodes(player, areas, seed)};
        std::uint8_t start[sizeof(RequestNote)];
        rng.Fill(start, sizeof(start));
        auto* startNote = reinterpret_cast<RequestNote*>(start);
        startNote->building_type = static_cast<std::uint16_t>(rng.Below(kBuildingTypeCount));
        startNote->state = static_cast<std::uint16_t>(rng.Chance(1, 4) ? rng.Next32() : rng.Below(16));
        startNote->reports = static_cast<std::uint16_t>(rng.Chance(1, 2) ? 3 + rng.Below(3) : rng.Next32());
        g_buildWork.executeAnswer = rng.Chance(1, 3)   ? 0
                                    : rng.Chance(1, 4) ? 0x10000u << rng.Below(16)
                                                       : rng.Next32();
        g_buildWork.area = rng.Chance(1, 8) ? rng.Next32() : (rng.Below(4) | (rng.Chance(1, 4) ? rng.Next32() << 16 : 0));
        const std::uint32_t edx = rng.Next32();
        std::uint8_t notes[2][sizeof(RequestNote)];
        std::vector<BuildWorkCall> calls[2];
        std::uint32_t results[2];
        const BuildWorkFn fns[2] = {Original_T_DO_BUILD_HOUSE_AGENT_WorkOnNote, ours};
        for (int side = 0; side < 2; ++side) {
            std::memcpy(notes[side], start, sizeof(start));
            g_aiPlayer = reinterpret_cast<ComputerPlayer*>(0x5150a000u);  // (never dereferenced: stubs)
            g_aiPlayerNumber = static_cast<std::uint8_t>(player);
            g_aiLandEvaluation = &nodes[side].land;
            g_buildWork.calls = &calls[side];
            g_buildWork.note = reinterpret_cast<std::uintptr_t>(notes[side]);
            results[side] = fns[side](agent.get(), reinterpret_cast<void*>(edx), reinterpret_cast<RequestNote*>(notes[side])) &
                            0xffff;
            stubs.Take();
        }
        for (const BuildWorkCall& c : calls[0]) {
            givenUp += c.callee == kAreaAlongRow ? 1 : 0;
            retried += c.callee == agent_slot::kTakeNote ? 1 : 0;
            executed += c.callee == kReportToRequester && c.b == 2u * kSucceeded ? 1 : 0;
        }
        bool same = S3RE_EXPECT_EQ(results[0], results[1]);
        same &= S3RE_EXPECT_MEM_EQ(notes[0], notes[1], sizeof(RequestNote));
        same &= S3RE_EXPECT(calls[0] == calls[1]);
        same &= S3RE_EXPECT(nodes[0].Blocked() == nodes[1].Blocked());
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: state %04x reports %u, %u/%u calls", i, startNote->state,
                     startNote->reports, static_cast<unsigned>(calls[0].size()),
                     static_cast<unsigned>(calls[1].size()));
        }
    }
    if (cases >= 1000 && !S3RE_EXPECT(givenUp > cases / 10 && retried > cases / 10 && executed > cases / 20)) {
        ctx.Fail(__FILE__, __LINE__, "  given up %d, retried %d, executed %d", givenUp, retried, executed);
    }
    g_aiPlayer = savedPlayer;
    g_aiPlayerNumber = savedNumber;
    g_aiLandEvaluation = savedLand;
}

std::uint32_t __fastcall WrongBuildWork(ai::DoBuildHouseAgent* self, void* edx, RequestNote* note) {
    // Wrong: gives up after four takes.
    if ((note->state & (kBuildPlaced | kBuildNoSite)) == 0 && note->reports == kMaxTries - 2) {
        ++note->reports;
    }
    return T_DO_BUILD_HOUSE_AGENT_WorkOnNote(self, edx, note);
}

}  // namespace

S3RE_TEST(AiBuildWorkOnNote_MatchOriginal) {
    CompareBuildWork(ctx, &T_DO_BUILD_HOUSE_AGENT_WorkOnNote, 3000);
}

S3RE_TEST(AiBuildWorkOnNote_ComparisonDetectsWrongImplementation) {
    test::Context quiet(ctx.name(), 1, /*quiet=*/true);
    CompareBuildWork(quiet, &WrongBuildWork, 1000);
    S3RE_EXPECT(quiet.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
