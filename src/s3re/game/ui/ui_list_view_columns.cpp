// CListView::AddColumn and AddColumnWithTextId (Dirk\dialog.cpp,
// wip/listview-r10). Thiscall on the list view's start; fields and the
// operator[] variants: game/ui/list_view_access.h. Neither caller uses EAX.
//
// Both build the caption as a std::string, then: a CColumn temporary
// (CColumn::CColumn 0x4274c0(index = the column count, &caption, type,
// width, a)) inserted at the index (WCValOrderedVector<CColumn>::insertAt
// 0x429210) and destroyed (~CColumn 0x4275e0); the new column's listener
// (+0x18; checked index) = listener; its cell created in every line
// (CreateCell 0x425ca0(line, index), count re-read); with headers shown
// (+0x4f2) its header (+0x1c; bare index) added to the header group
// (+0x4f4, slot 0); LayoutColumns 0x425150, LayoutCells 0x4258f0. The
// caption's destructor (inlined: split, erase(0, npos), _Tidy(true)) runs
// before the listener is stored in AddColumn, at the very end in
// AddColumnWithTextId.
//
// CListView::AddColumn (0x00423ab0): (type, width, a, listener) ret 0x10:
//   the caption is empty, made as the compiler wrote string(""): an empty
//   caption, a temporary assigned "" (0x7a7868; assign 0x4021c0), a copy of
//   it (string(x, 0, npos, allocator) 0x4078a0) assigned to the caption
//   (0x401d60), both temporaries freed (_Tidy(true) 0x402170). The caption's
//   and the first temporary's allocator bytes are the low byte of `a` (their
//   empty allocators share its argument slot); the copy's comes from an
//   uninitialized byte of the original's frame, ours 0 (freed before the
//   return; docs/reimplementation_notes.md, case b).
// CListView::AddColumnWithTextId (0x00423d30): (textId, type, width, a,
//   listener) ret 0x14: the caption is CGraphicsData::TextAddress 0x5faaa0
//   (textId, -1) (on Dialog::GraphicsData 0x4168c0 of the element) through a
//   temporary (assign(text, strlen), then the caption assigned from it), or
//   "" (0x7a7868) for a null text; allocator bytes the low byte of textId.
// The original's unwind actions for the strings and the temporary column
// are left out: none of the calls in between throws (the string members
// only throw "string too long", impossible for these lengths; operator new
// returns null).

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/screen_element.cpp
std::uint32_t __cdecl Dialog_GraphicsData();
// ui/ui_group_members.cpp
std::uint32_t __fastcall CColumn_Destroy(std::uintptr_t self, void*);
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_CColumn_insertAt(watcom::VectorBase* self, void*, std::int32_t index,
                                                             std::uint32_t value);
// ui/ui_list_view_cell_create.cpp
void __fastcall CListView_CreateCell(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column);
// ui/ui_list_view_cells.cpp
void __fastcall CListView_LayoutColumns(std::uintptr_t self, void*);
// ui/ui_list_view_setters.cpp
std::uint32_t __fastcall CListView_LayoutCells(std::uintptr_t self, void*);

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers
using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kColumnConstruct = S3RE_CODE(0x004274c0, CListView_CColumn_CColumn);  // CListView::CColumn::CColumn (ours)
constexpr std::uintptr_t kColumnInsertAt = 0x00429210;   // WCValOrderedVector<CColumn>::insertAt (ours)
constexpr std::uintptr_t kColumnDestroy = 0x004275e0;    // CColumn::~CColumn (ours)
constexpr std::uintptr_t kCreateCell = 0x00425ca0;       // CListView::CreateCell
constexpr std::uintptr_t kLayoutColumns = 0x00425150;    // CListView::LayoutColumns (ours)
constexpr std::uintptr_t kLayoutCells = 0x004258f0;      // CListView::LayoutCells (ours)
constexpr std::uintptr_t kGraphicsData = 0x004168c0;     // Dialog::GraphicsData (ours, no arguments)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;      // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kStringFromSubstr = 0x004078a0;  // string(x, pos, n, allocator) (ours)

constexpr std::int32_t kHeaderGroup = 0x4f4;      // the CScreenGroup of the column headers
constexpr std::uint32_t kAddChildSlot = 0x00;     // CScreenGroup slot 0
constexpr std::uint32_t kAnyLanguage = 0xffffffffu;  // TextAddress' second argument

struct ColumnTemporary {
    std::uint8_t bytes[kColumnBytes];
};

String EmptyString(std::uint32_t allocatorFrom) {
    String s{};
    s.allocator = static_cast<std::uint8_t>(allocatorFrom);
    msvc6::String_Tidy(&s, nullptr, 0);
    return s;
}

void AssignText(String* s, const char* text) {
    msvc6::String_AssignChars(s, nullptr, text, msvc6::detail::Length(text));
}

// The caption's destructor as inlined (split, erase(0, npos), _Tidy(true)).
void DestroyCaption(String* caption) {
    msvc6::detail::Erase(caption, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(caption);
}

// From the temporary column to the column's listener.
std::uint32_t InsertColumn(std::uintptr_t self, String* caption, std::uint32_t type, std::uint32_t width,
                           std::uint32_t a) {
    const std::uint32_t index = ColumnCount(self);
    ColumnTemporary temporary;
    using ConstructFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t index,
                                                   const String* caption, std::uint32_t type, std::uint32_t width,
                                                   std::uint32_t a);
    const std::uint32_t column =
        CallAt<ConstructFn>(kColumnConstruct)(Address(&temporary), nullptr, index, caption, type, width, a);
    S3RE_CALL(kColumnInsertAt, WCValOrderedVector_CColumn_insertAt)(
        reinterpret_cast<watcom::VectorBase*>(ColumnsOf(self)), nullptr, ColumnCount(self), column);
    S3RE_CALL(kColumnDestroy, CColumn_Destroy)(Address(&temporary), nullptr);
    return index;
}

// From the listener on (the common tail).
void FinishColumn(std::uintptr_t self, std::uint32_t index, std::uint32_t listener) {
    Field<std::uint32_t>(ColumnChecked(self, index), off::kColumnListener) = listener;
    for (std::uint32_t line = 0; line < LineCount(self); ++line) {
        S3RE_CALL(kCreateCell, CListView_CreateCell)(self, nullptr, line, index);
    }
    if (Field<std::uint8_t>(self, off::kHeadersShown) != 0) {
        const auto header = Field<std::uint32_t>(ColumnBare(self, index), off::kColumnHeader);
        const std::uintptr_t group = self + kHeaderGroup;
        Slot<Thiscall1>(group, kAddChildSlot)(group, nullptr, header);
    }
    S3RE_CALL(kLayoutColumns, CListView_LayoutColumns)(self, nullptr);
    S3RE_CALL(kLayoutCells, CListView_LayoutCells)(self, nullptr);
}

}  // namespace

// Purpose: Appends a column without a caption to a list view (a cell in
// every line, its header if headers are shown).
void __fastcall CListView_AddColumn(std::uintptr_t self, void*, std::uint32_t type, std::uint32_t width,
                                    std::uint32_t a, std::uint32_t listener) {
    String caption = EmptyString(a);
    String empty = EmptyString(a);
    AssignText(&empty, texts::kEmpty.c_str());
    String copy{};
    const std::uint8_t copyAllocator = 0;
    S3RE_CALL(kStringFromSubstr, msvc6::String_FromSubstr)(&copy, nullptr, &empty, 0, 0xffffffffu, &copyAllocator);
    msvc6::String_AssignSubstr(&caption, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&empty, nullptr, 1);
    const std::uint32_t index = InsertColumn(self, &caption, type, width, a);
    DestroyCaption(&caption);
    FinishColumn(self, index, listener);
}

// Purpose: Appends a column with a caption (a text id) to a list view.
void __fastcall CListView_AddColumnWithTextId(std::uintptr_t self, void*, std::uint32_t textId, std::uint32_t type,
                                              std::uint32_t width, std::uint32_t a, std::uint32_t listener) {
    String caption = EmptyString(textId);
    const std::uint32_t graphics =
        S3RE_CALL_AS(kGraphicsData, Dialog_GraphicsData, Thiscall0)(ElementOf(self), nullptr);
    const auto* text = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(S3RE_CALL(
        kTextAddress, CGraphicsData_TextAddress)(reinterpret_cast<void*>(graphics), nullptr, textId, kAnyLanguage)));
    if (text != nullptr) {
        String temporary = EmptyString(textId);
        AssignText(&temporary, text);
        msvc6::String_AssignSubstr(&caption, nullptr, &temporary, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&temporary, nullptr, 1);
    } else {
        AssignText(&caption, texts::kEmpty.c_str());
    }
    const std::uint32_t index = InsertColumn(self, &caption, type, width, a);
    FinishColumn(self, index, listener);
    DestroyCaption(&caption);
}

using AddColumnFn = void(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t type, std::uint32_t width,
                                      std::uint32_t a, std::uint32_t listener);
using AddColumnWithTextIdFn = void(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t textId,
                                                std::uint32_t type, std::uint32_t width, std::uint32_t a,
                                                std::uint32_t listener);

S3RE_HOOK(0x00423ab0, CListView_AddColumn, AddColumnFn, Original_CListView_AddColumn, CListView_AddColumn);
S3RE_HOOK(0x00423d30, CListView_AddColumnWithTextId, AddColumnWithTextIdFn, Original_CListView_AddColumnWithTextId,
          CListView_AddColumnWithTextId);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the list view at kThis with its column
// vector (fake vtable, data in the buffer), the element behind the vbptr
// +4, the header group a fake object. The list view's callees are
// recording stubs (the CColumn constructor records the caption by its
// text and writes the column's fields; TextAddress returns a text in the
// buffer or null); the string members run for real on the game's heap.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kColumnData = 0x0200;
constexpr std::size_t kText = 0x0400;  // TextAddress' text
constexpr std::uint32_t kConstructId = kColumnConstruct;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    if (call.callee == kTextAddress) {
        return hash % 3 == 0 ? 0 : base + static_cast<std::uint32_t>(kText);
    }
    if (call.callee == kColumnBareResize) {
        return hash % 3 == 0 ? 0 : 1;
    }
    if (call.callee == kColumnIndexCheck) {
        return hash % 8;
    }
    return hash ^ (hash >> 9);
}

// The CColumn constructor: records its arguments and the caption's text
// (not its heap buffer's address), writes the fields it would.
std::uint32_t __fastcall ConstructStub(std::uint32_t self, void*, std::uint32_t index, const String* caption,
                                       std::uint32_t type, std::uint32_t width, std::uint32_t a) {
    std::uint32_t values[8] = {index, type, width, a, caption->len, caption->allocator, 0, 0};
    std::memcpy(&values[6], msvc6::detail::CStr(caption), caption->len < 8 ? caption->len : 8);
    kit::Record(kConstructId, self, values, 8, false);
    auto* column = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(self));
    std::memset(column, 0, kColumnBytes);
    std::memcpy(column, &index, 4);
    std::memcpy(column + off::kColumnType, &type, 4);
    std::memcpy(column + off::kColumnWidth, &width, 4);
    return self;
}

void ListView(test::Rng& r, std::uint8_t* b) {
    const std::size_t columns = kThis + off::kColumns;
    kit::FakeObject(b, columns);
    kit::Link(b, columns + off::kVectorData, kColumnData);
    kit::Put(b, columns + off::kVectorCapacity, r.Chance(1, 2) ? 0 : r.Below(8));
    kit::Put(b, columns + off::kVectorLength, r.Chance(1, 3) ? 0 : r.Below(8));
    kit::Put(b, kThis + off::kLineCount, r.Below(4));
    b[kThis + off::kHeadersShown] = static_cast<std::uint8_t>(r.Below(3));
    kit::FakeObject(b, kThis + kHeaderGroup);
    kit::VbPtr(b, kThis + off::kElementVbPtr, 0x600, 0);
    const char* texts[] = {"", "Name", "a much longer column caption"};
    std::strcpy(reinterpret_cast<char*>(b + kText), texts[r.Below(3)]);
}

struct Members {
    AddColumnFn add = &CListView_AddColumn;
    AddColumnWithTextIdFn addWithText = &CListView_AddColumnWithTextId;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kColumnInsertAt, 2>()
        .This<kColumnDestroy, 0>()
        .This<kColumnIndexCheck, 1>()
        .This<kColumnBareResize, 1>()
        .This<kCreateCell, 2>()
        .This<kLayoutColumns, 0>()
        .This<kLayoutCells, 0>()
        .This<kGraphicsData, 0>()
        .This<kTextAddress, 2>();
    test::ScopedJump construct(kColumnConstruct, reinterpret_cast<const void*>(&ConstructStub));
    kit::Compare(
        ctx, "AddColumn", cases, ListView,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t type = r.Below(9), width = r.Next32(), a = r.Next32();
            Original_CListView_AddColumn(base + kThis, nullptr, type, width, a, r.Next32());
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t type = r.Below(9), width = r.Next32(), a = r.Next32();
            ours.add(base + kThis, nullptr, type, width, a, r.Next32());
            return 0u;
        },
        0, &Effect);
    kit::Compare(
        ctx, "AddColumnWithTextId", cases, ListView,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t id = r.Next32(), type = r.Below(9), width = r.Next32(), a = r.Next32();
            Original_CListView_AddColumnWithTextId(base + kThis, nullptr, id, type, width, a, r.Next32());
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t id = r.Next32(), type = r.Below(9), width = r.Next32(), a = r.Next32();
            ours.addWithText(base + kThis, nullptr, id, type, width, a, r.Next32());
            return 0u;
        },
        0, &Effect);
}

void __fastcall WrongAdd(std::uintptr_t self, void* edx, std::uint32_t type, std::uint32_t width, std::uint32_t a,
                         std::uint32_t listener) {
    CListView_AddColumn(self, edx, type, width, a ^ 1, listener);  // another allocator byte
}
void __fastcall WrongAddWithText(std::uintptr_t self, void* edx, std::uint32_t textId, std::uint32_t type,
                                 std::uint32_t width, std::uint32_t a, std::uint32_t listener) {
    CListView_AddColumnWithTextId(self, edx, textId, width, type, a, listener);  // type and width swapped
}

}  // namespace

S3RE_TEST(UiListViewColumns_MatchOriginal) {
    CompareAll(ctx, Members{}, 500);
}

S3RE_TEST(UiListViewColumns_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 2; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.add = &WrongAdd;
        } else {
            wrong.addWithText = &WrongAddWithText;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong member %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
