// What the portable program leaves out of the game's surroundings
// (docs/portable_plan.md): the answers of code that only works in Windows.

#include "system/exceptions.h"
#include "system/texts.h"

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "host/direct_play.h"
#include "host/display.h"
#include "host/host_mode.h"
#include "host/registry_view.h"
#include "registration.h"
#include "log.h"
#include "pristine_code.h"
#include "tooling/lan_start.h"
#include "tooling/windowed.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>

namespace s3re::host {
void InstallRegistryView() {}  // (system/registry.cpp is one of our own)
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

// S3.EXE's code is there to be read (the game adds it up at its start).
namespace s3re::pristine {
bool StoredChecksum(const void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint64_t*) { return false; }
const void* CodeView(const void* live, std::size_t) { return live; }
}  // namespace s3re::pristine

namespace s3re {
void TranslateFaults(FaultTranslator) {}
}  // namespace s3re

// Scripts and pictures of checks with a window.
namespace s3re::tooling {
void FocusLossIfDue() {}
void PatchDirectDraw(void*) {}  // (--windowed: S3RE_WINDOWED here)
}  // namespace s3re::tooling

// The report of a crash (thirdparty/exception_report.cpp): none is written.
namespace s3re::thirdparty {
int Win32_RecordExceptionInfo(const ExceptionPointers*, const char*) { return kLookFurther; }
}  // namespace s3re::thirdparty
