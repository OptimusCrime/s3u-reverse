// CComputerPlayer and its blackboard notes (computer players, batch 1 of
// the AI; re/computer_players.md). The CComputerPlayer methods are in an
// unnamed source file before Rainer\Cevaland.cpp (object unit 57,
// 0x550900..0x553d30); the BLACK_BOARD_NOTE helpers sit between
// Rainer\CompHouseReq.cpp and Rainer\CompMapWorkerAgent.cpp.
//
// A computer player keeps its notes (BLACK_BOARD_NOTE and the derived
// request notes, RTTI) by id in ComputerPlayer::notes and four id lists (ai_layout.h):
// root notes, pending notes, active notes and the notes to delete
// (doomed_notes).
// The list functions are thiscall with one argument (ret 4):
//   0x5517f0 AddRootNote(id)       AI_WordListInsert(id, root_notes, 100), on success ++root_note_count
//   0x551820 RemoveRootNote(id)    AI_WordListRemove(...), on success --root_note_count
//   0x551850 AddPendingNote(id)    pending_notes (50), pending_note_count
//   0x551880 RemovePendingNote(id)
//   0x5518b0 AddActiveNote(id)     active_notes (100), active_note_count
//   0x5518e0 RemoveActiveNote(id)
//   0x551940 RemoveDoomedNote(id)  doomed_notes (50), doomed_note_count (the
//                                   add is CComputerPlayer_DoomNote 0x551910, ai_helpers.cpp)
//   EAX = the insert/remove result (1/0).
// 0x5515e0 ActivateNote(id): AI_SetCurrentPlayer(this), AddActiveNote(id),
//   then BLACK_BOARD_NOTE::SetFlags(notes[id], 4). EAX = 4 (SetFlags puts
//   4 into AX; the upper half is AddActiveNote's 0/1 result's, 0).
// 0x5515c0 ActivateNoteOf(note): ActivateNote(note->id), the id loaded
//   with `mov dx`, so the upper half of the pushed dword is the caller's
//   EDX (ours gets it as the EDX parameter; only the low word is used).
// 0x551630 DeactivateNote(id): if notes[id] has flag 4: RemoveActiveNote(id)
//   and ClearFlags(4), EAX = ~4; else EAX = 0. (Ghidra put a false function
//   start at 0x551637, inside it.)
// 0x551610 DeactivateNoteOf(note): the same with note->id (`mov dx`).
// 0x551b10 RaiseBuildPriorities(): for each building type 0..56 of the
//   current AiAreaNode (+0x778): a non-zero priority (best[type].score)
//   below cap - step (signed) grows by step (g_aiBuildPrioritySteps /
//   g_aiBuildPriorityCaps). EAX: not used (it flows into 0x550f80's return,
//   which CLogicThread::Step ignores).
//
// Package A3, the note tree and the agents (thiscall unless noted; EAX
// unused by the callers unless given):
// 0x551270 AddNote(note, parent id, requester agent) ret 0xc: first free id
//   (0..299; none: EAX = 299, nothing else happens); note->id, notes[id];
//   parent 0xffff: AddRootNote, else in front of the parent's children;
//   parent, requester = the agent's kind (or 0xffff), flags = 0; EAX =
//   AddPendingNote's result.
// 0x551230 AddNoteUnder(note, parent note or 0, agent) ret 0xc: AddNote with
//   the parent's id.
// 0x551330 DeleteNote(id) ret 4: unlinks the note (RemoveRootNote or out of
//   the parent's children), deletes the children, RemovePendingNote,
//   DeactivateNote, notes[id] = 0, slot 0 (deleting destructor, 1). EAX: the
//   destructor's, or id & 0xffff for a free id.
// 0x551400 AddAgent(agent) ret 4: agents[kind] = agent; slot 2 writes the
//   note types it handles (AX = count); each type without a handler gets it.
// 0x551490 DeleteAgent(agent) ret 4: agents[kind] = 0, slot 0 (1).
// 0x551510 DispatchNote(note) ret 4: no handler for its type: DeleteNote;
//   else MarkDispatched and the handler's slot 3 (note).
// 0x5514c0 DispatchPendingNotes(): DispatchNote for each pending note.
// 0x551590 RunAgents(): each agent's slot 8 if its slot 7 says so.
// 0x5516e0 WorkOnNote(note) ret 4: handler's slot 4 unless its slot 5 says
//   busy, then DeleteDoomedNotes (not for a type without handler).
// 0x551670 WorkOnNextActiveNote(): the next active note (active_cursor).
// 0x551790 DeleteDoomedNotes(): DeleteNote for each doomed note.
// 0x5517d0 UpdateBlackboard(): RunAgents, DispatchPendingNotes,
//   WorkOnNextActiveNote.
// 0x550f30 Shutdown(): deletes the root notes and the agents, then
//   CEvaLand::Release (tail call).
// 0x5509d0 ~CComputerPlayer, 0x5509b0 its scalar deleting destructor.
// 0x551a70 StartBestBuilding(): see there (0x550f80 step 7).
// 0x582480 BLACK_BOARD_NOTE::ReportToRequester(result, value) ret 8 and
//   0x582510 ExecuteAtHandler(): the note callbacks (agent slots 9 and 10).
// Agent slots: ai_layout.h agent_slot. Reimplementations call ours
// directly; the tests run the original side entirely as original code
// (ScopedJump to the trampolines).
//
// BLACK_BOARD_NOTE helpers (thiscall):
//   0x582400 ResetLinks(): flags, type, +0x0a, +0x0c = 0; id, parent, next
//     sibling, first child, +0x16, +0x18 = 0xffff. EAX = 0xffff.
//   0x5823e0 Init(type): ResetLinks, type = the low word. EAX = type & 0xffff.
//   0x582430 MarkDispatched(): SetFlags(1).
//   0x582440 SetFlags(bits): flags |= bits (low word). EAX: AX = bits, the
//     upper half is the caller's EAX (callers use AX; ours: 0).
//   0x582450 ClearFlags(bits): flags &= ~bits. EAX = ~bits.
//   0x582460 HasFlags(bits): (flags & bits) == bits on the low words; EAX 1/0.
//   0x5824d0 FindChildOfType(type): walks the children (first_child, then
//     next_sibling, ids into g_aiPlayer->notes) for one whose type equals
//     the low word; EAX = it, or 0.

#include "game/framework/virtuals.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

// ai_helpers.cpp
void __fastcall AI_SetCurrentPlayer(ai::ComputerPlayer* player);
std::uint32_t __stdcall AI_WordListInsert(std::uint32_t value, std::uint16_t* list, std::uint32_t count);
std::uint32_t __stdcall AI_WordListRemove(std::uint32_t value, std::uint16_t* list, std::uint32_t count);

using namespace ai;

using NoteIdFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t id);
using NoteFn = std::uint32_t(__fastcall*)(s3re::game::ai::BlackBoardNote* self, void* edx);
using NoteVoidArgFn = void(__fastcall*)(ai::ComputerPlayer* self, void* edx, std::uint32_t arg);
using AddNoteFn = std::uint32_t(__fastcall*)(ai::ComputerPlayer* self, void* edx, std::uint32_t note, std::uint32_t parent,
                                             std::uint32_t requester);
using NoteReportFn = std::uint32_t(__fastcall*)(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t result, std::uint32_t value);
using DeletingDestroyFn = void*(__fastcall*)(s3re::game::ai::ComputerPlayer* self, void* edx, std::uint32_t flags);

void __fastcall CComputerPlayer_AddRootNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
void __fastcall CComputerPlayer_RemoveRootNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall CComputerPlayer_AddPendingNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
void __fastcall CComputerPlayer_RemovePendingNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
void __fastcall CComputerPlayer_AddActiveNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
void __fastcall CComputerPlayer_RemoveActiveNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
void __fastcall CComputerPlayer_RemoveDoomedNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall CComputerPlayer_ActivateNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall CComputerPlayer_ActivateNoteOf(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note);
void __fastcall CComputerPlayer_DeactivateNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
void __fastcall CComputerPlayer_DeactivateNoteOf(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note);
void __fastcall CComputerPlayer_RaiseBuildPriorities(ai::ComputerPlayer* self, void* edx);
void __fastcall BLACK_BOARD_NOTE_ResetLinks(s3re::game::ai::BlackBoardNote* self, void* edx);
void __fastcall BLACK_BOARD_NOTE_Init(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t type);
void __fastcall BLACK_BOARD_NOTE_MarkDispatched(s3re::game::ai::BlackBoardNote* self, void* edx);
std::uint32_t __fastcall BLACK_BOARD_NOTE_SetFlags(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t bits);
std::uint32_t __fastcall BLACK_BOARD_NOTE_ClearFlags(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t bits);
std::uint32_t __fastcall BLACK_BOARD_NOTE_HasFlags(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t bits);
s3re::game::ai::BlackBoardNote* __fastcall BLACK_BOARD_NOTE_FindChildOfType(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t type);
// Package A3: the note tree, the agents, destruction.
std::uint32_t __fastcall CComputerPlayer_AddNote(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note, std::uint32_t parent,
                                                 const s3re::game::ai::BlackBoardAgent* requester);
std::uint32_t __fastcall CComputerPlayer_AddNoteUnder(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note,
                                                      const s3re::game::ai::BlackBoardNote* parent, const s3re::game::ai::BlackBoardAgent* requester);
std::uint32_t __fastcall CComputerPlayer_DeleteNote(ai::ComputerPlayer* self, void* edx, std::uint32_t id);
void __fastcall CComputerPlayer_AddAgent(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardAgent* agent);
void __fastcall CComputerPlayer_DeleteAgent(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardAgent* agent);
void __fastcall CComputerPlayer_DispatchNote(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note);
void __fastcall CComputerPlayer_DispatchPendingNotes(ai::ComputerPlayer* self, void* edx);
void __fastcall CComputerPlayer_RunAgents(ai::ComputerPlayer* self, void* edx);
void __fastcall CComputerPlayer_WorkOnNote(ai::ComputerPlayer* self, void* edx, const s3re::game::ai::BlackBoardNote* note);
void __fastcall CComputerPlayer_WorkOnNextActiveNote(ai::ComputerPlayer* self, void* edx);
void __fastcall CComputerPlayer_DeleteDoomedNotes(ai::ComputerPlayer* self, void* edx);
void __fastcall CComputerPlayer_UpdateBlackboard(ai::ComputerPlayer* self, void* edx);
void __fastcall CComputerPlayer_Shutdown(ai::ComputerPlayer* self, void* edx);
void __fastcall CComputerPlayer_Destroy(s3re::game::ai::ComputerPlayer* self, void* edx);
ai::ComputerPlayer* __fastcall CComputerPlayer_DeletingDestroy(s3re::game::ai::ComputerPlayer* self, void* edx, std::uint32_t flags);
void __fastcall CComputerPlayer_StartBestBuilding(ai::ComputerPlayer* self, void* edx);
void __fastcall BLACK_BOARD_NOTE_ReportToRequester(s3re::game::ai::BlackBoardNote* self, void* edx, std::uint32_t result,
                                                   std::uint32_t value);
std::uint32_t __fastcall BLACK_BOARD_NOTE_ExecuteAtHandler(s3re::game::ai::BlackBoardNote* self, void* edx);

// ai_evaland.cpp, win32_classes.cpp
std::uint32_t __cdecl AI_CEvaLand_Release();
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void* edx);

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_CountSitesInArea(const std::uint8_t* player, const std::uint16_t* area);  // ai/ai_map_queries.cpp
void __fastcall AI_TakeBestCandidate(std::uint32_t typeArg);  // ai/ai_map_queries.cpp

namespace {

ComputerPlayer* AsPlayer(ai::ComputerPlayer* self) { return self; }
BlackBoardNote* AsNote(ai::BlackBoardNote* self) { return self; }

// The shape of the list methods 0x5517f0..0x551940: the word list
// function, then the count follows its result.
std::uint32_t AddToList(std::uint32_t id, std::uint16_t* list, std::size_t slots, std::uint16_t& count) {
    const std::uint32_t added = AI_WordListInsert(id, list, static_cast<std::uint32_t>(slots));
    if (added != 0) {
        ++count;
    }
    return added;
}

std::uint32_t RemoveFromList(std::uint32_t id, std::uint16_t* list, std::size_t slots, std::uint16_t& count) {
    const std::uint32_t removed = AI_WordListRemove(id, list, static_cast<std::uint32_t>(slots));
    if (removed != 0) {
        --count;
    }
    return removed;
}

}  // namespace

// ---------------------------------------------------------------- id lists

S3RE_HOOK(0x005517f0, CComputerPlayer_AddRootNote,decltype(&CComputerPlayer_AddRootNote), Original_CComputerPlayer_AddRootNote,
          CComputerPlayer_AddRootNote);

// Purpose: Records an note without a parent as one of the computer
// player's root notes (its top-level goals, probably).
void __fastcall CComputerPlayer_AddRootNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    ComputerPlayer* player = self;
    AddToList(id, player->root_notes, kRootNoteSlots, player->root_note_count);
}

S3RE_HOOK(0x00551820, CComputerPlayer_RemoveRootNote,decltype(&CComputerPlayer_RemoveRootNote), Original_CComputerPlayer_RemoveRootNote,
          CComputerPlayer_RemoveRootNote);

// Purpose: Forgets a root note (when it is deleted, 0x551330).
void __fastcall CComputerPlayer_RemoveRootNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    ComputerPlayer* player = self;
    RemoveFromList(id, player->root_notes, kRootNoteSlots, player->root_note_count);
}

S3RE_HOOK(0x00551850, CComputerPlayer_AddPendingNote, decltype(&CComputerPlayer_AddPendingNote), Original_CComputerPlayer_AddPendingNote,
          CComputerPlayer_AddPendingNote);

// Purpose: Queues a new note (note) for its handler, which 0x5514c0 calls
// on the next step.
std::uint32_t __fastcall CComputerPlayer_AddPendingNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    ComputerPlayer* player = self;
    return AddToList(id, player->pending_notes, kPendingNoteSlots, player->pending_note_count);
}

S3RE_HOOK(0x00551880, CComputerPlayer_RemovePendingNote,decltype(&CComputerPlayer_RemovePendingNote), Original_CComputerPlayer_RemovePendingNote,
          CComputerPlayer_RemovePendingNote);

// Purpose: Takes a note off the queue of new notes (handled or deleted).
void __fastcall CComputerPlayer_RemovePendingNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    ComputerPlayer* player = self;
    RemoveFromList(id, player->pending_notes, kPendingNoteSlots, player->pending_note_count);
}

S3RE_HOOK(0x005518b0, CComputerPlayer_AddActiveNote,decltype(&CComputerPlayer_AddActiveNote), Original_CComputerPlayer_AddActiveNote,
          CComputerPlayer_AddActiveNote);

// Purpose: Adds an note to the computer player's active notes.
void __fastcall CComputerPlayer_AddActiveNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    ComputerPlayer* player = self;
    AddToList(id, player->active_notes, kActiveNoteSlots, player->active_note_count);
}

S3RE_HOOK(0x005518e0, CComputerPlayer_RemoveActiveNote,decltype(&CComputerPlayer_RemoveActiveNote), Original_CComputerPlayer_RemoveActiveNote,
          CComputerPlayer_RemoveActiveNote);

// Purpose: Removes an note from the active notes.
void __fastcall CComputerPlayer_RemoveActiveNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    ComputerPlayer* player = self;
    RemoveFromList(id, player->active_notes, kActiveNoteSlots, player->active_note_count);
}

S3RE_HOOK(0x00551940, CComputerPlayer_RemoveDoomedNote,decltype(&CComputerPlayer_RemoveDoomedNote), Original_CComputerPlayer_RemoveDoomedNote,
          CComputerPlayer_RemoveDoomedNote);

// Purpose: Removes an id from the computer player's fourth id list (the one
// CComputerPlayer_DoomNote fills; its meaning is not known yet).
void __fastcall CComputerPlayer_RemoveDoomedNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    ComputerPlayer* player = self;
    RemoveFromList(id, player->doomed_notes, kDoomedNoteSlots, player->doomed_note_count);
}

// ---------------------------------------------------------------- activation

S3RE_HOOK(0x005515e0, CComputerPlayer_ActivateNote, decltype(&CComputerPlayer_ActivateNote), Original_CComputerPlayer_ActivateNote,
          CComputerPlayer_ActivateNote);

// Purpose: Makes an note active: listed among the active notes and
// marked with the active flag.
std::uint32_t __fastcall CComputerPlayer_ActivateNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    AI_SetCurrentPlayer(self);
    CComputerPlayer_AddActiveNote(self, nullptr, id);
    BlackBoardNote* note = self->notes[id & 0xffff];
    return BLACK_BOARD_NOTE_SetFlags(note, nullptr, kNoteActive);
}

S3RE_HOOK(0x005515c0, CComputerPlayer_ActivateNoteOf, decltype(&CComputerPlayer_ActivateNoteOf), Original_CComputerPlayer_ActivateNoteOf,
          CComputerPlayer_ActivateNoteOf);

// Purpose: ActivateNote for an note given by pointer.
std::uint32_t __fastcall CComputerPlayer_ActivateNoteOf(ai::ComputerPlayer* self, void* /*edx*/, s3re::game::ai::BlackBoardNote* note) {
    return CComputerPlayer_ActivateNote(self, nullptr, note->id);
}

S3RE_HOOK(0x00551630, CComputerPlayer_DeactivateNote,decltype(&CComputerPlayer_DeactivateNote), Original_CComputerPlayer_DeactivateNote,
          CComputerPlayer_DeactivateNote);

// Purpose: Makes an active note inactive again (nothing happens to an
// inactive one).
void __fastcall CComputerPlayer_DeactivateNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    BlackBoardNote* note = self->notes[id & 0xffff];
    if (BLACK_BOARD_NOTE_HasFlags(note, nullptr, kNoteActive) == 0) {
        return;
    }
    CComputerPlayer_RemoveActiveNote(self, nullptr, id);
    BLACK_BOARD_NOTE_ClearFlags(note, nullptr, kNoteActive);
}

S3RE_HOOK(0x00551610, CComputerPlayer_DeactivateNoteOf,decltype(&CComputerPlayer_DeactivateNoteOf), Original_CComputerPlayer_DeactivateNoteOf,
          CComputerPlayer_DeactivateNoteOf);

// Purpose: DeactivateNote for an note given by pointer.
void __fastcall CComputerPlayer_DeactivateNoteOf(ai::ComputerPlayer* self, void* /*edx*/, s3re::game::ai::BlackBoardNote* note) {
    CComputerPlayer_DeactivateNote(self, nullptr, note->id);
}

// ---------------------------------------------------------------- build priorities

S3RE_HOOK(0x00551b10, CComputerPlayer_RaiseBuildPriorities, decltype(&CComputerPlayer_RaiseBuildPriorities),
          Original_CComputerPlayer_RaiseBuildPriorities, CComputerPlayer_RaiseBuildPriorities);

// Purpose: Lets every wanted building type become more urgent over time:
// each non-zero build priority grows by its type's step until it nears the
// type's cap (called at the end of 0x550f80 once its last counter wraps).
void __fastcall CComputerPlayer_RaiseBuildPriorities(ai::ComputerPlayer* self, void* /*edx*/) {
    for (std::uint32_t type = 0; type < kBuildingTypeCount; ++type) {
        // 0x551b1d: the node pointer is read again for every type.
        auto* data = self->data;
        const std::uint16_t priority = data->value.best[type].score;
        if (priority == 0) {
            continue;
        }
        const std::uint16_t step = g_aiBuildPrioritySteps[type];
        const std::uint16_t cap = g_aiBuildPriorityCaps[type];
        if (static_cast<std::int32_t>(priority) < static_cast<std::int32_t>(cap) - static_cast<std::int32_t>(step)) {
            data->value.best[type].score = static_cast<std::uint16_t>(priority + step);
        }
    }
}

// ---------------------------------------------------------------- BLACK_BOARD_NOTE

S3RE_HOOK(0x00582400, BLACK_BOARD_NOTE_ResetLinks,decltype(&BLACK_BOARD_NOTE_ResetLinks), Original_BLACK_BOARD_NOTE_ResetLinks,
          BLACK_BOARD_NOTE_ResetLinks);

// Purpose: Clears an note's flags and type and unlinks it (no id, parent,
// sibling or children yet); part of setting up a new note.
void __fastcall BLACK_BOARD_NOTE_ResetLinks(s3re::game::ai::BlackBoardNote* self, void* /*edx*/) {
    BlackBoardNote* note = self;
    note->flags = 0;
    note->type = 0;
    note->unk0a = 0;
    note->unk0c = 0;
    note->first_child = kNoNote;
    note->next_sibling = kNoNote;
    note->parent = kNoNote;
    note->id = kNoNote;
    note->handler = kNoAgent;
    note->requester = kNoAgent;
}

S3RE_HOOK(0x005823e0, BLACK_BOARD_NOTE_Init,decltype(&BLACK_BOARD_NOTE_Init), Original_BLACK_BOARD_NOTE_Init, BLACK_BOARD_NOTE_Init);

// Purpose: Sets up a new note of a given type (called by the derived
// notes' constructors).
void __fastcall BLACK_BOARD_NOTE_Init(s3re::game::ai::BlackBoardNote* self, void* /*edx*/, std::uint32_t type) {
    BLACK_BOARD_NOTE_ResetLinks(self, nullptr);
    self->type = static_cast<std::uint16_t>(type);
}

S3RE_HOOK(0x00582430, BLACK_BOARD_NOTE_MarkDispatched, decltype(&BLACK_BOARD_NOTE_MarkDispatched), Original_BLACK_BOARD_NOTE_MarkDispatched,
          BLACK_BOARD_NOTE_MarkDispatched);

// Purpose: Marks a note as handed to its handler (0x551510).
void __fastcall BLACK_BOARD_NOTE_MarkDispatched(s3re::game::ai::BlackBoardNote* self, void* /*edx*/) {
    BLACK_BOARD_NOTE_SetFlags(self, nullptr, kNoteDispatched);
}

S3RE_HOOK(0x00582440, BLACK_BOARD_NOTE_SetFlags, decltype(&BLACK_BOARD_NOTE_SetFlags), Original_BLACK_BOARD_NOTE_SetFlags,
          BLACK_BOARD_NOTE_SetFlags);

// Purpose: Sets flag bits of an note.
std::uint32_t __fastcall BLACK_BOARD_NOTE_SetFlags(s3re::game::ai::BlackBoardNote* self, void* /*edx*/, std::uint32_t bits) {
    const auto low = static_cast<std::uint16_t>(bits);
    self->flags |= low;
    return low;  // AX; the original keeps the caller's upper half of EAX
}

S3RE_HOOK(0x00582450, BLACK_BOARD_NOTE_ClearFlags, decltype(&BLACK_BOARD_NOTE_ClearFlags), Original_BLACK_BOARD_NOTE_ClearFlags,
          BLACK_BOARD_NOTE_ClearFlags);

// Purpose: Clears flag bits of an note.
std::uint32_t __fastcall BLACK_BOARD_NOTE_ClearFlags(s3re::game::ai::BlackBoardNote* self, void* /*edx*/, std::uint32_t bits) {
    self->flags &= static_cast<std::uint16_t>(~bits);
    return ~bits;
}

S3RE_HOOK(0x00582460, BLACK_BOARD_NOTE_HasFlags, decltype(&BLACK_BOARD_NOTE_HasFlags), Original_BLACK_BOARD_NOTE_HasFlags,
          BLACK_BOARD_NOTE_HasFlags);

// Purpose: Whether all the given flag bits of an note are set.
std::uint32_t __fastcall BLACK_BOARD_NOTE_HasFlags(s3re::game::ai::BlackBoardNote* self, void* /*edx*/, std::uint32_t bits) {
    const auto low = static_cast<std::uint16_t>(bits);
    return (self->flags & low) == low ? 1 : 0;
}

S3RE_HOOK(0x005824d0, BLACK_BOARD_NOTE_FindChildOfType, decltype(&BLACK_BOARD_NOTE_FindChildOfType), Original_BLACK_BOARD_NOTE_FindChildOfType,
          BLACK_BOARD_NOTE_FindChildOfType);

// Purpose: Finds a child note of a given type (e.g. whether a house
// request already has a building order; callers 0x5656e0, 0x5789b0).
s3re::game::ai::BlackBoardNote* __fastcall BLACK_BOARD_NOTE_FindChildOfType(s3re::game::ai::BlackBoardNote* self, void* /*edx*/, std::uint32_t type) {
    std::uint16_t child = self->first_child;
    if (child == kNoNote) {
        return 0;
    }
    ComputerPlayer* player = g_aiPlayer;
    do {
        BlackBoardNote* candidate = player->notes[child];
        if (candidate->type == static_cast<std::uint16_t>(type)) {
            return candidate;
        }
        child = candidate->next_sibling;
    } while (child != kNoNote);
    return 0;
}

// ---------------------------------------------------------------- the note tree (package A3)

namespace {

// The scalar deleting destructor of a note, with "free it".
std::uint32_t DeleteNoteObject(BlackBoardNote* note) {
    return framework::DestructorOf(note).DeletingDestructor(1);
}

// 0x551351..0x5513b6 of DeleteNote: takes a note out of its parent's
// children (a singly linked list from first_child over next_sibling), or
// out of the root notes.
void UnlinkNote(ComputerPlayer* player, const BlackBoardNote* note, std::uint32_t id) {
    if (note->parent == kNoNote) {
        CComputerPlayer_RemoveRootNote(player, nullptr, id);
        return;
    }
    const auto ownId = static_cast<std::uint16_t>(id);
    BlackBoardNote* parent = player->notes[note->parent];
    if (parent->first_child == ownId) {
        parent->first_child = note->next_sibling;
        return;
    }
    for (std::uint16_t child = parent->first_child; child != kNoNote;) {
        BlackBoardNote* sibling = player->notes[child];
        if (sibling->next_sibling == ownId) {
            sibling->next_sibling = note->next_sibling;
            return;
        }
        child = sibling->next_sibling;
    }
}

// Building types StartBestBuilding may start while the economy lacks wood /
// stone (AiArea::short_of_wood / short_of_stone; 0x551ad4..0x551afe).
bool HelpsAgainstStoneShortage(std::uint32_t type) {
    return type == Value(BuildingType::Stonecutter) || type == Value(BuildingType::SmallTower);
}

bool HelpsAgainstWoodShortage(std::uint32_t type) {
    return type == Value(BuildingType::Woodcutter) || type == Value(BuildingType::Sawmill) ||
           type == Value(BuildingType::Forester) || type == Value(BuildingType::SmallTower);
}

constexpr std::uintptr_t kCountSitesInArea = 0x0059dbb0;
constexpr std::uintptr_t kCommitCandidate = 0x0058ecb0;

constexpr std::uint16_t kMaxConstructionSites = 4;  // StartBestBuilding waits while the area has this many
constexpr std::uint16_t kTopPriority = 65000;       // the search for the best type stops at it (0x551abe)
constexpr std::size_t kMaxAgentNoteTypes = 50;      // AddAgent's 0x64-byte buffer for agent slot 2

}  // namespace

S3RE_HOOK(0x00551270, CComputerPlayer_AddNote, decltype(&CComputerPlayer_AddNote), Original_CComputerPlayer_AddNote, CComputerPlayer_AddNote);

// Purpose: Puts a new note (a request) on the computer player's
// blackboard: gives it the first free id, hangs it below its parent note
// (as the first child) or makes it a root note, remembers which agent asked
// for it and queues it for its handler (DispatchPendingNotes, next step).
std::uint32_t __fastcall CComputerPlayer_AddNote(ai::ComputerPlayer* self, void* /*edx*/, s3re::game::ai::BlackBoardNote* noteAddress,
                                                 std::uint32_t parent, const s3re::game::ai::BlackBoardAgent* requesterAddress) {
    ComputerPlayer* player = self;
    AI_SetCurrentPlayer(self);
    std::uint16_t id = 0;
    while (player->notes[id] != nullptr) {
        if (++id == kMaxNotes) {
            return kMaxNotes - 1;  // all 300 ids taken: nothing happens (EAX: the last id tried)
        }
    }
    auto* note = noteAddress;
    note->id = id;
    player->notes[id] = note;
    const auto parentId = static_cast<std::uint16_t>(parent);
    if (parentId == kNoNote) {
        CComputerPlayer_AddRootNote(self, nullptr, id);
    } else {
        // In front of the parent's other children (0x5512f2); the first
        // child keeps whatever next_sibling it had.
        BlackBoardNote* parentNote = player->notes[parentId];
        if (parentNote->first_child != kNoNote) {
            note->next_sibling = parentNote->first_child;
        }
        parentNote->first_child = id;
    }
    note->parent = parentId;
    const auto* requester = requesterAddress;
    note->requester = requester != nullptr ? requester->kind : kNoAgent;
    note->flags = 0;
    return CComputerPlayer_AddPendingNote(self, nullptr, id);
}

S3RE_HOOK(0x00551230, CComputerPlayer_AddNoteUnder, decltype(&CComputerPlayer_AddNoteUnder), Original_CComputerPlayer_AddNoteUnder,
          CComputerPlayer_AddNoteUnder);

// Purpose: AddNote with the parent given as a note (or none): how the
// agents put their sub-requests on the blackboard (0x5654d0, 0x5787c0).
std::uint32_t __fastcall CComputerPlayer_AddNoteUnder(ai::ComputerPlayer* self, void* /*edx*/, s3re::game::ai::BlackBoardNote* note,
                                                      const s3re::game::ai::BlackBoardNote* parentAddress, const s3re::game::ai::BlackBoardAgent* requester) {
    const auto* parent = parentAddress;
    const std::uint32_t parentId = parent != nullptr ? parent->id : kNoNote;
    return CComputerPlayer_AddNote(self, nullptr, note, parentId, requester);
}

S3RE_HOOK(0x00551330, CComputerPlayer_DeleteNote, decltype(&CComputerPlayer_DeleteNote), Original_CComputerPlayer_DeleteNote,
          CComputerPlayer_DeleteNote);

// Purpose: Takes a note off the blackboard together with all notes below
// it (a request that is done or given up, with its sub-requests): unlinks
// it, deletes its children first, drops it from the pending and active
// notes and destroys the object.
std::uint32_t __fastcall CComputerPlayer_DeleteNote(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    ComputerPlayer* player = self;
    AI_SetCurrentPlayer(self);
    BlackBoardNote*& slot = player->notes[id & 0xffff];
    BlackBoardNote* note = slot;
    if (note == nullptr) {
        return id & 0xffff;
    }
    UnlinkNote(player, note, id);
    // Each child unlinks itself, so first_child moves on (0x5513ba). The
    // original pushes the child id with the upper half of the previous
    // call's EAX; every callee uses only the low word.
    while (note->first_child != kNoNote) {
        CComputerPlayer_DeleteNote(self, nullptr, note->first_child);
    }
    CComputerPlayer_RemovePendingNote(self, nullptr, id);
    CComputerPlayer_DeactivateNote(self, nullptr, id);
    slot = nullptr;
    return DeleteNoteObject(note);
}

S3RE_HOOK(0x00551400, CComputerPlayer_AddAgent, decltype(&CComputerPlayer_AddAgent), Original_CComputerPlayer_AddAgent,
          CComputerPlayer_AddAgent);

// Purpose: Gives the computer player one of its agents (from its
// constructor 0x550a30, one per kind): stores it by kind and makes it the
// handler of each note type it asks for that has none yet.
void __fastcall CComputerPlayer_AddAgent(ai::ComputerPlayer* self, void* /*edx*/, s3re::game::ai::BlackBoardAgent* agentAddress) {
    ComputerPlayer* player = self;
    AI_SetCurrentPlayer(self);
    auto* agent = agentAddress;
    player->agents[agent->kind] = agent;
    // Only the first `count` entries are written by the agent (the original
    // would read its own stack beyond 50; real agents return 1 or so).
    std::uint16_t types[kMaxAgentNoteTypes];
    const std::uint16_t count = agent->GetNoteTypes(types);
    for (std::uint16_t k = 0; k < count; ++k) {
        // One handler per type (the original loops over one slot).
        std::uint16_t& handler = player->handlers[types[k]];
        if (handler == kNoAgent) {
            handler = agent->kind;
        }
    }
}

S3RE_HOOK(0x00551490, CComputerPlayer_DeleteAgent, decltype(&CComputerPlayer_DeleteAgent), Original_CComputerPlayer_DeleteAgent,
          CComputerPlayer_DeleteAgent);

// Purpose: Removes one of the computer player's agents and destroys it
// (Shutdown, for each agent).
void __fastcall CComputerPlayer_DeleteAgent(ai::ComputerPlayer* self, void* /*edx*/, s3re::game::ai::BlackBoardAgent* agentAddress) {
    ComputerPlayer* player = self;
    AI_SetCurrentPlayer(self);
    auto* agent = agentAddress;
    player->agents[agent->kind] = nullptr;  // read before the null check, as in the original (0x5514a0)
    delete agent;  // (nothing for null)
}

S3RE_HOOK(0x00551510, CComputerPlayer_DispatchNote, decltype(&CComputerPlayer_DispatchNote), Original_CComputerPlayer_DispatchNote,
          CComputerPlayer_DispatchNote);

// Purpose: Hands a new note to the agent that handles its type (agent
// slot 3); a note that no agent handles is deleted.
void __fastcall CComputerPlayer_DispatchNote(ai::ComputerPlayer* self, void* /*edx*/, s3re::game::ai::BlackBoardNote* noteAddress) {
    ComputerPlayer* player = self;
    auto* note = noteAddress;
    const std::uint16_t handler = player->handlers[note->type];
    if (handler == kNoAgent) {
        CComputerPlayer_DeleteNote(self, nullptr, note->id);
        return;
    }
    BLACK_BOARD_NOTE_MarkDispatched(note, nullptr);
    // The original loops over one handler slot per type and stops early on
    // kAgentDone (0x551576), so it is one call.
    player->agents[handler]->TakeNote(note);
}

S3RE_HOOK(0x005514c0, CComputerPlayer_DispatchPendingNotes, decltype(&CComputerPlayer_DispatchPendingNotes),
          Original_CComputerPlayer_DispatchPendingNotes, CComputerPlayer_DispatchPendingNotes);

// Purpose: Hands every note queued since the last step to its handler
// (UpdateBlackboard, once per computer-player step).
void __fastcall CComputerPlayer_DispatchPendingNotes(ai::ComputerPlayer* self, void* /*edx*/) {
    ComputerPlayer* player = self;
    AI_SetCurrentPlayer(self);
    while (player->pending_notes[0] != kNoNote) {
        const std::uint16_t id = player->pending_notes[0];
        CComputerPlayer_DispatchNote(self, nullptr, player->notes[id]);
        CComputerPlayer_RemovePendingNote(self, nullptr, id);
    }
}

S3RE_HOOK(0x00551590, CComputerPlayer_RunAgents, decltype(&CComputerPlayer_RunAgents), Original_CComputerPlayer_RunAgents,
          CComputerPlayer_RunAgents);

// Purpose: Lets each agent do its own work if it wants to (agent slots 7
// and 8), once per computer-player step.
void __fastcall CComputerPlayer_RunAgents(ai::ComputerPlayer* self, void* /*edx*/) {
    for (BlackBoardAgent* agent : self->agents) {
        if (agent != nullptr && agent->WantsToRun() != 0) {
            agent->Run();
        }
    }
}

S3RE_HOOK(0x005516e0, CComputerPlayer_WorkOnNote, decltype(&CComputerPlayer_WorkOnNote), Original_CComputerPlayer_WorkOnNote,
          CComputerPlayer_WorkOnNote);

// Purpose: Gives the handler of an active note a turn on it (agent slot 4,
// unless the agent says it is busy), then deletes the notes marked for
// deletion. A note whose type has no handler is left alone, and the
// deletions wait.
void __fastcall CComputerPlayer_WorkOnNote(ai::ComputerPlayer* self, void* /*edx*/, const s3re::game::ai::BlackBoardNote* noteAddress) {
    ComputerPlayer* player = self;
    const auto* note = noteAddress;
    if (note != nullptr) {
        const std::uint16_t handler = player->handlers[note->type];
        if (handler == kNoAgent) {
            return;
        }
        // One handler slot per type, as in DispatchNote.
        BlackBoardAgent* agent = player->agents[handler];
        if (agent->IsBusy() == 0) {
            agent->WorkOnNote(const_cast<BlackBoardNote*>(note));
        }
    }
    CComputerPlayer_DeleteDoomedNotes(self, nullptr);
}

S3RE_HOOK(0x00551670, CComputerPlayer_WorkOnNextActiveNote, decltype(&CComputerPlayer_WorkOnNextActiveNote),
          Original_CComputerPlayer_WorkOnNextActiveNote, CComputerPlayer_WorkOnNextActiveNote);

// Purpose: Works on the active notes round robin, one per computer-player
// step (UpdateBlackboard).
void __fastcall CComputerPlayer_WorkOnNextActiveNote(ai::ComputerPlayer* self, void* /*edx*/) {
    ComputerPlayer* player = self;
    AI_SetCurrentPlayer(self);
    // The cursor is not range-checked: past the 100 slots the original reads
    // on into active_note_count, active_cursor and doomed_notes (only with
    // a full list).
    const std::uint16_t* active = player->active_notes;
    if (active[player->active_cursor] == kNoNote) {
        player->active_cursor = 0;  // past the last active note: start again
    }
    const std::uint16_t cursor = player->active_cursor;
    const std::uint16_t id = active[cursor];
    if (id == kNoNote) {
        return;  // no active notes
    }
    player->active_cursor = static_cast<std::uint16_t>(cursor + 1);
    CComputerPlayer_WorkOnNote(self, nullptr, player->notes[id]);
}

S3RE_HOOK(0x00551790, CComputerPlayer_DeleteDoomedNotes, decltype(&CComputerPlayer_DeleteDoomedNotes), Original_CComputerPlayer_DeleteDoomedNotes,
          CComputerPlayer_DeleteDoomedNotes);

// Purpose: Deletes the notes that were marked for deletion (CComputerPlayer_DoomNote,
// e.g. by the agents' slot 3 through 0x551760) since the last time.
void __fastcall CComputerPlayer_DeleteDoomedNotes(ai::ComputerPlayer* self, void* /*edx*/) {
    ComputerPlayer* player = self;
    while (player->doomed_notes[0] != kNoNote) {
        const std::uint16_t id = player->doomed_notes[0];
        CComputerPlayer_RemoveDoomedNote(self, nullptr, id);
        CComputerPlayer_DeleteNote(self, nullptr, id);
    }
}

S3RE_HOOK(0x005517d0, CComputerPlayer_UpdateBlackboard, decltype(&CComputerPlayer_UpdateBlackboard), Original_CComputerPlayer_UpdateBlackboard,
          CComputerPlayer_UpdateBlackboard);

// Purpose: The blackboard's part of a computer-player step (0x550f80):
// the agents' own work, then the new notes to their handlers, then one
// active note.
void __fastcall CComputerPlayer_UpdateBlackboard(ai::ComputerPlayer* self, void* /*edx*/) {
    CComputerPlayer_RunAgents(self, nullptr);
    CComputerPlayer_DispatchPendingNotes(self, nullptr);
    CComputerPlayer_WorkOnNextActiveNote(self, nullptr);
}

// ---------------------------------------------------------------- destruction

S3RE_HOOK(0x00550f30, CComputerPlayer_Shutdown, decltype(&CComputerPlayer_Shutdown), Original_CComputerPlayer_Shutdown,
          CComputerPlayer_Shutdown);

// Purpose: Clears a computer player away (from its destructor): deletes
// every note tree and every agent and lets go of the shared land
// evaluation.
void __fastcall CComputerPlayer_Shutdown(ai::ComputerPlayer* self, void* /*edx*/) {
    ComputerPlayer* player = self;
    AI_SetCurrentPlayer(self);
    while (player->root_notes[0] != kNoNote) {
        CComputerPlayer_DeleteNote(self, nullptr, player->root_notes[0]);
    }
    for (BlackBoardAgent* agent : player->agents) {
        if (agent != nullptr) {
            CComputerPlayer_DeleteAgent(self, nullptr, agent);
        }
    }
    AI_CEvaLand_Release();  // a tail call in the original
}

using NoteVoidFn = decltype(&CComputerPlayer_Destroy);
S3RE_HOOK(0x005509d0, CComputerPlayer_Destroy, NoteVoidFn, Original_CComputerPlayer_Destroy, CComputerPlayer_Destroy);

ai::ComputerPlayer::~ComputerPlayer() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCComputerPlayer);
    world = nullptr;
    message_queue = nullptr;
    CComputerPlayer_Shutdown(this, nullptr);
}

// Purpose: CComputerPlayer's destructor (a computer player leaves the
// game, or the game ends).
void __fastcall CComputerPlayer_Destroy(ai::ComputerPlayer* self, void* /*edx*/) {
    self->ComputerPlayer::~ComputerPlayer();
}

S3RE_HOOK(0x005509b0, CComputerPlayer_DeletingDestroy, decltype(&CComputerPlayer_DeletingDestroy), Original_CComputerPlayer_DeletingDestroy,
          CComputerPlayer_DeletingDestroy);

// Purpose: The compiler-generated "delete this computer player" entry of
// its vtable: destroys it and frees it if asked to.
ai::ComputerPlayer* __fastcall CComputerPlayer_DeletingDestroy(s3re::game::ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t flags) {
    CComputerPlayer_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);  // the game's operator delete
    }
    return self;
}

// ---------------------------------------------------------------- building

S3RE_HOOK(0x00551a70, CComputerPlayer_StartBestBuilding, decltype(&CComputerPlayer_StartBestBuilding), Original_CComputerPlayer_StartBestBuilding,
          CComputerPlayer_StartBestBuilding);

// Purpose: While the current area has fewer than four construction sites
// of this player, hands on the building type with the highest build
// priority (0x58ecb0) to be built; when the economy lacks wood or stone,
// only a type that helps against it (or a small tower).
void __fastcall CComputerPlayer_StartBestBuilding(ai::ComputerPlayer* self, void* /*edx*/) {
    const ComputerPlayer* player = self;
    const auto playerNumber = static_cast<std::uint8_t>(player->player);
    // The original's upper half of this dword is the caller's EAX; 0x59dbb0
    // compares only the low word.
    const std::uint32_t area = player->area & 0xffff;
    const auto sites = S3RE_CALL(kCountSitesInArea, AI_CountSitesInArea)(&playerNumber, ai::LowWord(area));
    if (static_cast<std::uint16_t>(sites) >= kMaxConstructionSites) {
        return;
    }
    const auto* data = player->data;
    std::uint32_t bestType = kBuildingTypeCount;
    std::uint16_t bestPriority = 0;
    for (std::uint32_t type = 0; type < kBuildingTypeCount; ++type) {
        const std::uint16_t priority = data->value.best[type].score;
        if (priority > bestPriority) {  // the first of equal priorities wins
            bestPriority = priority;
            bestType = type;
        }
        if (bestPriority == kTopPriority) {
            break;
        }
    }
    if (bestType == kBuildingTypeCount) {
        return;  // no type wanted
    }
    if (data->value.short_of_stone != 0 && !HelpsAgainstStoneShortage(bestType)) {
        return;
    }
    if (data->value.short_of_wood != 0 && !HelpsAgainstWoodShortage(bestType)) {
        return;
    }
    S3RE_CALL(kCommitCandidate, AI_TakeBestCandidate)(bestType);
}

// ---------------------------------------------------------------- note callbacks

S3RE_HOOK(0x00582480, BLACK_BOARD_NOTE_ReportToRequester, decltype(&BLACK_BOARD_NOTE_ReportToRequester), Original_BLACK_BOARD_NOTE_ReportToRequester,
          BLACK_BOARD_NOTE_ReportToRequester);

// Purpose: A note reports back to the agent that asked for it (its slot 9,
// with the parent note, the note, a result (0 or 100 at the callers) and a
// value), e.g. when a house request's sub-request is done.
void __fastcall BLACK_BOARD_NOTE_ReportToRequester(s3re::game::ai::BlackBoardNote* self, void* /*edx*/, std::uint32_t result,
                                                   std::uint32_t value) {
    BlackBoardNote* note = self;
    if (note->requester == kNoAgent) {
        return;
    }
    ComputerPlayer* player = g_aiPlayer;
    BlackBoardAgent* requester = player->agents[note->requester];
    // A root note (parent kNoNote) reads past the notes array, as the original.
    BlackBoardNote* parent = player->notes[note->parent];
    requester->NoteReported(parent, note, result, value);
}

S3RE_HOOK(0x00582510, BLACK_BOARD_NOTE_ExecuteAtHandler, decltype(&BLACK_BOARD_NOTE_ExecuteAtHandler), Original_BLACK_BOARD_NOTE_ExecuteAtHandler,
          BLACK_BOARD_NOTE_ExecuteAtHandler);

// Purpose: Tells the agent that took a note to carry the request out (its
// slot 10): T_DO_BUILD_HOUSE_AGENT's slot 10 0x5656e0 and
// HOUSE_REQUEST_AGENT's 0x5789b0 pass it down, and the ground request
// agent's slot 10 0x576610 sends the PlaceBuilding command (0x576430). Was
// CancelAtHandler until session 50. There is no check for a note nobody took.
std::uint32_t __fastcall BLACK_BOARD_NOTE_ExecuteAtHandler(s3re::game::ai::BlackBoardNote* self, void* /*edx*/) {
    ComputerPlayer* player = g_aiPlayer;
    return player->agents[self->handler]->Execute(self);
}

}  // namespace s3re::game
