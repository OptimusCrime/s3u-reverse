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

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "watcom/vector_base.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
// ui/screen_element.cpp
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();
// ui/ui_group_members.cpp
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_CColumn_insertAt(ColumnVector* self, void*, std::int32_t index,
                                                             ListColumn* value);
// ui/ui_list_parts.cpp
ListColumn* __fastcall CListView_CColumn_CColumn(ListColumn* self, void*, std::uint32_t index, const msvc6::String* text,
                                                 std::uint32_t type, std::uint32_t width, std::uint32_t image);
// ui/ui_list_view_cell_create.cpp
// ui/ui_list_view_cells.cpp
// ui/ui_list_view_setters.cpp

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

constexpr std::uint32_t kAnyLanguage = 0xffffffffu;  // TextAddress' second argument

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
std::uint32_t InsertColumn(ui::CListView* self, String* caption, std::uint32_t type, std::uint32_t width,
                           std::uint32_t a) {
    const std::uint32_t index = self->columns.length;
    ListColumn temporary;  // built by CColumn's constructor
    ListColumn* const column = S3RE_CALL(kColumnConstruct, CListView_CColumn_CColumn)(&temporary, nullptr, index, caption,
                                                                                      type, width, a);
    S3RE_CALL(kColumnInsertAt, WCValOrderedVector_CColumn_insertAt)(&self->columns, nullptr, self->columns.length,
                                                                    column);
    temporary.Destroy();
    return index;
}

// From the listener on (the common tail).
void FinishColumn(ui::CListView* self, std::uint32_t index, ui::CellCallback* listener) {
    ColumnChecked(self, index).click_listener = listener;
    for (std::uint32_t line = 0; line < self->lines.length; ++line) {
        self->CreateCell(line, index);
    }
    if (self->headers_shown != 0) {
        ui::CScreenElement* const header = ColumnBare(self, index).header;
        self->header_group.AddChild(header);
    }
    self->LayoutColumns();
    self->LayoutCells();
}

}  // namespace

// Purpose: Appends a column without a caption to a list view (a cell in
// every line, its header if headers are shown).
void __fastcall CListView_AddColumn(ui::CListView* self, void*, std::uint32_t type, std::uint32_t width,
                                    std::uint32_t a, s3re::game::ui::CellCallback* listener) {
    String caption = EmptyString(a);
    String empty = EmptyString(a);
    AssignText(&empty, texts::kEmpty.c_str());
    String copy{};
    const std::uint8_t copyAllocator = 0;
    copy.FromSubstr(&empty, 0, 0xffffffffu, &copyAllocator);
    msvc6::String_AssignSubstr(&caption, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&empty, nullptr, 1);
    const std::uint32_t index = InsertColumn(self, &caption, type, width, a);
    DestroyCaption(&caption);
    FinishColumn(self, index, listener);
}

// Purpose: Appends a column with a caption (a text id) to a list view.
void __fastcall CListView_AddColumnWithTextId(ui::CListView* self, void*, std::uint32_t textId, std::uint32_t type,
                                              std::uint32_t width, std::uint32_t a, s3re::game::ui::CellCallback* listener) {
    String caption = EmptyString(textId);
    auto* graphics = S3RE_CALL(kGraphicsData, Dialog_GraphicsData)();
    const auto* text = (graphics)->TextAddress(textId, kAnyLanguage);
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

using AddColumnFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t type, std::uint32_t width,
                                      std::uint32_t a, ui::CellCallback* listener);
using AddColumnWithTextIdFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t textId,
                                                std::uint32_t type, std::uint32_t width, std::uint32_t a,
                                                ui::CellCallback* listener);

S3RE_HOOK(0x00423ab0, CListView_AddColumn, decltype(&CListView_AddColumn), Original_CListView_AddColumn, CListView_AddColumn);
S3RE_HOOK(0x00423d30, CListView_AddColumnWithTextId, decltype(&CListView_AddColumnWithTextId), Original_CListView_AddColumnWithTextId,
          CListView_AddColumnWithTextId);

}  // namespace s3re::game
