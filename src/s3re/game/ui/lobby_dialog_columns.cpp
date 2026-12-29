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

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/ui/lobby_dialog_layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game {
// framework/framework_small.cpp
PixelRect* __stdcall Lobby_ScaleBy4_44c450(PixelRect* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

namespace cols {
constexpr std::uint32_t kNoList = 0xffffffffu;
constexpr std::int32_t kWidthUnits = 56;  // (56 - count) * 3 / count
constexpr std::int32_t kLeft = 30;        // the first column's left edge
constexpr std::int32_t kGap = 3;          // between columns
constexpr std::int32_t kBarWidth = 6;     // part 3's width (part 2 ends 6 before the column's right edge)
constexpr std::int32_t kTop = 75;
constexpr std::int32_t kBottom = 139;
constexpr std::int32_t kBarBottom = 145;
S3RE_CODE_CONSTANT std::uintptr_t kScaleRect = S3RE_CODE(0x0044c450, Lobby_ScaleBy4_44c450);  // Lobby_ScaleBy4_44c450(out, left, top, right, bottom)
}  // namespace cols

namespace chat {
constexpr std::uint32_t kMaxRows = 5;
}  // namespace chat

// One part's rectangle (0x44c259..0x44c40c), in the lobby's units of 4.
void PlacePart(ui::CScreenElement* part, std::int32_t left, std::int32_t top, std::int32_t right,
               std::int32_t bottom) {
    PixelRect rect;
    const PixelRect* const scaled = S3RE_CALL(cols::kScaleRect, Lobby_ScaleBy4_44c450)(
        &rect, static_cast<std::uint32_t>(left), static_cast<std::uint32_t>(top),
        static_cast<std::uint32_t>(right), static_cast<std::uint32_t>(bottom));
    part->SetRect(scaled);
}

// The parts of a private chat's column.
struct ColumnParts {
    ui::CScreenElement* view;
    ui::CScreenElement* edit;
    ui::CScreenElement* send_button;
    ui::CScreenElement* close_button;
};

ColumnParts PartsOf(CLobbyDialog* self, std::int32_t column) {
    auto& view = column == 0 ? self->private_view0 : column == 1 ? self->private_view1 : self->private_view2;
    return {view.Element(), self->private_edits[column].Element(), self->private_send_buttons[column].Element(),
            self->private_close_buttons[column].Element()};
}

}  // namespace

// Purpose: Lays out the lobby dialog's side-by-side columns (probably the
// game setup's lists): shows as many columns as lists are set, splits the
// width among them and places each column's parts.
void __fastcall CLobbyDialog_LayoutColumns(CLobbyDialog* self, void*) {
    std::int32_t count = 0;
    for (const std::uint32_t id : self->slot_ids) {
        if (id != cols::kNoList) {
            ++count;
        }
    }
    if (count != 0) {
        const std::int32_t width = (cols::kWidthUnits - count) * 3 / count;
        auto* group = &self->spare_page;
        for (std::int32_t column = 0; column < 3; ++column) {
            const std::uint32_t show = count >= column + 1 ? 1u : 0u;
            const ColumnParts parts = PartsOf(self, column);
            for (ui::CScreenElement* const part : {parts.view, parts.edit, parts.send_button, parts.close_button}) {
                group->ShowChild(show, part);
            }
        }
        for (std::int32_t column = 0; column < 3; ++column) {
            const std::int32_t left = column == 0 ? cols::kLeft : width * column + cols::kLeft + cols::kGap;
            const std::int32_t right = width * (column + 1) + cols::kLeft;
            const std::int32_t barLeft = right - cols::kBarWidth;
            const ColumnParts parts = PartsOf(self, column);
            PlacePart(parts.view, left, cols::kTop, right, cols::kBottom);
            PlacePart(parts.edit, left, cols::kBottom, barLeft, cols::kBarBottom);
            PlacePart(parts.send_button, barLeft, cols::kBottom, right, cols::kBarBottom);
        }
    }
    self->ShowChild(static_cast<std::uint32_t>(count),
                    self->spare_page.Element());
}

using LayoutColumnsFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx);

S3RE_HOOK(0x0044c020, CLobbyDialog_LayoutColumns,decltype(&CLobbyDialog_LayoutColumns), Original_CLobbyDialog_LayoutColumns,
          CLobbyDialog_LayoutColumns);

// Purpose: Lays out the lobby dialog's chat zone: the optional list on top
// (up to five lines high), the chat view, the input line and the buttons
// beside it, then the side-by-side columns.
void __fastcall CLobbyDialog_LayoutChatZone(CLobbyDialog* self, void*) {
    auto* group = &self->chat_page;
    auto show = [&](std::uint32_t visible, ui::CScreenElement* element) { group->ShowChild(visible, element); };
    show(1, self->chat_view.Element());
    show(1, self->chat_edit.Element());
    show(1, self->chat_send_button.Element());
    show(1, self->player_list.Element());
    show(0, self->hidden_button.Element());
    show(0, self->private_chat_button.Element());
    show(0, self->private_button.Element());
    show(1, self->room_message_button.Element());
    show(1, &self->title);
    show(1, &self->splitter_v);

    // 0x44bc9f..0x44bd9d: the list on top.
    std::uint32_t top = 0;
    const std::uint32_t count = self->games.length;
    if (count == 0) {
        show(0, self->room_game_list.Element());
        show(0, &self->splitter_h);
    } else {
        const std::uint32_t rows = count > chat::kMaxRows ? chat::kMaxRows : count;
        const std::uint32_t lines = self->room_game_list.GetDefaultLineHeight() * rows;
        const std::uint32_t size = (lines + self->room_game_list.GetHeaderHeight() + 11) >> 2;
        top = size + 4;
        show(1, self->room_game_list.Element());
        show(1, &self->splitter_h);
        PlacePart(self->room_game_list.Element(), 30, 15, 195, static_cast<std::int32_t>(size + 15));
        PlacePart(&self->splitter_h, 30, static_cast<std::int32_t>(size + 15), 195,
                  static_cast<std::int32_t>(top + 15));
    }

    // 0x44bda2..0x44bff9: the chat area.
    const std::int32_t y = static_cast<std::int32_t>(top + 15);
    const std::int32_t bottom = self->private_chats.length != 0 ? 70 : 135;
    const std::int32_t bar = bottom - 6;
    PlacePart(&self->splitter_v, 145, y, 150, bottom);
    PlacePart(&self->title, 30, 5, 195, 11);
    PlacePart(self->chat_view.Element(), 30, y, 145, bar);
    PlacePart(self->chat_edit.Element(), 30, bar, 139, bottom);
    PlacePart(self->chat_send_button.Element(), 139, bar, 145, bottom);
    PlacePart(self->player_list.Element(), 150, y, 195, bar);
    PlacePart(self->help_button.Element(), 150, bar, 165, bottom);
    PlacePart(self->whisper_button.Element(), 165, bar, 180, bottom);
    PlacePart(self->ignore_button.Element(), 180, bar, 195, bottom);
    PlacePart(self->hidden_button.Element(), 189, bar, 195, bottom);
    PlacePart(self->private_chat_button.Element(), 169, bar, 175, bottom);
    PlacePart(self->private_button.Element(), 189, bar, 185, bottom);
    PlacePart(self->room_message_button.Element(), 165, 139, 195, 145);

    self->LayoutColumns();
    CButton* const button = self->default_send_button;
    if (button == nullptr) {
        return;
    }
    self->SetDefaultButton(button);
}

using LayoutChatZoneFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx);

S3RE_HOOK(0x0044bb50, CLobbyDialog_LayoutChatZone,decltype(&CLobbyDialog_LayoutChatZone), Original_CLobbyDialog_LayoutChatZone,
          CLobbyDialog_LayoutChatZone);

}  // namespace s3re::game::ui
