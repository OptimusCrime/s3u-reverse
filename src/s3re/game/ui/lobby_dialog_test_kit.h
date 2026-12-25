#pragma once

// For the tests of CLobbyDialog's constructor and destructor: the dialog
// (0x60dc bytes) doesn't fit in built_dialog_test_kit.h's buffer, so it lies
// behind that buffer's fake tables and strings in a larger one. Operator
// new's blocks come from the kit's arena, which is compared too.

#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/lobby_dialog_layout.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>

#if S3RE_WITH_TESTS
namespace s3re::game::ui::kit {

inline constexpr std::size_t kLobbyShared = 0x0100;       // the shared data
inline constexpr std::size_t kLobbyLabel = 0x3000;        // a label
inline constexpr std::size_t kLobbySurface = 0x3200;      // the dialogs' surface, for the list box's font height
inline constexpr std::size_t kLobbyInterface = 0x3220;    // its IDirectDrawSurface
inline constexpr std::size_t kLobbyInterfaceTable = 0x3240;
inline constexpr std::size_t kLobbyStrings = 0x4000;      // MadeUp's strings
inline constexpr std::size_t kLobbyStringSlots = 200;
inline constexpr std::size_t kLobbyFakes = kLobbyStrings + 0x40 * kLobbyStringSlots;  // MadeUp's tooltips
inline constexpr std::size_t kLobbyThis = 0x8000;
inline constexpr std::size_t kLobbyBytes = 0xe800;
static_assert(kLobbyFakes + 0x10 * kLobbyStringSlots < kLobbyThis);
static_assert(kLobbyThis + sizeof(CLobbyDialog) < kLobbyBytes);

inline std::uint32_t __fastcall LobbyLockStub(std::uint32_t self, void*, std::uint32_t section) {
    Record(0x0060da00, 0, &section, 1, false);  // (the lock is a local variable)
    return self;
}
inline std::uint32_t __fastcall LobbyUnlockStub(std::uint32_t, void*) { return Record(0x0060da20, 0, nullptr, 0); }
inline std::uint32_t __fastcall LobbyTooltipStub(std::uint32_t self, void*, const msvc6::String* text) {
    return RecordText(0x004181f0, self, *text);
}

// The list box measures its font on the dialogs' surface.
inline std::uint32_t __cdecl LobbySurfaceStub() {
    Record(0x00416870, 0, nullptr, 0);
    return static_cast<std::uint32_t>(Current().base + kLobbySurface);
}
inline std::int32_t __stdcall LobbyGetDCStub(std::uint32_t, DeviceContext* dc) {
    Record(0xc1000044u, 0, nullptr, 0);
    *dc = nullptr;
    return 0;
}
inline std::int32_t __stdcall LobbyReleaseDCStub(std::uint32_t, DeviceContext) {
    Record(0xc1000068u, 0, nullptr, 0);
    return 0;
}
inline std::uint32_t __fastcall LobbyCheckStub(std::uint32_t, void*, std::uint32_t, std::uint32_t) { return 0; }
inline HGDIOBJ WINAPI LobbySelectObject(DeviceContext, HGDIOBJ) { return reinterpret_cast<HGDIOBJ>(std::uintptr_t{1}); }
inline BOOL WINAPI LobbyTextMetrics(DeviceContext, TEXTMETRICA* metrics) {
    *metrics = TEXTMETRICA{};
    metrics->tmAscent = 11;
    metrics->tmDescent = 3;
    metrics->tmExternalLeading = 1;
    return TRUE;
}

// The banner's off-screen surface: an object with the fake vtable.
inline std::uint32_t __fastcall LobbyOffscreenStub(std::uint32_t self, void*) {
    Record(0x005bfab0, self, nullptr, 0);
    const auto table = static_cast<std::uint32_t>(Current().base + kVtable);
    std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), &table, sizeof(table));
    return self;
}
inline std::uint32_t __fastcall LobbyBltStub(std::uint32_t self, void*, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t flags, const std::uint8_t* fx) {
    std::uint32_t values[6] = {a, b, c, flags};
    std::memcpy(&values[4], fx, 4);         // the two DDBLTFX fields that are written
    std::memcpy(&values[5], fx + 0x50, 4);
    return Record(0x005bf0c0, self, values, 6, false);
}

// What the constructor and the destructor call (the destructor also when the
// constructor throws).
class LobbyStubs {
public:
    LobbyStubs() {
        stubs_.This<0x004156e0, 1>()   // CScreenElement::SetRect, the rect by contents
            .This<0x00416f10, 1>()     // CScreenGroup::AddChild
            .This<0x00417be0, 1>()     // CScreenGroup::SetFlag1F
            .This<0x0041ca50, 1>()     // CStaticText::SetFormat
            .This<0x004672d0, 0>()     // CMenuSharedData::GetLock
            .This<0x005bfaf0, 2>()     // COffscreenSurface::Create
            .This<0x005bf2b0, 1>()     // CSimpleSurface::SetDirectDraw
            .This<0x00601270, 0>()     // the DirectDraw getter
            .This<0x005b7000, 1>()     // CGameDrawer::AddSurface
            .This<0x005b70c0, 1>()     // CGameDrawer::RemoveSurface
            .Cdecl<0x0061f9f0, 5>()    // __RTDynamicCast
            .This<0x005fad20, 1>()     // CGraphicsData::SequenceFrameCount
            .Std<0x004168a0, 1>();     // Dialog::Font
        const void* const select = reinterpret_cast<const void*>(&LobbySelectObject);
        const void* const metrics = reinterpret_cast<const void*>(&LobbyTextMetrics);
        test::PatchBytes(reinterpret_cast<std::uintptr_t>(&g_importSelectObject), &select, sizeof(select));
        test::PatchBytes(reinterpret_cast<std::uintptr_t>(&g_importGetTextMetricsA), &metrics, sizeof(metrics));
    }
    ~LobbyStubs() {
        test::UnpatchBytes(reinterpret_cast<std::uintptr_t>(&g_importGetTextMetricsA));
        test::UnpatchBytes(reinterpret_cast<std::uintptr_t>(&g_importSelectObject));
    }
    LobbyStubs(const LobbyStubs&) = delete;
    LobbyStubs& operator=(const LobbyStubs&) = delete;

private:
    DialogStubs built_;
    Stubs stubs_;
    test::ScopedJump lock_{0x0060da00, reinterpret_cast<const void*>(&LobbyLockStub)};
    test::ScopedJump unlock_{0x0060da20, reinterpret_cast<const void*>(&LobbyUnlockStub)};
    test::ScopedJump tooltip_{0x004181f0, reinterpret_cast<const void*>(&LobbyTooltipStub)};
    test::ScopedJump surface_{0x00416870, reinterpret_cast<const void*>(&LobbySurfaceStub)};
    test::ScopedJump check_{0x005bf2e0, reinterpret_cast<const void*>(&LobbyCheckStub)};
    test::ScopedJump offscreen_{0x005bfab0, reinterpret_cast<const void*>(&LobbyOffscreenStub)};
    test::ScopedJump blt_{0x005bf0c0, reinterpret_cast<const void*>(&LobbyBltStub)};
};

// Like Compare of member_test_kit.h, on the larger buffer and the arena.
template <typename Setup, typename CallA, typename CallB>
void CompareLobbyDialog(test::Context& ctx, const char* name, int cases, Setup setup, CallA original, CallB ours,
                        Effect effect) {
    static std::uint8_t buffer[kLobbyBytes], afterOriginal[kLobbyBytes];
    static BlockArena blocksOfOriginal;
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        const std::uint64_t argumentSeed = ctx.rng().Next64();
        const auto run = [&](const auto& call) {
            test::Rng fill(seed);
            fill.Fill(buffer, kLobbyBytes);
            FakeVtable(buffer);
            Link(buffer, kLobbySurface + 8, kLobbyInterface);
            Link(buffer, kLobbyInterface, kLobbyInterfaceTable);
            Put(buffer, kLobbyInterfaceTable + 0x44, reinterpret_cast<std::uint32_t>(&LobbyGetDCStub));
            Put(buffer, kLobbyInterfaceTable + 0x68, reinterpret_cast<std::uint32_t>(&LobbyReleaseDCStub));
            std::memset(&g_blocks, 0, sizeof(g_blocks));
            g_dialogRun = DialogRun{};
            Current().base = reinterpret_cast<std::uintptr_t>(buffer);  // (setup may build the dialog)
            setup(fill, buffer);
            return RunOn(buffer, effect, [&](std::uintptr_t base) {
                test::Rng args(argumentSeed);
                return call(base, args);
            });
        };
        const Run a = run(original);
        std::memcpy(afterOriginal, buffer, kLobbyBytes);
        blocksOfOriginal = g_blocks;
        const Run b = run(ours);
        const bool threw = a.eax == kThrewOutOfMemory;  // (the exception's texts are in the arena then)
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT_EQ(a.calls.size(), b.calls.size()) ||
            !S3RE_EXPECT(a.calls == b.calls) || !S3RE_EXPECT_MEM_EQ(afterOriginal, buffer, kLobbyBytes) ||
            !(threw || S3RE_EXPECT_MEM_EQ(&blocksOfOriginal, &g_blocks, sizeof(g_blocks)))) {
            for (std::size_t k = 0; k < a.calls.size() && k < b.calls.size(); ++k) {
                if (!(a.calls[k] == b.calls[k])) {
                    ctx.Fail(__FILE__, __LINE__, "  first different call %u: %08x vs %08x", static_cast<unsigned>(k),
                             a.calls[k].callee, b.calls[k].callee);
                    break;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  %s case %d", name, i);
            break;
        }
    }
}

}  // namespace s3re::game::ui::kit
#endif  // S3RE_WITH_TESTS
