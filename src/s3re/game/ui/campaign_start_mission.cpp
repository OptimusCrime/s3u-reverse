// The campaign dialog's "start mission" button (Dirk\netdialogs.cpp; b3-part8).
//
// Menus::priv::CCampaignDialog::OnStartMission (0x00479a30): (sender) ret 4,
//   thiscall, the CDefaultFunctor<CCampaignDialog> of the constructor
//   0x478b90 (+0xad0, the button +0x9a4). Like CMainMenu::OnTutorialButton
//   0x4753c0 (main_menu_tutorial.cpp), with the mission's map:
//   Two local WCValOrderedVector<int> (ctor 0x4376b0 (10, 5), then the vtable
//   0x656b58), the two party-setup lists. When
//   GameSettings::FirstSetupHasParty 0x431900 says no:
//   - PromptForCD 0x497040 on [this+0xc0] into a temporary string
//     (GameConfig::CampaignMissionCD 0x413bf0 of the mission +0xc8, 1); the
//     CD is there when that string differs from "" (compare 0x40a0e0; the
//     inlined null check of the constant "" is dead); the temporary erased
//     0x407b10 and freed 0x402170.
//   - No CD: PostCommand(1, 0) on the dialog's CScreenElement virtual base
//     (vbptr +4), done.
//   - Otherwise new CMapFile (0x134 bytes, ctor 0x4a5a70 (0)); null ->
//     Win32::ThrowOutOfMemory("lpMap", netdialogs.cpp, 1235). Path =
//     GameConfig::PathString 0x412b00 (PathIndexForFileKind 0x414050 of the
//     mission's CD) + g_missionMapNames[mission] (ConcatChars2 0x437480);
//     Open(path, 1); both temporaries erased and freed (the path first).
//     ReadPartySetup(0, &listA, &listB, &flag); the map name string:
//     allocator byte = flag, _Tidy(false), and when the table entry is not
//     null (never) string(string(chars)) assigned to it (string(chars)
//     0x407a50, string(copy, 0, -1) 0x4078a0, assign 0x401d60, both freed
//     by _Tidy(true)). GameSettings::NewGame with 13 arguments (0, 0, 0,
//     &listA, &listB, map, &name, 0, 0, 0, GameConfig::HasAmazons(), 0,
//     60); the name erased and freed; NoOp 0x59f200 on the settings;
//     PostCommand(2, 0).
//   Then listB destroyed (vtable 0x656b98, ~WCBareVectorBase 0x4145f0) and
//   listA (vtable 0x656b58 stored again, 0x499630). EAX: the last
//   destructor's.
// Unwinding (funcinfo 0x677538, 14 states): the lists by
// ~WCValOrderedVector<int> 0x437570 (listB first), the CMapFile block freed
// while its constructor runs, the strings by ~string 0x401b60 or _Tidy
// 0x401d20 as the map gives them. Ours the same in __finally blocks.
// Known differences: the allocator arguments of the two inner string copies
// are uninitialized stack bytes in the original (ours 0; never read).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_layout.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_4145f0(VectorBase* self, void*);
std::uint32_t __fastcall VectorDestructor_437570(VectorBase* self, void*);
std::uint32_t __fastcall VectorDestructor_499630(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// fileformats/map_file_io.cpp
game::fileformats::CMapFile* __fastcall CMapFile_Construct(game::fileformats::CMapFile* self, void*,
                                                           std::uint32_t rethrow);
void __fastcall CMapFile_Open(game::fileformats::CMapFile* self, void*, const msvc6::String* path, std::uint32_t mode);
// fileformats/map_party_setup.cpp
std::uint32_t __fastcall CMapFile_ReadPartySetup(game::fileformats::CMapFile* self, void*, std::uint32_t subIndex,
                                                 watcom::VectorBase* parties, watcom::VectorBase* computers,
                                                 std::uint8_t* hasComputer);
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity, std::uint32_t b);
// framework/game_config.cpp
msvc6::String* __fastcall GameConfig_PathString(const GameConfig* self, void*, msvc6::String* out, std::uint32_t index);
std::int32_t __fastcall GameConfig_PathIndexForFileKind(const void*, void*, std::int32_t kind);
std::uint32_t __fastcall GameConfig_CampaignMissionCD(const void*, void*, std::int32_t mission);
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b);

namespace {

using msvc6::String;

constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty
constexpr std::uintptr_t kMissionCd = 0x00413bf0;           // GameConfig::CampaignMissionCD
constexpr std::uintptr_t kPromptForCd = 0x00497040;         // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kCompareChars = 0x0040a0e0;        // string::compare(const char*)
constexpr std::uintptr_t kErase = 0x00407b10;               // string::erase(pos, n)
constexpr std::uintptr_t kTidy = 0x00402170;                // string::_Tidy(built)
constexpr std::uintptr_t kTidyUnwind = 0x00401d20;          // string::_Tidy(true) (unwinding)
constexpr std::uintptr_t kDestroy = 0x00401b60;             // ~string
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;
constexpr std::uintptr_t kMapFileCtor = 0x004a5a70;         // Dirk::CMapFile::CMapFile
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kPathIndex = 0x00414050;           // GameConfig::PathIndexForFileKind
constexpr std::uintptr_t kPathString = 0x00412b00;          // GameConfig::PathString
constexpr std::uintptr_t kConcatChars2 = 0x00437480;        // string(left + chars) (__fastcall helper)
constexpr std::uintptr_t kMapOpen = 0x004a5c80;             // Dirk::CMapFile::Open
constexpr std::uintptr_t kReadPartySetup = 0x004a67c0;      // Dirk::CMapFile::ReadPartySetup
constexpr std::uintptr_t kStringFromChars = 0x00407a50;     // string(const char*, const allocator&)
constexpr std::uintptr_t kStringFromSubstr = 0x004078a0;    // string(const string&, pos, n, const allocator&)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;        // string::assign(const string&, pos, n)
constexpr std::uintptr_t kHasAmazons = 0x00413bd0;          // GameConfig::HasAmazons
constexpr std::uintptr_t kNewGame = 0x00431ab0;             // GameSettings::NewGame
constexpr std::uintptr_t kSettingsNoOp = 0x0059f200;        // NoOp
constexpr std::uintptr_t kPostCommand = 0x00416140;         // CScreenElement::PostCommand
constexpr std::uintptr_t kListCtor = 0x004376b0;            // WCValVector<int>(length, grow)
constexpr std::uintptr_t kListDtor = 0x00437570;            // ~WCValOrderedVector<int> (unwinding)
constexpr std::uintptr_t kListBDtor = 0x004145f0;           // ~WCBareVectorBase<int> (listB)
constexpr std::uintptr_t kListADtor = 0x00499630;           // ~WCBareVectorBase<int> (listA)

constexpr std::uint32_t kMapFileBytes = 0x134;
constexpr std::int32_t kLineNewMap = 1235;
constexpr std::uint32_t kListLength = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kCdPromptFlag = 1;
constexpr std::uint32_t kOpenMode = 1;
constexpr std::uint32_t kCommandNoCd = 1;         // PostCommand(1, 0): no CD, back
constexpr std::uint32_t kCommandStartMission = 2;  // PostCommand(2, 0): the mission is set up
constexpr std::uint32_t kNewGameLast = 60;          // NewGame's 13th argument
constexpr std::size_t kListBytes = 0x1c;            // sizeof(WCValOrderedVector<int>)

#pragma pack(push, 1)
struct CampaignDialogStart {
    std::uint8_t unk000[4];
    const std::int32_t* vbptr;  // 0x04: CScreenElement virtual base
    std::uint8_t unk008[0xc0 - 8];
    std::uint32_t drawThread;   // 0xc0: PromptForCD's this
    std::uint32_t graphicsData; // 0xc4
    std::int32_t mission;       // 0xc8: campaign mission 0..71
};
#pragma pack(pop)
static_assert(offsetof(CampaignDialogStart, drawThread) == 0xc0);
static_assert(offsetof(CampaignDialogStart, mission) == 0xc8);

using BoolFn = std::uint8_t(__fastcall*)(std::uintptr_t self, void* edx);
using TidyFn = void(__fastcall*)(String* self, void* edx, std::uint32_t built);
using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DeleteFn = void(__cdecl*)(void* block);
using NewGameFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                             std::uint32_t a3, void* listA, void* listB, void* map,
                                             const String* mapName, std::uint32_t a8, std::uint32_t a9,
                                             std::uint32_t a10, std::uint32_t race, std::uint32_t a12,
                                             std::uint32_t a13);

void Destroy(String* s) { S3RE_CALL(kDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(s), nullptr); }
void TidyUnwind(String* s) { S3RE_CALL_AS(kTidyUnwind, msvc6::String_TidyFree, TidyFn)(s, nullptr, 1); }
void Tidy(String* s, std::uint32_t built) { S3RE_CALL(kTidy, msvc6::String_Tidy)(s, nullptr, built); }

void ConstructList(std::uint8_t* list) {
    S3RE_CALL(kListCtor, WCIntVector_Construct)(list, nullptr, kListLength, kListGrow);
    const std::uint32_t vtable = vtables::kWCValOrderedVector_int;
    std::memcpy(list, &vtable, 4);
}

void SetVtable(std::uint8_t* list, std::uint32_t vtable) { std::memcpy(list, &vtable, 4); }

// erase(0, npos) (unwinding: _Tidy), then _Tidy(true).
void EraseAndFree(String* s) {
    __try {
        S3RE_CALL(kErase, msvc6::String_Erase)(s, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            TidyUnwind(s);
        }
    }
    Tidy(s, 1);
}

void PostToElement(CampaignDialogStart* dialog, std::uint32_t command) {
    const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&dialog->vbptr) + dialog->vbptr[1];
    S3RE_CALL(kPostCommand, CScreenElement_PostCommand)(element, nullptr, command, 0);
}

std::uint32_t MissionCd(std::int32_t mission) {
    return S3RE_CALL(kMissionCd, GameConfig_CampaignMissionCD)(&g_config.get(), nullptr, mission);
}

// The mission's CD is there (PromptForCD returned a non-empty string).
bool CdPresent(const CampaignDialogStart* dialog) {
    String cd;
    bool present = false;
    const std::uint32_t which = MissionCd(dialog->mission);
    const String* got =
        S3RE_CALL(kPromptForCd, CDrawThread_PromptForCD)(dialog->drawThread, nullptr, &cd, which, kCdPromptFlag);
    __try {  // state 2 from here
        present = S3RE_CALL(kCompareChars, msvc6::String_CompareText)(got, nullptr, texts::kEmpty.c_str()) != 0;
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&cd);
        }
    }
    EraseAndFree(&cd);
    return present;
}

void* NewMapFile() {
    void* block = S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kMapFileBytes);
    if (block == nullptr) {
        return nullptr;
    }
    void* map = nullptr;
    __try {
        map = S3RE_CALL(kMapFileCtor, CMapFile_Construct)(reinterpret_cast<game::fileformats::CMapFile*>(block),
                                                          nullptr, 0);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(block);
        }
    }
    return map;
}

const char* MissionMapName(std::int32_t mission) { return (&g_missionMapNames.get()[0])[mission]; }

// map->Open(PathString(mission's CD) + g_missionMapNames[mission], 1).
void OpenMissionMap(void* map, std::int32_t mission) {
    void* config = &g_config.get();
    const std::uint32_t index =
        S3RE_CALL(kPathIndex, GameConfig_PathIndexForFileKind)(config, nullptr, MissionCd(mission));
    String folder;
    const String* left = S3RE_CALL(kPathString, GameConfig_PathString)(
        reinterpret_cast<const game::GameConfig*>(config), nullptr, &folder, index);
    __try {  // state 5 from here
        String path;
        const String* full = S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2)(&path, left, MissionMapName(mission));
        __try {  // state 6
            S3RE_CALL(kMapOpen, CMapFile_Open)(reinterpret_cast<game::fileformats::CMapFile*>(map), nullptr, full,
                                               kOpenMode);
        } __finally {
            if (AbnormalTermination()) {
                Destroy(&path);
            }
        }
        EraseAndFree(&path);
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&folder);
        }
    }
    EraseAndFree(&folder);
}

// name = string(string(chars)) when chars is not null (0x479c7f).
void AssignMapName(String* name, const char* chars) {
    String text;
    const std::uint8_t textAllocator = 0;  // an uninitialized stack byte in the original
    S3RE_CALL(kStringFromChars, msvc6::String_FromText)(&text, nullptr, chars, &textAllocator);
    __try {
        String copy;
        const std::uint8_t copyAllocator = 0;  // likewise
        S3RE_CALL(kStringFromSubstr, msvc6::String_FromSubstr)(&copy, nullptr, &text, 0, 0xffffffffu, &copyAllocator);
        __try {
            S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(name, nullptr, &copy, 0, g_stringNpos.get());
        } __finally {
            if (AbnormalTermination()) {
                TidyUnwind(&copy);
            }
        }
        Tidy(&copy, 1);
    } __finally {
        if (AbnormalTermination()) {
            TidyUnwind(&text);
        }
    }
    Tidy(&text, 1);
}

void StartGame(void* settings, void* map, std::int32_t mission, std::uint8_t* listA, std::uint8_t* listB,
               std::uint8_t flag) {
    String name;
    name.allocator = flag;
    Tidy(&name, 0);
    bool assigned = false;
    __try {
        const char* chars = MissionMapName(mission);
        if (chars != nullptr) {
            AssignMapName(&name, chars);
        }
        assigned = true;  // state 9 -> 12: the unwinding changes from _Tidy to ~string
        const std::uint32_t race = S3RE_CALL(kHasAmazons, GameConfig_HasAmazons)(
            reinterpret_cast<const game::GameConfig*>(&g_config.get()), nullptr);
        reinterpret_cast<NewGameFn>(kNewGame)(settings, nullptr, 0, 0, 0, listA, listB, map, &name, 0, 0, 0, race,
                                              0, kNewGameLast);
    } __finally {
        if (AbnormalTermination()) {
            if (assigned) {
                Destroy(&name);
            } else {
                TidyUnwind(&name);
            }
        }
    }
    EraseAndFree(&name);
}

void StartMission(std::uintptr_t self, std::uint8_t* listA, std::uint8_t* listB) {
    auto* dialog = reinterpret_cast<CampaignDialogStart*>(self);
    void* settings = &g_gameSettings.get();
    if (S3RE_CALL_AS(kFirstSetupHasParty, GameSettings_FirstSetupHasParty, BoolFn)(
            reinterpret_cast<std::uintptr_t>(settings), nullptr) != 0) {
        return;
    }
    if (!CdPresent(dialog)) {
        PostToElement(dialog, kCommandNoCd);
        return;
    }
    void* map = NewMapFile();
    if (map == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpMap.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kLineNewMap);
    }
    OpenMissionMap(map, dialog->mission);
    std::uint8_t flag = 0;  // ReadPartySetup's out byte (an uninitialized stack byte before)
    S3RE_CALL(kReadPartySetup, CMapFile_ReadPartySetup)(reinterpret_cast<game::fileformats::CMapFile*>(map), nullptr, 0,
                                                        reinterpret_cast<watcom::VectorBase*>(listA),
                                                        reinterpret_cast<watcom::VectorBase*>(listB), &flag);
    StartGame(settings, map, dialog->mission, listA, listB, flag);
    S3RE_CALL_AS(kSettingsNoOp, NoOp, ThisFn)(settings, nullptr);
    PostToElement(dialog, kCommandStartMission);
}

}  // namespace

// Purpose: Starts the selected campaign mission when the campaign dialog's
// start button is pressed: checks for the mission's CD, opens the mission
// map and sets up a new game with it.
std::uint32_t __fastcall CampaignDialog_OnStartMission(std::uintptr_t self, void* /*edx*/,
                                                       std::uintptr_t /*sender*/) {
    alignas(4) std::uint8_t listA[kListBytes];
    alignas(4) std::uint8_t listB[kListBytes];
    ConstructList(listA);
    bool aDone = false;
    std::uint32_t result = 0;
    __try {
        ConstructList(listB);
        bool bDone = false;
        __try {
            StartMission(self, listA, listB);
            bDone = true;
            SetVtable(listB, vtables::kWCOrderedVectorBase_int);
            S3RE_CALL(kListBDtor, watcom::VectorDestructor_4145f0)(reinterpret_cast<watcom::VectorBase*>(listB),
                                                                   nullptr);
        } __finally {
            if (!bDone) {
                S3RE_CALL(kListDtor, watcom::VectorDestructor_437570)(reinterpret_cast<watcom::VectorBase*>(listB),
                                                                      nullptr);
            }
        }
        aDone = true;
        SetVtable(listA, vtables::kWCValOrderedVector_int);
        result = S3RE_CALL(kListADtor, watcom::VectorDestructor_499630)(reinterpret_cast<watcom::VectorBase*>(listA),
                                                                        nullptr);
    } __finally {
        if (!aDone) {
            S3RE_CALL(kListDtor, watcom::VectorDestructor_437570)(reinterpret_cast<watcom::VectorBase*>(listA),
                                                                  nullptr);
        }
    }
    return result;
}

using OnStartMissionFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t sender);
S3RE_HOOK(0x00479a30, CampaignDialog_OnStartMission, OnStartMissionFn,
          Original_CampaignDialog_OnStartMission, CampaignDialog_OnStartMission);

// ---------------------------------------------------------------------------
// Tests (test/scene.h; as main_menu_tutorial.cpp): the dialog in the scene
// (vbptr +4 to a table in the scene, mission 0..71 at +0xc8). Recording
// stubs (test/callee_stub.h) for every callee but the list constructor and
// destructors, operator new/delete (the scene's heap) and
// ThrowOutOfMemory; FirstSetupHasParty and the CD compare answer at
// random; NewGame (13 arguments) a custom recording stub. The CMapFile
// allocation fails in some runs. Compared: EAX, the scene, the heap and all
// calls. Written in b3-part8, run in t5.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x40;

std::uint32_t __fastcall NewGameStub(void* self, void*, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3,
                                     std::uint32_t a4, std::uint32_t a5, std::uint32_t a6, std::uint32_t a7,
                                     std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11,
                                     std::uint32_t a12, std::uint32_t a13) {
    scene::Log({static_cast<std::uint32_t>(kNewGame), scene::Norm(scene::Address(self)), scene::Norm(a1),
                scene::Norm(a2), scene::Norm(a3), scene::Norm(a4), scene::Norm(a5), scene::Norm(a6),
                scene::Norm(a7), scene::Norm(a8), scene::Norm(a9), scene::Norm(a10), scene::Norm(a11),
                scene::Norm(a12), scene::Norm(a13)});
    return 1;
}

std::uint32_t Random(std::uint32_t below) { return scene::Current().rng.Below(below); }

void Compare(test::Context& ctx, OnStartMissionFn ours, int cases) {
    test::ScopedJump newGame(kNewGame, reinterpret_cast<const void*>(&NewGameStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 4, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(0x100 + 4 * static_cast<std::int32_t>(fill.Below(32))));
        scene::Put32(kThis + offsetof(CampaignDialogStart, mission), fill.Below(72));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failSize = fill.Chance(1, 6) ? kMapFileBytes : 0;
        auto run = [&](OnStartMissionFn f) {
            test::CalleeStubs stubs;
            auto itself = [](game::CGameData* world, std::uint32_t me, const std::uint32_t*) -> std::uint32_t {
                return scene::Address(world) + me;
            };
            auto first = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                return args[0];
            };
            auto coin = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return Random(4) == 0 ? 0u : 1u;
            };
            auto rare = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return Random(4) == 0 ? 0x101u : 0x100u;  // low byte: set in a quarter of the runs
            };
            auto value = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Next32();
            };
            stubs.Install<0, kFirstSetupHasParty>(rare);
            stubs.Install<1, kMissionCd>(value);
            stubs.Install<3, kPromptForCd>(first);
            stubs.Install<1, kCompareChars>(coin);
            stubs.Install<2, kErase>(itself);
            stubs.Install<1, kTidy>(value);
            stubs.Install<1, kMapFileCtor>(itself);
            stubs.Install<1, kPathIndex>(value);
            stubs.Install<2, kPathString>(first);
            stubs.Install<1, kConcatChars2>(itself);
            stubs.Install<2, kMapOpen>(value);
            stubs.Install<4, kReadPartySetup>(value);
            stubs.Install<2, kStringFromChars>(itself);
            stubs.Install<4, kStringFromSubstr>(itself);
            stubs.Install<3, kAssignSubstr>(itself);
            stubs.Install<0, kHasAmazons>(value);
            stubs.Install<0, kSettingsNoOp>(value);
            stubs.Install<2, kPostCommand>(value);
            return scene::Run(
                initial, options, [&] { return scene::Norm(f(self, nullptr, sender)); }, &stubs);
        };
        const scene::Result a = run(Original_CampaignDialog_OnStartMission);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CampaignDialog_OnStartMission", i)) {
            break;
        }
    }
}

// Wrong: PostCommand(2, 0) even without the CD.
std::uint32_t __fastcall WrongOnStartMission(std::uintptr_t self, void*, std::uintptr_t sender) {
    const std::uint32_t result = CampaignDialog_OnStartMission(self, nullptr, sender);
    PostToElement(reinterpret_cast<CampaignDialogStart*>(self), kCommandStartMission);
    return result;
}

}  // namespace

S3RE_TEST(CampaignStartMission_MatchOriginal) {
    Compare(ctx, &CampaignDialog_OnStartMission, 1500);
}

S3RE_TEST(CampaignStartMission_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnStartMission, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
