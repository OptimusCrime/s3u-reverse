// Small virtual functions of the computer players' agents (computer players,
// session 55; re/computer_players.md "Agents"; agent_slot in ai_layout.h):
// the note types the request agents handle (slot 2), the ground request
// agent's TakeNote (slot 3), the economy agent's slot 11 and the
// BLACK_BOARD_AGENT destructors (slot 0).
//
//   0x005654c0 T_DO_BUILD_HOUSE_AGENT::GetNoteTypes(u16* types), ret 4:
//              *types = 4 (T_DO_BUILD_HOUSE_NOTE); AX = 1 (the upper half is
//              the pointer's: EAX held it).
//   0x00576500 HOUSE_GROUND_REQUEST_AGENT::GetNoteTypes: the same, type 1.
//   0x005787b0 HOUSE_REQUEST_AGENT::GetNoteTypes: type 2.
//   0x0057ab60 LOCAL_WARE_REQUEST_AGENT::GetNoteTypes: type 0.
//   0x00576510 HOUSE_GROUND_REQUEST_AGENT::TakeNote(note), ret 4 (also the
//              LOCAL_WARE_REQUEST_AGENT's slot 3): note->handler = the
//              agent's kind (+4), CComputerPlayer::ActivateNoteOf
//              (g_aiPlayer, note); AX = 0 (the upper half is
//              ActivateNoteOf's).
//   0x00567870 T_ECONOMY_AGENT::vf11(arg), ret 4: calls the empty NoOp_ret4
//              0x582530 (an inlined base call) with the argument, then
//              clears dword +0x14; EAX = the argument.
//   0x0056fac0 BLACK_BOARD_AGENT::~BLACK_BOARD_AGENT(): stores the base
//              vtable 0x65a828 (EAX untouched).
//   0x0056fad0 BLACK_BOARD_AGENT::subclass_scalar_deleting_destructor
//              (flags), slot 0 of the ten derived agents: the base
//              destructor, operator delete if bit 0; EAX = this.
//   0x0056faa0 BLACK_BOARD_AGENT::scalar_deleting_destructor(flags): the
//              same with the base destructor inlined.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CComputerPlayer_ActivateNoteOf(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note);  // ai/ai_computer_player.cpp

namespace {

constexpr std::uintptr_t kActivateNoteOf = 0x005515c0;  // CComputerPlayer::ActivateNoteOf (thiscall)
constexpr std::uintptr_t kAgentDestructor = 0x0056fac0; // BLACK_BOARD_AGENT::~BLACK_BOARD_AGENT

// GetNoteTypes: one type.
std::uint32_t WriteOneType(std::uint16_t* types, NoteType type) {
    *types = Value(type);
    return 1;
}

// What the originals leave in EAX: the count in AX, the pointer's upper half.
std::uint32_t CountInAx(const std::uint16_t* types, std::uint32_t count) {
    return (reinterpret_cast<std::uint32_t>(types) & 0xffff0000u) | count;
}

// A request agent takes a note: it becomes the note's handler, the note is
// active. AX = 0 (the upper half is ActivateNoteOf's).
std::uint32_t TakeAsHandler(const BlackBoardAgent& agent, BlackBoardNote* note) {
    note->handler = agent.kind;
    return S3RE_CALL(kActivateNoteOf, CComputerPlayer_ActivateNoteOf)(g_aiPlayer, nullptr, note) & 0xffff0000u;
}

}  // namespace

using TypesFn = std::uint32_t(__fastcall*)(ai::BlackBoardAgent* self, void* edx, std::uint16_t* types);
using ArgFn = std::uint32_t(__fastcall*)(ai::BlackBoardAgent* self, void* edx, std::uint32_t arg);

std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_GetNoteTypes(ai::DoBuildHouseAgent* self, void* edx, std::uint16_t* types);
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_GetNoteTypes(ai::HouseGroundRequestAgent* self, void* edx, std::uint16_t* types);
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_GetNoteTypes(ai::HouseRequestAgent* self, void* edx, std::uint16_t* types);
std::uint32_t __fastcall LOCAL_WARE_REQUEST_AGENT_GetNoteTypes(ai::LocalWareRequestAgent* self, void* edx, std::uint16_t* types);
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_TakeNote(s3re::game::ai::BlackBoardAgent* self, void* edx, BlackBoardNote* note);
std::uint32_t __fastcall T_ECONOMY_AGENT_vf11(s3re::game::ai::EconomyAgent* self, void* edx, std::uint32_t arg);
void __fastcall BLACK_BOARD_AGENT_Destructor(ai::BlackBoardAgent* self, void* edx);
std::uint32_t __fastcall BLACK_BOARD_AGENT_SubclassDeletingDestructor(ai::BlackBoardAgent* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall BLACK_BOARD_AGENT_DeletingDestructor(ai::BlackBoardAgent* self, void* edx, std::uint32_t flags);

S3RE_HOOK(0x005654c0, T_DO_BUILD_HOUSE_AGENT_GetNoteTypes, decltype(&T_DO_BUILD_HOUSE_AGENT_GetNoteTypes), Original_T_DO_BUILD_HOUSE_AGENT_GetNoteTypes,
          T_DO_BUILD_HOUSE_AGENT_GetNoteTypes);
S3RE_HOOK(0x00576500, HOUSE_GROUND_REQUEST_AGENT_GetNoteTypes, decltype(&HOUSE_GROUND_REQUEST_AGENT_GetNoteTypes),
          Original_HOUSE_GROUND_REQUEST_AGENT_GetNoteTypes, HOUSE_GROUND_REQUEST_AGENT_GetNoteTypes);
S3RE_HOOK(0x005787b0, HOUSE_REQUEST_AGENT_GetNoteTypes, decltype(&HOUSE_REQUEST_AGENT_GetNoteTypes), Original_HOUSE_REQUEST_AGENT_GetNoteTypes,
          HOUSE_REQUEST_AGENT_GetNoteTypes);
S3RE_HOOK(0x0057ab60, LOCAL_WARE_REQUEST_AGENT_GetNoteTypes, decltype(&LOCAL_WARE_REQUEST_AGENT_GetNoteTypes), Original_LOCAL_WARE_REQUEST_AGENT_GetNoteTypes,
          LOCAL_WARE_REQUEST_AGENT_GetNoteTypes);
using NoteFn = decltype(&HOUSE_GROUND_REQUEST_AGENT_TakeNote);
S3RE_HOOK(0x00576510, HOUSE_GROUND_REQUEST_AGENT_TakeNote, NoteFn, Original_HOUSE_GROUND_REQUEST_AGENT_TakeNote,
          HOUSE_GROUND_REQUEST_AGENT_TakeNote);
S3RE_HOOK(0x00567870, T_ECONOMY_AGENT_vf11, decltype(&T_ECONOMY_AGENT_vf11), Original_T_ECONOMY_AGENT_vf11, T_ECONOMY_AGENT_vf11);
using VoidFn = decltype(&BLACK_BOARD_AGENT_Destructor);
S3RE_HOOK(0x0056fac0, BLACK_BOARD_AGENT_Destructor, VoidFn, Original_BLACK_BOARD_AGENT_Destructor,
          BLACK_BOARD_AGENT_Destructor);
S3RE_HOOK(0x0056fad0, BLACK_BOARD_AGENT_SubclassDeletingDestructor, decltype(&BLACK_BOARD_AGENT_SubclassDeletingDestructor),
          Original_BLACK_BOARD_AGENT_SubclassDeletingDestructor, BLACK_BOARD_AGENT_SubclassDeletingDestructor);
S3RE_HOOK(0x0056faa0, BLACK_BOARD_AGENT_DeletingDestructor, decltype(&BLACK_BOARD_AGENT_DeletingDestructor), Original_BLACK_BOARD_AGENT_DeletingDestructor,
          BLACK_BOARD_AGENT_DeletingDestructor);

// ---------------------------------------------------------------- the classes

BlackBoardAgent::BlackBoardAgent() { S3RE_ORIGINAL_VTABLE(this, kBlackBoardAgent); }
BlackBoardAgent::~BlackBoardAgent() noexcept(false) { S3RE_ORIGINAL_VTABLE(this, kBlackBoardAgent); }

// The base class's slots (the injected build calls the shared originals'
// replacements, ai_constant_slots.cpp and ai_small_helpers.cpp).
void BlackBoardAgent::DeleteThis() { delete this; }
std::uint32_t BlackBoardAgent::TakeNote(BlackBoardNote* /*note*/) { return 0; }
std::uint32_t BlackBoardAgent::WorkOnNote(BlackBoardNote* /*note*/) { return 0; }
std::uint32_t BlackBoardAgent::IsBusy() { return 0; }
void BlackBoardAgent::Unknown6(std::uint32_t /*a*/, std::uint32_t /*b*/) {}
std::uint32_t BlackBoardAgent::WantsToRun() { return 0; }
void BlackBoardAgent::Run() {}
void BlackBoardAgent::NoteReported(BlackBoardNote* /*parent*/, BlackBoardNote* /*note*/, std::uint32_t /*result*/,
                                   std::uint32_t /*value*/) {}
std::uint32_t BlackBoardAgent::Execute(BlackBoardNote* /*note*/) { return 0; }
void BlackBoardAgent::Unknown11(std::uint32_t /*value*/) {}
void BlackBoardAgent::Unknown12(std::uint32_t /*value*/) {}

std::uint32_t DoBuildHouseAgent::GetNoteTypes(std::uint16_t* types) { return WriteOneType(types, NoteType::DoBuildHouse); }
std::uint32_t HouseGroundRequestAgent::GetNoteTypes(std::uint16_t* types) { return WriteOneType(types, NoteType::HouseGroundRequest); }
std::uint32_t HouseRequestAgent::GetNoteTypes(std::uint16_t* types) { return WriteOneType(types, NoteType::HouseRequest); }
std::uint32_t LocalWareRequestAgent::GetNoteTypes(std::uint16_t* types) { return WriteOneType(types, NoteType::LocalWareRequest); }

std::uint32_t HouseGroundRequestAgent::TakeNote(BlackBoardNote* note) { return TakeAsHandler(*this, note); }
std::uint32_t LocalWareRequestAgent::TakeNote(BlackBoardNote* note) { return TakeAsHandler(*this, note); }

void EconomyAgent::Unknown11(std::uint32_t value) {
    BlackBoardAgent::Unknown11(value);
    unk14[0] = 0;
}

// ---------------------------------------------------------------- the hooked functions

// Purpose: Tells the computer player which notes the build agent handles
// (T_DO_BUILD_HOUSE_NOTE).
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_GetNoteTypes(ai::DoBuildHouseAgent* self, void* /*edx*/, std::uint16_t* types) {
    return CountInAx(types, self->DoBuildHouseAgent::GetNoteTypes(types));
}

// Purpose: The same for the ground request agent (HOUSE_GROUND_REQUEST_NOTE).
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_GetNoteTypes(ai::HouseGroundRequestAgent* self, void* /*edx*/,
                                                                 std::uint16_t* types) {
    return CountInAx(types, self->HouseGroundRequestAgent::GetNoteTypes(types));
}

// Purpose: The same for the house request agent (HOUSE_REQUEST_NOTE).
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_GetNoteTypes(ai::HouseRequestAgent* self, void* /*edx*/, std::uint16_t* types) {
    return CountInAx(types, self->HouseRequestAgent::GetNoteTypes(types));
}

// Purpose: The same for the local ware request agent (LOCAL_WARE_REQUEST_NOTE).
std::uint32_t __fastcall LOCAL_WARE_REQUEST_AGENT_GetNoteTypes(ai::LocalWareRequestAgent* self, void* /*edx*/,
                                                               std::uint16_t* types) {
    return CountInAx(types, self->LocalWareRequestAgent::GetNoteTypes(types));
}

// Purpose: A request agent takes a new note: records itself as the note's
// handler and puts the note on the active list.
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_TakeNote(BlackBoardAgent* self, void* /*edx*/, BlackBoardNote* note) {
    return static_cast<HouseGroundRequestAgent*>(self)->HouseGroundRequestAgent::TakeNote(
        note);  // (or the LocalWareRequestAgent's, folded)
}

// Purpose: Unknown (slot 11 of the economy agent): passes the argument to
// the empty base slot and clears the agent's dword +0x14.
std::uint32_t __fastcall T_ECONOMY_AGENT_vf11(s3re::game::ai::EconomyAgent* self, void* /*edx*/, std::uint32_t arg) {
    self->EconomyAgent::Unknown11(arg);
    return arg;
}

// Purpose: The computer-player agent base class's destructor (restores the
// base vtable).
void __fastcall BLACK_BOARD_AGENT_Destructor(ai::BlackBoardAgent* self, void* /*edx*/) {
    self->BlackBoardAgent::~BlackBoardAgent();
}

// Purpose: "Delete this agent" of the ten derived agents.
std::uint32_t __fastcall BLACK_BOARD_AGENT_SubclassDeletingDestructor(ai::BlackBoardAgent* self, void* /*edx*/,
                                                                      std::uint32_t flags) {
    S3RE_CALL(kAgentDestructor, BLACK_BOARD_AGENT_Destructor)(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return reinterpret_cast<std::uint32_t>(self);
}

// Purpose: "Delete this agent" of the base class itself.
std::uint32_t __fastcall BLACK_BOARD_AGENT_DeletingDestructor(ai::BlackBoardAgent* self, void* /*edx*/, std::uint32_t flags) {
    self->BlackBoardAgent::~BlackBoardAgent();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return reinterpret_cast<std::uint32_t>(self);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Random agents, notes and pointers; ActivateNoteOf stubbed (recorded with
// its arguments). The deleting destructors get blocks of the game's heap
// when bit 0 is set (then only EAX is compared: the blocks are freed).
// Compared: EAX, the touched memory, the stub calls.

namespace {

struct StubCall {
    std::uint32_t callee, self, arg;
    bool operator==(const StubCall& other) const {
        return callee == other.callee && self == other.self && arg == other.arg;
    }
};

struct SlotFunctions {
    TypesFn types[4];
    NoteFn takeNote;
    ArgFn vf11;
    VoidFn destructor;
    ArgFn subclassDelete, baseDelete;
};

SlotFunctions OriginalSlots() {
    return {{test::AnyFunction(Original_T_DO_BUILD_HOUSE_AGENT_GetNoteTypes),
             test::AnyFunction(Original_HOUSE_GROUND_REQUEST_AGENT_GetNoteTypes),
             test::AnyFunction(Original_HOUSE_REQUEST_AGENT_GetNoteTypes),
             test::AnyFunction(Original_LOCAL_WARE_REQUEST_AGENT_GetNoteTypes)},
            Original_HOUSE_GROUND_REQUEST_AGENT_TakeNote,
            test::AnyFunction(Original_T_ECONOMY_AGENT_vf11),
            Original_BLACK_BOARD_AGENT_Destructor,
            Original_BLACK_BOARD_AGENT_SubclassDeletingDestructor,
            Original_BLACK_BOARD_AGENT_DeletingDestructor};
}

SlotFunctions OurSlots() {
    return {{test::AnyFunction(&T_DO_BUILD_HOUSE_AGENT_GetNoteTypes),
             test::AnyFunction(&HOUSE_GROUND_REQUEST_AGENT_GetNoteTypes),
             test::AnyFunction(&HOUSE_REQUEST_AGENT_GetNoteTypes),
             test::AnyFunction(&LOCAL_WARE_REQUEST_AGENT_GetNoteTypes)},
            &HOUSE_GROUND_REQUEST_AGENT_TakeNote,
            test::AnyFunction(&T_ECONOMY_AGENT_vf11),
            &BLACK_BOARD_AGENT_Destructor,
            &BLACK_BOARD_AGENT_SubclassDeletingDestructor,
            &BLACK_BOARD_AGENT_DeletingDestructor};
}

void CompareSlots(test::Context& ctx, const SlotFunctions& candidate, int cases) {
    const SlotFunctions original = OriginalSlots();
    ComputerPlayer* const savedPlayer = g_aiPlayer;
    std::vector<StubCall>* log = nullptr;
    std::uint32_t activateResult = 0;
    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    stubs.Install<1, kActivateNoteOf>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        log->push_back({kActivateNoteOf, self, args[0]});
        return activateResult;
    });
    constexpr std::size_t kBytes = 0x40;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        std::uint8_t a[kBytes], b[kBytes];
        rng.Fill(a, kBytes);
        std::memcpy(b, a, kBytes);
        g_aiPlayer = reinterpret_cast<ComputerPlayer*>(rng.Next32());
        activateResult = rng.Next32();
        const std::uint32_t arg = rng.Chance(1, 3) ? rng.Below(4) : rng.Next32();
        const int op = static_cast<int>(rng.Below(9));
        std::vector<StubCall> logA, logB;
        const auto run = [&](const SlotFunctions& f, std::uint8_t* bytes) -> std::uint32_t {
            auto* const agent = reinterpret_cast<BlackBoardAgent*>(bytes);
            switch (op) {
            case 0:
            case 1:
            case 2:
            case 3: return f.types[op](nullptr, nullptr, reinterpret_cast<std::uint16_t*>(bytes + 2));
            case 4: return f.takeNote(reinterpret_cast<s3re::game::ai::BlackBoardAgent*>(bytes + 0x20), nullptr, reinterpret_cast<BlackBoardNote*>(bytes));
            case 5: return f.vf11(agent, nullptr, arg);
            case 6: f.destructor(agent, nullptr); return 0;
            case 7: return f.subclassDelete(agent, nullptr, arg) - reinterpret_cast<std::uint32_t>(bytes);
            default: return f.baseDelete(agent, nullptr, arg) - reinterpret_cast<std::uint32_t>(bytes);
            }
        };
        if (op >= 7 && (arg & 1) != 0) {
            auto* blockA = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kBytes));
            auto* blockB = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kBytes));
            std::memcpy(blockA, a, kBytes);
            std::memcpy(blockB, a, kBytes);
            const ArgFn fa = op == 7 ? original.subclassDelete : original.baseDelete;
            const ArgFn fb = op == 7 ? candidate.subclassDelete : candidate.baseDelete;
            const std::uint32_t da = fa(reinterpret_cast<BlackBoardAgent*>(blockA), nullptr, arg) - reinterpret_cast<std::uint32_t>(blockA);
            const std::uint32_t db = fb(reinterpret_cast<BlackBoardAgent*>(blockB), nullptr, arg) - reinterpret_cast<std::uint32_t>(blockB);
            if (!S3RE_EXPECT_EQ(da, db)) {
                ctx.Fail(__FILE__, __LINE__, "  case %d, op %d (deleting)", i, op);
            }
            continue;
        }
        log = &logA;
        std::uint32_t ra = run(original, a);
        log = &logB;
        std::uint32_t rb = run(candidate, b);
        if (op <= 3) {  // the pointer's upper half
            ra -= reinterpret_cast<std::uint32_t>(a) & 0xffff0000u;
            rb -= reinterpret_cast<std::uint32_t>(b) & 0xffff0000u;
        }
        for (StubCall& call : logA) {  // the buffers' addresses differ
            call.arg -= call.arg >= reinterpret_cast<std::uint32_t>(a) &&
                                call.arg < reinterpret_cast<std::uint32_t>(a) + kBytes
                            ? reinterpret_cast<std::uint32_t>(a)
                            : 0;
        }
        for (StubCall& call : logB) {
            call.arg -= call.arg >= reinterpret_cast<std::uint32_t>(b) &&
                                call.arg < reinterpret_cast<std::uint32_t>(b) + kBytes
                            ? reinterpret_cast<std::uint32_t>(b)
                            : 0;
        }
        bool same = S3RE_EXPECT_EQ(ra, rb);
        same &= S3RE_EXPECT_MEM_EQ(a, b, kBytes);
        same &= S3RE_EXPECT(logA == logB);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d", i, op);
        }
        stubs.Take();
    }
    g_aiPlayer = savedPlayer;
}

std::uint32_t __fastcall WrongTypes(BlackBoardAgent* /*self*/, void* /*edx*/, std::uint16_t* types) {
    // Wrong: the house request's type.
    return CountInAx(types, WriteOneType(types, NoteType::HouseRequest));
}

std::uint32_t __fastcall WrongBaseDelete(BlackBoardAgent* self, void* /*edx*/, std::uint32_t flags) {
    // Wrong: keeps the subclass vtable.
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return reinterpret_cast<std::uint32_t>(self);
}

}  // namespace

S3RE_TEST(AiAgentSlots_MatchOriginal) {
    CompareSlots(ctx, OurSlots(), 3000);
}

S3RE_TEST(AiAgentSlots_ComparisonDetectsWrongImplementation) {
    SlotFunctions wrong = OurSlots();
    wrong.types[0] = &WrongTypes;
    SlotFunctions wrong2 = OurSlots();
    wrong2.baseDelete = &WrongBaseDelete;
    for (const SlotFunctions& w : {wrong, wrong2}) {
        test::Context quiet(ctx.name(), 1, /*quiet=*/true);
        CompareSlots(quiet, w, 3000);
        S3RE_EXPECT(quiet.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
