// Computer-player functions (and the empty virtual functions the linker
// shares between many classes) that only return a constant or nothing
// (final round s3, 2026-12-09). Each body is 1..6 bytes followed by nop
// padding, which Detours uses (CLAUDE.md "Detours and tiny functions").
// All thiscall (or without `this`; the same for a function that reads no
// register), the stack arguments popped by `ret N`.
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
// AI_sub_57cdd0 (0x0057cdd0): mov eax, 1; ret (no direct callers: a vtable
//   slot).
// NoOp_ret4 (0x00582530): ret 4: the empty virtual function with one
//   argument, shared by 32 vtable slots (agents, settler job handlers
//   0x186..0x18f) through identical code folding.
// NoOp (0x0059f200): ret: the empty virtual function without arguments,
//   shared by 9 vtable slots.

#include "hooks.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

// Purpose: A computer-player helper that does nothing (probably an empty
// hook of the ground evaluation, Cevaland.cpp).
void __fastcall AI_sub_55bfe0(void* /*self*/, void* /*edx*/, std::uint32_t, std::uint32_t) {}

// Purpose: Whether a computer-player agent is busy (then it skips working
// on notes this time): the base agent never is.
std::uint32_t __fastcall BLACK_BOARD_AGENT_IsBusy(void* /*self*/, void* /*edx*/) {
    return 0;
}

// Purpose: A note an agent made reports back its result: the base agent
// ignores it.
void __fastcall BLACK_BOARD_AGENT_NoteReported(void* /*self*/, void* /*edx*/, std::uint32_t /*parent*/,
                                               std::uint32_t /*note*/, std::uint32_t /*result*/,
                                               std::uint32_t /*value*/) {}

// Purpose: The base agent's note slots: handles no note types and does
// nothing with a note (answers 0).
std::uint16_t __fastcall BLACK_BOARD_AGENT_DefaultNoteSlot(void* /*self*/, void* /*edx*/, std::uint32_t /*arg*/) {
    return 0;
}

// Purpose: A computer-player virtual function that always answers 1
// (meaning not known yet).
std::uint32_t __fastcall AI_sub_57cdd0(void* /*self*/, void* /*edx*/) {
    return 1;
}

// Purpose: The empty virtual function with one argument that many classes
// share (agents, the settler jobs without work).
void __fastcall NoOp_ret4(void* /*self*/, void* /*edx*/, std::uint32_t /*arg*/) {}

// Purpose: The empty virtual function without arguments that several
// classes share.
void __fastcall NoOp(void* /*self*/, void* /*edx*/) {}

using NoOp2Fn = void(__fastcall*)(void* self, void* edx, std::uint32_t, std::uint32_t);
using AnswerFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using NoteReportedFn = void(__fastcall*)(void* self, void* edx, std::uint32_t parent, std::uint32_t note,
                                         std::uint32_t result, std::uint32_t value);
using DefaultNoteSlotFn = std::uint16_t(__fastcall*)(void* self, void* edx, std::uint32_t arg);
using NoOp1Fn = void(__fastcall*)(void* self, void* edx, std::uint32_t arg);
using NoOp0Fn = void(__fastcall*)(void* self, void* edx);

S3RE_HOOK(0x0055bfe0, AI_sub_55bfe0, NoOp2Fn, Original_AI_sub_55bfe0, AI_sub_55bfe0);
S3RE_HOOK(0x0055ca80, BLACK_BOARD_AGENT_IsBusy, AnswerFn, Original_BLACK_BOARD_AGENT_IsBusy, BLACK_BOARD_AGENT_IsBusy);
S3RE_HOOK(0x0055ca90, BLACK_BOARD_AGENT_NoteReported, NoteReportedFn, Original_BLACK_BOARD_AGENT_NoteReported,
          BLACK_BOARD_AGENT_NoteReported);
S3RE_HOOK(0x0057cdc0, BLACK_BOARD_AGENT_DefaultNoteSlot, DefaultNoteSlotFn, Original_BLACK_BOARD_AGENT_DefaultNoteSlot,
          BLACK_BOARD_AGENT_DefaultNoteSlot);
S3RE_HOOK(0x0057cdd0, AI_sub_57cdd0, AnswerFn, Original_AI_sub_57cdd0, AI_sub_57cdd0);
S3RE_HOOK(0x00582530, NoOp_ret4, NoOp1Fn, Original_NoOp_ret4, NoOp_ret4);
S3RE_HOOK(0x0059f200, NoOp, NoOp0Fn, Original_NoOp, NoOp);

// ---------------------------------------------------------------------------
// Tests (test/raw_call.h): random ECX, EDX, EAX and stack arguments; the
// masked EAX and the bytes popped compared.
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

}  // namespace

S3RE_TEST(AiConstantSlots_MatchOriginal) {
    const test::TinyFunction functions[] = {
        {"AI_sub_55bfe0", OriginalOf(&Original_AI_sub_55bfe0), Ours(&AI_sub_55bfe0), 2, 0},
        {"BLACK_BOARD_AGENT_IsBusy", OriginalOf(&Original_BLACK_BOARD_AGENT_IsBusy), Ours(&BLACK_BOARD_AGENT_IsBusy), 0,
         0xFFFFFFFFu},
        {"BLACK_BOARD_AGENT_NoteReported", OriginalOf(&Original_BLACK_BOARD_AGENT_NoteReported),
         Ours(&BLACK_BOARD_AGENT_NoteReported), 4, 0},
        {"BLACK_BOARD_AGENT_DefaultNoteSlot", OriginalOf(&Original_BLACK_BOARD_AGENT_DefaultNoteSlot),
         Ours(&BLACK_BOARD_AGENT_DefaultNoteSlot), 1, 0xFFFF},
        {"AI_sub_57cdd0", OriginalOf(&Original_AI_sub_57cdd0), Ours(&AI_sub_57cdd0), 0, 0xFFFFFFFFu},
        {"NoOp_ret4", OriginalOf(&Original_NoOp_ret4), Ours(&NoOp_ret4), 1, 0},
        {"NoOp", OriginalOf(&Original_NoOp), Ours(&NoOp), 0, 0},
    };
    test::CompareTinyFunctions(ctx, functions);
}

S3RE_TEST(AiConstantSlots_ComparisonDetectsWrongImplementation) {
    // A wrong constant (1 for 0) and a wrong `ret N` (4 for 8).
    const test::TinyFunction wrongs[][1] = {
        {{"constant", OriginalOf(&Original_BLACK_BOARD_AGENT_IsBusy), Ours(&AI_sub_57cdd0), 0, 0xFFFFFFFFu}},
        {{"ret N", OriginalOf(&Original_AI_sub_55bfe0), Ours(&NoOp_ret4), 2, 0}},
    };
    for (const auto& wrong : wrongs) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        test::CompareTinyFunctions(probe, wrong);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

}  // namespace s3re::game
