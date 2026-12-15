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
// Unwinding (funcinfo 0x6790b0, 23 states: the lock and the five frame
// strings, reused per branch): mirrored in a __finally (kUnwindMap, OkFrame).
// Known difference (uninitialized stack, docs/reimplementation_notes.md):
// the allocator bytes of the frame strings (the folder, the password) are
// never-written frame bytes of the original (esp+0xe / esp+0xf, the padding
// beside them too); ours are 0. The strings are freed before the function
// returns and the allocator is an empty object, so nothing can observe it.

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/game_settings_new_game.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_create_tcp.cpp
std::uint32_t __fastcall CMenuSharedData_RequestCreateSessionTCP(MenuSharedData* self, void*, std::uint32_t gameName,
                                                                 std::uint32_t playerName);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/menu_shared_requests.cpp
std::uint32_t __fastcall CMenuSharedData_RequestCreateSession(MenuSharedData* self, void*, const msvc6::String* gameName,
                                                              const msvc6::String* password);
// ui/game_settings_access.cpp
std::uint8_t __fastcall GameSettings_IsSavegame(const GameSettings* self, void*);
// ui/game_settings_load.cpp
std::uint32_t __fastcall GameSettings_LoadSaveGame(GameSettings* self, void*, const msvc6::String* path,
                                                   std::uint32_t multiplayer);
// ui/game_setup_read_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void*);
// ui/game_setup_validate.cpp
std::uint32_t __fastcall CGameSetupDialog_Validate(std::uintptr_t self, void*);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kValidate = 0x0048abd0;           // CGameSetupDialog::Validate
constexpr std::uintptr_t kReadControls = 0x00488ac0;       // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kGetLock = 0x004672d0;            // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;      // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;        // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kPromptForCD = S3RE_CODE(0x00497040, CDrawThread_PromptForCD);        // Menus::CDrawThread::PromptForCD(result, kind, b)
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
S3RE_CODE_CONSTANT std::uintptr_t kLoadSaveGame = S3RE_CODE(0x00432b00, GameSettings_LoadSaveGame);       // GameSettings::LoadSaveGame(path, b)
constexpr std::uintptr_t kNewGame = 0x00431ab0;            // GameSettings::NewGame (13 arguments)
constexpr std::uintptr_t kIsSavegame = 0x004373c0;         // GameSettings::IsSavegame
S3RE_CODE_CONSTANT std::uintptr_t kRequestCreateSessionTcp = S3RE_CODE(0x00467c80, CMenuSharedData_RequestCreateSessionTCP);  // CMenuSharedData::RequestCreateSessionTCP
S3RE_CODE_CONSTANT std::uintptr_t kRequestCreateSession = S3RE_CODE(0x00467900, CMenuSharedData_RequestCreateSession);     // CMenuSharedData::RequestCreateSession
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

constexpr std::uintptr_t kStringDestroy = 0x00401b60;  // std::string::~string (unwind)
constexpr std::uintptr_t kStringTidyBuilt = 0x00401d20;  // std::string::_Tidy(true), no argument (unwind)

// The original's frame objects (funclet ebp offsets; the strings are reused
// for different purposes in different branches).
struct OkFrame {
    std::uint32_t lock;  // ebp-0x60 Win32::CLock
    String s5c;          // ebp-0x5c the CD answer, the "Save\Multi" folder, the password
    String s4c;          // ebp-0x4c the saved game's path, folder + "\"
    String s3c;          // ebp-0x3c folder + "Save\Multi\", the new game's path
    String s2c;          // ebp-0x2c string(text) copy (password)
    String s1c;          // ebp-0x1c string(text) (folder), its copy (password)
};

// The unwind map (funcinfo 0x6790b0, 23 states).
enum class UnwindAction : std::uint8_t { kLock, kDestroy, kTidy };
struct UnwindEntry {
    std::int8_t toState;
    UnwindAction action;
    String OkFrame::*string;
};
constexpr UnwindEntry kUnwindMap[] = {
    {-1, UnwindAction::kLock, nullptr},           //  0 0x63e6b0 ~CLock
    {0, UnwindAction::kDestroy, &OkFrame::s5c},   //  1 0x63e6b8
    {0, UnwindAction::kTidy, &OkFrame::s5c},      //  2 0x63e6c0
    {0, UnwindAction::kTidy, &OkFrame::s5c},      //  3 0x63e6c8
    {3, UnwindAction::kTidy, &OkFrame::s1c},      //  4 0x63e6d0
    {4, UnwindAction::kTidy, &OkFrame::s2c},      //  5 0x63e6d8
    {0, UnwindAction::kDestroy, &OkFrame::s5c},   //  6 0x63e6e0
    {6, UnwindAction::kDestroy, &OkFrame::s3c},   //  7 0x63e6e8
    {7, UnwindAction::kDestroy, &OkFrame::s4c},   //  8 0x63e6f0
    {7, UnwindAction::kTidy, &OkFrame::s4c},      //  9 0x63e6f8
    {6, UnwindAction::kTidy, &OkFrame::s3c},      // 10 0x63e700
    {0, UnwindAction::kTidy, &OkFrame::s5c},      // 11 0x63e708
    {0, UnwindAction::kDestroy, &OkFrame::s4c},   // 12 0x63e738
    {12, UnwindAction::kDestroy, &OkFrame::s3c},  // 13 0x63e740
    {12, UnwindAction::kTidy, &OkFrame::s3c},     // 14 0x63e748
    {0, UnwindAction::kTidy, &OkFrame::s4c},      // 15 0x63e750
    {0, UnwindAction::kTidy, &OkFrame::s5c},      // 16 0x63e710
    {16, UnwindAction::kTidy, &OkFrame::s2c},     // 17 0x63e718
    {17, UnwindAction::kTidy, &OkFrame::s1c},     // 18 0x63e720
    {0, UnwindAction::kDestroy, &OkFrame::s5c},   // 19 0x63e728
    {0, UnwindAction::kTidy, &OkFrame::s5c},      // 20 0x63e730
    {0, UnwindAction::kDestroy, &OkFrame::s5c},   // 21 0x63e758
    {0, UnwindAction::kTidy, &OkFrame::s5c},      // 22 0x63e760
};

void UnwindOk(OkFrame& frame, int state) {
    while (state >= 0) {
        const UnwindEntry& entry = kUnwindMap[state];
        switch (entry.action) {
        case UnwindAction::kLock:
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &frame.lock);
            break;
        case UnwindAction::kDestroy:
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &(frame.*entry.string));
            break;
        case UnwindAction::kTidy:
            CallThis(S3RE_CALL(kStringTidyBuilt, msvc6::String_TidyFree), &(frame.*entry.string));
            break;
        }
        state = entry.toState;
    }
}

// An empty string (_Tidy(false)) with allocator byte 0: the original's is
// an uninitialized frame byte (esp+0xe / esp+0xf; the string is freed
// before the function returns: docs/reimplementation_notes.md).
void StartEmpty(String* s) {
    std::memset(s, 0, sizeof(String));
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 0u);
}

template <typename F>
std::uint32_t Concat(F fn, String* result, const void* left, std::uint32_t right) {
    using Fn = std::uint32_t(__fastcall*)(String*, const void*, std::uint32_t);
    return reinterpret_cast<Fn>(fn)(result, left, right);
}

// `target` (empty, state `targetState`) = text, through string(text) into
// `made` and a substring copy into `copy` (states madeState, copyState).
void AssignTextThroughCopies(String* target, String* made, String* copy, const char* text, volatile int& state,
                             int madeState, int copyState) {
    std::uint8_t allocator = 0;
    std::memset(made, 0, sizeof(String));
    std::memset(copy, 0, sizeof(String));
    const std::uint32_t first = CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), made, text, &allocator);
    state = madeState;
    const std::uint32_t second =
        CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), copy, first, 0u, kWholeString, &allocator);
    state = copyState;
    CallThis(S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr), target, second, 0u, msvc6::detail::Npos());
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), copy, 1u);
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), made, 1u);
}

// erase() at `erasingState`, then _Tidy(true) at `afterState`.
void DestroyString(String* s, volatile int& state, int erasingState, int afterState) {
    state = erasingState;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0u, msvc6::detail::Npos());
    state = afterState;
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1u);
}

// The saved multiplayer game (0x488442). Returns LoadSaveGame's result.
std::uint32_t LoadSavedGame(SetupOkFields* dialog, OkFrame& frame, volatile int& state) {
    StartEmpty(&frame.s5c);
    state = 3;
    AssignTextThroughCopies(&frame.s5c, &frame.s1c, &frame.s2c, texts::kSaveMultiPath.c_str(), state, 4, 5);
    state = 6;
    std::memset(&frame.s3c, 0, sizeof(String));
    std::memset(&frame.s4c, 0, sizeof(String));
    const std::uint32_t first =
        Concat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &frame.s3c, &g_gameFolder, Ptr(&frame.s5c));
    state = 7;
    Concat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &frame.s4c,
           reinterpret_cast<const void*>(static_cast<std::uintptr_t>(first)), Ptr(&dialog->mapName));
    state = 8;
    const std::uint32_t result =
        CallThis(S3RE_CALL(kLoadSaveGame, GameSettings_LoadSaveGame), g_gameSettings.address(), &frame.s4c, 1u);
    DestroyString(&frame.s4c, state, 9, 9);
    DestroyString(&frame.s3c, state, 10, 10);
    DestroyString(&frame.s5c, state, 11, 0);
    return result;
}

// A new game (0x48865f).
void StartNewGame(SetupOkFields* dialog, std::uint32_t teamValue, OkFrame& frame, volatile int& state) {
    std::memset(&frame.s4c, 0, sizeof(String));
    std::memset(&frame.s3c, 0, sizeof(String));
    const std::uint32_t first = Concat(S3RE_CALL(kConcatText, msvc6::String_ConcatChars), &frame.s4c,
                                       &dialog->mapFolder, Ptr(texts::kBackslash.c_str()));
    state = 12;
    const std::uint32_t pathAt =
        Concat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &frame.s3c,
               reinterpret_cast<const void*>(static_cast<std::uintptr_t>(first)), Ptr(&dialog->mapName));
    state = 13;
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
    S3RE_CALL_TOOLED(0x00431ab0, Hooked_GameSettings_NewGame, NewGameFn)(
        static_cast<std::uint32_t>(g_gameSettings.address()), nullptr, notLadder, either, checked1284,
        Ptr(dialog->teamsA), Ptr(dialog->teamsB), dialog->value31b0, pathAt, teamValue, dialog->dropdown400,
        dialog->dropdownAd0, checked1318, checked13ac, dialog->value31e4);
    DestroyString(&frame.s3c, state, 14, 14);
    DestroyString(&frame.s4c, state, 15, 0);
}

// Asks the net thread to host the game (0x488584).
void CreateSession(SetupOkFields* dialog, OkFrame& frame, volatile int& state) {
    const std::uintptr_t shared = dialog->shared;
    if (*reinterpret_cast<const std::uint8_t*>(shared + kSharedOnline) != 0) {
        StartEmpty(&frame.s5c);
        state = 16;
        AssignTextThroughCopies(&frame.s5c, &frame.s2c, &frame.s1c, texts::kEmpty.c_str(), state, 17, 18);
        state = 19;
        CallThis(S3RE_CALL(kRequestCreateSessionTcp, CMenuSharedData_RequestCreateSessionTCP), shared,
                 &dialog->gameName, &frame.s5c);
        DestroyString(&frame.s5c, state, 20, 0);
    } else {
        std::memset(&frame.s5c, 0, sizeof(String));
        CallThis(S3RE_CALL(kStringFromTextN, msvc6::String_FromChars), &frame.s5c, texts::kEmpty.c_str(), kWholeString);
        state = 21;
        CallThis(S3RE_CALL(kRequestCreateSession, CMenuSharedData_RequestCreateSession), shared, &dialog->gameName,
                 &frame.s5c);
        DestroyString(&frame.s5c, state, 22, 0);
    }
}

// Everything under the menu lock (0x488344), at EH state 0 and above.
void OkUnderLock(std::uintptr_t self, SetupOkFields* dialog, OkFrame& frame, volatile int& state) {
    // The CD prompt.
    const std::uint32_t kind = dialog->ladder != 0 ? kPromptLadder : kPromptFreeGame + (dialog->checked1318 != 0 ? 1 : 0);
    std::memset(&frame.s5c, 0, sizeof(String));
    const std::uint32_t got =
        CallThis(S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD), dialog->drawThread, &frame.s5c, kind, 1u);
    state = 1;
    const bool answered = CallThis(S3RE_CALL(kCompareText, msvc6::String_CompareText), got, texts::kEmpty.c_str()) != 0;
    DestroyString(&frame.s5c, state, 2, 0);
    if (!answered) {
        return;
    }
    const std::int32_t teamValue = (dialog->dropdown14c8 == 0 && dialog->value32c8 != 0)
                                       ? static_cast<std::int32_t>(dialog->dropdown1b58)
                                       : kNoTeamValue;
    const String* const savedMulti = &g_mapDirSavedMulti;
    const char* const text =
        savedMulti->ptr != nullptr ? savedMulti->ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
    const bool savedGame = CallThis(S3RE_CALL(kCompareChars, msvc6::String_CompareChars), &dialog->mapFolder, 0u,
                                    dialog->mapFolder.len, text, savedMulti->len) == 0;
    if (savedGame) {
        if (LoadSavedGame(dialog, frame, state) != 0) {
            return;
        }
    } else {
        StartNewGame(dialog, static_cast<std::uint32_t>(teamValue), frame, state);
    }
    // 0x48856c
    if (static_cast<std::uint8_t>(
            CallThis(S3RE_CALL(kIsSavegame, GameSettings_IsSavegame), g_gameSettings.address())) == 0) {
        dialog->value31b0 = 0;
    }
    if (dialog->ladder == 0) {
        CreateSession(dialog, frame, state);
    }
    CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), ElementAt(self + 4), kCommandClose, 0u);
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnOk(std::uintptr_t self, void* edx, std::uint32_t sender);
using OnOkFn = decltype(&CGameSetupDialog_OnOk);

S3RE_HOOK(0x00488300, CGameSetupDialog_OnOk, OnOkFn, Original_CGameSetupDialog_OnOk, CGameSetupDialog_OnOk);

// Purpose: the OK button of the game setup dialog: checks the settings and
// the CD, then starts the new (or saved) multiplayer game and asks the net
// thread to host it, and closes the dialog.
std::uint32_t __fastcall CGameSetupDialog_OnOk(std::uintptr_t self, void*, std::uint32_t) {
    const std::uint32_t valid = CallThis(S3RE_CALL(kValidate, CGameSetupDialog_Validate), self);
    if (static_cast<std::uint8_t>(valid) == 0) {
        return valid;
    }
    CallThis(S3RE_CALL(kReadControls, CGameSetupDialog_ReadControls), self);
    auto* dialog = reinterpret_cast<SetupOkFields*>(self);
    OkFrame frame;
    frame.lock = 0;
    volatile int state = -1;
    __try {
        CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &frame.lock,
                 CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), dialog->shared));
        state = 0;
        OkUnderLock(self, dialog, frame, state);
        state = -1;
    } __finally {
        if (AbnormalTermination()) {
            UnwindOk(frame, state);
        }
    }
    return CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &frame.lock);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h; b3-part4): the dialog's fields in the scene (the map folder "Save\Multi"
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
    // The strings built in the frame (the LoadSaveGame path, the session
    // password) are logged by contents: the original sets only their
    // allocator byte, the three padding bytes beside it are uninitialized
    // stack (docs/reimplementation_notes.md); the callees never read them.
    dt::Ctl().stringArgs[kLoadSaveGame] = 1;
    dt::Ctl().stringArgs[kRequestCreateSessionTcp] = 2;
    dt::Ctl().stringArgs[kRequestCreateSession] = 2;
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
        // Some cases make the n-th stub throw: the unwinding (the lock, the
        // frame strings) is compared too.
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(14)) : -1;
        const scene::Result r1 =
            dt::RunCase(initial, options, throwAt, [&] { return Original_CGameSetupDialog_OnOk(self, nullptr, 0); });
        const auto calls1 = g_newGameCalls;
        std::memset(folder, 0, sizeof(String));
        g_newGameCalls.clear();
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, 0); });
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "GameSetupOk", i) || !S3RE_EXPECT(calls1 == g_newGameCalls)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    std::memcpy(folder, &savedFolder, sizeof(String));
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
    dt::Ctl().stringArgs.clear();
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
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
