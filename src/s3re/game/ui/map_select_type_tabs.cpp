// Menus::priv::CMapSelectDialog::UpdateMapTypeTabs (0x00482d00;
// Dirk\netdialogs.cpp, r20-part4). thiscall (), no arguments.
//
// The map type +0x2618 (0 random, 1 single, 2 multi, 3 user, 4 saved
// multiplayer games; CMapSelectDialog::SetCurrentMap 0x481ae0):
//   the five tab buttons (+0xc8, +0x15c, +0x1f0, +0x284, +0x318) checked
//     for their type (CButton::SetChecked 0x41aa20);
//   the random-map settings (+0x93c) shown for type 0 and the saved-game
//     info (+0x1f20) for type 4 (CDialogGroup::ShowChild 0x417090 on the
//     group part +0x38, (show, element));
//   type 0: the map name +0x262c = g_randomMapFolder ("Random"; the
//     inlined assign(x, 0, npos), whose self-assignment branch can't run);
//   the background picture +0xb4 = GuiImagePointer 0x5fac70 (on +0xc4)
//     (0x2000c for types 0 and 4, else 0x2000b).
// EAX: the picture for type 0, else the address GuiImagePointer returned
// (no caller reads it). The SetChecked flags are `sete` bytes with the
// upper bytes left over from the previous call; ours 0 there (SetChecked
// reads the low byte).

#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
// ui/ui_group_members.cpp

namespace {

using namespace ui::dialog;

S3RE_CODE_CONSTANT std::uintptr_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);  // CButton::SetChecked
constexpr std::uintptr_t kShowChild = 0x00417090;   // CDialogGroup::ShowChild
constexpr std::uintptr_t kGuiImage = 0x005fac70;    // CGraphicsData::GuiImagePointer

constexpr std::size_t kGroup = 0x38;
constexpr std::size_t kPicture = 0xb4;
constexpr std::size_t kTabButtons[] = {0xc8, 0x15c, 0x1f0, 0x284, 0x318};
constexpr std::size_t kRandomSettings = 0x93c;  // vbptr at +4
constexpr std::size_t kSavedGameInfo = 0x1f20;  // vbptr at +4
constexpr std::size_t kMapType = 0x2618;
constexpr std::size_t kMapName = 0x262c;

constexpr std::uint32_t kTypeRandom = 0;
constexpr std::uint32_t kTypeSavedMulti = 4;
constexpr std::uint32_t kPictureRandomOrSaved = 0x2000c;  // raw-ok: picture ids
constexpr std::uint32_t kPictureMaps = 0x2000b;           // raw-ok

std::uint32_t MapType(std::uintptr_t self) { return Field(self, kMapType); }

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_UpdateMapTypeTabs(CMapSelectDialog* self, void* edx);
using UpdateTabsFn = decltype(&CMapSelectDialog_UpdateMapTypeTabs);

S3RE_HOOK(0x00482d00, CMapSelectDialog_UpdateMapTypeTabs, UpdateTabsFn, Original_CMapSelectDialog_UpdateMapTypeTabs,
          CMapSelectDialog_UpdateMapTypeTabs);

// Purpose: Shows the map selection dialog's current map type: checks its
// tab, shows the random-map settings or the saved-game info, names the
// random map and picks the background picture.
std::uint32_t __fastcall CMapSelectDialog_UpdateMapTypeTabs(CMapSelectDialog* self, void*) {
    for (std::uint32_t type = 0; type < 5; ++type) {
        reinterpret_cast<CButton*>(reinterpret_cast<std::uintptr_t>(self) + kTabButtons[type])
            ->SetChecked(static_cast<std::uint32_t>(MapType(reinterpret_cast<std::uintptr_t>(self)) == type ? 1 : 0));
    }
    const std::uintptr_t random = ElementOf(reinterpret_cast<std::uintptr_t>(self), kRandomSettings);
    reinterpret_cast<ui::CScreenGroup*>(reinterpret_cast<std::uintptr_t>(self) + kGroup)
        ->ShowChild(static_cast<std::uint32_t>(MapType(reinterpret_cast<std::uintptr_t>(self)) == kTypeRandom ? 1 : 0),
                    reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(random)));
    const std::uintptr_t saved = ElementOf(reinterpret_cast<std::uintptr_t>(self), kSavedGameInfo);
    reinterpret_cast<ui::CScreenGroup*>(reinterpret_cast<std::uintptr_t>(self) + kGroup)
        ->ShowChild(
            static_cast<std::uint32_t>(MapType(reinterpret_cast<std::uintptr_t>(self)) == kTypeSavedMulti ? 1 : 0),
            reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(saved)));

    std::uint32_t picture = 0;
    const std::uint32_t type = MapType(reinterpret_cast<std::uintptr_t>(self));
    if (type == kTypeRandom) {
        // 0x482df7
        auto* name = &self->map_name;
        msvc6::String_AssignSubstr(name, nullptr, &g_randomMapFolder.get(), 0, msvc6::detail::Npos());
        const std::uint32_t at = CallThis(S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer),
                                          static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->graphics)), &picture, kPictureRandomOrSaved);
        self->background = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(at));
        return self->background;
    }
    const std::uint32_t id = type == kTypeSavedMulti ? kPictureRandomOrSaved : kPictureMaps;
    const std::uint32_t at =
        CallThis(S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->graphics)), &picture, id);
    self->background = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(at));
    return at;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene with the two elements' vbptrs; the map name a random string
// (shared, frozen or own buffer); g_randomMapFolder's reference count byte
// set at random for each run (saved and restored); SetChecked records its
// low byte, ShowChild and GuiImagePointer are the kit's stubs.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kNameBuffer = 0x3940;
constexpr std::size_t kVbTableA = 0x3e00;
constexpr std::size_t kVbTableB = 0x3e10;

std::uint32_t __fastcall SetCheckedStub(std::uint32_t self, void*, std::uint32_t checked) {
    const std::uint32_t values[1] = {checked & 0xff};
    return dt::LogCall(static_cast<std::uint32_t>(kSetChecked), self, values, 1);
}

void Compare(test::Context& ctx, UpdateTabsFn ours, int cases) {
    msvc6::String& folder = g_randomMapFolder.get();
    const msvc6::String savedFolder = folder;
    std::uint8_t* countByte = folder.ptr != nullptr ? reinterpret_cast<std::uint8_t*>(folder.ptr) - 1 : nullptr;
    const std::uint8_t savedCount = countByte != nullptr ? *countByte : 0;
    {
        dt::Stubs stubs;
        stubs.This<kShowChild, 2>().This<kGuiImage, 2>().Custom(kSetChecked,
                                                               reinterpret_cast<const void*>(&SetCheckedStub));
        static std::uint8_t initial[scene::kSceneBytes];
        for (int i = 0; i < cases; ++i) {
            test::Rng fill(ctx.rng().Next64());
            fill.Fill(scene::Current().scene, scene::kSceneBytes);
            dt::SceneVbPtr(kThis + kRandomSettings + 4, kVbTableA, 0x40);
            dt::SceneVbPtr(kThis + kSavedGameInfo + 4, kVbTableB, 0x20);
            scene::Put32(kThis + kMapType, fill.Chance(1, 2) ? 0 : fill.Below(6));
            scene::PutRandomString(fill, kThis + kMapName, kNameBuffer);
            std::memcpy(initial, scene::Current().scene, sizeof(initial));
            const std::uint32_t self = scene::SceneAt(kThis);
            const std::uint8_t counts[] = {0, 1, 5, 0xfd, 0xfe, 0xff};
            const std::uint8_t count = counts[fill.Below(6)];
            scene::RunOptions options;
            options.seed = fill.Next64();
            const auto run = [&](UpdateTabsFn fn) {
                return dt::RunCase(initial, options, -1, [&] {
                    folder = savedFolder;
                    if (countByte != nullptr) {
                        *countByte = count;
                    }
                    const std::uint32_t eax = fn(reinterpret_cast<CMapSelectDialog*>(self), nullptr);
                    // The name's buffer (the shared global one or a new one) by contents.
                    const auto* name = reinterpret_cast<const msvc6::String*>(scene::SceneAt(kThis + kMapName));
                    const std::uint32_t words[3] = {dt::StringContents(scene::SceneAt(kThis + kMapName)),
                                                    countByte != nullptr ? *countByte : 0u,
                                                    name->ptr == folder.ptr ? 1u : 0u};
                    dt::LogCall(0, 0, words, 3);
                    std::memset(scene::Current().scene + kThis + kMapName, 0, sizeof(msvc6::String));
                    return eax == Field(self, kPicture) ? 1u : scene::Norm(eax);
                });
            };
            const scene::Result a = run(Original_CMapSelectDialog_UpdateMapTypeTabs);
            const scene::Result b = run(ours);
            if (!scene::Same(ctx, a, b, 0xffffffffu, "UpdateMapTypeTabs", i)) {
                dt::ReportLogDifference(ctx, a, b);
                break;
            }
        }
    }
    folder = savedFolder;
    if (countByte != nullptr) {
        *countByte = savedCount;
    }
}

// Wrong: the saved-game info shown for the random maps as well.
std::uint32_t __fastcall WrongUpdateTabs(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CMapSelectDialog_UpdateMapTypeTabs(reinterpret_cast<CMapSelectDialog*>(self), edx);
    if (MapType(self) == kTypeRandom) {
        CallThis(kShowChild, self + kGroup, 1u, ElementOf(self, kSavedGameInfo));
    }
    return result;
}

}  // namespace

S3RE_TEST(MapSelectTypeTabs_MatchOriginal) {
    Compare(ctx, &CMapSelectDialog_UpdateMapTypeTabs, 2000);
}

S3RE_TEST(MapSelectTypeTabs_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, reinterpret_cast<UpdateTabsFn>(&WrongUpdateTabs), 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
