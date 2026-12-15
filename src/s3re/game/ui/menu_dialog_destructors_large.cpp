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
//   (kMainMenuMembers), then the inlined group control at 0x8b4.
// Menus::priv::CNationSelectDialog::~CNationSelectDialog (0x0049ad10): the
//   controls (kNationSelectMembers), ~CGroupControl on 0xb28.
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

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_499630(VectorBase* self, void*);
// watcom/skiplist_dicts.cpp
std::uint32_t __fastcall SkipListDestructor_499290(std::uint32_t self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(VectorBase* self, void*);
std::uint32_t __fastcall StringVectorDestructor_44cf50(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/briefing_audio.cpp
void __cdecl Menus_StopBriefingAudio();
// ui/controls.cpp
std::uint32_t __fastcall CButton_Destroy(std::uintptr_t self, void*);
void __fastcall CControl_Destroy(std::uintptr_t self, void*);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
// ui/ui_control_destructors.cpp
std::uint32_t __fastcall CGroupControl_Destroy(std::uintptr_t self, void*);
std::uint32_t __fastcall CVScrollBar_Destroy(std::uintptr_t self, void*);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_Destroy(std::uintptr_t self, void*);

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using DeleteFn = void(__cdecl*)(std::uint32_t block);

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

constexpr std::uintptr_t kGroupControlSize = 0xb8;  // CControl (0x3c) + CScreenGroup (0x80) before the element
constexpr std::uintptr_t kGroupPartOffset = 0x38;   // the dialog's CScreenGroup part, from its object
constexpr int kDeletingSlot = 0;
constexpr std::uintptr_t kSkipListString = 0x7c;    // the dictionary's String member

// CCampaignDialog's fields (this - X).
constexpr std::uintptr_t kCampaignMission = 0xa24;
constexpr std::uintptr_t kCampaignAudio = 0xa2c;
constexpr std::int32_t kFirstCampaignMissions = 24;  // missions 0..23 and 48..71 have briefing audio
constexpr std::int32_t kSecondCampaignStart = 48;

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
template <typename F>
std::uint32_t Call2(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Member2>(function)(self, nullptr, a, b);
}

std::uint32_t& Dword(std::uintptr_t address) {
    return *reinterpret_cast<std::uint32_t*>(address);
}

std::int32_t Displacement(std::uintptr_t vbptr) {
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Dword(vbptr)))[1];
}

// The dialog's vtables restored (the object at this - partOffset).
void RestoreVtables(std::uintptr_t self, std::uintptr_t partOffset, std::uint32_t dialog, std::uint32_t group,
                    std::uint32_t element) {
    const std::uintptr_t object = self - partOffset;
    Dword(object) = dialog;
    Dword(object + kGroupPartOffset) = group;
    Dword(object + 4 + Displacement(object + 4)) = element;
    const std::int32_t displacement = Displacement(object + 4);
    Dword(object + displacement) = static_cast<std::uint32_t>(displacement + 4 - static_cast<std::int32_t>(partOffset));
}

// The inlined CGroupControl part's destructors.
std::uint32_t DestroyGroupControl(std::uintptr_t part) {
    Call0(S3RE_CALL(kScreenGroupDestroy, CScreenGroup_Destroy), part - kGroupControlSize != 0 ? part : 0x80);
    return Call0(S3RE_CALL(kControlDestroy, CControl_Destroy), part - 0x7c);
}

// An owned object deleted through its own vtable (slot 0 with 1), when set.
void DeleteOwned(std::uint32_t object) {
    if (object != 0) {
        const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(Dword(object)));
        reinterpret_cast<Member1>(vtable[kDeletingSlot])(object, nullptr, 1);
    }
}

// Deletes a dialog through its element (vbptr at +4), when set.
void DeleteThroughElement(std::uint32_t dialog) {
    if (dialog != 0) {
        const std::uintptr_t element = dialog + 4 + Displacement(dialog + 4);
        const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(Dword(element)));
        reinterpret_cast<Member1>(vtable[kDeletingSlot])(element, nullptr, 1);
    }
}

// A string's erase(0, npos) and _Tidy(1), both called.
void EraseString(std::uintptr_t address) {
    Call2(S3RE_CALL(kStringErase, msvc6::String_Erase), address, 0, msvc6::detail::Npos());
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), address, 1);
}

// The member kinds of the header comment, as a table per dialog.
enum class Kind : std::uint8_t {
    StaticText,        // ~string on +0x28, the element
    ErasedStaticText,  // the string at +0x28 erased, the element
    TextButton,        // ~string on -0x18, ~CButton on -0x24, the element
    ErasedTextButton,  // the string at -0x18 erased, ~CButton on -0x24, the element
    ButtonBelow,       // ~CButton on -0x10, the element
    ButtonAt,          // ~CButton and ~CScreenElement on the element
    Control,           // the given destructor and ~CScreenElement on the element
    TextView,          // erased string -0x24, scroll bar -0x80, ~CGroupControl -0x37c, the element
    Only,              // the given destructor only
};

struct Member {
    Kind kind;
    std::uintptr_t offset;  // the element at this - offset
    std::uintptr_t destructor;
};

void DestroyMember(std::uintptr_t self, const Member& m) {
    const std::uintptr_t element = self - m.offset;
    switch (m.kind) {
        case Kind::StaticText:
            Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), element + 0x28);
            break;
        case Kind::ErasedStaticText:
            EraseString(element + 0x28);
            break;
        case Kind::TextButton:
            Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), element - 0x18);
            Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - 0x24);
            break;
        case Kind::ErasedTextButton:
            EraseString(element - 0x18);
            Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - 0x24);
            break;
        case Kind::ButtonBelow:
            Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - 0x10);
            break;
        case Kind::ButtonAt:
            Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element);
            break;
        case Kind::Control:
            Call0(m.destructor, element);
            break;
        case Kind::TextView:
            EraseString(element - 0x24);
            Call0(S3RE_CALL(kScrollBarDestroy, CVScrollBar_Destroy), element - 0x80);
            Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element - 0x80);
            Call0(S3RE_CALL(kGroupControlDestroy, CGroupControl_Destroy), element - 0x37c);
            break;
        case Kind::Only:
            Call0(m.destructor, element);
            return;
    }
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element);
}

template <std::size_t N>
void DestroyMembers(std::uintptr_t self, const Member (&members)[N]) {
    for (const Member& m : members) {
        DestroyMember(self, m);
    }
}

constexpr Member Static(std::uintptr_t offset) { return {Kind::StaticText, offset, 0}; }
constexpr Member ErasedStatic(std::uintptr_t offset) { return {Kind::ErasedStaticText, offset, 0}; }
constexpr Member TextButton(std::uintptr_t offset) { return {Kind::TextButton, offset, 0}; }
constexpr Member ErasedTextButton(std::uintptr_t offset) { return {Kind::ErasedTextButton, offset, 0}; }
constexpr Member ButtonBelow(std::uintptr_t offset) { return {Kind::ButtonBelow, offset, 0}; }
constexpr Member ButtonAt(std::uintptr_t offset) { return {Kind::ButtonAt, offset, 0}; }
constexpr Member Control(std::uintptr_t offset, std::uintptr_t destructor) { return {Kind::Control, offset, destructor}; }
constexpr Member TextView(std::uintptr_t offset) { return {Kind::TextView, offset, 0}; }
constexpr Member Only(std::uintptr_t offset, std::uintptr_t destructor) { return {Kind::Only, offset, destructor}; }

// ~CMapSelectDialog 0x48180a..0x481ab3, after the vectors.
S3RE_CODE_CONSTANT Member kMapSelectMembers[] = {
    Control(0x140, kListBoxDestroy),
    Static(0x5cc), Static(0x610), Static(0x654), Static(0x698), Static(0x6dc),
    Control(0x6fc, kScreenGroupDestroy),
    Control(0x79c, kEditControlDestroy),
    Static(0x850), Control(0x870, kDropdownDestroy),
    Static(0xf20), Control(0xf40, kDropdownDestroy),
    Static(0x15f0), Control(0x1610, kDropdownDestroy),
    Static(0x1cc0), Control(0x1ce0, kScreenGroupDestroy),
    Control(0x1d80, kListBoxDestroy),
    Control(0x21e8, kTextButtonDestroy), Control(0x227c, kTextButtonDestroy), Control(0x2310, kTextButtonDestroy),
    Control(0x23a4, kTextButtonDestroy), Control(0x2438, kTextButtonDestroy), Control(0x24cc, kTextButtonDestroy),
    Only(0x25d4, kTextButtonVbase),
};

// ~CGameSetupDialog 0x486a5c..0x486e7c, after the containers.
S3RE_CODE_CONSTANT Member kGameSetupMembers[] = {
    Control(0x218, kTextButtonDestroy), Control(0x2ac, kTextButtonDestroy),
    Control(0x340, kListViewDestroy),
    Static(0x920), Control(0x940, kUpDownDestroy),
    Static(0xba8), Control(0xbc8, kUpDownDestroy),
    Static(0xe30), Control(0xe50, kUpDownDestroy),
    Static(0x10bc), Static(0x1100),
    Control(0x1120, kDropdownDestroy), Control(0x17b0, kDropdownDestroy),
    Static(0x1e60), Static(0x1ea4),
    Control(0x1ec4, kTextButtonDestroy), Control(0x1f58, kTextButtonDestroy), Control(0x1fec, kTextButtonDestroy),
    Control(0x2080, kTextButtonDestroy), Control(0x2114, kTextButtonDestroy),
    Control(0x21a8, kDropdownDestroy),
    Static(0x2858), Control(0x2878, kDropdownDestroy),
    Static(0x2f2c), Static(0x2f70), Static(0x2fb4), Static(0x2ff8), Static(0x303c),
    ButtonBelow(0x305c),
    Only(0x3100, kStaticTextDestroy), Only(0x3190, kEditControlVbase),
    Only(0x31d4, kStaticTextDestroy), Only(0x3218, kStaticTextDestroy),
};

// ~CMainMenu 0x49a7f0..0x49a9ea.
S3RE_CODE_CONSTANT Member kMainMenuMembers[] = {
    ErasedStatic(0x120),
    TextButton(0x140), TextButton(0x1d4),
    Control(0x268, kTextButtonDestroy), Control(0x2fc, kTextButtonDestroy),
    TextButton(0x390),
    Control(0x424, kTextButtonDestroy), Control(0x4b8, kTextButtonDestroy), Control(0x54c, kTextButtonDestroy),
    TextButton(0x5e0),
    Control(0x674, kTextButtonDestroy), Control(0x708, kTextButtonDestroy), Control(0x79c, kTextButtonDestroy),
    TextButton(0x830),
};

// ~CNationSelectDialog 0x49ad2a..0x49af1b.
S3RE_CODE_CONSTANT Member kNationSelectMembers[] = {
    ButtonAt(0x24),
    Static(0xb8), Static(0xfc), Static(0x140),
    ButtonAt(0x160), ButtonAt(0x1d0),
    Static(0x264), Static(0x2a8),
    ButtonAt(0x2c8), ButtonAt(0x338), ButtonAt(0x3a8),
    Static(0x43c), Static(0x480), Static(0x4c4), Static(0x508), Static(0x54c), Static(0x590),
    ButtonBelow(0x5b0), ButtonBelow(0x630), ButtonBelow(0x6b0), ButtonBelow(0x730), ButtonBelow(0x7b0),
    Only(0x8a4, kTextButtonVbase), Only(0x938, kTextButtonVbase), Only(0x9cc, kTextButtonVbase),
    Only(0xa3c, kButtonVbase), Only(0xaac, kButtonVbase), Only(0xb1c, kButtonVbase),
};

// ~CGameLaunchDialog 0x49bd00..0x49bf00.
S3RE_CODE_CONSTANT Member kGameLaunchMembers[] = {
    ErasedStatic(0x168), ErasedStatic(0x1ac), ErasedStatic(0x1f0), ErasedStatic(0x234),
    Control(0x254, kTextButtonDestroy), Control(0x2e8, kTextButtonDestroy),
    TextButton(0x37c),
    ButtonBelow(0x410), ButtonBelow(0x490), ButtonBelow(0x510), ButtonBelow(0x590), ButtonBelow(0x610),
    Control(0x690, kListViewDestroy),
};

}  // namespace

// Purpose: Destroys the campaign selection dialog: stops the briefing's
// audio, then its buttons and text views.
std::uint32_t __fastcall CampaignDialog_Destroy(std::uintptr_t self, void*) {
    RestoreVtables(self, 0xaec, vtables::kCCampaignDialog, vtables::kCCampaignDialog_group,
                   vtables::kCCampaignDialog_element);
    const auto mission = [&] { return static_cast<std::int32_t>(Dword(self - kCampaignMission)); };
    if (mission() >= 0 && mission() < kFirstCampaignMissions) {
        Call0(S3RE_CALL(kStopBriefingAudio, Menus_StopBriefingAudio), Dword(self - kCampaignAudio));
    }
    if (mission() >= kSecondCampaignStart && mission() < kSecondCampaignStart + kFirstCampaignMissions) {
        Call0(S3RE_CALL(kStopBriefingAudio, Menus_StopBriefingAudio), Dword(self - kCampaignAudio));
    }
    S3RE_CODE_CONSTANT Member members[] = {
        ErasedTextButton(0x40), ErasedTextButton(0xd4), Only(0x170, kElementDestroy), TextView(0x190), TextView(0x5e8),
    };
    DestroyMembers(self, members);
    return DestroyGroupControl(self - 0xa34);
}

// Purpose: Destroys the map selection dialog: its owned objects, texts,
// name lists and controls.
std::uint32_t __fastcall MapSelectDialog_Destroy(std::uintptr_t self, void*) {
    RestoreVtables(self, 0x269c, vtables::kCMapSelectDialog, vtables::kCMapSelectDialog_group,
                   vtables::kCMapSelectDialog_element);
    DeleteOwned(Dword(self - 0x4c));
    DeleteOwned(Dword(self - 0x48));
    EraseString(self - 0x5c);
    EraseString(self - 0x70);
    EraseString(self - 0x80);
    Dword(self - 0x104) = vtables::kWCOrderedVectorBase_String;
    Call0(S3RE_CALL(kStringVectorDestroyA, watcom::StringVectorDestructor_44cf50), self - 0x104);
    Dword(self - 0x120) = vtables::kWCValOrderedVector_String;
    Call0(S3RE_CALL(kStringVectorDestroyB, watcom::StringVectorDestructor_40a280), self - 0x120);
    DestroyMembers(self, kMapSelectMembers);
    return Call0(S3RE_CALL(kGroupControlDestroy, CGroupControl_Destroy), self - 0x25e4);
}

// Purpose: Destroys the game setup dialog: its owned object, the team
// dictionary, texts and lists, then its controls.
std::uint32_t __fastcall GameSetupDialog_Destroy(std::uintptr_t self, void*) {
    RestoreVtables(self, 0x32e4, vtables::kCGameSetupDialog, vtables::kCGameSetupDialog_group,
                   vtables::kCGameSetupDialog_element);
    DeleteOwned(Dword(self - 0x134));
    Dword(self - 0x134) = 0;
    const std::uintptr_t dictionary = self - 0x90;
    Dword(dictionary) = vtables::kWCValSkipListDict_IntString;
    Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), dictionary + kSkipListString);
    Call0(S3RE_CALL(kSkipListDestroy, watcom::SkipListDestructor_499290), dictionary);
    EraseString(self - 0xa4);
    EraseString(self - 0xb4);
    EraseString(self - 0xc4);
    for (const std::uintptr_t vector : {self - 0xe0, self - 0xfc}) {
        Dword(vector) = vtables::kWCValOrderedVector_int;
        Call0(S3RE_CALL(kIntVectorDestroy, watcom::VectorDestructor_499630), vector);
    }
    DestroyMembers(self, kGameSetupMembers);
    return Call0(S3RE_CALL(kGroupControlDestroy, CGroupControl_Destroy), self - 0x322c);
}

// Purpose: Destroys the main menu's buttons and texts.
std::uint32_t __fastcall MainMenu_Destroy(std::uintptr_t self, void*) {
    DestroyMembers(self, kMainMenuMembers);
    return DestroyGroupControl(self - 0x8b4);
}

// Purpose: Destroys the nation (race) selection dialog's buttons and texts.
std::uint32_t __fastcall NationSelectDialog_Destroy(std::uintptr_t self, void*) {
    DestroyMembers(self, kNationSelectMembers);
    return Call0(S3RE_CALL(kGroupControlDestroy, CGroupControl_Destroy), self - 0xb28);
}

// Purpose: Destroys the multiplayer game launch dialog's texts, buttons and
// player list.
std::uint32_t __fastcall GameLaunchDialog_Destroy(std::uintptr_t self, void*) {
    DestroyMembers(self, kGameLaunchMembers);
    return DestroyGroupControl(self - 0xc44);
}

namespace {

// CConnectionDialog's owned dialogs (deleted through their elements) and
// objects, in the original's order (this - X).
constexpr std::uintptr_t kConnectionDialogs[] = {0xd0, 0xd4, 0xe0, 0xf0, 0xdc, 0xd8, 0xec, 0xe8, 0xe4};
constexpr std::uintptr_t kConnectionObjects[] = {0xc0, 0xc4, 0xc8, 0xcc, 0xbc, 0xb8};
constexpr std::uintptr_t kConnectionShared = 0x164;  // CMenuSharedData*
constexpr std::uintptr_t kConnectionSessions = 0x24;  // WCBareVectorBase<CRunningSession>
constexpr std::uint32_t kSessionSize = 0x60;
constexpr std::uint32_t kSessionName = 0x50;  // the session's string

MenuSharedData& SharedOf(std::uintptr_t self) {
    return *reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Dword(self - kConnectionShared)));
}

// The VERIFY of the inlined CEvent::Pulse failed (see the header).
void ThrowPulseEventError() {
    msvc6::String message;  // its allocator byte: uninitialized in the original
    message.allocator = 0;
    const auto self = [](const void* p) { return reinterpret_cast<std::uintptr_t>(p); };
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), self(&message), 0);
    std::uint8_t allocators[2] = {};
    msvc6::String fromText;
    msvc6::String copy;
    const std::uint32_t text = reinterpret_cast<std::uint32_t>(S3RE_CALL(kStringFromText, msvc6::String_FromText)(
        reinterpret_cast<msvc6::String*>(self(&fromText)), nullptr,
        reinterpret_cast<const char*>(static_cast<std::uint32_t>(texts::kEmpty.address())),
        reinterpret_cast<const std::uint8_t*>(static_cast<std::uint32_t>(self(&allocators[0])))));
    const std::uint32_t whole = reinterpret_cast<std::uint32_t>(S3RE_CALL(kStringFromSubstr, msvc6::String_FromSubstr)(
        reinterpret_cast<msvc6::String*>(self(&copy)), nullptr, reinterpret_cast<const msvc6::String*>(text), 0,
        0xffffffffu, reinterpret_cast<const std::uint8_t*>(static_cast<std::uint32_t>(self(&allocators[1])))));
    S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(reinterpret_cast<msvc6::String*>(self(&message)),
                                                               nullptr, reinterpret_cast<const msvc6::String*>(whole),
                                                               0, msvc6::detail::Npos());
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), self(&copy), 1);
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), self(&fromText), 1);
    const std::uint32_t error = g_importGetLastError.get()();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(),
                                                       kLinePulseEvent, error,
                                                       reinterpret_cast<const msvc6::String*>(&message));
    EraseString(self(&message));  // not reached: ThrowWin32Error throws
}

// Under the shared data's lock: a dialog closed before joining or hosting
// sends the net thread back to idle, then wakes it.
void ReleaseNetThread(std::uintptr_t self) {
    std::uint32_t lock[2] = {};  // Win32::CLock
    const std::uint32_t mutex = Call0(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Dword(self - kConnectionShared));
    Call1(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), reinterpret_cast<std::uintptr_t>(lock), mutex);
    __try {
        MenuSharedData& shared = SharedOf(self);
        if (shared.net_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected) &&
            shared.requested_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
            shared.requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
        }
        const std::uint32_t event = SharedOf(self).net_to_event;
        void* const handle = reinterpret_cast<void*>(static_cast<std::uintptr_t>(Dword(event + 8)));
        if (g_importPulseEvent.get()(handle) == 0) {
            ThrowPulseEventError();
        }
    } __finally {
        // ~CLock on the unwind, as the original's EH state 4 (the PulseEvent
        // failure's states 5..8 unwind through it).
        if (AbnormalTermination()) {
            Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), reinterpret_cast<std::uintptr_t>(lock));
        }
    }
    Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), reinterpret_cast<std::uintptr_t>(lock));
}

// The session list's destructor, inlined.
void DestroySessionList(std::uintptr_t list) {
    Dword(list) = vtables::kWCBareVectorBase_CRunningSession;
    if (Dword(list + 8) != 0) {
        Call0(S3RE_CALL(kContainerHook, NoOp), list);
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(Dword(list + 0x10)); ++i) {
            Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy),
                  Dword(list + 8) + static_cast<std::uint32_t>(i) * kSessionSize + kSessionName);
        }
        S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(Dword(list + 8));
    }
    Dword(list) = vtables::kWCExcept;
}

}  // namespace

// Purpose: Destroys the network connection dialog: its sub-dialogs and
// owned objects, sends the net thread back to idle unless a game is being
// joined or hosted, then frees the session list and its controls.
std::uint32_t __fastcall ConnectionDialog_Destroy(std::uintptr_t self, void*) {
    RestoreVtables(self, 0x224, vtables::kCConnectionDialog, vtables::kCConnectionDialog_group,
                   vtables::kCConnectionDialog_element);
    for (const std::uintptr_t offset : kConnectionDialogs) {
        DeleteThroughElement(Dword(self - offset));
    }
    for (const std::uintptr_t offset : kConnectionObjects) {
        DeleteOwned(Dword(self - offset));
    }
    ReleaseNetThread(self);
    DestroySessionList(self - kConnectionSessions);
    S3RE_CODE_CONSTANT Member members[] = {ErasedStatic(0x134), Only(0x158, kElementDestroy)};
    DestroyMembers(self, members);
    return DestroyGroupControl(self - 0x16c);
}

S3RE_HOOK(0x0047d7a0, ConnectionDialog_Destroy, Member0, Original_ConnectionDialog_Destroy, ConnectionDialog_Destroy);
S3RE_HOOK(0x004797e0, CampaignDialog_Destroy, Member0, Original_CampaignDialog_Destroy, CampaignDialog_Destroy);
S3RE_HOOK(0x004816f0, MapSelectDialog_Destroy, Member0, Original_MapSelectDialog_Destroy, MapSelectDialog_Destroy);
S3RE_HOOK(0x00486950, GameSetupDialog_Destroy, Member0, Original_GameSetupDialog_Destroy, GameSetupDialog_Destroy);
S3RE_HOOK(0x0049a7e0, MainMenu_Destroy, Member0, Original_MainMenu_Destroy, MainMenu_Destroy);
S3RE_HOOK(0x0049ad10, NationSelectDialog_Destroy, Member0, Original_NationSelectDialog_Destroy,
          NationSelectDialog_Destroy);
S3RE_HOOK(0x0049bcf0, GameLaunchDialog_Destroy, Member0, Original_GameLaunchDialog_Destroy,
          GameLaunchDialog_Destroy);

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

void Setup(test::Rng& r, std::uint8_t* b) {
    std::size_t slot = 0;
    for (const std::size_t part : {std::size_t{0xaec}, std::size_t{0x269c}, std::size_t{0x32e4}}) {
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
    maybe(kBigThis - 0x4c, kOwnedA);
    maybe(kBigThis - 0x48, kOwnedB);
    maybe(kBigThis - 0x134, kOwnedC);
    // The campaign's mission: around both audio ranges' edges.
    static constexpr std::int32_t kMissions[] = {-1, 0, 5, 23, 24, 30, 47, 48, 60, 71, 72, 100};
    kit::Put(b, kBigThis - kCampaignMission, static_cast<std::uint32_t>(kMissions[r.Below(12)]));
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
    kit::VbPtr(b, kBigThis - 0x224 + 4, 0x224 + 0x40, 0);
    const auto maybe = [&](std::size_t at, std::size_t target) {
        if (r.Chance(1, 4)) {
            kit::Put(b, at, 0);
        } else {
            kit::Link(b, at, target);
        }
    };
    std::size_t k = 0;
    for (const std::uintptr_t offset : kConnectionDialogs) {
        const std::size_t dialog = 0x3600 + 0x40 * k;
        kit::VbPtr(b, dialog + 4, 0x20, 1 + k);
        maybe(kBigThis - offset, dialog);
        ++k;
    }
    k = 0;
    for (const std::uintptr_t offset : kConnectionObjects) {
        const std::size_t object = 0x3880 + 0x10 * k++;
        kit::FakeObject(b, object);
        maybe(kBigThis - offset, object);
    }
    kit::Link(b, kBigThis - kConnectionShared, kShared);
    kit::Link(b, kShared, kEvent);
    kit::Put(b, kShared + 8, r.Below(7));
    kit::Put(b, kShared + 0xc, r.Below(7));
    const std::size_t list = kBigThis - kConnectionSessions;
    maybe(list + 8, kSessions);
    kit::Put(b, list + 0x10, static_cast<std::uint32_t>(r.Range(-1, 4)));
    g_pulseResult = r.Chance(1, 3) ? 0 : 1;
}

struct Functions {
    Member0 connection = &ConnectionDialog_Destroy;
    Member0 campaign = &CampaignDialog_Destroy;
    Member0 mapSelect = &MapSelectDialog_Destroy;
    Member0 gameSetup = &GameSetupDialog_Destroy;
    Member0 mainMenu = &MainMenu_Destroy;
    Member0 nationSelect = &NationSelectDialog_Destroy;
    Member0 gameLaunch = &GameLaunchDialog_Destroy;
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
        .This<kStopBriefingAudio, 0>()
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
            [&](std::uintptr_t base, test::Rng&) { return Original_ConnectionDialog_Destroy(base + kBigThis, nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return f.connection(base + kBigThis, nullptr); });
        test::UnpatchBytes(g_importGetLastError.address());
        test::UnpatchBytes(g_importPulseEvent.address());
    }
    pair("~CCampaignDialog", Original_CampaignDialog_Destroy, f.campaign);
    pair("~CMapSelectDialog", Original_MapSelectDialog_Destroy, f.mapSelect);
    pair("~CGameSetupDialog", Original_GameSetupDialog_Destroy, f.gameSetup);
    pair("~CMainMenu", Original_MainMenu_Destroy, f.mainMenu);
    pair("~CNationSelectDialog", Original_NationSelectDialog_Destroy, f.nationSelect);
    pair("~CGameLaunchDialog", Original_GameLaunchDialog_Destroy, f.gameLaunch);
}

// Deliberately wrong versions for the self-check.
std::uint32_t __fastcall WrongConnection(std::uintptr_t self, void* edx) {
    SharedOf(self).requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);  // always back to idle
    return ConnectionDialog_Destroy(self, edx);
}
std::uint32_t __fastcall WrongCampaign(std::uintptr_t self, void*) {
    RestoreVtables(self, 0xaec, vtables::kCCampaignDialog, vtables::kCCampaignDialog_group,
                   vtables::kCCampaignDialog_element);
    const auto mission = static_cast<std::int32_t>(Dword(self - kCampaignMission));
    if (mission >= 0 && mission < kFirstCampaignMissions) {  // the second campaign's audio not stopped
        Call0(kStopBriefingAudio, Dword(self - kCampaignAudio));
    }
    constexpr Member members[] = {
        ErasedTextButton(0x40), ErasedTextButton(0xd4), Only(0x170, kElementDestroy), TextView(0x190), TextView(0x5e8),
    };
    DestroyMembers(self, members);
    return DestroyGroupControl(self - 0xa34);
}
std::uint32_t __fastcall WrongMapSelect(std::uintptr_t self, void* edx) {
    Dword(self - 0x48) = 0;  // the second object leaked
    return MapSelectDialog_Destroy(self, edx);
}
std::uint32_t __fastcall WrongGameSetup(std::uintptr_t self, void* edx) {
    const std::uint32_t result = GameSetupDialog_Destroy(self, edx);
    Dword(self - 0xe0) = vtables::kWCValSkipListDict_IntString;  // a wrong vtable left behind
    return result;
}
std::uint32_t __fastcall WrongMainMenu(std::uintptr_t self, void*) {
    DestroyMembers(self, kMainMenuMembers);
    return Call0(kGroupControlDestroy, self - 0x8b4);  // the called group destructor
}
std::uint32_t __fastcall WrongNationSelect(std::uintptr_t self, void*) {
    DestroyMembers(self, kNationSelectMembers);
    return Call0(kGroupControlDestroy, self - 0xb24);  // off by 4
}
std::uint32_t __fastcall WrongGameLaunch(std::uintptr_t self, void*) {
    constexpr Member members[] = {Static(0x168)};  // not erased
    DestroyMembers(self, members);
    return GameLaunchDialog_Destroy(self, nullptr);
}

}  // namespace

S3RE_TEST(MenuDialogDestructorsLarge_MatchOriginal) {
    CompareAll(ctx, Functions{}, 100);
}

S3RE_TEST(MenuDialogDestructorsLarge_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 7; ++k) {
        Functions wrong;
        switch (k) {
        case 6: wrong.connection = &WrongConnection; break;
        case 0: wrong.campaign = &WrongCampaign; break;
        case 1: wrong.mapSelect = &WrongMapSelect; break;
        case 2: wrong.gameSetup = &WrongGameSetup; break;
        case 3: wrong.mainMenu = &WrongMainMenu; break;
        case 4: wrong.nationSelect = &WrongNationSelect; break;
        default: wrong.gameLaunch = &WrongGameLaunch; break;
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
