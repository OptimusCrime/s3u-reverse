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
#include "test/callee_stub.h"
#include "test/difftest.h"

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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests.
//
// Loader: LoadLibraryA and GetProcAddress replaced in S3.EXE's import table
// by recording fakes (null now and then, by the case and the call's index);
// the two flags and the 17 pointers start random (the flags mostly clear)
// and are restored afterwards. Compared: EAX, the calls (names by contents)
// and the 19 globals.
//
// Wrappers: each entry point is either null or a recording fake with the
// right argument count (its arguments and a return value fixed by the
// case); random arguments. Compared: EAX and the recorded calls.
// ---------------------------------------------------------------------------

namespace {

std::vector<std::string>* g_winsockLog = nullptr;
std::uint32_t g_winsockCase = 0;
std::uint32_t g_winsockCalls = 0;

std::uint32_t WinsockHash() {
    std::uint32_t h = g_winsockCase ^ (++g_winsockCalls * 0x9E3779B9u);
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

void* __stdcall FakeLoadLibraryA(const char* name) {
    g_winsockLog->push_back(std::string("LoadLibraryA ") + name);
    return WinsockHash() % 6 == 0 ? nullptr : reinterpret_cast<void*>(0x10000000u + (g_winsockCase & 0xff0000u));
}

void* __stdcall FakeGetProcAddress(void* module, const char* name) {
    g_winsockLog->push_back("GetProcAddress " + std::to_string(reinterpret_cast<std::uintptr_t>(module)) + " " + name);
    const std::uint32_t h = WinsockHash();
    return h % 24 == 0 ? nullptr : reinterpret_cast<void*>(static_cast<std::uintptr_t>(h | 1));
}

struct LoaderState {
    std::uint8_t tried;
    std::uint8_t failed;
    void* entries[kWinsockEntryCount];
    bool operator==(const LoaderState& o) const {
        if (tried != o.tried || failed != o.failed) {
            return false;
        }
        for (int i = 0; i < kWinsockEntryCount; ++i) {
            if (entries[i] != o.entries[i]) {
                return false;
            }
        }
        return true;
    }
};

LoaderState ReadState() {
    LoaderState state{g_winsockLoadTried.get(), g_winsockLoadFailed.get(), {}};
    for (int i = 0; i < kWinsockEntryCount; ++i) {
        state.entries[i] = g_winsockEntryPoints.get()[i];
    }
    return state;
}

void WriteState(const LoaderState& state) {
    g_winsockLoadTried.get() = state.tried;
    g_winsockLoadFailed.get() = state.failed;
    for (int i = 0; i < kWinsockEntryCount; ++i) {
        g_winsockEntryPoints.get()[i] = state.entries[i];
    }
}

struct LoaderRun {
    std::uint32_t eax;
    std::vector<std::string> log;
    LoaderState after;
};

LoaderRun RunLoader(ConstructFn fn, const LoaderState& start, std::uint32_t object) {
    LoaderRun run{};
    WriteState(start);
    g_winsockLog = &run.log;
    g_winsockCalls = 0;
    auto* const self = reinterpret_cast<lobby::CWinsockLoader*>(static_cast<std::uintptr_t>(object));
    run.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(self, nullptr)));
    g_winsockLog = nullptr;
    run.after = ReadState();
    return run;
}

int CompareLoader(test::Context& ctx, ConstructFn candidate, int cases) {
    const LoaderState saved = ReadState();
    LoadLibraryAImport fakeLoad = &FakeLoadLibraryA;
    GetProcAddressImport fakeGet = &FakeGetProcAddress;
    test::PatchBytes(g_importLoadLibraryA.address(), &fakeLoad, 4);
    test::PatchBytes(g_importGetProcAddress.address(), &fakeGet, 4);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        LoaderState start{};
        start.tried = static_cast<std::uint8_t>(ctx.rng().Chance(1, 6) ? 1 + ctx.rng().Below(255) : 0);
        start.failed = static_cast<std::uint8_t>(ctx.rng().Chance(1, 6) ? 1 + ctx.rng().Below(255) : 0);
        for (void*& entry : start.entries) {
            entry = reinterpret_cast<void*>(static_cast<std::uintptr_t>(ctx.rng().Next32()));
        }
        g_winsockCase = ctx.rng().Next32();
        const std::uint32_t object = ctx.rng().Next32();
        const LoaderRun expected = RunLoader(Original_Lobby_CWinsockLoader_Construct, start, object);
        const LoaderRun actual = RunLoader(candidate, start, object);
        if (!S3RE_EXPECT_EQ(expected.eax, actual.eax) || !S3RE_EXPECT(expected.log == actual.log) ||
            !S3RE_EXPECT(expected.after == actual.after)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
        }
    }
    test::UnpatchBytes(g_importGetProcAddress.address());
    test::UnpatchBytes(g_importLoadLibraryA.address());
    WriteState(saved);
    return failures;
}

// Wrong: a missing module doesn't set the failed flag.
lobby::CWinsockLoader* __fastcall WrongLoader(lobby::CWinsockLoader* self, void* edx) {
    const std::uint8_t tried = g_winsockLoadTried.get();
    const std::uint8_t failed = g_winsockLoadFailed.get();
    Lobby_CWinsockLoader_Construct(self, edx);
    if (tried == 0 && failed == 0 && g_winsockLog != nullptr && g_winsockLog->size() == 1) {
        g_winsockLoadFailed.get() = 0;
    }
    return self;
}

// The recording entry points.
struct ApiCall {
    int count;
    std::uint32_t args[6];
    bool operator==(const ApiCall& o) const {
        if (count != o.count) {
            return false;
        }
        for (int i = 0; i < count; ++i) {
            if (args[i] != o.args[i]) {
                return false;
            }
        }
        return true;
    }
};
std::vector<ApiCall>* g_apiLog = nullptr;

std::uint32_t RecordApi(int count, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d,
                        std::uint32_t e, std::uint32_t f) {
    g_apiLog->push_back({count, {a, b, c, d, e, f}});
    return WinsockHash();
}
std::uint32_t __stdcall FakeApi0() { return RecordApi(0, 0, 0, 0, 0, 0, 0); }
std::uint32_t __stdcall FakeApi1(std::uint32_t a) { return RecordApi(1, a, 0, 0, 0, 0, 0); }
std::uint32_t __stdcall FakeApi2(std::uint32_t a, std::uint32_t b) { return RecordApi(2, a, b, 0, 0, 0, 0); }
std::uint32_t __stdcall FakeApi3(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return RecordApi(3, a, b, c, 0, 0, 0);
}
std::uint32_t __stdcall FakeApi5(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d, std::uint32_t e) {
    return RecordApi(5, a, b, c, d, e, 0);
}
std::uint32_t __stdcall FakeApi6(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d, std::uint32_t e,
                                 std::uint32_t f) {
    return RecordApi(6, a, b, c, d, e, f);
}

template <typename Fn>
std::uint32_t CallWrapper(const void* fn, const std::uint32_t* a) {
    auto f = reinterpret_cast<Fn>(const_cast<void*>(fn));
    if constexpr (std::is_same_v<Fn, Wrap0>) {
        return f();
    } else if constexpr (std::is_same_v<Fn, WrapStack1>) {
        return reinterpret_cast<std::uintptr_t>(f(a[0]));
    } else if constexpr (std::is_same_v<Fn, Wrap1>) {
        return f(a[0]);
    } else if constexpr (std::is_same_v<Fn, Wrap2>) {
        return f(a[0], a[1]);
    } else if constexpr (std::is_same_v<Fn, Wrap3>) {
        return f(a[0], a[1], a[2]);
    } else if constexpr (std::is_same_v<Fn, Wrap5>) {
        return f(a[0], a[1], a[2], a[3], a[4]);
    } else {
        return f(a[0], a[1], a[2], a[3], a[4], a[5]);
    }
}

struct WrapperPair {
    const void* original;
    const void* ours;
};

void* Fake(int count) {
    switch (count) {
        case 0: return reinterpret_cast<void*>(&FakeApi0);
        case 1: return reinterpret_cast<void*>(&FakeApi1);
        case 2: return reinterpret_cast<void*>(&FakeApi2);
        case 3: return reinterpret_cast<void*>(&FakeApi3);
        case 5: return reinterpret_cast<void*>(&FakeApi5);
        default: return reinterpret_cast<void*>(&FakeApi6);
    }
}

struct WrapperRow {
    WinsockEntry entry;
    int count;
    std::uint32_t (*call)(const void* fn, const std::uint32_t* a);
};

const WrapperRow kWrapperRows[kWinsockEntryCount] = {
    {kSocket, 3, &CallWrapper<Wrap3>},         {kBind, 3, &CallWrapper<Wrap3>},
    {kGetSockName, 3, &CallWrapper<Wrap3>},    {kHtonl, 1, &CallWrapper<Wrap1>},
    {kHtons, 1, &CallWrapper<Wrap1>},          {kInetAddr, 1, &CallWrapper<Wrap1>},
    {kNtohs, 1, &CallWrapper<Wrap1>},          {kInetNtoa, 1, &CallWrapper<WrapStack1>},
    {kWSAGetLastError, 0, &CallWrapper<Wrap0>}, {kGetHostByName, 1, &CallWrapper<Wrap1>},
    {kWSAStartup, 2, &CallWrapper<Wrap2>},     {kWSACleanup, 0, &CallWrapper<Wrap0>},
    {kCloseSocket, 1, &CallWrapper<Wrap1>},    {kShutdown, 2, &CallWrapper<Wrap2>},
    {kSendTo, 6, &CallWrapper<Wrap6>},         {kRecvFrom, 6, &CallWrapper<Wrap6>},
    {kSelect, 5, &CallWrapper<Wrap5>},
};

using WrapperTable = WrapperPair[kWinsockEntryCount];

void OriginalWrappers(WrapperTable& t) {
    const void* originals[kWinsockEntryCount] = {
        reinterpret_cast<const void*>(Original_Lobby_Winsock_socket),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_bind),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_getsockname),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_htonl),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_htons),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_inet_addr),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_ntohs),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_inet_ntoa),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_WSAGetLastError),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_gethostbyname),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_WSAStartup),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_WSACleanup),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_closesocket),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_shutdown),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_sendto),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_recvfrom),
        reinterpret_cast<const void*>(Original_Lobby_Winsock_select),
    };
    for (int i = 0; i < kWinsockEntryCount; ++i) {
        t[i].original = originals[i];
    }
}

void OurWrappers(WrapperTable& t) {
    const void* ours[kWinsockEntryCount] = {
        reinterpret_cast<const void*>(&Lobby_Winsock_socket),
        reinterpret_cast<const void*>(&Lobby_Winsock_bind),
        reinterpret_cast<const void*>(&Lobby_Winsock_getsockname),
        reinterpret_cast<const void*>(&Lobby_Winsock_htonl),
        reinterpret_cast<const void*>(&Lobby_Winsock_htons),
        reinterpret_cast<const void*>(&Lobby_Winsock_inet_addr),
        reinterpret_cast<const void*>(&Lobby_Winsock_ntohs),
        reinterpret_cast<const void*>(&Lobby_Winsock_inet_ntoa),
        reinterpret_cast<const void*>(&Lobby_Winsock_WSAGetLastError),
        reinterpret_cast<const void*>(&Lobby_Winsock_gethostbyname),
        reinterpret_cast<const void*>(&Lobby_Winsock_WSAStartup),
        reinterpret_cast<const void*>(&Lobby_Winsock_WSACleanup),
        reinterpret_cast<const void*>(&Lobby_Winsock_closesocket),
        reinterpret_cast<const void*>(&Lobby_Winsock_shutdown),
        reinterpret_cast<const void*>(&Lobby_Winsock_sendto),
        reinterpret_cast<const void*>(&Lobby_Winsock_recvfrom),
        reinterpret_cast<const void*>(&Lobby_Winsock_select),
    };
    for (int i = 0; i < kWinsockEntryCount; ++i) {
        t[i].ours = ours[i];
    }
}

struct WrapperRun {
    std::uint32_t eax;
    std::vector<ApiCall> calls;
};

WrapperRun RunWrapper(const WrapperRow& row, const void* fn, const std::uint32_t* args) {
    WrapperRun run{};
    g_apiLog = &run.calls;
    g_winsockCalls = 0;
    run.eax = row.call(fn, args);
    g_apiLog = nullptr;
    return run;
}

int CompareWrappers(test::Context& ctx, const WrapperTable& table, int cases) {
    const LoaderState saved = ReadState();
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        const int w = static_cast<int>(ctx.rng().Below(kWinsockEntryCount));
        const WrapperRow& row = kWrapperRows[w];
        const bool missing = ctx.rng().Chance(1, 4);
        g_winsockEntryPoints.get()[row.entry] = missing ? nullptr : Fake(row.count);
        std::uint32_t args[6];
        for (std::uint32_t& a : args) {
            a = ctx.rng().Next32();
        }
        g_winsockCase = ctx.rng().Next32();
        const WrapperRun expected = RunWrapper(row, table[w].original, args);
        const WrapperRun actual = RunWrapper(row, table[w].ours, args);
        if (!S3RE_EXPECT_EQ(expected.eax, actual.eax) || !S3RE_EXPECT(expected.calls == actual.calls)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, wrapper %d, missing %d", i, w, missing ? 1 : 0);
            ++failures;
        }
    }
    WriteState(saved);
    return failures;
}

// Wrong: htons without its entry point returns 0.
std::uint32_t __fastcall WrongHtons(std::uint32_t value) {
    return Entry(kHtons) == nullptr ? 0 : Lobby_Winsock_htons(value);
}

}  // namespace

S3RE_TEST(WinsockLoader_MatchOriginal) {
    CompareLoader(ctx, &Lobby_CWinsockLoader_Construct, 3000);
    WrapperTable table{};
    OriginalWrappers(table);
    OurWrappers(table);
    CompareWrappers(ctx, table, 5000);
}

S3RE_TEST(WinsockLoader_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(CompareLoader(probe, &WrongLoader, 3000) > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        WrapperTable table{};
        OriginalWrappers(table);
        OurWrappers(table);
        table[kHtons].ours = reinterpret_cast<const void*>(&WrongHtons);
        S3RE_EXPECT(CompareWrappers(probe, table, 3000) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
