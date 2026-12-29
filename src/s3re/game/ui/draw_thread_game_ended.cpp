// Menus::CDrawThread::OnGameEnded (0x00496190; Dirk\netdialogs.cpp,
// r20-part4). Slot 27, thiscall with five unused arguments, ret 0x14; AL =
// 1 (the rest of EAX is left over from the last call; ours 0).
//
//   three strings: login (+0x60), password (+0x50), video (+0x24) (EH
//   states 0, 2); GameConfig::GetLobbyLogin 0x4125c0 (&login, &password,
//   &extra):
//   - set (online play): SetActualScreen 0x494550 (6, new CLogonDialog 0x438d70
//     (0x5b4 bytes; resources +0xf4, this, +0xf0, 0, the flag as a dword,
//     &login, &password, extra, 1), null when operator new fails; state 3);
//   - otherwise unless the menu state (+0x104) is 15 (a campaign game):
//     SetActualScreen(0x12, 0);
//   - the mission (+0x144) -1, 0x61 or 0x62: it becomes -1,
//     SetActualScreen(0, new CMainMenu 0x474010 (0x98c bytes; resources,
//     this, 1); state 4);
//   - else PromptForCD 0x497040 (GameConfig::CampaignMissionCD 0x413bf0
//     (mission), 1) into a temporary (states 5, 6); an empty path:
//     SetActualScreen(0, 0); a game not won (g_gameOutcome != 1):
//     SetActualScreen(0x10, 0); then by the mission m:
//     m < 24: m + 1; odd: SetActualScreen(0x10, 0); even: the video
//       g_campaignVideos[m / 2 - 1] (or "") into `video` (state 7), +0x108
//       = 0 when m % 8 == 0 else 16, then PlayCampaignVideo (below; GetCD-
//       VideoDirectory 1, states 8..16);
//     24 <= m < 48: m + 1; SetActualScreen(m % 8 ? 0x10 : 0x16, 0) (0x16:
//       the campaign end);
//     48 <= m < 72: m + 1; at m 51, 56, 60 and then 63, 68, 72 the video
//       g_amazonsCampaignVideos[1..6] (or "") into `video` (states 17..22);
//       `video` empty: SetActualScreen(0x10, 0); else +0x108 = 0 at m 60 and
//       72, otherwise 16, and PlayCampaignVideo (directory 3, states
//       23..31);
//     m >= 72: nothing.
//   PlayCampaignVideo: menu state 10, Dialog::Shutdown 0x416760 on the
//     screen's element (vbptr +0x58), the file = GameConfig::GetCD-
//     VideoDirectory 0x412c30 + video (string_concat_string 0x4077f0),
//     CDrawer::PlayVideo 0x4988d0 on dynamic_cast<CDrawer*>(+0x44)
//     (__RTDynamicCast 0x61f9f0); its error code (a word) non-zero:
//     OnVideoFinished 0x497c40, sprintf(text 0x900da, "%s (Error code %i)")
//     as a string, ShowMessageBox 0x496d50 (text, 1);
//   the three strings erased and freed (states 32..34).
// Allocator bytes: the strings' are unwritten frame bytes of the original
// (esp+3, esp+0x13, esp+0x12), the flag passed to CLogonDialog has three
// unwritten bytes above it; ours 0 (docs/reimplementation_notes.md,
// "Uninitialized stack data in general"; known difference for the flag).
// The original tests the constant "" 0x7a7868 for null (never) before two
// comparisons; ours leaves that out.

#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/new_screen.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/ui/menus_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/string.h"
#include "game/ui/screen_dialogs_layout.h"
#include "msvc6/game_heap.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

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
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/crt_rtti.cpp
// msvc6/string.cpp
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
// framework/game_config_cd.cpp
// framework/game_config_lobby.cpp
// graphics/graphics_helpers.cpp
// ui/main_menu_construct.cpp
// ui/menu_drawer_video.cpp
// ui/menu_thread_members.cpp
// ui/menu_thread_screens.cpp
// ui/prompt_for_cd.cpp
// ui/ui_dialog_globals.cpp
std::uint32_t __fastcall Dialog_Shutdown(ui::CScreenElement* element, void*);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kMainMenuConstruct = 0x00474010;  // CMainMenu::CMainMenu
constexpr std::uintptr_t kShutdown = 0x00416760;           // Dialog::Shutdown
constexpr std::uintptr_t kConcat = 0x004077f0;             // std::string::string_concat_string (fastcall)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;        // __RTDynamicCast (cdecl)
constexpr std::uintptr_t kPlayVideo = 0x004988d0;          // Menus::priv::CDrawer::PlayVideo
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;     // Menus::CDrawThread::ShowMessageBox

constexpr std::size_t kLogonDialogBytes = sizeof(CLogonDialog);  // 0x5b4
constexpr std::size_t kMainMenuBytes = sizeof(CMainMenu);  // 0x98c
constexpr std::uint32_t kStateLogon = 6;
constexpr std::uint32_t kStateMainMenu = 0;
constexpr std::uint32_t kStateCampaign = 0x10;
constexpr std::uint32_t kStateNotCampaign = 0x12;
constexpr std::uint32_t kStateCampaignEnd = 0x16;
constexpr std::uint32_t kStateVideo = 10;
constexpr std::uint32_t kStateCampaignGame = 15;
constexpr std::uint32_t kVideoOriginCampaign = 16;
constexpr std::int32_t kNoMission = -1;
constexpr std::int32_t kMissionSpecialA = 0x61;
constexpr std::int32_t kMissionSpecialB = 0x62;
constexpr std::int32_t kGroupSize = 24;
constexpr std::uint32_t kVideoErrorText = 0x900da;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kSettlersVideos = 1;  // GetCDVideoDirectory's argument
constexpr std::uint32_t kAmazonsVideos = 3;

// The original's local strings (frame offsets after the prologue) and the
// sprintf buffer.
struct Frame {
    String login;     // +0x60
    String password;  // +0x50
    String video;     // +0x24
    String temp;      // +0x14
    String temp34;    // +0x34
    String temp70;    // +0x70
    void* allocation;          // +0x4c the new dialog
    char text[0x800];          // +0x80
};

struct FrameUnwind {
    int toState;
    String Frame::*slot;  // null: delete the allocation
    StringUndo undo;
};

constexpr StringUndo kDestroy = StringUndo::kDestroy;
constexpr StringUndo kTidyFree = StringUndo::kTidyFree;

constexpr FrameUnwind kUnwindMap[] = {
    {-1, &Frame::login, kDestroy},     // 0
    {0, &Frame::password, kDestroy},   // 1
    {1, &Frame::video, kDestroy},      // 2
    {2, nullptr},                         // 3
    {2, nullptr},                         // 4
    {2, &Frame::temp, kDestroy},       // 5
    {2, &Frame::temp, kTidyFree},      // 6
    {2, &Frame::temp, kTidyFree},      // 7
    {2, &Frame::temp34, kDestroy},     // 8
    {8, &Frame::temp, kDestroy},       // 9
    {8, &Frame::temp, kTidyFree},      // 10
    {2, &Frame::temp34, kTidyFree},    // 11
    {2, &Frame::temp, kTidyFree},      // 12
    {12, &Frame::temp70, kTidyFree},   // 13
    {13, &Frame::temp34, kTidyFree},   // 14
    {2, &Frame::temp, kDestroy},       // 15
    {2, &Frame::temp, kTidyFree},      // 16
    {2, &Frame::temp, kTidyFree},      // 17
    {2, &Frame::temp, kTidyFree},      // 18
    {2, &Frame::temp, kTidyFree},      // 19
    {2, &Frame::temp, kTidyFree},      // 20
    {2, &Frame::temp, kTidyFree},      // 21
    {2, &Frame::temp, kTidyFree},      // 22
    {2, &Frame::temp, kDestroy},       // 23
    {23, &Frame::temp34, kDestroy},    // 24
    {23, &Frame::temp34, kTidyFree},   // 25
    {2, &Frame::temp, kTidyFree},      // 26
    {2, &Frame::temp, kTidyFree},      // 27
    {27, &Frame::temp34, kTidyFree},   // 28
    {28, &Frame::temp70, kTidyFree},   // 29
    {2, &Frame::temp, kDestroy},       // 30
    {2, &Frame::temp, kTidyFree},      // 31
    {1, &Frame::video, kTidyFree},     // 32
    {0, &Frame::password, kTidyFree},  // 33
    {-1, &Frame::login, kTidyFree},    // 34
};

void UnwindFrame(Frame& frame, int state) {
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == nullptr) {
            msvc6::GameOperatorDelete(frame.allocation);
        } else {
            Undo(frame.*entry.slot, entry.undo);
        }
        state = entry.toState;
    }
}

// `video` = the text (through a temporary; state `tempState`), or "" when
// there is none.
void SetVideo(Frame& frame, const char* file, volatile int& state, int tempState) {
    if (file != nullptr) {
        frame.temp.allocator = 0;
        msvc6::String_Tidy(&frame.temp, nullptr, 0);
        msvc6::String_AssignChars(&frame.temp, nullptr, file, msvc6::detail::Length(file));
        state = tempState;
        msvc6::String_AssignSubstr(&frame.video, nullptr, &frame.temp, 0, msvc6::detail::Npos());
        state = 2;
        msvc6::String_Tidy(&frame.temp, nullptr, 1);
    } else {
        const char* empty = texts::kEmpty.c_str();
        msvc6::String_AssignChars(&frame.video, nullptr, empty, msvc6::detail::Length(empty));
    }
}

void EraseAndFree(String* s) {
    s->Erase(0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// The video's two strings: the directory and the file (directory + video).
struct VideoStrings {
    String* directory;
    String* file;
    int first;  // the state with the directory built
};

// Plays the campaign video; on an error code shows it in a message box.
// States: first (directory), +1 (file), +2/+3 (erasing), then the message
// +4..+8.
void PlayCampaignVideo(menus::CDrawThread* self, Frame& frame, volatile int& state, std::uint32_t which,
                       const VideoStrings& strings, String* text, String* built, String* copy) {
    self->menuState = kStateVideo;
    S3RE_CALL(kShutdown, Dialog_Shutdown)(self->Element(), nullptr);
    const auto* directory = g_config.get().GetCDVideoDirectory(strings.directory, which);
    state = strings.first;
    const String* file = msvc6::Join(strings.file, directory, &frame.video);
    state = strings.first + 1;
    menus::CDrawer* const drawer =
        msvc6::DynamicCast<menus::CDrawer>(self->drawer, type_descriptor::kCGameDrawer, type_descriptor::kMenusCDrawer);
    const std::uint32_t code = drawer->PlayVideo(file);
    state = strings.first + 2;
    EraseAndFree(strings.file);
    state = strings.first + 3;
    EraseAndFree(strings.directory);
    state = 2;
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    // 0x496503: the error message.
    self->OnVideoFinished();
    const char* const errorText =
        self->graphics->TextAddress(kVideoErrorText, kAnyVariant);
    msvc6::Sprintf(frame.text, texts::kVideoErrorFormat.c_str(), errorText, code);
    const int message = strings.first + 4;
    text->allocator = 0;
    msvc6::String_Tidy(text, nullptr, 0);
    state = message;
    const std::uint8_t frameByte = 0;
    const auto* chars = built->FromText(frame.text, &frameByte);
    state = message + 1;
    const auto* copied = copy->FromSubstr(chars, 0, kAll, &frameByte);
    state = message + 2;
    msvc6::String_AssignSubstr(text, nullptr, copied, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(copy, nullptr, 1);
    msvc6::String_Tidy(built, nullptr, 1);
    state = message + 3;
    self->ShowMessageBox(text, 1);
    state = message + 4;
    EraseAndFree(text);
}

// After a campaign game: the CD, then the next mission's screen or video.
void ContinueCampaign(menus::CDrawThread* self, Frame& frame, volatile int& state) {
    const std::uint32_t cd =
        g_config.get().CampaignMissionCD(self->unk144);
    const auto* path = self->PromptForCD(&frame.temp, cd, 1);
    state = 5;
    const char* empty = texts::kEmpty.c_str();
    const bool haveCD = path->CompareChars(0, path->len, empty, msvc6::detail::Length(empty)) != 0;
    state = 6;
    frame.temp.Erase(0, msvc6::detail::Npos());
    state = 2;
    msvc6::String_Tidy(&frame.temp, nullptr, 1);
    if (!haveCD) {
        self->SetActualScreen(kStateMainMenu, 0);
        return;
    }
    if (g_gameOutcome.get() != 1) {
        self->SetActualScreen(kStateCampaign, 0);
        return;
    }
    const std::int32_t mission = self->unk144;
    if (mission < kGroupSize) {
        // 0x496369: the Roman/Egyptian/Asian campaigns: a video every second
        // mission.
        const std::int32_t next = ++self->unk144;
        if (next % 2 != 0) {
            self->SetActualScreen(kStateCampaign, 0);
            return;
        }
        SetVideo(frame, (&g_campaignVideos.get()[0])[next / 2 - 1], state, 7);
        self->unk108 = self->unk144 % 8 == 0 ? 0 : kVideoOriginCampaign;
        PlayCampaignVideo(self, frame, state, kSettlersVideos, {&frame.temp34, &frame.temp, 8}, &frame.temp,
                          &frame.temp70, &frame.temp34);
        return;
    }
    if (mission < 2 * kGroupSize) {
        // 0x4965fb: the second group: the campaign end after every eighth.
        const std::int32_t next = ++self->unk144;
        self->SetActualScreen(next % 8 != 0 ? kStateCampaign : kStateCampaignEnd, 0);
        return;
    }
    if (mission >= 3 * kGroupSize) {
        return;
    }
    // 0x49662a: the Amazons campaign.
    const std::int32_t next = ++self->unk144;
    const char* const* videos = &g_amazonsCampaignVideos.get()[0];
    if (next == 51) {
        SetVideo(frame, videos[1], state, 17);
    } else if (next == 56) {
        SetVideo(frame, videos[2], state, 18);
    } else if (next == 60) {
        SetVideo(frame, videos[3], state, 19);
    }
    const std::int32_t now = self->unk144;
    if (now == 63) {
        SetVideo(frame, videos[4], state, 20);
    } else if (now == 68) {
        SetVideo(frame, videos[5], state, 21);
    } else if (now == 72) {
        SetVideo(frame, videos[6], state, 22);
    }
    if (static_cast<std::uint32_t>(frame.video.CompareText(empty)) == 0) {
        self->SetActualScreen(kStateCampaign, 0);
        return;
    }
    const std::int32_t played = self->unk144;
    self->unk108 = played == 60 || played == 72 ? 0 : kVideoOriginCampaign;
    PlayCampaignVideo(self, frame, state, kAmazonsVideos, {&frame.temp, &frame.temp34, 23}, &frame.temp,
                      &frame.temp34, &frame.temp70);
}

}  // namespace

std::uint32_t __fastcall MenuDrawThread_OnGameEnded(menus::CDrawThread* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c, std::uint32_t d, std::uint32_t e);
using OnGameEndedFn = decltype(&MenuDrawThread_OnGameEnded);

S3RE_HOOK(0x00496190, MenuDrawThread_OnGameEnded, OnGameEndedFn, Original_MenuDrawThread_OnGameEnded,
          MenuDrawThread_OnGameEnded);

// Purpose: After a game has ended, decides where the menus go: back to the
// lobby logon after online play, to the main menu, or on in the campaign
// (asking for the mission's CD, playing the campaign video between
// missions, or the campaign end screen).
std::uint32_t __fastcall MenuDrawThread_OnGameEnded(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                 std::uint32_t, std::uint32_t, std::uint32_t) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(Frame) - sizeof(frame.text));
    volatile int state = -1;
    S3RE_TRY {
        msvc6::String_Tidy(&frame.login, nullptr, 0);
        state = 0;
        msvc6::String_Tidy(&frame.password, nullptr, 0);
        msvc6::String_Tidy(&frame.video, nullptr, 0);
        state = 2;
        std::uint8_t extra = 0;  // the original's upper bytes are unwritten frame bytes
        const std::uint8_t online =
            static_cast<std::uint8_t>(g_config.get()
                                          .GetLobbyLogin(&frame.login, &frame.password, &extra));
        if (online != 0) {
            // 0x496219: back to the lobby logon.
            auto* const block = static_cast<CLogonDialog*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kLogonDialogBytes));
            frame.allocation = block;
            state = 3;
            CLogonDialog* dialog = nullptr;
            if (block != nullptr) {
                dialog = block->Construct(self->graphics, self, self->shared, 0, static_cast<std::uint32_t>(online),
                                          &frame.login, &frame.password, static_cast<std::uint32_t>(extra), 1);
            }
            state = 2;
            self->SetActualScreen(kStateLogon, dialog);
        } else if (self->menuState != kStateCampaignGame) {
            self->SetActualScreen(kStateNotCampaign, 0);
        } else {
            const std::int32_t mission = self->unk144;
            if (mission == kNoMission || mission == kMissionSpecialB || mission == kMissionSpecialA) {
                // 0x496b3e: the main menu.
                self->unk144 = kNoMission;
                auto* const block = static_cast<CMainMenu*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kMainMenuBytes));
                frame.allocation = block;
                state = 4;
                CMainMenu* menu = nullptr;
                if (block != nullptr) {
                    menu = block->Construct(self->graphics, self, 1);
                }
                state = 2;
                self->SetActualScreen(kStateMainMenu, menu);
            } else {
                ContinueCampaign(self, frame, state);
            }
        }
        // 0x496b9a
        state = 32;
        EraseAndFree(&frame.video);
        state = 33;
        EraseAndFree(&frame.password);
        state = 34;
        EraseAndFree(&frame.login);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindFrame(frame, state);
        }
    } S3RE_END;
    return 1;
}

}  // namespace s3re::game
