// Threads, what they wait for, and locks.
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/threads.h"

#include "game/globals.h"

namespace s3re {

void PauseThread(std::uint32_t milliseconds) { game::g_importSleep.get()(milliseconds); }
std::uint32_t ThisThreadNumber() { return game::g_importGetCurrentThreadId.get()(); }
void* ThisThread() { return game::g_importGetCurrentThread.get()(); }
void* ThisProgram() { return game::g_importGetCurrentProcess.get()(); }
std::uint32_t ResumeThreadOnce(void* thread) { return game::g_importResumeThread.get()(thread); }
int PreferThread(void* thread, std::int32_t priority) {
    return game::g_importSetThreadPriority.get()(thread, priority);
}
int CopyHandle(void* sourceProcess, void* source, void* targetProcess, void** target, std::uint32_t access,
               int inherit, std::uint32_t options) {
    return game::g_importDuplicateHandle.get()(sourceProcess, source, targetProcess, target, access, inherit, options);
}
int CloseObject(void* handle) { return game::g_importCloseHandle.get()(handle); }
void* NewSignal(void* security, std::uint32_t manualReset, std::uint32_t initialState, const char* name) {
    return game::g_importCreateEventA.get()(security, manualReset, initialState, name);
}
int RaiseSignal(void* handle) { return game::g_importSetEvent.get()(handle); }
int LowerSignal(void* handle) { return game::g_importResetEvent.get()(handle); }
int PulseSignal(void* handle) { return game::g_importPulseEvent.get()(handle); }
void* NewMutex(void* security, std::uint32_t initialOwner, const char* name) {
    return game::g_importCreateMutexA.get()(security, initialOwner, name);
}
void* NewSemaphore(void* security, std::int32_t initial, std::int32_t maximum, const char* name) {
    return game::g_importCreateSemaphoreA.get()(security, initial, maximum, name);
}
int AddToSemaphore(void* semaphore, std::int32_t count, std::int32_t* previous) {
    return game::g_importReleaseSemaphore.get()(semaphore, count, previous);
}
std::uint32_t WaitForObject(void* handle, std::uint32_t milliseconds) {
    return game::g_importWaitForSingleObject.get()(handle, milliseconds);
}
std::uint32_t WaitForSeveral(std::uint32_t count, const void* handles, std::int32_t waitAll, std::uint32_t timeout) {
    return game::g_importWaitForMultipleObjects.get()(count, handles, waitAll, timeout);
}
std::uint32_t WaitForSeveralOrInput(std::uint32_t count, const void* handles, std::int32_t waitAll,
                                    std::uint32_t timeout, std::uint32_t wakeMask) {
    return game::g_importMsgWaitForMultipleObjects.get()(count, handles, waitAll, timeout, wakeMask);
}
void MakeLock(void* section) { game::g_importInitializeCriticalSection.get()(section); }
void DropLock(void* section) { game::g_importDeleteCriticalSection.get()(section); }
std::uint32_t EnterLock(void* section) { return game::g_importEnterCriticalSection.get()(section); }
std::uint32_t LeaveLock(void* section) { return game::g_importLeaveCriticalSection.get()(section); }

}  // namespace s3re
