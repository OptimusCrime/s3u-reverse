// Menus::priv::CLoadGameDialog::FillCampaignList (0x0047ad90;
// Dirk\netdialogs.cpp, b3-part2). thiscall, no arguments; EAX = the
// number of missions looked at (the loop counter at its end).
//
//   The list view (+0x120): Clear 0x423a20, a column (0x900e6, 0, 400,
//   32, 0) 0x423d30. The mission index vector (+0x100, a Watcom int
//   vector: data +0x108, +0x10c, +0x110, count +0x114) cleared inline:
//   operator delete(data) 0x61e4ef, +0x110 = min(+0x110, 0) (as the
//   original computes it: kept when negative, else 0), the others 0.
//   Missions: 24 (three campaigns of 8), 48 with the second mission CD
//   (GameConfig 0x7a7af0, 0x413bc0), 72 with the Amazons (0x413bd0: two
//   campaigns of 12). For each mission i that the configuration has
//   unlocked (0x413ee0 (i)): a list row (0x4240f0 (-1, 0)), the index i
//   inserted at the vector's end (0x428d10 (count, &i)), the label
//   sprintf("%i. %s", number in its campaign, campaign name (TextAddress
//   (id, -1) on +0xc4)) 0x61f27e into a 1 KB buffer, the label string
//   built inline (inline_message_kit.h BuildMessage: states 0..2), the
//   row's cell 0 set (0x4245c0 (row, 0, &label); state 3: ~string), the
//   label erased (state 4: _Tidy_free) and _Tidy(true).
// The label string's allocator byte is an uninitialized frame byte of the
// original; ours 0.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/texts.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
// framework/game_config_members.cpp
// graphics/graphics_helpers.cpp
// ui/ui_dialog_setters.cpp
// ui/ui_list_view_columns.cpp
// ui/ui_list_view_lines.cpp
// ui/ui_list_view_setters.cpp
void __fastcall CListView_SetCellText(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                      const msvc6::String* text);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uint32_t kColumnTitle = 0x900e6;  // raw-ok: a text id
constexpr std::uint32_t kColumnWidth = 400;
constexpr std::uint32_t kColumnHeight = 32;
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kAppendRow = 0xffffffffu;

constexpr std::int32_t kMissionsBase = 24;
constexpr std::int32_t kMissionsWithCd = 48;
constexpr std::int32_t kMissionsWithAmazons = 72;

// The campaigns: the first mission index after each, its name's text id
// and the number of its first mission minus one.
struct Campaign {
    std::int32_t end;
    std::uint32_t text;
    std::int32_t first;
};
constexpr Campaign kCampaigns[] = {
    {8, 0x900d7, 0},  {16, 0x900d8, 8},  {24, 0x900d9, 16},  // I. Roman / Egyptian / Asian
    {32, 0x9011f, 24}, {40, 0x90120, 32}, {48, 0x90121, 40},  // II.
    {60, 0x9015b, 48}, {72, 0x9015c, 60},                     // Amazon, 3 Gods
};

void ClearMissionVector(CLoadGameDialog* self) {
    const std::int32_t field110 = self->indices.filled;
    const std::int32_t kept = field110 >= 0 ? 0 : field110;
    msvc6::GameOperatorDelete(self->indices.data);
    self->indices.filled = kept;
    self->indices.data = nullptr;
    self->indices.capacity = 0;
    self->indices.length = 0;
}

void AddMission(CLoadGameDialog* self, std::int32_t row, std::int32_t* mission) {
    self->list.AddLine(kAppendRow, 0u);
    watcom::IntVectorOf(&self->indices)->AppendFrom(mission);
    char label[1024];  // the original's frame buffer (unwritten past the last campaign: unreachable)
    for (const Campaign& c : kCampaigns) {
        if (*mission < c.end) {
            const char* const name = self->graphics->TextAddress(c.text, kAnyRace);
            msvc6::Sprintf(label, texts::kMissionLabelFormat.c_str(), *mission - c.first + 1, name);
            break;
        }
    }
    const std::uint8_t allocator = 0;
    String text;
    ui::message::StartEmpty(&text, allocator);
    S3RE_TRY {
        ui::message::BuildMessage(&text, label, allocator);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            ui::message::TidyFree(&text);
        }
    } S3RE_END;
    S3RE_TRY {
        self->list.SetCellText(row, 0u, &text);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            text.Destroy();
        }
    } S3RE_END;
    S3RE_TRY {
        msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            ui::message::TidyFree(&text);
        }
    } S3RE_END;
    msvc6::String_Tidy(&text, nullptr, 1);
}

}  // namespace

void __fastcall CLoadGameDialog_FillCampaignList(CLoadGameDialog* self, void* edx);
using FillCampaignListFn = decltype(&CLoadGameDialog_FillCampaignList);

S3RE_HOOK(0x0047ad90, CLoadGameDialog_FillCampaignList, FillCampaignListFn,
          Original_CLoadGameDialog_FillCampaignList, CLoadGameDialog_FillCampaignList);

// Purpose: Fills the load dialog's list with the campaign missions the
// player has unlocked, labelled "number. campaign".
void __fastcall CLoadGameDialog_FillCampaignList(CLoadGameDialog* self, void*) {
    std::int32_t missions = kMissionsBase;
    self->list.Clear();
    self->list.AddColumnWithTextId(kColumnTitle, 0u, kColumnWidth, kColumnHeight, 0u);
    ClearMissionVector(self);
    if ((g_config.get().HasMissionCD() & 0xff) != 0) {
        missions = kMissionsWithCd;
    }
    if ((g_config.get().HasAmazons() & 0xff) != 0) {
        missions = kMissionsWithAmazons;
    }
    std::int32_t mission = 0;
    std::int32_t row = -1;
    for (; mission < missions; ++mission) {
        if ((g_config.get().HasCampaignId(mission) & 0xff) != 0) {
            ++row;
            AddMission(self, row, &mission);
        }
    }
}

}  // namespace s3re::game
