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

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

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
using MissionCdFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::int32_t mission);
using PromptFn = String*(__fastcall*)(std::uintptr_t self, void* edx, String* result, std::uint32_t cd,
                                      std::uint32_t flag);
using CompareFn = std::int32_t(__fastcall*)(const String* self, void* edx, const char* text);
using EraseFn = String*(__fastcall*)(String* self, void* edx, std::uint32_t pos, std::uint32_t n);
using TidyFn = void(__fastcall*)(String* self, void* edx, std::uint32_t built);
using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using NewFn = void*(__cdecl*)(std::uint32_t size);
using DeleteFn = void(__cdecl*)(void* block);
using MapCtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t arg);
using ThrowFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line);
using PathIndexFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t kind);
using PathStringFn = String*(__fastcall*)(void* self, void* edx, String* result, std::uint32_t index);
using ConcatChars2Fn = String*(__fastcall*)(String* result, const String* left, const char* right);
using OpenFn = std::uint32_t(__fastcall*)(void* self, void* edx, const String* path, std::uint32_t mode);
using ReadPartyFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t zero, void* listA, void* listB,
                                               std::uint8_t* flag);
using FromCharsFn = String*(__fastcall*)(String* self, void* edx, const char* text, const std::uint8_t* allocator);
using FromSubstrFn = String*(__fastcall*)(String* self, void* edx, const String* source, std::uint32_t pos,
                                          std::uint32_t n, const std::uint8_t* allocator);
using AssignSubstrFn = String*(__fastcall*)(String* self, void* edx, const String* source, std::uint32_t pos,
                                            std::uint32_t n);
using NewGameFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                             std::uint32_t a3, void* listA, void* listB, void* map,
                                             const String* mapName, std::uint32_t a8, std::uint32_t a9,
                                             std::uint32_t a10, std::uint32_t race, std::uint32_t a12,
                                             std::uint32_t a13);
using PostFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t command, std::uint32_t arg);
using ListCtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t length, std::uint32_t grow);
using DtorFn = std::uint32_t(__fastcall*)(void* self, void* edx);

void Destroy(String* s) { reinterpret_cast<DtorFn>(kDestroy)(s, nullptr); }
void TidyUnwind(String* s) { reinterpret_cast<TidyFn>(kTidyUnwind)(s, nullptr, 1); }
void Tidy(String* s, std::uint32_t built) { reinterpret_cast<TidyFn>(kTidy)(s, nullptr, built); }

void ConstructList(std::uint8_t* list) {
    reinterpret_cast<ListCtorFn>(kListCtor)(list, nullptr, kListLength, kListGrow);
    const std::uint32_t vtable = vtables::kWCValOrderedVector_int;
    std::memcpy(list, &vtable, 4);
}

void SetVtable(std::uint8_t* list, std::uint32_t vtable) { std::memcpy(list, &vtable, 4); }

// erase(0, npos) (unwinding: _Tidy), then _Tidy(true).
void EraseAndFree(String* s) {
    __try {
        reinterpret_cast<EraseFn>(kErase)(s, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            TidyUnwind(s);
        }
    }
    Tidy(s, 1);
}

void PostToElement(CampaignDialogStart* dialog, std::uint32_t command) {
    const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&dialog->vbptr) + dialog->vbptr[1];
    reinterpret_cast<PostFn>(kPostCommand)(element, nullptr, command, 0);
}

std::uint32_t MissionCd(std::int32_t mission) {
    return reinterpret_cast<MissionCdFn>(kMissionCd)(&g_config.get(), nullptr, mission);
}

// The mission's CD is there (PromptForCD returned a non-empty string).
bool CdPresent(const CampaignDialogStart* dialog) {
    String cd;
    bool present = false;
    const std::uint32_t which = MissionCd(dialog->mission);
    const String* got =
        reinterpret_cast<PromptFn>(kPromptForCd)(dialog->drawThread, nullptr, &cd, which, kCdPromptFlag);
    __try {  // state 2 from here
        present = reinterpret_cast<CompareFn>(kCompareChars)(got, nullptr, texts::kEmpty.c_str()) != 0;
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&cd);
        }
    }
    EraseAndFree(&cd);
    return present;
}

void* NewMapFile() {
    void* block = reinterpret_cast<NewFn>(kOperatorNew)(kMapFileBytes);
    if (block == nullptr) {
        return nullptr;
    }
    void* map = nullptr;
    __try {
        map = reinterpret_cast<MapCtorFn>(kMapFileCtor)(block, nullptr, 0);
    } __finally {
        if (AbnormalTermination()) {
            reinterpret_cast<DeleteFn>(kOperatorDelete)(block);
        }
    }
    return map;
}

const char* MissionMapName(std::int32_t mission) { return (&g_missionMapNames.get()[0])[mission]; }

// map->Open(PathString(mission's CD) + g_missionMapNames[mission], 1).
void OpenMissionMap(void* map, std::int32_t mission) {
    void* config = &g_config.get();
    const std::uint32_t index =
        reinterpret_cast<PathIndexFn>(kPathIndex)(config, nullptr, MissionCd(mission));
    String folder;
    const String* left = reinterpret_cast<PathStringFn>(kPathString)(config, nullptr, &folder, index);
    __try {  // state 5 from here
        String path;
        const String* full = reinterpret_cast<ConcatChars2Fn>(kConcatChars2)(&path, left, MissionMapName(mission));
        __try {  // state 6
            reinterpret_cast<OpenFn>(kMapOpen)(map, nullptr, full, kOpenMode);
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
    reinterpret_cast<FromCharsFn>(kStringFromChars)(&text, nullptr, chars, &textAllocator);
    __try {
        String copy;
        const std::uint8_t copyAllocator = 0;  // likewise
        reinterpret_cast<FromSubstrFn>(kStringFromSubstr)(&copy, nullptr, &text, 0, 0xffffffffu, &copyAllocator);
        __try {
            reinterpret_cast<AssignSubstrFn>(kAssignSubstr)(name, nullptr, &copy, 0, g_stringNpos.get());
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
        const std::uint32_t race = reinterpret_cast<ThisFn>(kHasAmazons)(&g_config.get(), nullptr);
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
    if (reinterpret_cast<BoolFn>(kFirstSetupHasParty)(reinterpret_cast<std::uintptr_t>(settings), nullptr) != 0) {
        return;
    }
    if (!CdPresent(dialog)) {
        PostToElement(dialog, kCommandNoCd);
        return;
    }
    void* map = NewMapFile();
    if (map == nullptr) {
        reinterpret_cast<ThrowFn>(kThrowOutOfMemory)(texts::kLpMap.c_str(), texts::kNetdialogsFile.c_str(),
                                                     kLineNewMap);
    }
    OpenMissionMap(map, dialog->mission);
    std::uint8_t flag = 0;  // ReadPartySetup's out byte (an uninitialized stack byte before)
    reinterpret_cast<ReadPartyFn>(kReadPartySetup)(map, nullptr, 0, listA, listB, &flag);
    StartGame(settings, map, dialog->mission, listA, listB, flag);
    reinterpret_cast<ThisFn>(kSettingsNoOp)(settings, nullptr);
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
            reinterpret_cast<DtorFn>(kListBDtor)(listB, nullptr);
        } __finally {
            if (!bDone) {
                reinterpret_cast<DtorFn>(kListDtor)(listB, nullptr);
            }
        }
        aDone = true;
        SetVtable(listA, vtables::kWCValOrderedVector_int);
        result = reinterpret_cast<DtorFn>(kListADtor)(listA, nullptr);
    } __finally {
        if (!aDone) {
            reinterpret_cast<DtorFn>(kListDtor)(listA, nullptr);
        }
    }
    return result;
}

using OnStartMissionFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t sender);
S3RE_HOOK_UNVERIFIED(0x00479a30, CampaignDialog_OnStartMission, OnStartMissionFn,
                     Original_CampaignDialog_OnStartMission, CampaignDialog_OnStartMission);

}  // namespace s3re::game
