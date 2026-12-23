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
// The dialogs are real C++ classes: the compiler destroys their members and
// bases.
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
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/difftest.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace s3re::game::credits {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/credits_layout.cpp
void* __fastcall Credits_CreditsView_ClearSurface(s3re::game::credits::CreditsView* self, void*);
void* __fastcall Credits_TextStueck_Destroy(s3re::game::credits::TextPiece* self, void*);
}  // namespace s3re::game::credits

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vectors_*.cpp
std::uint32_t __fastcall VectorDestructor_49b7f0(VectorBase* self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_414770(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Destroy(watcom::VectorBase* self, void*);
// framework/win32_cdaudio.cpp
// ui/menu_dialog_destructors_large.cpp
// ui/screen_element.cpp
// ui/ui_control_destructors.cpp
// ui/ui_group_members.cpp
// ui/ui_list_destructors.cpp

using namespace ui;

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

constexpr std::uintptr_t kCDAudioStop = 0x00615f70;         // Win32::CCDAudio::Stop (ours)
constexpr std::uintptr_t kViewClearSurface = 0x005a4220;    // Credits::CreditsView::ClearSurface (ours)
constexpr std::uintptr_t kTextPieceDestroy = 0x005a19a0;    // Credits::TextStueck::~TextStueck (ours)
constexpr std::uintptr_t kContainerHook = 0x0059f200;       // the containers' exception hook (`ret`)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;      // operator delete
constexpr std::uintptr_t kConnectionDialogDestroy = 0x0047d7a0;  // CConnectionDialog::~CConnectionDialog

void GameDelete(void* block) {
    msvc6::GameOperatorDelete(block);
}

}  // namespace

CMessageBox::~CMessageBox() noexcept(false) {
    S3RE_PART_FUNCTION("@CMessageBox_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCMessageBox_group);
    S3RE_ORIGINAL_VTABLE(this, kCMessageBox);
    S3RE_ORIGINAL_VTABLE(Element(), kCMessageBox_element);
    delete text_control;  // (the input field stays)
    delete cancel_button;
    delete ok_button;
}

extern "C" void __fastcall CMessageBox_DestroyPart(ui::ElementThis<CMessageBox>* self) noexcept(false);

// Purpose: Destroys a message box: its owned objects, then its controls.
void __fastcall CMessageBox_Destroy(ui::ElementThis<CMessageBox>* self, void*) {
    CMessageBox_DestroyPart(self);
}

CCreditsDialog::~CCreditsDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CCreditsDialog_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCCreditsDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCCreditsDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCCreditsDialog_element);
    g_cdAudio.get().Stop();
    S3RE_CALL(kViewClearSurface, game::credits::Credits_CreditsView_ClearSurface)(&view, nullptr);
}

extern "C" void __fastcall CCreditsDialog_DestroyPart(ui::ElementThis<CCreditsDialog>* self) noexcept(false);

// Purpose: Destroys the credits screen: stops its music, frees the
// scrolling text and its surface, then its controls.
void __fastcall CCreditsDialog_Destroy(ui::ElementThis<CCreditsDialog>* self, void*) {
    CCreditsDialog_DestroyPart(self);
}

credits::CreditsView::~CreditsView() noexcept(false) {
    if (text.scroller != nullptr) {
        watcom::ErrorHook(&text.scroller->timer);
        GameDelete(text.scroller);
    }
    if (TextPiece* const piece = text.layout.head; piece != nullptr) {
        S3RE_CALL(kTextPieceDestroy, Credits_TextStueck_Destroy)(piece, nullptr);
        GameDelete(piece);
    }
}

// Purpose: Destroys the credits' scrolling text view (its text block and
// text piece).
void __fastcall CreditsView_Destroy(credits::CreditsView* self, void*) {
    self->~CreditsView();
}

CGameStatsDialog::~CGameStatsDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CGameStatsDialog_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCGameStatsDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCGameStatsDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCGameStatsDialog_element);
}

extern "C" void __fastcall CGameStatsDialog_DestroyPart(ui::ElementThis<CGameStatsDialog>* self) noexcept(false);

// Purpose: Destroys the game statistics dialog's controls.
void __fastcall CGameStatsDialog_Destroy(ui::ElementThis<CGameStatsDialog>* self, void*) {
    CGameStatsDialog_DestroyPart(self);
}

CCampaignEndDialog::~CCampaignEndDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CCampaignEndDialog_DestroyPart@4");
}

extern "C" void __fastcall CCampaignEndDialog_DestroyPart(ui::ElementThis<CCampaignEndDialog>* self) noexcept(false);

// Purpose: Destroys the campaign end dialog's controls.
void __fastcall CCampaignEndDialog_Destroy(ui::ElementThis<CCampaignEndDialog>* self, void*) {
    CCampaignEndDialog_DestroyPart(self);
}

CBriefingDialog::~CBriefingDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CBriefingDialog_DestroyPart@4");
}

extern "C" void __fastcall CBriefingDialog_DestroyPart(ui::ElementThis<CBriefingDialog>* self) noexcept(false);

// Purpose: Destroys the mission briefing dialog's buttons and text views.
void __fastcall CBriefingDialog_Destroy(ui::ElementThis<CBriefingDialog>* self, void*) {
    CBriefingDialog_DestroyPart(self);
}

CLoadGameDialog::~CLoadGameDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CLoadGameDialog_DestroyPart@4");
}

extern "C" void __fastcall CLoadGameDialog_DestroyPart(ui::ElementThis<CLoadGameDialog>* self) noexcept(false);

// Purpose: Destroys the load game dialog's controls and lists.
void __fastcall CLoadGameDialog_Destroy(ui::ElementThis<CLoadGameDialog>* self, void*) {
    CLoadGameDialog_DestroyPart(self);
}

// Purpose: Destroys (and with flag bit 0 frees) a network connection dialog.
CConnectionDialog* __fastcall CConnectionDialog_ScalarDeletingDestructor(ui::ElementThis<CConnectionDialog>* element, void*,
                                                                   std::uint32_t flags) {
    auto* const dialog = ObjectFromElement<CConnectionDialog>(element);
    dialog->Destroy();
    reinterpret_cast<ui::CScreenElement*>(element)->Destroy();
    if ((flags & 1) != 0) {
        GameDelete(dialog);
    }
    return dialog;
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

constexpr std::uintptr_t kElementDestroy = 0x004156b0;      // CScreenElement::~CScreenElement (ours)

namespace kit = ui::kit;
using kit::kThis;

void Setup(test::Rng& r, std::uint8_t* b) {
    const auto maybe = [&](std::size_t at, std::size_t target) {
        if (r.Chance(1, 4)) {
            kit::Put(b, at, 0);
        } else {
            kit::Link(b, at, target);
        }
    };
    // The credits view's members: pointers into the buffer or 0 (the stubs
    // record them).
    maybe(kThis + kViewTextBlock, 0x2b00);
    maybe(kThis + kViewTextPiece, 0x2c00);
}

struct Functions {
    Member1 connection = test::AnyFunction(&CConnectionDialog_ScalarDeletingDestructor);
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    kit::Stubs stubs;
    stubs.This<kTextPieceDestroy, 0>()
        .This<kContainerHook, 0>()
        .This<kElementDestroy, 0>()
        .Cdecl<kOperatorDelete, 1>()
        .This<kConnectionDialogDestroy, 0>();
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    const auto pair = [&](const char* name, Member0 original, Member0 ours, std::uint32_t mask) {
        kit::Compare(
            ctx, name, cases, Setup, [&](std::uintptr_t base, test::Rng& r) { return m0(original, base, r); },
            [&](std::uintptr_t base, test::Rng& r) { return m0(ours, base, r); }, mask);
    };
    pair("~CreditsView", static_cast<Member0>(test::AnyFunction(Original_CreditsView_Destroy)),
         static_cast<Member0>(test::AnyFunction(&CreditsView_Destroy)), 0);
    kit::Compare(
        ctx, "CConnectionDialog deleting", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_CConnectionDialog_ScalarDeletingDestructor(reinterpret_cast<ui::ElementThis<CConnectionDialog>*>(base + kThis), nullptr, r.Below(4));
        },
        [&](std::uintptr_t base, test::Rng& r) { return f.connection(base + kThis, nullptr, r.Below(4)); });
}

// The destructors of the dialogs that are real C++ classes: each dialog
// built for real, its members' texts and tooltips made up
// (built_dialog_test_kit.h).
struct BuiltDialogs {
    decltype(&CMessageBox_Destroy) messageBox = &CMessageBox_Destroy;
    decltype(&CCreditsDialog_Destroy) credits = &CCreditsDialog_Destroy;
    decltype(&CCampaignEndDialog_Destroy) campaignEnd = &CCampaignEndDialog_Destroy;
    decltype(&CBriefingDialog_Destroy) briefing = &CBriefingDialog_Destroy;
    decltype(&CGameStatsDialog_Destroy) stats = &CGameStatsDialog_Destroy;
    decltype(&CLoadGameDialog_Destroy) loadGame = &CLoadGameDialog_Destroy;
};

void CompareBuilt(test::Context& ctx, const BuiltDialogs& ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<0x00416870, 0>()     // Dialog::Surface
        .This<0x005a3fc0, 1>()       // Credits::CreditsView::Init
        .This<0x00413be0, 0>()       // GameConfig::GfxGroup61
        .This<0x00615ea0, 2>()       // Win32::CCDAudio::Play
        .This<kCDAudioStop, 0>()
        .This<kTextPieceDestroy, 0>()
        .This<kContainerHook, 0>()
        .This<0x00423ab0, 4>()       // CListView::AddColumn
        .This<0x00423d30, 5>()       // CListView::AddColumnWithTextId
        .This<0x0047a7b0, 0>();      // CLoadGameDialog::FillList
    kit::CompareDialogDestructors<CMessageBox>(
        ctx, "~CMessageBox", cases, Original_CMessageBox_Destroy, ours.messageBox,
        [](test::Rng& r, CMessageBox* dialog) {
            static const msvc6::String title{};
            static msvc6::String text{};
            dialog->Construct(nullptr, &title, &text, r.Below(64), 1);
        },
        [](kit::MadeUp& madeUp, test::Rng&, CMessageBox* dialog) {
            madeUp.Members(*dialog->text_control);
            if (dialog->ok_button != nullptr) {
                madeUp.Members(*dialog->ok_button);
            }
            if (dialog->cancel_button != nullptr) {
                madeUp.Members(*dialog->cancel_button);
            }
        });
    kit::CompareDialogDestructors<CCreditsDialog>(
        ctx, "~CCreditsDialog", cases, Original_CCreditsDialog_Destroy, ours.credits,
        [](test::Rng&, CCreditsDialog* dialog) { dialog->Construct(nullptr, 1); },
        [](kit::MadeUp& madeUp, test::Rng& r, CCreditsDialog* dialog) {
            // (the stubs only record these two)
            auto* const block = reinterpret_cast<std::uint8_t*>(dialog + 1);
            dialog->view.text.scroller = r.Chance(1, 4) ? nullptr : reinterpret_cast<credits::Scroller*>(block + 0x100);
            dialog->view.text.layout.head =
                r.Chance(1, 4) ? nullptr : reinterpret_cast<credits::TextPiece*>(block + 0x200);
            madeUp.Members(dialog->close_button);
        });
    kit::CompareDialogDestructors<CCampaignEndDialog>(
        ctx, "~CCampaignEndDialog", cases, Original_CCampaignEndDialog_Destroy, ours.campaignEnd,
        [](test::Rng&, CCampaignEndDialog* dialog) { dialog->Construct(nullptr, nullptr, 0, 1); },
        [](kit::MadeUp& madeUp, test::Rng&, CCampaignEndDialog* dialog) { madeUp.Members(dialog->close_button); });
    kit::CompareDialogDestructors<CBriefingDialog>(
        ctx, "~CBriefingDialog", cases, Original_CBriefingDialog_Destroy, ours.briefing,
        [](test::Rng&, CBriefingDialog* dialog) {
            static const msvc6::String text{};
            dialog->Construct(nullptr, nullptr, &text, &text, 1);
        },
        [](kit::MadeUp& madeUp, test::Rng&, CBriefingDialog* dialog) {
            madeUp.Members(dialog->text_view);
            madeUp.Members(dialog->title_view);
            madeUp.Members(dialog->ok_button);
            madeUp.Members(dialog->back_button);
        });
    PlayerInfo saved[20];  // (no players: an empty list)
    std::memcpy(saved, &g_playerInfo.get(), sizeof(saved));
    std::memset(&g_playerInfo.get(), 0, sizeof(saved));
    kit::CompareDialogDestructors<CGameStatsDialog>(
        ctx, "~CGameStatsDialog", cases, Original_CGameStatsDialog_Destroy, ours.stats,
        [](test::Rng&, CGameStatsDialog* dialog) { dialog->Construct(nullptr, 1); },
        [](kit::MadeUp& madeUp, test::Rng&, CGameStatsDialog* dialog) {
            madeUp.Members(dialog->title);
            madeUp.Members(dialog->list);
            madeUp.Members(dialog->close_button);
        });
    std::memcpy(&g_playerInfo.get(), saved, sizeof(saved));
    kit::CompareDialogDestructors<CLoadGameDialog>(
        ctx, "~CLoadGameDialog", cases, Original_CLoadGameDialog_Destroy, ours.loadGame,
        [](test::Rng&, CLoadGameDialog* dialog) { dialog->Construct(nullptr, nullptr, 1); },
        [](kit::MadeUp& madeUp, test::Rng& r, CLoadGameDialog* dialog) {
            madeUp.Elements(dialog->names);
            dialog->chunks.filled = r.Range(-1, 4);
            dialog->indices.filled = r.Range(-1, 4);
            madeUp.Members(dialog->list);
            madeUp.Members(dialog->load_button);
            madeUp.Members(dialog->title);
            madeUp.Members(dialog->saved_games_button);
            madeUp.Members(dialog->campaigns_button);
        });
}

// Deliberately wrong versions for the self-check.
void __fastcall WrongMessageBox(ui::ElementThis<CMessageBox>* self, void* edx) {
    auto* const dialog = ObjectFromElement(self);
    std::swap(dialog->cancel_button, dialog->ok_button);  // the other order
    CMessageBox_Destroy(self, edx);
}
void __fastcall WrongCredits(ui::ElementThis<CCreditsDialog>* self, void* edx) {
    ObjectFromElement(self)->view.text.scroller = nullptr;  // forgotten
    CCreditsDialog_Destroy(self, edx);
}
void __fastcall WrongCampaignEnd(ui::ElementThis<CCampaignEndDialog>* self, void* edx) {
    ObjectFromElement(self)->close_button.tooltip = nullptr;  // forgotten
    CCampaignEndDialog_Destroy(self, edx);
}
void __fastcall WrongBriefing(ui::ElementThis<CBriefingDialog>* self, void* edx) {
    msvc6::detail::Clear(&ObjectFromElement(self)->back_button.text);  // leaked
    CBriefingDialog_Destroy(self, edx);
}
void __fastcall WrongStats(ui::ElementThis<CGameStatsDialog>* self, void* edx) {
    msvc6::detail::Clear(&ObjectFromElement(self)->title.text);  // leaked
    CGameStatsDialog_Destroy(self, edx);
}
void __fastcall WrongLoadGame(ui::ElementThis<CLoadGameDialog>* self, void* edx) {
    ObjectFromElement(self)->indices.data = nullptr;  // leaked
    CLoadGameDialog_Destroy(self, edx);
}
CConnectionDialog* __fastcall WrongConnection(ui::ElementThis<CConnectionDialog>* element, void* edx, std::uint32_t flags) {
    return CConnectionDialog_ScalarDeletingDestructor(element, edx, flags != 0 ? 1 : 0);  // the whole flags
}

}  // namespace

S3RE_TEST(MenuDialogDestructors_MatchOriginal) {
    CompareAll(ctx, Functions{}, 200);
    CompareBuilt(ctx, BuiltDialogs{}, 400);
}

S3RE_TEST(MenuDialogDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 7; ++k) {
        Functions wrong;
        BuiltDialogs wrongBuilt;
        switch (k) {
        case 0: wrong.connection = test::AnyFunction(&WrongConnection); break;
        case 1: wrongBuilt.messageBox = &WrongMessageBox; break;
        case 2: wrongBuilt.credits = &WrongCredits; break;
        case 3: wrongBuilt.campaignEnd = &WrongCampaignEnd; break;
        case 4: wrongBuilt.stats = &WrongStats; break;
        case 5: wrongBuilt.loadGame = &WrongLoadGame; break;
        default: wrongBuilt.briefing = &WrongBriefing; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        if (k < 1) {
            CompareAll(probe, wrong, 100);
        } else {
            CompareBuilt(probe, wrongBuilt, 100);
        }
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong version %d not detected", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
