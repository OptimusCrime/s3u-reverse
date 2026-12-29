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

#include "game/ui/controls_layout.h"
#include "game/fileformats/savegame_chunks.h"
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
#include "msvc6/host_crt_files.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/ui/menu_dialogs_layout.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

// The functions called here.
namespace s3re::msvc6 {
struct Msvc6Tm;
s3re::msvc6::Msvc6Tm* __cdecl HostCrt_Localtime(const std::int32_t* timer);  // 0x61f547
std::uint32_t __cdecl Crt_strftime(char* buffer, std::uint32_t max, const char* format, const s3re::msvc6::Msvc6Tm* time);  // 0x62082c
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall GameChunkVector_FixIndex(VectorBase* self, void*, std::uint32_t index);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_insert.cpp
std::uint32_t __fastcall ChunkDescriptionBareResize(VectorBase* self, void*, std::uint32_t n);
std::uint32_t __fastcall ChunkDescriptionInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// fileformats/map_file_io.cpp
// graphics/graphics_helpers.cpp
const char* __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/ui_dialog_setters.cpp
// ui/ui_list_view_columns.cpp
// ui/ui_list_view_lines.cpp
// ui/ui_list_view_setters.cpp

namespace {

using namespace ui::dialog;
namespace msg = ui::message;
using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kNamesResize = 0x0040a580;      // WCValVector<string>::resize (ours)
constexpr std::uintptr_t kNamesInsert = 0x004148a0;      // WCValVector<string>::insertAt (ours)
constexpr std::uintptr_t kHeadersResize = 0x00499790;    // WCBareVectorBase<GameChunkDescription>::resize (ours)
constexpr std::uintptr_t kHeadersInsert = 0x00499980;    // WCValOrderedVector<GameChunkDescription>::insertAt
constexpr std::uintptr_t kHeaderIndex = 0x00499840;      // ...::base_index_check (ours)
S3RE_CODE_CONSTANT std::uintptr_t kFindFirst = S3RE_CODE(0x006210de, HostCrt_FindFirst);        // the CRT's _findfirst
S3RE_CODE_CONSTANT std::uintptr_t kFindNext = S3RE_CODE(0x006211ab, HostCrt_FindNext);         // the CRT's _findnext
constexpr std::uintptr_t kFindClose = 0x00621273;        // the CRT's _findclose
S3RE_CODE_CONSTANT std::uintptr_t kLocalTime = S3RE_CODE(0x0061f547, HostCrt_Localtime);        // the CRT's localtime
S3RE_CODE_CONSTANT std::uintptr_t kStrftime = S3RE_CODE(0x0062082c, Crt_strftime);         // the CRT's strftime

constexpr std::uint32_t kTextBytes = 0x800;
constexpr std::uint32_t kOpenMode = 5;
constexpr std::intptr_t kNoHandle = -1;
constexpr std::uint32_t kHeaderChunk = 0;
constexpr std::int32_t kMinimumVersion = 150;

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
    msvc6::Join(joined, left, right);
    S3RE_TRY {
        msvc6::String_FromSubstr(target, nullptr, joined, 0, kAllChars, &allocator);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            joined->Destroy();
        }
    } S3RE_END;
}

void EraseThenTidy(String* s) {
    S3RE_TRY {
        msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msg::TidyFree(s);
        }
    } S3RE_END;
    s->Tidy(1u);
}

// The inline string from `text` passed to `use`, then erased (the held and
// copy strings constructed or assigned as given).
template <typename Use>
void WithInlineString(const char* text, msg::HeldBy held, msg::CopyBy copy, Use use) {
    String s;
    msg::StartEmpty(&s, 0);
    S3RE_TRY {
        if (text != nullptr) {
            msg::BuildMessage(&s, text, 0, held, copy);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msg::TidyFree(&s);
        }
    } S3RE_END;
    S3RE_TRY {
        use(&s);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            s.Destroy();
        }
    } S3RE_END;
    S3RE_TRY {
        msvc6::String_Erase(&s, nullptr, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msg::TidyFree(&s);
        }
    } S3RE_END;
    s.Tidy(1u);
}

using fileformats::SaveHeaderChunk;

const SaveHeaderChunk& Header(CLoadGameDialog* self, std::uint32_t i) {
    const std::uint32_t index =
        S3RE_CALL(kHeaderIndex, watcom::GameChunkVector_FixIndex)(self->chunks.Plain(), nullptr, i);
    return self->chunks[index];
}

// The inlined check: in range nothing is called.
const SaveHeaderChunk& HeaderInlined(CLoadGameDialog* self, std::uint32_t i) {
    const auto& headers = self->chunks;
    const std::int32_t index = static_cast<std::int32_t>(i);
    if (index >= 0 && index <= static_cast<std::int32_t>(headers.length) - 1) {
        return headers[i];
    }
    return Header(self, i);
}

// One save file: its header chunk and its name kept when the version fits.
void ReadSave(CLoadGameDialog* self, fileformats::CMapFile* mapFile, const String* folder, const char* fileName) {
    // The path temporary (folder + name): ~string while the file is opened
    // (state 9), _Tidy_free while erased (state 10).
    String path{};
    msvc6::Join(&path, folder, fileName);
    S3RE_TRY {
        mapFile->Open(&path, kOpenMode);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            path.Destroy();
        }
    } S3RE_END;
    EraseThenTidy(&path);
    const auto* const chunk = static_cast<const SaveHeaderChunk*>(
        mapFile->GetChunk(kHeaderChunk, 0u));
    if (chunk != nullptr) {
        const std::int32_t version = chunk->version;
        if (version >= kMinimumVersion && version <= g_versionNumber.get()) {
            auto* headers = self->chunks.Plain();
            S3RE_CALL(kHeadersInsert, watcom::ChunkDescriptionInsertAt)(
                headers, nullptr,
                static_cast<std::int32_t>(headers->length), chunk);
            auto* names = self->names.Plain();
            WithInlineString(fileName, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct, [&](String* name) {
                S3RE_CALL(kNamesInsert, watcom::StringVector_InsertAt)(names, nullptr,
                                                                       static_cast<std::int32_t>(names->length), name);
            });
        }
    }
    mapFile->Close();
}

void SetCell(CLoadGameDialog* self, std::uint32_t row, std::uint32_t column, const char* text, msg::HeldBy held,
             msg::CopyBy copy) {
    WithInlineString(text, held, copy, [&](String* cell) {
        self->list.SetCellText(row, column, cell);
    });
}

// Cell 1's mission label into `buffer` (unchanged from mission 72 on).
void FormatMission(CLoadGameDialog* self, std::uint32_t row, char* buffer) {
    for (std::size_t c = 0; c < sizeof(kCampaigns) / sizeof(kCampaigns[0]); ++c) {
        const Campaign& campaign = kCampaigns[c];
        if (c == kInlinedCheckCampaign) {
            if (Header(self, row).mission_minus_one >= campaign.end) {
                return;
            }
            const SaveHeaderChunk& header = HeaderInlined(self, row);
            const char* const name = self->graphics->TextAddress(campaign.text, msg::kAnyRace);
            msvc6::Sprintf(buffer, texts::kMissionLabelFormat.c_str(), header.mission_minus_one - campaign.first + 1, name);
            return;
        }
        if (Header(self, row).mission_minus_one < campaign.end) {
            const SaveHeaderChunk& header = Header(self, row);
            const char* const name = self->graphics->TextAddress(campaign.text, msg::kAnyRace);
            msvc6::Sprintf(buffer, texts::kMissionLabelFormat.c_str(), header.mission_minus_one - campaign.first + 1, name);
            return;
        }
    }
}

void FillRow(CLoadGameDialog* self, std::uint32_t row, char* buffer) {
    self->list.AddLine(kAppendRow, 0u);
    const msvc6::Msvc6Tm* const when = S3RE_CALL(kLocalTime, msvc6::HostCrt_Localtime)(&Header(self, row).save_time);
    S3RE_CALL(kStrftime, msvc6::Crt_strftime)(buffer, kTextBytes, texts::kDateFormat.c_str(), when);
    SetCell(self, row, 0, buffer, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
    if (Header(self, row).mission_minus_one == kNoMission) {
        const char* name = Header(self, row).map_name;
        SetCell(self, row, 1, name, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
        return;
    }
    if (Header(self, row).mission_minus_one == kMission98) {
        const char* text =
            self->graphics->TextAddress(kTextMission98, msg::kAnyRace);
        SetCell(self, row, 1, text, msg::HeldBy::kConstruct, msg::CopyBy::kConstruct);
        return;
    }
    FormatMission(self, row, buffer);
    SetCell(self, row, 1, buffer, msg::HeldBy::kAssign, msg::CopyBy::kAssign);
}

}  // namespace

void __fastcall CLoadGameDialog_FillSaveGameList(CLoadGameDialog* self, void* edx);
using FillSaveGameListFn = decltype(&CLoadGameDialog_FillSaveGameList);

S3RE_HOOK(0x0047b1d0, CLoadGameDialog_FillSaveGameList, decltype(&CLoadGameDialog_FillSaveGameList),
          Original_CLoadGameDialog_FillSaveGameList, CLoadGameDialog_FillSaveGameList);

// Purpose: Fills the load dialog's list with the savegames in "Save\":
// their date and, for campaign saves, the mission, for free games the
// save's name; keeps each save's header and file name for loading.
void __fastcall CLoadGameDialog_FillSaveGameList(CLoadGameDialog* self, void*) {
    String folder{};
    String pattern{};
    String joinedFolder{};
    String joinedPattern{};
    msvc6::ObjectBytes<fileformats::CMapFile> mapFile;  // built and destroyed explicitly, as the original
    msvc6::Msvc6FindData findData;
    char buffer[kTextBytes];
    fileformats::CMapFile* const mapFileAt = mapFile.get();
    // The EH map 0x6777c8 (handler 0x63c7f9) for the locals: the folder is
    // destroyed (~string) from its construction to its final erase (state
    // 2 and those above it), the pattern likewise (state 6), the map file
    // from its construction to its destructor (state 8).
    JoinInto(&folder, &joinedFolder, &g_gameFolder.get(), texts::kSaveFolderPrefix.c_str());
    S3RE_TRY {
        EraseThenTidy(&joinedFolder);
        JoinInto(&pattern, &joinedPattern, &g_gameFolder.get(), texts::kSaveGamePattern.c_str());
        S3RE_TRY {
            EraseThenTidy(&joinedPattern);
            mapFileAt->Construct(0u);
            S3RE_TRY {
                auto* names = self->names.Plain();
                S3RE_CALL(kNamesResize, watcom::StringVector_Resize)(names, nullptr, 0u);
                names->length = 0;
                auto* headers = self->chunks.Plain();
                S3RE_CALL(kHeadersResize, watcom::ChunkDescriptionBareResize)(headers, nullptr, 0u);
                headers->length = 0;
                const char* patternText = pattern.ptr != nullptr ? pattern.ptr : g_stringNullBuffer.get();
                const auto handle = S3RE_CALL(kFindFirst, msvc6::HostCrt_FindFirst)(patternText, &findData);
                if (handle != kNoHandle) {
                    do {
                        ReadSave(self, mapFileAt, &folder, findData.name);
                    } while (S3RE_CALL(kFindNext, msvc6::HostCrt_FindNext)(handle, &findData) == 0);
                    S3RE_CALL(kFindClose, msvc6::HostCrt_FindClose)(handle);
                }
                auto* list = &self->list;
                list->Clear();
                list->AddColumnWithTextId(kColumnDate, 0u, kColumnWidth, 0u, 0u);
                list->AddColumnWithTextId(kColumnName, 0u, kColumnWidth, 0u, 0u);
                for (std::uint32_t row = 0; row < headers->length; ++row) {
                    FillRow(self, row, buffer);
                }
                list->ScrollTo(0u);
            } S3RE_FINALLY {
                mapFileAt->Destruct();
            } S3RE_END;
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                pattern.Destroy();
            }
        } S3RE_END;
        EraseThenTidy(&pattern);  // state 43
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            folder.Destroy();
        }
    } S3RE_END;
    EraseThenTidy(&folder);  // state 44
}

}  // namespace s3re::game
