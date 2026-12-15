// Menus::priv::CMapSelectDialog::FillMapList (0x004821a0;
// Dirk\netdialogs.cpp, b3-part9). thiscall, no arguments; EAX = the last
// destructor's (~string 0x401b60 of the pattern; callers ignore it).
//
// The dialog: the drawing thread +0xc0 (SetCursor 0x497d20), the map list
// box +0x4d8, the file names +0x257c and the shown names +0x2598 (two
// WCValOrderedVector<String>, count at +0x14), the map type +0x2618 (0
// random, 4 saved multiplayer game, else a map folder), the folder
// +0x261c, the selected name +0x262c.
//
//   locals: the pattern string P (default 0x407880; EH state 0), a
//     WCValSortedVector<String> V (0x4993f0 (10, 5), vtable 0x656d04;
//     state 1), a CMapFile M (0x4a5a70 (0); state 2), a
//     WCValOrderedVector<long> W (0x499580 (10, 5), vtable 0x65800c;
//     state 3); SetCursor(6) (busy);
//   P = game folder + "Map\" + folder + "\*.map", or for type 4 game
//     folder + folder + "\*.mps" (operator+ temporaries, assign_substr,
//     the temporaries erased and _Tidy(true)'d newest first);
//   both member vectors resize(0) (0x40a580) and count 0;
//   type 0 (random): straight to the list box;
//   the name +0x262c = "" (through a string(const char*) temporary; the
//     original's branch for a null "" is dead);
//   _findfirst(P or the shared empty buffer) / _findnext / _findclose:
//     each found name, through string(const char*) and substr(0, npos)
//     temporaries into a string E, is inserted into V at its sorted place
//     (V's slot 3 (&E, 3, &index), index 0 for an empty V; insertAt
//     0x4148a0), E erased and freed;
//   a map folder: every entry of V (IndexCheck 0x428c80 before each read)
//     appended to +0x257c, and its name without the last 4 characters
//     (substr 0x4078a0) appended to +0x2598;
//   saved games (4): each entry opened (Open 0x4a5c80 (game folder +
//     "Save\Multi\" + entry, 5)); chunks 0 and 0x1a (GetChunk 0x4a60f0);
//     with both: the GUID at chunk 0x1a +0xc as text (UuidToStringA) into
//     a string G, G + ".mps" compared with the entry (compare 0x441690);
//     the text freed (RpcStringFreeA); when they match and the version at
//     chunk 0 +8 is in 150 .. g_versionNumber (signed): W gets the save
//     time (chunk 0 +0x1c, insertAt 0x428d10), +0x257c the entry and
//     +0x2598 strftime("%c", localtime(time)) (a 2 KB buffer, through a
//     string D); the chunks that were found released (ReleaseChunk
//     0x4a6310), Close 0x4a5f40;
//   the list box: Clear 0x41f1e0, AddItem 0x41f250 (name, 0) for each
//     shown name, ScrollTo 0x420d60 (0); SetCursor(0);
//   the locals destroyed: ~W 0x4992f0, ~M 0x4a5b50, ~V 0x44c980, ~P.
// The temporaries' allocator bytes are unwritten frame bytes of the
// original; ours 0. Unwinding follows the EH map 0x6786b0 (handler
// 0x63db1e, 42 states): the four locals (states 0..3) and every string
// temporary, ~string while it is used, _Tidy_free while it is built or
// erased (t1: the temporaries were not unwound before; the in-process
// test's throwing cases found it).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menus_layout.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <excpt.h>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/host_crt_files.cpp
std::int32_t __cdecl HostCrt_FindClose(std::intptr_t handle);
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
String* __fastcall String_Default(String* self, void*, const std::uint8_t* allocator);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
// msvc6/string_search.cpp
std::int32_t __fastcall String_CompareString(const String* self, void*, const String* other);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
VectorBase* __fastcall VectorConstructor_4993f0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall VectorConstructor_499580(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
std::uint32_t __fastcall VectorDestructor_4992f0(VectorBase* self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_44c980(VectorBase* self, void*);
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
// fileformats/map_file_io.cpp
game::fileformats::CMapFile* __fastcall CMapFile_Construct(game::fileformats::CMapFile* self, void*,
                                                           std::uint32_t rethrow);
void __fastcall CMapFile_Close(game::fileformats::CMapFile* self, void*);
void __fastcall CMapFile_Destruct(game::fileformats::CMapFile* self, void*);
void __fastcall CMapFile_Open(game::fileformats::CMapFile* self, void*, const msvc6::String* path, std::uint32_t mode);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_SetCursor(menus::CDrawThread* self, void*, std::uint32_t cursor);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CTextView_ScrollTo(std::uintptr_t self, void*, std::uint32_t line);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CListBox_Clear(std::uintptr_t self, void*);
// ui/ui_list_items.cpp
std::uint32_t __fastcall CListBox_AddItem(std::uintptr_t self, void*, std::uintptr_t item, std::uint32_t scrollTo);
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, void*, std::int32_t index);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kStringDefault = 0x00407880;   // std::string::string(const allocator&)
constexpr std::uintptr_t kStringFromText = 0x00407a50;  // string(const char*, const allocator&)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;    // string(const string&, pos, n, const allocator&)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // std::string::assign(const string&, pos, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;     // std::string::erase(pos, n)
constexpr std::uintptr_t kStringTidy = 0x00402170;      // std::string::_Tidy(built)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;   // std::string::~string
constexpr std::uintptr_t kConcatCstr = 0x00401c70;      // operator+(const string&, const char*) (fastcall)
constexpr std::uintptr_t kConcatString = 0x004077f0;    // operator+(const string&, const string&) (fastcall)
constexpr std::uintptr_t kCompareString = 0x00441690;   // std::string::compare(const string&)
constexpr std::uintptr_t kSortedConstruct = 0x004993f0;  // WCValSortedVector<String> base (capacity, grow)
constexpr std::uintptr_t kSortedDestroy = 0x0044c980;    // ~WCValSortedVector<String>
constexpr std::uintptr_t kLongConstruct = 0x00499580;    // WCOrderedVectorBase<long> (capacity, grow)
constexpr std::uintptr_t kLongDestroy = 0x004992f0;      // ~WCValOrderedVector<long>
constexpr std::uintptr_t kLongInsertAt = 0x00428d10;     // insertAt(index, const long*)
constexpr std::uintptr_t kStringsResize = 0x0040a580;    // WCValVector<String>::resize
constexpr std::uintptr_t kStringsInsertAt = 0x004148a0;  // WCValOrderedVector<String>::insertAt(index, const String*)
constexpr std::uintptr_t kIndexCheck = 0x00428c80;       // WCValOrderedVector<String>::IndexCheck
constexpr std::uintptr_t kMapConstruct = 0x004a5a70;     // Dirk::CMapFile::CMapFile
constexpr std::uintptr_t kMapDestroy = 0x004a5b50;       // Dirk::CMapFile::~CMapFile
constexpr std::uintptr_t kMapOpen = 0x004a5c80;          // Dirk::CMapFile::Open
constexpr std::uintptr_t kMapGetChunk = 0x004a60f0;      // Dirk::CMapFile::GetChunk
constexpr std::uintptr_t kMapReleaseChunk = 0x004a6310;  // Dirk::CMapFile::ReleaseChunk
constexpr std::uintptr_t kMapClose = 0x004a5f40;         // Dirk::CMapFile::Close
constexpr std::uintptr_t kSetCursor = 0x00497d20;        // Menus::CDrawThread::SetCursor
constexpr std::uintptr_t kListClear = 0x0041f1e0;        // CListBox::Clear
constexpr std::uintptr_t kListAddItem = 0x0041f250;      // CListBox::AddItem(const String*, 0)
constexpr std::uintptr_t kListScrollTo = 0x00420d60;     // CTextView::ScrollTo
S3RE_CODE_CONSTANT std::uintptr_t kFindFirst = S3RE_CODE(0x006210de, HostCrt_FindFirst);        // _findfirst
S3RE_CODE_CONSTANT std::uintptr_t kFindNext = S3RE_CODE(0x006211ab, HostCrt_FindNext);         // _findnext
constexpr std::uintptr_t kFindClose = 0x00621273;        // _findclose
S3RE_CODE_CONSTANT std::uintptr_t kLocaltime = S3RE_CODE(0x0061f547, HostCrt_Localtime);        // localtime
S3RE_CODE_CONSTANT std::uintptr_t kStrftime = S3RE_CODE(0x0062082c, Crt_strftime);         // strftime

constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kMapList = 0x4d8;
constexpr std::size_t kFileNames = 0x257c;
constexpr std::size_t kShownNames = 0x2598;
constexpr std::size_t kVectorData = 0x8;
constexpr std::size_t kVectorCount = 0x14;
constexpr std::size_t kMapType = 0x2618;
constexpr std::size_t kFolder = 0x261c;
constexpr std::size_t kSelectedName = 0x262c;

constexpr std::uint32_t kTypeRandom = 0;
constexpr std::uint32_t kTypeSavedMulti = 4;
constexpr std::uint32_t kBusyCursor = 6;
constexpr std::uint32_t kNormalCursor = 0;
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kFindPosition = 3;
constexpr std::uint32_t kOpenMode = 5;
constexpr std::uint32_t kChunkSaveMapName = 0;  // version +8, save time +0x1c
constexpr std::uint32_t kChunkSaveGuid = 0x1a;  // the game's GUID at +0xc
constexpr std::int32_t kMinSaveVersion = 150;
constexpr std::size_t kSaveVersion = 0x8;
constexpr std::size_t kSaveTime = 0x1c;
constexpr std::size_t kGuid = 0xc;
constexpr std::uint32_t kExtensionLength = 4;  // ".map"
constexpr std::uint32_t kDateBytes = 0x800;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::intptr_t kFindFailed = -1;

struct Vector7 {
    std::uint32_t words[7];  // a Watcom vector with its growth step (0x1c bytes)
};

struct FindData {  // _finddata_t
    std::uint32_t attrib;
    std::uint32_t timeCreate;
    std::uint32_t timeAccess;
    std::uint32_t timeWrite;
    std::uint32_t size;
    char name[260];
};
static_assert(sizeof(FindData) == 0x118);

struct Locals {
    String pattern;
    Vector7 found;  // V
    std::uint8_t mapFile[0x134];  // M (Dirk::CMapFile)
    Vector7 times;  // W
    FindData find;
    char date[kDateBytes];
};

String* Str(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<String*>(self + offset); }

String* Concat(String* result, const String* left, const char* right) {
    return S3RE_CALL(kConcatCstr, msvc6::String_ConcatChars)(result, left, right);
}
String* Concat(String* result, const String* left, const String* right) {
    return S3RE_CALL(kConcatString, msvc6::String_ConcatString)(result, left, right);
}

constexpr std::uintptr_t kStringTidyFree = 0x00401d20;  // std::string::_Tidy_free (the EH map's cleanup)

void Destroy(String* s) { CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s); }
void TidyFree(String* s) { CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s); }

// The original's EH states (map 0x6786b0, handler 0x63db1e) as nested
// unwinding: `undo` runs when `body` is left by an exception.
template <typename Body, typename Undo>
void UndoOnUnwind(Body body, Undo undo) {
    __try {
        body();
    } __finally {
        if (AbnormalTermination()) {
            undo();
        }
    }
}

// erase(0, npos) (_Tidy_free on unwinding), then _Tidy(true).
void EraseAndFree(String* s) {
    UndoOnUnwind([&] { CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0u, msvc6::detail::Npos()); },
                 [&] { TidyFree(s); });
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1u);
}

// A constructed temporary: destroyed (~string) when `use` throws, then
// erased and freed.
template <typename Use>
void UseThenFree(String* temporary, Use use) {
    UndoOnUnwind(use, [&] { Destroy(temporary); });
    EraseAndFree(temporary);
}

// target = text, through string(text) and substr(0, npos) temporaries (the
// original's inlined string(const char*) conversion); each temporary
// _Tidy_free'd on unwinding from its construction to the end.
void AssignText(String* target, const char* text) {
    const std::uint8_t allocator = 0;
    String whole;
    String part;
    CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &whole, text, &allocator);
    UndoOnUnwind(
        [&] {
            CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), &part, &whole, 0u, kAll, &allocator);
            UndoOnUnwind(
                [&] {
                    CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), target, &part, 0u,
                             msvc6::detail::Npos());
                    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &part, 1u);
                    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &whole, 1u);
                },
                [&] { TidyFree(&part); });
        },
        [&] { TidyFree(&whole); });
}

// A string default constructed and given `text` (_Tidy_free'd while that
// throws), then `use` (~string when it throws).
template <typename Use>
void WithTextString(String* s, const char* text, Use use) {
    const std::uint8_t allocator = 0;
    CallThis(S3RE_CALL(kStringDefault, msvc6::String_Default), s, &allocator);
    UndoOnUnwind(
        [&] {
            if (text != nullptr) {
                AssignText(s, text);
            }
        },
        [&] { TidyFree(s); });
    UndoOnUnwind(use, [&] { Destroy(s); });
}

// The element of a String vector at `i` (IndexCheck, then its data).
const String* StringAt(std::uintptr_t vector, std::uint32_t i) {
    const std::uint32_t index = CallThis(S3RE_CALL(kIndexCheck, WCValOrderedVector_String_IndexCheck), vector, i);
    return reinterpret_cast<const String*>(Field(vector, kVectorData) + index * sizeof(String));
}

void Append(std::uintptr_t self, std::size_t vector, const String* s) {
    CallThis(S3RE_CALL(kStringsInsertAt, watcom::StringVector_InsertAt), self + vector,
             Field(self, vector + kVectorCount), s);
}

// EH states 4..9 (a map folder) and 10..13 (saved games).
void BuildPattern(std::uintptr_t self, String* pattern) {
    String a;
    String b;
    String c;
    if (Field(self, kMapType) != kTypeSavedMulti) {
        Concat(&a, &g_gameFolder.get(), texts::kMapFolder.c_str());
        UseThenFree(&a, [&] {
            Concat(&b, &a, Str(self, kFolder));
            UseThenFree(&b, [&] {
                Concat(&c, &b, texts::kMapFilePattern.c_str());
                UseThenFree(&c, [&] {
                    CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), pattern, &c, 0u,
                             msvc6::detail::Npos());
                });
            });
        });
    } else {
        Concat(&a, &g_gameFolder.get(), Str(self, kFolder));
        UseThenFree(&a, [&] {
            Concat(&b, &a, texts::kSaveFilePattern.c_str());
            UseThenFree(&b, [&] {
                CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), pattern, &b, 0u, msvc6::detail::Npos());
            });
        });
    }
}

// EH states 15..19 (the first file) and 20..24 (the others).
void AddFound(Locals& l, const char* name) {
    String entry;
    WithTextString(&entry, name, [&] {
        std::uint32_t index = 0;
        if (l.found.words[5] != 0) {
            const std::uint32_t* vtable = reinterpret_cast<const std::uint32_t*>(l.found.words[0]);
            CallThis(vtable[kFindSlot], &l.found, &entry, kFindPosition, &index);
        }
        CallThis(S3RE_CALL(kStringsInsertAt, watcom::StringVector_InsertAt), &l.found, index, &entry);
    });
    EraseAndFree(&entry);
}

void FindFiles(Locals& l) {
    const char* pattern = l.pattern.ptr != nullptr ? l.pattern.ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
    const std::intptr_t handle = static_cast<std::int32_t>(CallCdecl(kFindFirst, pattern, &l.find));
    if (handle == kFindFailed) {
        return;
    }
    do {
        AddFound(l, l.find.name);
    } while (CallCdecl(kFindNext, handle, &l.find) == 0);
    CallCdecl(S3RE_CALL(kFindClose, msvc6::HostCrt_FindClose), handle);
}

// EH states 25..26.
void AddMaps(std::uintptr_t self, Locals& l) {
    const std::uintptr_t found = reinterpret_cast<std::uintptr_t>(&l.found);
    for (std::uint32_t i = 0; i < l.found.words[5]; ++i) {
        Append(self, kFileNames, StringAt(found, i));
        const std::uint32_t length = StringAt(found, i)->len;
        const std::uint8_t allocator = 0;
        String shown;
        CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), &shown, StringAt(found, i), 0u,
                 length - kExtensionLength, &allocator);
        UseThenFree(&shown, [&] { Append(self, kShownNames, &shown); });
    }
}

// The saved game's GUID text + ".mps" equals the file name (EH states
// 31..37).
bool NamedAfterItsGame(std::uintptr_t found, std::uint32_t i, std::uint32_t guidChunk) {
    char* text = nullptr;
    g_importUuidToStringA.get()(reinterpret_cast<const void*>(guidChunk + kGuid), &text);
    bool same = false;
    String guid;
    String file;
    WithTextString(&guid, text, [&] {
        Concat(&file, &guid, texts::kMultiplayerSaveExtension.c_str());
        UseThenFree(&file, [&] {
            same = CallThis(S3RE_CALL(kCompareString, msvc6::String_CompareString), StringAt(found, i), &file) == 0;
        });
    });
    EraseAndFree(&guid);
    g_importRpcStringFreeA.get()(&text);
    return same;
}

// EH states 38..41.
void AddSave(std::uintptr_t self, Locals& l, std::uint32_t i, std::uint32_t mapName) {
    const std::uint32_t time = mapName + kSaveTime;
    const std::uint32_t tm = CallCdecl(kLocaltime, time);
    CallCdecl(kStrftime, l.date, kDateBytes, texts::kDateFormat.c_str(), tm);
    CallThis(S3RE_CALL(kLongInsertAt, watcom::WordVectorInsertAt), &l.times, l.times.words[5], time);
    Append(self, kFileNames, StringAt(reinterpret_cast<std::uintptr_t>(&l.found), i));
    String shown;
    WithTextString(&shown, l.date, [&] { Append(self, kShownNames, &shown); });
    Destroy(&shown);
}

// EH states 27..30 around the open.
void AddSaves(std::uintptr_t self, Locals& l) {
    const std::uintptr_t found = reinterpret_cast<std::uintptr_t>(&l.found);
    for (std::uint32_t i = 0; i < l.found.words[5]; ++i) {
        const String* entry = StringAt(found, i);
        String a;
        String b;
        Concat(&a, &g_gameFolder.get(), texts::kSaveMultiPath.c_str());
        UseThenFree(&a, [&] {
            Concat(&b, &a, entry);
            UseThenFree(&b, [&] { CallThis(S3RE_CALL(kMapOpen, CMapFile_Open), l.mapFile, &b, kOpenMode); });
        });
        const std::uint32_t mapName =
            CallThis(S3RE_CALL(kMapGetChunk, CMapFile_GetChunk), l.mapFile, kChunkSaveMapName, 0u);
        const std::uint32_t guid = CallThis(S3RE_CALL(kMapGetChunk, CMapFile_GetChunk), l.mapFile, kChunkSaveGuid, 0u);
        if (mapName != 0) {
            if (guid != 0) {
                if (NamedAfterItsGame(found, i, guid)) {
                    const std::int32_t version = *reinterpret_cast<const std::int32_t*>(mapName + kSaveVersion);
                    if (version >= kMinSaveVersion && version <= g_versionNumber.get()) {
                        AddSave(self, l, i, mapName);
                    }
                }
            }
            CallThis(S3RE_CALL(kMapReleaseChunk, CMapFile_ReleaseChunk), l.mapFile, kChunkSaveMapName, 0u);
        }
        if (guid != 0) {
            CallThis(S3RE_CALL(kMapReleaseChunk, CMapFile_ReleaseChunk), l.mapFile, kChunkSaveGuid, 0u);
        }
        CallThis(S3RE_CALL(kMapClose, CMapFile_Close), l.mapFile);
    }
}

void FillListBox(std::uintptr_t self) {
    const std::uintptr_t list = self + kMapList;
    CallThis(S3RE_CALL(kListClear, CListBox_Clear), list);
    for (std::uint32_t i = 0; i < Field(self, kShownNames + kVectorCount); ++i) {
        CallThis(S3RE_CALL(kListAddItem, CListBox_AddItem), list, StringAt(self + kShownNames, i), 0u);
    }
    CallThis(S3RE_CALL(kListScrollTo, CTextView_ScrollTo), list, 0u);
}

void Body(std::uintptr_t self, Locals& l) {
    CallThis(S3RE_CALL(kSetCursor, MenuDrawThread_SetCursor), Field(self, kDrawThread), kBusyCursor);
    BuildPattern(self, &l.pattern);
    CallThis(S3RE_CALL(kStringsResize, watcom::StringVector_Resize), self + kFileNames, 0u);
    Field(self, kFileNames + kVectorCount) = 0;
    CallThis(S3RE_CALL(kStringsResize, watcom::StringVector_Resize), self + kShownNames, 0u);
    Field(self, kShownNames + kVectorCount) = 0;
    if (Field(self, kMapType) != kTypeRandom) {
        const std::uint8_t allocator = 0;
        String empty;
        CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &empty, texts::kEmpty.c_str(), &allocator);
        UndoOnUnwind(
            [&] {
                CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), Str(self, kSelectedName), &empty, 0u,
                         msvc6::detail::Npos());
            },
            [&] { TidyFree(&empty); });  // EH state 14
        CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &empty, 1u);
        FindFiles(l);
        if (Field(self, kMapType) != kTypeSavedMulti) {
            AddMaps(self, l);
        } else {
            AddSaves(self, l);
        }
    }
    FillListBox(self);
    CallThis(S3RE_CALL(kSetCursor, MenuDrawThread_SetCursor), Field(self, kDrawThread), kNormalCursor);
}

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_FillMapList(std::uintptr_t self, void* edx);
using FillMapListFn = decltype(&CMapSelectDialog_FillMapList);

S3RE_HOOK(0x004821a0, CMapSelectDialog_FillMapList, FillMapListFn, Original_CMapSelectDialog_FillMapList,
          CMapSelectDialog_FillMapList);

// Purpose: Fills the map selection dialog's list with the maps of the
// chosen folder (or the saved multiplayer games, shown by their save date).
std::uint32_t __fastcall CMapSelectDialog_FillMapList(std::uintptr_t self, void*) {
    static_assert(offsetof(Locals, found) == sizeof(String));
    Locals l;
    std::uint32_t result = 0;
    int constructed = 0;  // the EH state + 1
    __try {
        const std::uint8_t allocator = 0;
        CallThis(S3RE_CALL(kStringDefault, msvc6::String_Default), &l.pattern, &allocator);
        constructed = 1;
        CallThis(S3RE_CALL(kSortedConstruct, watcom::VectorConstructor_4993f0), &l.found, kVectorCapacity, kVectorGrow);
        l.found.words[0] = vtables::kWCValSortedVector_String;
        constructed = 2;
        CallThis(S3RE_CALL(kMapConstruct, CMapFile_Construct), l.mapFile, 0u);
        constructed = 3;
        CallThis(S3RE_CALL(kLongConstruct, watcom::VectorConstructor_499580), &l.times, kVectorCapacity, kVectorGrow);
        l.times.words[0] = vtables::kWCValOrderedVector_long;
        constructed = 4;
        Body(self, l);
        constructed = 3;
        CallThis(S3RE_CALL(kLongDestroy, watcom::VectorDestructor_4992f0), &l.times);
        constructed = 2;
        CallThis(S3RE_CALL(kMapDestroy, CMapFile_Destruct), l.mapFile);
        constructed = 1;
        CallThis(S3RE_CALL(kSortedDestroy, watcom::StringVectorDestructor_44c980), &l.found);
        constructed = 0;
        result = CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &l.pattern);
    } __finally {
        if (_abnormal_termination()) {
            if (constructed >= 4) {
                CallThis(S3RE_CALL(kLongDestroy, watcom::VectorDestructor_4992f0), &l.times);
            }
            if (constructed >= 3) {
                CallThis(S3RE_CALL(kMapDestroy, CMapFile_Destruct), l.mapFile);
            }
            if (constructed >= 2) {
                CallThis(S3RE_CALL(kSortedDestroy, watcom::StringVectorDestructor_44c980), &l.found);
            }
            if (constructed >= 1) {
                CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &l.pattern);
            }
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene (its two name vectors empty WCValOrderedVector<String>s, the
// folder and the selected name random strings, map types 0, 4 and others).
// The string code and the Watcom vectors run (on the fake heap); recording
// stubs: SetCursor, the map file (GetChunk gives the scene chunks or null;
// their versions around 150 and g_versionNumber), _findfirst / _findnext /
// _findclose (up to a few names "gN.map" / "gN.mps", in random order),
// localtime, strftime (a fixed text), the list box (strings by contents),
// and UuidToStringA ("gN") / RpcStringFreeA in the import table. Some cases
// make an allocation fail or the n-th stub throw. Compared: EAX, the scene,
// the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::uint32_t kAccessViolation = 0xc0000005;
constexpr std::size_t kTestThis = 0x100;
constexpr std::size_t kTestNameChunk = 0x2800;
constexpr std::size_t kTestGuidChunk = 0x2a00;
constexpr std::size_t kTestTime = 0x2b00;
constexpr std::size_t kTestFolderText = 0x2c00;
constexpr std::size_t kTestSelectedText = 0x2c80;
constexpr std::uint32_t kTestHandle = 0x55;
constexpr std::uint32_t kTestUuidToString = 0x0c0de001u;  // log ids of the import stubs
constexpr std::uint32_t kTestRpcStringFree = 0x0c0de002u;

char g_testGuidTexts[4][8] = {"g0", "g1", "g2", "g3"};
std::uint32_t g_testMapType = 0;

void WriteFound(std::uint32_t findData) {
    char name[16];
    std::snprintf(name, sizeof(name), "g%u.%s", scene::Current().rng.Below(4),
                  g_testMapType == kTypeSavedMulti ? "mps" : "map");
    std::memcpy(reinterpret_cast<FindData*>(static_cast<std::uintptr_t>(findData))->name, name,
                std::strlen(name) + 1);
}

std::uint32_t __stdcall UuidToStringStub(const void* uuid, char** text) {
    scene::Log({kTestUuidToString, scene::Norm(scene::Address(uuid)), scene::Norm(scene::Address(text))});
    test::Rng& rng = scene::Current().rng;
    *text = rng.Chance(1, 8) ? nullptr : g_testGuidTexts[rng.Below(4)];
    return 0;
}

std::uint32_t __stdcall RpcStringFreeStub(char** text) {
    scene::Log({kTestRpcStringFree, scene::Norm(scene::Address(text)), scene::Address(*text)});
    *text = nullptr;
    return 0;
}

void EmptyStringVector(std::size_t offset) {
    scene::Put32(offset, vtables::kWCValOrderedVector_String);
    for (std::size_t k = 4; k < sizeof(Vector7); k += 4) {
        scene::Put32(offset + k, 0);
    }
    scene::Put32(offset + 0x18, kVectorGrow);
}

void Compare(test::Context& ctx, FillMapListFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kSetCursor, 1>()
        .This<kMapConstruct, 1>()
        .This<kMapDestroy, 0>()
        .This<kMapOpen, 2>()
        .This<kMapGetChunk, 2>()
        .This<kMapReleaseChunk, 2>()
        .This<kMapClose, 0>()
        .Cdecl<kFindFirst, 2>()
        .Cdecl<kFindNext, 2>()
        .Cdecl<kFindClose, 1>()
        .Cdecl<kLocaltime, 1>()
        .Cdecl<kStrftime, 4>()
        .This<kListClear, 0>()
        .This<kListAddItem, 2>()
        .This<kListScrollTo, 1>();
    const auto uuid = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&UuidToStringStub));
    const auto rpcFree = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&RpcStringFreeStub));
    test::PatchBytes(g_importUuidToStringA.address(), &uuid, 4);
    test::PatchBytes(g_importRpcStringFreeA.address(), &rpcFree, 4);
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kMapOpen), 1u},
                            {static_cast<std::uint32_t>(kListAddItem), 1u}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kFindFirst), 2u},
                            {static_cast<std::uint32_t>(kFindNext), 2u},
                            {static_cast<std::uint32_t>(kStrftime), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        switch (id) {
        case kMapGetChunk:
            if (rng.Chance(1, 6)) {
                *eax = 0;
            } else {
                *eax = scene::SceneAt(args[0] == kChunkSaveGuid ? kTestGuidChunk : kTestNameChunk);
            }
            break;
        case kFindFirst:
            if (rng.Chance(1, 6)) {
                *eax = static_cast<std::uint32_t>(kFindFailed);
            } else {
                WriteFound(args[1]);
                *eax = kTestHandle;
            }
            break;
        case kFindNext:
            if (rng.Chance(1, 3)) {
                *eax = static_cast<std::uint32_t>(kFindFailed);
            } else {
                WriteFound(args[1]);
                *eax = 0;
            }
            break;
        case kLocaltime:
            *eax = scene::SceneAt(kTestTime);
            break;
        case kStrftime:
            std::memcpy(reinterpret_cast<char*>(static_cast<std::uintptr_t>(args[0])), "08.12.26 10:00", 15);
            *eax = 14;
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
        fill.Fill(scene::Current().scene, scene::kSceneBytes);
        EmptyStringVector(kTestThis + kFileNames);
        EmptyStringVector(kTestThis + kShownNames);
        const std::uint32_t types[] = {kTypeRandom, kTypeSavedMulti, kTypeSavedMulti, 1, 2};
        g_testMapType = types[fill.Below(5)];
        scene::Put32(kTestThis + kMapType, g_testMapType);
        scene::PutRandomString(fill, kTestThis + kFolder, kTestFolderText);
        scene::PutRandomString(fill, kTestThis + kSelectedName, kTestSelectedText);
        const std::int32_t versions[] = {kMinSaveVersion - 1, kMinSaveVersion, g_versionNumber.get(),
                                         g_versionNumber.get() + 1};
        scene::Put32(kTestNameChunk + kSaveVersion, static_cast<std::uint32_t>(versions[fill.Below(4)]));
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kTestThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(20)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(40)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt,
                                             [&] { return Original_CMapSelectDialog_FillMapList(self, nullptr); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            continue;  // a failed fake allocation inside the MSVC 6 string code
        }
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "FillMapList", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    test::UnpatchBytes(g_importRpcStringFreeA.address());
    test::UnpatchBytes(g_importUuidToStringA.address());
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: an extra logged step after the original work.
std::uint32_t __fastcall WrongFillMapList(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CMapSelectDialog_FillMapList(self, edx);
    scene::Log({0xbadu});
    return result;
}

}  // namespace

S3RE_TEST(MapSelectFillList_MatchOriginal) {
    Compare(ctx, &CMapSelectDialog_FillMapList, 800);
}

S3RE_TEST(MapSelectFillList_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongFillMapList, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
