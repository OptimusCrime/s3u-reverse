// CListView::CreateCell (0x00425ca0; Dirk\dialog.cpp, wip/listview-r10):
// (line, col) ret 8, thiscall on the list view's start (fields and the
// operator[] variants "checked", "bare", "ordered":
// game/ui/list_view_access.h). No caller uses EAX.
//
// The cell's rect: left = the client's left (+0x4e0) for column 0, else the
// previous column's x + width (+0x14, +8; checked); right = left + the
// column's width; top = the client's top (+0x4e4) for line 0, else the
// previous line's y + height (+8, +4; checked); bottom = top + the line's
// height. Then by the column's type (checked) a control of the type's
// class is made with operator new (block sizes below) and its constructor;
// a null result throws Win32::ThrowOutOfMemory 0x610960(expression,
// dialog.cpp, line):
//   0 CStaticText 0x44 (0x41c3e0(&rect, &caption, the column's +0xc
//     (checked), probably the font)): "lpText" 0xf27.
//   1 CStaticImage 0x24 (0x41d7a0(&rect, -1)), 5 CStaticFrame 0x28
//     (0x41d960(&rect, -1, -1)), 8 CStaticColorIndexedFrame 0x2c
//     (0x41db90(&rect, -1, -1, 0)): "lpCell" 0xf34 / 0xf39 / 0xf3e.
//   2 CEditControl 0x90 (0x418820(rect by value, string("") by value
//     (0x401a10 with n = -1), 1)): "lpEdit" 0xf2c; then its slot 0 with 1.
//   3 CImageButton 0x80 (0x41abe0(&rect, the column's +0xc (ordered),
//     -1, 0, 1, -1, 1)): "lpButton" 0xf43.
//   4 CTextButton 0x94 (0x41b470(&rect, &caption, the column's +0xc
//     (ordered), 0x20001, 1)): "lpButton" 0xf4a.
//   6 CUpDown 0x244 (0x422830(&rect, 0, 0, 1)): "lpUpDown" 0xf51.
//   7 CProgressBar 0x12c (0x422ef0(&rect, 1)): "lpCell" 0xf59 (tested on
//     its element, after the vbptr).
//   Others: no control; the cell is the column index itself (as the
//   original stores it).
// Buttons and the edit field get the list view's cell callback (+0x4c8) as
// their listener (+0x38), the up-down field as its listener (+0xb4); those
// and the up-down field get the column's tooltip (+0x10; ordered, the
// up-down's bare) through CControl::SetTooltipTextId 0x418330. The cell is
// the control's CScreenElement (behind the vbptr for the controls with a
// virtual base); the images, frames, up-down and progress bar get slot 6
// (SetFlag1F) with 1. The cell is stored in its dictionary slot (key
// (line << 16) + col; find or insert; a failed insert writes address 0)
// and added to the line's group (+0x10; bare; slot 0).
// The captions (types 0 and 4) are empty strings made as string("") is in
// the original: caption, a temporary assigned "" (0x7a7868), a second one
// assigned from it (0x401d60 with -1), the caption assigned from that, both
// freed; their allocator bytes are the low byte of the new block (type 0)
// or of `col` (type 4), whose argument slot they share; the caption is
// destroyed after the constructor (inlined: erase, _Tidy(true)). The three
// padding bytes after a caption's (and the edit field's string argument's)
// allocator byte are stack leftovers in the original and 0 in ours; the
// constructors never read them (left out of the comparisons).
// Unwinding: where the original's frame has an unwind state for the new
// block (types 0, 2, 3, 4, 6, 7; not 1, 5, 8) a throwing constructor frees
// the block (after the caption's destructor); ours does the same with a
// __finally.

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "game/ui/ui_captions.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers
using msvc6::String;
using ui::DestroyCaption;
using ui::MakeCaption;

S3RE_CODE_CONSTANT std::uintptr_t kStaticTextConstruct = S3RE_CODE(0x0041c3e0, CStaticText_Construct);   // CStaticText::CStaticText (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticImageConstruct = S3RE_CODE(0x0041d7a0, CStaticImage_Construct);  // CStaticImage::CStaticImage
S3RE_CODE_CONSTANT std::uintptr_t kStaticFrameConstruct = S3RE_CODE(0x0041d960, CStaticFrame_Construct);  // CStaticFrame::CStaticFrame
S3RE_CODE_CONSTANT std::uintptr_t kIndexedFrameConstruct = S3RE_CODE(0x0041db90, CStaticColorIndexedFrame_Construct);  // CStaticColorIndexedFrame::CStaticColorIndexedFrame
constexpr std::uintptr_t kEditConstruct = 0x00418820;         // CEditControl::CEditControl
S3RE_CODE_CONSTANT std::uintptr_t kImageButtonConstruct = S3RE_CODE(0x0041abe0, CImageButton_Construct);  // CImageButton::CImageButton
S3RE_CODE_CONSTANT std::uintptr_t kTextButtonConstruct = S3RE_CODE(0x0041b470, CTextButton_Construct);   // CTextButton::CTextButton
S3RE_CODE_CONSTANT std::uintptr_t kUpDownConstruct = S3RE_CODE(0x00422830, CUpDown_Construct);       // CUpDown::CUpDown
S3RE_CODE_CONSTANT std::uintptr_t kProgressConstruct = S3RE_CODE(0x00422ef0, CProgressBar_Construct);     // CProgressBar::CProgressBar
S3RE_CODE_CONSTANT std::uintptr_t kSetTooltip = S3RE_CODE(0x00418330, CControl_SetTooltipTextId);            // CControl::SetTooltipTextId (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;      // Win32::ThrowOutOfMemory (ours; never returns)

constexpr std::uint32_t kStaticTextBytes = 0x44;
constexpr std::uint32_t kStaticImageBytes = 0x24;
constexpr std::uint32_t kStaticFrameBytes = 0x28;
constexpr std::uint32_t kIndexedFrameBytes = 0x2c;
constexpr std::uint32_t kEditBytes = 0x90;
constexpr std::uint32_t kImageButtonBytes = 0x80;
constexpr std::uint32_t kTextButtonBytes = 0x94;
constexpr std::uint32_t kUpDownBytes = 0x244;
constexpr std::uint32_t kProgressBytes = 0x12c;

// dialog.cpp lines of the out-of-memory checks.
constexpr std::uint32_t kTextLine = 0xf27;
constexpr std::uint32_t kEditLine = 0xf2c;
constexpr std::uint32_t kImageLine = 0xf34;
constexpr std::uint32_t kFrameLine = 0xf39;
constexpr std::uint32_t kIndexedFrameLine = 0xf3e;
constexpr std::uint32_t kImageButtonLine = 0xf43;
constexpr std::uint32_t kTextButtonLine = 0xf4a;
constexpr std::uint32_t kUpDownLine = 0xf51;
constexpr std::uint32_t kProgressLine = 0xf59;

constexpr std::int32_t kColumnImage = 0x0c;     // CColumn +0xc: the cells' font or image
constexpr std::int32_t kColumnTooltip = 0x10;   // CColumn +0x10: the tooltip text id
constexpr std::int32_t kCellCallback = 0x4c8;   // the list view's cell-click callback object
constexpr std::int32_t kControlListener = 0x38;  // CControl/CButton listener
constexpr std::int32_t kUpDownListener = 0xb4;
constexpr std::uint32_t kSetEnabledSlot = 0x00;   // CControl slot 0
constexpr std::uint32_t kSetFlag1FSlot = 0x18;    // CScreenElement slot 6
constexpr std::uint32_t kAddChildSlot = 0x00;     // CScreenGroup slot 0
constexpr std::uint32_t kNone = 0xffffffffu;      // the constructors' "no image / colour" arguments
constexpr std::uint32_t kTextButtonStyle = 0x20001;
constexpr std::uint32_t kWhole = 0xffffffffu;     // -1 as a string length

[[noreturn]] void ThrowOutOfMemory(const char* expression, std::uint32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(expression, texts::kDialogFile.c_str(), line);
    __assume(0);
}

std::uint32_t NewBlock(std::uint32_t size) { return Address(msvc6::GameOperatorNew(size)); }

// A constructor call: up to 7 stack arguments (thiscall).
struct Construct {
    std::uintptr_t address;
    std::uint32_t count;
    std::uint32_t args[7];
};

std::uint32_t Call(std::uint32_t block, const Construct& c) {
    const std::uint32_t* a = c.args;
    switch (c.count) {
    case 1: return CallAt<Thiscall1>(c.address)(block, nullptr, a[0]);
    case 2: return CallAt<Thiscall2>(c.address)(block, nullptr, a[0], a[1]);
    case 3: return CallAt<Thiscall3>(c.address)(block, nullptr, a[0], a[1], a[2]);
    case 4: {
        using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                              std::uint32_t);
        return CallAt<Fn>(c.address)(block, nullptr, a[0], a[1], a[2], a[3]);
    }
    case 5: {
        using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                              std::uint32_t, std::uint32_t);
        return CallAt<Fn>(c.address)(block, nullptr, a[0], a[1], a[2], a[3], a[4]);
    }
    default: {
        using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                              std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
        return CallAt<Fn>(c.address)(block, nullptr, a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
    }
    }
}

// The constructor on the block; if it throws, the caption (if any) is
// destroyed and the block freed, as the original's unwind actions do.
std::uint32_t ConstructGuarded(std::uint32_t block, const Construct& c, String* caption) {
    std::uint32_t object = 0;
    __try {
        object = Call(block, c);
    } __finally {
        if (AbnormalTermination()) {
            if (caption != nullptr) {
                DestroyCaption(caption);
            }
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
        }
    }
    return object;
}

std::uintptr_t ElementOrNull(std::uint32_t control) {
    return control == 0 ? 0 : VirtualBase(control, off::kElementVbPtr);
}

void SetFlag1F(std::uintptr_t element) { reinterpret_cast<ui::CScreenElement*>(element)->Virtual().SetFlag1F(1); }

void SetTooltip(std::uint32_t control, std::uint32_t textId) { CallAt(kSetTooltip)(control, nullptr, textId); }

std::uint32_t ColumnField(std::uintptr_t column, std::int32_t offset) { return Field<std::uint32_t>(column, offset); }

// A static control (types 1, 5, 8; no unwind state): the object or the throw.
std::uint32_t MakeStatic(std::uint32_t size, const Construct& c, std::uint32_t line) {
    const std::uint32_t block = NewBlock(size);
    const std::uint32_t object = block == 0 ? 0 : Call(block, c);
    if (object == 0) {
        ThrowOutOfMemory(texts::kLpCell.c_str(), line);
    }
    SetFlag1F(object);
    return object;
}

// The tail of the edit field and the image button (shared in the original).
std::uint32_t FinishControl(std::uintptr_t self, std::uint32_t control, std::uint32_t column) {
    Field<std::uint32_t>(control, kControlListener) = static_cast<std::uint32_t>(self + kCellCallback);
    SetTooltip(control, ColumnField(ColumnOrdered(self, column), kColumnTooltip));
    return static_cast<std::uint32_t>(ElementOrNull(control));
}

}  // namespace

// Purpose: Creates the control of one list view cell (by its column's type),
// places it and adds it to its line.
void __fastcall CListView_CreateCell(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column) {
    const RECT& client = self->client;
    RECT rect;
    if (column == 0) {
        rect.left = client.left;
    } else {
        const std::uintptr_t previous = ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column - 1);
        rect.left = Field<LONG>(ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column - 1), off::kColumnWidth) +
                    Field<LONG>(previous, off::kColumnX);
    }
    rect.right = Field<LONG>(ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column), off::kColumnWidth) + rect.left;
    if (line == 0) {
        rect.top = client.top;
    } else {
        const std::uintptr_t previous = LineChecked(reinterpret_cast<std::uintptr_t>(self), line - 1);
        rect.top = Field<LONG>(LineChecked(reinterpret_cast<std::uintptr_t>(self), line - 1), off::kLineHeight) + Field<LONG>(previous, off::kLineY);
    }
    rect.bottom = Field<LONG>(LineChecked(reinterpret_cast<std::uintptr_t>(self), line), off::kLineHeight) + rect.top;
    const std::uint32_t r = Address(&rect);

    std::uint32_t cell = 0;
    switch (Field<std::uint32_t>(ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column), off::kColumnType)) {
    case kStaticTextColumn: {
        const std::uint32_t block = NewBlock(kStaticTextBytes);
        std::uint32_t text = 0;
        if (block != 0) {
            String caption;
            MakeCaption(&caption, block);
            const std::uint32_t font = ColumnField(ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column), kColumnImage);
            text = ConstructGuarded(block, {kStaticTextConstruct, 3, {r, Address(&caption), font}}, &caption);
            DestroyCaption(&caption);
        }
        if (text == 0) {
            ThrowOutOfMemory(texts::kLpText.c_str(), kTextLine);
        }
        cell = text;
        break;
    }
    case kStaticImageColumn:
        cell = MakeStatic(kStaticImageBytes, {kStaticImageConstruct, 2, {r, kNone}}, kImageLine);
        break;
    case kEditColumn: {
        const std::uint32_t block = NewBlock(kEditBytes);
        std::uint32_t edit = 0;
        if (block != 0) {
            struct EditArguments {
                RECT rect;
            } arguments{rect};
            // The string argument and the call inside the block's unwind state.
            __try {
                String text{};
                text.FromChars(texts::kEmpty.c_str(), kWhole);
                edit = S3RE_CALL(kEditConstruct, CEditControl_Construct)(block, nullptr, arguments.rect, text, 1);
            } __finally {
                if (AbnormalTermination()) {
                    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
                }
            }
        }
        if (edit == 0) {
            ThrowOutOfMemory(texts::kLpEdit.c_str(), kEditLine);
        }
        reinterpret_cast<ui::CControl*>(edit)->ControlVirtual().SetEnabled(1);
        cell = FinishControl(reinterpret_cast<std::uintptr_t>(self), edit, column);
        break;
    }
    case kImageButtonColumn: {
        const std::uint32_t block = NewBlock(kImageButtonBytes);
        std::uint32_t button = 0;
        if (block != 0) {
            const std::uint32_t image = ColumnField(ColumnOrdered(reinterpret_cast<std::uintptr_t>(self), column), kColumnImage);
            button = ConstructGuarded(block, {kImageButtonConstruct, 7, {r, image, kNone, 0, 1, kNone, 1}}, nullptr);
        }
        if (button == 0) {
            ThrowOutOfMemory(texts::kLpButton.c_str(), kImageButtonLine);
        }
        cell = FinishControl(reinterpret_cast<std::uintptr_t>(self), button, column);
        break;
    }
    case kTextImageButtonColumn: {
        const std::uint32_t block = NewBlock(kTextButtonBytes);
        std::uint32_t button = 0;
        if (block != 0) {
            String caption;
            MakeCaption(&caption, column);
            const std::uint32_t image = ColumnField(ColumnOrdered(reinterpret_cast<std::uintptr_t>(self), column), kColumnImage);
            button = ConstructGuarded(
                block, {kTextButtonConstruct, 5, {r, Address(&caption), image, kTextButtonStyle, 1}}, &caption);
            DestroyCaption(&caption);
        }
        if (button == 0) {
            ThrowOutOfMemory(texts::kLpButton.c_str(), kTextButtonLine);
        }
        cell = FinishControl(reinterpret_cast<std::uintptr_t>(self), button, column);
        break;
    }
    case kStaticFrameColumn:
        cell = MakeStatic(kStaticFrameBytes, {kStaticFrameConstruct, 3, {r, kNone, kNone}}, kFrameLine);
        break;
    case kUpDownColumn: {
        const std::uint32_t block = NewBlock(kUpDownBytes);
        const std::uint32_t upDown =
            block == 0 ? 0 : ConstructGuarded(block, {kUpDownConstruct, 4, {r, 0, 0, 1}}, nullptr);
        if (upDown == 0) {
            ThrowOutOfMemory(texts::kLpUpDown.c_str(), kUpDownLine);
        }
        Field<std::uint32_t>(upDown, kUpDownListener) = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + kCellCallback);
        SetTooltip(upDown, ColumnField(ColumnBare(reinterpret_cast<std::uintptr_t>(self), column), kColumnTooltip));
        const std::uintptr_t element = VirtualBase(upDown, off::kElementVbPtr);
        SetFlag1F(element);
        cell = static_cast<std::uint32_t>(element);
        break;
    }
    case kProgressColumn: {
        const std::uint32_t block = NewBlock(kProgressBytes);
        const std::uint32_t bar =
            block == 0 ? 0 : ConstructGuarded(block, {kProgressConstruct, 2, {r, 1}}, nullptr);
        const std::uintptr_t element = ElementOrNull(bar);
        if (element == 0) {
            ThrowOutOfMemory(texts::kLpCell.c_str(), kProgressLine);
        }
        SetFlag1F(element);
        cell = static_cast<std::uint32_t>(element);
        break;
    }
    case kColorIndexedFrameColumn:
        cell = MakeStatic(kIndexedFrameBytes, {kIndexedFrameConstruct, 4, {r, kNone, kNone, 0}}, kIndexedFrameLine);
        break;
    default:
        cell = column;  // no control: the original stores its `col` argument
        break;
    }

    *reinterpret_cast<volatile std::uint32_t*>(static_cast<std::uintptr_t>(CellSlot(reinterpret_cast<std::uintptr_t>(self), CellKey(line, column)))) =
        cell;
    const auto group = Field<std::uint32_t>(LineBare(reinterpret_cast<std::uintptr_t>(self), line), off::kLineGroup);
    reinterpret_cast<ui::CScreenGroup*>(group)->GroupVirtual().AddChild(reinterpret_cast<ui::CScreenElement*>(cell));
}

using CreateCellFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column);
S3RE_HOOK(0x00425ca0, CListView_CreateCell, decltype(&CListView_CreateCell), Original_CListView_CreateCell, CListView_CreateCell);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the list view at kThis with its column
// and line vectors (fake vtables, data in the buffer), dictionary slots;
// operator new returns a block in the buffer, every constructor is a
// recording stub that makes the block a fake object (a vbptr at +4 to a
// fake element) and returns it; the string members run for real. The
// out-of-memory throws are left to the emulator spec.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kColumnData = 0x0200;
constexpr std::size_t kLineData = 0x0400;
constexpr std::size_t kSlots = 0x0600;
constexpr std::size_t kGroup = 0x0680;
constexpr std::size_t kBlock = 0x2800;  // what operator new returns (room for 0x244 bytes)

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    auto* b = reinterpret_cast<std::uint8_t*>(kit::Current().base);
    switch (call.callee) {
    case msvc6::kOperatorNew: return base + static_cast<std::uint32_t>(kBlock);
    case kStaticTextConstruct:
    case kStaticImageConstruct:
    case kStaticFrameConstruct:
    case kIndexedFrameConstruct:
    case kImageButtonConstruct:
    case kTextButtonConstruct:
    case kUpDownConstruct:
    case kProgressConstruct:
    case kEditConstruct:
        kit::FakeObject(b, kBlock);
        kit::VbPtr(b, kBlock + 4, 0x300, 2);
        return base + static_cast<std::uint32_t>(kBlock);
    case kSkipFind: return hash % 3 == 0 ? 0 : base + static_cast<std::uint32_t>(kSlots) + 4 + 4 * (hash % 8);
    case kSkipInsert: return base + static_cast<std::uint32_t>(kSlots) + 4;
    case kColumnIndexCheck:
    case kLineIndexCheck: return hash % 8;
    case kColumnBareResize:
    case kColumnOrderedResize:
    case kLineBareResize: return hash % 3 == 0 ? 0 : 1;
    default: return hash ^ (hash >> 9);
    }
}

// The edit field's constructor takes a rect and a string by value.
std::uint32_t __fastcall EditStub(std::uint32_t self, void*, RECT rect, String text, std::uint32_t a) {
    const std::uint32_t values[8] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     text.allocator, text.len, a, Address(text.ptr) != 0};
    const std::uint32_t result = kit::Record(kEditConstruct, self, values, 8, false);
    msvc6::String_Tidy(&text, nullptr, 1);
    return result;
}

// The text cells' constructors: the caption recorded by its allocator byte,
// length and whether it has a buffer (its padding bytes after the
// allocator byte are stack leftovers in the original), the rect by value.
std::uint32_t CaptionCall(std::uint32_t callee, std::uint32_t self, const RECT* rect, const String* caption,
                          std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const std::uint32_t values[8] = {static_cast<std::uint32_t>(rect->left), static_cast<std::uint32_t>(rect->top),
                                     static_cast<std::uint32_t>(rect->right), static_cast<std::uint32_t>(rect->bottom),
                                     caption->allocator, caption->len, Address(caption->ptr) != 0 ? 1u : 0u,
                                     a ^ (b << 1) ^ (c << 2)};
    return kit::Record(callee, self, values, 8, false);
}
std::uint32_t __fastcall StaticTextStub(std::uint32_t self, void*, const RECT* rect, const String* caption,
                                        std::uint32_t font) {
    return CaptionCall(kStaticTextConstruct, self, rect, caption, font, 0, 0);
}
std::uint32_t __fastcall TextButtonStub(std::uint32_t self, void*, const RECT* rect, const String* caption,
                                        std::uint32_t image, std::uint32_t style, std::uint32_t a) {
    return CaptionCall(kTextButtonConstruct, self, rect, caption, image, style, a);
}

void ListView(test::Rng& r, std::uint8_t* b) {
    for (const std::size_t v : {kThis + off::kColumns, kThis + off::kLines}) {
        kit::FakeObject(b, v);
        kit::Put(b, v + off::kVectorCapacity, r.Chance(1, 2) ? 0 : r.Below(8));
        kit::Put(b, v + off::kVectorLength, r.Chance(1, 3) ? 0 : r.Below(8));
    }
    kit::Link(b, kThis + off::kColumns + off::kVectorData, kColumnData);
    kit::Link(b, kThis + off::kLines + off::kVectorData, kLineData);
    for (int k = 0; k < 8; ++k) {
        kit::Put(b, kColumnData + kColumnBytes * k + off::kColumnType, r.Below(11));
        kit::Link(b, kLineData + kLineBytes * k + off::kLineGroup, kGroup);
    }
    kit::FakeObject(b, kGroup);
}

void Compare(test::Context& ctx, CreateCellFn ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<msvc6::kOperatorNew, 1>()
        .This<kStaticImageConstruct, 2>()
        .This<kStaticFrameConstruct, 3>()
        .This<kIndexedFrameConstruct, 4>()
        .This<kImageButtonConstruct, 7>()
        .This<kUpDownConstruct, 4>()
        .This<kProgressConstruct, 2>()
        .This<kSetTooltip, 1>()
        .This<kSkipFind, 1>()
        .This<kSkipInsert, 1>()
        .This<kColumnIndexCheck, 1>()
        .This<kLineIndexCheck, 1>()
        .This<kColumnBareResize, 1>()
        .This<kColumnOrderedResize, 1>()
        .This<kLineBareResize, 1>();
    test::ScopedJump edit(kEditConstruct, reinterpret_cast<const void*>(&EditStub));
    test::ScopedJump text(kStaticTextConstruct, reinterpret_cast<const void*>(&StaticTextStub));
    test::ScopedJump button(kTextButtonConstruct, reinterpret_cast<const void*>(&TextButtonStub));
    kit::Compare(
        ctx, "CreateCell", cases, ListView,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(5);
            Original_CListView_CreateCell(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, r.Below(5));
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(5);
            ours(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, r.Below(5));
            return 0u;
        },
        0, &Effect);
}

void __fastcall WrongCreate(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column) {
    Field<LONG>(reinterpret_cast<std::uintptr_t>(self), off::kClientRect) += 1;  // one pixel more to the right in column 0
    CListView_CreateCell(self, edx, line, column);
    Field<LONG>(reinterpret_cast<std::uintptr_t>(self), off::kClientRect) -= 1;
}

}  // namespace

S3RE_TEST(UiListViewCellCreate_MatchOriginal) {
    Compare(ctx, &CListView_CreateCell, 1500);
}

S3RE_TEST(UiListViewCellCreate_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongCreate, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
