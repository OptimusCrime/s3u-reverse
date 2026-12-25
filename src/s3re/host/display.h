// Our own DirectDraw (host/display.cpp).
#pragma once

namespace s3re::host {

// Before the game asks for the display.
void PrepareOwnDisplay();

// A new DirectDraw in *object if that is what `classId` (16 bytes) names.
bool NewOwnDisplay(const void* classId, void** object);

}  // namespace s3re::host
