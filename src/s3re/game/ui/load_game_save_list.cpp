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
// Unwinding follows the EH map 0x6777c8 (handler 0x63c7f9, 45 states):
// the folder and the pattern (~string from their construction to their
// final erase, _Tidy_free during it), the map file, the joined
// temporaries and the path (~string while used, _Tidy_free while erased),
// the cell strings (inline_message_kit.h). t1: the path and the joined
// temporaries were _Tidy_free'd instead of destroyed (the in-process
// test's throwing cases found it).

#include <excpt.h>  // AbnormalTermination, used by ui/inline_message_kit.h

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "watcom/ptr_vector.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/ui/dialog_test_kit.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall GameChunkVector_FixIndex(VectorBase* self, void*, std::uint32_t index);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_insert.cpp
std::uint32_t __fastcall ChunkDescriptionBareResize(VectorBase* self, void*, std::uint32_t n);
std::uint32_t __fastcall ChunkDescriptionInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/host_crt_files.cpp
std::int32_t __cdecl HostCrt_FindClose(std::intptr_t handle);
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
// fileformats/map_file_io.cpp
game::fileformats::CMapFile* __fastcall CMapFile_Construct(game::fileformats::CMapFile* self, void*,
                                                           std::uint32_t rethrow);
void __fastcall CMapFile_Close(game::fileformats::CMapFile* self, void*);
void __fastcall CMapFile_Destruct(game::fileformats::CMapFile* self, void*);
void __fastcall CMapFile_Open(game::fileformats::CMapFile* self, void*, const msvc6::String* path, std::uint32_t mode);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListView_Clear(std::uintptr_t self, void*);
std::uint32_t __fastcall CListView_ScrollTo(std::uintptr_t self, void*, std::uint32_t line);
// ui/ui_list_view_columns.cpp
void __fastcall CListView_AddColumnWithTextId(std::uintptr_t self, void*, std::uint32_t textId, std::uint32_t type,
                                              std::uint32_t width, std::uint32_t a, std::uint32_t listener);
// ui/ui_list_view_lines.cpp
std::uint32_t __fastcall CListView_AddLine(std::uintptr_t self, void*, std::uint32_t height, std::uint32_t flag);
// ui/ui_list_view_setters.cpp
void __fastcall CListView_SetCellText(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                      const msvc6::String* text);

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
S3RE_CODE_CONSTANT std::uintptr_t kFindFirst = S3RE_CODE(0x006210de, HostCrt_FindFirst);        // the CRT's _findfirst
S3RE_CODE_CONSTANT std::uintptr_t kFindNext = S3RE_CODE(0x006211ab, HostCrt_FindNext);         // the CRT's _findnext
constexpr std::uintptr_t kFindClose = 0x00621273;        // the CRT's _findclose
S3RE_CODE_CONSTANT std::uintptr_t kLocalTime = S3RE_CODE(0x0061f547, HostCrt_Localtime);        // the CRT's localtime
S3RE_CODE_CONSTANT std::uintptr_t kStrftime = S3RE_CODE(0x0062082c, Crt_strftime);         // the CRT's strftime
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


// The two joined paths' temporaries: `joined` = left + right (operator+;
// nothing to undo when it throws), then target = string(joined, 0, -1)
// with joined destroyed (~string) on unwinding (EH states 0 and 4).
void JoinInto(String* target, String* joined, const String* left, const char* right) {
    const std::uint8_t allocator = 0;
    S3RE_CALL(kConcatCstr, msvc6::String_ConcatChars)(joined, left, right);
    __try {
        msvc6::String_FromSubstr(target, nullptr, joined, 0, kAllChars, &allocator);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(msg::kStringDestroy, joined);
        }
    }
}

// The erase(0, npos) of a string going out of scope, _Tidy_free'd on
// unwinding (states 3, 7, 10, 43 and 44), then _Tidy(true) (EAX its).
std::uint32_t EraseThenTidy(String* s) {
    __try {
        msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            msg::TidyFree(s);
        }
    }
    return CallThis(S3RE_CALL(msg::kStringTidy, msvc6::String_Tidy), s, 1u);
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
    return CallThis(S3RE_CALL(msg::kStringTidy, msvc6::String_Tidy), &s, 1u);
}

std::uintptr_t Header(std::uintptr_t self, std::uint32_t i) {
    auto* headers = reinterpret_cast<VectorBase*>(self + kHeaders);
    const std::uint32_t index = CallThis(S3RE_CALL(kHeaderIndex, watcom::GameChunkVector_FixIndex), headers, i);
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
    // The path temporary (folder + name): ~string while the file is opened
    // (state 9), _Tidy_free while erased (state 10).
    String path{};
    S3RE_CALL(kConcatCstr, msvc6::String_ConcatChars)(&path, folder, fileName);
    __try {
        CallThis(S3RE_CALL(kMapFileOpen, CMapFile_Open), mapFile, &path, kOpenMode);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(msg::kStringDestroy, &path);
        }
    }
    EraseThenTidy(&path);
    const std::uintptr_t chunk = CallThis(S3RE_CALL(kMapFileGetChunk, CMapFile_GetChunk), mapFile, kHeaderChunk, 0u);
    if (chunk != 0) {
        const std::int32_t version = Int(chunk, kHeaderVersion);
        if (version >= kMinimumVersion && version <= g_versionNumber.get()) {
            auto* headers = reinterpret_cast<VectorBase*>(self + kHeaders);
            CallThis(S3RE_CALL(kHeadersInsert, watcom::ChunkDescriptionInsertAt), headers, headers->length, chunk);
            auto* names = reinterpret_cast<VectorBase*>(self + kNames);
            WithInlineString(fileName, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct, [&](String* name) {
                CallThis(S3RE_CALL(kNamesInsert, watcom::StringVector_InsertAt), names, names->length, name);
            });
        }
    }
    CallThis(S3RE_CALL(kMapFileClose, CMapFile_Close), mapFile);
}

void SetCell(std::uintptr_t self, std::uint32_t row, std::uint32_t column, const char* text, msg::HeldBy held,
             msg::CopyBy copy) {
    WithInlineString(text, held, copy, [&](String* cell) {
        CallThis(S3RE_CALL(kListSetCell, CListView_SetCellText), self + kListView, row, column, cell);
    });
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
            const std::uint32_t name = CallThis(S3RE_CALL(msg::kTextAddress, CGraphicsData_TextAddress),
                                                Field(self, kGraphics), campaign.text, msg::kAnyRace);
            CallCdecl(S3RE_CALL(kSprintf, msvc6::Crt_sprintf), buffer, texts::kMissionLabelFormat.c_str(),
                      Int(header, kHeaderMission) - campaign.first + 1, name);
            return;
        }
        if (Int(Header(self, row), kHeaderMission) < campaign.end) {
            const std::uintptr_t header = Header(self, row);
            const std::uint32_t name = CallThis(S3RE_CALL(msg::kTextAddress, CGraphicsData_TextAddress),
                                                Field(self, kGraphics), campaign.text, msg::kAnyRace);
            CallCdecl(S3RE_CALL(kSprintf, msvc6::Crt_sprintf), buffer, texts::kMissionLabelFormat.c_str(),
                      Int(header, kHeaderMission) - campaign.first + 1, name);
            return;
        }
    }
}

void FillRow(std::uintptr_t self, std::uint32_t row, char* buffer) {
    CallThis(S3RE_CALL(kListAddRow, CListView_AddLine), self + kListView, kAppendRow, 0u);
    const std::uint32_t when = CallCdecl(kLocalTime, Header(self, row) + kHeaderTime);
    CallCdecl(kStrftime, buffer, kTextBytes, texts::kDateFormat.c_str(), when);
    SetCell(self, row, 0, buffer, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
    if (Int(Header(self, row), kHeaderMission) == kNoMission) {
        const char* name = reinterpret_cast<const char*>(Header(self, row) + kHeaderName);
        SetCell(self, row, 1, name, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
        return;
    }
    if (Int(Header(self, row), kHeaderMission) == kMission98) {
        const char* text =
            reinterpret_cast<const char*>(CallThis(S3RE_CALL(msg::kTextAddress, CGraphicsData_TextAddress),
                                                   Field(self, kGraphics), kTextMission98, msg::kAnyRace));
        SetCell(self, row, 1, text, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
        return;
    }
    FormatMission(self, row, buffer);
    SetCell(self, row, 1, buffer, msg::HeldBy::kAssign, msg::CopyBy::kAssign);
}

}  // namespace

std::uint32_t __fastcall CLoadGameDialog_FillSaveGameList(std::uintptr_t self, void* edx);
using FillSaveGameListFn = decltype(&CLoadGameDialog_FillSaveGameList);

S3RE_HOOK(0x0047b1d0, CLoadGameDialog_FillSaveGameList, FillSaveGameListFn,
          Original_CLoadGameDialog_FillSaveGameList, CLoadGameDialog_FillSaveGameList);

// Purpose: Fills the load dialog's list with the savegames in "Save\":
// their date and, for campaign saves, the mission, for free games the
// save's name; keeps each save's header and file name for loading.
std::uint32_t __fastcall CLoadGameDialog_FillSaveGameList(std::uintptr_t self, void*) {
    String folder{};
    String pattern{};
    String joinedFolder{};
    String joinedPattern{};
    alignas(4) std::uint8_t mapFile[kMapFileBytes];
    alignas(4) std::uint8_t findData[kFindDataBytes];
    char buffer[kTextBytes];
    const std::uintptr_t mapFileAt = reinterpret_cast<std::uintptr_t>(mapFile);
    // The EH map 0x6777c8 (handler 0x63c7f9) for the locals: the folder is
    // destroyed (~string) from its construction to its final erase (state
    // 2 and those above it), the pattern likewise (state 6), the map file
    // from its construction to its destructor (state 8).
    JoinInto(&folder, &joinedFolder, &g_gameFolder.get(), texts::kSaveFolderPrefix.c_str());
    __try {
        EraseThenTidy(&joinedFolder);
        JoinInto(&pattern, &joinedPattern, &g_gameFolder.get(), texts::kSaveGamePattern.c_str());
        __try {
            EraseThenTidy(&joinedPattern);
            CallThis(S3RE_CALL(kMapFileConstruct, CMapFile_Construct), mapFileAt, 0u);
            __try {
                auto* names = reinterpret_cast<VectorBase*>(self + kNames);
                CallThis(S3RE_CALL(kNamesResize, watcom::StringVector_Resize), names, 0u);
                names->length = 0;
                auto* headers = reinterpret_cast<VectorBase*>(self + kHeaders);
                CallThis(S3RE_CALL(kHeadersResize, watcom::ChunkDescriptionBareResize), headers, 0u);
                headers->length = 0;
                const char* patternText = pattern.ptr != nullptr ? pattern.ptr : g_stringNullBuffer.get();
                const auto handle = static_cast<std::int32_t>(CallCdecl(kFindFirst, patternText, findData));
                if (handle != kNoHandle) {
                    const char* fileName = reinterpret_cast<const char*>(findData + kFindDataName);
                    do {
                        ReadSave(self, mapFileAt, &folder, fileName);
                    } while (CallCdecl(kFindNext, handle, findData) == 0);
                    CallCdecl(S3RE_CALL(kFindClose, msvc6::HostCrt_FindClose), handle);
                }
                const std::uintptr_t list = self + kListView;
                CallThis(S3RE_CALL(kListClear, CListView_Clear), list);
                CallThis(S3RE_CALL(kListAddColumn, CListView_AddColumnWithTextId), list, kColumnDate, 0u, kColumnWidth,
                         0u, 0u);
                CallThis(S3RE_CALL(kListAddColumn, CListView_AddColumnWithTextId), list, kColumnName, 0u, kColumnWidth,
                         0u, 0u);
                for (std::uint32_t row = 0; row < headers->length; ++row) {
                    FillRow(self, row, buffer);
                }
                CallThis(S3RE_CALL(kListScrollTo, CListView_ScrollTo), list, 0u);
            } __finally {
                CallThis(S3RE_CALL(kMapFileDestruct, CMapFile_Destruct), mapFileAt);
            }
        } __finally {
            if (AbnormalTermination()) {
                CallThis(msg::kStringDestroy, &pattern);
            }
        }
        EraseThenTidy(&pattern);  // state 43
    } __finally {
        if (AbnormalTermination()) {
            CallThis(msg::kStringDestroy, &folder);
        }
    }
    return EraseThenTidy(&folder);  // state 44
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene (the header vector's data a scene block). Recording stubs: the
// vectors (the header insert copies the chunk into the scene block and
// counts it; the index check returns its index), the map file (GetChunk
// gives one of four scene chunks with versions around 150 and
// g_versionNumber, or null), _findfirst / _findnext / _findclose (up to
// five files, the name written into the find data), localtime, strftime
// (writes a fixed text), the list view (strings by contents) and
// TextAddress (a scene text). The string code and sprintf run. Some cases
// make an allocation fail or the n-th stub throw. Compared: EAX, the scene,
// the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::uint32_t kAccessViolation = 0xc0000005;
constexpr std::size_t kTestThis = 0x100;
constexpr std::size_t kTestHeaders = 0x1000;  // the header vector's data: 8 records
constexpr std::size_t kTestChunks = 0x2000;   // 4 chunks of 0x120
constexpr std::size_t kTestText = 0x2800;
constexpr std::size_t kTestTime = 0x2900;     // localtime's result
constexpr std::uint32_t kTestHandle = 0x77;

void WriteFileName(std::uint32_t findData) {
    test::Rng& rng = scene::Current().rng;
    char name[16];
    std::snprintf(name, sizeof(name), "s%u.sav", rng.Below(1000));
    std::memcpy(reinterpret_cast<char*>(static_cast<std::uintptr_t>(findData) + kFindDataName), name,
                std::strlen(name) + 1);
}

void Compare(test::Context& ctx, FillSaveGameListFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kNamesResize, 1>()
        .This<kNamesInsert, 2>()
        .This<kHeadersResize, 1>()
        .This<kHeadersInsert, 2>()
        .This<kHeaderIndex, 1>()
        .This<kMapFileConstruct, 1>()
        .This<kMapFileDestruct, 0>()
        .This<kMapFileOpen, 2>()
        .This<kMapFileClose, 0>()
        .This<kMapFileGetChunk, 2>()
        .Cdecl<kFindFirst, 2>()
        .Cdecl<kFindNext, 2>()
        .Cdecl<kFindClose, 1>()
        .Cdecl<kLocalTime, 1>()
        .Cdecl<kStrftime, 4>()
        .This<kListClear, 0>()
        .This<kListAddColumn, 5>()
        .This<kListAddRow, 2>()
        .This<kListSetCell, 3>()
        .This<kListScrollTo, 1>()
        .This<msg::kTextAddress, 2>();
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kNamesInsert), 2u},
                            {static_cast<std::uint32_t>(kMapFileOpen), 1u},
                            {static_cast<std::uint32_t>(kListSetCell), 4u}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kFindFirst), 2u},
                            {static_cast<std::uint32_t>(kFindNext), 2u},
                            {static_cast<std::uint32_t>(kStrftime), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int,
                          std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        switch (id) {
        case kHeadersInsert: {
            auto* const headers = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(self));
            if (headers->length < 8) {
                std::memcpy(scene::ScenePtr(kTestHeaders + headers->length * kHeaderBytes),
                            reinterpret_cast<const void*>(static_cast<std::uintptr_t>(args[1])), kHeaderBytes);
                ++headers->length;
            }
            break;
        }
        case kHeaderIndex:
            *eax = args[0];
            break;
        case kMapFileGetChunk:
            *eax = rng.Chance(1, 6) ? 0 : scene::SceneAt(kTestChunks + rng.Below(4) * kHeaderBytes);
            break;
        case kFindFirst:
            if (rng.Chance(1, 6)) {
                *eax = static_cast<std::uint32_t>(kNoHandle);
            } else {
                WriteFileName(args[1]);
                *eax = kTestHandle;
            }
            break;
        case kFindNext:
            if (rng.Chance(1, 3)) {
                *eax = static_cast<std::uint32_t>(kNoHandle);
            } else {
                WriteFileName(args[1]);
                *eax = 0;
            }
            break;
        case kLocalTime:
            *eax = scene::SceneAt(kTestTime);
            break;
        case kStrftime:
            std::memcpy(reinterpret_cast<char*>(static_cast<std::uintptr_t>(args[0])), "08.12.26 10:00", 15);
            *eax = 14;
            break;
        case msg::kTextAddress:
            *eax = scene::SceneAt(kTestText);
            break;
        default:
            break;
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        auto* const headers = reinterpret_cast<VectorBase*>(scene::ScenePtr(kTestThis + kHeaders));
        headers->data = scene::SceneAt(kTestHeaders);
        headers->length = fill.Below(3);
        const std::int32_t versions[] = {kMinimumVersion - 1, kMinimumVersion, g_versionNumber.get(),
                                         g_versionNumber.get() + 1};
        for (std::size_t c = 0; c < 4; ++c) {
            const std::size_t chunk = kTestChunks + c * kHeaderBytes;
            scene::Put32(chunk + kHeaderVersion, static_cast<std::uint32_t>(versions[fill.Below(4)]));
            const std::int32_t missions[] = {kNoMission, kMission98, static_cast<std::int32_t>(fill.Below(80))};
            scene::Put32(chunk + kHeaderMission, static_cast<std::uint32_t>(missions[fill.Below(3)]));
            scene::PutText(fill, chunk + kHeaderName);
        }
        for (std::size_t r = 0; r < 2; ++r) {  // the rows already there
            const std::int32_t missions[] = {kNoMission, kMission98, static_cast<std::int32_t>(fill.Below(80))};
            scene::Put32(kTestHeaders + r * kHeaderBytes + kHeaderMission,
                         static_cast<std::uint32_t>(missions[fill.Below(3)]));
            scene::PutText(fill, kTestHeaders + r * kHeaderBytes + kHeaderName);
        }
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kTestText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kTestText + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kTestThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(20)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(60)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt,
                                             [&] { return Original_CLoadGameDialog_FillSaveGameList(self, nullptr); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            continue;  // a failed fake allocation inside the MSVC 6 string code
        }
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "FillSaveGameList", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: an extra logged step after the original work.
std::uint32_t __fastcall WrongFillSaveGameList(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CLoadGameDialog_FillSaveGameList(self, edx);
    scene::Log({0xbadu});
    return result;
}

}  // namespace

S3RE_TEST(LoadGameSaveList_MatchOriginal) {
    Compare(ctx, &CLoadGameDialog_FillSaveGameList, 800);
}

S3RE_TEST(LoadGameSaveList_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongFillSaveGameList, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
