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
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
s3re::game::gfx::GfxDword* __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t id);
// ui/ui_group_members.cpp

namespace {

using namespace ui::dialog;

constexpr std::uintptr_t kGuiImage = 0x005fac70;    // CGraphicsData::GuiImagePointer

constexpr std::uint32_t kTypeRandom = 0;
constexpr std::uint32_t kTypeSavedMulti = 4;
constexpr std::uint32_t kPictureRandomOrSaved = 0x2000c;  // raw-ok: picture ids
constexpr std::uint32_t kPictureMaps = 0x2000b;           // raw-ok

}  // namespace

void __fastcall CMapSelectDialog_UpdateMapTypeTabs(CMapSelectDialog* self, void* edx);
using UpdateTabsFn = decltype(&CMapSelectDialog_UpdateMapTypeTabs);

S3RE_HOOK(0x00482d00, CMapSelectDialog_UpdateMapTypeTabs, decltype(&CMapSelectDialog_UpdateMapTypeTabs), Original_CMapSelectDialog_UpdateMapTypeTabs,
          CMapSelectDialog_UpdateMapTypeTabs);

// Purpose: Shows the map selection dialog's current map type: checks its
// tab, shows the random-map settings or the saved-game info, names the
// random map and picks the background picture.
void __fastcall CMapSelectDialog_UpdateMapTypeTabs(CMapSelectDialog* self, void*) {
    CButton* const tabs[] = {&self->tab_random, &self->tab_single, &self->tab_multi, &self->tab_user, &self->tab_saved};
    for (std::uint32_t type = 0; type < 5; ++type) {
        tabs[type]->SetChecked(static_cast<std::uint32_t>(static_cast<std::uint32_t>(self->map_type) == type ? 1 : 0));
    }
    ui::CScreenElement* const random = self->random_page.Element();
    self->ShowChild(static_cast<std::uint32_t>(static_cast<std::uint32_t>(self->map_type) == kTypeRandom ? 1 : 0),
                    random);
    ui::CScreenElement* const saved = self->saved_page.Element();
    self->ShowChild(
            static_cast<std::uint32_t>(static_cast<std::uint32_t>(self->map_type) == kTypeSavedMulti ? 1 : 0),
            saved);

    gfx::GfxDword picture{};
    const std::uint32_t type = static_cast<std::uint32_t>(self->map_type);
    if (type == kTypeRandom) {
        // 0x482df7
        auto* name = &self->map_name;
        msvc6::String_AssignSubstr(name, nullptr, &g_randomMapFolder.get(), 0, msvc6::detail::Npos());
        self->background = *self->graphics->GuiImagePointer(&picture, kPictureRandomOrSaved);
        return;
    }
    const std::uint32_t id = type == kTypeSavedMulti ? kPictureRandomOrSaved : kPictureMaps;
    self->background = *self->graphics->GuiImagePointer(&picture, id);
}

}  // namespace s3re::game
