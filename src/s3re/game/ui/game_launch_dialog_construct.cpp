// Menus::priv::CGameLaunchDialog::CGameLaunchDialog (0x0048b8d0;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, drawThread,
// sharedData, inLobby, mostDerived) ret 0x14. EAX = this.
//
//   most derived: vbptrs +4 = 0x6581cc, +0x3c = 0x6581c4, the virtual base
//     CScreenElement() 0x415610 at +0xcfc (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0) 0x427850, the background
//     GuiImagePointer 0x5fac70 (0x2000e) on graphicsData; +0xc0 =
//     drawThread, +0xc4 = sharedData (CMenuSharedData), +0xc8 =
//     graphicsData, byte +0xcc = inLobby, byte +0xcd = 0 (state 1);
//   the line height: CScreenElement::GetLineHeight(1) 0x4168d0 on the element, at
//     least 16 (called a second time when it is);
//   CListView +0xd0 (ScaleBy4(5, 22, 195, 129), 5, line height, 1) 0x423540
//     (2); five CImageButtons 0x41abe0 +0x68c, +0x70c, +0x78c, +0x80c,
//     +0x88c (ScaleBy4(5 + 15 * i, 5, 17 + 15 * i, 17), 0, picture, 0, 1,
//     -1, 1; pictures 0x2001c..0x2001f, 0x300001; 3..7); three CTextButtons
//     0x41b640 +0x90c (0x90050), +0x9a0 (0x90052), +0xa34 (0x90051) (8..10);
//     CStaticText (text id) 0x41c680 +0xac8 (ScaleBy4(5, 139, 90, 145),
//     0x90014, 0x24) (11);
//   two CStaticTexts 0x41c3e0 +0xb0c (ScaleBy4(125, 5, 195, 11)) and +0xb50
//     (ScaleBy4(125, 11, 195, 17)) with an empty string (font 0x24), the
//     string built as string(string("")) (_Tidy 0x402170, assign(chars)
//     0x4021c0, assign(substr) 0x401d60, _Tidy(true) called for one
//     temporary, inlined for the other) and destroyed by an inlined
//     erase(0, npos) (_Split 0x4020a0, memmove, _Grow 0x401f80) and
//     _Tidy(true); CStaticText (text id) +0xb94 (ScaleBy4(5, 129, 90, 135),
//     0x90169, 0x24) (26);
//   twelve functors {vtable, this, member, 0, 0}: CDefaultFunctor 0x6581c0
//     +0xbd8 OnCancel 0x48c550, +0xbf0 OnStartGame 0x48c590, +0xc08 OnWarp
//     0x48c820, +0xc20 OnIdle 0x48e180; CListViewFunctor 0x6581b8 +0xc38
//     OnReadyCell 0x48d930, +0xc50 OnChatCell 0x48d620, +0xc68 OnRemovePlayerCell
//     0x48c8b0, +0xc80 OnCloseSlotCell 0x48cfd0, +0xc98 OnTeamCell 0x48d9e0;
//     CDefaultFunctor +0xcb0 OnRaceButton 0x48ddf0, +0xcc8 OnHoverOn 0x48c530 (byte +0xcd = 1),
//     +0xce0 OnHoverOff 0x48c540 (byte +0xcd = 0);
//   the vtables (+0 0x6581b0, +0x38 0x6581a4, element 0x658120), vtordisp
//     displacement - 0xcf8; the list's element slot 6 (+0x18) with 1;
//   the columns: AddColumnWithTextId 0x423d30 (0x900f5, 0, 120, 32, 0);
//     in the lobby AddColumn 0x423ab0 (0, 60, 32, 0), else
//     AddColumnWithTextId (0x90168, 0, 60, 32, 0); (0x900f6, 0, 80, 32, 0);
//     AddColumn (3, 24, 0, lobby ? 0 : +0xc98), SetColumnTooltip 0x423fe0
//     (3, 0x900f8); AddColumn (5, 24, 0, 0), tooltip (4, 0x900f9); in the
//     lobby AddColumn (2, 380, 0, 0), else AddColumnWithTextId (0x900f7, 2,
//     380, 0, +0xc50); outside the lobby AddColumn (3, 24, 0, +0xc38) and
//     tooltip (6, 0x900fa), and for the host (GameSettings::IsHost 0x4318a0)
//     AddColumn (3, 24, 0, +0xc68), tooltip (7, 0x900fb), and unless a
//     savegame (GameSettings::IsSavegame 0x4373c0) AddColumn (3, 24, 0,
//     +0xc80), tooltip (8, 0x900fc);
//   the image buttons' +0x38 = +0xcb0, their tooltips SetTooltipTextId
//     0x418330 (0x900fd..0x90100, 0x90154); +0x944 = +0xbd8, +0xa6c = +0xbf0,
//     +0x9d8 = +0xc08; the image and text buttons' +0x3c / +0x40 = +0xcc8 /
//     +0xce0; the tooltip of +0x9a0 (0x90101);
//   AddChild 0x416f10: the elements of the list and of +0x90c, the static
//     texts +0xb0c, +0xb50, +0xac8, the elements of the image buttons
//     +0x68c..+0x80c; ShowChild 0x417090 (GameSettings::RandomRaceAmazons
//     0x437450 & 0xff, the element of +0x88c); AddChild +0xb94;
//     for the host while sharedData's +0x15c is clear, the element of
//     +0xa34;
//   the list's +8 (its idle functor) = +0xc20; UpdatePlayerList 0x48fb30.
// The local strings' allocator bytes are inLobby's argument byte in the
// original (it passes its slot), ours 0: never read, also not the two
// labels' copies of them.
// The original tests the constant "" 0x7a7868 for null before building the
// strings (never taken); ours leaves it out.
// Unwinding (funcinfo 0x6795b8, 27 states): the local strings, the members in
// reverse order, the CDialog part and (most derived) the element, as the C++
// compiler does for ours.

#include "game/ui/game_launch_dialog_methods.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>

namespace s3re::game {

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x2000e;
constexpr std::uint32_t kImagePictures[] = {0x2001c, 0x2001d, 0x2001e, 0x2001f, 0x300001};  // raw-ok: picture ids
constexpr std::uint32_t kImageTooltips[] = {0x900fd, 0x900fe, 0x900ff, 0x90100, 0x90154};   // raw-ok: text ids
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kListFlags = 5;
constexpr std::uint32_t kNoFrame = 0xffffffffu;
constexpr std::int32_t kMinLineHeight = 16;
constexpr RECT kScreen{0, 0, 800, 600};

// 0x48b98d: the player list's line height, at least 16 (the original calls
// GetLineHeight again when it is).
std::uint32_t LineHeight(ui::CScreenElement* element) {
    if (element->GetLineHeight(1) < kMinLineHeight) {
        return kMinLineHeight;
    }
    return static_cast<std::uint32_t>(element->GetLineHeight(1));
}

// The place of a race's button.
constexpr RECT RacePlace(LONG race) { return Scaled(5 + 15 * race, 5, 17 + 15 * race, 17); }

// 0x48c0d9: the player list's columns.
void AddColumns(CGameLaunchDialog* dialog) {
    ui::CListView& list = dialog->player_list;
    const bool inLobby = dialog->in_lobby != 0;
    list.AddColumnWithTextId(0x900f5, 0, 120, 32, 0);
    if (inLobby) {
        list.AddColumn(0, 60, 32, 0);
    } else {
        list.AddColumnWithTextId(0x90168, 0, 60, 32, 0);
    }
    list.AddColumnWithTextId(0x900f6, 0, 80, 32, 0);
    list.AddColumn(3, 24, 0, inLobby ? nullptr : &dialog->team_functor);
    list.SetColumnTooltip(3, 0x900f8);
    list.AddColumn(5, 24, 0, 0);
    list.SetColumnTooltip(4, 0x900f9);
    if (inLobby) {
        list.AddColumn(2, 380, 0, 0);
        return;
    }
    list.AddColumnWithTextId(0x900f7, 2, 380, 0, &dialog->chat_functor);
    list.AddColumn(3, 24, 0, &dialog->ready_functor);
    list.SetColumnTooltip(6, 0x900fa);
    GameSettings& settings = g_gameSettings.get();
    if (static_cast<std::uint8_t>(settings.IsHost()) == 0) {
        return;
    }
    list.AddColumn(3, 24, 0, &dialog->remove_functor);
    list.SetColumnTooltip(7, 0x900fb);
    if (static_cast<std::uint8_t>(settings.IsSavegame()) == 0) {
        list.AddColumn(3, 24, 0, &dialog->close_slot_functor);
        list.SetColumnTooltip(8, 0x900fc);
    }
}

// 0x48c27f: the buttons' functors and tooltips.
void SetUpButtons(CGameLaunchDialog* dialog) {
    ui::CImageButton* const races[] = {&dialog->race_button0, &dialog->race_button1, &dialog->race_button2,
                                       &dialog->race_button3, &dialog->race_button4};
    for (ui::CImageButton* const race : races) {
        race->click_functor = &dialog->race_functor;
    }
    for (std::size_t i = 0; i < std::size(races); ++i) {
        races[i]->SetTooltipTextId(kImageTooltips[i]);
    }
    dialog->cancel_button.click_functor = &dialog->cancel_functor;
    dialog->start_button.click_functor = &dialog->start_functor;
    dialog->warp_button.click_functor = &dialog->warp_functor;
    for (CButton* const button : std::initializer_list<CButton*>{
             races[0], races[1], races[2], races[3], races[4], &dialog->cancel_button, &dialog->start_button,
             &dialog->warp_button}) {
        button->press_functor = &dialog->hover_on_functor;
        button->state_functor = &dialog->hover_off_functor;
    }
    dialog->warp_button.SetTooltipTextId(0x90101);
}

}  // namespace

CGameLaunchDialog::CGameLaunchDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                     MenuSharedData* sharedData, std::uint32_t inLobby)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCGameLaunchDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCGameLaunchDialog))),
      CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      shared(sharedData),
      graphics(graphicsData),
      in_lobby(static_cast<std::uint8_t>(inLobby)),
      hover(0),
      player_list(Place{Scaled(5, 22, 195, 129)}, kListFlags, LineHeight(Element())),
      race_button0(Place{RacePlace(0)}, 0, kImagePictures[0], 0, 1, kNoFrame),
      race_button1(Place{RacePlace(1)}, 0, kImagePictures[1], 0, 1, kNoFrame),
      race_button2(Place{RacePlace(2)}, 0, kImagePictures[2], 0, 1, kNoFrame),
      race_button3(Place{RacePlace(3)}, 0, kImagePictures[3], 0, 1, kNoFrame),
      race_button4(Place{RacePlace(4)}, 0, kImagePictures[4], 0, 1, kNoFrame),
      cancel_button(Place{Scaled(110, 139, 135, 145)}, 0x90050, 0, kButtonStyle),
      warp_button(Place{Scaled(140, 139, 165, 145)}, 0x90052, 0, kButtonStyle),
      start_button(Place{Scaled(170, 139, 195, 145)}, 0x90051, 0, kButtonStyle),
      status_text(Place{Scaled(5, 139, 90, 145)}, 0x90014, kFont),
      map_text(Place{Scaled(125, 5, 195, 11)}, &kNoCaption, kFont),
      goods_text(Place{Scaled(125, 11, 195, 17)}, &kNoCaption, kFont),
      objective_text(Place{Scaled(5, 129, 90, 135)}, 0x90169, kFont),
      cancel_functor(this, S3RE_CALL(0x0048c550, CGameLaunchDialog_OnCancel)),
      start_functor(this, S3RE_CALL(0x0048c590, CGameLaunchDialog_OnStartGame)),
      warp_functor(this, S3RE_CALL(0x0048c820, CGameLaunchDialog_OnWarp)),
      idle_functor(this, S3RE_CALL(0x0048e180, CGameLaunchDialog_OnIdle)),
      ready_functor(this, S3RE_CALL(0x0048d930, CGameLaunchDialog_OnReadyCell)),
      chat_functor(this, S3RE_CALL(0x0048d620, CGameLaunchDialog_OnChatCell)),
      remove_functor(this, S3RE_CALL(0x0048c8b0, CGameLaunchDialog_OnRemovePlayerCell)),
      close_slot_functor(this, S3RE_CALL(0x0048cfd0, CGameLaunchDialog_OnCloseSlotCell)),
      team_functor(this, S3RE_CALL(0x0048d9e0, CGameLaunchDialog_OnTeamCell)),
      race_functor(this, S3RE_CALL(0x0048ddf0, CGameLaunchDialog_OnRaceButton)),
      hover_on_functor(this, S3RE_CALL(0x0048c530, CGameLaunchDialog_OnHoverOn)),
      hover_off_functor(this, S3RE_CALL(0x0048c540, CGameLaunchDialog_OnHoverOff)) {
    S3RE_PART_FUNCTION(CGameLaunchDialog_ConstructPart, 28);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCGameLaunchDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCGameLaunchDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCGameLaunchDialog_element);
    player_list.Element()->SetFlag1F(1);
    AddColumns(this);
    SetUpButtons(this);
    // 0x48c383: the group's children.
    CScreenGroup::AddChild(player_list.Element());
    CScreenGroup::AddChild(cancel_button.Element());
    CScreenGroup::AddChild(&map_text);
    CScreenGroup::AddChild(&goods_text);
    CScreenGroup::AddChild(&status_text);
    CScreenGroup::AddChild(race_button0.Element());
    CScreenGroup::AddChild(race_button1.Element());
    CScreenGroup::AddChild(race_button2.Element());
    CScreenGroup::AddChild(race_button3.Element());
    ShowChild(g_gameSettings.get().RandomRaceAmazons() & 0xff, race_button4.Element());
    CScreenGroup::AddChild(&objective_text);
    if (static_cast<std::uint8_t>(g_gameSettings.get().IsHost()) != 0 && shared->online == 0) {
        CScreenGroup::AddChild(start_button.Element());
    }
    player_list.timer_functor = &idle_functor;
    UpdatePlayerList();
}

extern "C" CGameLaunchDialog* __fastcall CGameLaunchDialog_ConstructPart(CGameLaunchDialog* self, S3RE_PART_EDX(void* edx)
                                                                         gfx::CGraphicsData* graphicsData,
                                                                         menus::CDrawThread* drawThread,
                                                                         MenuSharedData* sharedData, std::uint32_t inLobby,
                                                                         std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the multiplayer game launch screen: the player list with
// its columns (depending on lobby, host and savegame), the race buttons,
// cancel / warp / start buttons and captions, then fills the player list.
CGameLaunchDialog* __fastcall CGameLaunchDialog_Construct(CGameLaunchDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                          menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                                          std::uint32_t inLobby, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CGameLaunchDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphicsData, drawThread, sharedData, inLobby,
                                               mostDerived);
    });
}

S3RE_HOOK(0x0048b8d0, CGameLaunchDialog_Construct, decltype(&CGameLaunchDialog_Construct),
          Original_CGameLaunchDialog_Construct, CGameLaunchDialog_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/built_dialog_test_kit.h): the bases and members are built
// for real; the list's columns, the game settings and UpdatePlayerList are
// recording stubs.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data and the draw thread (only passed on)
constexpr std::size_t kShared = 0x0200;

void Compare(test::Context& ctx, decltype(&CGameLaunchDialog_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x00423ab0, 4>()   // CListView::AddColumn
        .This<0x00423d30, 5>()    // CListView::AddColumnWithTextId
        .This<0x00423fe0, 2>()    // CListView::SetColumnTooltip
        .This<0x004318a0, 0>()    // GameSettings::IsHost
        .This<0x004373c0, 0>()    // GameSettings::IsSavegame
        .This<0x00437450, 0>()    // GameSettings::RandomRaceAmazons
        .This<0x00417090, 2>()    // CScreenGroup::ShowChild
        .This<0x0048fb30, 0>();   // CGameLaunchDialog::UpdatePlayerList
    const auto with = [](decltype(&CGameLaunchDialog_Construct) fn) {
        return [fn](CGameLaunchDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            auto* const shared = reinterpret_cast<MenuSharedData*>(base + kShared);
            if (r.Chance(1, 2)) {
                shared->online = 0;
            }
            kit::g_dialogRun.extraLineHeight = r.Below(16);  // (the minimum is 16)
            const std::uint32_t inLobby = (r.Next32() & 0xffffff00u) | (r.Chance(1, 2) ? 0 : 1 + r.Below(255));
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kGraphics + 0x10), shared, inLobby, mostDerived);
        };
    };
    kit::CompareDialogConstructors<CGameLaunchDialog>(
        ctx, "CGameLaunchDialog", cases, 90, vbtables::kCGameLaunchDialog, vbtables::kCGameLaunchDialog_group,
        with(Original_CGameLaunchDialog_Construct), with(ours), [](CGameLaunchDialog* dialog) {
            for (ui::CStaticText* const label :
                 {&dialog->status_text, &dialog->map_text, &dialog->goods_text, &dialog->objective_text}) {
                label->text.allocator = 0;  // the low byte of a stack address
            }
        });
}

// Wrong: the hover-off functor of the start button missing.
CGameLaunchDialog* __fastcall WrongConstruct(CGameLaunchDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                             menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                             std::uint32_t inLobby, std::uint32_t mostDerived) {
    CGameLaunchDialog* const result =
        CGameLaunchDialog_Construct(self, edx, graphicsData, drawThread, sharedData, inLobby, mostDerived);
    self->start_button.state_functor = nullptr;
    return result;
}

}  // namespace

S3RE_TEST(GameLaunchDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CGameLaunchDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(GameLaunchDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
