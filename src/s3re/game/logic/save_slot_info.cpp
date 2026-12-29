// CLogicThread::ReadSaveSlotInfo (0x0050b670), Volker\GameDataSave.cpp:
// (slot, unused, String* label, String* race, String* date) thiscall, ret
// 0x14; returns a bool in AL: the slot holds a savegame this version can
// load. Called by ProcessEvents' save/load menu (events_message_menus.cpp)
// for the eight slots' captions.
//
// It opens g_gameFolder + "Save\" + sprintf("slot%2i.sav", slot) (CMapFile
// mode 5), looks at chunk 0 (SaveHeaderChunk) and, when its version lies in
// 150 .. g_versionNumber:
//   - date = strftime("%c", localtime(&save_time)) without its last three
//     characters (the seconds), cut through two copies of the text;
//   - race = the text of the saved local race (0x9002d.. 0x9002f, 0x90155
//     for race 3; another race leaves `race` alone; a missing text gives "");
//   - label = the map name for a free game (mission_minus_one == -1), text
//     0x900ef for the tutorial (98), else "<n>. <campaign>" with the
//     campaign's text (sprintf "%i. %s"; missions 0..71 in nine campaigns
//     of 8, 8, 8, 8, 8, 8, 12 and 12, n counted from 1 in each); mission 72
//     or more assigns the buffer as it is, which still holds the date text
//     (a quirk we keep).
// The string "LOGIC: Checking save file " + folder + name is built and
// destroyed unused (a DebugLog compiled out). The chunk is not released;
// the file is closed and destroyed. Strings are built through the same
// MSVC 6 members and temporaries as the original; their allocator bytes
// (uninitialized stack bytes in the original) are 0 in ours.

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/format.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
struct Msvc6Tm;
Msvc6Tm* __cdecl HostCrt_Localtime(const std::int32_t* timer);  // msvc6/host_crt_time.cpp
std::uint32_t __cdecl Crt_strftime(char* buffer, std::uint32_t max, const char* format,
                                   const Msvc6Tm* time);  // msvc6/crt_time.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CMapFile_WriteChunk(fileformats::CMapFile* self, void*, std::uint32_t type, std::uint32_t, const fileformats::ChunkHeader* chunk);  // fileformats/map_file_io.cpp

namespace {

using fileformats::CMapFile;
using fileformats::SaveHeaderChunk;
using framework::AssignThroughConstructors;
using framework::CallEraseAndFree;
using framework::MakeEmpty;
using msvc6::String;

constexpr std::uintptr_t kTextAddress = 0x005faaa0;       // CGraphicsData::TextAddress (verified)
constexpr std::uintptr_t kLocaltime = 0x0061f547;         // the CRT's localtime
constexpr std::uintptr_t kStrftime = 0x0062082c;          // the CRT's strftime

constexpr std::uint32_t kOpenForReading = 5;
constexpr std::int32_t kOldestLoadableVersion = 150;
constexpr std::uint32_t kTextBuffer = 0x800;
constexpr std::uint32_t kCurrentLanguage = 0xffffffffu;
constexpr std::uint32_t kSecondsCharacters = 3;  // ":SS" at the end of the "%c" text
constexpr std::int32_t kFreeGame = -1;
constexpr std::int32_t kTutorial = 98;            // mission 99 minus one

// The race names (game texts) of races 0..3.
constexpr std::uint32_t kRaceTexts[] = {0x9002d, 0x9002e, 0x9002f, 0x90155};
constexpr std::uint32_t kTutorialText = 0x900ef;  // a game text id (raw-ok)

// The campaigns: missions below `end` (counting from 0) belong to the one
// with text `text`, numbered from `first`.
struct Campaign {
    std::int32_t end;
    std::uint32_t text;
    std::int32_t first;
};
constexpr Campaign kCampaigns[] = {
    {8, 0x900d7, 0},   {16, 0x900d8, 8},   {24, 0x900d9, 16},  {32, 0x9011f, 24},
    {40, 0x90120, 32}, {48, 0x90121, 40},  {60, 0x9015b, 48},  {72, 0x9015c, 60},
};

const char* GameText(std::uint32_t id) {
    return g_gfxData.get()->TextAddress(id, kCurrentLanguage);
}

// target = string(text) through one constructed temporary (0x407a50,
// assign(copy, 0, npos), _Tidy(true)), or "" when the text is null.
void AssignText(String* target, const char* text) {
    if (text == nullptr) {
        msvc6::String_AssignChars(target, nullptr, texts::kEmpty.c_str(), 0);
        return;
    }
    const std::uint8_t allocator = 0;
    String copy;
    msvc6::String_FromText(&copy, nullptr, text, &allocator);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
}

// 0x50b8f0..0x50bb2a: date = the "%c" text without its seconds.
void ReadDate(char* buffer, const SaveHeaderChunk* header, String* date) {
    const msvc6::Msvc6Tm* const time = S3RE_CALL(kLocaltime, msvc6::HostCrt_Localtime)(&header->save_time);
    S3RE_CALL(kStrftime, msvc6::Crt_strftime)(buffer, kTextBuffer, texts::kDateFormat.c_str(), time);
    const std::uint8_t allocator = 0;
    String text;
    MakeEmpty(&text, allocator);
    AssignThroughConstructors(&text, buffer, &allocator);
    String forLength;
    MakeEmpty(&forLength, allocator);
    AssignThroughConstructors(&forLength, buffer, &allocator);
    String cut;
    msvc6::String_FromSubstr(&cut, nullptr, &text, 0, forLength.len - kSecondsCharacters, &allocator);
    msvc6::String_AssignSubstr(date, nullptr, &cut, 0, msvc6::detail::Npos());
    CallEraseAndFree(&cut);
    CallEraseAndFree(&forLength);
    CallEraseAndFree(&text);
}

// 0x50bb2f..0x50bcd8: the race's name; another race leaves `race` alone.
void ReadRace(const SaveHeaderChunk* header, String* race) {
    const std::int32_t saved = header->local_race;
    if (saved < 0 || saved >= static_cast<std::int32_t>(sizeof(kRaceTexts) / sizeof(kRaceTexts[0]))) {
        return;
    }
    AssignText(race, GameText(kRaceTexts[saved]));
}

// 0x50bcd8..0x50bf25: the map name, the tutorial or the campaign mission.
void ReadLabel(char* buffer, const SaveHeaderChunk* header, String* label) {
    const std::int32_t mission = header->mission_minus_one;
    if (mission == kFreeGame) {
        AssignText(label, header->map_name);
        return;
    }
    if (mission == kTutorial) {
        AssignText(label, GameText(kTutorialText));
        return;
    }
    for (const Campaign& campaign : kCampaigns) {
        if (mission < campaign.end) {  // (signed: a negative mission counts as the first campaign's)
            const char* name = GameText(campaign.text);
            msvc6::Sprintf(buffer, texts::kMissionLabelFormat.c_str(),
                                                  mission - campaign.first + 1, name);
            break;
        }
    }
    msvc6::String_AssignTextOrEmpty(label, nullptr, buffer);  // (72 and above: still the date text)
}

}  // namespace

std::uint32_t __fastcall CLogicThread_ReadSaveSlotInfo(CLogicThread* self, void* edx, std::int32_t slot,
                                                       std::uint32_t unused, String* label, String* race,
                                                       String* date);

using ReadSaveSlotInfoFn = decltype(&CLogicThread_ReadSaveSlotInfo);
S3RE_HOOK(0x0050b670, CLogicThread_ReadSaveSlotInfo, ReadSaveSlotInfoFn, Original_CLogicThread_ReadSaveSlotInfo,
          CLogicThread_ReadSaveSlotInfo);

// Purpose: Reads what the save/load menu shows for one savegame slot: the
// map or mission, the race and the date, and whether the slot can be loaded.
std::uint32_t __fastcall CLogicThread_ReadSaveSlotInfo(CLogicThread* /*self*/, void* /*edx*/, std::int32_t slot,
                                                       std::uint32_t /*unused*/, String* label, String* race,
                                                       String* date) {
    const std::uint8_t allocator = 0;
    // 0x50b68e..0x50b6f7: folder = g_gameFolder + "Save\".
    String folder;
    {
        String withPrefix;
        msvc6::String_ConcatChars(&withPrefix, &g_gameFolder.get(), texts::kSaveFolderPrefix.c_str());
        MakeEmpty(&folder, allocator);
        msvc6::String_AssignSubstr(&folder, nullptr, &withPrefix, 0, 0xffffffffu);
        CallEraseAndFree(&withPrefix);
    }
    msvc6::ObjectBytes<CMapFile> file;  // built and destroyed explicitly, as the original
    file->Construct(0);
    std::uint8_t valid = 0;

    // 0x50b70a..0x50b8b7: the slot's file name; open it.
    char buffer[kTextBuffer];
    String name;
    MakeEmpty(&name, allocator);
    msvc6::Sprintf(buffer, texts::kSlotSaveName.c_str(), slot);
    {
        String text;  // assign(text, n) 0x4021c0, then name.assign(text, 0, npos), _Tidy(true)
        MakeEmpty(&text, allocator);
        msvc6::String_AssignChars(&text, nullptr, buffer, msvc6::detail::Length(buffer));
        msvc6::String_AssignSubstr(&name, nullptr, &text, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&text, nullptr, 1);
    }
    {
        String path;
        msvc6::String_ConcatString(&path, &folder, &name);
        file->Open(&path, kOpenForReading);
        CallEraseAndFree(&path);
    }
    {
        String logPrefix;  // "LOGIC: Checking save file " + folder + name, unused (0x408e50, 0x4077f0)
        msvc6::String_ConcatCharsLeft(&logPrefix, texts::kCheckingSaveFile.c_str(), &folder);
        String logLine;
        msvc6::String_ConcatString(&logLine, &logPrefix, &name);
        CallEraseAndFree(&logLine);
        CallEraseAndFree(&logPrefix);
    }

    // 0x50b8bc..0x50bf25: chunk 0.
    const auto* header =
        static_cast<const SaveHeaderChunk*>(file->GetChunk(0, 0));
    if (header != nullptr && header->version >= kOldestLoadableVersion && header->version <= g_versionNumber) {
        valid = 1;
        ReadDate(buffer, header, date);
        ReadRace(header, race);
        ReadLabel(buffer, header, label);
    }

    file->Close();
    CallEraseAndFree(&name);
    file->Destruct();
    msvc6::String_Destroy(&folder, nullptr);
    return valid;
}

}  // namespace s3re::game
