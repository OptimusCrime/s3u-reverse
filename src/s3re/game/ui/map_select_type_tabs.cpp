#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kTypeRandom = 0;
constexpr std::uint32_t kTypeSavedMulti = 4;
constexpr std::uint32_t kPictureRandomOrSaved = 0x2000c;  // raw-ok: picture ids
constexpr std::uint32_t kPictureMaps = 0x2000b;           // raw-ok

}  // namespace

S3RE_METHOD(0x00482d00, CMapSelectDialog::UpdateMapTypeTabs);

// Shows the map selection dialog's current map type: checks its tab, shows the random-map settings or the saved-game
// info, names the random map and picks the background picture.
void CMapSelectDialog::UpdateMapTypeTabs() {
    CButton* const tabs[] = {&tab_random, &tab_single, &tab_multi, &tab_user, &tab_saved};
    for (std::uint32_t type = 0; type < 5; ++type) {
        tabs[type]->SetChecked(static_cast<std::uint32_t>(static_cast<std::uint32_t>(map_type) == type ? 1 : 0));
    }
    ui::CScreenElement* const random = random_page.Element();
    ShowChild(static_cast<std::uint32_t>(static_cast<std::uint32_t>(map_type) == kTypeRandom ? 1 : 0), random);
    ui::CScreenElement* const saved = saved_page.Element();
    ShowChild(static_cast<std::uint32_t>(static_cast<std::uint32_t>(map_type) == kTypeSavedMulti ? 1 : 0), saved);

    gfx::GfxDword picture{};
    const std::uint32_t type = static_cast<std::uint32_t>(map_type);
    if (type == kTypeRandom) {
        // 0x482df7
        auto* name = &map_name;
        *name = g_randomMapFolder;
        background = *this->graphics->GuiImagePointer(&picture, kPictureRandomOrSaved);
        return;
    }
    const std::uint32_t id = type == kTypeSavedMulti ? kPictureRandomOrSaved : kPictureMaps;
    background = *this->graphics->GuiImagePointer(&picture, id);
}

}  // namespace s3re::game
