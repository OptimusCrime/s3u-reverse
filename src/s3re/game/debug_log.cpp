// The game's debug log (debug_log.h).

#include "game/debug_log.h"

#include "log.h"
#include "registration.h"

#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <unordered_map>

namespace s3re::game {

namespace {

constexpr int kTimesPerMessage = 5;

// Whether a message has been written often enough (some come at every step).
bool WrittenOften(const char* format) {
    static std::mutex lock;
    static std::unordered_map<const char*, int> times;
    const std::lock_guard<std::mutex> guard(lock);
    int& count = times[format];
    if (count >= kTimesPerMessage) {
        return true;
    }
    ++count;
    return false;
}

}  // namespace

// Purpose: The game's debug log: nothing in the original's release build.
void DebugLog(const char* format, ...) {
    if (format == nullptr || WrittenOften(format)) {
        return;
    }
    char text[1024];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    S3RE_LOG("game: %s", text);
}

S3RE_METHOD(0x00428720, DebugLog);

}  // namespace s3re::game
