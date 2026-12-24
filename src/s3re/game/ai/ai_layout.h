#pragma once

// Globals and object layouts shared by the computer-player helpers
// (Rainer\*.cpp; ai_helpers.cpp, ai_small_helpers.cpp, ai_evaland.cpp).
// Only the fields our replacements touch are named; the rest is padding
// (unkXX) whose meaning is unknown. Offsets are checked by static_asserts.

#include "game/class_types.h"
#include "game/enums/buildings.h"
#include "game/layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {
struct CGameData;
}
namespace s3re::game::ai {
struct AiLandEvaluation;
struct AiAreaNode;
}

namespace s3re::game::ai {

// The AI code reaches the game through globals set before each player's
// turn (AI_SetCurrentPlayer and 0x551b80): g_aiWorld, g_aiPlayer,
// g_aiPlayerData, ... in game/globals.h.
constexpr std::size_t kAgentVectorCount = 20;  // g_aiCatapultVectors

// ---------------------------------------------------------------- player setup
// An entry of the settings table g_aiPlayerSetups (contents mostly not known).
struct AiPlayerSetup {
    std::uint16_t positions_per_turn;  // 0x000 HOUSE_GROUND_REQUEST_AGENT::WorkOnNote 0x576530: spiral positions per turn
    std::uint16_t unk002;
    std::uint16_t min_mine_resources;  // 0x004 HOUSE_GROUND_REQUEST_NOTE::CheckSite: ResourceAmountNear at least this
    std::uint8_t unk006[0xb2 - 6];
    std::uint16_t small_tower_interval;  // 0x0b2 COMPUTER_PLAYER_AGENT::Run 0x5846a0 asks for a small tower every 14 times this (+ player) runs
    std::uint8_t unk0b4[0xc2 - 0xb4];
    std::uint16_t expand_search_radius;  // 0x0c2 GLOBAL_EXPAND_EMPIRE_AGENT::MakeBuildOrders 0x56cd90: grid cells searched around the new tower's place
    std::uint16_t promotion_interval;  // 0x0c4 the economy agent promotes soldiers after more than 14 times this many steps (0x56a0f0)
    std::uint8_t unk0c6[0x148 - 0xc6];
    // T_SAFETY_AGENT (0x586850 / 0x5868a0): how often it checks the land
    // grid, and the danger weights of the player's buildings in the 5 x 5
    // cells around a cell (a sum of 100 asks for a large tower or castle).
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
// The computer players work like a blackboard system (RTTI names):
// - BLACK_BOARD_AGENT (vtable 0x65a828, 13 slots) and its 11 subclasses are
//   the agents ("knowledge sources"), one of each kind 0..10 per computer
//   player in ComputerPlayer::agents, made by the factory 0x56f6d0
//   (fastcall kind). Kind 3 GLOBAL_EXPAND_EMPIRE_AGENT, 5
//   COMPUTER_PLAYER_AGENT, 6 T_MAP_WORKER_AGENT, 7 T_ATTACK_AGENT, 8
//   T_ECONOMY_AGENT, 9 T_SAFETY_AGENT, 10 CCentrumCheckAgent; 0
//   LOCAL_WARE_REQUEST_AGENT; 1, 2, 4 the house request / ground request /
//   do-build-house agents (to confirm). Their word +4 is the kind
//   (BlackBoardAgent::kind; BLACK_BOARD_AGENT_Init).
// - BLACK_BOARD_NOTE (vtable 0x65a56c) and its subclasses HOUSE_REQUEST_NOTE,
//   HOUSE_GROUND_REQUEST_NOTE, LOCAL_WARE_REQUEST_NOTE, T_DO_BUILD_HOUSE_NOTE
//   are the notes (requests) on the blackboard: up to 300 per computer
//   player by id in ComputerPlayer::notes, in a tree (parent / first child /
//   next sibling, all ids, 0xffff = none). Layout from 0x582400 (which
//   resets it), 0x551330 (deletes a note and its subtree) and 0x5824d0
//   (child search); re/computer_players.md. The subclasses' own fields
//   follow at +0x1a.
constexpr std::size_t kMaxNotes = 300;
constexpr std::uint16_t kNoNote = 0xffff;
constexpr std::uint16_t kNoteDispatched = 0x0001;  // set before the note goes to its handler (0x551510)
constexpr std::uint16_t kNoteTaken = 0x0002;       // set by the agent that takes it, with BlackBoardNote::handler (slot 3: 0x5654d0, 0x5787c0)
constexpr std::uint16_t kNoteActive = 0x0004;      // in ComputerPlayer::active_notes (0x5515e0 / 0x551630)

#pragma pack(push, 1)
struct BlackBoardNote {
    S3RE_GAME_HEAP_OPERATORS
    BlackBoardNote();                             // 0x5801b0
    virtual ~BlackBoardNote() noexcept(false);    // 0x565590; slot 0: 0x5655a0, the derived classes' 0x56f6b0
    virtual void DeleteThis();                    // slot 1: 0x56faf0
    virtual void Unknown2(std::uint32_t value);   // slot 2: 0x582530, empty (the derived classes: 0x55ec00, which only calls it)
    virtual void Unknown3(std::uint32_t value);   // slot 3: the same

    std::uint16_t flags;          // 0x04 kNote* bits
    std::uint16_t type;           // 0x06 indexes ComputerPlayer::handlers; FindChildOfType compares it
    std::uint16_t id;             // 0x08 own index in ComputerPlayer::notes (0xffff after the reset)
    std::uint16_t unk0a;          // 0x0a 0 after the reset
    std::uint32_t unk0c;          // 0x0c 0 after the reset
    std::uint16_t parent;         // 0x10 id or kNoNote (then it is a root note)
    std::uint16_t next_sibling;   // 0x12
    std::uint16_t first_child;    // 0x14
    std::uint16_t requester;      // 0x16 kind of the agent that made the note (0x551270), or kNoAgent; 0x582480 reports to its slot 9
    std::uint16_t handler;        // 0x18 kind of the agent that took the note (its slot 3); 0x582510 calls its slot 10

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t ClearFlags(std::uint32_t bits);
    std::uint32_t ExecuteAtHandler();
    s3re::game::ai::BlackBoardNote* FindChildOfType(std::uint32_t type);
    std::uint32_t HasFlags(std::uint32_t bits);
    void Init(std::uint32_t type);
    void MarkDispatched();
    void ReportToRequester(std::uint32_t result, std::uint32_t value);
    void ResetLinks();
    std::uint32_t SetFlags(std::uint32_t bits);
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(BlackBoardNote, flags) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(BlackBoardNote, id) == 0x08);
static_assert(sizeof(void*) != 4 || offsetof(BlackBoardNote, parent) == 0x10);
static_assert(sizeof(void*) != 4 || offsetof(BlackBoardNote, first_child) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(BlackBoardNote, requester) == 0x16);
static_assert(sizeof(void*) != 4 || offsetof(BlackBoardNote, handler) == 0x18);
static_assert(sizeof(void*) != 4 || sizeof(BlackBoardNote) == 0x1a);

// ---------------------------------------------------------------- BLACK_BOARD_AGENT
// An agent as the CComputerPlayer sees it: a vtable and its kind (+4, set
// by BLACK_BOARD_AGENT_Init; the index in ComputerPlayer::agents). The virtual slots
// the CComputerPlayer calls (package A3, ai_computer_player.cpp; all
// thiscall, callee pops) and what they are for (R from the callers, G where
// marked):
namespace agent_slot {
constexpr std::size_t kDeletingDestructor = 0;  // (flags) also slot 0 of the notes
constexpr std::size_t kNoteTypes = 2;     // (u16* types) writes the note types it handles; AX = their count (0x551400; 0x576500 writes 1 type)
constexpr std::size_t kTakeNote = 3;      // (note) a new note of a type it handles (0x551510)
constexpr std::size_t kWorkOnNote = 4;    // (note) an active note of its type, when not busy (0x5516e0)
constexpr std::size_t kBusy = 5;          // () non-zero: kWorkOnNote is skipped this time
constexpr std::size_t kWantsToRun = 7;    // () non-zero: kRun is called (0x551590)
constexpr std::size_t kRun = 8;           // () the agent's own work; returns nothing (neither caller reads EAX)
constexpr std::size_t kNoteReported = 9;  // (parent note, note, result, value) a note made by it reports back (0x582480)
constexpr std::size_t kExecute = 10;      // (note) carry out a note it took (0x582510; was kCancelNote)
// kExecute: T_DO_BUILD_HOUSE_AGENT::WorkOnNote 0x5655c0 calls its own slot 10
// once the house request reported success; the chain through the request
// agents' slot 10 ends in the PlaceBuilding command sender 0x576430.
}  // namespace agent_slot
// The agent kinds (ComputerPlayer::agents index, word +4), from the
// factory AI::CreateAgent 0x56f6d0 (jump table 0x56fa68; each constructor
// passes its kind to BLACK_BOARD_AGENT_Init).
enum class AgentKind : std::uint16_t {
    LocalWareRequest = 0,     // LOCAL_WARE_REQUEST_AGENT, 0x57ab50
    HouseGroundRequest = 1,   // HOUSE_GROUND_REQUEST_AGENT, 0x5764f0
    HouseRequest = 2,         // HOUSE_REQUEST_AGENT, 0x5787a0
    GlobalExpandEmpire = 3,   // GLOBAL_EXPAND_EMPIRE_AGENT, 0x56cd00
    DoBuildHouse = 4,         // T_DO_BUILD_HOUSE_AGENT, 0x5654b0
    ComputerPlayer = 5,       // COMPUTER_PLAYER_AGENT, 0x584680
    MapWorker = 6,            // T_MAP_WORKER_AGENT, 0x57cda0
    Attack = 7,               // T_ATTACK_AGENT, 0x55ebe0
    Economy = 8,              // T_ECONOMY_AGENT, 0x567850
    Safety = 9,               // T_SAFETY_AGENT, 0x586830
    CentrumCheck = 10,        // CCentrumCheckAgent, 0x560dd0
};

// The note types (BlackBoardNote::type): each is handled by the request
// agent of the same number (handlers[type] = kind; 0x576500, the
// HOUSE_GROUND_REQUEST_AGENT's slot 2, lists type 1).
enum class NoteType : std::uint16_t {
    LocalWareRequest = 0,    // LOCAL_WARE_REQUEST_NOTE (init 0x57ab20)
    HouseGroundRequest = 1,  // HOUSE_GROUND_REQUEST_NOTE (G: its init is not found yet)
    HouseRequest = 2,        // HOUSE_REQUEST_NOTE (init 0x578760)
    DoBuildHouse = 4,        // T_DO_BUILD_HOUSE_NOTE (init 0x565470)
};

constexpr std::uint16_t kAgentDone = 100;  // AX of kTakeNote / kWorkOnNote that ends the handler loop (one handler per type anyway)
constexpr std::uint16_t kNoAgent = 0xffff;

// BLACK_BOARD_AGENT: a real C++ virtual class (docs/virtual_classes_plan.md),
// slots in the original's order (re/classes.json, vtable 0x65a828). It is
// abstract: slot 2 is `_purecall`. The derived classes have no destructor of
// their own in the original (all share the deleting destructor 0x56fad0,
// which calls this one's). Slots whose original leaves something in the
// upper half of EAX return it as a dword; the callers use AX.
#pragma pack(push, 1)
struct BlackBoardAgent {
    S3RE_GAME_HEAP_OPERATORS
    BlackBoardAgent();                                              // inlined in AI::CreateAgent 0x56f6d0
    virtual ~BlackBoardAgent() noexcept(false);                     // 0x56fac0; slot 0: 0x56faa0, the derived classes' 0x56fad0
    virtual void DeleteThis();                                      // slot 1: 0x56faf0
    virtual std::uint16_t GetNoteTypes(std::uint16_t* types) = 0;   // slot 2: writes the note types it handles; how many (0x57cdc0: none)
    virtual std::uint32_t TakeNote(BlackBoardNote* note);           // slot 3: 0x57cdc0
    virtual std::uint32_t WorkOnNote(BlackBoardNote* note);         // slot 4: 0x57cdc0
    virtual std::uint32_t IsBusy();                                 // slot 5: 0x55ca80
    virtual void Unknown6(std::uint32_t a, std::uint32_t b);        // slot 6: 0x45c380, empty in every class
    virtual std::uint32_t WantsToRun();                             // slot 7: 0x55ca80 (no), 0x57cdd0 (yes)
    virtual void Run();                                             // slot 8: 0x59f200, empty
    virtual void NoteReported(BlackBoardNote* parent, BlackBoardNote* note, std::uint32_t result,
                              std::uint32_t value);                 // slot 9: 0x55ca90, empty
    virtual std::uint32_t Execute(BlackBoardNote* note);            // slot 10: 0x57cdc0; AX: whether it succeeded
    virtual void Unknown11(std::uint32_t value);                    // slot 11: 0x582530, empty (some classes: 0x55ec00, which only calls it)
    virtual void Unknown12(std::uint32_t value);                    // slot 12: the same

    std::uint16_t kind;                                             // 0x04
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(BlackBoardAgent, kind) == 4);
static_assert(sizeof(void*) != 4 || sizeof(BlackBoardAgent) == 6);

// The request notes' own fields, from their init functions (0x57ab20,
// 0x578760, 0x565470); meanings G: a T_DO_BUILD_HOUSE_NOTE is made with
// (building type, x, y, value) (0x56d510: type 15, small tower, value 32),
// its HOUSE_REQUEST_NOTE gets the same four (0x56551c), a
// LOCAL_WARE_REQUEST_NOTE the first three (0x5788aa).
#pragma pack(push, 1)
struct RequestNote : BlackBoardNote {  // (ours: what the four have in common)
    std::uint16_t unk1a;
    std::uint16_t building_type;  // 0x1c (G)
    std::uint16_t x;              // 0x1e (G)
    std::uint16_t y;              // 0x20 (G)
    std::uint16_t value22;        // 0x22 not in LOCAL_WARE_REQUEST_NOTE's init
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(RequestNote, building_type) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(RequestNote, value22) == 0x22);
static_assert(sizeof(void*) != 4 || sizeof(RequestNote) == 0x24);

#pragma pack(push, 1)
struct LocalWareRequestNote : RequestNote {  // type 0, LOCAL_WARE_REQUEST_NOTE 0x65a5ac
    LocalWareRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y);
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(LocalWareRequestNote) == 0x24);

// The three requests that keep track of an answer (ours too).
#pragma pack(push, 1)
struct TrackedRequestNote : RequestNote {
    // 0x24 0 after the init. T_DO_BUILD_HOUSE_NOTE: the request's state
    // (NoteReported 0x5656a0: 2 placed, 8 site found but not placed, 4 no
    // site); HOUSE_REQUEST_NOTE: bit 0 the ground request succeeded, bit 1
    // the ware request (0x578920).
    std::uint16_t state;
    std::uint16_t reports;        // 0x26 0 after the init; HOUSE_REQUEST_NOTE: its children's reports (0x578920)
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(TrackedRequestNote, state) == 0x24);
static_assert(sizeof(void*) != 4 || offsetof(TrackedRequestNote, reports) == 0x26);

#pragma pack(push, 1)
struct DoBuildHouseNote : TrackedRequestNote {  // type 4, T_DO_BUILD_HOUSE_NOTE 0x65a584
    DoBuildHouseNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t value);  // 0x5801c0
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(DoBuildHouseNote) == 0x28);

// HOUSE_REQUEST_NOTE: + the site its ground request found (x | y << 16,
// HOUSE_REQUEST_AGENT::NoteReported 0x578920).
#pragma pack(push, 1)
struct HouseRequestNote : TrackedRequestNote {  // type 2, HOUSE_REQUEST_NOTE 0x65a558
    HouseRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t value);

    std::uint32_t site;   // 0x28
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(HouseRequestNote, site) == 0x28);
static_assert(sizeof(void*) != 4 || sizeof(HouseRequestNote) == 0x2c);

// The agents that answer notes (kinds 0, 1, 2, 4; 8 bytes, no fields of
// their own).
#pragma pack(push, 1)
struct LocalWareRequestAgent : BlackBoardAgent {  // kind 0, LOCAL_WARE_REQUEST_AGENT 0x65a7f0
    LocalWareRequestAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* types) override;  // 0x57ab60
    std::uint32_t TakeNote(BlackBoardNote* note) override;      // 0x576510
    std::uint32_t WorkOnNote(BlackBoardNote* note) override;    // 0x57ab70

    std::uint16_t unk06;
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(LocalWareRequestAgent) == 8);

#pragma pack(push, 1)
struct HouseGroundRequestAgent : BlackBoardAgent {  // kind 1, HOUSE_GROUND_REQUEST_AGENT 0x65a7b8
    HouseGroundRequestAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* types) override;  // 0x576500
    std::uint32_t TakeNote(BlackBoardNote* note) override;      // 0x576510
    std::uint32_t WorkOnNote(BlackBoardNote* note) override;    // 0x576530
    std::uint32_t Execute(BlackBoardNote* note) override;       // 0x576610

    std::uint16_t unk06;
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(HouseGroundRequestAgent) == 8);

#pragma pack(push, 1)
struct HouseRequestAgent : BlackBoardAgent {  // kind 2, HOUSE_REQUEST_AGENT 0x65a780
    HouseRequestAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* types) override;  // 0x5787b0
    std::uint32_t TakeNote(BlackBoardNote* note) override;      // 0x5787c0
    void NoteReported(BlackBoardNote* parent, BlackBoardNote* note, std::uint32_t result,
                      std::uint32_t value) override;            // 0x578920
    std::uint32_t Execute(BlackBoardNote* note) override;       // 0x5789b0

    std::uint16_t unk06;
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(HouseRequestAgent) == 8);

#pragma pack(push, 1)
struct DoBuildHouseAgent : BlackBoardAgent {  // kind 4, T_DO_BUILD_HOUSE_AGENT 0x65a710
    DoBuildHouseAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* types) override;  // 0x5654c0
    std::uint32_t TakeNote(BlackBoardNote* note) override;      // 0x5654d0
    std::uint32_t WorkOnNote(BlackBoardNote* note) override;    // 0x5655c0
    void NoteReported(BlackBoardNote* parent, BlackBoardNote* note, std::uint32_t result,
                      std::uint32_t value) override;            // 0x5656a0
    std::uint32_t Execute(BlackBoardNote* note) override;       // 0x5656e0

    std::uint16_t unk06;
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(DoBuildHouseAgent) == 8);

// The seven agents that run by themselves handle no note types (slot 2:
// 0x57cdc0) and always want to run (slot 7: 0x57cdd0).

// COMPUTER_PLAYER_AGENT: + its run counter (0x5846a0).
#pragma pack(push, 1)
struct ComputerPlayerAgent : BlackBoardAgent {  // kind 5, vtable 0x65a6d8
    ComputerPlayerAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;   // 0x5846a0

    std::uint16_t unk06;
    std::uint16_t runs;    // 0x08 runs since the last small tower request
    std::uint8_t unk0a[6];
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayerAgent, runs) == 8);
static_assert(sizeof(void*) != 4 || sizeof(ComputerPlayerAgent) == 16);

// ---------------------------------------------------------------- CComputerPlayer
// One per computer player (20 pointers at CLogicThread+0x350; constructor
// 0x550900, per-tick entry 0x550f80). Size at least 0x780. The four id
// lists are AI_WordListInsert/Remove lists (0xffff = free, packed at the
// front) with a count of the entries added.
constexpr std::size_t kRootNoteSlots = 100;
constexpr std::size_t kPendingNoteSlots = 50;
constexpr std::size_t kActiveNoteSlots = 100;
constexpr std::size_t kDoomedNoteSlots = 50;
constexpr std::size_t kAgentKinds = 11;

// RTTI base: Win32::CObject (re/classes.json; the constructor 0x550900
// calls CObject's 0x610320 first).
struct ComputerPlayer : framework::CObject {
    ComputerPlayer(s3re::game::CGameData* gameData, MessageQueue* queue, std::uint32_t number, std::uint32_t first);  // 0x550900
    ComputerPlayer(const ComputerPlayer&) = delete;
    virtual ~ComputerPlayer() noexcept(false);         // 0x5509d0; slot 0: 0x5509b0

    // vptr                                            // 0x000 (CObject's; vtable 0x65a530)
    std::uint16_t root_notes[kRootNoteSlots];          // 0x004 notes without a parent
    std::uint16_t root_note_count;                     // 0x0cc
    std::uint16_t pending_notes[kPendingNoteSlots];    // 0x0ce new notes, handed to their handler by 0x5514c0
    std::uint16_t pending_note_count;                  // 0x132
    std::uint16_t active_notes[kActiveNoteSlots];      // 0x134 notes with kNoteActive
    std::uint16_t active_note_count;                   // 0x1fc
    std::uint16_t active_cursor;                       // 0x1fe next index into active_notes (0x551670, round robin)
    std::uint16_t doomed_notes[kDoomedNoteSlots];      // 0x200 notes to delete after the next active note's turn (CComputerPlayer::DoomNote 0x551910; 0x551790)
    std::uint16_t doomed_note_count;                   // 0x264
    std::uint16_t handlers[6];                         // 0x266 per note type: the kind of the agent that handles it, kNoAgent = none (0x551400, 0x551510)
    std::uint8_t player_number;                        // 0x272
    std::uint8_t unk273;
    std::uint16_t timer274;                            // 0x274 the three step counters of 0x550f80
    std::uint16_t unk276;
    std::uint16_t timer278;                            // 0x278
    std::uint16_t unk27a;
    std::uint16_t timer27c;                            // 0x27c
    std::uint16_t unk27e;
    BlackBoardNote* notes[kMaxNotes];                  // 0x280 by id
    BlackBoardAgent* agents[kAgentKinds];              // 0x730 by kind (0x551400 adds, 0x551490 deletes); 0x550f80 runs slot 8 of [7] (probably T_ATTACK_AGENT) when the player has no nodes
    s3re::game::CGameData* world;                               // 0x75c
    MessageQueue* message_queue;                       // 0x760 the logic->net MessageQueue (commands are pushed there)
    std::uint32_t steps;                               // 0x764 +1 per 0x550f80; 0 after a promotion (0x56a0f0)
    std::uint8_t promotions;                           // 0x768 soldier promotions made by the economy agent (at most 3, 0x56a0f0)
    std::uint8_t pad769[3];
    std::uint32_t player;                              // 0x76c the player index (constructor argument)
    std::uint32_t setup_index;                         // 0x770 index into g_aiPlayerSetups
    s3re::game::ai::AiLandEvaluation* land_evaluation;                     // 0x774 (CEvaLand::Acquire 0x553d30, stored by CComputerPlayer::Init 0x550a30; ECX of 0x5547a0 / 0x554980)
    s3re::game::ai::AiAreaNode* data;                                // 0x778 (the current node of that list)
    std::uint32_t area;                                // 0x77c the current node's economy area (node word +8; a tile area id, 0x551a70)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t ActivateNote(std::uint32_t id);
    std::uint32_t ActivateNoteOf(s3re::game::ai::BlackBoardNote* note);
    void AddActiveNote(std::uint32_t id);
    void AddAgent(s3re::game::ai::BlackBoardAgent* agentAddress);
    std::uint32_t AddNote(s3re::game::ai::BlackBoardNote* noteAddress, std::uint32_t parent, const s3re::game::ai::BlackBoardAgent* requesterAddress);
    std::uint32_t AddNoteUnder(s3re::game::ai::BlackBoardNote* note, const s3re::game::ai::BlackBoardNote* parentAddress, const s3re::game::ai::BlackBoardAgent* requester);
    std::uint32_t AddPendingNote(std::uint32_t id);
    void AddRootNote(std::uint32_t id);
    s3re::game::ai::ComputerPlayer* Construct(s3re::game::CGameData* world, s3re::game::MessageQueue* queue, std::uint32_t player, std::uint32_t first);
    void DeactivateNote(std::uint32_t id);
    void DeactivateNoteOf(s3re::game::ai::BlackBoardNote* note);
    void DeleteAgent(s3re::game::ai::BlackBoardAgent* agentAddress);
    void DeleteDoomedNotes();
    std::uint32_t DeleteNote(std::uint32_t id);
    s3re::game::ai::ComputerPlayer* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    void DispatchNote(s3re::game::ai::BlackBoardNote* noteAddress);
    void DispatchPendingNotes();
    std::uint32_t DoomNote(std::uint32_t id);
    void DoomNoteId(std::uint32_t id);
    void DoomNoteOf(s3re::game::ai::BlackBoardNote* note);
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
    void WorkOnNote(const s3re::game::ai::BlackBoardNote* noteAddress);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, root_notes) == 0x004);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, root_note_count) == 0x0cc);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, pending_notes) == 0x0ce);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, pending_note_count) == 0x132);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, active_notes) == 0x134);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, active_note_count) == 0x1fc);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, active_cursor) == 0x1fe);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, doomed_notes) == 0x200);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, doomed_note_count) == 0x264);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, handlers) == 0x266);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, player_number) == 0x272);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, timer27c) == 0x27c);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, notes) == 0x280);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, agents) == 0x730);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, world) == 0x75c);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, player) == 0x76c);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, setup_index) == 0x770);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, land_evaluation) == 0x774);
static_assert(sizeof(void*) != 4 || offsetof(ComputerPlayer, data) == 0x778);
static_assert(sizeof(void*) != 4 || sizeof(ComputerPlayer) == 0x780);

// ---------------------------------------------------------------- expand / map worker agents
// GLOBAL_EXPAND_EMPIRE_AGENT (kind 3, 12 bytes; constructor 0x56cd00 clears
// +8; ai_expand_empire_agent.cpp).
#pragma pack(push, 1)
struct ExpandEmpireAgent : BlackBoardAgent {  // kind 3, vtable 0x65a748
    ExpandEmpireAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x56cd20

    std::uint16_t unk06;
    std::uint32_t military_cursor;  // 0x08 the garrisoned military building it expanded from last (Run 0x56cd20)
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(ExpandEmpireAgent, military_cursor) == 8);
static_assert(sizeof(void*) != 4 || sizeof(ExpandEmpireAgent) == 12);

// T_MAP_WORKER_AGENT (kind 6, 20 bytes; constructor 0x57cda0 clears
// +0x08..+0x11; ai_map_worker_agent.cpp).
#pragma pack(push, 1)
struct MapWorkerAgent : BlackBoardAgent {  // kind 6, vtable 0x65a6a0
    MapWorkerAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x57cde0

    std::uint16_t unk06;
    std::uint8_t run_count;            // 0x08 Run 0x57cde0 works every 14th run
    std::uint8_t unk09[5];
    std::uint16_t residence_cursor;    // 0x0e the garrisoned military building a small residence went to last (MakeBuildOrders 0x57ce90)
    std::uint16_t unk10;
    std::uint16_t unk12;               // (not cleared by the constructor)
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(MapWorkerAgent, run_count) == 8);
static_assert(sizeof(void*) != 4 || offsetof(MapWorkerAgent, residence_cursor) == 0xe);
static_assert(sizeof(void*) != 4 || sizeof(MapWorkerAgent) == 0x14);

// best[kOrderedCandidates + type]: the candidate taken for building.
constexpr std::size_t kOrderedCandidates = kBuildingTypeCount;

// ---------------------------------------------------------------- T_ECONOMY_AGENT
// The economy agent (kind 8; vtable 0x65a630, constructor 0x567850, run
// 0x567890). Each run, 0x567910 takes a snapshot of the current node's
// area: its population, goods in stock (AI_AreaGoodsAmount 0x59dc10) and
// the node's buildings per type (AiArea::building_counts; the
// race-specific fields hold the race's own building, 0 for other races).
// Then 0x56a1a0 runs one condition per building type (0x568250..0x569d20,
// ai_economy_conditions.cpp) that asks for the type with a priority
// through AI::RecordBestCandidate (0x58ec50).
#pragma pack(push, 1)
struct EconomyAgent : BlackBoardAgent {  // kind 8
    EconomyAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x567890
    void Unknown11(std::uint32_t value) override;  // 0x567870

    std::uint16_t unk06;
    std::int32_t race;                  // 0x08 Race of g_aiPlayerNumber (Player::race)
    std::uint16_t area;                 // 0x0c the node's key (ComputerPlayer::data_key): an economy area
    std::uint16_t unk0e;
    std::uint16_t run_count;            // 0x10 +1 per run; past player + 14 reset, and 0x56a000.. run
    std::uint16_t unk12;
    std::uint32_t unk14[6];             // 0x14..0x2b (cleared with run_count by the constructor)
    std::int32_t stock_ratio;           // 0x2c buildings * 100 / wanted, of the last stage-based condition
    std::uint32_t last_priority;        // 0x30 the last priority of the forester, woodcutter, stonecutter, coal/iron mine and iron smelter conditions (was forester_priority)
    std::uint16_t stage;                // 0x34 population stage 0..3 (g_aiPopulationStages)
    std::uint16_t unk36;
    float residence_slope;              // 0x38 g_aiResidenceSlopes[3 - stage] (0x568890)
    std::uint16_t wanted_carriers;      // 0x3c carriers wanted for the population (0x568890)
    std::uint16_t population;           // 0x3e settlers of class 0 in the area (CGameData::CountAreaSettlersOfClass0), or a per-player global
    std::uint16_t carriers;             // 0x40 settlers of type 0 in the area (0x59dc70)
    std::uint16_t logs;                 // 0x42 goods in the area
    std::uint16_t boards;               // 0x44
    std::uint16_t coal;                 // 0x46
    std::uint16_t iron;                 // 0x48
    std::uint16_t ore;                  // 0x4a iron (0x568d80) or iron ore (0x568f40) in the area, stored by those conditions
    std::uint16_t gold_ore;             // 0x4c (set by the gold smelter condition 0x569860)
    std::uint16_t sulfur;               // 0x4e
    std::uint16_t stones;               // 0x50
    std::uint16_t woodcutters;          // 0x52 buildings of the node per type
    std::uint16_t stonecutters;         // 0x54
    std::uint16_t sawmills;             // 0x56
    std::uint16_t foresters;            // 0x58
    std::uint16_t iron_smelters;        // 0x5a
    std::uint16_t toolsmiths;           // 0x5c
    std::uint16_t weaponsmiths;         // 0x5e
    std::uint16_t gold_smelters;        // 0x60
    std::uint16_t coal_mines;           // 0x62
    std::uint16_t iron_mines;           // 0x64
    std::uint16_t gold_mines;           // 0x66
    std::uint16_t sulfur_mines;         // 0x68 Asian SulfurMine, Amazon AmazonSulfurMine
    std::uint16_t gem_mines;            // 0x6a Egyptian, Amazon
    std::uint16_t fisheries;            // 0x6c
    std::uint16_t farms;                // 0x6e
    std::uint16_t waterworks;           // 0x70
    std::uint16_t mills;                // 0x72
    std::uint16_t bakeries;             // 0x74
    std::uint16_t pig_farms;            // 0x76
    std::uint16_t slaughterhouses;      // 0x78
    std::uint16_t vineyards;            // 0x7a Roman
    std::uint16_t breweries;            // 0x7c Egyptian
    std::uint16_t distilleries;         // 0x7e Asian
    std::uint16_t donkey_farms;         // 0x80
    std::uint16_t barracks;             // 0x82
    std::uint16_t rice_farms;           // 0x84 Asian
    std::uint16_t castles;              // 0x86
    std::uint16_t large_towers;         // 0x88
    std::uint16_t harbours;             // 0x8a
    std::uint16_t shipyards;            // 0x8c
    std::uint16_t marketplaces;         // 0x8e
    std::uint16_t hospitals;            // 0x90
    std::uint16_t war_workshops;        // 0x92 catapult / ballista / cannon workshop, Amazon large gong
    std::uint16_t powder_makers;        // 0x94 Asian
    std::uint16_t small_temples;        // 0x96 the race's small temple
    std::uint16_t large_temples;        // 0x98 the race's large temple
    std::uint16_t apiaries;             // 0x9a Amazon
    std::uint16_t meaderies;            // 0x9c Amazon
    std::uint16_t laboratories;         // 0x9e Amazon

    // <generated methods: python tools/class_methods.py gen>
    void AdjustSoldierShares();
    void ConsiderBuildings();
    void DemolishSurplusResidence();
    void PromoteSoldiers();
    void UpdateMaterialShortages();
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, race) == 0x08);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, area) == 0x0c);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, run_count) == 0x10);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, stock_ratio) == 0x2c);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, stage) == 0x34);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, residence_slope) == 0x38);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, wanted_carriers) == 0x3c);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, population) == 0x3e);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, logs) == 0x42);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, gold_ore) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, woodcutters) == 0x52);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, coal_mines) == 0x62);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, fisheries) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, donkey_farms) == 0x80);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, hospitals) == 0x90);
static_assert(sizeof(void*) != 4 || offsetof(EconomyAgent, laboratories) == 0x9e);
static_assert(sizeof(void*) != 4 || sizeof(EconomyAgent) == 0xa0);

// ---------------------------------------------------------------- T_SAFETY_AGENT
// The safety agent (kind 9; vtable 0x65a5f8, constructor 0x586830 clears the
// five dwords from +8; ai_safety_agent.cpp).
#pragma pack(push, 1)
struct SafetyAgent : BlackBoardAgent {  // kind 9
    SafetyAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x586850

    std::uint16_t unk06;
    std::uint16_t run_count;   // 0x08 runs since the last check (Run 0x586850)
    std::uint16_t cell_x;      // 0x0a the grid cell checked last (CheckNextGridCell 0x5868a0)
    std::uint16_t cell_y;      // 0x0c
    std::uint8_t unk0e[0x1c - 0x0e];
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(SafetyAgent, run_count) == 0x08);
static_assert(sizeof(void*) != 4 || offsetof(SafetyAgent, cell_y) == 0x0c);
static_assert(sizeof(void*) != 4 || sizeof(SafetyAgent) == 0x1c);

// ---------------------------------------------------------------- CompMapWorkerAgent globals
// Two global objects of Rainer\CompMapWorkerAgent.cpp (computer players
// A2, session 48; meanings mostly unknown, G: the computer players' unit
// groups and armies). Many arrays are per player and per unit group (the
// world's 10 settler lists per player, CGameData::active_settlers), indexed
// player * 10 + group.
constexpr std::size_t kUnitGroups = 10;

// A unit group's orders (AI::RunMilitary 0x58f990): two own military
// buildings it patrols between ("Patrouille point 0 / 1", building ids
// from NearestFreeInteriorMilitaryBuilding 0x58aa70 and friends; was x / y)
// and the enemy settler it hunts (a catapult, AttackEnemyCatapults
// 0x593180; was unk4; SendMoveGroup 0x590c80 tests it).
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

// g_aiGroupOrders (0x7e37d0), the military AI's "army" object (the thiscall
// `this` of 0x591c40..0x5953b0), set up by 0x591e00; 0x20f8 bytes (savegame
// chunk 0x15, so it ends at g_aiArmyState). Fields from
// re/computer_players_naming.md ("Army object 0x7e37d0").
struct AiGroupOrders {
    std::uint16_t home_areas[layout::kPlayers][kUnitGroups];     // 0x000 area of the own military building nearest to the group (0x592820)
    std::uint16_t home_buildings[layout::kPlayers][kUnitGroups];  // 0x190 the military building a group was given to guard after it took it (ProcessWorldEvents 0x590da0 event 3; its door area refreshes home_areas on event 6); was unk190
    std::uint8_t group_flags[layout::kPlayers][kUnitGroups];     // 0x320 steal flag: the group goes for a weakly guarded enemy building (0x594080; 0x590c80 tests it)
    AiGroupTarget group_targets[layout::kPlayers][kUnitGroups];  // 0x3e8
    std::uint32_t gather_buildings[layout::kPlayers];            // 0x898 the gather building of a pending attack (0x594080)
    std::uint32_t thief_cursors[layout::kPlayers];               // 0x8e8 per player the next thief SendThieves 0x594e70 moves (stored after six)
    std::uint8_t unk938[0x988 - 0x938];
    std::int32_t group_mages[layout::kPlayers][kUnitGroups];     // 0x988 mages per group (0x591c40, 0x5926e0)
    std::uint32_t settlers_with_orders[32000 / 32];              // 0xca8 std::bitset<32000>: group members, hunters, busy geologists
    std::uint8_t patrol_steps[layout::kPlayers][kUnitGroups];    // 0x1c48 per group the patrol steps left (AI::RunMilitary: 5..8, the low two bits choose the patrol point); was group_flags1c48
    std::int32_t highest_group[layout::kPlayers];                // 0x1d10 highest group in use
    std::int32_t group_size[layout::kPlayers];                   // 0x1d60 7 after the reset, up to 100
    AiGroupPosition gather_positions[layout::kPlayers][kUnitGroups];  // 0x1db0
    AiGroupPosition gather_offsets[kUnitGroups];                 // 0x20d0 added to the gather position

    // <generated methods: python tools/class_methods.py gen>
    void AssignIdleUnits(std::uint32_t player);
    std::uint32_t AssignMage(std::uint32_t player, std::uint32_t mage);
    std::uint32_t AssignSoldier(std::uint32_t player, std::uint32_t soldier);
    void AttackEnemyCatapults(std::uint32_t player);
    std::uint32_t CountSpareGroups(std::uint32_t player);
    std::uint32_t CountSpareSoldiers(std::uint32_t player);
    void DisbandWeakGroups();
    std::int32_t FindSpareGroup(std::uint32_t player, std::uint32_t building, std::uint8_t anyDelay);
    std::uint32_t GroupFightingShareAbove(std::uint32_t player, std::uint32_t group, std::int32_t percent);
    void HuntEnemyMages(std::uint32_t player);
    void HuntEnemyThieves(std::uint32_t player);
    void MoveLastGroupInto(std::uint32_t player, std::uint32_t group);
    void PruneHunters(std::uint32_t player);
    void RebuildAssignedSettlers();
    void ReturnGroupHome(std::uint32_t player, std::uint32_t group);
    void SendHunter(std::uint32_t player, std::uint32_t prey);
    // </generated methods>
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

// g_aiArmyState (0x7e58c8), reset by 0x593f50; 0x51c bytes (savegame chunk
// 0x17). The per-group target building and defending flag once placed
// behind it (+0x634, +0x7c4) belong to the census g_aiCensus (AiAgentData).
struct AiArmyState {
    // The step counters of AI::RunMilitary 0x58f990 (per player unless
    // noted); each runs its task when it passes its limit and restarts.
    std::uint32_t military_steps[layout::kPlayers];              // 0x000 above 150: the attack part, else upkeep (25 * player after the reset; was per_player000)
    std::uint32_t spell_steps[layout::kPlayers];                 // 0x050 above 75: CastBattleSpells 0x5953b0 (was per_player050)
    std::uint32_t gather_countdowns[layout::kPlayers];           // 0x0a0 15 when StartAttack 0x594080 sets a gather building; RunMilitary counts it down and clears the gather building at 0 (was per_player0a0)
    std::uint32_t thief_hunt_steps[layout::kPlayers];            // 0x0f0 above 420: HuntEnemyThieves 0x593ad0 (was per_player0f0)
    std::uint32_t mage_hunt_steps[layout::kPlayers];             // 0x140 above 550: HuntEnemyMages 0x593bd0 (was per_player140)
    std::uint32_t start_attack_calls;                    // 0x190 StartAttack 0x594080 does nothing in its first 31 calls (was unk190)
    std::uint32_t attack_delays[layout::kPlayers][kUnitGroups];  // 0x194 countdowns; 0x594000 resets the group when one runs out (groups 1..9: 10 + 2 * group after the reset)
    std::uint32_t geologist_timers[layout::kPlayers];            // 0x4b4 per player: calls of SendGeologists 0x595050 since it last worked (works above 6); 2000000 after the reset
    std::uint32_t disband_steps;                         // 0x504 shared: above 1100 DisbandWeakGroups 0x592bf0 (300 after the reset; was unk504)
    std::uint32_t rebuild_steps;                         // 0x508 shared: above 2000 RebuildAssignedSettlers 0x591c40 (was unk508)
    std::uint32_t recruit_steps;                         // 0x50c shared: above 2800 RecruitGeologistsAndThieves 0x592e60 (500 after the reset; was unk50c)
    std::uint32_t settler_census_steps;                  // 0x510 shared: above 1900 AI::Census::CountSettlers 0x55b880 (was unk510[0])
    std::uint32_t building_census_steps;                 // 0x514 shared: above 700 AI::Census::CountBuildings 0x55be00 (was unk510[1])
    std::uint32_t unk518;                                // 0x518 2000000 after the reset (was unk510[2]; no other access found)
};
static_assert(offsetof(AiArmyState, start_attack_calls) == 0x190);
static_assert(offsetof(AiArmyState, attack_delays) == 0x194);
static_assert(offsetof(AiArmyState, geologist_timers) == 0x4b4);
static_assert(offsetof(AiArmyState, disband_steps) == 0x504);
static_assert(offsetof(AiArmyState, settler_census_steps) == 0x510);
static_assert(offsetof(AiArmyState, unk518) == 0x518);
static_assert(sizeof(AiArmyState) == 0x51c);

// ---------------------------------------------------------------- agent data
// The computer players' census of the world (AI_ResetAgentData clears it,
// constructor 0x55b6b0; size 0x1ad8): buildings per player and type
// (0x55be00), soldiers per player (filled elsewhere, not yet known) and
// the military strength of each player's team (0x55bea0). Other fields'
// meanings unknown.
constexpr std::size_t kCensusSoldierKinds = 9;  // probably 3 weapons x 3 levels (every third weighs double)

struct AiAgentData {
    std::uint8_t settlers_counted;       // 0x000 0 while CountSettlers 0x55b880 counts, then 1 (the economy agent 0x567910 then takes the per-player figure)
    std::uint8_t buildings_counted;      // 0x001 0 while 0x55be00 counts, then 1
    std::uint8_t unk002;                 // 0x002 set to 1 by 0x55be00
    std::uint8_t unk003;
    std::uint16_t group_target_buildings[20][10];  // 0x004 per player and unit group the target building, 0 = none (0x594080, 0x594a10)
    std::uint8_t group_defending[20][10];          // 0x194 per player and unit group: the group defends (skipped as attacker, 0x594a10)
    std::uint32_t team_strength[20];     // 0x25c per player: soldiers and towers of its team (0x55bea0)
    std::uint8_t team_strength_valid;    // 0x2ac set to 1 by 0x55bea0
    std::uint8_t unk2ad[7];
    // Per player settler counts of CountSettlers 0x55b880 (re/computer_players_naming.md;
    // were dwords2b4..dwords3f4); RecruitGeologistsAndThieves 0x592e60 raises
    // geologists / thieves by what it orders.
    std::int32_t geologists[20];         // 0x2b4 type 22
    std::int32_t thieves[20];            // 0x304 type 23
    std::int32_t pioneers[20];           // 0x354 type 40
    std::int32_t other_settlers[20];     // 0x3a4 the other types (a population figure)
    std::int32_t all_settlers[20];       // 0x3f4 all settlers
    std::uint32_t soldiers[20][kCensusSoldierKinds];      // 0x444 per player
    std::uint32_t buildings[20][kBuildingTypeCount];      // 0x714 finished buildings per player and type
    std::uint32_t dwords18e4[0x7d];      // 0x18e4..0x1ad4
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

// ---------------------------------------------------------------- linked list
// A 12-byte list object (MSVC6 std::list of AiArea; the element destructor
// 0x5591e0 frees its nodes).
struct AiList {
    std::uint32_t unk0;
    s3re::game::ai::AiAreaNode* head;  // +4 the sentinel node (its value is never made)
    std::uint32_t count;  // +8 probably the node count
};
static_assert(sizeof(void*) != 4 || sizeof(AiList) == 12);
static_assert(sizeof(void*) != 4 || offsetof(AiList, head) == 4);

// ---------------------------------------------------------------- land evaluation
// A cell of the land evaluation grid (0xc4 bytes; one per 8x8 tiles).
// +0x00..+0x0e are written by AI::CEvaLand::EvaluateCell 0x5540f0 from the
// cell's tiles; +0x0f..+0x20 by GridSumAround 0x554530 from the 3x3 cells
// around (re/computer_players_naming.md "Land evaluation grid cell").
// Amounts are halved and capped at 250 (EvaluateCell).
// std::bitset<57>: a bit per building type.
struct BuildingTypeBits {
    std::uint32_t words[2];
};
static_assert(sizeof(BuildingTypeBits) == 8);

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

// AiGridCell::flags (EvaluateCell): starts as NoWater | NoLand; a land tile
// (terrain class not 0) sets HasLand and clears NoLand, a water tile
// (class 0) sets HasWater and clears NoWater.
constexpr std::uint16_t kGridCellHasLand = 0x1;
constexpr std::uint16_t kGridCellNoWater = 0x2;
constexpr std::uint16_t kGridCellHasWater = 0x4;
constexpr std::uint16_t kGridCellNoLand = 0x8;

// AiGridCell::resources indexes.
enum GridResource : std::uint8_t { kGridIron, kGridCoal, kGridGold, kGridSulfur, kGridGems, kGridFish };

// CEvaLand (our name, from Rainer\Cevaland.cpp; 0x15c bytes): the computer
// players' shared land evaluation object.
struct AiLandEvaluation {
    AiList lists[20];          // 0x000
    std::uint32_t areas_changed[20];  // 0x0f0 per player: set by RemoveArea 0x558e80, read by CComputerPlayer::Step
    std::uint32_t width;           // 0x140 grid width (cells)
    std::uint32_t height;          // 0x144 grid height
    std::uint32_t cell_count;      // 0x148 width * height (Init 0x553ea0)
    std::uint32_t tiles_per_cell;  // 0x14c 64 (Init); EvaluateCell's percentages divide by it
    std::uint32_t cursor_x;        // 0x150 UpdateNextCells' position on the grid
    std::uint32_t cursor_y;        // 0x154
    AiGridCell* cells;         // 0x158 the grid

    // <generated methods: python tools/class_methods.py gen>
    void AddArea(std::uint32_t area, std::uint32_t player);
    s3re::game::ai::AiLandEvaluation* Construct();
    void Destroy();
    void EvaluateAllCells();
    void EvaluateCell(std::uint32_t cellX, std::uint32_t cellY);
    void FillAreaSiteLists(s3re::game::ai::AiArea* record, std::uint32_t player);
    void FreeGrid();
    s3re::game::ai::AiGridCell* GridCell(std::uint32_t x, std::uint32_t y);
    s3re::game::ai::AiGridCell* GridCellOfTile(std::uint32_t x, std::uint32_t y);
    s3re::game::ai::AiGridCell* GridCellWrapped(std::uint32_t x, std::uint32_t y);
    void GridSumAround(std::uint32_t x, std::uint32_t y);
    std::uint32_t HasBuildingTypeNear(std::uint32_t x, std::uint32_t y, std::uint32_t type, std::uint32_t radius);
    void Init();
    std::uint32_t ProcessPendingEvents();
    void ReevaluateAroundTile(std::uint32_t x, std::uint32_t y);
    void RefillAreaSiteList(std::uint32_t player, std::uint32_t area, std::uint32_t type);
    void RemoveArea(std::uint32_t area, std::uint32_t player);
    void ResetGrid();
    void SumAllCells();
    void UpdateNextCells();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(AiLandEvaluation, areas_changed) == 0x0f0);
static_assert(sizeof(void*) != 4 || offsetof(AiLandEvaluation, width) == 0x140);
static_assert(sizeof(void*) != 4 || offsetof(AiLandEvaluation, tiles_per_cell) == 0x14c);
static_assert(sizeof(void*) != 4 || offsetof(AiLandEvaluation, cursor_x) == 0x150);
static_assert(sizeof(void*) != 4 || offsetof(AiLandEvaluation, height) == 0x144);
static_assert(sizeof(void*) != 4 || offsetof(AiLandEvaluation, cells) == 0x158);
static_assert(sizeof(void*) != 4 || sizeof(AiLandEvaluation) == 0x15c);

// An entry of a hunter vector (g_aiHunterVectors).
struct HunterEntry {
    std::uint32_t hunter;  // +0 the settler sent hunting
    std::uint32_t target;  // +4 the settler it hunts, 0 = none
};
static_assert(sizeof(HunterEntry) == 8);

// An MSVC 6 std::vector<Element> (the 20 each of g_aiHunterVectors and
// g_aiCatapultVectors): [begin, end) the elements, [end, capacity_end) room.
template <typename Element>
struct AiVector {
    std::uint32_t allocator;  // +0 the (empty) allocator object, never read
    Element* begin;           // +4 (null while nothing was ever allocated)
    Element* end;             // +8 (end = begin empties it)
    Element* capacity_end;    // +c
};
using AiHunterVector = AiVector<HunterEntry>;
using AiCatapultVector = AiVector<std::uint32_t>;  // settler ids
static_assert(sizeof(void*) != 4 || sizeof(AiHunterVector) == 0x10);
static_assert(sizeof(void*) != 4 || sizeof(AiCatapultVector) == 0x10);

// ---------------------------------------------------------------- command sender
// g_aiCommandSender (0x7e5de8; our name, no RTTI): the thiscall `this` of
// the military AI's command senders 0x590990..0x590c80 (ai_commands.cpp).
// They build each command in `message` and push it from there, so bytes a
// sender doesn't write keep the previous command's values (deterministic).
struct AiCommandSender {
    std::uint8_t battle_spells[4][3];  // 0x00 per race the spell of battle-spell slot k (0x590870 fills it)
    std::uint8_t message[12];          // 0x0c the command being sent (0x21, id, size, ...)

    // <generated methods: python tools/class_methods.py gen>
    void InitBattleSpellSlots();
    void QueueChangeGarrison(std::uint32_t player, std::uint32_t building, std::uint32_t op);
    void SendCastSpell(std::uint32_t player, std::uint32_t priest, std::uint32_t slot, std::uint32_t x, std::uint32_t y);
    void SendConvertCarriers(std::uint32_t player, std::uint32_t kind, std::uint32_t count, std::uint32_t x, std::uint32_t y);
    void SendMoveGroup(std::uint32_t player, std::uint32_t group, std::uint32_t x, std::uint32_t y);
    void SendMoveSettler(std::uint32_t player, std::uint32_t settler, std::uint32_t x, std::uint32_t y);
    void SendPatrolSettler(std::uint32_t player, std::uint32_t settler, std::uint32_t x, std::uint32_t y);
    // </generated methods>
};
static_assert(offsetof(AiCommandSender, message) == 0x0c);
static_assert(sizeof(AiCommandSender) == 0x18);

// ---------------------------------------------------------------- wrapping position
// AI::WrappedPos (our name; 0x597070..0x597300, ai_wrapped_pos.cpp): a
// position on a width x height grid that wraps at the edges, the cursor of
// the computer players' searches around a tile.
struct WrappedPos {
    std::int16_t x;        // +0x0
    std::int16_t y;        // +0x2
    std::uint16_t width;   // +0x4
    std::uint16_t height;  // +0x6
    std::uint32_t unk08;   // +0x8 cleared by SetPosition
    std::uint32_t unk0c;   // +0xc cleared by SetPosition

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Advance(std::uint32_t direction, std::uint32_t countArg);
    s3re::game::ai::WrappedPos* Construct();
    s3re::game::ai::WrappedPos* ConstructXywh(std::uint32_t x, std::uint32_t y, std::uint32_t width, std::uint32_t height);
    std::uint16_t Distance(std::uint32_t x, std::uint32_t y);
    void SetPosition(std::uint32_t x, std::uint32_t y);
    void SetSize(std::uint32_t width, std::uint32_t height);
    void Step(std::uint32_t direction);
    void Wrap();
    std::uint32_t WrapCoords(std::int16_t* x, std::int16_t* y);
    // </generated methods>
};
static_assert(sizeof(WrappedPos) == 16);

// HOUSE_GROUND_REQUEST_NOTE (0x4c bytes, vtable 0x65a598): the request for
// ground for a building; its agent searches a spiral around (x, y)
// (NextSpiralPosition 0x5763a0, CheckSite 0x5760d0). Set up by Init
// 0x575d60.
#pragma pack(push, 1)
struct HouseGroundRequestNote : TrackedRequestNote {  // type 1
    HouseGroundRequestNote(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t radius);

    std::uint16_t found;          // 0x28 0 after Init; 1 once WorkOnNote 0x576530 found a site
    std::uint16_t unk2a;
    WrappedPos spiral;            // 0x2c the search position: map-sized, starting at (x, y)
    std::uint16_t spiral_ring;    // 0x3c NextSpiralPosition 0x5763a0: the ring (0 after Init: not started)
    std::uint16_t spiral_side;    // 0x3e the ring's side 0..5 (WrappedPos::Step direction)
    std::uint16_t spiral_step;    // 0x40 the step on that side
    std::uint16_t max_radius;     // 0x42 Init's fourth argument
    std::uint32_t skip_check;     // 0x44 0 after Init; non-zero: WorkOnNote 0x576530 clears it and moves on without checking the position
    std::uint32_t military;       // 0x48 1 if the building needs a military site (AI_SiteKindOf == 3)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t CheckAndImproveSite();
    std::uint32_t CheckSite(const void* xArg, const void* yArg);
    void Init(std::uint32_t buildingType, std::uint32_t x, std::uint32_t y, std::uint32_t radius);
    std::uint32_t NextSpiralPosition();
    std::uint32_t PlaceBuilding();
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(HouseGroundRequestNote, spiral) == 0x2c);
static_assert(sizeof(void*) != 4 || offsetof(HouseGroundRequestNote, spiral_ring) == 0x3c);
static_assert(sizeof(void*) != 4 || offsetof(HouseGroundRequestNote, spiral_step) == 0x40);
static_assert(sizeof(void*) != 4 || offsetof(HouseGroundRequestNote, max_radius) == 0x42);
static_assert(sizeof(void*) != 4 || offsetof(HouseGroundRequestNote, military) == 0x48);
static_assert(sizeof(void*) != 4 || sizeof(HouseGroundRequestNote) == 0x4c);

// ---------------------------------------------------------------- tools
// Per building type (g_aiBuildingToolAndWorker 0x732804, 57 entries): the
// tool its worker needs (a goods type, 0 = none) and the worker's settler
// type (woodcutter: axe 14 / settler 3; mines: pickaxe 15 / miner 10).
// Read by AI::OrderMissingTools 0x59bf70 and
// LOCAL_WARE_REQUEST_AGENT::CheckWorkerOrTool 0x57abc0.
struct AiToolAndWorker {
    std::uint16_t tool;     // +0 goods type
    std::uint8_t worker;    // +2 settler type
    std::uint8_t unk3;
};
static_assert(sizeof(AiToolAndWorker) == 4);

// ---------------------------------------------------------------- T_ATTACK_AGENT
// The attack agent (kind 7, 16 bytes; the constructor 0x55ebe0 clears +8 and
// +0xc, meanings unknown).
#pragma pack(push, 1)
struct AttackAgent : BlackBoardAgent {  // kind 7, vtable 0x65a668
    AttackAgent();
    std::uint16_t GetNoteTypes(std::uint16_t* /*types*/) override { return 0; }
    std::uint32_t WantsToRun() override { return 1; }
    void Run() override;  // 0x55ec10

    std::uint16_t unk06;
    std::uint32_t unk08;
    std::uint32_t unk0c;
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(AttackAgent) == 16);

// ---------------------------------------------------------------- site trees
// AI::SiteTree (ai_site_tree.cpp): an MSVC6 std::_Tree instance
// (multiset/multimap) of 6-byte site values ordered by their first byte;
// the CEvaLand area records hold 38 of them (node+0x4d4..+0x734, stride
// 0x10). All instances share the nil node g_aiSiteTreeNil (0x7e0570),
// created on first use and freed with the last tree (g_aiSiteTreeNilRefs).
struct SiteValue {
    std::uint8_t key;   // +0 the order (probably a rating)
    std::uint8_t pad;   // +1 copied along (dword + word copies), never read
    std::uint16_t x;    // +2 (probably)
    std::uint16_t y;    // +4
};
static_assert(sizeof(SiteValue) == 6);

struct SiteTreeNode {
    SiteTreeNode* left;    // 0x00
    SiteTreeNode* parent;  // 0x04
    SiteTreeNode* right;   // 0x08
    SiteValue value;       // 0x0c
    std::uint16_t unk12;   // 0x12 never written (heap leftovers)
    std::uint32_t color;   // 0x14 kTreeRed / kTreeBlack
};
static_assert(sizeof(void*) != 4 || offsetof(SiteTreeNode, value) == 0x0c);
static_assert(sizeof(void*) != 4 || offsetof(SiteTreeNode, color) == 0x14);
static_assert(sizeof(void*) != 4 || sizeof(SiteTreeNode) == 0x18);

constexpr std::uint32_t kTreeRed = 0;    // MSVC6 _Redbl
constexpr std::uint32_t kTreeBlack = 1;

// The head node: parent = root, left = leftmost, right = rightmost (the
// head itself in an empty tree).
struct SiteTree {
    std::uint8_t allocator;   // 0x00 empty allocator object (copied, never read)
    std::uint8_t comparator;  // 0x01 empty std::less<uint8_t> (copied, never read)
    std::uint16_t unk02;
    SiteTreeNode* head;       // 0x04
    std::uint8_t multi;       // 0x08 _Multi: 1 = equal keys allowed (the site trees)
    std::uint8_t unk09[3];
    std::uint32_t size;       // 0x0c

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ai::SiteTree* Construct(const std::uint8_t* pred, const std::uint8_t* alloc);
    void Copy(const s3re::game::ai::SiteTree* other);
    s3re::game::ai::SiteTree* CopyConstruct(const s3re::game::ai::SiteTree* other);
    s3re::game::ai::SiteTreeNode* CopySubtree(s3re::game::ai::SiteTreeNode* node, s3re::game::ai::SiteTreeNode* parent);
    void Destruct();
    s3re::game::ai::SiteTreeNode** EraseIterator(s3re::game::ai::SiteTreeNode** out, s3re::game::ai::SiteTreeNode* where);
    void EraseSubtree(s3re::game::ai::SiteTreeNode* node);
    void Init();
    s3re::game::ai::SiteTreeNode** begin(s3re::game::ai::SiteTreeNode** out);
    s3re::game::ai::SiteTreeNode** clear();
    s3re::game::ai::SiteTreeNode** erase(s3re::game::ai::SiteTreeNode** out, s3re::game::ai::SiteTreeNode* where);
    s3re::game::ai::SiteTreeNode** erase_range(s3re::game::ai::SiteTreeNode** out, s3re::game::ai::SiteTreeNode* first, s3re::game::ai::SiteTreeNode* last);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(SiteTree, head) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(SiteTree, multi) == 0x08);
static_assert(sizeof(void*) != 4 || sizeof(SiteTree) == 0x10);

// SiteTree::insert's result (std::pair<iterator, bool>): bytes 5..7 are
// padding the original leaves as stack leftovers.
struct SiteTreeInsertResult {
    SiteTreeNode* where;    // 0x0
    std::uint8_t inserted;  // 0x4
    std::uint8_t pad[3];
};
static_assert(sizeof(void*) != 4 || sizeof(SiteTreeInsertResult) == 8);

// ---------------------------------------------------------------- area records
struct AiCandidate {
    std::uint16_t score;  // +0
    std::uint16_t a;      // +2 (probably x)
    std::uint16_t b;      // +4 (probably y)
};
static_assert(sizeof(AiCandidate) == 6);

// CEvaLand::Area (ai_area_records.cpp): the 0x73c-byte value of a node of
// CEvaLand::lists[player], one per economy area the computer player owns
// (AddArea 0x555260 / RemoveArea 0x558e80); the node is AiAreaNode below.
// The copy constructor 0x55a440 copies the fields below (the padding bytes
// +0x02, +0x15..+0x17, +0x3e7 are not copied) and copy-constructs the 39
// site trees; the type -> tree pointers are copied as they are (they still
// point at the source record's trees; AddArea 0x555260 resets them in the
// new node at once, see kSiteTreeOfType).
struct AiArea {
    std::uint16_t area;                                  // 0x000 the node's key: the economy area (AI::FindNode 0x573be0, 0x572420)
    std::uint16_t unk002;
    std::uint32_t basic_economy;                         // 0x004 1 once a sawmill, woodcutter, small tower and the race's basics (stonecutter, forester) stand (AI::CheckBasicEconomy 0x5720c0)
    // G: the economy lacks wood / stone; 0x551a70 then only starts a
    // woodcutter, sawmill, forester (wood) / a stonecutter (stone) or a
    // small tower.
    std::uint32_t short_of_wood;                         // 0x008
    std::uint32_t short_of_stone;                        // 0x00c
    std::uint32_t force_production;                      // 0x010 set by COMP_ForceProduction 0x572fc0, read by AI::IsForceProduction 0x572fa0
    // 0x014 the population stage the weapon shares were last set for
    // (T_ECONOMY_AGENT::AdjustSoldierShares 0x56a840; 0xff = not yet, from
    // AddArea).
    std::uint8_t share_stage;
    std::uint8_t unk015[3];
    // 0x018 +1 per computer-player step (0x550f80 step 9); above 4200 the
    // expand agent's MakeBuildOrders 0x56cd90 looks around in all six
    // directions ("LANGE NICHT MEHR AUSGEDEHNT", G: steps since the last
    // expansion; reset to 0 by ProcessPendingEvents 0x554980 when a small
    // tower site is placed).
    std::uint32_t steps_since_expansion;
    std::uint16_t sites;                                 // 0x01c construction sites in the area (AddArea; +1 on a new site)
    // Indexes 0..56 are building types: best[type].score is the build
    // priority that 0x551b10 raises by g_aiBuildPrioritySteps[type] up to
    // g_aiBuildPriorityCaps[type] (only while non-zero); candidate_values
    // are per-type countdowns (0x550f80 lowers 57 of them by one per step
    // in every node of the list). best[57 + type] is the candidate taken
    // for building (0x58ecb0 moves best[type] there and clears it; the
    // T_ECONOMY_AGENT's toolsmith condition 0x569160 waits while one is
    // there).
    AiCandidate best[114];                               // 0x01e
    std::uint16_t candidate_values[kBuildingTypeCount];  // 0x2ca (0x56a1a0 skips a type while non-zero)
    std::uint16_t building_counts[kBuildingTypeCount];   // 0x33c per type; filled by 0x572420, copied by 0x567910
    std::uint8_t type_blocked[kBuildingTypeCount];       // 0x3ae per type; non-zero: 0x56a1a0 skips the type (cleared by 0x565630, 0x573890)
    std::uint8_t unk3e7;
    SiteTree* site_tree_of_type[kBuildingTypeCount];     // 0x3e8 per building type: one of site_trees (shared by types)
    SiteTree site_trees[39];                             // 0x4cc
};
static_assert(offsetof(AiArea, basic_economy) == 0x4);
static_assert(offsetof(AiArea, force_production) == 0x10);
static_assert(offsetof(AiArea, steps_since_expansion) == 0x18);
static_assert(offsetof(AiArea, best) == 0x1e);
static_assert(offsetof(AiArea, candidate_values) == 0x2ca);
static_assert(offsetof(AiArea, building_counts) == 0x33c);
static_assert(offsetof(AiArea, type_blocked) == 0x3ae);
static_assert(offsetof(AiArea, site_tree_of_type) == 0x3e8);
static_assert(sizeof(void*) != 4 || offsetof(AiArea, site_trees) == 0x4cc);
static_assert(sizeof(void*) != 4 || sizeof(AiArea) == 0x73c);

// The site tree of each building type (AiArea::site_trees index; AddArea
// 0x555260 points site_tree_of_type[type] at it, -1: left as it was): the
// military buildings (small / large tower, castle) and type 0 have none;
// trees 5, 31, 33, 34, 35, 36 are shared by the races' variants
// (re/computer_players.md "The area site lists").
inline constexpr std::int8_t kSiteTreeOfType[kBuildingTypeCount] = {
    -1, 23, 0,  1,  13, 14, 21, 3,  4,  2,  12, 9,  10, 11, 24, -1, -1, 16, -1, 22,
    17, 19, 31, 18, 15, 7,  36, 36, 36, 5,  8,  35, 25, 26, 27, 28, 29, 6,  31, 30,
    32, 34, 33, 34, 33, 34, 33, 35, 35, 20, 35, 37, 31, 38, 33, 34, 5};

// The fishery's tree: the fishery condition 0x5693c0 asks whether it is empty.
constexpr std::size_t kFishSiteTree = kSiteTreeOfType[Value(BuildingType::Fishery)];
static_assert(kFishSiteTree == 7);

// A node of CEvaLand::lists[player] (0x744 bytes; MSVC6 std::list node).
struct AiAreaNode {
    AiAreaNode* next;  // 0x0
    AiAreaNode* prev;  // 0x4
    AiArea value;      // 0x8
};
static_assert(sizeof(void*) != 4 || sizeof(AiAreaNode) == 0x744);

// CCentrumCheckAgent's counters (0x28 bytes; the constructor 0x560dd0 sets
// +8 to 140 and clears the rest).
#pragma pack(push, 1)
struct CentrumCheckAgent : BlackBoardAgent {  // kind 10, vtable 0x65a5c0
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
static_assert(sizeof(void*) != 4 || offsetof(CentrumCheckAgent, forester_steps) == 0x12);
static_assert(sizeof(void*) != 4 || sizeof(CentrumCheckAgent) == 0x28);

}  // namespace s3re::game::ai

#include "game/ai/ai_site_tree_methods.h"
#include "game/ai/ai_wrapped_pos_methods.h"
#include "game/ai/ai_land_evaluation_methods.h"
#include "game/ai/ai_group_orders_methods.h"
#include "game/ai/ai_command_sender_methods.h"
#include "game/ai/computer_player_methods.h"
#include "game/ai/black_board_note_methods.h"
#include "game/ai/house_ground_request_note_methods.h"
#include "game/ai/economy_agent_methods.h"
