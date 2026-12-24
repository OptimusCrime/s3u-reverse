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
#include "game/framework/netsession_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/game_settings_layout.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/graphics/direct_draw.h"
#include "game/net/protocol_layout.h"

#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/value_vector.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

namespace {

// The template's function on a vector of T, called directly (the original's
// slot 1 of every class above WCBareVectorBase<T>).
template <typename T>
void InitUpTo(VectorBase* self, std::int32_t n) {
    VectorOf<WCBareVectorBase<T>>(self)->WCBareVectorBase<T>::InitUpTo(n);
}

// The element sizes of the original's copies of the template.
static_assert(sizeof(void*) != 4 || (sizeof(game::ListColumn) == 0x20 && sizeof(game::ListLine) == 0x14));
static_assert(sizeof(void*) != 4 || (sizeof(game::DirkPlayer) == 0xcc && sizeof(game::CTeam) == 0x40));
static_assert(sizeof(void*) != 4 || (sizeof(game::framework::CRunningSession) == 0x60 && sizeof(game::framework::CConnectionShortcut) == 0x40));
static_assert(sizeof(void*) != 4 || (sizeof(game::lobby::StatusMessage) == 0xc && sizeof(game::lobby::ChatMessage) == 0x20));
static_assert(sizeof(void*) != 4 || (sizeof(game::lobby::PrivateChat) == 0x17c && sizeof(game::lobby::Group) == 0x11c));
static_assert(sizeof(void*) != 4 || (sizeof(game::lobby::Player) == 0x54 && sizeof(game::lobby::SocketAddress) == 0x24));
static_assert(sizeof(void*) != 4 || (sizeof(game::lobby::ImageDescription) == 0x18 && sizeof(game::framework::CLMMessageBlock) == 0x24));
static_assert(sizeof(void*) != 4 || (sizeof(game::lobby::GamePlayerStatus) == 0x18 && sizeof(game::framework::CLMGeneric) == 0x14));
static_assert(sizeof(void*) != 4 || (sizeof(game::framework::CLobbyServer) == 0x20 && sizeof(game::framework::SessionPlayerIndex) == 0x8));
static_assert(sizeof(void*) != 4 || (sizeof(game::ddraw::SurfaceDesc) == 0x6c && sizeof(game::framework::DirectDrawDevice) == 0x30));
static_assert(sizeof(void*) != 4 || (sizeof(game::lobby_protocol::PlayerIndex) == 0xc && sizeof(game::lobby::ServerData) == 0x20));
static_assert(sizeof(void*) != 4 || sizeof(msvc6::String) == 0x10);

#if S3RE_WITH_TESTS
constexpr std::uintptr_t kColumnConstructor = 0x004274a0;          // CListView::CColumn::CColumn_default
constexpr std::uintptr_t kLineConstructor = 0x004276b0;            // CListView::CLine::CLine_default
constexpr std::uintptr_t kPlayerConstructor = 0x0049e8f0;          // Dirk::CPlayer::CPlayer
constexpr std::uintptr_t kTeamConstructor = 0x004a0200;            // Dirk::CTeam::CTeam (ours)
constexpr std::uintptr_t kRunningSessionConstructor = 0x005bb040;  // DirectX::CRunningSession
#endif  // S3RE_WITH_TESTS

}  // namespace

using InitUpToFn = void(__fastcall*)(VectorBase* self, void* edx, std::int32_t n);

// Purpose: Marks the elements up to n of a vector of plain values as in use
// (they need no construction).
void __fastcall InitUpTo_428e50(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<std::uint32_t>(self, n);
}

// Purpose: Constructs empty strings up to element n of a vector of strings.
void __fastcall InitUpTo_40a1d0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<msvc6::String>(self, n);
}

// Purpose: Constructs the columns / lines of a list view up to element n.
void __fastcall InitUpTo_429040(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::ListColumn>(self, n);
}
void __fastcall InitUpTo_4293d0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::ListLine>(self, n);
}

// Purpose: Constructs player setups / teams of the game settings up to
// element n.
void __fastcall InitUpTo_414650(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::DirkPlayer>(self, n);
}
void __fastcall InitUpTo_414b10(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::CTeam>(self, n);
}

// Purpose: Constructs network session records up to element n.
void __fastcall InitUpTo_463350(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::framework::CRunningSession>(self, n);
}

// Purpose: Constructs the lobby's, the network's and the display code's
// vector elements up to element n.
void __fastcall InitUpTo_462d70(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::framework::CConnectionShortcut>(self, n);
}
void __fastcall InitUpTo_44dee0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::StatusMessage>(self, n);
}
void __fastcall InitUpTo_44dc90(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::ChatMessage>(self, n);
}
void __fastcall InitUpTo_44d960(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::PrivateChat>(self, n);
}
void __fastcall InitUpTo_44d460(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::Group>(self, n);
}
void __fastcall InitUpTo_44d050(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::Player>(self, n);
}
void __fastcall InitUpTo_5deae0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::SocketAddress>(self, n);
}
void __fastcall InitUpTo_5de4f0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::ImageDescription>(self, n);
}
void __fastcall InitUpTo_60ad90(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::framework::CLMMessageBlock>(self, n);
}
void __fastcall InitUpTo_541710(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::GamePlayerStatus>(self, n);
}
void __fastcall InitUpTo_60a0f0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::framework::CLMGeneric>(self, n);
}
void __fastcall InitUpTo_5dff30(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::framework::CLobbyServer>(self, n);
}
void __fastcall InitUpTo_5bdc70(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::framework::SessionPlayerIndex>(self, n);
}
void __fastcall InitUpTo_5b82f0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::ddraw::SurfaceDesc>(self, n);
}
void __fastcall InitUpTo_5b8040(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::framework::DirectDrawDevice>(self, n);
}
void __fastcall InitUpTo_60a7e0(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby_protocol::PlayerIndex>(self, n);
}
void __fastcall InitUpTo_5df410(VectorBase* self, void*, std::int32_t n) {
    InitUpTo<game::lobby::ServerData>(self, n);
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
    std::vector<std::uint8_t> allocators;
    const std::int32_t first = self->filled;
    auto* const strings = static_cast<msvc6::String*>(self->data);
    for (std::int32_t i = first; strings != nullptr && i <= n; ++i) {
        allocators.push_back(strings[i].allocator);
    }
    InitUpTo<msvc6::String>(self, n);
    for (std::size_t k = 0; k < allocators.size(); ++k) {
        strings[first + static_cast<std::int32_t>(k)].allocator = allocators[k];
    }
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
