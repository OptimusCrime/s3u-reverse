#pragma once

// Logs access violations in game code to s3re.log (see crash_log.cpp).

namespace s3re::crash {

void Install();

// Logs EIP and the return addresses on the stack of every other thread of
// the process (for a shutdown that hangs).
void LogAllThreadStacks(const char* why);

// How many Debug CRT run-time check failures (e.g. "ESP not saved across a
// function call") were logged so far; always 0 in a Release build. The
// in-process tests fail a test during which it grows.
int RuntimeCheckFailures();

}  // namespace s3re::crash
