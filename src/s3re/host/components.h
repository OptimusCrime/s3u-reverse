#pragma once

// The parts of DirectX the game asks the system for by a class's number (NewComponent,
// system/program.h) and that are our own: the display (host/display.cpp) and the network
// (host/direct_play.cpp).

namespace s3re::host {

// Purpose: makes an object of the class `classId` (16 bytes) with one reference; false if it
// is none of ours, or Windows' is to be used.
bool NewOwnObject(const void* classId, void** object);

// Purpose: gets ready before the game asks for them. On Windows it also puts ours in front of
// CoCreateInstance: always in the 64-bit build (which has no DirectPlay, and no 16-bit display
// modes), in the 32-bit direct build with S3RE_OWN_DISPLAY=1 and S3RE_OWN_NETWORK=1.
void InstallOwnObjects();

}  // namespace s3re::host
