// Menus::priv::CGameSetupDialog::CGameSetupDialog (0x00484410;
// Dirk\netdialogs.cpp, c3). thiscall (graphicsData, drawThread, sharedData,
// singlePlayer, mostDerived) ret 0x14. EAX = this.
//
//   most derived: vbptrs +4 = 0x65810c, +0x3c = 0x658104, the virtual base
//     CScreenElement() 0x415610 at +0x32e4 (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0) 0x427850, the background
//     GuiImagePointer 0x5fac70 (0x2000d); +0xc0 = drawThread, +0xc4 =
//     sharedData, +0xc8 = graphicsData (state 1);
//   41 members (each ScaleBy4 0x44c450):
//     static texts (text id) 0x41c680 with font 0x24, the static texts
//     (string) 0x41c3e0 +0x2ec (g_randomMapFolder) and +0x374 ("Karte",
//     built as string(string(chars)) and erased inlined), the edit line
//     0x418820 +0x154 (an empty string by value), the image button 0x41abe0
//     +0x228, dropdowns 0x421c90 +0x400, +0xad0, +0x14c8, +0x1b58, text
//     buttons 0x41b640 +0x115c..+0x13ac, +0x2fc4, +0x3058, up-downs 0x422830
//     +0x2270, +0x24f8, +0x2780, the team list 0x423540 +0x2a08;
//   eight functors {vtable, this, member, 0, 0} +0x30f0..+0x3198;
//   the fields +0x31b0..+0x31e4, the int vectors +0x31e8 / +0x3204
//     (0x437730(10), grow 5), the strings +0x3220 and +0x3230 (empty),
//     +0x3240 (GameConfig::String14 0x412120), byte +0x3250, the skip list
//     dict +0x3254 (WCSkipNonTempBase 0x60b9f0(3, 8, 0), string_default
//     0x407880 at +0x32d0);
//   the dialog's vtables (+0 0x6580b0, +0x38 0x6580a4, element 0x658020),
//     vtordisp displacement - 0x32e0; a local WCValOrderedVector<String>
//     (0x428c10(10), grow 5);
//   +0x31bc = 1 unless (singlePlayer == 0 and online); the game name gets
//     "' game" or "'s game" (its last character through operator[]
//     0x4142d0, which freezes the buffer); new(0x134) CMapFile(0) 0x4a5a70
//     -> +0x31b0 (ThrowOutOfMemory 0x610960 "lpMapFile", line 2708, when
//     null); the edit's element slot 6 (1);
//   the dropdown items (TextAddress 0x5faaa0 -> string(string(string))) ->
//     insertAt 0x4148a0, SetItems 0x4221d0), the functor fields, tooltips
//     0x418330, the up-downs' value 0x422b90, the list's columns
//     0x423ab0 / 0x423d30 / 0x423fe0, SetMaxLength 0x418e50, the fonts
//     0x41ca60 / 0x41ca50;
//   AddChild 0x416f10 / ShowChild 0x417090 on the group (+0x38), the
//     online-only buttons under the menu lock (GetLock 0x4672d0, CLock
//     0x60da00), the own lobby player (GetOwnPlayer 0x5dd3b0, id 0x451100);
//   ApplyTeamSetup 0x48a150, UpdateControls 0x488dc0; the local vector
//     destroyed inlined (each element erase 0x407b10 then _Tidy(true), the
//     block freed).
// The local strings' allocator bytes are the never-written stack byte
// esp+0x13 in the original (it is only written at 0x486655, after the
// last string is built); ours uses 0 (uninitialized stack rule,
// docs/reimplementation_notes.md). They are copied into the strings +0x3220,
// +0x3230, +0x3240, +0x32d0 and the dropdown items; the allocator is an
// empty object, nothing reads them.
// The original tests the constants "Karte" and "" for null before building
// strings from them (never taken); ours leaves it out.
// Unwinding (funcinfo 0x6789e0, 114 states): the local strings and the
// vector, the lock, the memory of the map file, the members in reverse order,
// the CDialog part and (most derived) the element, as the C++ compiler does
// for ours. The map file itself stays.

#include "game/ui/game_setup_dialog_methods.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_group_access.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x2000d;
constexpr std::uint32_t kChooseMapPicture = 0x20015;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kTitleFont = 7;
constexpr std::uint32_t kTitleFormat = 0x25;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kNoFrame = 0xffffffffu;
constexpr std::int32_t kLineNewMapFile = 2708;
constexpr std::uint32_t kNameMaxLength = 32;
constexpr std::uint32_t kDefaultTimeout = 2;
constexpr std::uint32_t kDefaultNgoMinutes = 60;
constexpr std::uint32_t kInitialTeamCount = 2;
constexpr std::uint32_t kUpDownMax = 20;
constexpr RECT kScreen{0, 0, 800, 600};

// The game name gets "' game" after an 's', else "'s game" (0x485162).
void AppendGameSuffix(msvc6::String* name) {
    const bool endsInS = *name->At(name->len - 1) == 's';
    StringResult whole;
    msvc6::String_ConcatChars(whole.out(), name,
                              endsInS ? texts::kGameNameSuffixS.c_str() : texts::kGameNameSuffix.c_str());
    name->AssignSubstr(whole.get(), 0, msvc6::detail::Npos());
}

// 0x4851f9: the map file; the ASSERT "lpMapFile".
void MakeMapFile(CGameSetupDialog* dialog) {
    dialog->map_file = new fileformats::CMapFile(0);
    if (dialog->map_file == nullptr) {
        S3RE_CALL(0x00610960, Win32_ThrowOutOfMemory)(texts::kLpMapFile.c_str(), texts::kNetdialogsFile.c_str(),
                                                      kLineNewMapFile);
    }
}

// One drop-down list's entries, by text id (0x485353 and on). `items` was
// emptied, unless it is new.
void AddItems(const CGameSetupDialog* dialog, watcom::StringVector& items, std::initializer_list<std::uint32_t> textIds) {
    for (const std::uint32_t id : textIds) {
        items.Append(TextCopy(dialog->graphics->TextAddress(id, kAnyVariant)).get());
    }
}

// 0x485353: the drop-down lists and the map button.
void SetUpDropdowns(CGameSetupDialog* dialog, watcom::StringVector& items) {
    AddItems(dialog, items, {0x9007cu, 0x9007du, 0x9007eu});
    dialog->team_setup_dropdown.SetItems(&items);
    dialog->team_setup_dropdown.listener = &dialog->team_setup_functor;
    dialog->team_variant_dropdown.listener = &dialog->team_setup_functor;
    dialog->team_setup_dropdown.SetTooltipTextId(0x90115);
    dialog->team_variant_dropdown.SetTooltipTextId(0x90116);
    dialog->choose_map_button.click_functor = &dialog->choose_map_functor;
    dialog->choose_map_button.SetTooltipTextId(0x90117);
    items.Clear();
    AddItems(dialog, items, {0x90043u, 0x90044u, 0x90045u, 0x90046u});
    dialog->goods_dropdown.SetItems(&items);
    dialog->goods_dropdown.SetTooltipTextId(0x90118);
    items.Clear();
    AddItems(dialog, items, {0x90131u, 0x90132u, 0x90133u});
    dialog->timeout_dropdown.SetItems(&items);
    dialog->timeout_dropdown.SetTooltipTextId(0x90130);
}

// 0x4861c1: the up-downs and the team list.
void SetUpTeamControls(CGameSetupDialog* dialog) {
    dialog->team_count_updown.SetValue(kInitialTeamCount);
    dialog->team_count_updown.listener = &dialog->team_count_functor;
    dialog->team_count_updown.Element()->SetFlag1F(1);
    dialog->team_count_updown.SetTooltipTextId(0x90119);
    dialog->humans_updown.listener = &dialog->per_team_functor;
    dialog->humans_updown.Element()->SetFlag1F(1);
    dialog->humans_updown.SetTooltipTextId(0x9011a);
    dialog->computers_updown.listener = &dialog->per_team_functor;
    dialog->computers_updown.Element()->SetFlag1F(1);
    dialog->computers_updown.SetTooltipTextId(0x9011b);
    ui::CListView& list = dialog->team_list;
    list.AddColumn(5, 32, 0, 0);
    list.AddColumnWithTextId(0x900cd, 6, 76, 38, 0);
    list.AddColumnWithTextId(0x900ce, 6, 76, 38, 0);
    list.cell_listener = &dialog->team_list_functor;
    list.Element()->SetFlag1F(1);
    list.SetColumnTooltip(1, 0x9011c);
    list.SetColumnTooltip(2, 0x9011d);
}

// 0x4862eb: the buttons' functors, the fonts, the tooltips.
void SetUpButtonsAndTexts(CGameSetupDialog* dialog) {
    dialog->ok_button.click_functor = &dialog->ok_functor;
    dialog->cancel_button.click_functor = &dialog->cancel_functor;
    dialog->name_edit.SetMaxLength(kNameMaxLength);
    dialog->title.SetFontType(kTitleFont);
    dialog->title.SetFormat(kTitleFormat);
    dialog->map_label.SetFontType(kTitleFont);
    dialog->teams_label.SetFontType(kTitleFont);
    dialog->players_label.SetFontType(kTitleFont);
    dialog->team_list_label.SetFontType(kTitleFont);
    dialog->fixed_setup_button.click_functor = &dialog->game_type_functor;
    dialog->duel_button.click_functor = &dialog->game_type_functor;
    dialog->clan_button.click_functor = &dialog->game_type_functor;
    dialog->fixed_setup_button.SetTooltipTextId(0x90141);
    dialog->duel_button.SetTooltipTextId(0x90142);
    dialog->clan_button.SetTooltipTextId(0x90143);
    dialog->amazons_button.SetTooltipTextId(0x90161);
    dialog->goods_objective_button.SetTooltipTextId(0x90163);
    dialog->goods_objective_button.click_functor = &dialog->game_type_functor;
}

// The lobby client's own player, copied for one expression.
class OwnPlayer {
public:
    explicit OwnPlayer(lobby::LobbyClient* client) : player_(client->GetOwnPlayer(bytes_.get())) {}
    ~OwnPlayer() noexcept(false) { bytes_->Destroy(); }
    OwnPlayer(const OwnPlayer&) = delete;
    OwnPlayer& operator=(const OwnPlayer&) = delete;
    std::uint32_t Clan() const { return player_->GetClan(); }

private:
    msvc6::ObjectBytes<lobby::Player> bytes_{};
    const lobby::Player* player_;
};

// Adds children to the dialog's group.
void AddChildren(CGameSetupDialog* dialog, std::initializer_list<ui::CScreenElement*> children) {
    for (ui::CScreenElement* const child : children) {
        dialog->CScreenGroup::AddChild(child);
    }
}

// 0x4865a1: the multiplayer options, under the shared data's lock.
void AddMultiplayerControls(CGameSetupDialog* dialog) {
    const GameLock lock(dialog->shared->GetLock());
    if (dialog->shared->online != 0) {
        AddChildren(dialog, {dialog->fixed_setup_button.Element(), dialog->duel_button.Element()});
        if (OwnPlayer(dialog->shared->lobby_client).Clan() != 0) {
            dialog->CScreenGroup::AddChild(dialog->clan_button.Element());
        }
    }
    AddChildren(dialog, {&dialog->timeout_label, dialog->timeout_dropdown.Element()});
    if (static_cast<std::uint8_t>(g_config.get().HasAmazons()) != 0) {
        dialog->CScreenGroup::AddChild(dialog->amazons_button.Element());
    }
    AddChildren(dialog, {dialog->goods_objective_button.Element(), dialog->fixed_setup_button.Element()});
}

}  // namespace

CGameSetupDialog::CGameSetupDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                   MenuSharedData* sharedData, std::uint32_t singlePlayer)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCGameSetupDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCGameSetupDialog))),
      CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      shared(sharedData),
      graphics(graphicsData),
      title(Place{Scaled(78, 8, 129, 14)}, 0x900ed, kFont),
      name_label(Place{Scaled(63, 20, 93, 26)}, 0x90034, kFont),
      name_edit(Scaled(95, 20, 152, 26), &kNoCaption),
      map_label(Place{Scaled(5, 34, 95, 40)}, 0x900e0, kFont),
      choose_map_button(Place{Scaled(80, 42, 95, 49)}, 0, kChooseMapPicture, 0, 1, kNoFrame),
      folder_label(Place{Scaled(5, 42, 35, 48)}, 0x90036, kFont),
      map_folder_text(Place{Scaled(37, 42, 80, 48)}, build::As<const msvc6::String>(g_randomMapFolder.address()), kFont),
      map_name_label(Place{Scaled(5, 50, 35, 56)}, 0x90037, kFont),
      map_name_text(Place{Scaled(37, 50, 95, 56)}, TextCopy(texts::kKarte.c_str()).get(), kFont),
      goods_label(Place{Scaled(5, 58, 35, 64)}, 0x90039, kFont),
      goods_dropdown(Place{Scaled(37, 58, 95, 64)}),
      timeout_label(Place{Scaled(143, 84, 173, 92)}, 0x9012f, kFont),
      timeout_dropdown(Place{Scaled(175, 84, 195, 92)}),
      fixed_setup_button(Place{Scaled(170, 112, 195, 118)}, 0x9013e, 1, kButtonStyle),
      duel_button(Place{Scaled(170, 124, 195, 130)}, 0x9013f, 1, kButtonStyle),
      clan_button(Place{Scaled(170, 130, 195, 135)}, 0x90140, 1, kButtonStyle),
      amazons_button(Place{Scaled(170, 104, 195, 110)}, 0x90160, 1, kButtonStyle),
      goods_objective_button(Place{Scaled(170, 118, 195, 124)}, 0x90162, 1, kButtonStyle),
      teams_label(Place{Scaled(5, 74, 95, 80)}, 0x900e1, kFont),
      setup_label(Place{Scaled(5, 82, 35, 88)}, 0x9003a, kFont),
      team_setup_dropdown(Place{Scaled(37, 82, 95, 88)}),
      team_variant_dropdown(Place{Scaled(37, 90, 95, 96)}),
      players_label(Place{Scaled(5, 105, 95, 111)}, 0x900e2, kFont),
      team_count_label(Place{Scaled(5, 113, 64, 119)}, 0x9003b, kFont),
      team_count_updown(Place{Scaled(66, 113, 78, 119)}, 1, kUpDownMax),
      per_team_label(Place{Scaled(5, 121, 64, 127)}, 0x9003c, kFont),
      humans_updown(Place{Scaled(66, 121, 78, 127)}, 1, kUpDownMax),
      computers_label(Place{Scaled(5, 129, 64, 135)}, 0x9003d, kFont),
      computers_updown(Place{Scaled(66, 129, 78, 135)}, 0, kUpDownMax),
      team_list_label(Place{Scaled(143, 34, 195, 40)}, 0x900e3, kFont),
      team_list(Place{Scaled(143, 42, 195, 83)}, 5, 24),
      cancel_button(Place{Scaled(140, 139, 165, 145)}, 0x9003f, 0, kButtonStyle),
      ok_button(Place{Scaled(170, 139, 195, 145)}, 0x9003e, 0, kButtonStyle),
      team_setup_functor(this, S3RE_CALL(0x00486ea0, CGameSetupDialog_OnTeamSetupSelected)),
      choose_map_functor(this, S3RE_CALL(0x004878b0, CGameSetupDialog_OnChooseMap)),
      team_count_functor(this, S3RE_CALL(0x00487030, CGameSetupDialog_OnTeamCountChanged)),
      team_list_functor(this, S3RE_CALL(0x004882b0, CGameSetupDialog_OnTeamListChanged)),
      ok_functor(this, S3RE_CALL(0x00488300, CGameSetupDialog_OnOk)),
      cancel_functor(this, S3RE_CALL(0x004882e0, CGameSetupDialog_OnCancel)),
      per_team_functor(this, S3RE_CALL(0x00487d50, CGameSetupDialog_OnPlayersPerTeamChanged)),
      game_type_functor(this, S3RE_CALL(0x004871f0, CGameSetupDialog_OnGameTypeButton)),
      map_file(nullptr),
      teams_locked(0),
      humans_locked(0),
      computers_locked(static_cast<std::uint8_t>(singlePlayer)),
      single_player(static_cast<std::uint8_t>(singlePlayer)),
      team_setup(1),
      team_variant(0),
      ladder(0),
      by_clan(0),
      team_count(0),
      shown_team_count(0),
      humans_default(1),
      computers_default(0),
      goods_choice(0),
      timeout_choice(kDefaultTimeout),
      random_amazons(static_cast<std::uint8_t>(g_config.get().HasAmazons())),
      map_needs_s3(0),
      goods_objective(0),
      ngo_minutes(kDefaultNgoMinutes),
      map_folder(0),
      map_name(0),
      game_name(build::As<const msvc6::String>(g_config.get().String14()), 0),
      updating(0),
      team_setups(3, 8) {
    S3RE_PART_FUNCTION("@CGameSetupDialog_ConstructPart@28");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCGameSetupDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCGameSetupDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCGameSetupDialog_element);
    watcom::WCValOrderedVector<msvc6::String> items;

    // 0x485137: the variant, the game name's suffix, the map file.
    if (static_cast<std::uint8_t>(singlePlayer) != 0 || shared->online == 0) {
        team_variant = 1;
    }
    AppendGameSuffix(&game_name);
    MakeMapFile(this);
    name_edit.Element()->SetFlag1F(1);
    SetUpDropdowns(this, *watcom::StringVectorOf(&items));
    SetUpTeamControls(this);
    SetUpButtonsAndTexts(this);

    // 0x4863ca: the group's children.
    AddChildren(this, {&title, &map_label, choose_map_button.Element(), &folder_label, &map_folder_text, &map_name_label,
                       &map_name_text, &goods_label, &players_label, &team_count_label, team_count_updown.Element(),
                       &per_team_label, humans_updown.Element()});
    ShowChild(single_player == 0 ? 1u : 0u, &computers_label);
    ShowChild(single_player == 0 ? 1u : 0u, computers_updown.Element());
    AddChildren(this, {&team_list_label, team_list.Element(), cancel_button.Element(), ok_button.Element()});
    if (single_player == 0) {
        AddMultiplayerControls(this);
    }
    AddChildren(this, {goods_dropdown.Element(), &teams_label, &setup_label, team_variant_dropdown.Element(),
                       team_setup_dropdown.Element(), &name_label, name_edit.Element()});
    ApplyTeamSetup();
    UpdateControls();
}

extern "C" CGameSetupDialog* __fastcall CGameSetupDialog_ConstructPart(CGameSetupDialog* self, void* edx,
                                                                       gfx::CGraphicsData* graphicsData,
                                                                       menus::CDrawThread* drawThread,
                                                                       MenuSharedData* sharedData,
                                                                       std::uint32_t singlePlayer,
                                                                       std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the multiplayer "game setup" dialog the host fills in:
// game name, map choice, goods, timeout, team setup, team counts, the
// game type and Amazons buttons and the team list, then applies
// the default team setup and updates the controls.
CGameSetupDialog* __fastcall CGameSetupDialog_Construct(CGameSetupDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                        menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                                        std::uint32_t singlePlayer, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CGameSetupDialog_ConstructPart(dialog, nullptr, graphicsData, drawThread, sharedData, singlePlayer,
                                              mostDerived);
    });
}

S3RE_HOOK(0x00484410, CGameSetupDialog_Construct, decltype(&CGameSetupDialog_Construct),
          Original_CGameSetupDialog_Construct, CGameSetupDialog_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/built_dialog_test_kit.h): the bases, the members and the map
// file are built for real; the drop-down lists' SetItems (the entries by
// contents), the up-downs' SetValue, the columns, the lock, the lobby
// player, the settings, ApplyTeamSetup and UpdateControls are recording
// stubs. Now and then no memory for the map file.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data and the draw thread (only passed on)
constexpr std::size_t kConfigName = 0x0120;
constexpr std::size_t kSharedData = 0x0600;

msvc6::String* ConfigName() { return reinterpret_cast<msvc6::String*>(kit::Current().base + kConfigName); }
msvc6::String* __fastcall ConfigNameStub(std::uint32_t self, void*) {
    kit::Record(0x00412120, self, nullptr, 0);
    return ConfigName();
}
std::uint32_t __fastcall SetItemsStub(std::uint32_t self, void*, const watcom::VectorBase* items) {
    const auto* const strings = static_cast<const msvc6::String*>(items->data);
    for (std::uint32_t k = 0; k < items->length; ++k) {
        kit::RecordText(0x004221d0, self, strings[k]);
    }
    const std::uint32_t length = items->length;
    return kit::Record(0x004221d0, self, &length, 1, false);
}
lobby::Player* __fastcall OwnPlayerStub(std::uint32_t self, void*, lobby::Player* result) {
    kit::Record(0x005dd3b0, self, nullptr, 0);
    return result;
}
// (~CLock and ~CPlayer never throw: the planned exception comes at another call)
template <std::uint32_t Callee>
std::uint32_t __fastcall DestructorStub(std::uint32_t self, void*) {
    const int throwAt = kit::g_dialogRun.throwAt;
    kit::g_dialogRun.throwAt = -1;
    const std::uint32_t result = kit::Record(Callee, self, nullptr, 0);
    kit::g_dialogRun.throwAt = throwAt;
    return result;
}

void Compare(test::Context& ctx, decltype(&CGameSetupDialog_Construct) ours, int cases) {
    const kit::ListBoxFontStubs font;
    kit::Stubs stubs;
    stubs.This<0x00413bd0, 0>()   // GameConfig::HasAmazons
        .This<0x00422b90, 1>()    // CUpDown::SetValue
        .This<0x00423ab0, 4>()    // CListView::AddColumn
        .This<0x00423d30, 5>()    // CListView::AddColumnWithTextId
        .This<0x00423fe0, 2>()    // CListView::SetColumnTooltip
        .This<0x00417090, 2>()    // CScreenGroup::ShowChild
        .This<0x004672d0, 0>()    // CMenuSharedData::GetLock
        .This<0x0060da00, 1>()    // Win32::CLock::CLock
        .This<0x00451100, 0>()    // Folded_GetMember8 (CPlayer::GetClan)
        .This<0x0048a150, 0>()    // CGameSetupDialog::ApplyTeamSetup
        .This<0x00488dc0, 0>();   // CGameSetupDialog::UpdateControls
    const test::ScopedJump name(0x00412120, reinterpret_cast<const void*>(&ConfigNameStub));    // GameConfig::String14
    const test::ScopedJump setItems(0x004221d0, reinterpret_cast<const void*>(&SetItemsStub));  // CDropdown::SetItems
    const test::ScopedJump player(0x005dd3b0, reinterpret_cast<const void*>(&OwnPlayerStub));   // CLobbyClient::GetOwnPlayer
    const test::ScopedJump unlock(0x0060da20, reinterpret_cast<const void*>(&DestructorStub<0x0060da20>));
    const test::ScopedJump noPlayer(0x005da200, reinterpret_cast<const void*>(&DestructorStub<0x005da200>));
    const auto with = [](decltype(&CGameSetupDialog_Construct) fn) {
        return [fn](CGameSetupDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            // The player's name, with a buffer: often one that ends in 's'.
            msvc6::String* const playerName = ConfigName();
            do {
                kit::MakeString(r, reinterpret_cast<std::uint8_t*>(base), *playerName, 0);
            } while (playerName->len == 0);
            if (r.Chance(1, 2)) {
                playerName->ptr[playerName->len - 1] = 's';
            }
            auto* const shared = reinterpret_cast<MenuSharedData*>(base + kSharedData);
            if (r.Chance(1, 2)) {
                shared->online = 0;
            }
            if (r.Chance(1, 8)) {
                kit::g_dialogRun.failingSize = sizeof(fileformats::CMapFile);
            }
            const std::uint32_t singlePlayer = (r.Next32() & 0xffffff00u) | (r.Chance(1, 2) ? 0u : 1u + r.Below(255));
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kGraphics + 0x10), shared, singlePlayer, mostDerived);
        };
    };
    kit::CompareDialogConstructors<CGameSetupDialog>(
        ctx, "CGameSetupDialog", cases, 280, vbtables::kCGameSetupDialog, vbtables::kCGameSetupDialog_group,
        with(Original_CGameSetupDialog_Construct), with(ours), [](CGameSetupDialog* dialog) {
            // Bytes of the original's stack: the labels' and the strings' allocators.
            for (ui::CStaticText* const label :
                 {&dialog->title, &dialog->name_label, &dialog->map_label, &dialog->folder_label,
                  &dialog->map_folder_text, &dialog->map_name_label, &dialog->map_name_text, &dialog->goods_label,
                  &dialog->timeout_label, &dialog->teams_label, &dialog->setup_label, &dialog->players_label,
                  &dialog->team_count_label, &dialog->per_team_label, &dialog->computers_label,
                  &dialog->team_list_label}) {
                label->text.allocator = 0;
            }
            for (CUpDown* const upDown :
                 {&dialog->team_count_updown, &dialog->humans_updown, &dialog->computers_updown}) {
                upDown->text.text.allocator = 0;
            }
            for (msvc6::String* const text :
                 {static_cast<msvc6::String*>(&dialog->map_folder), static_cast<msvc6::String*>(&dialog->map_name),
                  static_cast<msvc6::String*>(&dialog->game_name), dialog->team_setups.last.Value()}) {
                text->allocator = 0;
            }
        });
}

// Wrong: the goods objective's minutes one more.
CGameSetupDialog* __fastcall WrongConstruct(CGameSetupDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                            menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                            std::uint32_t singlePlayer, std::uint32_t mostDerived) {
    CGameSetupDialog* const result =
        CGameSetupDialog_Construct(self, edx, graphicsData, drawThread, sharedData, singlePlayer, mostDerived);
    self->ngo_minutes += 1;
    return result;
}

}  // namespace

S3RE_TEST(GameSetupDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CGameSetupDialog_Construct, 800);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(GameSetupDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
