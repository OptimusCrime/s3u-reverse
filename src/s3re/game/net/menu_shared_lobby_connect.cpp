// CMenuSharedData::ConnectToLobby (0x004676e0, Dirk\MenuShared.cpp;
// r18-part3). thiscall (), no stack arguments. Only caller
// CLogonStatusDialog::CLogonStatusDialog (online only).
//
//   A local WCValOrderedVector<String> (capacity 10: operator new(0xa0)
//   0x61efb9, null -> capacity 0; filled, length 0, grow 5) assigned from
//   the game configuration's server list (GameConfig::Object3C 0x412110;
//   the inlined operator=: unless the same object, resize(0) 0x40a580 and
//   on success a positive length set to 0, base_copy 0x40a380, grow copied,
//   length copied when there is a block, else 0). The copy is never used.
//   Under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//   0x60da20): CLobbyClient::NewSession 0x5dcbd0 on +0x160; the lobby
//   manager (+0x164) Lobby_sub_450e60(&player_name +0x13c,
//   GameConfig::Dword28 0x4120a0, 1) ret 0xc (the 1 is pushed before the
//   Dword28 call, which takes no argument); online +0x15c = 1;
//   CGroup::Clear 0x5dadf0 of +0x168.
//   Then the local's inlined destructor: the WCBareVectorBase<String>
//   vtable; with a block: the empty hook 0x59f200, each of the filled
//   strings erase(0, npos) 0x407b10 and _Tidy(true) 0x402170, the block
//   freed (operator delete 0x61e4ef). EAX: operator delete's, or 0 without
//   a block.

#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall StringVector_Resize(::s3re::watcom::PtrVector* self, void*,
                                             std::uint32_t n);  // watcom/string_vector.cpp
void __fastcall StringVector_BaseCopy(::s3re::watcom::VectorBase* self, void*,
                                      const ::s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
void NoOp();                                                                     // game/ai/ai_constant_slots.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);        // game/framework/win32_locks.cpp
void* __fastcall CMenuSharedData_GetLock(::s3re::game::MenuSharedData*, void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall GameConfig_Object3C(const ::s3re::game::GameConfig* self,
                                             void*);  // game/framework/game_config_fields.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_NewSession(void* self,
                                                             void*);  // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall GameConfig_Dword28(const ::s3re::game::GameConfig* self,
                                            void*);                    // game/framework/game_config_fields.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Clear(void* self, void*);  // game/net/lobby_group.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);       // game/framework/win32_locks.cpp
}  // namespace s3re::game
namespace s3re::game::ui {
std::uint32_t __fastcall CLobbyManager_Start(std::uintptr_t self, void*, const msvc6::String* playerName,
                                             std::uint32_t value,
                                             std::uint32_t offline);  // game/ui/lobby_manager_start.cpp
}  // namespace s3re::game::ui

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGetLock = 0x004672d0;          // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;    // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;      // Win32::CLock::~CLock
constexpr std::uintptr_t kConfigServers = 0x00412110;    // GameConfig::Object3C (the server list)
constexpr std::uintptr_t kConfigDword28 = 0x004120a0;    // GameConfig::Dword28
constexpr std::uintptr_t kVectorResize = 0x0040a580;     // WCValVector<String>::resize
constexpr std::uintptr_t kVectorBaseCopy = 0x0040a380;   // WCBareVectorBase<String>::base_copy
constexpr std::uintptr_t kNewSession = 0x005dcbd0;       // LobbyClient::CLobbyClient::NewSession
constexpr std::uintptr_t kManagerLogon = 0x00450e60;     // Lobby_sub_450e60 (the lobby manager)
constexpr std::uintptr_t kGroupClear = 0x005dadf0;       // LobbyClient::CGroup::Clear
constexpr std::uintptr_t kEmptyHook = 0x0059f200;        // NoOp (the vector's empty hook)
constexpr std::uintptr_t kStringErase = 0x00407b10;      // std::string::erase(pos, n)
constexpr std::uintptr_t kStringTidy = 0x00402170;       // std::string::_Tidy(built)

constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr std::uint32_t kStringBytes = 16;

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call0(std::uintptr_t fn, std::uint32_t self) {
    return reinterpret_cast<Member0>(fn)(self, nullptr);
}
std::uint32_t Call1(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}

// 0x467703..0x467740: WCValOrderedVector<String>(10, 5) inlined.
void ConstructLocal(watcom::VectorBase& v) {
    v.unk04 = 0;
    v.vtable = vtables::kWCBareVectorBase_String;
    v.capacity = kLocalCapacity;
    v.filled = 0;
    v.data = Word(msvc6::GameOperatorNew(kLocalCapacity * kStringBytes));
    if (v.data == 0) {
        v.capacity = 0;
    }
    v.length = 0;
    v.grow = kLocalGrow;
    v.vtable = vtables::kWCValOrderedVector_String;
}

// 0x467761..0x4677b4: the inlined operator=.
void AssignLocal(watcom::VectorBase& v, std::uint32_t from) {
    if (Word(&v) == from) {
        return;
    }
    if (S3RE_CALL(kVectorResize, watcom::StringVector_Resize)(reinterpret_cast<watcom::PtrVector*>(&v), nullptr,
                                                              0) != 0 &&
        v.length > 0) {
        v.length = 0;
    }
    S3RE_CALL(kVectorBaseCopy, watcom::StringVector_BaseCopy)(
        reinterpret_cast<watcom::VectorBase*>(&v), nullptr,
        reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(from)));
    const auto& source = *reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(from));
    v.grow = source.grow;
    v.length = v.data != 0 ? source.length : 0;
}

// 0x467802..0x467872: the inlined destructor.
std::uint32_t DestroyLocal(watcom::VectorBase& v) {
    v.vtable = vtables::kWCBareVectorBase_String;
    if (v.data == 0) {
        return 0;
    }
    S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(Word(&v), nullptr);
    for (std::int32_t i = 0; i < v.filled; ++i) {
        const std::uint32_t element = v.data + static_cast<std::uint32_t>(i) * kStringBytes;
        S3RE_CALL(kStringErase, msvc6::String_Erase)(
            reinterpret_cast<msvc6::String*>(static_cast<std::uintptr_t>(element)), nullptr, 0,
            g_stringNpos.get());
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(
            reinterpret_cast<msvc6::String*>(static_cast<std::uintptr_t>(element)), nullptr, 1);
    }
    return msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(v.data)));
}

}  // namespace

using ConnectToLobbyFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

std::uint32_t __fastcall CMenuSharedData_ConnectToLobby(std::uint32_t self, void* edx);

S3RE_HOOK(0x004676e0, CMenuSharedData_ConnectToLobby, ConnectToLobbyFn, Original_CMenuSharedData_ConnectToLobby,
          CMenuSharedData_ConnectToLobby);

// Purpose: Logs on to the online lobby: opens a new lobby session, hands
// the player's lobby name to the lobby manager and marks the menus online.
std::uint32_t __fastcall CMenuSharedData_ConnectToLobby(std::uint32_t self, void*) {
    auto* const shared = reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(self));
    watcom::VectorBase servers{};
    ConstructLocal(servers);
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(self)), nullptr)))));
    __try {
        AssignLocal(
            servers,
            S3RE_CALL(kConfigServers, GameConfig_Object3C)(
                reinterpret_cast<const GameConfig*>(static_cast<std::uintptr_t>(g_config.address())), nullptr));
        S3RE_CALL(kNewSession, LobbyClient_CLobbyClient_NewSession)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(shared->lobby_client)), nullptr);
        const std::uint32_t value = S3RE_CALL(kConfigDword28, GameConfig_Dword28)(
            reinterpret_cast<const GameConfig*>(static_cast<std::uintptr_t>(g_config.address())), nullptr);
        S3RE_CALL(kManagerLogon, game::ui::CLobbyManager_Start)(
            shared->lobby_manager, nullptr, reinterpret_cast<const msvc6::String*>(&shared->player_name), value,
            1);
        shared->online = 1;
        S3RE_CALL(kGroupClear, LobbyClient_CGroup_Clear)(shared->lobby_group, nullptr);
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 2
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
    return DestroyLocal(servers);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kServers = 0x3000;  // the configuration's server list (a vector)
constexpr std::size_t kBlock = 0x3100;    // its strings (up to 8)
constexpr std::size_t kChars = 0x3200;    // their characters (0x40 each, the count byte first)

// GameConfig::Object3C: the list in the buffer.
std::uint32_t __fastcall ServersStub(std::uint32_t self, void*) {
    const std::uint32_t none[1] = {0};
    kit::Record(static_cast<std::uint32_t>(kConfigServers), self, none, 0, false);
    return static_cast<std::uint32_t>(kit::Current().base + kServers);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const bool none = r.Chance(1, 8);  // no block: nothing filled
    const std::uint32_t capacity = r.Below(9);
    const std::uint32_t filled = none || capacity == 0 ? 0 : r.Below(capacity + 1);
    if (none) {
        kit::Put(b, kServers + 8, 0);
    } else {
        kit::Link(b, kServers + 8, kBlock);
    }
    kit::Put(b, kServers + 0xc, capacity);
    kit::Put(b, kServers + 0x10, filled);
    kit::Put(b, kServers + 0x14, r.Below(12));
    for (std::uint32_t i = 0; i < 8; ++i) {
        const std::size_t s = kBlock + kStringBytes * i;
        const std::size_t chars = kChars + 0x40 * i;
        if (r.Chance(1, 5)) {
            kit::Put(b, s + 4, 0);
            kit::Put(b, s + 8, 0);
            kit::Put(b, s + 12, 0);
            continue;
        }
        const std::uint32_t len = r.Below(30);
        b[chars] = r.Chance(1, 6) ? 0xff : static_cast<std::uint8_t>(r.Below(5));
        for (std::uint32_t c = 0; c < len; ++c) {
            b[chars + 1 + c] = static_cast<std::uint8_t>('a' + r.Below(26));
        }
        b[chars + 1 + len] = 0;
        kit::Link(b, s + 4, chars + 1);
        kit::Put(b, s + 8, len);
        kit::Put(b, s + 12, len + r.Below(8));
    }
}

int CompareAll(test::Context& ctx, ConnectToLobbyFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kGetLock, 0>()
        .ThisOut<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kConfigDword28, 0>()
        .This<kNewSession, 0>()
        .This<kManagerLogon, 3>()
        .This<kGroupClear, 0>();
    test::ScopedJump servers(kConfigServers, reinterpret_cast<const void*>(&ServersStub));
    kit::Compare(
        ctx, "ConnectToLobby", cases, [](test::Rng& r, std::uint8_t* b) { Setup(r, b); },
        [&](std::uintptr_t base, test::Rng&) {
            return Original_CMenuSharedData_ConnectToLobby(static_cast<std::uint32_t>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return ours(static_cast<std::uint32_t>(base + kThis), nullptr); },
        /*eaxMask=*/0);
    return ctx.failures() - before;
}

// Wrong: no new lobby session.
std::uint32_t __fastcall WrongSkipsSession(std::uint32_t self, void*) {
    auto* const shared = reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(self));
    watcom::VectorBase servers{};
    ConstructLocal(servers);
    std::uint32_t lock = 0;
    Call1(kLockConstruct, Word(&lock), Call0(kGetLock, self));
    AssignLocal(servers, Call0(kConfigServers, g_config.address()));
    const std::uint32_t value = Call0(kConfigDword28, g_config.address());
    reinterpret_cast<Member3>(kManagerLogon)(shared->lobby_manager, nullptr, Word(&shared->player_name), value,
                                             1);
    shared->online = 1;
    Call0(kGroupClear, Word(shared->lobby_group));
    Call0(kLockDestroy, Word(&lock));
    return DestroyLocal(servers);
}

// Wrong: the strings are not destroyed (shared counts stay raised).
std::uint32_t __fastcall WrongLeaks(std::uint32_t self, void* edx) {
    auto* const shared = reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(self));
    watcom::VectorBase servers{};
    ConstructLocal(servers);
    std::uint32_t lock = 0;
    Call1(kLockConstruct, Word(&lock), Call0(kGetLock, self));
    AssignLocal(servers, Call0(kConfigServers, g_config.address()));
    Call0(kNewSession, shared->lobby_client);
    const std::uint32_t value = Call0(kConfigDword28, g_config.address());
    reinterpret_cast<Member3>(kManagerLogon)(shared->lobby_manager, nullptr, Word(&shared->player_name), value,
                                             1);
    shared->online = 1;
    Call0(kGroupClear, Word(shared->lobby_group));
    Call0(kLockDestroy, Word(&lock));
    (void)edx;
    servers.filled = 0;
    return DestroyLocal(servers);
}

}  // namespace

S3RE_TEST(MenuSharedConnectToLobby_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CMenuSharedData_ConnectToLobby, 1000), 0);
}

S3RE_TEST(MenuSharedConnectToLobby_ComparisonDetectsWrongImplementation) {
    for (ConnectToLobbyFn wrong : {&WrongSkipsSession, &WrongLeaks}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(CompareAll(probe, wrong, 1000) > 0);
    }
}

}  // namespace s3re::game
