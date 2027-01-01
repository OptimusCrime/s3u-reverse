#pragma once

// What the computer players are made of (re/computer_players.md): the blackboard with its notes and agents, the computer
// player, and the objects the military AI and the land evaluation share. Fields without a known meaning are unkXX.

#include "game/class_types.h"
#include "game/enums/buildings.h"
#include "game/layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <vector>

namespace s3re::game {
struct CGameData;
}
namespace s3re::game::ai {
struct AiLandEvaluation;
struct AiArea;
}  // namespace s3re::game::ai

namespace s3re::game::ai {

// The AI code reaches the game through globals set before each player's turn (AI_SetCurrentPlayer and
// CComputerPlayer::InitAiGlobals): g_aiWorld, g_aiPlayer, g_aiPlayerData,... in game/globals.h.

// ---------------------------------------------------------------- player setup
// An entry of the settings table g_aiPlayerSetups (contents mostly not known).
struct AiPlayerSetup {
    // 0x000 HOUSE_GROUND_REQUEST_AGENT::WorkOnNote: spiral positions per turn
    std::uint16_t positions_per_turn;
    std::uint16_t unk002;
    std::uint16_t min_mine_resources;  // 0x004 HOUSE_GROUND_REQUEST_NOTE::CheckSite: ResourceAmountNear at least this
    std::uint8_t unk006[0xb2 - 6];
    // 0x0b2 COMPUTER_PLAYER_AGENT::Run asks for a small tower every 14 times this (+ player) runs
    std::uint16_t small_tower_interval;
    std::uint8_t unk0b4[0xc2 - 0xb4];
    // 0x0c2 GLOBAL_EXPAND_EMPIRE_AGENT::MakeBuildOrders: grid cells searched around the new tower's place
    std::uint16_t expand_search_radius;
    // 0x0c4 the economy agent promotes soldiers after more than 14 times this many steps
    std::uint16_t promotion_interval;
    std::uint8_t unk0c6[0x148 - 0xc6];
    // How often the safety agent checks the land grid, and the danger weights of
    // the player's buildings in the 5 x 5 cells around a cell (a sum of 100 asks for a large tower or castle).
    std::uint16_t safety_interval;         // 0x148 runs between two checks
    std::uint16_t safety_cells_per_check;  // 0x14a
    std::uint16_t gold_smelter_weight;     // 0x14c
    std::uint16_t gold_mine_weight;        // 0x14e
    std::uint16_t storehouse_weight;       // 0x150
    std::uint16_t weaponsmith_weight;      // 0x152
    std::uint16_t toolsmith_weight;        // 0x154
    std::uint16_t coal_mine_weight;        // 0x156
    std::uint16_t iron_mine_weight;        // 0x158
    std::uint16_t iron_smelter_weight;     // 0x15a
    std::uint16_t harbour_weight;          // 0x15c
    std::uint16_t war_workshop_weight;     // 0x15e the race's catapult / ballista / cannon workshop or large gong
    std::uint16_t small_temple_weight;     // 0x160 the race's small temple
    std::uint16_t large_temple_weight;     // 0x162 the race's large temple
    std::uint16_t rice_farm_weight;        // 0x164 Asians only
    std::uint16_t safety_skip_percent;     // 0x166 a Random % 100 below this skips a dangerous cell
    std::uint16_t castle_percent;          // 0x168 above a sum of 200: a Random % 100 below this asks for a castle
    std::uint8_t unk16a[0x180 - 0x16a];
};
static_assert(offsetof(AiPlayerSetup, min_mine_resources) == 4);
static_assert(offsetof(AiPlayerSetup, small_tower_interval) == 0xb2);
static_assert(offsetof(AiPlayerSetup, expand_search_radius) == 0xc2);
static_assert(offsetof(AiPlayerSetup, promotion_interval) == 0xc4);
static_assert(offsetof(AiPlayerSetup, safety_interval) == 0x148);
static_assert(offsetof(AiPlayerSetup, rice_farm_weight) == 0x164);
static_assert(offsetof(AiPlayerSetup, castle_percent) == 0x168);
static_assert(sizeof(AiPlayerSetup) == 0x180);

// ---------------------------------------------------------------- blackboard
// The computer players work like a blackboard system (the names come from RTTI):
// - the agents ("knowledge sources"), one of each kind per computer player;
// - the notes (requests) on the blackboard: up to 300 per computer player by id in ComputerPlayer::notes, in a tree
//   (parent / first child / next sibling, all ids, 0xffff = none).
constexpr std::size_t kMaxNotes = 300;
constexpr std::uint16_t kNoNote = 0xffff;
constexpr std::uint16_t kNoteDispatched = 0x0001;  // set before the note goes to its handler
// set by the agent that takes it, with BlackBoardNote::handler
constexpr std::uint16_t kNoteTaken = 0x0002;
constexpr std::uint16_t kNoteActive = 0x0004;  // in ComputerPlayer::active_notes

#pragma pack(push, 1)
struct BlackBoardNote {
    BlackBoardNote();                           // 0x5801b0
    virtual ~BlackBoardNote() noexcept(false);  // 0x565590
    virtual void Unknown2(std::uint32_t value);
    virtual void Unknown3(std::uint32_t value);

    std::uint16_t flags;         // 0x04 kNote* bits
    std::uint16_t type;          // 0x06 indexes ComputerPlayer::handlers; FindChildOfType compares it
    std::uint16_t id;            // 0x08 own index in ComputerPlayer::notes (0xffff after the reset)
    std::uint16_t unk0a;         // 0x0a 0 after the reset
    std::uint32_t unk0c;         // 0x0c 0 after the reset
    std::uint16_t parent;        // 0x10 id or kNoNote (then it is a root note)
    std::uint16_t next_sibling;  // 0x12
    std::uint16_t first_child;   // 0x14
    // 0x16 kind of the agent that made the note, or kNoAgent; it gets the reports
    std::uint16_t requester;
    // 0x18 kind of the agent that took the note; it carries the request out
    std::uint16_t handler;

    std::uint32_t ClearFlags(std::uint32_t bits);
    std::uint32_t ExecuteAtHandler();
    BlackBoardNote* FindChildOfType(std::uint32_t type);
    std::uint32_t HasFlags(std::uint32_t bits);
    void Init(std::uint32_t type);
    void MarkDispatched();
    void ReportToRequester(std::uint32_t result, std::uint32_t value);
    void ResetLinks();
    std::uint32_t SetFlags(std::uint32_t bits);
};
#pragma pack(pop)

// ---------------------------------------------------------------- agents
// The agent kinds (ComputerPlayer::agents index, word +4), from the factory AI::CreateAgent (jump table 0x56fa68; each
// constructor passes its kind to the base class's).
enum class AgentKind : std::uint16_t {
    LocalWareRequest = 0,    // LOCAL_WARE_REQUEST_AGENT
    HouseGroundRequest = 1,  // HOUSE_GROUND_REQUEST_AGENT
    HouseRequest = 2,        // HOUSE_REQUEST_AGENT
    GlobalExpandEmpire = 3,  // GLOBAL_EXPAND_EMPIRE_AGENT
    DoBuildHouse = 4,        // T_DO_BUILD_HOUSE_AGENT
    ComputerPlayer = 5,      // COMPUTER_PLAYER_AGENT
    MapWorker = 6,           // T_MAP_WORKER_AGENT
    Attack = 7,              // T_ATTACK_AGENT
    Economy = 8,             // T_ECONOMY_AGENT
    Safety = 9,              // T_SAFETY_AGENT
    CentrumCheck = 10,       // CCentrumCheckAgent
};

// The note types (BlackBoardNote::type): each is handled by the request agent of the same number.
enum class NoteType : std::uint16_t {
    LocalWareRequest = 0,    // LOCAL_WARE_REQUEST_NOTE
    HouseGroundRequest = 1,  // HOUSE_GROUND_REQUEST_NOTE
    HouseRequest = 2,        // HOUSE_REQUEST_NOTE
    DoBuildHouse = 4,        // T_DO_BUILD_HOUSE_NOTE
};

// What TakeNote and WorkOnNote return when the handler is done with the note.
constexpr std::uint16_t kAgentDone = 100;
constexpr std::uint16_t kNoAgent = 0xffff;

#pragma pack(push, 1)
struct BlackBoardAgent {
    explicit BlackBoardAgent(AgentKind agentKind);
    virtual ~BlackBoardAgent() noexcept(false);
    // Writes the note types it handles; how many.
    virtual std::uint16_t GetNoteTypes(std::uint16_t* types) = 0;
    virtual void TakeNote(BlackBoardNote* note);             // a new note of a type it handles
    virtual std::uint32_t WorkOnNote(BlackBoardNote* note);  // an active note of its type, when not busy
    virtual std::uint32_t IsBusy();                          // non-zero: WorkOnNote is skipped this time
    virtual void Unknown6(std::uint32_t a, std::uint32_t b);
    virtual std::uint32_t WantsToRun();  // non-zero: Run is called
    virtual void Run();                  // the agent's own work
    // A note made by it reports back (result 0 or 100).
    virtual void NoteReported(BlackBoardNote* parent, BlackBoardNote* note, std::uint32_t result, std::uint32_t value);
    virtual std::uint32_t Execute(BlackBoardNote* note);  // carry out a note it took; whether it succeeded
    virtual void Unknown11(std::uint32_t value);
    virtual void Unknown12(std::uint32_t value);

    std::uint16_t kind;  // 0x04
};
#pragma pack(pop)

// The request notes' own fields (meanings by their use).
#pragma pack(push, 1)
struct RequestNote : BlackBoardNote {  // what the four have in common
    std::uint16_t unk1a;
    std::uint16_t building_type;  // 0x1c (G)
    std::uint16_t x;              // 0x1e (G)
    std::uint16_t y;              // 0x20 (G)
    std::uint16_t value22;        // 0x22 not in LOCAL_WARE_REQUEST_NOTE's init
};
#pragma pack(pop)

#pragma pack(push, 1)
struct LocalWareRequestNote : RequestNote {  // type 0, LOCAL_WARE_REQUEST_NOTE
    LocalWareRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y);
};
#pragma pack(pop)

// The three requests that keep track of an answer.
#pragma pack(push, 1)
struct TrackedRequestNote : RequestNote {
    TrackedRequestNote() = default;
    TrackedRequestNote(NoteType type, std::uint32_t buildingType, std::uint32_t x, std::uint32_t y,
                       std::uint32_t value);

    // 0x24 0 after the init. T_DO_BUILD_HOUSE_NOTE: the request's state (NoteReported: 2 placed, 8 site found but not
    // placed, 4 no site); HOUSE_REQUEST_NOTE: bit 0 the ground request succeeded, bit 1 the ware request.
    std::uint16_t state;
    std::uint16_t reports;  // 0x26 0 after the init; HOUSE_REQUEST_NOTE: its children's reports
};
#pragma pack(pop)

#pragma pack(push, 1)
struct DoBuildHouseNote : TrackedRequestNote {  // type 4, T_DO_BUILD_HOUSE_NOTE
    DoBuildHouseNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t value);  // 0x5801c0
};
#pragma pack(pop)

// HOUSE_REQUEST_NOTE: + the site its ground request found (x | y << 16, HOUSE_REQUEST_AGENT::NoteReported).
#pragma pack(push, 1)
struct HouseRequestNote : TrackedRequestNote {  // type 2, HOUSE_REQUEST_NOTE
    HouseRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t value);

    std::uint32_t site;  // 0x28
};
#pragma pack(pop)

// The agents that answer notes (kinds 0, 1, 2, 4; 8 bytes, no fields of
// their own).
#pragma pack(push, 1)
struct LocalWareRequestAgent : BlackBoardAgent {  // kind 0, LOCAL_WARE_REQUEST_AGENT
    LocalWareRequestAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* types) override;  // 0x57ab60
    void TakeNote(BlackBoardNote* note) override;               // 0x576510
    std::uint32_t WorkOnNote(BlackBoardNote* note) override;    // 0x57ab70

    std::uint16_t unk06;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct HouseGroundRequestAgent : BlackBoardAgent {  // kind 1, HOUSE_GROUND_REQUEST_AGENT
    HouseGroundRequestAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* types) override;  // 0x576500
    void TakeNote(BlackBoardNote* note) override;               // 0x576510
    std::uint32_t WorkOnNote(BlackBoardNote* note) override;    // 0x576530
    std::uint32_t Execute(BlackBoardNote* note) override;       // 0x576610

    std::uint16_t unk06;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct HouseRequestAgent : BlackBoardAgent {  // kind 2, HOUSE_REQUEST_AGENT
    HouseRequestAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* types) override;  // 0x5787b0
    void TakeNote(BlackBoardNote* note) override;               // 0x5787c0
    void NoteReported(BlackBoardNote* parent, BlackBoardNote* note, std::uint32_t result,
                      std::uint32_t value) override;       // 0x578920
    std::uint32_t Execute(BlackBoardNote* note) override;  // 0x5789b0

    std::uint16_t unk06;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct DoBuildHouseAgent : BlackBoardAgent {  // kind 4, T_DO_BUILD_HOUSE_AGENT
    DoBuildHouseAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* types) override;  // 0x5654c0
    void TakeNote(BlackBoardNote* note) override;               // 0x5654d0
    std::uint32_t WorkOnNote(BlackBoardNote* note) override;    // 0x5655c0
    void NoteReported(BlackBoardNote* parent, BlackBoardNote* note, std::uint32_t result,
                      std::uint32_t value) override;       // 0x5656a0
    std::uint32_t Execute(BlackBoardNote* note) override;  // 0x5656e0

    std::uint16_t unk06;
};
#pragma pack(pop)

// The seven agents that run by themselves handle no note types and always want to run.

// COMPUTER_PLAYER_AGENT: + its run counter.
#pragma pack(push, 1)
struct ComputerPlayerAgent : BlackBoardAgent {  // kind 5
    ComputerPlayerAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x5846a0

    std::uint16_t unk06;
    std::uint16_t runs;  // 0x08 runs since the last small tower request
    std::uint8_t unk0a[6];
};
#pragma pack(pop)

// ---------------------------------------------------------------- CComputerPlayer
// One per computer player. The four id lists are AI_WordListInsert/Remove lists (0xffff = free, packed at the front) with
// a count of the entries added.
constexpr std::size_t kRootNoteSlots = 100;
constexpr std::size_t kPendingNoteSlots = 50;
constexpr std::size_t kActiveNoteSlots = 100;
constexpr std::size_t kDoomedNoteSlots = 50;
constexpr std::size_t kAgentKinds = 11;

struct ComputerPlayer : framework::CObject {
    // 0x550900
    ComputerPlayer(s3re::game::CGameData* gameData, MessageQueue* queue, std::uint32_t number, std::uint32_t first);
    ComputerPlayer(const ComputerPlayer&) = delete;
    ~ComputerPlayer() noexcept(false) override;  // 0x5509d0

    std::uint16_t root_notes[kRootNoteSlots];  // 0x004 notes without a parent
    std::uint16_t root_note_count;             // 0x0cc
    std::uint16_t pending_notes
        [kPendingNoteSlots];  // 0x0ce new notes, handed to their handler by CComputerPlayer::DispatchPendingNotes
    std::uint16_t pending_note_count;              // 0x132
    std::uint16_t active_notes[kActiveNoteSlots];  // 0x134 notes with kNoteActive
    std::uint16_t active_note_count;               // 0x1fc
    std::uint16_t active_cursor;                   // 0x1fe next index into active_notes (round robin)
    // 0x200 notes to delete after the next active note's turn (CComputerPlayer::DoomNote;
    // CComputerPlayer::DeleteDoomedNotes)
    std::uint16_t doomed_notes[kDoomedNoteSlots];
    std::uint16_t doomed_note_count;  // 0x264
    // 0x266 per note type: the kind of the agent that handles it, kNoAgent = none
    std::uint16_t handlers[6];
    std::uint8_t player_number;  // 0x272
    std::uint8_t unk273;
    std::uint16_t timer274;  // 0x274 the three step counters of CComputerPlayer::Step
    std::uint16_t unk276;
    std::uint16_t timer278;  // 0x278
    std::uint16_t unk27a;
    std::uint16_t timer27c;  // 0x27c
    std::uint16_t unk27e;
    std::unique_ptr<BlackBoardNote> notes[kMaxNotes];  // 0x280 by id
    // 0x730 by kind
    std::unique_ptr<BlackBoardAgent> agents[kAgentKinds];
    s3re::game::CGameData* world;  // 0x75c
    // 0x760 the queue to the network (commands are pushed there)
    MessageQueue* message_queue;
    std::uint32_t steps;  // 0x764 +1 per CComputerPlayer::Step; 0 after a promotion
    // 0x768 soldier promotions made by the economy agent (at most 3, T_ECONOMY_AGENT::PromoteSoldiers)
    std::uint8_t promotions;
    std::uint8_t pad769[3];
    std::uint32_t player;       // 0x76c the player index
    std::uint32_t setup_index;  // 0x770 index into g_aiPlayerSetups
    // 0x774
    std::shared_ptr<AiLandEvaluation> land_evaluation;
    AiArea* data;  // 0x778 the current one of the player's area records in it
    // 0x77c that record's economy area (a tile area id, CComputerPlayer::StartBestBuilding)
    std::uint32_t area;

    std::uint32_t ActivateNote(std::uint32_t id);
    std::uint32_t ActivateNoteOf(BlackBoardNote* note);
    void AddActiveNote(std::uint32_t id);
    void AddAgent(std::unique_ptr<BlackBoardAgent> agent);
    std::uint32_t AddNote(std::unique_ptr<BlackBoardNote> note, std::uint32_t parent, const BlackBoardAgent* requester);
    std::uint32_t AddNoteUnder(std::unique_ptr<BlackBoardNote> note, const BlackBoardNote* parent,
                               const BlackBoardAgent* requester);
    std::uint32_t AddPendingNote(std::uint32_t id);
    void AddRootNote(std::uint32_t id);
    void DeactivateNote(std::uint32_t id);
    void DeactivateNoteOf(BlackBoardNote* note);
    void DeleteAgent(std::uint32_t kind);
    void DeleteDoomedNotes();
    std::uint32_t DeleteNote(std::uint32_t id);
    void DispatchNote(BlackBoardNote* noteAddress);
    void DispatchPendingNotes();
    std::uint32_t DoomNote(std::uint32_t id);
    void DoomNoteId(std::uint32_t id);
    void DoomNoteOf(BlackBoardNote* note);
    void Init();
    void InitAiGlobals();
    void RaiseBuildPriorities();
    void RemoveActiveNote(std::uint32_t id);
    void RemoveDoomedNote(std::uint32_t id);
    void RemovePendingNote(std::uint32_t id);
    void RemoveRootNote(std::uint32_t id);
    void RunAgents();
    void Shutdown();
    void StartBestBuilding();
    void Step();
    void UpdateBlackboard();
    void WorkOnNextActiveNote();
    void WorkOnNote(const BlackBoardNote* noteAddress);
};

// ---------------------------------------------------------------- expand / map worker agents
#pragma pack(push, 1)
struct ExpandEmpireAgent : BlackBoardAgent {  // kind 3
    ExpandEmpireAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x56cd20

    std::uint16_t unk06;
    std::uint32_t military_cursor;  // 0x08 the garrisoned military building it expanded from last
};
#pragma pack(pop)

#pragma pack(push, 1)
struct MapWorkerAgent : BlackBoardAgent {  // kind 6
    MapWorkerAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x57cde0

    std::uint16_t unk06;
    std::uint8_t run_count;  // 0x08 T_MAP_WORKER_AGENT::Run works every 14th run
    std::uint8_t unk09[5];
    // 0x0e the garrisoned military building a small residence went to last (MakeBuildOrders)
    std::uint16_t residence_cursor;
    std::uint16_t unk10;
    std::uint16_t unk12;  // (not cleared by the constructor)
    void MakeBuildOrders(std::uint32_t type, std::uint16_t x, std::uint16_t y);
};
#pragma pack(pop)

// best[kOrderedCandidates + type]: the candidate taken for building.
constexpr std::size_t kOrderedCandidates = kBuildingTypeCount;

// ---------------------------------------------------------------- the economy agent
// Each run takes a snapshot of the current node's area: its population, goods in stock and the node's buildings per type
// (the race-specific fields hold the race's own building, 0 for other races). Then one condition per building type
// (ai_economy_conditions.cpp) asks for the type with a priority.
#pragma pack(push, 1)
struct EconomyAgent : BlackBoardAgent {  // kind 8
    EconomyAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;                           // 0x567890
    void Unknown11(std::uint32_t value) override;  // 0x567870

    std::uint16_t unk06;
    Race race;           // 0x08 of g_aiPlayerNumber (Player::race)
    std::uint16_t area;  // 0x0c the node's key (ComputerPlayer::data_key): an economy area
    std::uint16_t unk0e;
    std::uint16_t run_count;  // 0x10 +1 per run; past player + 14 reset
    std::uint16_t unk12;
    std::uint32_t unk14[6];    // 0x14..0x2b (cleared with run_count by the constructor)
    std::int32_t stock_ratio;  // 0x2c buildings * 100 / wanted, of the last stage-based condition
    // 0x30 the last priority of the forester, woodcutter, stonecutter, coal/iron mine and iron smelter conditions
    std::uint32_t last_priority;
    std::uint16_t stage;  // 0x34 population stage 0..3 (g_aiPopulationStages)
    std::uint16_t unk36;
    float residence_slope;          // 0x38 g_aiResidenceSlopes[3 - stage]
    std::uint16_t wanted_carriers;  // 0x3c carriers wanted for the population
    // 0x3e settlers of class 0 in the area (CGameData::CountAreaSettlersOfClass0), or a per-player global
    std::uint16_t population;
    std::uint16_t carriers;  // 0x40 settlers of type 0 in the area
    std::uint16_t logs;      // 0x42 goods in the area
    std::uint16_t boards;    // 0x44
    std::uint16_t coal;      // 0x46
    std::uint16_t iron;      // 0x48
    // 0x4a iron or iron ore in the area, stored by those conditions
    std::uint16_t ore;
    std::uint16_t gold_ore;         // 0x4c (set by the gold smelter condition)
    std::uint16_t sulfur;           // 0x4e
    std::uint16_t stones;           // 0x50
    std::uint16_t woodcutters;      // 0x52 buildings of the node per type
    std::uint16_t stonecutters;     // 0x54
    std::uint16_t sawmills;         // 0x56
    std::uint16_t foresters;        // 0x58
    std::uint16_t iron_smelters;    // 0x5a
    std::uint16_t toolsmiths;       // 0x5c
    std::uint16_t weaponsmiths;     // 0x5e
    std::uint16_t gold_smelters;    // 0x60
    std::uint16_t coal_mines;       // 0x62
    std::uint16_t iron_mines;       // 0x64
    std::uint16_t gold_mines;       // 0x66
    std::uint16_t sulfur_mines;     // 0x68 Asian SulfurMine, Amazon AmazonSulfurMine
    std::uint16_t gem_mines;        // 0x6a Egyptian, Amazon
    std::uint16_t fisheries;        // 0x6c
    std::uint16_t farms;            // 0x6e
    std::uint16_t waterworks;       // 0x70
    std::uint16_t mills;            // 0x72
    std::uint16_t bakeries;         // 0x74
    std::uint16_t pig_farms;        // 0x76
    std::uint16_t slaughterhouses;  // 0x78
    std::uint16_t vineyards;        // 0x7a Roman
    std::uint16_t breweries;        // 0x7c Egyptian
    std::uint16_t distilleries;     // 0x7e Asian
    std::uint16_t donkey_farms;     // 0x80
    std::uint16_t barracks;         // 0x82
    std::uint16_t rice_farms;       // 0x84 Asian
    std::uint16_t castles;          // 0x86
    std::uint16_t large_towers;     // 0x88
    std::uint16_t harbours;         // 0x8a
    std::uint16_t shipyards;        // 0x8c
    std::uint16_t marketplaces;     // 0x8e
    std::uint16_t hospitals;        // 0x90
    std::uint16_t war_workshops;    // 0x92 catapult / ballista / cannon workshop, Amazon large gong
    std::uint16_t powder_makers;    // 0x94 Asian
    std::uint16_t small_temples;    // 0x96 the race's small temple
    std::uint16_t large_temples;    // 0x98 the race's large temple
    std::uint16_t apiaries;         // 0x9a Amazon
    std::uint16_t meaderies;        // 0x9c Amazon
    std::uint16_t laboratories;     // 0x9e Amazon

    void AdjustSoldierShares();
    void ConsiderBuildings();
    void DemolishSurplusResidence();
    void PromoteSoldiers();
    void UpdateMaterialShortages();
    void TakeAreaSnapshot();
    void ConsiderLargeTemple();
    void ConsiderResidences();
    void ConsiderWoodcutter();
    void ConsiderStonecutter();
    void ConsiderSawmill();
    void ConsiderForester();
    void ConsiderCoalMine();
    void ConsiderIronMine();
    void ConsiderIronSmelter();
    void ConsiderToolsmith();
    void ConsiderWeaponsmith();
    void ConsiderFishery();
    void ConsiderFarm();
    void ConsiderMill();
    void ConsiderBakery();
    void ConsiderWaterworks();
    void ConsiderPigFarm();
    void ConsiderSlaughterhouse();
    void ConsiderBarracks();
    void ConsiderGoldMine();
    void ConsiderGoldSmelter();
    void ConsiderStorehouse();
    void ConsiderHospital();
    void ConsiderCharcoalBurner();
    void ConsiderDrinkBuilding();
    void ConsiderSmallTemple();
    void ConsiderGemMine();
    void ConsiderSulfurMine();
    void ConsiderPowderMaker();
    void ConsiderRiceFarm();
    void ConsiderApiary();
};
#pragma pack(pop)

// ---------------------------------------------------------------- the safety agent (ai_safety_agent.cpp)
#pragma pack(push, 1)
struct SafetyAgent : BlackBoardAgent {  // kind 9
    SafetyAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x586850

    std::uint16_t unk06;
    std::uint16_t run_count;  // 0x08 runs since the last check
    std::uint16_t cell_x;     // 0x0a the grid cell checked last (CheckNextGridCell)
    std::uint16_t cell_y;     // 0x0c
    std::uint8_t unk0e[0x1c - 0x0e];
    void CheckNextGridCell();
};
#pragma pack(pop)

// ---------------------------------------------------------------- the military AI
// Many arrays are per player and per unit group (the world's 10 settler lists per player, CGameData::active_settlers),
// indexed player * 10 + group.
constexpr std::size_t kUnitGroups = 10;

// A unit group's orders: two own military buildings it patrols between ("Patrouille point 0 / 1", building ids) and the
// enemy settler it hunts (a catapult).
struct AiGroupTarget {
    std::uint16_t patrol0;  // +0 building id, 0 = none
    std::uint16_t patrol1;  // +2 building id, 0 = none
    std::uint16_t prey;     // +4 settler id, 0 = none
};
static_assert(sizeof(AiGroupTarget) == 6);

struct AiGroupPosition {
    std::int16_t x;  // +0
    std::int16_t y;  // +2
};
static_assert(sizeof(AiGroupPosition) == 4);

// The military AI's "army" object (g_aiGroupOrders, 0x7e37d0); savegame chunk 0x15 (re/computer_players_naming.md "Army
// object 0x7e37d0").
struct AiGroupOrders {
    // 0x000 area of the own military building nearest to the group
    std::uint16_t home_areas[layout::kPlayers][kUnitGroups];
    // 0x190 the military building a group was given to guard after it took it; its door's area is the home area
    std::uint16_t home_buildings[layout::kPlayers][kUnitGroups];
    // 0x320 steal flag: the group goes for a weakly guarded enemy building
    std::uint8_t group_flags[layout::kPlayers][kUnitGroups];
    AiGroupTarget group_targets[layout::kPlayers][kUnitGroups];  // 0x3e8
    // 0x898 the gather building of a pending attack
    std::uint32_t gather_buildings[layout::kPlayers];
    // 0x8e8 per player the next thief SendThieves moves (stored after six)
    std::uint32_t thief_cursors[layout::kPlayers];
    std::uint8_t unk938[0x988 - 0x938];
    std::int32_t group_mages[layout::kPlayers][kUnitGroups];  // 0x988 mages per group
    // 0xca8 a bit per settler: group members, hunters, busy geologists
    std::uint32_t settlers_with_orders[32000 / 32];
    // 0x1c48 per group the patrol steps left (5..8; the low two bits choose the patrol point)
    std::uint8_t patrol_steps[layout::kPlayers][kUnitGroups];
    std::int32_t highest_group[layout::kPlayers];                     // 0x1d10 highest group in use
    std::int32_t group_size[layout::kPlayers];                        // 0x1d60 7 after the reset, up to 100
    AiGroupPosition gather_positions[layout::kPlayers][kUnitGroups];  // 0x1db0
    AiGroupPosition gather_offsets[kUnitGroups];                      // 0x20d0 added to the gather position

    void AssignIdleUnits(std::uint32_t player);
    bool AssignMage(std::uint32_t player, std::uint32_t mage);
    bool AssignSoldier(std::uint32_t player, std::uint32_t soldier);
    std::uint32_t CountSpareGroups(std::uint32_t player);
    std::uint32_t CountSpareSoldiers(std::uint32_t player);
    void DisbandWeakGroups();
    std::int32_t FindSpareGroup(std::uint32_t player, std::uint32_t building, std::uint8_t anyDelay);
    bool GroupFightingShareAbove(std::uint32_t player, std::uint32_t group, std::int32_t percent);
    void HuntEnemyMages(std::uint32_t player);
    void HuntEnemyThieves(std::uint32_t player);
    void MoveLastGroupInto(std::uint32_t player, std::uint32_t group);
    void PruneHunters(std::uint32_t player);
    void RebuildAssignedSettlers();
    void ReturnGroupHome(std::uint32_t player, std::uint32_t group);
    void SendHunter(std::uint32_t player, std::uint32_t prey);

    void AttackEnemyCatapults(std::uint32_t player);
    void Reset();
};
static_assert(offsetof(AiGroupOrders, group_flags) == 0x320);
static_assert(offsetof(AiGroupOrders, group_targets) == 0x3e8);
static_assert(offsetof(AiGroupOrders, gather_buildings) == 0x898);
static_assert(offsetof(AiGroupOrders, group_mages) == 0x988);
static_assert(offsetof(AiGroupOrders, settlers_with_orders) == 0xca8);
static_assert(offsetof(AiGroupOrders, highest_group) == 0x1d10);
static_assert(offsetof(AiGroupOrders, gather_positions) == 0x1db0);
static_assert(offsetof(AiGroupOrders, gather_offsets) == 0x20d0);
static_assert(sizeof(AiGroupOrders) == 0x20f8);

// The military AI's timers (g_aiArmyState, 0x7e58c8); savegame chunk 0x17.
struct AiArmyState {
    // The step counters of AI::RunMilitary (per player unless noted); each runs its task when it passes its limit and
    // restarts.
    // 0x000 above 150: the attack part, else upkeep (25 * player after the reset)
    std::uint32_t military_steps[layout::kPlayers];
    // 0x050 above 75: CastBattleSpells
    std::uint32_t spell_steps[layout::kPlayers];
    // 0x0a0 15 when StartAttack sets a gather building; RunMilitary counts it down and clears the gather building at 0
    std::uint32_t gather_countdowns[layout::kPlayers];
    // 0x0f0 above 420: HuntEnemyThieves
    std::uint32_t thief_hunt_steps[layout::kPlayers];
    // 0x140 above 550: HuntEnemyMages
    std::uint32_t mage_hunt_steps[layout::kPlayers];
    // 0x190 StartAttack does nothing in its first 31 calls
    std::uint32_t start_attack_calls;
    // 0x194 countdowns; the group is reset when one runs out (groups 1..9: 10 + 2 * group after the reset)
    std::uint32_t attack_delays[layout::kPlayers][kUnitGroups];
    // 0x4b4 per player: calls of SendGeologists since it last worked (works above 6); 2000000 after the reset
    std::uint32_t geologist_timers[layout::kPlayers];
    // 0x504 shared: above 1100 DisbandWeakGroups (300 after the reset)
    std::uint32_t disband_steps;
    // 0x508 shared: above 2000 RebuildAssignedSettlers
    std::uint32_t rebuild_steps;
    // 0x50c shared: above 2800 RecruitGeologistsAndThieves (500 after the reset)
    std::uint32_t recruit_steps;
    // 0x510 shared: above 1900 AI::Census::CountSettlers
    std::uint32_t settler_census_steps;
    // 0x514 shared: above 700 AI::Census::CountBuildings
    std::uint32_t building_census_steps;
    // 0x518 2000000 after the reset (was unk510[2]; no other access found)
    std::uint32_t unk518;
    void Reset();
    void TickAttackDelays();
};
static_assert(offsetof(AiArmyState, start_attack_calls) == 0x190);
static_assert(offsetof(AiArmyState, attack_delays) == 0x194);
static_assert(offsetof(AiArmyState, geologist_timers) == 0x4b4);
static_assert(offsetof(AiArmyState, disband_steps) == 0x504);
static_assert(offsetof(AiArmyState, settler_census_steps) == 0x510);
static_assert(offsetof(AiArmyState, unk518) == 0x518);
static_assert(sizeof(AiArmyState) == 0x51c);

// ---------------------------------------------------------------- the census
// The computer players' census of the world (g_aiCensus; savegame chunk 0x16): buildings per player and type, soldiers per
// player and the military strength of each player's team.
constexpr std::size_t kCensusSoldierKinds = 9;  // probably 3 weapons x 3 levels (every third weighs double)

struct AiAgentData {
    // 0x000 0 while CountSettlers counts, then 1 (the economy agent T_ECONOMY_AGENT::TakeAreaSnapshot then takes the
    // per-player figure)
    std::uint8_t settlers_counted;
    std::uint8_t buildings_counted;  // 0x001 0 while AI::Census::CountBuildings counts, then 1
    std::uint8_t unk002;             // 0x002 set to 1 by AI::Census::CountBuildings
    std::uint8_t unk003;
    // 0x004 per player and unit group the target building, 0 = none
    std::uint16_t group_target_buildings[20][10];
    // 0x194 per player and unit group: the group defends
    std::uint8_t group_defending[20][10];
    std::uint32_t team_strength[20];   // 0x25c per player: soldiers and towers of its team
    std::uint8_t team_strength_valid;  // 0x2ac set to 1 by AI::Census::ComputeTeamStrength
    std::uint8_t unk2ad[7];
    // Per player settler counts of CountSettlers (re/computer_players_naming.md; were dwords2b4..dwords3f4);
    // RecruitGeologistsAndThieves raises geologists / thieves by what it orders.
    std::int32_t geologists[20];                      // 0x2b4 type 22
    std::int32_t thieves[20];                         // 0x304 type 23
    std::int32_t pioneers[20];                        // 0x354 type 40
    std::int32_t other_settlers[20];                  // 0x3a4 the other types (a population figure)
    std::int32_t all_settlers[20];                    // 0x3f4 all settlers
    std::uint32_t soldiers[20][kCensusSoldierKinds];  // 0x444 per player
    std::uint32_t buildings[20][kBuildingTypeCount];  // 0x714 finished buildings per player and type
    std::uint32_t dwords18e4[0x7d];                   // 0x18e4..0x1ad4
    void Reset();
    void ComputeTeamStrength();
    void CountBuildings();
    void CountSettlers();
};
static_assert(offsetof(AiAgentData, group_target_buildings) == 0x4);
static_assert(offsetof(AiAgentData, group_defending) == 0x194);
static_assert(offsetof(AiAgentData, team_strength) == 0x25c);
static_assert(offsetof(AiAgentData, team_strength_valid) == 0x2ac);
static_assert(offsetof(AiAgentData, geologists) == 0x2b4);
static_assert(offsetof(AiAgentData, all_settlers) == 0x3f4);
static_assert(offsetof(AiAgentData, soldiers) == 0x444);
static_assert(offsetof(AiAgentData, buildings) == 0x714);
static_assert(offsetof(AiAgentData, dwords18e4) == 0x18e4);
static_assert(sizeof(AiAgentData) == 0x1ad8);

// ---------------------------------------------------------------- land evaluation
// A cell of the land evaluation grid (one per 8x8 tiles; re/computer_players_naming.md "Land evaluation grid cell"): first
// what EvaluateCell counts in the cell's tiles (amounts halved and capped at 250), then the sums of GridSumAround over
// the 3x3 cells around.
// A bit per building type.
// std::bitset<57>: a bit per building type.
struct BuildingTypeBits {
    std::uint32_t words[2] = {};
};

struct AiGridCell {
    std::uint16_t flags;                // 0x00 kGridCellHasLand / NoWater / HasWater / NoLand
    std::uint8_t stream_tiles;          // 0x02 tiles of terrain class 0x60 (stream: water for waterworks)
    std::uint8_t stones;                // 0x03 stone amount / 2, summed into stones_around
    std::uint8_t trees;                 // 0x04 tree tiles, summed into trees_around
    std::uint8_t resources[6];          // 0x05..0x0a iron, coal, gold, sulfur, gems, fish (amount / 2)
    std::uint8_t grain_land_percent;    // 0x0b % of grass tiles with TileSlope < 7 (incl. trees and stones)
    std::uint8_t wine_land_percent;     // 0x0c % of grass tiles with slope >= 7
    std::uint8_t rice_land_percent;     // 0x0d % of free swampy-grass (0x15) tiles with slope < 7
    std::uint8_t grass_percent;         // 0x0e % of grass-class (0x10) tiles
    std::uint8_t trees_around;          // 0x0f
    std::uint16_t stones_around;        // 0x10
    std::uint16_t resources_around[6];  // 0x12..0x1c
    std::uint8_t grain_land_around;     // 0x1e sum of grain_land_percent * 100 / 576
    std::uint8_t wine_land_around;      // 0x1f the same for wine_land_percent
    std::uint8_t rice_land_around;      // 0x20 the same for rice_land_percent
    std::uint8_t unk21[3];
    BuildingTypeBits building_types[20];  // 0x24 per player: the building types in the cell
};
static_assert(sizeof(AiGridCell) == 0xc4);
static_assert(offsetof(AiGridCell, stream_tiles) == 0x02);
static_assert(offsetof(AiGridCell, resources) == 0x05);
static_assert(offsetof(AiGridCell, grass_percent) == 0x0e);
static_assert(offsetof(AiGridCell, trees_around) == 0x0f);
static_assert(offsetof(AiGridCell, resources_around) == 0x12);
static_assert(offsetof(AiGridCell, grain_land_around) == 0x1e);
static_assert(offsetof(AiGridCell, building_types) == 0x24);

// AiGridCell::flags: starts as NoWater | NoLand; a land tile (terrain class not 0) sets HasLand and clears NoLand, a water
// tile (class 0) sets HasWater and clears NoWater.
constexpr std::uint16_t kGridCellHasLand = 0x1;
constexpr std::uint16_t kGridCellNoWater = 0x2;
constexpr std::uint16_t kGridCellHasWater = 0x4;
constexpr std::uint16_t kGridCellNoLand = 0x8;

// AiGridCell::resources indexes.
enum GridResource : std::uint8_t { kGridIron, kGridCoal, kGridGold, kGridSulfur, kGridGems, kGridFish };

// The computer players' shared land evaluation (our name, from Rainer\Cevaland.cpp).
struct AiLandEvaluation {
    AiLandEvaluation();
    AiLandEvaluation(const AiLandEvaluation&) = delete;
    ~AiLandEvaluation();

    std::list<AiArea> areas[20];      // 0x000 per player a record of each economy area it owns
    std::uint32_t areas_changed[20];  // 0x0f0 per player: set by RemoveArea, read by CComputerPlayer::Step
    std::uint32_t width;              // 0x140 grid width (cells)
    std::uint32_t height;             // 0x144 grid height
    std::uint32_t cell_count;         // 0x148 width * height (AI::CEvaLand::Init)
    std::uint32_t tiles_per_cell;     // 0x14c 64 (Init); EvaluateCell's percentages divide by it
    std::uint32_t cursor_x;           // 0x150 UpdateNextCells' position on the grid
    std::uint32_t cursor_y;           // 0x154
    std::vector<AiGridCell> cells;    // 0x158 the grid

    void AddArea(std::uint32_t area, std::uint32_t player);
    void EvaluateAllCells();
    void EvaluateCell(std::uint32_t cellX, std::uint32_t cellY);
    void FillAreaSiteLists(AiArea* record, std::uint32_t player);
    AiArea* FindArea(std::uint32_t player, std::uint32_t area);
    AiGridCell* GridCell(std::uint32_t x, std::uint32_t y);
    AiGridCell* GridCellOfTile(std::uint32_t x, std::uint32_t y);
    AiGridCell* GridCellWrapped(std::uint32_t x, std::uint32_t y);
    void GridSumAround(std::uint32_t x, std::uint32_t y);
    std::uint32_t HasBuildingTypeNear(std::uint32_t x, std::uint32_t y, std::uint32_t type, std::uint32_t radius);
    void Init();
    std::uint32_t ProcessPendingEvents();
    void ReevaluateAroundTile(std::uint32_t x, std::uint32_t y);
    void RefillAreaSiteList(std::uint32_t player, std::uint32_t area, std::uint32_t type);
    void RemoveArea(std::uint32_t area, std::uint32_t player);
    void SumAllCells();
    void UpdateNextCells();
};

// ---------------------------------------------------------------- command sender
// The military AI's command sender (g_aiCommandSender; ai_commands.cpp). It builds each command in `message` and pushes it
// from there, so bytes a command doesn't write keep the previous command's values.
struct AiCommandSender {
    std::uint8_t battle_spells[4][3];  // 0x00 per race the spell of battle-spell slot k
    std::uint8_t message[12];          // 0x0c the command being sent (0x21, id, size, ...)

    void QueueChangeGarrison(std::uint32_t player, std::uint32_t building, std::uint32_t op);
    void SendCastSpell(std::uint32_t player, std::uint32_t priest, std::uint32_t slot, std::uint32_t x,
                       std::uint32_t y);
    void SendConvertCarriers(std::uint32_t player, std::uint32_t kind, std::uint32_t count, std::uint32_t x,
                             std::uint32_t y);
    void SendMoveGroup(std::uint32_t player, std::uint32_t group, std::uint32_t x, std::uint32_t y);
    void SendMoveSettler(std::uint32_t player, std::uint32_t settler, std::uint32_t x, std::uint32_t y);
    void SendPatrolSettler(std::uint32_t player, std::uint32_t settler, std::uint32_t x, std::uint32_t y);

    void InitBattleSpellSlots();
};
static_assert(offsetof(AiCommandSender, message) == 0x0c);
static_assert(sizeof(AiCommandSender) == 0x18);

// ---------------------------------------------------------------- wrapping position
// A position on a width x height grid that wraps at the edges, the cursor of the computer players' searches around a tile.
struct WrappedPos {
    WrappedPos() = default;  // 0x597070: a 1 x 1 grid
    WrappedPos(std::uint32_t x, std::uint32_t y, std::uint32_t width, std::uint32_t height);

    std::int16_t x = 0;        // +0x0
    std::int16_t y = 0;        // +0x2
    std::uint16_t width = 1;   // +0x4
    std::uint16_t height = 1;  // +0x6
    std::uint32_t unk08 = 0;   // +0x8 cleared by SetPosition
    std::uint32_t unk0c = 0;   // +0xc cleared by SetPosition

    std::uint32_t Advance(std::uint32_t direction, std::uint32_t countArg);
    std::uint16_t Distance(std::uint32_t x, std::uint32_t y);
    void SetPosition(std::uint32_t x, std::uint32_t y);
    void SetSize(std::uint32_t width, std::uint32_t height);
    void Step(std::uint32_t direction);
    void Wrap();
    std::uint32_t WrapCoords(std::int16_t* x, std::int16_t* y);
};
static_assert(sizeof(WrappedPos) == 16);

// The request for ground for a building; its agent searches a spiral around (x, y).
#pragma pack(push, 1)
struct HouseGroundRequestNote : TrackedRequestNote {  // type 1
    HouseGroundRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t radius);

    std::uint16_t found;  // 0x28 0 after Init; 1 once WorkOnNote found a site
    std::uint16_t unk2a;
    WrappedPos spiral;          // 0x2c the search position: map-sized, starting at (x, y)
    std::uint16_t spiral_ring;  // 0x3c NextSpiralPosition: the ring (0 after Init: not started)
    std::uint16_t spiral_side;  // 0x3e the ring's side 0..5 (WrappedPos::Step direction)
    std::uint16_t spiral_step;  // 0x40 the step on that side
    std::uint16_t max_radius;   // 0x42
    // 0x44 0 after Init; non-zero: WorkOnNote clears it and moves on without checking the position
    std::uint32_t skip_check;
    std::uint32_t military;  // 0x48 1 if the building needs a military site (AI_SiteKindOf)

    std::uint32_t CheckAndImproveSite();
    std::uint8_t CheckSite(std::uint16_t x, std::uint16_t y);
    void Init(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t radius);
    std::uint32_t NextSpiralPosition();
    std::uint32_t PlaceBuilding();
};
#pragma pack(pop)

// ---------------------------------------------------------------- tools
// Per building type: the tool its worker needs (a goods type, 0 = none) and the worker's settler type.
struct AiToolAndWorker {
    std::uint16_t tool;   // +0 goods type
    std::uint8_t worker;  // +2 settler type
    std::uint8_t unk3;
};
static_assert(sizeof(AiToolAndWorker) == 4);

// ---------------------------------------------------------------- T_ATTACK_AGENT
// The attack agent (kind 7, 16 bytes; the constructor T_ATTACK_AGENT::Init clears +8 and
// +0xc, meanings unknown).
#pragma pack(push, 1)
struct AttackAgent : BlackBoardAgent {  // kind 7
    AttackAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x55ec10

    std::uint16_t unk06;
    std::uint32_t unk08;
    std::uint32_t unk0c;
};
#pragma pack(pop)

// ---------------------------------------------------------------- site trees
// A place where a building could stand.
struct SitePlace {
    std::uint16_t x;
    std::uint16_t y;
};

// The places rated for a building type, by the low byte of their rating: the best last, equal ones in the order they were
// found.
using SiteTree = std::multimap<std::uint8_t, SitePlace>;

// ---------------------------------------------------------------- area records
struct AiCandidate {
    std::uint16_t score;  // +0
    std::uint16_t a;      // +2 (probably x)
    std::uint16_t b;      // +4 (probably y)
};
static_assert(sizeof(AiCandidate) == 6);

// CEvaLand::Area: one per economy area the computer player owns (AddArea / RemoveArea), in AiLandEvaluation::areas.
struct AiArea {
    // 0x000 the economy area (AI::FindNode, AI::CountNodeBuildingsByType)
    std::uint16_t area = 0;
    // 0x004 1 once a sawmill, woodcutter, small tower and the race's basics (stonecutter, forester) stand
    // (AI::CheckBasicEconomy)
    std::uint32_t basic_economy = 0;
    // G: the economy lacks wood / stone; CComputerPlayer::StartBestBuilding then only starts a woodcutter, sawmill,
    // forester (wood) / a stonecutter (stone) or a small tower.
    std::uint32_t short_of_wood = 0;   // 0x008
    std::uint32_t short_of_stone = 0;  // 0x00c
    // 0x010 set by COMP_ForceProduction, read by AI::IsForceProduction
    std::uint32_t force_production = 1;
    // 0x014 the population stage the weapon shares were last set for (T_ECONOMY_AGENT::AdjustSoldierShares; 0xff = not
    // yet, from AddArea).
    std::uint8_t share_stage = 0xff;
    // 0x018 +1 per computer-player step, 0 when a small tower site is placed; above 4200 the expand agent looks around in all
    // six directions ("LANGE NICHT MEHR AUSGEDEHNT").
    std::uint32_t steps_since_expansion = 0;
    // 0x01c construction sites in the area (AddArea; +1 on a new site)
    std::uint16_t sites = 0;
    // Indexes 0..56 are building types: best[type].score is the build priority, raised step by step up to the type's cap
    // (RaiseBuildPriorities; only while non-zero); candidate_values are per-type countdowns. best[57 + type] is the candidate
    // taken for building (AI_TakeBestCandidate).
    AiCandidate best[114] = {};  // 0x01e
    std::uint16_t candidate_values[kBuildingTypeCount] =
        {};  // 0x2ca (T_ECONOMY_AGENT::ConsiderBuildings skips a type while non-zero)
    std::uint16_t building_counts[kBuildingTypeCount] =
        {};  // 0x33c per type; filled by AI::CountNodeBuildingsByType, copied by T_ECONOMY_AGENT::TakeAreaSnapshot
    // 0x3ae per type; non-zero: T_ECONOMY_AGENT::ConsiderBuildings skips the type (cleared when a
    // building is finished or an order given up)
    std::uint8_t type_blocked[kBuildingTypeCount] = {};
    SiteTree site_trees[39];  // 0x4cc (a building type's: kSiteTreeOfType)
};

// The site tree of each building type (AiArea::site_trees index, -1: none): the
// military buildings (small / large tower, castle) and type 0 have none;
// trees 5, 31, 33, 34, 35, 36 are shared by the races' variants
// (re/computer_players.md "The area site lists").
inline constexpr std::int8_t kSiteTreeOfType[kBuildingTypeCount] = {
    -1, 23, 0,  1,  13, 14, 21, 3,  4, 2,  12, 9,  10, 11, 24, -1, -1, 16, -1, 22, 17, 19, 31, 18, 15, 7,  36, 36, 36,
    5,  8,  35, 25, 26, 27, 28, 29, 6, 31, 30, 32, 34, 33, 34, 33, 34, 33, 35, 35, 20, 35, 37, 31, 38, 33, 34, 5};

// The fishery's tree: the fishery condition T_ECONOMY_AGENT::ConsiderFishery asks whether it is empty.
constexpr std::size_t kFishSiteTree = kSiteTreeOfType[Value(BuildingType::Fishery)];
static_assert(kFishSiteTree == 7);

// CCentrumCheckAgent's counters (0x28 bytes; the constructor CCentrumCheckAgent::Init sets +8 to 140 and clears the
// rest).
#pragma pack(push, 1)
struct CentrumCheckAgent : BlackBoardAgent {  // kind 10
    CentrumCheckAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x560e00

    std::uint16_t unk06;
    std::uint16_t run_count;         // 0x08 checks every 42nd run
    std::uint16_t unk0a;             // 0x0a counts runs, not read here
    std::uint16_t waterworks_steps;  // 0x0c +1 per run and per waterworks; above 60: its work area is renewed
    std::uint16_t unk0e;             // 0x0e counts runs
    std::uint16_t unk10;             // 0x10 counts runs
    std::uint16_t forester_steps;    // 0x12 +1 per run and per forester, back to 0 above 60 (not read otherwise)
    std::uint16_t unk14[10];         // 0x14 cleared by the constructor
};
#pragma pack(pop)

}  // namespace s3re::game::ai
