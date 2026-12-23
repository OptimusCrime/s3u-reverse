// Destructors of the bigger menu dialogs (Dirk\netdialogs.cpp;
// wip/netdialogs-r16): the compiler's chains of member and base destructors,
// like the smaller dialogs' in menu_dialog_destructors.cpp. "this" is the
// address the virtual base's thunks pass; every member lies below it (the
// offsets below are this - X).
//
// All of them are real C++ classes: the compiler destroys their members and
// bases. The chain ends with the dialog's CGroupControl part: either the
// inlined ~CScreenGroup 0x416da0 (on the part, or 0x80 for a part at address
// 0xb8: the compiler's null check) and ~CControl 0x4180a0, or a call of
// ~CGroupControl 0x41e210. EAX = that last destructor's, used by nobody.
// A dialog with a destructor of its own first restores its vtables: the
// dialog's, its CScreenGroup part's, the element's and its displacement
// correction.
//
// Menus::priv::CCampaignDialog::~CCampaignDialog (0x004797e0; A = 0xaec):
//   the briefing's audio stopped (Menus::StopBriefingAudio 0x4979e0, ECX =
//   [this - 0xa2c]) when the mission [this - 0xa24] is in 0..23, again
//   when it is in 48..71; text buttons (erased) at 0x40 and 0xd4, the
//   element 0x170, text views 0x190 and 0x5e8; the group control at 0xa34.
// Menus::priv::CMapSelectDialog::~CMapSelectDialog (0x004816f0; A =
//   0x269c): the objects at 0x4c and 0x48 deleted (slot 0 with 1) when set;
//   strings erased at 0x5c, 0x70, 0x80; the two String vectors (0x104:
//   WCOrderedVectorBase<String> vtable, then 0x44cf50; 0x120:
//   WCValOrderedVector<String> vtable, then 0x40a280); then the controls
//   in reverse order; ~CTextButton's vbase destructor on 0x25d4,
//   ~CGroupControl on 0x25e4.
// Menus::priv::CGameSetupDialog::~CGameSetupDialog (0x00486950; A =
//   0x32e4): the object at 0x134 deleted when set, then 0 stored; the
//   skip-list dictionary at 0x90 (its vtable, ~string on its +0x7c, the
//   base destructor 0x499290); strings erased at 0xa4, 0xb4, 0xc4; two
//   <int> vectors at 0xe0 and 0xfc (WCValOrderedVector<int> vtable, then
//   0x499630); the controls in reverse order; ~CGroupControl on 0x322c.
// Menus::priv::CMainMenu::~CMainMenu (0x0049a7e0): the controls
//   in reverse order, then the inlined group control at 0x8b4.
// Menus::priv::CNationSelectDialog::~CNationSelectDialog (0x0049ad10): the
//   controls in reverse order, ~CGroupControl on 0xb28.
// Menus::priv::CGameLaunchDialog::~CGameLaunchDialog (0x0049bcf0): the
//   controls in reverse order, then the inlined group control at 0xc44.
// Menus::priv::CConnectionDialog::~CConnectionDialog (0x0047d7a0; A =
//   0x224): nine owned dialogs deleted through their elements (vbptr at +4;
//   kConnectionDialogs order) and six owned objects through their own
//   vtables (kConnectionObjects), each when set; then, holding the shared
//   data's lock (CMenuSharedData::GetLock 0x4672d0 on [this - 0x164], a
//   local Win32::CLock 0x60da00 / ~CLock 0x60da20): unless the net thread
//   is or is asked to go past "session selected" (net state or request >
//   3), the request becomes "idle" (1); then the net thread's event
//   (net_to_event, its handle at +8) is pulsed, the framework's VERIFY
//   inlined (failing: an empty message built from "" 0x7a7868 through
//   string(text) 0x407a50, string(that, 0, -1) 0x4078a0 and assign 0x401d60,
//   Win32::ThrowWin32Error 0x610de0 with "PulseEvent (hHandle)",
//   "Win32\synchronize.ipp", line 289 and GetLastError(); the message
//   erased and freed should it return). Then the session list at 0x24
//   (WCBareVectorBase<CRunningSession> vtable; a block: the containers' hook
//   0x59f200, ~string on +0x50 of each of the `filled` 0x60-byte sessions,
//   operator delete; then the WCExcept vtable), the erased static text at
//   0x134, the element 0x158, the inlined group control at 0x16c.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"
#include "watcom/dictionary_lifetime.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// ui/briefing_audio.cpp
void __fastcall Menus_StopBriefingAudio(menus::CDrawThread*, void*);

using namespace ui;

namespace {

constexpr std::uintptr_t kStopBriefingAudio = 0x004979e0;    // Menus::StopBriefingAudio
constexpr std::uintptr_t kGetLock = 0x004672d0;              // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;      // Win32::ThrowWin32Error (ours)
constexpr std::uintptr_t kContainerHook = 0x0059f200;        // the containers' exception hook (`ret`)

constexpr std::int32_t kFirstCampaignMissions = 24;  // missions 0..23 and 48..71 have briefing audio
constexpr std::int32_t kSecondCampaignStart = 48;

}  // namespace

CCampaignDialog::~CCampaignDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CCampaignDialog_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCCampaignDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCCampaignDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCCampaignDialog_element);
    if (mission >= 0 && mission < kFirstCampaignMissions) {
        S3RE_CALL(kStopBriefingAudio, Menus_StopBriefingAudio)(draw_thread, nullptr);
    }
    if (mission >= kSecondCampaignStart && mission < kSecondCampaignStart + kFirstCampaignMissions) {
        S3RE_CALL(kStopBriefingAudio, Menus_StopBriefingAudio)(draw_thread, nullptr);
    }
}

extern "C" void __fastcall CCampaignDialog_DestroyPart(ui::ElementThis<CCampaignDialog>* self) noexcept(false);

// Purpose: Destroys the campaign selection dialog: stops the briefing's
// audio, then its buttons and text views.
void __fastcall CCampaignDialog_Destroy(ui::ElementThis<CCampaignDialog>* self, void*) {
    CCampaignDialog_DestroyPart(self);
}

CMapSelectDialog::~CMapSelectDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CMapSelectDialog_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCMapSelectDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCMapSelectDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCMapSelectDialog_element);
    delete map_file;
    delete map2654;
}

extern "C" void __fastcall CMapSelectDialog_DestroyPart(ui::ElementThis<CMapSelectDialog>* self) noexcept(false);

// Purpose: Destroys the map selection dialog: its map files, texts, name
// lists and controls.
void __fastcall CMapSelectDialog_Destroy(ui::ElementThis<CMapSelectDialog>* self, void*) {
    CMapSelectDialog_DestroyPart(self);
}

CGameSetupDialog::~CGameSetupDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CGameSetupDialog_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCGameSetupDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCGameSetupDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCGameSetupDialog_element);
    delete map_file;
    map_file = nullptr;
}

extern "C" void __fastcall CGameSetupDialog_DestroyPart(ui::ElementThis<CGameSetupDialog>* self) noexcept(false);

// Purpose: Destroys the game setup dialog: its map file, the map's team
// setups, texts and lists, then its controls.
void __fastcall CGameSetupDialog_Destroy(ui::ElementThis<CGameSetupDialog>* self, void*) {
    CGameSetupDialog_DestroyPart(self);
}

CMainMenu::~CMainMenu() noexcept(false) {
    S3RE_PART_FUNCTION("@CMainMenu_DestroyPart@4");
}

extern "C" void __fastcall CMainMenu_DestroyPart(ui::ElementThis<CMainMenu>* self) noexcept(false);

// Purpose: Destroys the main menu's buttons and texts.
void __fastcall CMainMenu_Destroy(ui::ElementThis<CMainMenu>* self, void*) {
    CMainMenu_DestroyPart(self);
}

CNationSelectDialog::~CNationSelectDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CNationSelectDialog_DestroyPart@4");
}

extern "C" void __fastcall CNationSelectDialog_DestroyPart(ui::ElementThis<CNationSelectDialog>* self) noexcept(false);

// Purpose: Destroys the nation (race) selection dialog's buttons and texts.
void __fastcall CNationSelectDialog_Destroy(ui::ElementThis<CNationSelectDialog>* self, void*) {
    CNationSelectDialog_DestroyPart(self);
}

CGameLaunchDialog::~CGameLaunchDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CGameLaunchDialog_DestroyPart@4");
}

extern "C" void __fastcall CGameLaunchDialog_DestroyPart(ui::ElementThis<CGameLaunchDialog>* self) noexcept(false);

// Purpose: Destroys the multiplayer game launch dialog's texts, buttons and
// player list.
void __fastcall CGameLaunchDialog_Destroy(ui::ElementThis<CGameLaunchDialog>* self, void*) {
    CGameLaunchDialog_DestroyPart(self);
}

namespace {

// Under the shared data's lock: a dialog closed before joining or hosting
// sends the net thread back to idle, then wakes it.
void ReleaseNetThread(MenuSharedData& shared) {
    const GameLock lock(shared.GetLock());
    if (shared.net_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected) &&
        shared.requested_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
        shared.requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    }
    shared.net_to_event->Pulse();
}

}  // namespace

CConnectionDialog::~CConnectionDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CConnectionDialog_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCConnectionDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCConnectionDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCConnectionDialog_element);
    delete address_edit;
    delete name_edit;
    delete provider_list;
    delete search_button;
    delete game_list;
    delete player_list;
    delete new_game_button;
    delete join_button;
    delete cancel_button;
    for (int k = 3; k >= 0; --k) {
        delete captions[k];
    }
    delete address_label;
    delete status_text;
    ReleaseNetThread(*shared);
}

extern "C" void __fastcall CConnectionDialog_DestroyPart(ui::ElementThis<CConnectionDialog>* self) noexcept(false);

// Purpose: Destroys the network connection dialog: its controls, sends the
// net thread back to idle unless a game is being joined or hosted, then
// frees the session list and its texts.
void __fastcall CConnectionDialog_Destroy(ui::ElementThis<CConnectionDialog>* self, void*) {
    CConnectionDialog_DestroyPart(self);
}

S3RE_HOOK(0x0047d7a0, CConnectionDialog_Destroy, decltype(&CConnectionDialog_Destroy), Original_CConnectionDialog_Destroy, CConnectionDialog_Destroy);
S3RE_HOOK(0x004797e0, CCampaignDialog_Destroy, decltype(&CCampaignDialog_Destroy), Original_CCampaignDialog_Destroy, CCampaignDialog_Destroy);
S3RE_HOOK(0x004816f0, CMapSelectDialog_Destroy, decltype(&CMapSelectDialog_Destroy), Original_CMapSelectDialog_Destroy, CMapSelectDialog_Destroy);
S3RE_HOOK(0x00486950, CGameSetupDialog_Destroy, decltype(&CGameSetupDialog_Destroy), Original_CGameSetupDialog_Destroy, CGameSetupDialog_Destroy);
S3RE_HOOK(0x0049a7e0, CMainMenu_Destroy, decltype(&CMainMenu_Destroy), Original_CMainMenu_Destroy, CMainMenu_Destroy);
S3RE_HOOK(0x0049ad10, CNationSelectDialog_Destroy, decltype(&CNationSelectDialog_Destroy), Original_CNationSelectDialog_Destroy,
          CNationSelectDialog_Destroy);
S3RE_HOOK(0x0049bcf0, CGameLaunchDialog_Destroy, decltype(&CGameLaunchDialog_Destroy), Original_CGameLaunchDialog_Destroy,
          CGameLaunchDialog_Destroy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/built_dialog_test_kit.h): each dialog built for real, its
// members' texts, tooltips and owned objects made up, then destroyed.
// Compared: the calls, the whole buffer, the blocks on the fake heap.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

struct Destructors {
    decltype(&CCampaignDialog_Destroy) campaign = &CCampaignDialog_Destroy;
    decltype(&CMainMenu_Destroy) mainMenu = &CMainMenu_Destroy;
    decltype(&CNationSelectDialog_Destroy) nationSelect = &CNationSelectDialog_Destroy;
    decltype(&CGameLaunchDialog_Destroy) gameLaunch = &CGameLaunchDialog_Destroy;
    decltype(&CConnectionDialog_Destroy) connection = &CConnectionDialog_Destroy;
    decltype(&CMapSelectDialog_Destroy) mapSelect = &CMapSelectDialog_Destroy;
    decltype(&CGameSetupDialog_Destroy) gameSetup = &CGameSetupDialog_Destroy;
};

// What the constructors call besides the controls' callees.
msvc6::String* __fastcall NoPathStub(void*, void*, msvc6::String* out, std::uint32_t, std::uint32_t) {
    *out = msvc6::String{};
    return out;
}

// PulseEvent, failing in a third of the cases, and GetLastError (their IAT
// slots patched); the inlined VERIFY's ThrowWin32Error returns.
int g_pulseResult = 1;
int __stdcall FakePulseEvent(void* handle) {
    const auto value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle));
    kit::Record(0x6550d4, 0, &value, 1);  // raw-ok: the import slot as the id
    return g_pulseResult;
}
std::uint32_t __stdcall FakeGetLastError() {
    return kit::Record(0x6550e8, 0, nullptr, 0);  // raw-ok: the import slot as the id
}
std::uint32_t __fastcall ThrowWin32ErrorStub(const char* expression, const char* file, std::uint32_t line,
                                             std::uint32_t code, const msvc6::String* location) {
    const std::uint32_t values[4] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(expression)),
                                     static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file)), line, code};
    kit::Record(kThrowWin32Error, 0, values, 4, false);
    return kit::RecordText(kThrowWin32Error, 0, *location);
}
msvc6::String* __fastcall NoNameStub(void*, void*) {
    static msvc6::String name{};
    return &name;
}

constexpr std::size_t kSharedData = 0x1000;  // behind 40 strings
constexpr std::size_t kNetEvents = 0x13e0;

// The connection dialog's shared data: net state and request 0..6.
MenuSharedData* MakeSharedData(test::Rng& r) {
    const std::uintptr_t base = kit::Current().base;
    auto* const shared = reinterpret_cast<MenuSharedData*>(base + kSharedData);
    shared->net_to_event = reinterpret_cast<framework::CEvent*>(base + kNetEvents);
    shared->net_from_event = reinterpret_cast<framework::CEvent*>(base + kNetEvents + 0x10);
    shared->text_bc = msvc6::String{};
    shared->net_state = r.Range(0, 6);
    shared->requested_state = r.Range(0, 6);
    return shared;
}

// One of the connection dialog's controls on the heap: now and then none.
template <typename Control>
void HeapControl(kit::MadeUp& madeUp, test::Rng& r, Control*& control) {
    if (r.Chance(1, 4)) {
        control = nullptr;
    } else {
        madeUp.Members(*control);
    }
}

void CompareConnection(test::Context& ctx, decltype(&CConnectionDialog_Destroy) ours, int cases) {
    const kit::ListBoxFontStubs font;
    kit::Stubs stubs;
    stubs.This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kContainerHook, 0>();
    const test::ScopedJump name(0x00412120, reinterpret_cast<const void*>(&NoNameStub));  // GameConfig::String14
    const test::ScopedJump thrower(kThrowWin32Error, reinterpret_cast<const void*>(&ThrowWin32ErrorStub));
    const void* const pulse = reinterpret_cast<const void*>(&FakePulseEvent);
    const void* const lastError = reinterpret_cast<const void*>(&FakeGetLastError);
    test::PatchBytes(g_importPulseEvent.address(), &pulse, sizeof(pulse));
    test::PatchBytes(g_importGetLastError.address(), &lastError, sizeof(lastError));
    kit::CompareDialogDestructors<CConnectionDialog>(
        ctx, "~CConnectionDialog", cases, Original_CConnectionDialog_Destroy, ours,
        [](test::Rng& r, CConnectionDialog* dialog) { dialog->Construct(nullptr, nullptr, MakeSharedData(r), 1); },
        [](kit::MadeUp& madeUp, test::Rng& r, CConnectionDialog* dialog) {
            MakeSharedData(r);
            g_pulseResult = r.Chance(1, 3) ? 0 : 1;
            madeUp.Members(dialog->title);
            for (CListBox** const list : {&dialog->provider_list, &dialog->game_list, &dialog->player_list}) {
                HeapControl(madeUp, r, *list);
            }
            for (CTextButton** const button :
                 {&dialog->search_button, &dialog->new_game_button, &dialog->join_button, &dialog->cancel_button}) {
                HeapControl(madeUp, r, *button);
            }
            HeapControl(madeUp, r, dialog->name_edit);
            HeapControl(madeUp, r, dialog->address_edit);
            for (CStaticText*& caption : dialog->captions) {
                HeapControl(madeUp, r, caption);
            }
            HeapControl(madeUp, r, dialog->address_label);
            HeapControl(madeUp, r, dialog->status_text);
            // Up to three sessions with a name, now and then a negative count.
            const std::int32_t count = r.Range(0, 3);
            for (std::int32_t k = 0; k < count; ++k) {
                madeUp.Text(dialog->sessions.data[k].name);
            }
            dialog->sessions.filled = r.Chance(1, 8) ? -1 : count;
            dialog->sessions.length = static_cast<std::uint32_t>(count);
        });
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importPulseEvent.address());
}

// A map file a dialog owns: none, or an object with a fake vtable.
fileformats::CMapFile* OwnedMapFile(test::Rng& r, std::size_t at) {
    auto* const buffer = reinterpret_cast<std::uint8_t*>(kit::Current().base);
    if (r.Chance(1, 4)) {
        return nullptr;
    }
    kit::FakeObject(buffer, at);
    return reinterpret_cast<fileformats::CMapFile*>(buffer + at);
}

// The host's name in the settings (the game setup dialog adds "'s game").
msvc6::String* __fastcall HostNameStub(void*, void*) {
    static char buffer[] = "\xffHost";  // (count byte: never shared)
    static msvc6::String name{0, buffer + 1, 4, 4};
    return &name;
}

void CompareMapSelect(test::Context& ctx, decltype(&CMapSelectDialog_Destroy) ours, int cases) {
    const kit::ListBoxFontStubs font;
    kit::Stubs stubs;
    stubs.Cdecl<0x0061f802, 0>()  // rand
        .This<0x004221d0, 1>()    // CDropdown::SetItems
        .This<0x00418b40, 1>()    // CEditControl::SetText
        .This<0x004821a0, 0>()    // CMapSelectDialog::FillMapList
        .This<0x00482d00, 0>();   // CMapSelectDialog::UpdateMapTypeTabs
    kit::CompareDialogDestructors<CMapSelectDialog>(
        ctx, "~CMapSelectDialog", cases, Original_CMapSelectDialog_Destroy, ours,
        [](test::Rng&, CMapSelectDialog* dialog) { dialog->Construct(nullptr, nullptr, 0, 1); },
        [](kit::MadeUp& madeUp, test::Rng& r, CMapSelectDialog* dialog) {
            dialog->map_file = OwnedMapFile(r, 0x1000);
            dialog->map2654 = OwnedMapFile(r, 0x1010);
            for (CTextButton* const button :
                 {&dialog->tab_random, &dialog->tab_single, &dialog->tab_multi, &dialog->tab_user, &dialog->tab_saved,
                  &dialog->cancel_button, &dialog->ok_button}) {
                madeUp.Members(*button);
            }
            madeUp.Members(dialog->map_list);
            madeUp.Members(dialog->player_list);
            for (CDropdown* const dropdown :
                 {&dialog->size_dropdown, &dialog->detail_dropdown, &dialog->symmetry_dropdown}) {
                madeUp.Members(*dropdown);
            }
            madeUp.Members(dialog->seed_edit);
            for (CStaticText* const label :
                 {&dialog->size_caption, &dialog->detail_caption, &dialog->symmetry_caption, &dialog->seed_caption,
                  &dialog->saved_caption1, &dialog->saved_text1, &dialog->saved_caption2, &dialog->saved_text2,
                  &dialog->saved_caption3}) {
                madeUp.Members(*label);
            }
            madeUp.Text(dialog->directory);
            madeUp.Text(dialog->map_name);
            madeUp.Text(dialog->opened_name);
            madeUp.Elements(dialog->file_names);
            madeUp.Elements(dialog->shown_names);
        });
}

// A new node's level in a skip list (the original's comes from a global cache
// of random bits, which would differ between the two runs).
std::uint32_t __fastcall LevelStub(watcom::SkipNonTempBase* list, void*) {
    return static_cast<std::uint32_t>(list->count) % 3;
}

void CompareGameSetup(test::Context& ctx, decltype(&CGameSetupDialog_Destroy) ours, int cases) {
    const kit::ListBoxFontStubs font;
    kit::Stubs stubs;
    stubs.This<0x00413bd0, 0>()   // GameConfig::HasAmazons
        .This<0x004221d0, 1>()    // CDropdown::SetItems
        .This<0x00422b90, 1>()    // CUpDown::SetValue
        .This<0x00423ab0, 4>()    // CListView::AddColumn
        .This<0x00423d30, 5>()    // CListView::AddColumnWithTextId
        .This<0x00423fe0, 2>()    // CListView::SetColumnTooltip
        .This<0x00417090, 2>()    // CScreenGroup::ShowChild
        .This<0x0048a150, 0>()    // CGameSetupDialog::ApplyTeamSetup
        .This<0x00488dc0, 0>();   // CGameSetupDialog::UpdateControls
    const test::ScopedJump name(0x00412120, reinterpret_cast<const void*>(&HostNameStub));  // GameConfig::String14
    const test::ScopedJump level(0x0060bca0, reinterpret_cast<const void*>(&LevelStub));    // WCSkipNonTempBase::base_random_level
    kit::CompareDialogDestructors<CGameSetupDialog>(
        ctx, "~CGameSetupDialog", cases, Original_CGameSetupDialog_Destroy, ours,
        [](test::Rng&, CGameSetupDialog* dialog) { dialog->Construct(nullptr, nullptr, nullptr, 1, 1); },
        [](kit::MadeUp& madeUp, test::Rng& r, CGameSetupDialog* dialog) {
            dialog->map_file = OwnedMapFile(r, 0x1000);
            for (CStaticText* const label :
                 {&dialog->title, &dialog->name_label, &dialog->map_label, &dialog->folder_label,
                  &dialog->map_folder_text, &dialog->map_name_label, &dialog->map_name_text, &dialog->goods_label,
                  &dialog->timeout_label, &dialog->teams_label, &dialog->setup_label, &dialog->players_label,
                  &dialog->team_count_label, &dialog->per_team_label, &dialog->computers_label,
                  &dialog->team_list_label}) {
                madeUp.Members(*label);
            }
            madeUp.Members(dialog->name_edit);
            madeUp.Members(dialog->choose_map_button);
            for (CDropdown* const dropdown : {&dialog->goods_dropdown, &dialog->timeout_dropdown,
                                              &dialog->team_setup_dropdown, &dialog->team_variant_dropdown}) {
                madeUp.Members(*dropdown);
            }
            for (CTextButton* const button :
                 {&dialog->fixed_setup_button, &dialog->duel_button, &dialog->clan_button, &dialog->amazons_button,
                  &dialog->goods_objective_button, &dialog->cancel_button, &dialog->ok_button}) {
                madeUp.Members(*button);
            }
            for (CUpDown* const upDown :
                 {&dialog->team_count_updown, &dialog->humans_updown, &dialog->computers_updown}) {
                madeUp.Members(*upDown);
            }
            madeUp.Members(dialog->team_list);
            madeUp.Text(dialog->map_folder);
            madeUp.Text(dialog->map_name);
            madeUp.Text(dialog->game_name);
            // Up to three of the map's own setups; the last lookup's name.
            for (int key = r.Range(0, 3); key > 0; --key) {
                watcom::WCSkipListDictKeyVal<int, msvc6::String> setup{};
                setup.key = key;
                dialog->team_setups.Plain()->BaseInsert(&setup);
            }
            madeUp.Text(*dialog->team_setups.last.Value());
        });
}

void CompareAll(test::Context& ctx, const Destructors& ours, int cases) {
    CompareConnection(ctx, ours.connection, cases);
    CompareMapSelect(ctx, ours.mapSelect, cases);
    CompareGameSetup(ctx, ours.gameSetup, cases);
    kit::Stubs stubs;
    stubs.This<kStopBriefingAudio, 0>()
        .This<0x00414030, 0>()    // GetMemberByte189
        .This<0x004120a0, 0>()    // GameConfig::Dword28
        .This<0x00413bc0, 0>()    // GameConfig::HasMissionCD
        .This<0x00413bd0, 0>()    // GameConfig::HasAmazons
        .This<0x00413be0, 0>()    // GameConfig::GfxGroup61
        .This<0x00414020, 0>()    // GameConfig::Byte15A
        .This<0x00413bf0, 1>()    // GameConfig::CampaignMissionCD
        .This<0x00413f20, 2>()    // GameConfig::SetCampaignId
        .This<0x00423ab0, 4>()    // CListView::AddColumn
        .This<0x00423d30, 5>()    // CListView::AddColumnWithTextId
        .This<0x00423fe0, 2>()    // CListView::SetColumnTooltip
        .This<0x00417090, 2>()    // CScreenGroup::ShowChild
        .This<0x0048fb30, 0>();   // CGameLaunchDialog::UpdatePlayerList
    const test::ScopedJump prompt(0x00497040, reinterpret_cast<const void*>(&NoPathStub));
    kit::CompareDialogDestructors<CCampaignDialog>(
        ctx, "~CCampaignDialog", cases, Original_CCampaignDialog_Destroy, ours.campaign,
        [](test::Rng&, CCampaignDialog* dialog) { dialog->Construct(nullptr, nullptr, 0, 1); },
        [](kit::MadeUp& madeUp, test::Rng& r, CCampaignDialog* dialog) {
            // The mission: around both audio ranges' edges.
            static constexpr std::int32_t kMissions[] = {-1, 0, 5, 23, 24, 30, 47, 48, 60, 71, 72, 100};
            dialog->mission = kMissions[r.Below(12)];
            madeUp.Members(dialog->briefing_view);
            madeUp.Members(dialog->goals_view);
            madeUp.Members(dialog->start_button);
            madeUp.Members(dialog->back_button);
        });
    kit::CompareDialogDestructors<CMainMenu>(
        ctx, "~CMainMenu", cases, Original_CMainMenu_Destroy, ours.mainMenu,
        [](test::Rng&, CMainMenu* menu) { menu->Construct(nullptr, nullptr, 1); },
        [](kit::MadeUp& madeUp, test::Rng&, CMainMenu* menu) {
            for (CTextButton* const button :
                 {&menu->tutorial_button, &menu->campaign_button, &menu->mission_cd_button,
                  &menu->amazon_campaign_button, &menu->option_button, &menu->single_player_button, &menu->lan_button,
                  &menu->internet_button, &menu->help_button, &menu->tips_button, &menu->credits_button,
                  &menu->quit_button, &menu->load_game_button}) {
                madeUp.Members(*button);
            }
            madeUp.Members(menu->version_text);
        });
    kit::CompareDialogDestructors<CNationSelectDialog>(
        ctx, "~CNationSelectDialog", cases, Original_CNationSelectDialog_Destroy, ours.nationSelect,
        [](test::Rng& r, CNationSelectDialog* dialog) { dialog->Construct(nullptr, nullptr, r.Below(3), 1); },
        [](kit::MadeUp& madeUp, test::Rng&, CNationSelectDialog* dialog) {
            for (CButton* const button :
                 {&dialog->race_picture0, &dialog->race_picture1, &dialog->race_picture2, &dialog->mission_cd_picture0,
                  &dialog->mission_cd_picture1, &dialog->mission_cd_picture2, &dialog->amazon_picture0,
                  &dialog->amazon_picture1, &dialog->close_button}) {
                madeUp.Members(*button);
            }
            for (CTextButton* const button : {&dialog->race_button0, &dialog->race_button1, &dialog->race_button2}) {
                madeUp.Members(*button);
            }
            for (CImageButton* const button :
                 {&dialog->campaign_button0, &dialog->campaign_button1, &dialog->campaign_button2,
                  &dialog->campaign_button3, &dialog->campaign_button4}) {
                madeUp.Members(*button);
            }
            for (CStaticText* const label :
                 {&dialog->race_label0, &dialog->race_label1, &dialog->race_label2, &dialog->mission_cd_text0,
                  &dialog->mission_cd_text1, &dialog->mission_cd_text2, &dialog->amazon_text0, &dialog->amazon_text1,
                  &dialog->caption0, &dialog->caption1, &dialog->caption2}) {
                madeUp.Members(*label);
            }
        });
    kit::CompareDialogDestructors<CGameLaunchDialog>(
        ctx, "~CGameLaunchDialog", cases, Original_CGameLaunchDialog_Destroy, ours.gameLaunch,
        [](test::Rng&, CGameLaunchDialog* dialog) {
            auto* const shared = reinterpret_cast<MenuSharedData*>(kit::Current().base + kSharedData);
            dialog->Construct(nullptr, nullptr, shared, 0, 1);
        },
        [](kit::MadeUp& madeUp, test::Rng&, CGameLaunchDialog* dialog) {
            madeUp.Members(dialog->player_list);
            for (CImageButton* const button : {&dialog->race_button0, &dialog->race_button1, &dialog->race_button2,
                                               &dialog->race_button3, &dialog->race_button4}) {
                madeUp.Members(*button);
            }
            for (CTextButton* const button : {&dialog->cancel_button, &dialog->warp_button, &dialog->start_button}) {
                madeUp.Members(*button);
            }
            for (CStaticText* const label :
                 {&dialog->status_text, &dialog->map_text, &dialog->goods_text, &dialog->objective_text}) {
                madeUp.Members(*label);
            }
        });
}

// Deliberately wrong versions for the self-check.
void __fastcall WrongCampaign(ui::ElementThis<CCampaignDialog>* self, void* edx) {
    auto* const dialog = ObjectFromElement(self);
    if (dialog->mission >= kSecondCampaignStart) {  // the second campaign's audio not stopped
        dialog->mission = kFirstCampaignMissions;
    }
    CCampaignDialog_Destroy(self, edx);
}
void __fastcall WrongMainMenu(ui::ElementThis<CMainMenu>* self, void* edx) {
    ObjectFromElement(self)->help_button.tooltip = nullptr;  // forgotten
    CMainMenu_Destroy(self, edx);
}
void __fastcall WrongNationSelect(ui::ElementThis<CNationSelectDialog>* self, void* edx) {
    msvc6::detail::Clear(&ObjectFromElement(self)->caption1.text);  // leaked
    CNationSelectDialog_Destroy(self, edx);
}
void __fastcall WrongConnection(ui::ElementThis<CConnectionDialog>* self, void* edx) {
    // Always back to idle.
    ObjectFromElement(self)->shared->requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    CConnectionDialog_Destroy(self, edx);
}
void __fastcall WrongMapSelect(ui::ElementThis<CMapSelectDialog>* self, void* edx) {
    ObjectFromElement(self)->map2654 = nullptr;  // the second object leaked
    CMapSelectDialog_Destroy(self, edx);
}
void __fastcall WrongGameSetup(ui::ElementThis<CGameSetupDialog>* self, void* edx) {
    msvc6::detail::Clear(&ObjectFromElement(self)->game_name);  // leaked
    CGameSetupDialog_Destroy(self, edx);
}
void __fastcall WrongGameLaunch(ui::ElementThis<CGameLaunchDialog>* self, void* edx) {
    msvc6::detail::Clear(&ObjectFromElement(self)->objective_text.text);  // leaked
    CGameLaunchDialog_Destroy(self, edx);
}

}  // namespace

S3RE_TEST(MenuDialogDestructorsLarge_MatchOriginal) {
    CompareAll(ctx, Destructors{}, 200);
}

S3RE_TEST(MenuDialogDestructorsLarge_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 7; ++k) {
        Destructors wrong;
        switch (k) {
        case 0: wrong.gameSetup = &WrongGameSetup; break;
        case 1: wrong.mapSelect = &WrongMapSelect; break;
        case 2: wrong.gameLaunch = &WrongGameLaunch; break;
        case 3: wrong.connection = &WrongConnection; break;
        case 4: wrong.campaign = &WrongCampaign; break;
        case 5: wrong.mainMenu = &WrongMainMenu; break;
        default: wrong.nationSelect = &WrongNationSelect; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 50);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong version %d not detected", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
