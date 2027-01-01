#pragma once

// What lobby_winsock.cpp offers the other files.

#include "game/net/socket_address.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t Lobby_Winsock_WSAStartup(std::uint32_t version, void* data);
std::uintptr_t Lobby_Winsock_socket(std::uint32_t family, std::uint32_t type, std::uint32_t protocol);
std::uint32_t Lobby_Winsock_bind(std::uintptr_t s, const void* name, std::uint32_t length);
std::uint32_t Lobby_Winsock_getsockname(std::uintptr_t s, void* name, std::uint32_t* length);
std::uint32_t Lobby_Winsock_WSACleanup();
std::uint32_t Lobby_Winsock_htons(std::uint32_t value);
std::uint32_t Lobby_Winsock_inet_addr(const char* text);
std::uint32_t Lobby_Winsock_ntohs(std::uint32_t value);
char* Lobby_Winsock_inet_ntoa(std::uint32_t address);
lobby::CWinsockLoader* Lobby_CWinsockLoader_Construct(lobby::CWinsockLoader* self);
std::uint32_t Lobby_Winsock_htonl(std::uint32_t value);
const lobby::HostEnt* Lobby_Winsock_gethostbyname(const char* name);
std::uint32_t Lobby_Winsock_WSAGetLastError();
std::uint32_t Lobby_Winsock_recvfrom(std::uintptr_t s, void* buffer, std::uint32_t length, std::uint32_t flags,
                                     void* from, std::uint32_t* fromLength);
std::uint32_t Lobby_Winsock_select(std::uint32_t count, void* read, void* write, void* except, const void* timeout);
std::uint32_t Lobby_Winsock_shutdown(std::uintptr_t s, std::uint32_t how);
std::uint32_t Lobby_Winsock_closesocket(std::uintptr_t s);
std::uint32_t Lobby_Winsock_sendto(std::uintptr_t s, const void* buffer, std::uint32_t length, std::uint32_t flags,
                                   const void* to, std::uint32_t toLength);

}  // namespace s3re::game
