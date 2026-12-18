// WCBareVectorBase<T>::base_init_upto(n) instantiations (vtable slot 1;
// layout in vector_base.h): when filled <= n (signed), the elements
// filled..n of the block are constructed in place (each address
// null-checked, as placement new does) and filled = n + 1. thiscall,
// ret 4. The library declares the function void; the Watcom vector code
// calls it through the vtable and doesn't read EAX (which is left over
// from the last constructor, or the exception-frame setup), so ours
// returns nothing.
//   0x00428e50 trivially constructible T (shared by 33 vtables): only filled
//   0x0040a1d0 String (16 bytes, inline): allocator byte = the low byte of
//              n (it shares n's stack slot), ptr = len = res = 0
//   0x00429040 CListView::CColumn (0x20 bytes), default constructor 0x4274a0
//   0x004293d0 CListView::CLine (0x14 bytes), default constructor 0x4276b0
//   0x00414650 Dirk::CPlayer (0xcc bytes), DirkPlayer 0x49e8f0
//   0x00414b10 Dirk::CTeam (0x40 bytes), Dirk::CTeam::CTeam 0x4a0200
//   0x00463350 DirectX::CRunningSession (0x60 bytes), constructor 0x5bb040
// and (wip/watcom-r6) the lobby's, the network's and the display code's,
// with their element constructors ("(0)": the constructor takes a 0, "(0, 0)" two):
//   0x00462d70 DirectX::CConnectionShortcut (0x40 bytes), 0x5ba300
//   0x0044dee0 LobbyClient::CStatusMessage (0xc bytes), 0x5dc810
//   0x0044dc90 LobbyClient::CChatMessage (0x20 bytes), 0x5dc1e0
//   0x0044d960 LobbyClient::CPrivateChat (0x17c bytes), 0x5dc4e0
//   0x0044d460 LobbyClient::CGroup (0x11c bytes), 0x5da750
//   0x0044d050 LobbyClient::CPlayer (0x54 bytes), 0x5d9e20
//   0x005deae0 Lobby::CSocketAddress (0x24 bytes), 0x5ec9f0 (0, 0)
//   0x005de4f0 Lobby::CImageDescription (0x18 bytes), 0x5ebfb0
//   0x0060ad90 Lobby::CLMMessageBlock (0x24 bytes), 0x601370 (0, 0)
//   0x00541710 Lobby::CGamePlayerStatus (0x18 bytes), 0x5ec1e0
//   0x0060a0f0 Lobby::CLMGeneric (0x14 bytes), 0x601e40
//   0x005dff30 LobbyClient::priv::CLobbyServer (0x20 bytes), 0x5c46b0
//   0x005bdc70 DirectX::CGameNetSession::CPlayerIndex (0x8 bytes), 0x5bd200 (0, 0)
//   0x005b82f0 DirectX::CDisplayMode (0x6c bytes), 0x5b6c30 (0)
//   0x005b8040 DirectX::CDirectDrawDevice (0x30 bytes), 0x5b6740
//   0x0060a7e0 Lobby::priv::CPlayerIndex (0xc bytes), 0x6065f0 (0)
//   0x005df410 Lobby::CLMLobbyServerList::CServerData (0x20 bytes, inline): two
//              empty strings at +0 and +0x10, both with n's low byte as allocator
// The elements are counted with 32-bit wrap-around like the originals' loops
// (callers pass small n).

#include "watcom/vector_base.h"
#include "game/framework/running_session.h"
#include "game/net/lobby_client_layout.h"
#include "game/framework/framework_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/game_settings_layout.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/graphics/direct_draw.h"
#include "game/net/protocol_layout.h"

#include "game/call.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h): the element
// constructors.
s3re::game::ListColumn* __fastcall CColumn_ConstructDefault(s3re::game::ListColumn* self, void*);  // ui/ui_group_members.cpp
s3re::game::ListLine* __fastcall CLine_ConstructDefault(s3re::game::ListLine* self, void*);    // ui/ui_group_members.cpp
CTeam* __fastcall CTeam_Construct(CTeam* self, void*);                           // ui/game_teams.cpp
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);            // ui/game_settings_players.cpp
const framework::CConnectionShortcut* __fastcall DirectX_CConnectionShortcut_ConstructEmpty(s3re::game::framework::CConnectionShortcut* self, void*);  // framework/directx_netsession.cpp
framework::DirectDrawDevice* __fastcall DirectX_CDirectDrawDevice_DefaultConstruct(s3re::game::framework::DirectDrawDevice* self,
                                                                    void*);            // framework/directx_devices.cpp
ddraw::SurfaceDesc* __fastcall DirectX_CDisplayMode_Construct(ddraw::SurfaceDesc* self, void*, const void* desc);  // framework/directx_drawer.cpp
s3re::game::lobby::ChatMessage* __fastcall LobbyClient_CChatMessage_Construct(s3re::game::lobby::ChatMessage* self, void*);        // net/lobby_client_records.cpp
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Construct(s3re::game::lobby::Group* self, void*);              // net/lobby_group.cpp
void* __fastcall LobbyClient_CLobbyServer_Construct(s3re::game::framework::CLobbyServer* self, void*);                // net/lobby_server.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Construct(s3re::game::lobby::Player* self, void*);             // net/lobby_client_objects.cpp
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Construct(s3re::game::lobby::PrivateChat* self, void*);        // net/lobby_private_chat.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ConstructEmpty(s3re::game::framework::CLMGeneric* self, void*);           // net/protocol_messages.cpp
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Construct(s3re::game::framework::CLMMessageBlock* self, void*, s3re::game::lobby::SocketAddress* key,
                                                         std::uint32_t messageId);  // net/protocol_messages.cpp
void* __fastcall Lobby_CSocketAddress_Construct(s3re::game::lobby::SocketAddress* self, void*, std::uint32_t address,
                                                std::uint32_t port);  // net/lobby_socket_address.cpp
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Construct(s3re::game::lobby_protocol::PlayerIndex* self, void*,
                                                      s3re::game::lobby::SocketAddress* key);    // framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_Init_5ebfb0(void* self, void*);             // framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_ZeroSixDwords_5ec1e0(void* self, void*);    // framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_ZeroThreeDwords_5dc810(void* self, void*);  // framework/framework_helpers.cpp
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructEmpty(s3re::game::framework::CRunningSession* self, void*);        // framework/framework_helpers.cpp
std::uint32_t __fastcall NetSession_SetPair_5bd200(void* self, void*, std::uint32_t a,
                                                   std::uint32_t b);  // framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::watcom {

namespace {

// Elements whose layout we don't know: only their size.
template <std::size_t Size>
struct OpaqueElement {
    std::uint8_t bytes[Size];
};
using GamePlayerStatus = OpaqueElement<0x18>;  // Lobby::CGamePlayerStatus
using NetPlayerIndex = OpaqueElement<0x8>;     // DirectX::CGameNetSession::CPlayerIndex

// Runs `construct(element)` for the elements filled..n (the block re-read
// for each).
template <typename T, typename Construct>
void InitUpTo(VectorBase* self, std::int32_t n, Construct construct) {
    if (self->filled > n) {
        return;
    }
    std::uint32_t remaining = static_cast<std::uint32_t>(n) - static_cast<std::uint32_t>(self->filled) + 1;
    std::uint32_t index = static_cast<std::uint32_t>(self->filled);
    for (; remaining != 0; --remaining, ++index) {
        T* const element = static_cast<T*>(self->data) + index;
        if (element != nullptr) {
            construct(element);
        }
    }
    self->filled = n + 1;
}

// The element sizes of the original's copies of the template.
static_assert(sizeof(game::ListColumn) == 0x20 && sizeof(game::ListLine) == 0x14);
static_assert(sizeof(game::DirkPlayer) == 0xcc && sizeof(game::CTeam) == 0x40);
static_assert(sizeof(game::framework::CRunningSession) == 0x60 && sizeof(game::framework::CConnectionShortcut) == 0x40);
static_assert(sizeof(game::lobby::StatusMessage) == 0xc && sizeof(game::lobby::ChatMessage) == 0x20);
static_assert(sizeof(game::lobby::PrivateChat) == 0x17c && sizeof(game::lobby::Group) == 0x11c);
static_assert(sizeof(game::lobby::Player) == 0x54 && sizeof(game::lobby::SocketAddress) == 0x24);
static_assert(sizeof(game::lobby::ImageDescription) == 0x18 && sizeof(game::framework::CLMMessageBlock) == 0x24);
static_assert(sizeof(GamePlayerStatus) == 0x18 && sizeof(game::framework::CLMGeneric) == 0x14);
static_assert(sizeof(game::framework::CLobbyServer) == 0x20 && sizeof(NetPlayerIndex) == 0x8);
static_assert(sizeof(game::ddraw::SurfaceDesc) == 0x6c && sizeof(game::framework::DirectDrawDevice) == 0x30);
static_assert(sizeof(game::lobby_protocol::PlayerIndex) == 0xc && sizeof(game::lobby::ServerData) == 0x20);
static_assert(sizeof(msvc6::String) == 0x10);

// Each element's default constructor.
template <typename T, typename Constructor>
void InitUpToWith(VectorBase* self, std::int32_t n, Constructor constructor) {
    InitUpTo<T>(self, n, [constructor](T* element) { constructor(element, nullptr); });
}

// The constructors that take arguments get zeros.
template <typename T, typename Constructor>
void InitUpToWithZero(VectorBase* self, std::int32_t n, Constructor constructor) {
    InitUpTo<T>(self, n, [constructor](T* element) { constructor(element, nullptr, 0); });
}
template <typename T, typename Constructor>
void InitUpToWithZeros(VectorBase* self, std::int32_t n, Constructor constructor) {
    InitUpTo<T>(self, n, [constructor](T* element) { constructor(element, nullptr, 0, 0); });
}

void InitEmptyString(msvc6::String* string, std::int32_t n) {
    string->allocator = static_cast<std::uint8_t>(n);  // n's stack slot doubles as the allocator
    string->ptr = nullptr;
    string->len = 0;
    string->res = 0;
}

constexpr std::uintptr_t kColumnConstructor = 0x004274a0;          // CListView::CColumn::CColumn_default
constexpr std::uintptr_t kLineConstructor = 0x004276b0;            // CListView::CLine::CLine_default
constexpr std::uintptr_t kPlayerConstructor = 0x0049e8f0;          // Dirk::CPlayer::CPlayer
constexpr std::uintptr_t kTeamConstructor = 0x004a0200;            // Dirk::CTeam::CTeam (ours)
constexpr std::uintptr_t kRunningSessionConstructor = 0x005bb040;  // DirectX::CRunningSession

}  // namespace

using InitUpToFn = void(__fastcall*)(VectorBase* self, void* edx, std::int32_t n);

// Purpose: Marks the elements up to n of a vector of plain values as in use
// (they need no construction).
void __fastcall InitUpTo_428e50(VectorBase* self, void*, std::int32_t n) {
    if (self->filled <= n) {
        self->filled = n + 1;
    }
}

// Purpose: Constructs empty strings up to element n of a vector of strings.
void __fastcall InitUpTo_40a1d0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<msvc6::String>(self, n, [n](msvc6::String* string) { InitEmptyString(string, n); });
}

// Purpose: Constructs the columns / lines of a list view up to element n.
void __fastcall InitUpTo_429040(VectorBase* self, void*, std::int32_t n) {
    InitUpToWith<game::ListColumn>(self, n, S3RE_CALL(kColumnConstructor, game::CColumn_ConstructDefault));
}
void __fastcall InitUpTo_4293d0(VectorBase* self, void*, std::int32_t n) {
    InitUpToWith<game::ListLine>(self, n, S3RE_CALL(kLineConstructor, game::CLine_ConstructDefault));
}

// Purpose: Constructs player setups / teams of the game settings up to
// element n.
void __fastcall InitUpTo_414650(VectorBase* self, void*, std::int32_t n) {
    InitUpToWith<game::DirkPlayer>(self, n, S3RE_CALL(kPlayerConstructor, game::DirkPlayer_Construct));
}
void __fastcall InitUpTo_414b10(VectorBase* self, void*, std::int32_t n) {
    InitUpToWith<game::CTeam>(self, n, S3RE_CALL(kTeamConstructor, game::CTeam_Construct));
}

// Purpose: Constructs network session records up to element n.
void __fastcall InitUpTo_463350(VectorBase* self, void*, std::int32_t n) {
    InitUpToWith<game::framework::CRunningSession>(
        self, n, S3RE_CALL(kRunningSessionConstructor, game::DirectX_CRunningSession_ConstructEmpty));
}

// Purpose: Constructs the lobby's, the network's and the display code's
// vector elements up to element n.
void __fastcall InitUpTo_462d70(VectorBase* self, void*, std::int32_t n) {
    // DirectX::CConnectionShortcut
    InitUpToWith<game::framework::CConnectionShortcut>(
        self, n, S3RE_CALL(0x005ba300, game::DirectX_CConnectionShortcut_ConstructEmpty));
}
void __fastcall InitUpTo_44dee0(VectorBase* self, void*, std::int32_t n) {
    // LobbyClient::CStatusMessage
    InitUpToWith<game::lobby::StatusMessage>(self, n, S3RE_CALL(0x005dc810, game::Lobby_ZeroThreeDwords_5dc810));
}
void __fastcall InitUpTo_44dc90(VectorBase* self, void*, std::int32_t n) {
    // LobbyClient::CChatMessage
    InitUpToWith<game::lobby::ChatMessage>(self, n, S3RE_CALL(0x005dc1e0, game::LobbyClient_CChatMessage_Construct));
}
void __fastcall InitUpTo_44d960(VectorBase* self, void*, std::int32_t n) {
    // LobbyClient::CPrivateChat
    InitUpToWith<game::lobby::PrivateChat>(self, n, S3RE_CALL(0x005dc4e0, game::LobbyClient_CPrivateChat_Construct));
}
void __fastcall InitUpTo_44d460(VectorBase* self, void*, std::int32_t n) {
    // LobbyClient::CGroup
    InitUpToWith<game::lobby::Group>(self, n, S3RE_CALL(0x005da750, game::LobbyClient_CGroup_Construct));
}
void __fastcall InitUpTo_44d050(VectorBase* self, void*, std::int32_t n) {
    // LobbyClient::CPlayer
    InitUpToWith<game::lobby::Player>(self, n, S3RE_CALL(0x005d9e20, game::LobbyClient_CPlayer_Construct));
}
void __fastcall InitUpTo_5deae0(VectorBase* self, void*, std::int32_t n) {
    // Lobby::CSocketAddress
    InitUpToWithZeros<game::lobby::SocketAddress>(self, n, S3RE_CALL(0x005ec9f0, game::Lobby_CSocketAddress_Construct));
}
void __fastcall InitUpTo_5de4f0(VectorBase* self, void*, std::int32_t n) {
    // Lobby::CImageDescription
    InitUpToWith<game::lobby::ImageDescription>(self, n, S3RE_CALL(0x005ebfb0, game::Lobby_Init_5ebfb0));
}
void __fastcall InitUpTo_60ad90(VectorBase* self, void*, std::int32_t n) {
    // Lobby::CLMMessageBlock
    InitUpToWithZeros<game::framework::CLMMessageBlock>(self, n,
                                                        S3RE_CALL(0x00601370, game::Lobby_CLMMessageBlock_Construct));
}
void __fastcall InitUpTo_541710(VectorBase* self, void*, std::int32_t n) {
    // Lobby::CGamePlayerStatus
    InitUpToWith<GamePlayerStatus>(self, n, S3RE_CALL(0x005ec1e0, game::Lobby_ZeroSixDwords_5ec1e0));
}
void __fastcall InitUpTo_60a0f0(VectorBase* self, void*, std::int32_t n) {
    // Lobby::CLMGeneric
    InitUpToWith<game::framework::CLMGeneric>(self, n, S3RE_CALL(0x00601e40, game::Lobby_CLMGeneric_ConstructEmpty));
}
void __fastcall InitUpTo_5dff30(VectorBase* self, void*, std::int32_t n) {
    // LobbyClient::priv::CLobbyServer
    InitUpToWith<game::framework::CLobbyServer>(self, n, S3RE_CALL(0x005c46b0, game::LobbyClient_CLobbyServer_Construct));
}
void __fastcall InitUpTo_5bdc70(VectorBase* self, void*, std::int32_t n) {
    // DirectX::CGameNetSession::CPlayerIndex
    InitUpToWithZeros<NetPlayerIndex>(self, n, S3RE_CALL(0x005bd200, game::NetSession_SetPair_5bd200));
}
void __fastcall InitUpTo_5b82f0(VectorBase* self, void*, std::int32_t n) {
    // DirectX::CDisplayMode
    InitUpToWithZero<game::ddraw::SurfaceDesc>(self, n, S3RE_CALL(0x005b6c30, game::DirectX_CDisplayMode_Construct));
}
void __fastcall InitUpTo_5b8040(VectorBase* self, void*, std::int32_t n) {
    // DirectX::CDirectDrawDevice
    InitUpToWith<game::framework::DirectDrawDevice>(
        self, n, S3RE_CALL(0x005b6740, game::DirectX_CDirectDrawDevice_DefaultConstruct));
}
void __fastcall InitUpTo_60a7e0(VectorBase* self, void*, std::int32_t n) {
    // Lobby::priv::CPlayerIndex
    InitUpToWithZero<game::lobby_protocol::PlayerIndex>(self, n, S3RE_CALL(0x006065f0, game::Lobby_CPlayerIndex_Construct));
}
void __fastcall InitUpTo_5df410(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::ServerData>(self, n, [n](game::lobby::ServerData* server) {  // Lobby::CLMLobbyServerList::CServerData
        InitEmptyString(&server->name, n);
        InitEmptyString(&server->address, n);
    });
}

S3RE_HOOK(0x00428e50, InitUpTo_428e50, decltype(&InitUpTo_428e50), Original_InitUpTo_428e50, InitUpTo_428e50);
S3RE_HOOK(0x0040a1d0, InitUpTo_40a1d0, decltype(&InitUpTo_40a1d0), Original_InitUpTo_40a1d0, InitUpTo_40a1d0);
S3RE_HOOK(0x00429040, InitUpTo_429040, decltype(&InitUpTo_429040), Original_InitUpTo_429040, InitUpTo_429040);
S3RE_HOOK(0x004293d0, InitUpTo_4293d0, decltype(&InitUpTo_4293d0), Original_InitUpTo_4293d0, InitUpTo_4293d0);
S3RE_HOOK(0x00414650, InitUpTo_414650, decltype(&InitUpTo_414650), Original_InitUpTo_414650, InitUpTo_414650);
S3RE_HOOK(0x00414b10, InitUpTo_414b10, decltype(&InitUpTo_414b10), Original_InitUpTo_414b10, InitUpTo_414b10);
S3RE_HOOK(0x00463350, InitUpTo_463350, decltype(&InitUpTo_463350), Original_InitUpTo_463350, InitUpTo_463350);
S3RE_HOOK(0x00462d70, InitUpTo_462d70, decltype(&InitUpTo_462d70), Original_InitUpTo_462d70, InitUpTo_462d70);
S3RE_HOOK(0x0044dee0, InitUpTo_44dee0, decltype(&InitUpTo_44dee0), Original_InitUpTo_44dee0, InitUpTo_44dee0);
S3RE_HOOK(0x0044dc90, InitUpTo_44dc90, decltype(&InitUpTo_44dc90), Original_InitUpTo_44dc90, InitUpTo_44dc90);
S3RE_HOOK(0x0044d960, InitUpTo_44d960, decltype(&InitUpTo_44d960), Original_InitUpTo_44d960, InitUpTo_44d960);
S3RE_HOOK(0x0044d460, InitUpTo_44d460, decltype(&InitUpTo_44d460), Original_InitUpTo_44d460, InitUpTo_44d460);
S3RE_HOOK(0x0044d050, InitUpTo_44d050, decltype(&InitUpTo_44d050), Original_InitUpTo_44d050, InitUpTo_44d050);
S3RE_HOOK(0x005deae0, InitUpTo_5deae0, decltype(&InitUpTo_5deae0), Original_InitUpTo_5deae0, InitUpTo_5deae0);
S3RE_HOOK(0x005de4f0, InitUpTo_5de4f0, decltype(&InitUpTo_5de4f0), Original_InitUpTo_5de4f0, InitUpTo_5de4f0);
S3RE_HOOK(0x0060ad90, InitUpTo_60ad90, decltype(&InitUpTo_60ad90), Original_InitUpTo_60ad90, InitUpTo_60ad90);
S3RE_HOOK(0x00541710, InitUpTo_541710, decltype(&InitUpTo_541710), Original_InitUpTo_541710, InitUpTo_541710);
S3RE_HOOK(0x0060a0f0, InitUpTo_60a0f0, decltype(&InitUpTo_60a0f0), Original_InitUpTo_60a0f0, InitUpTo_60a0f0);
S3RE_HOOK(0x005dff30, InitUpTo_5dff30, decltype(&InitUpTo_5dff30), Original_InitUpTo_5dff30, InitUpTo_5dff30);
S3RE_HOOK(0x005bdc70, InitUpTo_5bdc70, decltype(&InitUpTo_5bdc70), Original_InitUpTo_5bdc70, InitUpTo_5bdc70);
S3RE_HOOK(0x005b82f0, InitUpTo_5b82f0, decltype(&InitUpTo_5b82f0), Original_InitUpTo_5b82f0, InitUpTo_5b82f0);
S3RE_HOOK(0x005b8040, InitUpTo_5b8040, decltype(&InitUpTo_5b8040), Original_InitUpTo_5b8040, InitUpTo_5b8040);
S3RE_HOOK(0x0060a7e0, InitUpTo_60a7e0, decltype(&InitUpTo_60a7e0), Original_InitUpTo_60a7e0, InitUpTo_60a7e0);
S3RE_HOOK(0x005df410, InitUpTo_5df410, decltype(&InitUpTo_5df410), Original_InitUpTo_5df410, InitUpTo_5df410);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random vectors (filled -2..8, n -2..8, a block of 10 elements with
// random bytes, sometimes none) with the element constructors replaced by
// recording stubs; compared: the vector, the block and the constructor
// calls (as offsets into the block).
// ---------------------------------------------------------------------------

namespace {

struct Case {
    InitUpToFn original;
    InitUpToFn ours;
    std::uint32_t elementSize;
};

// A function-local table (built on the first call, when the test runs): at
// namespace scope it would copy the Original_ pointers at DLL start-up,
// before the hooks are installed, i.e. the hooked addresses (ours).
const std::vector<Case>& Cases() {
    static const std::vector<Case> table = {
        {Original_InitUpTo_428e50, &InitUpTo_428e50, 4},     {Original_InitUpTo_40a1d0, &InitUpTo_40a1d0, 16},
        {Original_InitUpTo_429040, &InitUpTo_429040, 0x20},  {Original_InitUpTo_4293d0, &InitUpTo_4293d0, 0x14},
        {Original_InitUpTo_414650, &InitUpTo_414650, 0xcc},  {Original_InitUpTo_414b10, &InitUpTo_414b10, 0x40},
        {Original_InitUpTo_463350, &InitUpTo_463350, 0x60},
        {Original_InitUpTo_462d70, &InitUpTo_462d70, 0x40},
        {Original_InitUpTo_44dee0, &InitUpTo_44dee0, 0xc},
        {Original_InitUpTo_44dc90, &InitUpTo_44dc90, 0x20},
        {Original_InitUpTo_44d960, &InitUpTo_44d960, 0x17c},
        {Original_InitUpTo_44d460, &InitUpTo_44d460, 0x11c},
        {Original_InitUpTo_44d050, &InitUpTo_44d050, 0x54},
        {Original_InitUpTo_5deae0, &InitUpTo_5deae0, 0x24},
        {Original_InitUpTo_5de4f0, &InitUpTo_5de4f0, 0x18},
        {Original_InitUpTo_60ad90, &InitUpTo_60ad90, 0x24},
        {Original_InitUpTo_541710, &InitUpTo_541710, 0x18},
        {Original_InitUpTo_60a0f0, &InitUpTo_60a0f0, 0x14},
        {Original_InitUpTo_5dff30, &InitUpTo_5dff30, 0x20},
        {Original_InitUpTo_5bdc70, &InitUpTo_5bdc70, 0x8},
        {Original_InitUpTo_5b82f0, &InitUpTo_5b82f0, 0x6c},
        {Original_InitUpTo_5b8040, &InitUpTo_5b8040, 0x30},
        {Original_InitUpTo_60a7e0, &InitUpTo_60a7e0, 0xc},
        {Original_InitUpTo_5df410, &InitUpTo_5df410, 0x20},
    };
    return table;
}

constexpr std::uint32_t kElements = 10;

struct Run {
    VectorBase vector;
    std::vector<std::uint8_t> block;
    std::vector<test::StubCall> calls;
};

bool Compare(test::Context& ctx, const Case& c, int cases) {
    for (int i = 0; i < cases; ++i) {
        VectorBase initial;
        ctx.rng().Fill(&initial, sizeof(initial));
        initial.filled = ctx.rng().Range(-2, 8);
        std::int32_t n = ctx.rng().Range(-2, 8);
        // Elements below 0 lie before the block: keep them inside it.
        std::vector<std::uint8_t> block((kElements + 2) * c.elementSize);
        ctx.rng().Fill(block.data(), block.size());
        const bool withBlock = ctx.rng().Chance(7, 8);
        if (!withBlock) {
            // Only element 0 of a null block is skipped; others would be
            // wild addresses (in both versions).
            initial.filled = 0;
            n = n < 0 ? n : 0;
        }
        // The block pointer passed is 2 elements into the buffer.
        auto shifted = [&](InitUpToFn fn) {
            Run run{initial, block, {}};
            const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(run.block.data()) + 2 * c.elementSize;
            run.vector.data = reinterpret_cast<void*>(withBlock ? base : 0);
            test::CalleeStubs stubs;
            stubs.Install<0, kColumnConstructor>();
            stubs.Install<0, kLineConstructor>();
            stubs.Install<0, kPlayerConstructor>();
            stubs.Install<0, kTeamConstructor>();
            stubs.Install<0, kRunningSessionConstructor>();
            stubs.Install<0, 0x005ba300>();
            stubs.Install<0, 0x005dc810>();
            stubs.Install<0, 0x005dc1e0>();
            stubs.Install<0, 0x005dc4e0>();
            stubs.Install<0, 0x005da750>();
            stubs.Install<0, 0x005d9e20>();
            stubs.Install<2, 0x005ec9f0>();
            stubs.Install<0, 0x005ebfb0>();
            stubs.Install<2, 0x00601370>();
            stubs.Install<0, 0x005ec1e0>();
            stubs.Install<0, 0x00601e40>();
            stubs.Install<0, 0x005c46b0>();
            stubs.Install<2, 0x005bd200>();
            stubs.Install<1, 0x005b6c30>();
            stubs.Install<0, 0x005b6740>();
            stubs.Install<1, 0x006065f0>();
            stubs.SetWorld(reinterpret_cast<game::CGameData*>(base));
            fn(&run.vector, nullptr, n);
            run.calls = stubs.Take();
            run.vector.data = 0;
            return run;
        };
        const Run a = shifted(c.original);
        const Run b = shifted(c.ours);
        if (!S3RE_EXPECT_MEM_EQ(&a.vector, &b.vector, sizeof(a.vector)) ||
            !S3RE_EXPECT(a.block == b.block) || !S3RE_EXPECT(a.calls == b.calls)) {
            ctx.Fail(__FILE__, __LINE__, "  size 0x%x case %d: filled %d, n %d, block %d", c.elementSize, i,
                     initial.filled, n, withBlock);
            return false;
        }
    }
    return true;
}

// Wrong: the String version leaves the allocator byte alone.
void __fastcall WrongStringInit(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<msvc6::String>(self, n, [](msvc6::String* string) {
        string->ptr = nullptr;
        string->len = 0;
        string->res = 0;
    });
}
// Wrong: one element fewer.
void __fastcall WrongPlayerInit(VectorBase* self, void* edx, std::int32_t n) {
    InitUpTo_414650(self, edx, n - 1);
    if (self->filled == n) {
        self->filled = n + 1;
    }
}

}  // namespace

S3RE_TEST(WatcomVectorInitUpTo_MatchOriginal) {
    for (const Case& c : Cases()) {
        if (!Compare(ctx, c, 300)) {
            return;
        }
    }
}

S3RE_TEST(WatcomVectorInitUpTo_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, {Original_InitUpTo_40a1d0, &WrongStringInit, 16}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, {Original_InitUpTo_414650, &WrongPlayerInit, 0xcc}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
