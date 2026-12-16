// Lobby::CUDPSession (Dirk\Lobby.cpp; RTTI): the lobby's UDP socket, with
// the addresses it has received from in a sorted list.
//
// CUDPSession (0x48 bytes): Win32::CWaitable (+0 vtable 0x65d3a4), +4 the
// local address (a CSocketAddress, 0x24 bytes, with the CWinsockLoader
// empty base at +4), +0x28 the socket (-1: none), +0x2c the senders: a
// WCPtrSortedVector<CSocketAddress> (vtable 0x65d3b0; capacity 10, grow 5).
//
// CUDPSession() (0x005edfd0): CWaitable vtable 0x65d3c8, CWinsockLoader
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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __stdcall Lobby_Winsock_WSAGetLastError();  // game/net/lobby_winsock.cpp
void __fastcall Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line,
                                       std::int32_t code);                     // game/net/lobby_socket_error.cpp
void* __fastcall LobbyRecord_Assign_5ed590(void* self, void*, const void* x);  // game/framework/string_members.cpp
void __fastcall DestroyStringMember14_411980(void* self, void*);               // game/framework/string_members.cpp
std::uint32_t __fastcall Lobby_Winsock_WSAStartup(std::uint32_t version,
                                                  std::uint32_t data);  // game/net/lobby_winsock.cpp
std::uint32_t __stdcall Lobby_Winsock_WSACleanup();                     // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_select(std::uint32_t count, std::uint32_t read, std::uint32_t write,
                                              std::uint32_t except,
                                              std::uint32_t timeout);  // game/net/lobby_winsock.cpp
void* __fastcall Lobby_CWinsockLoader_Construct(void* self, void*);    // game/net/lobby_winsock.cpp
void* __fastcall Lobby_CSocketAddress_Construct(s3re::game::lobby::SocketAddress* self, void*, std::uint32_t address,
                                                std::uint32_t port);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_Winsock_socket(std::uint32_t af, std::uint32_t type,
                                              std::uint32_t protocol);  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_bind(std::uint32_t s, std::uint32_t name,
                                            std::uint32_t length);  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_getsockname(std::uint32_t s, std::uint32_t name,
                                                   std::uint32_t length);  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_shutdown(std::uint32_t s, std::uint32_t how);  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_closesocket(std::uint32_t s);                  // game/net/lobby_winsock.cpp
std::uint32_t __fastcall Lobby_Winsock_sendto(std::uint32_t s, std::uint32_t buffer, std::uint32_t length,
                                              std::uint32_t flags, std::uint32_t to,
                                              std::uint32_t toLength);  // game/net/lobby_winsock.cpp
void __fastcall Win32_ThrowTimeout(const char* text, const char* file,
                                   std::int32_t line);  // game/framework/win32_throwers.cpp
std::uint32_t __fastcall Lobby_CUDPSession_AddSender(s3re::game::lobby::CUDPSession* self, void* edx,
                                                     std::uint32_t address);  // game/net/lobby_udp_senders.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall VectorDestructor_5f3de0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using lobby::CUDPSession;
using msvc6::String;

constexpr std::uintptr_t kWinsockLoaderConstruct = 0x005ec550;  // Lobby::CWinsockLoader::CWinsockLoader
constexpr std::uintptr_t kSessionDestroy = 0x005ee0e0;          // Lobby::CUDPSession::~CUDPSession (hooked: ours)
constexpr std::uintptr_t kAddressConstruct = 0x005ec9f0;        // CSocketAddress(address, port)
constexpr std::uintptr_t kAddressAssign = 0x005ed590;           // CSocketAddress::operator=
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

constexpr std::uint32_t kInvalidSocket = 0xFFFFFFFFu;
constexpr std::int32_t kSocketError = -1;
constexpr std::uint32_t kWinsockVersion = 0x101;  // MAKEWORD(1, 1)
constexpr std::uint32_t kAfInet = 2;
constexpr std::uint32_t kSockDgram = 2;
constexpr std::uint32_t kShutdownBoth = 2;  // SD_BOTH
constexpr std::uint32_t kSockAddrBytes = 16;
constexpr std::uint32_t kSendersCapacity = 10;
constexpr std::uint32_t kSendersGrow = 5;
constexpr std::uint32_t kFindExact = 1;  // the vector find's mode argument
constexpr std::uint32_t kMillisecondsPerSecond = 1000;
constexpr std::uint32_t kMicrosecondsPerMillisecond = 1000;
constexpr std::uint32_t kInfinite = 0xFFFFFFFFu;
constexpr std::uint32_t kWSADataBytes = 0x190;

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

#pragma pack(push, 1)
using lobby::SocketAddress;

struct FdSet {
    std::uint32_t count;
    std::uint32_t sockets[1];
};

struct TimeVal {
    std::int32_t seconds;
    std::int32_t microseconds;
};
#pragma pack(pop)

CUDPSession* AsSession(void* self) {
    return static_cast<CUDPSession*>(self);
}

using WrapperFn = std::int32_t(__fastcall*)(std::uint32_t, std::uint32_t);

std::uint32_t Ptr(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::int32_t LastError() {
    return static_cast<std::int32_t>(S3RE_CALL(kWSAGetLastError, Lobby_Winsock_WSAGetLastError)());
}

void ThrowSocketError(const GameText& condition, std::int32_t line, std::int32_t code) {
    S3RE_CALL(kThrowSocketError, Lobby_ThrowSocketError)(condition.c_str(), texts::kLobbyFile.c_str(), line, code);
}

std::uint32_t SockAddrOf(SocketAddress* address) {
    return Ptr(address->GetSockAddr());
}

// The local address = temporary (operator=), then the temporary's host
// name destroyed (inlined).
void AssignLocal(CUDPSession* session, SocketAddress* temporary) {
    S3RE_CALL(kAddressAssign, LobbyRecord_Assign_5ed590)(&session->local, nullptr, temporary);
    framework::EraseAndFree(&temporary->host);
}

// What the original's exception frame destroys when the constructor or the
// destructor throws (its unwind actions): the sender vector (0x5f3de0),
// then the local address's host name (0x411980).
void DestroyMembersOnUnwind(CUDPSession* session) {
    S3RE_CALL(kSendersDestroy, watcom::VectorDestructor_5f3de0)(
        &session->senders, nullptr);
    S3RE_CALL(kDestroyHostName, DestroyStringMember14_411980)(&session->local, nullptr);
}

// The constructor's WSAStartup check (members already built).
void StartWinsock(CUDPSession* session) {
    __try {
        std::uint8_t data[kWSADataBytes];  // WSADATA, not kept
        const std::int32_t result = static_cast<std::int32_t>(
            S3RE_CALL(kWSAStartup, Lobby_Winsock_WSAStartup)(kWinsockVersion, Ptr(data)));
        if (result != 0) {
            ThrowSocketError(texts::kErrorCheck, kLineStartup, result);
        }
    } __finally {
        if (AbnormalTermination()) {
            DestroyMembersOnUnwind(session);
        }
    }
}

std::int32_t __fastcall CloseSocket(void* self);

// The destructor's first part: closing the socket and stopping WinSock.
void CloseAndCleanUp(CUDPSession* session) {
    __try {
        if (session->socket != kInvalidSocket) {
            CloseSocket(session);
        }
        if (static_cast<std::int32_t>(S3RE_CALL(kWSACleanup, Lobby_Winsock_WSACleanup)()) != 0) {
            ThrowSocketError(texts::kRetvalZero, kLineCleanup, LastError());
        }
    } __finally {
        if (AbnormalTermination()) {
            DestroyMembersOnUnwind(session);
        }
    }
}

// select on the socket for reading.
std::int32_t SelectReadable(const CUDPSession* session, const TimeVal* timeout) {
    FdSet readable{1, {session->socket}};
    return static_cast<std::int32_t>(
        S3RE_CALL(kSelect, Lobby_Winsock_select)(0, Ptr(&readable), 0, 0, Ptr(timeout)));
}

}  // namespace

void* __fastcall Lobby_CUDPSession_Construct(s3re::game::lobby::CUDPSession* self, void* edx);
std::uint32_t __fastcall Lobby_CUDPSession_Destroy(s3re::game::lobby::CUDPSession* self, void* edx);
void* __fastcall Lobby_CUDPSession_ScalarDeletingDestructor(s3re::game::lobby::CUDPSession* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall Lobby_CUDPSession_Open(s3re::game::lobby::CUDPSession* self, void* edx, std::uint32_t port);
std::int32_t __fastcall Lobby_CUDPSession_Close(s3re::game::lobby::CUDPSession* self, void* edx);
std::int32_t __fastcall Lobby_CUDPSession_SendTo(s3re::game::lobby::CUDPSession* self, void* edx, s3re::game::lobby::SocketAddress* to, const void* data, std::uint32_t size);
std::uint32_t __fastcall Lobby_CUDPSession_RemoveSender(s3re::game::lobby::CUDPSession* self, void* edx, void* address);
std::uint32_t __fastcall Lobby_CUDPSession_IsReadable(s3re::game::lobby::CUDPSession* self, void* edx);
std::uint32_t __fastcall Lobby_CUDPSession_Wait(s3re::game::lobby::CUDPSession* self, void* edx, std::uint32_t milliseconds,
                                                std::uint32_t throwOnTimeout);

using ConstructFn = void*(__fastcall*)(s3re::game::lobby::CUDPSession*, void*);
using DestroyFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*);
using DeletingFn = void*(__fastcall*)(s3re::game::lobby::CUDPSession*, void*, std::uint32_t);
using OpenFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*, std::uint32_t);
using CloseFn = std::int32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*);
using SendToFn = std::int32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*, s3re::game::lobby::SocketAddress*, const void*, std::uint32_t);
using RemoveFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*, void*);
using ReadableFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*);
using WaitFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CUDPSession*, void*, std::uint32_t, std::uint32_t);

S3RE_HOOK(0x005edfd0, Lobby_CUDPSession_Construct, ConstructFn, Original_Lobby_CUDPSession_Construct,
          Lobby_CUDPSession_Construct);
S3RE_HOOK(0x005ee0e0, Lobby_CUDPSession_Destroy, DestroyFn, Original_Lobby_CUDPSession_Destroy,
          Lobby_CUDPSession_Destroy);
S3RE_HOOK(0x005ee0c0, Lobby_CUDPSession_ScalarDeletingDestructor, DeletingFn,
          Original_Lobby_CUDPSession_ScalarDeletingDestructor, Lobby_CUDPSession_ScalarDeletingDestructor);
S3RE_HOOK(0x005ee280, Lobby_CUDPSession_Open, OpenFn, Original_Lobby_CUDPSession_Open, Lobby_CUDPSession_Open);
S3RE_HOOK(0x005ee520, Lobby_CUDPSession_Close, CloseFn, Original_Lobby_CUDPSession_Close, Lobby_CUDPSession_Close);
S3RE_HOOK(0x005ee580, Lobby_CUDPSession_SendTo, SendToFn, Original_Lobby_CUDPSession_SendTo,
          Lobby_CUDPSession_SendTo);
S3RE_HOOK(0x005eea60, Lobby_CUDPSession_RemoveSender, RemoveFn, Original_Lobby_CUDPSession_RemoveSender,
          Lobby_CUDPSession_RemoveSender);
S3RE_HOOK(0x005eeaf0, Lobby_CUDPSession_IsReadable, ReadableFn, Original_Lobby_CUDPSession_IsReadable,
          Lobby_CUDPSession_IsReadable);
S3RE_HOOK(0x005eeb60, Lobby_CUDPSession_Wait, WaitFn, Original_Lobby_CUDPSession_Wait, Lobby_CUDPSession_Wait);

// Purpose: Constructor of the lobby's UDP socket object: no socket yet, an
// empty sender list, and WinSock started.
void* __fastcall Lobby_CUDPSession_Construct(s3re::game::lobby::CUDPSession* self, void* /*edx*/) {
    CUDPSession* const session = self;
    session->vtable = vtables::kCWaitable;
    S3RE_CALL(kWinsockLoaderConstruct, Lobby_CWinsockLoader_Construct)(&session->local, nullptr);
    static_cast<lobby::SocketAddress*>(&session->local)->Construct(0, 0);
    session->socket = kInvalidSocket;
    watcom::ConstructVector(&session->senders, kSendersCapacity, kSendersGrow, sizeof(std::uint32_t),
                            vtables::kWCBareVectorBase_voidp, vtables::kWCPtrSortedVector_CSocketAddress);
    session->vtable = vtables::kCUDPSession;
    StartWinsock(session);
    return self;
}

// Purpose: Destructor of the lobby's UDP socket object: closes the socket,
// stops WinSock and frees the sender list.
std::uint32_t __fastcall Lobby_CUDPSession_Destroy(s3re::game::lobby::CUDPSession* self, void* /*edx*/) {
    CUDPSession* const session = self;
    session->vtable = vtables::kCUDPSession;
    CloseAndCleanUp(session);
    watcom::VectorBase& senders = session->senders;
    for (std::uint32_t i = 0; i < senders.length; ++i) {
        auto* sender = reinterpret_cast<SocketAddress**>(static_cast<std::uintptr_t>(senders.data))[i];
        if (sender != nullptr) {
            framework::CallEraseAndFree(&sender->host);
            msvc6::GameOperatorDelete(sender);
        }
    }
    reinterpret_cast<watcom::PtrVector*>(&senders)->Resize(0);
    senders.length = 0;
    senders.vtable = vtables::kWCBareVectorBase_voidp;
    if (senders.data != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(senders.data)));
    }
    senders.vtable = vtables::kWCExcept;
    framework::EraseAndFree(&session->local.host);
    return 0;
}

// Purpose: The deleting destructor of the lobby's UDP socket object.
void* __fastcall Lobby_CUDPSession_ScalarDeletingDestructor(s3re::game::lobby::CUDPSession* self, void* /*edx*/, std::uint32_t flags) {
    // Through the original's address, as the original calls it (the hook
    // runs ours; the emulator spec probes it there).
    S3RE_CALL(kSessionDestroy, Lobby_CUDPSession_Destroy)(self, nullptr);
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
    SocketAddress requested{};
    requested.Construct(0, port);
    AssignLocal(session, &requested);
    session->socket = static_cast<std::uint32_t>(
        static_cast<std::int32_t>(S3RE_CALL(kSocket, Lobby_Winsock_socket)(kAfInet, kSockDgram, 0)));
    if (session->socket == kInvalidSocket) {
        ThrowSocketError(texts::kSocketValid, kLineSocket, LastError());
    }
    const std::uint32_t local = SockAddrOf(&session->local);
    if (static_cast<std::int32_t>(S3RE_CALL(kBind, Lobby_Winsock_bind)(session->socket, local, kSockAddrBytes)) !=
        0) {
        ThrowSocketError(texts::kRetvalZero, kLineBind, LastError());
    }
    std::uint8_t bound[kSockAddrBytes];
    std::int32_t length = kSockAddrBytes;
    if (static_cast<std::int32_t>(
            S3RE_CALL(kGetSockName, Lobby_Winsock_getsockname)(session->socket, Ptr(bound), Ptr(&length))) != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineGetSockName, LastError());
    }
    SocketAddress actual;
    actual.ConstructFromSockAddr(bound);
    AssignLocal(session, &actual);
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
        S3RE_CALL_AS(kCloseSocket, Lobby_Winsock_closesocket, WrapperFn)(session->socket, 0);
    if (result != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineCloseSocket, LastError());
    }
    session->socket = kInvalidSocket;
    return result;
}

namespace {
std::int32_t __fastcall CloseSocket(void* self) {
    return Lobby_CUDPSession_Close(static_cast<s3re::game::lobby::CUDPSession*>(self), nullptr);
}
}  // namespace

// Purpose: Sends a datagram to a lobby address over the UDP socket.
std::int32_t __fastcall Lobby_CUDPSession_SendTo(s3re::game::lobby::CUDPSession* self, void* /*edx*/, s3re::game::lobby::SocketAddress* to, const void* data,
                                                 std::uint32_t size) {
    CUDPSession* const session = self;
    const std::uint32_t target = SockAddrOf(to);
    const std::int32_t sent = static_cast<std::int32_t>(
        S3RE_CALL(kSendTo, Lobby_Winsock_sendto)(session->socket, Ptr(data), size, 0, target, kSockAddrBytes));
    if (sent == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineSendTo, LastError());
    }
    return sent;
}

// Purpose: Forgets an address in the list of addresses the UDP socket has
// received from (when that player or server leaves, probably).
std::uint32_t __fastcall Lobby_CUDPSession_RemoveSender(s3re::game::lobby::CUDPSession* self, void* /*edx*/, void* address) {
    watcom::VectorBase& senders = self->senders;
    if (senders.length == 0) {
        return 0;
    }
    std::int32_t index = 0;
    using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* const* key, std::uint32_t mode,
                                              std::int32_t* index);
    const auto find = reinterpret_cast<FindFn>(reinterpret_cast<const std::uint32_t*>(senders.vtable)[3]);
    if (find(&senders, nullptr, &address, kFindExact, &index) == 0) {
        return 0;
    }
    auto* const entries = reinterpret_cast<SocketAddress**>(static_cast<std::uintptr_t>(senders.data));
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
    return 0;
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the WinSock entry points (g_winsockEntryPoints) replaced by fakes
// that log their calls (arguments by value, buffers by contents) and return
// chosen results; the original and ours run on twin sessions (built by the
// original constructor; senders added by the original's AddSender
// 0x5ee8a0), under SEH (the throws captured: ThrowInfo, the error's code
// and message). Compared: EAX (where used), the logs, the throws and the
// sessions (vtable, local address bytes and host name, socket, the
// vector's fields with the block by presence, each sender's bytes and host
// name).
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kAddSender = 0x005ee8a0;  // CUDPSession::AddSender

enum : int { kEntrySocket, kEntryBind, kEntryGetSockName, kEntryHtonl, kEntryHtons, kEntryLastError = 8,
             kEntryStartup = 10, kEntryCleanup, kEntryClose, kEntryShutdown, kEntrySendTo, kEntrySelect = 16 };

struct Fakes {
    std::vector<std::uint32_t> log;
    std::int32_t results[17] = {};
    std::uint8_t bound[16] = {};
};
Fakes g_fakes;

void Log(std::uint32_t entry, std::initializer_list<std::uint32_t> values) {
    g_fakes.log.push_back(0xE0000000u | entry);
    g_fakes.log.insert(g_fakes.log.end(), values.begin(), values.end());
}

void LogBytes(const void* p, std::size_t n) {
    if (p == nullptr) {
        g_fakes.log.push_back(0xDEADu);
        return;
    }
    const auto* bytes = static_cast<const std::uint8_t*>(p);
    for (std::size_t i = 0; i < n; ++i) {
        g_fakes.log.push_back(bytes[i]);
    }
}

std::int32_t __stdcall FakeSocket(std::uint32_t af, std::uint32_t type, std::uint32_t protocol) {
    Log(kEntrySocket, {af, type, protocol});
    return g_fakes.results[kEntrySocket];
}
std::int32_t __stdcall FakeBind(std::uint32_t s, const void* address, std::uint32_t length) {
    Log(kEntryBind, {s, length});
    LogBytes(address, 8);  // sin_zero: copied from an uninitialized temporary
    return g_fakes.results[kEntryBind];
}
std::int32_t __stdcall FakeGetSockName(std::uint32_t s, void* address, std::int32_t* length) {
    Log(kEntryGetSockName, {s, static_cast<std::uint32_t>(*length)});
    std::memcpy(address, g_fakes.bound, sizeof(g_fakes.bound));
    return g_fakes.results[kEntryGetSockName];
}
std::uint32_t __stdcall FakeHtonl(std::uint32_t value) {
    return _byteswap_ulong(value);
}
std::uint32_t __stdcall FakeHtons(std::uint32_t value) {
    return _byteswap_ushort(static_cast<std::uint16_t>(value));
}
std::int32_t __stdcall FakeLastError() {
    Log(kEntryLastError, {});
    return g_fakes.results[kEntryLastError];
}
std::int32_t __stdcall FakeStartup(std::uint32_t version, void* /*data*/) {
    Log(kEntryStartup, {version});
    return g_fakes.results[kEntryStartup];
}
std::int32_t __stdcall FakeCleanup() {
    Log(kEntryCleanup, {});
    return g_fakes.results[kEntryCleanup];
}
std::int32_t __stdcall FakeClose(std::uint32_t s) {
    Log(kEntryClose, {s});
    return g_fakes.results[kEntryClose];
}
std::int32_t __stdcall FakeShutdown(std::uint32_t s, std::uint32_t how) {
    Log(kEntryShutdown, {s, how});
    return g_fakes.results[kEntryShutdown];
}
std::int32_t __stdcall FakeSendTo(std::uint32_t s, const void* data, std::uint32_t size, std::uint32_t flags,
                                  const void* to, std::uint32_t toLength) {
    Log(kEntrySendTo, {s, Ptr(data), size, flags, toLength});
    LogBytes(to, 16);
    return g_fakes.results[kEntrySendTo];
}
std::int32_t __stdcall FakeSelect(std::uint32_t n, const FdSet* read, const void* write, const void* except,
                                  const TimeVal* timeout) {
    Log(kEntrySelect, {n, read != nullptr ? read->count : 0xDEADu, read != nullptr ? read->sockets[0] : 0xDEADu,
                       Ptr(write), Ptr(except)});
    LogBytes(timeout, sizeof(TimeVal));
    return g_fakes.results[kEntrySelect];
}

// Installs the fakes (restored by the destructor, or after a crash).
class FakeWinsock {
public:
    FakeWinsock() {
        const std::uint8_t tried = 1;
        const std::uint8_t ok = 0;
        test::PatchBytes(g_winsockLoadTried.address(), &tried, 1);
        test::PatchBytes(g_winsockLoadFailed.address(), &ok, 1);
        Set(kEntrySocket, &FakeSocket);
        Set(kEntryBind, &FakeBind);
        Set(kEntryGetSockName, &FakeGetSockName);
        Set(kEntryHtonl, &FakeHtonl);
        Set(kEntryHtons, &FakeHtons);
        Set(kEntryLastError, &FakeLastError);
        Set(kEntryStartup, &FakeStartup);
        Set(kEntryCleanup, &FakeCleanup);
        Set(kEntryClose, &FakeClose);
        Set(kEntryShutdown, &FakeShutdown);
        Set(kEntrySendTo, &FakeSendTo);
        Set(kEntrySelect, &FakeSelect);
    }
    ~FakeWinsock() {
        for (auto it = patched_.rbegin(); it != patched_.rend(); ++it) {
            test::UnpatchBytes(*it);
        }
        test::UnpatchBytes(g_winsockLoadFailed.address());
        test::UnpatchBytes(g_winsockLoadTried.address());
    }

private:
    template <typename Fn>
    void Set(int entry, Fn fn) {
        const std::uintptr_t slot = g_winsockEntryPoints.address() + 4 * static_cast<std::uintptr_t>(entry);
        const std::uint32_t value = Ptr(reinterpret_cast<const void*>(fn));
        test::PatchBytes(slot, &value, 4);
        patched_.push_back(slot);
    }
    std::vector<std::uintptr_t> patched_;
};

struct Thrown {
    bool threw = false;
    std::uint32_t info = 0;
    std::uint32_t vtable = 0;
    std::int32_t code = 0;
    char text[160] = {};
};

int Capture(EXCEPTION_POINTERS* info, Thrown* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    const auto* object = *reinterpret_cast<const std::uint8_t* const*>(record->ExceptionInformation[1]);
    if (object != nullptr) {
        std::memcpy(&out->vtable, object, 4);
        const auto* message = reinterpret_cast<const String*>(object + 8);
        if (out->info == throw_info::kCSocketError) {
            std::memcpy(&out->code, object + 0x18, 4);
        }
        if (message->ptr != nullptr) {
            std::memcpy(out->text, message->ptr, message->len < 159 ? message->len : 159);
        }
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

// One call of a member under SEH: the function and its arguments.
struct Call {
    int kind;  // 0 construct, 1 destroy, 2 deleting, 3 open, 4 close, 5 send, 6 remove, 7 readable, 8 wait
    std::uint32_t a = 0, b = 0, c = 0;
};

struct Functions {
    ConstructFn construct;
    DestroyFn destroy;
    DeletingFn deleting;
    OpenFn open;
    CloseFn close;
    SendToFn sendTo;
    RemoveFn remove;
    ReadableFn readable;
    WaitFn wait;
};

Functions Originals() {
    return {Original_Lobby_CUDPSession_Construct, Original_Lobby_CUDPSession_Destroy,
            Original_Lobby_CUDPSession_ScalarDeletingDestructor, Original_Lobby_CUDPSession_Open,
            Original_Lobby_CUDPSession_Close, Original_Lobby_CUDPSession_SendTo,
            Original_Lobby_CUDPSession_RemoveSender, Original_Lobby_CUDPSession_IsReadable,
            Original_Lobby_CUDPSession_Wait};
}

Functions Ours() {
    return {&Lobby_CUDPSession_Construct, &Lobby_CUDPSession_Destroy, &Lobby_CUDPSession_ScalarDeletingDestructor,
            &Lobby_CUDPSession_Open, &Lobby_CUDPSession_Close, &Lobby_CUDPSession_SendTo,
            &Lobby_CUDPSession_RemoveSender, &Lobby_CUDPSession_IsReadable, &Lobby_CUDPSession_Wait};
}

std::uint32_t Invoke(const Functions& f, void* session, const Call& call, Thrown* thrown) {
    std::uint32_t eax = 0;
    __try {
        switch (call.kind) {
        case 0: eax = Ptr(f.construct(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr)); break;
        case 1: f.destroy(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr); break;
        case 2: eax = Ptr(f.deleting(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr, call.a)); break;
        case 3: f.open(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr, call.a); break;
        case 4: eax = static_cast<std::uint32_t>(f.close(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr)); break;
        case 5:
            eax = static_cast<std::uint32_t>(f.sendTo(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr, test::AnyPointer(call.a),
                                                      reinterpret_cast<const void*>(call.b), call.c));
            break;
        case 6: f.remove(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr, reinterpret_cast<void*>(call.a)); break;
        case 7: eax = f.readable(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr); break;
        default: eax = f.wait(static_cast<s3re::game::lobby::CUDPSession*>(session), nullptr, call.a, call.b); break;
        }
    } __except (Capture(GetExceptionInformation(), thrown)) {
    }
    return eax;
}

bool SameString(test::Context& ctx, const String& a, const String& b) {
    bool same = S3RE_EXPECT_EQ(a.len, b.len);
    same &= S3RE_EXPECT_EQ(a.res, b.res);
    same &= S3RE_EXPECT_EQ(a.allocator, b.allocator);
    same &= S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
    if (same && a.ptr != nullptr) {
        same &= S3RE_EXPECT_MEM_EQ(a.ptr, b.ptr, a.len + 1);
    }
    return same;
}

// `bytes`: 8 for the local address, whose sin_zero Open copies from an
// uninitialized temporary.
bool SameAddress(test::Context& ctx, const SocketAddress& a, const SocketAddress& b, std::size_t bytes = 16) {
    bool same = S3RE_EXPECT_EQ(a.vtable, b.vtable);
    same &= S3RE_EXPECT_MEM_EQ(&a.family, &b.family, bytes);
    same &= SameString(ctx, a.host, b.host);
    return same;
}

bool SameSession(test::Context& ctx, const CUDPSession& a, const CUDPSession& b) {
    bool same = S3RE_EXPECT_EQ(a.vtable, b.vtable);
    same &= SameAddress(ctx, a.local, b.local, 8);
    same &= S3RE_EXPECT_EQ(a.socket, b.socket);
    const watcom::VectorBase& va = a.senders;
    const watcom::VectorBase& vb = b.senders;
    same &= S3RE_EXPECT_EQ(va.vtable, vb.vtable);
    same &= S3RE_EXPECT_EQ(va.unk04, vb.unk04);
    same &= S3RE_EXPECT_EQ(va.data == 0, vb.data == 0);
    same &= S3RE_EXPECT_EQ(va.capacity, vb.capacity);
    same &= S3RE_EXPECT_EQ(va.filled, vb.filled);
    same &= S3RE_EXPECT_EQ(va.length, vb.length);
    same &= S3RE_EXPECT_EQ(va.grow, vb.grow);
    if (same && va.data != 0 && va.vtable == vtables::kWCPtrSortedVector_CSocketAddress) {
        const auto* ea = reinterpret_cast<SocketAddress* const*>(static_cast<std::uintptr_t>(va.data));
        const auto* eb = reinterpret_cast<SocketAddress* const*>(static_cast<std::uintptr_t>(vb.data));
        for (std::uint32_t i = 0; i < va.length && same; ++i) {
            same &= S3RE_EXPECT_EQ(ea[i] == nullptr, eb[i] == nullptr);
            if (same && ea[i] != nullptr) {
                same &= SameAddress(ctx, *ea[i], *eb[i]);
            }
        }
    }
    return same;
}

bool SameThrow(test::Context& ctx, const Thrown& a, const Thrown& b) {
    bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
    same &= S3RE_EXPECT_EQ(a.info, b.info);
    same &= S3RE_EXPECT_EQ(a.vtable, b.vtable);
    same &= S3RE_EXPECT_EQ(a.code, b.code);
    same &= S3RE_EXPECT_MEM_EQ(a.text, b.text, sizeof(a.text));
    return same;
}

void RandomResults(test::Context& ctx) {
    for (std::int32_t& r : g_fakes.results) {
        r = ctx.rng().Chance(1, 6) ? static_cast<std::int32_t>(ctx.rng().Below(3)) - 1 : 0;
    }
    g_fakes.results[kEntrySocket] = ctx.rng().Chance(1, 6) ? -1 : static_cast<std::int32_t>(100 + ctx.rng().Below(50));
    g_fakes.results[kEntryLastError] = static_cast<std::int32_t>(10000 + ctx.rng().Below(100));
    g_fakes.results[kEntrySendTo] =
        ctx.rng().Chance(1, 5) ? -1 : static_cast<std::int32_t>(ctx.rng().Chance(1, 4) ? ctx.rng().Next32() : 40);
    const std::int32_t selects[] = {-1, 0, 1, 2, 0x12345601, 0x100};
    g_fakes.results[kEntrySelect] = selects[ctx.rng().Below(6)];
    ctx.rng().Fill(g_fakes.bound, sizeof(g_fakes.bound));
}

// Random addresses from a small pool (some equal), built by the original
// constructor into `storage`.
SocketAddress* PoolAddress(test::Context& ctx, SocketAddress* storage, int count) {
    return &storage[ctx.rng().Below(static_cast<std::uint32_t>(count))];
}

int CompareSessions(test::Context& ctx, const Functions& ours, int cases, int* returned = nullptr) {
    const Functions originals = Originals();
    FakeWinsock fakes;
    int failures = 0;
    constexpr int kPool = 6;
    SocketAddress pool[kPool];
    for (int k = 0; k < kPool; ++k) {
        S3RE_CALL(kAddressConstruct, Lobby_CSocketAddress_Construct)(
            &pool[k], nullptr, 0x7F000001u + static_cast<std::uint32_t>(k % 3), 2000u + static_cast<std::uint32_t>(k / 3));
    }
    std::uint8_t payload[64];
    for (int i = 0; i < cases && failures < 3; ++i) {
        // Twin sessions from the original constructor (WSAStartup succeeds).
        RandomResults(ctx);
        g_fakes.results[kEntryStartup] = 0;
        auto* a = static_cast<CUDPSession*>(msvc6::GameOperatorNew(sizeof(CUDPSession)));
        auto* b = static_cast<CUDPSession*>(msvc6::GameOperatorNew(sizeof(CUDPSession)));
        ctx.rng().Fill(a, sizeof(*a));
        std::memcpy(b, a, sizeof(*a));
        Thrown ignored;
        Call construct{0};
        Invoke(originals, a, construct, &ignored);
        Invoke(originals, b, construct, &ignored);
        const std::uint32_t senders = ctx.rng().Below(6);
        for (std::uint32_t k = 0; k < senders; ++k) {
            SocketAddress* address = PoolAddress(ctx, pool, kPool);
            S3RE_CALL(kAddSender, Lobby_CUDPSession_AddSender)(a, nullptr, Ptr(address));
            S3RE_CALL(kAddSender, Lobby_CUDPSession_AddSender)(b, nullptr, Ptr(address));
        }
        a->socket = b->socket = ctx.rng().Chance(1, 4) ? kInvalidSocket : 100 + ctx.rng().Below(9);
        // The call.
        Call call{static_cast<int>(ctx.rng().Below(9))};
        bool fresh = false;  // constructs into raw memory
        switch (call.kind) {
        case 0: fresh = true; break;
        case 2: call.a = ctx.rng().Below(4); break;
        case 3: call.a = ctx.rng().Chance(1, 3) ? 0 : ctx.rng().Below(65536); break;
        case 5:
            call.a = Ptr(PoolAddress(ctx, pool, kPool));
            call.b = Ptr(payload);
            call.c = ctx.rng().Below(sizeof(payload));
            break;
        case 6: call.a = Ptr(PoolAddress(ctx, pool, kPool)); break;
        case 8: {
            const std::uint32_t times[] = {0, 1, 999, 1000, 1001, 123456, kInfinite, ctx.rng().Next32()};
            call.a = times[ctx.rng().Below(8)];
            call.b = ctx.rng().Chance(1, 2) ? 0 : (ctx.rng().Chance(1, 2) ? 1 : 0x100);
            break;
        }
        default: break;
        }
        RandomResults(ctx);
        if (fresh) {
            // Destroy the twins first (no logs), then construct into fresh blocks.
            Invoke(originals, a, Call{1}, &ignored);
            Invoke(originals, b, Call{1}, &ignored);
            ctx.rng().Fill(a, sizeof(*a));
            std::memcpy(b, a, sizeof(*a));
        }
        g_fakes.log.clear();
        Thrown ta, tb;
        const std::uint32_t ea = Invoke(originals, a, call, &ta);
        const std::vector<std::uint32_t> logA = g_fakes.log;
        g_fakes.log.clear();
        const std::uint32_t eb = Invoke(ours, b, call, &tb);
        const std::vector<std::uint32_t> logB = g_fakes.log;
        bool same = SameThrow(ctx, ta, tb);
        same &= S3RE_EXPECT(logA == logB);
        if (returned != nullptr && !ta.threw) {
            ++returned[call.kind];
        }
        if (!ta.threw && !tb.threw) {
            if (call.kind == 0 || call.kind == 2) {
                same &= S3RE_EXPECT_EQ(ea - Ptr(a), eb - Ptr(b));
            } else if (call.kind == 4 || call.kind == 5 || call.kind == 7 || call.kind == 8) {
                same &= S3RE_EXPECT_EQ(ea, eb);
            }
        }
        if (!(call.kind == 2 && (call.a & 1) != 0 && !ta.threw)) {  // not freed
            same &= SameSession(ctx, *a, *b);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (call %d, a=%u b=%u)", i, call.kind, call.a, call.b);
            ++failures;
        }
        // The sessions are leaked (a thrown destructor or constructor leaves
        // them half-built; the blocks are small).
    }
    for (SocketAddress& address : pool) {
        framework::EraseAndFree(&address.host);
    }
    return failures;
}

// Wrong: IsReadable true for any positive result.
std::uint32_t __fastcall WrongReadable(void* self, void*) {
    const TimeVal immediately{0, 0};
    const std::int32_t result = SelectReadable(AsSession(self), &immediately);
    if (result == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineIsReadable, LastError());
    }
    return result > 0 ? 1 : 0;
}

// Wrong: the timeout's microseconds left out.
std::uint32_t __fastcall WrongWait(void* self, void*, std::uint32_t milliseconds, std::uint32_t throwOnTimeout) {
    const TimeVal timeout{static_cast<std::int32_t>(milliseconds / kMillisecondsPerSecond), 0};
    const std::int32_t result = SelectReadable(AsSession(self), milliseconds == kInfinite ? nullptr : &timeout);
    if (result == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineWait, LastError());
    }
    if (result != 0) {
        return (static_cast<std::uint32_t>(result) & 0xFFFFFF00u) | 1;
    }
    (void)throwOnTimeout;
    return 0;
}

}  // namespace

S3RE_TEST(LobbyUDPSession_MatchOriginal) {
    int returned[9] = {};
    CompareSessions(ctx, Ours(), 1500, returned);
    // Every member returned normally in some cases (not only threw).
    for (int kind = 0; kind < 9; ++kind) {
        if (!S3RE_EXPECT(returned[kind] > 0)) {
            ctx.Fail(__FILE__, __LINE__, "  call %d never returned", kind);
        }
    }
}

S3RE_TEST(LobbyUDPSession_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.readable = test::AnyFunction(&WrongReadable);
        S3RE_EXPECT(CompareSessions(probe, wrong, 400) > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.wait = test::AnyFunction(&WrongWait);
        S3RE_EXPECT(CompareSessions(probe, wrong, 400) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
