// The linker's import thunks: `jmp dword ptr [slot]` (6 bytes, then nop
// padding), the target of calls of an imported function declared without
// __declspec(dllimport). ImportThunk_5b8fb0 is also the body of
// DirectX::CApplication::OnExit (CApplication's vtable slot 6, reached
// through the this-adjusting thunk 0x5b90c0 and from CGameApp::OnExit
// 0x5b5530): the member only called CoUninitialize, and the linker folded
// it into the thunk.
// ImportThunk_622a41 (crt; final round s3): jmp [GetCurrentThreadId]
// 0x65526c, then directly the next function (no padding; the 6-byte
// instruction holds the 5-byte jump). Win32::CApplication's constructor
// calls it for the main thread's id.
// cmy::impuls::Now (0x0059f2b0; final round s3): jmp [GetTickCount]
// 0x6550b4: the AI's clock; its callers 0x5a3fc0 and 0x5a4160 pass the
// value to their timer.
//
// DetourAttach can't hook these (it follows a jump through an import slot
// and would hook the DLL's function); hooks.cpp patches them itself
// ("indirect-jump hooks"). The emulator spec (tools/emutest/specs/msvc6.py,
// "stubs-s1") probes the imported call; the in-process test points the
// import slot at a recorder.

#include "common/word_size.h"
#include "game/global_access.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>
#include <type_traits>

namespace s3re::msvc6 {

namespace {

// The thunk's caller sees the imported function's registers (CoUninitialize
// is void; its EAX is whatever ole32 leaves).
using NakedFn = void (*)();

constexpr std::uint8_t kGroup5Opcode = 0xFF;       // FF /4: jmp r/m32
constexpr std::uint8_t kModrmJumpAbsolute = 0x25;  // jmp dword ptr [imm32]

}  // namespace

// The slot to jump through: S3.EXE's import slot; in the direct build our
// variable of that name (game/global_access.h; its storage comes first).
// (In 64 bits nothing calls these: no jumps, no slots.)
#if S3RE_64BIT()
#define S3RE_CHECK_SLOT(slot, name) static_assert(true)
#elif defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
using game::g_importCoUninitialize;
using game::g_importGetCurrentThreadId;
using game::g_importGetTickCount;
// (Also instantiates the types: the compiler can't do that inside __asm.)
static_assert(std::is_standard_layout_v<decltype(g_importCoUninitialize)>);
static_assert(std::is_standard_layout_v<decltype(g_importGetCurrentThreadId)>);
static_assert(std::is_standard_layout_v<decltype(g_importGetTickCount)>);
#define S3RE_IMPORT_SLOT(slot, name) [name]
#define S3RE_CHECK_SLOT(slot, name) static_assert(true)
#else
#define S3RE_IMPORT_SLOT(slot, name) ds:[slot]
#define S3RE_CHECK_SLOT(slot, name) static_assert(game::name.original() == (slot))
#endif

// Each is the original's instruction, naked (fix wip/l3, 2026-12-09; the
// C++ bodies before could change ECX, EDX and the flags around the call,
// which the imported function's caller sees directly from the original
// thunk): `jmp dword ptr [slot]`, the slot's address as a literal (inline
// assembly can't take it from the typed global; the static_asserts tie
// them together).

// Purpose: Shuts COM down for the thread (CoUninitialize), as the
// application's OnExit when the framework thread ends.
#if S3RE_64BIT()
void ImportThunk_5b8fb0() {
    msvc6::NotIn64Bit("ImportThunk_5b8fb0");
}
#else
__declspec(naked) void ImportThunk_5b8fb0() {
    __asm jmp dword ptr S3RE_IMPORT_SLOT(0x00655380, g_importCoUninitialize)  // raw-ok
}
#endif
S3RE_CHECK_SLOT(0x00655380, g_importCoUninitialize);  // raw-ok: the slot above
S3RE_HOOK_NAKED(0x005b8fb0, ImportThunk_5b8fb0, NakedFn, Original_ImportThunk_5b8fb0, ImportThunk_5b8fb0);

// Purpose: The id of the calling thread (GetCurrentThreadId), for the
// application object's main thread.
#if S3RE_64BIT()
void ImportThunk_622a41() {
    msvc6::NotIn64Bit("ImportThunk_622a41");
}
#else
__declspec(naked) void ImportThunk_622a41() {
    __asm jmp dword ptr S3RE_IMPORT_SLOT(0x0065526c, g_importGetCurrentThreadId)  // raw-ok
}
#endif
S3RE_CHECK_SLOT(0x0065526c, g_importGetCurrentThreadId);  // raw-ok: the slot above
S3RE_HOOK_NAKED(0x00622a41, ImportThunk_622a41, NakedFn, Original_ImportThunk_622a41, ImportThunk_622a41);

// Purpose: The computer player's clock in milliseconds (GetTickCount).
#if S3RE_64BIT()
void Impuls_Now() {
    msvc6::NotIn64Bit("Impuls_Now");
}
#else
__declspec(naked) void Impuls_Now() {
    __asm jmp dword ptr S3RE_IMPORT_SLOT(0x006550b4, g_importGetTickCount)  // raw-ok
}
#endif
S3RE_CHECK_SLOT(0x006550b4, g_importGetTickCount);  // raw-ok: the slot above
S3RE_HOOK_NAKED(0x0059f2b0, Impuls_Now, NakedFn, Original_Impuls_Now, Impuls_Now);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests

namespace {

unsigned g_importCalls = 0;

std::uint32_t __stdcall ImportRecorder() {
    ++g_importCalls;
    return 0x5EED0000u + g_importCalls;
}

struct ImportOutcome {
    test::RawCall call;
    unsigned calls;
};

// One call through `fn` with the registers and flags of `input`.
ImportOutcome RunImportThunk(NakedFn fn, const test::RawCall& input) {
    g_importCalls = 0;
    test::RawCall call = input;
    call.function = reinterpret_cast<const void*>(fn);
    test::RawInvoke(&call);
    return {call, g_importCalls};
}

// The original thunk (its copy that the hook made) and ours, with the
// import slot pointing at the recorder, on random ECX, EDX, EAX and flags;
// compared: EAX, ECX, EDX, the flags, the bytes popped and the calls.
void CompareImportThunk(test::Context& ctx, std::uintptr_t slot, NakedFn original, NakedFn ours, bool wrong) {
    const auto recorder = reinterpret_cast<std::uintptr_t>(&ImportRecorder);
    test::PatchBytes(slot, &recorder, 4);
    for (int round = 0; round < 20; ++round) {
        const test::RawCall input{nullptr, ctx.rng().Next32(), ctx.rng().Next32(), ctx.rng().Next32(), nullptr, 0,
                                  0, 0, test::RandomFlags(ctx.rng())};
        const ImportOutcome expected = RunImportThunk(original, input);
        ImportOutcome actual = RunImportThunk(ours, input);
        if (wrong) {  // wrong: the imported function twice
            reinterpret_cast<std::uint32_t(__stdcall*)()>(ours)();
            actual.calls = g_importCalls;
        }
        if (!S3RE_EXPECT(test::SameOutcome(expected.call, actual.call) && expected.calls == actual.calls &&
                         expected.calls == 1)) {
            ctx.Fail(__FILE__, __LINE__, "  eax 0x%08x vs 0x%08x, %u vs %u calls", expected.call.resultEax,
                     actual.call.resultEax, expected.calls, actual.calls);
            break;
        }
    }
    test::UnpatchBytes(slot);
}

}  // namespace

S3RE_TEST(ImportThunks_MatchOriginal) {
    // The hook replaced the thunk's first bytes with a jump to ours, and
    // Original_ points at a copy of `jmp [slot]`, not into ole32.
    for (const NakedFn original : {Original_ImportThunk_5b8fb0, Original_ImportThunk_622a41, Original_Impuls_Now}) {
        const auto* bytes = reinterpret_cast<const std::uint8_t*>(original);
        S3RE_EXPECT(bytes[0] == kGroup5Opcode && bytes[1] == kModrmJumpAbsolute);
    }
    CompareImportThunk(ctx, game::g_importCoUninitialize.address(), Original_ImportThunk_5b8fb0, &ImportThunk_5b8fb0,
                       false);
    CompareImportThunk(ctx, game::g_importGetCurrentThreadId.address(), Original_ImportThunk_622a41,
                       &ImportThunk_622a41, false);
    CompareImportThunk(ctx, game::g_importGetTickCount.address(), Original_Impuls_Now, &Impuls_Now, false);
}

S3RE_TEST(ImportThunks_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareImportThunk(probe, game::g_importCoUninitialize.address(), Original_ImportThunk_5b8fb0,
                       &ImportThunk_5b8fb0, true);
    // The wrong slot: GetTickCount's thunk compared on GetCurrentThreadId's.
    test::Context slot(ctx.name(), 2, /*quiet=*/true);
    CompareImportThunk(slot, game::g_importGetCurrentThreadId.address(), Original_ImportThunk_622a41, &Impuls_Now,
                       false);
    S3RE_EXPECT(slot.failures() > 0);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
