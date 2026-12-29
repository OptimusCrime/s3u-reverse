// The menu thread's start-up (Menus::CDrawThread, Dirk\netdialogs.cpp;
// backlog round b3). The siblings are in menu_thread_screens.cpp and
// menu_thread_members.cpp.
//
// Menus::CDrawThread::OnStart (0x004932e0): thread vtable slot 4, ()
//   thiscall. srand(time(0)). this+0xf4 = new CGraphicsData (0xc44 bytes,
//   0x5f67c0), this+0xf8 = new CSoundData (0x14c bytes, 0x5fdb60), each
//   VERIFY'd non-null (Win32::ThrowOutOfMemory 0x610960 "lpGraphicsData"
//   line 5072, "lpSoundData" line 5075; a throwing constructor frees its
//   block). DirectX::CGameDrawThread::OnStart 0x5b65d0. CScreen::InitDialogs
//   0x417f30 of the CScreen part (+0x54) with the drawer's back surface (the
//   folded getter 0x412360 of drawer +0x44) and the graphics data. The
//   first screen (+0x100) by the menu state (+0x104):
//   - 14, 15 (a game ended): new CGameStatsDialog (0x75c bytes, 0x491820)
//     (graphics, 1);
//   - 18: new CLoadGameDialog (0x934 bytes, 0x47a320) (graphics, this, 1);
//   - otherwise new CMainMenu (0x98c bytes, 0x474010) (graphics, this, 1);
//     before it, in state 13, a configured startup map (GameConfig::StartMap
//     0x413c20 into a temporary, compared with "" through compare(0, size,
//     "", 0) 0x40a140, the temporary destroyed: erase inlined, _Tidy(true))
//     sets state 0x14 (the `-map` start, done by Update 0x493880); after
//     it, in state 13 still, GameConfig byte +0x60 (the folded getter
//     0x49f4c0) zero sets state 0.
//   A missing screen: ThrowOutOfMemory("lpActualScreen", line 5130). The
//   CScreen's slot 0 with the screen's CScreenElement (its vbptr at +4).
//   The timer (+0xfc): Win32::CTimer::Create 0x60d040 (0, 0, 0),
//   StartPeriodic 0x60d3a0 (500 ms). Three links appended to the thread's
//   waitable list (WCIsvSList at +0x118; each link 8 bytes from the list's
//   allocator +0x10 (fastcall, the size in ECX) or operator new; then
//   WCIsvList::insert 0x60b430 and list+8 = the link (an append); a null
//   link calls the containers' empty error hook 0x59f200): the timer
//   (link built by 0x473270), the event queue (+0xe8) and the dword at
//   +4 of the object +0xf0 (both links built inline: next 0, value).
//   Menus::priv::CDrawer::SetCursor 0x4986b0 (0) on
//   dynamic_cast<Menus::priv::CDrawer*>(the DirectX::CGameDrawer at +0x44)
//   (not null-checked). DebugLog("Menus::CDrawThread: Initialisierung
//   abgeschlossen"). EAX: DebugLog's (a bare `ret` in the release build:
//   SetCursor's EAX; ours returns that).
//
// An exception in the startup map's compare destroys the temporary as the
// original's unwind action does (EH state 4: ~string 0x401b60).
// Known differences: the original's EH state around the timer link's
// constructor (0x473270, which cannot throw) is not reproduced.

#include "watcom/isv_slist.h"
#include "game/framework/waitable_bag.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/sound/sound_layout.h"
#include "game/ui/new_screen.h"
#include "game/net/menu_shared_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_timer.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/game_heap.h"
#include "game/framework/game_new.h"
#include "msvc6/string.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_random.cpp
void __cdecl Crt_srand(std::uint32_t seed);
}  // namespace s3re::msvc6

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_random.cpp
void __cdecl Crt_srand(std::uint32_t seed);
// msvc6/crt_rtti.cpp
// msvc6/host_crt_time.cpp
std::int32_t __cdecl HostCrt_Time(std::int32_t* timer);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void __fastcall DirectX_CGameDrawThread_OnStart(framework::CGameDrawThread* self, void* edx);  // framework/directx_draw_thread.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/directx_draw_thread.cpp
// framework/framework_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void*, s3re::watcom::SLink* node);
// framework/game_config.cpp
// framework/game_config_fields.cpp
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// graphics/gfx_loader.cpp
// net/net_player_setup.cpp
// net/net_small.cpp
s3re::watcom::SLink* __fastcall Net_LinkInit(s3re::watcom::SLink* self, void*, void* const* source);
// sound/sound_data.cpp
// ui/game_stats_dialog_construct.cpp
s3re::game::CGameStatsDialog* __fastcall CGameStatsDialog_Construct(s3re::game::CGameStatsDialog* self, void*, gfx::CGraphicsData* graphicsData,
                                                     std::uint32_t mostDerived);
// ui/load_game_dialog_construct.cpp
// ui/main_menu_construct.cpp
s3re::game::CMainMenu* __fastcall CMainMenu_Construct(s3re::game::CMainMenu* self, void*, gfx::CGraphicsData* graphicsData,
                                              menus::CDrawThread* drawThread, std::uint32_t mostDerived);
// ui/menu_drawer_cursor.cpp
// ui/ui_dialog_setters.cpp

namespace {

using menus::CDrawThread;
using msvc6::String;

constexpr std::uintptr_t kTime = 0x0061f6a7;                // time (CRT, cdecl)
constexpr std::uintptr_t kSrand = 0x0061f7f5;               // srand (CRT, cdecl)
constexpr std::uintptr_t kGraphicsDataConstruct = 0x005f67c0;  // CGraphicsData::CGraphicsData
constexpr std::uintptr_t kSoundDataConstruct = 0x005fdb60;  // CSoundData::CSoundData
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (fastcall)
constexpr std::uintptr_t kGameDrawThreadOnStart = 0x005b65d0;  // DirectX::CGameDrawThread::OnStart
constexpr std::uintptr_t kGetMemberDword90 = 0x00412360;    // the folded getter of +0x90 (the back surface)
constexpr std::uintptr_t kInitDialogs = 0x00417f30;         // CScreen::InitDialogs(surface, graphics)
constexpr std::uintptr_t kGameStatsConstruct = 0x00491820;  // Menus::priv::CGameStatsDialog::CGameStatsDialog
constexpr std::uintptr_t kLoadGameConstruct = 0x0047a320;   // Menus::priv::CLoadGameDialog::CLoadGameDialog
constexpr std::uintptr_t kMainMenuConstruct = 0x00474010;   // Menus::priv::CMainMenu::CMainMenu
constexpr std::uintptr_t kStartMap = 0x00413c20;            // GameConfig::StartMap(out)
constexpr std::uintptr_t kCompareChars = 0x0040a140;        // std::string::compare(pos, n, s, count)
constexpr std::uintptr_t kConfigByte60 = 0x0049f4c0;        // the folded byte getter of +0x60
constexpr std::uintptr_t kTimerCreate = 0x0060d040;         // Win32::CTimer::Create(a, b, c)
constexpr std::uintptr_t kTimerStartPeriodic = 0x0060d3a0;  // Win32::CTimer::StartPeriodic(ms)
constexpr std::uintptr_t kLinkInit = 0x00473270;            // a list link of a value (Net_LinkInit)
constexpr std::uintptr_t kListInsert = 0x0060b430;          // WCIsvList::insert
constexpr std::uintptr_t kListErrorHook = 0x0059f200;       // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;         // __RTDynamicCast (cdecl)
constexpr std::uintptr_t kSetCursor = 0x004986b0;           // Menus::priv::CDrawer::SetCursor

constexpr std::uint32_t kGraphicsDataBytes = sizeof(gfx::CGraphicsData);  // 0xc44
constexpr std::uint32_t kSoundDataBytes = sizeof(sound::CSoundData);  // 0x14c
constexpr std::uint32_t kLineGraphicsData = 5072;   // netdialogs.cpp
constexpr std::uint32_t kLineSoundData = 5075;
constexpr std::uint32_t kLineActualScreen = 5130;
constexpr std::uint32_t kTimerPeriod = 500;         // ms
constexpr std::uint32_t kWaitListOffset = 0x118;    // the thread's WCIsvSList of waitables
constexpr std::int32_t kDefaultCursor = 0;

// Menu states (+0x104), as in menu_thread_screens.cpp.
enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateStartupCheck = 13,  // the constructor's default: the startup map is checked here
    kStateGameEnded = 14,
    kStateGameEndedAlt = 15,
    kStateLoadGame = 18,
    kStateStartupMap = 0x14,  // Update 0x493880 starts the `-map` map
};

// operator new + a constructor; the block is freed when the constructor
// throws (the original's unwind action), 0 when operator new fails.
template <typename T, typename Construct>
T* NewObject(std::uint32_t size, Construct construct) {
    T* const block = framework::AllocateObject<T>(size);
    if (block == nullptr) {
        return nullptr;
    }
    T* object = nullptr;
    S3RE_TRY {
        object = construct(block);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return object;
}

void VerifyThere(bool there, const GameText& name, std::uint32_t line) {
    if (!there) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(name.c_str(), texts::kNetdialogsFile.c_str(), line);
    }
}

// 0x493420..0x493517: state 13 with a configured startup map: state 0x14.
bool HasStartupMap() {
    String map;
    const auto* const result = (&g_config.get())
                                            ->StartMap(&map);
    const char* const empty = texts::kEmpty.c_str();
    bool differs = false;
    S3RE_TRY {
        differs = result->CompareChars(0, result->len, empty, msvc6::detail::Length(empty)) != 0;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            // EH state 4 (0x493436): the unwind action 0x63fe51 destroys
            // the temporary with ~string 0x401b60.
            msvc6::String_Destroy(&map, nullptr);
        }
    } S3RE_END;
    msvc6::detail::Erase(&map, 0, msvc6::detail::Npos());  // the inlined erase
    msvc6::String_Tidy(&map, nullptr, 1);
    return differs;
}

// 0x4933c3..0x4935bf: the first screen by the menu state.
ui::CDialog* FirstScreen(CDrawThread* thread) {
    gfx::CGraphicsData* const graphics = thread->graphics;
    switch (thread->menuState) {
    case kStateGameEnded:
    case kStateGameEndedAlt:
        return NewScreen<CGameStatsDialog>(graphics);
    case kStateLoadGame:
        return NewScreen<CLoadGameDialog>(graphics, thread);
    default:
        break;
    }
    if (thread->menuState == kStateStartupCheck && HasStartupMap()) {
        thread->menuState = kStateStartupMap;
    }
    CMainMenu* const screen = NewScreen<CMainMenu>(graphics, thread);
    thread->current_screen = screen;  // (stored before the check below, as the original)
    if (thread->menuState == kStateStartupCheck &&
        static_cast<std::uint8_t>(g_config.get().GetByte60()) == 0) {
        thread->menuState = kStateMainMenu;
    }
    return screen;
}

// 0x493622..0x49370d: the timer, the event queue and the net event go into the
// list of objects the thread waits on.
void AddWaitables(CDrawThread* thread) {
    watcom::IsvSList* const list = &thread->waits;
    void* const timer = thread->timer;
    watcom::SLink* link = framework::AllocateLink(list);
    if (link != nullptr) {
        S3RE_CALL(kLinkInit, Net_LinkInit)(link, nullptr, &timer);
    }
    framework::AppendLink(list, link);
    MessageQueue* const queue = thread->event_queue;
    link = framework::AllocateLink(list);
    if (link != nullptr) {
        link->next = nullptr;
        link->element = queue;
    }
    framework::AppendLink(list, link);
    void* const netEvent = thread->shared->net_from_event;
    link = framework::AllocateLink(list);
    if (link != nullptr) {
        link->next = nullptr;
        link->element = netEvent;
    }
    framework::AppendLink(list, link);
}

}  // namespace

// Purpose: start-up of the menu thread: loads the graphics and sound data,
// creates the first menu screen (main menu, load game, or the statistics
// after a game), starts the update timer and shows the mouse cursor.
void __fastcall MenuDrawThread_OnStart(CDrawThread* self, void* /*edx*/) {
    S3RE_CALL(kSrand, msvc6::Crt_srand)(S3RE_CALL(kTime, msvc6::HostCrt_Time)(nullptr));
    self->graphics =
        NewObject<gfx::CGraphicsData>(kGraphicsDataBytes, [](gfx::CGraphicsData* block) { return block->Construct(); });
    VerifyThere(self->graphics != nullptr, texts::kGraphicsDataNotNull, kLineGraphicsData);
    self->sound =
        NewObject<sound::CSoundData>(kSoundDataBytes, [](sound::CSoundData* block) { return block->Construct(); });
    VerifyThere(self->sound != nullptr, texts::kSoundDataNotNull, kLineSoundData);
    S3RE_CALL(0x005b65d0, DirectX_CGameDrawThread_OnStart)(self, nullptr);
    gfx::CGraphicsData* const graphics = self->graphics;
    self->InitDialogs(static_cast<menus::CDrawer*>(self->drawer)->GetBackSurface(), graphics);

    self->current_screen = FirstScreen(self);
    VerifyThere(self->current_screen != nullptr, texts::kActualScreenPtr, kLineActualScreen);
    self->AddChild(ui::ElementOrNull(self->current_screen));

    framework::CTimer* const timer = self->timer;
    S3RE_CALL(kTimerCreate, Win32_CTimer_Create)(timer, nullptr, 0, 0, 0);
    S3RE_CALL(kTimerStartPeriodic, Win32_CTimer_StartPeriodic)(timer, nullptr, kTimerPeriod);
    AddWaitables(self);

    auto* drawer =
        msvc6::DynamicCast<menus::CDrawer>(self->drawer, type_descriptor::kCGameDrawer, type_descriptor::kMenusCDrawer);
    static_cast<menus::CDrawer*>(drawer)->SetCursor(static_cast<std::uint32_t>(kDefaultCursor));
    GameDebugLog(texts::kMenuDrawInitDone);
}

using MenuDrawThreadOnStartFn = decltype(&MenuDrawThread_OnStart);
S3RE_HOOK(0x004932e0, MenuDrawThread_OnStart, decltype(&MenuDrawThread_OnStart), Original_MenuDrawThread_OnStart,
          MenuDrawThread_OnStart);

}  // namespace s3re::game
