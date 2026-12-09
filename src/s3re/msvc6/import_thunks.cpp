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

#include "game/globals.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>

namespace s3re::msvc6 {

namespace {

// The thunk's caller sees the imported function's EAX (CoUninitialize is
// void; its EAX is whatever ole32 leaves).
using ImportThunkFn = std::uint32_t(__stdcall*)();

constexpr std::uint8_t kGroup5Opcode = 0xFF;       // FF /4: jmp r/m32
constexpr std::uint8_t kModrmJumpAbsolute = 0x25;  // jmp dword ptr [imm32]

}  // namespace

// Purpose: Shuts COM down for the thread (CoUninitialize), as the
// application's OnExit when the framework thread ends.
std::uint32_t __stdcall ImportThunk_5b8fb0() {
    return reinterpret_cast<ImportThunkFn>(game::g_importCoUninitialize.get())();  // jmp [0x655380]
}
S3RE_HOOK(0x005b8fb0, ImportThunk_5b8fb0, ImportThunkFn, Original_ImportThunk_5b8fb0, ImportThunk_5b8fb0);

// Purpose: The id of the calling thread (GetCurrentThreadId), for the
// application object's main thread.
std::uint32_t __stdcall ImportThunk_622a41() {
    return game::g_importGetCurrentThreadId.get()();  // jmp [0x65526c]
}
S3RE_HOOK(0x00622a41, ImportThunk_622a41, ImportThunkFn, Original_ImportThunk_622a41, ImportThunk_622a41);

// Purpose: The computer player's clock in milliseconds (GetTickCount).
std::uint32_t __stdcall Impuls_Now() {
    return game::g_importGetTickCount.get()();  // jmp [0x6550b4]
}
S3RE_HOOK(0x0059f2b0, Impuls_Now, ImportThunkFn, Original_Impuls_Now, Impuls_Now);

// ---------------------------------------------------------------------------
// Tests

namespace {

unsigned g_importCalls = 0;

std::uint32_t __stdcall ImportRecorder() {
    ++g_importCalls;
    return 0x5EED0000u + g_importCalls;
}

struct ImportOutcome {
    std::uint32_t eax;
    unsigned calls;
    bool operator==(const ImportOutcome& other) const { return eax == other.eax && calls == other.calls; }
};

ImportOutcome RunImportThunk(ImportThunkFn fn) {
    g_importCalls = 0;
    const std::uint32_t eax = fn();
    return {eax, g_importCalls};
}

// The original thunk (its copy that the hook made) and ours, with the
// import slot pointing at the recorder.
void CompareImportThunk(test::Context& ctx, std::uintptr_t slot, ImportThunkFn original, ImportThunkFn ours,
                        bool wrong) {
    const auto recorder = reinterpret_cast<std::uintptr_t>(&ImportRecorder);
    test::PatchBytes(slot, &recorder, 4);
    const ImportOutcome expected = RunImportThunk(original);
    ImportOutcome actual = RunImportThunk(ours);
    if (wrong) {  // wrong: the imported function twice
        ours();
        actual.calls = g_importCalls;
    }
    test::UnpatchBytes(slot);
    if (!S3RE_EXPECT(expected == actual && expected.calls == 1)) {
        ctx.Fail(__FILE__, __LINE__, "  eax 0x%08x vs 0x%08x, %u vs %u calls", expected.eax, actual.eax,
                 expected.calls, actual.calls);
    }
}

}  // namespace

S3RE_TEST(ImportThunks_MatchOriginal) {
    // The hook replaced the thunk's first bytes with a jump to ours, and
    // Original_ points at a copy of `jmp [slot]`, not into ole32.
    for (const ImportThunkFn original : {Original_ImportThunk_5b8fb0, Original_ImportThunk_622a41, Original_Impuls_Now}) {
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

}  // namespace s3re::msvc6
