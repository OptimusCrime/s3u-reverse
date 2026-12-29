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
//   CD of g_installedCdCopy0 is present: state 4 and ExitMenus(1). AL = 1; any
//   other code: AL = 0 (the rest of EAX is code - 13).

#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/new_screen.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/ui/screen_dialogs_layout.h"
#include "msvc6/format.h"

#include <array>
#include <bit>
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
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
// msvc6/crt_rtti.cpp
// msvc6/string.cpp
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// framework/game_config.cpp
// framework/game_config_cd.cpp
// framework/game_config_fields.cpp
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// graphics/graphics_helpers.cpp
// ui/briefing_dialog_construct.cpp
s3re::game::CBriefingDialog* __fastcall CBriefingDialog_Construct(s3re::game::CBriefingDialog* self, void*, gfx::CGraphicsData* graphicsData,
                                                    menus::CDrawThread* drawThread, const msvc6::String* text, const msvc6::String* title,
                                                    std::uint32_t mostDerived);
// ui/game_settings_load.cpp
// ui/menu_drawer_video.cpp
// ui/menu_thread_members.cpp
// ui/menu_thread_screens.cpp
void __fastcall MenuDrawThread_SetActualScreen(menus::CDrawThread* self, void*, std::uint32_t state,
                                                        ui::CDialog* screen);
// ui/prompt_for_cd.cpp
// ui/ui_dialog_globals.cpp
std::uint32_t __fastcall Dialog_Shutdown(ui::CScreenElement* element, void*);

namespace {

using menus::CDrawThread;
using msvc6::String;

constexpr std::uintptr_t kAssertFailed = 0x006119b0;           // Win32::ThrowAssertmentFailed
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory
constexpr std::uintptr_t kSettingsMapFile = 0x00412340;        // GetMemberDword84 (the GameSettings' map file)

constexpr std::uint32_t kElementPart = 0x150;   // the thread's CScreenElement (virtual base)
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

// OnResultMessage's table (0x4944f4): the handler that gets the result in each
// menu state 0..22.
std::uint32_t ResultOfState(CDrawThread* self, std::uint32_t state, std::uint32_t m0, std::uint32_t m1,
                            std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) {
    switch (state) {
    case kStateMainMenu: return self->OnMainMenuResult(m0, m1, m2, m3, m4);
    case kStateConnection: return self->OnConnectionResult(m0, m1, m2, m3, m4);
    case kStateGameLaunch: return self->OnGameLaunchResult(m0, m1, m2, m3, m4);
    case 6: return self->OnLogonResult(m0, m1, m2, m3, m4);
    case kStateLobby: return self->OnLobbyResult(m0, m1, m2, m3, m4);
    case 8: return self->OnScreen8Result(m0, m1, m2, m3, m4);
    case 9: return self->OnGameSetupResult(m0, m1, m2, m3, m4);
    case 14:
    case 15: return self->OnGameEnded(m0, m1, m2, m3, m4);
    case kStateCampaign: return self->OnCampaignResult(m0, m1, m2, m3, m4);
    case 17: return self->OnCampaignSelectResult(m0, m1, m2, m3, m4);
    case kStateLoadGame: return self->OnLoadGameResult(m0, m1, m2, m3, m4);
    case kStateCredits: return self->OnCreditsResult(m0, m1, m2, m3, m4);
    case kStateBriefing: return self->OnBriefingResult(m0, m1, m2, m3, m4);
    case kStateCampaignEnd: return self->OnCampaignEndResult(m0, m1, m2, m3, m4);
    default: return state & 0xffffff00u;  // (no handler)
    }
}

// Result codes (message +0xc).
constexpr std::uint32_t kResultBack = 1;
constexpr std::uint32_t kResultStart = 10;
constexpr std::uint32_t kResultMainMenu = 13;

constexpr std::uint32_t kOriginMainMenu = 0;
constexpr std::uint32_t kOriginConnection = 2;

// Map file chunks of a briefing.
constexpr std::uint32_t kChunkBriefing = 11;
constexpr std::uint32_t kChunkBriefingExtra = 12;

// Dialog sizes (operator new).

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member5 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d, std::uint32_t e);

CDrawThread* Thread(menus::CDrawThread* self) {
    return self;
}

ui::CDialog* NewMainMenu(CDrawThread* self) {
    return NewScreen<CMainMenu>(self->graphics, self);
}

// The campaign screen (state 16): the campaign dialog when the mission's CD
// prompt gives a text (0x4945e1), else the main menu in state 0.
ui::CDialog* NewCampaignScreen(CDrawThread* self) {
    // CampaignMissionCD (mission) ret 4; PromptForCD (out, cd, 1) ret 0xc
    // (the 1 is pushed before CampaignMissionCD's argument, 0x4945e8).
    const std::uint32_t cd = g_config.get().CampaignMissionCD(static_cast<std::uint32_t>(self->unk144));
    String prompt{};
    const auto* answer = self->PromptForCD(&prompt, cd, 1);
    // The inlined compare with "" (0x7a7868): only the length counts.
    const bool hasText = answer->len != 0;
    // The temporary's inlined erase and _Tidy(true).
    msvc6::detail::Erase(&prompt, 0, msvc6::detail::Npos());
    if (prompt.ptr != nullptr) {  // (the inlined _Tidy(true) tests the pointer)
        msvc6::detail::Release(prompt.ptr);
    }
    msvc6::detail::Clear(&prompt);
    if (hasText) {
        return NewScreen<CCampaignDialog>(self->graphics, self, static_cast<std::uint32_t>(self->unk144));
    }
    self->menuState = kStateMainMenu;
    return NewMainMenu(self);
}

// SetActualScreen's default screens (jump table 0x494954, index table
// 0x49496c).
ui::CDialog* DefaultScreen(CDrawThread* self) {
    switch (self->menuState) {
    case kStateMainMenu:
        return NewMainMenu(self);
    case kStateCampaign:
        return NewCampaignScreen(self);
    case kStateLoadGame:
        return NewScreen<CLoadGameDialog>(self->graphics, self);
    case kStateCredits:
        return NewScreen<CCreditsDialog>(self->graphics);
    case kStateCampaignEnd:
        return NewScreen<CCampaignEndDialog>(self->graphics, self, static_cast<std::uint32_t>(self->unk144));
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
void ShowBriefing(CDrawThread* self, fileformats::CMapFile* map, const fileformats::MapTextChunk* briefingChunk) {
    const auto* const extraChunk = static_cast<const fileformats::MapTextChunk*>(map->GetChunk(kChunkBriefingExtra, 0));
    const char* const briefingText = briefingChunk->text;
    String briefing{};
    String extra{};
    if (extraChunk != nullptr) {
        bool built = false;
        void* const block = msvc6::GameOperatorNew(sizeof(ui::WithElement<CBriefingDialog>));
        CBriefingDialog* dialog = nullptr;
        if (block != nullptr) {
            msvc6::String_Tidy(&extra, nullptr, 0);
            AssignChunkText(&extra, extraChunk->text);
            msvc6::String_Tidy(&briefing, nullptr, 0);
            AssignChunkText(&briefing, briefingText);
            built = true;
            dialog = ConstructScreen<CBriefingDialog>(block, self->graphics, self, &briefing, &extra);
        }
        self->SetActualScreen(kStateBriefing, dialog);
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
        map->ReleaseChunk(kChunkBriefingExtra, 0);
        map->ReleaseChunk(kChunkBriefing, 0);
        return;
    }
    bool built = false;
    void* const block = msvc6::GameOperatorNew(sizeof(ui::WithElement<CBriefingDialog>));
    CBriefingDialog* dialog = nullptr;
    if (block != nullptr) {
        msvc6::String_Tidy(&extra, nullptr, 0);
        AssignChunkText(&extra, texts::kEmpty.c_str());
        msvc6::String_Tidy(&briefing, nullptr, 0);
        AssignChunkText(&briefing, briefingText);
        built = true;
        dialog = ConstructScreen<CBriefingDialog>(block, self->graphics, self, &briefing, &extra);
    }
    self->SetActualScreen(kStateBriefing, dialog);
    if (built) {
        msvc6::String_Erase(&briefing, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&briefing, nullptr, 1);
        msvc6::String_Erase(&extra, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&extra, nullptr, 1);
    }
    map->ReleaseChunk(kChunkBriefing, 0);
}

}  // namespace

// Purpose: A dialog of the menus ended: passes its result to the handler of
// the screen being shown (or of the message box / modal dialog on top).
std::uint32_t __fastcall MenuDrawThread_OnResultMessage(ui::ElementThis<menus::CDrawThread>* element, void*, std::uint32_t m0,
                                                        std::uint32_t m1, std::uint32_t m2, std::uint32_t m3,
                                                        std::uint32_t m4) {
    CDrawThread* const self = ui::ObjectFromElement(element);
    if (self->unk134 != 0) {
        return self->OnMessageBoxResult(m0, m1, m2, m3, m4);
    }
    if (self->modal_depth != 0) {
        return self->OnModalDialogResult(m0, m1, m2, m3, m4);
    }
    const std::uint32_t state = self->menuState;
    if (state == kStateQuit) {
        return 1;  // EAX still holds the state, 1
    }
    return ResultOfState(self, state, m0, m1, m2, m3, m4);
}

std::uint32_t menus::CDrawThread::OnCommand(ui::Message message) {
    const auto dwords = std::bit_cast<std::array<std::uint32_t, 5>>(message);
    return MenuDrawThread_OnResultMessage(ui::ElementPlace(this), nullptr, dwords[0], dwords[1], dwords[2], dwords[3],
                                          dwords[4]);
}

// Purpose: Switches the menus to another screen: closes the current one and
// shows the given one (or the default screen of the new menu state).
void __fastcall MenuDrawThread_SetActualScreen(menus::CDrawThread* self, void*, std::uint32_t state,
                                                        ui::CDialog* screen) {
    self->menuState = state;
    self->RemoveChild(ui::ElementOrNull(self->current_screen));
    if (self->current_screen != nullptr) {
        delete self->current_screen->Element();
    }
    if (screen == nullptr) {
        screen = DefaultScreen(self);
    }
    self->current_screen = screen;
    if (screen == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kActualScreenPtr.c_str(),
                                                             texts::kNetdialogsFile.c_str(), kNoScreenLine);
    }
    self->AddChild(ui::ElementOrNull(self->current_screen));
}

// Purpose: The game launch dialog closed: back to where it came from, to the
// main menu, or start the game (through the map's briefing if it has one).
std::uint32_t __fastcall MenuDrawThread_OnGameLaunchResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                           std::uint32_t, std::uint32_t, std::uint32_t code,
                                                           std::uint32_t) {
    switch (code) {
    case kResultBack:
        if (self->lobby_origin == kOriginMainMenu) {
            self->SetActualScreen(kStateMainMenu, NewMainMenu(self));
        } else if (self->lobby_origin == kOriginConnection) {
            auto* const dialog =
                NewScreen<CConnectionDialog>(self->graphics, self, self->shared);
            self->SetActualScreen(kStateConnection, dialog);
        } else {
            auto* const dialog = NewScreen<CLobbyDialog>(self->graphics, self, self->shared);
            self->SetActualScreen(kStateLobby, dialog);
        }
        return 1;
    case kResultMainMenu:
        self->SetActualScreen(kStateConnection,
              NewMainMenu(self));  // state 2, as the original
        return 1;
    case kResultStart: {
        if (static_cast<std::uint8_t>(
                g_gameSettings.get().IsMultiplayer()) == 0) {
            fileformats::CMapFile* const map = g_gameSettings.get().GetMapFile();
            const auto* const briefingChunk =
                static_cast<const fileformats::MapTextChunk*>(map->GetChunk(kChunkBriefing, 0));
            if (briefingChunk != nullptr) {
                ShowBriefing(self, map, briefingChunk);
                return 1;
            }
        }
        if (static_cast<std::uint8_t>(self->IsCDPresent(static_cast<std::uint32_t>(g_installedCdCopy0))) != 0) {
            self->menuState = kStateStartGame;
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
//   10 (a savegame loaded): when the CD (g_installedCdCopy1 & g_installedCdCopy3) |
//     g_installedCdCopy4 is present: +0x144 = -1, state 4, ExitMenus(1).
//   22 +0x144 = -1, SetActualScreen(18, 0) (load game).
//   23 when the CD g_installedCd & g_installedCdCopy4 is present: +0x144 = 98, state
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

constexpr std::uintptr_t kDialogShutdown = 0x00416760;         // Dialog::Shutdown
constexpr std::uintptr_t kConcatChars2 = 0x00437480;           // std::string::ConcatChars2 (fastcall)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;            // __RTDynamicCast (cdecl)
constexpr std::uintptr_t kPlayVideo = 0x004988d0;              // Menus::priv::CDrawer::PlayVideo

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

// Code 5 (0x494a76): the Amazons' intro video.
void PlayAmazonsIntro(CDrawThread* self) {
    self->unk108 = kStateNationSelect;
    self->menuState = kStateVideo;
    S3RE_CALL(kDialogShutdown, Dialog_Shutdown)(self->Element(), nullptr);
    String directory{};
    String file{};
    const msvc6::String* const built = g_config.get().GetCDVideoDirectory(&directory, kAmazonsVideos);
    const String* path = S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2)(
        &file, built, g_amazonsCampaignVideos.get()[0]);
    menus::CDrawer* const drawer =
        msvc6::DynamicCast<menus::CDrawer>(self->drawer, type_descriptor::kCGameDrawer, type_descriptor::kMenusCDrawer);
    const std::uint32_t code = drawer->PlayVideo(path);
    EraseAndRelease(&file);
    EraseAndRelease(&directory);
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    self->OnVideoFinished();
    const char* const errorText =
        self->graphics->TextAddress(kVideoErrorText, kAnyVariant);
    char text[0x800];
    msvc6::Sprintf(text, texts::kVideoErrorFormat.c_str(), errorText, code);
    String message{};
    msvc6::String_Tidy(&message, nullptr, 0);
    AssignChunkText(&message, text);
    self->ShowMessageBox(&message, 1);
    EraseAndFree(&message);
}

// Code 8 (0x494e5d): the lobby logon.
void ShowLogon(CDrawThread* self) {
    self->unk144 = kNoMission;
    const std::uint32_t flag = g_config.get().Byte6C() & 0xff;
    String password{};
    String login{};
    bool built = false;
    CLogonDialog* dialog = nullptr;
    void* const block = msvc6::GameOperatorNew(sizeof(ui::WithElement<CLogonDialog>));
    if (block != nullptr) {
        msvc6::String_Tidy(&password, nullptr, 0);
        AssignChunkText(&password, texts::kEmpty.c_str());
        msvc6::String_Tidy(&login, nullptr, 0);
        AssignChunkText(&login, texts::kEmpty.c_str());
        built = true;
        dialog = ConstructScreen<CLogonDialog>(block, self->graphics, self, self->shared, flag, 0u,
                                               static_cast<const String*>(&login),
                                               static_cast<const String*>(&password), 0u);
    }
    self->SetActualScreen(kStateLogon, dialog);
    if (built) {
        EraseAndFree(&login);
        EraseAndFree(&password);
    }
}

// Codes 10 / 23: start the game when its CD is present.
void StartIfCD(CDrawThread* self, std::uint32_t cd, std::int32_t mission) {
    if (static_cast<std::uint8_t>(self->IsCDPresent(cd)) == 0) {
        return;
    }
    self->unk144 = mission;
    self->menuState = kStateStartGame;
    self->ExitMenus(1);
}

}  // namespace

// Purpose: A main menu button was chosen: quit, the campaigns, the intro
// video, a new game, network play, loading a game or the credits.
std::uint32_t __fastcall MenuDrawThread_OnMainMenuResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                         std::uint32_t, std::uint32_t code, std::uint32_t) {
    switch (code) {
    case kMainQuit:
        self->menuState = kStateQuit;
        self->ExitMenus(2);
        return 1;
    case kMainNewCampaign:
    case kMainNewCampaignAlt: {
        const std::uint32_t variant = code == kMainNewCampaignAlt ? 1 : 0;
        auto* const dialog = NewScreen<CNationSelectDialog>(self->graphics, self, variant);
        self->SetActualScreen(kStateNationSelect, dialog);
        return 1;
    }
    case kMainAmazonsIntro:
        PlayAmazonsIntro(self);
        return 1;
    case kMainGameSetup: {
        self->unk144 = kNoMission;
        self->lobby_origin = kOriginMainMenu;
        auto* const dialog =
            NewScreen<CGameSetupDialog>(self->graphics, self, self->shared, 1);
        self->SetActualScreen(kStateGameSetup, dialog);
        return 1;
    }
    case kMainConnection: {
        self->unk144 = kNoMission;
        auto* const dialog =
            NewScreen<CConnectionDialog>(self->graphics, self, self->shared);
        self->SetActualScreen(kStateConnection, dialog);
        return 1;
    }
    case kMainLogon:
        ShowLogon(self);
        return 1;
    case kMainSavegameLoaded:
        StartIfCD(self,
                  static_cast<std::uint32_t>((g_installedCdCopy1 & g_installedCdCopy3) | g_installedCdCopy4), kNoMission);
        return 1;
    case kMainLoadGame:
        self->unk144 = kNoMission;
        self->SetActualScreen(kStateLoadGame, 0);
        return 1;
    case kMainAmazonsCampaign:
        StartIfCD(self, static_cast<std::uint32_t>(g_installedCd & g_installedCdCopy4), kAmazonsCampaignMission);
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

using MessageFn = decltype(&MenuDrawThread_OnResultMessage);
S3RE_HOOK(0x00494260, MenuDrawThread_OnResultMessage, MessageFn, Original_MenuDrawThread_OnResultMessage,
          MenuDrawThread_OnResultMessage);
S3RE_HOOK(0x00494550, MenuDrawThread_SetActualScreen,decltype(&MenuDrawThread_SetActualScreen), Original_MenuDrawThread_SetActualScreen,
          MenuDrawThread_SetActualScreen);
S3RE_HOOK(0x004955b0, MenuDrawThread_OnGameLaunchResult, decltype(&MenuDrawThread_OnGameLaunchResult), Original_MenuDrawThread_OnGameLaunchResult,
          MenuDrawThread_OnGameLaunchResult);

}  // namespace s3re::game
