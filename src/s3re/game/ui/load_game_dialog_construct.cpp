// Menus::priv::CLoadGameDialog::CLoadGameDialog (0x0047a320;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, drawThread,
// mostDerived) ret 0xc. EAX = this.
//
//   most derived: vbptrs +4 = 0x657e90, +0x3c = 0x657e88, the virtual base
//     CScreenElement() 0x415610 at +0x914 (EH state 0 with the base flag);
//   CDialog(ScaleBy4(0, 0, 200, 150), background, 0) 0x427850, the
//     background CGraphicsData::GuiImagePointer 0x5fac70 (0x20012) on
//     graphicsData (the result in mostDerived's argument slot in the
//     original, a local in ours); +0xc4 = graphicsData, +0xc0 = drawThread
//     (state 1);
//   three inlined Watcom vectors, capacity 10, grow 5: +0xc8
//     WCValOrderedVector<String> (16-byte elements; states 2/3), +0xe4
//     WCValOrderedVector<GameChunkDescription> (0x120; states 4/5), +0x100
//     WCValOrderedVector<int> (4; states 6/7); +0x11c (campaign tab) = 0;
//   CListView +0x120 (ScaleBy4(50, 25, 150, 135), 4, -1, 1) 0x423540
//     (state 8); CTextButton +0x6dc (ScaleBy4(170, 139, 195, 145), 0x900d6,
//     0, 0x20001, 1) 0x41b640 (9); CStaticText +0x770 (ScaleBy4(78, 7, 130,
//     13), 0x900e8, 0x24) 0x41c680 (10); CTextButtons +0x7b4 "Saved Games"
//     (ScaleBy4(160, 25, 185, 31), 0x90125, 1, 0x20001, 1; 11) and +0x848
//     "Campaigns" (ScaleBy4(160, 35, 185, 41), 0x90124, 1, ...; 12);
//   functors: +0x8e0 CSelectFunctor<CLoadGameDialog> (OnEntryChosen
//     0x47a860), +0x8f8 CDefaultFunctor<CLoadGameDialog> (OnTabButton
//     0x47a7d0), each {vtable, this, member pointer, 0, 0};
//   the vtables (+0 0x657e54, +0x38 0x657e48, element 0x657dc4) and the
//     vtordisp (displacement - 0x910);
//   +0x720 = 1 (button +0x6dc's result); the list's columns 0x900e5 and
//     0x900e6 (AddColumnWithTextId(id, 0, 200, 0, 0) 0x423d30), its tooltip
//     0x9010e (0x418330), its select functor +0x1d4 = +0x8e0, its element's
//     slot 6 (+0x18) with 1; the static text SetFontType(7) 0x41ca60 and
//     SetFormat(0x25) 0x41ca50; both tab buttons' functors (+0x7ec, +0x880)
//     = +0x8f8; SetChecked 0x41aa20 +0x7b4 (!campaign), +0x848 (campaign);
//   AddChild 0x416f10 on the group part: the elements of +0x7b4 and
//     +0x848, the static text +0x770 itself (not its element), the
//     elements of the list and of +0x6dc; then FillList 0x47a7b0.
// The SetChecked arguments are bytes (`sete al` / `mov cl`) whose upper
// bytes are register leftovers; SetChecked reads only the low byte, ours
// passes 0 above it.
// Unwinding (funcinfo 0x677618): 12 ~CTextButton 0x439520 +0x848, 11 the
// same +0x7b4, 10 ~CStaticText 0x41c580 +0x770, 9 ~CTextButton +0x6dc,
// 8 ~CListView 0x441700 +0x120, 7 ~WCValOrderedVector<int> 0x437570 +0x100,
// 6 the bare vector's 0x423a10 on +0x100 (its allocation), 5
// ~WCValOrderedVector<GameChunkDescription> 0x4990c0 +0xe4, 4 0x423a10
// +0xe4, 3 ~WCValOrderedVector<String> 0x409d50 +0xc8, 2 0x423a10 +0xc8,
// 1 ~CDialog 0x42a0a0 +0xc4, 0 with the base built ~CScreenElement 0x4156b0
// +0x914. Ours does the same in a __finally.

#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// ui/controls.cpp
std::uintptr_t __fastcall CStaticText_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t font);
std::uintptr_t __fastcall CTextButton_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/load_game_dialog_members.cpp
std::uint32_t __fastcall LoadGameDialog_FillList(std::uintptr_t self, void*);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
std::uintptr_t __fastcall CListView_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t lineHeight, std::uint32_t mostDerived);
// ui/ui_control_members.cpp
std::uint32_t __fastcall CControl_SetTooltipTextId(ui::CControl* self, void*, std::uint32_t textId);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CStaticText_SetFormat(ui::CStaticText* self, void*, std::uint32_t format);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, std::uint32_t child);
// ui/ui_list_view_columns.cpp
void __fastcall CListView_AddColumnWithTextId(std::uintptr_t self, void*, std::uint32_t textId, std::uint32_t type,
                                              std::uint32_t width, std::uint32_t a, std::uint32_t listener);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetFontType(ui::CStaticText* self, void*, std::uint32_t fontType);

namespace {

using namespace ui::dialog;

constexpr std::uintptr_t kElementConstruct = 0x00415610;    // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);      // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;     // CDialog::CDialog
S3RE_CODE_CONSTANT std::uintptr_t kDialogDestroy = S3RE_CODE(0x0042a0a0, CDialog_Destroy);       // CDialog::~CDialog
constexpr std::uintptr_t kGuiImage = 0x005fac70;            // CGraphicsData::GuiImagePointer
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;            // Lobby_ScaleBy4 (rect from 4-pixel units)
S3RE_CODE_CONSTANT std::uintptr_t kVectorBaseDestroy = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);   // the vector base's destructor (folded)
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);  // ~WCValOrderedVector<String>
S3RE_CODE_CONSTANT std::uintptr_t kChunkVectorDestroy = S3RE_CODE(0x004990c0, VectorDestructor_4990c0);  // ~WCValOrderedVector<GameChunkDescription>
S3RE_CODE_CONSTANT std::uintptr_t kIntVectorDestroy = S3RE_CODE(0x00437570, VectorDestructor_437570);    // ~WCValOrderedVector<int>
constexpr std::uintptr_t kListViewConstruct = 0x00423540;   // CListView::CListView
S3RE_CODE_CONSTANT std::uintptr_t kListViewDestroy = S3RE_CODE(0x00441700, CompleteDestructor_441700);     // CListView's destructor
constexpr std::uintptr_t kButtonConstruct = 0x0041b640;     // CTextButton::CTextButton (text id)
S3RE_CODE_CONSTANT std::uintptr_t kButtonDestroy = S3RE_CODE(0x00439520, CompleteDestructor_439520);       // ~CTextButton
constexpr std::uintptr_t kStaticTextConstruct = 0x0041c680;  // CStaticText::CStaticText (text id)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);   // ~CStaticText
constexpr std::uintptr_t kAddColumn = 0x00423d30;           // CListView::AddColumnWithTextId
constexpr std::uintptr_t kSetTooltip = 0x00418330;          // CControl::SetTooltipTextId
constexpr std::uintptr_t kSetFontType = 0x0041ca60;         // CStaticText::SetFontType
constexpr std::uintptr_t kSetFormat = 0x0041ca50;           // CStaticText::SetFormat
S3RE_CODE_CONSTANT std::uintptr_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);          // CButton::SetChecked
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;       // CScreenGroup::AddChild
constexpr std::uintptr_t kFillList = 0x0047a7b0;            // CLoadGameDialog::FillList
S3RE_CODE_CONSTANT std::uint32_t kOnEntryChosen = S3RE_CODE(0x0047a860, CLoadGameDialog_OnEntryChosen);        // CLoadGameDialog::OnEntryChosen (functor target)
S3RE_CODE_CONSTANT std::uint32_t kOnTabButton = S3RE_CODE(0x0047a7d0, LoadGameDialog_OnTabButton);          // CLoadGameDialog::OnTabButton (functor target)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphicsData = 0xc4;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kNames = 0xc8;      // WCValOrderedVector<String>
constexpr std::size_t kChunks = 0xe4;     // WCValOrderedVector<GameChunkDescription>
constexpr std::size_t kIndices = 0x100;   // WCValOrderedVector<int>
constexpr std::size_t kCampaignTab = 0x11c;
constexpr std::size_t kList = 0x120;
constexpr std::size_t kListSelectFunctor = 0x1d4;  // the list's +0xb4
constexpr std::size_t kLoadButton = 0x6dc;
constexpr std::size_t kLoadButtonResult = 0x720;   // its +0x44
constexpr std::size_t kTitle = 0x770;
constexpr std::size_t kSavedGamesButton = 0x7b4;
constexpr std::size_t kSavedGamesFunctor = 0x7ec;  // its +0x38
constexpr std::size_t kCampaignsButton = 0x848;
constexpr std::size_t kCampaignsFunctor = 0x880;   // its +0x38
constexpr std::size_t kSelectFunctor = 0x8e0;
constexpr std::size_t kTabFunctor = 0x8f8;
constexpr std::size_t kElement = 0x914;
constexpr std::int32_t kVtorDispBase = 0x910;

constexpr std::uint32_t kBackgroundImage = 0x20012;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kLoadText = 0x900d6;          // raw-ok: a text id
constexpr std::uint32_t kTitleText = 0x900e8;         // raw-ok: a text id
constexpr std::uint32_t kSavedGamesText = 0x90125;    // raw-ok: a text id
constexpr std::uint32_t kCampaignsText = 0x90124;     // raw-ok: a text id
constexpr std::uint32_t kNameColumnText = 0x900e5;    // raw-ok: a text id
constexpr std::uint32_t kSecondColumnText = 0x900e6;  // raw-ok: a text id
constexpr std::uint32_t kListTooltip = 0x9010e;       // raw-ok: a text id
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kSlotShow = 6;  // the element's virtual slot 6 (+0x18)

S3RE_CODE_CONSTANT UnwindEntry kUnwindMap[] = {
    {-1, kElementDestroy, kElement, true},       // 0
    {0, kDialogDestroy, kDialogEnd, false},      // 1
    {1, kVectorBaseDestroy, kNames, false},      // 2
    {1, kStringVectorDestroy, kNames, false},    // 3
    {3, kVectorBaseDestroy, kChunks, false},     // 4
    {3, kChunkVectorDestroy, kChunks, false},    // 5
    {5, kVectorBaseDestroy, kIndices, false},    // 6
    {5, kIntVectorDestroy, kIndices, false},     // 7
    {7, kListViewDestroy, kList, false},         // 8
    {8, kButtonDestroy, kLoadButton, false},     // 9
    {9, kStaticTextDestroy, kTitle, false},      // 10
    {10, kButtonDestroy, kSavedGamesButton, false},  // 11
    {11, kButtonDestroy, kCampaignsButton, false},   // 12
};

// A member functor {vtable, dialog, member pointer (3 dwords)}.
void StoreFunctor(std::uintptr_t self, std::size_t offset, std::uint32_t vtable, std::uint32_t member) {
    Field(self, offset + 4) = static_cast<std::uint32_t>(self);
    Field(self, offset) = vtable;
    Field(self, offset + 8) = member;
    Field(self, offset + 12) = 0;
    Field(self, offset + 16) = 0;
}

}  // namespace

std::uintptr_t __fastcall CLoadGameDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                                    std::uint32_t drawThread, std::uint32_t mostDerived);
using LoadGameConstructFn = decltype(&CLoadGameDialog_Construct);

S3RE_HOOK(0x0047a320, CLoadGameDialog_Construct, LoadGameConstructFn, Original_CLoadGameDialog_Construct,
          CLoadGameDialog_Construct);

// Purpose: Builds the "load game" screen: a list of savegames or campaigns
// with two tab buttons to switch between them and a load button.
std::uintptr_t __fastcall CLoadGameDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                    std::uint32_t drawThread, std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCLoadGameDialog;
            Field(self, kGroupVbPtr) = vbtables::kCLoadGameDialog_group;
            CallThis(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        RECT rect{};
        const auto scale = [&](std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
            return CallThis(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450), self, &rect, x, y, right, bottom);
        };
        std::uint32_t backgroundSlot = 0;
        const std::uint32_t background = *reinterpret_cast<const std::uint32_t*>(CallThis(
            S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), graphicsData, &backgroundSlot, kBackgroundImage));
        const RECT bounds = *reinterpret_cast<const RECT*>(scale(0, 0, 200, 150));
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, bounds, background, 0);
        Field(self, kGraphicsData) = graphicsData;
        Field(self, kDrawThread) = drawThread;
        state = 1;

        state = 2;
        ConstructVectorAt(self + kNames, kVectorCapacity, 16, kVectorGrow, vtables::kWCBareVectorBase_String,
                          vtables::kWCValOrderedVector_String);
        state = 3;
        state = 4;
        ConstructVectorAt(self + kChunks, kVectorCapacity, 0x120, kVectorGrow,
                          vtables::kWCBareVectorBase_GameChunkDescription,
                          vtables::kWCValOrderedVector_GameChunkDescription);
        state = 5;
        state = 6;
        ConstructVectorAt(self + kIndices, kVectorCapacity, 4, kVectorGrow, vtables::kWCBareVectorBase_int,
                          vtables::kWCValOrderedVector_int);
        state = 7;
        Byte(self, kCampaignTab) = 0;

        CallThis(S3RE_CALL(kListViewConstruct, CListView_Construct), self + kList, scale(50, 25, 150, 135), 4, -1, 1);
        state = 8;
        CallThis(S3RE_CALL(kButtonConstruct, CTextButton_ConstructTextId), self + kLoadButton,
                 scale(170, 139, 195, 145), kLoadText, 0, kButtonStyle, 1);
        state = 9;
        CallThis(S3RE_CALL(kStaticTextConstruct, CStaticText_ConstructTextId), self + kTitle, scale(78, 7, 130, 13),
                 kTitleText, 0x24);
        state = 10;
        CallThis(S3RE_CALL(kButtonConstruct, CTextButton_ConstructTextId), self + kSavedGamesButton,
                 scale(160, 25, 185, 31), kSavedGamesText, 1, kButtonStyle, 1);
        state = 11;
        CallThis(S3RE_CALL(kButtonConstruct, CTextButton_ConstructTextId), self + kCampaignsButton,
                 scale(160, 35, 185, 41), kCampaignsText, 1, kButtonStyle, 1);
        state = 12;

        StoreFunctor(self, kSelectFunctor, vtables::kLoadGameSelectFunctor, kOnEntryChosen);
        StoreFunctor(self, kTabFunctor, vtables::kLoadGameDefaultFunctor, kOnTabButton);
        StoreDialogVtables(self, vtables::kCLoadGameDialog, vtables::kCLoadGameDialog_group,
                           vtables::kCLoadGameDialog_element, kVtorDispBase);
        Field(self, kLoadButtonResult) = 1;

        CallThis(S3RE_CALL(kAddColumn, CListView_AddColumnWithTextId), self + kList, kNameColumnText, 0, 200, 0, 0);
        CallThis(S3RE_CALL(kAddColumn, CListView_AddColumnWithTextId), self + kList, kSecondColumnText, 0, 200, 0, 0);
        CallThis(S3RE_CALL(kSetTooltip, CControl_SetTooltipTextId), self + kList, kListTooltip);
        Field(self, kListSelectFunctor) = static_cast<std::uint32_t>(self + kSelectFunctor);
        CallVirtual(ElementAt(self + kList + 4), kSlotShow, 1);
        CallThis(S3RE_CALL(kSetFontType, CStaticText_SetFontType), self + kTitle, 7);
        CallThis(S3RE_CALL(kSetFormat, CStaticText_SetFormat), self + kTitle, 0x25);
        Field(self, kSavedGamesFunctor) = static_cast<std::uint32_t>(self + kTabFunctor);
        Field(self, kCampaignsFunctor) = static_cast<std::uint32_t>(self + kTabFunctor);
        const std::uint8_t campaign = Byte(self, kCampaignTab);
        CallThis(kSetChecked, self + kSavedGamesButton, static_cast<std::uint32_t>(campaign == 0 ? 1 : 0));
        CallThis(kSetChecked, self + kCampaignsButton, static_cast<std::uint32_t>(Byte(self, kCampaignTab)));

        const std::uintptr_t group = self + kGroupPart;
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kSavedGamesButton));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kCampaignsButton));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kTitle);
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kList));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kLoadButton));
        CallThis(S3RE_CALL(kFillList, LoadGameDialog_FillList), self);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(self, state, builtBase, kUnwindMap);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): every callee a recording stub, also
// operator new (a value fixed by the call, null in some cases);
// GuiImagePointer writes a value to its result and returns it, ScaleBy4
// fills its rect from its arguments and returns it. SetChecked records only
// its argument's low byte. The vbptrs point at vbtables in the buffer
// (their elements fake objects whose virtual slots record) or, for the
// dialog's own, at the class's. One case in three makes the n-th recorded
// call throw a game exception (Win32::ThrowOutOfMemory, real): the unwind
// actions are compared through the destructor stubs' calls.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;

int g_calls = 0;
int g_throwAt = -1;
int g_nullNew = -1;
alignas(16) std::uint8_t g_arena[0x10000];
std::uint32_t g_arenaUsed = 0;
bool g_throwing = false;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    if (g_calls++ == g_throwAt) {
        g_throwing = true;  // the exception's own allocations always succeed
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
    if (call.callee == kGuiImage) {
        *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(raw[0])) = 0x5000u + raw[1];
        return raw[0];
    }
    if (call.callee == kScaleBy4) {
        auto* rect = reinterpret_cast<RECT*>(static_cast<std::uintptr_t>(raw[0]));
        rect->left = static_cast<LONG>(raw[1] * 4);
        rect->top = static_cast<LONG>(raw[2] * 4);
        rect->right = static_cast<LONG>(raw[3] * 4);
        rect->bottom = static_cast<LONG>(raw[4] * 4);
        return raw[0];
    }
    if (call.callee == kOperatorNew) {
        // A real block (the thrown exception's strings use it too), the same
        // in both runs; null for the chosen call.
        if ((!g_throwing && g_calls == g_nullNew + 1) || g_arenaUsed + raw[0] > sizeof(g_arena)) {
            return 0;
        }
        const std::uint32_t block = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_arena + g_arenaUsed));
        g_arenaUsed += (raw[0] + 15) & ~15u;
        return block;
    }
    return (call.callee * 2654435761u) ^ call.self ^ 0x10u;
}

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return kit::Record(kDialogConstruct, self, values, 6, false);
}

std::uint32_t __fastcall SetCheckedStub(std::uint32_t self, void*, std::uint32_t checked) {
    const std::uint32_t values[1] = {checked & 0xffu};
    return kit::Record(static_cast<std::uint32_t>(kSetChecked), self, values, 1);
}

template <typename Fn>
std::uint32_t Catching(Fn fn) {
    test::CaughtException caught;
    __try {
        fn();
    } __except (test::CatchGameException(GetExceptionInformation(), &caught)) {
        return 0xdead;
    }
    return 0;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    if (r.Chance(1, 2)) {
        kit::Put(b, kThis + kElementVbPtr, vbtables::kCLoadGameDialog);
    } else {
        kit::VbPtr(b, kThis + kElementVbPtr, static_cast<std::int32_t>(kElement - kElementVbPtr), 2);
    }
    kit::FakeObject(b, kThis + kElement);
    kit::VbPtr(b, kThis + kList + 4, 0x40, 3);
    kit::VbPtr(b, kThis + kLoadButton + 4, 0x30, 4);
    kit::VbPtr(b, kThis + kSavedGamesButton + 4, 0x38, 5);
    kit::VbPtr(b, kThis + kCampaignsButton + 4, 0x48, 6);
    if (r.Chance(1, 2)) {
        b[kThis + kCampaignTab] = static_cast<std::uint8_t>(r.Below(3));
    }
}

struct Args {
    std::uint32_t graphics, draw, most;
    int throwAt, nullNew;
};
Args Draw(test::Rng& r) {
    Args args{};
    args.graphics = r.Next32();
    args.draw = r.Next32();
    args.most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
    args.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(40)) : -1;
    args.nullNew = r.Chance(1, 3) ? static_cast<int>(r.Below(12)) : -1;
    return args;
}

void CompareAll(test::Context& ctx, LoadGameConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kVectorBaseDestroy, 0>()
        .This<kStringVectorDestroy, 0>()
        .This<kChunkVectorDestroy, 0>()
        .This<kIntVectorDestroy, 0>()
        .This<kListViewDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .This<kStaticTextDestroy, 0>()
        .ThisOut<kGuiImage, 2>()
        .ThisOut<kScaleBy4, 5>()
        .Cdecl<kOperatorNew, 1>()
        .Cdecl<kOperatorDelete, 1>()
        .This<kListViewConstruct, 4>()
        .This<kButtonConstruct, 5>()
        .This<kStaticTextConstruct, 3>()
        .This<kAddColumn, 5>()
        .This<kSetTooltip, 1>()
        .This<kSetFontType, 1>()
        .This<kSetFormat, 1>()
        .This<kGroupAddChild, 1>()
        .This<kFillList, 0>();
    test::ScopedJump dialog(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    test::ScopedJump setChecked(kSetChecked, reinterpret_cast<const void*>(&SetCheckedStub));
    const auto run = [](auto fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            g_calls = 0;
            g_throwAt = args.throwAt;
            g_nullNew = args.nullNew;
            g_arenaUsed = 0;
            g_throwing = false;
            std::uintptr_t eax = 0;
            const std::uint32_t threw =
                Catching([&] { eax = fn(base + kThis, nullptr, args.graphics, args.draw, args.most); });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        };
    };
    kit::Compare(ctx, "CLoadGameDialog", cases, Setup, run(Original_CLoadGameDialog_Construct), run(ours),
                 0xffffffffu, &Effect);
}

// Wrong: the load button's result 2 instead of 1.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t drawThread, std::uint32_t mostDerived) {
    const std::uintptr_t result = CLoadGameDialog_Construct(self, edx, graphicsData, drawThread, mostDerived);
    Field(self, kLoadButtonResult) = 2;
    return result;
}

}  // namespace

S3RE_TEST(LoadGameDialogConstruct_MatchOriginal) {
    CompareAll(ctx, &CLoadGameDialog_Construct, 400);
}

S3RE_TEST(LoadGameDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
