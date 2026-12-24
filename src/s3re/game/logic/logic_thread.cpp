// CLogicThread (see "Runtime structure" in CLAUDE.md).
//
// CLogicThread::Step (0x0053db30): one simulation step; vtable slot 9 of the
// thread vtable, called repeatedly by DirectX::CGameThread::Main. thiscall,
// no stack arguments, plain `ret` (EAX is not meaningful to the caller).
//
// The hook provides tooling, so it is S3RE_HOOK_ALWAYS (installed in
// original mode too): the determinism trace, the command recorder (it
// registers the logic thread object) and S3RE_EXIT_AFTER_TICKS
// (`s3re_launcher --exit-after-ticks N`), which shuts the game down once the
// game tick reaches N (when the game was loaded from a savegame with
// `--load-save` or started by `--menu-script`, N ticks after the first tick), and
// --give-up-at (tooling/give_up.cpp), --spell-test (tooling/spell_test.cpp)
// and --save-at (tooling/save_at.cpp). It runs the
// original Step in original mode and ours (CLogicThread_Step_Impl,
// logic_step.cpp, wip/logic-r8) otherwise.

#include "crash_log.h"
#include "game/globals.h"
#include "game/logic/logic_step.h"
#include "game/logic/logic_thread_layout.h"
#include "hooks.h"
#include "log.h"
#include "tooling/give_up.h"
#include "tooling/input_script.h"
#include "tooling/save_at.h"
#include "tooling/spell_test.h"
#include "tooling/trade_test.h"
#include "tooling/tutorial_walk.h"
#include "tooling/replay/command_log.h"
#include "tooling/trace/determinism.h"
#include "tooling/windowed.h"

#include <intrin.h>
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace s3re::game {

namespace {

using StepFn = void(__fastcall*)(CLogicThread* self, void* edx);

}  // namespace

void __fastcall Hooked_CLogicThread_Step(CLogicThread* self, void* edx);

namespace {

S3RE_HOOK_ALWAYS(0x0053db30, CLogicThread_Step, StepFn, Original_CLogicThread_Step,
                 Hooked_CLogicThread_Step);

std::atomic<bool> g_loggedFirstStep{false};

// S3RE_EXIT_AFTER_TICKS, or 0 if unset.
unsigned long ExitAfterTicks() {
    static const unsigned long value = [] {
        char text[32] = {};
        const DWORD length = GetEnvironmentVariableA("S3RE_EXIT_AFTER_TICKS", text, sizeof(text));
        return (length > 0 && length < sizeof(text)) ? std::strtoul(text, nullptr, 10) : 0UL;
    }();
    return value;
}

bool g_exitRequested = false;  // only touched by the logic thread

// The tick --exit-after-ticks counts from: 0 for a new game, the first tick
// seen for a game loaded from a savegame (S3RE_LOAD_SAVE) or started by a
// menu script (S3RE_MENU_SCRIPT; e.g. a savegame loaded through the
// load-game dialog).
std::uint32_t ExitTickBase(std::uint32_t tick) {
    static const std::uint32_t base = GetEnvironmentVariableA("S3RE_LOAD_SAVE", nullptr, 0) > 0 ||
                                              GetEnvironmentVariableA("S3RE_MENU_SCRIPT", nullptr, 0) > 0
                                          ? tick
                                          : 0;
    return base;
}

BOOL CALLBACK CloseProcessWindow(HWND window, LPARAM) {
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (pid == GetCurrentProcessId()) {
        PostMessageA(window, WM_CLOSE, 0, 0);
    }
    return TRUE;
}

DWORD WINAPI ShutdownWatchdog(LPVOID) {
    Sleep(15000);
    S3RE_LOG("clean shutdown did not finish within 15 s; terminating");
    crash::LogAllThreadStacks("hang");
    TerminateProcess(GetCurrentProcess(), 0);
    return 0;
}

// Ask the game to quit the normal way (WM_CLOSE to its windows), so its
// threads run their OnExit handlers and finish their files (e.g. the
// `-record` event file). A watchdog kills the process if that hangs.
void RequestShutdown() {
    EnumWindows(CloseProcessWindow, 0);
    if (HANDLE thread = CreateThread(nullptr, 0, ShutdownWatchdog, nullptr, 0, nullptr)) {
        CloseHandle(thread);
    }
}

// The x87 control word of the logic thread (fnstcw only reads it). The
// floating-point rule (docs/reimplementation_notes.md) assumes 0x27f (53-bit
// precision, round to nearest, all exceptions masked): logged at the first
// step and whenever it changes, in original mode too. The 64-bit build
// calculates with SSE2, always at 53 bits: there it is MXCSR's control bits
// (0x1f80: round to nearest, all exceptions masked).
#ifdef _WIN64
#define S3RE_CONTROL_WORD "SSE"
std::uint16_t X87ControlWord() {
    constexpr unsigned kStatusFlags = 0x3f;  // (set by calculations)
    return static_cast<std::uint16_t>(_mm_getcsr() & ~kStatusFlags);
}
#else
#define S3RE_CONTROL_WORD "x87"
std::uint16_t X87ControlWord() {
    std::uint16_t control = 0;
    __asm fnstcw control
    return control;
}
#endif

std::uint16_t g_loggedControlWord = 0;  // only touched by the logic thread

void LogX87ControlWord(bool first) {
    const std::uint16_t word = X87ControlWord();
    if (first || word != g_loggedControlWord) {
        S3RE_LOG(S3RE_CONTROL_WORD " control word of the logic thread at tick %lu: 0x%04x", static_cast<unsigned long>(g_gameTick),
                 static_cast<unsigned>(word));
        g_loggedControlWord = word;
    }
}

}  // namespace

// (the hooked function adds the tooling around the step, CLogicThread_Step_Impl)
std::uint32_t CLogicThread::Step() {
    S3RE_CALL_TOOLED(0x0053db30, Hooked_CLogicThread_Step, StepFn)(this, nullptr);
    return 0;
}

void __fastcall Hooked_CLogicThread_Step(CLogicThread* self, void* edx) {
    replay::SetLogicThread(self);
    const bool first = !g_loggedFirstStep.exchange(true);
    if (first) {
        S3RE_LOG("CLogicThread::Step first call (this=%p)", static_cast<void*>(self));
    }
    LogX87ControlWord(first);
    const std::uint32_t base =
        ExitTickBase(g_gameTick);
    tooling::InjectScriptedInput(self);  // --input-script: before the step, which handles it
    if (hooks::OriginalMode()) {
        Original_CLogicThread_Step(self, edx);
    } else {
        CLogicThread_Step_Impl(self, edx);
    }
    // The tooling first, then the trace: a tooling step that changes the
    // world (the spell test's priests and catapults draw random numbers)
    // belongs to this step's trace row. With the trace first, its changes
    // showed up in an extra row for the same tick whenever the next step
    // did not advance the tick (it depends on timing), and not otherwise.
    tooling::GiveUpIfDue(self);
    tooling::SpellTestIfDue(self);
    tooling::TutorialWalkIfDue(self);
    tooling::TradeTestIfDue(self);
    tooling::FocusLossIfDue();
    tooling::SaveIfDue(self);
    trace::OnLogicStep(self);

    const unsigned long exitAfter = ExitAfterTicks();
    const std::uint32_t tick = g_gameTick;
    if (exitAfter != 0 && !g_exitRequested && tick - base >= exitAfter) {
        g_exitRequested = true;
        S3RE_LOG("tick %lu reached (%lu ticks after %lu); ending the game (--exit-after-ticks)",
                 static_cast<unsigned long>(tick), exitAfter, static_cast<unsigned long>(base));
        trace::CloseDeterminismTrace();
        replay::CloseCommandLog();
        RequestShutdown();
    }
}

}  // namespace s3re::game
