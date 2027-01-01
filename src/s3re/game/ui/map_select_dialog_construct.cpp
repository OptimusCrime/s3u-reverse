#include "containers/vector.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menu_dialogs_layout.h"
#include "msvc6/format.h"
#include "msvc6/random.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <memory>
#include <cstdint>
#include <initializer_list>
#include <string>

namespace s3re::game {

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x2000c;
constexpr std::uint32_t kTabStyle = 0x20003;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kDetailText = 0x90094;  // raw-ok: a text id, not a world offset
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::int32_t kMinMapSize = 384;
constexpr std::int32_t kMaxMapSize = 768;
constexpr std::int32_t kMapSizeStep = 64;

// The place of a map type's tab, of a caption and of a control right of it.
constexpr PixelRect TabPlace(std::int32_t tab) { return Scaled(30, 30 + 6 * tab, 60, 36 + 6 * tab); }
constexpr PixelRect CaptionPlace(std::int32_t top) { return Scaled(70, top, 100, top + 6); }
constexpr PixelRect ValuePlace(std::int32_t top) { return Scaled(105, top, 145, top + 6); }

// A number as text.
struct NumberText {
    explicit NumberText(std::int32_t number) { msvc6::Sprintf(chars, texts::kIntFormat.c_str(), number); }
    char chars[32];
};

// 0x480927: the controls' functors.
void SetUpControls(CMapSelectDialog* dialog) {
    dialog->ok_button.click_functor = &dialog->ok_functor;
    dialog->cancel_button.click_functor = &dialog->cancel_functor;
    for (ui::CTextButton* const tab :
         {&dialog->tab_random, &dialog->tab_single, &dialog->tab_multi, &dialog->tab_user, &dialog->tab_saved}) {
        tab->click_functor = &dialog->tab_functor;
    }
    dialog->map_list.listener = &dialog->select_functor;
    dialog->map_list.Element()->SetFlag1F(1);
}

// 0x48096f: the random-map page and its settings' defaults.
void SetUpRandomPage(CMapSelectDialog* dialog) {
    ui::CScreenGroup& page = dialog->random_page;
    page.Element()->SetFlag1F(1);
    dialog->seed_edit.Element()->SetFlag1F(1);
    page.AddChild(dialog->symmetry_dropdown.Element());
    page.AddChild(&dialog->symmetry_caption);
    page.AddChild(dialog->size_dropdown.Element());
    page.AddChild(&dialog->size_caption);

    fileformats::RandomMapChunk& settings = dialog->random_chunk;
    settings.seed = static_cast<std::int32_t>(msvc6::Rand());
    settings.map_size = static_cast<std::uint32_t>(kMinMapSize);
    settings.field0c = 0;
    settings.symmetry = 0;
    dialog->seed_edit.SetText(TextCopy(NumberText(settings.seed).chars).get());
}

// 0x480ba8: the saved-game page.
void SetUpSavedPage(CMapSelectDialog* dialog) {
    ui::CScreenGroup& page = dialog->saved_page;
    page.Element()->SetFlag1F(1);
    dialog->player_list.Element()->SetFlag1F(1);
    page.AddChild(dialog->player_list.Element());
    for (ui::CStaticText* const text : {&dialog->saved_caption3, &dialog->saved_text2, &dialog->saved_caption2,
                                        &dialog->saved_text1, &dialog->saved_caption1}) {
        page.AddChild(text);
    }
}

// 0x480c46: the drop-down lists' entries.
void FillDropdowns(CMapSelectDialog* dialog, containers::Vector<std::string>& items) {
    items.Clear();
    for (const std::uint32_t text : g_randomMapSymmetryTexts.get()) {
        items.Append(*TextCopy(dialog->graphics->TextAddress(text, kAnyVariant)).get());
    }
    dialog->symmetry_dropdown.SetItems(items);
    items.Clear();
    items.Append(*TextCopy(dialog->graphics->TextAddress(kDetailText, kAnyVariant)).get());
    dialog->detail_dropdown.SetItems(items);
    items.Clear();
    for (std::int32_t size = kMinMapSize; size <= kMaxMapSize; size += kMapSizeStep) {
        items.Append(*TextCopy(NumberText(size).chars).get());
    }
    dialog->size_dropdown.SetItems(items);
}

}  // namespace

// Builds the "other maps" dialog of the game setup: the map type tabs (random, single, multi, user, saved), the map
// list, the random-map settings (size, two options, seed) and the saved-game info, with OK and Cancel; fills the list
// for the first tab.
CMapSelectDialog::CMapSelectDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                   std::uint32_t showSavedTab)
    : CDialog(Scaled(25, 25, 175, 125), build::GuiImage(graphicsData, kBackgroundImage)),
      owner(drawThread),
      graphics(graphicsData),
      tab_random(Place{TabPlace(0)}, 0x90033, 1, kTabStyle),
      tab_single(Place{TabPlace(1)}, 0x9001c, 1, kTabStyle),
      tab_multi(Place{TabPlace(2)}, 0x9001d, 1, kTabStyle),
      tab_user(Place{TabPlace(3)}, 0x9001e, 1, kTabStyle),
      tab_saved(Place{TabPlace(4)}, 0x90129, 1, kTabStyle),
      cancel_button(Place{Scaled(115, 114, 140, 120)}, 0x9007b, 0, kButtonStyle),
      ok_button(Place{Scaled(145, 114, 170, 120)}, 0x9007a, 0, kButtonStyle),
      map_list(Scaled(30, 61, 60, 110), 0),
      random_page(Place{Scaled(65, 30, 170, 110)}),
      size_caption(Place{CaptionPlace(35)}, 0x9008d, kFont),
      size_dropdown(Place{ValuePlace(35)}),
      detail_caption(Place{CaptionPlace(55)}, 0x9008e, kFont),
      detail_dropdown(Place{ValuePlace(55)}),
      symmetry_caption(Place{CaptionPlace(45)}, 0x9008f, kFont),
      symmetry_dropdown(Place{ValuePlace(45)}),
      seed_caption(Place{CaptionPlace(65)}, 0x90096, kFont),
      seed_edit(ValuePlace(65), &kNoCaption),
      saved_page(Place{Scaled(65, 30, 170, 110)}),
      saved_caption1(Place{CaptionPlace(35)}, 0x9012b, kFont),
      saved_text1(Place{ValuePlace(35)}, &kNoCaption, kFont),
      saved_caption2(Place{CaptionPlace(45)}, 0x9012c, kFont),
      saved_text2(Place{ValuePlace(45)}, &kNoCaption, kFont),
      saved_caption3(Place{CaptionPlace(55)}, 0x9012d, kFont),
      player_list(Scaled(105, 55, 145, 101), 0),
      tab_functor(this, ui::On<&CMapSelectDialog::OnTabButton>),
      ok_functor(this, ui::On<&CMapSelectDialog::OnOk>),
      cancel_functor(this, ui::On<&CMapSelectDialog::OnCancel>),
      select_functor(this, ui::On<&CMapSelectDialog::OnMapSelected>),
      map_type(0),
      directory(),
      map_name(),
      unk263c(0),
      opened_name(),
      use_map2654(0) {
    containers::Vector<std::string> items;
    map_file = std::make_unique<fileformats::CMapFile>(0);
    SetUpControls(this);
    SetUpRandomPage(this);
    SetUpSavedPage(this);
    FillDropdowns(this, items);

    // 0x4814e0: the dialog's children, Cancel, the first list.
    for (ui::CScreenElement* const child :
         {ok_button.Element(), cancel_button.Element(), map_list.Element(), tab_random.Element(), tab_single.Element(),
          tab_user.Element(), tab_multi.Element()}) {
        CScreenGroup::AddChild(child);
    }
    if (static_cast<std::uint8_t>(showSavedTab) != 0) {
        CScreenGroup::AddChild(tab_saved.Element());
    }
    SetCancelButton(&cancel_button);
    FillMapList();
    UpdateMapTypeTabs();
}

S3RE_METHOD(0x0047fea0, CMapSelectDialog::CMapSelectDialog);

}  // namespace s3re::game
