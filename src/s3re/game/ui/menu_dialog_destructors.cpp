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

#include "game/framework/win32_cdaudio_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/credits_text.h"
#include "game/call.h"
#include "game/ui/dialog_destruction.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::credits {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/credits_layout.cpp
void* __fastcall Credits_CreditsView_ClearSurface(s3re::game::credits::CreditsView* self, void*);
void* __fastcall Credits_TextStueck_Destroy(s3re::game::credits::TextPiece* self, void*);
}  // namespace s3re::game::credits

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
// msvc6/string.cpp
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
// ui/controls.cpp
// ui/menu_dialog_destructors_large.cpp
// ui/screen_element.cpp
// ui/ui_control_destructors.cpp
// ui/ui_group_members.cpp
// ui/ui_list_destructors.cpp

using namespace ui;

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using DeleteFn = void(__cdecl*)(void* block);

constexpr std::uintptr_t kCDAudioStop = 0x00615f70;         // Win32::CCDAudio::Stop (ours)
constexpr std::uintptr_t kViewClearSurface = 0x005a4220;    // Credits::CreditsView::ClearSurface (ours)
constexpr std::uintptr_t kTextPieceDestroy = 0x005a19a0;    // Credits::TextStueck::~TextStueck (ours)
constexpr std::uintptr_t kContainerHook = 0x0059f200;       // the containers' exception hook (`ret`)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;      // operator delete
constexpr std::uintptr_t kMemmove = 0x0061e860;             // memmove
constexpr std::uintptr_t kStringGrow = 0x00401f80;          // std::string::_Grow (ours)
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // WCBareVectorBase<int>::~WCBareVectorBase (ours)
constexpr std::uintptr_t kChunkVectorDestroy = 0x0049b7f0;  // WCBareVectorBase<GameChunkDescription>::~ (ours)
constexpr std::uintptr_t kStringVectorDestroy = 0x00414770;  // WCBareVectorBase<String>::~WCBareVectorBase (ours)
constexpr std::uintptr_t kConnectionDialogDestroy = 0x0047d7a0;  // CConnectionDialog::~CConnectionDialog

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

void GameDelete(std::uint32_t block) {
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
}

// The view's destructor (0x492590) as the dialogs inline it.
void DestroyCreditsView(credits::CreditsView* view) {
    if (credits::Scroller* const scroller = view->text.scroller; scroller != nullptr) {
        Call0(S3RE_CALL(kContainerHook, NoOp), reinterpret_cast<std::uintptr_t>(&scroller->timer));
        GameDelete(reinterpret_cast<std::uintptr_t>(scroller));
    }
    if (credits::TextPiece* const piece = view->text.layout.head; piece != nullptr) {
        S3RE_CALL(kTextPieceDestroy, game::credits::Credits_TextStueck_Destroy)(piece, nullptr);
        GameDelete(reinterpret_cast<std::uintptr_t>(piece));
    }
}

// A string's erase(0, npos) as ~CGameStatsDialog inlines it, then _Tidy(1).
void DestroyStringInlined(msvc6::String* s) {
    std::uint32_t m = msvc6::detail::Npos();
    s->Split();
    if (s->len < m) {
        m = s->len;
    }
    if (m > 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(s->ptr, s->ptr + m, s->len - m);
        const std::uint32_t n = s->len - m;
        if (static_cast<std::uint8_t>(s->Grow(n, 0)) != 0) {
            s->Eos(n);
        }
    }
    s->Tidy(1);
}

}  // namespace

// Purpose: Destroys a message box: its owned objects, then its controls.
void __fastcall CMessageBox_Destroy(ui::ElementThis<CMessageBox>* self, void*) {
    auto* const dialog = ObjectFromElement<CMessageBox>(self);
    StoreOwnVtables(dialog, vtables::kCMessageBox, vtables::kCMessageBox_group, vtables::kCMessageBox_element);
    DeleteOwned(dialog->text_control);
    DeleteControl(dialog->cancel_button);
    DeleteControl(dialog->ok_button);
    DestroyGroupAndControl(dialog);
}

// Purpose: Destroys the credits screen: stops its music, frees the
// scrolling text and its surface, then its controls.
void __fastcall CCreditsDialog_Destroy(ui::ElementThis<CCreditsDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CCreditsDialog>(self);
    StoreOwnVtables(dialog, vtables::kCCreditsDialog, vtables::kCCreditsDialog_group, vtables::kCCreditsDialog_element);
    const auto view = reinterpret_cast<std::uintptr_t>(&dialog->view);
    reinterpret_cast<framework::CCDAudio*>(g_cdAudio.address())->Stop();
    S3RE_CALL(kViewClearSurface, game::credits::Credits_CreditsView_ClearSurface)(reinterpret_cast<credits::CreditsView*>(view), nullptr);
    DestroyButton(dialog->close_button);
    DestroyCreditsView(reinterpret_cast<credits::CreditsView*>(view));
    DestroyGroupAndControl(dialog);
}

// Purpose: Destroys the credits' scrolling text view (its text block and
// text piece).
void __fastcall CreditsView_Destroy(credits::CreditsView* self, void*) {
    DestroyCreditsView(self);
}

// Purpose: Destroys the game statistics dialog's controls.
void __fastcall CGameStatsDialog_Destroy(ui::ElementThis<CGameStatsDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CGameStatsDialog>(self);
    StoreOwnVtables(dialog, vtables::kCGameStatsDialog, vtables::kCGameStatsDialog_group, vtables::kCGameStatsDialog_element);
    DestroyButton(dialog->close_button);
    DestroyControl(dialog->list);
    DestroyStringInlined(&dialog->title.text);
    dialog->title.CScreenElement::Destroy();
    DestroyGroupAndControl(dialog);
}

// Purpose: Destroys the campaign end dialog's controls.
void __fastcall CCampaignEndDialog_Destroy(ui::ElementThis<CCampaignEndDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CCampaignEndDialog>(self);
    DestroyButton(dialog->close_button);
    dialog->picture.CScreenElement::Destroy();
    DestroyGroupAndControl(dialog);
}

// Purpose: Destroys the mission briefing dialog's buttons and text views.
void __fastcall CBriefingDialog_Destroy(ui::ElementThis<CBriefingDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CBriefingDialog>(self);
    EraseTextButton(dialog->back_button);
    EraseTextButton(dialog->ok_button);
    EraseTextView(dialog->title_view);
    EraseTextView(dialog->text_view);
    DestroyGroupAndControl(dialog);
}

// Purpose: Destroys the load game dialog's controls and lists.
void __fastcall CLoadGameDialog_Destroy(ui::ElementThis<CLoadGameDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CLoadGameDialog>(self);
    DestroyTextButton(dialog->campaigns_button);
    DestroyTextButton(dialog->saved_games_button);
    EraseText(dialog->title);
    EraseTextButton(dialog->load_button);
    DestroyControl(dialog->list);
    dialog->indices.vtable = vtables::kWCVectorBase_int;
    dialog->indices.Destroy();
    dialog->chunks.vtable = vtables::kWCVectorBase_GameChunkDescription;
    S3RE_CALL(kChunkVectorDestroy, watcom::VectorDestructor_49b7f0)(&dialog->chunks, nullptr);
    dialog->names.vtable = vtables::kWCVectorBase_String;
    S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_414770)(&dialog->names, nullptr);
    DestroyGroupAndControl(dialog);
}

// Purpose: Destroys (and with flag bit 0 frees) a network connection dialog.
std::uint32_t __fastcall CConnectionDialog_ScalarDeletingDestructor(ui::ElementThis<CConnectionDialog>* element, void*,
                                                                   std::uint32_t flags) {
    auto* const dialog = ObjectFromElement<CConnectionDialog>(element);
    const auto object = reinterpret_cast<std::uintptr_t>(dialog);
    dialog->Destroy();
    reinterpret_cast<ui::CScreenElement*>(element)->Destroy();
    if ((flags & 1) != 0) {
        GameDelete(static_cast<std::uint32_t>(object));
    }
    return static_cast<std::uint32_t>(object);
}

S3RE_HOOK(0x00492c50, CMessageBox_Destroy, decltype(&CMessageBox_Destroy), Original_CMessageBox_Destroy, CMessageBox_Destroy);
S3RE_HOOK(0x00492620, CCreditsDialog_Destroy, decltype(&CCreditsDialog_Destroy), Original_CCreditsDialog_Destroy, CCreditsDialog_Destroy);
S3RE_HOOK(0x00492590, CreditsView_Destroy,decltype(&CreditsView_Destroy), Original_CreditsView_Destroy, CreditsView_Destroy);
S3RE_HOOK(0x00492270, CGameStatsDialog_Destroy, decltype(&CGameStatsDialog_Destroy), Original_CGameStatsDialog_Destroy, CGameStatsDialog_Destroy);
S3RE_HOOK(0x0049a1d0, CCampaignEndDialog_Destroy, decltype(&CCampaignEndDialog_Destroy), Original_CCampaignEndDialog_Destroy,
          CCampaignEndDialog_Destroy);
S3RE_HOOK(0x0049b1c0, CBriefingDialog_Destroy, decltype(&CBriefingDialog_Destroy), Original_CBriefingDialog_Destroy, CBriefingDialog_Destroy);
S3RE_HOOK(0x0049b650, CLoadGameDialog_Destroy, decltype(&CLoadGameDialog_Destroy), Original_CLoadGameDialog_Destroy, CLoadGameDialog_Destroy);
S3RE_HOOK(0x0049b980, CConnectionDialog_ScalarDeletingDestructor, decltype(&CConnectionDialog_ScalarDeletingDestructor),
          Original_CConnectionDialog_ScalarDeletingDestructor, CConnectionDialog_ScalarDeletingDestructor);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): `this` at kThis in a random buffer, the
// vbptrs and owned objects pointing into it, every member destructor a
// recording stub (the strings' helpers too). Compared: EAX (not for
// ~CreditsView), the calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kViewTextBlock = 0x68;

constexpr std::uintptr_t kViewTextPiece = 0x8;

constexpr std::uintptr_t kStringDestroy = 0x00401b60;       // std::string::~string (ours)

constexpr std::uintptr_t kStringErase = 0x00407b10;         // std::string::erase (ours)

constexpr std::uintptr_t kStringTidy = 0x00402170;          // std::string::_Tidy (ours)

constexpr std::uintptr_t kStringEos = 0x00401f60;           // std::string::_Eos (ours)

constexpr std::uintptr_t kStringSplit = 0x004020a0;         // std::string::_Split (ours)

constexpr std::uintptr_t kGroupControlDestroy = 0x0041e210;  // CGroupControl::~CGroupControl (ours)

constexpr std::uintptr_t kScrollBarDestroy = 0x0041f010;    // CVScrollBar::~CVScrollBar (ours)

constexpr std::uintptr_t kListViewDestroy = 0x00423870;     // CListView::~CListView (ours)

constexpr std::uintptr_t kElementDestroy = 0x004156b0;      // CScreenElement::~CScreenElement (ours)

constexpr std::uintptr_t kButtonDestroy = 0x0041a900;       // CButton::~CButton (ours)

constexpr std::uintptr_t kControlDestroy = 0x004180a0;      // CControl::~CControl (ours)

constexpr std::uintptr_t kScreenGroupDestroy = 0x00416da0;  // CScreenGroup::~CScreenGroup (ours)

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kOwned = 0x2800;    // an owned object (fake vtable)
constexpr std::size_t kDialogA = 0x2900;  // owned dialogs (vbptr at +4)
constexpr std::size_t kDialogB = 0x2a00;

void Setup(test::Rng& r, std::uint8_t* b) {
    const auto* const box = ObjectFromElement(reinterpret_cast<ui::ElementThis<CMessageBox>*>(kThis));
    const auto* const credits = ObjectFromElement(reinterpret_cast<ui::ElementThis<CCreditsDialog>*>(kThis));
    const auto* const stats = ObjectFromElement(reinterpret_cast<ui::ElementThis<CGameStatsDialog>*>(kThis));
    const auto at = [](const auto& member) { return reinterpret_cast<std::size_t>(&member); };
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
    maybe(at(box->text_control), kOwned);
    maybe(at(box->cancel_button), kDialogA);
    maybe(at(box->ok_button), kDialogB);
    // The credits view's members (the view at this - 0xe8, or at this for
    // ~CreditsView): pointers into the buffer or 0 (the stubs record them).
    maybe(at(credits->view) + kViewTextBlock, 0x2b00);
    maybe(at(credits->view) + kViewTextPiece, 0x2c00);
    maybe(kThis + kViewTextBlock, 0x2b00);
    maybe(kThis + kViewTextPiece, 0x2c00);
    // The statistics text's string: an unshared buffer in the buffer, or none.
    const std::size_t s = at(stats->title.text);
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
    Member0 messageBox = test::AnyFunction(&CMessageBox_Destroy);
    Member0 credits = test::AnyFunction(&CCreditsDialog_Destroy);
    Member0 stats = test::AnyFunction(&CGameStatsDialog_Destroy);
    Member0 briefing = test::AnyFunction(&CBriefingDialog_Destroy);
    Member0 loadGame = test::AnyFunction(&CLoadGameDialog_Destroy);
    Member1 connection = test::AnyFunction(&CConnectionDialog_ScalarDeletingDestructor);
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
    pair("~CMessageBox", test::AnyFunction(Original_CMessageBox_Destroy), f.messageBox, 0xffffffffu);
    pair("~CCreditsDialog", test::AnyFunction(Original_CCreditsDialog_Destroy), f.credits, 0xffffffffu);
    pair("~CreditsView", static_cast<Member0>(test::AnyFunction(Original_CreditsView_Destroy)),
         static_cast<Member0>(test::AnyFunction(&CreditsView_Destroy)), 0);
    pair("~CGameStatsDialog", test::AnyFunction(Original_CGameStatsDialog_Destroy), f.stats, 0xffffffffu);
    pair("~CCampaignEndDialog", test::AnyFunction(Original_CCampaignEndDialog_Destroy), Member0{test::AnyFunction(&CCampaignEndDialog_Destroy)},
         0xffffffffu);
    pair("~CBriefingDialog", test::AnyFunction(Original_CBriefingDialog_Destroy), f.briefing, 0xffffffffu);
    pair("~CLoadGameDialog", test::AnyFunction(Original_CLoadGameDialog_Destroy), f.loadGame, 0xffffffffu);
    kit::Compare(
        ctx, "CConnectionDialog deleting", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_CConnectionDialog_ScalarDeletingDestructor(reinterpret_cast<ui::ElementThis<CConnectionDialog>*>(base + kThis), nullptr, r.Below(4));
        },
        [&](std::uintptr_t base, test::Rng& r) { return f.connection(base + kThis, nullptr, r.Below(4)); });
}

// Deliberately wrong versions for the self-check.
std::uint32_t __fastcall WrongMessageBox(ui::ElementThis<CMessageBox>* self, void*) {
    auto* const dialog = ObjectFromElement<CMessageBox>(self);
    StoreOwnVtables(dialog, vtables::kCMessageBox, vtables::kCMessageBox_group, vtables::kCMessageBox_element);
    DeleteControl(dialog->cancel_button);  // the other order
    DeleteOwned(dialog->text_control);
    DeleteControl(dialog->ok_button);
    DestroyGroupAndControl(dialog);
    return 0;
}
std::uint32_t __fastcall WrongCredits(ui::ElementThis<CCreditsDialog>* self, void* edx) {
    auto* const dialog = ObjectFromElement<CCreditsDialog>(self);
    const std::uint32_t group = dialog->CScreenGroup::vtable;
    CCreditsDialog_Destroy(self, edx);
    const std::uint32_t result = 0;
    dialog->CScreenGroup::vtable = group;  // not restored
    return result;
}
std::uint32_t __fastcall WrongStats(ui::ElementThis<CGameStatsDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CGameStatsDialog>(self);
    StoreOwnVtables(dialog, vtables::kCGameStatsDialog, vtables::kCGameStatsDialog_group, vtables::kCGameStatsDialog_element);
    DestroyButton(dialog->close_button);
    DestroyControl(dialog->list);
    EraseText(dialog->title);  // the called erase instead of the inlined one
    DestroyGroupAndControl(dialog);
    return 0;
}
std::uint32_t __fastcall WrongLoadGame(ui::ElementThis<CLoadGameDialog>* self, void* edx) {
    CLoadGameDialog_Destroy(self, edx);
    // A wrong vtable left behind.
    return ObjectFromElement<CLoadGameDialog>(self)->indices.vtable = vtables::kWCVectorBase_String;
}
std::uint32_t __fastcall WrongConnection(ui::ElementThis<CConnectionDialog>* element, void* edx, std::uint32_t flags) {
    return CConnectionDialog_ScalarDeletingDestructor(element, edx, flags != 0 ? 1 : 0);  // the whole flags
}
std::uint32_t __fastcall WrongBriefing(ui::ElementThis<CBriefingDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CBriefingDialog>(self);
    DestroyButton(dialog->back_button);  // the buttons' texts leaked
    DestroyButton(dialog->ok_button);
    EraseTextView(dialog->title_view);
    EraseTextView(dialog->text_view);
    DestroyGroupAndControl(dialog);
    return 0;
}

}  // namespace

S3RE_TEST(MenuDialogDestructors_MatchOriginal) {
    CompareAll(ctx, Functions{}, 200);
}

S3RE_TEST(MenuDialogDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 6; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.messageBox = test::AnyFunction(&WrongMessageBox); break;
        case 1: wrong.credits = test::AnyFunction(&WrongCredits); break;
        case 2: wrong.stats = test::AnyFunction(&WrongStats); break;
        case 3: wrong.loadGame = test::AnyFunction(&WrongLoadGame); break;
        case 4: wrong.connection = test::AnyFunction(&WrongConnection); break;
        default: wrong.briefing = test::AnyFunction(&WrongBriefing); break;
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
