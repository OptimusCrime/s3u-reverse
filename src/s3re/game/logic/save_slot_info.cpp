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
#include "game/fileformats/map_file_test_support.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl Crt_sprintf();  // msvc6/crt_format.cpp
struct Msvc6Tm;
struct CrtTm;
Msvc6Tm* __cdecl HostCrt_Localtime(const std::int32_t* timer);  // msvc6/host_crt_time.cpp
std::uint32_t __cdecl Crt_strftime(char* buffer, std::uint32_t max, const char* format,
                                   const CrtTm* time);  // msvc6/crt_time.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);  // graphics/graphics_helpers.cpp
fileformats::CMapFile* __fastcall CMapFile_Construct(fileformats::CMapFile* self, void*, std::uint32_t rethrow);  // fileformats/map_file_io.cpp
void __fastcall CMapFile_Open(fileformats::CMapFile* self, void*, const msvc6::String* path, std::uint32_t mode);  // fileformats/map_file_io.cpp
std::uint8_t* __fastcall CMapFile_GetChunk(fileformats::CMapFile* self, void*, std::uint32_t type, std::uint32_t subIndex);  // fileformats/map_file.cpp
void __fastcall CMapFile_Close(fileformats::CMapFile* self, void*);  // fileformats/map_file_io.cpp
void __fastcall CMapFile_Destruct(fileformats::CMapFile* self, void*);  // fileformats/map_file_io.cpp
void __fastcall CMapFile_WriteChunk(fileformats::CMapFile* self, void*, std::uint32_t type, std::uint32_t, const std::uint8_t* chunk);  // fileformats/map_file_io.cpp

namespace {

using fileformats::CMapFile;
using fileformats::SaveHeaderChunk;
using framework::AssignThroughConstructors;
using framework::CallEraseAndFree;
using framework::MakeEmpty;
using msvc6::String;

using TextAddressFn = const char*(__fastcall*)(void* self, void* edx, std::uint32_t id, std::uint32_t variant);
using SprintfFn = int(__cdecl*)(char* buffer, const char* format, ...);
using LocaltimeFn = void*(__cdecl*)(const std::uint32_t* time);
using StrftimeFn = std::uint32_t(__cdecl*)(char* buffer, std::uint32_t size, const char* format, const void* time);

constexpr std::uintptr_t kMapFileConstruct = 0x004a5a70;  // Dirk::CMapFile::CMapFile (verified)
constexpr std::uintptr_t kMapFileDestruct = 0x004a5b50;   // Dirk::CMapFile::~CMapFile
constexpr std::uintptr_t kMapFileOpen = 0x004a5c80;       // (verified)
constexpr std::uintptr_t kMapFileClose = 0x004a5f40;      // (verified)
constexpr std::uintptr_t kGetChunk = 0x004a60f0;          // Dirk::CMapFile::GetChunk (verified)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;       // CGraphicsData::TextAddress (verified)
constexpr std::uintptr_t kSprintf = 0x0061f27e;           // the CRT's sprintf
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
    return S3RE_CALL_AS(kTextAddress, CGraphicsData_TextAddress, TextAddressFn)(g_gfxData.get(), nullptr, id, kCurrentLanguage);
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
    const void* time = S3RE_CALL_AS(kLocaltime, msvc6::HostCrt_Localtime, LocaltimeFn)(&header->save_time);
    S3RE_CALL_AS(kStrftime, msvc6::Crt_strftime, StrftimeFn)(buffer, kTextBuffer, texts::kDateFormat.c_str(), time);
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
            S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kMissionLabelFormat.c_str(),
                                                  mission - campaign.first + 1, name);
            break;
        }
    }
    msvc6::String_AssignTextOrEmpty(label, nullptr, buffer);  // (72 and above: still the date text)
}

}  // namespace

using ReadSaveSlotInfoFn = std::uint32_t(__fastcall*)(CLogicThread* self, void* edx, std::int32_t slot,
                                                      std::uint32_t unused, String* label, String* race,
                                                      String* date);
std::uint32_t __fastcall CLogicThread_ReadSaveSlotInfo(CLogicThread* self, void* edx, std::int32_t slot,
                                                       std::uint32_t unused, String* label, String* race,
                                                       String* date);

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
    CMapFile file;
    S3RE_CALL(kMapFileConstruct, CMapFile_Construct)(&file, nullptr, 0);
    std::uint8_t valid = 0;

    // 0x50b70a..0x50b8b7: the slot's file name; open it.
    char buffer[kTextBuffer];
    String name;
    MakeEmpty(&name, allocator);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kSlotSaveName.c_str(), slot);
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
        S3RE_CALL(kMapFileOpen, CMapFile_Open)(&file, nullptr, &path, kOpenForReading);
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
        reinterpret_cast<const SaveHeaderChunk*>(S3RE_CALL(kGetChunk, CMapFile_GetChunk)(&file, nullptr, 0, 0));
    if (header != nullptr && header->version >= kOldestLoadableVersion && header->version <= g_versionNumber) {
        valid = 1;
        ReadDate(buffer, header, date);
        ReadRace(header, race);
        ReadLabel(buffer, header, label);
    }

    S3RE_CALL(kMapFileClose, CMapFile_Close)(&file, nullptr);
    CallEraseAndFree(&name);
    S3RE_CALL(kMapFileDestruct, CMapFile_Destruct)(&file, nullptr);
    msvc6::String_Destroy(&folder, nullptr);
    return valid;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: g_gameFolder points at %TEMP%\s3re-slotinfo-test\ whose Save folder
// holds copies of the user's savegames (Settlers3Ultimate\Save, read only)
// as slots 1..3, files with only chunk 0 (written through CMapFile) for
// each version, mission and race case (slots 4..), a truncated file and a
// file of junk; slots 0..
// 28 are read by both (missing slots too) into out strings that start empty
// or with a text. CGraphicsData::TextAddress is a stub (the graphics are not
// loaded in --test runs) with a text per id and null for some ids.
// Compared: the result byte and the three strings' texts.
// ---------------------------------------------------------------------------

namespace {

std::string g_fakeTexts[64];

const char* __fastcall FakeTextAddress(void*, void*, std::uint32_t id, std::uint32_t) {
    if (id % 7 == 3) {
        return nullptr;
    }
    std::string& text = g_fakeTexts[id % 64];
    text = "text" + std::to_string(id);
    return text.c_str();
}

std::string TextOf(const String& s) {
    return s.ptr != nullptr ? std::string(s.ptr, s.len) : std::string();
}

class SlotFolder {
public:
    SlotFolder() {
        char buffer[MAX_PATH] = {};
        GetTempPathA(MAX_PATH, buffer);
        folder_ = std::string(buffer) + "s3re-slotinfo-test-" + std::to_string(GetCurrentProcessId()) + "\\";
        CreateDirectoryA(folder_.c_str(), nullptr);
        CreateDirectoryA((folder_ + "Save").c_str(), nullptr);
        std::memcpy(&saved_, &g_gameFolder.get(), sizeof(saved_));
        msvc6::String_FromChars(&g_gameFolder.get(), nullptr, folder_.c_str(), static_cast<std::uint32_t>(folder_.size()));
    }
    ~SlotFolder() {
        for (const std::string& file : files_) {
            DeleteFileA(file.c_str());
        }
        msvc6::String_Destroy(&g_gameFolder.get(), nullptr);
        std::memcpy(&g_gameFolder.get(), &saved_, sizeof(saved_));
        RemoveDirectoryA((folder_ + "Save").c_str());
        RemoveDirectoryA(folder_.c_str());
    }
    SlotFolder(const SlotFolder&) = delete;
    SlotFolder& operator=(const SlotFolder&) = delete;

    std::string SlotPath(int slot) {
        char name[32];
        std::snprintf(name, sizeof(name), "slot%2i.sav", slot);
        std::string path = folder_ + "Save\\" + name;
        files_.push_back(path);
        return path;
    }

private:
    std::string folder_;
    std::vector<std::string> files_;
    String saved_;
};

std::vector<std::uint8_t> ReadWhole(const std::string& path) {
    std::vector<std::uint8_t> bytes;
    if (FILE* f = std::fopen(path.c_str(), "rb")) {
        std::uint8_t chunk[65536];
        std::size_t n;
        while ((n = std::fread(chunk, 1, sizeof(chunk), f)) > 0) {
            bytes.insert(bytes.end(), chunk, chunk + n);
        }
        std::fclose(f);
    }
    return bytes;
}

void WriteWhole(const std::string& path, const std::vector<std::uint8_t>& bytes) {
    if (FILE* f = std::fopen(path.c_str(), "wb")) {
        if (!bytes.empty()) {
            std::fwrite(bytes.data(), 1, bytes.size(), f);
        }
        std::fclose(f);
    }
}

// A file with only chunk 0, written through CMapFile (WriteChunk 0x4a6540).
void WriteHeaderOnly(const std::string& path, std::int32_t version, std::int32_t mission, std::int32_t race,
                     std::uint32_t time, const char* mapName) {
    SaveHeaderChunk header{};
    header.header.key = 0;
    header.header.size = sizeof(SaveHeaderChunk);
    header.version = version;
    header.mission_minus_one = mission;
    header.local_race = race;
    header.save_time = time;
    std::strncpy(header.map_name, mapName, sizeof(header.map_name) - 1);
    CMapFile* file = mapfile_test::OpenMapFile(path, fileformats::kOpenWrite);
    using WriteChunkFn = void(__fastcall*)(CMapFile*, void*, std::uint32_t, std::uint32_t, const void*);
    S3RE_CALL_AS(0x004a6540, CMapFile_WriteChunk, WriteChunkFn)(file, nullptr, 0, 0, &header);
    mapfile_test::DeleteMapFile(file);
}

struct SlotResult {
    std::uint32_t valid;
    std::string label, race, date;
};

SlotResult ReadSlot(ReadSaveSlotInfoFn fn, int slot, int start) {
    String out[3];
    for (int k = 0; k < 3; ++k) {
        out[k] = String{};
        if (((start >> k) & 1) != 0) {
            const char* old = "old text";
            msvc6::String_AssignChars(&out[k], nullptr, old, msvc6::detail::Length(old));
        }
    }
    SlotResult r;
    r.valid = fn(nullptr, nullptr, slot, 0, &out[0], &out[1], &out[2]) & 0xff;
    r.label = TextOf(out[0]);
    r.race = TextOf(out[1]);
    r.date = TextOf(out[2]);
    for (String& s : out) {
        msvc6::String_Destroy(&s, nullptr);
    }
    return r;
}

void CompareSlots(test::Context& ctx, ReadSaveSlotInfoFn candidate) {
    SlotFolder folder;
    test::ScopedJump text{kTextAddress, reinterpret_cast<const void*>(&FakeTextAddress)};
    // The user's savegames as slots 1..3 (copies).
    std::vector<std::uint8_t> sample;
    for (int slot = 1; slot <= 3; ++slot) {
        const std::string source = mapfile_test::GameFolder() + "\\Save\\slot " + std::to_string(slot) + ".sav";
        CopyFileA(source.c_str(), folder.SlotPath(slot).c_str(), FALSE);
        if (sample.empty()) {
            sample = ReadWhole(source);
        }
    }
    // Files with only chunk 0, for the version, mission and race cases.
    struct Patch {
        std::int32_t version, mission, race;
    };
    const Patch patches[] = {{149, -1, 0},  {150, -1, 1}, {0xa0, 98, 2}, {0xa0, 0, 3},  {0xa0, 7, 4},
                             {0xa0, 8, -1}, {0xa0, 23, 0}, {0xa0, 47, 1}, {0xa0, 59, 2}, {0xa0, 71, 3},
                             {0xa0, 72, 0}, {0xa0, -5, 1}, {1000, 3, 2}, {0xa0, 60, 1}, {0xa0, 99, 0},
                             {0xa0, 31, 2}, {0xa0, 39, 3}, {0xa0, 15, 0}, {0xa0, 16, 1}, {0xa0, -1, 7}};
    int slot = 4;
    std::uint32_t time = 0x38e4b1b0u;  // (2000-03-31, the build date)
    for (const Patch& p : patches) {
        time += 86400u * 37u + 3671u * static_cast<std::uint32_t>(slot);
        WriteHeaderOnly(folder.SlotPath(slot++), p.version, p.mission, p.race, time,
                        slot % 3 == 0 ? "" : "Eine Karte");
    }
    // A truncated file and junk.
    WriteWhole(folder.SlotPath(slot++),
               std::vector<std::uint8_t>(sample.begin(), sample.begin() + std::min<std::size_t>(sample.size(), 300)));
    WriteWhole(folder.SlotPath(slot++), std::vector<std::uint8_t>(5000, 0x5a));
    int valid = 0;
    for (int s = 0; s <= slot + 2; ++s) {
        for (int start = 0; start < 8; start += 7) {
            const SlotResult expected = ReadSlot(Original_CLogicThread_ReadSaveSlotInfo, s, start);
            const SlotResult actual = ReadSlot(candidate, s, start);
            valid += expected.valid != 0 ? 1 : 0;
            if (!S3RE_EXPECT_EQ(expected.valid, actual.valid) || !S3RE_EXPECT(expected.label == actual.label) ||
                !S3RE_EXPECT(expected.race == actual.race) || !S3RE_EXPECT(expected.date == actual.date)) {
                ctx.Fail(__FILE__, __LINE__, "  slot %d: '%s' '%s' '%s' / '%s' '%s' '%s'", s, expected.label.c_str(),
                         expected.race.c_str(), expected.date.c_str(), actual.label.c_str(), actual.race.c_str(),
                         actual.date.c_str());
                return;
            }
        }
    }
    S3RE_EXPECT(valid > 0);  // at least the user's savegames were read
}

// Wrong: the seconds are kept.
std::uint32_t __fastcall WrongDate(CLogicThread* self, void* edx, std::int32_t slot, std::uint32_t unused,
                                   String* label, String* race, String* date) {
    const std::uint32_t valid = CLogicThread_ReadSaveSlotInfo(self, edx, slot, unused, label, race, date);
    if (valid != 0) {
        msvc6::String_AssignChars(date, nullptr, "x", 1);
    }
    return valid;
}

}  // namespace

S3RE_TEST(CLogicThread_ReadSaveSlotInfo_MatchesOriginal) {
    CompareSlots(ctx, &CLogicThread_ReadSaveSlotInfo);
}

S3RE_TEST(CLogicThread_ReadSaveSlotInfo_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSlots(probe, &WrongDate);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
