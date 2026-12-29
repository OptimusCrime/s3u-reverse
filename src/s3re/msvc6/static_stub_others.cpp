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

#include "common/word_size.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/crt_eh_vector.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/not_in_64bit.h"
#include "msvc6/static_stub_callees.h"
#include "msvc6/static_stubs.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <vector>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h). The eh vector
// iterators (msvc6/crt_eh_vector.h) are called with this file's types
// (addresses as integers, EAX read after the call); ours are void with typed
// pointers.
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
bool ClaimGuard(volatile std::uint8_t& guard) {
    const std::uint8_t value = guard;
    if ((value & 1) != 0) {
        return false;
    }
    guard = static_cast<std::uint8_t>(value | 1);
    return true;
}

// A destructor stub guarded like a function-local static: destroys the
// global only on its first call. The stubs return nothing (exit() ignores
// EAX; the original leaves AL = 1 and the rest of EAX as it was).
void GuardedDestroy(volatile std::uint8_t& guard, std::uintptr_t dtor, std::uintptr_t self) {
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
void __cdecl StaticDtor_at_4155f0() { GuardedDestroy(game::g_dialogFontHandlesDestroyed.get(), CallAddress(S3RE_CALL(0x00427de0, watcom::VectorDestructor_427de0)), S3RE_DATA(0x7a8048)); }  // raw-ok
S3RE_HOOK(0x004155f0, StaticDtor_at_4155f0, VoidStubFn, Original_StaticDtor_at_4155f0, StaticDtor_at_4155f0);
void __cdecl StaticDtor_at_615bb0() { GuardedDestroy(game::g_cdAudioWindowsDestroyed.get(), CallAddress(S3RE_CALL(0x00616050, watcom::SkipListDestructor_616050)), S3RE_DATA(0x7e9180)); }  // raw-ok
S3RE_HOOK(0x00615bb0, StaticDtor_at_615bb0, VoidStubFn, Original_StaticDtor_at_615bb0, StaticDtor_at_615bb0);

// --- eh vector constructor / destructor iterators --------------------------

// Purpose: Constructs the 20 player info records (g_playerInfo 0x7acfa8,
// 0x44 bytes each: ctor 0x5469a0, dtor PlayerInfo::~PlayerInfo 0x5469c0).
std::uint32_t __cdecl StaticInit_7acfa8() {
    return EhVectorConstruct(S3RE_DATA(0x7acfa8), sizeof(game::PlayerInfo), kPlayerCount, CallAddress(S3RE_CALL(0x005469a0, PlayerInfo_Construct)),  // raw-ok
                             CallAddress(S3RE_CALL(0x005469c0, PlayerInfo_Destroy)));  // raw-ok
}
S3RE_HOOK(0x00546950, StaticInit_7acfa8, StubFn, Original_StaticInit_7acfa8, StaticInit_7acfa8);
// Purpose: Destroys the 20 player info records at program exit.
std::uint32_t __cdecl StaticDtor_at_546980() { return EhVectorDestroy(S3RE_DATA(0x7acfa8), sizeof(game::PlayerInfo), kPlayerCount, CallAddress(S3RE_CALL(0x005469c0, PlayerInfo_Destroy))); }  // raw-ok
S3RE_HOOK(0x00546980, StaticDtor_at_546980, StubFn, Original_StaticDtor_at_546980, StaticDtor_at_546980);

// Purpose: Constructs the AI's 20 per-player hunter vectors (0x7e3688, 16
// bytes each: ctor 0x58f910, dtor 0x596540).
std::uint32_t __cdecl StaticInit_7e3688() {
    return EhVectorConstruct(S3RE_DATA(0x7e3688), sizeof(game::ai::AiHunterVector), kPlayerCount, CallAddress(S3RE_CALL(0x0058f910, AiPairVector_Construct)),  // raw-ok
                             CallAddress(S3RE_CALL(0x00596540, AiPairVector_Destroy)));  // raw-ok
}
S3RE_HOOK(0x0058f8c0, StaticInit_7e3688, StubFn, Original_StaticInit_7e3688, StaticInit_7e3688);
// Purpose: Destroys the hunter vectors at program exit.
std::uint32_t __cdecl StaticDtor_at_58f8f0() { return EhVectorDestroy(S3RE_DATA(0x7e3688), sizeof(game::ai::AiHunterVector), kPlayerCount, CallAddress(S3RE_CALL(0x00596540, AiPairVector_Destroy))); }  // raw-ok
S3RE_HOOK(0x0058f8f0, StaticDtor_at_58f8f0, StubFn, Original_StaticDtor_at_58f8f0, StaticDtor_at_58f8f0);

// Purpose: Constructs the AI's 20 per-player catapult vectors (0x7e7a20).
std::uint32_t __cdecl StaticInit_7e7a20() {
    return EhVectorConstruct(S3RE_DATA(0x7e7a20), sizeof(game::ai::AiCatapultVector), kPlayerCount, CallAddress(S3RE_CALL(0x0058f910, AiPairVector_Construct)),  // raw-ok
                             CallAddress(S3RE_CALL(0x00596540, AiPairVector_Destroy)));  // raw-ok
}
S3RE_HOOK(0x0058f940, StaticInit_7e7a20, StubFn, Original_StaticInit_7e7a20, StaticInit_7e7a20);
// Purpose: Destroys the catapult vectors at program exit.
std::uint32_t __cdecl StaticDtor_at_58f970() { return EhVectorDestroy(S3RE_DATA(0x7e7a20), sizeof(game::ai::AiCatapultVector), kPlayerCount, CallAddress(S3RE_CALL(0x00596540, AiPairVector_Destroy))); }  // raw-ok
S3RE_HOOK(0x0058f970, StaticDtor_at_58f970, StubFn, Original_StaticDtor_at_58f970, StaticDtor_at_58f970);

// --- PlayerInfo::~PlayerInfo (0x5469c0) -------------------------------------

// Purpose: Destructor of one player info record (the eh vector iterators
// above pass it): destroys the name string. The original has
// std::string::~string 0x401b60 inlined, instruction for instruction; EAX
// is a leftover nobody reads.
void __fastcall PlayerInfo_Destroy(game::PlayerInfo* self, void* /*edx*/) {
    String_Destroy(&self->name, nullptr);
}
using PlayerInfoDestroyFn = decltype(&PlayerInfo_Destroy);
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
void __cdecl Credits_FontCache_FontCache() { game::g_creditsFontCache = nullptr; }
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
// The stubs leave ~ios's EAX, which exit() ignores.
void DestroyStream(old_ios::OstreamWithassign* stream) {
    old_ios::DestroyWholeStream(stream, S3RE_CALL(0x0061c88b, old_ios::Host_OstreamWithassign_Dtor),
                                S3RE_CALL(0x0061cb9e, old_ios::Host_Ios_Dtor));
}

}  // namespace

// Purpose (each): Destroys one of the CRT's standard stream objects at
// program exit.
void __cdecl StaticDtor_at_61ca65() { DestroyStream(&game::g_cout.get()); }
S3RE_HOOK(0x0061ca65, StaticDtor_at_61ca65, VoidStubFn, Original_StaticDtor_at_61ca65, StaticDtor_at_61ca65);
void __cdecl StaticDtor_at_61d677() { DestroyStream(&game::g_cerr.get()); }
S3RE_HOOK(0x0061d677, StaticDtor_at_61d677, VoidStubFn, Original_StaticDtor_at_61d677, StaticDtor_at_61d677);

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

// Purpose: Runs a thread object's Win32::CThread::Execute 0x60e2d0 from a
// pointer to its derived part: this - 12 holds the vbtable, whose second
// entry is the offset of the CThread virtual base (WinMain calls it).
std::uint32_t __fastcall CThread_ExecuteVbase([[maybe_unused]] std::uint8_t* self, void* /*edx*/) {
    NotIn64Bit("CThread_ExecuteVbase");  // (WinMain's 64-bit version calls Execute itself)
}
using VbaseExecuteFn = decltype(&CThread_ExecuteVbase);
S3RE_HOOK(0x0060f000, CThread_ExecuteVbase, VbaseExecuteFn, Original_CThread_ExecuteVbase, CThread_ExecuteVbase);

}  // namespace s3re::msvc6
