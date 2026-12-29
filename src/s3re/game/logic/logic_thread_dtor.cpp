// CLogicThread's destructors (Volker\LogicInit.cpp). Like every game
// thread (win32_thread_destructors.cpp) the class has its CWin32Handle
// virtual base at +4, so ECX ("self") is the object + 4; offsets in the
// comments are relative to the full object (logic_thread_layout.h).
//
// CLogicThread::~CLogicThread (0x0053c7d0): vtables 0x65a14c / 0x65a140;
//   the timer (+0x3bc; its +4 part's slot 0 with 1, a deleting destructor)
//   and the world (+0x3a0, its slot 0 with 1) if set; the 20 message lines
//   (+0x414, 0x1c bytes each) through the CRT's `eh vector destructor
//   iterator` 0x61f18a with their destructor 0x409a50; the chat input's
//   std::wstring (+0x3f8) inlined: a shared buffer (refcount byte before
//   the characters not 0 or 0xff) loses a reference, otherwise it is freed
//   (game operator delete of the characters - 2), then pointer, length and
//   capacity 0; the waitable bag at +0x3dc (Win32::CWin32WaitableBag,
//   vtables 0x65733c and 0x65732c on its list at +0x3e0): while the list
//   has entries, get(0) 0x60b500, the list's slot 1 (destroy the link) and
//   the waitable's deleting destructor (its +4 part, slot 0 with 1);
//   clearAndDestroy 0x60b560; the list base classes (vtable 0x657430: if
//   it still has entries, NoOp 0x59f200 and clearAndDestroy; vtable
//   0x657424, ~WCIsvListBase 0x60b5a0), ~CObject 0x610330 on the bag; the
//   16 std::strings at +0x250 through the same iterator (~string
//   0x401b60); then ~CGameThread 0x5b60a0.
//   When a step throws, the original's unwinding destroys the remaining
//   members; ours doesn't model that (no destructor here throws in the
//   game; the tests and specs stub the callees).
// CLogicThread::scalar_deleting_destructor (0x0053c7a0): (flags) ret 4:
//   ~CLogicThread, with bit 0 operator delete(self - 4); EAX = self - 4.

#include "game/framework/thread_layout.h"
#include "game/framework/waitable_bag.h"
#include "game/logic/logic_thread_layout.h"
#include "game/call.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/crt_eh_vector.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall WString_Destroy(WString* self, void* edx);  // msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Types of the declarations below.
struct IsvSList;
struct SLink;
}  // namespace s3re::watcom

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void*, std::int32_t index);  // watcom/isv_slist.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);  // watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl NoOp();  // ai/ai_constant_slots.cpp
void __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void*);  // framework/framework_small.cpp
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void*);  // framework/win32_classes.cpp
void __fastcall DirectX_CGameThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);  // framework/win32_thread_destructors.cpp

namespace {

constexpr std::uintptr_t kLogicThreadDestroy = 0x0053c7d0;
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::int32_t kMessageLines = 20;
constexpr std::int32_t kSaveSlotCaptions = 16;

// Offsets relative to self (= the object + 4).

// The strings' destructors as the array iterator takes them.
void __fastcall DestroyString(void* element, void* /*edx*/) { msvc6::String_Destroy(static_cast<msvc6::String*>(element), nullptr); }
void __fastcall DestroyMessageLine(void* element, void* /*edx*/) { msvc6::WString_Destroy(static_cast<msvc6::WString*>(element), nullptr); }
S3RE_FOLDED(0x00401b60, msvc6::String_Destroy, DestroyString);  // std::string::~string
S3RE_FOLDED(0x00409a50, msvc6::WString_Destroy, DestroyMessageLine);

// The chat input's std::wstring, destroyed as the original inlines it.
void DestroyChatText(msvc6::WString& text) {
    if (text.ptr != nullptr) {
        std::uint8_t& references = text.ReferenceCount();
        if (references != 0 && references != 0xff) {
            --references;
        } else {
            msvc6::GameOperatorDelete(text.Block());
        }
    }
    text.ptr = nullptr;
    text.len = 0;
    text.res = 0;
}

}  // namespace

using DestroyFn = std::uint32_t(__fastcall*)(void* self, void* edx);

// Purpose: Destroys the logic thread when the game is left: the timer, the
// world, the message lines, the chat input, the list of objects it waits
// for and the status texts, then the game thread.
void __fastcall CLogicThread_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    framework::ObjectOfHandle<CLogicThread>(self)->CLogicThread::~CLogicThread();
}

CLogicThread::~CLogicThread() noexcept(false) {
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCLogicThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCLogicThread_sub4);
    delete timer;
    if (world != nullptr) {
        framework::DestructorOf(world).DeletingDestructor(1);
    }
    msvc6::EhDestroyObjects(messages, sizeof(MessageLine), kMessageLines, S3RE_CALL(0x00409a50, DestroyMessageLine));
    DestroyChatText(chat_text);
    watcom::DestroyInPlace(wait_set.get());
    msvc6::EhDestroyObjects(save_slot_captions, sizeof(msvc6::String), kSaveSlotCaptions, S3RE_CALL(0x00401b60, DestroyString));
}

// Purpose: The logic thread's deleting destructor (delete through the
// vtable).
s3re::game::CLogicThread* __fastcall CLogicThread_DeletingDestroy(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    S3RE_CALL(kLogicThreadDestroy, CLogicThread_Destroy)(self, nullptr);
    CLogicThread* const thread = framework::ObjectOfHandle<CLogicThread>(self);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(thread);
    }
    return thread;
}

S3RE_HOOK(0x0053c7d0, CLogicThread_Destroy, decltype(&CLogicThread_Destroy), Original_CLogicThread_Destroy, CLogicThread_Destroy);
using DeletingDestroyFn = decltype(&CLogicThread_DeletingDestroy);
S3RE_HOOK(0x0053c7a0, CLogicThread_DeletingDestroy, DeletingDestroyFn, Original_CLogicThread_DeletingDestroy,
          CLogicThread_DeletingDestroy);

}  // namespace s3re::game
