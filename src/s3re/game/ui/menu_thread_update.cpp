// Menus::CDrawThread::Update (0x00493880; Dirk\netdialogs.cpp, round c4):
// the menu thread's per-frame update, vtable slot 13. thiscall, one stack
// argument (redraw: draw even when nothing changed), ret 4. The siblings
// are in menu_thread_start.cpp, menu_thread_screens.cpp and
// menu_thread_members.cpp; the layout in menus_layout.h.
//
// 1. 0x4938a1: menu state (+0x104) 0x14 (a `-map` startup map, set by
//    OnStart 0x4932e0) without a message box (+0x134): two WCValVector<int>
//    (0x4376b0 (10, 5), vtable 0x656b58): players and computers per party.
//    The map file: operator new 0x134, Dirk::CMapFile(0) 0x4a5a70 (null:
//    ThrowOutOfMemory("lpMap", netdialogs.cpp, 5197)); Open 0x4a5c80 (the
//    startup map GameConfig::StartMap 0x413c20 into a temporary, 1);
//    ReadPartySetup 0x4a67c0 (0, players, computers, &flag). Every player
//    is a computer but one (computers[0] = players[0] - 1, computers[i] =
//    players[i] for i >= 1; each element through operator[]'s index check
//    0x428ee0). GameSettings::NewGame 0x431ab0 (0, 0, 0, players,
//    computers, the map file, StartMap again, 0, 0, 0, HasAmazons 0x413bd0,
//    0, 60) on g_gameSettings; the containers' empty hook 0x59f200 on it.
//    Then:
//    - a map with chunk 0x40 (GetChunk 0x4a60f0 (0x40, 0) non-null; probably
//      a special/tutorial map): mission (+0x144) = 0x61, ReleaseChunk
//      0x4a6310 (0x40, 0), menu state 4, ExitMenus 0x496c90(1), the five
//      CD globals 0x7a7c10..0x7a7c20 = -1, GameConfig::ClearStartMap
//      0x413d50;
//    - else PromptForCD 0x497040 (cd 14, 1) into a temporary, compared with
//      "" (compare(0, size, "", 0) 0x40a140): a CD chosen: mission -1,
//      state 4, ExitMenus(1), ClearStartMap; none: state 1, ExitMenus(2);
//    and in every case ExitMenus(1) and ClearStartMap once more (ExitMenus
//    posts only once), the vectors destroyed (vtable 0x6559f8, 0x414590:
//    computers, then players). The map file is not freed (NewGame keeps it).
// 2. 0x493c32: state 13 (the start) without a message box: CD 0 not present
//    (IsCDPresent 0x497020) but one of the CDs 1, 2, 3: state 0. Otherwise
//    PromptForCD(1, 1) as above; none chosen: state 1, ExitMenus(2); a CD:
//    the intro video: state 10, +0x108 = 0, Dialog::Shutdown 0x416760 on the
//    CScreen's element, the file = GameConfig::GetCDVideoDirectory 0x412c30
//    (0) + "01_00_00.dat" (0x401c70), CDrawer::PlayVideo 0x4988d0 on
//    dynamic_cast<Menus::priv::CDrawer*>(+0x44); a non-zero error code (its
//    low word): OnVideoFinished 0x497c40, sprintf(text 0x900da, "%s (Error
//    code %i)", code) as a string (string(const char*) inlined: _Tidy(0),
//    assign 0x4021c0, a copy 0x4078a0, assign 0x401d60), ShowMessageBox
//    0x496d50 (text, 1). Temporaries: erase 0x407b10 (inlined in places)
//    and _Tidy(true).
// 3. 0x493fae: unless the state is 0x13, 4 or 5: wait for the thread's
//    waitables (+0x114: WaitFor 0x463100 (App::WaitTime 0x40d0e0 (6), 0)),
//    the signalled one or 0.
// 4. 0x493fdf: the events: while the event queue (+0xe8, its count +0x24)
//    or the CScreen (+0x54, HasQueuedMessages 0x417f50) has something: the
//    screen's queued messages (ProcessQueuedMessage 0x417df0), then one
//    event (PopEvent 0x496c50) to the CScreen element's slot 2 (5 dwords by
//    value), except code 0x10 when GameConfig::Byte58 0x412290 is set.
// 5. 0x494078: the wait returned the timer (+0xfc) or the shared data's
//    (+0xf0) object +4: the last message with code 0x30 to slot 2.
// 6. 0x4940b9: under the shared data's lock (GetLock 0x4672d0, CLock
//    0x60da00 / 0x60da20): its net state (+8) 6 (a lobby game starts): with
//    the CD (IsCDPresent(g_installedCdCopy3.get() | g_installedCdCopy0.get())) and state not 5:
//    ExitMenus(1), the shared data's UnlinkFromLobbyGame 0x4681d0 when
//    online (+0x15c), state 5; without: ExitMenus(2).
// 7. 0x494150: the element's NeedsRedraw 0x415830 (AL), the argument or
//    state 0x13, and state not 10 (a video): CDrawer::DrawAndFlip 0x497e50
//    (+0x44, the element). EAX: DrawAndFlip's; without drawing:
//    NeedsRedraw's EAX when AL was set, otherwise the argument.
//
// Known differences (docs/reimplementation_notes.md, "Uninitialized stack
// data in general"): the strings' allocator bytes are unwritten frame
// bytes in the original (esp+0x13), ours 0. The wait result of step 3 is
// a stale frame dword when the wait is skipped (the map file pointer after
// step 1, else whatever was there), ours 0 (WaitFor's "nothing"); the
// message of step 5 keeps the bytes 1..19 of the frame's message buffer
// (the last event, or older frame data), ours the last event of this call
// or zeros. On an exception the original's unwinding frees the temporary
// strings; ours frees the two vectors and the map file block only.

#include "game/logic/logic_thread_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_new_game.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/ptr_vector.h"
#include "game/ui/menu_thread_update.h"

#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
// msvc6/crt_rtti.cpp
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// fileformats/map_file_io.cpp
void __fastcall CMapFile_Open(game::fileformats::CMapFile* self, void*, const msvc6::String* path, std::uint32_t mode);
// fileformats/map_party_setup.cpp
// framework/game_config.cpp
msvc6::String* __fastcall GameConfig_StartMap(const GameConfig* self, void*, msvc6::String* out);
// framework/game_config_cd.cpp
// framework/game_config_fields.cpp
// framework/wait_times.cpp
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_locks.cpp
// graphics/graphics_helpers.cpp
// net/menu_shared_data.cpp
// ui/menu_drawer_video.cpp
// ui/menu_thread_members.cpp
void __fastcall MenuDrawThread_ExitMenus(menus::CDrawThread* self, void*, std::uint32_t code);
std::uint32_t __fastcall MenuDrawThread_IsCDPresent(menus::CDrawThread*, void*, std::uint32_t value);
std::uint32_t __fastcall MenuDrawThread_OnVideoFinished(menus::CDrawThread* self, void*);
ui::Message* __fastcall MenuDrawThread_PopEvent(menus::CDrawThread* self, void*, ui::Message* out);
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, const msvc6::String* a, std::uint32_t c);
// ui/prompt_for_cd.cpp
// ui/screen_element.cpp
// ui/ui_dialog_globals.cpp
std::uint32_t __fastcall Dialog_Shutdown(ui::CScreenElement* element, void*);
// ui/ui_screen_queue.cpp

namespace {

// See IsStartupMapNewGameCall (menu_thread_update.h).
bool g_inStartupMapNewGame = false;

using menus::CDrawThread;
using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kMapFileOpen = 0x004a5c80;         // Dirk::CMapFile::Open
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (fastcall)
constexpr std::uintptr_t kStartMap = 0x00413c20;            // GameConfig::StartMap(out)
S3RE_CODE_CONSTANT std::uintptr_t kNewGame = S3RE_CODE(0x00431ab0, Hooked_GameSettings_NewGame);             // GameSettings::NewGame
constexpr std::uintptr_t kShutdown = 0x00416760;            // Dialog::Shutdown
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;         // __RTDynamicCast (cdecl)
constexpr std::uintptr_t kPlayVideo = 0x004988d0;           // Menus::priv::CDrawer::PlayVideo
constexpr std::uintptr_t kWaitTime = 0x0040d0e0;            // App::WaitTime (fastcall, ECX = kind)
S3RE_CODE_CONSTANT std::uintptr_t kWaitFor = S3RE_CODE(0x00463100, Hooked_CWin32WaitableBag_WaitFor);             // Win32::CWin32WaitableBag::WaitFor(ms, throw)
S3RE_CODE_CONSTANT std::uintptr_t kHasQueuedMessages = S3RE_CODE(0x00417f50, CScreen_HasQueuedMessages);   // CScreen::HasQueuedMessages
constexpr std::uintptr_t kProcessQueuedMessage = 0x00417df0;  // CScreen::ProcessQueuedMessage
constexpr std::uintptr_t kDrawAndFlip = 0x00497e50;         // Menus::priv::CDrawer::DrawAndFlip

// Menu states (+0x104), as in menu_thread_screens.cpp.
enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateAfterNoCD = 1,     // no CD chosen: the menus end (ExitMenus(2))
    kStateStartGame = 4,
    kStateLobbyGame = 5,     // a lobby game is starting
    kStateVideo = 10,
    kStateStartup = 13,      // the constructor's default: the intro video
    kStateMenusDone = 0x13,  // not waited in, always drawn
    kStateStartupMap = 0x14,
};

constexpr std::uint32_t kExitStart = 1;    // ExitMenus codes
constexpr std::uint32_t kExitCancel = 2;

constexpr std::uint32_t kMapFileBytes = sizeof(fileformats::CMapFile);  // 0x134
constexpr std::uint32_t kLineMapFile = 5197;  // netdialogs.cpp
constexpr std::uint32_t kSpecialChunk = 0x40;  // a map with this chunk starts as mission 0x61
constexpr std::int32_t kSpecialMission = 0x61;
constexpr std::int32_t kNoMission = -1;
constexpr std::uint32_t kStartMapCD = 14;      // PromptForCD's CD for the startup map
constexpr std::uint32_t kIntroCD = 1;          // and for the intro video
constexpr std::uint32_t kGoodsObjectiveMinutes = 60;  // NewGame's last argument
constexpr std::uint32_t kIntroVideoDirectory = 0;     // GetCDVideoDirectory's argument
constexpr std::uint32_t kVideoErrorText = 0x900da;    // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;  // the copy's length (a literal, not npos)
constexpr std::uint32_t kWaitKindMenu = 6;            // App::WaitTime's kind
constexpr std::uint8_t kEventCodeIgnored = 0x10;      // dropped when GameConfig::Byte58
constexpr std::uint8_t kEventCodeTick = 0x30;         // sent on the timer / shared data's event
constexpr std::uint32_t kNetStateGameStarts = 6;

// The thread's members by offset (the CScreen's vbptr) and the shared data
// (+0xf0, CMenuSharedData; only partly known).

constexpr int kEventDwords = 5;
using Event = ui::Message;  // a menu event / message (its code: `type`)

// CWin32WaitableBag::WaitFor(ms, throw): the signalled object, null on a timeout.
using WaitForFn = void*(__fastcall*)(framework::CWaitableBag* self, void* edx, std::uint32_t timeout,
                                     std::uint32_t throwOnTimeout);

ui::CScreen* ScreenPart(CDrawThread* self) { return self; }

ui::CScreenElement* ScreenElement(CDrawThread* self) { return self->Element(); }

void ExitMenus(CDrawThread* self, std::uint32_t code) {
    self->ExitMenus(code);
}

void ClearStartMap() { g_config.get().ClearStartMap(); }

void EraseAndFree(String* s) {
    s->Erase(0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// PromptForCD into a temporary: true when a CD path was chosen (not "").
bool PromptForCD(CDrawThread* self, std::uint32_t cd) {
    String path{};
    const auto* result =
        self->PromptForCD(&path, cd, 1);
    const char* const empty = texts::kEmpty.c_str();
    const bool chosen = static_cast<std::uint32_t>(static_cast<const msvc6::String*>(result)->CompareChars(
                            0, result->len, empty, msvc6::detail::Length(empty))) != 0;
    EraseAndFree(&path);
    return chosen;
}

using IntVector = watcom::WCValOrderedVector<int>;

int& At(IntVector& vector, std::uint32_t index) { return vector[vector.Plain()->Index(index)]; }

fileformats::CMapFile* NewMapFile() {
    void* const block = msvc6::GameOperatorNew(kMapFileBytes);
    if (block == nullptr) {
        return 0;
    }
    fileformats::CMapFile* file = 0;
    S3RE_TRY {
        file = static_cast<fileformats::CMapFile*>(block)->Construct(0);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return file;
}

// 0x4938ee..0x493bfb with the vectors built.
void StartStartupMapWith(CDrawThread* self, IntVector& players, IntVector& computers) {
    fileformats::CMapFile* const mapFile = NewMapFile();
    if (mapFile == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpMap.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kLineMapFile);
    }
    String name{};
    mapFile->Open(g_config.get().StartMap(&name), 1);
    EraseAndFree(&name);
    std::uint8_t hasComputer = 0;
    mapFile->ReadPartySetup(0, players.Plain(), computers.Plain(), &hasComputer);

    // Every player is a computer but the human in party 0.
    const int& first = At(players, 0);
    int& firstComputers = At(computers, 0);
    firstComputers = first - 1;
    for (std::uint32_t party = 1; party < players.length; ++party) {
        const int& from = At(players, party);
        int& to = At(computers, party);
        to = from;
    }

    const msvc6::String* const mapName = g_config.get().StartMap(&name);
    const std::uint32_t amazons = g_config.get().HasAmazons();
    g_inStartupMapNewGame = true;  // tooling only (IsStartupMapNewGameCall)
    S3RE_CALL_TOOLED(0x00431ab0, Hooked_GameSettings_NewGame, decltype(&GameSettings_NewGame))(
        &g_gameSettings.get(), nullptr, 0, 0, 0, players.Plain(), computers.Plain(), mapFile, mapName, 0, 0, 0, amazons, 0,
        kGoodsObjectiveMinutes);
    g_inStartupMapNewGame = false;
    EraseAndFree(&name);  // (the _Tidy inlined)
    // (0x493a9d: the containers' empty error hook 0x59f200 on g_gameSettings.)

    if (mapFile->GetChunk(kSpecialChunk, 0) != 0) {
        self->unk144 = kSpecialMission;
        mapFile->ReleaseChunk(kSpecialChunk, 0);
        self->menuState = kStateStartGame;
        ExitMenus(self, kExitStart);
        g_installedCdCopy0 = -1;
        g_installedCdCopy1 = -1;
        g_installedCd = -1;
        g_installedCdCopy3 = -1;
        g_installedCdCopy4 = -1;
        ClearStartMap();
    } else if (PromptForCD(self, kStartMapCD)) {
        self->unk144 = kNoMission;
        self->menuState = kStateStartGame;
        ExitMenus(self, kExitStart);
        ClearStartMap();
    } else {
        self->menuState = kStateAfterNoCD;
        ExitMenus(self, kExitCancel);
    }
    ExitMenus(self, kExitStart);
    ClearStartMap();
}

// Step 1: the `-map` startup map.
void StartStartupMap(CDrawThread* self) {
    IntVector players;
    IntVector computers;
    StartStartupMapWith(self, players, computers);
}

// 0x493d46..0x493f99: the intro video; an error code in a message box.
void PlayIntroVideo(CDrawThread* self) {
    self->menuState = kStateVideo;
    self->unk108 = 0;
    S3RE_CALL(kShutdown, Dialog_Shutdown)(self->Element(), nullptr);
    String directory{};
    String file{};
    const auto* folder = g_config.get().GetCDVideoDirectory(&directory, kIntroVideoDirectory);
    const String* path =
        msvc6::Join(&file, folder, texts::kIntroVideoFile.c_str());
    menus::CDrawer* const drawer =
        msvc6::DynamicCast<menus::CDrawer>(self->drawer, type_descriptor::kCGameDrawer, type_descriptor::kMenusCDrawer);
    const std::uint32_t code = drawer->PlayVideo(path);
    EraseAndFree(&file);  // (erase inlined)
    EraseAndFree(&directory);
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    self->OnVideoFinished();
    char text[0x800];
    const char* const format =
        self->graphics->TextAddress(kVideoErrorText, kAnyVariant);
    msvc6::Sprintf(text, texts::kVideoErrorFormat.c_str(), format, code);
    const std::uint8_t frameByte = 0;  // the original's unwritten frame byte
    String message{};
    message.allocator = frameByte;
    msvc6::String_Tidy(&message, nullptr, 0);
    // (string(const char*) inlined; `text` is never null)
    String built{};
    built.allocator = frameByte;
    msvc6::String_Tidy(&built, nullptr, 0);
    msvc6::String_AssignChars(&built, nullptr, text, msvc6::detail::Length(text));
    String copy{};
    const auto* copied = copy.FromSubstr(&built, 0, kAll, &frameByte);
    msvc6::String_AssignSubstr(&message, nullptr, copied, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&built, nullptr, 1);
    self->ShowMessageBox(&message, 1);
    EraseAndFree(&message);
}

// Step 2: the start (state 13): the CD check and the intro video.
void StartupVideo(CDrawThread* self) {
    const auto present = [self](std::uint32_t cd) {
        return static_cast<std::uint8_t>(self->IsCDPresent(cd)) != 0;
    };
    if (!present(0) && (present(1) || present(2) || present(3))) {
        self->menuState = kStateMainMenu;
        return;
    }
    if (PromptForCD(self, kIntroCD)) {
        PlayIntroVideo(self);
    } else {
        self->menuState = kStateAfterNoCD;
        ExitMenus(self, kExitCancel);
    }
}

std::int32_t QueuedEvents(CDrawThread* self) {
    return self->event_queue->count;
}

bool ScreenHasMessages(CDrawThread* self) {
    return static_cast<std::uint8_t>(ScreenPart(self)->HasQueuedMessages()) != 0;
}

void SendToScreen(CDrawThread* self, const Event& event) {
    ScreenElement(self)->OnMessage(event);
}

// Step 4: the screen's queued messages and the menu events.
void DispatchEvents(CDrawThread* self, Event& event) {
    for (;;) {
        if (QueuedEvents(self) == 0 && !ScreenHasMessages(self)) {
            return;
        }
        while (ScreenHasMessages(self)) {
            ScreenPart(self)->ProcessQueuedMessage();
        }
        if (QueuedEvents(self) == 0) {
            continue;
        }
        Event popped;
        event = *self->PopEvent(&popped);
        if (static_cast<std::uint8_t>(g_config.get().Byte58()) != 0 &&
            event.type == kEventCodeIgnored) {
            continue;
        }
        SendToScreen(self, event);
    }
}

// Step 6: a lobby game that starts.
void FollowLobbyGame(CDrawThread* self) {
    MenuSharedData* const shared = self->shared;
    framework::CLock lock{};  // Win32::CLock
    lock.Lock(shared->GetLock());
    S3RE_TRY {
        if (shared->net_state == kNetStateGameStarts) {
            const std::uint32_t cd = static_cast<std::uint32_t>(g_installedCdCopy3.get() | g_installedCdCopy0.get());
            if (static_cast<std::uint8_t>(self->IsCDPresent(cd)) !=
                0) {
                if (self->menuState != kStateLobbyGame) {
                    ExitMenus(self, kExitStart);
                    if (shared->online != 0) {
                        shared->UnlinkFromLobbyGame();
                    }
                    self->menuState = kStateLobbyGame;
                }
            } else {
                ExitMenus(self, kExitCancel);
            }
        }
    } S3RE_FINALLY {
        lock.Unlock();
    } S3RE_END;
}

}  // namespace

bool StartGameFromStartMap(menus::CDrawThread* self) {
    if (static_cast<std::uint8_t>(self->IsCDPresent(kStartMapCD)) == 0) {
        return false;  // (the prompt for it needs the screen)
    }
    StartStartupMap(self);
    return self->menuState == kStateStartGame;
}

bool IsStartupMapNewGameCall() {
    return g_inStartupMapNewGame;
}

std::uint32_t menus::CDrawThread::Draw(std::uint32_t fullRedraw) {
    return S3RE_CALL_TOOLED(0x00493880, MenuDrawThread_UpdateWithTooling, decltype(&MenuDrawThread_Update))(
        this, nullptr, fullRedraw);
}

std::uint32_t __fastcall MenuDrawThread_Update(CDrawThread* self, void* /*edx*/, std::uint32_t redraw) {
    if (self->menuState == kStateStartupMap && self->unk134 == 0) {
        StartStartupMap(self);
    }
    if (self->menuState == kStateStartup && self->unk134 == 0) {
        StartupVideo(self);
    }

    const void* signalled = nullptr;
    if (self->menuState != kStateMenusDone && self->menuState != kStateStartGame &&
        self->menuState != kStateLobbyGame) {
        const std::uint32_t timeout = S3RE_CALL(kWaitTime, App_WaitTime)(kWaitKindMenu);
        signalled = S3RE_CALL_TOOLED(0x00463100, Hooked_CWin32WaitableBag_WaitFor, WaitForFn)(&self->waits, nullptr,
                                                                                              timeout, 0);
    }

    Event event{};
    DispatchEvents(self, event);

    if (signalled == self->timer || signalled == self->shared->net_from_event) {
        event.type = kEventCodeTick;
        SendToScreen(self, event);
    }

    FollowLobbyGame(self);

    std::uint32_t result = ScreenElement(self)->NeedsRedraw();
    if (static_cast<std::uint8_t>(result) == 0) {
        result = redraw;
        if (redraw == 0 && self->menuState != kStateMenusDone) {
            return result;
        }
    }
    if (self->menuState == kStateVideo) {
        return result;
    }
    return static_cast<menus::CDrawer*>(self->drawer)
        ->DrawAndFlip(ScreenElement(self));  // (the element looked up again)
}

}  // namespace s3re::game
