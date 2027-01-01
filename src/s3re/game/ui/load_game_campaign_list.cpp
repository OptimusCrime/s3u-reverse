#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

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
    {8, 0x900d7, 0},   {16, 0x900d8, 8},  {24, 0x900d9, 16},  // I. Roman / Egyptian / Asian
    {32, 0x9011f, 24}, {40, 0x90120, 32}, {48, 0x90121, 40},  // II.
    {60, 0x9015b, 48}, {72, 0x9015c, 60},                     // Amazon, 3 Gods
};

void AddMission(CLoadGameDialog* self, std::int32_t row, std::int32_t mission) {
    self->list.AddLine(kAppendRow, 0u);
    self->indices.Append(mission);
    char label[1024];  // the original's frame buffer (unwritten past the last campaign: unreachable)
    for (const Campaign& c : kCampaigns) {
        if (mission < c.end) {
            const char* const name = self->graphics->TextAddress(c.text, kAnyRace);
            msvc6::Sprintf(label, texts::kMissionLabelFormat.c_str(), mission - c.first + 1, name);
            break;
        }
    }
    std::string text;
    text = label;
    self->list.SetCellText(row, 0u, &text);
}

}  // namespace

S3RE_METHOD(0x0047ad90, CLoadGameDialog::FillCampaignList);

// Fills the load dialog's list with the campaign missions the player has unlocked, labelled "number. campaign".
void CLoadGameDialog::FillCampaignList() {
    std::int32_t missions = kMissionsBase;
    list.Clear();
    list.AddColumnWithTextId(kColumnTitle, 0u, kColumnWidth, kColumnHeight, nullptr);
    indices.Clear();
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
            AddMission(this, row, mission);
        }
    }
}

}  // namespace s3re::game
