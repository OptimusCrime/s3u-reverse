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

#include "game/call.h"
#include "game/ui/menus_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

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
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
// msvc6/string.cpp
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_CampaignMissionCD(const void*, void*, std::int32_t mission);
// framework/game_config_cd.cpp
msvc6::String* __fastcall GameConfig_GetCDVideoDirectory(const GameConfig* self, void*, msvc6::String* result,
                                                         std::int32_t which);
// framework/game_config_lobby.cpp
std::uint32_t __fastcall GameConfig_GetLobbyLogin(const GameConfig* self, void*, msvc6::String* a, msvc6::String* b,
                                                  std::uint8_t* c);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/main_menu_construct.cpp
std::uintptr_t __fastcall CMainMenu_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                              std::uint32_t drawThread, std::uint32_t mostDerived);
// ui/menu_drawer_video.cpp
std::uint32_t __fastcall MenuDrawer_PlayVideo(game::menus::CDrawer* self, void*, const msvc6::String* file);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_OnVideoFinished(std::uintptr_t self, void*);
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);
// ui/menu_thread_screens.cpp
std::uint32_t __fastcall MenuDrawThread_SetActualScreen(std::uintptr_t self, void*, std::uint32_t state,
                                                        std::uint32_t screen);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_dialog_globals.cpp
std::uint32_t __cdecl Dialog_Shutdown();

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kGetLobbyLogin = 0x004125c0;      // GameConfig::GetLobbyLogin
constexpr std::uintptr_t kLogonConstruct = 0x00438d70;     // CLogonDialog::CLogonDialog
constexpr std::uintptr_t kMainMenuConstruct = 0x00474010;  // CMainMenu::CMainMenu
constexpr std::uintptr_t kSetActualScreen = 0x00494550;    // Menus::CDrawThread::SetActualScreen
constexpr std::uintptr_t kMissionCD = 0x00413bf0;          // GameConfig::CampaignMissionCD
constexpr std::uintptr_t kPromptForCD = 0x00497040;        // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kCompareChars = 0x0040a140;       // std::string::compare_pos_chars
constexpr std::uintptr_t kCompareText = 0x0040a0e0;        // std::string::compare_cstr
constexpr std::uintptr_t kStringErase = 0x00407b10;        // std::string::erase
constexpr std::uintptr_t kShutdown = 0x00416760;           // Dialog::Shutdown
constexpr std::uintptr_t kVideoDirectory = 0x00412c30;     // GameConfig::GetCDVideoDirectory
constexpr std::uintptr_t kConcat = 0x004077f0;             // std::string::string_concat_string (fastcall)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;        // __RTDynamicCast (cdecl)
constexpr std::uintptr_t kPlayVideo = 0x004988d0;          // Menus::priv::CDrawer::PlayVideo
constexpr std::uintptr_t kOnVideoFinished = 0x00497c40;    // Menus::CDrawThread::OnVideoFinished
constexpr std::uintptr_t kTextAddress = 0x005faaa0;        // CGraphicsData::TextAddress
constexpr std::uintptr_t kSprintf = 0x0061f27e;            // the CRT's sprintf
constexpr std::uintptr_t kStringFromText = 0x00407a50;     // std::string::string_cstr
constexpr std::uintptr_t kStringSubstr = 0x004078a0;       // std::string::string_substr
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;     // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);      // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);     // std::string::_Tidy(true)

constexpr std::size_t kDrawer = 0x44;
constexpr std::size_t kScreenVbPtr = 0x58;
constexpr std::size_t kDialogArgument = 0xf0;
constexpr std::size_t kResources = 0xf4;
constexpr std::size_t kMenuState = 0x104;
constexpr std::size_t kVideoOrigin = 0x108;
constexpr std::size_t kMission = 0x144;

constexpr std::size_t kLogonDialogBytes = 0x5b4;
constexpr std::size_t kMainMenuBytes = 0x98c;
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
    std::uint32_t allocation;  // +0x4c the new dialog
    char text[0x800];          // +0x80
};

struct FrameUnwind {
    int toState;
    String Frame::*slot;  // null: delete the allocation
    std::uintptr_t destroy;
};

const FrameUnwind kUnwindMap[] = {
    {-1, &Frame::login, kStringDestroy},     // 0
    {0, &Frame::password, kStringDestroy},   // 1
    {1, &Frame::video, kStringDestroy},      // 2
    {2, nullptr, 0},                         // 3
    {2, nullptr, 0},                         // 4
    {2, &Frame::temp, kStringDestroy},       // 5
    {2, &Frame::temp, kStringTidyFree},      // 6
    {2, &Frame::temp, kStringTidyFree},      // 7
    {2, &Frame::temp34, kStringDestroy},     // 8
    {8, &Frame::temp, kStringDestroy},       // 9
    {8, &Frame::temp, kStringTidyFree},      // 10
    {2, &Frame::temp34, kStringTidyFree},    // 11
    {2, &Frame::temp, kStringTidyFree},      // 12
    {12, &Frame::temp70, kStringTidyFree},   // 13
    {13, &Frame::temp34, kStringTidyFree},   // 14
    {2, &Frame::temp, kStringDestroy},       // 15
    {2, &Frame::temp, kStringTidyFree},      // 16
    {2, &Frame::temp, kStringTidyFree},      // 17
    {2, &Frame::temp, kStringTidyFree},      // 18
    {2, &Frame::temp, kStringTidyFree},      // 19
    {2, &Frame::temp, kStringTidyFree},      // 20
    {2, &Frame::temp, kStringTidyFree},      // 21
    {2, &Frame::temp, kStringTidyFree},      // 22
    {2, &Frame::temp, kStringDestroy},       // 23
    {23, &Frame::temp34, kStringDestroy},    // 24
    {23, &Frame::temp34, kStringTidyFree},   // 25
    {2, &Frame::temp, kStringTidyFree},      // 26
    {2, &Frame::temp, kStringTidyFree},      // 27
    {27, &Frame::temp34, kStringTidyFree},   // 28
    {28, &Frame::temp70, kStringTidyFree},   // 29
    {2, &Frame::temp, kStringDestroy},       // 30
    {2, &Frame::temp, kStringTidyFree},      // 31
    {1, &Frame::video, kStringTidyFree},     // 32
    {0, &Frame::password, kStringTidyFree},  // 33
    {-1, &Frame::login, kStringTidyFree},    // 34
};

void UnwindFrame(Frame& frame, int state) {
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == nullptr) {
            CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), frame.allocation);
        } else {
            CallThis(entry.destroy, &(frame.*entry.slot));
        }
        state = entry.toState;
    }
}

std::int32_t& Mission(std::uintptr_t self) { return Int(self, kMission); }

void SetActualScreen(std::uintptr_t self, std::uint32_t state, std::uint32_t screen) {
    CallThis(S3RE_CALL(kSetActualScreen, MenuDrawThread_SetActualScreen), self, state, screen);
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
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, msvc6::detail::Npos());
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
void PlayCampaignVideo(std::uintptr_t self, Frame& frame, volatile int& state, std::uint32_t which,
                       const VideoStrings& strings, String* text, String* built, String* copy) {
    Field(self, kMenuState) = kStateVideo;
    CallThis(S3RE_CALL(kShutdown, Dialog_Shutdown), ElementAt(self + kScreenVbPtr));
    const auto* directory = reinterpret_cast<const String*>(CallThis(
        S3RE_CALL(kVideoDirectory, GameConfig_GetCDVideoDirectory), g_config.address(), strings.directory, which));
    state = strings.first;
    const String* file = S3RE_CALL(kConcat, msvc6::String_ConcatString)(strings.file, directory, &frame.video);
    state = strings.first + 1;
    const std::uint32_t drawer = CallCdecl(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast), Field(self, kDrawer), 0,
                                           type_descriptor::kCGameDrawer, type_descriptor::kMenusCDrawer, 0);
    const std::uint32_t code = CallThis(S3RE_CALL(kPlayVideo, MenuDrawer_PlayVideo), drawer, file);
    state = strings.first + 2;
    EraseAndFree(strings.file);
    state = strings.first + 3;
    EraseAndFree(strings.directory);
    state = 2;
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    // 0x496503: the error message.
    CallThis(S3RE_CALL(kOnVideoFinished, MenuDrawThread_OnVideoFinished), self);
    const std::uint32_t errorText = CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress),
                                             Field(self, kResources), kVideoErrorText, kAnyVariant);
    CallCdecl(S3RE_CALL(kSprintf, msvc6::Crt_sprintf), frame.text, texts::kVideoErrorFormat.c_str(), errorText, code);
    const int message = strings.first + 4;
    text->allocator = 0;
    msvc6::String_Tidy(text, nullptr, 0);
    state = message;
    const std::uint8_t frameByte = 0;
    const auto* chars = reinterpret_cast<const String*>(
        CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), built, frame.text, &frameByte));
    state = message + 1;
    const auto* copied = reinterpret_cast<const String*>(
        CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), copy, chars, 0, kAll, &frameByte));
    state = message + 2;
    msvc6::String_AssignSubstr(text, nullptr, copied, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(copy, nullptr, 1);
    msvc6::String_Tidy(built, nullptr, 1);
    state = message + 3;
    CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), self, text, 1);
    state = message + 4;
    EraseAndFree(text);
}

// After a campaign game: the CD, then the next mission's screen or video.
void ContinueCampaign(std::uintptr_t self, Frame& frame, volatile int& state) {
    const std::uint32_t cd =
        CallThis(S3RE_CALL(kMissionCD, GameConfig_CampaignMissionCD), g_config.address(), Mission(self));
    const auto* path = reinterpret_cast<const String*>(
        CallThis(S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD), self, &frame.temp, cd, 1));
    state = 5;
    const char* empty = texts::kEmpty.c_str();
    const bool haveCD = S3RE_CALL(kCompareChars, msvc6::String_CompareChars)(path, nullptr, 0, path->len, empty,
                                                                             msvc6::detail::Length(empty)) != 0;
    state = 6;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &frame.temp, 0, msvc6::detail::Npos());
    state = 2;
    msvc6::String_Tidy(&frame.temp, nullptr, 1);
    if (!haveCD) {
        SetActualScreen(self, kStateMainMenu, 0);
        return;
    }
    if (g_gameOutcome.get() != 1) {
        SetActualScreen(self, kStateCampaign, 0);
        return;
    }
    const std::int32_t mission = Mission(self);
    if (mission < kGroupSize) {
        // 0x496369: the Roman/Egyptian/Asian campaigns: a video every second
        // mission.
        const std::int32_t next = ++Mission(self);
        if (next % 2 != 0) {
            SetActualScreen(self, kStateCampaign, 0);
            return;
        }
        SetVideo(frame, (&g_campaignVideos.get()[0])[next / 2 - 1], state, 7);
        Field(self, kVideoOrigin) = Mission(self) % 8 == 0 ? 0 : kVideoOriginCampaign;
        PlayCampaignVideo(self, frame, state, kSettlersVideos, {&frame.temp34, &frame.temp, 8}, &frame.temp,
                          &frame.temp70, &frame.temp34);
        return;
    }
    if (mission < 2 * kGroupSize) {
        // 0x4965fb: the second group: the campaign end after every eighth.
        const std::int32_t next = ++Mission(self);
        SetActualScreen(self, next % 8 != 0 ? kStateCampaign : kStateCampaignEnd, 0);
        return;
    }
    if (mission >= 3 * kGroupSize) {
        return;
    }
    // 0x49662a: the Amazons campaign.
    const std::int32_t next = ++Mission(self);
    const char* const* videos = &g_amazonsCampaignVideos.get()[0];
    if (next == 51) {
        SetVideo(frame, videos[1], state, 17);
    } else if (next == 56) {
        SetVideo(frame, videos[2], state, 18);
    } else if (next == 60) {
        SetVideo(frame, videos[3], state, 19);
    }
    const std::int32_t now = Mission(self);
    if (now == 63) {
        SetVideo(frame, videos[4], state, 20);
    } else if (now == 68) {
        SetVideo(frame, videos[5], state, 21);
    } else if (now == 72) {
        SetVideo(frame, videos[6], state, 22);
    }
    if (CallThis(S3RE_CALL(kCompareText, msvc6::String_CompareText), &frame.video, empty) == 0) {
        SetActualScreen(self, kStateCampaign, 0);
        return;
    }
    const std::int32_t played = Mission(self);
    Field(self, kVideoOrigin) = played == 60 || played == 72 ? 0 : kVideoOriginCampaign;
    PlayCampaignVideo(self, frame, state, kAmazonsVideos, {&frame.temp, &frame.temp34, 23}, &frame.temp,
                      &frame.temp34, &frame.temp70);
}

}  // namespace

std::uint32_t __fastcall CDrawThread_OnGameEnded(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c, std::uint32_t d, std::uint32_t e);
using OnGameEndedFn = decltype(&CDrawThread_OnGameEnded);

S3RE_HOOK(0x00496190, CDrawThread_OnGameEnded, OnGameEndedFn, Original_CDrawThread_OnGameEnded,
          CDrawThread_OnGameEnded);

// Purpose: After a game has ended, decides where the menus go: back to the
// lobby logon after online play, to the main menu, or on in the campaign
// (asking for the mission's CD, playing the campaign video between
// missions, or the campaign end screen).
std::uint32_t __fastcall CDrawThread_OnGameEnded(std::uintptr_t self, void*, std::uint32_t, std::uint32_t,
                                                 std::uint32_t, std::uint32_t, std::uint32_t) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(Frame) - sizeof(frame.text));
    volatile int state = -1;
    __try {
        msvc6::String_Tidy(&frame.login, nullptr, 0);
        state = 0;
        msvc6::String_Tidy(&frame.password, nullptr, 0);
        msvc6::String_Tidy(&frame.video, nullptr, 0);
        state = 2;
        std::uint8_t extra = 0;  // the original's upper bytes are unwritten frame bytes
        const std::uint8_t online =
            static_cast<std::uint8_t>(CallThis(S3RE_CALL(kGetLobbyLogin, GameConfig_GetLobbyLogin), g_config.address(),
                                               &frame.login, &frame.password, &extra));
        if (online != 0) {
            // 0x496219: back to the lobby logon.
            frame.allocation = CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), kLogonDialogBytes);
            state = 3;
            std::uint32_t dialog = 0;
            if (frame.allocation != 0) {
                dialog = CallThis(S3RE_CALL(kLogonConstruct, game::ui::CLogonDialog_Construct), frame.allocation,
                                  Field(self, kResources), self, Field(self, kDialogArgument), 0,
                                  static_cast<std::uint32_t>(online), &frame.login, &frame.password,
                                  static_cast<std::uint32_t>(extra), 1);
            }
            state = 2;
            SetActualScreen(self, kStateLogon, dialog);
        } else if (Field(self, kMenuState) != kStateCampaignGame) {
            SetActualScreen(self, kStateNotCampaign, 0);
        } else {
            const std::int32_t mission = Mission(self);
            if (mission == kNoMission || mission == kMissionSpecialB || mission == kMissionSpecialA) {
                // 0x496b3e: the main menu.
                Mission(self) = kNoMission;
                frame.allocation = CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), kMainMenuBytes);
                state = 4;
                std::uint32_t menu = 0;
                if (frame.allocation != 0) {
                    menu = CallThis(S3RE_CALL(kMainMenuConstruct, CMainMenu_Construct), frame.allocation,
                                    Field(self, kResources), self, 1);
                }
                state = 2;
                SetActualScreen(self, kStateMainMenu, menu);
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
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(frame, state);
        }
    }
    return 1;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the draw thread in the
// scene; every callee a recording stub (the strings passed by contents;
// GetLobbyLogin, PromptForCD and GetCDVideoDirectory fill their result
// strings at random; PlayVideo's error code random); g_gameOutcome random
// (restored). One case in four makes the n-th stub throw, some allocations
// fail.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kVbTables = 0x3e00;
constexpr std::size_t kTextAt = 0x3c00;

void MakeString(std::uint32_t at) {
    auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(at));
    std::memset(s, 0, sizeof(String));
    test::Rng& rng = scene::Current().rng;
    if (!rng.Chance(1, 3)) {
        char text[24];
        const std::uint32_t length = 1 + rng.Below(20);
        for (std::uint32_t i = 0; i < length; ++i) {
            text[i] = static_cast<char>('A' + rng.Below(26));
        }
        msvc6::String_AssignChars(s, nullptr, text, length);
    }
}

std::uint32_t __fastcall LogonStub(std::uint32_t self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                   std::uint32_t d, std::uint32_t flag, std::uint32_t login, std::uint32_t password,
                                   std::uint32_t extra, std::uint32_t mostDerived) {
    // The flag's upper bytes are unwritten frame bytes of the original's.
    const std::uint32_t values[9] = {a, b, c, d, flag & 0xff, login, password, extra & 0xff, mostDerived};
    return dt::LogCall(static_cast<std::uint32_t>(kLogonConstruct), self, values, 9);
}

std::uint32_t __fastcall ConcatStub(String* self, const String* left, const String* right) {
    const std::uint32_t values[2] = {dt::StringContents(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(left))),
                                     dt::StringContents(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(right)))};
    dt::LogCall(static_cast<std::uint32_t>(kConcat), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)),
                values, 2);
    std::memset(self, 0, sizeof(String));
    msvc6::String_AssignSubstr(self, nullptr, left, 0, msvc6::detail::Npos());
    msvc6::String_AppendSubstr(self, nullptr, right, 0, msvc6::detail::Npos());
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}

void Compare(test::Context& ctx, OnGameEndedFn ours, int cases) {
    const std::int32_t savedOutcome = g_gameOutcome.get();
    {
        dt::Stubs stubs;
        stubs.This<kGetLobbyLogin, 3>()
            .This<kMainMenuConstruct, 3>()
            .This<kSetActualScreen, 2>()
            .This<kMissionCD, 1>()
            .This<kPromptForCD, 3>()
            .This<kShutdown, 0>()
            .This<kVideoDirectory, 2>()
            .Cdecl<kDynamicCast, 5>()
            .This<kPlayVideo, 1>()
            .This<kOnVideoFinished, 0>()
            .This<kTextAddress, 2>()
            .This<kShowMessageBox, 2>()
            .Custom(kLogonConstruct, reinterpret_cast<const void*>(&LogonStub))
            .Custom(kConcat, reinterpret_cast<const void*>(&ConcatStub));
        dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kPlayVideo), 1u},
                                {static_cast<std::uint32_t>(kShowMessageBox), 1u}};
        dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kGetLobbyLogin), 7u},
                                {static_cast<std::uint32_t>(kPromptForCD), 1u},
                                {static_cast<std::uint32_t>(kVideoDirectory), 1u}};
        dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
            test::Rng& rng = scene::Current().rng;
            if (id == kGetLobbyLogin) {
                MakeString(args[0]);
                MakeString(args[1]);
                *reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(args[2])) = static_cast<std::uint8_t>(rng.Next32());
                *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 4) ? 1u : 0u);
            } else if (id == kPromptForCD || id == kVideoDirectory) {
                MakeString(args[0]);
                *eax = args[0];
            } else if (id == kPlayVideo) {
                *eax = rng.Chance(1, 2) ? (rng.Next32() & 0xffff0000u) : rng.Next32();
            } else if (id == kTextAddress) {
                *eax = scene::SceneAt(kTextAt);
            }
            return true;
        };

        static std::uint8_t initial[scene::kSceneBytes];
        for (int i = 0; i < cases; ++i) {
            test::Rng fill(ctx.rng().Next64());
            std::uint8_t* s = scene::Current().scene;
            fill.Fill(s, scene::kSceneBytes);
            dt::SceneVbPtr(kThis + kScreenVbPtr, kVbTables, 0xf8);
            scene::Put32(kThis + kMenuState, fill.Chance(4, 5) ? kStateCampaignGame : fill.Below(20));
            std::int32_t mission = static_cast<std::int32_t>(fill.Below(76));
            if (fill.Chance(1, 8)) {
                const std::int32_t special[] = {kNoMission, kMissionSpecialA, kMissionSpecialB, -5, 0x63};
                mission = special[fill.Below(5)];
            }
            scene::Put32(kThis + kMission, static_cast<std::uint32_t>(mission));
            scene::PutText(fill, kTextAt);
            std::memcpy(initial, s, sizeof(initial));
            const std::uint32_t self = scene::SceneAt(kThis);
            const std::int32_t outcome = fill.Chance(3, 4) ? 1 : static_cast<std::int32_t>(fill.Below(3));
            const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(16)) : -1;
            scene::RunOptions options;
            options.seed = fill.Next64();
            if (fill.Chance(1, 6)) {
                // the dialog's allocation (the strings' failures would only crash both)
                options.failSize = fill.Chance(1, 2) ? kLogonDialogBytes : kMainMenuBytes;
            }
            const std::uint32_t args[5] = {fill.Next32(), fill.Next32(), fill.Next32(), fill.Next32(), fill.Next32()};
            const auto run = [&](OnGameEndedFn fn) {
                return dt::RunCase(initial, options, throwAt, [&] {
                    g_gameOutcome.get() = outcome;
                    return fn(self, nullptr, args[0], args[1], args[2], args[3], args[4]);
                });
            };
            const scene::Result a = run(Original_CDrawThread_OnGameEnded);
            const scene::Result b = run(ours);
            if (!scene::Same(ctx, a, b, 0xffu, "OnGameEnded", i)) {
                dt::ReportLogDifference(ctx, a, b);
                break;
            }
        }
        dt::Ctl().effect = nullptr;
        dt::Ctl().stringArgs.clear();
        dt::Ctl().outputArgs.clear();
    }
    g_gameOutcome.get() = savedOutcome;
}

// Wrong: the Amazons videos' origin always 16.
std::uint32_t __fastcall WrongOnGameEnded(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                          std::uint32_t c, std::uint32_t d, std::uint32_t e) {
    const std::uint32_t result = CDrawThread_OnGameEnded(self, edx, a, b, c, d, e);
    if (Field(self, kVideoOrigin) == 0) {
        Field(self, kVideoOrigin) = kVideoOriginCampaign;
    }
    return result;
}

}  // namespace

S3RE_TEST(DrawThreadOnGameEnded_MatchOriginal) {
    Compare(ctx, &CDrawThread_OnGameEnded, 2000);
}

S3RE_TEST(DrawThreadOnGameEnded_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnGameEnded, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
