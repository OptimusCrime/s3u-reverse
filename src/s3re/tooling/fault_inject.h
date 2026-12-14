#pragma once

// --fault KIND[,KIND...] (S3RE_FAULT), fault_inject.cpp: makes a system call
// of the game fail, so that the game's own error paths run (exceptions,
// their descriptions, the error box), the same way with --original.

namespace s3re::tooling {

// Patches S3.EXE's import slots for the faults in S3RE_FAULT (called once
// when the DLL loads, after the other import patches).
void InstallFaultInjection();

// --fault dd-display-mode: true once, for the first SetDisplayMode (asked by
// the --windowed replacement of IDirectDraw2::SetDisplayMode, windowed.cpp).
bool TakeDisplayModeFault();

// --fault dd-pixel-format: every Lock of the --windowed front surface reports
// RGB 444 (windowed.cpp).
bool PixelFormatFault();

// --fault dd-overlay-caps: IDirectDraw::GetCaps claims overlay support
// (windowed.cpp).
bool OverlayCapsFault();

// --fault dd-restore: true once, for the first Restore of a lost surface
// (windowed.cpp, with --focus-loss).
bool TakeRestoreFault();

}  // namespace s3re::tooling
