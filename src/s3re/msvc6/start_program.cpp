#include "msvc6/start_program.h"

#include "msvc6/system_c.h"
#include "system/c_library.h"

namespace s3re::msvc6 {
namespace {

bool Start(const char* path, std::vector<const char*>& arguments) {
    constexpr int kDontWait = 1;
    if (*path == '\0') {
        return false;
    }
    arguments.push_back(nullptr);
    int error = 0;
    return system_c::Spawn(kDontWait, path, arguments.data(), &error) != -1;
}

}  // namespace

void StartProgram(const char* path, std::vector<const char*> arguments) { Start(path, arguments); }

void ReplaceProgram(const char* path, std::vector<const char*> arguments) {
    if (Start(path, arguments)) {
        EndProgram(0);  // (nothing is destroyed)
    }
}

}  // namespace s3re::msvc6
