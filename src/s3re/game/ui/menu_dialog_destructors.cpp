// Destructors of menu dialogs (Dirk\netdialogs.cpp; wip/netdialogs-r15): the
// compiler's chains of member and base destructors, like the control
// destructors of ui_control_destructors.cpp. "this" is the address the
// virtual base's thunks pass; the fields are relative to it.
//
// Every chain ends with the CGroupControl part at `this` - K (K below):
// ~CScreenGroup 0x416da0 (on the part, or 0x80 for a part at address 0xb8:
// the compiler's null check), then ~CControl 0x4180a0 (part - 0x7c). EAX =
// ~CControl's.
//
// A dialog with its own virtual-base layout first restores its vtables (the
// object at P = this - A: [P] the dialog's, [P + 0x38] its CScreenGroup
// part's, the CScreenElement virtual base's (through the vbptr at P + 4,
// displacement d) and its vtordisp [P + d] = d + 4 - A).
//
// Menus::priv::CMessageBox::~CMessageBox (0x00492c50; A = 0xf4, vtables
//   0x6583b8 / 0x6583ac / 0x658328): the object at this - 0x30 deleted
//   (slot 0 with 1), the dialogs at this - 0x28 and this - 0x2c deleted
//   through their elements (vbptr at +4), then the group control at this -
//   0x3c.
// Menus::priv::CCreditsDialog::~CCreditsDialog (0x00492620; A = 0x1a8,
//   vtables 0x658310 / 0x658304 / 0x658280): the CD player stopped
//   (Win32::CCDAudio::Stop on g_cdAudio), its view's surface cleared
//   (Credits::CreditsView::ClearSurface, this - 0xe8), the button at this -
//   0x24 (~CButton and ~CScreenElement on the same address), the view's
//   destructor inlined (below, on this - 0xe8), then the group control at
//   this - 0xf0.
// Credits::CreditsView::~CreditsView (0x00492590): the text block at +0x68
//   (the containers' hook 0x59f200 on its +0x18, operator delete) and the
//   text piece at +8 (Credits::TextStueck::~TextStueck 0x5a19a0, operator
//   delete), each when set. EAX: left over (no caller reads it).
// Menus::priv::CGameStatsDialog::~CGameStatsDialog (0x00492270; A = 0x73c,
//   vtables 0x658268 / 0x65825c / 0x6581d8): the button at this - 0x28, the
//   list view at this - 0x98 (~CListView, ~CScreenElement), the static text
//   at this - 0x678 (its string at +0x28: erase(0, npos) inlined, _Tidy(1);
//   then ~CScreenElement), then the group control at this - 0x684.
// Menus::priv::CCampaignEndDialog::~CCampaignEndDialog (0x0049a1d0): the
//   button at this - 0x24, ~CScreenElement on this - 0x98, then the group
//   control at this - 0xa0.
// Menus::priv::CBriefingDialog::~CBriefingDialog (0x0049b1c0): two text
//   buttons (elements this - 0x28 and this - 0xbc: their string at element
//   - 0x18 (erase(0, npos) and _Tidy(1) called), ~CButton on element -
//   0x24, ~CScreenElement on the element), two text views (elements this -
//   0x150 and this - 0x5a8: their string at element - 0x24, the scroll bar
//   at element - 0x80 (~CVScrollBar, ~CScreenElement), ~CGroupControl on
//   element - 0x37c, ~CScreenElement on the element), then the group control
//   at this - 0x9ec.
// Menus::priv::CLoadGameDialog::~CLoadGameDialog (0x0049b650): two text
//   buttons (elements this - 0x58 and this - 0xec: ~string 0x401b60 on
//   element - 0x18, ~CButton on element - 0x24, ~CScreenElement), the
//   static text at this - 0x1a4 (its string at +0x28: erase(0, npos) and
//   _Tidy(1) called; ~CScreenElement), the text button at this - 0x1c4 (its
//   string erased the same way), the list view at this - 0x258 (~CListView,
//   ~CScreenElement), three Watcom vectors (each its WCVectorBase vtable
//   set, then its bare base's destructor: <int> at this - 0x814, the chunk
//   descriptions at this - 0x830, <String> at this - 0x84c), then the group
//   control at this - 0x85c.
// Menus::priv::CConnectionDialog scalar deleting destructor (0x0049b980;
//   ECX = the element part, the object at ECX - 0x224; (flags) ret 4):
//   ~CConnectionDialog (0x47d7a0) and ~CScreenElement on ECX, operator
//   delete of the object with flag bit 0. EAX = the object.

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::credits {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/credits_layout.cpp
void* __fastcall Credits_CreditsView_ClearSurface(void* self, void*);
void* __fastcall Credits_TextStueck_Destroy(void* self, void*);
}  // namespace s3re::game::credits

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
// msvc6/string.cpp
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
bool __fastcall String_Grow(String* self, void*, std::uint32_t n, std::uint32_t trim);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Eos(String* self, void*, std::uint32_t n);
void __fastcall String_Split(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_49b7f0(VectorBase* self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_414770(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);
// framework/win32_cdaudio.cpp
std::uint32_t __fastcall Win32_CCDAudio_Stop(void* self, void*);
// ui/controls.cpp
std::uint32_t __fastcall CButton_Destroy(std::uintptr_t self, void*);
void __fastcall CControl_Destroy(std::uintptr_t self, void*);
// ui/menu_dialog_destructors_large.cpp
std::uint32_t __fastcall ConnectionDialog_Destroy(std::uintptr_t self, void*);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
// ui/ui_control_destructors.cpp
std::uint32_t __fastcall CGroupControl_Destroy(std::uintptr_t self, void*);
std::uint32_t __fastcall CVScrollBar_Destroy(std::uintptr_t self, void*);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_Destroy(std::uintptr_t self, void*);
// ui/ui_list_destructors.cpp
std::uint32_t __fastcall CListView_Destroy(std::uintptr_t self, void*);

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using DeleteFn = void(__cdecl*)(void* block);

constexpr std::uintptr_t kScreenGroupDestroy = 0x00416da0;  // CScreenGroup::~CScreenGroup (ours)
constexpr std::uintptr_t kControlDestroy = 0x004180a0;      // CControl::~CControl (ours)
constexpr std::uintptr_t kButtonDestroy = 0x0041a900;       // CButton::~CButton (ours)
constexpr std::uintptr_t kElementDestroy = 0x004156b0;      // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kListViewDestroy = 0x00423870;     // CListView::~CListView (ours)
constexpr std::uintptr_t kScrollBarDestroy = 0x0041f010;    // CVScrollBar::~CVScrollBar (ours)
constexpr std::uintptr_t kGroupControlDestroy = 0x0041e210;  // CGroupControl::~CGroupControl (ours)
constexpr std::uintptr_t kCDAudioStop = 0x00615f70;         // Win32::CCDAudio::Stop (ours)
constexpr std::uintptr_t kViewClearSurface = 0x005a4220;    // Credits::CreditsView::ClearSurface (ours)
constexpr std::uintptr_t kTextPieceDestroy = 0x005a19a0;    // Credits::TextStueck::~TextStueck (ours)
constexpr std::uintptr_t kContainerHook = 0x0059f200;       // the containers' exception hook (`ret`)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;      // operator delete
constexpr std::uintptr_t kMemmove = 0x0061e860;             // memmove
constexpr std::uintptr_t kStringSplit = 0x004020a0;         // std::string::_Split (ours)
constexpr std::uintptr_t kStringGrow = 0x00401f80;          // std::string::_Grow (ours)
constexpr std::uintptr_t kStringEos = 0x00401f60;           // std::string::_Eos (ours)
constexpr std::uintptr_t kStringTidy = 0x00402170;          // std::string::_Tidy (ours)
constexpr std::uintptr_t kStringErase = 0x00407b10;         // std::string::erase (ours)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;       // std::string::~string (ours)
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // WCBareVectorBase<int>::~WCBareVectorBase (ours)
constexpr std::uintptr_t kChunkVectorDestroy = 0x0049b7f0;  // WCBareVectorBase<GameChunkDescription>::~ (ours)
constexpr std::uintptr_t kStringVectorDestroy = 0x00414770;  // WCBareVectorBase<String>::~WCBareVectorBase (ours)
constexpr std::uintptr_t kConnectionDialogDestroy = 0x0047d7a0;  // CConnectionDialog::~CConnectionDialog
constexpr std::uintptr_t kConnectionElementPart = 0x224;   // CConnectionDialog's element, from the object

constexpr std::uintptr_t kGroupControlSize = 0xb8;  // CControl (0x3c) + CScreenGroup (0x80) before the element
constexpr std::uintptr_t kGroupPartOffset = 0x38;   // the dialog's CScreenGroup part, from its object
constexpr int kDeletingSlot = 0;

// Credits::CreditsView's members (the view at `view`).
constexpr std::uintptr_t kViewTextPiece = 0x8;
constexpr std::uintptr_t kViewTextBlock = 0x68;
constexpr std::uintptr_t kTextBlockList = 0x18;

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

void GameDelete(std::uint32_t block) {
    S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete,
                 DeleteFn)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
}

// The vbtable displacement of the vbptr at `vbptr`.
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

// The CGroupControl part's destructors.
std::uint32_t DestroyGroupControl(std::uintptr_t part) {
    Call0(S3RE_CALL(kScreenGroupDestroy, CScreenGroup_Destroy), part - kGroupControlSize != 0 ? part : 0x80);
    return Call0(S3RE_CALL(kControlDestroy, CControl_Destroy), part - 0x7c);
}

// A button whose ~CButton and ~CScreenElement get the same address.
void DestroyButtonAt(std::uintptr_t at) {
    Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), at);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), at);
}

// The view's destructor (0x492590) as the dialogs inline it.
void DestroyCreditsView(std::uintptr_t view) {
    const std::uint32_t block = Dword(view + kViewTextBlock);
    if (block != 0) {
        Call0(S3RE_CALL(kContainerHook, NoOp), block + kTextBlockList);
        GameDelete(block);
    }
    const std::uint32_t piece = Dword(view + kViewTextPiece);
    if (piece != 0) {
        Call0(S3RE_CALL(kTextPieceDestroy, game::credits::Credits_TextStueck_Destroy), piece);
        GameDelete(piece);
    }
}

// A string's erase(0, npos) as ~CGameStatsDialog inlines it, then _Tidy(1).
void DestroyStringInlined(std::uintptr_t address) {
    msvc6::String* const s = reinterpret_cast<msvc6::String*>(address);
    std::uint32_t m = msvc6::detail::Npos();
    Call0(S3RE_CALL(kStringSplit, msvc6::String_Split), address);
    if (s->len < m) {
        m = s->len;
    }
    if (m > 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(s->ptr, s->ptr + m, s->len - m);
        const std::uint32_t n = s->len - m;
        if (static_cast<std::uint8_t>(Call2(S3RE_CALL(kStringGrow, msvc6::String_Grow), address, n, 0)) != 0) {
            Call1(S3RE_CALL(kStringEos, msvc6::String_Eos), address, n);
        }
    }
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), address, 1);
}

// A string's destructor as ~CBriefingDialog calls it.
void DestroyString(std::uintptr_t address) {
    Call2(S3RE_CALL(kStringErase, msvc6::String_Erase), address, 0, msvc6::detail::Npos());
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), address, 1);
}

// Deletes a dialog through its element (vbptr at +4).
void DeleteThroughElement(std::uint32_t dialog) {
    const std::uintptr_t element = dialog + 4 + Displacement(dialog + 4);
    const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(Dword(element)));
    reinterpret_cast<Member1>(vtable[kDeletingSlot])(element, nullptr, 1);
}

}  // namespace

// Purpose: Destroys a message box: its owned objects, then its controls.
std::uint32_t __fastcall MessageBox_Destroy(std::uintptr_t self, void*) {
    RestoreVtables(self, 0xf4, vtables::kCMessageBox, vtables::kCMessageBox_group, vtables::kCMessageBox_element);
    if (const std::uint32_t object = Dword(self - 0x30); object != 0) {
        const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(Dword(object)));
        reinterpret_cast<Member1>(vtable[kDeletingSlot])(object, nullptr, 1);
    }
    if (const std::uint32_t dialog = Dword(self - 0x28); dialog != 0) {
        DeleteThroughElement(dialog);
    }
    if (const std::uint32_t dialog = Dword(self - 0x2c); dialog != 0) {
        DeleteThroughElement(dialog);
    }
    return DestroyGroupControl(self - 0x3c);
}

// Purpose: Destroys the credits screen: stops its music, frees the
// scrolling text and its surface, then its controls.
std::uint32_t __fastcall CreditsDialog_Destroy(std::uintptr_t self, void*) {
    RestoreVtables(self, 0x1a8, vtables::kCCreditsDialog, vtables::kCCreditsDialog_group,
                   vtables::kCCreditsDialog_element);
    Call0(S3RE_CALL(kCDAudioStop, Win32_CCDAudio_Stop), g_cdAudio.address());
    Call0(S3RE_CALL(kViewClearSurface, game::credits::Credits_CreditsView_ClearSurface), self - 0xe8);
    DestroyButtonAt(self - 0x24);
    DestroyCreditsView(self - 0xe8);
    return DestroyGroupControl(self - 0xf0);
}

// Purpose: Destroys the credits' scrolling text view (its text block and
// text piece).
std::uint32_t __fastcall CreditsView_Destroy(std::uintptr_t self, void*) {
    DestroyCreditsView(self);
    return 0;  // EAX: left over in the original (no caller reads it)
}

// Purpose: Destroys the game statistics dialog's controls.
std::uint32_t __fastcall GameStatsDialog_Destroy(std::uintptr_t self, void*) {
    RestoreVtables(self, 0x73c, vtables::kCGameStatsDialog, vtables::kCGameStatsDialog_group,
                   vtables::kCGameStatsDialog_element);
    DestroyButtonAt(self - 0x28);
    Call0(S3RE_CALL(kListViewDestroy, CListView_Destroy), self - 0x98);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self - 0x98);
    DestroyStringInlined(self - 0x678 + 0x28);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self - 0x678);
    return DestroyGroupControl(self - 0x684);
}

// Purpose: Destroys the campaign end dialog's controls.
std::uint32_t __fastcall CampaignEndDialog_Destroy(std::uintptr_t self, void*) {
    DestroyButtonAt(self - 0x24);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self - 0x98);
    return DestroyGroupControl(self - 0xa0);
}

// Purpose: Destroys the mission briefing dialog's buttons and text views.
std::uint32_t __fastcall BriefingDialog_Destroy(std::uintptr_t self, void*) {
    for (const std::uintptr_t element : {self - 0x28, self - 0xbc}) {  // the two text buttons
        DestroyString(element - 0x18);
        Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - 0x24);
        Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element);
    }
    for (const std::uintptr_t element : {self - 0x150, self - 0x5a8}) {  // the two text views
        DestroyString(element - 0x24);
        Call0(S3RE_CALL(kScrollBarDestroy, CVScrollBar_Destroy), element - 0x80);
        Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element - 0x80);
        Call0(S3RE_CALL(kGroupControlDestroy, CGroupControl_Destroy), element - 0x37c);
        Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element);
    }
    return DestroyGroupControl(self - 0x9ec);
}

// Purpose: Destroys the load game dialog's controls and lists.
std::uint32_t __fastcall LoadGameDialog_Destroy(std::uintptr_t self, void*) {
    for (const std::uintptr_t element : {self - 0x58, self - 0xec}) {  // the two text buttons
        Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), element - 0x18);
        Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - 0x24);
        Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element);
    }
    DestroyString(self - 0x1a4 + 0x28);  // the static text
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self - 0x1a4);
    DestroyString(self - 0x1c4 - 0x18);  // the text button
    Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), self - 0x1c4 - 0x24);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self - 0x1c4);
    Call0(S3RE_CALL(kListViewDestroy, CListView_Destroy), self - 0x258);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self - 0x258);
    Dword(self - 0x814) = vtables::kWCVectorBase_int;
    Call0(S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy), self - 0x814);
    Dword(self - 0x830) = vtables::kWCVectorBase_GameChunkDescription;
    Call0(S3RE_CALL(kChunkVectorDestroy, watcom::VectorDestructor_49b7f0), self - 0x830);
    Dword(self - 0x84c) = vtables::kWCVectorBase_String;
    Call0(S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_414770), self - 0x84c);
    return DestroyGroupControl(self - 0x85c);
}

// Purpose: Destroys (and with flag bit 0 frees) a network connection dialog.
std::uint32_t __fastcall ConnectionDialog_ScalarDeletingDestructor(std::uintptr_t element, void*,
                                                                   std::uint32_t flags) {
    const std::uintptr_t object = element - kConnectionElementPart;
    Call0(S3RE_CALL(kConnectionDialogDestroy, ConnectionDialog_Destroy), element);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element);
    if ((flags & 1) != 0) {
        GameDelete(static_cast<std::uint32_t>(object));
    }
    return static_cast<std::uint32_t>(object);
}

S3RE_HOOK(0x00492c50, MessageBox_Destroy, Member0, Original_MessageBox_Destroy, MessageBox_Destroy);
S3RE_HOOK(0x00492620, CreditsDialog_Destroy, Member0, Original_CreditsDialog_Destroy, CreditsDialog_Destroy);
S3RE_HOOK(0x00492590, CreditsView_Destroy, Member0, Original_CreditsView_Destroy, CreditsView_Destroy);
S3RE_HOOK(0x00492270, GameStatsDialog_Destroy, Member0, Original_GameStatsDialog_Destroy, GameStatsDialog_Destroy);
S3RE_HOOK(0x0049a1d0, CampaignEndDialog_Destroy, Member0, Original_CampaignEndDialog_Destroy,
          CampaignEndDialog_Destroy);
S3RE_HOOK(0x0049b1c0, BriefingDialog_Destroy, Member0, Original_BriefingDialog_Destroy, BriefingDialog_Destroy);
S3RE_HOOK(0x0049b650, LoadGameDialog_Destroy, Member0, Original_LoadGameDialog_Destroy, LoadGameDialog_Destroy);
S3RE_HOOK(0x0049b980, ConnectionDialog_ScalarDeletingDestructor, Member1,
          Original_ConnectionDialog_ScalarDeletingDestructor, ConnectionDialog_ScalarDeletingDestructor);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): `this` at kThis in a random buffer, the
// vbptrs and owned objects pointing into it, every member destructor a
// recording stub (the strings' helpers too). Compared: EAX (not for
// ~CreditsView), the calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kOwned = 0x2800;    // an owned object (fake vtable)
constexpr std::size_t kDialogA = 0x2900;  // owned dialogs (vbptr at +4)
constexpr std::size_t kDialogB = 0x2a00;

void Setup(test::Rng& r, std::uint8_t* b) {
    for (const std::size_t part : {std::size_t{0xf4}, std::size_t{0x1a8}, std::size_t{0x73c}}) {
        kit::VbPtr(b, kThis - part + 4, static_cast<std::int32_t>(part) + 0x40, part == 0xf4 ? 0 : part == 0x1a8 ? 1 : 2);  // noqa-style: offsets
    }
    kit::FakeObject(b, kOwned);
    kit::VbPtr(b, kDialogA + 4, 0x40, 3);
    kit::VbPtr(b, kDialogB + 4, 0x60, 4);
    const auto maybe = [&](std::size_t at, std::size_t target) {
        if (r.Chance(1, 4)) {
            kit::Put(b, at, 0);
        } else {
            kit::Link(b, at, target);
        }
    };
    maybe(kThis - 0x30, kOwned);
    maybe(kThis - 0x28, kDialogA);
    maybe(kThis - 0x2c, kDialogB);
    // The credits view's members (the view at this - 0xe8, or at this for
    // ~CreditsView): pointers into the buffer or 0 (the stubs record them).
    maybe(kThis - 0xe8 + kViewTextBlock, 0x2b00);
    maybe(kThis - 0xe8 + kViewTextPiece, 0x2c00);
    maybe(kThis + kViewTextBlock, 0x2b00);
    maybe(kThis + kViewTextPiece, 0x2c00);
    // The statistics text's string: an unshared buffer in the buffer, or none.
    const std::size_t s = kThis - 0x678 + 0x28;
    if (r.Chance(1, 3)) {
        kit::Put(b, s + 4, 0);
        kit::Put(b, s + 8, 0);
    } else {
        b[0x3000] = 0;  // the reference count
        kit::Link(b, s + 4, 0x3001);
        kit::Put(b, s + 8, r.Below(40));
        kit::Put(b, s + 12, 40);
    }
}

struct Functions {
    Member0 messageBox = &MessageBox_Destroy;
    Member0 credits = &CreditsDialog_Destroy;
    Member0 stats = &GameStatsDialog_Destroy;
    Member0 briefing = &BriefingDialog_Destroy;
    Member0 loadGame = &LoadGameDialog_Destroy;
    Member1 connection = &ConnectionDialog_ScalarDeletingDestructor;
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    kit::Stubs stubs;
    stubs.This<kScreenGroupDestroy, 0>()
        .This<kControlDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .This<kElementDestroy, 0>()
        .This<kListViewDestroy, 0>()
        .This<kScrollBarDestroy, 0>()
        .This<kGroupControlDestroy, 0>()
        .This<kCDAudioStop, 0>()
        .This<kViewClearSurface, 0>()
        .This<kTextPieceDestroy, 0>()
        .This<kContainerHook, 0>()
        .Cdecl<kOperatorDelete, 1>()
        .Cdecl<kMemmove, 3>()
        .This<kStringSplit, 0>()
        .This<kStringGrow, 2>()
        .This<kStringEos, 1>()
        .This<kStringTidy, 1>()
        .This<kStringErase, 2>()
        .This<kStringDestroy, 0>()
        .This<kIntVectorDestroy, 0>()
        .This<kChunkVectorDestroy, 0>()
        .This<kStringVectorDestroy, 0>()
        .This<kConnectionDialogDestroy, 0>();
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    const auto pair = [&](const char* name, Member0 original, Member0 ours, std::uint32_t mask) {
        kit::Compare(
            ctx, name, cases, Setup, [&](std::uintptr_t base, test::Rng& r) { return m0(original, base, r); },
            [&](std::uintptr_t base, test::Rng& r) { return m0(ours, base, r); }, mask);
    };
    pair("~CMessageBox", Original_MessageBox_Destroy, f.messageBox, 0xffffffffu);
    pair("~CCreditsDialog", Original_CreditsDialog_Destroy, f.credits, 0xffffffffu);
    pair("~CreditsView", Original_CreditsView_Destroy, Member0{&CreditsView_Destroy}, 0);
    pair("~CGameStatsDialog", Original_GameStatsDialog_Destroy, f.stats, 0xffffffffu);
    pair("~CCampaignEndDialog", Original_CampaignEndDialog_Destroy, Member0{&CampaignEndDialog_Destroy},
         0xffffffffu);
    pair("~CBriefingDialog", Original_BriefingDialog_Destroy, f.briefing, 0xffffffffu);
    pair("~CLoadGameDialog", Original_LoadGameDialog_Destroy, f.loadGame, 0xffffffffu);
    kit::Compare(
        ctx, "CConnectionDialog deleting", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_ConnectionDialog_ScalarDeletingDestructor(base + kThis, nullptr, r.Below(4));
        },
        [&](std::uintptr_t base, test::Rng& r) { return f.connection(base + kThis, nullptr, r.Below(4)); });
}

// Deliberately wrong versions for the self-check.
std::uint32_t __fastcall WrongMessageBox(std::uintptr_t self, void*) {
    RestoreVtables(self, 0xf4, vtables::kCMessageBox, vtables::kCMessageBox_group, vtables::kCMessageBox_element);
    if (const std::uint32_t dialog = Dword(self - 0x28); dialog != 0) {  // the other order
        DeleteThroughElement(dialog);
    }
    if (const std::uint32_t object = Dword(self - 0x30); object != 0) {
        const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(Dword(object)));
        reinterpret_cast<Member1>(vtable[kDeletingSlot])(object, nullptr, 1);
    }
    if (const std::uint32_t dialog = Dword(self - 0x2c); dialog != 0) {
        DeleteThroughElement(dialog);
    }
    return DestroyGroupControl(self - 0x3c);
}
std::uint32_t __fastcall WrongCredits(std::uintptr_t self, void*) {
    Dword(self - 0x1a8) = vtables::kCCreditsDialog;  // the other vtables not restored
    Call0(kCDAudioStop, g_cdAudio.address());
    Call0(kViewClearSurface, self - 0xe8);
    DestroyButtonAt(self - 0x24);
    DestroyCreditsView(self - 0xe8);
    return DestroyGroupControl(self - 0xf0);
}
std::uint32_t __fastcall WrongStats(std::uintptr_t self, void*) {
    RestoreVtables(self, 0x73c, vtables::kCGameStatsDialog, vtables::kCGameStatsDialog_group,
                   vtables::kCGameStatsDialog_element);
    DestroyButtonAt(self - 0x28);
    Call0(kListViewDestroy, self - 0x98);
    Call0(kElementDestroy, self - 0x98);
    DestroyString(self - 0x678 + 0x28);  // the called erase instead of the inlined one
    Call0(kElementDestroy, self - 0x678);
    return DestroyGroupControl(self - 0x684);
}
std::uint32_t __fastcall WrongLoadGame(std::uintptr_t self, void* edx) {
    LoadGameDialog_Destroy(self, edx);
    return Dword(self - 0x814) = vtables::kWCVectorBase_String;  // a wrong vtable left behind
}
std::uint32_t __fastcall WrongConnection(std::uintptr_t element, void*, std::uint32_t flags) {
    const std::uintptr_t object = element - kConnectionElementPart;
    Call0(kConnectionDialogDestroy, element);
    Call0(kElementDestroy, element);
    if (flags != 0) {  // the whole flags
        GameDelete(static_cast<std::uint32_t>(object));
    }
    return static_cast<std::uint32_t>(object);
}
std::uint32_t __fastcall WrongBriefing(std::uintptr_t self, void*) {
    for (const std::uintptr_t element : {self - 0x28, self - 0xbc}) {
        Call0(kButtonDestroy, element - 0x24);
        Call0(kElementDestroy, element);
    }
    for (const std::uintptr_t element : {self - 0x150, self - 0x5a8}) {
        DestroyString(element - 0x24);
        Call0(kScrollBarDestroy, element - 0x80);
        Call0(kElementDestroy, element - 0x80);
        Call0(kGroupControlDestroy, element - 0x37c);
        Call0(kElementDestroy, element);
    }
    return DestroyGroupControl(self - 0x9ec);
}

}  // namespace

S3RE_TEST(MenuDialogDestructors_MatchOriginal) {
    CompareAll(ctx, Functions{}, 200);
}

S3RE_TEST(MenuDialogDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 6; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.messageBox = &WrongMessageBox; break;
        case 1: wrong.credits = &WrongCredits; break;
        case 2: wrong.stats = &WrongStats; break;
        case 3: wrong.loadGame = &WrongLoadGame; break;
        case 4: wrong.connection = &WrongConnection; break;
        default: wrong.briefing = &WrongBriefing; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong version %d not detected", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
