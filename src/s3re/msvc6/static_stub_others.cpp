// The static-initializer stubs that tools/static_inits.py's byte-pattern
// classes don't cover (its class `other` and the constructor stubs; round 9,
// wip/small-r9). What the compiler generates and why: static_stubs.h.
//
//   ctor jump    `mov ecx, global; jmp ctor` (a constructor without
//                arguments as the initializer itself)
//   ctor call    `push a2; push a1; mov ecx, global; call ctor; ret`
//   eh vector    `push dtor; [push ctor;] push count; push size; push array;
//                call` the CRT's eh vector constructor / destructor iterator
//                (0x61ff7f / 0x61f18a, stdcall) for a global array of objects
//   guarded dtor sets bit 0 of a guard byte (stored only when clear) and
//                destroys the global only on the first call
//   stores       `g = constant`, `g = rand()`
//   iostream     the CRT's cin/cout objects' destructor stubs
//
// The emulator specs (tools/emutest/specs/msvc6.py, "small-r9") probe every
// call these make and compare the calls, their arguments and ECX, and the
// stores. Every line: the stub's address in the hook; the operands are its
// instructions' (raw-ok: S3.EXE data and code addresses of the stub).

#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/static_stub_callees.h"
#include "msvc6/static_stubs.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <vector>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h). The eh vector
// iterators are called with this file's types (addresses as integers, EAX
// read after the call); ours are void with typed pointers.
using EhElementFn = void(__fastcall*)(void* self, void* edx);
void __stdcall EhVector_Construct(char* ptr, std::uint32_t size, std::int32_t count, EhElementFn ctor,
                                  EhElementFn dtor);  // msvc6/crt_eh_vector.cpp
void __stdcall EhVector_Destroy(char* ptr, std::uint32_t size, std::int32_t count,
                                EhElementFn dtor);  // msvc6/crt_eh_vector.cpp
std::uint32_t __cdecl Crt_rand();                   // msvc6/crt_random.cpp

namespace {

constexpr std::uintptr_t kEhVectorConstructor = 0x0061ff7f;  // `eh vector constructor iterator', stdcall
constexpr std::uintptr_t kEhVectorDestructor = 0x0061f18a;   // `eh vector destructor iterator', stdcall
constexpr std::uintptr_t kRand = 0x0061f802;                 // CRT rand(), cdecl

constexpr std::uint32_t kPlayerCount = 20;  // the per-player arrays below

// The CRT's eh vector constructor iterator: constructs `count` objects of
// `size` bytes at `array` with `ctor` (thiscall); on an exception it
// destroys the ones made so far with `dtor`.
std::uint32_t EhVectorConstruct(std::uintptr_t array, std::uint32_t size, std::uint32_t count, std::uintptr_t ctor,
                                std::uintptr_t dtor) {
    using Fn = std::uint32_t(__stdcall*)(std::uintptr_t, std::uint32_t, std::uint32_t, std::uintptr_t, std::uintptr_t);
    return S3RE_CALL_AS(kEhVectorConstructor, EhVector_Construct, Fn)(array, size, count, ctor, dtor);
}

// The CRT's eh vector destructor iterator: destroys the objects last first.
std::uint32_t EhVectorDestroy(std::uintptr_t array, std::uint32_t size, std::uint32_t count, std::uintptr_t dtor) {
    using Fn = std::uint32_t(__stdcall*)(std::uintptr_t, std::uint32_t, std::uint32_t, std::uintptr_t);
    return S3RE_CALL_AS(kEhVectorDestructor, EhVector_Destroy, Fn)(array, size, count, dtor);
}

// Sets bit 0 of a guard byte; returns whether it was clear. Like the
// compiler's `test al, cl; jne; or cl, al; mov [guard], cl`, the byte is
// stored only when the bit was clear.
bool ClaimGuard(std::uintptr_t guard) {
    auto* const flags = reinterpret_cast<volatile std::uint8_t*>(guard);
    const std::uint8_t value = *flags;
    if ((value & 1) != 0) {
        return false;
    }
    *flags = static_cast<std::uint8_t>(value | 1);
    return true;
}

// A destructor stub guarded like a function-local static: destroys the
// global only on its first call. The stubs return nothing (exit() ignores
// EAX; the original leaves AL = 1 and the rest of EAX as it was).
void GuardedDestroy(std::uintptr_t guard, std::uintptr_t dtor, std::uintptr_t self) {
    if (ClaimGuard(guard)) {
        JumpWithThis(dtor, self);
    }
}

}  // namespace

// --- ctor jump: `mov ecx, global; jmp ctor` --------------------------------

// Purpose (each): Constructs one global at program start (its constructor
// takes no arguments, so the stub is just the jump).
std::uint32_t __cdecl StaticInit_7a7c80() { return JumpWithThis(CallAddress(S3RE_CALL(0x00523540, game::String_EmptyHighByteAllocator)), S3RE_DATA(0x7a7c80)); }  // raw-ok
S3RE_HOOK(0x0040ce60, StaticInit_7a7c80, StubFn, Original_StaticInit_7a7c80, StaticInit_7a7c80);
std::uint32_t __cdecl StaticInit_7a7af0() { return JumpWithThis(CallAddress(S3RE_CALL(0x0040d170, game::GameConfig_Construct)), S3RE_DATA(0x7a7af0)); }  // raw-ok
S3RE_HOOK(0x0040cea0, StaticInit_7a7af0, StubFn, Original_StaticInit_7a7af0, StaticInit_7a7af0);
std::uint32_t __cdecl StaticInit_7a7a18() { return JumpWithThis(CallAddress(S3RE_CALL(0x00431780, game::GameSettings_Construct)), S3RE_DATA(0x7a7a18)); }  // raw-ok
S3RE_HOOK(0x0040cee0, StaticInit_7a7a18, StubFn, Original_StaticInit_7a7a18, StaticInit_7a7a18);
std::uint32_t __cdecl StaticInit_7a7a00() { return JumpWithThis(CallAddress(S3RE_CALL(0x006154c0, game::Win32_CCDAudio_Construct)), S3RE_DATA(0x7a7a00)); }  // raw-ok
S3RE_HOOK(0x0040d0b0, StaticInit_7a7a00, StubFn, Original_StaticInit_7a7a00, StaticInit_7a7a00);
// The jump goes to GameSettings::IsHost 0x4318a0: probably a constructor the
// linker folded with it (identical bytes); kept as it is.
std::uint32_t __cdecl StaticInit_7a7a18_470e00() { return JumpWithThis(CallAddress(S3RE_CALL(0x004318a0, game::GameSettings_IsHost)), S3RE_DATA(0x7a7a18)); }  // raw-ok
S3RE_HOOK(0x00470e00, StaticInit_7a7a18_470e00, StubFn, Original_StaticInit_7a7a18_470e00, StaticInit_7a7a18_470e00);
std::uint32_t __cdecl StaticInit_7e33f8() { return JumpWithThis(CallAddress(S3RE_CALL(0x00597070, game::AI_WrappedPos_Construct)), S3RE_DATA(0x7e33f8)); }  // raw-ok
S3RE_HOOK(0x0058e160, StaticInit_7e33f8, StubFn, Original_StaticInit_7e33f8, StaticInit_7e33f8);
std::uint32_t __cdecl StaticInit_7e5ef8() { return JumpWithThis(CallAddress(S3RE_CALL(0x0055b6b0, game::AI_Census_Construct)), S3RE_DATA(0x7e5ef8)); }  // raw-ok
S3RE_HOOK(0x0058f820, StaticInit_7e5ef8, StubFn, Original_StaticInit_7e5ef8, StaticInit_7e5ef8);
std::uint32_t __cdecl StaticInit_7e5de8() { return JumpWithThis(CallAddress(S3RE_CALL(0x00590870, game::AI_InitBattleSpellSlots)), S3RE_DATA(0x7e5de8)); }  // raw-ok
S3RE_HOOK(0x0058f840, StaticInit_7e5de8, StubFn, Original_StaticInit_7e5de8, StaticInit_7e5de8);
std::uint32_t __cdecl StaticInit_7e58c8() { return JumpWithThis(CallAddress(S3RE_CALL(0x00593f40, game::AI_ArmyState_ArmyState)), S3RE_DATA(0x7e58c8)); }  // raw-ok
S3RE_HOOK(0x0058f880, StaticInit_7e58c8, StubFn, Original_StaticInit_7e58c8, StaticInit_7e58c8);
std::uint32_t __cdecl StaticInit_7e37d0() { return JumpWithThis(CallAddress(S3RE_CALL(0x00591c10, game::AI_Army_Army)), S3RE_DATA(0x7e37d0)); }  // raw-ok
S3RE_HOOK(0x0058f8a0, StaticInit_7e37d0, StubFn, Original_StaticInit_7e37d0, StaticInit_7e37d0);

// b2-part2: the atexit destructor stub 0x60e480 (a start Ghidra missed),
// registered by Win32::CThread::Execute's guarded static initialization at
// 0x60e353 when it first catches a structured exception.
// Purpose: Destroys the static CStructuredException 0x7e8e30 (the copy
// CThread::Execute keeps of a caught structured exception) at program exit.
std::uint32_t __cdecl StaticDtor_7e8e30() { return JumpWithThis(CallAddress(S3RE_CALL(0x0060e490, game::Win32_CStructuredException_Destroy)), S3RE_DATA(0x7e8e30)); }  // raw-ok
S3RE_HOOK(0x0060e480, StaticDtor_7e8e30, StubFn, Original_StaticDtor_7e8e30, StaticDtor_7e8e30);

// --- ctor call with two constant arguments ---------------------------------

// Purpose: Constructs the global WCValOrderedVector<HFONT> 0x7a8048 at
// program start (WCValOrderedVector(10, 5): initial size and growth step).
std::uint32_t __cdecl StaticInit_7a8048() { return CallWithThis(CallAddress(S3RE_CALL(0x00427d60, watcom::VectorConstructor_427d60)), S3RE_DATA(0x7a8048), 10, 5); }  // raw-ok
S3RE_HOOK(0x004155d0, StaticInit_7a8048, StubFn, Original_StaticInit_7a8048, StaticInit_7a8048);
// Purpose: Constructs the CD-audio skip-list dictionary 0x7e9180 at program
// start (the Watcom constructor's arguments 3 and 8).
std::uint32_t __cdecl StaticInit_7e9180() { return CallWithThis(CallAddress(S3RE_CALL(0x00616020, watcom::SkipDictConstructor_616020)), S3RE_DATA(0x7e9180), 3, 8); }  // raw-ok
S3RE_HOOK(0x00615b90, StaticInit_7e9180, StubFn, Original_StaticInit_7e9180, StaticInit_7e9180);

// --- guarded destructor stubs ----------------------------------------------

// Purpose (each): Destroys a global at program exit, once (a guard bit
// makes a second call do nothing).
void __cdecl StaticDtor_at_4155f0() { GuardedDestroy(S3RE_DATA(0x7a8040), CallAddress(S3RE_CALL(0x00427de0, watcom::VectorDestructor_427de0)), S3RE_DATA(0x7a8048)); }  // raw-ok
S3RE_HOOK(0x004155f0, StaticDtor_at_4155f0, VoidStubFn, Original_StaticDtor_at_4155f0, StaticDtor_at_4155f0);
void __cdecl StaticDtor_at_615bb0() { GuardedDestroy(S3RE_DATA(0x7e9200), CallAddress(S3RE_CALL(0x00616050, watcom::SkipListDestructor_616050)), S3RE_DATA(0x7e9180)); }  // raw-ok
S3RE_HOOK(0x00615bb0, StaticDtor_at_615bb0, VoidStubFn, Original_StaticDtor_at_615bb0, StaticDtor_at_615bb0);

// --- eh vector constructor / destructor iterators --------------------------

// Purpose: Constructs the 20 player info records (g_playerInfo 0x7acfa8,
// 0x44 bytes each: ctor 0x5469a0, dtor PlayerInfo::~PlayerInfo 0x5469c0).
std::uint32_t __cdecl StaticInit_7acfa8() {
    return EhVectorConstruct(S3RE_DATA(0x7acfa8), 0x44, kPlayerCount, CallAddress(S3RE_CALL(0x005469a0, PlayerScore_ConstructVector)),  // raw-ok
                             CallAddress(S3RE_CALL(0x005469c0, PlayerInfo_Destroy)));  // raw-ok
}
S3RE_HOOK(0x00546950, StaticInit_7acfa8, StubFn, Original_StaticInit_7acfa8, StaticInit_7acfa8);
// Purpose: Destroys the 20 player info records at program exit.
std::uint32_t __cdecl StaticDtor_at_546980() { return EhVectorDestroy(S3RE_DATA(0x7acfa8), 0x44, kPlayerCount, CallAddress(S3RE_CALL(0x005469c0, PlayerInfo_Destroy))); }  // raw-ok
S3RE_HOOK(0x00546980, StaticDtor_at_546980, StubFn, Original_StaticDtor_at_546980, StaticDtor_at_546980);

// Purpose: Constructs the AI's 20 per-player hunter vectors (0x7e3688, 16
// bytes each: ctor 0x58f910, dtor 0x596540).
std::uint32_t __cdecl StaticInit_7e3688() {
    return EhVectorConstruct(S3RE_DATA(0x7e3688), 16, kPlayerCount, CallAddress(S3RE_CALL(0x0058f910, AiPairVector_Construct)),  // raw-ok
                             CallAddress(S3RE_CALL(0x00596540, AiPairVector_Destroy)));  // raw-ok
}
S3RE_HOOK(0x0058f8c0, StaticInit_7e3688, StubFn, Original_StaticInit_7e3688, StaticInit_7e3688);
// Purpose: Destroys the hunter vectors at program exit.
std::uint32_t __cdecl StaticDtor_at_58f8f0() { return EhVectorDestroy(S3RE_DATA(0x7e3688), 16, kPlayerCount, CallAddress(S3RE_CALL(0x00596540, AiPairVector_Destroy))); }  // raw-ok
S3RE_HOOK(0x0058f8f0, StaticDtor_at_58f8f0, StubFn, Original_StaticDtor_at_58f8f0, StaticDtor_at_58f8f0);

// Purpose: Constructs the AI's 20 per-player catapult vectors (0x7e7a20).
std::uint32_t __cdecl StaticInit_7e7a20() {
    return EhVectorConstruct(S3RE_DATA(0x7e7a20), 16, kPlayerCount, CallAddress(S3RE_CALL(0x0058f910, AiPairVector_Construct)),  // raw-ok
                             CallAddress(S3RE_CALL(0x00596540, AiPairVector_Destroy)));  // raw-ok
}
S3RE_HOOK(0x0058f940, StaticInit_7e7a20, StubFn, Original_StaticInit_7e7a20, StaticInit_7e7a20);
// Purpose: Destroys the catapult vectors at program exit.
std::uint32_t __cdecl StaticDtor_at_58f970() { return EhVectorDestroy(S3RE_DATA(0x7e7a20), 16, kPlayerCount, CallAddress(S3RE_CALL(0x00596540, AiPairVector_Destroy))); }  // raw-ok
S3RE_HOOK(0x0058f970, StaticDtor_at_58f970, StubFn, Original_StaticDtor_at_58f970, StaticDtor_at_58f970);

// --- PlayerInfo::~PlayerInfo (0x5469c0) -------------------------------------

using PlayerInfoDestroyFn = void(__fastcall*)(game::PlayerInfo* self, void* edx);

// Purpose: Destructor of one player info record (the eh vector iterators
// above pass it): destroys the name string. The original has
// std::string::~string 0x401b60 inlined, instruction for instruction; EAX
// is a leftover nobody reads.
void __fastcall PlayerInfo_Destroy(game::PlayerInfo* self, void* /*edx*/) {
    String_Destroy(&self->name, nullptr);
}
S3RE_HOOK(0x005469c0, PlayerInfo_Destroy, PlayerInfoDestroyFn, Original_PlayerInfo_Destroy, PlayerInfo_Destroy);

// --- constant and rand() stores ---------------------------------------------

// Purpose: Initializes the AI's enemy-search limit (g_aiEnemySearch's first
// dword) to 500 at program start.
void __cdecl StaticInit_at_58f860() { game::g_aiEnemySearch = 500; }
S3RE_HOOK(0x0058f860, StaticInit_at_58f860, VoidStubFn, Original_StaticInit_at_58f860, StaticInit_at_58f860);

// Purpose: The initializer of a global whose dynamic initialization
// compiled to nothing (a bare `ret`; its table entry 0x589820 jumps here),
// probably a constructor the compiler inlined away (stubs-s1).
void __cdecl StaticInit_at_589830() {}
S3RE_HOOK(0x00589830, StaticInit_at_589830, VoidStubFn, Original_StaticInit_at_589830, StaticInit_at_589830);

// Purpose: Empties the credits' font list (head 0x7e8630, Credits::TextStyle
// nodes with their HFONTs) at program start.
void __cdecl Credits_FontCache_FontCache() { *reinterpret_cast<volatile std::uint32_t*>(S3RE_DATA(0x7e8630)) = 0; }  // raw-ok
S3RE_HOOK(0x005a0930, Credits_FontCache_FontCache, VoidStubFn, Original_Credits_FontCache_FontCache,
          Credits_FontCache_FontCache);

// Purpose: Seeds the Watcom skip lists' random level bits with the CRT's
// rand() at program start; returns the value (EAX after the store).
std::uint32_t __cdecl StaticInit_at_60b9e0() {
    const std::uint32_t value = S3RE_CALL(kRand, Crt_rand)();
    game::g_skipListRandomBits = value;
    return value;
}
S3RE_HOOK(0x0060b9e0, StaticInit_at_60b9e0, StubFn, Original_StaticInit_at_60b9e0, StaticInit_at_60b9e0);

// --- the CRT iostream objects' destructor stubs -----------------------------

namespace {

// `push esi; mov esi, g; mov ecx, esi; call 0x61c88b; mov ecx, esi; call
// ios::~ios 0x61cb9e`: the stream part's destructor, then the ios base's.
std::uint32_t DestroyStream(std::uintptr_t self) {
    JumpWithThis(CallAddress(S3RE_CALL(0x0061c88b, old_ios::Host_OstreamWithassign_Dtor)), self);
    return JumpWithThis(CallAddress(S3RE_CALL(0x0061cb9e, old_ios::Host_Ios_Dtor)), self);
}

}  // namespace

// Purpose (each): Destroys one of the CRT's standard stream objects at
// program exit.
std::uint32_t __cdecl StaticDtor_at_61ca65() { return DestroyStream(S3RE_DATA(0x7e9238)); }  // raw-ok
S3RE_HOOK(0x0061ca65, StaticDtor_at_61ca65, StubFn, Original_StaticDtor_at_61ca65, StaticDtor_at_61ca65);
std::uint32_t __cdecl StaticDtor_at_61d677() { return DestroyStream(S3RE_DATA(0x7e92d8)); }  // raw-ok
S3RE_HOOK(0x0061d677, StaticDtor_at_61d677, StubFn, Original_StaticDtor_at_61d677, StaticDtor_at_61d677);

// --- an initializer-table entry of two guarded statics ----------------------

// Purpose: The CRT's entry for two function-local statics with empty
// destructors: marks each as constructed (guard bits 0x7e9724 / 0x7e9725)
// and registers its destructor (0x61e6ca, then a tail call of 0x61e6d6).
std::uint32_t __cdecl StaticInitEntry_at_61e6a0() {
    GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(S3RE_CALL(0x0061e6ca, AtexitReg_61e6ca)));         // raw-ok
    return GuardThenJump(S3RE_DATA(0x7e9725), CallAddress(S3RE_CALL(0x0061e6d6, AtexitReg_61e6d6)));  // raw-ok
}
S3RE_HOOK(0x0061e6a0, StaticInitEntry_at_61e6a0, StubFn, Original_StaticInitEntry_at_61e6a0,
          StaticInitEntry_at_61e6a0);

// --- Win32::CThread::Execute through the virtual base (0x60f000) ------------

using VbaseExecuteFn = std::uint32_t(__fastcall*)(std::uint8_t* self, void* edx);

// Purpose: Runs a thread object's Win32::CThread::Execute 0x60e2d0 from a
// pointer to its derived part: this - 12 holds the vbtable, whose second
// entry is the offset of the CThread virtual base (WinMain calls it).
std::uint32_t __fastcall CThread_ExecuteVbase(std::uint8_t* self, void* /*edx*/) {
    std::uint8_t* const vbtableHolder = self - 12;
    const auto* const vbtable = *reinterpret_cast<const std::int32_t* const*>(vbtableHolder);
    return JumpWithThis(CallAddress(S3RE_CALL(0x0060e2d0, game::Win32_CThread_Execute)), reinterpret_cast<std::uintptr_t>(vbtableHolder + vbtable[1]));
}
S3RE_HOOK(0x0060f000, CThread_ExecuteVbase, VbaseExecuteFn, Original_CThread_ExecuteVbase, CThread_ExecuteVbase);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
//
// Every stub runs as original (trampoline) and as ours with each function it
// calls replaced by a recorder (test::ScopedJump over its first bytes): the
// recorded calls (callee, ECX for thiscall callees, arguments), the EAX the
// stub returns (the recorders return a value per call) and the guard bytes
// and globals it writes are compared. The guard bytes are run from 0, 1 and
// two other values; everything is restored afterwards.

namespace {

struct RecordedCall {
    std::uintptr_t callee;
    std::uintptr_t self;  // ECX for thiscall callees, 0 otherwise
    std::uint32_t args[5];
    bool operator==(const RecordedCall& other) const {
        return callee == other.callee && self == other.self && std::memcmp(args, other.args, sizeof args) == 0;
    }
};

std::vector<RecordedCall>& Calls() {
    static std::vector<RecordedCall> calls;
    return calls;
}

std::uint32_t Record(std::uintptr_t callee, std::uintptr_t self, std::initializer_list<std::uint32_t> args) {
    RecordedCall call{callee, self, {}};
    std::size_t i = 0;
    for (std::uint32_t arg : args) {
        call.args[i++] = arg;
    }
    Calls().push_back(call);
    return 0x51000000u + static_cast<std::uint32_t>(callee & 0xffff) * 16 + static_cast<std::uint32_t>(Calls().size());
}

template <std::uintptr_t A>
std::uint32_t __fastcall ThisRecorder0(void* self, void* /*edx*/) {
    return Record(A, reinterpret_cast<std::uintptr_t>(self), {});
}
template <std::uintptr_t A>
std::uint32_t __fastcall ThisRecorder2(void* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2) {
    return Record(A, reinterpret_cast<std::uintptr_t>(self), {a1, a2});
}
template <std::uintptr_t A>
std::uint32_t __cdecl CdeclRecorder0() {
    return Record(A, 0, {});
}
template <std::uintptr_t A>
std::uint32_t __stdcall StdcallRecorder4(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4) {
    return Record(A, 0, {a1, a2, a3, a4});
}
template <std::uintptr_t A>
std::uint32_t __stdcall StdcallRecorder5(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                         std::uint32_t a5) {
    return Record(A, 0, {a1, a2, a3, a4, a5});
}

template <typename Fn>
const void* Target(Fn fn) {
    return reinterpret_cast<const void*>(fn);
}

struct Callee {
    std::uintptr_t address;
    const void* recorder;
};

struct OtherStubCase {
    const char* name;
    const void* original;  // the Original_ variable (a StubFn or VoidStubFn)
    const void* ours;
    bool returnsValue;
    std::vector<Callee> callees;
    std::vector<std::uintptr_t> guards;  // guard bytes, run from several values
    std::vector<std::uintptr_t> dwords;  // globals the stub stores
};

struct Outcome {
    std::uint32_t eax;
    std::vector<RecordedCall> calls;
    std::vector<std::uint8_t> guards;
    std::vector<std::uint32_t> dwords;
    bool operator==(const Outcome& other) const {
        return eax == other.eax && calls == other.calls && guards == other.guards && dwords == other.dwords;
    }
};

auto* Byte(std::uintptr_t address) { return reinterpret_cast<volatile std::uint8_t*>(address); }    // raw-ok
auto* Dword(std::uintptr_t address) { return reinterpret_cast<volatile std::uint32_t*>(address); }  // raw-ok

Outcome RunStub(const OtherStubCase& c, StubFn fn, std::uint8_t start) {
    for (std::size_t i = 0; i < c.guards.size(); ++i) {
        *Byte(c.guards[i]) = static_cast<std::uint8_t>(start + 0x37 * i);  // the second guard from another value
    }
    for (std::uintptr_t address : c.dwords) {
        *Dword(address) = 0xDEADBEEF;
    }
    Calls().clear();
    Outcome out{};
    out.eax = fn();
    if (!c.returnsValue) {
        out.eax = 0;
    }
    out.calls = Calls();
    for (std::uintptr_t address : c.guards) {
        out.guards.push_back(static_cast<std::uint8_t>(*Byte(address)));
    }
    for (std::uintptr_t address : c.dwords) {
        out.dwords.push_back(static_cast<std::uint32_t>(*Dword(address)));
    }
    return out;
}

void CompareOtherStub(test::Context& ctx, const OtherStubCase& c, bool wrong) {
    std::vector<std::unique_ptr<test::ScopedJump>> jumps;
    for (const Callee& callee : c.callees) {
        jumps.push_back(std::make_unique<test::ScopedJump>(callee.address, callee.recorder));
    }
    std::vector<std::uint8_t> savedGuards;
    for (std::uintptr_t address : c.guards) {
        savedGuards.push_back(static_cast<std::uint8_t>(*Byte(address)));
    }
    std::vector<std::uint32_t> savedDwords;
    for (std::uintptr_t address : c.dwords) {
        savedDwords.push_back(static_cast<std::uint32_t>(*Dword(address)));
    }
    const StubFn original = *static_cast<const StubFn*>(c.original);
    const auto ours = reinterpret_cast<StubFn>(const_cast<void*>(c.ours));
    for (std::uint8_t start : {std::uint8_t{0x00}, std::uint8_t{0x01}, std::uint8_t{0xA6}, std::uint8_t{0x5B}}) {
        const Outcome expected = RunStub(c, original, start);
        Outcome actual = RunStub(c, ours, start);
        if (wrong) {  // wrong: the last call's first argument (or the result) off by one
            if (!actual.calls.empty()) {
                actual.calls.back().args[0] += 1;
            } else {
                actual.eax += 1;
                if (!actual.dwords.empty()) {
                    actual.dwords[0] += 1;
                }
            }
        }
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__, "  %s from 0x%02x: eax 0x%08x vs 0x%08x, %u vs %u calls", c.name, start,
                     expected.eax, actual.eax, static_cast<unsigned>(expected.calls.size()),
                     static_cast<unsigned>(actual.calls.size()));
            break;
        }
        if (c.guards.empty()) {
            break;  // nothing depends on the start value
        }
    }
    for (std::size_t i = 0; i < c.guards.size(); ++i) {
        *Byte(c.guards[i]) = savedGuards[i];
    }
    for (std::size_t i = 0; i < c.dwords.size(); ++i) {
        *Dword(c.dwords[i]) = savedDwords[i];
    }
    Calls().clear();
}

#define S3RE_STUB(name) &Original_##name, reinterpret_cast<const void*>(&name)

std::vector<OtherStubCase> OtherStubCases() {
    const auto ctorJump = [](const char* name, const void* original, const void* ours, Callee ctor) {
        return OtherStubCase{name, original, ours, true, {ctor}, {}, {}};
    };
    return {
        ctorJump("StaticInit_7a7c80", S3RE_STUB(StaticInit_7a7c80), {0x00523540, Target(&ThisRecorder0<0x00523540>)}),
        ctorJump("StaticInit_7a7af0", S3RE_STUB(StaticInit_7a7af0), {0x0040d170, Target(&ThisRecorder0<0x0040d170>)}),
        ctorJump("StaticInit_7a7a18", S3RE_STUB(StaticInit_7a7a18), {0x00431780, Target(&ThisRecorder0<0x00431780>)}),
        ctorJump("StaticInit_7a7a00", S3RE_STUB(StaticInit_7a7a00), {0x006154c0, Target(&ThisRecorder0<0x006154c0>)}),
        ctorJump("StaticInit_7a7a18_470e00", S3RE_STUB(StaticInit_7a7a18_470e00),
                 {0x004318a0, Target(&ThisRecorder0<0x004318a0>)}),
        ctorJump("StaticInit_7e33f8", S3RE_STUB(StaticInit_7e33f8), {0x00597070, Target(&ThisRecorder0<0x00597070>)}),
        ctorJump("StaticInit_7e5ef8", S3RE_STUB(StaticInit_7e5ef8), {0x0055b6b0, Target(&ThisRecorder0<0x0055b6b0>)}),
        ctorJump("StaticInit_7e5de8", S3RE_STUB(StaticInit_7e5de8), {0x00590870, Target(&ThisRecorder0<0x00590870>)}),
        ctorJump("StaticInit_7e58c8", S3RE_STUB(StaticInit_7e58c8), {0x00593f40, Target(&ThisRecorder0<0x00593f40>)}),
        ctorJump("StaticInit_7e37d0", S3RE_STUB(StaticInit_7e37d0), {0x00591c10, Target(&ThisRecorder0<0x00591c10>)}),
        ctorJump("StaticInit_7a8048", S3RE_STUB(StaticInit_7a8048), {0x00427d60, Target(&ThisRecorder2<0x00427d60>)}),
        ctorJump("StaticInit_7e9180", S3RE_STUB(StaticInit_7e9180), {0x00616020, Target(&ThisRecorder2<0x00616020>)}),
        ctorJump("StaticDtor_7e8e30", S3RE_STUB(StaticDtor_7e8e30), {0x0060e490, Target(&ThisRecorder0<0x0060e490>)}),
        {"StaticDtor_at_4155f0", S3RE_STUB(StaticDtor_at_4155f0), false,
         {{0x00427de0, Target(&ThisRecorder0<0x00427de0>)}}, {0x7a8040}, {}},  // raw-ok
        {"StaticDtor_at_615bb0", S3RE_STUB(StaticDtor_at_615bb0), false,
         {{0x00616050, Target(&ThisRecorder0<0x00616050>)}}, {0x7e9200}, {}},  // raw-ok
        {"StaticInit_7acfa8", S3RE_STUB(StaticInit_7acfa8), true,
         {{kEhVectorConstructor, Target(&StdcallRecorder5<kEhVectorConstructor>)}}, {}, {}},
        {"StaticDtor_at_546980", S3RE_STUB(StaticDtor_at_546980), true,
         {{kEhVectorDestructor, Target(&StdcallRecorder4<kEhVectorDestructor>)}}, {}, {}},
        {"StaticInit_7e3688", S3RE_STUB(StaticInit_7e3688), true,
         {{kEhVectorConstructor, Target(&StdcallRecorder5<kEhVectorConstructor>)}}, {}, {}},
        {"StaticDtor_at_58f8f0", S3RE_STUB(StaticDtor_at_58f8f0), true,
         {{kEhVectorDestructor, Target(&StdcallRecorder4<kEhVectorDestructor>)}}, {}, {}},
        {"StaticInit_7e7a20", S3RE_STUB(StaticInit_7e7a20), true,
         {{kEhVectorConstructor, Target(&StdcallRecorder5<kEhVectorConstructor>)}}, {}, {}},
        {"StaticDtor_at_58f970", S3RE_STUB(StaticDtor_at_58f970), true,
         {{kEhVectorDestructor, Target(&StdcallRecorder4<kEhVectorDestructor>)}}, {}, {}},
        {"StaticInit_at_58f860", S3RE_STUB(StaticInit_at_58f860), false, {}, {}, {game::g_aiEnemySearch.address()}},
        {"StaticInit_at_589830", S3RE_STUB(StaticInit_at_589830), false, {}, {}, {}},
        {"Credits_FontCache_FontCache", S3RE_STUB(Credits_FontCache_FontCache), false, {}, {}, {0x7e8630}},  // raw-ok
        {"StaticInit_at_60b9e0", S3RE_STUB(StaticInit_at_60b9e0), true, {{kRand, Target(&CdeclRecorder0<kRand>)}}, {},
         {game::g_skipListRandomBits.address()}},
        {"StaticDtor_at_61ca65", S3RE_STUB(StaticDtor_at_61ca65), true,
         {{0x0061c88b, Target(&ThisRecorder0<0x0061c88b>)}, {0x0061cb9e, Target(&ThisRecorder0<0x0061cb9e>)}}, {}, {}},
        {"StaticDtor_at_61d677", S3RE_STUB(StaticDtor_at_61d677), true,
         {{0x0061c88b, Target(&ThisRecorder0<0x0061c88b>)}, {0x0061cb9e, Target(&ThisRecorder0<0x0061cb9e>)}}, {}, {}},
        {"StaticInitEntry_at_61e6a0", S3RE_STUB(StaticInitEntry_at_61e6a0), true,
         {{0x0061e6ca, Target(&CdeclRecorder0<0x0061e6ca>)}, {0x0061e6d6, Target(&CdeclRecorder0<0x0061e6d6>)}},
         {0x7e9724, 0x7e9725}, {}},  // raw-ok
    };
}

#undef S3RE_STUB

void CompareOtherStubs(test::Context& ctx, bool wrong) {
    for (const OtherStubCase& c : OtherStubCases()) {
        CompareOtherStub(ctx, c, wrong);
    }
}

// CThread_ExecuteVbase on a fake object: a vbtable pointer at this - 12
// whose second entry is the virtual base's offset.
void CompareVbase(test::Context& ctx, bool wrong) {
    test::ScopedJump jump(0x0060e2d0, Target(&ThisRecorder0<0x0060e2d0>));
    for (std::int32_t offset : {0, 12, 0x20, 0xb8, -0x40, 0x7c}) {
        alignas(4) std::uint8_t object[0x200] = {};
        const std::int32_t vbtable[2] = {0, offset};
        const std::int32_t* const vbtablePointer = vbtable;
        std::memcpy(object + 0x100 - 12, &vbtablePointer, 4);
        std::uint8_t* const self = object + 0x100;
        Calls().clear();
        const std::uint32_t expectedEax = Original_CThread_ExecuteVbase(self, nullptr);
        const std::vector<RecordedCall> expected = Calls();
        Calls().clear();
        const std::uint32_t actualEax = CThread_ExecuteVbase(self, nullptr);
        std::vector<RecordedCall> actual = Calls();
        if (wrong && !actual.empty()) {
            actual.back().self += 4;  // wrong: the vbtable's first entry
        }
        if (!S3RE_EXPECT(expected == actual && expectedEax == actualEax && expected.size() == 1)) {
            ctx.Fail(__FILE__, __LINE__, "  vbase offset %d", offset);
            break;
        }
    }
    Calls().clear();
}

struct DestroyedString {
    std::uint32_t len;
    std::uint32_t res;
    bool null;
    bool operator==(const DestroyedString& other) const {
        return len == other.len && res == other.res && null == other.null;
    }
};

// PlayerInfo::~PlayerInfo on a record made by the test: the name's length,
// capacity and buffer afterwards (the buffer itself is freed or released).
void ComparePlayerInfoDestroy(test::Context& ctx, bool wrong) {
    static const char* const kTexts[] = {"", "x", "player name", "a much longer player name of thirty-odd chars"};
    for (const char* text : kTexts) {
        for (bool shared : {false, true}) {
            alignas(4) std::uint8_t records[2][sizeof(game::PlayerInfo)] = {};
            auto* const first = reinterpret_cast<game::PlayerInfo*>(records[0]);
            auto* const second = reinterpret_cast<game::PlayerInfo*>(records[1]);
            const auto make = [&] {
                StringFromChars(reinterpret_cast<std::uintptr_t>(&first->name), reinterpret_cast<std::uintptr_t>(text));
                if (shared) {  // a second record holding the same buffer (copy-on-write count byte)
                    std::memcpy(&second->name, &first->name, sizeof(String));
                    if (first->name.ptr != nullptr) {
                        first->name.ptr[-1] = static_cast<char>(first->name.ptr[-1] + 1);
                    }
                }
            };
            make();
            Original_PlayerInfo_Destroy(first, nullptr);
            const DestroyedString expected{first->name.len, first->name.res, first->name.ptr == nullptr};
            const int expectedCount = shared && second->name.ptr != nullptr ? second->name.ptr[-1] : 0;
            if (shared) {
                String_Destroy(&second->name, nullptr);
            }
            make();
            PlayerInfo_Destroy(first, nullptr);
            DestroyedString actual{first->name.len, first->name.res, first->name.ptr == nullptr};
            const int actualCount = shared && second->name.ptr != nullptr ? second->name.ptr[-1] : 0;
            if (shared) {
                String_Destroy(&second->name, nullptr);
            }
            if (wrong) {
                actual.null = !actual.null;
            }
            if (!S3RE_EXPECT(expected == actual && expectedCount == actualCount)) {
                ctx.Fail(__FILE__, __LINE__, "  \"%s\" shared %d", text, shared ? 1 : 0);
                return;
            }
        }
    }
}

template <typename Compare>
void ExpectCaught(test::Context& ctx, Compare compare) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    compare(probe);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace

S3RE_TEST(StaticOtherStubs_MatchOriginal) {
    CompareOtherStubs(ctx, false);
    CompareVbase(ctx, false);
    ComparePlayerInfoDestroy(ctx, false);
}

S3RE_TEST(StaticOtherStubs_ComparisonDetectsWrongImplementation) {
    ExpectCaught(ctx, [](test::Context& probe) {
        // every case must catch its wrong variant
        for (const OtherStubCase& c : OtherStubCases()) {
            test::Context one(probe.name(), 1, /*quiet=*/true);
            CompareOtherStub(one, c, true);
            if (one.failures() == 0) {
                return;  // not caught: the probe stays clean and the outer check fails
            }
        }
        probe.Fail(__FILE__, __LINE__, "all caught");
    });
    ExpectCaught(ctx, [](test::Context& probe) { CompareVbase(probe, true); });
    ExpectCaught(ctx, [](test::Context& probe) { ComparePlayerInfoDestroy(probe, true); });
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
