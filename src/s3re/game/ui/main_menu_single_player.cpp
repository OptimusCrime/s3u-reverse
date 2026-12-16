// The main menu's "Single Player" button (Dirk\netdialogs.cpp; r19-part4).
//
// Menus::priv::CMainMenu::OnSinglePlayerButton (0x00475e40; was
//   Unknown_sub_475e40; our name): (sender) ret 4, thiscall, the button
//   functor (re/ui_classes.md). CheckSerialNumber 0x476920; true:
//   PostCommand(6, 0) 0x416140 on the menu's CScreenElement virtual base
//   (vbptr +4). EAX: PostCommand's, or CheckSerialNumber's (AL 0).
//   (The Ghidra function list also gives this start 0x423 instructions:
//   those belong to the LAN button's functor 0x475e70, which follows.)

#include "game/call.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/main_menu_serial.cpp
std::uint32_t __fastcall CMainMenu_CheckSerialNumber(CMainMenu* self, void*);
// ui/ui_group_children.cpp

namespace {

constexpr std::uintptr_t kCheckSerialNumber = 0x00476920;  // CMainMenu::CheckSerialNumber
constexpr std::uintptr_t kPostCommand = 0x00416140;        // CScreenElement::PostCommand
constexpr std::uint32_t kCommandSinglePlayer = 6;          // probably the dialog result "single player"

using SerialFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);  // AL; EAX kept as is

}  // namespace

// Purpose: Opens the single player menu from the main menu once the serial
// number has been checked.
std::uint32_t __fastcall CMainMenu_OnSinglePlayerButton(CMainMenu* self, void* /*edx*/,
                                                      std::uintptr_t /*sender*/) {
    const std::uint32_t serial = S3RE_CALL(kCheckSerialNumber, CMainMenu_CheckSerialNumber)(self, nullptr);
    if (static_cast<std::uint8_t>(serial) == 0) {
        return serial;
    }
    const auto* vbptr = *reinterpret_cast<const std::int32_t* const*>(reinterpret_cast<std::uintptr_t>(self) + 4);
    return (reinterpret_cast<ui::CScreenElement*>(reinterpret_cast<std::uintptr_t>(self) + 4 + vbptr[1]))->PostCommand(kCommandSinglePlayer, 0);
}

using OnSinglePlayerButtonFn = std::uint32_t(__fastcall*)(CMainMenu* self, void* edx, std::uintptr_t sender);
S3RE_HOOK(0x00475e40, CMainMenu_OnSinglePlayerButton, decltype(&CMainMenu_OnSinglePlayerButton), Original_CMainMenu_OnSinglePlayerButton,
          CMainMenu_OnSinglePlayerButton);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the menu in the scene (vbptr +4 to a table in the
// scene); CheckSerialNumber a recording stub returning random EAX (AL 0 or
// not), PostCommand a recording stub returning a random value. Compared:
// EAX, the scene and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x40;

void Compare(test::Context& ctx, OnSinglePlayerButtonFn ours, int cases) {
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(scene::Current().scene, scene::kSceneBytes);
        scene::Put32(kThis + 4, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(0x100 + 4 * static_cast<std::int32_t>(fill.Below(32))));
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](OnSinglePlayerButtonFn f) {
            test::CalleeStubs stubs;
            auto serial = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                const std::uint32_t high = scene::Current().rng.Next32() & 0xFFFFFF00u;
                return high | (scene::Current().rng.Chance(1, 3) ? 0u : 1u);
            };
            auto value = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Next32();
            };
            stubs.Install<0, kCheckSerialNumber>(serial);
            stubs.Install<2, kPostCommand>(value);
            return scene::Run(
                initial, options, [&] { return f(reinterpret_cast<CMainMenu*>(self), nullptr, sender); }, &stubs);
        };
        const scene::Result a = run(Original_CMainMenu_OnSinglePlayerButton);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CMainMenu_OnSinglePlayerButton", i)) {
            break;
        }
    }
}

// Wrong: posts command 7 (the LAN button's).
std::uint32_t __fastcall WrongOnSinglePlayerButton(CMainMenu* self, void*, std::uintptr_t) {
    const std::uint32_t serial = S3RE_CALL(kCheckSerialNumber, CMainMenu_CheckSerialNumber)(self, nullptr);
    if (static_cast<std::uint8_t>(serial) == 0) {
        return serial;
    }
    const auto* vbptr = *reinterpret_cast<const std::int32_t* const*>(self + 4);
    return (reinterpret_cast<ui::CScreenElement*>(self + 4 + vbptr[1]))->PostCommand(kCommandSinglePlayer + 1, 0);
}

}  // namespace

S3RE_TEST(MainMenuSinglePlayer_MatchOriginal) {
    Compare(ctx, &CMainMenu_OnSinglePlayerButton, 1000);
}

S3RE_TEST(MainMenuSinglePlayer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnSinglePlayerButton, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
