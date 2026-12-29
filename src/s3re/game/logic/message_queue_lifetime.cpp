// The message queue's constructor and destructor (Dirk\eventqueue.cpp,
// wip/dialog-r11; RTTI class CEventQueue, our MessageQueue in
// logic_thread_layout.h, Pop / Push in message_queue.cpp). A
// Win32::CWin32Waitable (vtable +0, its CWin32Handle part at +4) whose handle is
// the queue's event.
//
// CEventQueue::CEventQueue (0x00430780): (capacity) ret 4. CWin32Waitable(0, 0)
//   0x60bf50 (unwind: ~CWin32Waitable 0x60bfe0 on +4); capacity +0x18;
//   buffer, read, write, count, event, lock, peak = 0; vtables 0x656b44 /
//   0x656b38; the buffer = operator new(capacity * 4) (null ->
//   Win32::ThrowOutOfMemory("lpaQueue", line 14)); the event = new
//   Win32::CEvent (0x14 bytes, 0x60c510; unwind while it runs: operator
//   delete; null -> "lpEvent", line 17), Create(0, 0, 0, 0) 0x60c530, its
//   handle (the folded getter 0x618250 on the event's +4 part) set as the
//   waitable's (CWin32Handle::Set 0x60bf00(handle, 0) on +4); the lock =
//   new Win32::CCriticalSection (0x18 bytes, 0x60d650; null ->
//   "lpCriticalSection", line 23). EAX = this.
// CEventQueue::~CEventQueue (0x004308e0): `this` is the +4 part (the
//   scalar deleting destructor 0x4308b0 passes it). Vtables; DebugLog
//   ("QUEUE: iMaxQueued: %u", peak); the lock destroyed (0x60d660) and
//   deleted; the event deleted through its +4 part's slot 0 (1); the buffer
//   deleted; ~CWin32Waitable (unwind too). EAX = its.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "game/framework/thread_layout.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
s3re::game::framework::CWin32Waitable* __fastcall Win32_CWin32Waitable_Construct(s3re::game::framework::CWin32Waitable* self, void*, void* handle, std::uint32_t b);  // framework/win32_classes.cpp
s3re::game::framework::CEvent* __fastcall Win32_CEvent_Construct(s3re::game::framework::CEvent* self, void*);  // framework/framework_small.cpp
void* __fastcall Win32_CCriticalSection_Construct(s3re::game::framework::CCriticalSection* self, void*);  // framework/win32_synchronize.cpp
void __fastcall Win32_CWin32Waitable_Destroy(s3re::game::framework::CWin32Handle* self, void*);  // framework/win32_thread_destructors.cpp

namespace {

constexpr std::uintptr_t kHandleClose = 0x0060bf20;        // Win32::CWin32Handle::Close (ours)
constexpr std::uintptr_t kWaitableDestroy = 0x0060bfe0;    // Win32::CWin32Waitable::~CWin32Waitable (ours)
constexpr std::uintptr_t kEventConstruct = 0x0060c510;     // Win32::CEvent::CEvent (ours)
constexpr std::uintptr_t kEventCreate = 0x0060c530;        // Win32::CEvent::Create (ours)
constexpr std::uintptr_t kGetMember4 = 0x00618250;         // the folded getter of +4 (`mov eax,[ecx+4]; ret`)
constexpr std::uintptr_t kHandleSet = 0x0060bf00;          // Win32::CWin32Handle::Set (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060d650;      // Win32::CCriticalSection::CCriticalSection (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060d660;        // Win32::CCriticalSection::~CCriticalSection (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory (ours)

constexpr std::uint32_t kEventBytes = sizeof(framework::CEvent);  // 0x14
constexpr std::uint32_t kLockBytes = sizeof(framework::CCriticalSection);  // 0x18
static_assert(sizeof(void*) != 4 || kLockBytes == 0x18);
constexpr std::uint32_t kLineBuffer = 14;
constexpr std::uint32_t kLineEvent = 17;
constexpr std::uint32_t kLineLock = 23;
constexpr std::ptrdiff_t kHandlePart = 4;  // the CWin32Handle part (the destructor's `this`)

void ThrowIfNull(const void* p, const GameText& what, std::uint32_t line) {
    if (p == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(what, texts::kEventQueueFile, line);
    }
}

// operator new + a constructor, the block freed when the constructor
// throws (the unwind state of the original's new expression). The object
// is what the constructor returns (EAX).
template <typename Object, typename Result>
Object* NewObject(std::uint32_t bytes, Result* (__fastcall* constructor)(Object* self, void* edx)) {
    void* volatile block = msvc6::GameOperatorNew(bytes);
    if (block == nullptr) {
        return nullptr;
    }
    Result* object = nullptr;
    S3RE_TRY {
        object = constructor(static_cast<Object*>(block), nullptr);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return static_cast<Object*>(object);
}

}  // namespace

// Purpose: Builds a message queue (the ring of command dwords between the
// logic and network threads) with its event and lock.
MessageQueue* __fastcall CEventQueue_Construct(MessageQueue* self, void*, std::uint32_t capacity) {
    return ::new (self) MessageQueue(capacity);
}

MessageQueue::MessageQueue(std::uint32_t capacity_)
    : CWin32Waitable(nullptr, 0),
      buffer(nullptr),
      capacity(capacity_),
      read(0),
      write(0),
      count(0),
      event(nullptr),
      lock(nullptr),
      peak(0) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCEventQueue);
    S3RE_ORIGINAL_VTABLE(handlePart, kCEventQueue_handle);
    buffer = static_cast<std::uint32_t*>(msvc6::GameOperatorNew(capacity_ * 4));
    ThrowIfNull(buffer, texts::kLpaQueue, kLineBuffer);
    event = NewObject(kEventBytes, S3RE_CALL(kEventConstruct, Win32_CEvent_Construct));
    ThrowIfNull(event, texts::kLpEvent, kLineEvent);
    event->Create(0, 0, 0, 0);
    Set(event->GetHandle(), 0);
    lock = NewObject(kLockBytes, S3RE_CALL(kLockConstruct, Win32_CCriticalSection_Construct));
    ThrowIfNull(lock, texts::kLpCriticalSection, kLineLock);
}

// Purpose: Destroys a message queue: logs its peak fill, frees the lock,
// the event and the ring.
void __fastcall CEventQueue_Destroy(s3re::game::framework::CWin32Handle* part, void*) {
    framework::ObjectOfHandle<MessageQueue>(part)->MessageQueue::~MessageQueue();
}

MessageQueue::~MessageQueue() noexcept(false) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCEventQueue);
    S3RE_ORIGINAL_VTABLE(handlePart, kCEventQueue_handle);
    GameDebugLog(texts::kQueueMaxQueued, peak);
    if (lock != nullptr) {
        lock->Destroy();
        msvc6::GameOperatorDelete(lock);
    }
    if (event != nullptr) {
        delete event;
    }
    msvc6::GameOperatorDelete(buffer);
}

using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t part, void* edx);

using ConstructFn = decltype(&CEventQueue_Construct);
S3RE_HOOK(0x00430780, CEventQueue_Construct, ConstructFn, Original_CEventQueue_Construct, CEventQueue_Construct);
S3RE_HOOK(0x004308e0, CEventQueue_Destroy, decltype(&CEventQueue_Destroy), Original_CEventQueue_Destroy, CEventQueue_Destroy);

}  // namespace s3re::game
