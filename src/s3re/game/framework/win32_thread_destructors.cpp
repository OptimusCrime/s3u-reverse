// The destructor chain of the game's threads (Win32\Classes.cpp,
// Win32\synchronize.ipp, DirectX\Gamebase.cpp): CLogicThread ->
// DirectX::CGameThread -> Win32::CThread -> Win32::CWin32Waitable ->
// Win32::CWin32Handle -> Win32::CObject. The classes have a virtual base
// (CWin32Handle at +4), so each destructor gets ECX = the object + 4 (the
// CWin32Handle part, "self" below) and the scalar deleting destructors
// free self - 4. Offsets in the comments are relative to the full object.
//
// Win32::CWin32Handle::~CWin32Handle (0x0060beb0): vtable 0x65d654, Close
//   0x60bf20 (CloseHandle when owned), then ~CObject 0x610330.
// Win32::CWin32Waitable::~CWin32Waitable (0x0060bfe0): vtables 0x65d660 at
//   +0 / 0x65d670 at +4; with a waitable bag (+0x10): its list (bag + 4)
//   clearAndDestroy 0x60b560, the bag's deleting destructor (slot 0, 1),
//   +0x10 = 0; then ~CWin32Handle on self (null if self - 4 were null, as
//   the compiler's adjustment does).
// Win32::CThread::~CThread (0x0060dff0): vtables 0x65d710 / 0x65d704;
//   with bit 2 of byte +0x18 set (the thread still runs), VERIFY failure
//   "Thread destruction before it's finished" (Classes.cpp line 63,
//   ThrowAssertmentFailed 0x6119b0); then ~CWin32Waitable. When that
//   throws, the original's unwinding still runs ~CWin32Waitable; ours does
//   the same with a guard.
// Win32::CCriticalSection::~CCriticalSection (0x0060d660): DeleteCriticalSection
//   (this) through S3.EXE's import; EAX: its result (nothing).
// DirectX::CGameThread::~CGameThread (0x005b60a0): vtables 0x65ca04 /
//   0x65c9f8; DebugLog "CGameThread::~CGameThread:: iCoInitOpen" when +0x40
//   is set; the object at +0x38: its +4 part's slot 0 (1) (a deleting
//   destructor); the critical section at +0x34: destroyed and freed (game
//   operator delete); then ~CThread.
// (DirectX::CGameThread's scalar deleting destructor 0x5b6070 is in
// msvc6/deleting_destructors.cpp.)

#include "system/threads.h"
#include "watcom/isv_slist.h"
#include "game/framework/thread_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/replacements.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct IsvSList;
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CWin32Handle_Close(framework::CWin32Handle* self, void* edx);  // framework/framework_helpers.cpp

namespace {

constexpr std::uintptr_t kHandleClose = 0x0060bf20;      // Win32::CWin32Handle::Close
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // fastcall (expression, file; line)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint8_t kThreadRunning = 4;     // CThread +0x18 bit 2
constexpr std::uint32_t kThreadVerifyLine = 63;

// The object whose CWin32Handle part (at +4, the destructors' `this`) is
// `self`.
template <typename Object>
Object* ObjectOf(framework::CWin32Handle* self) {
    return framework::ObjectOfHandle<Object>(self);
}

}  // namespace

using CriticalSectionDestroyFn = std::uint32_t(__fastcall*)(s3re::game::framework::CCriticalSection* self, void* edx);

// Purpose: Destroys a Windows handle wrapper: closes the handle if the
// object owns it.
void __fastcall Win32_CWin32Handle_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    self->CWin32Handle::~CWin32Handle();
}

framework::CWin32Handle::~CWin32Handle() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCWin32Handle);
    S3RE_CALL(kHandleClose, Win32_CWin32Handle_Close)(this, nullptr);
}

// Purpose: Destroys a waitable object (event, thread...): frees the list
// of objects waited for together with it, then the handle.
void __fastcall Win32_CWin32Waitable_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    ObjectOf<framework::CWin32Waitable>(self)->CWin32Waitable::~CWin32Waitable();
}

framework::CWin32Waitable::~CWin32Waitable() noexcept(false) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCWin32Waitable);
    S3RE_ORIGINAL_VTABLE(handlePart, kCWin32Waitable_sub4);
    if (bag != nullptr) {
        bag->ClearAndDestroy();
        delete bag;
        bag = nullptr;
    }
}

// Purpose: Destroys a thread object; destroying a thread that still runs
// is a programming error (an assertion).
void __fastcall Win32_CThread_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    ObjectOf<framework::CThread>(self)->CThread::~CThread();
}

framework::CThread::~CThread() noexcept(false) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCThread_sub4);
    if ((state & kThreadRunning) != 0) {
        using ThrowFn = void(__fastcall*)(const char*, const char*, std::uint32_t);
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kThreadDestroyedRunning.c_str(), texts::kClassesFile.c_str(), kThreadVerifyLine);
    }
}

// Purpose: Frees a Windows critical section.
void __fastcall Win32_CCriticalSection_Destroy(s3re::game::framework::CCriticalSection* self, void*) {
    DropLock(self);
}

// Purpose: Destroys one of the game's threads (logic, draw, network): its
// helper objects and critical section, then the thread.
void __fastcall DirectX_CGameThread_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    ObjectOf<framework::CGameThread>(self)->CGameThread::~CGameThread();
}

framework::CGameThread::~CGameThread() noexcept(false) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCGameThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCGameThread_sub4);
    if (com_count != 0) {
        GameDebugLog(texts::kGameThreadCoInitOpen);
    }
    delete event;
    if (section != nullptr) {
        section->Destroy();
        msvc6::GameOperatorDelete(section);
    }
}

S3RE_HOOK(0x0060beb0, Win32_CWin32Handle_Destroy, decltype(&Win32_CWin32Handle_Destroy), Original_Win32_CWin32Handle_Destroy,
          Win32_CWin32Handle_Destroy);
S3RE_HOOK(0x0060bfe0, Win32_CWin32Waitable_Destroy, decltype(&Win32_CWin32Waitable_Destroy), Original_Win32_CWin32Waitable_Destroy,
          Win32_CWin32Waitable_Destroy);
S3RE_HOOK(0x0060dff0, Win32_CThread_Destroy, decltype(&Win32_CThread_Destroy), Original_Win32_CThread_Destroy, Win32_CThread_Destroy);
S3RE_HOOK(0x0060d660, Win32_CCriticalSection_Destroy, decltype(&Win32_CCriticalSection_Destroy),
          Original_Win32_CCriticalSection_Destroy, Win32_CCriticalSection_Destroy);
S3RE_HOOK(0x005b60a0, DirectX_CGameThread_Destroy, decltype(&DirectX_CGameThread_Destroy), Original_DirectX_CGameThread_Destroy,
          DirectX_CGameThread_Destroy);

}  // namespace s3re::game
