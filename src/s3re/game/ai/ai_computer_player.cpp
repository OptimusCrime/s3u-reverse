// A computer player and its blackboard (re/computer_players.md): notes (requests, in a tree) by id, the lists of root,
// pending, active and doomed notes, and the agents that handle them.

#include "game/ai/ai_helpers.h"
#include "game/ai/ai_map_queries.h"
#include "game/framework/virtuals.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>
#include <utility>

namespace s3re::game {

using namespace ai;

// The note tree, the agents, destruction.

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

// 0x5517f0: Records a note without a parent as one of the computer player's root notes (its top-level goals, probably).
void ai::ComputerPlayer::AddRootNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    AddToList(id, player->root_notes, kRootNoteSlots, player->root_note_count);
}

S3RE_METHOD(0x00551820, ai::ComputerPlayer::RemoveRootNote);

// 0x551820: Forgets a root note (when it is deleted).
void ai::ComputerPlayer::RemoveRootNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    RemoveFromList(id, player->root_notes, kRootNoteSlots, player->root_note_count);
}

S3RE_METHOD(0x00551850, ai::ComputerPlayer::AddPendingNote);

// 0x551850: Queues a new note for its handler, which DispatchPendingNotes calls on the next step.
std::uint32_t ai::ComputerPlayer::AddPendingNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    return AddToList(id, player->pending_notes, kPendingNoteSlots, player->pending_note_count);
}

S3RE_METHOD(0x00551880, ai::ComputerPlayer::RemovePendingNote);

// 0x551880: Takes a note off the queue of new notes (handled or deleted).
void ai::ComputerPlayer::RemovePendingNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    RemoveFromList(id, player->pending_notes, kPendingNoteSlots, player->pending_note_count);
}

S3RE_METHOD(0x005518b0, ai::ComputerPlayer::AddActiveNote);

// 0x5518b0: Adds a note to the computer player's active notes.
void ai::ComputerPlayer::AddActiveNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    AddToList(id, player->active_notes, kActiveNoteSlots, player->active_note_count);
}

S3RE_METHOD(0x005518e0, ai::ComputerPlayer::RemoveActiveNote);

// 0x5518e0: Removes a note from the active notes.
void ai::ComputerPlayer::RemoveActiveNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    RemoveFromList(id, player->active_notes, kActiveNoteSlots, player->active_note_count);
}

S3RE_METHOD(0x00551940, ai::ComputerPlayer::RemoveDoomedNote);

// 0x551940: Removes an id from the notes to delete (which DoomNote fills).
void ai::ComputerPlayer::RemoveDoomedNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    RemoveFromList(id, player->doomed_notes, kDoomedNoteSlots, player->doomed_note_count);
}

// ---------------------------------------------------------------- activation

S3RE_METHOD(0x005515e0, ai::ComputerPlayer::ActivateNote);

// 0x5515e0: Makes a note active: listed among the active notes and marked with the active flag.
std::uint32_t ai::ComputerPlayer::ActivateNote(std::uint32_t id) {
    AI_SetCurrentPlayer(this);
    AddActiveNote(id);
    BlackBoardNote* note = notes[id & 0xffff].get();
    return note->SetFlags(kNoteActive);
}

S3RE_METHOD(0x005515c0, ai::ComputerPlayer::ActivateNoteOf);

// 0x5515c0: ActivateNote for a note given by pointer.
std::uint32_t ai::ComputerPlayer::ActivateNoteOf(s3re::game::ai::BlackBoardNote* note) {
    return ActivateNote(note->id);
}

S3RE_METHOD(0x00551630, ai::ComputerPlayer::DeactivateNote);

// 0x551630: Makes an active note inactive again (nothing happens to an inactive one).
void ai::ComputerPlayer::DeactivateNote(std::uint32_t id) {
    BlackBoardNote* note = notes[id & 0xffff].get();
    if (note->HasFlags(kNoteActive) == 0) {
        return;
    }
    RemoveActiveNote(id);
    note->ClearFlags(kNoteActive);
}

S3RE_METHOD(0x00551610, ai::ComputerPlayer::DeactivateNoteOf);

// 0x551610: DeactivateNote for a note given by pointer.
void ai::ComputerPlayer::DeactivateNoteOf(s3re::game::ai::BlackBoardNote* note) { DeactivateNote(note->id); }

// ---------------------------------------------------------------- build priorities

S3RE_METHOD(0x00551b10, ai::ComputerPlayer::RaiseBuildPriorities);

// 0x551b10: Lets every wanted building type become more urgent over time: each non-zero build priority grows by its
// type's step until it nears the type's cap (called at the end of Step once its last counter wraps).
void ai::ComputerPlayer::RaiseBuildPriorities() {
    for (std::uint32_t type = 0; type < kBuildingTypeCount; ++type) {
        // 0x551b1d: the node pointer is read again for every type.
        auto* data = this->data;
        const std::uint16_t priority = data->best[type].score;
        if (priority == 0) {
            continue;
        }
        const std::uint16_t step = g_aiBuildPrioritySteps[type];
        const std::uint16_t cap = g_aiBuildPriorityCaps[type];
        if (static_cast<std::int32_t>(priority) < static_cast<std::int32_t>(cap) - static_cast<std::int32_t>(step)) {
            data->best[type].score = static_cast<std::uint16_t>(priority + step);
        }
    }
}

// ---------------------------------------------------------------- BLACK_BOARD_NOTE

S3RE_METHOD(0x00582400, ai::BlackBoardNote::ResetLinks);

// 0x582400: Clears a note's flags and type and unlinks it (no id, parent, sibling or children yet); part of setting up
// a new note.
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

// 0x5823e0: Sets up a new note of a given type (called by the derived notes' constructors).
void ai::BlackBoardNote::Init(std::uint32_t type) {
    ResetLinks();
    this->type = static_cast<std::uint16_t>(type);
}

S3RE_METHOD(0x00582430, ai::BlackBoardNote::MarkDispatched);

// 0x582430: Marks a note as handed to its handler.
void ai::BlackBoardNote::MarkDispatched() { SetFlags(kNoteDispatched); }

S3RE_METHOD(0x00582440, ai::BlackBoardNote::SetFlags);

// 0x582440: Sets flag bits of a note.
std::uint32_t ai::BlackBoardNote::SetFlags(std::uint32_t bits) {
    const auto low = static_cast<std::uint16_t>(bits);
    flags |= low;
    return low;
}

S3RE_METHOD(0x00582450, ai::BlackBoardNote::ClearFlags);

// 0x582450: Clears flag bits of a note.
std::uint32_t ai::BlackBoardNote::ClearFlags(std::uint32_t bits) {
    flags &= static_cast<std::uint16_t>(~bits);
    return ~bits;
}

S3RE_METHOD(0x00582460, ai::BlackBoardNote::HasFlags);

// 0x582460: Whether all the given flag bits of a note are set.
std::uint32_t ai::BlackBoardNote::HasFlags(std::uint32_t bits) {
    const auto low = static_cast<std::uint16_t>(bits);
    return (flags & low) == low ? 1 : 0;
}

S3RE_METHOD(0x005824d0, ai::BlackBoardNote::FindChildOfType);

// 0x5824d0: Finds a child note of a given type (e.g. whether a house request already has a building order).
s3re::game::ai::BlackBoardNote* ai::BlackBoardNote::FindChildOfType(std::uint32_t type) {
    std::uint16_t child = first_child;
    if (child == kNoNote) {
        return nullptr;
    }
    ComputerPlayer* player = g_aiPlayer;
    do {
        BlackBoardNote* candidate = player->notes[child].get();
        if (candidate->type == static_cast<std::uint16_t>(type)) {
            return candidate;
        }
        child = candidate->next_sibling;
    } while (child != kNoNote);
    return nullptr;
}

// ---------------------------------------------------------------- the note tree

namespace {

// 0x551351..0x5513b6 of DeleteNote: takes a note out of its parent's
// children (a singly linked list from first_child over next_sibling), or
// out of the root notes.
void UnlinkNote(ComputerPlayer* player, const BlackBoardNote* note, std::uint32_t id) {
    if (note->parent == kNoNote) {
        player->RemoveRootNote(id);
        return;
    }
    const auto ownId = static_cast<std::uint16_t>(id);
    BlackBoardNote* parent = player->notes[note->parent].get();
    if (parent->first_child == ownId) {
        parent->first_child = note->next_sibling;
        return;
    }
    for (std::uint16_t child = parent->first_child; child != kNoNote;) {
        BlackBoardNote* sibling = player->notes[child].get();
        if (sibling->next_sibling == ownId) {
            sibling->next_sibling = note->next_sibling;
            return;
        }
        child = sibling->next_sibling;
    }
}

// Building types StartBestBuilding may start while the economy lacks wood /
// stone (AiArea::short_of_wood / short_of_stone).
bool HelpsAgainstStoneShortage(std::uint32_t type) {
    return type == Value(BuildingType::Stonecutter) || type == Value(BuildingType::SmallTower);
}

bool HelpsAgainstWoodShortage(std::uint32_t type) {
    return type == Value(BuildingType::Woodcutter) || type == Value(BuildingType::Sawmill) ||
           type == Value(BuildingType::Forester) || type == Value(BuildingType::SmallTower);
}

constexpr std::uint16_t kMaxConstructionSites = 4;  // StartBestBuilding waits while the area has this many
constexpr std::uint16_t kTopPriority = 65000;       // the search for the best type stops at it
constexpr std::size_t kMaxAgentNoteTypes = 50;

}  // namespace

S3RE_METHOD(0x00551270, ai::ComputerPlayer::AddNote);

// 0x551270: Puts a new note (a request) on the computer player's blackboard: gives it the first free id, hangs it below
// its parent note (as the first child) or makes it a root note, remembers which agent asked for it and queues it for
// its handler (DispatchPendingNotes, next step).
std::uint32_t ai::ComputerPlayer::AddNote(std::unique_ptr<BlackBoardNote> newNote, std::uint32_t parent,
                                          const BlackBoardAgent* requester) {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    std::uint16_t id = 0;
    while (player->notes[id] != nullptr) {
        if (++id == kMaxNotes) {
            return kMaxNotes - 1;  // all 300 ids taken: the note is lost
        }
    }
    player->notes[id] = std::move(newNote);
    BlackBoardNote* const note = player->notes[id].get();
    note->id = id;
    const auto parentId = static_cast<std::uint16_t>(parent);
    if (parentId == kNoNote) {
        AddRootNote(id);
    } else {
        // In front of the parent's other children; the first child keeps whatever next_sibling it had.
        BlackBoardNote* parentNote = player->notes[parentId].get();
        if (parentNote->first_child != kNoNote) {
            note->next_sibling = parentNote->first_child;
        }
        parentNote->first_child = id;
    }
    note->parent = parentId;
    note->requester = requester != nullptr ? requester->kind : kNoAgent;
    note->flags = 0;
    return AddPendingNote(id);
}

S3RE_METHOD(0x00551230, ai::ComputerPlayer::AddNoteUnder);

// 0x551230: AddNote with the parent given as a note (or none): how the agents put their sub-requests on the blackboard.
std::uint32_t ai::ComputerPlayer::AddNoteUnder(std::unique_ptr<BlackBoardNote> note, const BlackBoardNote* parent,
                                               const BlackBoardAgent* requester) {
    const std::uint32_t parentId = parent != nullptr ? parent->id : kNoNote;
    return AddNote(std::move(note), parentId, requester);
}

S3RE_METHOD(0x00551330, ai::ComputerPlayer::DeleteNote);

// 0x551330: Takes a note off the blackboard together with all notes below it (a request that is done or given up, with
// its sub-requests): unlinks it, deletes its children first, drops it from the pending and active notes and destroys
// the object.
std::uint32_t ai::ComputerPlayer::DeleteNote(std::uint32_t id) {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    std::unique_ptr<BlackBoardNote>& slot = player->notes[id & 0xffff];
    const BlackBoardNote* const note = slot.get();
    if (note == nullptr) {
        return id & 0xffff;
    }
    UnlinkNote(player, note, id);
    // Each child unlinks itself, so first_child moves on.
    while (note->first_child != kNoNote) {
        DeleteNote(note->first_child);
    }
    RemovePendingNote(id);
    DeactivateNote(id);
    slot.reset();
    return 0;
}

S3RE_METHOD(0x00551400, ai::ComputerPlayer::AddAgent);

// 0x551400: Gives the computer player one of its agents (one per kind): stores it by kind and makes it the handler of
// each note type it asks for that has none yet.
void ai::ComputerPlayer::AddAgent(std::unique_ptr<BlackBoardAgent> newAgent) {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    BlackBoardAgent* const agent = newAgent.get();
    player->agents[agent->kind] = std::move(newAgent);
    // Only the first `count` entries are written by the agent.
    std::uint16_t types[kMaxAgentNoteTypes];
    const std::uint16_t count = agent->GetNoteTypes(types);
    for (std::uint16_t k = 0; k < count; ++k) {
        std::uint16_t& handler = player->handlers[types[k]];
        if (handler == kNoAgent) {
            handler = agent->kind;
        }
    }
}

S3RE_METHOD(0x00551490, ai::ComputerPlayer::DeleteAgent);

// 0x551490: Removes one of the computer player's agents and destroys it (Shutdown, for each agent).
void ai::ComputerPlayer::DeleteAgent(std::uint32_t kind) {
    AI_SetCurrentPlayer(this);
    agents[kind].reset();
}

S3RE_METHOD(0x00551510, ai::ComputerPlayer::DispatchNote);

// 0x551510: Hands a new note to the agent that handles its type; a note that no agent handles is deleted.
void ai::ComputerPlayer::DispatchNote(s3re::game::ai::BlackBoardNote* noteAddress) {
    ComputerPlayer* player = this;
    auto* note = noteAddress;
    const std::uint16_t handler = player->handlers[note->type];
    if (handler == kNoAgent) {
        DeleteNote(note->id);
        return;
    }
    note->MarkDispatched();
    player->agents[handler]->TakeNote(note);
}

S3RE_METHOD(0x005514c0, ai::ComputerPlayer::DispatchPendingNotes);

// 0x5514c0: Hands every note queued since the last step to its handler (UpdateBlackboard, once per computer-player
// step).
void ai::ComputerPlayer::DispatchPendingNotes() {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    while (player->pending_notes[0] != kNoNote) {
        const std::uint16_t id = player->pending_notes[0];
        DispatchNote(player->notes[id].get());
        RemovePendingNote(id);
    }
}

S3RE_METHOD(0x00551590, ai::ComputerPlayer::RunAgents);

// 0x551590: Lets each agent do its own work if it wants to, once per computer-player step.
void ai::ComputerPlayer::RunAgents() {
    for (const std::unique_ptr<BlackBoardAgent>& agent : agents) {
        if (agent != nullptr && agent->WantsToRun() != 0) {
            agent->Run();
        }
    }
}

S3RE_METHOD(0x005516e0, ai::ComputerPlayer::WorkOnNote);

// 0x5516e0: Gives the handler of an active note a turn on it (unless the agent says it is busy), then deletes the notes
// marked for deletion. A note whose type has no handler is left alone, and the deletions wait.
void ai::ComputerPlayer::WorkOnNote(const s3re::game::ai::BlackBoardNote* noteAddress) {
    ComputerPlayer* player = this;
    const auto* note = noteAddress;
    if (note != nullptr) {
        const std::uint16_t handler = player->handlers[note->type];
        if (handler == kNoAgent) {
            return;
        }
        BlackBoardAgent* agent = player->agents[handler].get();
        if (agent->IsBusy() == 0) {
            agent->WorkOnNote(const_cast<BlackBoardNote*>(note));
        }
    }
    DeleteDoomedNotes();
}

S3RE_METHOD(0x00551670, ai::ComputerPlayer::WorkOnNextActiveNote);

// 0x551670: Works on the active notes round robin, one per computer-player step (UpdateBlackboard).
void ai::ComputerPlayer::WorkOnNextActiveNote() {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    // The cursor is not range-checked: past the 100 entries the original reads on into the fields after them (only with a
    // full list).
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
    WorkOnNote(player->notes[id].get());
}

S3RE_METHOD(0x00551790, ai::ComputerPlayer::DeleteDoomedNotes);

// 0x551790: Deletes the notes that were marked for deletion (DoomNote) since the last time.
void ai::ComputerPlayer::DeleteDoomedNotes() {
    ComputerPlayer* player = this;
    while (player->doomed_notes[0] != kNoNote) {
        const std::uint16_t id = player->doomed_notes[0];
        RemoveDoomedNote(id);
        DeleteNote(id);
    }
}

S3RE_METHOD(0x005517d0, ai::ComputerPlayer::UpdateBlackboard);

// 0x5517d0: The blackboard's part of a computer-player step: the agents' own work, then the new notes to their
// handlers, then one active note.
void ai::ComputerPlayer::UpdateBlackboard() {
    RunAgents();
    DispatchPendingNotes();
    WorkOnNextActiveNote();
}

// ---------------------------------------------------------------- destruction

S3RE_METHOD(0x00550f30, ai::ComputerPlayer::Shutdown);

// 0x550f30: Clears a computer player away (from its destructor): deletes every note tree and every agent and lets go of
// the shared land evaluation.
void ai::ComputerPlayer::Shutdown() {
    ComputerPlayer* player = this;
    AI_SetCurrentPlayer(this);
    while (player->root_notes[0] != kNoNote) {
        DeleteNote(player->root_notes[0]);
    }
    for (std::uint32_t kind = 0; kind < kAgentKinds; ++kind) {
        if (player->agents[kind] != nullptr) {
            DeleteAgent(kind);
        }
    }
    land_evaluation.reset();
}

S3RE_METHOD(0x005509d0, ai::ComputerPlayer::~ComputerPlayer);

// 0x5509d0: CComputerPlayer's destructor (a computer player leaves the game, or the game ends).
ai::ComputerPlayer::~ComputerPlayer() noexcept(false) {
    world = nullptr;
    message_queue = nullptr;
    this->Shutdown();
}

// ---------------------------------------------------------------- building

S3RE_METHOD(0x00551a70, ai::ComputerPlayer::StartBestBuilding);

// 0x551a70: While the current area has fewer than four construction sites of this player, hands on the building type
// with the highest build priority to be built; when the economy lacks wood or stone, only a type that helps against it
// (or a small tower).
void ai::ComputerPlayer::StartBestBuilding() {
    const ComputerPlayer* player = this;
    const auto playerNumber = static_cast<std::uint8_t>(player->player);
    const std::uint32_t area = player->area & 0xffff;
    const auto sites = AI_CountSitesInArea(&playerNumber, ai::LowWord(area));
    if (static_cast<std::uint16_t>(sites) >= kMaxConstructionSites) {
        return;
    }
    const auto* data = player->data;
    std::uint32_t bestType = kBuildingTypeCount;
    std::uint16_t bestPriority = 0;
    for (std::uint32_t type = 0; type < kBuildingTypeCount; ++type) {
        const std::uint16_t priority = data->best[type].score;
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
    if (data->short_of_stone != 0 && !HelpsAgainstStoneShortage(bestType)) {
        return;
    }
    if (data->short_of_wood != 0 && !HelpsAgainstWoodShortage(bestType)) {
        return;
    }
    AI_TakeBestCandidate(bestType);
}

// ---------------------------------------------------------------- note callbacks

S3RE_METHOD(0x00582480, ai::BlackBoardNote::ReportToRequester);

// 0x582480: A note reports back to the agent that asked for it, with the parent note, the note, a result (0 or 100 at
// the callers) and a value, e.g. when a house request's sub-request is done.
void ai::BlackBoardNote::ReportToRequester(std::uint32_t result, std::uint32_t value) {
    BlackBoardNote* note = this;
    if (note->requester == kNoAgent) {
        return;
    }
    ComputerPlayer* player = g_aiPlayer;
    BlackBoardAgent* requester = player->agents[note->requester].get();
    // (A root note has no requester: the original would read past the notes array.)
    BlackBoardNote* parent = note->parent != kNoNote ? player->notes[note->parent].get() : nullptr;
    requester->NoteReported(parent, note, result, value);
}

S3RE_METHOD(0x00582510, ai::BlackBoardNote::ExecuteAtHandler);

// 0x582510: Tells the agent that took a note to carry the request out: the agents pass it down, and the ground request
// agent sends the PlaceBuilding command. There is no check for a note nobody took.
std::uint32_t ai::BlackBoardNote::ExecuteAtHandler() {
    ComputerPlayer* player = g_aiPlayer;
    return player->agents[handler]->Execute(this);
}

}  // namespace s3re::game
