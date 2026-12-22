// LobbyClient::CLobbyClient::CLobbyClient (0x005dc870; Dirk\lobbyclient.cpp).
// thiscall (WCValOrderedVector<String> servers (by value, 0x1c bytes), const
// GUID* application) ret 0x20; EAX = this.
//   Win32::CObject (0x610320); +4 = 0; three Watcom vectors built with
//   capacity 10, grow 5: +8 (0x5ddf90, WCValOrderedVector<CSocketAddress>
//   0x65d0f4), +0x24 (0x5de090, WCValSortedVector<CLobbyServer> 0x65d204),
//   +0x40 (0x5ddf90, 0x65d0f4); the GUID copied to +0x5c; the strings
//   +0x6c, +0x80, +0x90, +0xa0 made empty by _Tidy(false) with the low byte
//   of `application` (its stack slot) as allocator byte; +0xb0 = +0xb1 = 0;
//   the vtable 0x65d284. Then for each server text ("host:port"): its index
//   checked (0x428c80), a local CSocketAddress built from it (0x5eca70) and
//   inserted at the end of +8 (0x5def20; the copy's host name gets the low
//   byte of the local's address as allocator byte, see below), the local's
//   host name erased (0x407b10) and freed (_Tidy(true)). At the end the
//   by-value vector gets the WCVectorBase<String> vtable 0x655a24 and is
//   destroyed (0x414770).
// The local sits at the entry ESP - 0x30 in the original's frame (entry ESP
// = the address of the return address), so the inserted copy's allocator
// byte is the low byte of that address; ours sets it from
// _AddressOfReturnAddress() (the same slot, as lobby_message_readers.cpp
// does).
// Known difference: the sockaddr padding (+0xc..+0x13) of the inserted
// copies comes from the original local's frame leftovers (0x5eca70 does not
// write it); ours is 0 (docs/reimplementation_notes.md; nothing reads it, the
// address comparisons use family, port and address). The test masks it.
// Unwinding (0x64bab6): the members built so far and the by-value vector on
// a throw (out of memory, or a bad index); ours has none.

#include "game/call.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/value_vectors.h"

#include <intrin.h>

#include <cstdint>
#include <cstring>
#include <new>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
VectorBase* __fastcall VectorConstructor_5ddf90(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // watcom/bare_vectors.cpp
VectorBase* __fastcall VectorConstructor_5de090(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
std::uint32_t __fastcall SocketAddressVector_InsertAt(VectorBase* self, void*, std::uint32_t index,
                                                      const s3re::game::lobby::SocketAddress* value);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall StringVectorDestructor_414770(VectorBase* self, void*);  // watcom/string_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

lobby::SocketAddress* __fastcall Lobby_CSocketAddress_ConstructFromText(s3re::game::lobby::SocketAddress* self, void* edx, const msvc6::String* text);

using msvc6::String;

namespace {

struct ClientArgs {
    watcom::StringVector servers;
    const framework::Guid* application;
};
static_assert(sizeof(ClientArgs) == 0x20);

constexpr std::uintptr_t kAddressVectorCtor = 0x005ddf90;  // WCVectorBase<CSocketAddress>(capacity, grow)
constexpr std::uintptr_t kServerVectorCtor = 0x005de090;   // WCVectorBase<CLobbyServer>(capacity, grow)
constexpr std::uintptr_t kAddressInsertAt = 0x005def20;    // WCValOrderedVector<CSocketAddress>::insertAt
constexpr std::uintptr_t kTextVectorDestroy = 0x00414770;  // ~WCBareVectorBase<String>
constexpr std::uint32_t kInitialCapacity = 10;
constexpr std::uint32_t kGrowStep = 5;
constexpr std::uint32_t kLocalFromEntry = 0x30;  // the local CSocketAddress: entry ESP - 0x30 in the original

void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

}  // namespace

lobby::LobbyClient* __fastcall LobbyClient_CLobbyClient_Construct(s3re::game::lobby::LobbyClient* self, void* edx, ClientArgs args);
using LobbyClientConstructFn = decltype(&LobbyClient_CLobbyClient_Construct);
S3RE_HOOK(0x005dc870, LobbyClient_CLobbyClient_Construct, LobbyClientConstructFn,
          Original_LobbyClient_CLobbyClient_Construct, LobbyClient_CLobbyClient_Construct);

lobby::LobbyClient::LobbyClient(watcom::StringVector* serverTexts, const framework::Guid* game,
                                std::uint8_t addressAllocator) {
    S3RE_ORIGINAL_VTABLE(this, kCLobbyClient);
    session = nullptr;
    S3RE_CALL(kAddressVectorCtor, watcom::VectorConstructor_5ddf90)(&vector08, nullptr, kInitialCapacity, kGrowStep);
    vector08.vtable = vtables::kWCValOrderedVector_CSocketAddress;
    S3RE_CALL(kServerVectorCtor, watcom::VectorConstructor_5de090)(&servers, nullptr, kInitialCapacity, kGrowStep);
    servers.vtable = vtables::kWCValSortedVector_CLobbyServer;
    S3RE_CALL(kAddressVectorCtor, watcom::VectorConstructor_5ddf90)(&addresses, nullptr, kInitialCapacity, kGrowStep);
    addresses.vtable = vtables::kWCValOrderedVector_CSocketAddress;
    application = *game;
    const auto allocator = msvc6::AllocatorByteFrom(game);
    for (String* text : {&logon6c, &logon80, &logon90, &serverName}) {
        MakeEmpty(text, allocator);
    }
    loggedIn = 0;
    unkB1 = 0;

    for (std::uint32_t i = 0; i < serverTexts->length; ++i) {
        const String* const text = serverTexts->At(i);
        msvc6::ObjectBytes<SocketAddress> address{};  // (zeroed: the padding the parse leaves, frame leftovers in the original)
        Lobby_CSocketAddress_ConstructFromText(address.get(), nullptr, text);
        const std::uint32_t length = vector08.length;
        S3RE_CALL(kAddressInsertAt, watcom::SocketAddressVector_InsertAt)(&vector08, nullptr, length, address.get());
        if (vector08.length > length && vector08.data != nullptr) {
            static_cast<SocketAddress*>(vector08.data)[length].host.allocator = addressAllocator;
        }
        msvc6::String_Erase(&address->host, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&address->host, nullptr, 1);
    }
}

// Purpose: builds the lobby client: its address and server lists, the game's
// GUID, and the lobby server addresses from "host:port" texts.
lobby::LobbyClient* __fastcall LobbyClient_CLobbyClient_Construct(s3re::game::lobby::LobbyClient* self, void* /*edx*/, ClientArgs args) {
    // The inserted copies' allocator byte: the original local's address.
    const char* const entry = static_cast<const char*>(_AddressOfReturnAddress());
    ::new (self) lobby::LobbyClient(&args.servers, args.application, msvc6::AllocatorByteFrom(entry - kLocalFromEntry));
    args.servers.vtable = vtables::kWCVectorBase_String;
    S3RE_CALL(kTextVectorDestroy, watcom::StringVectorDestructor_414770)(&args.servers, nullptr);
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test (scene kit: the fake heap, so blocks compare byte for byte): the
// object at scene 0 (random bytes), the GUID at 0x200, the server texts'
// block at 0x400 (0..5 strings of "host:port" shapes with buffers from
// 0x800), the vector's other fields random but consistent (capacity >=
// length = filled). Insert growth (more than 10 texts) is not reached.
// Compared: EAX, the scene, the heap and its calls.
// ---------------------------------------------------------------------------

namespace {

const char* const kServerTexts[] = {"1.2.3.4:80", "lobby.example:2300", "abc", ":5", "10.0.0.1:", "a:b:c"};

void PutText(std::uint32_t offset, std::uint32_t bufferOffset, const char* text, std::uint8_t count) {
    auto* const s = reinterpret_cast<String*>(test::scene::ScenePtr(offset));
    const auto length = static_cast<std::uint32_t>(std::strlen(text));
    std::uint8_t* const buffer = test::scene::ScenePtr(bufferOffset);
    buffer[0] = count;
    std::memcpy(buffer + 1, text, length + 1);
    s->ptr = reinterpret_cast<char*>(buffer + 1);
    s->len = length;
    s->res = length;
}

ClientArgs g_args;
constexpr std::uint32_t kPaddingAt = 0x0c;
constexpr std::uint32_t kPaddingBytes = 8;

int CompareConstruct(test::Context& ctx, LobbyClientConstructFn fn, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int n = 0; n < cases && failures < 3; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        const std::uint32_t count = rng.Below(6);
        for (std::uint32_t i = 0; i < count; ++i) {
            const char* const text = kServerTexts[rng.Below(sizeof(kServerTexts) / sizeof(kServerTexts[0]))];
            PutText(0x400 + i * sizeof(String), 0x800 + i * 0x40, text, rng.Chance(1, 4) ? 1 : 0);
        }
        rng.Fill(&g_args, sizeof(g_args));
        g_args.servers.data = test::scene::ScenePtr(0x400);
        g_args.servers.length = count;
        g_args.servers.filled = static_cast<std::int32_t>(count);
        g_args.servers.capacity = count + rng.Below(3);
        g_args.application = reinterpret_cast<const framework::Guid*>(test::scene::ScenePtr(0x200 + rng.Below(16)));
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](LobbyClientConstructFn f) {
            return test::scene::Run(initial.data(), options, [&] {
                return static_cast<std::uint32_t>(
                           reinterpret_cast<std::uintptr_t>(f(test::AnyPointer(test::scene::ScenePtr(0)), nullptr, g_args))) -
                       test::scene::SceneAt(0);
            });
        };
        test::scene::Result a = run(Original_LobbyClient_CLobbyClient_Construct);
        test::scene::Result b = run(fn);
        // The inserted addresses' sockaddr padding (+0xc..+0x13): frame
        // leftovers of the original's local (the first block on the heap).
        for (std::uint32_t i = 0; i < count; ++i) {
            std::memset(a.heap.data() + i * sizeof(lobby::SocketAddress) + kPaddingAt, 0, kPaddingBytes);
            std::memset(b.heap.data() + i * sizeof(lobby::SocketAddress) + kPaddingAt, 0, kPaddingBytes);
        }
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "CLobbyClient", n)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: the inserted copies keep our local's allocator byte.
lobby::LobbyClient* __fastcall WrongConstruct(s3re::game::lobby::LobbyClient* self, void* edx, ClientArgs args) {
    lobby::LobbyClient* const eax = LobbyClient_CLobbyClient_Construct(self, edx, args);
    if (self->vector08.data != nullptr && self->vector08.length > 0) {
        static_cast<lobby::SocketAddress*>(self->vector08.data)->host.allocator ^= 0x5a;
    }
    return eax;
}

}  // namespace

S3RE_TEST(LobbyClientConstruct_MatchOriginal) {
    CompareConstruct(ctx, &LobbyClient_CLobbyClient_Construct, 600);
}

S3RE_TEST(LobbyClientConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareConstruct(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
