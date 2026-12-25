#pragma once

// Threads and what they wait for.

#include <cstdint>

namespace s3re {

// Functions (Windows' own names: system/threads.cpp).

// Lets the calling thread sleep.
void PauseThread(std::uint32_t milliseconds);
// The calling thread's number.
std::uint32_t ThisThreadNumber();
// A handle that always means the calling thread.
void* ThisThread();
// A handle that always means this program.
void* ThisProgram();
// Lets a thread go on that was started waiting; how often it had been stopped.
std::uint32_t ResumeThreadOnce(void* thread);
// How much a thread is preferred (-2 to 2).
int PreferThread(void* thread, std::int32_t priority);
// Another handle to the same object.
int CopyHandle(void* sourceProcess, void* source, void* targetProcess, void** target, std::uint32_t access,
               int inherit, std::uint32_t options);
// Gives a handle back.
int CloseObject(void* handle);
// A signal threads can wait for.
void* NewSignal(void* security, std::uint32_t manualReset, std::uint32_t initialState, const char* name);
// Raises a signal until it is taken back or seen.
int RaiseSignal(void* handle);
// Takes it back.
int LowerSignal(void* handle);
// Wakes who waits for it at this moment.
int PulseSignal(void* handle);
// A lock other programs can see too.
void* NewMutex(void* security, std::uint32_t initialOwner, const char* name);
// A counter threads wait at while it is 0.
void* NewSemaphore(void* security, std::int32_t initial, std::int32_t maximum, const char* name);
// Adds to the counter.
int AddToSemaphore(void* semaphore, std::int32_t count, std::int32_t* previous);
// Waits for one object; 0: it came, 0x102: time is over.
std::uint32_t WaitForObject(void* handle, std::uint32_t milliseconds);
// Waits for one or all of several objects.
std::uint32_t WaitForSeveral(std::uint32_t count, const void* handles, std::int32_t waitAll, std::uint32_t timeout);
// The same, or for a message to the thread.
std::uint32_t WaitForSeveralOrInput(std::uint32_t count, const void* handles, std::int32_t waitAll,
                                    std::uint32_t timeout, std::uint32_t wakeMask);
// A lock for the threads of this program, in the place given.
void MakeLock(void* section);
// Ends its use.
void DropLock(void* section);
// Waits until the lock is free and takes it.
std::uint32_t EnterLock(void* section);
// Gives it back.
std::uint32_t LeaveLock(void* section);

}  // namespace s3re
