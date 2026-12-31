// Signals, semaphores, mutexes, threads and locks (system/threads.h) with the C++
// library (docs/portable_plan.md). One lock and one condition for all of them:
// the game has few threads, and a wait for several objects stays simple.

#include "system/threads.h"

#include "log.h"
#include "system/c_library.h"
#include "system/objects.h"
#include "system/texts.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <typeinfo>

namespace s3re {
namespace portable {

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

struct Signal : Object {
    bool manual = false;
    bool set = false;
    int waiting = 0;
    int pulsed = 0;  // how many of the waiting ones PulseSignal lets go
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
    std::int32_t count = 0;
    std::int32_t maximum = 0;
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
    ThreadBody body = nullptr;
    void* argument = nullptr;
    std::uint32_t id = 0;
    bool suspended = false;
    bool ended = false;
    bool Signalled() override { return ended; }
};

std::atomic<std::uint32_t> g_nextThreadId{1000};
thread_local std::uint32_t t_threadId = 0;

void RunThread(Thread* thread) {
    {
        std::unique_lock lock(Lock());
        Changed().wait(lock, [&] { return !thread->suspended; });
    }
    t_threadId = thread->id;
    thread->body(thread->argument);
    {
        std::lock_guard lock(Lock());
        thread->ended = true;
    }
    Changed().notify_all();
    CloseObject(static_cast<Object*>(thread));
}

// The place the game has for a lock (Windows' CRITICAL_SECTION, 40 bytes): ours is the pointer
// in it.
struct LockPlace {
    std::uintptr_t before[3];
    std::recursive_mutex* mutex;
    std::uintptr_t after;
};
static_assert(sizeof(LockPlace) == 40);

}  // namespace

std::uint32_t WaitForObjectsOr(std::uint32_t count, void* const* handles, int all, std::uint32_t milliseconds,
                               const std::function<bool()>& other) {
    constexpr std::uint32_t kMostObjects = 64;
    if (count > kMostObjects) {
        SetLastSystemError(kErrorInvalidParameter);
        return kWaitFailed;
    }
    Object* objects[kMostObjects];
    for (std::uint32_t k = 0; k < count; ++k) {
        objects[k] = ObjectOf<Object>(handles[k]);
        if (objects[k] == nullptr) {
            return kWaitFailed;
        }
    }
    std::uint32_t result = kWaitTimeIsOver;
    const auto ready = [&] {
        if (other && other()) {
            result = count;
            return true;
        }
        if (all != 0) {
            for (std::uint32_t k = 0; k < count; ++k) {
                if (!objects[k]->Signalled()) {
                    return false;
                }
            }
            for (std::uint32_t k = 0; k < count; ++k) {
                objects[k]->Taken();
            }
            result = 0;
            return true;
        }
        for (std::uint32_t k = 0; k < count; ++k) {
            if (objects[k]->Signalled()) {
                objects[k]->Taken();
                result = k;
                return true;
            }
        }
        return false;
    };
    const auto countWaiting = [&](int change) {
        for (std::uint32_t k = 0; k < count; ++k) {
            if (auto* const signal = dynamic_cast<Signal*>(objects[k])) {
                signal->waiting += change;
                // (one let go may have left for another reason)
                signal->pulsed = std::min(signal->pulsed, signal->waiting);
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
    if (milliseconds == kWaitForever) {
        Changed().wait(lock, ready);
    } else {
        Changed().wait_for(lock, std::chrono::milliseconds(milliseconds), ready);
    }
    countWaiting(-1);
    return result;
}

}  // namespace portable

using namespace portable;

void PauseThread(std::uint32_t milliseconds) { std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds)); }

std::uint32_t ThisThreadNumber() {
    if (t_threadId == 0) {
        t_threadId = ++g_nextThreadId;
    }
    return t_threadId;
}

void* ThisThread() { return reinterpret_cast<void*>(static_cast<std::intptr_t>(-2)); }
void* ThisProgram() { return reinterpret_cast<void*>(static_cast<std::intptr_t>(-1)); }

// (Of system/c_library.h.)
void* StartThread(void*, std::uint32_t, ThreadBody body, void* argument, std::uint32_t flags,
                  std::uint32_t* threadNumber) {
    constexpr std::uint32_t kWaitsUntilResumed = 4;
    auto* const thread = new Thread;
    thread->handles = 2;  // the caller's, and the running thread's own
    thread->body = body;
    thread->argument = argument;
    thread->id = ++g_nextThreadId;
    thread->suspended = (flags & kWaitsUntilResumed) != 0;
    if (threadNumber != nullptr) {
        *threadNumber = thread->id;
    }
    std::thread(RunThread, thread).detach();
    return static_cast<Object*>(thread);
}

std::uint32_t ResumeThreadOnce(void* handle) {
    auto* const thread = ObjectOf<Thread>(handle);
    if (thread == nullptr) {
        return 0xffffffff;
    }
    std::uint32_t suspended;
    {
        std::lock_guard lock(Lock());
        suspended = thread->suspended ? 1 : 0;
        thread->suspended = false;
    }
    Changed().notify_all();
    return suspended;
}

int PreferThread(void*, std::int32_t) {
    return 1;  // (threads share the processor as the system likes)
}

int CloseObject(void* handle) {
    auto* const object = ObjectOf<Object>(handle);
    if (object == nullptr) {
        return 0;
    }
    {
        std::lock_guard lock(Lock());
        if (--object->handles > 0) {
            return 1;
        }
    }
    delete object;
    return 1;
}

int CopyHandle(void*, void* source, void*, void** target, std::uint32_t, int, std::uint32_t) {
    if (source == ThisThread() || source == ThisProgram()) {
        *target = source;  // (only its priority is ever set)
        return 1;
    }
    auto* const object = ObjectOf<Object>(source);
    if (object == nullptr) {
        return 0;
    }
    std::lock_guard lock(Lock());
    ++object->handles;
    *target = source;
    return 1;
}

void* NewSignal(void*, std::uint32_t manualReset, std::uint32_t initialState, const char*) {
    auto* const signal = new Signal;
    signal->manual = manualReset != 0;
    signal->set = initialState != 0;
    return static_cast<Object*>(signal);
}

int RaiseSignal(void* handle) {
    auto* const signal = ObjectOf<Signal>(handle);
    if (signal == nullptr) {
        return 0;
    }
    {
        std::lock_guard lock(Lock());
        signal->set = true;
    }
    Changed().notify_all();
    return 1;
}

int LowerSignal(void* handle) {
    auto* const signal = ObjectOf<Signal>(handle);
    if (signal == nullptr) {
        return 0;
    }
    std::lock_guard lock(Lock());
    signal->set = false;
    return 1;
}

int PulseSignal(void* handle) {
    auto* const signal = ObjectOf<Signal>(handle);
    if (signal == nullptr) {
        return 0;
    }
    {
        std::lock_guard lock(Lock());
        signal->set = false;
        signal->pulsed = signal->manual || signal->waiting == 0 ? signal->waiting : 1;
    }
    Changed().notify_all();
    return 1;
}

void* NewSemaphore(void*, std::int32_t initial, std::int32_t maximum, const char*) {
    if (maximum <= 0 || initial < 0 || initial > maximum) {
        SetLastSystemError(kErrorInvalidParameter);
        return nullptr;
    }
    auto* const semaphore = new Semaphore;
    semaphore->count = initial;
    semaphore->maximum = maximum;
    return static_cast<Object*>(semaphore);
}

int AddToSemaphore(void* handle, std::int32_t count, std::int32_t* previous) {
    auto* const semaphore = ObjectOf<Semaphore>(handle);
    if (semaphore == nullptr) {
        return 0;
    }
    {
        std::lock_guard lock(Lock());
        if (count <= 0 || count > semaphore->maximum - semaphore->count) {
            SetLastSystemError(kErrorInvalidParameter);
            return 0;
        }
        if (previous != nullptr) {
            *previous = semaphore->count;
        }
        semaphore->count += count;
    }
    Changed().notify_all();
    return 1;
}

void* NewMutex(void*, std::uint32_t initialOwner, const char*) {
    auto* const mutex = new Mutex;
    if (initialOwner != 0) {
        mutex->Taken();
    }
    SetLastSystemError(kErrorNone);  // (a name is only known in this program)
    return static_cast<Object*>(mutex);
}

std::uint32_t WaitForObject(void* handle, std::uint32_t milliseconds) {
    return WaitForSeveral(1, &handle, 0, milliseconds);
}

std::uint32_t WaitForSeveral(std::uint32_t count, const void* handles, std::int32_t waitAll, std::uint32_t timeout) {
    if (count == 0) {
        SetLastSystemError(kErrorInvalidParameter);
        return kWaitFailed;
    }
    return WaitForObjectsOr(count, static_cast<void* const*>(handles), waitAll, timeout, nullptr);
}

void MakeLock(void* section) {
    auto* const place = static_cast<LockPlace*>(section);
    *place = {};
    place->mutex = new std::recursive_mutex;
}

void DropLock(void* section) {
    auto* const place = static_cast<LockPlace*>(section);
    delete place->mutex;
    place->mutex = nullptr;
}

std::uint32_t EnterLock(void* section) {
    static_cast<LockPlace*>(section)->mutex->lock();
    return 0;
}

std::uint32_t LeaveLock(void* section) {
    static_cast<LockPlace*>(section)->mutex->unlock();
    return 0;
}

}  // namespace s3re
