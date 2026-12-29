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
//                                   add is ComputerPlayer::DoomNote 0x551910, ai_helpers.cpp)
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
#include "registration.h"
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
void AI_SetCurrentPlayer(ai::ComputerPlayer* player);
std::uint32_t AI_WordListInsert(std::uint32_t value, std::uint16_t* list, std::uint32_t count);
std::uint32_t AI_WordListRemove(std::uint32_t value, std::uint16_t* list, std::uint32_t count);

using namespace ai;

// Package A3: the note tree, the agents, destruction.

// ai_evaland.cpp, win32_classes.cpp
std::uint32_t AI_CEvaLand_Release();

// Our replacements called here.
std::uint32_t AI_CountSitesInArea(const std::uint8_t* player, const std::uint16_t* area);  // ai/ai_map_queries.cpp
void AI_TakeBestCandidate(std::uint32_t typeArg);  // ai/ai_map_queries.cpp

namespace {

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

S3RE_METHOD(0x005517f0, ai::ComputerPlayer::AddRootNote);

// Purpose: Records an note without a parent as one of the computer
// player's root notes (its top-level goals, probably).
void ai::ComputerPlayer::AddRootNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    AddToList(id, player->root_notes, kRootNoteSlots, player->root_note_count);
}

S3RE_METHOD(0x00551820, ai::ComputerPlayer::RemoveRootNote);

// Purpose: Forgets a root note (when it is deleted, 0x551330).
void ai::ComputerPlayer::RemoveRootNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    RemoveFromList(id, player->root_notes, kRootNoteSlots, player->root_note_count);
}

S3RE_METHOD(0x00551850, ai::ComputerPlayer::AddPendingNote);

// Purpose: Queues a new note (note) for its handler, which 0x5514c0 calls
// on the next step.
std::uint32_t ai::ComputerPlayer::AddPendingNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    return AddToList(id, player->pending_notes, kPendingNoteSlots, player->pending_note_count);
}

S3RE_METHOD(0x00551880, ai::ComputerPlayer::RemovePendingNote);

// Purpose: Takes a note off the queue of new notes (handled or deleted).
void ai::ComputerPlayer::RemovePendingNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    RemoveFromList(id, player->pending_notes, kPendingNoteSlots, player->pending_note_count);
}

S3RE_METHOD(0x005518b0, ai::ComputerPlayer::AddActiveNote);

// Purpose: Adds an note to the computer player's active notes.
void ai::ComputerPlayer::AddActiveNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    AddToList(id, player->active_notes, kActiveNoteSlots, player->active_note_count);
}

S3RE_METHOD(0x005518e0, ai::ComputerPlayer::RemoveActiveNote);

// Purpose: Removes an note from the active notes.
void ai::ComputerPlayer::RemoveActiveNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    RemoveFromList(id, player->active_notes, kActiveNoteSlots, player->active_note_count);
}

S3RE_METHOD(0x00551940, ai::ComputerPlayer::RemoveDoomedNote);

// Purpose: Removes an id from the computer player's fourth id list (the one
// ComputerPlayer::DoomNote fills; its meaning is not known yet).
void ai::ComputerPlayer::RemoveDoomedNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    RemoveFromList(id, player->doomed_notes, kDoomedNoteSlots, player->doomed_note_count);
}

// ---------------------------------------------------------------- activation

S3RE_METHOD(0x005515e0, ai::ComputerPlayer::ActivateNote);

// Purpose: Makes an note active: listed among the active notes and
// marked with the active flag.
std::uint32_t ai::ComputerPlayer::ActivateNote(std::uint32_t id) {
    AI_SetCurrentPlayer(this);
    AddActiveNote(id);
    BlackBoardNote* note = notes[id & 0xffff];
    return note->SetFlags(kNoteActive);
}

S3RE_METHOD(0x005515c0, ai::ComputerPlayer::ActivateNoteOf);

// Purpose: ActivateNote for an note given by pointer.
std::uint32_t ai::ComputerPlayer::ActivateNoteOf(s3re::game::ai::BlackBoardNote* note) {
    return ActivateNote(note->id);
}

S3RE_METHOD(0x00551630, ai::ComputerPlayer::DeactivateNote);

// Purpose: Makes an active note inactive again (nothing happens to an
// inactive one).
void ai::ComputerPlayer::DeactivateNote(std::uint32_t id) {
    BlackBoardNote* note = notes[id & 0xffff];
    if (note->HasFlags(kNoteActive) == 0) {
        return;
    }
    RemoveActiveNote(id);
    note->ClearFlags(kNoteActive);
}

S3RE_METHOD(0x00551610, ai::ComputerPlayer::DeactivateNoteOf);

// Purpose: DeactivateNote for an note given by pointer.
void ai::ComputerPlayer::DeactivateNoteOf(s3re::game::ai::BlackBoardNote* note) {
    DeactivateNote(note->id);
}

// ---------------------------------------------------------------- build priorities

S3RE_METHOD(0x00551b10, ai::ComputerPlayer::RaiseBuildPriorities);

// Purpose: Lets every wanted building type become more urgent over time:
// each non-zero build priority grows by its type's step until it nears the
// type's cap (called at the end of 0x550f80 once its last counter wraps).
void ai::ComputerPlayer::RaiseBuildPriorities() {
    for (std::uint32_t type = 0; type < kBuildingTypeCount; ++type) {
        // 0x551b1d: the node pointer is read again for every type.
        auto* data = this->data;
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

S3RE_METHOD(0x00582400, ai::BlackBoardNote::ResetLinks);

// Purpose: Clears an note's flags and type and unlinks it (no id, parent,
// sibling or children yet); part of setting up a new note.
void ai::BlackBoardNote::ResetLinks() {
    BlackBoardNote* note = this;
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

S3RE_METHOD(0x005823e0, ai::BlackBoardNote::Init);

// Purpose: Sets up a new note of a given type (called by the derived
// notes' constructors).
void ai::BlackBoardNote::Init(std::uint32_t type) {
    ResetLinks();
    this->type = static_cast<std::uint16_t>(type);
}

S3RE_METHOD(0x00582430, ai::BlackBoardNote::MarkDispatched);

// Purpose: Marks a note as handed to its handler (0x551510).
void ai::BlackBoardNote::MarkDispatched() {
    SetFlags(kNoteDispatched);
}

S3RE_METHOD(0x00582440, ai::BlackBoardNote::SetFlags);

// Purpose: Sets flag bits of an note.
std::uint32_t ai::BlackBoardNote::SetFlags(std::uint32_t bits) {
    const auto low = static_cast<std::uint16_t>(bits);
    flags |= low;
    return low;  // AX; the original keeps the caller's upper half of EAX
}

S3RE_METHOD(0x00582450, ai::BlackBoardNote::ClearFlags);

// Purpose: Clears flag bits of an note.
std::uint32_t ai::BlackBoardNote::ClearFlags(std::uint32_t bits) {
    flags &= static_cast<std::uint16_t>(~bits);
    return ~bits;
}

S3RE_METHOD(0x00582460, ai::BlackBoardNote::HasFlags);

// Purpose: Whether all the given flag bits of an note are set.
std::uint32_t ai::BlackBoardNote::HasFlags(std::uint32_t bits) {
    const auto low = static_cast<std::uint16_t>(bits);
    return (flags & low) == low ? 1 : 0;
}

S3RE_METHOD(0x005824d0, ai::BlackBoardNote::FindChildOfType);

// Purpose: Finds a child note of a given type (e.g. whether a house
// request already has a building order; callers 0x5656e0, 0x5789b0).
s3re::game::ai::BlackBoardNote* ai::BlackBoardNote::FindChildOfType(std::uint32_t type) {
    std::uint16_t child = first_child;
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
        player->RemoveRootNote(id);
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

constexpr std::uint16_t kMaxConstructionSites = 4;  // StartBestBuilding waits while the area has this many
constexpr std::uint16_t kTopPriority = 65000;       // the search for the best type stops at it (0x551abe)
constexpr std::size_t kMaxAgentNoteTypes = 50;      // AddAgent's 0x64-byte buffer for agent slot 2

}  // namespace

S3RE_METHOD(0x00551270, ai::ComputerPlayer::AddNote);

// Purpose: Puts a new note (a request) on the computer player's
// blackboard: gives it the first free id, hangs it below its parent note
// (as the first child) or makes it a root note, remembers which agent asked
// for it and queues it for its handler (DispatchPendingNotes, next step).
std::uint32_t ai::ComputerPlayer::AddNote(s3re::game::ai::BlackBoardNote* noteAddress,
                                          std::uint32_t parent, const s3re::game::ai::BlackBoardAgent* requesterAddress) {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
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
        AddRootNote(id);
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
    return AddPendingNote(id);
}

S3RE_METHOD(0x00551230, ai::ComputerPlayer::AddNoteUnder);

// Purpose: AddNote with the parent given as a note (or none): how the
// agents put their sub-requests on the blackboard (0x5654d0, 0x5787c0).
std::uint32_t ai::ComputerPlayer::AddNoteUnder(s3re::game::ai::BlackBoardNote* note,
                                               const s3re::game::ai::BlackBoardNote* parentAddress, const s3re::game::ai::BlackBoardAgent* requester) {
    const auto* parent = parentAddress;
    const std::uint32_t parentId = parent != nullptr ? parent->id : kNoNote;
    return AddNote(note, parentId, requester);
}

S3RE_METHOD(0x00551330, ai::ComputerPlayer::DeleteNote);

// Purpose: Takes a note off the blackboard together with all notes below
// it (a request that is done or given up, with its sub-requests): unlinks
// it, deletes its children first, drops it from the pending and active
// notes and destroys the object.
std::uint32_t ai::ComputerPlayer::DeleteNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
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
        DeleteNote(note->first_child);
    }
    RemovePendingNote(id);
    DeactivateNote(id);
    slot = nullptr;
    return DeleteNoteObject(note);
}

S3RE_METHOD(0x00551400, ai::ComputerPlayer::AddAgent);

// Purpose: Gives the computer player one of its agents (from its
// constructor 0x550a30, one per kind): stores it by kind and makes it the
// handler of each note type it asks for that has none yet.
void ai::ComputerPlayer::AddAgent(s3re::game::ai::BlackBoardAgent* agentAddress) {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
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

S3RE_METHOD(0x00551490, ai::ComputerPlayer::DeleteAgent);

// Purpose: Removes one of the computer player's agents and destroys it
// (Shutdown, for each agent).
void ai::ComputerPlayer::DeleteAgent(s3re::game::ai::BlackBoardAgent* agentAddress) {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    auto* agent = agentAddress;
    player->agents[agent->kind] = nullptr;  // read before the null check, as in the original (0x5514a0)
    delete agent;  // (nothing for null)
}

S3RE_METHOD(0x00551510, ai::ComputerPlayer::DispatchNote);

// Purpose: Hands a new note to the agent that handles its type (agent
// slot 3); a note that no agent handles is deleted.
void ai::ComputerPlayer::DispatchNote(s3re::game::ai::BlackBoardNote* noteAddress) {
    ComputerPlayer* player = this;
    auto* note = noteAddress;
    const std::uint16_t handler = player->handlers[note->type];
    if (handler == kNoAgent) {
        DeleteNote(note->id);
        return;
    }
    note->MarkDispatched();
    // The original loops over one handler slot per type and stops early on
    // kAgentDone (0x551576), so it is one call.
    player->agents[handler]->TakeNote(note);
}

S3RE_METHOD(0x005514c0, ai::ComputerPlayer::DispatchPendingNotes);

// Purpose: Hands every note queued since the last step to its handler
// (UpdateBlackboard, once per computer-player step).
void ai::ComputerPlayer::DispatchPendingNotes() {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    while (player->pending_notes[0] != kNoNote) {
        const std::uint16_t id = player->pending_notes[0];
        DispatchNote(player->notes[id]);
        RemovePendingNote(id);
    }
}

S3RE_METHOD(0x00551590, ai::ComputerPlayer::RunAgents);

// Purpose: Lets each agent do its own work if it wants to (agent slots 7
// and 8), once per computer-player step.
void ai::ComputerPlayer::RunAgents() {
    for (BlackBoardAgent* agent : agents) {
        if (agent != nullptr && agent->WantsToRun() != 0) {
            agent->Run();
        }
    }
}

S3RE_METHOD(0x005516e0, ai::ComputerPlayer::WorkOnNote);

// Purpose: Gives the handler of an active note a turn on it (agent slot 4,
// unless the agent says it is busy), then deletes the notes marked for
// deletion. A note whose type has no handler is left alone, and the
// deletions wait.
void ai::ComputerPlayer::WorkOnNote(const s3re::game::ai::BlackBoardNote* noteAddress) {
    ComputerPlayer* player = this;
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
    DeleteDoomedNotes();
}

S3RE_METHOD(0x00551670, ai::ComputerPlayer::WorkOnNextActiveNote);

// Purpose: Works on the active notes round robin, one per computer-player
// step (UpdateBlackboard).
void ai::ComputerPlayer::WorkOnNextActiveNote() {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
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
    WorkOnNote(player->notes[id]);
}

S3RE_METHOD(0x00551790, ai::ComputerPlayer::DeleteDoomedNotes);

// Purpose: Deletes the notes that were marked for deletion (ComputerPlayer::DoomNote,
// e.g. by the agents' slot 3 through 0x551760) since the last time.
void ai::ComputerPlayer::DeleteDoomedNotes() {
    ComputerPlayer* player = this;
    while (player->doomed_notes[0] != kNoNote) {
        const std::uint16_t id = player->doomed_notes[0];
        RemoveDoomedNote(id);
        DeleteNote(id);
    }
}

S3RE_METHOD(0x005517d0, ai::ComputerPlayer::UpdateBlackboard);

// Purpose: The blackboard's part of a computer-player step (0x550f80):
// the agents' own work, then the new notes to their handlers, then one
// active note.
void ai::ComputerPlayer::UpdateBlackboard() {
    RunAgents();
    DispatchPendingNotes();
    WorkOnNextActiveNote();
}

// ---------------------------------------------------------------- destruction

S3RE_METHOD(0x00550f30, ai::ComputerPlayer::Shutdown);

// Purpose: Clears a computer player away (from its destructor): deletes
// every note tree and every agent and lets go of the shared land
// evaluation.
void ai::ComputerPlayer::Shutdown() {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    while (player->root_notes[0] != kNoNote) {
        DeleteNote(player->root_notes[0]);
    }
    for (BlackBoardAgent* agent : player->agents) {
        if (agent != nullptr) {
            DeleteAgent(agent);
        }
    }
    AI_CEvaLand_Release();  // a tail call in the original
}

S3RE_METHOD(0x005509d0, ai::ComputerPlayer::Destroy);

ai::ComputerPlayer::~ComputerPlayer() noexcept(false) {
    world = nullptr;
    message_queue = nullptr;
    this->Shutdown();
}

// Purpose: CComputerPlayer's destructor (a computer player leaves the
// game, or the game ends).
void ai::ComputerPlayer::Destroy() {
    this->ComputerPlayer::~ComputerPlayer();
}

S3RE_METHOD(0x005509b0, ai::ComputerPlayer::DeletingDestroy);

// Purpose: The compiler-generated "delete this computer player" entry of
// its vtable: destroys it and frees it if asked to.
ai::ComputerPlayer* ai::ComputerPlayer::DeletingDestroy(std::uint32_t flags) {
    Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(this);  // the game's operator delete
    }
    return this;
}

// ---------------------------------------------------------------- building

S3RE_METHOD(0x00551a70, ai::ComputerPlayer::StartBestBuilding);

// Purpose: While the current area has fewer than four construction sites
// of this player, hands on the building type with the highest build
// priority (0x58ecb0) to be built; when the economy lacks wood or stone,
// only a type that helps against it (or a small tower).
void ai::ComputerPlayer::StartBestBuilding() {
    const ComputerPlayer* player = this;
    const auto playerNumber = static_cast<std::uint8_t>(player->player);
    // The original's upper half of this dword is the caller's EAX; 0x59dbb0
    // compares only the low word.
    const std::uint32_t area = player->area & 0xffff;
    const auto sites = AI_CountSitesInArea(&playerNumber, ai::LowWord(area));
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
    AI_TakeBestCandidate(bestType);
}

// ---------------------------------------------------------------- note callbacks

S3RE_METHOD(0x00582480, ai::BlackBoardNote::ReportToRequester);

// Purpose: A note reports back to the agent that asked for it (its slot 9,
// with the parent note, the note, a result (0 or 100 at the callers) and a
// value), e.g. when a house request's sub-request is done.
void ai::BlackBoardNote::ReportToRequester(std::uint32_t result,
                                           std::uint32_t value) {
    BlackBoardNote* note = this;
    if (note->requester == kNoAgent) {
        return;
    }
    ComputerPlayer* player = g_aiPlayer;
    BlackBoardAgent* requester = player->agents[note->requester];
    // A root note (parent kNoNote) reads past the notes array, as the original.
    BlackBoardNote* parent = player->notes[note->parent];
    requester->NoteReported(parent, note, result, value);
}

S3RE_METHOD(0x00582510, ai::BlackBoardNote::ExecuteAtHandler);

// Purpose: Tells the agent that took a note to carry the request out (its
// slot 10): T_DO_BUILD_HOUSE_AGENT's slot 10 0x5656e0 and
// HOUSE_REQUEST_AGENT's 0x5789b0 pass it down, and the ground request
// agent's slot 10 0x576610 sends the PlaceBuilding command (0x576430). Was
// CancelAtHandler until session 50. There is no check for a note nobody took.
std::uint32_t ai::BlackBoardNote::ExecuteAtHandler() {
    ComputerPlayer* player = g_aiPlayer;
    return player->agents[handler]->Execute(this);
}

}  // namespace s3re::game
