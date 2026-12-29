// Framework functions that only return a constant, a global or nothing
// (final round s3, 2026-12-09). Each body is 1..8 bytes followed by nop
// padding, which Detours uses (CLAUDE.md "Detours and tiny functions").
//
// Win32::CMessageQueue::vf02 (0x0041abd0): ret 0Ch: an empty virtual
//   function with three arguments (slot 2 of the message queue part).
// GetApp (0x0053ba50): mov eax, [0x7e9168]; ret: the application object
//   g_app (ExecuteCommands calls it by address for network message 4).
// DirectX::CGameMainWindow::OnEraseBackground (0x005b5de0; window slot 7,
//   WM_ERASEBKGND per WindowProc 0x5b5ea0): mov eax, 1; ret 8: never erases.
// Win32::CThread::IsMessagedThread (0x00610310; slot 3): xor eax, eax; ret.
// Win32::CMessagedThread::IsMessagedThread (0x00466200; was Menu_sub_466200):
//   mov eax, 1; ret: the same slot of the threads with a message queue,
//   reached by tail jumps from the thunks 0x40a789, 0x4661f9, 0x5b86e6,
//   0x5b87c6, 0x5b9096, 0x5e1646, 0x6101d3. HandleUnhandledException asks
//   it before posting message 0x600 to a thread.

#include "common/word_size.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"

#include <cstdint>

namespace s3re::game {

// The bodies are the originals' instructions, written naked (fix wip/l3,
// 2026-12-09): an `xor eax, eax` sets the flags, a `mov` or bare `ret`
// leaves them and every register it doesn't name as they were, and so do
// these; a C++ body would not (and callers may compute with what is left).

// The address of g_app, for GetApp's `mov eax, [g_app]`.

// The same functions as CThread's slots. Main and OnExit are folded into the
// "return 0" above and an empty function (0x428720); every game thread has its own.
std::uint32_t framework::CThread::IsMessagedThread() { return 0; }
std::uint32_t framework::CMessagedThread::IsMessagedThread() { return 1; }
std::uint32_t framework::CThread::Main() { return 0; }
void framework::CThread::OnExit() {}

using NakedFn = void (*)();

}  // namespace s3re::game
