#pragma once

// --exit-after-seconds (S3RE_EXIT_AFTER_SECONDS), exit_timer.cpp.

namespace s3re::tooling {

// Starts the timer thread when S3RE_EXIT_AFTER_SECONDS is set (called once
// when the DLL loads, not in test mode).
void StartExitTimer();

}  // namespace s3re::tooling
