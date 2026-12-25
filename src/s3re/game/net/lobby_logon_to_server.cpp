// LobbyClient::CLobbyClient::LogonToServer (0x005dd090; our name; Dirk\lobbyclient.cpp;
// r20-part5): (const string& server, bool a, bool b) ret 0xc, called by the
// lobby menu (0x43b732) with the name of the chosen lobby server; EAX is used.
//
// - Logon flags: 1 for a, 4 for b, 2 when the last Login's first argument
//   (+0x7c) is 1.
// - Unless a logon is already running (+0xb1): mark it (+0xb1 = 1), keep the
//   server's name (+0xa0, assign(server, 0, npos)), empty the address list
//   (+0x40, bare_resize(0) 0x5deca0, length 0), and for every lobby server
//   i of the list at +0x24 (0x20-byte CLobbyServer records; length re-read)
//   whose name (GetSecond 0x5c4820, after the index check 0x5e00e0) has the
//   same text as `server` (the inlined compare: same length, same bytes):
//   the record again (the inlined non-const operator[]: an index out of
//   range calls the vector's error hooks (NoOp 0x59f200) and clamps, or on
//   an empty vector resizes it (0x5e1460 (1)) and default-constructs the
//   element through vtable slot 1; unreachable here, kept as the original),
//   a local Lobby::CSocketAddress from its address text (ReturnThis
//   0x5b6c20, CSocketAddress_fromText 0x5eca70), appended to the address
//   list (InsertAt 0x5def20 (length, &local)), and the local's host string
//   erased and freed inline.
// - CLobbySession::Logon (0x5c5c10) on the session (+4) with (&addresses,
//   +0x80, +0x90, flags, +0x6c); result 0: logged in (+0xb0 = 1) and the
//   logon mark cleared; 3: the mark stays; else cleared. EAX: the result.
//
// Unwinding (EH map 0x6872e0): the local by ~CSocketAddress (0x411980)
// while it is appended, its host string by _Tidy(true) while erased. The
// local sits at the original's frame offset (F+0x1c, S3RE_FRAME_THUNK):
// the copy into the list (CSocketAddress_copy 0x5ecd50) takes the copied
// host string's allocator byte from the low byte of the local's address.

#include "common/word_size.h"
#include "game/call.h"
#include "game/framework/directx_drawer.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/error_hook.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self, void*);  // 0x411980
}  // namespace s3re::game
namespace s3re::game::lobby {
struct SocketAddress;
}  // namespace s3re::game::lobby

namespace s3re::game {
void __cdecl NoOp();  // 0x59f200
}  // namespace s3re::game

namespace s3re::watcom {
std::uint32_t __fastcall LobbyPairVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t n);  // watcom/lobby_pair_vectors.cpp
std::uint32_t __fastcall SocketAddressVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t index,
                                                      const s3re::game::lobby::SocketAddress* value);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall SocketAddressVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                        std::uint32_t n);  // watcom/lobby_pair_vectors.cpp
std::uint32_t __fastcall LobbyVector_CheckIndex_5e00e0(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t index);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom
namespace s3re::game {
lobby::SocketAddress* __fastcall Lobby_CSocketAddress_ConstructFromText(
    s3re::game::lobby::SocketAddress* self, void*, const ::s3re::msvc6::String* text);  // game/net/lobby_address_parse.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_frames;
using lobby::LobbyClient;
using lobby::SocketAddress;
using watcom::VectorBase;

constexpr std::uintptr_t kAddressesResize = 0x005deca0;   // WCValOrderedVector<CSocketAddress>::bare_resize
constexpr std::uintptr_t kAddressesInsertAt = 0x005def20;  // WCValOrderedVector<CSocketAddress>::InsertAt
constexpr std::uintptr_t kServerIndexCheck = 0x005e00e0;   // the server list's index check
constexpr std::uintptr_t kServersResize = 0x005e1460;      // the server list's bare_resize
constexpr std::uintptr_t kReturnThis = 0x005b6c20;
constexpr std::uintptr_t kAddressFromText = 0x005eca70;    // Lobby::CSocketAddress::CSocketAddress_fromText
S3RE_CODE_CONSTANT std::uintptr_t kAddressDestroy = S3RE_CODE(0x00411980, DestroyStringMember14_411980);     // ~CSocketAddress
constexpr std::uintptr_t kSessionLogon = 0x005c5c10;       // CLobbySession::Logon

constexpr std::uint32_t kFlagA = 1;
constexpr std::uint32_t kFlagLoginArg = 2;
constexpr std::uint32_t kFlagB = 4;
constexpr std::uint32_t kLoginArgFlagged = 1;

constexpr std::uint32_t kLogonDone = 0;
constexpr std::uint32_t kLogonPending = 3;

// The original's frame, as far as it matters here.
struct LogonToServerFrame {
    std::uint8_t unk00[0x1c];
    msvc6::ObjectBytes<SocketAddress> local;  // +0x1c
};
static_assert(sizeof(void*) != 4 || offsetof(LogonToServerFrame, local) == 0x1c);

bool SameText(const String& a, const String& b) {
    const char* const bText = b.ptr != nullptr ? b.ptr : g_stringNullBuffer.get();
    return a.len == b.len && (a.len == 0 || std::memcmp(a.ptr, bText, a.len) == 0);
}

// The inlined non-const operator[] (see above).
framework::CLobbyServer* ServerAt(lobby::LobbyServerVector* servers, std::uint32_t i) {
    const auto index = static_cast<std::int32_t>(i);
    const auto length = static_cast<std::int32_t>(servers->length);
    std::uint32_t at = i;
    if (index < 0 || index > length - 1) {
        if (length == 0) {
            watcom::ErrorHook(servers);
            watcom::ErrorHook(servers);
            if (servers->capacity == 0) {
                if (S3RE_CALL(kServersResize, watcom::LobbyPairVector_BareResize)(servers->Plain(), nullptr, 1) == 0) {
                    return servers->Elements();
                }
                if (servers->length > 1) {
                    servers->length = 1;
                }
            }
            servers->InitUpTo(0);
            servers->length = 1;
            at = 0;
        } else {
            at = index < 0 ? 0 : static_cast<std::uint32_t>(length - 1);
            watcom::ErrorHook(servers);
        }
    }
    return &(*servers)[at];
}

void AppendAddress(lobby::SocketAddressVector* addresses, framework::CLobbyServer* server, SocketAddress* local) {
    Cleanups c;
    Guarded(c, [&] {
        lobby::SocketAddress* const made = local->ConstructFromText(
            static_cast<const s3re::msvc6::String*>(S3RE_CALL(kReturnThis, ReturnThis)(server, nullptr)));
        c.Push(S3RE_CALL(kAddressDestroy, DestroyStringMember14_411980), local);
        S3RE_CALL(kAddressesInsertAt, watcom::SocketAddressVector_InsertAt)(addresses->Plain(), nullptr,
                                                                            addresses->length, made);
        c.Pop();
        c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &local->host);
        local->host.Erase(0, Npos());
        c.Pop();
        local->host.Tidy(1);
    });
}

}  // namespace

// The stack arguments (two bools, only their low bytes count).
struct LogonToServerArgs {
    const String* server;
    std::uint32_t a;
    std::uint32_t b;
};
static_assert(sizeof(void*) != 4 || sizeof(LogonToServerArgs) == 0xc);

std::uint32_t __fastcall LogonToServerBody(LobbyClient* self, LogonToServerFrame* frame, const LogonToServerArgs* args);

#if S3RE_64BIT()
std::uint32_t __fastcall LobbyClient_CLobbyClient_LogonToServer(LobbyClient* self, void*, const String* server,
                                                                std::uint32_t a, std::uint32_t b) {
    return RunInFrame(&LogonToServerBody, self, LogonToServerArgs{server, a, b});
}
#else
__declspec(naked) std::uint32_t __fastcall LobbyClient_CLobbyClient_LogonToServer(LobbyClient* /*self*/, void* /*edx*/,
                                                                                const String* /*server*/,
                                                                                std::uint32_t /*a*/, std::uint32_t /*b*/)
    S3RE_FRAME_THUNK(LogonToServerBody, 0x4c, 0xc)
#endif  // S3RE_64BIT()

using LogonToServerFn = decltype(&LobbyClient_CLobbyClient_LogonToServer);
S3RE_HOOK_NAKED(0x005dd090, LobbyClient_CLobbyClient_LogonToServer, LogonToServerFn,
                Original_LobbyClient_CLobbyClient_LogonToServer, LobbyClient_CLobbyClient_LogonToServer);

// Purpose: logs on to the lobby server the player chose in the lobby menu:
// collects the addresses of the servers with that name and lets the
// session log on to them.
std::uint32_t __fastcall LogonToServerBody(LobbyClient* self, LogonToServerFrame* frame, const LogonToServerArgs* args) {
    LobbyClient* const client = self;
    const String* const server = args->server;
    std::uint32_t flags = 0;
    if (static_cast<std::uint8_t>(args->a) != 0) {
        flags = kFlagA;
    }
    if (static_cast<std::uint8_t>(args->b) != 0) {
        flags |= kFlagB;
    }
    if (client->loginArg == kLoginArgFlagged) {
        flags |= kFlagLoginArg;
    }
    lobby::SocketAddressVector* const addresses = &client->addresses;
    if (client->unkB1 == 0) {
        client->unkB1 = 1;
        client->serverName.AssignSubstr(server, 0, Npos());
        S3RE_CALL(kAddressesResize, watcom::SocketAddressVector_BareResize)(addresses->Plain(), nullptr, 0);
        addresses->length = 0;
        lobby::LobbyServerVector* const servers = &client->servers;
        for (std::uint32_t i = 0; i < servers->length; ++i) {
            const std::uint32_t at =
                S3RE_CALL(kServerIndexCheck, watcom::LobbyVector_CheckIndex_5e00e0)(servers->Plain(), nullptr, i);
            const String* const name = (*servers)[at].GetSecond();
            if (SameText(*name, *server)) {
                AppendAddress(addresses, ServerAt(servers, i), frame->local.get());
            }
        }
    }
    const std::uint32_t result =
        client->session->Logon(addresses->Plain(), &client->logon80, &client->logon90, flags, &client->logon6c);
    if (result == kLogonDone) {
        client->loggedIn = 1;
    }
    if (result != kLogonPending) {
        client->unkB1 = 0;
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random CLobbyClient in the scene kit's scene, its server list
// (up to 6 records over the scene, names sometimes the given name's text)
// with the kit's logging vtable; the given name and the kept name random
// strings over scene buffers. Stubs: the address list's resize and insert,
// the server list's index check (the index), the address from text (random
// words, a random host string), Logon (0, 3 or other). Real: GetSecond,
// ReturnThis, the string members. Any stub may throw (one throw per run).
// Compared: EAX, the exception, the stub calls, the heap log and arena, the
// scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::uint32_t kServersAt = 0x1000;
constexpr std::uint32_t kNameAt = 0x2f00;
constexpr std::uint32_t kNameBufferAt = 0x3400;

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<1, kAddressesResize>(plain);
    stubs.Install<2, kAddressesInsertAt>(plain);
    stubs.Install<1, kServerIndexCheck>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return a[0];
    });
    stubs.Install<1, kAddressFromText>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        auto* const local = static_cast<SocketAddress*>(Pointer(Address(w) + s));
        msvc6::StoreVtableWord(local, test::scene::Current().rng.Next32());
        test::scene::Current().rng.Fill(&local->family, offsetof(SocketAddress, host) - offsetof(SocketAddress, family));
        PutRandomString(&local->host, 0x3600);
        return Address(local);
    });
    stubs.Install<5, kSessionLogon>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        const std::uint32_t pick = rng.Below(3);
        return pick == 0 ? kLogonDone : pick == 1 ? kLogonPending : rng.Next32();
    });
}

void Compare(test::Context& ctx, LogonToServerFn original, LogonToServerFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(16) : 0;
        const std::uint32_t a = rng.Next32();
        const std::uint32_t b = rng.Next32();
        const bool idle = rng.Chance(3, 4);
        const bool flagged = rng.Chance(1, 2);
        const std::uint32_t servers = rng.Below(7);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](LogonToServerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                // The strings over scene buffers are made per run (the kit's rng).
                auto* const client = reinterpret_cast<LobbyClient*>(test::scene::ScenePtr(0));
                test::Rng& r = test::scene::Current().rng;
                if (idle) {
                    client->unkB1 = 0;
                }
                if (flagged) {
                    client->loginArg = kLoginArgFlagged;
                }
                PutRandomString(&client->serverName, 0x3500);
                auto* const name = reinterpret_cast<String*>(test::scene::ScenePtr(kNameAt));
                PutRandomString(name, kNameBufferAt);
                VectorBase* const list = client->servers.Plain();
                list->vtable = test::scene::ThisVtableAddress();
                list->data = test::scene::ScenePtr(kServersAt);
                list->length = servers;
                for (std::uint32_t k = 0; k < servers; ++k) {
                    auto* const serverName = reinterpret_cast<String*>(test::scene::ScenePtr(kServersAt + k * 0x20 + 0x10));
                    if (r.Chance(1, 2)) {
                        *serverName = *name;
                        if (r.Chance(1, 4) && serverName->len > 0) {
                            serverName->len = serverName->len - 1;
                        }
                    } else {
                        PutRandomString(serverName, 0x3800 + k * 0x40);
                    }
                }
                test::ZeroStackBelow();
                return f(client, nullptr, name, a, b);
            }, &stubs);
        };
        const test::scene::Result ra = run(original);
        const test::scene::Result rb = run(ours);
        if (!test::scene::Same(ctx, ra, rb, 0xFFFFFFFFu, "logon to server", i)) {
            return;
        }
    }
}

// Wrong: the flags of a and b swapped.
std::uint32_t __fastcall WrongLogonToServer(LobbyClient* self, void* edx, const String* server, std::uint32_t a,
                                            std::uint32_t b) {
    return LobbyClient_CLobbyClient_LogonToServer(self, edx, server, b, a);
}

}  // namespace

S3RE_TEST(LobbyLogonToServer_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbyClient_LogonToServer,
            &LobbyClient_CLobbyClient_LogonToServer, 3000);
}

S3RE_TEST(LobbyLogonToServer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbyClient_LogonToServer, &WrongLogonToServer, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
