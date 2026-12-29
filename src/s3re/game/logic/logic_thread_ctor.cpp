// CLogicThread::CLogicThread (0x0053c5e0), Volker\LogicInit.cpp: () thiscall
// on the full object (unlike the destructor, ECX is the object itself, not
// its CWin32Handle part at +4); returns this. The console thread builds it
// once (new 0x678, console_thread_small.cpp) before calling Setup 0x53c970.
//
// In order:
//   - DirectX::CGameThread::CGameThread (0x5b5f60) on this;
//   - the 16 save-slot caption strings (+0x250) through the CRT's `eh vector
//     constructor iterator' 0x61ff7f (std::string() 0x523540, ~string
//     0x401b60); +0x4c = -1, +0x24c = 0;
//   - world, the draw hand-over and the queues (+0x3a0, +0x3b0, +0x3bc..+0x3d8)
//     = 0, start_state (+0x3ac) = 1;
//   - the waitable bag at +0x3dc: Win32::CObject::CObject (0x610320), its
//     list at +0x3e0 with the WCIsvSListBase constructor (0x53ea60), the
//     list's +0x10/+0x14 = 0, the vtables WCPtrSList<CWin32Waitable>
//     (0x657344), then CWin32WaitableBag (0x65733c, bag) and its list part
//     (0x65732c), the list's +4 = 0x7f;
//   - the chat input wstring (+0x3f8) empty in place (its allocator byte is
//     an uninitialized stack byte in the original; ours writes 0, never
//     read), chat_open = 0, chat_prompt_length = 0;
//   - the 20 message lines (+0x414) through the same iterator (constructor
//     0x523540, destructor 0x409a50);
//   - music_stopped = 0, music_track = -1, volume (+0x664) = 0, the lobby
//     pointers (+0x66c, +0x670) = 0, +0x674 = 0, desync_detected = 0;
//   - the vtables CLogicThread (0x65a14c) and its handle part (0x65a140);
//   - the timer: operator new(0x30) and Win32::CTimer::CTimer(0) (0x60cc70);
//     null: Win32::ThrowOutOfMemory("lpTimer", LogicInit.cpp, 31).
// When something throws, the original's EH frame (FuncInfo 0x67e020, 7
// states) destroys what was built, newest first: the timer block (operator
// delete, state 6, while CTimer::CTimer runs), the 20 message lines (`eh
// vector destructor iterator` 0x61f18a with 0x409a50, state 5: the timer's
// new and the out-of-memory throw), the chat wstring (0x409a50, state 4),
// the waitable bag (~CWin32WaitableBag 0x463020 once its list is built,
// state 3; ~CObject 0x610330 while the list constructor runs, state 2), the
// 16 caption strings (the iterator with ~string 0x401b60, state 1) and the
// base (~CGameThread 0x5b60a0 on the CWin32Handle part this + 4, state 0).
// Ours: one __finally per state, in that order (b2-part4).

#include "game/framework/thread_layout.h"
#include "game/framework/waitable_bag.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/crt_eh_vector.h"
#include "msvc6/game_heap.h"
#include "system/exceptions.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::framework {
// Types of the declarations below.
struct CTimer;
}  // namespace s3re::game::framework

namespace s3re::msvc6 {
// Types of the declarations below.
struct WString;
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Types of the declarations below.
struct IsvListBase;
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall WString_Destroy(WString* self, void* edx);  // msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
IsvListBase* __fastcall IsvListConstructor_53ea60(IsvListBase* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
msvc6::String* __fastcall String_EmptyHighByteAllocator(msvc6::String* self, void* edx);  // logic/draw_data.cpp
framework::CTimer* __fastcall Win32_CTimer_Construct(framework::CTimer* self, void*, std::uint32_t resolution);  // framework/win32_timer.cpp
void __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(framework::CWin32WaitableBag<framework::CWin32Waitable>* self, void* edx);  // framework/win32_app_destructors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);  // framework/win32_classes.cpp
void __fastcall DirectX_CGameThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);  // framework/win32_thread_destructors.cpp

namespace {

constexpr std::uintptr_t kTimerConstruct = 0x0060cc70;           // Win32::CTimer::CTimer(int)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;         // Win32::ThrowOutOfMemory (never returns)

constexpr std::uint32_t kTimerBytes = sizeof(framework::CTimer);  // 0x30
constexpr std::uint32_t kTimerCheckLine = 31;  // the out-of-memory check's line in LogicInit.cpp
constexpr std::int32_t kStatusStrings = 16;
constexpr std::int32_t kMessageLines = 20;
constexpr std::uint32_t kStringBytes = sizeof(msvc6::String);

// The strings' constructor and destructors as the array iterators take them.
void __fastcall ConstructString(void* element, void* /*edx*/) { String_EmptyHighByteAllocator(static_cast<msvc6::String*>(element), nullptr); }
void __fastcall DestroyString(void* element, void* /*edx*/) { msvc6::String_Destroy(static_cast<msvc6::String*>(element), nullptr); }
void __fastcall DestroyMessageLine(void* element, void* /*edx*/) { msvc6::WString_Destroy(static_cast<msvc6::WString*>(element), nullptr); }
S3RE_FOLDED(0x00523540, String_EmptyHighByteAllocator, ConstructString);  // std::string::string()
S3RE_FOLDED(0x00401b60, msvc6::String_Destroy, DestroyString);            // std::string::~string
S3RE_FOLDED(0x00409a50, msvc6::WString_Destroy, DestroyMessageLine);

}  // namespace

CLogicThread* __fastcall CLogicThread_Construct(CLogicThread* self, void* edx);

using LogicThreadConstructFn = decltype(&CLogicThread_Construct);
S3RE_HOOK(0x0053c5e0, CLogicThread_Construct, LogicThreadConstructFn, Original_CLogicThread_Construct,
          CLogicThread_Construct);

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kObjectDestroy = S3RE_CODE(0x00610330, Win32_CObject_Destroy);       // Win32::CObject::~CObject
S3RE_CODE_CONSTANT std::uintptr_t kWaitableBagDestroy = S3RE_CODE(0x00463020, Win32_CWin32WaitableBag_Waitable_Destructor);  // ~CWin32WaitableBag<CWin32Waitable>
S3RE_CODE_CONSTANT std::uintptr_t kWStringDestroy = S3RE_CODE(0x00409a50, WString_Destroy);      // the chat wstring's / a message line's destructor

// 0x53c6bf..0x53c6fb: the chat wstring empty in place, the chat state.
void ConstructChat(CLogicThread* self) {
    msvc6::WString& chat = self->chat_text;
    chat.ptr = nullptr;
    chat.allocator = 0;  // (an uninitialized stack byte in the original)
    chat.len = 0;
    chat.res = 0;
    self->chat_open = 0;
    self->chat_prompt_length = 0;
}

// 0x53c706..0x53c789 (state 5): the remaining fields, the vtables and the
// timer; the timer's block is freed if its constructor throws (state 6).
void ConstructRest(CLogicThread* self) {
    self->music_stopped = 0;
    self->music_track = -1;
    self->volume = 0;
    self->lobby = nullptr;
    self->lobby_client = nullptr;
    self->game_status_sent = 0;
    self->desync_detected = 0;
    framework::CWin32Handle* const handlePart = self;
    S3RE_ORIGINAL_VTABLE(self, kCLogicThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCLogicThread_sub4);
    void* const block = msvc6::GameOperatorNew(kTimerBytes);
    framework::CTimer* timer = nullptr;
    if (block != nullptr) {
        S3RE_TRY {
            timer = S3RE_CALL(kTimerConstruct, Win32_CTimer_Construct)(static_cast<framework::CTimer*>(block), nullptr, 0);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                msvc6::GameOperatorDelete(block);
            }
        } S3RE_END;
    }
    self->timer = timer;
    if (timer == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpTimer.c_str(), texts::kLogicInitFile.c_str(),
                                                               kTimerCheckLine);
    }
}

// States 2..5: the waitable bag, the chat wstring, the message lines, the
// rest; each part destroyed again when a later one throws.
void ConstructMembers(CLogicThread* self) {
    framework::CWaitableBag* const bag = self->wait_set.get();
    ::new (bag) framework::CWaitableBag;
    S3RE_TRY {
        ConstructChat(self);
        S3RE_TRY {
            msvc6::EhConstructObjects(self->messages, sizeof(MessageLine), kMessageLines,
                                      S3RE_CALL(0x00523540, ConstructString),
                                      S3RE_CALL(0x00409a50, DestroyMessageLine));
            S3RE_TRY {
                ConstructRest(self);
            } S3RE_FINALLY {
                if (S3RE_UNWINDING) {  // state 5
                    msvc6::EhDestroyObjects(self->messages, sizeof(MessageLine), kMessageLines,
                                            S3RE_CALL(0x00409a50, DestroyMessageLine));
                }
            } S3RE_END;
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {  // state 4
                S3RE_CALL(kWStringDestroy, msvc6::WString_Destroy)(&self->chat_text, nullptr);
            }
        } S3RE_END;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // state 3 (state 2, its CObject part alone: nothing in it can throw)
            S3RE_CALL(kWaitableBagDestroy, Win32_CWin32WaitableBag_Waitable_Destructor)(bag, nullptr);
        }
    } S3RE_END;
}

// The fields up to the status texts (state 1), then the rest.
void ConstructParts(CLogicThread* self) {
    self->group_selection_changed = 0xffffffffu;  // (+0x4c; ProcessEvents' selection state, -1 before the first)
    self->last_game_end_check = 0;
    msvc6::EhConstructObjects(self->save_slot_captions, kStringBytes, kStatusStrings,
                              S3RE_CALL(0x00523540, ConstructString), S3RE_CALL(0x00401b60, DestroyString));
    S3RE_TRY {
        self->world = nullptr;
        self->start_state = 1;
        self->step = 0;
        self->timer = nullptr;
        self->ui_events = nullptr;
        self->toNet = nullptr;
        self->fromNet = nullptr;
        self->draw_slot = nullptr;
        self->draw_data = nullptr;
        self->draw_event = nullptr;
        self->draw_request_event = nullptr;
        ConstructMembers(self);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // state 1
            msvc6::EhDestroyObjects(self->save_slot_captions, kStringBytes, kStatusStrings,
                                    S3RE_CALL(0x00401b60, DestroyString));
        }
    } S3RE_END;
}

}  // namespace

// Purpose: Builds the logic thread object (the simulation's thread) with its
// message lines, wait set and 64 ms timer, before the game starts it.
CLogicThread* __fastcall CLogicThread_Construct(CLogicThread* self, void* /*edx*/) {
    return ::new (self) CLogicThread;
}

// (the members are built and, when a later one throws, destroyed by
// ConstructParts: the states 1..5 of the original's unwind map; state 0, the
// CGameThread, is C++'s)
CLogicThread::CLogicThread() { ConstructParts(this); }

}  // namespace s3re::game
