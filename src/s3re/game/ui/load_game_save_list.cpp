#include "game/ui/controls_layout.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "msvc6/dates.h"
#include "system/c_library.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "registration.h"

#include "game/ui/menu_dialogs_layout.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;
namespace msg = ui::message;

constexpr std::uint32_t kTextBytes = 0x800;
constexpr std::uint32_t kOpenMode = 5;
constexpr std::uint32_t kHeaderChunk = 0;
constexpr std::int32_t kMinimumVersion = 150;

constexpr std::int32_t kNoMission = -1;
constexpr std::int32_t kMission98 = 98;
constexpr std::uint32_t kTextMission98 = 0x900ef;  // raw-ok: text ids
constexpr std::uint32_t kColumnDate = 0x900e5;     // raw-ok
constexpr std::uint32_t kColumnName = 0x900e6;     // raw-ok
constexpr std::uint32_t kColumnWidth = 200;
constexpr std::uint32_t kAppendRow = 0xffffffffu;

// The campaigns: the first mission index after each, its name's text id
// and the number of its first mission minus one (as in FillCampaignList).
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

// Passes `text` to `use`.
template <typename Use>
void WithInlineString(const char* text, Use use) {
    std::string s;
    if (text != nullptr) {
        s = text;
    }
    use(&s);
}

using fileformats::SaveHeaderChunk;

const SaveHeaderChunk& Header(CLoadGameDialog* self, std::uint32_t i) {
    return self->chunks.At(static_cast<std::int32_t>(i));
}

// One save file: its header chunk and its name kept when the version fits.
void ReadSave(CLoadGameDialog* self, fileformats::CMapFile* mapFile, const std::string* folder, const char* fileName) {
    const std::string path = *folder + fileName;
    mapFile->Open(&path, kOpenMode);
    const auto* const chunk = static_cast<const SaveHeaderChunk*>(mapFile->GetChunk(kHeaderChunk, 0u));
    if (chunk != nullptr) {
        const std::int32_t version = chunk->version;
        if (version >= kMinimumVersion && version <= g_versionNumber.get()) {
            self->chunks.Append(*chunk);
            WithInlineString(fileName, [&](const std::string* name) { self->names.Append(*name); });
        }
    }
    mapFile->Close();
}

void SetCell(CLoadGameDialog* self, std::uint32_t row, std::uint32_t column, const char* text) {
    WithInlineString(text, [&](std::string* cell) { self->list.SetCellText(row, column, cell); });
}

// Cell 1's mission label into `buffer` (unchanged from mission 72 on).
void FormatMission(CLoadGameDialog* self, std::uint32_t row, char* buffer) {
    for (const Campaign& campaign : kCampaigns) {
        if (Header(self, row).mission_minus_one < campaign.end) {
            const SaveHeaderChunk& header = Header(self, row);
            const char* const name = self->graphics->TextAddress(campaign.text, msg::kAnyRace);
            msvc6::Sprintf(buffer, texts::kMissionLabelFormat.c_str(), header.mission_minus_one - campaign.first + 1,
                           name);
            return;
        }
    }
}

void FillRow(CLoadGameDialog* self, std::uint32_t row, char* buffer) {
    self->list.AddLine(kAppendRow, 0u);
    SetCell(self, row, 0, msvc6::DateAndTime(Header(self, row).save_time).c_str());
    if (Header(self, row).mission_minus_one == kNoMission) {
        const char* name = Header(self, row).map_name;
        SetCell(self, row, 1, name);
        return;
    }
    if (Header(self, row).mission_minus_one == kMission98) {
        const char* text = self->graphics->TextAddress(kTextMission98, msg::kAnyRace);
        SetCell(self, row, 1, text);
        return;
    }
    FormatMission(self, row, buffer);
    SetCell(self, row, 1, buffer);
}

}  // namespace

S3RE_METHOD(0x0047b1d0, CLoadGameDialog::FillSaveGameList);

// Fills the load dialog's list with the savegames in "Save\": their date and, for campaign saves, the mission, for free
// games the save's name; keeps each save's header and file name for loading.
void CLoadGameDialog::FillSaveGameList() {
    const std::string folder = g_gameFolder.get() + texts::kSaveFolderPrefix.c_str();
    const std::string pattern = g_gameFolder.get() + texts::kSaveGamePattern.c_str();
    fileformats::CMapFile mapFile(0u);
    FoundFile found;
    char buffer[kTextBytes];
    names.Clear();
    chunks.Clear();
    const char* patternText = pattern.c_str();
    void* const search = FindFirst(patternText, &found);
    if (search != NoFile()) {
        do {
            ReadSave(this, &mapFile, &folder, found.name);
        } while (FindNextFileLike(search, &found));
        FindEnd(search);
    }
    auto* list = &this->list;
    list->Clear();
    list->AddColumnWithTextId(kColumnDate, 0u, kColumnWidth, 0u, nullptr);
    list->AddColumnWithTextId(kColumnName, 0u, kColumnWidth, 0u, nullptr);
    for (std::uint32_t row = 0; row < chunks.size(); ++row) {
        FillRow(this, row, buffer);
    }
    list->ScrollTo(0u);
}

}  // namespace s3re::game
