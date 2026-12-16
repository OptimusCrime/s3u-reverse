// CConsoleThread::CheckWinsock (0x004116c0, Dirk\ConsoleInit.cpp; was
// App_sub_4116c0): thiscall, no arguments, void (vf04 0x404b60 calls it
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
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// net/lobby_socket_address.cpp, net/lobby_winsock.cpp, framework/string_members.cpp
void* __fastcall Lobby_CSocketAddress_Construct(s3re::game::lobby::SocketAddress* self, void* edx, std::uint32_t address, std::uint32_t port);
void* __fastcall Lobby_CSocketAddress_ConstructFromSockAddr(s3re::game::lobby::SocketAddress* self, void* edx, const void* sockaddr);
void* __fastcall Lobby_CSocketAddress_GetSockAddr(lobby::SocketAddress* self, void* edx);
void* __fastcall Lobby_CWinsockLoader_Construct(void* self, void* edx);
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* x);
std::uint32_t __fastcall Lobby_Winsock_WSAStartup(std::uint32_t version, std::uint32_t data);
std::uint32_t __fastcall Lobby_Winsock_socket(std::uint32_t family, std::uint32_t type, std::uint32_t protocol);
std::uint32_t __fastcall Lobby_Winsock_bind(std::uint32_t s, std::uint32_t name, std::uint32_t length);
std::uint32_t __fastcall Lobby_Winsock_getsockname(std::uint32_t s, std::uint32_t name, std::uint32_t length);
std::uint32_t __stdcall Lobby_Winsock_WSACleanup();
void __fastcall Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line,
                                       std::int32_t code);  // net/lobby_socket_error.cpp

namespace {

using lobby::SocketAddress;

// The part of CConsoleThread this function uses.
#pragma pack(push, 1)
struct ConsoleWinsockFields {
    std::uint8_t unk000[0x39];
    std::uint8_t winsock_ok;  // +0x39 WinSock works (this function)
};
#pragma pack(pop)
static_assert(offsetof(ConsoleWinsockFields, winsock_ok) == 0x39);

constexpr std::uint32_t kWinsockVersion = 0x101;  // WinSock 1.1
constexpr std::uint32_t kAfInet = 2;
constexpr std::uint32_t kSockDgram = 2;
constexpr std::uint32_t kInvalidSocket = 0xffffffffu;
constexpr std::uint32_t kSockAddrSize = 16;       // sizeof(sockaddr_in)
constexpr std::size_t kWsaDataBytes = 0x190;      // sizeof(WSADATA)

constexpr char kCSocketErrorPointerName[] = ".PAVCSocketError@Lobby@@";

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

int CatchSocketError(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCSocketErrorPointer, kCSocketErrorPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// local = temp, then the temporary destroyed (also when the assignment
// throws: the original's unwind action 0x411980).
void AssignFromTemporary(SocketAddress* local, SocketAddress* temp) {
    __try {
        LobbyRecord_Assign_5ed590(local, nullptr, temp);
    } __finally {
        msvc6::String_Destroy(&temp->host, nullptr);
    }
}

// 0x41172f..0x4118a4: the try block (states 1..5).
void OpenTestSocket(ConsoleWinsockFields* console, SocketAddress* local) {
    std::uint32_t s = 0;
    if (console->winsock_ok != 0) {
        // The constructor leaves sin_zero (+0x0c..+0x13) alone: in the
        // original, uninitialized bytes of its frame, copied into `local`
        // and passed to bind (which ignores them); ours 0.
        SocketAddress any{};
        Lobby_CSocketAddress_Construct(&any, nullptr, 0, 0);
        AssignFromTemporary(local, &any);
        if (console->winsock_ok != 0) {
            s = Lobby_Winsock_socket(kAfInet, kSockDgram, 0);
            if (s == kInvalidSocket) {
                console->winsock_ok = 0;
            }
        }
    }
    if (console->winsock_ok == 0) {
        return;
    }
    if (Lobby_Winsock_bind(s, Word(Lobby_CSocketAddress_GetSockAddr(local, nullptr)), kSockAddrSize) != 0) {
        console->winsock_ok = 0;
    }
    if (console->winsock_ok == 0) {
        return;
    }
    std::uint8_t name[kSockAddrSize];
    std::uint32_t length = kSockAddrSize;
    if (Lobby_Winsock_getsockname(s, Word(name), Word(&length)) != 0 || length != kSockAddrSize) {
        console->winsock_ok = 0;
        return;
    }
    SocketAddress bound;
    Lobby_CSocketAddress_ConstructFromSockAddr(&bound, nullptr, name);
    AssignFromTemporary(local, &bound);
}

void TryOpenTestSocket(ConsoleWinsockFields* console, SocketAddress* local) {
    void* caught = nullptr;
    __try {
        OpenTestSocket(console, local);
    } __except (CatchSocketError(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
        console->winsock_ok = 0;
    }
}

}  // namespace

// Purpose: At startup, checks whether WinSock works (it starts, and a UDP
// socket can be made and bound to a free port), probably to decide whether
// the internet lobby can be offered; the result is the flag at +0x39.
void __fastcall CConsoleThread_CheckWinsock(s3re::game::ConsoleThreadFields* self, void*) {
    auto* console = reinterpret_cast<ConsoleWinsockFields*>(self);
    SocketAddress local;
    Lobby_CSocketAddress_Construct(&local, nullptr, 0, 0);
    __try {
        std::uint32_t loader = 0;  // the CWinsockLoader (an empty object)
        Lobby_CWinsockLoader_Construct(&loader, nullptr);
        console->winsock_ok = 1;
        std::uint8_t data[kWsaDataBytes];
        if (Lobby_Winsock_WSAStartup(kWinsockVersion, Word(data)) != 0) {
            console->winsock_ok = 0;
        }
        TryOpenTestSocket(console, &local);
        Lobby_Winsock_WSACleanup();
    } __finally {
        // The original's state 0/7 unwind action and its inline destroy.
        msvc6::String_Destroy(&local.host, nullptr);
    }
}

using CheckWinsockFn = void(__fastcall*)(s3re::game::ConsoleThreadFields* self, void* edx);
S3RE_HOOK(0x004116c0, CConsoleThread_CheckWinsock, CheckWinsockFn, Original_CConsoleThread_CheckWinsock,
          CConsoleThread_CheckWinsock);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the WinSock entry points (g_winsockEntryPoints) are replaced by
// fakes that log their arguments and answer from the case's choices; the
// fake bind can throw a Lobby::CSocketError (through the game's thrower
// 0x5edd80), the fake socket a Win32 exception of another type is not
// needed (no other catch). Heap through the scene kit.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kThis = 0x100;
constexpr std::uintptr_t kThrowSocketError = 0x005edd80;  // Lobby_ThrowSocketError (fastcall text, file; line, code)

enum WinsockSlot : int { kSlotSocket = 0, kSlotBind = 1, kSlotGetSockName = 2, kSlotWSAStartup = 10, kSlotWSACleanup = 11 };

struct Answers {
    std::uint32_t startup = 0;
    std::uint32_t socket = 0;
    std::uint32_t bind = 0;
    bool bindThrows = false;
    std::uint32_t getsockname = 0;
    std::uint32_t length = 16;
    std::uint8_t name[16] = {};
};
Answers g_answers;

std::uint32_t __stdcall FakeStartup(std::uint32_t version, std::uint32_t data) {
    test::scene::Log({0x57a0u, version, test::scene::Norm(data)});
    std::memset(reinterpret_cast<void*>(static_cast<std::uintptr_t>(data)), 0x5a, kWsaDataBytes);
    return g_answers.startup;
}
std::uint32_t __stdcall FakeCleanup() {
    test::scene::Log({0xc1ea});
    return 0;
}
std::uint32_t __stdcall FakeSocket(std::uint32_t family, std::uint32_t type, std::uint32_t protocol) {
    test::scene::Log({0x50c0u, family, type, protocol});
    return g_answers.socket;
}
std::uint32_t __stdcall FakeBind(std::uint32_t s, std::uint32_t name, std::uint32_t length) {
    std::uint8_t bytes[16];
    std::memcpy(bytes, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(name)), 16);
    std::uint32_t words[4];
    std::memcpy(words, bytes, 16);
    // words[2..3]: sin_zero, uninitialized stack bytes in the original
    // (see AssignFromTemporary's caller); not compared.
    test::scene::Log({0xb1edu, s, words[0], words[1], length});
    if (g_answers.bindThrows) {
        S3RE_CALL(kThrowSocketError, Lobby_ThrowSocketError)("bind", "file", 77, 10048);
    }
    return g_answers.bind;
}
std::uint32_t __stdcall FakeGetSockName(std::uint32_t s, std::uint32_t name, std::uint32_t length) {
    auto* len = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(length));
    test::scene::Log({0x6e5eu, s, *len});
    std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(name)), g_answers.name, 16);
    *len = g_answers.length;
    return g_answers.getsockname;
}

struct SavedLoader {
    std::uint8_t tried;
    std::uint8_t failed;
    void* entries[17];
};

SavedLoader SaveLoader() {
    SavedLoader saved{g_winsockLoadTried.get(), g_winsockLoadFailed.get(), {}};
    std::memcpy(saved.entries, g_winsockEntryPoints.get(), sizeof(saved.entries));
    return saved;
}

void RestoreLoader(const SavedLoader& saved) {
    g_winsockLoadTried.get() = saved.tried;
    g_winsockLoadFailed.get() = saved.failed;
    std::memcpy(g_winsockEntryPoints.get(), saved.entries, sizeof(saved.entries));
}

void InstallFakes(test::Rng& r) {
    g_winsockLoadTried.get() = 1;
    g_winsockLoadFailed.get() = 0;
    void** entries = g_winsockEntryPoints.get();
    // A missing entry point: the wrappers answer WSAEFAULT.
    entries[kSlotWSAStartup] = r.Chance(1, 12) ? nullptr : reinterpret_cast<void*>(&FakeStartup);
    entries[kSlotSocket] = r.Chance(1, 12) ? nullptr : reinterpret_cast<void*>(&FakeSocket);
    entries[kSlotBind] = r.Chance(1, 12) ? nullptr : reinterpret_cast<void*>(&FakeBind);
    entries[kSlotGetSockName] = r.Chance(1, 12) ? nullptr : reinterpret_cast<void*>(&FakeGetSockName);
    entries[kSlotWSACleanup] = reinterpret_cast<void*>(&FakeCleanup);
}

void ChooseAnswers(test::Rng& r) {
    Answers a;
    a.startup = r.Chance(1, 6) ? 10091u : 0u;
    a.socket = r.Chance(1, 6) ? kInvalidSocket : r.Next32() & 0xffff;
    a.bind = r.Chance(1, 6) ? 0xffffffffu : 0u;
    a.bindThrows = r.Chance(1, 6);
    a.getsockname = r.Chance(1, 6) ? 0xffffffffu : 0u;
    a.length = r.Chance(1, 6) ? r.Below(20) : 16u;
    r.Fill(a.name, sizeof(a.name));
    g_answers = a;
}

using test::scene::Result;

void Compare(test::Context& ctx, CheckWinsockFn ours, int cases) {
    const SavedLoader saved = SaveLoader();
    static std::uint8_t initial[test::scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = test::scene::Current().scene;
        fill.Fill(s, test::scene::kSceneBytes);
        std::memcpy(initial, s, sizeof(initial));
        InstallFakes(fill);
        ChooseAnswers(fill);
        void* const self = test::scene::ScenePtr(kThis);
        test::scene::RunOptions options;
        options.seed = fill.Next64();
        const Result a = test::scene::Run(initial, options, [&] {
            Original_CConsoleThread_CheckWinsock(static_cast<s3re::game::ConsoleThreadFields*>(self), nullptr);
            return 0u;
        });
        const Result b = test::scene::Run(initial, options, [&] {
            ours(static_cast<s3re::game::ConsoleThreadFields*>(self), nullptr);
            return 0u;
        });
        if (!test::scene::Same(ctx, a, b, 0, "CConsoleThread_CheckWinsock", i)) {
            break;
        }
    }
    RestoreLoader(saved);
}

// Wrong: a failed getsockname is ignored when only the length is wrong.
void __fastcall WrongCheck(s3re::game::ConsoleThreadFields* self, void* edx) {
    CConsoleThread_CheckWinsock(self, edx);
    if (g_answers.getsockname == 0 && g_answers.length != 16 && g_answers.startup == 0 &&
        g_answers.socket != kInvalidSocket && g_answers.bind == 0 && !g_answers.bindThrows) {
        reinterpret_cast<ConsoleWinsockFields*>(self)->winsock_ok = 1;
    }
}

}  // namespace

S3RE_TEST(ConsoleCheckWinsock_MatchOriginal) {
    Compare(ctx, &CConsoleThread_CheckWinsock, 2000);
}

S3RE_TEST(ConsoleCheckWinsock_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongCheck, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
