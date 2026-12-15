// Menus::priv::CGameStatsDialog::CGameStatsDialog (0x00491820;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, mostDerived)
// ret 8. EAX = this.
//
//   most derived: vbptrs +4 = 0x658274, +0x3c = 0x65826c, the virtual base
//     CScreenElement() 0x415610 at +0x73c (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0) 0x427850, the background
//     GuiImagePointer 0x5fac70 (0x2000f) on graphicsData; +0xc0 =
//     graphicsData (state 1);
//   CStaticText +0xc4 (string variant 0x41c3e0; ScaleBy4(0, 6, 200, 14),
//     an empty string, 0x24), the string built as string(string(""))
//     inlined: _Tidy 0x402170, assign(chars) 0x4021c0, assign(substr)
//     0x401d60 and the inlined _Tidy(true)s; then the inlined destructor
//     (erase(0, npos) and _Tidy(true));
//   CListView +0x108 (ScaleBy4(4, 21, 196, 145), 4, line height, 1)
//     0x423540, the line height Dialog::GetLineHeight(1) 0x4168d0 on the
//     element + 4, at least 20 (GetLineHeight called a second time when it
//     is); CButton +0x6c4 (rect ScaleBy4(0, 0, 800, 600) by value, 0, 1)
//     0x41a830 (state 10);
//   the vtables (+0 0x658268, +0x38 0x65825c, element 0x6581d8), vtordisp
//     displacement - 0x738;
//   the static text: SetFormat(0x25) 0x41ca50, SetFontType(9) 0x41ca60,
//     SetTextId 0x41c9f0 by g_gameOutcome (1: 0x900cf "won", 0: 0x900d0,
//     otherwise 0x900f0);
//   the list's columns: AddColumn 0x423ab0 (0, 16), (5, 16), (5, 24), then
//     AddColumnWithTextId 0x423d30 0x900c2 (0, 112), 0x900c3 (7, 80),
//     0x900c4..0x900cb (7, 64);
//   the column maxima: for the 20 entries of g_playerInfo that have a row
//     (+4 != 0), the largest of each of the nine statistics (+0x20..+0x40,
//     unsigned, starting from 1);
//   per such entry (row = +4 - 1): lines added (AddLine(line height, 0)
//     0x4240f0) until GetLineCount 0x424580 reaches +4; SetCellText 0x4245c0
//     (row, 0, the row number as "%i" text, built like the empty string
//     above, then destroyed inline); SetCellFrame 0x424ab0 (row, 2,
//     0x2000d, 2 * +0x18, 0); SetCellText (row, 3, the name +8);
//     SetCellProgress 0x424d70 (row, 4..12, maximum, statistic);
//   the list element's slot 6 (+0x18) with 1, +0x708 = 2 (the button's
//     result); AddChild 0x416f10: the static text itself, the list's and
//     the button's elements; SetDefaultButton / SetCancelButton(+0x6c4).
// The local strings' allocator byte is an unwritten byte of the original's
// frame (esp+0x13); ours 0 (docs/reimplementation_notes.md, "Uninitialized
// stack data in general"): the strings are locals, the byte is never read.
// The original builds the strings from the constant "" (0x7a7868) and the
// sprintf buffer with a branch for a null text that is never taken; ours
// leaves it out.
// Unwinding (funcinfo 0x67a1c8): 15 the number string (_Tidy_free
// 0x401d20) -> 10, 14 the same (~string 0x401b60) -> 10, 13/12/11 the
// temporaries and the number string (_Tidy_free) -> 10, 10 ~CButton
// 0x476ef0 +0x6c4, 9 ~CListView 0x441700 +0x108, 8 the string -> 7, 7
// ~CStaticText 0x41c580 +0xc4 -> 1, 5 the string (~string) -> 1, 4/3/2 the
// temporaries and the string, 1 ~CDialog 0x42a0a0 +0xc4, 0 with the base
// built ~CScreenElement 0x4156b0 +0x73c. Ours the same in a __finally.

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// ui/controls.cpp
std::uintptr_t __fastcall CButton_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t toggle,
                                            std::uint32_t mostDerived);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
std::uintptr_t __fastcall CListView_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t lineHeight, std::uint32_t mostDerived);
// ui/ui_dialog_fonts.cpp
std::int32_t __fastcall Dialog_GetLineHeight(void*, void*, std::uint32_t);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CDialog_SetCancelButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CDialog_SetDefaultButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CListView_GetLineCount(std::uintptr_t self, void*);
std::uint32_t __fastcall CStaticText_SetFormat(ui::CStaticText* self, void*, std::uint32_t format);
std::uint32_t __fastcall CStaticText_SetTextId(ui::CStaticText* self, void*, std::uint32_t textId);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, std::uint32_t child);
// ui/ui_list_view_cells.cpp
void __fastcall CListView_SetCellProgress(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                          std::uint32_t maximum, std::uint32_t value);
// ui/ui_list_view_columns.cpp
void __fastcall CListView_AddColumn(std::uintptr_t self, void*, std::uint32_t type, std::uint32_t width,
                                    std::uint32_t a, std::uint32_t listener);
void __fastcall CListView_AddColumnWithTextId(std::uintptr_t self, void*, std::uint32_t textId, std::uint32_t type,
                                              std::uint32_t width, std::uint32_t a, std::uint32_t listener);
// ui/ui_list_view_lines.cpp
std::uint32_t __fastcall CListView_AddLine(std::uintptr_t self, void*, std::uint32_t height, std::uint32_t flag);
// ui/ui_list_view_setters.cpp
void __fastcall CListView_SetCellFrame(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                       std::uint32_t a, std::uint32_t b, std::uint32_t c);
void __fastcall CListView_SetCellText(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                      const msvc6::String* text);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetFontType(ui::CStaticText* self, void*, std::uint32_t fontType);
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kElementConstruct = 0x00415610;    // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);      // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;     // CDialog::CDialog
S3RE_CODE_CONSTANT std::uintptr_t kDialogDestroy = S3RE_CODE(0x0042a0a0, CDialog_Destroy);       // CDialog::~CDialog
constexpr std::uintptr_t kGuiImage = 0x005fac70;            // CGraphicsData::GuiImagePointer
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;            // Lobby_ScaleBy4
constexpr std::uintptr_t kStaticTextConstruct = 0x0041c3e0;  // CStaticText::CStaticText (string)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);   // ~CStaticText
constexpr std::uintptr_t kLineHeight = 0x004168d0;          // Dialog::GetLineHeight
constexpr std::uintptr_t kListViewConstruct = 0x00423540;   // CListView::CListView
S3RE_CODE_CONSTANT std::uintptr_t kListViewDestroy = S3RE_CODE(0x00441700, CompleteDestructor_441700);     // CListView's destructor
constexpr std::uintptr_t kButtonConstruct = 0x0041a830;     // CButton::CButton (rect by value)
S3RE_CODE_CONSTANT std::uintptr_t kButtonDestroy = S3RE_CODE(0x00476ef0, CompleteDestructor_476ef0);       // CButton's destructor
constexpr std::uintptr_t kSetFormat = 0x0041ca50;           // CStaticText::SetFormat
constexpr std::uintptr_t kSetFontType = 0x0041ca60;         // CStaticText::SetFontType
constexpr std::uintptr_t kSetTextId = 0x0041c9f0;           // CStaticText::SetTextId
constexpr std::uintptr_t kAddColumn = 0x00423ab0;           // CListView::AddColumn
constexpr std::uintptr_t kAddColumnWithTextId = 0x00423d30;  // CListView::AddColumnWithTextId
constexpr std::uintptr_t kGetLineCount = 0x00424580;        // CListView::GetLineCount
constexpr std::uintptr_t kAddLine = 0x004240f0;             // CListView::AddLine
constexpr std::uintptr_t kSetCellText = 0x004245c0;         // CListView::SetCellText
constexpr std::uintptr_t kSetCellFrame = 0x00424ab0;        // CListView::SetCellFrame
constexpr std::uintptr_t kSetCellProgress = 0x00424d70;     // CListView::SetCellProgress
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;       // CScreenGroup::AddChild
constexpr std::uintptr_t kSetDefaultButton = 0x00427920;    // CDialog::SetDefaultButton
constexpr std::uintptr_t kSetCancelButton = 0x00427930;     // CDialog::SetCancelButton
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);       // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);      // std::string::_Tidy(true)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kGraphicsData = 0xc0;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kTitle = 0xc4;      // CStaticText
constexpr std::size_t kList = 0x108;      // CListView
constexpr std::size_t kButton = 0x6c4;    // CButton (the whole screen)
constexpr std::size_t kButtonResult = 0x708;  // its +0x44
constexpr std::size_t kElement = 0x73c;
constexpr std::int32_t kVtorDispBase = 0x738;

constexpr std::uint32_t kBackgroundImage = 0x2000f;
constexpr std::uint32_t kFrameImage = 0x2000d;
constexpr std::uint32_t kWonText = 0x900cf;    // raw-ok: a text id
constexpr std::uint32_t kLostText = 0x900d0;   // raw-ok: a text id
constexpr std::uint32_t kOtherText = 0x900f0;  // raw-ok: a text id
constexpr std::uint32_t kFirstStatText = 0x900c4;  // raw-ok: a text id (0x900c4..0x900cb)
constexpr int kStatistics = 9;
constexpr int kPlayers = 20;
constexpr std::int32_t kMinLineHeight = 20;
constexpr std::int32_t kLinePadding = 4;
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 of the inlined copies
constexpr std::uint32_t kSlotShow = 6;

S3RE_CODE_CONSTANT UnwindEntry kObjectUnwind[] = {
    {-1, kElementDestroy, kElement, true},  // 0
    {0, kDialogDestroy, kDialogEnd, false},  // 1
};

// The three local strings of the original (ebp-0x488, -0x470, -0x45c).
struct Frame {
    String text;    // the static text's string, later each row number's
    String chars;   // string(chars)
    String copy;    // string(string(chars))
};

enum Slot : std::uint8_t { kText, kChars, kCopy, kObject };
struct FrameUnwind {
    int toState;
    Slot slot;
    std::uintptr_t destroy;
    std::size_t offset;  // kObject: the member
};

// funcinfo 0x67a1c8.
S3RE_CODE_CONSTANT FrameUnwind kUnwindMap[] = {
    {-1, kObject, kElementDestroy, kElement},  // 0 (with the base flag)
    {0, kObject, kDialogDestroy, kDialogEnd},  // 1
    {1, kText, kStringTidyFree, 0},            // 2
    {2, kChars, kStringTidyFree, 0},           // 3
    {3, kCopy, kStringTidyFree, 0},            // 4
    {1, kText, kStringDestroy, 0},             // 5
    {5, kObject, kStaticTextDestroy, kTitle},  // 6
    {1, kObject, kStaticTextDestroy, kTitle},  // 7
    {7, kText, kStringTidyFree, 0},            // 8
    {7, kObject, kListViewDestroy, kList},     // 9
    {9, kObject, kButtonDestroy, kButton},     // 10
    {10, kText, kStringTidyFree, 0},           // 11
    {11, kChars, kStringTidyFree, 0},          // 12
    {12, kCopy, kStringTidyFree, 0},           // 13
    {10, kText, kStringDestroy, 0},            // 14
    {10, kText, kStringTidyFree, 0},           // 15
};

void UnwindFrame(std::uintptr_t self, Frame& frame, int state, bool builtBase) {
    String* const slots[] = {&frame.text, &frame.chars, &frame.copy};
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == kObject) {
            if (state != 0 || builtBase) {
                CallThis(entry.destroy, self + entry.offset);
            }
        } else {
            CallThis(entry.destroy, slots[entry.slot]);
        }
        state = entry.toState;
    }
}

// The inlined _Tidy(true): release the buffer, empty the fields.
void TidyInline(String* s) {
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
    msvc6::detail::Clear(s);
}

// The inlined `text = string(string(chars))`: two temporaries whose
// allocator byte is the original's unwritten frame byte (0 here).
void AssignThroughTemporaries(Frame& frame, const char* chars, volatile int& state, int charsState,
                              int copyState) {
    const std::uint8_t frameByte = 0;
    frame.chars.allocator = frameByte;
    msvc6::detail::Clear(&frame.chars);
    msvc6::String_AssignChars(&frame.chars, nullptr, chars, msvc6::detail::Length(chars));
    frame.copy.allocator = frameByte;
    state = charsState;
    msvc6::String_Tidy(&frame.copy, nullptr, 0);
    msvc6::String_AssignSubstr(&frame.copy, nullptr, &frame.chars, 0, kAll);
    state = copyState;
    msvc6::String_AssignSubstr(&frame.text, nullptr, &frame.copy, 0, msvc6::detail::Npos());
    TidyInline(&frame.copy);
    TidyInline(&frame.chars);
}

// The list's line height: GetLineHeight(1) + 4, at least 20 (the original
// calls GetLineHeight again when it is above the minimum).
std::int32_t LineHeight(std::uintptr_t self) {
    const std::uintptr_t element = ElementAt(self + kElementVbPtr);
    if (static_cast<std::int32_t>(CallThis(S3RE_CALL(kLineHeight, Dialog_GetLineHeight), element, 1)) + kLinePadding <
        kMinLineHeight) {
        return kMinLineHeight;
    }
    return static_cast<std::int32_t>(CallThis(S3RE_CALL(kLineHeight, Dialog_GetLineHeight), element, 1)) + kLinePadding;
}

}  // namespace

std::uintptr_t __fastcall CGameStatsDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                                     std::uint32_t mostDerived);
using GameStatsConstructFn = decltype(&CGameStatsDialog_Construct);

S3RE_HOOK(0x00491820, CGameStatsDialog_Construct, GameStatsConstructFn, Original_CGameStatsDialog_Construct,
          CGameStatsDialog_Construct);

// Purpose: Builds the statistics screen shown after a game: a title that
// says whether the game was won, and a table with one row per player (row
// number, colour, name and nine statistics as bars against the best
// player's value).
std::uintptr_t __fastcall CGameStatsDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                     std::uint32_t mostDerived) {
    Frame frame;
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCGameStatsDialog;
            Field(self, kGroupVbPtr) = vbtables::kCGameStatsDialog_group;
            CallThis(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        std::uint32_t backgroundSlot = 0;
        const std::uint32_t background = *reinterpret_cast<const std::uint32_t*>(CallThis(
            S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), graphicsData, &backgroundSlot, kBackgroundImage));
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, background, 0);
        state = 1;
        Field(self, kGraphicsData) = graphicsData;

        // 0x4918c1: the title's (empty) string.
        frame.text.allocator = 0;  // the original's unwritten frame byte (see the header)
        msvc6::String_Tidy(&frame.text, nullptr, 0);
        state = 2;
        AssignThroughTemporaries(frame, texts::kEmpty.c_str(), state, 3, 4);
        state = 5;
        RECT rect{};
        const auto scale = [&](std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
            return CallThis(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450), self, &rect, x, y, right, bottom);
        };
        CallThis(S3RE_CALL(kStaticTextConstruct, CStaticText_Construct), self + kTitle, scale(0, 6, 200, 14),
                 &frame.text, 0x24);
        state = 8;
        msvc6::detail::Erase(&frame.text, 0, msvc6::detail::Npos());
        state = 7;
        TidyInline(&frame.text);

        const std::int32_t listLineHeight = LineHeight(self);
        CallThis(S3RE_CALL(kListViewConstruct, CListView_Construct), self + kList, scale(4, 21, 196, 145), 4,
                 listLineHeight, 1);
        state = 9;
        const RECT buttonRect = *reinterpret_cast<const RECT*>(scale(0, 0, 800, 600));
        S3RE_CALL(kButtonConstruct, CButton_Construct)(self + kButton, nullptr, buttonRect, 0, 1);
        state = 10;
        StoreDialogVtables(self, vtables::kCGameStatsDialog, vtables::kCGameStatsDialog_group,
                           vtables::kCGameStatsDialog_element, kVtorDispBase);

        CallThis(S3RE_CALL(kSetFormat, CStaticText_SetFormat), self + kTitle, 0x25);
        CallThis(S3RE_CALL(kSetFontType, CStaticText_SetFontType), self + kTitle, 9);
        const std::int32_t outcome = g_gameOutcome;
        CallThis(S3RE_CALL(kSetTextId, CStaticText_SetTextId), self + kTitle,
                 outcome == 1   ? kWonText
                 : outcome == 0 ? kLostText
                                : kOtherText);

        const std::uintptr_t list = self + kList;
        CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 0, 16, 0, 0);
        CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 5, 16, 0, 0);
        CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 5, 24, 0, 0);
        CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), list, kFirstStatText - 2, 0, 112, 0,
                 0);
        CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), list, kFirstStatText - 1, 7, 80, 0, 0);
        for (int i = 0; i < 8; ++i) {
            CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), list,
                     kFirstStatText + static_cast<std::uint32_t>(i), 7, 64, 0, 0);
        }

        // 0x491d39: the largest value of each statistic over the players
        // with a row (unsigned, at least 1).
        std::uint32_t maxima[kStatistics];
        for (std::uint32_t& value : maxima) {
            value = 1;
        }
        for (int p = 0; p < kPlayers; ++p) {
            const PlayerInfo& info = g_playerInfo[p];
            if (info.rank == 0) {
                continue;
            }
            for (int k = 0; k < kStatistics; ++k) {
                const auto value = static_cast<std::uint32_t>(info.stats.words()[2 + k]);
                if (value > maxima[k]) {
                    maxima[k] = value;
                }
            }
        }

        // 0x491dd1: one row per player.
        for (int p = 0; p < kPlayers; ++p) {
            PlayerInfo& info = g_playerInfo[p];
            const std::int32_t rows = info.rank;
            if (rows == 0) {
                continue;
            }
            const std::int32_t row = rows - 1;
            while (static_cast<std::int32_t>(CallThis(S3RE_CALL(kGetLineCount, CListView_GetLineCount), list)) < rows) {
                CallThis(S3RE_CALL(kAddLine, CListView_AddLine), list, LineHeight(self), 0);
            }
            char number[1024];
            std::sprintf(number, texts::kIntFormat.c_str(), rows);  // the original's sprintf 0x61f27e
            frame.text.allocator = 0;  // the original's unwritten frame byte
            msvc6::detail::Clear(&frame.text);
            state = 11;
            AssignThroughTemporaries(frame, number, state, 12, 13);
            state = 14;
            CallThis(S3RE_CALL(kSetCellText, CListView_SetCellText), list, row, 0, &frame.text);
            state = 15;
            msvc6::detail::Erase(&frame.text, 0, msvc6::detail::Npos());
            state = 10;
            TidyInline(&frame.text);
            CallThis(S3RE_CALL(kSetCellFrame, CListView_SetCellFrame), list, row, 2, kFrameImage,
                     static_cast<std::uint32_t>(info.stats.team) * 2, 0);
            CallThis(S3RE_CALL(kSetCellText, CListView_SetCellText), list, row, 3, &info.name);
            for (int k = 0; k < kStatistics; ++k) {
                CallThis(S3RE_CALL(kSetCellProgress, CListView_SetCellProgress), list, row, 4 + k, maxima[k],
                         static_cast<std::uint32_t>(info.stats.words()[2 + k]));
            }
        }

        CallVirtual(ElementAt(self + kList + 4), kSlotShow, 1);
        Field(self, kButtonResult) = 2;
        const std::uintptr_t group = self + kGroupPart;
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kTitle);
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kList));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kButton));
        CallThis(S3RE_CALL(kSetDefaultButton, CDialog_SetDefaultButton), self, self + kButton);
        CallThis(S3RE_CALL(kSetCancelButton, CDialog_SetCancelButton), self, self + kButton);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(self, frame, state, builtBase);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene, every callee a recording stub (the static text and the cells
// record their strings by contents; GetLineHeight returns small and large
// values; GetLineCount counts the lines the stub AddLine added); the
// strings ours on the fake heap; g_playerInfo and g_gameOutcome set per
// case (saved and restored). One case in four makes the n-th stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kVbTables = 0x3f00;

int g_lines = 0;

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return dt::LogCall(kDialogConstruct, self, values, 6);
}

void Prepare(test::Rng& fill, PlayerInfo* players, std::int32_t& outcome) {
    std::uint8_t* s = scene::Current().scene;
    fill.Fill(s, scene::kSceneBytes);
    if (fill.Chance(1, 2)) {
        scene::Put32(kThis + kElementVbPtr, vbtables::kCGameStatsDialog);
    } else {
        dt::SceneVbPtr(kThis + kElementVbPtr, kVbTables, static_cast<std::int32_t>(kElement - kElementVbPtr));
    }
    scene::Put32(kThis + kElement, scene::ThisVtableAddress());
    dt::SceneVbPtr(kThis + kList + 4, kVbTables + 0x10, 0x40);
    dt::SceneVbPtr(kThis + kButton + 4, kVbTables + 0x20, 0x30);
    const std::int32_t outcomes[] = {0, 1, 2, -1};
    outcome = outcomes[fill.Below(4)];
    for (int p = 0; p < kPlayers; ++p) {
        PlayerInfo& info = players[p];
        std::memset(&info, 0, sizeof(info));
        info.rank = fill.Chance(1, 3) ? 0 : static_cast<std::int32_t>(1 + fill.Below(fill.Chance(1, 8) ? 30 : 8));
        if (fill.Chance(1, 2)) {
            std::memset(&info.name, 0, sizeof(info.name));
        } else {
            info.name.ptr = reinterpret_cast<char*>(scene::ScenePtr(0x3000 + 0x40 * static_cast<std::size_t>(p) + 1));
            info.name.len = 1 + fill.Below(20);
            info.name.res = info.name.len;
            *scene::ScenePtr(0x3000 + 0x40 * static_cast<std::size_t>(p)) = 0;
        }
        for (std::int32_t* field = info.stats.words(); field != info.stats.words() + 11; ++field) {
            *field = fill.Chance(1, 4) ? static_cast<std::int32_t>(fill.Next32()) : static_cast<std::int32_t>(fill.Below(50));
        }
    }
}

void Compare(test::Context& ctx, GameStatsConstructFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kGuiImage, 2>()
        .This<kScaleBy4, 5>()
        .This<kStaticTextConstruct, 3>()
        .This<kStaticTextDestroy, 0>()
        .This<kLineHeight, 1>()
        .This<kListViewConstruct, 4>()
        .This<kListViewDestroy, 0>()
        .ThisRect<kButtonConstruct, 2>()
        .This<kButtonDestroy, 0>()
        .This<kSetFormat, 1>()
        .This<kSetFontType, 1>()
        .This<kSetTextId, 1>()
        .This<kAddColumn, 4>()
        .This<kAddColumnWithTextId, 5>()
        .This<kGetLineCount, 0>()
        .This<kAddLine, 2>()
        .This<kSetCellText, 3>()
        .This<kSetCellFrame, 5>()
        .This<kSetCellProgress, 4>()
        .This<kGroupAddChild, 1>()
        .This<kSetDefaultButton, 1>()
        .This<kSetCancelButton, 1>()
        .Custom(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kStaticTextConstruct), 2u},
                            {static_cast<std::uint32_t>(kSetCellText), 4u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        if (id == kLineHeight) {
            *eax = (*eax & 1) != 0 ? 8 + (*eax % 8) : 16 + (*eax % 20);
        } else if (id == kGetLineCount) {
            *eax = static_cast<std::uint32_t>(g_lines);
        } else if (id == kAddLine) {
            ++g_lines;
            (void)args;
        }
        return true;
    };
    scene::ThisSlot(0x18, 1);

    PlayerInfo saved[kPlayers];
    std::memcpy(saved, &g_playerInfo.get(), sizeof(saved));
    const std::int32_t savedOutcome = g_gameOutcome;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        PlayerInfo players[kPlayers];
        std::int32_t outcome = 0;
        Prepare(fill, players, outcome);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t graphics = fill.Next32();
        const std::uint32_t most = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(120)) : -1;
        const int startLines = static_cast<int>(fill.Below(4));
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](GameStatsConstructFn fn) {
            std::memcpy(&g_playerInfo.get(), players, sizeof(players));
            g_gameOutcome = outcome;
            g_lines = startLines;
            return dt::RunCase(initial, options, throwAt,
                               [&] { return static_cast<std::uint32_t>(fn(self, nullptr, graphics, most)); });
        };
        const scene::Result a = run(Original_CGameStatsDialog_Construct);
        const scene::Result b = run(ours);
        if (!S3RE_EXPECT_MEM_EQ(players, &g_playerInfo.get(), sizeof(players)) ||
            !scene::Same(ctx, a, b, 0xffffffffu, "CGameStatsDialog", i)) {
            break;
        }
    }
    std::memcpy(&g_playerInfo.get(), saved, sizeof(saved));
    g_gameOutcome = savedOutcome;
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the button's result 1.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t mostDerived) {
    const std::uintptr_t result = CGameStatsDialog_Construct(self, edx, graphicsData, mostDerived);
    Field(self, kButtonResult) = 1;
    return result;
}

}  // namespace

S3RE_TEST(GameStatsDialogConstruct_MatchOriginal) {
    Compare(ctx, &CGameStatsDialog_Construct, 400);
}

S3RE_TEST(GameStatsDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
