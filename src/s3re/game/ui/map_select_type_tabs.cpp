#include "game/ui/ui_control_fields.h"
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

constexpr int kTypeRandom = 0;
constexpr int kTypeSavedMulti = 4;
constexpr int kPictureRandomOrSaved = 0x2000c;  // raw-ok: picture ids
constexpr int kPictureMaps = 0x2000b;           // raw-ok

}  // namespace

S3RE_METHOD(0x00482d00, CMapSelectDialog::UpdateMapTypeTabs);

// Shows the map selection dialog's current map type: checks its tab, shows the random-map settings or the saved-game
// info, names the random map and picks the background picture.
void CMapSelectDialog::UpdateMapTypeTabs() {
    CButton* const tabs[] = {&tab_random, &tab_single, &tab_multi, &tab_user, &tab_saved};
    for (int type = 0; type < 5; ++type) {
        tabs[type]->SetChecked(map_type == type);
    }
    ui::CScreenElement* const random = random_page.Element();
    ShowChild(map_type == kTypeRandom, random);
    ui::CScreenElement* const saved = saved_page.Element();
    ShowChild(map_type == kTypeSavedMulti, saved);

    const int type = map_type;
    if (type == kTypeRandom) {
        map_name = g_randomMapFolder;
        background = graphics->GuiImagePointer(kPictureRandomOrSaved);
        return;
    }
    const int id = type == kTypeSavedMulti ? kPictureRandomOrSaved : kPictureMaps;
    background = graphics->GuiImagePointer(id);
}

}  // namespace s3re::game
