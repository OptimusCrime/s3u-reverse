// Menus::priv::CGameSetupDialog::OnOk (0x00488300; Dirk\netdialogs.cpp;
// b3-part4). thiscall (sender) ret 4: the functor of the game setup
// dialog's OK button (+0x3058).
//
// - Validate 0x48abd0 (AL 0: return its EAX); ReadControls 0x488ac0;
// - holding the menu lock (Win32::CLock 0x60da00 on CMenuSharedData::GetLock
//   0x4672d0 of the shared data +0xc4):
// - the CD prompt: Menus::CDrawThread::PromptForCD 0x497040 on the draw
//   thread +0xc0 (result string, kind, 1) with kind 10 for a ladder game
//   (+0x31b7), else 11 + (+0x31e0 checked); the answer compared with ""
//   (compare 0x40a0e0) and freed (erase 0x407b10, _Tidy(true) 0x402170).
//   An empty answer (the prompt was cancelled): nothing more.
// - the team value: +0x31bc when +0x31b8 is 0 and +0x32c8 is set, else -1;
// - the map folder +0x3220 compared (0x40a140 (0, its length, text,
//   length)) with g_mapDirSavedMulti ("Save\Multi"; a null text as the
//   empty buffer 0x6553a0):
//   - equal (a saved multiplayer game): GameSettings::LoadSaveGame 0x432b00
//     (g_gameFolder + "Save\Multi\" + the map name +0x3230, 1); the strings
//     through string(text) 0x407a50, a substring copy 0x4078a0, assign
//     0x401d60 and two concatenations 0x4077f0. A nonzero result: nothing
//     more;
//   - otherwise GameSettings::NewGame 0x431ab0 with (not ladder, +0x31c4,
//     +0x31c5, &+0x31e8, &+0x3204, +0x31b0, folder + "\" + map name (0x401c70,
//     0x4077f0), the team value, +0x31d8, +0x31dc, +0x31e0, +0x31e2, +0x31e4).
//     The byte arguments are pushed as whole registers whose upper bytes
//     are what the register held (the address beside it, a field's upper
//     bytes, the concatenation's stack address); ours builds the same
//     (the stack one from our own local).
// - then: not GameSettings::IsSavegame 0x4373c0: +0x31b0 = 0. Unless
//   ladder: online (shared +0x15c): RequestCreateSessionTCP 0x467c80 (game
//   name +0x3240, "" through string(text) and a copy), else
//   RequestCreateSession 0x467900 (game name, string("", -1) 0x401a10);
//   then (also for ladder) PostCommand 0x416140 (2, 0) on the dialog's
//   element (vbptr +4, entry 1).
// - ~CLock 0x60da20; EAX: its.
// No unwinding in ours (the EH states only matter on an exception).

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kValidate = 0x0048abd0;           // CGameSetupDialog::Validate
constexpr std::uintptr_t kReadControls = 0x00488ac0;       // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kGetLock = 0x004672d0;            // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;      // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;        // Win32::CLock::~CLock
constexpr std::uintptr_t kPromptForCD = 0x00497040;        // Menus::CDrawThread::PromptForCD(result, kind, b)
constexpr std::uintptr_t kCompareText = 0x0040a0e0;        // std::string::compare(text)
constexpr std::uintptr_t kCompareChars = 0x0040a140;       // std::string::compare(pos, n, text, count)
constexpr std::uintptr_t kStringErase = 0x00407b10;        // std::string::erase(pos, n)
constexpr std::uintptr_t kStringTidy = 0x00402170;         // std::string::_Tidy(built)
constexpr std::uintptr_t kStringFromText = 0x00407a50;     // std::string::string(text, allocator)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;       // std::string::string(x, pos, n, allocator)
constexpr std::uintptr_t kStringAssign = 0x00401d60;       // std::string::assign(x, pos, n)
constexpr std::uintptr_t kConcatString = 0x004077f0;       // operator+(string, string) (fastcall result, left; right)
constexpr std::uintptr_t kConcatText = 0x00401c70;         // operator+(string, text) (fastcall result, left; text)
constexpr std::uintptr_t kStringFromTextN = 0x00401a10;    // std::string::string(text, n)
constexpr std::uintptr_t kLoadSaveGame = 0x00432b00;       // GameSettings::LoadSaveGame(path, b)
constexpr std::uintptr_t kNewGame = 0x00431ab0;            // GameSettings::NewGame (13 arguments)
constexpr std::uintptr_t kIsSavegame = 0x004373c0;         // GameSettings::IsSavegame
constexpr std::uintptr_t kRequestCreateSessionTcp = 0x00467c80;  // CMenuSharedData::RequestCreateSessionTCP
constexpr std::uintptr_t kRequestCreateSession = 0x00467900;     // CMenuSharedData::RequestCreateSession
constexpr std::uintptr_t kPostCommand = 0x00416140;        // CScreenElement::PostCommand(command, b)

constexpr std::uint32_t kPromptLadder = 10;
constexpr std::uint32_t kPromptFreeGame = 11;
constexpr std::uint32_t kWholeString = 0xffffffffu;
constexpr std::int32_t kNoTeamValue = -1;
constexpr std::uint32_t kCommandClose = 2;

#pragma pack(push, 1)
struct SetupOkFields {
    std::uint8_t unk0000[0xc0];
    std::uint32_t drawThread;    // +0xc0 Menus::CDrawThread*
    std::uint32_t shared;        // +0xc4 CMenuSharedData*
    std::uint8_t unk00c8[0x31b0 - 0xc8];
    std::uint32_t value31b0;     // +0x31b0 (cleared when not a savegame)
    std::uint8_t unk31b4[3];
    std::uint8_t ladder;         // +0x31b7
    std::uint32_t dropdown14c8;  // +0x31b8
    std::uint32_t dropdown1b58;  // +0x31bc the team value's source
    std::uint8_t unk31c0[4];
    std::uint8_t eitherChecked;  // +0x31c4
    std::uint8_t checked1284;    // +0x31c5
    std::uint8_t unk31c6[0x12];
    std::uint32_t dropdown400;   // +0x31d8
    std::uint32_t dropdownAd0;   // +0x31dc
    std::uint8_t checked1318;    // +0x31e0
    std::uint8_t unk31e1;
    std::uint8_t checked13ac;    // +0x31e2
    std::uint8_t unk31e3;
    std::uint32_t value31e4;     // +0x31e4
    std::uint8_t teamsA[0x1c];   // +0x31e8 PtrVector (+ step)
    std::uint8_t teamsB[0x1c];   // +0x3204 PtrVector (+ step)
    String mapFolder;            // +0x3220
    String mapName;              // +0x3230
    String gameName;             // +0x3240
    std::uint8_t unk3250[0x78];
    std::uint32_t value32c8;     // +0x32c8
};
#pragma pack(pop)
static_assert(offsetof(SetupOkFields, value31b0) == 0x31b0);
static_assert(offsetof(SetupOkFields, ladder) == 0x31b7);
static_assert(offsetof(SetupOkFields, eitherChecked) == 0x31c4);
static_assert(offsetof(SetupOkFields, dropdown400) == 0x31d8);
static_assert(offsetof(SetupOkFields, checked13ac) == 0x31e2);
static_assert(offsetof(SetupOkFields, value31e4) == 0x31e4);
static_assert(offsetof(SetupOkFields, teamsB) == 0x3204);
static_assert(offsetof(SetupOkFields, mapFolder) == 0x3220);
static_assert(offsetof(SetupOkFields, gameName) == 0x3240);
static_assert(offsetof(SetupOkFields, value32c8) == 0x32c8);

constexpr std::size_t kSharedOnline = 0x15c;  // CMenuSharedData::online (menu_shared_layout.h)

std::uint32_t Ptr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

void DestroyString(String* s) {
    CallThis(kStringErase, s, 0u, msvc6::detail::Npos());
    CallThis(kStringTidy, s, 1u);
}

// `target` (empty) = text, through string(text) and a substring copy.
void AssignTextThroughCopies(String* target, const char* text) {
    String made;
    String copy;
    std::uint8_t allocator = 0;
    std::memset(&made, 0, sizeof(made));
    std::memset(&copy, 0, sizeof(copy));
    const std::uint32_t first = CallThis(kStringFromText, &made, text, &allocator);
    const std::uint32_t second = CallThis(kStringSubstr, &copy, first, 0u, kWholeString, &allocator);
    CallThis(kStringAssign, target, second, 0u, msvc6::detail::Npos());
    CallThis(kStringTidy, &copy, 1u);
    CallThis(kStringTidy, &made, 1u);
}

std::uint32_t Concat(std::uintptr_t fn, String* result, const void* left, std::uint32_t right) {
    using Fn = std::uint32_t(__fastcall*)(String*, const void*, std::uint32_t);
    return reinterpret_cast<Fn>(fn)(result, left, right);
}

// The saved multiplayer game (0x488442). Returns LoadSaveGame's result.
std::uint32_t LoadSavedGame(SetupOkFields* dialog) {
    String folder;
    std::memset(&folder, 0, sizeof(folder));
    CallThis(kStringTidy, &folder, 0u);
    AssignTextThroughCopies(&folder, texts::kSaveMultiPath.c_str());
    String withFolder;
    String path;
    std::memset(&withFolder, 0, sizeof(withFolder));
    std::memset(&path, 0, sizeof(path));
    const std::uint32_t first = Concat(kConcatString, &withFolder, &g_gameFolder, Ptr(&folder));
    Concat(kConcatString, &path, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(first)),
           Ptr(&dialog->mapName));
    const std::uint32_t result = CallThis(kLoadSaveGame, g_gameSettings.address(), &path, 1u);
    DestroyString(&path);
    DestroyString(&withFolder);
    DestroyString(&folder);
    return result;
}

// A new game (0x48865f).
void StartNewGame(SetupOkFields* dialog, std::uint32_t teamValue) {
    String withSlash;
    String path;
    std::memset(&withSlash, 0, sizeof(withSlash));
    std::memset(&path, 0, sizeof(path));
    const std::uint32_t first = Concat(kConcatText, &withSlash, &dialog->mapFolder, Ptr(texts::kBackslash.c_str()));
    const std::uint32_t pathAt =
        Concat(kConcatString, &path, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(first)),
               Ptr(&dialog->mapName));
    const auto withLow = [](std::uint32_t upper, std::uint8_t low) { return (upper & 0xffffff00u) | low; };
    const std::uint32_t notLadder = withLow(Ptr(dialog->teamsA), dialog->ladder == 0 ? 1 : 0);
    const std::uint32_t either = withLow(Ptr(dialog->teamsB), dialog->eitherChecked);
    const std::uint32_t checked1284 = withLow(dialog->value31b0, dialog->checked1284);
    const std::uint32_t checked1318 = withLow(dialog->value31e4, dialog->checked1318);
    const std::uint32_t checked13ac = withLow(pathAt, dialog->checked13ac);
    using NewGameFn = std::uint32_t(__fastcall*)(std::uint32_t, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                                 std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                                 std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                                 std::uint32_t, std::uint32_t);
    reinterpret_cast<NewGameFn>(kNewGame)(
        static_cast<std::uint32_t>(g_gameSettings.address()), nullptr, notLadder, either, checked1284,
        Ptr(dialog->teamsA), Ptr(dialog->teamsB), dialog->value31b0, pathAt, teamValue, dialog->dropdown400,
        dialog->dropdownAd0, checked1318, checked13ac, dialog->value31e4);
    DestroyString(&path);
    DestroyString(&withSlash);
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnOk(std::uintptr_t self, void* edx, std::uint32_t sender);
using OnOkFn = decltype(&CGameSetupDialog_OnOk);

S3RE_HOOK_UNVERIFIED(0x00488300, CGameSetupDialog_OnOk, OnOkFn, Original_CGameSetupDialog_OnOk, CGameSetupDialog_OnOk);

// Purpose: the OK button of the game setup dialog: checks the settings and
// the CD, then starts the new (or saved) multiplayer game and asks the net
// thread to host it, and closes the dialog.
std::uint32_t __fastcall CGameSetupDialog_OnOk(std::uintptr_t self, void*, std::uint32_t) {
    const std::uint32_t valid = CallThis(kValidate, self);
    if (static_cast<std::uint8_t>(valid) == 0) {
        return valid;
    }
    CallThis(kReadControls, self);
    auto* dialog = reinterpret_cast<SetupOkFields*>(self);
    std::uint32_t lock = 0;
    CallThis(kLockConstruct, &lock, CallThis(kGetLock, dialog->shared));

    // The CD prompt (0x488344).
    const std::uint32_t kind = dialog->ladder != 0 ? kPromptLadder : kPromptFreeGame + (dialog->checked1318 != 0 ? 1 : 0);
    String answer;
    std::memset(&answer, 0, sizeof(answer));
    const std::uint32_t got = CallThis(kPromptForCD, dialog->drawThread, &answer, kind, 1u);
    const bool answered = CallThis(kCompareText, got, texts::kEmpty.c_str()) != 0;
    DestroyString(&answer);
    if (answered) {
        const std::int32_t teamValue = (dialog->dropdown14c8 == 0 && dialog->value32c8 != 0)
                                           ? static_cast<std::int32_t>(dialog->dropdown1b58)
                                           : kNoTeamValue;
        const String* const savedMulti = &g_mapDirSavedMulti;
        const char* const text = savedMulti->ptr != nullptr ? savedMulti->ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
        const bool savedGame =
            CallThis(kCompareChars, &dialog->mapFolder, 0u, dialog->mapFolder.len, text, savedMulti->len) == 0;
        bool started = true;
        if (savedGame) {
            started = LoadSavedGame(dialog) == 0;
        } else {
            StartNewGame(dialog, static_cast<std::uint32_t>(teamValue));
        }
        if (started) {
            // 0x48856c
            if (static_cast<std::uint8_t>(CallThis(kIsSavegame, g_gameSettings.address())) == 0) {
                dialog->value31b0 = 0;
            }
            if (dialog->ladder == 0) {
                const std::uintptr_t shared = dialog->shared;
                String password;
                std::memset(&password, 0, sizeof(password));
                if (*reinterpret_cast<const std::uint8_t*>(shared + kSharedOnline) != 0) {
                    CallThis(kStringTidy, &password, 0u);
                    AssignTextThroughCopies(&password, texts::kEmpty.c_str());
                    CallThis(kRequestCreateSessionTcp, shared, &dialog->gameName, &password);
                } else {
                    CallThis(kStringFromTextN, &password, texts::kEmpty.c_str(), kWholeString);
                    CallThis(kRequestCreateSession, shared, &dialog->gameName, &password);
                }
                DestroyString(&password);
            }
            CallThis(kPostCommand, ElementAt(self + 4), kCommandClose, 0u);
        }
    }
    return CallThis(kLockDestroy, &lock);
}

// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h; b3-part4, written, not
// run yet): the dialog's fields in the scene (the map folder "Save\Multi"
// or another text, the ladder flag, the checks), its element through a
// vbptr; the shared data in the scene (online random). Recording stubs:
// Validate (AL random), ReadControls, GetLock, CLock, PromptForCD (an empty
// or non-empty answer in its result), LoadSaveGame (0 or not), IsSavegame,
// both RequestCreateSession, PostCommand. NewGame has its own recorder that
// keeps only the low byte of its five byte arguments (their upper bytes are
// register leftovers, one a stack address). The string functions run for
// real. Compared: EAX, the scene, the heap, the calls and the NewGame calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;   // the fields up to +0x32cc: scene 0x33cc
constexpr std::size_t kShared = 0x3500;
constexpr std::size_t kVbTable = 0x3700;
constexpr std::size_t kElement = 0x3800;
constexpr std::size_t kTextBuffers = 0x3d00;

std::vector<std::vector<std::uint32_t>> g_newGameCalls;

std::uint32_t __fastcall NewGameRecorder(std::uint32_t self, void*, std::uint32_t a1, std::uint32_t a2,
                                         std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                         std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10,
                                         std::uint32_t a11, std::uint32_t a12, std::uint32_t a13) {
    const auto* path = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(a7));
    std::vector<std::uint32_t> call{self, a1 & 0xff, a2 & 0xff, a3 & 0xff, scene::Norm(a4), scene::Norm(a5), a6,
                                    a8, a9, a10, a11 & 0xff, a12 & 0xff, a13, path->len};
    for (std::uint32_t i = 0; path->ptr != nullptr && i < path->len; ++i) {
        call.push_back(static_cast<std::uint8_t>(path->ptr[i]));
    }
    g_newGameCalls.push_back(call);
    return 0;
}

void PutText(std::uint8_t* s, std::size_t at, std::size_t buffer, const char* text) {
    auto* str = reinterpret_cast<String*>(s + at);
    std::memset(str, 0, sizeof(String));
    const std::uint32_t length = static_cast<std::uint32_t>(std::strlen(text));
    if (length != 0) {
        s[buffer] = 1;  // shared once: the string functions copy before writing
        std::memcpy(s + buffer + 1, text, length + 1);
        str->ptr = reinterpret_cast<char*>(s + buffer + 1);
        str->len = length;
        str->res = length;
    }
}

void Compare(test::Context& ctx, OnOkFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kValidate, 0>().This<kReadControls, 0>().This<kGetLock, 0>().This<kLockConstruct, 1>();
    stubs.This<kLockDestroy, 0>().This<kPromptForCD, 3>().This<kLoadSaveGame, 2>().This<kIsSavegame, 0>();
    stubs.This<kRequestCreateSessionTcp, 2>().This<kRequestCreateSession, 2>().This<kPostCommand, 2>();
    test::ScopedJump newGame(kNewGame, reinterpret_cast<const void*>(&NewGameRecorder));
    dt::Ctl().outputArgs[kPromptForCD] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kPromptForCD) {
            auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
            std::memset(s, 0, sizeof(String));
            if (!rng.Chance(1, 4)) {
                std::uint8_t* buffer = scene::ScenePtr(kTextBuffers);
                buffer[0] = 1;
                std::memcpy(buffer + 1, "CD", 3);
                s->ptr = reinterpret_cast<char*>(buffer + 1);
                s->len = 2;
                s->res = 2;
            }
            *eax = args[0];
            return true;
        }
        if (id == kValidate) {
            *eax = rng.Chance(1, 6) ? 0x1200u : 0x1201u;
            return true;
        }
        if (id == kLoadSaveGame) {
            *eax = rng.Chance(1, 2) ? 0u : 1u;
            return true;
        }
        if (id == kIsSavegame) {
            *eax = rng.Chance(1, 2) ? 0x3300u : 0x3301u;
            return true;
        }
        return false;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    String* const folder = &g_gameFolder;
    String savedFolder;
    std::memcpy(&savedFolder, folder, sizeof(String));
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0xc4, scene::SceneAt(kShared));
        s[kShared + kSharedOnline] = static_cast<std::uint8_t>(fill.Chance(1, 2) ? 0 : 1);
        s[kThis + 0x31b7] = static_cast<std::uint8_t>(fill.Chance(1, 4) ? 1 : 0);
        scene::Put32(kThis + 0x31b8, fill.Chance(1, 2) ? 0 : fill.Next32());
        scene::Put32(kThis + 0x32c8, fill.Chance(1, 2) ? 0 : fill.Next32());
        PutText(s, kThis + 0x3220, 0x3a00, fill.Chance(1, 2) ? "Save\\Multi" : "Map\\User");
        PutText(s, kThis + 0x3230, 0x3a40, "map.map");
        PutText(s, kThis + 0x3240, 0x3a80, "game");
        scene::Put32(kThis + 4, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(kElement - (kThis + 4)));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        std::memset(folder, 0, sizeof(String));
        g_newGameCalls.clear();
        const scene::Result r1 =
            dt::RunCase(initial, options, -1, [&] { return Original_CGameSetupDialog_OnOk(self, nullptr, 0); });
        const auto calls1 = g_newGameCalls;
        std::memset(folder, 0, sizeof(String));
        g_newGameCalls.clear();
        const scene::Result r2 = dt::RunCase(initial, options, -1, [&] { return ours(self, nullptr, 0); });
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "GameSetupOk", i) || !S3RE_EXPECT(calls1 == g_newGameCalls)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    std::memcpy(folder, &savedFolder, sizeof(String));
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
}

// Wrong: the ladder game also asks the net thread to host.
std::uint32_t __fastcall WrongOnOk(std::uintptr_t self, void* edx, std::uint32_t sender) {
    auto* dialog = reinterpret_cast<SetupOkFields*>(self);
    const std::uint8_t saved = dialog->ladder;
    dialog->ladder = 0;
    const std::uint32_t result = CGameSetupDialog_OnOk(self, edx, sender);
    dialog->ladder = saved;
    return result;
}

}  // namespace

S3RE_TEST(GameSetupOk_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_OnOk, 2000);
}

S3RE_TEST(GameSetupOk_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnOk, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
