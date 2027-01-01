#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <memory>
#include <cstdint>

namespace s3re::game {

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x20009;
constexpr std::uint32_t kPicture = 0x2000a;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kTitleText = 0x900e4;  // raw-ok: a text id
constexpr std::uint32_t kTitleFont = 0x25;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kPlayerListFlags = 4;
constexpr std::uint32_t kCancelResult = 1;
constexpr std::uint32_t kNameLength = 32;
constexpr PixelRect kScreen{0, 0, 800, 600};

// A button or label with one of the game's texts; null without memory.
std::unique_ptr<ui::CTextButton> NewButton(gfx::CGraphicsData* graphics, std::uint32_t textId, PixelRect place) {
    return std::make_unique<ui::CTextButton>(Place{place}, TextCopy(graphics->TextAddress(textId, kAnyVariant)).get(),
                                             0, kButtonStyle);
}
std::unique_ptr<ui::CStaticText> NewLabel(gfx::CGraphicsData* graphics, std::uint32_t textId, PixelRect place) {
    return std::make_unique<ui::CStaticText>(Place{place}, TextCopy(graphics->TextAddress(textId, kAnyVariant)).get(),
                                             kFont);
}

// 0x47d5d4: under the shared data's lock: a net thread that does nothing yet
// is asked to become idle, the address text is taken over, and both of the
// net thread's events are pulsed.
void WakeNetThread(CConnectionDialog* dialog) {
    MenuSharedData* const shared = dialog->shared;
    const GameLock lock(shared->GetLock());
    if (shared->net_state == static_cast<std::int32_t>(MenuNetState::kNone)) {
        shared->requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    }
    dialog->address_edit->SetText(&shared->text_bc);
    shared->net_to_event->Pulse();
    shared->net_from_event->Pulse();
}

}  // namespace

// Builds the multiplayer connection screen: the provider, game and player lists, the join / create / back buttons, the
// name and address fields and their captions; then signals the network side through the shared data's events.
CConnectionDialog::CConnectionDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                     MenuSharedData* sharedData)
    : CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      shared(sharedData),
      draw_thread(drawThread),
      graphics(graphicsData),
      background(Place{Scaled(0, 0, 200, 150)}, kPicture),
      title(Place{Scaled(78, 7, 129, 13)}, kTitleText, kTitleFont),
      provider_functor(this, ui::On<&CConnectionDialog::OnProviderSelected>),
      game_functor(this, ui::On<&CConnectionDialog::OnGameSelected>),
      idle_functor(this, ui::On<&CConnectionDialog::OnIdle>),
      search_functor(this, ui::On<&CConnectionDialog::OnSearchGames>),
      new_game_functor(this, ui::On<&CConnectionDialog::OnNewGame>),
      join_functor(this, ui::On<&CConnectionDialog::OnJoinGame>),
      net_thread_release{sharedData} {
    title.SetFontType(7);

    // 0x47c194: the children on the heap.
    provider_list = std::make_unique<ui::CListBox>(Scaled(32, 30, 98, 55), 0);
    search_button = NewButton(graphics, 0x90005, Scaled(32, 57, 57, 63));
    game_list = std::make_unique<ui::CListBox>(Scaled(32, 79, 98, 110), 0);
    player_list = std::make_unique<ui::CListBox>(Scaled(114, 79, 180, 110), kPlayerListFlags);
    new_game_button = NewButton(graphics, 0x90006, Scaled(170, 139, 195, 145));
    join_button = NewButton(graphics, 0x90007, Scaled(140, 139, 165, 145));
    cancel_button = NewButton(graphics, 0x90008, Scaled(110, 139, 135, 145));
    name_edit = std::make_unique<ui::CEditControl>(Scaled(114, 30, 180, 36), g_config.get().String14());
    address_edit = std::make_unique<ui::CEditControl>(Scaled(114, 49, 180, 55), &kNoCaption);
    captions[0] = NewLabel(graphics, 0x90009, Scaled(32, 22, 98, 28));
    captions[1] = NewLabel(graphics, 0x9000a, Scaled(32, 71, 98, 77));
    captions[2] = NewLabel(graphics, 0x9000b, Scaled(114, 71, 180, 77));
    captions[3] = NewLabel(graphics, 0x9000c, Scaled(114, 22, 180, 28));
    address_label = NewLabel(graphics, 0x9000d, Scaled(114, 41, 180, 47));
    status_text = NewLabel(graphics, 0x90010, Scaled(32, 123, 98, 129));

    // 0x47d37c: the children's settings.
    cancel_button->command_id = kCancelResult;
    address_edit->Element()->SetFlag1F(1);
    name_edit->Element()->SetFlag1F(1);
    name_edit->SetMaxLength(kNameLength);
    provider_list->Element()->SetFlag1F(1);
    game_list->Element()->SetFlag1F(1);
    player_list->Element()->SetFlag1F(1);
    provider_list->listener = &provider_functor;
    game_list->listener = &game_functor;
    game_list->timer_functor = &idle_functor;
    search_button->click_functor = &search_functor;
    new_game_button->click_functor = &new_game_functor;
    join_button->click_functor = &join_functor;

    // 0x47d474: the group's children.
    CScreenGroup::AddChild(&background);
    CScreenGroup::AddChild(&title);
    CScreenGroup::AddChild(provider_list->Element());
    CScreenGroup::AddChild(search_button->Element());
    CScreenGroup::AddChild(game_list->Element());
    CScreenGroup::AddChild(player_list->Element());
    CScreenGroup::AddChild(new_game_button->Element());
    CScreenGroup::AddChild(join_button->Element());
    CScreenGroup::AddChild(cancel_button->Element());
    for (const std::unique_ptr<ui::CStaticText>& caption : captions) {
        CScreenGroup::AddChild(caption.get());
    }
    CScreenGroup::AddChild(status_text.get());
    CScreenGroup::AddChild(name_edit->Element());
    WakeNetThread(this);
}

S3RE_METHOD(0x0047bf20, CConnectionDialog::CConnectionDialog);

}  // namespace s3re::game
