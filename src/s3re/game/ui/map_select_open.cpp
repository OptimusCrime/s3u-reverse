// Menus::priv::CMapSelectDialog::OpenSelectedMap (0x00483760;
// Dirk\netdialogs.cpp, r20-part4). thiscall (), no arguments; EAX = the
// result: 0 done (or nothing to do), 1 the map can't be read, 2 it needs
// the Amazons (not installed).
//
// The dialog: the map type +0x2618 (0 random, 4 saved multiplayer game,
// else a map folder), the folder +0x261c and name +0x262c, the name of the
// map opened last +0x2640, the map file +0x2650 (Dirk::CMapFile), the map
// information +0x2658 (8 dwords, chunk 1 of a map) and the random map's
// settings +0x2678..+0x268c; the static texts +0x2004 (map name) and
// +0x208c (date), the list box +0x2118 (players of a saved game).
//
//   two local WCValVector<int> (capacity 10, step 5; 0x4376b0, then the
//     WCValOrderedVector<int> vtable 0x656b58; EH states 0, 1), only
//     filled on the random path and destroyed at the end;
//   nothing more without a map file or when +0x262c equals +0x2640
//     (compare 0x40a140);
//   random (0): CMapFile::Close 0x4a5f40, SetMemoryOnly 0x4a60c0; the
//     vectors get {1, 1} and {0, 1} (insertAt 0x428d10); the random map
//     settings: words 1, 0, 0x20, 2, 8, four 0, words 5, 0, 0x94, 0x180,
//     0, 0, +0x268c = rand(); +0x2640 = "";
//   saved game (4): +0x2640 = name; Close; for a name: Open 0x4a5c80
//     (game folder + "Save\Multi\" + name, 1); chunks 0x14 (players),
//     0x1a, 0x1e (Amazons flag +8), 0 (the map name +0x20)
//     and 1 (player names, 0x134 apart from +0x40) (GetChunk 0x4a60f0;
//     0x1a is only required, the save time is chunk 0's +0x1c);
//     without 0x14, 0x1a, 0 or 1: result 1; Amazons needed but not
//     installed (GameConfig::HasAmazons 0x413bd0): 2; else the name
//     text = the map name, the date text = strftime("%c", localtime(save
//     time)) (each SetText 0x41c810 of a string by value), the list box
//     cleared and each player whose kind (byte +0x13, 0x18 apart) is not
//     4 added (AddItem 0x41f250); the chunks released (ReleaseChunk
//     0x4a6310);
//   other folders: +0x2640 = name; Close; for a name (compare_cstr
//     0x40a0e0): Open(game folder + "Map\" + folder + "\" + name, 1);
//     DebugLog "MAP: %s %u" (folder\name, GetChecksum 0x4a6a30);
//     CheckMapChecksum 0x45dff0 (folder\name, checksum, 0); when it
//     accepts: chunks 1 (map info), 2 (players, 0x2d apart from +8: kind
//     3 = Amazons) and 0x41: without 1 or 2, or with 0x41: result 1; an
//     Amazons player without the Amazons: 2; the map info copied to
//     +0x2658; the chunks released; not accepted: result 1.
// The temporaries' allocator bytes are unwritten frame bytes (esp+0x12,
// +0x13); ours 0. Unwinding: funcinfo of 0x63dd31 (35 states, below).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/map_checksum_check.cpp
std::uint32_t __fastcall CheckMapChecksum(void*, void*, const msvc6::String* mapName, std::uint32_t checksum,
                                          std::uint32_t kind);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/crt_random.cpp
std::uint32_t __cdecl Crt_rand();
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// debug_log.cpp
void __cdecl Hooked_DebugLog(const char*, ...);
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_GetChecksum(game::fileformats::CMapFile* self, void*);
std::uint32_t __fastcall CMapFile_ReleaseChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
void __fastcall CMapFile_SetMemoryOnly(game::fileformats::CMapFile* self, void*);
// fileformats/map_file_io.cpp
void __fastcall CMapFile_Close(game::fileformats::CMapFile* self, void*);
void __fastcall CMapFile_Open(game::fileformats::CMapFile* self, void*, const msvc6::String* path, std::uint32_t mode);
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity, std::uint32_t b);
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CListBox_Clear(std::uintptr_t self, void*);
// ui/ui_list_items.cpp
std::uint32_t __fastcall CListBox_AddItem(std::uintptr_t self, void*, std::uintptr_t item, std::uint32_t scrollTo);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>::WCValVector
S3RE_CODE_CONSTANT std::uintptr_t kOrderedVectorDestroy = S3RE_CODE(0x00437570, VectorDestructor_437570);  // ~WCValOrderedVector<int>
S3RE_CODE_CONSTANT std::uintptr_t kBareVectorDestroy = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);     // ~WCBareVectorBase (int)
constexpr std::uintptr_t kIntVectorBaseDestroy = 0x00414590;  // ~WCBareVectorBase<int>
constexpr std::uintptr_t kInsertAt = 0x00428d10;        // insertAt(index, const int*)
constexpr std::uintptr_t kVectorNoOp = 0x0059f200;      // the empty error hook
constexpr std::uintptr_t kCompare = 0x0040a140;         // std::string::compare(pos, n, chars, count)
constexpr std::uintptr_t kCompareCstr = 0x0040a0e0;     // std::string::compare(const char*)
constexpr std::uintptr_t kConcatCstr = 0x00401c70;      // operator+(const string&, const char*) (fastcall)
constexpr std::uintptr_t kConcatString = 0x004077f0;    // operator+(const string&, const string&) (fastcall)
constexpr std::uintptr_t kStringFromText = 0x00407a50;  // string(const char*, const allocator&)
constexpr std::uintptr_t kStringErase = 0x00407b10;     // std::string::erase
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);   // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);  // std::string::_Tidy(true)
constexpr std::uintptr_t kMapClose = 0x004a5f40;        // Dirk::CMapFile::Close
constexpr std::uintptr_t kMapMemoryOnly = 0x004a60c0;   // Dirk::CMapFile::SetMemoryOnly
constexpr std::uintptr_t kMapOpen = 0x004a5c80;         // Dirk::CMapFile::Open
constexpr std::uintptr_t kMapGetChunk = 0x004a60f0;     // Dirk::CMapFile::GetChunk
constexpr std::uintptr_t kMapReleaseChunk = 0x004a6310;  // Dirk::CMapFile::ReleaseChunk
constexpr std::uintptr_t kMapChecksum = 0x004a6a30;     // Dirk::CMapFile::GetChecksum
constexpr std::uintptr_t kRand = 0x0061f802;            // rand
S3RE_CODE_CONSTANT std::uintptr_t kLocaltime = S3RE_CODE(0x0061f547, HostCrt_Localtime);       // localtime
S3RE_CODE_CONSTANT std::uintptr_t kStrftime = S3RE_CODE(0x0062082c, Crt_strftime);        // strftime
constexpr std::uintptr_t kAmazons = 0x00413bd0;         // GameConfig::HasAmazons
constexpr std::uintptr_t kStaticSetText = 0x0041c810;   // CStaticText::SetText (string by value)
constexpr std::uintptr_t kClearList = 0x0041f1e0;       // CListBox::Clear
constexpr std::uintptr_t kAddItem = 0x0041f250;         // CListBox::AddItem
constexpr std::uintptr_t kDebugLog = 0x00428720;        // DebugLog (cdecl)
constexpr std::uintptr_t kCheckChecksum = 0x0045dff0;   // CheckMapChecksum

constexpr std::size_t kNameText = 0x2004;
constexpr std::size_t kDateText = 0x208c;
constexpr std::size_t kPlayerList = 0x2118;
constexpr std::size_t kMapType = 0x2618;
constexpr std::size_t kFolder = 0x261c;
constexpr std::size_t kName = 0x262c;
constexpr std::size_t kOpenedName = 0x2640;
constexpr std::size_t kMapFile = 0x2650;
constexpr std::size_t kMapInfo = 0x2658;        // 0x20 bytes
constexpr std::size_t kRandomSettings = 0x2678;
constexpr std::size_t kRandomSeed = 0x268c;

constexpr std::uint32_t kTypeRandom = 0;
constexpr std::uint32_t kTypeSavedMulti = 4;
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkPlayers = 2;
constexpr std::uint32_t kChunkSaveMapName = 0;
constexpr std::uint32_t kChunkSavePlayerNames = 1;
constexpr std::uint32_t kChunkSavePlayers = 0x14;
constexpr std::uint32_t kChunkSaveTime = 0x1a;
constexpr std::uint32_t kChunkSaveAmazons = 0x1e;
constexpr std::uint32_t kChunkMapExtra = 0x41;
constexpr std::uint32_t kResultDone = 0;
constexpr std::uint32_t kResultUnreadable = 1;
constexpr std::uint32_t kResultNeedsAmazons = 2;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kReadOnly = 1;
constexpr std::uint32_t kRaceAmazons = 3;
constexpr std::uint8_t kPlayerKindNone = 4;
constexpr std::size_t kSavePlayerBytes = 0x18;
constexpr std::size_t kSavePlayerNameBytes = 0x134;
constexpr std::size_t kMapPlayerBytes = 0x2d;
constexpr std::uint32_t kDateBytes = 0x800;

struct IntVector {
    std::uint32_t words[7];
};

struct Frame {
    IntVector first;   // +0x6c
    IntVector second;  // +0x88
    String t20, t5c, t4c, t3c;
    String* argument;  // +0x18: the string in SetText's argument area
    String argumentStorage;
    char date[kDateBytes];  // +0xa4
};

enum Slot : std::uint8_t { kFirst, kSecond, kT20, kT5c, kT4c, kT3c, kArg };
struct FrameUnwind {
    int toState;
    Slot slot;
    std::uintptr_t destroy;
};
S3RE_CODE_CONSTANT std::uintptr_t D = kStringDestroy;
S3RE_CODE_CONSTANT std::uintptr_t T = kStringTidyFree;
S3RE_CODE_CONSTANT FrameUnwind kUnwind[] = {
    {-1, kFirst, kOrderedVectorDestroy}, {0, kSecond, kOrderedVectorDestroy}, {1, kT20, T},   // 0..2
    {1, kT5c, D}, {3, kT20, D}, {3, kT20, T}, {1, kT5c, T},                                  // 3..6
    {1, kArg, T}, {7, kT4c, T}, {8, kT3c, T},                                                // 7..9
    {1, kArg, T}, {10, kT4c, T}, {11, kT3c, T},                                              // 10..12
    {1, kT20, T}, {13, kT4c, T}, {14, kT3c, T}, {1, kT20, D}, {1, kT20, T},                  // 13..17
    {1, kT3c, D}, {18, kT4c, D}, {19, kT20, D}, {20, kT5c, D}, {20, kT5c, T},                // 18..22
    {19, kT20, T}, {18, kT4c, T}, {1, kT3c, T},                                              // 23..25
    {1, kT4c, D}, {26, kT3c, D}, {26, kT3c, T}, {1, kT4c, T},                                // 26..29
    {1, kT3c, D}, {30, kT20, D}, {30, kT20, T}, {1, kT3c, T},                                // 30..33
    {-1, kFirst, kBareVectorDestroy},                                                        // 34
};

void* SlotAddress(Frame& f, Slot slot) {
    switch (slot) {
        case kFirst: return &f.first;
        case kSecond: return &f.second;
        case kT20: return &f.t20;
        case kT5c: return &f.t5c;
        case kT4c: return &f.t4c;
        case kT3c: return &f.t3c;
        default: return f.argument;
    }
}

void UnwindFrame(Frame& f, int state) {
    while (state >= 0) {
        CallThis(kUnwind[state].destroy, SlotAddress(f, kUnwind[state].slot));
        state = kUnwind[state].toState;
    }
}

String* Str(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<String*>(self + offset); }
std::uint32_t MapFile(std::uintptr_t self) { return Field(self, kMapFile); }

void Empty(String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
}

void EraseAndFree(String* s) {
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}


String* Concat(String* result, const String* left, const char* right) {
    return S3RE_CALL(kConcatCstr, msvc6::String_ConcatChars)(result, left, right);
}
String* Concat(String* result, const String* left, const String* right) {
    return S3RE_CALL(kConcatString, msvc6::String_ConcatString)(result, left, right);
}

void Append(IntVector& v, std::uint32_t value) {
    std::uint32_t local = value;
    CallThis(S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt), &v, v.words[5], &local);
}

std::uint32_t Chunk(std::uintptr_t self, std::uint32_t id) {
    return CallThis(S3RE_CALL(kMapGetChunk, CMapFile_GetChunk), MapFile(self), id, 0u);
}
void Release(std::uintptr_t self, std::uint32_t id) {
    CallThis(S3RE_CALL(kMapReleaseChunk, CMapFile_ReleaseChunk), MapFile(self), id, 0u);
}

bool AmazonsInstalled() {
    return static_cast<std::uint8_t>(CallThis(S3RE_CALL(kAmazons, GameConfig_HasAmazons), g_config.address())) != 0;
}

// A static text set to `text` through two temporaries (states first ..
// first + 2; the argument built in place, the callee owns it).
void SetStaticText(std::uintptr_t self, std::size_t control, Frame& f, volatile int& state, const char* text,
                   int first) {
    f.argument = &f.argumentStorage;
    Empty(f.argument);
    state = first;
    if (text != nullptr) {
        const std::uint8_t allocator = 0;
        CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &f.t4c, text, &allocator);
        state = first + 1;
        msvc6::String_FromSubstr(&f.t3c, nullptr, &f.t4c, 0, kAll, &allocator);
        state = first + 2;
        msvc6::String_AssignSubstr(f.argument, nullptr, &f.t3c, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&f.t3c, nullptr, 1);
        msvc6::String_Tidy(&f.t4c, nullptr, 1);
    }
    state = 1;
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(self + control), nullptr, *f.argument);
}

// 0x483816: the random map.
void OpenRandom(std::uintptr_t self, Frame& f, volatile int& state) {
    CallThis(S3RE_CALL(kMapClose, CMapFile_Close), MapFile(self));
    CallThis(S3RE_CALL(kMapMemoryOnly, CMapFile_SetMemoryOnly), MapFile(self));
    Append(f.first, 1);
    Append(f.first, 1);
    Append(f.second, 0);
    Append(f.second, 1);
    auto word = [&](std::size_t offset, std::uint16_t value) {
        *reinterpret_cast<std::uint16_t*>(self + offset) = value;
    };
    word(kMapInfo, 1);
    word(kMapInfo + 2, 0);
    Field(self, kMapInfo + 4) = 0x20;
    Field(self, kMapInfo + 8) = 2;
    Field(self, kMapInfo + 0xc) = 8;
    Field(self, kMapInfo + 0x10) = 0;
    Field(self, kMapInfo + 0x14) = 0;
    Field(self, kMapInfo + 0x18) = 0;
    Field(self, kMapInfo + 0x1c) = 0;
    word(kRandomSettings, 5);
    word(kRandomSettings + 2, 0);
    Field(self, kRandomSettings + 4) = 0x94;
    Field(self, kRandomSettings + 8) = 0x180;
    Field(self, kRandomSettings + 0xc) = 0;
    Field(self, kRandomSettings + 0x10) = 0;
    Field(self, kRandomSeed) = CallCdecl(S3RE_CALL(kRand, msvc6::Crt_rand));
    // 0x48391e: the opened name "" (through a temporary).
    const char* empty = texts::kEmpty.c_str();
    Empty(&f.t20);
    msvc6::String_AssignChars(&f.t20, nullptr, empty, msvc6::detail::Length(empty));
    state = 2;
    msvc6::String_AssignSubstr(Str(self, kOpenedName), nullptr, &f.t20, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&f.t20, nullptr, 1);
}

// 0x4839b8: a saved multiplayer game.
std::uint32_t OpenSavedGame(std::uintptr_t self, Frame& f, volatile int& state) {
    msvc6::String_AssignSubstr(Str(self, kOpenedName), nullptr, Str(self, kName), 0, msvc6::detail::Npos());
    CallThis(S3RE_CALL(kMapClose, CMapFile_Close), MapFile(self));
    const char* empty = texts::kEmpty.c_str();
    if (CallThis(S3RE_CALL(kCompare, msvc6::String_CompareChars), Str(self, kName), 0u, Str(self, kName)->len, empty,
                 msvc6::detail::Length(empty)) == 0) {
        return kResultDone;
    }
    const String* folder = Concat(&f.t5c, &g_gameFolder.get(), texts::kSaveMultiPath.c_str());
    state = 3;
    const String* path = Concat(&f.t20, folder, Str(self, kName));
    state = 4;
    CallThis(S3RE_CALL(kMapOpen, CMapFile_Open), MapFile(self), path, kReadOnly);
    state = 5;
    EraseAndFree(&f.t20);
    state = 6;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t5c, 0, msvc6::detail::Npos());
    state = 1;
    msvc6::String_Tidy(&f.t5c, nullptr, 1);

    // 0x483a9d: the chunks.
    const std::uint32_t players = Chunk(self, kChunkSavePlayers);
    const std::uint32_t time = Chunk(self, kChunkSaveTime);
    const std::uint32_t amazons = Chunk(self, kChunkSaveAmazons);
    const std::uint32_t mapName = Chunk(self, kChunkSaveMapName);
    const std::uint32_t names = Chunk(self, kChunkSavePlayerNames);
    std::uint32_t result = kResultDone;
    if (players == 0 || time == 0 || mapName == 0 || names == 0) {
        result = kResultUnreadable;
    } else if (amazons != 0 && Byte(amazons, 8) != 0 && !AmazonsInstalled()) {
        result = kResultNeedsAmazons;
    } else {
        SetStaticText(self, kNameText, f, state, reinterpret_cast<const char*>(mapName + 0x20), 7);
        const std::uint32_t tm = CallCdecl(kLocaltime, mapName + 0x1c);  // the save time, before the name
        CallCdecl(kStrftime, f.date, kDateBytes, texts::kDateFormat.c_str(), tm);
        SetStaticText(self, kDateText, f, state, f.date, 10);
        CallThis(S3RE_CALL(kClearList, CListBox_Clear), self + kPlayerList);
        for (std::int32_t i = 0; i < Int(players, 8); ++i) {
            if (Byte(players + 0x13, static_cast<std::size_t>(i) * kSavePlayerBytes) == kPlayerKindNone) {
                continue;
            }
            const char* name = reinterpret_cast<const char*>(names + 0x40 + i * kSavePlayerNameBytes);
            Empty(&f.t20);
            state = 13;
            if (name != nullptr) {
                const std::uint8_t allocator = 0;
                CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &f.t4c, name, &allocator);
                state = 14;
                msvc6::String_FromSubstr(&f.t3c, nullptr, &f.t4c, 0, kAll, &allocator);
                state = 15;
                msvc6::String_AssignSubstr(&f.t20, nullptr, &f.t3c, 0, msvc6::detail::Npos());
                msvc6::String_Tidy(&f.t3c, nullptr, 1);
                msvc6::String_Tidy(&f.t4c, nullptr, 1);
            }
            state = 16;
            CallThis(S3RE_CALL(kAddItem, CListBox_AddItem), self + kPlayerList, &f.t20, 0u);
            state = 17;
            CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t20, 0, msvc6::detail::Npos());
            state = 1;
            msvc6::String_Tidy(&f.t20, nullptr, 1);
        }
    }
    // 0x483dbe
    if (players != 0) Release(self, kChunkSavePlayers);
    if (time != 0) Release(self, kChunkSaveTime);
    if (amazons != 0) Release(self, kChunkSaveAmazons);
    if (mapName != 0) Release(self, kChunkSaveMapName);
    if (names != 0) Release(self, kChunkSavePlayerNames);
    return result;
}

void ReleaseInline(String* s) {
    if (s->ptr != nullptr) {
        std::uint8_t& count = reinterpret_cast<std::uint8_t*>(s->ptr)[-1];
        if (count != 0 && count != 0xff) {
            --count;
        } else {
            CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete),
                      reinterpret_cast<std::uint8_t*>(s->ptr) - 1);
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

// 0x483e38: a map from a folder.
std::uint32_t OpenMap(std::uintptr_t self, Frame& f, volatile int& state) {
    msvc6::String_AssignSubstr(Str(self, kOpenedName), nullptr, Str(self, kName), 0, msvc6::detail::Npos());
    CallThis(S3RE_CALL(kMapClose, CMapFile_Close), MapFile(self));
    if (CallThis(S3RE_CALL(kCompareCstr, msvc6::String_CompareText), Str(self, kName), texts::kEmpty.c_str()) == 0) {
        return kResultDone;
    }
    const String* folder = Str(self, kFolder);
    const String* a = Concat(&f.t3c, &g_gameFolder.get(), texts::kMapFolder.c_str());
    state = 18;
    const String* b = Concat(&f.t4c, a, folder);
    state = 19;
    const String* c = Concat(&f.t20, b, texts::kBackslash.c_str());
    state = 20;
    const String* path = Concat(&f.t5c, c, Str(self, kName));
    state = 21;
    CallThis(S3RE_CALL(kMapOpen, CMapFile_Open), MapFile(self), path, kReadOnly);
    state = 22;
    EraseAndFree(&f.t5c);
    state = 23;
    EraseAndFree(&f.t20);
    state = 24;
    EraseAndFree(&f.t4c);
    state = 25;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t3c, 0, msvc6::detail::Npos());
    state = 1;
    msvc6::String_Tidy(&f.t3c, nullptr, 1);

    // 0x483f9b: the log line.
    const String* d = Concat(&f.t4c, folder, texts::kBackslash.c_str());
    state = 26;
    const String* logged = Concat(&f.t3c, d, Str(self, kName));
    state = 27;
    const char* loggedText = logged->ptr != nullptr ? logged->ptr : msvc6::detail::CStr(logged);
    const std::uint32_t checksum = CallThis(S3RE_CALL(kMapChecksum, CMapFile_GetChecksum), MapFile(self));
    CallCdecl(S3RE_CALL(kDebugLog, Hooked_DebugLog), texts::kMapLogFormat.c_str(), loggedText, checksum);
    state = 28;
    EraseAndFree(&f.t3c);
    state = 29;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t4c, 0, msvc6::detail::Npos());
    state = 1;
    msvc6::String_Tidy(&f.t4c, nullptr, 1);

    // 0x484040: the checksum check.
    const String* e = Concat(&f.t3c, folder, texts::kBackslash.c_str());
    state = 30;
    const String* checked = Concat(&f.t20, e, Str(self, kName));
    state = 31;
    std::uint32_t unusedThis = 0;
    const std::uint32_t sum = CallThis(S3RE_CALL(kMapChecksum, CMapFile_GetChecksum), MapFile(self));
    const bool accepted = static_cast<std::uint8_t>(CallThis(S3RE_CALL(kCheckChecksum, game::ui::CheckMapChecksum),
                                                             &unusedThis, checked, sum, 0u)) != 0;
    state = 32;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t20, 0, msvc6::detail::Npos());
    ReleaseInline(&f.t20);
    state = 33;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t3c, 0, msvc6::detail::Npos());
    state = 1;
    msvc6::String_Tidy(&f.t3c, nullptr, 1);
    if (!accepted) {
        return kResultUnreadable;
    }
    // 0x484108
    const std::uint32_t info = Chunk(self, kChunkMapInfo);
    const std::uint32_t players = Chunk(self, kChunkPlayers);
    const std::uint32_t extra = Chunk(self, kChunkMapExtra);
    std::uint32_t result = kResultDone;
    if (info != 0 && players != 0 && extra == 0) {
        for (std::uint32_t i = 0; i < Field(info, 0xc); ++i) {
            if (Field(players + 8, i * kMapPlayerBytes) == kRaceAmazons && !AmazonsInstalled()) {
                result = kResultNeedsAmazons;
            }
        }
        std::memmove(reinterpret_cast<void*>(self + kMapInfo), reinterpret_cast<const void*>(info), 0x20);
    } else {
        result = kResultUnreadable;
    }
    if (info != 0) Release(self, kChunkMapInfo);
    if (players != 0) Release(self, kChunkPlayers);
    if (extra != 0) Release(self, kChunkMapExtra);
    return result;
}

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_OpenSelectedMap(std::uintptr_t self, void* edx);
using OpenMapFn = decltype(&CMapSelectDialog_OpenSelectedMap);

S3RE_HOOK(0x00483760, CMapSelectDialog_OpenSelectedMap, OpenMapFn, Original_CMapSelectDialog_OpenSelectedMap,
          CMapSelectDialog_OpenSelectedMap);

// Purpose: Opens the map (or saved multiplayer game) chosen in the map
// selection dialog to show its details: its name, date and players, or the
// map's information; reports a map that can't be read or needs the
// Amazons. The random map gets default settings and a new seed.
std::uint32_t __fastcall CMapSelectDialog_OpenSelectedMap(std::uintptr_t self, void*) {
    Frame f;
    std::memset(static_cast<void*>(&f), 0, sizeof(f) - sizeof(f.date));
    volatile int state = -1;
    std::uint32_t result = kResultDone;
    __try {
        CallThis(S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct), &f.first, 10u, 5u);
        f.first.words[0] = vtables::kWCValOrderedVector_int;
        state = 0;
        CallThis(S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct), &f.second, 10u, 5u);
        f.second.words[0] = vtables::kWCValOrderedVector_int;
        state = 1;
        const String* opened = Str(self, kOpenedName);
        const char* openedText = opened->ptr != nullptr ? opened->ptr : msvc6::detail::CStr(opened);
        if (MapFile(self) != 0 && CallThis(S3RE_CALL(kCompare, msvc6::String_CompareChars), Str(self, kName), 0u,
                                           Str(self, kName)->len, openedText, opened->len) != 0) {
            const std::uint32_t type = Field(self, kMapType);
            if (type == kTypeRandom) {
                OpenRandom(self, f, state);
            } else if (type == kTypeSavedMulti) {
                result = OpenSavedGame(self, f, state);
            } else {
                result = OpenMap(self, f, state);
            }
        }
        // 0x4841e4: the vectors destroyed.
        f.second.words[0] = vtables::kWCVectorBase_int;
        state = 0;
        CallThis(S3RE_CALL(kIntVectorBaseDestroy, WCIntVector_Destroy), &f.second);
        f.first.words[0] = vtables::kWCBareVectorBase_int;
        state = 34;
        if (f.first.words[2] != 0) {
            CallThis(S3RE_CALL(kVectorNoOp, NoOp), &f.first);
            CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), f.first.words[2]);
        }
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(f, state);
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog's strings
// and the map file's chunks in the scene; the CMapFile members, rand,
// HasAmazons, the list box, DebugLog and CheckMapChecksum recording
// stubs (strings by contents); SetText records its argument by contents;
// the string helpers, the vectors, localtime and strftime run for real.
// One case in four makes the n-th stub throw; sometimes the vectors'
// allocations fail.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;           // the dialog's fields: scene 0x2104..0x2790
constexpr std::size_t kStringBuffers = 0x2800;  // 0x40 each
constexpr std::size_t kChunks = 0x2a00;        // 6 chunks of 0x200
constexpr std::uint32_t kChunkIds[] = {kChunkSavePlayers, kChunkSaveTime, kChunkSaveAmazons, kChunkSaveMapName,
                                       kChunkSavePlayerNames, kChunkPlayers};

std::uint32_t Addr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, String argument) {
    const std::uint32_t values[1] = {dt::StringContents(Addr(&argument))};
    const std::uint32_t eax = dt::LogCall(static_cast<std::uint32_t>(kStaticSetText), self, values, 1);
    msvc6::String_Destroy(&argument, nullptr);
    return eax;
}

std::uint32_t __cdecl DebugLogStub(const char* format, const char* text, std::uint32_t checksum) {
    std::uint32_t hash = 0;
    for (const char* p = text; p != nullptr && *p != 0; ++p) {
        hash = hash * 31 + static_cast<std::uint8_t>(*p);
    }
    const std::uint32_t values[3] = {Addr(format), hash, checksum};
    return dt::LogCall(static_cast<std::uint32_t>(kDebugLog), 0, values, 3);
}

void Compare(test::Context& ctx, OpenMapFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kMapClose, 0>()
        .This<kMapMemoryOnly, 0>()
        .This<kMapOpen, 2>()
        .This<kMapGetChunk, 2>()
        .This<kMapReleaseChunk, 2>()
        .This<kMapChecksum, 0>()
        .This<kAmazons, 0>()
        .This<kClearList, 0>()
        .This<kAddItem, 2>()
        .This<kCheckChecksum, 3>()
        .Cdecl<kRand, 0>()
        .Custom(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub))
        .Custom(kStaticSetText, reinterpret_cast<const void*>(&SetTextStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kMapOpen), 1u},
                            {static_cast<std::uint32_t>(kAddItem), 1u},
                            {static_cast<std::uint32_t>(kCheckChecksum), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kMapGetChunk) {
            *eax = 0;
            for (std::size_t k = 0; k < 6; ++k) {
                if (kChunkIds[k] == args[0] && !rng.Chance(1, 8)) {
                    *eax = scene::SceneAt(kChunks + k * 0x200);
                }
            }
            if (args[0] == kChunkMapExtra) {
                *eax = rng.Chance(1, 6) ? scene::SceneAt(kChunks + 0xc00) : 0;
            }
        } else if (id == kAmazons || id == kCheckChecksum) {
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(3, 4) ? 1u : 0u);
        }
        return true;
    };

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kMapFile, fill.Chance(1, 10) ? 0 : scene::SceneAt(0x3f00));
        const std::uint32_t types[] = {kTypeRandom, kTypeSavedMulti, 1, 2, 3};
        scene::Put32(kThis + kMapType, types[fill.Below(5)]);
        scene::PutRandomString(fill, kThis + kFolder, kStringBuffers);
        scene::PutRandomString(fill, kThis + kName, kStringBuffers + 0x40);
        if (fill.Chance(1, 8)) {
            scene::Put32(kThis + kOpenedName + 4, 0);
            scene::Put32(kThis + kOpenedName + 8, 0);
            scene::Put32(kThis + kOpenedName + 12, 0);
        } else {
            scene::PutRandomString(fill, kThis + kOpenedName, kStringBuffers + 0x80);
        }
        // The chunks: players (0x14), time (0x1a), Amazons (0x1e), map name (0), names (1) / map info, players (2).
        const std::size_t players = kChunks, time = kChunks + 0x200, amazons = kChunks + 0x400;
        const std::size_t mapName = kChunks + 0x600, names = kChunks + 0x800, mapPlayers = kChunks + 0xa00;
        scene::Put32(players + 8, fill.Chance(1, 8) ? fill.Below(2) - 1 : fill.Below(4));
        for (std::size_t p = 0; p < 4; ++p) {
            s[players + 0x13 + p * kSavePlayerBytes] = fill.Chance(1, 3) ? kPlayerKindNone : 0;
        }
        scene::Put32(mapName + 0x1c, 0x30000000u + fill.Below(0x20000000));
        s[amazons + 8] = fill.Chance(1, 2) ? 0 : 1;
        scene::PutText(fill, mapName + 0x20);
        // The names chunk doubles as chunk 1 (map info: +0xc player count).
        scene::Put32(names + 0xc, fill.Below(4));
        for (std::size_t p = 0; p < 3; ++p) {
            scene::PutText(fill, names + 0x40 + p * kSavePlayerNameBytes);
        }
        for (std::size_t p = 0; p < 4; ++p) {
            scene::Put32(mapPlayers + 8 + p * kMapPlayerBytes, fill.Chance(1, 3) ? kRaceAmazons : fill.Below(3));
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(20)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        // Only the vectors' blocks fail (a failing string allocation would
        // fault inside a recording stub).
        options.failSize = fill.Chance(1, 10) ? 10 * 4 : 0;
        const scene::Result a = dt::RunCase(initial, options, throwAt,
                                            [&] { return Original_CMapSelectDialog_OpenSelectedMap(self, nullptr); });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr); });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "OpenSelectedMap", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: a saved game needing the Amazons is accepted.
std::uint32_t __fastcall WrongOpenMap(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CMapSelectDialog_OpenSelectedMap(self, edx);
    return result == kResultNeedsAmazons ? kResultDone : result;
}

}  // namespace

S3RE_TEST(MapSelectOpenMap_MatchOriginal) {
    Compare(ctx, &CMapSelectDialog_OpenSelectedMap, 3000);
}

S3RE_TEST(MapSelectOpenMap_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOpenMap, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
