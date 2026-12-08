// Menus::priv::CLoadGameDialog::FillSaveGameList (0x0047b1d0;
// Dirk\netdialogs.cpp, b3-part7). thiscall, no arguments; EAX = the last
// string _Tidy's. The sibling of FillCampaignList 0x47ad90
// (load_game_campaign_list.cpp).
//
//   Locals: folder = string(game folder 0x7a7c80 + "Save\") and pattern =
//   string(game folder + "Save\*.sav") (operator+ 0x401c70 into a
//   temporary, string(tmp, 0, -1) 0x4078a0, the temporary erased and
//   _Tidy(true)); a Dirk::CMapFile (0x4a5a70 (0), ~ 0x4a5b50 at the end);
//   a _finddata_t and a 2 KB text buffer.
//   The name vector +0xc8 (strings: resize 0x40a580 (0), length +0xdc = 0)
//   and the header vector +0xe4 (0x120-byte GameChunkDescription records:
//   resize 0x499790 (0), length +0xf8 = 0) are emptied.
//   Every "Save\*.sav" (_findfirst 0x6210de on the pattern's buffer, the
//   null buffer 0x6553a0 without one; _findnext 0x6211ab; _findclose
//   0x621273): the map file opened (Open 0x4a5c80 (folder + name, 5)), its
//   chunk (0, 0) fetched (0x4a60f0); with a chunk whose version (+8) is
//   150 .. g_versionNumber 0x6970f0: the chunk inserted at the headers'
//   end (0x499980), the file name (a string built inline,
//   inline_message_kit.h, held and copy constructed) inserted at the
//   names' end (0x4148a0), then erased and _Tidy(true); the file closed
//   (0x4a5f40).
//   The list view +0x120: Clear 0x423a20, columns 0x900e5 and 0x900e6
//   (200 wide) 0x423d30. For each header i (+0xf8 re-read; elements
//   through base_index_check 0x499840): a row (0x4240f0 (-1, 0)); cell 0
//   strftime(buffer, 2048, "%c", localtime(&time +0x1c)) (0x62082c,
//   0x61f547); cell 1: the mission (+0x14) -1: the save's name (+0x20);
//   98: the text 0x900ef; otherwise "%i. %s" (number in its campaign,
//   campaign name; sprintf 0x61f27e) as in FillCampaignList (mission 72
//   and above: the buffer keeps the date). The cells' strings are built
//   inline (the mission label: held and copy assigned) and set with
//   SetCellText 0x4245c0 (row, column, &string), then erased and
//   _Tidy(true). Last ScrollTo(0) 0x425110, the map file destroyed, the
//   pattern and the folder erased and _Tidy(true).
// The last campaign's element check is inlined in the original (in range
// it does nothing; i < length always holds here, the out-of-range path
// calls 0x499840 instead). The strings' allocator bytes are uninitialized
// frame bytes of the original; ours 0.

#include <excpt.h>  // AbnormalTermination, used by ui/inline_message_kit.h

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using namespace ui::dialog;
namespace msg = ui::message;
using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kConcatCstr = 0x00401c70;       // operator+(const string&, const char*) (fastcall)
constexpr std::uintptr_t kNamesResize = 0x0040a580;      // WCValVector<string>::resize (ours)
constexpr std::uintptr_t kNamesInsert = 0x004148a0;      // WCValVector<string>::insertAt (ours)
constexpr std::uintptr_t kHeadersResize = 0x00499790;    // WCBareVectorBase<GameChunkDescription>::resize (ours)
constexpr std::uintptr_t kHeadersInsert = 0x00499980;    // WCValOrderedVector<GameChunkDescription>::insertAt
constexpr std::uintptr_t kHeaderIndex = 0x00499840;      // ...::base_index_check (ours)
constexpr std::uintptr_t kMapFileConstruct = 0x004a5a70; // Dirk::CMapFile::CMapFile (ours)
constexpr std::uintptr_t kMapFileDestruct = 0x004a5b50;  // Dirk::CMapFile::~CMapFile (ours)
constexpr std::uintptr_t kMapFileOpen = 0x004a5c80;      // Dirk::CMapFile::Open (ours)
constexpr std::uintptr_t kMapFileClose = 0x004a5f40;     // Dirk::CMapFile::Close (ours)
constexpr std::uintptr_t kMapFileGetChunk = 0x004a60f0;  // Dirk::CMapFile::GetChunk (ours)
constexpr std::uintptr_t kFindFirst = 0x006210de;        // the CRT's _findfirst
constexpr std::uintptr_t kFindNext = 0x006211ab;         // the CRT's _findnext
constexpr std::uintptr_t kFindClose = 0x00621273;        // the CRT's _findclose
constexpr std::uintptr_t kLocalTime = 0x0061f547;        // the CRT's localtime
constexpr std::uintptr_t kStrftime = 0x0062082c;         // the CRT's strftime
constexpr std::uintptr_t kSprintf = 0x0061f27e;          // the CRT's sprintf
constexpr std::uintptr_t kListClear = 0x00423a20;        // CListView::Clear (ours)
constexpr std::uintptr_t kListAddColumn = 0x00423d30;    // CListView::AddColumnWithTextId (ours)
constexpr std::uintptr_t kListAddRow = 0x004240f0;       // CListView::AddLine (ours)
constexpr std::uintptr_t kListSetCell = 0x004245c0;      // CListView::SetCellText (ours)
constexpr std::uintptr_t kListScrollTo = 0x00425110;     // CListView::ScrollTo (ours)

constexpr std::size_t kGraphics = 0xc4;
constexpr std::size_t kNames = 0xc8;     // WCValVector<string>
constexpr std::size_t kHeaders = 0xe4;   // WCValOrderedVector<GameChunkDescription>
constexpr std::size_t kListView = 0x120;

constexpr std::uint32_t kMapFileBytes = 0x134;  // the original's frame space for the local CMapFile
constexpr std::uint32_t kFindDataBytes = 0x118; // sizeof(_finddata_t)
constexpr std::size_t kFindDataName = 0x14;     // _finddata_t::name
constexpr std::uint32_t kTextBytes = 0x800;
constexpr std::uint32_t kOpenMode = 5;
constexpr std::int32_t kNoHandle = -1;
constexpr std::uint32_t kHeaderChunk = 0;
constexpr std::int32_t kMinimumVersion = 150;

constexpr std::uint32_t kHeaderBytes = 0x120;
constexpr std::size_t kHeaderVersion = 0x08;  // in the chunk
constexpr std::size_t kHeaderMission = 0x14;  // -1: a free game, 98: see kTextMission98
constexpr std::size_t kHeaderTime = 0x1c;     // time_t of the save
constexpr std::size_t kHeaderName = 0x20;     // the save's name
constexpr std::int32_t kNoMission = -1;
constexpr std::int32_t kMission98 = 98;
constexpr std::uint32_t kTextMission98 = 0x900ef;  // raw-ok: text ids
constexpr std::uint32_t kColumnDate = 0x900e5;     // raw-ok
constexpr std::uint32_t kColumnName = 0x900e6;     // raw-ok
constexpr std::uint32_t kColumnWidth = 200;
constexpr std::uint32_t kAppendRow = 0xffffffffu;
constexpr std::uint32_t kAllChars = 0xffffffffu;

// The campaigns: the first mission index after each, its name's text id
// and the number of its first mission minus one (as in FillCampaignList).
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
constexpr std::size_t kInlinedCheckCampaign = 7;  // its element check is inlined

using ConcatCstrFn = String*(__fastcall*)(String* result, const String* left, const char* right);

void EraseAndTidy(String* s) {
    msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(s, nullptr, 1);
}

// target = string(left + right, 0, -1), the temporary erased.
void BuildJoined(String* target, const String* left, const char* right) {
    const std::uint8_t allocator = 0;
    String joined{};
    __try {
        String* tmp = reinterpret_cast<ConcatCstrFn>(kConcatCstr)(&joined, left, right);
        msvc6::String_FromSubstr(target, nullptr, tmp, 0, kAllChars, &allocator);
    } __finally {
        if (AbnormalTermination()) {
            msg::TidyFree(&joined);
        }
    }
    EraseAndTidy(&joined);
}

// The inline string from `text` passed to `use`, then erased (the held and
// copy strings constructed or assigned as given).
template <typename Use>
std::uint32_t WithInlineString(const char* text, msg::HeldBy held, msg::CopyBy copy, Use use) {
    String s;
    msg::StartEmpty(&s, 0);
    __try {
        if (text != nullptr) {
            msg::BuildMessage(&s, text, 0, held, copy);
        }
    } __finally {
        if (AbnormalTermination()) {
            msg::TidyFree(&s);
        }
    }
    __try {
        use(&s);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(msg::kStringDestroy, &s);
        }
    }
    __try {
        msvc6::String_Erase(&s, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            msg::TidyFree(&s);
        }
    }
    return CallThis(msg::kStringTidy, &s, 1u);
}

std::uintptr_t Header(std::uintptr_t self, std::uint32_t i) {
    auto* headers = reinterpret_cast<VectorBase*>(self + kHeaders);
    const std::uint32_t index = CallThis(kHeaderIndex, headers, i);
    return static_cast<std::uintptr_t>(headers->data) + index * kHeaderBytes;
}

// The inlined check: in range nothing is called.
std::uintptr_t HeaderInlined(std::uintptr_t self, std::uint32_t i) {
    auto* headers = reinterpret_cast<VectorBase*>(self + kHeaders);
    const std::int32_t index = static_cast<std::int32_t>(i);
    if (index >= 0 && index <= static_cast<std::int32_t>(headers->length) - 1) {
        return static_cast<std::uintptr_t>(headers->data) + i * kHeaderBytes;
    }
    return Header(self, i);
}

// One save file: its header chunk and its name kept when the version fits.
void ReadSave(std::uintptr_t self, std::uintptr_t mapFile, const String* folder, const char* fileName) {
    String path{};
    __try {
        String* full = reinterpret_cast<ConcatCstrFn>(kConcatCstr)(&path, folder, fileName);
        CallThis(kMapFileOpen, mapFile, full, kOpenMode);
    } __finally {
        if (AbnormalTermination()) {
            msg::TidyFree(&path);
        }
    }
    EraseAndTidy(&path);
    const std::uintptr_t chunk = CallThis(kMapFileGetChunk, mapFile, kHeaderChunk, 0u);
    if (chunk != 0) {
        const std::int32_t version = Int(chunk, kHeaderVersion);
        if (version >= kMinimumVersion && version <= g_versionNumber.get()) {
            auto* headers = reinterpret_cast<VectorBase*>(self + kHeaders);
            CallThis(kHeadersInsert, headers, headers->length, chunk);
            auto* names = reinterpret_cast<VectorBase*>(self + kNames);
            WithInlineString(fileName, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct,
                             [&](String* name) { CallThis(kNamesInsert, names, names->length, name); });
        }
    }
    CallThis(kMapFileClose, mapFile);
}

void SetCell(std::uintptr_t self, std::uint32_t row, std::uint32_t column, const char* text, msg::HeldBy held,
             msg::CopyBy copy) {
    WithInlineString(text, held, copy,
                     [&](String* cell) { CallThis(kListSetCell, self + kListView, row, column, cell); });
}

// Cell 1's mission label into `buffer` (unchanged from mission 72 on).
void FormatMission(std::uintptr_t self, std::uint32_t row, char* buffer) {
    for (std::size_t c = 0; c < sizeof(kCampaigns) / sizeof(kCampaigns[0]); ++c) {
        const Campaign& campaign = kCampaigns[c];
        if (c == kInlinedCheckCampaign) {
            if (Int(Header(self, row), kHeaderMission) >= campaign.end) {
                return;
            }
            const std::uintptr_t header = HeaderInlined(self, row);
            const std::uint32_t name = CallThis(msg::kTextAddress, Field(self, kGraphics), campaign.text, msg::kAnyRace);
            CallCdecl(kSprintf, buffer, texts::kMissionLabelFormat.c_str(), Int(header, kHeaderMission) - campaign.first + 1,
                      name);
            return;
        }
        if (Int(Header(self, row), kHeaderMission) < campaign.end) {
            const std::uintptr_t header = Header(self, row);
            const std::uint32_t name = CallThis(msg::kTextAddress, Field(self, kGraphics), campaign.text, msg::kAnyRace);
            CallCdecl(kSprintf, buffer, texts::kMissionLabelFormat.c_str(), Int(header, kHeaderMission) - campaign.first + 1,
                      name);
            return;
        }
    }
}

void FillRow(std::uintptr_t self, std::uint32_t row, char* buffer) {
    CallThis(kListAddRow, self + kListView, kAppendRow, 0u);
    const std::uint32_t when = CallCdecl(kLocalTime, Header(self, row) + kHeaderTime);
    CallCdecl(kStrftime, buffer, kTextBytes, texts::kDateFormat.c_str(), when);
    SetCell(self, row, 0, buffer, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
    if (Int(Header(self, row), kHeaderMission) == kNoMission) {
        const char* name = reinterpret_cast<const char*>(Header(self, row) + kHeaderName);
        SetCell(self, row, 1, name, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
        return;
    }
    if (Int(Header(self, row), kHeaderMission) == kMission98) {
        const char* text = reinterpret_cast<const char*>(
            CallThis(msg::kTextAddress, Field(self, kGraphics), kTextMission98, msg::kAnyRace));
        SetCell(self, row, 1, text, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
        return;
    }
    FormatMission(self, row, buffer);
    SetCell(self, row, 1, buffer, msg::HeldBy::kAssign, msg::CopyBy::kAssign);
}

}  // namespace

std::uint32_t __fastcall CLoadGameDialog_FillSaveGameList(std::uintptr_t self, void* edx);
using FillSaveGameListFn = decltype(&CLoadGameDialog_FillSaveGameList);

S3RE_HOOK_UNVERIFIED(0x0047b1d0, CLoadGameDialog_FillSaveGameList, FillSaveGameListFn,
                     Original_CLoadGameDialog_FillSaveGameList, CLoadGameDialog_FillSaveGameList);

// Purpose: Fills the load dialog's list with the savegames in "Save\":
// their date and, for campaign saves, the mission, for free games the
// save's name; keeps each save's header and file name for loading.
std::uint32_t __fastcall CLoadGameDialog_FillSaveGameList(std::uintptr_t self, void*) {
    String folder{};
    String pattern{};
    alignas(4) std::uint8_t mapFile[kMapFileBytes];
    alignas(4) std::uint8_t findData[kFindDataBytes];
    char buffer[kTextBytes];
    const std::uintptr_t mapFileAt = reinterpret_cast<std::uintptr_t>(mapFile);
    BuildJoined(&folder, &g_gameFolder.get(), texts::kSaveFolderPrefix.c_str());
    __try {
        BuildJoined(&pattern, &g_gameFolder.get(), texts::kSaveGamePattern.c_str());
        __try {
            CallThis(kMapFileConstruct, mapFileAt, 0u);
            __try {
                auto* names = reinterpret_cast<VectorBase*>(self + kNames);
                CallThis(kNamesResize, names, 0u);
                names->length = 0;
                auto* headers = reinterpret_cast<VectorBase*>(self + kHeaders);
                CallThis(kHeadersResize, headers, 0u);
                headers->length = 0;
                const char* patternText = pattern.ptr != nullptr ? pattern.ptr : g_stringNullBuffer.get();
                const auto handle = static_cast<std::int32_t>(CallCdecl(kFindFirst, patternText, findData));
                if (handle != kNoHandle) {
                    const char* fileName = reinterpret_cast<const char*>(findData + kFindDataName);
                    do {
                        ReadSave(self, mapFileAt, &folder, fileName);
                    } while (CallCdecl(kFindNext, handle, findData) == 0);
                    CallCdecl(kFindClose, handle);
                }
                const std::uintptr_t list = self + kListView;
                CallThis(kListClear, list);
                CallThis(kListAddColumn, list, kColumnDate, 0u, kColumnWidth, 0u, 0u);
                CallThis(kListAddColumn, list, kColumnName, 0u, kColumnWidth, 0u, 0u);
                for (std::uint32_t row = 0; row < headers->length; ++row) {
                    FillRow(self, row, buffer);
                }
                CallThis(kListScrollTo, list, 0u);
            } __finally {
                CallThis(kMapFileDestruct, mapFileAt);
            }
        } __finally {
            if (AbnormalTermination()) {
                CallThis(msg::kStringDestroy, &pattern);
            }
        }
        msvc6::String_Erase(&pattern, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(&pattern, nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(msg::kStringDestroy, &folder);
        }
    }
    msvc6::String_Erase(&folder, nullptr, 0, g_stringNpos.get());
    return CallThis(msg::kStringTidy, &folder, 1u);
}

}  // namespace s3re::game
