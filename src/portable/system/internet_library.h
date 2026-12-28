#pragma once

// The functions of "wsock32.dll" the lobby asks for by name (game/net/lobby_winsock.cpp).

namespace s3re::portable {

// Null: the lobby doesn't use it.
void* InternetFunction(const char* name);

}  // namespace s3re::portable
