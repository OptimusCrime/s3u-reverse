#pragma once

// Threads and what they wait for.

#include <cstdint>

namespace s3re {

// Purpose: lets the calling thread sleep.
void PauseThread(std::uint32_t milliseconds) noexcept;

// Purpose: lets one thread that waits for the semaphore go on; false if the system refuses.
bool RaiseSemaphore(void* semaphore) noexcept;

}  // namespace s3re
