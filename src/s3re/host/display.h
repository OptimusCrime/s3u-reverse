// Our own DirectDraw (host/display.cpp).
#pragma once

namespace s3re::host {

// Gives the game our DirectDraw instead of Windows': always in the 64-bit
// build, in the 32-bit direct build with S3RE_OWN_DISPLAY=1.
void InstallOwnDisplay();

}  // namespace s3re::host
