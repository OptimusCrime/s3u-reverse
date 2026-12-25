#include "system/threads.h"

#include <windows.h>

namespace s3re {

void PauseThread(std::uint32_t milliseconds) noexcept { Sleep(milliseconds); }

bool RaiseSemaphore(void* semaphore) noexcept { return ReleaseSemaphore(semaphore, 1, nullptr) != 0; }

}  // namespace s3re
