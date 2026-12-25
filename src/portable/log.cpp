// s3re.log (log.h) with the C++ library, next to the program.

#include "log.h"

#include "system/c_library.h"
#include "system/texts.h"
#include "system/times.h"

#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <string>

namespace s3re::log {
namespace {

std::FILE* g_file = nullptr;
std::mutex g_lock;

}  // namespace

void Open(void*) {
    char program[1040] = {};
    ProgramPath(program, sizeof(program));
    const auto path = portable::FileOf(program).parent_path() / "s3re.log";
    g_file = std::fopen(path.string().c_str(), "w");
}

void Close() {
    std::lock_guard lock(g_lock);
    if (g_file != nullptr) {
        std::fclose(g_file);
        g_file = nullptr;
    }
}

void Write(const char* format, ...) {
    const CalendarTime now = portable::LocalNow();
    std::lock_guard lock(g_lock);
    if (g_file == nullptr) {
        return;
    }
    std::fprintf(g_file, "%02u:%02u:%02u.%03u [%5u] ", now.hour, now.minute, now.second, now.milliseconds,
                 ThisThreadNumber());
    va_list args;
    va_start(args, format);
    std::vfprintf(g_file, format, args);
    va_end(args);
    std::fputc('\n', g_file);
    std::fflush(g_file);
}

}  // namespace s3re::log
