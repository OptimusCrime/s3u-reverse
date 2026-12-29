// Lobby::CUDPSession (Dirk\Lobby.cpp; RTTI): the lobby's UDP socket, with
// the addresses it has received from in a sorted list.
//
// CUDPSession (0x48 bytes): Win32::CWaitable (+0 vtable 0x65d3a4), +4 the
// local address (a CSocketAddress, 0x24 bytes, with the CWinsockLoader
// empty base at +4), +0x28 the socket (-1: none), +0x2c the senders: a
// WCPtrSortedVector<CSocketAddress> (vtable 0x65d3b0; capacity 10, grow 5).
//
// CUDPSession() (0x005edfd0): CWin32Waitable vtable 0x65d3c8, CWinsockLoader
//   (this + 4) (0x5ec550), CSocketAddress(this + 4; 0, 0) (0x5ec9f0),
//   socket = -1, the vector (WCBareVectorBase vtable 0x657440, block of 10
//   pointers, length 0, grow 5, vtable 0x65d3b0), vtable 0x65d3a4, then
//   WSAStartup(1.1, &local WSADATA) (0x5ec8e0); a nonzero result:
//   ThrowSocketError("error check", Lobby.cpp, 2394, result). EAX = this.
//   When WSAStartup's check throws, the original's frame destroys the
//   sender vector (0x5f3de0) and the local address's host name (0x411980)
//   on the way out; so does the destructor's when Close or WSACleanup's
//   check throws (ours: __finally blocks).
// ~CUDPSession (0x005ee0e0): vtable 0x65d3a4; Close() when the socket is
//   open; WSACleanup (0x5ec900), nonzero: ThrowSocketError("retval == 0",
//   2405, WSAGetLastError()); each sender (pointer index < length, both
//   re-read) not null: its host name destroyed (out-of-line erase 0x407b10,
//   free) and the object freed; the vector: resize(0) (0x429a00), length 0,
//   vtable 0x657440, the block freed, vtable 0x655438; the local address's
//   host name destroyed (inlined erase, free). EAX: not used (the deleting
//   destructor's is `this`).
// The scalar deleting destructor (0x005ee0c0) (flags) ret 4: the
//   destructor, operator delete when flags & 1. EAX = this.
// Open (0x005ee280) (port) ret 4: the local address = CSocketAddress(0,
//   port) (operator= 0x5ed590, the temporary's host name destroyed);
//   socket = socket(AF_INET, SOCK_DGRAM, 0) (0x5ec7b0), INVALID_SOCKET:
//   ThrowSocketError("sock != INVALID_SOCKET", 2421, WSAGetLastError());
//   bind(socket, the local address's sockaddr (0x5ed200), 16) (0x5ec7d0),
//   nonzero: ThrowSocketError("retval == 0", 2424); getsockname(socket,
//   &sockaddr, &16) (0x5ec7f0), nonzero: the same at 2428; the local address
//   = CSocketAddress(sockaddr) (0x5ecd00, operator=, the temporary's host
//   name destroyed). EAX: not used (its only caller, CLobbySession's
//   constructor, ignores it).
// Close (0x005ee520): shutdown(socket, SD_BOTH) (0x5ec940), nonzero:
//   ThrowSocketError("retval == 0", 2461); closesocket (0x5ec920), the same
//   at 2464; socket = -1. EAX = closesocket's (0).
// SendTo (0x005ee580) (const CSocketAddress& to, data, size) ret 0xc:
//   sendto(socket, data, size, 0, to's sockaddr (0x5ed200), 16) (0x5ec960);
//   SOCKET_ERROR: ThrowSocketError("retval != SOCKET_ERROR", 2474). EAX =
//   the bytes sent.
// RemoveSender (0x005eea60) (const CSocketAddress* address) ret 4: when the
//   list is not empty, the vector's find (vtable slot 3: (&address, 1,
//   &index)); found: the entry taken out (the later ones moved down, length
//   and filled - 1) and, when not null, destroyed (0x411980: its host name)
//   and freed. EAX: not used (CLobbySession's code ignores it).
// IsReadable (0x005eeaf0): select(0, {1, socket}, null, null, {0, 0})
//   (0x5ec9c0), SOCKET_ERROR: ThrowSocketError("retval != SOCKET_ERROR",
//   2533); EAX = (result == 1).
// Wait (vf00, 0x005eeb60) (milliseconds, throwOnTimeout) ret 8:
//   select(0, {1, socket}, null, null, timeout) with timeout {ms / 1000,
//   ms % 1000 * 1000} (null for -1, INFINITE); SOCKET_ERROR:
//   ThrowSocketError("retval != SOCKET_ERROR", 2552); 0 (timed out): AL =
//   0, and with throwOnTimeout Win32::ThrowTimeout("No data ready for read
//   on socket", Lobby.cpp, 2558) (0x610ba0); else AL = 1. EAX's upper bytes
//   are select's result's.

#include "game/net/lobby_udp_session_layout.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "system/exceptions.h"
#include "watcom/value_vector.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __stdcall Lobby_Winsock_WSAGetLastError();  // game/net/lobby_winsock.cpp
void __fastcall Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line,
                                       std::int32_t code);                     // game/net/lobby_socket_error.cpp
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void*, const s3re::game::lobby::SocketAddress* x);  // game/framework/string_members.cpp
void __fastcall DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self, void*);               // game/framework/string_members.cpp
std::uint32_t __fastcall Lobby_Winsock_WSAStartup(std::uint32_t version,
                                                  void* data);  // game/net/lobby_winsock.cpp
std::uint32_t __stdcall Lobby_Winsock_WSACleanup();                     // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_select(std::uint32_t count, void* read, void* write,
                                              void* except,
                                              const void* timeout);  // game/net/lobby_winsock.cpp
lobby::CWinsockLoader* __fastcall Lobby_CWinsockLoader_Construct(lobby::CWinsockLoader* self, void*);    // game/net/lobby_winsock.cpp
void* __fastcall Lobby_CSocketAddress_Construct(s3re::game::lobby::SocketAddress* self, void*, std::uint32_t address,
                                                std::uint32_t port);  // game/net/lobby_socket_address.cpp
std::uintptr_t __fastcall Lobby_Winsock_socket(std::uint32_t af, std::uint32_t type,
                                              std::uint32_t protocol);  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_bind(std::uintptr_t s, const void* name,
                                            std::uint32_t length);  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_getsockname(std::uintptr_t s, void* name,
                                                   std::uint32_t* length);  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_shutdown(std::uintptr_t s, std::uint32_t how);  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_closesocket(std::uintptr_t s);                  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_sendto(std::uintptr_t s, const void* buffer, std::uint32_t length,
                                              std::uint32_t flags, const void* to,
                                              std::uint32_t toLength);  // game/net/lobby_winsock.cpp
void __fastcall Win32_ThrowTimeout(const char* text, const char* file,
                                   std::int32_t line);  // game/framework/win32_throwers.cpp
s3re::game::lobby::SocketAddress* __fastcall Lobby_CUDPSession_AddSender(s3re::game::lobby::CUDPSession* self, void* edx,
                                                     const lobby::SocketAddress* address);  // game/net/lobby_udp_senders.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall VectorDestructor_5f3de0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_lobby.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using lobby::CUDPSession;
using msvc6::String;

constexpr std::uintptr_t kWinsockLoaderConstruct = 0x005ec550;  // Lobby::CWinsockLoader::CWinsockLoader
constexpr std::uintptr_t kAddressConstruct = 0x005ec9f0;        // CSocketAddress(address, port)
constexpr std::uintptr_t kSocket = 0x005ec7b0;                  // the WinSock loader's wrappers
constexpr std::uintptr_t kBind = 0x005ec7d0;
constexpr std::uintptr_t kGetSockName = 0x005ec7f0;
constexpr std::uintptr_t kWSAGetLastError = 0x005ec8c0;
constexpr std::uintptr_t kWSAStartup = 0x005ec8e0;
constexpr std::uintptr_t kWSACleanup = 0x005ec900;
constexpr std::uintptr_t kCloseSocket = 0x005ec920;
constexpr std::uintptr_t kShutdown = 0x005ec940;
constexpr std::uintptr_t kSendTo = 0x005ec960;
constexpr std::uintptr_t kSelect = 0x005ec9c0;
constexpr std::uintptr_t kThrowSocketError = 0x005edd80;  // Lobby_ThrowSocketError
constexpr std::uintptr_t kThrowTimeout = 0x00610ba0;      // Win32::ThrowTimeout
constexpr std::uintptr_t kDestroyHostName = 0x00411980;   // destroys the string at +0x14
constexpr std::uintptr_t kSendersDestroy = 0x005f3de0;    // ~WCPtrSortedVector<CSocketAddress>

constexpr std::uintptr_t kInvalidSocket = ~std::uintptr_t{0};  // INVALID_SOCKET
constexpr std::int32_t kSocketError = -1;
constexpr std::uint32_t kWinsockVersion = 0x101;  // MAKEWORD(1, 1)
constexpr std::uint32_t kAfInet = 2;
constexpr std::uint32_t kSockDgram = 2;
constexpr std::uint32_t kShutdownBoth = 2;  // SD_BOTH
constexpr std::uint32_t kSockAddrBytes = 16;
using SenderVector = watcom::WCPtrSortedVector<lobby::SocketAddress>;
constexpr std::uint32_t kFindExact = 1;  // the vector find's mode argument
constexpr std::uint32_t kMillisecondsPerSecond = 1000;
constexpr std::uint32_t kMicrosecondsPerMillisecond = 1000;
constexpr std::uint32_t kInfinite = 0xFFFFFFFFu;
constexpr std::uint32_t kWSADataBytes = sizeof(void*) == 4 ? 0x190 : 0x198;  // sizeof(WSADATA)

// Source lines (Dirk\Lobby.cpp) of the checks.
constexpr std::int32_t kLineStartup = 2394;
constexpr std::int32_t kLineCleanup = 2405;
constexpr std::int32_t kLineSocket = 2421;
constexpr std::int32_t kLineBind = 2424;
constexpr std::int32_t kLineGetSockName = 2428;
constexpr std::int32_t kLineShutdown = 2461;
constexpr std::int32_t kLineCloseSocket = 2464;
constexpr std::int32_t kLineSendTo = 2474;
constexpr std::int32_t kLineIsReadable = 2533;
constexpr std::int32_t kLineWait = 2552;
constexpr std::int32_t kLineNoData = 2558;

using lobby::SocketAddress;

// wsock32.dll's fd_set (with room for one socket) and timeval, with the
// compiler's own alignment.
struct FdSet {
    std::uint32_t count;
    std::uintptr_t sockets[1];
};
static_assert(offsetof(FdSet, sockets) == sizeof(void*));

struct TimeVal {
    std::int32_t seconds;
    std::int32_t microseconds;
};

CUDPSession* AsSession(lobby::CUDPSession* self) {
    return self;
}

std::int32_t LastError() {
    return static_cast<std::int32_t>(S3RE_CALL(kWSAGetLastError, Lobby_Winsock_WSAGetLastError)());
}

void ThrowSocketError(const GameText& condition, std::int32_t line, std::int32_t code) {
    S3RE_CALL(kThrowSocketError, Lobby_ThrowSocketError)(condition.c_str(), texts::kLobbyFile.c_str(), line, code);
}

void* SockAddrOf(SocketAddress* address) {
    return address->GetSockAddr();
}

// The local address = temporary (operator=), then the temporary's host
// name destroyed (inlined).
void AssignLocal(CUDPSession* session, SocketAddress* temporary) {
    session->local->Assign(temporary);
    framework::EraseAndFree(&temporary->host);
}

// What the original's exception frame destroys when the constructor or the
// destructor throws (its unwind actions): the sender vector (0x5f3de0),
// then the local address's host name (0x411980).
void DestroyMembersOnUnwind(CUDPSession* session) {
    S3RE_CALL(kSendersDestroy, watcom::VectorDestructor_5f3de0)(
        &session->senders, nullptr);
    S3RE_CALL(kDestroyHostName, DestroyStringMember14_411980)(session->local.get(), nullptr);
}

// The constructor's WSAStartup check (members already built).
void StartWinsock(CUDPSession* session) {
    S3RE_TRY {
        std::uint8_t data[kWSADataBytes];  // WSADATA, not kept
        const std::int32_t result = static_cast<std::int32_t>(
            S3RE_CALL(kWSAStartup, Lobby_Winsock_WSAStartup)(kWinsockVersion, data));
        if (result != 0) {
            ThrowSocketError(texts::kErrorCheck, kLineStartup, result);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            DestroyMembersOnUnwind(session);
        }
    } S3RE_END;
}

std::int32_t __fastcall CloseSocket(lobby::CUDPSession* self);

// The destructor's first part: closing the socket and stopping WinSock.
void CloseAndCleanUp(CUDPSession* session) {
    S3RE_TRY {
        if (session->socket != kInvalidSocket) {
            CloseSocket(session);
        }
        if (static_cast<std::int32_t>(S3RE_CALL(kWSACleanup, Lobby_Winsock_WSACleanup)()) != 0) {
            ThrowSocketError(texts::kRetvalZero, kLineCleanup, LastError());
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            DestroyMembersOnUnwind(session);
        }
    } S3RE_END;
}

// select on the socket for reading.
std::int32_t SelectReadable(const CUDPSession* session, const TimeVal* timeout) {
    FdSet readable{1, {session->socket}};
    return static_cast<std::int32_t>(
        S3RE_CALL(kSelect, Lobby_Winsock_select)(0, &readable, nullptr, nullptr, timeout));
}

}  // namespace

void* __fastcall Lobby_CUDPSession_Construct(s3re::game::lobby::CUDPSession* self, void* edx);
void __fastcall Lobby_CUDPSession_Destroy(s3re::game::lobby::CUDPSession* self, void* edx);
lobby::CUDPSession* __fastcall Lobby_CUDPSession_ScalarDeletingDestructor(s3re::game::lobby::CUDPSession* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall Lobby_CUDPSession_Open(s3re::game::lobby::CUDPSession* self, void* edx, std::uint32_t port);
std::int32_t __fastcall Lobby_CUDPSession_Close(s3re::game::lobby::CUDPSession* self, void* edx);
std::int32_t __fastcall Lobby_CUDPSession_SendTo(s3re::game::lobby::CUDPSession* self, void* edx, s3re::game::lobby::SocketAddress* to, const void* data, std::uint32_t size);
void __fastcall Lobby_CUDPSession_RemoveSender(s3re::game::lobby::CUDPSession* self, void* edx, s3re::game::lobby::SocketAddress* address);
std::uint32_t __fastcall Lobby_CUDPSession_IsReadable(s3re::game::lobby::CUDPSession* self, void* edx);
std::uint32_t __fastcall Lobby_CUDPSession_Wait(s3re::game::lobby::CUDPSession* self, void* edx, std::uint32_t milliseconds,
                                                std::uint32_t throwOnTimeout);

using DestroyFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*);
using RemoveFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*, void*);

using ConstructFn = decltype(&Lobby_CUDPSession_Construct);
S3RE_HOOK(0x005edfd0, Lobby_CUDPSession_Construct, ConstructFn, Original_Lobby_CUDPSession_Construct,
          Lobby_CUDPSession_Construct);
S3RE_HOOK(0x005ee0e0, Lobby_CUDPSession_Destroy, decltype(&Lobby_CUDPSession_Destroy), Original_Lobby_CUDPSession_Destroy,
          Lobby_CUDPSession_Destroy);
using DeletingFn = decltype(&Lobby_CUDPSession_ScalarDeletingDestructor);
S3RE_HOOK(0x005ee0c0, Lobby_CUDPSession_ScalarDeletingDestructor, DeletingFn,
          Original_Lobby_CUDPSession_ScalarDeletingDestructor, Lobby_CUDPSession_ScalarDeletingDestructor);
using OpenFn = decltype(&Lobby_CUDPSession_Open);
S3RE_HOOK(0x005ee280, Lobby_CUDPSession_Open, OpenFn, Original_Lobby_CUDPSession_Open, Lobby_CUDPSession_Open);
using CloseFn = decltype(&Lobby_CUDPSession_Close);
S3RE_HOOK(0x005ee520, Lobby_CUDPSession_Close, CloseFn, Original_Lobby_CUDPSession_Close, Lobby_CUDPSession_Close);
using SendToFn = decltype(&Lobby_CUDPSession_SendTo);
S3RE_HOOK(0x005ee580, Lobby_CUDPSession_SendTo, SendToFn, Original_Lobby_CUDPSession_SendTo,
          Lobby_CUDPSession_SendTo);
S3RE_HOOK(0x005eea60, Lobby_CUDPSession_RemoveSender, decltype(&Lobby_CUDPSession_RemoveSender), Original_Lobby_CUDPSession_RemoveSender,
          Lobby_CUDPSession_RemoveSender);
using ReadableFn = decltype(&Lobby_CUDPSession_IsReadable);
S3RE_HOOK(0x005eeaf0, Lobby_CUDPSession_IsReadable, ReadableFn, Original_Lobby_CUDPSession_IsReadable,
          Lobby_CUDPSession_IsReadable);
using WaitFn = decltype(&Lobby_CUDPSession_Wait);
S3RE_HOOK(0x005eeb60, Lobby_CUDPSession_Wait, WaitFn, Original_Lobby_CUDPSession_Wait, Lobby_CUDPSession_Wait);

// Purpose: Constructor of the lobby's UDP socket object: no socket yet, an
// empty sender list, and WinSock started.
void* __fastcall Lobby_CUDPSession_Construct(s3re::game::lobby::CUDPSession* self, void* /*edx*/) {
    return ::new (self) CUDPSession();
}

lobby::CUDPSession::CUDPSession() {
    S3RE_ORIGINAL_VTABLE(this, kCWaitable);
    S3RE_CALL(kWinsockLoaderConstruct, Lobby_CWinsockLoader_Construct)(this, nullptr);
    local->Construct(0, 0);
    socket = kInvalidSocket;
    ::new (watcom::VectorOf<SenderVector>(&senders)) SenderVector();
    S3RE_ORIGINAL_VTABLE(this, kCUDPSession);
    StartWinsock(this);
}

// Purpose: Destructor of the lobby's UDP socket object: closes the socket,
// stops WinSock and frees the sender list.
void __fastcall Lobby_CUDPSession_Destroy(s3re::game::lobby::CUDPSession* self, void* /*edx*/) {
    self->CUDPSession::~CUDPSession();
}

lobby::CUDPSession::~CUDPSession() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCUDPSession);
    CloseAndCleanUp(this);
    for (std::uint32_t i = 0; i < senders.length; ++i) {
        SocketAddress* const sender = senders[i];
        if (sender != nullptr) {
            framework::CallEraseAndFree(&sender->host);
            msvc6::GameOperatorDelete(sender);
        }
    }
    senders.Resize(0);
    senders.length = 0;
    watcom::DestroyInPlace(watcom::VectorOf<SenderVector>(&senders));
    framework::EraseAndFree(&local->host);
}

// Purpose: The deleting destructor of the lobby's UDP socket object.
lobby::CUDPSession* __fastcall Lobby_CUDPSession_ScalarDeletingDestructor(s3re::game::lobby::CUDPSession* self, void* /*edx*/, std::uint32_t flags) {
    // Through the original's address, as the original calls it (the hook
    // runs ours; the emulator spec probes it there).
    static_cast<lobby::CUDPSession*>(self)->Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Opens the lobby's UDP socket on a port (0: any) and keeps the
// local address it got.
std::uint32_t __fastcall Lobby_CUDPSession_Open(s3re::game::lobby::CUDPSession* self, void* /*edx*/, std::uint32_t port) {
    CUDPSession* const session = self;
    // CSocketAddress(0, port) leaves sin_zero unwritten, so the original's
    // temporary carries stack leftovers into the local address (kept until
    // getsockname's address replaces it, i.e. only after a failed socket /
    // bind); ours zeroes it (deterministic; bind ignores sin_zero).
    msvc6::ObjectBytes<SocketAddress> requested{};
    requested->Construct(0, port);
    AssignLocal(session, requested.get());
    session->socket = S3RE_CALL(kSocket, Lobby_Winsock_socket)(kAfInet, kSockDgram, 0);
    if (session->socket == kInvalidSocket) {
        ThrowSocketError(texts::kSocketValid, kLineSocket, LastError());
    }
    void* const local = SockAddrOf(session->local.get());
    if (static_cast<std::int32_t>(S3RE_CALL(kBind, Lobby_Winsock_bind)(session->socket, local, kSockAddrBytes)) !=
        0) {
        ThrowSocketError(texts::kRetvalZero, kLineBind, LastError());
    }
    std::uint8_t bound[kSockAddrBytes];
    std::uint32_t length = kSockAddrBytes;
    if (static_cast<std::int32_t>(
            S3RE_CALL(kGetSockName, Lobby_Winsock_getsockname)(session->socket, bound, &length)) != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineGetSockName, LastError());
    }
    msvc6::ObjectBytes<SocketAddress> actual;
    actual->ConstructFromSockAddr(bound);
    AssignLocal(session, actual.get());
    return 0;
}

// Purpose: Shuts the lobby's UDP socket down and closes it.
std::int32_t __fastcall Lobby_CUDPSession_Close(s3re::game::lobby::CUDPSession* self, void* /*edx*/) {
    CUDPSession* const session = self;
    if (static_cast<std::int32_t>(S3RE_CALL(kShutdown, Lobby_Winsock_shutdown)(session->socket, kShutdownBoth)) !=
        0) {
        ThrowSocketError(texts::kRetvalZero, kLineShutdown, LastError());
    }
    const std::int32_t result =
        static_cast<std::int32_t>(S3RE_CALL(kCloseSocket, Lobby_Winsock_closesocket)(session->socket));
    if (result != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineCloseSocket, LastError());
    }
    session->socket = kInvalidSocket;
    return result;
}

namespace {
std::int32_t __fastcall CloseSocket(lobby::CUDPSession* self) {
    return Lobby_CUDPSession_Close(self, nullptr);
}
}  // namespace

// Purpose: Sends a datagram to a lobby address over the UDP socket.
std::int32_t __fastcall Lobby_CUDPSession_SendTo(s3re::game::lobby::CUDPSession* self, void* /*edx*/, s3re::game::lobby::SocketAddress* to, const void* data,
                                                 std::uint32_t size) {
    CUDPSession* const session = self;
    void* const target = SockAddrOf(to);
    const std::int32_t sent = static_cast<std::int32_t>(
        S3RE_CALL(kSendTo, Lobby_Winsock_sendto)(session->socket, data, size, 0, target, kSockAddrBytes));
    if (sent == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineSendTo, LastError());
    }
    return sent;
}

// Purpose: Forgets an address in the list of addresses the UDP socket has
// received from (when that player or server leaves, probably).
void __fastcall Lobby_CUDPSession_RemoveSender(s3re::game::lobby::CUDPSession* self, void* /*edx*/, s3re::game::lobby::SocketAddress* address) {
    auto& senders = self->senders;
    if (senders.length == 0) {
        return;
    }
    std::int32_t index = 0;
    if (senders.Find(&address, kFindExact, &index) == 0) {
        return;
    }
    SocketAddress** const entries = senders.Elements();
    SocketAddress* const removed = entries[index];
    for (std::int32_t i = index; i < static_cast<std::int32_t>(senders.length) - 1; ++i) {
        entries[i] = entries[i + 1];
    }
    --senders.length;
    --senders.filled;
    if (removed != nullptr) {
        S3RE_CALL(kDestroyHostName, DestroyStringMember14_411980)(removed, nullptr);
        msvc6::GameOperatorDelete(removed);
    }
}

// Purpose: Tells whether a datagram is waiting on the UDP socket (without
// waiting).
std::uint32_t __fastcall Lobby_CUDPSession_IsReadable(s3re::game::lobby::CUDPSession* self, void* /*edx*/) {
    const TimeVal immediately{0, 0};
    const std::int32_t result = SelectReadable(self, &immediately);
    if (result == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineIsReadable, LastError());
    }
    return result == 1 ? 1 : 0;
}

// Purpose: Waits up to a time (milliseconds, or forever) for a datagram on
// the UDP socket; on time-out returns false or, if asked to, throws the
// time-out exception.
std::uint32_t __fastcall Lobby_CUDPSession_Wait(s3re::game::lobby::CUDPSession* self, void* /*edx*/, std::uint32_t milliseconds,
                                                std::uint32_t throwOnTimeout) {
    const TimeVal timeout{static_cast<std::int32_t>(milliseconds / kMillisecondsPerSecond),
                          static_cast<std::int32_t>(milliseconds % kMillisecondsPerSecond * kMicrosecondsPerMillisecond)};
    const std::int32_t result = SelectReadable(self, milliseconds == kInfinite ? nullptr : &timeout);
    const std::uint32_t upper = static_cast<std::uint32_t>(result) & 0xFFFFFF00u;
    if (result == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineWait, LastError());
    }
    if (result != 0) {
        return upper | 1;
    }
    if (static_cast<std::uint8_t>(throwOnTimeout) != 0) {
        S3RE_CALL(kThrowTimeout, Win32_ThrowTimeout)(texts::kNoDataReady.c_str(), texts::kLobbyFile.c_str(),
                                                     kLineNoData);
    }
    return upper;
}

}  // namespace s3re::game
