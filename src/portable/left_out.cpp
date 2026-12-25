// What the portable program leaves out of the game's surroundings
// (docs/portable_plan.md): the answers of code that only works in Windows, or
// that belongs to the injected build.

#include "system/exceptions.h"
#include "system/texts.h"

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "host/direct_play.h"
#include "host/display.h"
#include "host/host_mode.h"
#include "host/registry_view.h"
#include "hooks.h"
#include "log.h"
#include "msvc6/catch_match.h"
#include "pristine_code.h"
#include "tooling/ftp_redirect.h"
#include "tooling/lan_start.h"
#include "tooling/windowed.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>

// The host's own registry and image.
namespace s3re::host {
void InstallRegistryView() {}  // (system/registry.cpp is one of our own)
bool Active() { return true; }
// An address of S3.EXE's code is a function we have none for.
bool Provided(std::uintptr_t address) {
    constexpr std::uintptr_t kCodeStart = 0x00401000;  // raw-ok: the bounds of .text, not a function
    constexpr std::uintptr_t kCodeEnd = 0x00655000;    // raw-ok: the same
    return address < kCodeStart || address >= kCodeEnd;
}
}  // namespace s3re::host

namespace s3re::crash {
void LogAllThreadStacks(const char*) {}
}  // namespace s3re::crash

// Hooks: our functions are called directly.
namespace s3re::hooks {
bool OriginalMode() { return false; }
}  // namespace s3re::hooks

// S3.EXE's code is there to be read (the game adds it up at its start).
namespace s3re::pristine {
bool StoredChecksum(const void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint64_t*) { return false; }
const void* CodeView(const void* live, std::size_t) { return live; }
}  // namespace s3re::pristine

// Scripts and pictures of checks with a window.
namespace s3re::tooling {
void FocusLossIfDue() {}
void PatchDirectDraw(void*) {}  // (--windowed: S3RE_WINDOWED here)
}  // namespace s3re::tooling

namespace s3re::game {
// The game's debug texts (into the log with S3RE_PORTABLE_TRACE=1), and the empty
// functions the linker had folded with them.
void __cdecl Hooked_DebugLog(const char* format, ...) {
    if (!portable::Tracing() || format == nullptr) {
        return;
    }
    char text[1024];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    S3RE_LOG("game: %s", text);
}
void __fastcall EmptyDestructor(const void*, void*) {}
void __cdecl EmptyCleanup(const void*, const void*) {}
S3RE_EXPORT_CODE(0x00428720, &Hooked_DebugLog);
}  // namespace s3re::game

// The redirection of the world's debug dumps (tooling/ftp_redirect.cpp): none.
namespace s3re::tooling {
bool RedirectsDumps() { return false; }
std::string RedirectedDump(const std::string& name) { return name; }
}  // namespace s3re::tooling

// The report of a crash (thirdparty/exception_report.cpp): none is written.
namespace s3re::thirdparty {
int __cdecl Win32_RecordExceptionInfo(const ExceptionPointers*, const char*) { return msvc6::kNotCaught; }
}  // namespace s3re::thirdparty
