// LobbyClient::CLobbyClient::GetLobbyServerNames (0x005dccb0; r18-part7):
// (hidden result WCValSortedVector<String>*, an unused dword) ret 8, on the lobby client
// (+4 its session, +0x24 the lobby servers, a vector of 32-byte
// CLobbyServer records, length +0x38).
//
// A local WCValSortedVector<String> (0x414510(10, 5), vtable 0x656d04). The
// servers are refreshed: a temporary vector from the session's
// GetLobbyServer (0x5c5730); unless it is the member itself, the member is
// resized to 0 (0x5e1140) and assigned from it (0x5e00a0); the temporary
// destroyed (vtable 0x65d1d8, 0x5dff70). Then for each server i: its name
// (CLobbyServer::GetSecond 0x5c4820 on the entry at the checked index
// 0x5e00e0(i)) is skipped when the local vector is not empty and its slot 3
// (find (name, 0, &at)) finds it; otherwise the name is fetched again the
// same way, at = 0, slot 3 (name, 3, &at) when not empty, and insertAt(at,
// name) 0x4148a0. The result: WCBareVectorBase<String>(0) 0x428c10, length
// and grow 0, vtable 0x656d04, base copy 0x40a380, grow = the local's,
// length = the local's when the result has a block, else 0; the local
// destroyed (vtable 0x655a24, ~WCBareVectorBase<String> 0x414770). EAX =
// result. The base copy gives each copied string the low byte of the local
// vector's address as allocator byte; the original's local lies 0x44 below
// its return address slot, so ours sets that byte afterwards.
// Unwinding (handler 0x64bb9f, EH map 0x6872a0; the callees are container
// members that throw only on an allocation failure): the local vector
// (state 1, ~WCValSortedVector<String> 0x44c980), the temporary (state 2,
// 0x5ddba0), the result while it is copied (state 3, 0x5df310) and, while
// the local is destroyed, the finished result (state 0, 0x44c980); ours:
// framework::UndoOnUnwind per state (c5).

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <intrin.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyVector_CheckIndex_5e00e0(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t index);  // watcom/lobby_vector_members.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_414510(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorResize_5e1140(void* self, void*, std::uint32_t n);  // watcom/lobby_containers.cpp
std::uint32_t __fastcall VectorAssign_5e00a0(void* self, void*,
                                             std::uint32_t other);  // watcom/lobby_containers.cpp
std::uint32_t __fastcall ElementVectorDestructor_5ddba0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_5dff70(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
::s3re::watcom::VectorBase* __fastcall BareVectorConstructor_428c10(
    ::s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // watcom/bare_vectors.cpp
void __fastcall StringVector_BaseCopy(::s3re::watcom::VectorBase* self, void*,
                                      const ::s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_5df310(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_44c980(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_414770(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CLobbyServer_GetSecond(void* self, void*);  // game/net/lobby_server.cpp
void LobbyClient_CLobbySession_GetLobbyServer();  // game/net/lobby_get_lobby_server.cpp (naked)
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kStringVectorConstruct = 0x00414510;  // WCVectorBase<String>(capacity, grow)
constexpr std::uintptr_t kBareStringVector = 0x00428c10;       // WCBareVectorBase<String>(capacity)
constexpr std::uintptr_t kStringVectorCopy = 0x0040a380;       // its base copy
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;   // insertAt(index, &value)
constexpr std::uintptr_t kStringVectorDestroy = 0x00414770;    // ~WCBareVectorBase<String>
constexpr std::uintptr_t kGetLobbyServer = 0x005c5730;         // CLobbySession::GetLobbyServer(result)
constexpr std::uintptr_t kServersResize = 0x005e1140;
constexpr std::uintptr_t kServersAssign = 0x005e00a0;
constexpr std::uintptr_t kServersDestroy = 0x005dff70;
constexpr std::uintptr_t kServersIndex = 0x005e00e0;           // the checked index
constexpr std::uintptr_t kServerName = 0x005c4820;             // CLobbyServer::GetSecond
constexpr std::uintptr_t kSortedStringVectorDestroy = 0x0044c980;  // ~WCValSortedVector<String> (unwinding)
constexpr std::uintptr_t kServersSortedDestroy = 0x005ddba0;    // ~WCValSortedVector<CLobbyServer> (unwinding)
constexpr std::uintptr_t kBareStringVectorDestroy = 0x005df310;  // ~WCBareVectorBase<String> (unwinding)

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kServerSize = 32;
constexpr std::uint32_t kSlotFind = 3;
constexpr std::uint32_t kFindContains = 0;
constexpr std::uint32_t kFindInsertAt = 3;
constexpr std::uintptr_t kListBelowReturnSlot = 0x44;

#pragma pack(push, 1)
struct LobbyClientServers {
    std::uint32_t vtable;
    std::uint32_t session;  // +0x04
    std::uint8_t unk08[0x24 - 0x08];
    VectorBase servers;     // +0x24 (length +0x38)
};
#pragma pack(pop)
static_assert(offsetof(LobbyClientServers, servers) == 0x24);

using Fn1 = std::uint32_t(__fastcall*)(const void* self, void* edx, std::uint32_t a);
using FindFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t value, std::uint32_t mode,
                                          std::int32_t* at);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t Find(VectorBase* v, std::uint32_t value, std::uint32_t mode, std::int32_t* at) {
    return reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(v->vtable))[kSlotFind](v, nullptr, value,
                                                                                              mode, at);
}

std::uint32_t ServerName(VectorBase* servers, std::uint32_t i) {
    const std::uint32_t index = S3RE_CALL(kServersIndex, watcom::LobbyVector_CheckIndex_5e00e0)(
        reinterpret_cast<watcom::VectorBase*>(servers), nullptr, i);
    return S3RE_CALL(kServerName, LobbyClient_CLobbyServer_GetSecond)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(servers->data + index * kServerSize)), nullptr);
}

}  // namespace

using GetNamesFn = VectorBase*(__fastcall*)(void* self, void* edx, VectorBase* result, std::uint32_t unused);

// Purpose: The sorted list of the lobby servers' names (refreshed from the
// session first), probably for the server selection list.
VectorBase* __fastcall LobbyClient_GetLobbyServerNames(void* selfPtr, void* /*edx*/, VectorBase* result,
                                                     std::uint32_t /*unused*/) {
    auto* self = static_cast<LobbyClientServers*>(selfPtr);
    VectorBase list;
    S3RE_CALL(kStringVectorConstruct, watcom::VectorConstructor_414510)(
        reinterpret_cast<watcom::VectorBase*>(&list), nullptr, kListCapacity, kListGrow);
    list.vtable = vtables::kWCValSortedVector_String;
    framework::UndoOnUnwind(  // state 1
        [&] {
            VectorBase temp;
            const auto* fresh = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(
                S3RE_CALL_AS(kGetLobbyServer, LobbyClient_CLobbySession_GetLobbyServer, Fn1)(
                    reinterpret_cast<const void*>(static_cast<std::uintptr_t>(self->session)), nullptr, Word(&temp))));
            VectorBase* const servers = &self->servers;
            framework::UndoOnUnwind(  // state 2
                [&] {
                    if (servers != fresh) {
                        S3RE_CALL(kServersResize, watcom::VectorResize_5e1140)(servers, nullptr,
                                                                               0);
                        S3RE_CALL(kServersAssign, watcom::VectorAssign_5e00a0)(servers, nullptr,
                                                                               Word(fresh));
                    }
                },
                [&] {
                    S3RE_CALL(kServersSortedDestroy, watcom::ElementVectorDestructor_5ddba0)(
                        reinterpret_cast<watcom::VectorBase*>(&temp), nullptr);
                });
            temp.vtable = vtables::kWCVectorBase_CLobbyServer;
            S3RE_CALL(kServersDestroy, watcom::ElementVectorDestructor_5dff70)(
                reinterpret_cast<watcom::VectorBase*>(&temp), nullptr);
            for (std::uint32_t i = 0; i < servers->length; ++i) {
                std::int32_t found = 0;
                const std::uint32_t name = ServerName(servers, i);
                if (list.length != 0 && Find(&list, name, kFindContains, &found) != 0) {
                    continue;
                }
                const std::uint32_t again = ServerName(servers, i);
                std::int32_t at = 0;
                if (list.length != 0) {
                    Find(&list, again, kFindInsertAt, &at);
                }
                S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
                    reinterpret_cast<watcom::PtrVector*>(&list), nullptr, static_cast<std::uint32_t>(at),
                    reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(again)));
            }
            S3RE_CALL(kBareStringVector, watcom::BareVectorConstructor_428c10)(
                reinterpret_cast<watcom::VectorBase*>(result), nullptr, 0);
            result->length = 0;
            result->grow = 0;
            framework::UndoOnUnwind(  // state 3
                [&] {
                    result->vtable = vtables::kWCValSortedVector_String;
                    S3RE_CALL(kStringVectorCopy, watcom::StringVector_BaseCopy)(
                        reinterpret_cast<watcom::VectorBase*>(result), nullptr,
                        reinterpret_cast<const watcom::VectorBase*>(&list));
                },
                [&] {
                    S3RE_CALL(kBareStringVectorDestroy, watcom::StringVectorDestructor_5df310)(
                        reinterpret_cast<watcom::VectorBase*>(result), nullptr);
                });
            result->grow = list.grow;
            result->length = result->data != 0 ? list.length : 0;
        },
        [&] {
            S3RE_CALL(kSortedStringVectorDestroy, watcom::StringVectorDestructor_44c980)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
        });
    const auto allocator =
        static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()) - kListBelowReturnSlot);
    for (std::int32_t k = 0; result->data != 0 && k < result->filled; ++k) {
        reinterpret_cast<String*>(static_cast<std::uintptr_t>(result->data + static_cast<std::uint32_t>(k) * 16))
            ->allocator = allocator;
    }
    framework::UndoOnUnwind(  // state 0 (the result built)
        [&] {
            list.vtable = vtables::kWCVectorBase_String;
            S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_414770)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
        },
        [&] {
            S3RE_CALL(kSortedStringVectorDestroy, watcom::StringVectorDestructor_44c980)(
                reinterpret_cast<watcom::VectorBase*>(result), nullptr);
        });
    return result;
}

S3RE_HOOK(0x005dccb0, LobbyClient_CLobbyClient_GetLobbyServerNames, GetNamesFn,
          Original_LobbyClient_CLobbyClient_GetLobbyServerNames, LobbyClient_GetLobbyServerNames);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): the client at scene 0x100 with 0..7 servers
// (records at 0x600); the session's GetLobbyServer returns its result
// pointer or (1 in 4) the member itself; the server vector's resize, assign,
// destructor and checked index are stubs (the index the identity); each
// server's name is one of four scene strings (so names repeat); the sorted
// vector's find and insert are the real ones. Compared: EAX (relative), the
// scene, the heap and the logs.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kClient = 0x100;
constexpr std::size_t kServers = 0x600;
constexpr std::size_t kNames = 0x900;
bool g_returnMember = false;

void Compare(test::Context& ctx, GetNamesFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        rng.Fill(state.scene, 0xc00);
        const std::uint32_t count = rng.Below(8);
        test::scene::Put32(kClient + 0x24 + offsetof(VectorBase, data), test::scene::SceneAt(kServers));
        test::scene::Put32(kClient + 0x24 + offsetof(VectorBase, length), count);
        for (int k = 0; k < 4; ++k) {
            const std::uint32_t textLength = 1 + rng.Below(3);
            test::scene::PutString(rng, kNames + 16 * k, 0xa00 + 0x40 * k, textLength, 0);
            // Short texts from a small alphabet, so equal names occur.
            for (std::uint32_t c = 0; c < textLength; ++c) {
                test::scene::ScenePtr(0xa00 + 0x40 * k + 1)[c] = static_cast<std::uint8_t>('a' + rng.Below(2));
            }
        }
        for (std::uint32_t k = 0; k < count; ++k) {
            test::scene::Put32(kServers + kServerSize * k, rng.Below(4));  // which name
        }
        std::memcpy(initial.data(), state.scene, initial.size());
        g_returnMember = rng.Chance(1, 4);
        auto run = [&](GetNamesFn f) {
            test::CalleeStubs stubs;
            stubs.Install<1, kGetLobbyServer>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
                return g_returnMember ? test::scene::SceneAt(kClient + 0x24) : args[0];
            });
            stubs.Install<1, kServersResize>();
            stubs.Install<1, kServersAssign>();
            stubs.Install<0, kServersDestroy>();
            stubs.Install<1, kServersIndex>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
                return args[0];
            });
            stubs.Install<0, kServerName>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
                std::uint32_t which = 0;
                std::memcpy(&which, test::scene::ScenePtr(self), 4);
                return test::scene::SceneAt(kNames + 16 * (which & 3));
            });
            return test::scene::Run(
                initial.data(), test::scene::RunOptions{},
                [&] {
                    return Word(f(test::scene::ScenePtr(kClient), nullptr,
                                  reinterpret_cast<VectorBase*>(test::scene::ScenePtr(0x200)), 0)) -
                           test::scene::SceneAt(0);
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_LobbyClient_CLobbyClient_GetLobbyServerNames);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "GetLobbyServerNames", n)) {
            return;
        }
    }
}

// Wrong: the result's grow is 0.
VectorBase* __fastcall WrongNames(void* self, void* edx, VectorBase* result, std::uint32_t unused) {
    LobbyClient_GetLobbyServerNames(self, edx, result, unused);
    result->grow = 0;
    return result;
}

}  // namespace

S3RE_TEST(LobbyServerNames_MatchOriginal) {
    Compare(ctx, &LobbyClient_GetLobbyServerNames, 2000);
}

S3RE_TEST(LobbyServerNames_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongNames, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
