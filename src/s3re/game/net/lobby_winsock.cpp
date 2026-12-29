// Lobby::CWinsockLoader (Dirk\Lobby.cpp; RTTI base at +4 of
// Lobby::CSocketAddress, Lobby::CUDPSession and CLobbySession): loads
// wsock32.dll at run time, and the lobby's wrappers of its functions.
//
// CWinsockLoader::CWinsockLoader (0x005ec550): thiscall () -> this. Unless
//   g_winsockLoadTried (0x7e8c28) is set, it sets it and calls LoadLibraryA
//   ("wsock32.dll"); then, each only while g_winsockLoadFailed (0x7e8c29) is
//   clear, GetProcAddress of socket, bind, getsockname, htonl, htons,
//   inet_addr, ntohs, inet_ntoa, WSAGetLastError, gethostbyname, WSAStartup,
//   WSACleanup, closesocket, shutdown, sendto, recvfrom and select into
//   g_winsockEntryPoints (0x7e8c2c..0x7e8c6c, in this order). A null module
//   or a null address sets the failed flag (1), which ends the loading. No
//   log messages (unlike CWininetLoader).
//
// The wrappers (0x005ec7b0..0x005ec9c0, one per entry point): if the
// pointer is set, call it (stdcall) with the wrapper's arguments and return
// its EAX; otherwise return WSAEFAULT (10014; gethostbyname and inet_ntoa:
// 0). They are __fastcall (the first two arguments in ECX/EDX, the rest on
// the stack), except inet_ntoa (one stack argument) and the argument-less
// WSAGetLastError / WSACleanup, which jump to the entry point. htons and
// ntohs set only AX to 10014 (EAX is 0 there, so EAX is 10014 too).

#include "game/framework/win32_api_idioms.h"
#include "game/globals.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "hooks.h"
#include "system/program.h"

#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

namespace s3re::game {

namespace {

// The entry points' positions in g_winsockEntryPoints (load order).
enum WinsockEntry : int {
    kSocket,
    kBind,
    kGetSockName,
    kHtonl,
    kHtons,
    kInetAddr,
    kNtohs,
    kInetNtoa,
    kWSAGetLastError,
    kGetHostByName,
    kWSAStartup,
    kWSACleanup,
    kCloseSocket,
    kShutdown,
    kSendTo,
    kRecvFrom,
    kSelect,
    kWinsockEntryCount
};

const GameText* const kEntryNames[kWinsockEntryCount] = {
    &texts::kWsSocket,     &texts::kWsBind,          &texts::kWsGetSockName,      &texts::kWsHtonl,
    &texts::kWsHtons,      &texts::kWsInetAddr,      &texts::kWsNtohs,            &texts::kWsInetNtoa,
    &texts::kWsWSAGetLastError, &texts::kWsGetHostByName, &texts::kWsWSAStartup, &texts::kWsWSACleanup,
    &texts::kWsCloseSocket, &texts::kWsShutdown,     &texts::kWsSendTo,           &texts::kWsRecvFrom,
    &texts::kWsSelect,
};

constexpr std::uint32_t kWsaEFault = 10014;  // WSAEFAULT: what a wrapper returns without its entry point

void* Entry(WinsockEntry entry) {
    return g_winsockEntryPoints.get()[entry];
}

void MarkFailed() {
    g_winsockLoadFailed.get() = 1;
}

}  // namespace

// Purpose: Loads wsock32.dll and its functions the first time a lobby
// socket object is made (the lobby talks UDP through them).
lobby::CWinsockLoader* __fastcall Lobby_CWinsockLoader_Construct(lobby::CWinsockLoader* self, void*) {
    if (g_winsockLoadTried.get() != 0) {
        return self;
    }
    g_winsockLoadTried.get() = 1;
    void* module = OpenLibrary(texts::kWsock32Dll.c_str());
    if (module == nullptr) {
        MarkFailed();
        return self;
    }
    for (int entry = 0; entry < kWinsockEntryCount; ++entry) {
        if (g_winsockLoadFailed.get() != 0) {
            return self;
        }
        void* address = FunctionInLibrary(module, kEntryNames[entry]->c_str());
        g_winsockEntryPoints.get()[entry] = address;
        if (address == nullptr) {
            MarkFailed();
            return self;
        }
    }
    return self;
}

using ConstructFn = decltype(&Lobby_CWinsockLoader_Construct);
S3RE_HOOK(0x005ec550, Lobby_CWinsockLoader_Construct, ConstructFn, Original_Lobby_CWinsockLoader_Construct,
          Lobby_CWinsockLoader_Construct);

// ---------------------------------------------------------------------------
// The wrappers. Entry-point types: stdcall with N dword arguments.
// ---------------------------------------------------------------------------

using Api0 = std::uint32_t(__stdcall*)();
using Api1 = std::uint32_t(__stdcall*)(std::uint32_t);
using Api2 = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t);
using Api3 = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t);
using Api5 = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
using Api6 = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                       std::uint32_t);

// Wrapper types (the wrappers' own conventions).
using Wrap0 = std::uint32_t(__stdcall*)();
using Wrap1 = std::uint32_t(__fastcall*)(std::uint32_t);
using Wrap2 = std::uint32_t(__fastcall*)(std::uint32_t, std::uint32_t);
using Wrap3 = std::uint32_t(__fastcall*)(std::uint32_t, std::uint32_t, std::uint32_t);
using Wrap5 = std::uint32_t(__fastcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
using Wrap6 = std::uint32_t(__fastcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                         std::uint32_t);

namespace {

template <WinsockEntry E, std::uint32_t Missing>
std::uint32_t __stdcall Call0() {
    auto api = framework::ProcedureAs<Api0>(Entry(E));
    return api != nullptr ? api() : Missing;
}

template <WinsockEntry E>
char* __stdcall CallStack1(std::uint32_t a) {
    auto api = framework::ProcedureAs<char*(__stdcall*)(std::uint32_t)>(Entry(E));
    return api != nullptr ? api(a) : nullptr;
}

template <WinsockEntry E, std::uint32_t Missing, typename A>
std::uint32_t __fastcall Call1(A a) {
    auto api = framework::ProcedureAs<std::uint32_t(__stdcall*)(A)>(Entry(E));
    return api != nullptr ? api(a) : Missing;
}

template <WinsockEntry E, typename A, typename B>
std::uint32_t __fastcall Call2(A a, B b) {
    auto api = framework::ProcedureAs<std::uint32_t(__stdcall*)(A, B)>(Entry(E));
    return api != nullptr ? api(a, b) : kWsaEFault;
}

template <WinsockEntry E, typename A, typename B, typename C>
std::uint32_t __fastcall Call3(A a, B b, C c) {
    auto api = framework::ProcedureAs<std::uint32_t(__stdcall*)(A, B, C)>(Entry(E));
    return api != nullptr ? api(a, b, c) : kWsaEFault;
}

template <WinsockEntry E, typename A, typename B, typename C, typename D, typename F>
std::uint32_t __fastcall Call5(A a, B b, C c, D d, F e) {
    auto api = framework::ProcedureAs<std::uint32_t(__stdcall*)(A, B, C, D, F)>(Entry(E));
    return api != nullptr ? api(a, b, c, d, e) : kWsaEFault;
}

template <WinsockEntry E, typename A, typename B, typename C, typename D, typename F, typename G>
std::uint32_t __fastcall Call6(A a, B b, C c, D d, F e, G f) {
    auto api = framework::ProcedureAs<std::uint32_t(__stdcall*)(A, B, C, D, F, G)>(Entry(E));
    return api != nullptr ? api(a, b, c, d, e, f) : kWsaEFault;
}

}  // namespace

// Purpose (each): Calls one wsock32.dll function through the pointer the
// loader found (the lobby's UDP sockets, address conversion, start-up and
// clean-up of WinSock); WSAEFAULT when the function is missing. A socket is
// a SOCKET, pointer-sized.
std::uintptr_t __fastcall Lobby_Winsock_socket(std::uint32_t af, std::uint32_t type, std::uint32_t protocol) {
    const auto api =
        framework::ProcedureAs<std::uintptr_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t)>(Entry(kSocket));
    return api != nullptr ? api(af, type, protocol) : kWsaEFault;
}
std::uint32_t __fastcall Lobby_Winsock_bind(std::uintptr_t s, const void* name, std::uint32_t length) {
    return Call3<kBind>(s, name, length);
}
std::uint32_t __fastcall Lobby_Winsock_getsockname(std::uintptr_t s, void* name, std::uint32_t* length) {
    return Call3<kGetSockName>(s, name, length);
}
std::uint32_t __fastcall Lobby_Winsock_htonl(std::uint32_t value) {
    return Call1<kHtonl, kWsaEFault>(value);
}
std::uint32_t __fastcall Lobby_Winsock_htons(std::uint32_t value) {
    return Call1<kHtons, kWsaEFault>(value);
}
std::uint32_t __fastcall Lobby_Winsock_inet_addr(const char* text) {
    return Call1<kInetAddr, kWsaEFault>(text);
}
std::uint32_t __fastcall Lobby_Winsock_ntohs(std::uint32_t value) {
    return Call1<kNtohs, kWsaEFault>(value);
}
char* __stdcall Lobby_Winsock_inet_ntoa(std::uint32_t address) {
    return CallStack1<kInetNtoa>(address);
}
std::uint32_t __stdcall Lobby_Winsock_WSAGetLastError() {
    return Call0<kWSAGetLastError, kWsaEFault>();
}
const lobby::HostEnt* __fastcall Lobby_Winsock_gethostbyname(const char* name) {
    const auto api = framework::ProcedureAs<const lobby::HostEnt*(__stdcall*)(const char*)>(Entry(kGetHostByName));
    return api != nullptr ? api(name) : nullptr;
}
std::uint32_t __fastcall Lobby_Winsock_WSAStartup(std::uint32_t version, void* data) {
    return Call2<kWSAStartup>(version, data);
}
std::uint32_t __stdcall Lobby_Winsock_WSACleanup() {
    return Call0<kWSACleanup, kWsaEFault>();
}
std::uint32_t __fastcall Lobby_Winsock_closesocket(std::uintptr_t s) {
    return Call1<kCloseSocket, kWsaEFault>(s);
}
std::uint32_t __fastcall Lobby_Winsock_shutdown(std::uintptr_t s, std::uint32_t how) {
    return Call2<kShutdown>(s, how);
}
std::uint32_t __fastcall Lobby_Winsock_sendto(std::uintptr_t s, const void* buffer, std::uint32_t length,
                                              std::uint32_t flags, const void* to, std::uint32_t toLength) {
    return Call6<kSendTo>(s, buffer, length, flags, to, toLength);
}
std::uint32_t __fastcall Lobby_Winsock_recvfrom(std::uintptr_t s, void* buffer, std::uint32_t length,
                                                std::uint32_t flags, void* from, std::uint32_t* fromLength) {
    return Call6<kRecvFrom>(s, buffer, length, flags, from, fromLength);
}
std::uint32_t __fastcall Lobby_Winsock_select(std::uint32_t count, void* read, void* write,
                                              void* except, const void* timeout) {
    return Call5<kSelect>(count, read, write, except, timeout);
}

S3RE_HOOK(0x005ec7b0, Lobby_Winsock_socket, decltype(&Lobby_Winsock_socket), Original_Lobby_Winsock_socket, Lobby_Winsock_socket);
S3RE_HOOK(0x005ec7d0, Lobby_Winsock_bind, decltype(&Lobby_Winsock_bind), Original_Lobby_Winsock_bind, Lobby_Winsock_bind);
S3RE_HOOK(0x005ec7f0, Lobby_Winsock_getsockname, decltype(&Lobby_Winsock_getsockname), Original_Lobby_Winsock_getsockname,
          Lobby_Winsock_getsockname);
S3RE_HOOK(0x005ec810, Lobby_Winsock_htonl, decltype(&Lobby_Winsock_htonl), Original_Lobby_Winsock_htonl, Lobby_Winsock_htonl);
S3RE_HOOK(0x005ec830, Lobby_Winsock_htons, decltype(&Lobby_Winsock_htons), Original_Lobby_Winsock_htons, Lobby_Winsock_htons);
S3RE_HOOK(0x005ec850, Lobby_Winsock_inet_addr, decltype(&Lobby_Winsock_inet_addr), Original_Lobby_Winsock_inet_addr, Lobby_Winsock_inet_addr);
S3RE_HOOK(0x005ec870, Lobby_Winsock_ntohs, decltype(&Lobby_Winsock_ntohs), Original_Lobby_Winsock_ntohs, Lobby_Winsock_ntohs);
using WrapStack1 = decltype(&Lobby_Winsock_inet_ntoa);
S3RE_HOOK(0x005ec890, Lobby_Winsock_inet_ntoa, WrapStack1, Original_Lobby_Winsock_inet_ntoa,
          Lobby_Winsock_inet_ntoa);
S3RE_HOOK(0x005ec8b0, Lobby_Winsock_gethostbyname, decltype(&Lobby_Winsock_gethostbyname), Original_Lobby_Winsock_gethostbyname,
          Lobby_Winsock_gethostbyname);
S3RE_HOOK(0x005ec8c0, Lobby_Winsock_WSAGetLastError, decltype(&Lobby_Winsock_WSAGetLastError), Original_Lobby_Winsock_WSAGetLastError,
          Lobby_Winsock_WSAGetLastError);
S3RE_HOOK(0x005ec8e0, Lobby_Winsock_WSAStartup, decltype(&Lobby_Winsock_WSAStartup), Original_Lobby_Winsock_WSAStartup, Lobby_Winsock_WSAStartup);
S3RE_HOOK(0x005ec900, Lobby_Winsock_WSACleanup, decltype(&Lobby_Winsock_WSACleanup), Original_Lobby_Winsock_WSACleanup, Lobby_Winsock_WSACleanup);
S3RE_HOOK(0x005ec920, Lobby_Winsock_closesocket, decltype(&Lobby_Winsock_closesocket), Original_Lobby_Winsock_closesocket,
          Lobby_Winsock_closesocket);
S3RE_HOOK(0x005ec940, Lobby_Winsock_shutdown, decltype(&Lobby_Winsock_shutdown), Original_Lobby_Winsock_shutdown, Lobby_Winsock_shutdown);
S3RE_HOOK(0x005ec960, Lobby_Winsock_sendto, decltype(&Lobby_Winsock_sendto), Original_Lobby_Winsock_sendto, Lobby_Winsock_sendto);
S3RE_HOOK(0x005ec990, Lobby_Winsock_recvfrom, decltype(&Lobby_Winsock_recvfrom), Original_Lobby_Winsock_recvfrom, Lobby_Winsock_recvfrom);
S3RE_HOOK(0x005ec9c0, Lobby_Winsock_select, decltype(&Lobby_Winsock_select), Original_Lobby_Winsock_select, Lobby_Winsock_select);

}  // namespace s3re::game
