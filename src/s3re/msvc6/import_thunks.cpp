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
#define S3RE_CHECK_SLOT(slot, name) static_assert(true)

// Each is the original's instruction, naked (fix wip/l3, 2026-12-09; the
// C++ bodies before could change ECX, EDX and the flags around the call,
// which the imported function's caller sees directly from the original
// thunk): `jmp dword ptr [slot]`, the slot's address as a literal (inline
// assembly can't take it from the typed global; the static_asserts tie
// them together).

// Purpose: Shuts COM down for the thread (CoUninitialize), as the
// application's OnExit when the framework thread ends.
void ImportThunk_5b8fb0() {
    msvc6::NotIn64Bit("ImportThunk_5b8fb0");
}
S3RE_CHECK_SLOT(0x00655380, g_importCoUninitialize);  // raw-ok: the slot above
S3RE_HOOK_NAKED(0x005b8fb0, ImportThunk_5b8fb0, NakedFn, Original_ImportThunk_5b8fb0, ImportThunk_5b8fb0);

// Purpose: The id of the calling thread (GetCurrentThreadId), for the
// application object's main thread.
void ImportThunk_622a41() {
    msvc6::NotIn64Bit("ImportThunk_622a41");
}
S3RE_CHECK_SLOT(0x0065526c, g_importGetCurrentThreadId);  // raw-ok: the slot above
S3RE_HOOK_NAKED(0x00622a41, ImportThunk_622a41, NakedFn, Original_ImportThunk_622a41, ImportThunk_622a41);

// Purpose: The computer player's clock in milliseconds (GetTickCount).
void Impuls_Now() {
    msvc6::NotIn64Bit("Impuls_Now");
}
S3RE_CHECK_SLOT(0x006550b4, g_importGetTickCount);  // raw-ok: the slot above
S3RE_HOOK_NAKED(0x0059f2b0, Impuls_Now, NakedFn, Original_Impuls_Now, Impuls_Now);

}  // namespace s3re::msvc6
