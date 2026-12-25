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
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

// Purpose: A computer-player helper that does nothing (probably an empty
// hook of the ground evaluation, Cevaland.cpp).
#if S3RE_64BIT()
void AI_sub_55bfe0() {}
#else
__declspec(naked) void AI_sub_55bfe0() {
    __asm ret 8
}
#endif

// Purpose: Whether a computer-player agent is busy (then it skips working
// on notes this time): the base agent never is.
#if S3RE_64BIT()
void BLACK_BOARD_AGENT_IsBusy() {
    msvc6::NotIn64Bit("BLACK_BOARD_AGENT_IsBusy");
}
#else
__declspec(naked) void BLACK_BOARD_AGENT_IsBusy() {
    __asm {
        xor eax, eax
        ret
    }
}
#endif

// Purpose: A note an agent made reports back its result (parent, note,
// result, value): the base agent ignores it.
#if S3RE_64BIT()
void BLACK_BOARD_AGENT_NoteReported() {}
#else
__declspec(naked) void BLACK_BOARD_AGENT_NoteReported() {
    __asm ret 0x10
}
#endif

// Purpose: The base agent's note slots: handles no note types and does
// nothing with a note (AX = 0).
#if S3RE_64BIT()
void BLACK_BOARD_AGENT_DefaultNoteSlot() {
    msvc6::NotIn64Bit("BLACK_BOARD_AGENT_DefaultNoteSlot");
}
#else
__declspec(naked) void BLACK_BOARD_AGENT_DefaultNoteSlot() {
    __asm {
        xor ax, ax
        ret 4
    }
}
#endif

// Purpose: A computer-player virtual function that always answers 1
// (meaning not known yet).
#if S3RE_64BIT()
void BLACK_BOARD_AGENT_AlwaysWantsToRun() {
    msvc6::NotIn64Bit("BLACK_BOARD_AGENT_AlwaysWantsToRun");
}
#else
__declspec(naked) void BLACK_BOARD_AGENT_AlwaysWantsToRun() {
    __asm {
        mov eax, 1
        ret
    }
}
#endif

// Purpose: The empty virtual function with one argument that many classes
// share (agents, the settler jobs without work).
#if S3RE_64BIT()
void NoOp_ret4() {}
#else
__declspec(naked) void NoOp_ret4() {
    __asm ret 4
}
#endif

// Purpose: The empty virtual function without arguments that several
// classes share.
#if S3RE_64BIT()
void NoOp() {}
#else
__declspec(naked) void NoOp() {
    __asm ret
}
#endif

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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/raw_call.h): random ECX, EDX, EAX, flags and stack
// arguments; EAX, ECX, EDX, the flags and the bytes popped compared.
// ---------------------------------------------------------------------------

namespace {

template <typename Fn>
const void* const* OriginalOf(Fn* original) {
    return reinterpret_cast<const void* const*>(original);
}

template <typename Fn>
const void* Ours(Fn function) {
    return reinterpret_cast<const void*>(function);
}

// Wrong: what a C++ `return 0;` does to EAX.
__declspec(naked) void WrongDefaultNoteSlot() {
    __asm {
        xor eax, eax
        ret 4
    }
}

}  // namespace

S3RE_TEST(AiConstantSlots_MatchOriginal) {
    const test::TinyFunction functions[] = {
        {"AI_sub_55bfe0", OriginalOf(&Original_AI_sub_55bfe0), Ours(&AI_sub_55bfe0), 2},
        {"BLACK_BOARD_AGENT_IsBusy", OriginalOf(&Original_BLACK_BOARD_AGENT_IsBusy), Ours(&BLACK_BOARD_AGENT_IsBusy), 0},
        {"BLACK_BOARD_AGENT_NoteReported", OriginalOf(&Original_BLACK_BOARD_AGENT_NoteReported),
         Ours(&BLACK_BOARD_AGENT_NoteReported), 4},
        {"BLACK_BOARD_AGENT_DefaultNoteSlot", OriginalOf(&Original_BLACK_BOARD_AGENT_DefaultNoteSlot),
         Ours(&BLACK_BOARD_AGENT_DefaultNoteSlot), 1},
        {"BLACK_BOARD_AGENT_AlwaysWantsToRun", OriginalOf(&Original_BLACK_BOARD_AGENT_AlwaysWantsToRun), Ours(&BLACK_BOARD_AGENT_AlwaysWantsToRun), 0},
        {"NoOp_ret4", OriginalOf(&Original_NoOp_ret4), Ours(&NoOp_ret4), 1},
        {"NoOp", OriginalOf(&Original_NoOp), Ours(&NoOp), 0},
    };
    test::CompareTinyFunctions(ctx, functions);
}

S3RE_TEST(AiConstantSlots_ComparisonDetectsWrongImplementation) {
    // A wrong constant (1 for 0), a wrong `ret N` (4 for 8) and all of
    // EAX cleared for `xor ax, ax` (the round s3 bug).
    const test::TinyFunction wrongs[][1] = {
        {{"eax", OriginalOf(&Original_BLACK_BOARD_AGENT_DefaultNoteSlot), Ours(&WrongDefaultNoteSlot), 1}},
        {{"constant", OriginalOf(&Original_BLACK_BOARD_AGENT_IsBusy), Ours(&BLACK_BOARD_AGENT_AlwaysWantsToRun), 0}},
        {{"ret N", OriginalOf(&Original_AI_sub_55bfe0), Ours(&NoOp_ret4), 2}},
    };
    for (const auto& wrong : wrongs) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        test::CompareTinyFunctions(probe, wrong);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
