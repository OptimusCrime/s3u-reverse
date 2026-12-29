// WinMain (0x0045a120)
//
// Called by the C runtime startup code at the entry point (0x00621bc6) as
// WinMain(GetModuleHandleA(NULL), NULL, <command line>, <show command>); the
// return value is passed to exit(). stdcall, ret 10h.
//
// What it does (s5; a passthrough before):
//   - GetSystemTime; from the year 2038 on: MessageBoxA(NULL, "The Settlers
//     III cannot be started after the year 2038 for technical reasons.",
//     "The Settlers III", MB_OK) and exit(-1).
//   - setlocale(LC_ALL, ".ACP") (the CRT's, 0x620001).
//   - The application object, a CConsoleThread, lives in WinMain's frame
//     (0x10c bytes at entry ESP - 0x10c, under the SYSTEMTIME at entry ESP
//     - 0x11c): CConsoleThread::CConsoleThread(instance, cmdLine, showCmd,
//     mostDerived 1) 0x4043d0, then Win32::CThread::Execute through the
//     virtual base 0x60f000 on its +0x10 part (the thread runs in WinMain's
//     own thread: OnStart, Main, OnExit), whose result is WinMain's.
//   - No destructor call for the whole object: the destructors of its
//     parts, inline, in this order: ~CWin32Waitable 0x60bfe0 on +0xc4,
//     +0x7c and +0x68 (the mutex and the two events), ~CGameAppDraw
//     0x5b59d0 on +0x4c, the virtual bases ~CObject 0x610330 on +0x104 (the
//     CMessageQueue) and ~CThread 0x60dff0 on +0xdc. No EH frame.
//
// Why ours is written in assembly: CConsoleThread's constructor reads 200
// bytes of leftover stack below its own frame as the game folder
// (console_thread_construct.cpp; in practice they start with a zero, so
// the folder is empty). What lies there was written by the calls WinMain
// made before (GetSystemTime, setlocale), so our WinMain keeps the
// original's frame and the stack pointer of every call exactly; a C++
// function's frame would move them. The in-process test compares the
// callees' ECX and stack pointers and those leftover bytes.
//
// The hook stays installed in every mode (S3RE_HOOK_ALWAYS): in test mode
// (s3re_launcher --test) the game is not started and the test suite runs
// instead (the number of failed tests becomes the exit code); in original
// mode the original WinMain runs.

#include "common/word_size.h"
#include "game/call.h"
#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "log.h"
#include "system/clock.h"
#include "system/windowing.h"

#include <clocale>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <cstring>
#include <vector>

namespace s3re::host {
// Our replacement called here (S3RE_CALL, game/call.h).
void __cdecl HostExit(int code);  // ../host/game_start.cpp
}  // namespace s3re::host
namespace s3re::msvc6 {
const char* __cdecl HostCrt_Setlocale(std::int32_t category, const char* locale);  // msvc6/host_crt_locale.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Purpose: The program's main function: refuses to run from the year 2038
// on, sets the C locale to the ANSI code page, then builds the application
// object and runs it until the game is left; returns its exit code.
// Frame (as the original's): [esp] SYSTEMTIME, [esp+0x10] the
// CConsoleThread; after `push esi` everything is 4 further away.
// In 64 bits (no leftover stack to keep in place) it is the C++ this was
// compiled from; leaving the block destroys the application's parts in the
// order given above.
int __stdcall S3_WinMain(void* instance, void* /*previous*/, char* commandLine, int showCommand) {
    constexpr std::uint16_t kLastYearPlusOne = 2038;
    CalendarTime now;
    UniversalTime(&now);
    if (now.year >= kLastYearPlusOne) {
        AskUser(nullptr, texts::kYear2038Refusal.c_str(), texts::kTheSettlers3.c_str(), kBoxOk);
        s3re::host::HostExit(-1);
    }
    constexpr std::int32_t kAllCategories = 0;  // the game's C runtime's LC_ALL (another number on other systems)
    msvc6::HostCrt_Setlocale(kAllCategories, texts::kLocaleAnsiCodePage.c_str());
    CConsoleThread application(instance, commandLine, static_cast<std::uint32_t>(showCommand));
    return static_cast<int>(application.Execute());
}

namespace {

using WinMainFn = int(__stdcall*)(void*, void*, char*, int);

int __stdcall Hooked_WinMain(void* instance, void* previous, char* commandLine, int showCommand);

S3RE_HOOK_ALWAYS(0x0045a120, WinMain, WinMainFn, Original_WinMain, Hooked_WinMain);

int __stdcall Hooked_WinMain(void* instance, void* previous, char* commandLine, int showCommand) {
    S3RE_LOG("WinMain(instance=%p, previous=%p, commandLine=\"%s\", showCommand=%d)", instance, previous,
             commandLine != nullptr ? commandLine : "(null)", showCommand);

    const int result = hooks::OriginalMode() ? Original_WinMain(instance, previous, commandLine, showCommand)
                                             : S3_WinMain(instance, previous, commandLine, showCommand);
    S3RE_LOG("WinMain returned %d", result);
    return result;
}

}  // namespace

}  // namespace s3re::game
