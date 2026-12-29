// CListView's line layout and AddLine (Dirk\dialog.cpp, wip/listview-r10).
// Thiscall on the list view's start; fields and operator[] variants
// ("checked", "bare", "ordered"): game/ui/list_view_access.h.
//
// CListView::LayoutLines (0x004252c0): the client rect (+0x4e0) from the
//   element's rect: top + 4 (+ the header height +0x180 with headers shown
//   +0x4f2), bottom - 4, left + 4, right - 4 (written in that order). A
//   rect r = {0, 0, 0, 0}. The lines above the top line (+0x190; while
//   below min(top line, line count), unsigned, both re-read): y (+8;
//   checked) = 0, their group's element (+0x10, behind its vbptr; checked,
//   no null test) SetRect 0x4156e0(r), and the group (ordered; null: 0)
//   hidden in the rows group (+0x38; CScreenGroup::ShowChild 0x417090(0,
//   element)). Then visible lines (+0x188) = 0 and r = {client left,
//   client top, client right, client top}; unless client top > client
//   bottom (signed), from the top line while lines remain: r.top =
//   r.bottom, r.bottom = r.top + height (+4), y = r.top, the group's element
//   SetRect(r) (all ordered), ShowChild(the line's hidden byte +0xc
//   (ordered) ? 0 : 1, the group's element or 0 (bare)), visible + 1,
//   until r.bottom > client bottom (re-read). The lines after: hidden
//   (bare). If r.bottom < client bottom: with the default line height h
//   (+0x184; never 0, it divides), n = (client bottom - r.bottom - 1) / h
//   (signed), visible += n + 1, r.bottom += (n + 1) * h. Fully visible
//   (+0x18c) = visible if r.bottom <= client bottom, else visible - 1.
//   Then UpdateScrollBar 0x425b50; EAX = its result.
// CListView::AddLine (0x004240f0): (height (-1: the default +0x184), flag)
//   ret 8: a CLine temporary (CLine::CLine 0x4276d0(line count, height,
//   flag)) inserted at the end (index = the line count re-read; below 0:
//   0) with WCValOrderedVector<CLine>::insert inlined: a full vector
//   (length == capacity) grows by its step (+0x18; 0: no insert) through
//   the bare resize 0x429b50 (failure: no insert), a length above the new
//   capacity (unsigned) clamped; at the end (index == length) the element
//   copy-constructed (0x4277a0; unless its address is null), otherwise the
//   last one copied one up and the rest assigned (0x427800) one up from
//   length - 2 down to index (signed, data re-read) and the temporary
//   assigned at index; length and filled + 1. The temporary destroyed
//   (~CLine 0x4277d0), then every column's cell created for the line
//   (CreateCell 0x425ca0(first line count, column), count re-read),
//   LayoutLines, LayoutCells. EAX = LayoutCells' (no caller uses it). The
//   original's unwind states for the temporary are left out: nothing
//   between its constructor and destructor throws (the resize returns 0
//   when out of memory; the CLine copy and assignment only move fields).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "game/ui/ui_control_fields.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::game {
struct ListLine;
s3re::game::ListLine* __fastcall CListView_CLine_CLine(s3re::game::ListLine* self, void*, std::uint32_t index, std::uint32_t height, std::uint32_t hidden);  // 0x4276d0
std::uint32_t __fastcall WCBareVectorBase_CLine_resize(LineVector* self, void*, std::uint32_t n);  // 0x429b50
}  // namespace s3re::game
namespace s3re::watcom {
struct VectorBase;
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_group_members.cpp
void __fastcall CLine_Destroy(s3re::game::ListLine* self, void*);
// ui/ui_list_view_cell_create.cpp
// ui/ui_list_view_cells.cpp
// ui/ui_list_view_lines.cpp
std::uint32_t __fastcall CListView_LayoutLines(ui::CListView* self, void*);
// ui/ui_list_view_setters.cpp

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

S3RE_CODE_CONSTANT std::uintptr_t kElementSetRect = S3RE_CODE(0x004156e0, CScreenElement_SetRect);  // CScreenElement::SetRect (ours)
constexpr std::uintptr_t kGroupShowChild = 0x00417090;  // CScreenGroup::ShowChild (ours)
constexpr std::uintptr_t kUpdateScrollBar = 0x00425b50;  // CListView::UpdateScrollBar (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineConstruct = S3RE_CODE(0x004276d0, CListView_CLine_CLine);   // CListView::CLine::CLine (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineCopy = S3RE_CODE(0x004277a0, CLine_CopyConstruct);        // CLine::CLine(const&) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineAssign = S3RE_CODE(0x00427800, CLine_Assign);      // CLine::operator= (ours)
constexpr std::uintptr_t kLineDestroy = 0x004277d0;     // CLine::~CLine (ours)
constexpr std::uintptr_t kCreateCell = 0x00425ca0;      // CListView::CreateCell
constexpr std::uintptr_t kLayoutLines = 0x004252c0;     // CListView::LayoutLines (ours)
constexpr std::uintptr_t kLayoutCells = 0x004258f0;     // CListView::LayoutCells (ours)

constexpr std::int32_t kClientInset = 4;
constexpr std::uint32_t kDefaultHeight = 0xffffffffu;  // AddLine's "use the default line height"
constexpr std::int32_t kVectorStep = 0x18;              // a Watcom vector's growth step

// Shows or hides a line's cells.
void ShowLine(ui::CListView* self, std::uint32_t shown, const ListLine& line) {
    self->ShowChild(shown, line.cells == nullptr ? nullptr : line.cells->Element());
}

}  // namespace

// Purpose: Places the lines of a list view from its top line down, shows
// those that fit (and are not hidden), hides the rest, and updates the
// scroll bar.
std::uint32_t __fastcall CListView_LayoutLines(ui::CListView* self, void*) {
    PixelRect& client = self->client;
    if (self->headers_shown != 0) {
        client.top = self->Element()->rect.top + static_cast<std::int32_t>(self->header_height) + kClientInset;
    } else {
        client.top = self->Element()->rect.top + kClientInset;
    }
    client.bottom = self->Element()->rect.bottom - kClientInset;
    client.left = self->Element()->rect.left + kClientInset;
    client.right = self->Element()->rect.right - kClientInset;

    PixelRect r{0, 0, 0, 0};
    const auto topLine = [&] { return static_cast<std::uint32_t>(self->top_line); };
    for (std::uint32_t line = 0; line < (topLine() < self->lines.length ? topLine() : self->lines.length); ++line) {
        LineChecked(self, line).y = r.top;
        LineChecked(self, line).cells->Element()->SetRect(&r);
        ShowLine(self, 0, LineOrdered(self, line));
    }

    std::uint32_t line = topLine();
    r = PixelRect{client.left, client.top, client.right, client.top};
    auto& visible = self->visible_lines;
    visible = 0;
    if (client.top <= client.bottom) {
        while (line < self->lines.length) {
            r.top = r.bottom;
            r.bottom = LineOrdered(self, line).height + r.top;
            LineOrdered(self, line).y = r.top;
            LineOrdered(self, line).cells->Element()->SetRect(&r);
            const bool hidden = LineOrdered(self, line).hidden != 0;
            ShowLine(self, hidden ? 0 : 1, LineBare(self, line));
            ++visible;
            ++line;
            if (r.bottom > client.bottom) {
                break;
            }
        }
    }
    for (; line < self->lines.length; ++line) {
        ShowLine(self, 0, LineBare(self, line));
    }

    const std::int32_t bottom = client.bottom;
    if (r.bottom < bottom) {
        const auto height = static_cast<std::int32_t>(self->default_line_height);
        const auto rest = static_cast<std::int32_t>(static_cast<std::uint32_t>(bottom) -
                                                    static_cast<std::uint32_t>(r.bottom) - 1);
        const std::int32_t more = rest / height + 1;
        visible = static_cast<std::int32_t>(static_cast<std::uint32_t>(visible) + static_cast<std::uint32_t>(more));
        r.bottom = static_cast<std::int32_t>(static_cast<std::uint32_t>(r.bottom) +
                                             static_cast<std::uint32_t>(more) * static_cast<std::uint32_t>(height));
    }
    self->fully_visible_lines = r.bottom <= bottom ? visible : visible - 1;
    return self->UpdateScrollBar();
}

// Purpose: Appends a line to a list view (with a cell for every column) and
// lays the view out again.
void __fastcall CListView_AddLine(ui::CListView* self, void*, std::uint32_t height, std::uint32_t flag) {
    if (height == kDefaultHeight) {
        height = self->default_line_height;
    }
    const std::uint32_t newLine = self->lines.length;
    ListLine temporary;  // built by CLine's constructor
    ListLine* const added = &temporary;
    S3RE_CALL(kLineConstruct, CListView_CLine_CLine)(added, nullptr, newLine, height, flag);

    LineVector& lines = self->lines;
    auto index = static_cast<std::int32_t>(lines.length);
    if (index < 0) {
        index = 0;
    }
    bool room = true;
    if (lines.length == lines.capacity) {
        const std::uint32_t step = self->lines.grow;
        const std::uint32_t capacity = step + lines.capacity;
        room = step != 0 && S3RE_CALL(kLineBareResize, WCBareVectorBase_CLine_resize)(&lines, nullptr, capacity) != 0;
        if (room && lines.length > capacity) {
            lines.length = capacity;
        }
    }
    if (room) {
        const std::uint32_t count = lines.length;
        const auto entry = [&](std::uint32_t k) { return lines.Elements() + k; };
        if (static_cast<std::uint32_t>(index) == count) {
            ListLine* const at = entry(static_cast<std::uint32_t>(index));
            if (at != nullptr) {
                at->CopyConstruct(added);
            }
        } else {
            ListLine* const end = entry(count);
            if (end != nullptr) {
                end->CopyConstruct(end - 1);
            }
            for (auto k = static_cast<std::int32_t>(lines.length - 2); k >= index; --k) {
                ListLine* const at = entry(static_cast<std::uint32_t>(k));
                (at + 1)->Assign(at);
            }
            entry(static_cast<std::uint32_t>(index))->Assign(added);
        }
        ++lines.length;
        ++lines.filled;
    }
    added->Destroy();
    for (std::uint32_t column = 0; column < self->columns.length; ++column) {
        self->CreateCell(newLine, column);
    }
    self->LayoutLines();
    self->LayoutCells();
}

using LayoutFn = std::uint32_t(__fastcall*)(ui::CListView* self, void* edx);
using AddLineFn = std::uint32_t(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t height, std::uint32_t flag);

S3RE_HOOK(0x004252c0, CListView_LayoutLines, decltype(&CListView_LayoutLines), Original_CListView_LayoutLines, CListView_LayoutLines);
S3RE_HOOK(0x004240f0, CListView_AddLine,decltype(&CListView_AddLine), Original_CListView_AddLine, CListView_AddLine);

}  // namespace s3re::game
