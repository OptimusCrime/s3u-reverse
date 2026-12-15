// The menu thread's screen switching (Menus::CDrawThread, Dirk\netdialogs.cpp;
// backlog round b3). thiscall, `this` the thread (layout in menus_layout.h)
// unless noted.
//
// OnResultMessage (0x00494260, CScreenElement slot 22; ECX = the element,
//   thread + 0x150; the thunk 0x49a450 forwards to it): a dialog ended
//   (message type 0x40, sent by 0x416140). The message (5 dwords, by value,
//   ret 0x14) goes on to the thread's result handler: slot 19
//   (OnMessageBoxResult) while a message box is shown (byte +0x134), slot 26
//   (OnModalDialogResult) while a modal dialog runs (+0x13c), otherwise the
//   handler of the menu state +0x104 (table below). EAX: the handler's; state
//   1: 1; a state without a handler: the state with AL = 0.
// SetActualScreen (0x00494550): (state, screen) ret 8: +0x104 = state; the
//   current screen (+0x100) is removed from the CScreen (+0x54, its slot 1
//   with the screen's element or 0) and deleted (its element's slot 0 with
//   1). Without a screen one is made for the state: 0 CMainMenu, 16 the
//   campaign (CCampaignDialog when the mission's CD prompt (PromptForCD
//   0x497040) gives a non-empty text, else state 0 and CMainMenu), 18
//   CLoadGameDialog, 19 CCreditsDialog, 22 CCampaignEndDialog; any other
//   state: assertion "No default for this state" (line 5473). +0x100 = the
//   screen; none: Win32::ThrowOutOfMemory("lpActualScreen", line 5478).
//   Then the CScreen's slot 0 with the new screen's element. EAX: slot 0's.
// OnGameLaunchResult (0x004955b0, slot 21; the result message by value, ret
//   0x14): code 1: back to where the launch dialog came from (+0x10c: 0 the
//   main menu in state 0, 2 a new CConnectionDialog in state 2, else a new
//   CLobbyDialog in state 7); code 13: a new CMainMenu, in state 2 (sic);
//   code 10: start the game: in single player a map with a briefing (chunk
//   11) gets a CBriefingDialog (state 21) with the texts of chunks 11 and 12
//   (or "" without chunk 12); otherwise (multiplayer, no briefing) when the
//   CD of g_cdTriedFirst is present: state 4 and ExitMenus(1). AL = 1; any
//   other code: AL = 0 (the rest of EAX is code - 13).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/stack_fill.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_logon_dialog.cpp
std::uintptr_t __fastcall CLogonDialog_Construct(std::uintptr_t self, void*, std::uintptr_t graphics,
                                                 std::uint32_t drawThread, std::uint32_t sharedData,
                                                 std::uint32_t unkCC, std::uint32_t prefill, const msvc6::String* name,
                                                 const msvc6::String* password, std::uint32_t remember,
                                                 std::uint32_t mostDerived);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
// msvc6/string.cpp
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_CampaignMissionCD(GameConfig*, void*, std::int32_t mission);
// framework/game_config_cd.cpp
msvc6::String* __fastcall GameConfig_GetCDVideoDirectory(const GameConfig* self, void*, msvc6::String* result,
                                                         std::int32_t which);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Byte6C(const GameConfig* self, void*);
std::uint32_t __fastcall GetMemberDword84(const void* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/briefing_dialog_construct.cpp
std::uintptr_t __fastcall CBriefingDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                    std::uint32_t drawThread, std::uint32_t text, std::uint32_t title,
                                                    std::uint32_t mostDerived);
// ui/game_settings_load.cpp
std::uint32_t __fastcall GameSettings_IsMultiplayer(GameSettings* self, void*);
// ui/menu_drawer_video.cpp
std::uint32_t __fastcall MenuDrawer_PlayVideo(game::menus::CDrawer* self, void*, const msvc6::String* file);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ExitMenus(menus::CDrawThread* self, void*, std::uint32_t code);
std::uint32_t __fastcall MenuDrawThread_IsCDPresent(menus::CDrawThread*, void*, std::uint32_t value);
std::uint32_t __fastcall MenuDrawThread_OnVideoFinished(menus::CDrawThread* self, void*);
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);
// ui/menu_thread_screens.cpp
std::uint32_t __fastcall MenuDrawThread_SetActualScreen(menus::CDrawThread* self, void*, std::uint32_t state,
                                                        std::uint32_t screen);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_dialog_globals.cpp
std::uint32_t __cdecl Dialog_Shutdown();

namespace {

using menus::CDrawThread;
using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kMainMenuConstruct = S3RE_CODE(0x00474010, CMainMenu_Construct);      // Menus::priv::CMainMenu::CMainMenu
S3RE_CODE_CONSTANT std::uintptr_t kCampaignConstruct = S3RE_CODE(0x00478b90, CCampaignDialog_Construct);      // Menus::priv::CCampaignDialog::CCampaignDialog
S3RE_CODE_CONSTANT std::uintptr_t kLoadGameConstruct = S3RE_CODE(0x0047a320, CLoadGameDialog_Construct);      // Menus::priv::CLoadGameDialog::CLoadGameDialog
S3RE_CODE_CONSTANT std::uintptr_t kCreditsConstruct = S3RE_CODE(0x004923d0, CCreditsDialog_Construct);       // Menus::priv::CCreditsDialog::CCreditsDialog
S3RE_CODE_CONSTANT std::uintptr_t kCampaignEndConstruct = S3RE_CODE(0x00476d60, CCampaignEndDialog_Construct);   // Menus::priv::CCampaignEndDialog::CCampaignEndDialog
constexpr std::uintptr_t kBriefingConstruct = 0x00479de0;      // Menus::priv::CBriefingDialog::CBriefingDialog
S3RE_CODE_CONSTANT std::uintptr_t kConnectionConstruct = S3RE_CODE(0x0047bf20, CConnectionDialog_Construct);    // Menus::priv::CConnectionDialog::CConnectionDialog
S3RE_CODE_CONSTANT std::uintptr_t kLobbyDialogConstruct = S3RE_CODE(0x0043e800, CLobbyDialog_Construct);   // Menus::priv::CLobbyDialog::CLobbyDialog
constexpr std::uintptr_t kCampaignMissionCD = 0x00413bf0;      // GameConfig::CampaignMissionCD
constexpr std::uintptr_t kPromptForCD = 0x00497040;            // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kAssertFailed = 0x006119b0;           // Win32::ThrowAssertmentFailed
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory
constexpr std::uintptr_t kSetActualScreen = 0x00494550;        // Menus::CDrawThread::SetActualScreen (ours, below)
constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;          // GameSettings::IsMultiplayer
constexpr std::uintptr_t kSettingsMapFile = 0x00412340;        // GetMemberDword84 (the GameSettings' map file)
constexpr std::uintptr_t kGetChunk = 0x004a60f0;               // Dirk::CMapFile::GetChunk
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;           // Dirk::CMapFile::ReleaseChunk
constexpr std::uintptr_t kIsCDPresent = 0x00497020;            // Menus::CDrawThread::IsCDPresent
constexpr std::uintptr_t kExitMenus = 0x00496c90;              // Menus::CDrawThread::ExitMenus

constexpr std::uint32_t kElementPart = 0x150;   // the thread's CScreenElement (virtual base)
constexpr std::uint32_t kScreenPart = 0x54;     // the thread's CScreen
constexpr std::uint32_t kNoDefaultLine = 5473;  // 0x1561
constexpr std::uint32_t kNoScreenLine = 5478;   // 0x1566

// Menu states (+0x104), as in menu_thread_members.cpp.
enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateQuit = 1,
    kStateConnection = 2,
    kStateGameLaunch = 3,
    kStateStartGame = 4,
    kStateLobby = 7,
    kStateCampaign = 16,
    kStateLoadGame = 18,
    kStateCredits = 19,
    kStateBriefing = 21,
    kStateCampaignEnd = 22,
};

// Thread vtable slots of the result handlers.
constexpr int kSlotMessageBoxResult = 19;
constexpr int kSlotModalDialogResult = 26;
constexpr int kNoHandler = -1;
constexpr int kHandled = -2;  // state 1: AL = 1 without a handler

// OnResultMessage's table (0x4944f4): the handler slot of each menu state
// 0..22.
constexpr int kResultSlot[23] = {
    14,          // 0 the main menu: OnMainMenuResult
    kHandled,    // 1
    20,          // 2 OnConnectionResult
    21,          // 3 OnGameLaunchResult
    kNoHandler,  // 4
    kNoHandler,  // 5
    22,          // 6
    23,          // 7 OnLobbyResult
    24,          // 8
    25,          // 9 OnGameSetupResult
    kNoHandler, kNoHandler, kNoHandler, kNoHandler,  // 10..13
    27,          // 14 OnGameEnded
    27,          // 15 OnGameEnded
    16,          // 16 OnCampaignResult
    15,          // 17 OnCampaignSelectResult
    18,          // 18 OnLoadGameResult
    28,          // 19 OnCreditsResult
    kNoHandler,  // 20
    17,          // 21 OnBriefingResult
    29,          // 22 OnCampaignEndResult
};

// Result codes (message +0xc).
constexpr std::uint32_t kResultBack = 1;
constexpr std::uint32_t kResultStart = 10;
constexpr std::uint32_t kResultMainMenu = 13;

constexpr std::uint32_t kOriginMainMenu = 0;
constexpr std::uint32_t kOriginConnection = 2;

// Map file chunks of a briefing.
constexpr std::uint32_t kChunkBriefing = 11;
constexpr std::uint32_t kChunkBriefingExtra = 12;
constexpr std::uint32_t kChunkTextOffset = 8;

// Dialog sizes (operator new).
constexpr std::uint32_t kMainMenuBytes = 0x98c;
constexpr std::uint32_t kCampaignBytes = 0xb0c;
constexpr std::uint32_t kLoadGameBytes = 0x934;
constexpr std::uint32_t kCreditsBytes = 0x1c8;
constexpr std::uint32_t kCampaignEndBytes = 0x178;
constexpr std::uint32_t kBriefingBytes = 0xac4;
constexpr std::uint32_t kConnectionBytes = 0x244;
constexpr std::uint32_t kLobbyDialogBytes = 0x60dc;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);
using Member5 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d, std::uint32_t e);
using MessageFn = Member5;

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
template <typename F>
std::uint32_t Call2(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Member2>(function)(self, nullptr, a, b);
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

CDrawThread* Thread(std::uintptr_t self) {
    return reinterpret_cast<CDrawThread*>(self);
}

// The CScreenElement virtual base of an object whose vbptr is at +4 (0 for
// no object).
std::uintptr_t ElementOf(std::uint32_t object) {
    if (object == 0) {
        return 0;
    }
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(static_cast<std::uintptr_t>(object) + 4);
    return object + 4 + vbtable[1];
}

std::uint32_t CallSlot1(std::uintptr_t object, int slot, std::uint32_t a) {
    const auto* vtable = *reinterpret_cast<const std::uintptr_t* const*>(object);
    return reinterpret_cast<Member1>(vtable[slot])(object, nullptr, a);
}

std::uint32_t CallSlot5(std::uintptr_t object, int slot, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                        std::uint32_t d, std::uint32_t e) {
    const auto* vtable = *reinterpret_cast<const std::uintptr_t* const*>(object);
    return reinterpret_cast<Member5>(vtable[slot])(object, nullptr, a, b, c, d, e);
}

// operator new + a constructor; the block is freed when the constructor
// throws (the original's unwind action), 0 when operator new fails.
struct Construction {
    std::uintptr_t constructor;
    std::uint32_t count;
    std::uint32_t args[5];
};

std::uint32_t RunConstructor(std::uint32_t block, const Construction& c) {
    switch (c.count) {
    case 2:
        return reinterpret_cast<Member2>(c.constructor)(block, nullptr, c.args[0], c.args[1]);
    case 3:
        return reinterpret_cast<Member3>(c.constructor)(block, nullptr, c.args[0], c.args[1], c.args[2]);
    case 4:
        return reinterpret_cast<Member4>(c.constructor)(block, nullptr, c.args[0], c.args[1], c.args[2], c.args[3]);
    default:
        return reinterpret_cast<Member5>(c.constructor)(block, nullptr, c.args[0], c.args[1], c.args[2], c.args[3],
                                                        c.args[4]);
    }
}

std::uint32_t NewObject(std::uint32_t size, const Construction& c) {
    const std::uint32_t block = Address(msvc6::GameOperatorNew(size));
    if (block == 0) {
        return 0;
    }
    std::uint32_t object = 0;
    __try {
        object = RunConstructor(block, c);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
        }
    }
    return object;
}

std::uint32_t SelfArg(std::uintptr_t self) {
    return static_cast<std::uint32_t>(self);
}

std::uint32_t NewMainMenu(std::uintptr_t self) {
    return NewObject(kMainMenuBytes, {kMainMenuConstruct, 3, {Thread(self)->resources, SelfArg(self), 1}});
}

// The campaign screen (state 16): the campaign dialog when the mission's CD
// prompt gives a text (0x4945e1), else the main menu in state 0.
std::uint32_t NewCampaignScreen(std::uintptr_t self) {
    CDrawThread* const thread = Thread(self);
    // CampaignMissionCD (mission) ret 4; PromptForCD (out, cd, 1) ret 0xc
    // (the 1 is pushed before CampaignMissionCD's argument, 0x4945e8).
    const std::uint32_t cd = Call1(S3RE_CALL(kCampaignMissionCD, GameConfig_CampaignMissionCD), g_config.address(),
                                   static_cast<std::uint32_t>(thread->unk144));
    String prompt{};
    const auto* answer = reinterpret_cast<const String*>(
        static_cast<std::uintptr_t>(reinterpret_cast<std::uint32_t>(S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD)(
            self, nullptr, reinterpret_cast<msvc6::String*>(Address(&prompt)), cd, 1))));
    // The inlined compare with "" (0x7a7868): only the length counts.
    const bool hasText = answer->len != 0;
    // The temporary's inlined erase and _Tidy(true).
    msvc6::detail::Erase(&prompt, 0, msvc6::detail::Npos());
    if (prompt.ptr != nullptr) {  // (the inlined _Tidy(true) tests the pointer)
        msvc6::detail::Release(prompt.ptr);
    }
    msvc6::detail::Clear(&prompt);
    if (hasText) {
        return NewObject(kCampaignBytes, {kCampaignConstruct, 4,
                                          {thread->resources, SelfArg(self),
                                           static_cast<std::uint32_t>(thread->unk144), 1}});
    }
    thread->menuState = kStateMainMenu;
    return NewMainMenu(self);
}

// SetActualScreen's default screens (jump table 0x494954, index table
// 0x49496c).
std::uint32_t DefaultScreen(std::uintptr_t self) {
    CDrawThread* const thread = Thread(self);
    switch (thread->menuState) {
    case kStateMainMenu:
        return NewMainMenu(self);
    case kStateCampaign:
        return NewCampaignScreen(self);
    case kStateLoadGame:
        return NewObject(kLoadGameBytes, {kLoadGameConstruct, 3, {thread->resources, SelfArg(self), 1}});
    case kStateCredits:
        return NewObject(kCreditsBytes, {kCreditsConstruct, 2, {thread->resources, 1}});
    case kStateCampaignEnd:
        return NewObject(kCampaignEndBytes, {kCampaignEndConstruct, 4,
                                             {thread->resources, SelfArg(self),
                                              static_cast<std::uint32_t>(thread->unk144), 1}});
    default:
        S3RE_CALL(kAssertFailed, Win32_ThrowAssertmentFailed)(texts::kNoDefaultForState.c_str(),
                                                              texts::kNetdialogsFile.c_str(), kNoDefaultLine);
        return 0;
    }
}

// A briefing text from a map chunk, built as the original does: a temporary
// string of the chunk's text, a copy of it (string(x, 0, npos)), assigned to
// `out`.
void AssignChunkText(String* out, const char* text) {
    String chunkText{};
    msvc6::String_Tidy(&chunkText, nullptr, 0);
    msvc6::String_AssignChars(&chunkText, nullptr, text, msvc6::detail::Length(text));
    String copy{};
    const std::uint8_t allocator = 0;
    msvc6::String_FromSubstr(&copy, nullptr, &chunkText, 0, 0xffffffffu, &allocator);
    msvc6::String_AssignSubstr(out, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&chunkText, nullptr, 1);
}

// Result 10 in single player with a briefing chunk: the briefing dialog
// (0x49567f).
void ShowBriefing(std::uintptr_t self, std::uint32_t map, std::uint32_t briefingChunk) {
    const std::uint32_t extraChunk = Call2(S3RE_CALL(kGetChunk, CMapFile_GetChunk), map, kChunkBriefingExtra, 0);
    const char* const briefingText =
        reinterpret_cast<const char*>(static_cast<std::uintptr_t>(briefingChunk + kChunkTextOffset));
    String briefing{};
    String extra{};
    if (extraChunk != 0) {
        bool built = false;
        const std::uint32_t block = Address(msvc6::GameOperatorNew(kBriefingBytes));
        std::uint32_t dialog = 0;
        if (block != 0) {
            msvc6::String_Tidy(&extra, nullptr, 0);
            AssignChunkText(&extra,
                            reinterpret_cast<const char*>(static_cast<std::uintptr_t>(extraChunk + kChunkTextOffset)));
            msvc6::String_Tidy(&briefing, nullptr, 0);
            AssignChunkText(&briefing, briefingText);
            built = true;
            CDrawThread* const thread = Thread(self);
            __try {
                dialog = S3RE_CALL(kBriefingConstruct, CBriefingDialog_Construct)(
                    block, nullptr, thread->resources, SelfArg(self), Address(&briefing), Address(&extra), 1);
            } __finally {
                if (AbnormalTermination()) {
                    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
                }
            }
        }
        Call2(S3RE_CALL(kSetActualScreen, MenuDrawThread_SetActualScreen), self, kStateBriefing, dialog);
        if (built) {
            msvc6::String_Erase(&briefing, nullptr, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&briefing, nullptr, 1);
            // The first string's erase is out of line, its _Tidy inlined.
            msvc6::String_Erase(&extra, nullptr, 0, msvc6::detail::Npos());
            if (extra.ptr != nullptr) {
                msvc6::detail::Release(extra.ptr);
            }
            msvc6::detail::Clear(&extra);
        }
        Call2(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk), map, kChunkBriefingExtra, 0);
        Call2(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk), map, kChunkBriefing, 0);
        return;
    }
    bool built = false;
    const std::uint32_t block = Address(msvc6::GameOperatorNew(kBriefingBytes));
    std::uint32_t dialog = 0;
    if (block != 0) {
        msvc6::String_Tidy(&extra, nullptr, 0);
        AssignChunkText(&extra, texts::kEmpty.c_str());
        msvc6::String_Tidy(&briefing, nullptr, 0);
        AssignChunkText(&briefing, briefingText);
        built = true;
        CDrawThread* const thread = Thread(self);
        __try {
            dialog = S3RE_CALL(kBriefingConstruct, CBriefingDialog_Construct)(
                block, nullptr, thread->resources, SelfArg(self), Address(&briefing), Address(&extra), 1);
        } __finally {
            if (AbnormalTermination()) {
                msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
            }
        }
    }
    Call2(S3RE_CALL(kSetActualScreen, MenuDrawThread_SetActualScreen), self, kStateBriefing, dialog);
    if (built) {
        msvc6::String_Erase(&briefing, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&briefing, nullptr, 1);
        msvc6::String_Erase(&extra, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&extra, nullptr, 1);
    }
    Call2(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk), map, kChunkBriefing, 0);
}

}  // namespace

// Purpose: A dialog of the menus ended: passes its result to the handler of
// the screen being shown (or of the message box / modal dialog on top).
std::uint32_t __fastcall MenuDrawThread_OnResultMessage(std::uintptr_t element, void*, std::uint32_t m0,
                                                        std::uint32_t m1, std::uint32_t m2, std::uint32_t m3,
                                                        std::uint32_t m4) {
    const std::uintptr_t self = element - kElementPart;
    CDrawThread* const thread = Thread(self);
    if (thread->unk134 != 0) {
        return CallSlot5(self, kSlotMessageBoxResult, m0, m1, m2, m3, m4);
    }
    if (thread->modal_depth != 0) {
        return CallSlot5(self, kSlotModalDialogResult, m0, m1, m2, m3, m4);
    }
    const std::uint32_t state = thread->menuState;
    const int slot = state < 23 ? kResultSlot[state] : kNoHandler;
    if (slot == kHandled) {
        return 1;  // EAX still holds the state, 1
    }
    if (slot == kNoHandler) {
        return state & 0xffffff00u;
    }
    return CallSlot5(self, slot, m0, m1, m2, m3, m4);
}

// Purpose: Switches the menus to another screen: closes the current one and
// shows the given one (or the default screen of the new menu state).
std::uint32_t __fastcall MenuDrawThread_SetActualScreen(menus::CDrawThread* self, void*, std::uint32_t state,
                                                        std::uint32_t screen) {
    CDrawThread* const thread = self;
    const std::uintptr_t screenPart = reinterpret_cast<std::uintptr_t>(self) + kScreenPart;
    thread->menuState = state;
    CallSlot1(screenPart, 1, static_cast<std::uint32_t>(ElementOf(thread->current_screen)));
    if (thread->current_screen != 0) {
        CallSlot1(ElementOf(thread->current_screen), 0, 1);
    }
    if (screen == 0) {
        screen = DefaultScreen(reinterpret_cast<std::uintptr_t>(self));
    }
    thread->current_screen = screen;
    if (screen == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kActualScreenPtr.c_str(),
                                                             texts::kNetdialogsFile.c_str(), kNoScreenLine);
    }
    return CallSlot1(screenPart, 0, static_cast<std::uint32_t>(ElementOf(thread->current_screen)));
}

// Purpose: The game launch dialog closed: back to where it came from, to the
// main menu, or start the game (through the map's briefing if it has one).
std::uint32_t __fastcall MenuDrawThread_OnGameLaunchResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                           std::uint32_t, std::uint32_t, std::uint32_t code,
                                                           std::uint32_t) {
    CDrawThread* const thread = self;
    switch (code) {
    case kResultBack:
        if (thread->lobby_origin == kOriginMainMenu) {
            self->SetActualScreen(kStateMainMenu, NewMainMenu(reinterpret_cast<std::uintptr_t>(self)));
        } else if (thread->lobby_origin == kOriginConnection) {
            const std::uint32_t dialog = NewObject(
                kConnectionBytes,
                {kConnectionConstruct, 4, {thread->resources, SelfArg(reinterpret_cast<std::uintptr_t>(self)), thread->unk0f0, 1}});
            self->SetActualScreen(kStateConnection, dialog);
        } else {
            const std::uint32_t dialog = NewObject(
                kLobbyDialogBytes,
                {kLobbyDialogConstruct, 4, {thread->resources, SelfArg(reinterpret_cast<std::uintptr_t>(self)), thread->unk0f0, 1}});
            self->SetActualScreen(kStateLobby, dialog);
        }
        return 1;
    case kResultMainMenu:
        self->SetActualScreen(kStateConnection,
              NewMainMenu(reinterpret_cast<std::uintptr_t>(self)));  // state 2, as the original
        return 1;
    case kResultStart: {
        if (static_cast<std::uint8_t>(
                Call0(S3RE_CALL(kIsMultiplayer, GameSettings_IsMultiplayer), g_gameSettings.address())) == 0) {
            const std::uint32_t map = Call0(S3RE_CALL(kSettingsMapFile, GetMemberDword84), g_gameSettings.address());
            const std::uint32_t briefingChunk = Call2(S3RE_CALL(kGetChunk, CMapFile_GetChunk), map, kChunkBriefing, 0);
            if (briefingChunk != 0) {
                ShowBriefing(reinterpret_cast<std::uintptr_t>(self), map, briefingChunk);
                return 1;
            }
        }
        if (static_cast<std::uint8_t>(self->IsCDPresent(static_cast<std::uint32_t>(g_cdTriedFirst))) != 0) {
            thread->menuState = kStateStartGame;
            self->ExitMenus(1);
        }
        return 1;
    }
    default:
        return (code - kResultMainMenu) & 0xffffff00u;
    }
}

// ---------------------------------------------------------------------------
// OnMainMenuResult (0x00494990, slot 14; the result message by value, ret
// 0x14): the main menu's buttons (jump table 0x4950dc, index table
// 0x49510c, by code - 1):
//   1 quit: state 1, ExitMenus(2).
//   3 / 4 a new CNationSelectDialog(resources, this, 0 / 1, 1) in state 17.
//   5 the Amazons' intro video: +0x108 = 17, state 10, Dialog::Shutdown on
//     the CScreen's element, CDrawer::PlayVideo(GetCDVideoDirectory(3) +
//     g_amazonsCampaignVideos[0]) on dynamic_cast<CDrawer>(+0x44); an error
//     code (its low word) gives OnVideoFinished and a message box
//     sprintf(text 0x900da, "%s (Error code %i)").
//   6 +0x144 = -1, lobby_origin = 0, a new CGameSetupDialog(resources,
//     this, +0xf0, 1, 1) in state 9.
//   7 +0x144 = -1, a new CConnectionDialog(resources, this, +0xf0, 1) in
//     state 2.
//   8 +0x144 = -1, a new CLogonDialog(resources, this, +0xf0,
//     GameConfig::Byte6C, 0, "", "", 0, 1) in state 6.
//   10 (a savegame loaded): when the CD (g_cdUnk14 & g_cdUnk1c) |
//     g_cdUnk20 is present: +0x144 = -1, state 4, ExitMenus(1).
//   22 +0x144 = -1, SetActualScreen(18, 0) (load game).
//   23 when the CD g_installedCd & g_cdUnk20 is present: +0x144 = 98, state
//     4, ExitMenus(1).
//   24 SetActualScreen(19, 0) (credits).
//   AL = 1; other codes AL = 0 (the rest of EAX: code - 1).
// Known differences: code 8 passes Byte6C as a dword whose upper bytes are
// frame leftovers in the original (0 in ours); the original's
// exception-handling frame destroys its
// local strings when a callee throws; ours leaks them then (a path where
// the game reports a fatal error).
// ---------------------------------------------------------------------------

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kNationSelectConstruct = S3RE_CODE(0x00476f10, CNationSelectDialog_Construct);  // Menus::priv::CNationSelectDialog::CNationSelectDialog
S3RE_CODE_CONSTANT std::uintptr_t kGameSetupConstruct = S3RE_CODE(0x00484410, CGameSetupDialog_Construct);     // Menus::priv::CGameSetupDialog::CGameSetupDialog
constexpr std::uintptr_t kLogonConstruct = 0x00438d70;         // Menus::priv::CLogonDialog::CLogonDialog
constexpr std::uintptr_t kDialogShutdown = 0x00416760;         // Dialog::Shutdown
constexpr std::uintptr_t kVideoDirectory = 0x00412c30;         // GameConfig::GetCDVideoDirectory
constexpr std::uintptr_t kConcatChars2 = 0x00437480;           // std::string::ConcatChars2 (fastcall)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;            // __RTDynamicCast (cdecl)
constexpr std::uintptr_t kPlayVideo = 0x004988d0;              // Menus::priv::CDrawer::PlayVideo
constexpr std::uintptr_t kVideoFinished = 0x00497c40;          // Menus::CDrawThread::OnVideoFinished
constexpr std::uintptr_t kTextAddress = 0x005faaa0;            // CGraphicsData::TextAddress
constexpr std::uintptr_t kSprintf = 0x0061f27e;                // the CRT's sprintf
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;         // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kConfigByte6C = 0x00412800;           // GameConfig::Byte6C

constexpr std::uint32_t kNationSelectBytes = 0xc00;
constexpr std::uint32_t kGameSetupBytes = 0x3304;
constexpr std::uint32_t kLogonBytes = 0x5b4;
constexpr std::uint32_t kStateLogon = 6;
constexpr std::uint32_t kStateGameSetup = 9;
constexpr std::uint32_t kStateVideo = 10;
constexpr std::uint32_t kStateNationSelect = 17;
constexpr std::uint32_t kAmazonsVideos = 3;  // GetCDVideoDirectory's argument
constexpr std::uint32_t kVideoErrorText = 0x900da;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::int32_t kNoMission = -1;
constexpr std::int32_t kAmazonsCampaignMission = 98;

// Main menu result codes (message +0xc).
enum MainMenuResult : std::uint32_t {
    kMainQuit = 1,
    kMainNewCampaign = 3,
    kMainNewCampaignAlt = 4,
    kMainAmazonsIntro = 5,
    kMainGameSetup = 6,
    kMainConnection = 7,
    kMainLogon = 8,
    kMainSavegameLoaded = 10,
    kMainLoadGame = 22,
    kMainAmazonsCampaign = 23,
    kMainCredits = 24,
};

void EraseAndFree(String* s) {
    msvc6::String_Erase(s, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// erase and the inlined _Tidy(true).
void EraseAndRelease(String* s) {
    msvc6::String_Erase(s, nullptr, 0, msvc6::detail::Npos());
    if (s->ptr != nullptr) {  // (the inlined _Tidy(true) tests the pointer)
        msvc6::detail::Release(s->ptr);
    }
    msvc6::detail::Clear(s);
}

template <typename F>
std::uint32_t CallCdecl5(F function, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d,
                         std::uint32_t e) {
    using Fn = std::uint32_t(__cdecl*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
    return reinterpret_cast<Fn>(function)(a, b, c, d, e);
}

// Code 5 (0x494a76): the Amazons' intro video.
void PlayAmazonsIntro(std::uintptr_t self) {
    CDrawThread* const thread = Thread(self);
    thread->unk108 = kStateNationSelect;
    thread->menuState = kStateVideo;
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(self + 0x58);
    Call0(S3RE_CALL(kDialogShutdown, Dialog_Shutdown), self + 0x58 + vbtable[1]);
    String directory{};
    String file{};
    const std::uint32_t built = Call2(S3RE_CALL(kVideoDirectory, GameConfig_GetCDVideoDirectory), g_config.address(),
                                      Address(&directory), kAmazonsVideos);
    const String* path = S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2)(
        &file, reinterpret_cast<const String*>(static_cast<std::uintptr_t>(built)), g_amazonsCampaignVideos.get()[0]);
    const std::uint32_t drawer = CallCdecl5(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast), thread->drawer, 0,
                                            type_descriptor::kCGameDrawer, type_descriptor::kMenusCDrawer, 0);
    const std::uint32_t code = Call1(S3RE_CALL(kPlayVideo, MenuDrawer_PlayVideo), drawer, Address(path));
    EraseAndRelease(&file);
    EraseAndRelease(&directory);
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    Call0(S3RE_CALL(kVideoFinished, MenuDrawThread_OnVideoFinished), self);
    const std::uint32_t errorText =
        Call2(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), thread->resources, kVideoErrorText, kAnyVariant);
    char text[0x800];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(text, texts::kVideoErrorFormat.c_str(), errorText, code);
    String message{};
    msvc6::String_Tidy(&message, nullptr, 0);
    AssignChunkText(&message, text);
    Call2(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), self, Address(&message), 1);
    EraseAndFree(&message);
}

// Code 8 (0x494e5d): the lobby logon.
void ShowLogon(std::uintptr_t self) {
    CDrawThread* const thread = Thread(self);
    thread->unk144 = kNoMission;
    const std::uint32_t flag = Call0(S3RE_CALL(kConfigByte6C, GameConfig_Byte6C), g_config.address()) & 0xff;
    String password{};
    String login{};
    bool built = false;
    std::uint32_t dialog = 0;
    const std::uint32_t block = Address(msvc6::GameOperatorNew(kLogonBytes));
    if (block != 0) {
        msvc6::String_Tidy(&password, nullptr, 0);
        AssignChunkText(&password, texts::kEmpty.c_str());
        msvc6::String_Tidy(&login, nullptr, 0);
        AssignChunkText(&login, texts::kEmpty.c_str());
        built = true;
        __try {
            dialog = S3RE_CALL(kLogonConstruct, game::ui::CLogonDialog_Construct)(
                block, nullptr, thread->resources, SelfArg(self), thread->unk0f0, flag, 0,
                reinterpret_cast<const msvc6::String*>(Address(&login)),
                reinterpret_cast<const msvc6::String*>(Address(&password)), 0, 1);
        } __finally {
            if (AbnormalTermination()) {
                msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
            }
        }
    }
    Call2(S3RE_CALL(kSetActualScreen, MenuDrawThread_SetActualScreen), self, kStateLogon, dialog);
    if (built) {
        EraseAndFree(&login);
        EraseAndFree(&password);
    }
}

// Codes 10 / 23: start the game when its CD is present.
void StartIfCD(std::uintptr_t self, std::uint32_t cd, std::int32_t mission) {
    if (static_cast<std::uint8_t>(Call1(S3RE_CALL(kIsCDPresent, MenuDrawThread_IsCDPresent), self, cd)) == 0) {
        return;
    }
    CDrawThread* const thread = Thread(self);
    thread->unk144 = mission;
    thread->menuState = kStateStartGame;
    Call1(S3RE_CALL(kExitMenus, MenuDrawThread_ExitMenus), self, 1);
}

}  // namespace

// Purpose: A main menu button was chosen: quit, the campaigns, the intro
// video, a new game, network play, loading a game or the credits.
std::uint32_t __fastcall MenuDrawThread_OnMainMenuResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                         std::uint32_t, std::uint32_t code, std::uint32_t) {
    CDrawThread* const thread = self;
    switch (code) {
    case kMainQuit:
        thread->menuState = kStateQuit;
        self->ExitMenus(2);
        return 1;
    case kMainNewCampaign:
    case kMainNewCampaignAlt: {
        const std::uint32_t variant = code == kMainNewCampaignAlt ? 1 : 0;
        const std::uint32_t dialog = NewObject(
            kNationSelectBytes, {kNationSelectConstruct, 4, {thread->resources, SelfArg(reinterpret_cast<std::uintptr_t>(self)), variant, 1}});
        self->SetActualScreen(kStateNationSelect, dialog);
        return 1;
    }
    case kMainAmazonsIntro:
        PlayAmazonsIntro(reinterpret_cast<std::uintptr_t>(self));
        return 1;
    case kMainGameSetup: {
        thread->unk144 = kNoMission;
        thread->lobby_origin = kOriginMainMenu;
        const std::uint32_t dialog = NewObject(
            kGameSetupBytes, {kGameSetupConstruct, 5, {thread->resources, SelfArg(reinterpret_cast<std::uintptr_t>(self)), thread->unk0f0, 1, 1}});
        self->SetActualScreen(kStateGameSetup, dialog);
        return 1;
    }
    case kMainConnection: {
        thread->unk144 = kNoMission;
        const std::uint32_t dialog = NewObject(
            kConnectionBytes, {kConnectionConstruct, 4, {thread->resources, SelfArg(reinterpret_cast<std::uintptr_t>(self)), thread->unk0f0, 1}});
        self->SetActualScreen(kStateConnection, dialog);
        return 1;
    }
    case kMainLogon:
        ShowLogon(reinterpret_cast<std::uintptr_t>(self));
        return 1;
    case kMainSavegameLoaded:
        StartIfCD(reinterpret_cast<std::uintptr_t>(self),
                  static_cast<std::uint32_t>((g_cdUnk14 & g_cdUnk1c) | g_cdUnk20), kNoMission);
        return 1;
    case kMainLoadGame:
        thread->unk144 = kNoMission;
        self->SetActualScreen(kStateLoadGame, 0);
        return 1;
    case kMainAmazonsCampaign:
        StartIfCD(reinterpret_cast<std::uintptr_t>(self), static_cast<std::uint32_t>(g_installedCd & g_cdUnk20), kAmazonsCampaignMission);
        return 1;
    case kMainCredits:
        self->SetActualScreen(kStateCredits, 0);
        return 1;
    default:
        return (code - 1) & 0xffffff00u;
    }
}

S3RE_HOOK(0x00494990, MenuDrawThread_OnMainMenuResult, decltype(&MenuDrawThread_OnMainMenuResult), Original_MenuDrawThread_OnMainMenuResult,
          MenuDrawThread_OnMainMenuResult);

S3RE_HOOK(0x00494260, MenuDrawThread_OnResultMessage, MessageFn, Original_MenuDrawThread_OnResultMessage,
          MenuDrawThread_OnResultMessage);
S3RE_HOOK(0x00494550, MenuDrawThread_SetActualScreen, decltype(&MenuDrawThread_SetActualScreen), Original_MenuDrawThread_SetActualScreen,
          MenuDrawThread_SetActualScreen);
S3RE_HOOK(0x004955b0, MenuDrawThread_OnGameLaunchResult, decltype(&MenuDrawThread_OnGameLaunchResult), Original_MenuDrawThread_OnGameLaunchResult,
          MenuDrawThread_OnGameLaunchResult);

}  // namespace s3re::game

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h, as menu_thread_members.cpp): the thread
// at kThis in a random buffer with fake vtables (the thread's, the CScreen's
// at +0x54), the current screen an object with a vbptr; every callee a
// recording stub. The string members run for real on the game heap. The
// stubs of PromptForCD, GetCDVideoDirectory and ConcatChars2 construct
// their output string as the real ones do (the original reads it back:
// the temporaries' inlined erase/_Tidy), and as their output is an
// uninitialized local in the original, its bytes are not recorded (ThisOut /
// FastOut); the strings are compared by what is done with them afterwards.
// Compared: AL (the handlers) or EAX, the calls, the whole buffer.
// Written in round b3, run and fixed in the testing round t2.
// ---------------------------------------------------------------------------

namespace s3re::game {

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kScreen = 0x2400;   // the current screen (vbptr at +4)
constexpr std::size_t kDialog = 0x2600;   // what the dialog constructors return (vbptr at +4)
constexpr std::size_t kPrompt = 0x2800;   // PromptForCD's answer (a String)
constexpr std::size_t kChunk11 = 0x2900;  // the briefing chunk (text at +8)
constexpr std::size_t kChunk12 = 0x2a00;  // the second briefing chunk
constexpr std::size_t kFlags = 0x2e00;    // the stubs' choices
constexpr std::size_t kHeapNext = 0x2e04;  // the small-block heap's next free offset
constexpr std::size_t kHeap = 0x3100;      // small blocks (the strings' buffers) up to kHeapEnd
constexpr std::size_t kHeapEnd = 0x3b00;
constexpr std::uint32_t kSmallBlock = 0x100;  // below every dialog's size

constexpr std::size_t kThreadVtable = 0x3000;  // the thread's vtable: slots 0..31, 5 arguments each

std::uint32_t Ptr(std::uintptr_t base, std::size_t offset) {
    return static_cast<std::uint32_t>(base + offset);
}

// The result handlers take the message by value (5 dwords); the kit's fake
// vtable has the CScreenElement slots' argument counts, so the thread gets
// its own.
template <std::size_t... S>
void FillThreadVtable(std::uint8_t* b, std::index_sequence<S...>) {
    ((kit::Put(b, kThreadVtable + 4 * S,
               static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                   &kit::ThisStub<kit::kVirtualId + 4 * S, 0, 1, 2, 3, 4>)))),
     ...);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    FillThreadVtable(b, std::make_index_sequence<32>{});
    kit::Link(b, kThis, kThreadVtable);
    kit::FakeObject(b, kThis + kScreenPart);
    kit::VbPtr(b, kScreen + 4, 0x100, 1);
    kit::VbPtr(b, kDialog + 4, 0x80, 2);
    if (r.Chance(1, 4)) {
        kit::Put(b, kThis + 0x100, 0);
    } else {
        kit::Link(b, kThis + 0x100, kScreen);
    }
    const std::uint32_t states[] = {0, 1, 2, 3, 4, 7, 9, 14, 15, 16, 16, 17, 18, 19, 21, 22, 23, 0x40};
    kit::Put(b, kThis + 0x104, states[r.Below(18)]);
    kit::Put(b, kThis + 0x10c, r.Below(4));
    b[kThis + 0x134] = r.Chance(1, 4) ? static_cast<std::uint8_t>(r.Range(1, 255)) : 0;
    kit::Put(b, kThis + 0x13c, r.Chance(1, 4) ? r.Next32() : 0);
    kit::Put(b, kThis + 0x144, r.Chance(1, 4) ? 0xffffffffu : r.Below(70));
    // The thread's CScreenElement through its vbptr (+0x58 -> +0x150), as
    // in the real layout: code 5 calls Dialog::Shutdown on it.
    kit::VbPtr(b, kThis + 0x58, kElementPart - 0x58, 3);
    // PromptForCD's answer (copied into its output string by the stub):
    // empty, or a text that is not shared (reference count 0 or frozen;
    // a shared one would be split through the stubbed operator new).
    std::memset(b + kPrompt, 0, 16);
    if (r.Chance(1, 2)) {
        b[kPrompt + 0x20] = r.Chance(1, 2) ? 0 : 0xff;
        std::memcpy(b + kPrompt + 0x21, "CDPATH", 7);
        kit::Link(b, kPrompt + 4, kPrompt + 0x21);
        kit::Put(b, kPrompt + 8, 6);
        kit::Put(b, kPrompt + 12, 6);
    }
    std::memcpy(b + kChunk11 + 8, "Briefing text", 14);
    std::memcpy(b + kChunk12 + 8, "Second text", 12);
    b[kFlags] = static_cast<std::uint8_t>(r.Next32());
    kit::Put(b, kHeapNext, static_cast<std::uint32_t>(kHeap));
}

std::uint32_t Flag(int bit) {
    return (*reinterpret_cast<const std::uint8_t*>(kit::Current().base + kFlags) >> bit) & 1;
}

std::uint32_t ScreenEffect(const kit::Call& call, const std::uint32_t* raw) {
    const std::uintptr_t base = kit::Current().base;
    const std::uint32_t hash = call.callee * 2654435761u + call.args[0] * 31 + call.args[1];
    switch (call.callee) {
    case msvc6::kOperatorNew: {
        // The real string code (sprintf's message, the logon/briefing
        // strings) allocates small blocks through the stubbed operator new:
        // they come from a bump heap in the buffer (the same blocks in both
        // runs; a null block would make the string code throw). The dialogs
        // get kDialog, or null now and then.
        const std::uint32_t size = raw[0];
        if (size < kSmallBlock) {
            auto* const next = reinterpret_cast<std::uint32_t*>(base + kHeapNext);
            const std::uint32_t at = *next;
            if (at + size > kHeapEnd) {
                return 0;
            }
            *next = at + ((size + 7) & ~7u);
            return Ptr(base, at);
        }
        return Flag(0) != 0 && Flag(1) != 0 ? 0 : Ptr(base, kDialog);
    }
    case kMainMenuConstruct:
    case kCampaignConstruct:
    case kLoadGameConstruct:
    case kCreditsConstruct:
    case kCampaignEndConstruct:
    case kBriefingConstruct:
    case kConnectionConstruct:
    case kLobbyDialogConstruct:
        return Flag(5) != 0 ? 0 : Ptr(base, kDialog);
    case kPromptForCD:  // PromptForCD(out, cd): constructs `out` (here: a copy of kPrompt) and returns it
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(raw[0])),
                    reinterpret_cast<const void*>(base + kPrompt), 16);
        return raw[0];
    case kVideoDirectory:  // GetCDVideoDirectory(out, which): an empty string in `out`
        std::memset(reinterpret_cast<void*>(static_cast<std::uintptr_t>(raw[0])), 0, 16);
        return raw[0];
    case kConcatChars2:  // fastcall: ECX the result string (empty here), returned
        std::memset(reinterpret_cast<void*>(static_cast<std::uintptr_t>(raw[0])), 0, 16);
        return raw[0];
    case kTextAddress:  // the video error's text
        return Ptr(base, kChunk11 + 8);
    case kDynamicCast:
        return Ptr(base, kDialog);
    case kIsMultiplayer:
        return (hash & 0xffffff00u) | Flag(2);
    case kIsCDPresent:
        return (hash & 0xffffff00u) | Flag(3);
    case kGetChunk:
        if (call.args[0] == kChunkBriefing) {
            return Flag(4) != 0 ? Ptr(base, kChunk11) : 0;
        }
        return Flag(6) != 0 ? Ptr(base, kChunk12) : 0;
    default:
        return hash ^ (hash >> 13);
    }
}

struct Functions {
    MessageFn onResult = &MenuDrawThread_OnResultMessage;
    Member2 setScreen = reinterpret_cast<Member2>(&MenuDrawThread_SetActualScreen);
    MessageFn gameLaunch = test::AnyFunction(&MenuDrawThread_OnGameLaunchResult);
    MessageFn mainMenu = test::AnyFunction(&MenuDrawThread_OnMainMenuResult);
};

template <typename Fn, typename CallFn>
void Pair(test::Context& ctx, const char* name, int cases, Fn original, Fn ours, CallFn call,
          std::uint32_t mask = 0xffffffffu) {
    kit::Compare(
        ctx, name, cases, Setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, &ScreenEffect);
}

std::uint32_t CallHandler(MessageFn fn, std::uintptr_t base, test::Rng& r, std::size_t part) {
    const std::uint32_t codes[] = {0, 1, 1, 10, 10, 10, 13, 13, 2, 11, 3, 4, 5, 5, 6, 7, 8, 8, 22, 23, 24, 25};
    const std::uint32_t code = r.Chance(1, 8) ? r.Next32() : codes[r.Below(22)];
    const std::uint32_t m0 = r.Next32(), m1 = r.Next32(), m2 = r.Next32(), m4 = r.Next32();
    // The original passes unwritten frame bytes on (the message box
    // string's allocator byte, Byte6C's upper bytes for CLogonDialog; known
    // differences above): with the stack zeroed it reads 0 there, the
    // fixed value ours uses, and everything else is still compared.
    test::ZeroStackBelow();
    return fn(base + kThis + part, nullptr, m0, m1, m2, code, m4);
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    {
        kit::Stubs stubs;
        stubs.Cdecl<msvc6::kOperatorDelete, 1>()
            .Cdecl<msvc6::kOperatorNew, 1>()
            .This<kMainMenuConstruct, 3>()
            .This<kCampaignConstruct, 4>()
            .This<kLoadGameConstruct, 3>()
            .This<kCreditsConstruct, 2>()
            .This<kCampaignEndConstruct, 4>()
            .This<kBriefingConstruct, 5>()
            .This<kConnectionConstruct, 4>()
            .This<kLobbyDialogConstruct, 4>()
            .This<kCampaignMissionCD, 1>()
            .ThisOut<kPromptForCD, 3>()
            .This<kSetActualScreen, 2>()
            .This<kIsMultiplayer, 0>()
            .This<kSettingsMapFile, 0>()
            .This<kGetChunk, 2>()
            .This<kReleaseChunk, 2>()
            .This<kIsCDPresent, 1>()
            .This<kExitMenus, 1>()
            .This<kNationSelectConstruct, 4>()
            .This<kGameSetupConstruct, 5>()
            .This<kLogonConstruct, 9>()
            .This<kDialogShutdown, 0>()
            .ThisOut<kVideoDirectory, 2>()
            .FastOut<kConcatChars2, 1>()
            .Cdecl<kDynamicCast, 5>()
            .This<kPlayVideo, 1>()
            .This<kVideoFinished, 0>()
            .This<kTextAddress, 2>()
            .This<kShowMessageBox, 2>()
            .This<kConfigByte6C, 0>();
        const auto onElement = [](MessageFn fn, std::uintptr_t base, test::Rng& r) {
            return CallHandler(fn, base, r, kElementPart);
        };
        // The handlers' result is AL only (mask 0xff below); the rest of
        // EAX is masked here already, because the kit normalizes EAX before
        // masking: the original's EAX above AL can be a stack address left
        // by its last string call (code 8), which the kit turns into its
        // stack tag, losing AL.
        const auto handler = [](MessageFn fn, std::uintptr_t base, test::Rng& r) {
            return CallHandler(fn, base, r, 0) & 0xffu;
        };
        Pair(ctx, "OnResultMessage", cases, Original_MenuDrawThread_OnResultMessage, f.onResult, onElement);
        Pair(ctx, "OnGameLaunchResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnGameLaunchResult), f.gameLaunch, handler,
             0xff);
        // The intro video's error message is formatted by the real sprintf.
        Pair(ctx, "OnMainMenuResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnMainMenuResult), f.mainMenu, handler, 0xff);
    }
    // SetActualScreen on its own (not stubbed); only states with a default
    // screen (another state's assertion throws).
    kit::Stubs stubs;
    stubs.Cdecl<msvc6::kOperatorDelete, 1>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .This<kMainMenuConstruct, 3>()
        .This<kCampaignConstruct, 4>()
        .This<kLoadGameConstruct, 3>()
        .This<kCreditsConstruct, 2>()
        .This<kCampaignEndConstruct, 4>()
        .This<kCampaignMissionCD, 1>()
        .ThisOut<kPromptForCD, 3>();
    Pair(ctx, "SetActualScreen", cases, reinterpret_cast<Member2>(Original_MenuDrawThread_SetActualScreen), f.setScreen,
         [](Member2 fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t states[] = {0, 16, 16, 18, 19, 22};
             const std::uint32_t state = states[r.Below(6)];
             const std::uint32_t screen = r.Chance(1, 3) ? Ptr(base, kDialog) : 0;
             // Without a screen argument a screen must be made (no
             // ThrowOutOfMemory): operator new and the constructors succeed.
             if (screen == 0) {
                 *reinterpret_cast<std::uint8_t*>(base + kFlags) &= static_cast<std::uint8_t>(~0x23u);
             }
             test::ZeroStackBelow();  // (as in CallHandler)
             return fn(base + kThis, nullptr, state, screen);
         });
}

// Deliberately wrong versions for the self-check.
std::uint32_t __fastcall WrongMainMenu(std::uintptr_t self, void* edx, std::uint32_t m0, std::uint32_t m1,
                                       std::uint32_t m2, std::uint32_t code, std::uint32_t m4) {
    if (code == kMainAmazonsCampaign) {
        StartIfCD(self, static_cast<std::uint32_t>(g_installedCd & g_cdUnk20), kNoMission);
        return 1;
    }
    return MenuDrawThread_OnMainMenuResult(reinterpret_cast<menus::CDrawThread*>(self), edx, m0, m1, m2, code, m4);
}
std::uint32_t __fastcall WrongOnResult(std::uintptr_t element, void* edx, std::uint32_t m0, std::uint32_t m1,
                                       std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) {
    const std::uintptr_t self = element - kElementPart;
    if (Thread(self)->menuState == 15) {
        return CallSlot5(self, 14, m0, m1, m2, m3, m4);  // 15 is OnGameEnded's, not the main menu's
    }
    return MenuDrawThread_OnResultMessage(element, edx, m0, m1, m2, m3, m4);
}
std::uint32_t __fastcall WrongSetScreen(std::uintptr_t self, void* edx, std::uint32_t state, std::uint32_t screen) {
    return MenuDrawThread_SetActualScreen(reinterpret_cast<menus::CDrawThread*>(self), edx, state == kStateCredits ? kStateLoadGame : state, screen);
}
std::uint32_t __fastcall WrongGameLaunch(std::uintptr_t self, void* edx, std::uint32_t m0, std::uint32_t m1,
                                         std::uint32_t m2, std::uint32_t code, std::uint32_t m4) {
    if (code == kResultMainMenu) {
        Call2(kSetActualScreen, self, kStateMainMenu, NewMainMenu(self));
        return 1;
    }
    return MenuDrawThread_OnGameLaunchResult(reinterpret_cast<menus::CDrawThread*>(self), edx, m0, m1, m2, code, m4);
}

}  // namespace

S3RE_TEST(MenuThreadScreens_MatchOriginal) {
    CompareAll(ctx, Functions{}, 150);
}

S3RE_TEST(MenuThreadScreens_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.onResult = &WrongOnResult; break;
        case 1: wrong.setScreen = &WrongSetScreen; break;
        case 2: wrong.gameLaunch = &WrongGameLaunch; break;
        default: wrong.mainMenu = &WrongMainMenu; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong version %d not detected", k);
        }
    }
}

}  // namespace s3re::game
#endif  // S3RE_WITH_TESTS
