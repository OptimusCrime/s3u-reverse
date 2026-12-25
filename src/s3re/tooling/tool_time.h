#pragma once

// Time and threads of the checks' tooling, with the C++ library: never through S3.EXE's import
// table, which some of the tooling changes (fast.cpp, fault_inject.cpp).

#include <chrono>
#include <cstdint>
#include <thread>

namespace s3re::tooling {

// Milliseconds that only go up; for differences.
inline std::uint32_t TickClock() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<std::uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
}

inline void PauseThisThread(std::uint32_t milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

// Runs `body` on a thread of its own that nobody waits for.
template <typename Body>
void RunAside(Body body) {
    std::thread(body).detach();
}

}  // namespace s3re::tooling
