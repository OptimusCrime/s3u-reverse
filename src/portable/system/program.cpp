// The program itself, errors and what the user has (system/program.h, and the program's
// part of system/c_library.h). Libraries and components: libraries.cpp.

#include "system/program.h"

#include "help_pages.h"
#include "platform/platform.h"
#include "system/c_library.h"
#include "system/memory.h"
#include "system/numbers.h"
#include "system/start.h"
#include "system/texts.h"
#include "system/version.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>

// The memory check on Linux tells what was lost (tools/simulate.py --leaks); it can't at our kind of end by itself.
#if defined(S3RE_REPORT_LEAKS)
#include <sanitizer/lsan_interface.h>
#endif
// tools/coverage.py: how often each line ran, which clang's runtime would write only at an ordinary end.
#if defined(S3RE_REPORT_COVERAGE)
extern "C" int __llvm_profile_write_file();
#endif

namespace s3re {
namespace portable {
namespace {

thread_local std::uint32_t t_error = 0;
void (*g_exitHandler)() = nullptr;
bool g_documentsStayClosed = false;

std::string& CommandLine() {
    static std::string line;
    return line;
}

// What OpenForUser reads of its argument.
struct DocumentToOpen {
    std::uint32_t bytes;
    std::uint32_t mask;
    void* window;
    const char* verb;
    const char* file;
};

}  // namespace

std::uint32_t CopyOut(const std::string& text, char* buffer, std::uint32_t size) {
    if (text.size() >= size) {
        return static_cast<std::uint32_t>(text.size() + 1);
    }
    std::memcpy(buffer, text.c_str(), text.size() + 1);
    return static_cast<std::uint32_t>(text.size());
}

bool Tracing() {
    static const bool value = std::getenv("S3RE_PORTABLE_TRACE") != nullptr;
    return value;
}

void SetExitHandler(void (*handler)()) { g_exitHandler = handler; }
void KeepDocumentsClosed() { g_documentsStayClosed = true; }

void SetCommandLine(int count, char** arguments) {
    std::string& line = CommandLine();
    line.clear();
    for (int k = 0; k < count; ++k) {
        const std::string argument = arguments[k];
        const bool quoted = k == 0 || argument.empty() || argument.find(' ') != std::string::npos;
        line += (k == 0 ? "" : " ") + (quoted ? "\"" + argument + "\"" : argument);
    }
}

}  // namespace portable

using namespace portable;

std::uint32_t LastSystemError() { return t_error; }
void SetLastSystemError(std::uint32_t error) { t_error = error; }
std::uint32_t SetErrorWindows(std::uint32_t) { return 0; }

std::uint32_t ErrorText(std::uint32_t, const void*, std::uint32_t, std::uint32_t, char*, std::uint32_t, void*) {
    SetLastSystemError(kErrorNoErrorText);
    return 0;
}

void* FreeSystemMemory(void* memory) {
    std::free(memory);
    return nullptr;
}

void TellDebugger(const char*) {}

void EndProgram(std::uint32_t code) {
    if (g_exitHandler != nullptr) {
        g_exitHandler();
    }
    std::fflush(nullptr);
#if defined(S3RE_REPORT_LEAKS)
    __lsan_do_recoverable_leak_check();
#endif
#if defined(S3RE_REPORT_COVERAGE)
    __llvm_profile_write_file();
#endif
    std::_Exit(static_cast<int>(code));  // (other threads may still run: nothing is taken apart)
}

void KillProgram(std::uint32_t code) {
    std::fflush(nullptr);
    std::_Exit(static_cast<int>(code));
}

char* ProgramCommandLine() { return CommandLine().data(); }

// Our own program: the log, the settings and the traces are next to it. (Without a command
// line, in the check programs, there is no answer.)
bool ProgramPath(char* path, std::uint32_t bytes) {
    static const std::string program = [] {
        const std::string line = CommandLine();
        return line.empty()
                   ? std::string()
                   : GamePath(std::filesystem::absolute(FileOf(line.substr(1, line.find('"', 1) - 1).c_str())));
    }();
    if (program.empty()) {
        *path = '\0';
        return false;
    }
    return CopyOut(program, path, bytes) != 0;
}

int NameOfUser(char* buffer, std::uint32_t* size) {
    const char* name = std::getenv("USER");
    if (name == nullptr) {
        name = std::getenv("USERNAME");
    }
    const std::string text = name == nullptr ? "Settler" : name;
    const std::uint32_t room = *size;
    *size = static_cast<std::uint32_t>(text.size() + 1);
    if (text.size() >= room) {
        SetLastSystemError(kErrorRoomTooSmall);
        return 0;
    }
    std::memcpy(buffer, text.c_str(), text.size() + 1);
    return 1;
}

// The version the game was made for that has everything it asks for: Windows 2000.
int DescribeSystem(void* info) {
    auto* const version = static_cast<SystemVersion*>(info);
    version->major = 5;
    version->minor = 0;
    version->build = 2195;
    version->platform = 2;
    version->service_pack[0] = '\0';
    return 1;
}

void DescribeComputer(void* info) {
    auto* const computer = static_cast<SystemProperties*>(info);
    *computer = {};
    computer->page_bytes = 4096;
    computer->allocation_bytes = 65536;
    computer->processors = 1;
}

// The manual and the tips: "open" with the page's whole path is all the game asks for.
int OpenForUser(void* info) {
    const auto* const document = static_cast<const DocumentToOpen*>(info);
    if (g_documentsStayClosed || document->file == nullptr ||
        !platform::OpenDocument(HelpPage(FileOf(document->file)).string())) {
        SetLastSystemError(kErrorFileNotFound);
        return 0;
    }
    return 1;
}

std::int32_t NewUniqueNumber(void* guid) {
    std::uint8_t bytes[16];
    std::random_device random;
    for (std::size_t k = 0; k < sizeof(bytes); k += 4) {
        const std::uint32_t value = random();
        std::memcpy(bytes + k, &value, 4);
    }
    bytes[7] = static_cast<std::uint8_t>((bytes[7] & 0x0f) | 0x40);  // version 4: random
    bytes[8] = static_cast<std::uint8_t>((bytes[8] & 0x3f) | 0x80);
    std::memcpy(guid, bytes, sizeof(bytes));
    return 0;
}

std::int32_t TextOfUniqueNumber(const void* uuid, char** text) {
    unsigned char bytes[16];
    std::memcpy(bytes, uuid, sizeof(bytes));
    // The first three parts are numbers, lowest byte first; the rest is written as it is.
    static constexpr int kOrder[] = {3, 2, 1, 0, -1, 5, 4, -1, 7, 6, -1, 8, 9, -1, 10, 11, 12, 13, 14, 15};
    std::string out;
    for (const int k : kOrder) {
        char part[3] = "-";
        if (k >= 0) {
            std::snprintf(part, sizeof(part), "%02x", bytes[k]);
        }
        out += part;
    }
    *text = static_cast<char*>(std::malloc(out.size() + 1));
    std::memcpy(*text, out.c_str(), out.size() + 1);
    return 0;
}

std::int32_t FreeUniqueNumberText(char** text) {
    std::free(*text);
    *text = nullptr;
    return 0;
}

}  // namespace s3re
