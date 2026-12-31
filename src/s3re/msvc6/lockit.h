#pragma once

#include <mutex>

namespace s3re::msvc6 {

// The one lock of the original's standard library: its std::map and std::set take it in most operations, also inside
// each other, because all of them share their end node.
class GameLockit {
public:
    GameLockit() : lock_(Mutex()) {}

private:
    static std::recursive_mutex& Mutex() {
        static std::recursive_mutex mutex;
        return mutex;
    }
    std::lock_guard<std::recursive_mutex> lock_;
};

}  // namespace s3re::msvc6
