#pragma once

// Mbed TLS is built without locks of its own, and all connections share its keys and random numbers: whoever calls it
// (connection.cpp, and the server of the unit tests) holds this, for one call at a time. None of them waits for the network.

#include <mutex>

namespace s3re::platform {

std::mutex& EncryptionLibrary();
// With it held: starts the library when that is still to be done. False: it can't work here.
bool EncryptionLibraryStarted();

}  // namespace s3re::platform
