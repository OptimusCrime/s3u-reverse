// What our C runtime takes from the system beyond the game's own functions
// (system/c_library.h). Its functions on files, threads, times and the program are next to
// the game's: files.cpp, threads.cpp, clock.cpp, program.cpp.

#include "system/c_library.h"

#include "system/windowing.h"

#include <cstdio>

namespace s3re {

std::vector<std::uint8_t> ReadWholeFile(const std::string& path) {
    std::vector<std::uint8_t> bytes;
    void* const file =
        OpenFileHandle(path.c_str(), kFileReadAccess, kFileShareRead, nullptr, kFileOpenExisting, 0, nullptr);
    if (file == NoFile()) {
        return bytes;
    }
    bytes.resize(SizeOfFile(file, nullptr));
    std::uint32_t read = 0;
    if (ReadFromFile(file, bytes.data(), static_cast<std::uint32_t>(bytes.size()), &read, nullptr) == 0) {
        read = 0;
    }
    bytes.resize(read);
    CloseObject(file);
    return bytes;
}

// (A fault ends the program by itself.)
std::uint32_t RunThreadBody(ThreadBody body, void* argument, void (*)(std::uint32_t code)) { return body(argument); }

int FirstWindowShow() {
    constexpr int kAsStarted = 10;  // SW_SHOWDEFAULT
    return kAsStarted;
}

void WriteToErrorOutput(const char* text) { std::fputs(text, stderr); }

// (The platform's box is in front of the game's window by itself.)
int ShowErrorBox(const char* text, const char* caption, std::uint32_t style) {
    return AskUser(nullptr, text, caption, style);
}

}  // namespace s3re
