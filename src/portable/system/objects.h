#pragma once

// What a handle of the portable program points to: a signal, a semaphore, a mutex, a
// thread (threads.cpp), a file, a mapped file, a search (files.cpp).

#include "system/files.h"
#include "system/numbers.h"
#include "system/program.h"
#include "system/threads.h"

#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>

namespace s3re::portable {

// An object behind handles. CopyHandle gives the same pointer again.
struct Object {
    virtual ~Object() = default;
    int handles = 1;

    // For waiting (all under one lock, threads.cpp): whether a wait
    // for it ends now, and what the end of a wait changes.
    virtual bool Signalled() { return false; }
    virtual void Taken() {}
};

// The one lock of all objects, and what is told when one of them changes.
std::mutex& Lock();
std::condition_variable& Changed();
// WaitForSeveral that also ends (with `count`) when `other`, asked under the lock, says so.
std::uint32_t WaitForObjectsOr(std::uint32_t count, void* const* handles, int all, std::uint32_t milliseconds,
                               const std::function<bool()>& other);

// The object of a handle, or null (with kErrorInvalidHandle) if it is none
// or of another kind.
template <typename T>
T* ObjectOf(void* handle) {
    T* const object = handle == nullptr || handle == NoFile() || handle == ThisProgram() || handle == ThisThread()
                          ? nullptr
                          : dynamic_cast<T*>(static_cast<Object*>(handle));
    if (object == nullptr) {
        SetLastSystemError(kErrorInvalidHandle);
    }
    return object;
}

}  // namespace s3re::portable
