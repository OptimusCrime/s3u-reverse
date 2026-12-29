// Computer-player functions (and the empty virtual functions the linker
// shares between many classes) that only return a constant or nothing
// (final round s3, 2026-12-09). Each body is 1..6 bytes followed by nop
// padding, which Detours uses (CLAUDE.md "Detours and tiny functions").
// All thiscall (or without `this`; the same for a function that reads no
// register), the stack arguments popped by `ret N`. The bodies are the
// originals' instructions, written naked (fix wip/l3, 2026-12-09): an
// empty `ret N` leaves EAX, ECX, EDX and the flags as they were, `xor ax,
// ax` the upper half of EAX; callers may compute with what is left, which
// C++ bodies don't keep. The tests compare all of EAX, ECX, EDX and the
// flags.
//
// AI_sub_55bfe0 (0x0055bfe0): ret 8; called once, from 0x55bc4e
//   (Rainer/Cevaland.cpp): does nothing with its two arguments.
// BLACK_BOARD_AGENT::IsBusy (0x0055ca80; slot 5, agent_slot::kBusy): xor
//   eax, eax; ret: the base agent is never busy.
// BLACK_BOARD_AGENT::NoteReported (0x0055ca90; slot 9, kNoteReported):
//   ret 10h: agents without an override ignore reports.
// BLACK_BOARD_AGENT::DefaultNoteSlot (0x0057cdc0; slots 2, 3, 4 and 10 of
//   the base class and of the agents that don't handle notes): xor ax, ax;
//   ret 4: AX = 0 (no note types, nothing done), the upper half of EAX left
//   as it was; the callers use AX (kNoteTypes returns the count in AX).
// BLACK_BOARD_AGENT_AlwaysWantsToRun (0x0057cdd0): mov eax, 1; ret (no direct callers: a vtable
//   slot).
// NoOp_ret4 (0x00582530): ret 4: the empty virtual function with one
//   argument, shared by 32 vtable slots (agents, settler job handlers
//   0x186..0x18f) through identical code folding.
// NoOp (0x0059f200): ret: the empty virtual function without arguments,
//   shared by 9 vtable slots.

#include "common/word_size.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"

#include <cstdint>

namespace s3re::game {

// Purpose: A computer-player helper that does nothing (probably an empty
// hook of the ground evaluation, Cevaland.cpp).
void AI_sub_55bfe0() {}

// Purpose: Whether a computer-player agent is busy (then it skips working
// on notes this time): the base agent never is.
void BLACK_BOARD_AGENT_IsBusy() {
    msvc6::NotIn64Bit("BLACK_BOARD_AGENT_IsBusy");
}

// Purpose: A note an agent made reports back its result (parent, note,
// result, value): the base agent ignores it.
void BLACK_BOARD_AGENT_NoteReported() {}

// Purpose: The base agent's note slots: handles no note types and does
// nothing with a note (AX = 0).
void BLACK_BOARD_AGENT_DefaultNoteSlot() {
    msvc6::NotIn64Bit("BLACK_BOARD_AGENT_DefaultNoteSlot");
}

// Purpose: A computer-player virtual function that always answers 1
// (meaning not known yet).
void BLACK_BOARD_AGENT_AlwaysWantsToRun() {
    msvc6::NotIn64Bit("BLACK_BOARD_AGENT_AlwaysWantsToRun");
}

// Purpose: The empty virtual function with one argument that many classes
// share (agents, the settler jobs without work).
void NoOp_ret4() {}

// Purpose: The empty virtual function without arguments that several
// classes share.
void NoOp() {}

using NakedFn = void (*)();

S3RE_HOOK_NAKED(0x0055bfe0, AI_sub_55bfe0, NakedFn, Original_AI_sub_55bfe0, AI_sub_55bfe0);
S3RE_HOOK_NAKED(0x0055ca80, BLACK_BOARD_AGENT_IsBusy, NakedFn, Original_BLACK_BOARD_AGENT_IsBusy,
                BLACK_BOARD_AGENT_IsBusy);
S3RE_HOOK_NAKED(0x0055ca90, BLACK_BOARD_AGENT_NoteReported, NakedFn, Original_BLACK_BOARD_AGENT_NoteReported,
                BLACK_BOARD_AGENT_NoteReported);
S3RE_HOOK_NAKED(0x0057cdc0, BLACK_BOARD_AGENT_DefaultNoteSlot, NakedFn, Original_BLACK_BOARD_AGENT_DefaultNoteSlot,
                BLACK_BOARD_AGENT_DefaultNoteSlot);
S3RE_HOOK_NAKED(0x0057cdd0, BLACK_BOARD_AGENT_AlwaysWantsToRun, NakedFn, Original_BLACK_BOARD_AGENT_AlwaysWantsToRun, BLACK_BOARD_AGENT_AlwaysWantsToRun);
S3RE_HOOK_NAKED(0x00582530, NoOp_ret4, NakedFn, Original_NoOp_ret4, NoOp_ret4);
S3RE_HOOK_NAKED(0x0059f200, NoOp, NakedFn, Original_NoOp, NoOp);

}  // namespace s3re::game
