#pragma once

// The parts of DirectX the game asks the system for by a class's number (NewComponent,
// system/program.h) and that are our own: the display (host/display.cpp) and the network
// (host/direct_play.cpp).

namespace s3re::host {

// Purpose: makes an object of the class `classId` (16 bytes) with one reference; false if it
// is none of ours.
bool NewOwnObject(const void* classId, void** object);

// Purpose: gets ready before the game asks for them.
void InstallOwnObjects();

}  // namespace s3re::host
