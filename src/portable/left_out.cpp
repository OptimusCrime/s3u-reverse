// What the portable program leaves out of the game's surroundings
// (docs/portable_plan.md): the answers of code that only works in Windows, or
// that belongs to the injected build.

#include "objects.h"

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "host/cd_audio.h"
#include "host/direct_play.h"
#include "host/display.h"
#include "host/host_mode.h"
#include "host/registry_view.h"
#include "hooks.h"
#include "log.h"
#include "pristine_code.h"
#include "tooling/input_script.h"
#include "tooling/lan_start.h"
#include "tooling/menu_script.h"
#include "tooling/screen_hash.h"
#include "tooling/windowed.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>

// The host's own DirectDraw and DirectPlay: no window, one player.
namespace s3re::host {
void InstallOwnDisplay() {}
void InstallOwnDirectPlay() {}
void InstallRegistryView() {}  // (windows_registry.cpp is one of our own)
bool Active() { return true; }
// An address of S3.EXE's code is a function we have none for.
bool Provided(std::uintptr_t address) {
    constexpr std::uintptr_t kCodeStart = 0x00401000;  // raw-ok: the bounds of .text, not a function
    constexpr std::uintptr_t kCodeEnd = 0x00655000;    // raw-ok: the same
    return address < kCodeStart || address >= kCodeEnd;
}
}  // namespace s3re::host

// CD music: no drive.
namespace s3re::host_exe {
MCIERROR WINAPI CdAudioLoggedSendCommand(MCIDEVICEID, UINT, DWORD_PTR, DWORD_PTR) {
    return MCIERR_UNSUPPORTED_FUNCTION;
}
}  // namespace s3re::host_exe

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
void InjectScriptedInput(game::CLogicThread*) {}
void FocusLossIfDue() {}
void DriveLanGame(game::menus::CDrawThread*) {}
void KeepMenusStepping(game::menus::CDrawThread*) {}
void DriveMenuScript(game::menus::CDrawThread*) {}
bool HashDirectDrawSurface(void*, ScreenHash*, const char*) { return false; }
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

// The report of a crash (thirdparty/exception_report.cpp): none is written.
namespace s3re::thirdparty {
int __cdecl Win32_RecordExceptionInfo(const EXCEPTION_POINTERS*, const char*) { return EXCEPTION_CONTINUE_SEARCH; }
}  // namespace s3re::thirdparty
