#include "system/threads.h"

#include <windows.h>

namespace s3re {

void PauseThread(std::uint32_t milliseconds) { Sleep(milliseconds); }

bool RaiseSemaphore(void* semaphore) { return ReleaseSemaphore(semaphore, 1, nullptr) != 0; }

}  // namespace s3re
