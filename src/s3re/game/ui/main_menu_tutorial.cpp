// The main menu's "Tutorial" button (Dirk\netdialogs.cpp; r19-part4).
//
// Menus::priv::CMainMenu::OnTutorialButton (0x004753c0; was UI_sub_4753c0):
//   (sender) ret 4, thiscall, the button functor (re/ui_classes.md).
//   Two local WCValOrderedVector<int> (ctor 0x4376b0 (10, 5), then the
//   vtable 0x656b58), the two party-setup lists. When
//   GameSettings::FirstSetupHasParty 0x431900 says no (a game is not set up
//   already):
//   - Menus::CDrawThread::PromptForCD 0x497040 on [this+0xc0] into a
//     temporary string (2, 1); the CD is there when that string differs
//     from "" (compare 0x40a0e0; the original's inlined null check of the
//     constant text is dead); the temporary erased 0x407b10 and freed
//     0x402170.
//   - CD there and CheckSerialNumber 0x476920 true: new CMapFile (0x134
//     bytes, ctor 0x4a5a70 (0)); null -> Win32::ThrowOutOfMemory("lpMap",
//     netdialogs.cpp, 626) (never returns). Path = g_gameFolder + "\Map\"
//     (0x401c70) + the tutorial map name "Tutorial\t1.map" (static string
//     0x7a9648; 0x4077f0); Open(path, 1); both temporaries erased and freed
//     (the second first). ReadPartySetup(0, &listA, &listB, &flag) (flag a
//     byte the original never reads back), then GameSettings::NewGame with
//     13 arguments (0, 0, 0, &listA, &listB, map, &tutorialName, 0, 0, 0,
//     GameConfig::HasAmazons(), 0, 60), NoOp 0x59f200 on the
//     settings and PostCommand(0x17, 0) on the menu's CScreenElement
//     virtual base (vbptr +4).
//   Then listB and listA destroyed (vtable 0x6559f8, ~WCBareVectorBase
//   0x414590). EAX: the last destructor's.
//   Unwinding (the original's EH states): the two lists through
//   ~WCValOrderedVector<int> 0x437570 (listB first), the CMapFile block
//   freed while its constructor runs, the temporaries through ~string
//   0x401b60 (or _Tidy 0x401d20 while they are being erased).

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
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_437570(VectorBase* self, void*);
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
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
// ui/main_menu_serial.cpp
std::uint32_t __fastcall MainMenu_CheckSerialNumber(std::uintptr_t self, void*);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b);

namespace {

using msvc6::String;

constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty
constexpr std::uintptr_t kPromptForCd = 0x00497040;         // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kCompareChars = 0x0040a0e0;        // string::compare(const char*)
constexpr std::uintptr_t kErase = 0x00407b10;               // string::erase(pos, n)
constexpr std::uintptr_t kTidy = 0x00402170;                // string::_Tidy(built)
constexpr std::uintptr_t kTidyUnwind = 0x00401d20;          // string::_Tidy(true) (unwinding)
constexpr std::uintptr_t kDestroy = 0x00401b60;             // ~string
constexpr std::uintptr_t kCheckSerialNumber = 0x00476920;   // CMainMenu::CheckSerialNumber
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;
constexpr std::uintptr_t kMapFileCtor = 0x004a5a70;         // Dirk::CMapFile::CMapFile
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kConcatChars = 0x00401c70;         // string = string + text
constexpr std::uintptr_t kConcatString = 0x004077f0;        // string = string + string
constexpr std::uintptr_t kMapOpen = 0x004a5c80;             // Dirk::CMapFile::Open
constexpr std::uintptr_t kReadPartySetup = 0x004a67c0;      // Dirk::CMapFile::ReadPartySetup
constexpr std::uintptr_t kHasAmazons = 0x00413bd0;   // GameConfig::HasAmazons
constexpr std::uintptr_t kNewGame = 0x00431ab0;             // GameSettings::NewGame
constexpr std::uintptr_t kSettingsNoOp = 0x0059f200;        // NoOp
constexpr std::uintptr_t kPostCommand = 0x00416140;         // CScreenElement::PostCommand
constexpr std::uintptr_t kListCtor = 0x004376b0;            // WCValVector<int>(length, grow)
constexpr std::uintptr_t kListDtor = 0x00437570;            // ~WCValOrderedVector<int>
constexpr std::uintptr_t kBareDtor = 0x00414590;            // ~WCBareVectorBase<int>

constexpr std::uint32_t kMapFileBytes = 0x134;
constexpr std::int32_t kLineNewMap = 626;
constexpr std::uint32_t kListLength = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kCdPromptMode = 2;
constexpr std::uint32_t kCdPromptFlag = 1;
constexpr std::uint32_t kOpenMode = 1;
constexpr std::uint32_t kCommandStartGame = 0x17;  // the command PostCommand sends (probably "start the game")
constexpr std::uint32_t kNewGameLast = 60;          // NewGame's 13th argument
constexpr std::size_t kListBytes = 0x1c;            // sizeof(WCValOrderedVector<int>)

#pragma pack(push, 1)
struct MainMenuTutorial {
    std::uint8_t unk000[4];
    const std::int32_t* vbptr;  // 0x04: CScreenElement virtual base
    std::uint8_t unk008[0xc0 - 8];
    std::uint32_t drawThread;   // 0xc0: PromptForCD's this
};
#pragma pack(pop)
static_assert(offsetof(MainMenuTutorial, drawThread) == 0xc0);

using BoolFn = std::uint8_t(__fastcall*)(std::uintptr_t self, void* edx);
using TidyFn = void(__fastcall*)(String* self, void* edx, std::uint32_t built);
using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DeleteFn = void(__cdecl*)(void* block);
using NewGameFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                             std::uint32_t a3, void* listA, void* listB, void* map,
                                             const String* mapName, std::uint32_t a8, std::uint32_t a9,
                                             std::uint32_t a10, std::uint32_t race, std::uint32_t a12,
                                             std::uint32_t a13);
using PostFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t command, std::uint32_t arg);

// The static string "Tutorial\t1.map" (0x7a9648).
String* TutorialMapName() { return &g_tutorialMapName.get(); }

void ConstructList(std::uint8_t* list) {
    S3RE_CALL(kListCtor, WCIntVector_Construct)(list, nullptr, kListLength, kListGrow);
    const std::uint32_t vtable = vtables::kWCValOrderedVector_int;
    std::memcpy(list, &vtable, 4);
}

std::uint32_t DestroyList(std::uint8_t* list) {
    const std::uint32_t vtable = vtables::kWCVectorBase_int;
    std::memcpy(list, &vtable, 4);
    return S3RE_CALL(kBareDtor, WCIntVector_Destroy)(list, nullptr);
}

void EraseAndFree(String* s) {
    __try {
        S3RE_CALL(kErase, msvc6::String_Erase)(s, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kTidyUnwind, msvc6::String_TidyFree, TidyFn)(s, nullptr, 1);
        }
    }
    S3RE_CALL(kTidy, msvc6::String_Tidy)(s, nullptr, 1);
}

// The CD is there (PromptForCD returned a non-empty string).
bool CdPresent(const MainMenuTutorial* menu) {
    String cd;
    bool present = false;
    __try {
        const String* got = S3RE_CALL(kPromptForCd, CDrawThread_PromptForCD)(menu->drawThread, nullptr, &cd,
                                                                             kCdPromptMode, kCdPromptFlag);
        present = S3RE_CALL(kCompareChars, msvc6::String_CompareText)(got, nullptr, texts::kEmpty.c_str()) != 0;
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&cd), nullptr);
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

// map->Open(g_gameFolder + "\Map\" + "Tutorial\t1.map", 1).
void OpenTutorialMap(void* map) {
    String folder;
    __try {
        const String* left = S3RE_CALL(kConcatChars, msvc6::String_ConcatChars)(&folder, &g_gameFolder.get(),
                                                                                texts::kMapSubfolder.c_str());
        String path;
        __try {
            const String* full = S3RE_CALL(kConcatString, msvc6::String_ConcatString)(&path, left, TutorialMapName());
            S3RE_CALL(kMapOpen, CMapFile_Open)(reinterpret_cast<game::fileformats::CMapFile*>(map), nullptr, full,
                                               kOpenMode);
        } __finally {
            if (AbnormalTermination()) {
                S3RE_CALL(kDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&path), nullptr);
            }
        }
        EraseAndFree(&path);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&folder), nullptr);
        }
    }
    EraseAndFree(&folder);
}

void StartTutorial(std::uintptr_t self, std::uint8_t* listA, std::uint8_t* listB) {
    auto* menu = reinterpret_cast<MainMenuTutorial*>(self);
    void* settings = &g_gameSettings.get();
    if (S3RE_CALL_AS(kFirstSetupHasParty, GameSettings_FirstSetupHasParty, BoolFn)(
            reinterpret_cast<std::uintptr_t>(settings), nullptr) != 0) {
        return;
    }
    if (!CdPresent(menu)) {
        return;
    }
    if (S3RE_CALL_AS(kCheckSerialNumber, MainMenu_CheckSerialNumber, BoolFn)(self, nullptr) == 0) {
        return;
    }
    void* map = NewMapFile();
    if (map == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpMap.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kLineNewMap);
    }
    OpenTutorialMap(map);
    std::uint8_t flag = 0;  // never read back (an uninitialized stack byte in the original)
    S3RE_CALL(kReadPartySetup, CMapFile_ReadPartySetup)(reinterpret_cast<game::fileformats::CMapFile*>(map), nullptr, 0,
                                                        reinterpret_cast<watcom::VectorBase*>(listA),
                                                        reinterpret_cast<watcom::VectorBase*>(listB), &flag);
    const std::uint32_t race = S3RE_CALL(kHasAmazons, GameConfig_HasAmazons)(
        reinterpret_cast<const game::GameConfig*>(&g_config.get()), nullptr);
    reinterpret_cast<NewGameFn>(kNewGame)(settings, nullptr, 0, 0, 0, listA, listB, map, TutorialMapName(), 0, 0, 0,
                                          race, 0, kNewGameLast);
    S3RE_CALL_AS(kSettingsNoOp, NoOp, ThisFn)(settings, nullptr);
    const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&menu->vbptr) + menu->vbptr[1];
    S3RE_CALL(kPostCommand, CScreenElement_PostCommand)(element, nullptr, kCommandStartGame, 0);
}

}  // namespace

// Purpose: Starts the tutorial map when the main menu's "Tutorial" button is
// pressed (after the CD and serial number checks).
std::uint32_t __fastcall MainMenu_OnTutorialButton(std::uintptr_t self, void* /*edx*/, std::uintptr_t /*sender*/) {
    alignas(4) std::uint8_t listA[kListBytes];
    alignas(4) std::uint8_t listB[kListBytes];
    ConstructList(listA);
    bool aDone = false;
    std::uint32_t result = 0;
    __try {
        ConstructList(listB);
        bool bDone = false;
        __try {
            StartTutorial(self, listA, listB);
            bDone = true;
            DestroyList(listB);
        } __finally {
            if (!bDone) {
                S3RE_CALL(kListDtor, watcom::VectorDestructor_437570)(reinterpret_cast<watcom::VectorBase*>(listB),
                                                                      nullptr);
            }
        }
        aDone = true;
        result = DestroyList(listA);
    } __finally {
        if (!aDone) {
            S3RE_CALL(kListDtor, watcom::VectorDestructor_437570)(reinterpret_cast<watcom::VectorBase*>(listA),
                                                                  nullptr);
        }
    }
    return result;
}

using OnTutorialButtonFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t sender);
S3RE_HOOK(0x004753c0, MainMenu_OnTutorialButton, OnTutorialButtonFn, Original_MainMenu_OnTutorialButton,
          MainMenu_OnTutorialButton);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the menu in the scene (vbptr +4 to a table in the
// scene). Recording stubs (test/callee_stub.h) for every callee but the
// list constructor/destructors, operator new/delete (the scene's heap) and
// ThrowOutOfMemory: FirstSetupHasParty, the CD compare and
// CheckSerialNumber answer at random; PromptForCD, the concatenations and
// CMapFile's constructor return their result/this; NewGame (13 arguments)
// a custom recording stub. The CMapFile allocation fails in some runs (the
// throw and the lists' unwinding compared). Not recorded: the EDX of the
// fastcall concatenations (constants / the previous result). Compared: EAX,
// the scene, the heap and all calls.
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

void Compare(test::Context& ctx, OnTutorialButtonFn ours, int cases) {
    test::ScopedJump newGame(kNewGame, reinterpret_cast<const void*>(&NewGameStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 4, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(0x100 + 4 * static_cast<std::int32_t>(fill.Below(32))));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failSize = fill.Chance(1, 6) ? kMapFileBytes : 0;
        auto run = [&](OnTutorialButtonFn f) {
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
            stubs.Install<3, kPromptForCd>(first);
            stubs.Install<1, kCompareChars>(coin);
            stubs.Install<2, kErase>(itself);
            stubs.Install<1, kTidy>(value);
            stubs.Install<0, kCheckSerialNumber>(coin);
            stubs.Install<1, kMapFileCtor>(itself);
            stubs.Install<1, kConcatChars>(itself);
            stubs.Install<1, kConcatString>(itself);
            stubs.Install<2, kMapOpen>(value);
            stubs.Install<4, kReadPartySetup>(value);
            stubs.Install<0, kHasAmazons>(value);
            stubs.Install<2, kPostCommand>(value);
            return scene::Run(
                initial, options, [&] { return scene::Norm(f(self, nullptr, sender)); }, &stubs);
        };
        const scene::Result a = run(Original_MainMenu_OnTutorialButton);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MainMenu_OnTutorialButton", i)) {
            break;
        }
    }
}

// Wrong: an extra PostCommand(0x17, 0) on the menu itself.
std::uint32_t __fastcall WrongOnTutorialButton(std::uintptr_t self, void*, std::uintptr_t sender) {
    const std::uint32_t result = MainMenu_OnTutorialButton(self, nullptr, sender);
    reinterpret_cast<PostFn>(kPostCommand)(self, nullptr, kCommandStartGame, 0);
    return result;
}

}  // namespace

S3RE_TEST(MainMenuTutorial_MatchOriginal) {
    Compare(ctx, &MainMenu_OnTutorialButton, 1500);
}

S3RE_TEST(MainMenuTutorial_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnTutorialButton, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
