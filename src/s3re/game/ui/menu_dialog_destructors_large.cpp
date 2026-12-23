// Destructors of the bigger menu dialogs (Dirk\netdialogs.cpp;
// wip/netdialogs-r16): the compiler's chains of member and base destructors,
// like the smaller dialogs' in menu_dialog_destructors.cpp. "this" is the
// address the virtual base's thunks pass; every member lies below it (the
// offsets below are this - X).
//
// The member kinds (each followed by ~CScreenElement 0x4156b0 on its element
// unless said otherwise):
//   static text   the string at element + 0x28 (~string 0x401b60, or
//                 "erased": erase(0, npos) 0x407b10 and _Tidy(1) 0x402170
//                 called), then the element;
//   text button   the string at element - 0x18 (~string or erased),
//                 ~CButton 0x41a900 on element - 0x24, then the element;
//   button        ~CButton on element - 0x10 (or on the element itself);
//   control       its destructor (~CTextButton 0x42ab70, ~CDropdown
//                 0x42b380, ~CUpDown 0x42b100, ~CListBox 0x421fc0,
//                 ~CListView 0x423870, ~CEditControl 0x421f50, ~CScreenGroup
//                 0x416da0) on the element;
//   text view     the string at element - 0x24 erased, the scroll bar at
//                 element - 0x80 (~CVScrollBar 0x41f010, ~CScreenElement),
//                 ~CGroupControl 0x41e210 on element - 0x37c;
//   vbase         a control's "vbase destructor" (~CTextButton 0x439520,
//                 ~CButton 0x476ef0, ~CEditControl 0x421f30) or ~CStaticText
//                 0x41c580, without the element destructor.
// CMainMenu, CNationSelectDialog and CCampaignDialog are real C++ classes:
// the compiler destroys their members and bases.
//
// The chain ends with the dialog's CGroupControl part: either the inlined
// ~CScreenGroup 0x416da0 (on the part, or 0x80 for a part at address 0xb8:
// the compiler's null check) and ~CControl 0x4180a0 (part - 0x7c), or a
// call of ~CGroupControl 0x41e210. EAX = that last destructor's.
//
// Dialogs with their own virtual-base layout first restore their vtables
// (the object at P = this - A: [P] the dialog's, [P + 0x38] its CScreenGroup
// part's, the CScreenElement virtual base's through the vbptr at P + 4
// (displacement d), and its vtordisp [P + d] = d + 4 - A).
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
//   (kMapSelectMembers); ~CTextButton's vbase destructor on 0x25d4,
//   ~CGroupControl on 0x25e4.
// Menus::priv::CGameSetupDialog::~CGameSetupDialog (0x00486950; A =
//   0x32e4): the object at 0x134 deleted when set, then 0 stored; the
//   skip-list dictionary at 0x90 (its vtable, ~string on its +0x7c, the
//   base destructor 0x499290); strings erased at 0xa4, 0xb4, 0xc4; two
//   <int> vectors at 0xe0 and 0xfc (WCValOrderedVector<int> vtable, then
//   0x499630); the controls (kGameSetupMembers); ~CGroupControl on 0x322c.
// Menus::priv::CMainMenu::~CMainMenu (0x0049a7e0): the controls
//   in reverse order, then the inlined group control at 0x8b4.
// Menus::priv::CNationSelectDialog::~CNationSelectDialog (0x0049ad10): the
//   controls in reverse order, ~CGroupControl on 0xb28.
// Menus::priv::CGameLaunchDialog::~CGameLaunchDialog (0x0049bcf0): the
//   controls (kGameLaunchMembers), then the inlined group control at 0xc44.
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
#include "game/ui/dialog_destruction.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/framework/framework_layout.h"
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

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vectors_*.cpp
std::uint32_t __fastcall VectorDestructor_499630(VectorBase* self, void*);
// watcom/skiplist_dicts.cpp
std::uint32_t __fastcall SkipListDestructor_499290(s3re::watcom::SkipNonTempBase* self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(VectorBase* self, void*);
std::uint32_t __fastcall StringVectorDestructor_44cf50(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/win32_locks.cpp
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// net/menu_shared_data.cpp
// ui/briefing_audio.cpp
void __fastcall Menus_StopBriefingAudio(menus::CDrawThread*, void*);
// ui/screen_element.cpp
void __fastcall CScreenElement_Destroy(s3re::game::ui::CScreenElement* self, void*);
// ui/ui_control_destructors.cpp
// ui/ui_group_members.cpp

using namespace ui;

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

S3RE_CODE_CONSTANT std::uintptr_t kScreenGroupDestroy = S3RE_CODE(0x00416da0, CScreenGroup_Destroy);   // CScreenGroup::~CScreenGroup (ours)
constexpr std::uintptr_t kControlDestroy = 0x004180a0;       // CControl::~CControl (ours)
constexpr std::uintptr_t kButtonDestroy = 0x0041a900;        // CButton::~CButton (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);       // CScreenElement::~CScreenElement (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListViewDestroy = S3RE_CODE(0x00423870, CListView_Destroy);      // CListView::~CListView (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListBoxDestroy = S3RE_CODE(0x00421fc0, CListBox_Destroy);       // CListBox::~CListBox (ours)
S3RE_CODE_CONSTANT std::uintptr_t kEditControlDestroy = S3RE_CODE(0x00421f50, CEditControl_Destroy);   // CEditControl::~CEditControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDropdownDestroy = S3RE_CODE(0x0042b380, CDropdown_Destroy);      // CDropdown::~CDropdown (ours)
S3RE_CODE_CONSTANT std::uintptr_t kUpDownDestroy = S3RE_CODE(0x0042b100, CUpDown_Destroy);        // CUpDown::~CUpDown (ours)
S3RE_CODE_CONSTANT std::uintptr_t kTextButtonDestroy = S3RE_CODE(0x0042ab70, CTextButton_Destroy);    // CTextButton::~CTextButton (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);    // CStaticText::~CStaticText (ours)
constexpr std::uintptr_t kScrollBarDestroy = 0x0041f010;     // CVScrollBar::~CVScrollBar (ours)
constexpr std::uintptr_t kGroupControlDestroy = 0x0041e210;  // CGroupControl::~CGroupControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kTextButtonVbase = S3RE_CODE(0x00439520, CompleteDestructor_439520);      // CTextButton::vbase_destructor (ours)
S3RE_CODE_CONSTANT std::uintptr_t kButtonVbase = S3RE_CODE(0x00476ef0, CompleteDestructor_476ef0);          // CButton::vbase_destructor (ours)
S3RE_CODE_CONSTANT std::uintptr_t kEditControlVbase = S3RE_CODE(0x00421f30, CompleteDestructor_421f30);     // CEditControl::vbase_destructor (ours)
constexpr std::uintptr_t kStopBriefingAudio = 0x004979e0;    // Menus::StopBriefingAudio
constexpr std::uintptr_t kStringTidy = 0x00402170;           // std::string::_Tidy (ours)
constexpr std::uintptr_t kStringErase = 0x00407b10;          // std::string::erase (ours)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;        // std::string::~string (ours)
constexpr std::uintptr_t kStringVectorDestroyA = 0x0044cf50;  // WCBareVectorBase<String>::~ (ours)
constexpr std::uintptr_t kStringVectorDestroyB = 0x0040a280;  // WCBareVectorBase<String>::~ (ours)
constexpr std::uintptr_t kSkipListDestroy = 0x00499290;      // WCSkipListBase<..<int, String>>::~ (ours)
constexpr std::uintptr_t kIntVectorDestroy = 0x00499630;     // WCBareVectorBase<int>::~ (ours)
constexpr std::uintptr_t kGetLock = 0x004672d0;              // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kStringFromText = 0x00407a50;       // std::string::string(const char*, al) (ours)
constexpr std::uintptr_t kStringFromSubstr = 0x004078a0;     // std::string::string(s, pos, n, al) (ours)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;   // std::string::assign(s, pos, n) (ours)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;      // Win32::ThrowWin32Error (ours)
constexpr std::uintptr_t kContainerHook = 0x0059f200;        // the containers' exception hook (`ret`)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;       // operator delete
constexpr std::uint32_t kLinePulseEvent = 289;               // Win32\synchronize.ipp, CEvent::Pulse


constexpr std::int32_t kFirstCampaignMissions = 24;  // missions 0..23 and 48..71 have briefing audio
constexpr std::int32_t kSecondCampaignStart = 48;

void DestroyMapSelectMembers(CMapSelectDialog* dialog) {
    DestroyControl(dialog->player_list);
    DestroyText(dialog->saved_caption3);
    DestroyText(dialog->saved_text2);
    DestroyText(dialog->saved_caption2);
    DestroyText(dialog->saved_text1);
    DestroyText(dialog->saved_caption1);
    DestroyControl(dialog->saved_page);
    DestroyControl(dialog->seed_edit);
    DestroyText(dialog->seed_caption);
    DestroyControl(dialog->symmetry_dropdown);
    DestroyText(dialog->symmetry_caption);
    DestroyControl(dialog->detail_dropdown);
    DestroyText(dialog->detail_caption);
    DestroyControl(dialog->size_dropdown);
    DestroyText(dialog->size_caption);
    DestroyControl(dialog->random_page);
    DestroyControl(dialog->map_list);
    DestroyControl(dialog->ok_button);
    DestroyControl(dialog->cancel_button);
    DestroyControl(dialog->tab_saved);
    DestroyControl(dialog->tab_user);
    DestroyControl(dialog->tab_multi);
    DestroyControl(dialog->tab_single);
    DestroyComplete(dialog->tab_random);
}

void DestroyGameSetupMembers(CGameSetupDialog* dialog) {
    DestroyControl(dialog->ok_button);
    DestroyControl(dialog->cancel_button);
    DestroyControl(dialog->team_list);
    DestroyText(dialog->team_list_label);
    DestroyControl(dialog->computers_updown);
    DestroyText(dialog->computers_label);
    DestroyControl(dialog->humans_updown);
    DestroyText(dialog->per_team_label);
    DestroyControl(dialog->team_count_updown);
    DestroyText(dialog->team_count_label);
    DestroyText(dialog->players_label);
    DestroyControl(dialog->team_variant_dropdown);
    DestroyControl(dialog->team_setup_dropdown);
    DestroyText(dialog->setup_label);
    DestroyText(dialog->teams_label);
    DestroyControl(dialog->goods_objective_button);
    DestroyControl(dialog->amazons_button);
    DestroyControl(dialog->clan_button);
    DestroyControl(dialog->duel_button);
    DestroyControl(dialog->fixed_setup_button);
    DestroyControl(dialog->timeout_dropdown);
    DestroyText(dialog->timeout_label);
    DestroyControl(dialog->goods_dropdown);
    DestroyText(dialog->goods_label);
    DestroyText(dialog->map_name_text);
    DestroyText(dialog->map_name_label);
    DestroyText(dialog->map_folder_text);
    DestroyText(dialog->folder_label);
    DestroyButton(dialog->choose_map_button);
    dialog->map_label.Destroy();
    DestroyComplete(dialog->name_edit);
    dialog->name_label.Destroy();
    dialog->title.Destroy();
}

void DestroyGameLaunchMembers(CGameLaunchDialog* dialog) {
    EraseText(dialog->objective_text);
    EraseText(dialog->goods_text);
    EraseText(dialog->map_text);
    EraseText(dialog->status_text);
    DestroyControl(dialog->start_button);
    DestroyControl(dialog->warp_button);
    DestroyTextButton(dialog->cancel_button);
    DestroyButton(dialog->race_button4);
    DestroyButton(dialog->race_button3);
    DestroyButton(dialog->race_button2);
    DestroyButton(dialog->race_button1);
    DestroyButton(dialog->race_button0);
    DestroyControl(dialog->player_list);
}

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

// Purpose: Destroys the map selection dialog: its owned objects, texts,
// name lists and controls.
void __fastcall CMapSelectDialog_Destroy(ui::ElementThis<CMapSelectDialog>* self, void*) {
    auto* const dialog = ui::ObjectFromElement<CMapSelectDialog>(self);
    StoreOwnVtables(dialog, vtables::kCMapSelectDialog, vtables::kCMapSelectDialog_group, vtables::kCMapSelectDialog_element);
    DeleteOwned(dialog->map_file);
    DeleteOwned(dialog->map2654);
    EraseString(dialog->opened_name);
    EraseString(dialog->map_name);
    EraseString(dialog->directory);
    dialog->shown_names.vtable = vtables::kWCOrderedVectorBase_String;
    S3RE_CALL(kStringVectorDestroyA, watcom::StringVectorDestructor_44cf50)(&dialog->shown_names, nullptr);
    dialog->file_names.vtable = vtables::kWCValOrderedVector_String;
    S3RE_CALL(kStringVectorDestroyB, watcom::StringVectorDestructor_40a280)(&dialog->file_names, nullptr);
    DestroyMapSelectMembers(dialog);
    DestroyGroupControl(dialog);
}

// Purpose: Destroys the game setup dialog: its owned object, the team
// dictionary, texts and lists, then its controls.
void __fastcall CGameSetupDialog_Destroy(ui::ElementThis<CGameSetupDialog>* self, void*) {
    auto* const dialog = ui::ObjectFromElement<CGameSetupDialog>(self);
    StoreOwnVtables(dialog, vtables::kCGameSetupDialog, vtables::kCGameSetupDialog_group, vtables::kCGameSetupDialog_element);
    DeleteOwned(dialog->map_file);
    dialog->map_file = nullptr;
    // The dictionary of the map's own team setups and its value member.
    dialog->team_setups.vtable = vtables::kWCValSkipListDict_IntString;
    dialog->team_setups_value.Destroy();
    S3RE_CALL(kSkipListDestroy, watcom::SkipListDestructor_499290)(&dialog->team_setups, nullptr);
    EraseString(dialog->game_name);
    EraseString(dialog->map_name);
    EraseString(dialog->map_folder);
    for (watcom::PtrVector* const vector : {&dialog->computers_per_team, &dialog->humans_per_team}) {
        vector->vtable = vtables::kWCValOrderedVector_int;
        S3RE_CALL(kIntVectorDestroy, watcom::VectorDestructor_499630)(static_cast<s3re::watcom::VectorBase*>(vector), nullptr);
    }
    DestroyGameSetupMembers(dialog);
    DestroyGroupControl(dialog);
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

// Purpose: Destroys the multiplayer game launch dialog's texts, buttons and
// player list.
void __fastcall CGameLaunchDialog_Destroy(ui::ElementThis<CGameLaunchDialog>* self, void*) {
    auto* const dialog = ui::ObjectFromElement<CGameLaunchDialog>(self);
    DestroyGameLaunchMembers(dialog);
    DestroyGroupAndControl(dialog);
}

namespace {

// The VERIFY of the inlined CEvent::Pulse failed (see the header).
void ThrowPulseEventError() {
    msvc6::String message;  // its allocator byte: uninitialized in the original
    message.allocator = 0;
    message.Tidy(0);
    std::uint8_t allocators[2] = {};
    msvc6::String fromText;
    msvc6::String copy;
    const msvc6::String* const text = fromText.FromText(texts::kEmpty.c_str(), &allocators[0]);
    const msvc6::String* const whole = copy.FromSubstr(text, 0, 0xffffffffu, &allocators[1]);
    message.AssignSubstr(whole, 0, msvc6::detail::Npos());
    copy.Tidy(1);
    fromText.Tidy(1);
    const std::uint32_t error = g_importGetLastError.get()();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(),
                                                       kLinePulseEvent, error,
                                                       &message);
    EraseString(message);  // not reached: ThrowWin32Error throws
}

// Under the shared data's lock: a dialog closed before joining or hosting
// sends the net thread back to idle, then wakes it.
void ReleaseNetThread(CConnectionDialog* dialog) {
    framework::CLock lock{};  // Win32::CLock
    lock.Lock(dialog->shared->GetLock());
    __try {
        MenuSharedData& shared = *dialog->shared;
        if (shared.net_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected) &&
            shared.requested_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
            shared.requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
        }
        void* const handle = dialog->shared->net_to_event->handle;
        if (g_importPulseEvent.get()(handle) == 0) {
            ThrowPulseEventError();
        }
    } __finally {
        // ~CLock on the unwind, as the original's EH state 4 (the PulseEvent
        // failure's states 5..8 unwind through it).
        if (AbnormalTermination()) {
            lock.Unlock();
        }
    }
    lock.Unlock();
}

// The session list's destructor, inlined.
void DestroySessionList(watcom::VectorBase* list) {
    list->vtable = vtables::kWCBareVectorBase_CRunningSession;
    if (list->data != 0) {
        watcom::ErrorHook(list);
        auto* const sessions = static_cast<framework::CRunningSession*>(list->data);
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(list->filled); ++i) {
            sessions[i].name.Destroy();
        }
        msvc6::GameOperatorDelete(
            list->data);
    }
    list->vtable = vtables::kWCExcept;
}

}  // namespace

// Purpose: Destroys the network connection dialog: its sub-dialogs and
// owned objects, sends the net thread back to idle unless a game is being
// joined or hosted, then frees the session list and its controls.
void __fastcall CConnectionDialog_Destroy(ui::ElementThis<CConnectionDialog>* self, void*) {
    auto* const dialog = ui::ObjectFromElement<CConnectionDialog>(self);
    StoreOwnVtables(dialog, vtables::kCConnectionDialog, vtables::kCConnectionDialog_group, vtables::kCConnectionDialog_element);
    DeleteControl(dialog->address_edit);
    DeleteControl(dialog->name_edit);
    DeleteControl(dialog->provider_list);
    DeleteControl(dialog->search_button);
    DeleteControl(dialog->game_list);
    DeleteControl(dialog->player_list);
    DeleteControl(dialog->new_game_button);
    DeleteControl(dialog->join_button);
    DeleteControl(dialog->cancel_button);
    for (int k = 3; k >= 0; --k) {
        DeleteOwned(dialog->captions[k]);
    }
    DeleteOwned(dialog->address_label);
    DeleteOwned(dialog->status_text);
    ReleaseNetThread(dialog);
    DestroySessionList(&dialog->sessions);
    EraseText(dialog->title);
    dialog->background.CScreenElement::Destroy();
    DestroyGroupAndControl(dialog);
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
// Tests (game/ui/member_test_kit.h): `this` at kBigThis in a random buffer
// (the dialogs reach 0x3348 bytes below it), the vbptrs of the dialogs that
// restore their vtables and the owned objects pointing into it, every
// member destructor a recording stub. Compared: EAX, the calls, the whole
// buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kBigThis = 0x3500;
constexpr std::size_t kOwnedA = 0x3a00;  // owned objects (fake vtable)
constexpr std::size_t kOwnedB = 0x3a40;
constexpr std::size_t kOwnedC = 0x3a80;

// The dialog in the buffer (from offset 0) when its destructor gets
// kBigThis, and the offset of one of its members. (No pointers to members:
// those of a class with a virtual base read the vbtable.)
template <typename Dialog>
Dialog* InBuffer() {
    return ObjectFromElement(reinterpret_cast<ui::ElementThis<Dialog>*>(kBigThis));
}
template <typename T>
std::size_t Member(const T& member) {
    return reinterpret_cast<std::size_t>(&member);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    std::size_t slot = 0;
    for (const std::size_t part : {reinterpret_cast<std::size_t>(ElementPlace(static_cast<CMapSelectDialog*>(nullptr))),
                                   reinterpret_cast<std::size_t>(ElementPlace(static_cast<CGameSetupDialog*>(nullptr)))}) {
        kit::VbPtr(b, kBigThis - part + 4, static_cast<std::int32_t>(part) + 0x40, slot++);
    }
    for (const std::size_t object : {kOwnedA, kOwnedB, kOwnedC}) {
        kit::FakeObject(b, object);
    }
    const auto maybe = [&](std::size_t at, std::size_t target) {
        if (r.Chance(1, 4)) {
            kit::Put(b, at, 0);
        } else {
            kit::Link(b, at, target);
        }
    };
    maybe(Member(InBuffer<CMapSelectDialog>()->map_file), kOwnedA);
    maybe(Member(InBuffer<CMapSelectDialog>()->map2654), kOwnedB);
    maybe(Member(InBuffer<CGameSetupDialog>()->map_file), kOwnedC);
}

// ~CConnectionDialog: the element part at kBigThis, the object at - 0x224;
// the owned dialogs (vbptr at +4) at 0x3600 + 0x40 k, the owned objects at
// 0x3880 + 0x10 k, each set or 0; the shared data at kShared (net state
// and request 0..6, the event at kEvent with a random handle); the session
// list's block at kSessions (or none) with -1..4 sessions; PulseEvent
// fails in a third of the cases (its IAT slot patched, as GetLastError's).
constexpr std::size_t kShared = 0x3900;
constexpr std::size_t kEvent = 0x3940;
constexpr std::size_t kSessions = 0x100;
constexpr std::uint32_t kPulseId = 0xa1550d4u;
constexpr std::uint32_t kLastErrorId = 0xa1550e8u;
int g_pulseResult = 1;

int __stdcall FakePulseEvent(void* handle) {
    const std::uint32_t raw = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle));
    kit::Record(kPulseId, 0, &raw, 1);
    return g_pulseResult;
}
std::uint32_t __stdcall FakeGetLastError() {
    return kit::Record(kLastErrorId, 0, nullptr, 0);
}

void SetupConnection(test::Rng& r, std::uint8_t* b) {
    kit::VbPtr(b, reinterpret_cast<std::size_t>(ObjectFromElement(reinterpret_cast<ui::ElementThis<CConnectionDialog>*>(kBigThis))) + 4, 0x224 + 0x40, 0);
    const auto maybe = [&](std::size_t at, std::size_t target) {
        if (r.Chance(1, 4)) {
            kit::Put(b, at, 0);
        } else {
            kit::Link(b, at, target);
        }
    };
    std::size_t k = 0;
    const auto control = [&](std::size_t member) {
        const std::size_t at = 0x3600 + 0x40 * k;
        kit::VbPtr(b, at + 4, 0x20, 1 + k);
        maybe(member, at);
        ++k;
    };
    using D = CConnectionDialog;
    control(Member(InBuffer<D>()->address_edit));
    control(Member(InBuffer<D>()->name_edit));
    control(Member(InBuffer<D>()->provider_list));
    control(Member(InBuffer<D>()->search_button));
    control(Member(InBuffer<D>()->game_list));
    control(Member(InBuffer<D>()->player_list));
    control(Member(InBuffer<D>()->new_game_button));
    control(Member(InBuffer<D>()->join_button));
    control(Member(InBuffer<D>()->cancel_button));
    k = 0;
    const std::size_t captions = Member(InBuffer<D>()->captions);
    for (const std::size_t member : {captions + 12, captions + 8, captions + 4, captions,
                                     Member(InBuffer<D>()->address_label), Member(InBuffer<D>()->status_text)}) {
        const std::size_t object = 0x3880 + 0x10 * k++;
        kit::FakeObject(b, object);
        maybe(member, object);
    }
    kit::Link(b, Member(InBuffer<D>()->shared), kShared);
    kit::Link(b, kShared, kEvent);
    kit::Put(b, kShared + 8, r.Below(7));
    kit::Put(b, kShared + 0xc, r.Below(7));
    const std::size_t list = Member(InBuffer<D>()->sessions);
    maybe(list + 8, kSessions);
    kit::Put(b, list + 0x10, static_cast<std::uint32_t>(r.Range(-1, 4)));
    g_pulseResult = r.Chance(1, 3) ? 0 : 1;
}

struct Functions {
    Member0 connection = test::AnyFunction(&CConnectionDialog_Destroy);
    Member0 mapSelect = test::AnyFunction(&CMapSelectDialog_Destroy);
    Member0 gameSetup = test::AnyFunction(&CGameSetupDialog_Destroy);
    Member0 gameLaunch = test::AnyFunction(&CGameLaunchDialog_Destroy);
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    kit::Stubs stubs;
    stubs.This<kScreenGroupDestroy, 0>()
        .This<kControlDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .This<kElementDestroy, 0>()
        .This<kListViewDestroy, 0>()
        .This<kListBoxDestroy, 0>()
        .This<kEditControlDestroy, 0>()
        .This<kDropdownDestroy, 0>()
        .This<kUpDownDestroy, 0>()
        .This<kTextButtonDestroy, 0>()
        .This<kStaticTextDestroy, 0>()
        .This<kScrollBarDestroy, 0>()
        .This<kGroupControlDestroy, 0>()
        .This<kTextButtonVbase, 0>()
        .This<kButtonVbase, 0>()
        .This<kEditControlVbase, 0>()
        .This<kStringTidy, 1>()
        .This<kStringErase, 2>()
        .This<kStringDestroy, 0>()
        .This<kStringVectorDestroyA, 0>()
        .This<kStringVectorDestroyB, 0>()
        .This<kSkipListDestroy, 0>()
        .This<kIntVectorDestroy, 0>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .ThisOut<kStringFromText, 2>()
        .ThisOut<kStringFromSubstr, 4>()
        .This<kStringAssignSubstr, 3>()
        .FastOut<kThrowWin32Error, 3>()
        .This<kContainerHook, 0>()
        .Cdecl<kOperatorDelete, 1>();
    const auto pair = [&](const char* name, Member0 original, Member0 ours) {
        kit::Compare(
            ctx, name, cases, Setup,
            [&](std::uintptr_t base, test::Rng&) { return original(base + kBigThis, nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return ours(base + kBigThis, nullptr); });
    };
    {
        const std::uint32_t pulse = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&FakePulseEvent));
        const std::uint32_t lastError =
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&FakeGetLastError));
        test::PatchBytes(g_importPulseEvent.address(), &pulse, 4);
        test::PatchBytes(g_importGetLastError.address(), &lastError, 4);
        kit::Compare(
            ctx, "~CConnectionDialog", cases, SetupConnection,
            [&](std::uintptr_t base, test::Rng&) { return Original_CConnectionDialog_Destroy(reinterpret_cast<ui::ElementThis<CConnectionDialog>*>(base + kBigThis), nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return f.connection(base + kBigThis, nullptr); });
        test::UnpatchBytes(g_importGetLastError.address());
        test::UnpatchBytes(g_importPulseEvent.address());
    }
    pair("~CMapSelectDialog", test::AnyFunction(Original_CMapSelectDialog_Destroy), f.mapSelect);
    pair("~CGameSetupDialog", test::AnyFunction(Original_CGameSetupDialog_Destroy), f.gameSetup);
    pair("~CGameLaunchDialog", test::AnyFunction(Original_CGameLaunchDialog_Destroy), f.gameLaunch);
}

// The destructors of the dialogs that are real C++ classes: each dialog
// built for real, its members' texts and tooltips made up
// (built_dialog_test_kit.h).
struct BuiltDialogs {
    decltype(&CCampaignDialog_Destroy) campaign = &CCampaignDialog_Destroy;
    decltype(&CMainMenu_Destroy) mainMenu = &CMainMenu_Destroy;
    decltype(&CNationSelectDialog_Destroy) nationSelect = &CNationSelectDialog_Destroy;
};

// What the constructors call besides the controls' callees.
msvc6::String* __fastcall NoPathStub(void*, void*, msvc6::String* out, std::uint32_t, std::uint32_t) {
    *out = msvc6::String{};
    return out;
}

void CompareBuilt(test::Context& ctx, const BuiltDialogs& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kStopBriefingAudio, 0>()
        .This<0x00414030, 0>()    // GetMemberByte189
        .This<0x004120a0, 0>()    // GameConfig::Dword28
        .This<0x00413bc0, 0>()    // GameConfig::HasMissionCD
        .This<0x00413bd0, 0>()    // GameConfig::HasAmazons
        .This<0x00413be0, 0>()    // GameConfig::GfxGroup61
        .This<0x00414020, 0>()    // GameConfig::Byte15A
        .This<0x00413bf0, 1>()    // GameConfig::CampaignMissionCD
        .This<0x00413f20, 2>();   // GameConfig::SetCampaignId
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
std::uint32_t __fastcall WrongConnection(ui::ElementThis<CConnectionDialog>* self, void* edx) {
    // Always back to idle.
    ObjectFromElement<CConnectionDialog>(self)->shared->requested_state =
        static_cast<std::int32_t>(MenuNetState::kIdle);
    CConnectionDialog_Destroy(self, edx);
    return 0;
}
std::uint32_t __fastcall WrongMapSelect(ui::ElementThis<CMapSelectDialog>* self, void* edx) {
    ObjectFromElement<CMapSelectDialog>(self)->map2654 = nullptr;  // the second object leaked
    CMapSelectDialog_Destroy(self, edx);
    return 0;
}
std::uint32_t __fastcall WrongGameSetup(ui::ElementThis<CGameSetupDialog>* self, void* edx) {
    CGameSetupDialog_Destroy(self, edx);
    const std::uint32_t result = 0;
    // A wrong vtable left behind.
    ObjectFromElement<CGameSetupDialog>(self)->computers_per_team.vtable = vtables::kWCValSkipListDict_IntString;
    return result;
}
std::uint32_t __fastcall WrongGameLaunch(ui::ElementThis<CGameLaunchDialog>* self, void* edx) {
    DestroyText(ObjectFromElement<CGameLaunchDialog>(self)->objective_text);  // destroyed twice
    CGameLaunchDialog_Destroy(self, edx);
    return 0;
}

}  // namespace

S3RE_TEST(MenuDialogDestructorsLarge_MatchOriginal) {
    CompareAll(ctx, Functions{}, 100);
    CompareBuilt(ctx, BuiltDialogs{}, 200);
}

S3RE_TEST(MenuDialogDestructorsLarge_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 7; ++k) {
        Functions wrong;
        BuiltDialogs wrongBuilt;
        switch (k) {
        case 0: wrong.connection = test::AnyFunction(&WrongConnection); break;
        case 1: wrong.mapSelect = test::AnyFunction(&WrongMapSelect); break;
        case 2: wrong.gameSetup = test::AnyFunction(&WrongGameSetup); break;
        case 3: wrong.gameLaunch = test::AnyFunction(&WrongGameLaunch); break;
        case 4: wrongBuilt.campaign = &WrongCampaign; break;
        case 5: wrongBuilt.mainMenu = &WrongMainMenu; break;
        default: wrongBuilt.nationSelect = &WrongNationSelect; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        if (k < 4) {
            CompareAll(probe, wrong, 50);
        } else {
            CompareBuilt(probe, wrongBuilt, 50);
        }
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong version %d not detected", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
