// A computer player's construction (the unnamed source file before
// Rainer\Cevaland.cpp; re/computer_players.md "Construction").
//
//   0x00550900 CComputerPlayer::CComputerPlayer(world, message queue,
//              player, first) thiscall, ret 0x10: Win32::CObject's
//              constructor 0x610320; world, message_queue, player from the
//              arguments, steps, promotions, setup_index, land_evaluation,
//              data 0; vtable 0x65a530; the first byte non-zero:
//              InitAiGlobals 0x551b80; g_aiMilitaryResetRequest (0x7e3410)
//              takes that byte if it is 0; then Init 0x550a30. EAX = this.
//              (The original's SEH frame destroys the CObject base if Init
//              throws, as the C++ constructor's does.)
//   0x00550a30 CComputerPlayer::Init() thiscall: the step counters 0 and
//              the player number word (+0x272, also clearing +0x273);
//              SetCurrentPlayer 0x551a30; handlers and the four note lists
//              0xffff, counts and cursor 0, notes and agents 0; one agent
//              per kind of g_aiAgentKinds (0x7312b0, ends at 0xffff;
//              AI::CreateAgent 0x56f6d0 gets the kind in CX, the upper half
//              is the register's leftover: the table's second word, then
//              `this`'s; AddAgent 0x551400); land_evaluation = CEvaLand::Acquire
//              0x553d30; for every area 0..area_high_water the player owns
//              (Area::player compared with the whole player dword): AddArea
//              0x555260 (area, player's low word), SendToolSetting10
//              (value 1), the race's transport orders
//              (SendChangeTransportOrder 0x58ebc0: (3, 3), then Romans,
//              Asians, Amazons (2, 3), (1, 3); Egyptians (1, 3), (2, 3)) and
//              area conditions (SendSetAreaCondition 0x58ea30: Egyptians
//              (25, 8), Asians (5, 8), (6, 8)), then for every race
//              (2, 8); once per game (g_aiMarkBuildingTypesPending == 1)
//              MarkBuildingTypesInLandGrid 0x5723a0 and the flag 0; area =
//              0xffffffff. EAX: left over.

#include "game/framework/thread_layout.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/virtual_class.h"
#include "msvc6/leftover_register.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <new>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CComputerPlayer_Destroy(s3re::game::ai::ComputerPlayer* self, void* edx);  // ai/ai_computer_player.cpp
void __fastcall AI_SendToolSetting10(const void* player, const void* area, const void* value);  // ai/ai_commands.cpp
void __fastcall AI_SendChangeTransportOrder(const void* player, const void* area, const void* good, const void* op);  // ai/ai_commands.cpp
void __fastcall AI_SendSetAreaCondition(const void* player, const void* area, const void* kind, const void* value);  // ai/ai_commands.cpp
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);  // framework/win32_classes.cpp
void __fastcall AI_SetCurrentPlayer(ai::ComputerPlayer* player);  // ai/ai_helpers.cpp
ai::BlackBoardAgent* __fastcall AI_CreateAgent(std::uint32_t kind);  // ai/ai_agent_factory.cpp
ai::AiLandEvaluation* __cdecl AI_CEvaLand_Acquire();  // ai/ai_area_records.cpp
std::uint32_t __cdecl AI_MarkBuildingTypesInLandGrid();  // ai/ai_evaland_cells.cpp

namespace {

constexpr std::uintptr_t kSetCurrentPlayer = 0x00551a30;       // AI::SetCurrentPlayer (fastcall)
constexpr std::uintptr_t kCreateAgent = 0x0056f6d0;            // AI::CreateAgent (fastcall)
constexpr std::uintptr_t kAcquire = 0x00553d30;                // CEvaLand::Acquire (cdecl)
constexpr std::uintptr_t kToolSetting10 = 0x0058eb40;          // AI::SendToolSetting10 (fastcall)
constexpr std::uintptr_t kChangeTransportOrder = 0x0058ebc0;   // AI::SendChangeTransportOrder (fastcall)
constexpr std::uintptr_t kSetAreaCondition = 0x0058ea30;       // AI::SendSetAreaCondition (fastcall)
constexpr std::uintptr_t kMarkBuildingTypes = 0x005723a0;      // AI::MarkBuildingTypesInLandGrid (cdecl)

constexpr std::uint16_t kEndOfKinds = 0xffff;
constexpr std::uint32_t kNoArea = 0xffffffff;

void SendToolSetting(std::uint8_t player, const std::uint32_t* area, std::uint8_t value) {
    S3RE_CALL(kToolSetting10, AI_SendToolSetting10)(&player, area, &value);
}

void SendTransportOrder(std::uint8_t player, const std::uint32_t* area, std::uint8_t first, std::uint8_t second) {
    S3RE_CALL(kChangeTransportOrder, AI_SendChangeTransportOrder)(&player, area, &first, &second);
}

void SendAreaCondition(std::uint8_t player, const std::uint32_t* area, std::uint8_t kind, std::uint8_t value) {
    S3RE_CALL(kSetAreaCondition, AI_SendSetAreaCondition)(&player, area, &kind, &value);
}

// 0x550b77..0x550ecb: the records and starting settings of an area the
// player owns.
void StartArea(ComputerPlayer& self, std::uint32_t area) {
    self.land_evaluation->AddArea(area, self.player & 0xffff);
    const auto player = static_cast<std::uint8_t>(self.player);
    SendToolSetting(player, &area, 1);
    const std::int32_t race = Value(g_aiWorld.get()->players[self.player].race);
    switch (race) {
    case Value(Race::Roman):
    case Value(Race::Amazon):
        SendTransportOrder(player, &area, 3, 3);
        SendTransportOrder(player, &area, 2, 3);
        SendTransportOrder(player, &area, 1, 3);
        break;
    case Value(Race::Egyptian):
        SendTransportOrder(player, &area, 3, 3);
        SendTransportOrder(player, &area, 1, 3);
        SendTransportOrder(player, &area, 2, 3);
        SendAreaCondition(player, &area, 25, 8);
        break;
    case Value(Race::Asian):
        SendTransportOrder(player, &area, 3, 3);
        SendTransportOrder(player, &area, 2, 3);
        SendTransportOrder(player, &area, 1, 3);
        SendAreaCondition(player, &area, 5, 8);
        SendAreaCondition(player, &area, 6, 8);
        break;
    default:
        break;
    }
    SendAreaCondition(player, &area, 2, 8);
}

}  // namespace

ComputerPlayer* __fastcall CComputerPlayer_Construct(ComputerPlayer* self, void* edx, s3re::game::CGameData* world,
                                                     s3re::game::MessageQueue* queue, std::uint32_t player, std::uint32_t first);
void __fastcall CComputerPlayer_Init(ComputerPlayer* self, void* edx);

using ComputerPlayerConstructFn = decltype(&CComputerPlayer_Construct);
S3RE_HOOK(0x00550900, CComputerPlayer_Construct, ComputerPlayerConstructFn, Original_CComputerPlayer_Construct,
          CComputerPlayer_Construct);
using ComputerPlayerInitFn = decltype(&CComputerPlayer_Init);
S3RE_HOOK(0x00550a30, CComputerPlayer_Init, ComputerPlayerInitFn, Original_CComputerPlayer_Init,
          CComputerPlayer_Init);

ai::ComputerPlayer::ComputerPlayer(s3re::game::CGameData* gameData, MessageQueue* queue, std::uint32_t number,
                                   std::uint32_t first) {
    S3RE_ORIGINAL_VTABLE(this, kCComputerPlayer);
    world = gameData;
    message_queue = queue;
    steps = 0;
    promotions = 0;
    player = number;
    setup_index = 0;
    land_evaluation = nullptr;
    data = nullptr;
    const auto firstByte = static_cast<std::uint8_t>(first);
    if (firstByte != 0) {
        InitAiGlobals();
    }
    if (g_aiMilitaryResetRequest == 0) {
        g_aiMilitaryResetRequest = firstByte;
    }
    Init();
}

// Purpose: Makes a computer player at the start of a game (or when a human
// player drops out of a network game).
ComputerPlayer* __fastcall CComputerPlayer_Construct(ComputerPlayer* self, void* /*edx*/, s3re::game::CGameData* world,
                                                     s3re::game::MessageQueue* queue, std::uint32_t player, std::uint32_t first) {
    return ::new (self) ComputerPlayer(world, queue, player, first);
}

// Purpose: Sets a computer player up: empty blackboard, its agents, the
// shared land evaluation with a record per economy area it owns, and the
// starting transport and production settings of those areas.
void __fastcall CComputerPlayer_Init(ComputerPlayer* self, void* /*edx*/) {
    const auto playerWord = static_cast<std::uint16_t>(self->player);
    self->timer274 = 0;
    // A word store: the player number and the byte after it.
    self->player_number = static_cast<std::uint8_t>(playerWord);
    self->unk273 = static_cast<std::uint8_t>(playerWord >> 8);
    self->unk276 = 0;
    self->timer278 = 0;
    self->unk27a = 0;
    self->timer27c = 0;
    S3RE_CALL(kSetCurrentPlayer, AI_SetCurrentPlayer)(self);
    std::fill(std::begin(self->handlers), std::end(self->handlers), kNoAgent);
    std::fill(std::begin(self->notes), std::end(self->notes), nullptr);
    std::fill(std::begin(self->agents), std::end(self->agents), nullptr);
    std::fill(std::begin(self->root_notes), std::end(self->root_notes), kNoNote);
    self->root_note_count = 0;
    std::fill(std::begin(self->pending_notes), std::end(self->pending_notes), kNoNote);
    self->pending_note_count = 0;
    std::fill(std::begin(self->active_notes), std::end(self->active_notes), kNoNote);
    self->active_note_count = 0;
    self->active_cursor = 0;
    std::fill(std::begin(self->doomed_notes), std::end(self->doomed_notes), kNoNote);
    self->doomed_note_count = 0;

    // 0x550b01: the agents. CX holds the kind; the register's upper half is
    // the table's second word after the first (dword) read, then `this`'s
    // (ECX was reloaded with it for AddAgent).
    std::uint32_t upper = static_cast<std::uint32_t>(g_aiAgentKinds[1]) << 16;
    for (std::uint32_t k = 0; g_aiAgentKinds[k] != kEndOfKinds; k = (k + 1) & 0xffff) {
        ai::BlackBoardAgent* const agent = S3RE_CALL(kCreateAgent, AI_CreateAgent)(upper | g_aiAgentKinds[k]);
        upper = msvc6::WordOverLeftover(self, 0);
        self->AddAgent(agent);
    }
    self->land_evaluation = static_cast<ai::AiLandEvaluation*>(S3RE_CALL(kAcquire, AI_CEvaLand_Acquire)());

    // 0x550b3e: the player's areas (the high-water mark re-read each time;
    // none at all for 0xffffffff).
    for (std::uint32_t area = 0; g_aiWorld.get()->area_high_water != kNoArea &&
                                 area < g_aiWorld.get()->area_high_water + 1;
         ++area) {
        if (g_aiWorld.get()->areas[area].player == self->player) {
            StartArea(*self, area);
        }
    }
    if (g_aiMarkBuildingTypesPending == 1) {
        S3RE_CALL(kMarkBuildingTypes, AI_MarkBuildingTypesInLandGrid)();
        g_aiMarkBuildingTypesPending = 0;
    }
    self->area = kNoArea;
}

}  // namespace s3re::game
