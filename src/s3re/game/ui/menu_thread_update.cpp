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
//    the CD (IsCDPresent(g_cdUnk1c.get() | g_cdTriedFirst.get())) and state not 5:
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

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/ptr_vector.h"
#include "game/ui/menu_thread_update.h"

#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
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
msvc6::String* __fastcall GameConfig_StartMap(const GameConfig* self, void*, msvc6::String* out);
std::uint32_t __fastcall GameConfig_ClearStartMap(GameConfig* self, void*);
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*);
// framework/game_config_cd.cpp
msvc6::String* __fastcall GameConfig_GetCDVideoDirectory(const GameConfig* self, void*, msvc6::String* result,
                                                         std::int32_t which);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Byte58(const GameConfig* self, void*);
// framework/wait_times.cpp
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/menu_shared_data.cpp
std::uint32_t __fastcall CMenuSharedData_UnlinkFromLobbyGame(MenuSharedData* self, void*);
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/menu_drawer_video.cpp
std::uint32_t __fastcall MenuDrawer_PlayVideo(game::menus::CDrawer* self, void*, const msvc6::String* file);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ExitMenus(std::uintptr_t self, void*, std::uint32_t code);
std::uint32_t __fastcall MenuDrawThread_IsCDPresent(std::uintptr_t, void*, std::uint32_t value);
std::uint32_t __fastcall MenuDrawThread_OnVideoFinished(std::uintptr_t self, void*);
std::uint32_t __fastcall MenuDrawThread_PopEvent(std::uintptr_t self, void*, std::uint32_t out);
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);
std::uint32_t __fastcall MenuDrawer_DrawAndFlip(std::uintptr_t self, void*, std::uint32_t element);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_NeedsRedraw(ui::CScreenElement* self, void*);
// ui/ui_dialog_globals.cpp
std::uint32_t __cdecl Dialog_Shutdown();
// ui/ui_screen_queue.cpp
std::uint32_t __fastcall CScreen_ProcessQueuedMessage(std::uintptr_t self, void*);

namespace {

// See IsStartupMapNewGameCall (menu_thread_update.h).
bool g_inStartupMapNewGame = false;

using menus::CDrawThread;
using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector_int::WCValVector_int(capacity, grow)
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // WCBareVectorBase_int::~WCBareVectorBase_int
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;          // watcom::PtrVector::IndexCheck (operator[])
constexpr std::uintptr_t kMapFileConstruct = 0x004a5a70;    // Dirk::CMapFile::CMapFile
constexpr std::uintptr_t kMapFileOpen = 0x004a5c80;         // Dirk::CMapFile::Open
constexpr std::uintptr_t kReadPartySetup = 0x004a67c0;      // Dirk::CMapFile::ReadPartySetup
constexpr std::uintptr_t kGetChunk = 0x004a60f0;            // Dirk::CMapFile::GetChunk
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;        // Dirk::CMapFile::ReleaseChunk
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (fastcall)
constexpr std::uintptr_t kStartMap = 0x00413c20;            // GameConfig::StartMap(out)
constexpr std::uintptr_t kHasAmazons = 0x00413bd0;          // GameConfig::HasAmazons
constexpr std::uintptr_t kClearStartMap = 0x00413d50;       // GameConfig::ClearStartMap
S3RE_CODE_CONSTANT std::uintptr_t kNewGame = S3RE_CODE(0x00431ab0, Hooked_GameSettings_NewGame);             // GameSettings::NewGame
constexpr std::uintptr_t kExitMenus = 0x00496c90;           // Menus::CDrawThread::ExitMenus
constexpr std::uintptr_t kPromptForCD = 0x00497040;         // Menus::CDrawThread::PromptForCD(out, cd, flag)
constexpr std::uintptr_t kIsCDPresent = 0x00497020;         // Menus::CDrawThread::IsCDPresent
constexpr std::uintptr_t kCompareChars = 0x0040a140;        // std::string::compare_pos_chars
constexpr std::uintptr_t kStringErase = 0x00407b10;         // std::string::erase
constexpr std::uintptr_t kShutdown = 0x00416760;            // Dialog::Shutdown
constexpr std::uintptr_t kVideoDirectory = 0x00412c30;      // GameConfig::GetCDVideoDirectory(out, which)
constexpr std::uintptr_t kConcatChars = 0x00401c70;         // std::string::string_concat_cstr (fastcall)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;         // __RTDynamicCast (cdecl)
constexpr std::uintptr_t kPlayVideo = 0x004988d0;           // Menus::priv::CDrawer::PlayVideo
constexpr std::uintptr_t kOnVideoFinished = 0x00497c40;     // Menus::CDrawThread::OnVideoFinished
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress
constexpr std::uintptr_t kSprintf = 0x0061f27e;             // the CRT's sprintf
constexpr std::uintptr_t kStringSubstr = 0x004078a0;        // std::string::string_substr
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;      // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kWaitTime = 0x0040d0e0;            // App::WaitTime (fastcall, ECX = kind)
S3RE_CODE_CONSTANT std::uintptr_t kWaitFor = S3RE_CODE(0x00463100, Hooked_CWin32WaitableBag_WaitFor);             // Win32::CWin32WaitableBag::WaitFor(ms, throw)
S3RE_CODE_CONSTANT std::uintptr_t kHasQueuedMessages = S3RE_CODE(0x00417f50, CScreen_HasQueuedMessages);   // CScreen::HasQueuedMessages
constexpr std::uintptr_t kProcessQueuedMessage = 0x00417df0;  // CScreen::ProcessQueuedMessage
constexpr std::uintptr_t kPopEvent = 0x00496c50;            // Menus::CDrawThread::PopEvent
constexpr std::uintptr_t kConfigByte58 = 0x00412290;        // GameConfig::Byte58
constexpr std::uintptr_t kGetLock = 0x004672d0;             // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;       // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;         // Win32::CLock::~CLock
constexpr std::uintptr_t kUnlinkFromLobbyGame = 0x004681d0;  // CMenuSharedData::UnlinkFromLobbyGame
constexpr std::uintptr_t kNeedsRedraw = 0x00415830;         // CScreenElement::NeedsRedraw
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

constexpr std::uint32_t kVectorCapacity = 10;  // the two party vectors (capacity, grow)
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kMapFileBytes = 0x134;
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
constexpr std::size_t kScreenVbPtr = 0x58;
constexpr std::size_t kWaitables = 0x114;
constexpr std::size_t kQueueCount = 0x24;        // the event queue's count
constexpr std::size_t kSharedEvent = 0x04;       // CMenuSharedData: an event it signals
constexpr std::size_t kSharedNetState = 0x08;
constexpr std::size_t kSharedOnline = 0x15c;

constexpr int kEventDwords = 5;
struct Event {  // a menu event / message (5 dwords; the code in the low byte)
    std::uint32_t d[kEventDwords];
};

std::uintptr_t Self(CDrawThread* self) { return reinterpret_cast<std::uintptr_t>(self); }

std::uintptr_t ScreenPart(CDrawThread* self) { return Self(self) + offsetof(CDrawThread, screen); }

std::uintptr_t ScreenElement(CDrawThread* self) { return ElementAt(Self(self) + kScreenVbPtr); }

void ExitMenus(CDrawThread* self, std::uint32_t code) {
    CallThis(S3RE_CALL(kExitMenus, MenuDrawThread_ExitMenus), self, code);
}

void ClearStartMap() { CallThis(S3RE_CALL(kClearStartMap, GameConfig_ClearStartMap), g_config.address()); }

void EraseAndFree(String* s) {
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// PromptForCD into a temporary: true when a CD path was chosen (not "").
bool PromptForCD(CDrawThread* self, std::uint32_t cd) {
    String path{};
    const auto* result =
        reinterpret_cast<const String*>(CallThis(S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD), self, &path, cd, 1));
    const char* const empty = texts::kEmpty.c_str();
    const bool chosen = CallThis(S3RE_CALL(kCompareChars, msvc6::String_CompareChars), result, 0, result->len, empty,
                                 msvc6::detail::Length(empty)) != 0;
    EraseAndFree(&path);
    return chosen;
}

std::uint32_t& Element(watcom::VectorBase& vector, std::uint32_t index) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(vector.data))[index];
}

std::uint32_t Index(watcom::VectorBase& vector, std::uint32_t index) {
    return CallThis(S3RE_CALL(kIndexCheck, watcom::PtrVector_Index), &vector, index);
}

std::uint32_t NewMapFile() {
    void* const block = msvc6::GameOperatorNew(kMapFileBytes);
    if (block == nullptr) {
        return 0;
    }
    std::uint32_t file = 0;
    __try {
        file = CallThis(S3RE_CALL(kMapFileConstruct, CMapFile_Construct), block, 0);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return file;
}

// 0x4938ee..0x493bfb with the vectors built.
void StartStartupMapWith(CDrawThread* self, watcom::VectorBase& players, watcom::VectorBase& computers) {
    const std::uint32_t mapFile = NewMapFile();
    if (mapFile == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpMap.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kLineMapFile);
    }
    String name{};
    CallThis(S3RE_CALL(kMapFileOpen, CMapFile_Open), mapFile,
             CallThis(S3RE_CALL(kStartMap, GameConfig_StartMap), g_config.address(), &name), 1);
    EraseAndFree(&name);
    std::uint8_t hasComputer = 0;
    CallThis(S3RE_CALL(kReadPartySetup, CMapFile_ReadPartySetup), mapFile, 0, &players, &computers, &hasComputer);

    // Every player is a computer but the human in party 0.
    const std::uint32_t* first = &Element(players, Index(players, 0));
    const std::uint32_t at = Index(computers, 0);
    Element(computers, at) = *first - 1;
    for (std::uint32_t party = 1; party < players.length; ++party) {
        const std::uint32_t* from = &Element(players, Index(players, party));
        const std::uint32_t to = Index(computers, party);
        Element(computers, to) = *from;
    }

    const std::uint32_t mapName = CallThis(S3RE_CALL(kStartMap, GameConfig_StartMap), g_config.address(), &name);
    const std::uint32_t amazons = CallThis(S3RE_CALL(kHasAmazons, GameConfig_HasAmazons), g_config.address());
    g_inStartupMapNewGame = true;  // tooling only (IsStartupMapNewGameCall)
    CallThis(kNewGame, g_gameSettings.address(), 0, 0, 0, &players, &computers, mapFile, mapName, 0, 0, 0, amazons,
             0, kGoodsObjectiveMinutes);
    g_inStartupMapNewGame = false;
    EraseAndFree(&name);  // (the _Tidy inlined)
    // (0x493a9d: the containers' empty error hook 0x59f200 on g_gameSettings.)

    if (CallThis(S3RE_CALL(kGetChunk, CMapFile_GetChunk), mapFile, kSpecialChunk, 0) != 0) {
        self->unk144 = kSpecialMission;
        CallThis(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk), mapFile, kSpecialChunk, 0);
        self->menuState = kStateStartGame;
        ExitMenus(self, kExitStart);
        g_cdTriedFirst = -1;
        g_cdUnk14 = -1;
        g_installedCd = -1;
        g_cdUnk1c = -1;
        g_cdUnk20 = -1;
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

void DestroyIntVector(watcom::VectorBase& vector) {
    vector.vtable = vtables::kWCVectorBase_int;
    CallThis(S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy), &vector);
}

// Step 1: the `-map` startup map.
void StartStartupMap(CDrawThread* self) {
    watcom::VectorBase players{};
    watcom::VectorBase computers{};
    CallThis(S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct), &players, kVectorCapacity, kVectorGrow);
    players.vtable = vtables::kWCValOrderedVector_int;
    CallThis(S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct), &computers, kVectorCapacity, kVectorGrow);
    computers.vtable = vtables::kWCValOrderedVector_int;
    __try {
        StartStartupMapWith(self, players, computers);
    } __finally {
        DestroyIntVector(computers);
        DestroyIntVector(players);
    }
}

// 0x493d46..0x493f99: the intro video; an error code in a message box.
void PlayIntroVideo(CDrawThread* self) {
    self->menuState = kStateVideo;
    self->unk108 = 0;
    CallThis(S3RE_CALL(kShutdown, Dialog_Shutdown), ScreenElement(self));
    String directory{};
    String file{};
    const auto* folder =
        reinterpret_cast<const String*>(CallThis(S3RE_CALL(kVideoDirectory, GameConfig_GetCDVideoDirectory),
                                                 g_config.address(), &directory, kIntroVideoDirectory));
    const String* path =
        S3RE_CALL(kConcatChars, msvc6::String_ConcatChars)(&file, folder, texts::kIntroVideoFile.c_str());
    const std::uint32_t drawer = CallCdecl(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast), self->drawer, 0,
                                           type_descriptor::kCGameDrawer, type_descriptor::kMenusCDrawer, 0);
    const std::uint32_t code = CallThis(S3RE_CALL(kPlayVideo, MenuDrawer_PlayVideo), drawer, path);
    EraseAndFree(&file);  // (erase inlined)
    EraseAndFree(&directory);
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    CallThis(S3RE_CALL(kOnVideoFinished, MenuDrawThread_OnVideoFinished), self);
    char text[0x800];
    const std::uint32_t format =
        CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), self->resources, kVideoErrorText, kAnyVariant);
    CallCdecl(S3RE_CALL(kSprintf, msvc6::Crt_sprintf), text, texts::kVideoErrorFormat.c_str(), format, code);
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
    const auto* copied = reinterpret_cast<const String*>(
        CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), &copy, &built, 0, kAll, &frameByte));
    msvc6::String_AssignSubstr(&message, nullptr, copied, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&built, nullptr, 1);
    CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), self, &message, 1);
    EraseAndFree(&message);
}

// Step 2: the start (state 13): the CD check and the intro video.
void StartupVideo(CDrawThread* self) {
    const auto present = [self](std::uint32_t cd) {
        return static_cast<std::uint8_t>(CallThis(S3RE_CALL(kIsCDPresent, MenuDrawThread_IsCDPresent), self, cd)) != 0;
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

std::uint32_t QueuedEvents(CDrawThread* self) { return Field(self->event_queue, kQueueCount); }

bool ScreenHasMessages(CDrawThread* self) {
    return static_cast<std::uint8_t>(CallThis(kHasQueuedMessages, ScreenPart(self))) != 0;
}

void SendToScreen(CDrawThread* self, const Event& event) {
    CallVirtual(ScreenElement(self), 2, event.d[0], event.d[1], event.d[2], event.d[3], event.d[4]);
}

// Step 4: the screen's queued messages and the menu events.
void DispatchEvents(CDrawThread* self, Event& event) {
    for (;;) {
        if (QueuedEvents(self) == 0 && !ScreenHasMessages(self)) {
            return;
        }
        while (ScreenHasMessages(self)) {
            CallThis(S3RE_CALL(kProcessQueuedMessage, CScreen_ProcessQueuedMessage), ScreenPart(self));
        }
        if (QueuedEvents(self) == 0) {
            continue;
        }
        Event popped;
        event = *reinterpret_cast<const Event*>(
            static_cast<std::uintptr_t>(CallThis(S3RE_CALL(kPopEvent, MenuDrawThread_PopEvent), self, &popped)));
        if (static_cast<std::uint8_t>(CallThis(S3RE_CALL(kConfigByte58, GameConfig_Byte58), g_config.address())) != 0 &&
            static_cast<std::uint8_t>(event.d[0]) == kEventCodeIgnored) {
            continue;
        }
        SendToScreen(self, event);
    }
}

// Step 6: a lobby game that starts.
void FollowLobbyGame(CDrawThread* self) {
    const std::uintptr_t shared = self->unk0f0;
    std::uint32_t lock = 0;  // Win32::CLock
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), shared));
    __try {
        if (Field(shared, kSharedNetState) == kNetStateGameStarts) {
            const std::uint32_t cd = static_cast<std::uint32_t>(g_cdUnk1c.get() | g_cdTriedFirst.get());
            if (static_cast<std::uint8_t>(CallThis(S3RE_CALL(kIsCDPresent, MenuDrawThread_IsCDPresent), self, cd)) !=
                0) {
                if (self->menuState != kStateLobbyGame) {
                    ExitMenus(self, kExitStart);
                    if (Byte(shared, kSharedOnline) != 0) {
                        CallThis(S3RE_CALL(kUnlinkFromLobbyGame, CMenuSharedData_UnlinkFromLobbyGame), shared);
                    }
                    self->menuState = kStateLobbyGame;
                }
            } else {
                ExitMenus(self, kExitCancel);
            }
        }
    } __finally {
        CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
    }
}

}  // namespace

bool IsStartupMapNewGameCall() {
    return g_inStartupMapNewGame;
}

std::uint32_t __fastcall MenuDrawThread_Update(CDrawThread* self, void* /*edx*/, std::uint32_t redraw) {
    if (self->menuState == kStateStartupMap && self->unk134 == 0) {
        StartStartupMap(self);
    }
    if (self->menuState == kStateStartup && self->unk134 == 0) {
        StartupVideo(self);
    }

    std::uint32_t signalled = 0;
    if (self->menuState != kStateMenusDone && self->menuState != kStateStartGame &&
        self->menuState != kStateLobbyGame) {
        const std::uint32_t timeout = S3RE_CALL(kWaitTime, App_WaitTime)(kWaitKindMenu);
        signalled = CallThis(kWaitFor, Self(self) + kWaitables, timeout, 0);
    }

    Event event{};
    DispatchEvents(self, event);

    if (signalled == self->timer || signalled == Field(self->unk0f0, kSharedEvent)) {
        reinterpret_cast<std::uint8_t*>(event.d)[0] = kEventCodeTick;
        SendToScreen(self, event);
    }

    FollowLobbyGame(self);

    std::uint32_t result = CallThis(S3RE_CALL(kNeedsRedraw, CScreenElement_NeedsRedraw), ScreenElement(self));
    if (static_cast<std::uint8_t>(result) == 0) {
        result = redraw;
        if (redraw == 0 && self->menuState != kStateMenusDone) {
            return result;
        }
    }
    if (self->menuState == kStateVideo) {
        return result;
    }
    return CallThis(S3RE_CALL(kDrawAndFlip, MenuDrawer_DrawAndFlip), self->drawer,
                    ScreenElement(self));  // (the element looked up again)
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (round c4, run since the testing round t2; game/ui/dialog_test_kit.h
// on test/scene.h): the thread in the scene with its CScreen element (vbptr
// +0x58, the fake thiscall vtable: slot 2 takes the 5-dword message); every
// callee but the string, vector and sprintf code and ThrowOutOfMemory a
// recording stub. StartMap, PromptForCD and GetCDVideoDirectory fill their
// result strings at random; ReadPartySetup sets both vectors' lengths and
// the players; PopEvent decrements the queue count; WaitFor returns the
// timer or the shared data's event only when an event will be popped (the
// tick message's other bytes are stale frame data in the original, see
// the known differences). No stub throws (the original's unwinding frees
// temporaries ours doesn't); the map file's allocation fails now and then
// (ThrowOutOfMemory, real; both free the vectors). The original runs
// through the hook's trampoline (FindHook).
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kQueue = 0x800;
constexpr std::size_t kShared = 0x900;
constexpr std::size_t kSharedEventAt = 0x8f0;  // (an address only)
constexpr std::size_t kTimerAt = 0xb00;
constexpr std::size_t kDrawerAt = 0xb40;
constexpr std::size_t kTextAt = 0x3c00;
constexpr std::size_t kVbTables = 0x3e00;
constexpr std::int32_t kElementDisplacement = 0xf8;  // +0x58 -> +0x150

void MakeString(std::uint32_t at, bool allowEmpty) {
    auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(at));
    std::memset(s, 0, sizeof(String));
    test::Rng& rng = scene::Current().rng;
    if (!allowEmpty || !rng.Chance(1, 3)) {
        char text[24];
        const std::uint32_t length = 1 + rng.Below(20);
        for (std::uint32_t i = 0; i < length; ++i) {
            text[i] = static_cast<char>('A' + rng.Below(26));
        }
        msvc6::String_AssignChars(s, nullptr, text, length);
    }
}

std::uint32_t QueueCount() { return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
                                 scene::SceneAt(kQueue + kQueueCount))); }

bool Effect(std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int, std::uint32_t* eax) {
    test::Rng& rng = scene::Current().rng;
    switch (id) {
    case kStartMap:
    case kVideoDirectory:
        MakeString(args[0], false);
        *eax = args[0];
        return true;
    case kPromptForCD:
        MakeString(args[0], true);
        *eax = args[0];
        return true;
    case kMapFileConstruct:
    case kLockConstruct:
        *eax = self;
        return true;
    case kReadPartySetup: {
        const std::uint32_t parties = 1 + rng.Below(6);
        auto* players = reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(args[1]));
        auto* computers = reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(args[2]));
        players->length = parties;
        computers->length = parties;
        if (players->data != 0 && players->capacity >= parties) {
            for (std::uint32_t i = 0; i < parties; ++i) {
                Element(*players, i) = rng.Below(5);
            }
        }
        *eax = (rng.Next32() & 0xffffff00u) | 1;
        return true;
    }
    case kPopEvent: {
        auto* count = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(scene::SceneAt(kQueue + kQueueCount)));
        --*count;
        auto* out = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0]));
        for (int i = 0; i < kEventDwords; ++i) {
            out[i] = rng.Next32();
        }
        const std::uint8_t codes[4] = {kEventCodeIgnored, kEventCodeIgnored, 3,
                                       static_cast<std::uint8_t>(rng.Next32())};
        out[0] = (out[0] & 0xffffff00u) | codes[rng.Below(4)];
        *eax = args[0];
        return true;
    }
    case kWaitFor: {
        const std::uint32_t choices[4] = {0, scene::SceneAt(kTimerAt), scene::SceneAt(kSharedEventAt),
                                          rng.Next32() & 0xfffffff0u};
        *eax = QueueCount() == 0 ? 0 : choices[rng.Below(4)];
        return true;
    }
    case kHasQueuedMessages:
        *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 2) ? 1u : 0u);
        return true;
    case kPlayVideo:
        *eax = rng.Chance(1, 2) ? (rng.Next32() & 0xffff0000u) : rng.Next32();
        return true;
    case kTextAddress:
        *eax = scene::SceneAt(kTextAt);
        return true;
    default:
        return false;
    }
}

void Compare(test::Context& ctx, MenuDrawThreadUpdateFn ours, int cases) {
    std::uintptr_t address = 0;
    const void* originalPointer = nullptr;
    if (!hooks::FindHook("MenuDrawThread_Update", &address, &originalPointer)) {
        ctx.Fail(__FILE__, __LINE__, "hook MenuDrawThread_Update not found");
        return;
    }
    const auto original = reinterpret_cast<MenuDrawThreadUpdateFn>(originalPointer);
    dt::Stubs stubs;
    stubs.This<kMapFileConstruct, 1>()
        .This<kMapFileOpen, 2>()
        .This<kReadPartySetup, 4>()
        .This<kGetChunk, 2>()
        .This<kReleaseChunk, 2>()
        .This<kStartMap, 1>()
        .This<kHasAmazons, 0>()
        .This<kClearStartMap, 0>()
        .This<kNewGame, 13>()
        .This<kExitMenus, 1>()
        .This<kPromptForCD, 3>()
        .This<kIsCDPresent, 1>()
        .This<kShutdown, 0>()
        .This<kVideoDirectory, 2>()
        .Cdecl<kDynamicCast, 5>()
        .This<kPlayVideo, 1>()
        .This<kOnVideoFinished, 0>()
        .This<kTextAddress, 2>()
        .This<kShowMessageBox, 2>()
        .This<kWaitTime, 0>()  // (fastcall: the kind in ECX, logged as `this`)
        .This<kWaitFor, 2>()
        .This<kHasQueuedMessages, 0>()
        .This<kProcessQueuedMessage, 0>()
        .This<kPopEvent, 1>()
        .This<kConfigByte58, 0>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kUnlinkFromLobbyGame, 0>()
        .This<kNeedsRedraw, 0>()
        .This<kDrawAndFlip, 1>();
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kMapFileOpen), 1u},
                            {static_cast<std::uint32_t>(kPlayVideo), 1u},
                            {static_cast<std::uint32_t>(kShowMessageBox), 1u},
                            {static_cast<std::uint32_t>(kNewGame), 1u << 6}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kStartMap), 1u},
                            {static_cast<std::uint32_t>(kPromptForCD), 1u},
                            {static_cast<std::uint32_t>(kVideoDirectory), 1u},
                            {static_cast<std::uint32_t>(kPopEvent), 1u},
                            {static_cast<std::uint32_t>(kReadPartySetup), 0xeu}};
    dt::Ctl().effect = &Effect;

    static std::uint8_t initial[scene::kSceneBytes];
    const std::uint32_t states[] = {kStateStartupMap, kStateStartupMap, kStateStartupMap, kStateStartup,
                                    kStateStartup, kStateStartup, kStateMenusDone, kStateStartGame,
                                    kStateLobbyGame, kStateVideo, kStateMainMenu, kStateAfterNoCD, 7};
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        dt::SceneVbPtr(kThis + kScreenVbPtr, kVbTables, kElementDisplacement);
        const std::uintptr_t self = scene::SceneAt(kThis);
        auto* thread = reinterpret_cast<CDrawThread*>(self);
        thread->menuState = states[fill.Below(sizeof(states) / sizeof(states[0]))];
        thread->unk134 = fill.Chance(1, 5) ? 1 : 0;
        thread->event_queue = scene::SceneAt(kQueue);
        scene::Put32(kQueue + kQueueCount, fill.Below(3));
        thread->unk0f0 = scene::SceneAt(kShared);
        scene::Put32(kShared + kSharedEvent, scene::SceneAt(kSharedEventAt));
        scene::Put32(kShared + kSharedNetState, fill.Chance(2, 3) ? kNetStateGameStarts : fill.Below(8));
        s[kShared + kSharedOnline] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(fill.Next32());
        thread->timer = scene::SceneAt(kTimerAt);
        thread->drawer = scene::SceneAt(kDrawerAt);
        scene::PutText(fill, kTextAt);
        std::memcpy(initial, s, sizeof(initial));
        scene::RunOptions options;
        options.seed = fill.Next64();
        if (fill.Chance(1, 8)) {
            options.failSize = kMapFileBytes;
        }
        const std::uint32_t redraw = fill.Chance(1, 2) ? 0 : fill.Next32();
        const auto run = [&](MenuDrawThreadUpdateFn fn) {
            return dt::RunCase(initial, options, -1, [&] {
                scene::ThisSlot(0x08, kEventDwords);  // the element's slot 2 (the message by value)
                // The original's wait result (esp+0x14) is a stale frame
                // dword when the wait is skipped (states 4, 5, 0x13; known
                // difference above): zeroed below, the original reads 0
                // there (or the map file block of step 1), the fixed value
                // ours uses, instead of whatever an earlier call left
                // (which once matched the timer and sent a tick message).
                test::ZeroStackBelow();
                return fn(reinterpret_cast<CDrawThread*>(self), nullptr, redraw);
            });
        };
        const scene::Result a = run(original);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MenuDrawThread_Update", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: the intro video's origin (+0x108) left as it was.
std::uint32_t __fastcall WrongUpdate(CDrawThread* self, void* edx, std::uint32_t redraw) {
    const std::uint32_t before = self->unk108;
    const std::uint32_t result = MenuDrawThread_Update(self, edx, redraw);
    if (self->menuState == kStateVideo) {
        self->unk108 = before;
    }
    return result;
}

}  // namespace

S3RE_TEST(C4_MenuDrawThreadUpdate_MatchOriginal) {
    Compare(ctx, &MenuDrawThread_Update, 2000);
}

S3RE_TEST(C4_MenuDrawThreadUpdate_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongUpdate, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
