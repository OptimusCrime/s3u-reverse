#pragma once

namespace s3re::tooling {

// Ask the game to quit the normal way (WM_CLOSE to its windows), so its
// threads run their OnExit handlers and finish their files (e.g. the
// `-record` event file). A watchdog kills the process if that hangs.
void RequestShutdown();

// Whether RequestShutdown was called (the simulation without a window ends then).
bool ShutdownRequested();

}  // namespace s3re::tooling
