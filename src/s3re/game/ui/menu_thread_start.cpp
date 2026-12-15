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

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/framework/win32_timer.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/ui/dialog_test_kit.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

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
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
// msvc6/host_crt_time.cpp
std::int32_t __cdecl HostCrt_Time(std::int32_t* timer);
// msvc6/string.cpp
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/directx_draw_thread.cpp
std::uint32_t __fastcall DirectX_CGameDrawThread_OnStart(void* self, void*);
// framework/framework_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void*, std::uint32_t node);
// framework/game_config.cpp
msvc6::String* __fastcall GameConfig_StartMap(const GameConfig* self, void*, msvc6::String* out);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GetMemberDword90(const void* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// graphics/gfx_loader.cpp
void* __fastcall CGraphicsData_Construct(void* self, void*);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_Byte60(std::uintptr_t self, void*);
// net/net_small.cpp
std::uint32_t __fastcall Net_LinkInit(std::uintptr_t self, void*, std::uint32_t source);
// sound/sound_data.cpp
void* __fastcall CSoundData_Construct(void* self, void*);
// ui/game_stats_dialog_construct.cpp
std::uintptr_t __fastcall CGameStatsDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                     std::uint32_t mostDerived);
// ui/load_game_dialog_construct.cpp
std::uintptr_t __fastcall CLoadGameDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                    std::uint32_t drawThread, std::uint32_t mostDerived);
// ui/main_menu_construct.cpp
std::uintptr_t __fastcall CMainMenu_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                              std::uint32_t drawThread, std::uint32_t mostDerived);
// ui/menu_drawer_cursor.cpp
std::uint32_t __fastcall MenuDrawer_SetCursor(game::menus::CDrawer* self, void*, std::int32_t cursor);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CScreen_InitDialogs(std::uintptr_t self, void*, std::uint32_t surface,
                                             std::uint32_t graphicsData);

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

constexpr std::uint32_t kGraphicsDataBytes = 0xc44;
constexpr std::uint32_t kSoundDataBytes = 0x14c;
constexpr std::uint32_t kGameStatsBytes = 0x75c;
constexpr std::uint32_t kLoadGameBytes = 0x934;
constexpr std::uint32_t kMainMenuBytes = 0x98c;
constexpr std::uint32_t kLinkBytes = 8;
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

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using AllocatorFn = void*(__fastcall*)(std::uint32_t size);

#pragma pack(push, 1)
struct ValueLink {  // a WCIsvSList link of the waitable list
    std::uint32_t next;
    std::uint32_t value;
};
#pragma pack(pop)
static_assert(sizeof(ValueLink) == kLinkBytes);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}

// operator new + a constructor; the block is freed when the constructor
// throws (the original's unwind action), 0 when operator new fails.
template <typename Construct>
std::uint32_t NewObject(std::uint32_t size, Construct construct) {
    void* const block = msvc6::GameOperatorNew(size);
    if (block == nullptr) {
        return 0;
    }
    std::uint32_t object = 0;
    __try {
        object = construct(Address(block));
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return object;
}

void VerifyNotNull(std::uint32_t object, const GameText& name, std::uint32_t line) {
    if (object == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(name.c_str(), texts::kNetdialogsFile.c_str(), line);
    }
}

// The CScreenElement virtual base of a screen (its vbptr at +4).
std::uint32_t ElementOf(std::uint32_t screen) {
    if (screen == 0) {
        return 0;
    }
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(static_cast<std::uintptr_t>(screen) + 4);
    return screen + 4 + static_cast<std::uint32_t>(vbtable[1]);
}

// 0x493420..0x493517: state 13 with a configured startup map: state 0x14.
bool HasStartupMap() {
    String map;
    const auto* const result =
        reinterpret_cast<const String*>(static_cast<std::uintptr_t>(reinterpret_cast<std::uint32_t>(
            S3RE_CALL(kStartMap, GameConfig_StartMap)(reinterpret_cast<const game::GameConfig*>(g_config.address()),
                                                      nullptr, reinterpret_cast<msvc6::String*>(Address(&map))))));
    const char* const empty = texts::kEmpty.c_str();
    bool differs = false;
    __try {
        differs = S3RE_CALL(kCompareChars, msvc6::String_CompareChars)(result, nullptr, 0, result->len, empty,
                                                                       msvc6::detail::Length(empty)) != 0;
    } __finally {
        if (AbnormalTermination()) {
            // EH state 4 (0x493436): the unwind action 0x63fe51 destroys
            // the temporary with ~string 0x401b60.
            msvc6::String_Destroy(&map, nullptr);
        }
    }
    msvc6::detail::Erase(&map, 0, msvc6::detail::Npos());  // the inlined erase
    msvc6::String_Tidy(&map, nullptr, 1);
    return differs;
}

// 0x4933c3..0x4935bf: the first screen by the menu state.
std::uint32_t FirstScreen(CDrawThread* thread) {
    const std::uintptr_t self = reinterpret_cast<std::uintptr_t>(thread);
    const std::uint32_t graphics = thread->resources;
    switch (thread->menuState) {
    case kStateGameEnded:
    case kStateGameEndedAlt:
        return NewObject(kGameStatsBytes, [&](std::uint32_t block) {
            return S3RE_CALL(kGameStatsConstruct, CGameStatsDialog_Construct)(block, nullptr, graphics, 1);
        });
    case kStateLoadGame:
        return NewObject(kLoadGameBytes, [&](std::uint32_t block) {
            return S3RE_CALL(kLoadGameConstruct, CLoadGameDialog_Construct)(block, nullptr, graphics,
                                                                            static_cast<std::uint32_t>(self), 1);
        });
    default:
        break;
    }
    if (thread->menuState == kStateStartupCheck && HasStartupMap()) {
        thread->menuState = kStateStartupMap;
    }
    const std::uint32_t screen = NewObject(kMainMenuBytes, [&](std::uint32_t block) {
        return S3RE_CALL(kMainMenuConstruct, CMainMenu_Construct)(block, nullptr, graphics,
                                                                  static_cast<std::uint32_t>(self), 1);
    });
    thread->current_screen = screen;  // (stored before the check below, as the original)
    if (thread->menuState == kStateStartupCheck &&
        static_cast<std::uint8_t>(Call0(S3RE_CALL(kConfigByte60, DirkPlayer_Byte60), g_config.address())) == 0) {
        thread->menuState = kStateMainMenu;
    }
    return screen;
}

// The inlined link allocation of the waitable list.
ValueLink* NewLink(framework::PtrSList* list) {
    if (list->allocator != nullptr) {
        return static_cast<ValueLink*>(reinterpret_cast<AllocatorFn>(list->allocator)(kLinkBytes));
    }
    return static_cast<ValueLink*>(msvc6::GameOperatorNew(kLinkBytes));
}

void Append(framework::PtrSList* list, ValueLink* link) {
    if (link != nullptr) {
        S3RE_CALL(kListInsert, WCIsvList_Insert)(reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(list)),
                                                 nullptr, Address(link));
        list->last = link;  // (insert puts it first; the new last link makes it an append)
    } else {
        Call0(S3RE_CALL(kListErrorHook, NoOp), reinterpret_cast<std::uintptr_t>(list));
    }
}

// 0x493622..0x49370d: the timer, the event queue and +0xf0's +4 go into the
// list of objects the thread waits on.
void AddWaitables(CDrawThread* thread) {
    auto* const list =
        reinterpret_cast<framework::PtrSList*>(reinterpret_cast<std::uint8_t*>(thread) + kWaitListOffset);
    const std::uint32_t timer = thread->timer;
    ValueLink* link = NewLink(list);
    if (link != nullptr) {
        S3RE_CALL(kLinkInit, Net_LinkInit)(reinterpret_cast<std::uintptr_t>(link), nullptr, Address(&timer));
    }
    Append(list, link);
    const std::uint32_t queue = thread->event_queue;
    link = NewLink(list);
    if (link != nullptr) {
        link->next = 0;
        link->value = queue;
    }
    Append(list, link);
    const std::uint32_t third =
        *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(thread->unk0f0) + 4);  // raw-ok: unknown object
    link = NewLink(list);
    if (link != nullptr) {
        link->next = 0;
        link->value = third;
    }
    Append(list, link);
}

}  // namespace

// Purpose: start-up of the menu thread: loads the graphics and sound data,
// creates the first menu screen (main menu, load game, or the statistics
// after a game), starts the update timer and shows the mouse cursor.
std::uint32_t __fastcall MenuDrawThread_OnStart(CDrawThread* self, void* /*edx*/) {
    const std::uintptr_t thread = reinterpret_cast<std::uintptr_t>(self);
    S3RE_CALL(kSrand, msvc6::Crt_srand)(S3RE_CALL(kTime, msvc6::HostCrt_Time)(reinterpret_cast<std::int32_t*>(0)));
    self->resources = NewObject(kGraphicsDataBytes, [](std::uint32_t block) {
        return reinterpret_cast<std::uint32_t>(
            S3RE_CALL(kGraphicsDataConstruct, CGraphicsData_Construct)(reinterpret_cast<void*>(block), nullptr));
    });
    VerifyNotNull(self->resources, texts::kGraphicsDataNotNull, kLineGraphicsData);
    self->unk0f8 = NewObject(kSoundDataBytes, [](std::uint32_t block) {
        return reinterpret_cast<std::uint32_t>(
            S3RE_CALL(kSoundDataConstruct, CSoundData_Construct)(reinterpret_cast<void*>(block), nullptr));
    });
    VerifyNotNull(self->unk0f8, texts::kSoundDataNotNull, kLineSoundData);
    Call0(S3RE_CALL(kGameDrawThreadOnStart, DirectX_CGameDrawThread_OnStart), thread);
    const std::uint32_t graphics = self->resources;
    const std::uint32_t surface = Call0(S3RE_CALL(kGetMemberDword90, GetMemberDword90), self->drawer);
    S3RE_CALL(kInitDialogs, CScreen_InitDialogs)(Address(self->screen), nullptr, surface, graphics);

    self->current_screen = FirstScreen(self);
    VerifyNotNull(self->current_screen, texts::kActualScreenPtr, kLineActualScreen);
    const std::uintptr_t screenPart = Address(self->screen);
    const auto* screenVtable = *reinterpret_cast<const std::uintptr_t* const*>(screenPart);
    reinterpret_cast<Member1>(screenVtable[0])(screenPart, nullptr, ElementOf(self->current_screen));

    auto* const timer = reinterpret_cast<TimerFields*>(static_cast<std::uintptr_t>(self->timer));
    S3RE_CALL(kTimerCreate, Win32_CTimer_Create)(timer, nullptr, 0, 0, 0);
    S3RE_CALL(kTimerStartPeriodic, Win32_CTimer_StartPeriodic)(timer, nullptr, kTimerPeriod);
    AddWaitables(self);

    const std::uint32_t drawer = reinterpret_cast<std::uint32_t>(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast)(
        reinterpret_cast<void*>(self->drawer), 0,
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCGameDrawer),
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kMenusCDrawer), 0));
    const std::uint32_t result = S3RE_CALL(kSetCursor, MenuDrawer_SetCursor)(
        reinterpret_cast<game::menus::CDrawer*>(drawer), nullptr, static_cast<std::uint32_t>(kDefaultCursor));
    GameDebugLog(texts::kMenuDrawInitDone);
    return result;
}

using MenuDrawThreadOnStartFn = decltype(&MenuDrawThread_OnStart);
S3RE_HOOK(0x004932e0, MenuDrawThread_OnStart, MenuDrawThreadOnStartFn, Original_MenuDrawThread_OnStart,
          MenuDrawThread_OnStart);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the thread in the
// scene (its CScreen part with the scene's thiscall vtable, slot 0
// recorded; +0xf0's object; the waitable list with or without a link
// allocator, a recording fastcall stub that sometimes fails); every S3.EXE
// callee a recording stub (the screens' constructors give their block a
// vbptr; StartMap writes an empty or a non-empty string; compare and the
// config's byte at random); menu states 0, 13, 14, 15, 18 and others. Some
// cases make an allocation fail (the ThrowOutOfMemory paths, real) or the
// n-th stub throw. Compared: the scene, the heap, the calls, DebugLog, the
// throw, EAX.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kTestThis = 0x100;
constexpr std::size_t kTestVbTable = 0x400;   // the screens' vbtable: element at vbptr + 0x20
constexpr std::size_t kTestThird = 0x420;     // +0xf0's object
constexpr std::size_t kTestMapText = 0x440;   // StartMap's string buffer
constexpr std::size_t kTestLinks = 0x800;     // the allocator stub's links
constexpr std::uint32_t kTestAllocator = 0x0a110c00u;

void* __fastcall AllocatorStub(std::uint32_t size) {
    scene::Log({kTestAllocator, size});
    test::Rng& rng = scene::Current().rng;
    return rng.Chance(1, 6) ? nullptr : scene::ScenePtr(kTestLinks + 8 * rng.Below(64));
}

void Compare(test::Context& ctx, MenuDrawThreadOnStartFn ours, int cases) {
    dt::Stubs stubs;
    stubs.Cdecl<kTime, 1>()
        .Cdecl<kSrand, 1>()
        .This<kGraphicsDataConstruct, 0>()
        .This<kSoundDataConstruct, 0>()
        .This<kGameDrawThreadOnStart, 0>()
        .This<kGetMemberDword90, 0>()
        .This<kInitDialogs, 2>()
        .This<kGameStatsConstruct, 2>()
        .This<kLoadGameConstruct, 3>()
        .This<kMainMenuConstruct, 3>()
        .This<kStartMap, 1>()
        .This<kCompareChars, 4>()
        .This<kConfigByte60, 0>()
        .This<kTimerCreate, 3>()
        .This<kTimerStartPeriodic, 1>()
        .This<kLinkInit, 1>()
        .This<kListInsert, 1>()
        .This<kListErrorHook, 0>()
        .Cdecl<kDynamicCast, 5>()
        .This<kSetCursor, 1>();
    scene::ThisSlot(0, 1);
    // The timer link's constructor (0x473270) takes a pointer to a stack
    // dword holding the timer and reads only that dword; the kit would log
    // 16 bytes behind a stack pointer, the rest being unrelated frame
    // neighbours (the original's link pointer, ours other locals). So its
    // argument is an output for the kit and the effect logs the one dword
    // it reads (the timer) instead: the value passed is still compared.
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kStartMap), 1u}, {static_cast<std::uint32_t>(kLinkInit), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int,
                          std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        auto* const object = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(self));
        switch (id) {
        case kGraphicsDataConstruct:
        case kSoundDataConstruct:
            *eax = self;
            break;
        case kGameStatsConstruct:
        case kLoadGameConstruct:
        case kMainMenuConstruct: {
            const std::uint32_t vbptr = scene::SceneAt(kTestVbTable);
            std::memcpy(object + 4, &vbptr, 4);
            *eax = self;
            break;
        }
        case kStartMap: {
            auto* const out = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
            std::memset(static_cast<void*>(out), 0, sizeof(String));
            if (rng.Chance(1, 2)) {
                std::uint8_t* const text = scene::ScenePtr(kTestMapText);
                text[0] = 0;  // the reference count
                std::memcpy(text + 1, "map.map", 8);
                out->ptr = reinterpret_cast<char*>(text + 1);
                out->len = 7;
                out->res = 7;
            }
            *eax = args[0];
            break;
        }
        case kCompareChars:
            *eax = rng.Chance(1, 2) ? 0 : rng.Next32();
            break;
        case kLinkInit:  // the dword it reads (see outputArgs above)
            scene::Current().log.push_back(
                scene::Norm(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[0]))));
            break;
        case kConfigByte60:
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 2) ? 0u : 1u);
            break;
        default:
            break;
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(scene::Current().scene, scene::kSceneBytes);
        auto* const thread = reinterpret_cast<CDrawThread*>(scene::ScenePtr(kTestThis));
        scene::Put32(kTestThis + offsetof(CDrawThread, screen), scene::ThisVtableAddress());
        thread->unk0f0 = scene::SceneAt(kTestThird);
        const std::uint32_t states[] = {kStateMainMenu,      kStateStartupCheck, kStateStartupCheck,
                                        kStateStartupCheck,  kStateGameEnded,    kStateGameEndedAlt,
                                        kStateLoadGame,      fill.Below(30)};
        thread->menuState = states[fill.Below(8)];
        scene::Put32(kTestVbTable, 0xfffffffcu);
        scene::Put32(kTestVbTable + 4, 0x20);
        scene::Put32(kTestThis + kWaitListOffset + offsetof(framework::PtrSList, allocator),
                     fill.Chance(1, 2) ? 0 : scene::Address(reinterpret_cast<const void*>(&AllocatorStub)));
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kTestThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        if (fill.Chance(1, 8)) {
            options.failAllocation = static_cast<int>(fill.Below(6));
        }
        const int throwAt = fill.Chance(1, 8) ? static_cast<int>(fill.Below(25)) : -1;
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            return Original_MenuDrawThread_OnStart(reinterpret_cast<CDrawThread*>(self), nullptr);
        });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] {
            return ours(reinterpret_cast<CDrawThread*>(self), nullptr);
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MenuDrawThread_OnStart", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
}

// Wrong: the state after the start-up check is off by one.
std::uint32_t __fastcall WrongOnStart(CDrawThread* self, void* edx) {
    const std::uint32_t result = MenuDrawThread_OnStart(self, edx);
    self->menuState += 1;
    return result;
}

}  // namespace

S3RE_TEST(MenuDrawThreadOnStart_MatchOriginal) {
    Compare(ctx, &MenuDrawThread_OnStart, 2000);
}

S3RE_TEST(MenuDrawThreadOnStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnStart, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
