// Lobby::CUDPSession::Receive (0x005ee5d0, Dirk\Lobby.cpp; was
// Lobby_sub_5ee5d0; r19-part7): (char* buffer, int length, CSocketAddress**
// lplpFrom) ret 0Ch, on a CUDPSession (socket +0x28; the sender list, a
// WCPtrSortedVector<CSocketAddress> at +0x2c, see lobby_udp_senders.cpp).
//
// n = recvfrom(socket, buffer, length, 0, &from, &fromLength = 16) through
// CWinsockLoader 0x5ec990; SOCKET_ERROR: Lobby's socket error
// (0x5edd80("retval != SOCKET_ERROR", Lobby.cpp, 2486, WSAGetLastError
// 0x5ec8c0); throws). A temporary CSocketAddress(&from) 0x5ecd00 (its +0x14
// string's allocator byte: the low byte of &from, a local of the
// original's frame at the return slot - 0x64); the list is searched for it
// (slot 3 (&pointer, 0, &index), skipped when empty); the temporary's
// string destroyed (erase(0, npos) 0x407b10, _Tidy(true) 0x402170). Not
// found: *lplpFrom = new CSocketAddress(&from) (operator new(0x24); null:
// ThrowOutOfMemory("*lplpFrom", Lobby.cpp, 2492) 0x610960), inserted
// sorted (index 0, slot 3 (&pointer, 3, &index) unless empty, insertAt
// 0x428d10). Then a second temporary CSocketAddress(&from) is looked up
// (slot 3 (&pointer, 1, &index) unless empty; not found -1) and *lplpFrom
// = the entry at the inlined checked index (watcom::CheckedIndex with the
// pointer vector's resize 0x429a00 and the length clamp); the temporary's
// string destroyed (the inlined _Split 0x4020a0 + erase(0, npos), _Tidy).
// EAX = n.
// The temporaries' strings are always empty (the constructor leaves them
// so), so ours destroys both with erase 0x407b10 (which splits first) and
// _Tidy. The original's unwinding (FuncInfo 0x68a1d0) destroys a live
// temporary's string; ours does the same in __finally blocks.

#include "game/call.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <intrin.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void* __fastcall Lobby_CSocketAddress_ConstructFromSockAddr(
    void* self, void*, const void* sockaddr);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_Winsock_recvfrom(std::uint32_t s, std::uint32_t buffer, std::uint32_t length,
                                                std::uint32_t flags, std::uint32_t from,
                                                std::uint32_t fromLength);  // game/net/lobby_winsock.cpp
std::uint32_t __stdcall Lobby_Winsock_WSAGetLastError();                    // game/net/lobby_winsock.cpp
void __fastcall Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line,
                                       std::int32_t code);  // game/net/lobby_socket_error.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

#pragma pack(push, 1)
struct UdpReceiveFields {
    std::uint8_t unk00[0x28];
    std::uint32_t socket;  // +0x28
    VectorBase senders;    // +0x2c WCPtrSortedVector<CSocketAddress>
};
struct SocketAddressTemp {  // Lobby::CSocketAddress (0x24 bytes)
    std::uint8_t bytes[0x14];
    std::uint8_t text[0x10];  // +0x14 a string (empty)
};
#pragma pack(pop)
static_assert(offsetof(UdpReceiveFields, senders) == 0x2c);
static_assert(sizeof(SocketAddressTemp) == 0x24);

constexpr std::uintptr_t kRecvFrom = 0x005ec990;         // CWinsockLoader::recvfrom (fastcall)
constexpr std::uintptr_t kLastError = 0x005ec8c0;        // WSAGetLastError wrapper
constexpr std::uintptr_t kThrowSocketError = 0x005edd80;  // (fastcall text, file; line, error)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall text, file; line)
constexpr std::uintptr_t kAddressConstruct = 0x005ecd00;  // CSocketAddress(const sockaddr*)
constexpr std::uintptr_t kStringErase = 0x00407b10;      // string::erase(pos, n)
constexpr std::uintptr_t kStringTidy = 0x00402170;       // string::_Tidy(bool)
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;  // watcom::PtrVector::resize
constexpr std::uintptr_t kInsertAt = 0x00428d10;         // insertAt(index, &value)
constexpr std::uint32_t kSockAddrBytes = 16;
constexpr std::uint32_t kSocketError = 0xffffffffu;
constexpr std::int32_t kLineSocketError = 2486;
constexpr std::int32_t kLineOutOfMemory = 2492;
constexpr std::uint32_t kSlotFind = 3;
constexpr std::uint32_t kFindExact = 0;
constexpr std::uint32_t kFindIndex = 1;
constexpr std::uint32_t kFindInsertPosition = 3;
constexpr std::uintptr_t kFromBelowReturnSlot = 0x64;  // the original's `from` local: return slot - 0x64

using Fn3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void* Ptr(std::uint32_t p) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(p));
}

constexpr std::uint32_t kNpos = 0xffffffffu;

void DestroyText(SocketAddressTemp* address) {
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(address->text), nullptr, 0,
                                                 kNpos);
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(address->text), nullptr, 1);
}

std::uint32_t Find(VectorBase* senders, std::uint32_t* key, std::uint32_t mode, std::uint32_t* index) {
    const auto* vtable = static_cast<const Fn3*>(Ptr(senders->vtable));
    return vtable[kSlotFind](senders, nullptr, Word(key), mode, Word(index));
}

// Whether the sender list holds an address equal to `from` (through a
// temporary CSocketAddress).
bool IsKnownSender(VectorBase* senders, const std::uint8_t* from) {
    SocketAddressTemp temporary;
    S3RE_CALL(kAddressConstruct, Lobby_CSocketAddress_ConstructFromSockAddr)(&temporary, nullptr, from);
    bool found = false;
    __try {
        std::uint32_t key = Word(&temporary);
        std::uint32_t index = 0;
        found = senders->length != 0 && Find(senders, &key, kFindExact, &index) != 0;
    } __finally {
        DestroyText(&temporary);
    }
    return found;
}

std::uint32_t SenderIndex(VectorBase* senders, const std::uint8_t* from) {
    SocketAddressTemp temporary;
    S3RE_CALL(kAddressConstruct, Lobby_CSocketAddress_ConstructFromSockAddr)(&temporary, nullptr, from);
    std::uint32_t result = 0;
    __try {
        std::uint32_t key = Word(&temporary);
        std::uint32_t index = 0;
        std::int32_t found = -1;
        if (senders->length != 0 && Find(senders, &key, kFindIndex, &index) != 0) {
            found = static_cast<std::int32_t>(index);
        }
        result = watcom::CheckedIndex(senders, found, [senders] {
            return S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                reinterpret_cast<watcom::PtrVector*>(senders), nullptr, 1);
        });
    } __finally {
        DestroyText(&temporary);
    }
    return result;
}

}  // namespace

using ReceiveFn = std::uint32_t(__fastcall*)(void* self, void* edx, char* buffer, std::uint32_t length,
                                             std::uint32_t* lplpFrom);

// Purpose: Receives one datagram on the lobby's UDP socket and returns the
// sender's address object (added to the session's sender list the first
// time it is seen).
std::uint32_t __fastcall Lobby_CUDPSession_Receive(void* self, void* /*edx*/, char* buffer, std::uint32_t length,
                                                   std::uint32_t* lplpFrom) {
    auto* const p = static_cast<UdpReceiveFields*>(self);
    // `from` at an address with the original's low byte (the constructor
    // stores it as the address string's allocator byte).
    alignas(4) std::uint8_t space[256 + kSockAddrBytes + 4];
    const auto wanted =
        static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()) - kFromBelowReturnSlot);
    std::uint8_t* from = space;
    while (static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(from)) != wanted) {
        ++from;
    }
    std::uint32_t fromLength = kSockAddrBytes;
    const std::uint32_t n = S3RE_CALL(kRecvFrom, Lobby_Winsock_recvfrom)(p->socket, Word(buffer), length, 0,
                                                                         Word(from), Word(&fromLength));
    if (n == kSocketError) {
        const std::uint32_t error = S3RE_CALL(kLastError, Lobby_Winsock_WSAGetLastError)();
        S3RE_CALL(kThrowSocketError, Lobby_ThrowSocketError)(texts::kRetvalNotSocketError, texts::kLobbyFile,
                                                             kLineSocketError, error);
    }
    VectorBase* const senders = &p->senders;
    if (!IsKnownSender(senders, from)) {
        void* const block = msvc6::GameOperatorNew(sizeof(SocketAddressTemp));
        std::uint32_t address = 0;
        if (block != nullptr) {
            address = Word(
                S3RE_CALL(kAddressConstruct, Lobby_CSocketAddress_ConstructFromSockAddr)(block, nullptr, from));
        }
        *lplpFrom = address;
        if (address == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLplpFrom, texts::kLobbyFile,
                                                                 kLineOutOfMemory);
        }
        std::uint32_t index = 0;
        std::uint32_t value = *lplpFrom;
        if (senders->length != 0) {
            Find(senders, &value, kFindInsertPosition, &index);
        }
        S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(senders), nullptr,
                                                         index, Word(&value));
    }
    const std::uint32_t index = SenderIndex(senders, from);
    *lplpFrom = static_cast<const std::uint32_t*>(Ptr(senders->data))[index];
    return n;
}

S3RE_HOOK(0x005ee5d0, Lobby_CUDPSession_Receive, ReceiveFn, Original_Lobby_CUDPSession_Receive,
          Lobby_CUDPSession_Receive);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a session at scene 0x100 whose sender list has
// the fake thiscall vtable (slot 3 records its call; exact lookups find the
// sender with probability 1/2, the index lookup writes a random index below
// the length (or fails), the insertion point a random index); 0..4
// senders at 0x1000 (capacity 0 now and then when empty); recvfrom 0x5ec990
// is a recording stub that writes a random sockaddr and returns a length
// (the SOCKET_ERROR case is not generated: WSAGetLastError's stub would see
// a different ECX); sometimes operator new fails (ThrowOutOfMemory).
// Compared: EAX, the scene, the heap, the logs and a thrown exception.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSession = 0x100;
constexpr std::size_t kSenders = 0x1000;
constexpr std::size_t kFromOut = 0x1f00;

std::uint8_t g_sockaddr[kSockAddrBytes];
std::uint32_t g_received = 0;
std::uint32_t g_choices = 0;

std::uint32_t RecvEffect(CGameData*, std::uint32_t, const std::uint32_t* args) {
    std::memcpy(Ptr(args[2]), g_sockaddr, kSockAddrBytes);
    return g_received;
}

void Compare(test::Context& ctx, ReceiveFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kSession, sizeof(UdpReceiveFields));
        rng.Fill(initial.data() + kFromOut, 4);
        const std::uint32_t count = rng.Below(5);
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint32_t v = 0x7000 + 0x10 * i;
            std::memcpy(initial.data() + kSenders + 4 * i, &v, 4);
        }
        rng.Fill(g_sockaddr, sizeof(g_sockaddr));
        const std::uint32_t received = rng.Below(600);
        const std::uint32_t choices = rng.Next32();
        const bool noCapacity = count == 0 && rng.Chance(1, 2);
        test::scene::RunOptions options;
        if (rng.Chance(1, 10)) {
            options.failAllocation = 0;
        }
        auto run = [&](ReceiveFn f) {
            g_received = received;
            g_choices = choices;
            test::CalleeStubs stubs;
            stubs.Install<4, kRecvFrom>(&RecvEffect);
            test::scene::ThisSlot(kSlotFind * 4, 3);
            test::scene::ThisSlot(4, 1);
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    test::scene::Current().thisResult = [](std::uint32_t slot, std::uint32_t self,
                                                           std::uint32_t* args) -> std::uint32_t {
                        if (slot != kSlotFind * 4) {
                            return 0;
                        }
                        const auto* v = static_cast<const VectorBase*>(Ptr(self));
                        const std::uint32_t mode = args[1];
                        auto* index = static_cast<std::uint32_t*>(Ptr(args[2]));
                        const std::uint32_t pick = (g_choices >> (mode * 4)) & 0xf;
                        if (mode == kFindExact) {
                            return pick & 1;
                        }
                        if (v->length == 0 || (mode == kFindIndex && (pick & 3) == 0)) {
                            return 0;
                        }
                        *index = pick % (v->length + (mode == kFindInsertPosition ? 1 : 0));
                        return 1;
                    };
                    auto* p = reinterpret_cast<UdpReceiveFields*>(test::scene::ScenePtr(kSession));
                    p->senders.vtable = test::scene::ThisVtableAddress();
                    p->senders.unk04 = 0;
                    p->senders.data = noCapacity ? 0 : test::scene::SceneAt(kSenders);
                    p->senders.capacity = noCapacity ? 0 : 8;
                    p->senders.filled = static_cast<std::int32_t>(count);
                    p->senders.length = count;
                    p->senders.grow = 5;
                    const std::uint32_t r =
                        f(p, nullptr, reinterpret_cast<char*>(test::scene::ScenePtr(0x1800)), 512,
                          reinterpret_cast<std::uint32_t*>(test::scene::ScenePtr(kFromOut)));
                    test::scene::Current().thisResult = nullptr;
                    return r;
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Lobby_CUDPSession_Receive);
        test::scene::Current().thisResult = nullptr;
        const test::scene::Result b = run(ours);
        test::scene::Current().thisResult = nullptr;
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "UdpReceive", n)) {
            return;
        }
    }
}

// Wrong: the received length is one more.
std::uint32_t __fastcall WrongReceive(void* self, void* edx, char* buffer, std::uint32_t length,
                                      std::uint32_t* lplpFrom) {
    return Lobby_CUDPSession_Receive(self, edx, buffer, length, lplpFrom) + 1;
}

}  // namespace

S3RE_TEST(LobbyUdpReceive_MatchOriginal) {
    Compare(ctx, &Lobby_CUDPSession_Receive, 2000);
}

S3RE_TEST(LobbyUdpReceive_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongReceive, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
