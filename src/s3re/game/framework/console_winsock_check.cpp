// GameConfig::CheckWinsock (0x004116c0, Dirk\ConsoleInit.cpp; was
// App_sub_4116c0, then CConsoleThread::CheckWinsock): thiscall, no
// arguments, void (CConsoleThread::EnterState 0x404b60 calls it on g_config
// during the startup and ignores EAX). Finds out whether WinSock works and
// leaves the answer in the byte at +0x39 (1 = works):
//
//   local = CSocketAddress(0, 0) (0x5ec9f0); a CWinsockLoader (0x5ec550,
//   loads wsock32.dll the first time); +0x39 = 1;
//   WSAStartup(0x101, &data) (0x5ec8e0) != 0 -> +0x39 = 0;
//   try {                                       (EH states 1..5)
//     if +0x39: local = CSocketAddress(0, 0) through a temporary
//       (0x5ed590, the temporary destroyed inline: erase and _Tidy);
//       if +0x39 still: s = socket(AF_INET, SOCK_DGRAM, 0) (0x5ec7b0),
//       INVALID_SOCKET -> +0x39 = 0;
//     if +0x39: bind(s, local.GetSockAddr() (0x5ed200), 16) (0x5ec7d0)
//       != 0 -> +0x39 = 0;
//     if +0x39: length = 16; getsockname(s, &name, &length) (0x5ec7f0):
//       failed or length != 16 -> +0x39 = 0; else local = CSocketAddress(
//       name) (0x5ecd00) through a temporary (destroyed inline);
//   } catch (Lobby::CSocketError* e) { e->vf00(1) (delete); +0x39 = 0; }
//   WSACleanup() (0x5ec900); local destroyed inline.
//
// The socket is never closed (as in the original). The EH unwind actions:
// the temporaries and `local` by DestroyStringMember14 (0x411980), which is
// the inline destroy (String_Destroy of the host name at +0x14).

#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// net/lobby_socket_address.cpp, net/lobby_winsock.cpp, framework/string_members.cpp
void* __fastcall Lobby_CSocketAddress_Construct(s3re::game::lobby::SocketAddress* self, void* edx, std::uint32_t address, std::uint32_t port);
lobby::SocketAddress* __fastcall Lobby_CSocketAddress_ConstructFromSockAddr(s3re::game::lobby::SocketAddress* self, void* edx, const void* sockaddr);
void* __fastcall Lobby_CSocketAddress_GetSockAddr(lobby::SocketAddress* self, void* edx);
lobby::CWinsockLoader* __fastcall Lobby_CWinsockLoader_Construct(lobby::CWinsockLoader* self, void* edx);
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* x);
std::uint32_t __fastcall Lobby_Winsock_WSAStartup(std::uint32_t version, void* data);
std::uintptr_t __fastcall Lobby_Winsock_socket(std::uint32_t family, std::uint32_t type, std::uint32_t protocol);
std::uint32_t __fastcall Lobby_Winsock_bind(std::uintptr_t s, const void* name, std::uint32_t length);
std::uint32_t __fastcall Lobby_Winsock_getsockname(std::uintptr_t s, void* name, std::uint32_t* length);
std::uint32_t __stdcall Lobby_Winsock_WSACleanup();
void __fastcall Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line,
                                       std::int32_t code);  // net/lobby_socket_error.cpp

namespace {

using lobby::SocketAddress;

constexpr std::uint32_t kWinsockVersion = 0x101;  // WinSock 1.1
constexpr std::uint32_t kAfInet = 2;
constexpr std::uint32_t kSockDgram = 2;
constexpr std::uintptr_t kInvalidSocket = ~std::uintptr_t{0};  // INVALID_SOCKET
constexpr std::uint32_t kSockAddrSize = 16;       // sizeof(sockaddr_in)
constexpr std::size_t kWsaDataBytes = sizeof(void*) == 4 ? 0x190 : 0x198;  // sizeof(WSADATA)

constexpr char kCSocketErrorPointerName[] = ".PAVCSocketError@Lobby@@";

int CatchSocketError(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCSocketErrorPointer, kCSocketErrorPointerName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// local = temp, then the temporary destroyed (also when the assignment
// throws: the original's unwind action 0x411980).
void AssignFromTemporary(SocketAddress* local, SocketAddress* temp) {
    S3RE_TRY {
        LobbyRecord_Assign_5ed590(local, nullptr, temp);
    } S3RE_FINALLY {
        msvc6::String_Destroy(&temp->host, nullptr);
    } S3RE_END;
}

// 0x41172f..0x4118a4: the try block (states 1..5).
void OpenTestSocket(GameConfig* config, SocketAddress* local) {
    std::uintptr_t s = 0;
    if (config->winsock_works != 0) {
        // The constructor leaves sin_zero (+0x0c..+0x13) alone: in the
        // original, uninitialized bytes of its frame, copied into `local`
        // and passed to bind (which ignores them); ours 0.
        msvc6::ObjectBytes<SocketAddress> any{};
        Lobby_CSocketAddress_Construct(any.get(), nullptr, 0, 0);
        AssignFromTemporary(local, any.get());
        if (config->winsock_works != 0) {
            s = Lobby_Winsock_socket(kAfInet, kSockDgram, 0);
            if (s == kInvalidSocket) {
                config->winsock_works = 0;
            }
        }
    }
    if (config->winsock_works == 0) {
        return;
    }
    if (Lobby_Winsock_bind(s, Lobby_CSocketAddress_GetSockAddr(local, nullptr), kSockAddrSize) != 0) {
        config->winsock_works = 0;
    }
    if (config->winsock_works == 0) {
        return;
    }
    std::uint8_t name[kSockAddrSize];
    std::uint32_t length = kSockAddrSize;
    if (Lobby_Winsock_getsockname(s, name, &length) != 0 || length != kSockAddrSize) {
        config->winsock_works = 0;
        return;
    }
    msvc6::ObjectBytes<SocketAddress> bound;
    Lobby_CSocketAddress_ConstructFromSockAddr(bound.get(), nullptr, name);
    AssignFromTemporary(local, bound.get());
}

void TryOpenTestSocket(GameConfig* config, SocketAddress* local) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        OpenTestSocket(config, local);
    } S3RE_CATCH(CatchSocketError(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
        config->winsock_works = 0;
    } S3RE_CATCH_END
}

}  // namespace

// Purpose: At startup, checks whether WinSock works (it starts, and a UDP
// socket can be made and bound to a free port), probably to decide whether
// the internet lobby can be offered; the result is the flag at +0x39.
void __fastcall GameConfig_CheckWinsock(GameConfig* self, void*) {
    GameConfig* const config = self;
    msvc6::ObjectBytes<SocketAddress> local;
    Lobby_CSocketAddress_Construct(local.get(), nullptr, 0, 0);
    S3RE_TRY {
        lobby::CWinsockLoader loader;  // (an empty object)
        Lobby_CWinsockLoader_Construct(&loader, nullptr);
        config->winsock_works = 1;
        std::uint8_t data[kWsaDataBytes];
        if (Lobby_Winsock_WSAStartup(kWinsockVersion, data) != 0) {
            config->winsock_works = 0;
        }
        TryOpenTestSocket(config, local.get());
        Lobby_Winsock_WSACleanup();
    } S3RE_FINALLY {
        // The original's state 0/7 unwind action and its inline destroy.
        msvc6::String_Destroy(&local->host, nullptr);
    } S3RE_END;
}

using CheckWinsockFn = decltype(&GameConfig_CheckWinsock);
S3RE_HOOK(0x004116c0, GameConfig_CheckWinsock, CheckWinsockFn, Original_GameConfig_CheckWinsock,
          GameConfig_CheckWinsock);

}  // namespace s3re::game
