#pragma once

// The part of DirectX the game asks the system for by a class's number (NewComponent,
// system/program.h) and that is our own: the display (host/display.cpp).

namespace s3re::host {

// Purpose: makes an object of the class `classId` (16 bytes) with one reference; false if it
// is none of ours.
bool NewOwnObject(const void* classId, void** object);

// Purpose: gets ready before the game asks for them.
void InstallOwnObjects();

}  // namespace s3re::host
