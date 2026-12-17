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
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <intrin.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

lobby::SocketAddress* __fastcall Lobby_CSocketAddress_ConstructFromText(s3re::game::lobby::SocketAddress* self, void* edx, const msvc6::String* text);

using msvc6::String;

namespace {

#pragma pack(push, 1)
struct ServerTexts {
    std::uint32_t vtable;
    std::uint32_t unk04;
    std::uint32_t data;  // String[]
    std::uint32_t capacity;
    std::int32_t filled;
    std::uint32_t length;
    std::uint32_t grow;
};
static_assert(sizeof(ServerTexts) == 0x1c);

struct ClientArgs {
    ServerTexts servers;
    const std::uint32_t* application;  // a GUID
};
static_assert(sizeof(ClientArgs) == 0x20);

struct LobbyClientObject {
    std::uint32_t vtable;          // +0x00
    std::uint32_t unk04;           // +0x04
    std::uint8_t addresses[0x1c];  // +0x08 WCValOrderedVector<CSocketAddress>
    std::uint8_t servers[0x1c];    // +0x24 WCValSortedVector<CLobbyServer>
    std::uint8_t vector40[0x1c];   // +0x40 WCValOrderedVector<CSocketAddress>
    std::uint32_t guid[4];         // +0x5c
    String text6c;                 // +0x6c
    std::uint32_t unk7c;           // +0x7c (not written)
    String text80;                 // +0x80
    String text90;                 // +0x90
    String textA0;                 // +0xa0
    std::uint8_t flagB0;           // +0xb0
    std::uint8_t flagB1;           // +0xb1
};
#pragma pack(pop)
static_assert(offsetof(LobbyClientObject, guid) == 0x5c);
static_assert(offsetof(LobbyClientObject, textA0) == 0xa0);
static_assert(offsetof(LobbyClientObject, flagB0) == 0xb0);

struct LocalAddress {
    std::uint8_t head[0x14];
    String host;
};
static_assert(sizeof(LocalAddress) == 0x24);

S3RE_CODE_CONSTANT std::uintptr_t kObjectConstruct = S3RE_CODE(0x00610320, Win32_CObject_Construct);    // Win32::CObject::CObject
S3RE_CODE_CONSTANT std::uintptr_t kAddressVectorCtor = S3RE_CODE(0x005ddf90, VectorConstructor_5ddf90);  // WCVectorBase<CSocketAddress>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kServerVectorCtor = S3RE_CODE(0x005de090, VectorConstructor_5de090);   // WCVectorBase<CLobbyServer>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kTextIndexCheck = S3RE_CODE(0x00428c80, WCValOrderedVector_String_IndexCheck);     // WCValOrderedVector<String>::IndexCheck
S3RE_CODE_CONSTANT std::uintptr_t kAddressInsertAt = S3RE_CODE(0x005def20, SocketAddressVector_InsertAt);    // WCValOrderedVector<CSocketAddress>::insertAt
S3RE_CODE_CONSTANT std::uintptr_t kTextVectorDestroy = S3RE_CODE(0x00414770, StringVectorDestructor_414770);  // ~WCBareVectorBase<String>
constexpr std::uint32_t kInitialCapacity = 10;
constexpr std::uint32_t kGrowStep = 5;
constexpr std::uint32_t kLocalFromEntry = 0x30;  // the local CSocketAddress: entry ESP - 0x30 in the original
constexpr std::uint32_t kAddressBytes = 0x24;
constexpr std::uint32_t kVectorLength = 0x14;    // a Watcom vector's length field

template <typename Fn>
Fn GameFunction(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

void BuildVector(void* vector, std::uintptr_t constructor, std::uint32_t vtable) {
    GameFunction<void*(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t)>(constructor)(vector, nullptr, kInitialCapacity,
                                                                                   kGrowStep);
    *static_cast<std::uint32_t*>(vector) = vtable;
}

void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

}  // namespace

lobby::LobbyClient* __fastcall LobbyClient_CLobbyClient_Construct(s3re::game::lobby::LobbyClient* self, void* edx, ClientArgs args);
using LobbyClientConstructFn = decltype(&LobbyClient_CLobbyClient_Construct);
S3RE_HOOK(0x005dc870, LobbyClient_CLobbyClient_Construct, LobbyClientConstructFn,
          Original_LobbyClient_CLobbyClient_Construct, LobbyClient_CLobbyClient_Construct);

// Purpose: builds the lobby client: its address and server lists, the game's
// GUID, and the lobby server addresses from "host:port" texts.
lobby::LobbyClient* __fastcall LobbyClient_CLobbyClient_Construct(s3re::game::lobby::LobbyClient* self, void* /*edx*/, ClientArgs args) {
    auto* const c = reinterpret_cast<LobbyClientObject*>(self);
    const auto entry = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()));
    GameFunction<void*(__fastcall*)(void*, void*)>(kObjectConstruct)(self, nullptr);
    c->unk04 = 0;
    BuildVector(c->addresses, kAddressVectorCtor, vtables::kWCValOrderedVector_CSocketAddress);
    BuildVector(c->servers, kServerVectorCtor, vtables::kWCValSortedVector_CLobbyServer);
    BuildVector(c->vector40, kAddressVectorCtor, vtables::kWCValOrderedVector_CSocketAddress);
    std::memcpy(c->guid, args.application, sizeof(c->guid));
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(args.application));
    MakeEmpty(&c->text6c, allocator);
    MakeEmpty(&c->text80, allocator);
    MakeEmpty(&c->text90, allocator);
    MakeEmpty(&c->textA0, allocator);
    c->flagB0 = 0;
    c->flagB1 = 0;
    c->vtable = vtables::kCLobbyClient;

    for (std::uint32_t i = 0; i < args.servers.length; ++i) {
        const std::uint32_t index =
            GameFunction<std::uint32_t(__fastcall*)(void*, void*, std::uint32_t)>(kTextIndexCheck)(&args.servers, nullptr, i);
        LocalAddress local;
        std::memset(local.head, 0, sizeof(local.head));  // (the padding the parse leaves: frame leftovers in the original)
        Lobby_CSocketAddress_ConstructFromText(reinterpret_cast<s3re::game::lobby::SocketAddress*>(&local), nullptr,
                                               reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
                                                   args.servers.data + index * sizeof(String))));
        std::uint32_t length = 0;
        std::memcpy(&length, c->addresses + kVectorLength, 4);
        GameFunction<std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, void*)>(kAddressInsertAt)(c->addresses, nullptr,
                                                                                            length, &local);
        // The inserted copy's allocator byte: the original local's address.
        std::uint32_t data = 0;
        std::memcpy(&data, c->addresses + 8, 4);
        std::uint32_t newLength = 0;
        std::memcpy(&newLength, c->addresses + kVectorLength, 4);
        if (newLength > length && data != 0) {
            auto* const copy = reinterpret_cast<LocalAddress*>(static_cast<std::uintptr_t>(data + length * kAddressBytes));
            copy->host.allocator = static_cast<std::uint8_t>(entry - kLocalFromEntry);
        }
        msvc6::String_Erase(&local.host, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&local.host, nullptr, 1);
    }
    args.servers.vtable = vtables::kWCVectorBase_String;
    GameFunction<void(__fastcall*)(void*, void*)>(kTextVectorDestroy)(&args.servers, nullptr);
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
        g_args.servers.data = test::scene::SceneAt(0x400);
        g_args.servers.length = count;
        g_args.servers.filled = static_cast<std::int32_t>(count);
        g_args.servers.capacity = count + rng.Below(3);
        g_args.application = reinterpret_cast<const std::uint32_t*>(test::scene::ScenePtr(0x200 + rng.Below(16)));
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
            std::memset(a.heap.data() + i * kAddressBytes + kPaddingAt, 0, kPaddingBytes);
            std::memset(b.heap.data() + i * kAddressBytes + kPaddingAt, 0, kPaddingBytes);
        }
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "CLobbyClient", n)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: the inserted copies keep our local's allocator byte.
lobby::LobbyClient* __fastcall WrongConstruct(s3re::game::lobby::LobbyClient* self, void* edx, ClientArgs args) {
    void* const eax = LobbyClient_CLobbyClient_Construct(self, edx, args);
    auto* const c = reinterpret_cast<LobbyClientObject*>(self);
    std::uint32_t data = 0;
    std::uint32_t length = 0;
    std::memcpy(&data, c->addresses + 8, 4);
    std::memcpy(&length, c->addresses + kVectorLength, 4);
    if (data != 0 && length > 0) {
        reinterpret_cast<LocalAddress*>(static_cast<std::uintptr_t>(data))->host.allocator ^= 0x5a;
    }
    return reinterpret_cast<lobby::LobbyClient*>(eax);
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
