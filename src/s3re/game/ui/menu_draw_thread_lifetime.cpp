// Constructor and destructor of the menu thread Menus::CDrawThread
// (Dirk\netdialogs.cpp; wip/netdialogs-r16). Layout: menus_layout.h.
//
// Menus::CDrawThread::CDrawThread (0x00492f50; thiscall (eventQueue, a2,
//   a3, startInSetup (byte), menuState, mostDerived) ret 0x18): the most
//   derived object first gets its vbtable (+0x58, 0x6584ec) and its virtual
//   base CScreenElement (0x415610 on +0x150); then
//   DirectX::CGameDrawThread::CGameDrawThread (0x5b6530) on the object and
//   CScreen::CScreen (0x417d10, not most derived) on +0x54; the arguments
//   stored (+0xe8, +0xec, +0xf0, +0x110, +0x104), +0xf4 / +0xfc / +0x100
//   cleared; the waitable bag at +0x114 built inline (Win32::CObject
//   0x610320, its list's +8..+0x18 cleared, the WCPtrSList vtable 0x657344,
//   the bag's vtable, the list's final vtable, growth 127 at +0x11c); +0x130,
//   +0x134, +0x13c, +0x140, +0x148 cleared, +0x144 = g_campaignMission - 1;
//   then the class's vtables (+0, +4, +0x54, the virtual base's through the
//   vbptr at +0x58 with its vtordisp d - 0xf8); +0x29 = 1; the timer: new
//   Win32::CTimer(0) (0x30 bytes, 0x60cc70; 0 when operator new fails) at
//   +0xfc, Win32::ThrowOutOfMemory (0x610960: "lpTimer", the file, line 5052) when
//   there is none; with startInSetup the menu state is 3. EAX = this.
//   When a step throws, the original's unwinding destroys the parts built
//   so far; ours doesn't model that (nothing here throws in the game but
//   the out-of-memory error).
// Menus::CDrawThread::~CDrawThread (0x00493140; ECX = the handle part, +4;
//   offsets below from the object): the vtables restored as above; the
//   timer (+0xfc) deleted (its +4 part's slot 0 with 1) when set; the waitable bag at
//   +0x114 destroyed inline as ~CLogicThread's (while its list has
//   entries: get(0) 0x60b500, the list's slot 1 with the link and the
//   waitable's deleting destructor (its +4 part, slot 0 with 1);
//   clearAndDestroy 0x60b560; the list's base vtables 0x657430 (entries
//   left: the hook 0x59f200 and clearAndDestroy) and 0x657424 with
//   ~WCIsvListBase 0x60b5a0; ~CObject 0x610330 on the bag); then the
//   CScreen part's (+0x54) message list at +0x7c (vtables 0x656a4c /
//   0x656a40 the same way) and its CScreenGroup ~CScreenGroup 0x416da0 on
//   +0x80 (the part's address null-checked by the compiler); then
//   ~CGameDrawThread 0x5b65a0 on the handle part. EAX = its.

#include "game/framework/thread_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/framework/waitable_bag.h"
#include "game/call.h"
#include "game/framework/game_new.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct IsvSList;
struct SLink;
// watcom/isv_slist.cpp
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void*, std::int32_t index);
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
void __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void*);
// framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void*);
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_timer.cpp
game::framework::CTimer* __fastcall Win32_CTimer_Construct(game::framework::CTimer* self, void*,
                                                           std::uint32_t resolution);
// ui/screen_element.cpp
// ui/ui_group_members.cpp

namespace {

using menus::CDrawThread;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

constexpr std::uintptr_t kTimerConstruct = 0x0060cc70;       // Win32::CTimer::CTimer (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (ours)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;          // operator new

constexpr std::uint32_t kHandlePart = 4;     // the destructor's `this`, from the object
constexpr std::uint32_t kScreenVbPtr = 0x58;
constexpr std::uint32_t kTimerBytes = sizeof(framework::CTimer);  // 0x30
constexpr std::uint32_t kLineTimer = 5052;       // Dirk\netdialogs.cpp
constexpr std::uint32_t kStateSetup = 3;         // start in the game setup (startInSetup)

}  // namespace

// The complete object also constructs the CScreen's virtual base. Everything
// is destroyed again when the timer can't be made.
menus::CDrawThread::CDrawThread(MessageQueue* eventQueue, framework::CDirectDraw* directDraw,
                                MenuSharedData* sharedData, std::uint32_t startInSetup, std::uint32_t firstState)
    : ui::CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kScreenVbPtr, kMenusCDrawThread)),
      event_queue(eventQueue),
      direct_draw(directDraw),
      shared(sharedData),
      graphics(nullptr),
      timer(nullptr),
      current_screen(nullptr),
      menuState(firstState),
      unk110(static_cast<std::uint8_t>(startInSetup)),
      message_box(nullptr),
      unk134(0),
      modal_depth(0),
      exiting(0),
      unk144(g_campaignMission.get() - 1),
      unk148(0) {
    S3RE_PART_FUNCTION(MenusDrawThread_ConstructPart, 32);
    S3RE_ORIGINAL_VTABLE(this, kMenusCDrawThread);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(this), kMenusCDrawThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<ui::CScreen*>(this), kMenusCDrawThread_screen);
    S3RE_ORIGINAL_VTABLE(static_cast<ui::CScreenElement*>(this), kMenusCDrawThread_element);
    wait_inactive = 1;
    timer = framework::AllocateObject<framework::CTimer>(kTimerBytes);
    if (timer != nullptr) {
        timer = S3RE_CALL(kTimerConstruct, Win32_CTimer_Construct)(timer, nullptr, 0);
    }
    if (timer == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpTimer.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kLineTimer);
    }
    if (unk110 != 0) {
        menuState = kStateSetup;
    }
}

// Then the list of objects it waits for, its screen's parts and the game
// draw thread; the virtual base only with the complete object.
menus::CDrawThread::~CDrawThread() noexcept(false) {
    S3RE_PART_FUNCTION(MenusDrawThread_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(this, kMenusCDrawThread);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(this), kMenusCDrawThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<ui::CScreen*>(this), kMenusCDrawThread_screen);
    S3RE_ORIGINAL_VTABLE(static_cast<ui::CScreenElement*>(this), kMenusCDrawThread_element);
    delete timer;
}

// The two under their second names (S3RE_PART_FUNCTION): the constructor with
// its hidden last argument, the destructor of the own part.
extern "C" {
S3RE_CONSTRUCT_PART(CDrawThread, MenusDrawThread_ConstructPart, MessageQueue* eventQueue,
                    framework::CDirectDraw* directDraw, MenuSharedData* shared, std::uint32_t startInSetup,
                    std::uint32_t menuState, std::uint32_t mostDerived);
S3RE_DESTROY_PART(CDrawThread, MenusDrawThread_DestroyPart);
}

// Purpose: Builds the menu thread (the thread that runs the menus and their
// dialogs) with its timer.
s3re::game::menus::CDrawThread* __fastcall MenusDrawThread_Construct(CDrawThread* self, void*, s3re::game::MessageQueue* eventQueue,
                                                   s3re::game::framework::CDirectDraw* a2, s3re::game::MenuSharedData* a3, std::uint32_t startInSetup,
                                                   std::uint32_t menuState, std::uint32_t mostDerived) {
    return MenusDrawThread_ConstructPart(self, S3RE_PART_EDX(nullptr) eventQueue, a2, a3, startInSetup, menuState, mostDerived);
}

// Purpose: Destroys the menu thread: its timer, the list of objects
// it waits for and its screen's parts, then the game draw thread.
void __fastcall MenusDrawThread_Destroy(s3re::game::framework::CWin32Handle* handlePart, void*) {
    MenusDrawThread_DestroyPart(framework::ObjectOfHandle<CDrawThread>(handlePart));
}

using ConstructFn = decltype(&MenusDrawThread_Construct);
S3RE_HOOK(0x00492f50, MenusDrawThread_Construct, ConstructFn, Original_MenusDrawThread_Construct,
          MenusDrawThread_Construct);
S3RE_HOOK(0x00493140, MenusDrawThread_Destroy, decltype(&MenusDrawThread_Destroy), Original_MenusDrawThread_Destroy, MenusDrawThread_Destroy);

}  // namespace s3re::game
