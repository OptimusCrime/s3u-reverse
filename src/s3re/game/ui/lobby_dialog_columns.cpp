// The lobby dialog's column layout (Menus::priv::CLobbyDialog,
// Dirk\LobbyDialogs.cpp; r19-part2). Thiscall, no arguments. Called once,
// at the end of Lobby_sub_44bb50. EAX: the last ShowChild's.
//
//   0x0044c020 CLobbyDialog::LayoutColumns (was Lobby_sub_44c020):
//              - count = how many of the three dwords +0x5e70, +0x5e74,
//                +0x5e78 are not -1 (probably the ids of up to three lists
//                shown side by side);
//              - count != 0: the column width w = (56 - count) * 3 / count
//                (signed division); column k (k = 1..3) consists of four
//                parts (+0x3500/+0x4204/+0x43b4/+0x4534 for column 1,
//                +0x3958/+0x4294/+0x4434/+0x45b4 for 2, +0x3db0/+0x4324/
//                +0x44b4/+0x4634 for 3), each a control whose element is a
//                virtual base (vbptr at +4); the group +0x48c shows each
//                part's element when count >= k (CScreenGroup::ShowChild
//                0x417090 (show, element), the element 0 for a null part);
//                then the first three parts of each column get their
//                rectangles (Lobby_ScaleBy4_44c450 on this into a local,
//                CScreenElement::SetRect 0x4156e0):
//                  part 1: (w*(k-1)+33 (30 for k=1), 75, w*k+30, 139)
//                  part 2: (w*(k-1)+33 (30 for k=1), 139, w*k+24, 145)
//                  part 3: (w*k+24, 139, w*k+30, 145)
//              - always: the group +0x38 ShowChild(count, element of +0x48c).
//
//   0x0044bb50 CLobbyDialog::LayoutChatZone (was Lobby_sub_44bb50): called
//              by Lobby_sub_449b40. EAX: SetDefaultButton's, or 0.
//              - the zone group +0x2ac shows the elements of +0x2608 (the
//                chat view), +0x2a5c (the chat input), +0x2aec, +0x2b70,
//                +0x2574 and the plain elements +0x32b4, +0x331c; hides
//                +0x312c, +0x31ac, +0x322c;
//              - the list +0x1fb8 (CListView) with n = +0x5dd8 entries: n = 0
//                hides it and the element +0x32f8 (top = 0); otherwise
//                shows both, s = (min(n, 5) * line height (0x4245b0) +
//                header height (0x424590) + 11) / 4 (unsigned), top = s + 4,
//                the list at (30, 15, 195, s + 15), +0x32f8 at (30, s + 15,
//                195, s + 19);
//              - y = top + 15, bottom = 70 when +0x5e2c is set, else 135,
//                bar = bottom - 6; rectangles (Lobby_ScaleBy4_44c450,
//                CScreenElement::SetRect 0x4156e0): +0x331c (145, y, 150,
//                bottom), +0x32b4 (30, 5, 195, 11), +0x2608 (30, y, 145,
//                bar), +0x2a5c (30, bar, 139, bottom), +0x2aec (139, bar,
//                145, bottom), +0x2b70 (150, y, 195, bar), +0x3340 (150,
//                bar, 165, bottom), +0x33d4 (165, bar, 180, bottom), +0x3468
//                (180, bar, 195, bottom), +0x312c (189, bar, 195, bottom),
//                +0x31ac (169, bar, 175, bottom), +0x322c (189, bar, 185,
//                bottom), +0x2574 (165, 139, 195, 145) (the parts with a
//                virtual-base element through their vbptr +4, the plain
//                elements directly);
//              - LayoutColumns 0x44c020; then, when +0x5ea0 is set,
//                CDialog::SetDefaultButton 0x427920 (+0x5ea0).

#include "game/call.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game::ui {

namespace {

namespace cols {
constexpr std::int32_t kListIds[] = {0x5e70, 0x5e74, 0x5e78};  // -1: not shown
constexpr std::uint32_t kNoList = 0xffffffffu;
constexpr std::int32_t kOuterGroup = 0x38;   // CScreenGroup
constexpr std::int32_t kColumnGroup = 0x48c;  // CScreenGroup (its element: vbptr at +0x490)
// The parts of the columns: [column][part].
constexpr std::int32_t kParts[3][4] = {
    {0x3500, 0x4204, 0x43b4, 0x4534},
    {0x3958, 0x4294, 0x4434, 0x45b4},
    {0x3db0, 0x4324, 0x44b4, 0x4634},
};
constexpr std::int32_t kVbPtr = 4;
constexpr std::int32_t kWidthUnits = 56;  // (56 - count) * 3 / count
constexpr std::int32_t kLeft = 30;        // the first column's left edge
constexpr std::int32_t kGap = 3;          // between columns
constexpr std::int32_t kBarWidth = 6;     // part 3's width (part 2 ends 6 before the column's right edge)
constexpr std::int32_t kTop = 75;
constexpr std::int32_t kBottom = 139;
constexpr std::int32_t kBarBottom = 145;
S3RE_CODE_CONSTANT std::uint32_t kShowChild = S3RE_CODE(0x00417090, CScreenGroup_ShowChild);  // CScreenGroup::ShowChild(show, element)
S3RE_CODE_CONSTANT std::uint32_t kScaleRect = S3RE_CODE(0x0044c450, Lobby_ScaleBy4_44c450);  // Lobby_ScaleBy4_44c450(out, left, top, right, bottom)
S3RE_CODE_CONSTANT std::uint32_t kSetRect = S3RE_CODE(0x004156e0, CScreenElement_SetRect);    // CScreenElement::SetRect(rect)
}  // namespace cols

namespace chat {
constexpr std::int32_t kZoneGroup = 0x2ac;     // CScreenGroup
constexpr std::int32_t kChatView = 0x2608;
constexpr std::int32_t kChatEdit = 0x2a5c;
constexpr std::int32_t kPart2aec = 0x2aec;
constexpr std::int32_t kPart2b70 = 0x2b70;
constexpr std::int32_t kPart2574 = 0x2574;
constexpr std::int32_t kHidden[] = {0x312c, 0x31ac, 0x322c};
constexpr std::int32_t kPlain32b4 = 0x32b4;    // plain elements (no virtual base)
constexpr std::int32_t kPlain331c = 0x331c;
constexpr std::int32_t kPlain32f8 = 0x32f8;
constexpr std::int32_t kButtons[] = {0x3340, 0x33d4, 0x3468};
constexpr std::int32_t kList = 0x1fb8;         // CListView
constexpr std::int32_t kListCount = 0x5dd8;
constexpr std::int32_t kCompact = 0x5e2c;      // nonzero: the chat ends higher
constexpr std::int32_t kDefaultButton = 0x5ea0;
constexpr std::uint32_t kMaxRows = 5;
S3RE_CODE_CONSTANT std::uint32_t kLineHeight = S3RE_CODE(0x004245b0, CListView_GetDefaultLineHeight);   // CListView::GetDefaultLineHeight
S3RE_CODE_CONSTANT std::uint32_t kHeaderHeight = S3RE_CODE(0x00424590, CListView_GetHeaderHeight);  // CListView::GetHeaderHeight
S3RE_CODE_CONSTANT std::uint32_t kLayoutColumns = S3RE_CODE(0x0044c020, CLobbyDialog_LayoutColumns);  // CLobbyDialog::LayoutColumns
S3RE_CODE_CONSTANT std::uint32_t kSetDefaultButton = S3RE_CODE(0x00427920, CDialog_SetDefaultButton);  // CDialog::SetDefaultButton
}  // namespace chat

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

// The element (virtual base through the vbptr at +4) of the part at
// `offset` (0 for a null part).
std::uintptr_t Element(std::uintptr_t self, std::int32_t offset) {
    const std::uintptr_t part = self + offset;
    if (part == 0) {
        return 0;
    }
    const std::uintptr_t vbptr = part + cols::kVbPtr;
    return vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
}

// One part's rectangle (0x44c259..0x44c40c).
void PlacePart(std::uintptr_t self, std::int32_t part, std::int32_t left, std::int32_t top, std::int32_t right,
               std::int32_t bottom) {
    std::uint8_t rect[16];
    const std::uint32_t scaled = CallThis(cols::kScaleRect, self, reinterpret_cast<std::uintptr_t>(rect), left, top,
                                          right, bottom);
    CallThis(cols::kSetRect, Element(self, part), scaled);
}

}  // namespace

// Purpose: Lays out the lobby dialog's side-by-side columns (probably the
// game setup's lists): shows as many columns as lists are set, splits the
// width among them and places each column's parts.
std::uint32_t __fastcall CLobbyDialog_LayoutColumns(CLobbyDialog* self, void*) {
    std::int32_t count = 0;
    for (const std::int32_t id : cols::kListIds) {
        if (Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), id) != cols::kNoList) {
            ++count;
        }
    }
    if (count != 0) {
        const std::int32_t width = (cols::kWidthUnits - count) * 3 / count;
        const std::uintptr_t group = reinterpret_cast<std::uintptr_t>(self) + cols::kColumnGroup;
        for (std::int32_t column = 0; column < 3; ++column) {
            const std::uint32_t show = count >= column + 1 ? 1u : 0u;
            for (const std::int32_t part : cols::kParts[column]) {
                CallThis(cols::kShowChild, group, show, Element(reinterpret_cast<std::uintptr_t>(self), part));
            }
        }
        for (std::int32_t column = 0; column < 3; ++column) {
            const std::int32_t left = column == 0 ? cols::kLeft : width * column + cols::kLeft + cols::kGap;
            const std::int32_t right = width * (column + 1) + cols::kLeft;
            const std::int32_t barLeft = right - cols::kBarWidth;
            PlacePart(reinterpret_cast<std::uintptr_t>(self), cols::kParts[column][0], left, cols::kTop, right, cols::kBottom);
            PlacePart(reinterpret_cast<std::uintptr_t>(self), cols::kParts[column][1], left, cols::kBottom, barLeft, cols::kBarBottom);
            PlacePart(reinterpret_cast<std::uintptr_t>(self), cols::kParts[column][2], barLeft, cols::kBottom, right, cols::kBarBottom);
        }
    }
    return CallThis(cols::kShowChild, reinterpret_cast<std::uintptr_t>(self) + cols::kOuterGroup, static_cast<std::uint32_t>(count),
                    Element(reinterpret_cast<std::uintptr_t>(self), cols::kColumnGroup));
}

using LayoutColumnsFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx);

S3RE_HOOK(0x0044c020, CLobbyDialog_LayoutColumns, decltype(&CLobbyDialog_LayoutColumns), Original_CLobbyDialog_LayoutColumns,
          CLobbyDialog_LayoutColumns);

namespace {

// A plain element's rectangle (no virtual base).
void PlaceElement(std::uintptr_t self, std::int32_t element, std::int32_t left, std::int32_t top,
                  std::int32_t right, std::int32_t bottom) {
    std::uint8_t rect[16];
    const std::uint32_t scaled = CallThis(cols::kScaleRect, self, reinterpret_cast<std::uintptr_t>(rect), left, top,
                                          right, bottom);
    CallThis(cols::kSetRect, self + element, scaled);
}

}  // namespace

// Purpose: Lays out the lobby dialog's chat zone: the optional list on top
// (up to five lines high), the chat view, the input line and the buttons
// beside it, then the side-by-side columns.
std::uint32_t __fastcall CLobbyDialog_LayoutChatZone(CLobbyDialog* self, void*) {
    const std::uintptr_t group = reinterpret_cast<std::uintptr_t>(self) + chat::kZoneGroup;
    auto show = [&](std::uint32_t visible, std::uintptr_t element) {
        CallThis(cols::kShowChild, group, visible, element);
    };
    show(1, Element(reinterpret_cast<std::uintptr_t>(self), chat::kChatView));
    show(1, Element(reinterpret_cast<std::uintptr_t>(self), chat::kChatEdit));
    show(1, Element(reinterpret_cast<std::uintptr_t>(self), chat::kPart2aec));
    show(1, Element(reinterpret_cast<std::uintptr_t>(self), chat::kPart2b70));
    for (const std::int32_t part : chat::kHidden) {
        show(0, Element(reinterpret_cast<std::uintptr_t>(self), part));
    }
    show(1, Element(reinterpret_cast<std::uintptr_t>(self), chat::kPart2574));
    show(1, reinterpret_cast<std::uintptr_t>(self) + chat::kPlain32b4);
    show(1, reinterpret_cast<std::uintptr_t>(self) + chat::kPlain331c);

    // 0x44bc9f..0x44bd9d: the list on top.
    std::uint32_t top = 0;
    const std::uint32_t count = self->games.length;
    if (count == 0) {
        show(0, Element(reinterpret_cast<std::uintptr_t>(self), chat::kList));
        show(0, reinterpret_cast<std::uintptr_t>(self) + chat::kPlain32f8);
    } else {
        const std::uint32_t rows = count > chat::kMaxRows ? chat::kMaxRows : count;
        const std::uint32_t lines = CallThis(chat::kLineHeight, reinterpret_cast<std::uintptr_t>(self) + chat::kList) * rows;
        const std::uint32_t size = (lines + CallThis(chat::kHeaderHeight, reinterpret_cast<std::uintptr_t>(self) + chat::kList) + 11) >> 2;
        top = size + 4;
        show(1, Element(reinterpret_cast<std::uintptr_t>(self), chat::kList));
        show(1, reinterpret_cast<std::uintptr_t>(self) + chat::kPlain32f8);
        PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kList, 30, 15, 195, static_cast<std::int32_t>(size + 15));
        PlaceElement(reinterpret_cast<std::uintptr_t>(self), chat::kPlain32f8, 30, static_cast<std::int32_t>(size + 15), 195,
                     static_cast<std::int32_t>(top + 15));
    }

    // 0x44bda2..0x44bff9: the chat area.
    const std::int32_t y = static_cast<std::int32_t>(top + 15);
    const std::int32_t bottom = self->private_chats.length != 0 ? 70 : 135;
    const std::int32_t bar = bottom - 6;
    PlaceElement(reinterpret_cast<std::uintptr_t>(self), chat::kPlain331c, 145, y, 150, bottom);
    PlaceElement(reinterpret_cast<std::uintptr_t>(self), chat::kPlain32b4, 30, 5, 195, 11);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kChatView, 30, y, 145, bar);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kChatEdit, 30, bar, 139, bottom);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kPart2aec, 139, bar, 145, bottom);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kPart2b70, 150, y, 195, bar);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kButtons[0], 150, bar, 165, bottom);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kButtons[1], 165, bar, 180, bottom);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kButtons[2], 180, bar, 195, bottom);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kHidden[0], 189, bar, 195, bottom);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kHidden[1], 169, bar, 175, bottom);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kHidden[2], 189, bar, 185, bottom);
    PlacePart(reinterpret_cast<std::uintptr_t>(self), chat::kPart2574, 165, 139, 195, 145);

    CallThis(chat::kLayoutColumns, reinterpret_cast<std::uintptr_t>(self));
    const std::uint32_t button = Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), chat::kDefaultButton);
    if (button == 0) {
        return 0;
    }
    return CallThis(chat::kSetDefaultButton, reinterpret_cast<std::uintptr_t>(self), button);
}

using LayoutChatZoneFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx);

S3RE_HOOK(0x0044bb50, CLobbyDialog_LayoutChatZone, decltype(&CLobbyDialog_LayoutChatZone), Original_CLobbyDialog_LayoutChatZone,
          CLobbyDialog_LayoutChatZone);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

// The dialog lies outside the kit's buffer (fields up to +0x5ea0); the code
// only reads it. Its parts' vbptrs lead to vbtables at kVbTables + 8k with
// random displacements.
constexpr std::int32_t kVbTables = 0x5f00;
alignas(16) std::uint8_t g_dialog[kVbTables + 0x100];

std::uint32_t Normalized(std::uint32_t value) {
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    if (value - self < sizeof(g_dialog)) {
        return 0xd1000000u + (value - static_cast<std::uint32_t>(self));
    }
    return kit::OnStack(value) ? kit::kStackTag : value;
}

std::uint32_t __fastcall FakeShowChild(std::uintptr_t self, void*, std::uint32_t show, std::uint32_t element) {
    const std::uint32_t args[2] = {show, Normalized(element)};
    return kit::Record(cols::kShowChild, Normalized(static_cast<std::uint32_t>(self)), args, 2, false);
}

std::uint32_t __fastcall FakeScaleRect(std::uintptr_t self, void*, std::uint32_t out, std::uint32_t left,
                                       std::uint32_t top, std::uint32_t right, std::uint32_t bottom) {
    const std::uint32_t args[5] = {Normalized(out), left, top, right, bottom};
    return kit::Record(cols::kScaleRect, Normalized(static_cast<std::uint32_t>(self)), args, 5, false);
}

std::uint32_t __fastcall FakeSetRect(std::uintptr_t self, void*, std::uint32_t rect) {
    const std::uint32_t args[1] = {rect};
    return kit::Record(cols::kSetRect, Normalized(static_cast<std::uint32_t>(self)), args, 1, false);
}

std::uintptr_t PrepareDialog(test::Rng& r) {
    r.Fill(g_dialog, sizeof(g_dialog));
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    for (const std::int32_t id : cols::kListIds) {
        if (r.Below(3) == 0) {
            Field<std::uint32_t>(self, id) = cols::kNoList;
        }
    }
    std::size_t k = 0;
    auto link = [&](std::int32_t part) {
        const std::uintptr_t vbtable = self + kVbTables + 8 * k++;
        Field<std::uint32_t>(self, part + cols::kVbPtr) = static_cast<std::uint32_t>(vbtable);
        Field<std::int32_t>(vbtable, 4) = static_cast<std::int32_t>(r.Below(0x40)) - 0x20;
    };
    for (const auto& column : cols::kParts) {
        for (const std::int32_t part : column) {
            link(part);
        }
    }
    link(cols::kColumnGroup);
    return self;
}

void NoSetup(test::Rng&, std::uint8_t*) {}

int CompareLayout(test::Context& ctx, LayoutColumnsFn ours, int cases) {
    struct Patch {
        std::uint32_t address;
        const void* fake;
    };
    const Patch patches[] = {
        {cols::kShowChild, reinterpret_cast<const void*>(&FakeShowChild)},
        {cols::kScaleRect, reinterpret_cast<const void*>(&FakeScaleRect)},
        {cols::kSetRect, reinterpret_cast<const void*>(&FakeSetRect)},
    };
    for (const Patch& p : patches) {
        test::PatchJump(p.address, p.fake);
    }
    auto make = [](LayoutColumnsFn fn) {
        return [fn](std::uintptr_t, test::Rng& r) {
            auto* self = reinterpret_cast<CLobbyDialog*>(PrepareDialog(r));
            return fn(self, nullptr);
        };
    };
    const bool ok =
        kit::Compare(ctx, "LayoutColumns", cases, NoSetup, make(Original_CLobbyDialog_LayoutColumns), make(ours));
    for (auto it = std::rbegin(patches); it != std::rend(patches); ++it) {
        test::UnpatchJump(it->address);
    }
    return ok ? 0 : 1;
}

// Wrong: the second column's bar starts one unit later.
std::uint32_t __fastcall WrongLayout(CLobbyDialog* self, void* edx) {
    const std::uint32_t result = CLobbyDialog_LayoutColumns(self, edx);
    if (Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), cols::kListIds[0]) != cols::kNoList) {
        PlacePart(reinterpret_cast<std::uintptr_t>(self), cols::kParts[1][2], 1, 2, 3, 4);
    }
    return result;
}

// ---- LayoutChatZone

std::uint32_t __fastcall FakeLineHeight(std::uintptr_t self, void*) {
    return kit::Record(chat::kLineHeight, Normalized(static_cast<std::uint32_t>(self)), nullptr, 0, false);
}
std::uint32_t __fastcall FakeHeaderHeight(std::uintptr_t self, void*) {
    return kit::Record(chat::kHeaderHeight, Normalized(static_cast<std::uint32_t>(self)), nullptr, 0, false);
}
std::uint32_t __fastcall FakeLayoutColumns(std::uintptr_t self, void*) {
    return kit::Record(chat::kLayoutColumns, Normalized(static_cast<std::uint32_t>(self)), nullptr, 0, false);
}
std::uint32_t __fastcall FakeSetDefaultButton(std::uintptr_t self, void*, std::uint32_t button) {
    const std::uint32_t args[1] = {button};
    return kit::Record(chat::kSetDefaultButton, Normalized(static_cast<std::uint32_t>(self)), args, 1, false);
}

std::uintptr_t PrepareChatDialog(test::Rng& r) {
    r.Fill(g_dialog, sizeof(g_dialog));
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    std::size_t k = 0;
    auto link = [&](std::int32_t part) {
        const std::uintptr_t vbtable = self + kVbTables + 8 * k++;
        Field<std::uint32_t>(self, part + cols::kVbPtr) = static_cast<std::uint32_t>(vbtable);
        Field<std::int32_t>(vbtable, 4) = static_cast<std::int32_t>(r.Below(0x40)) - 0x20;
    };
    for (const std::int32_t part : {chat::kChatView, chat::kChatEdit, chat::kPart2aec, chat::kPart2b70,
                                    chat::kPart2574, chat::kList, chat::kHidden[0], chat::kHidden[1],
                                    chat::kHidden[2], chat::kButtons[0], chat::kButtons[1], chat::kButtons[2]}) {
        link(part);
    }
    switch (r.Below(4)) {
    case 0: Field<std::uint32_t>(self, chat::kListCount) = 0; break;
    case 1: Field<std::uint32_t>(self, chat::kListCount) = r.Below(8); break;
    default: break;  // random
    }
    if (r.Below(2) == 0) {
        Field<std::uint32_t>(self, chat::kCompact) = 0;
    }
    if (r.Below(3) == 0) {
        Field<std::uint32_t>(self, chat::kDefaultButton) = 0;
    }
    return self;
}

int CompareChatZone(test::Context& ctx, LayoutChatZoneFn ours, int cases) {
    struct Patch {
        std::uint32_t address;
        const void* fake;
    };
    const Patch patches[] = {
        {cols::kShowChild, reinterpret_cast<const void*>(&FakeShowChild)},
        {cols::kScaleRect, reinterpret_cast<const void*>(&FakeScaleRect)},
        {cols::kSetRect, reinterpret_cast<const void*>(&FakeSetRect)},
        {chat::kLineHeight, reinterpret_cast<const void*>(&FakeLineHeight)},
        {chat::kHeaderHeight, reinterpret_cast<const void*>(&FakeHeaderHeight)},
        {chat::kLayoutColumns, reinterpret_cast<const void*>(&FakeLayoutColumns)},
        {chat::kSetDefaultButton, reinterpret_cast<const void*>(&FakeSetDefaultButton)},
    };
    for (const Patch& p : patches) {
        test::PatchJump(p.address, p.fake);
    }
    auto make = [](LayoutChatZoneFn fn) {
        return [fn](std::uintptr_t, test::Rng& r) {
            auto* self = reinterpret_cast<CLobbyDialog*>(PrepareChatDialog(r));
            return fn(self, nullptr);
        };
    };
    const bool ok =
        kit::Compare(ctx, "LayoutChatZone", cases, NoSetup, make(Original_CLobbyDialog_LayoutChatZone), make(ours));
    for (auto it = std::rbegin(patches); it != std::rend(patches); ++it) {
        test::UnpatchJump(it->address);
    }
    return ok ? 0 : 1;
}

// Wrong: one more rectangle for +0x331c.
std::uint32_t __fastcall WrongChatZone(CLobbyDialog* self, void* edx) {
    const std::uint32_t result = CLobbyDialog_LayoutChatZone(self, edx);
    PlaceElement(reinterpret_cast<std::uintptr_t>(self), chat::kPlain331c, 1, 2, 3, 4);
    return result;
}

}  // namespace

S3RE_TEST(LobbyLayoutChatZone_MatchOriginal) {
    CompareChatZone(ctx, &CLobbyDialog_LayoutChatZone, 3000);
}

S3RE_TEST(LobbyLayoutChatZone_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareChatZone(probe, &WrongChatZone, 300) > 0);
}

S3RE_TEST(LobbyLayoutColumns_MatchOriginal) {
    CompareLayout(ctx, &CLobbyDialog_LayoutColumns, 3000);
}

S3RE_TEST(LobbyLayoutColumns_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareLayout(probe, &WrongLayout, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
