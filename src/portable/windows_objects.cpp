// Events, semaphores, mutexes, threads and timers of <windows.h> with the C++
// library (docs/portable_plan.md). One lock and one condition for all of them:
// the game has few threads, and a wait for several objects stays simple.

#include "objects.h"

#include "log.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <typeinfo>

namespace s3re::portable {

// (Never destroyed: threads may still wait when the program ends.)
std::mutex& Lock() {
    static auto* const lock = new std::mutex;
    return *lock;
}
std::condition_variable& Changed() {
    static auto* const changed = new std::condition_variable;
    return *changed;
}

namespace {

struct Event : Object {
    bool manual = false;
    bool set = false;
    int waiting = 0;
    int pulsed = 0;  // how many of the waiting ones PulseEvent lets go
    bool Signalled() override { return set || pulsed > 0; }
    void Taken() override {
        if (pulsed > 0) {
            --pulsed;
        } else if (!manual) {
            set = false;
        }
    }
};

struct Semaphore : Object {
    LONG count = 0;
    LONG maximum = 0;
    bool Signalled() override { return count > 0; }
    void Taken() override { --count; }
};

struct Mutex : Object {
    std::thread::id owner;
    int depth = 0;
    bool Signalled() override { return depth == 0 || owner == std::this_thread::get_id(); }
    void Taken() override {
        owner = std::this_thread::get_id();
        ++depth;
    }
};

struct Thread : Object {
    LPTHREAD_START_ROUTINE start = nullptr;
    void* parameter = nullptr;
    DWORD id = 0;
    bool suspended = false;
    bool ended = false;
    bool Signalled() override { return ended; }
};

struct ThreadExit {};  // what ExitThread throws to the thread's first function

std::atomic<DWORD> g_nextThreadId{1000};
thread_local DWORD t_threadId = 0;

void RunThread(Thread* thread) {
    {
        std::unique_lock lock(Lock());
        Changed().wait(lock, [&] { return !thread->suspended; });
    }
    t_threadId = thread->id;
    try {
        thread->start(thread->parameter);
    } catch (const ThreadExit&) {
    }
    {
        std::lock_guard lock(Lock());
        thread->ended = true;
    }
    Changed().notify_all();
    CloseHandle(thread);
}

constexpr int kThreadValues = 64;
std::atomic<DWORD> g_nextThreadValue{0};
thread_local void* t_values[kThreadValues] = {};

// The calls of a multimedia timer, until it is stopped.
struct Timer {
    std::atomic<bool> stopped{false};
};
std::map<UINT, std::shared_ptr<Timer>> g_timers;  // (under Lock)
UINT g_nextTimer = 1;

}  // namespace
}  // namespace s3re::portable

using namespace s3re::portable;

BOOL CloseHandle(HANDLE handle) {
    auto* const object = ObjectOf<Object>(handle);
    if (object == nullptr) {
        return FALSE;
    }
    {
        std::lock_guard lock(Lock());
        if (--object->handles > 0) {
            return TRUE;
        }
    }
    delete object;
    return TRUE;
}

BOOL DuplicateHandle(HANDLE, HANDLE source, HANDLE, HANDLE* target, DWORD, BOOL, DWORD) {
    if (source == GetCurrentThread() || source == GetCurrentProcess()) {
        *target = source;  // (only its priority is ever set)
        return TRUE;
    }
    auto* const object = ObjectOf<Object>(source);
    if (object == nullptr) {
        return FALSE;
    }
    std::lock_guard lock(Lock());
    ++object->handles;
    *target = source;
    return TRUE;
}

HANDLE CreateEventA(SECURITY_ATTRIBUTES*, BOOL manualReset, BOOL initialState, LPCSTR) {
    auto* const event = new Event;
    event->manual = manualReset != FALSE;
    event->set = initialState != FALSE;
    return static_cast<Object*>(event);
}

BOOL SetEvent(HANDLE handle) {
    auto* const event = ObjectOf<Event>(handle);
    if (event == nullptr) {
        return FALSE;
    }
    {
        std::lock_guard lock(Lock());
        event->set = true;
    }
    Changed().notify_all();
    return TRUE;
}

BOOL ResetEvent(HANDLE handle) {
    auto* const event = ObjectOf<Event>(handle);
    if (event == nullptr) {
        return FALSE;
    }
    std::lock_guard lock(Lock());
    event->set = false;
    return TRUE;
}

BOOL PulseEvent(HANDLE handle) {
    auto* const event = ObjectOf<Event>(handle);
    if (event == nullptr) {
        return FALSE;
    }
    {
        std::lock_guard lock(Lock());
        event->set = false;
        event->pulsed = event->manual || event->waiting == 0 ? event->waiting : 1;
    }
    Changed().notify_all();
    return TRUE;
}

HANDLE CreateSemaphoreA(SECURITY_ATTRIBUTES*, LONG initial, LONG maximum, LPCSTR) {
    if (maximum <= 0 || initial < 0 || initial > maximum) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    auto* const semaphore = new Semaphore;
    semaphore->count = initial;
    semaphore->maximum = maximum;
    return static_cast<Object*>(semaphore);
}

BOOL ReleaseSemaphore(HANDLE handle, LONG count, LONG* previous) {
    auto* const semaphore = ObjectOf<Semaphore>(handle);
    if (semaphore == nullptr) {
        return FALSE;
    }
    {
        std::lock_guard lock(Lock());
        if (count <= 0 || count > semaphore->maximum - semaphore->count) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return FALSE;
        }
        if (previous != nullptr) {
            *previous = semaphore->count;
        }
        semaphore->count += count;
    }
    Changed().notify_all();
    return TRUE;
}

HANDLE CreateMutexA(SECURITY_ATTRIBUTES*, BOOL initialOwner, LPCSTR) {
    auto* const mutex = new Mutex;
    if (initialOwner != FALSE) {
        mutex->Taken();
    }
    SetLastError(ERROR_SUCCESS);  // (a name is only known in this program)
    return static_cast<Object*>(mutex);
}

DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds) {
    return WaitForMultipleObjects(1, &handle, FALSE, milliseconds);
}

DWORD WaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds) {
    if (count == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return WAIT_FAILED;
    }
    return WaitForObjectsOr(count, handles, all, milliseconds, nullptr);
}

DWORD s3re::portable::WaitForObjectsOr(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds,
                                       const std::function<bool()>& other) {
    constexpr DWORD kMostObjects = 64;
    if (count > kMostObjects) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return WAIT_FAILED;
    }
    Object* objects[kMostObjects];
    for (DWORD k = 0; k < count; ++k) {
        objects[k] = ObjectOf<Object>(handles[k]);
        if (objects[k] == nullptr) {
            return WAIT_FAILED;
        }
    }
    DWORD result = WAIT_TIMEOUT;
    const auto ready = [&] {
        if (other && other()) {
            result = WAIT_OBJECT_0 + count;
            return true;
        }
        if (all != FALSE) {
            for (DWORD k = 0; k < count; ++k) {
                if (!objects[k]->Signalled()) {
                    return false;
                }
            }
            for (DWORD k = 0; k < count; ++k) {
                objects[k]->Taken();
            }
            result = WAIT_OBJECT_0;
            return true;
        }
        for (DWORD k = 0; k < count; ++k) {
            if (objects[k]->Signalled()) {
                objects[k]->Taken();
                result = WAIT_OBJECT_0 + k;
                return true;
            }
        }
        return false;
    };
    const auto countWaiting = [&](int change) {
        for (DWORD k = 0; k < count; ++k) {
            if (auto* const event = dynamic_cast<Event*>(objects[k])) {
                event->waiting += change;
            }
        }
    };
    std::unique_lock lock(Lock());
    if (ready() || milliseconds == 0) {
        return result;
    }
    if (Tracing() && !other) {
        S3RE_LOG("waiting for %u objects, the first %p (%s), %u ms", count, handles[0], typeid(*objects[0]).name(),
                 milliseconds);
    }
    countWaiting(1);
    if (milliseconds == INFINITE) {
        Changed().wait(lock, ready);
    } else {
        Changed().wait_for(lock, std::chrono::milliseconds(milliseconds), ready);
    }
    countWaiting(-1);
    return result;
}

void InitializeCriticalSection(CRITICAL_SECTION* section) {
    *section = {};
    section->LockSemaphore = new std::recursive_mutex;
}

void DeleteCriticalSection(CRITICAL_SECTION* section) {
    delete static_cast<std::recursive_mutex*>(section->LockSemaphore);
    section->LockSemaphore = nullptr;
}

void EnterCriticalSection(CRITICAL_SECTION* section) {
    static_cast<std::recursive_mutex*>(section->LockSemaphore)->lock();
}

void LeaveCriticalSection(CRITICAL_SECTION* section) {
    static_cast<std::recursive_mutex*>(section->LockSemaphore)->unlock();
}

HANDLE CreateThread(SECURITY_ATTRIBUTES*, SIZE_T, LPTHREAD_START_ROUTINE start, void* parameter, DWORD flags,
                    DWORD* id) {
    auto* const thread = new Thread;
    thread->handles = 2;  // the caller's, and the running thread's own
    thread->start = start;
    thread->parameter = parameter;
    thread->id = ++g_nextThreadId;
    thread->suspended = (flags & CREATE_SUSPENDED) != 0;
    if (id != nullptr) {
        *id = thread->id;
    }
    std::thread(RunThread, thread).detach();
    return static_cast<Object*>(thread);
}

void ExitThread(DWORD) {
    throw ThreadExit{};
}

DWORD ResumeThread(HANDLE handle) {
    auto* const thread = ObjectOf<Thread>(handle);
    if (thread == nullptr) {
        return 0xffffffff;
    }
    DWORD suspended;
    {
        std::lock_guard lock(Lock());
        suspended = thread->suspended ? 1 : 0;
        thread->suspended = false;
    }
    Changed().notify_all();
    return suspended;
}

BOOL SetThreadPriority(HANDLE, int) {
    return TRUE;  // (threads share the processor as the system likes)
}

HANDLE GetCurrentThread() {
    return reinterpret_cast<HANDLE>(static_cast<LONG_PTR>(-2));
}

DWORD GetCurrentThreadId() {
    if (t_threadId == 0) {
        t_threadId = ++g_nextThreadId;
    }
    return t_threadId;
}

DWORD TlsAlloc() {
    const DWORD slot = g_nextThreadValue++;
    return slot < kThreadValues ? slot : 0xffffffff;
}

void* TlsGetValue(DWORD slot) {
    SetLastError(ERROR_SUCCESS);
    return slot < kThreadValues ? t_values[slot] : nullptr;
}

BOOL TlsSetValue(DWORD slot, void* value) {
    if (slot >= kThreadValues) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    t_values[slot] = value;
    return TRUE;
}

// Multimedia timers.

DWORD timeBeginPeriod(UINT) { return 0; }
DWORD timeEndPeriod(UINT) { return 0; }
DWORD timeGetTime() { return GetTickCount(); }

DWORD timeSetEvent(UINT delay, UINT, void (*procedure)(UINT, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR), DWORD_PTR user,
                   UINT flags) {
    constexpr UINT kPeriodic = 1;       // TIME_PERIODIC
    constexpr UINT kCallbackKind = 0x30;  // TIME_CALLBACK_EVENT_SET / _PULSE: the "procedure" is an event
    if (delay == 0 || (flags & kCallbackKind) != 0) {
        return 0;
    }
    auto timer = std::make_shared<Timer>();
    UINT id;
    {
        std::lock_guard lock(Lock());
        id = g_nextTimer++;
        g_timers[id] = timer;
    }
    std::thread([=] {
        auto next = std::chrono::steady_clock::now();
        do {
            next += std::chrono::milliseconds(delay);
            std::this_thread::sleep_until(next);
            if (timer->stopped) {
                return;
            }
            procedure(id, 0, user, 0, 0);
        } while ((flags & kPeriodic) != 0);
    }).detach();
    return id;
}

DWORD timeKillEvent(UINT id) {
    std::lock_guard lock(Lock());
    const auto it = g_timers.find(id);
    if (it == g_timers.end()) {
        return 97;  // TIMERR_NOCANDO
    }
    it->second->stopped = true;
    g_timers.erase(it);
    return 0;
}
