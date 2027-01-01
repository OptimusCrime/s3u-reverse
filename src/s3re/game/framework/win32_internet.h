#pragma once

// What win32_internet.cpp offers the other files.

#include "game/class_types.h"
#include "game/framework/win32_internet_layout.h"

#include <cstdint>

namespace s3re::game {

framework::CFTPSession Win32_CInternetConnection_FTPConnect(framework::CInternetHandle* self, const char* server,
                                                            std::uint32_t port, const char* user, const char* password,
                                                            std::uint32_t flags);
std::uint32_t Win32_CInternetConnection_Open(framework::CInternetHandle* self, const char* agent,
                                             std::uint32_t accessType, const char* proxy, const char* proxyBypass,
                                             std::uint32_t flags);

}  // namespace s3re::game
