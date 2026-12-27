// What the check programs take of system/program.h (they link single files of ours): the
// last error's number, no path of the program (its settings: the current folder), no log.

#include "log.h"
#include "system/c_library.h"
#include "system/program.h"

namespace s3re {

namespace {
thread_local std::uint32_t g_lastError = 0;
}

std::uint32_t LastSystemError() { return g_lastError; }
void SetLastSystemError(std::uint32_t error) { g_lastError = error; }
bool ProgramPath(char* path, std::uint32_t) {
    *path = '\0';
    return false;
}
void log::Write(const char*, ...) {}

}  // namespace s3re
