// Menus::priv::CGameSetupDialog::OnChooseMap (0x004878b0;
// Dirk\netdialogs.cpp, b3-part9). thiscall (sender) ret 4: the functor of
// the map image button. EAX: UpdateControls'.
//
//   ReadControls 0x488ac0; a CMapSelectDialog (operator new 0x26bc;
//     constructor 0x47fea0 (+0xc8, the drawing thread +0xc0, +0x31b7 == 0,
//     1); operator delete when it throws, EH state 0); no dialog:
//     ThrowOutOfMemory("lpDialog", netdialogs.cpp, 3006);
//   SetCurrentMap 0x481ae0 (folder +0x3220, name +0x3230, the map file
//     +0x31b0); RunModalDialog 0x496cd0 on the drawing thread;
//   result 2 (OK): GetSelectedMap 0x481e90 (+0x3220, +0x3230, +0x31b4,
//     &+0x31b0);
//     - the folder equals "Save\Multi" (g_mapDirSavedMulti, the inlined
//       compare): OnOk 0x488300 (this's element);
//     - else: the player count +0x31c0 = chunk 1's +0xc (GetChunk 0x4a60f0
//       / ReleaseChunk 0x4a6310 on the map file); +0x31e1 = some of the
//       chunk 2 players (0x2d apart from +8) is an Amazon (3); the team
//       setup dictionary +0x3254 cleared (WCSkipNonTempBase::clear
//       0x60bd80); each chunk 3 (index 0, 1, ... until none) gives a pair
//       {index, its name (the text at +8)} inserted (base_insert 0x60bbe0;
//       the strings through the inlined string(const char*) and
//       substr_default 0x408cc0, their allocator bytes the chunk pointer's
//       low byte as in the original); +0x31b5 = +0x31b6 = +0x31b4 != 0;
//       +0x31b8 = 0 with team setups (+0x32c8), else 1; +0x31bc = 1 when
//       +0x31b8 is 1 and (+0x31b7 or not byte +0x15c of +0xc4's object),
//       else 0; ApplyTeamSetup 0x48a150;
//   otherwise: GetSelectedMap the same; when the sender is this's
//     element: PostCommand 0x416140 (1, 0) on it;
//   the map name text +0x2ec: SetText 0x41c810 of a copy of +0x3230 (by
//     value; its allocator byte is the low byte of its stack address in
//     the original, ours 0); the dialog deleted (its element's slot 0
//     with 1); UpdateControls 0x488dc0.
// The constructor's bool argument (+0x31b7 == 0) is pushed as the whole ECX
// in the original, its upper bytes whatever ReadControls left there; ours
// pushes 0 or 1. The constructor reads only the low byte (0x47fea0, ours
// map_select_dialog_construct.cpp), so the tests compare that byte only.
// Unwinding (funcinfo 0x679050, 8 states): the dialog's memory freed when
// its constructor throws (state 0); the strings of the chunk 3 loop (states
// 1..7) as the original's unwind map does (UnwindTeamSetup). The inlined
// erase of the name (state 7) is msvc6::detail::Erase (same effect).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/map_select_dialog_construct.cpp
std::uintptr_t __fastcall CMapSelectDialog_Construct(std::uintptr_t self, void*, std::uintptr_t graphics,
                                                     std::uint32_t owner, std::uint32_t showSavedTab,
                                                     std::uint32_t mostDerived);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstrDefault(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*, std::uint32_t key);
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
// framework/string_members.cpp
void __fastcall DestroyStringMember04_499470(void* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/game_setup_apply_teams.cpp
std::uint32_t __fastcall CGameSetupDialog_ApplyTeamSetup(std::uintptr_t self, void*);
// ui/game_setup_ok.cpp
std::uint32_t __fastcall CGameSetupDialog_OnOk(std::uintptr_t self, void*, std::uint32_t);
// ui/game_setup_read_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void*);
// ui/game_setup_update_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void*);
// ui/map_select_result.cpp
std::uint32_t __fastcall MapSelectDialog_GetSelectedMap(std::uintptr_t self, void*, msvc6::String* directory,
                                                        msvc6::String* name, std::uint8_t* isType1,
                                                        std::uintptr_t* map);
// ui/map_select_set_current.cpp
std::uint32_t __fastcall CMapSelectDialog_SetCurrentMap(std::uintptr_t self, void*, const msvc6::String* directory,
                                                        const msvc6::String* name, std::uintptr_t map);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_RunModalDialog(menus::CDrawThread* self, void*, std::uint32_t dialog);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kReadControls = 0x00488ac0;    // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kOnOk = 0x00488300;            // CGameSetupDialog::OnOk(sender)
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;  // CGameSetupDialog::UpdateControls
constexpr std::uintptr_t kApplyTeamSetup = 0x0048a150;  // CGameSetupDialog::ApplyTeamSetup
constexpr std::uintptr_t kMapSelectConstruct = 0x0047fea0;  // CMapSelectDialog::CMapSelectDialog
constexpr std::uintptr_t kSetCurrentMap = 0x00481ae0;       // CMapSelectDialog::SetCurrentMap
constexpr std::uintptr_t kGetSelectedMap = 0x00481e90;      // CMapSelectDialog::GetSelectedMap
constexpr std::uintptr_t kRunModalDialog = 0x00496cd0;      // Menus::CDrawThread::RunModalDialog
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kMapGetChunk = 0x004a60f0;         // Dirk::CMapFile::GetChunk
constexpr std::uintptr_t kMapReleaseChunk = 0x004a6310;     // Dirk::CMapFile::ReleaseChunk
constexpr std::uintptr_t kDictClear = 0x0060bd80;           // WCSkipNonTempBase::clear
constexpr std::uintptr_t kDictInsert = 0x0060bbe0;          // WCSkipNonTempBase::base_insert(pair*)
constexpr std::uintptr_t kStringTidy = 0x00402170;          // std::string::_Tidy(built)
constexpr std::uintptr_t kAssignChars = 0x004021c0;         // std::string::assign(const char*, n)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;        // std::string::assign(const string&, pos, n)
constexpr std::uintptr_t kSubstrDefault = 0x00408cc0;       // string(const string&, pos, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;         // std::string::erase(pos, n)
constexpr std::uintptr_t kStringTidyBuilt = 0x00401d20;     // std::string::_Tidy(true), no argument (unwind)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;       // std::string::~string
constexpr std::uintptr_t kTeamSetupPairDestroy = 0x00499470;  // the {index, name} pair's destructor
constexpr std::uintptr_t kPostCommand = 0x00416140;         // CScreenElement::PostCommand
constexpr std::uintptr_t kStaticSetText = 0x0041c810;       // CStaticText::SetText (string by value)

constexpr std::size_t kGraphics = 0xc4;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kParent = 0xc8;
constexpr std::size_t kMapNameText = 0x2ec;
constexpr std::size_t kMapFile = 0x31b0;
constexpr std::size_t kSelectedFlag = 0x31b4;
constexpr std::size_t kFlag31b5 = 0x31b5;
constexpr std::size_t kFlag31b6 = 0x31b6;
constexpr std::size_t kMultiplayer = 0x31b7;  // the constructor gets its negation
constexpr std::size_t kTeamMode = 0x31b8;
constexpr std::size_t kTeamFlag = 0x31bc;
constexpr std::size_t kPlayerCount = 0x31c0;
constexpr std::size_t kHasAmazons = 0x31e1;
constexpr std::size_t kFolder = 0x3220;
constexpr std::size_t kName = 0x3230;
constexpr std::size_t kTeamSetups = 0x3254;
constexpr std::size_t kTeamSetupCount = 0x32c8;
constexpr std::size_t kGraphicsFlag15c = 0x15c;

constexpr std::uint32_t kMapSelectBytes = 0x26bc;
constexpr std::int32_t kOutOfMemoryLine = 3006;
constexpr std::uint32_t kResultOk = 2;
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkPlayers = 2;
constexpr std::uint32_t kChunkTeamSetup = 3;
constexpr std::size_t kMapInfoPlayers = 0xc;
constexpr std::size_t kPlayerRace = 0x8;
constexpr std::size_t kPlayerBytes = 0x2d;
constexpr std::uint32_t kRaceAmazons = 3;
constexpr std::size_t kTeamSetupName = 0x8;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kCommandCancel = 1;

struct TeamSetupPair {
    std::uint32_t index;
    String name;
};

String* Str(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<String*>(self + offset); }
std::uint32_t MapFile(std::uintptr_t self) { return Field(self, kMapFile); }

// This dialog's CScreenElement (0 for a null this, as the original checks).
std::uintptr_t Element(std::uintptr_t self) { return self == 0 ? 0 : ElementAt(self + 4); }

// The inlined compare of the folder with "Save\Multi".
bool IsSavedMultiFolder(std::uintptr_t self) {
    const String* folder = Str(self, kFolder);
    const String& saved = g_mapDirSavedMulti.get();
    const char* savedText = saved.ptr != nullptr ? saved.ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
    const std::uint32_t n = folder->len < saved.len ? folder->len : saved.len;
    if (n != 0 && std::memcmp(folder->ptr, savedText, n) != 0) {
        return false;
    }
    return folder->len == saved.len;
}

void ReadPlayers(std::uintptr_t self) {
    const std::uint32_t info = CallThis(S3RE_CALL(kMapGetChunk, CMapFile_GetChunk), MapFile(self), kChunkMapInfo, 0u);
    Field(self, kPlayerCount) = *reinterpret_cast<const std::uint32_t*>(info + kMapInfoPlayers);
    CallThis(S3RE_CALL(kMapReleaseChunk, CMapFile_ReleaseChunk), MapFile(self), kChunkMapInfo, 0u);
    Byte(self, kHasAmazons) = 0;
    const std::uint32_t players =
        CallThis(S3RE_CALL(kMapGetChunk, CMapFile_GetChunk), MapFile(self), kChunkPlayers, 0u);
    if (players == 0) {
        return;
    }
    std::int32_t count = Int(self, kPlayerCount);
    if (count > 0) {
        std::uintptr_t race = players + kPlayerRace;
        do {
            if (*reinterpret_cast<const std::uint32_t*>(race) == kRaceAmazons) {
                Byte(self, kHasAmazons) = 1;
            }
            race += kPlayerBytes;
        } while (--count != 0);
    }
    CallThis(S3RE_CALL(kMapReleaseChunk, CMapFile_ReleaseChunk), MapFile(self), kChunkPlayers, 0u);
}

// An empty string with the given allocator byte (_Tidy(false)).
void StartEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 0u);
}

// The unwind actions of the chunk 3 loop's locals (funcinfo 0x679050,
// states 1..7; state 0 is the map select dialog's memory, below).
struct TeamSetupLocals {
    String name;        // esp+0x18 (ebp-0x50)
    String part;        // esp+0x28 (ebp-0x40)
    String whole;       // esp+0x38 (ebp-0x30)
    TeamSetupPair pair; // esp+0x48 (ebp-0x20); its name: the pointer at esp+0x14 (state 6)
};

void UnwindTeamSetup(TeamSetupLocals& locals, int state) {
    while (state >= 1) {
        switch (state) {
        case 7:  // 0x63e69b
            CallThis(S3RE_CALL(kStringTidyBuilt, msvc6::String_TidyFree), &locals.name);
            state = -1;
            break;
        case 6:  // 0x63e693
            CallThis(S3RE_CALL(kStringTidyBuilt, msvc6::String_TidyFree), &locals.pair.name);
            state = 4;
            break;
        case 5:  // 0x63e68b
            CallThis(S3RE_CALL(kTeamSetupPairDestroy, DestroyStringMember04_499470), &locals.pair);
            state = 4;
            break;
        case 4:  // 0x63e683
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &locals.name);
            state = -1;
            break;
        case 3:  // 0x63e67b
            CallThis(S3RE_CALL(kStringTidyBuilt, msvc6::String_TidyFree), &locals.part);
            state = 2;
            break;
        case 2:  // 0x63e673
            CallThis(S3RE_CALL(kStringTidyBuilt, msvc6::String_TidyFree), &locals.whole);
            state = 1;
            break;
        default:  // 1: 0x63e66b
            CallThis(S3RE_CALL(kStringTidyBuilt, msvc6::String_TidyFree), &locals.name);
            state = -1;
            break;
        }
    }
}

// One team setup chunk into the dictionary (0x487a8b), with the original's
// EH states: an exception (e.g. from base_insert) frees the strings built
// so far exactly as its unwind map does.
void AddTeamSetup(std::uintptr_t self, std::uint32_t chunk, std::uint32_t index) {
    const char* text = reinterpret_cast<const char*>(chunk + kTeamSetupName);
    const std::uint8_t allocator = static_cast<std::uint8_t>(chunk);
    TeamSetupLocals locals;
    volatile int state = -1;
    __try {
        StartEmpty(&locals.name, allocator);
        state = 1;
        if (text != nullptr) {
            StartEmpty(&locals.whole, allocator);
            CallThis(S3RE_CALL(kAssignChars, msvc6::String_AssignChars), &locals.whole, text,
                     msvc6::detail::Length(text));
            state = 2;
            StartEmpty(&locals.part, allocator);
            CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &locals.part, &locals.whole, 0u, kAll);
            state = 3;
            CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &locals.name, &locals.part, 0u,
                     msvc6::detail::Npos());
            CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &locals.part, 1u);
            CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &locals.whole, 1u);
        }
        state = 4;
        locals.pair.index = index;
        CallThis(S3RE_CALL(kSubstrDefault, msvc6::String_FromSubstrDefault), &locals.pair.name, &locals.name, 0u, kAll);
        state = 5;
        CallThis(S3RE_CALL(kDictInsert, watcom::WCSkipNonTempBase_BaseInsert), self + kTeamSetups, &locals.pair);
        state = 6;
        CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &locals.pair.name, 0u, msvc6::detail::Npos());
        CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &locals.pair.name, 1u);
        state = 7;
        msvc6::detail::Erase(&locals.name, 0, msvc6::detail::Npos());
        state = -1;
        CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &locals.name, 1u);
    } __finally {
        if (AbnormalTermination()) {
            UnwindTeamSetup(locals, state);
        }
    }
}

void ReadTeamSetups(std::uintptr_t self) {
    CallThis(S3RE_CALL(kDictClear, watcom::WCSkipNonTempBase_Clear), self + kTeamSetups);
    std::uint32_t index = 0;
    std::uint32_t chunk;
    do {
        chunk = CallThis(S3RE_CALL(kMapGetChunk, CMapFile_GetChunk), MapFile(self), kChunkTeamSetup, index);
        if (chunk != 0) {
            AddTeamSetup(self, chunk, index);
            CallThis(S3RE_CALL(kMapReleaseChunk, CMapFile_ReleaseChunk), MapFile(self), kChunkTeamSetup, index);
        }
        ++index;
    } while (chunk != 0);
}

void ApplyChosenMap(std::uintptr_t self) {
    ReadPlayers(self);
    ReadTeamSetups(self);
    const std::uint8_t selected = Byte(self, kSelectedFlag) != 0 ? 1 : 0;
    Byte(self, kFlag31b6) = selected;
    Byte(self, kFlag31b5) = selected;
    Field(self, kTeamMode) = Field(self, kTeamSetupCount) != 0 ? 0 : 1;
    Field(self, kTeamFlag) = 0;
    const bool eligible = Byte(self, kMultiplayer) != 0 || Byte(Field(self, kGraphics), kGraphicsFlag15c) == 0;
    if (eligible && Field(self, kTeamMode) == 1) {
        Field(self, kTeamFlag) = 1;
    }
    CallThis(S3RE_CALL(kApplyTeamSetup, CGameSetupDialog_ApplyTeamSetup), self);
}

std::uintptr_t NewMapSelectDialog(std::uintptr_t self) {
    const std::uint32_t memory = CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), kMapSelectBytes);
    if (memory == 0) {
        return 0;
    }
    const std::uint32_t singlePlayer = Byte(self, kMultiplayer) == 0 ? 1u : 0u;
    bool built = false;
    std::uint32_t dialog = 0;
    __try {
        dialog = CallThis(S3RE_CALL(kMapSelectConstruct, game::ui::CMapSelectDialog_Construct), memory,
                          Field(self, kParent), Field(self, kDrawThread), singlePlayer, 1u);
        built = true;
    } __finally {
        if (!built) {
            CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), memory);
        }
    }
    return dialog;
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnChooseMap(std::uintptr_t self, void* edx, std::uintptr_t sender);
using OnChooseMapFn = decltype(&CGameSetupDialog_OnChooseMap);

S3RE_HOOK(0x004878b0, CGameSetupDialog_OnChooseMap, OnChooseMapFn, Original_CGameSetupDialog_OnChooseMap,
          CGameSetupDialog_OnChooseMap);

// Purpose: Opens the map selection dialog from the game setup screen and,
// when the player picks a map, takes over its players and team setups.
std::uint32_t __fastcall CGameSetupDialog_OnChooseMap(std::uintptr_t self, void*, std::uintptr_t sender) {
    CallThis(S3RE_CALL(kReadControls, CGameSetupDialog_ReadControls), self);
    const std::uintptr_t dialog = NewMapSelectDialog(self);
    if (dialog == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpDialog.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kOutOfMemoryLine);
    }
    CallThis(S3RE_CALL(kSetCurrentMap, CMapSelectDialog_SetCurrentMap), dialog, Str(self, kFolder), Str(self, kName),
             Field(self, kMapFile));
    const std::uint32_t result =
        CallThis(S3RE_CALL(kRunModalDialog, MenuDrawThread_RunModalDialog), Field(self, kDrawThread), dialog);
    CallThis(S3RE_CALL(kGetSelectedMap, MapSelectDialog_GetSelectedMap), dialog, Str(self, kFolder), Str(self, kName),
             self + kSelectedFlag, self + kMapFile);
    if (result == kResultOk) {
        if (IsSavedMultiFolder(self)) {
            CallThis(S3RE_CALL(kOnOk, CGameSetupDialog_OnOk), self, Element(self));
        } else {
            ApplyChosenMap(self);
        }
    } else if (sender == Element(self)) {
        CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), ElementAt(self + 4), kCommandCancel, 0u);
    }
    String argument{};
    CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &argument, Str(self, kName), 0u, kAll);
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(self + kMapNameText), nullptr, argument);
    if (dialog != 0) {
        CallVirtual(ElementAt(dialog + 4), 0, 1u);
    }
    return CallThis(S3RE_CALL(kUpdateControls, CGameSetupDialog_UpdateControls), self);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene (its element through a vbptr, the graphics object, the folder
// sometimes "Save\Multi" as g_mapDirSavedMulti holds it, the name a random
// string); the map select dialog's constructor gives its block a vbptr to
// a scene element (slot 0 recorded); RunModalDialog returns OK mostly;
// GetChunk gives the map info (0..8 players), the players (races at
// random, or none) and up to four team setups with random names; the
// string code runs; everything else a recording stub (SetText by
// contents). Some cases make an allocation fail or the n-th stub throw.
// Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::uint32_t kAccessViolation = 0xc0000005;
constexpr std::size_t kTestThis = 0x100;
constexpr std::size_t kTestVbTable = 0x3400;       // this dialog's vbtable
constexpr std::size_t kTestDialogVbTable = 0x3410; // the map select dialog's vbtable
constexpr std::size_t kTestElement = 0x3480;
constexpr std::size_t kTestDialogElement = 0x34c0;
constexpr std::size_t kTestStrings = 0x3500;       // 0x80 each
constexpr std::size_t kTestGraphics = 0x3600;      // +0x15c read
constexpr std::size_t kTestInfo = 0x3780;
constexpr std::size_t kTestPlayers = 0x37c0;       // 8 records of 0x2d
constexpr std::size_t kTestSetups = 0x3a00;        // 4 chunks of 0x40
std::uint32_t g_testSetupCount = 0;

std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, String argument) {
    const std::uint32_t values[1] = {dt::StringContents(scene::Address(&argument))};
    const std::uint32_t eax = dt::LogCall(static_cast<std::uint32_t>(kStaticSetText), self, values, 1);
    msvc6::String_Destroy(&argument, nullptr);
    return eax;
}

// The map select dialog's constructor: its bool argument by its low byte
// (the original's upper bytes are ECX leftovers, see the header).
std::uint32_t __fastcall MapSelectConstructStub(std::uint32_t self, void*, std::uint32_t graphics,
                                                std::uint32_t owner, std::uint32_t showSavedTab,
                                                std::uint32_t mostDerived) {
    const std::uint32_t values[4] = {graphics, owner, showSavedTab & 0xff, mostDerived};
    return dt::LogCall(static_cast<std::uint32_t>(kMapSelectConstruct), self, values, 4);
}

void Compare(test::Context& ctx, OnChooseMapFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kReadControls, 0>()
        .This<kOnOk, 1>()
        .This<kUpdateControls, 0>()
        .This<kApplyTeamSetup, 0>()
        .Custom(static_cast<std::uint32_t>(kMapSelectConstruct), reinterpret_cast<const void*>(&MapSelectConstructStub))
        .This<kSetCurrentMap, 3>()
        .This<kGetSelectedMap, 4>()
        .This<kRunModalDialog, 1>()
        .This<kMapGetChunk, 2>()
        .This<kMapReleaseChunk, 2>()
        .This<kDictClear, 0>()
        .This<kDictInsert, 1>()
        .This<kPostCommand, 2>()
        .Custom(static_cast<std::uint32_t>(kStaticSetText), reinterpret_cast<const void*>(&SetTextStub));
    scene::ThisSlot(0, 1);
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kSetCurrentMap), 3u},
                            {static_cast<std::uint32_t>(kGetSelectedMap), 3u}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kDictInsert), 1u}};  // logged by contents below
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int,
                          std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        switch (id) {
        case kMapSelectConstruct: {
            const std::uint32_t vbptrAt = self + 4;
            const std::uint32_t vbtable = scene::SceneAt(kTestDialogVbTable);
            std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(vbptrAt)), &vbtable, 4);
            scene::Put32(kTestDialogVbTable, 0xfffffffcu);
            scene::Put32(kTestDialogVbTable + 4, scene::SceneAt(kTestDialogElement) - vbptrAt);
            *eax = self;
            break;
        }
        case kRunModalDialog:
            *eax = rng.Chance(3, 4) ? kResultOk : rng.Below(4);
            break;
        case kMapGetChunk:
            if (args[0] == kChunkMapInfo) {
                *eax = scene::SceneAt(kTestInfo);
            } else if (args[0] == kChunkPlayers) {
                *eax = rng.Chance(1, 5) ? 0 : scene::SceneAt(kTestPlayers);
            } else {
                *eax = args[1] < g_testSetupCount ? scene::SceneAt(kTestSetups + 0x40 * args[1]) : 0;
            }
            break;
        case kDictInsert: {
            const auto* const pair = reinterpret_cast<const TeamSetupPair*>(static_cast<std::uintptr_t>(args[0]));
            scene::Log({pair->index, dt::StringContents(scene::Address(&pair->name))});
            break;
        }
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
        dt::SceneVbPtr(kTestThis + 4, kTestVbTable,
                       static_cast<std::int32_t>(kTestElement - (kTestThis + 4)));
        scene::Put32(kTestDialogElement, scene::ThisVtableAddress());
        scene::Put32(kTestThis + kGraphics, scene::SceneAt(kTestGraphics));
        const String& saved = g_mapDirSavedMulti.get();
        if (fill.Chance(1, 3)) {
            const std::uint32_t length = saved.ptr != nullptr ? saved.len : 0xffffffffu;
            scene::PutString(fill, kTestThis + kFolder, kTestStrings, length, 0);
            if (saved.ptr != nullptr) {
                std::memcpy(scene::ScenePtr(kTestStrings + 1), saved.ptr, saved.len);
            }
            scene::Put32(kTestThis + kFolder + 8, saved.ptr != nullptr ? saved.len : 0);
        } else {
            scene::PutRandomString(fill, kTestThis + kFolder, kTestStrings);
        }
        scene::PutRandomString(fill, kTestThis + kName, kTestStrings + 0x80);
        scene::Put32(kTestInfo + kMapInfoPlayers, fill.Below(9));
        for (std::size_t p = 0; p < 8; ++p) {
            scene::Put32(kTestPlayers + kPlayerRace + p * kPlayerBytes, fill.Below(5));
        }
        for (std::size_t k = 0; k < 4; ++k) {
            scene::PutText(fill, kTestSetups + 0x40 * k + kTeamSetupName);
        }
        g_testSetupCount = fill.Below(5);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kTestThis);
        const std::uint32_t sender = fill.Chance(1, 2) ? scene::SceneAt(kTestElement) : fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(12)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(30)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CGameSetupDialog_OnChooseMap(self, nullptr, sender);
        });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, sender); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            continue;  // a failed fake allocation inside the MSVC 6 string code
        }
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "OnChooseMap", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: an extra logged step after the original work.
std::uint32_t __fastcall WrongOnChooseMap(std::uintptr_t self, void* edx, std::uintptr_t sender) {
    const std::uint32_t result = CGameSetupDialog_OnChooseMap(self, edx, sender);
    scene::Log({0xbadu});
    return result;
}

}  // namespace

S3RE_TEST(GameSetupOnChooseMap_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_OnChooseMap, 1000);
}

S3RE_TEST(GameSetupOnChooseMap_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnChooseMap, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
