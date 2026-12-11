#pragma once

// --windowed (S3RE_WINDOWED=1, S3RE_WINDOW_POS "x,y", S3RE_WINDOW_TITLE):
// the game in a window instead of exclusive full screen, for runs with two
// instances on one machine (windowed.cpp).

namespace s3re::tooling {

// Installs the windowed-mode detours when S3RE_WINDOWED is "1" (called once
// when the DLL loads, after the hooks).
void InstallWindowedMode();

// --focus-loss (S3RE_FOCUS_LOSS): starts the deactivation / reactivation
// once the game tick has come (called by the logic step hook after a step).
void FocusLossIfDue();

}  // namespace s3re::tooling
