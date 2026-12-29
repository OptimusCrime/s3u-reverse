// The credits screen's debug reports and its timer (code after the
// computer players in S3.EXE, 0x59e6f0..0x59f2a0; the credits' own source
// files Credits\cmy_*.cpp; session 56). The reports go to
// OutputDebugStringA (S3.EXE's import), which a release game shows nowhere.
//
//   0x0059e6f0 Credits::DebugPrint(text) fastcall: OutputDebugStringA(text).
//   0x0059e700 Credits::DebugPrintLine(text) fastcall: the text, then "\n".
//   0x0059e720 Credits::DebugPrint2(a, b) fastcall: DebugPrint(a), (b).
//   0x0059e730 Credits::DebugPrintFileLine(file, line) fastcall: sprintf
//              (0x61f27e) "%s %d" into a 128-byte stack buffer, then
//              DebugPrintLine.
//   0x0059e760 Credits::ReportCaughtUnknown(message, file; line) ret 4:
//              "catched (...?): ", the message, DebugPrintFileLine.
//   0x0059e790 Credits::ReportCaughtException(exception, message; file,
//              line) ret 8: "catched cmy: ", the message, ": ", the empty
//              0x59f200 on the exception (G: its description, compiled
//              out), DebugPrintFileLine.
//   0x0059e7d0 Credits::ReportCreatingException(message, file; line) ret 4:
//              DebugPrint2("creating exception: ", message),
//              DebugPrintFileLine.
// EAX of these is not used by their callers (asm_tools eax-use).
//
// cmy::impuls::Timer (thiscall; 14 bytes: +0 owner, +4 interval, +8 the
// next time, +0xc catch-up flag, +0xd clamp flag):
//   0x0059f210 Timer(owner) ret 4: +0 = owner, both flags 0; EAX = this.
//   0x0059f230 Fire(now) ret 4: owner->vf0(now) (the owner's only virtual),
//              then next += interval; EAX = interval.
//   0x0059f250 Update(now) ret 4: nothing while next > now (signed); with
//              the catch-up flag Fire until next > now, else Fire once and
//              with the clamp flag pull a next still before now up to now.
//              (EAX is not used by its caller.)
//   0x0059f2a0 Restart(now) ret 4: next = now + interval; EAX = next.
//
// Credits::FileHandle (our name; a FILE* holder, round 13):
//   0x0059fdf0 Destroy (the destructor's body) thiscall: fclose (the
//              CRT's, 0x621459) the FILE* at +0 unless it is null; EAX = the null pointer or
//              fclose's result (its only caller, the unwind funclet 0x645603
//              of the credits text loader 0x59fcd0, ignores it). It does not
//              clear the pointer.
//   (0x0059f2b0 cmy::impuls::Now is `jmp [GetTickCount import]`: not hooked,
//   Detours would follow the import thunk into KERNEL32 and hook
//   GetTickCount itself.)

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/credits_debug.h"
#include "game/ui/credits_text.h"
#include "game/globals.h"
#include "hooks.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
struct Msvc6File;
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file);  // msvc6/host_crt_stdio.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// ui/credits_debug.cpp
void __fastcall Credits_DebugPrint(const char* text);
void __fastcall Credits_DebugPrint2(const char* a, const char* b);
void __fastcall Credits_DebugPrintFileLine(const char* file, std::uint32_t line);
void __fastcall Credits_DebugPrintLine(const char* text);

namespace {

constexpr std::uintptr_t kDebugPrint = 0x0059e6f0;
constexpr std::uintptr_t kDebugPrintLine = 0x0059e700;
constexpr std::uintptr_t kDebugPrint2 = 0x0059e720;
constexpr std::uintptr_t kDebugPrintFileLine = 0x0059e730;
constexpr std::uintptr_t kDescribeException = 0x0059f200;  // empty (NoOp)
S3RE_CODE_CONSTANT std::uintptr_t kTimerFire = S3RE_CODE(0x0059f230, cmy_impuls_Timer_Fire);
constexpr std::uintptr_t kFclose = 0x00621459;   // the CRT's fclose
constexpr std::size_t kFileLineBuffer = 128;

using PrintFn = void(__fastcall*)(const char* text);

void Print(const char* text) { S3RE_CALL(kDebugPrint, Credits_DebugPrint)(text); }
void PrintFileLine(const char* file, std::uint32_t line) {
    S3RE_CALL(kDebugPrintFileLine, Credits_DebugPrintFileLine)(file, line);
}

}  // namespace

using ReportFn = void(__fastcall*)(const char* message, const char* file, std::uint32_t line);

void __fastcall Credits_DebugPrint(const char* text);
void __fastcall Credits_DebugPrintLine(const char* text);
void __fastcall Credits_DebugPrint2(const char* a, const char* b);
void __fastcall Credits_DebugPrintFileLine(const char* file, std::uint32_t line);
void __fastcall Credits_ReportCaughtUnknown(const char* message, const char* file, std::uint32_t line);
void __fastcall Credits_ReportCaughtException(void* exception, const char* message, const char* file,
                                              std::uint32_t line);
void __fastcall Credits_ReportCreatingException(const char* message, const char* file, std::uint32_t line);
cmy::Timer* __fastcall cmy_impuls_Timer_Construct(cmy::Timer* self, void* edx, credits::Taktbar* owner);
std::uint32_t __fastcall cmy_impuls_Timer_Fire(cmy::Timer* self, void* edx, std::int32_t now);
void __fastcall cmy_impuls_Timer_Update(cmy::Timer* self, void* edx, std::int32_t now);
void __fastcall cmy_impuls_Timer_Restart(cmy::Timer* self, void* edx, std::int32_t now);
std::uint32_t __fastcall Credits_FileHandle_Destroy(msvc6::Msvc6File** self, void* edx);

S3RE_HOOK(0x0059e6f0, Credits_DebugPrint, decltype(&Credits_DebugPrint), Original_Credits_DebugPrint, Credits_DebugPrint);
S3RE_HOOK(0x0059e700, Credits_DebugPrintLine, decltype(&Credits_DebugPrintLine), Original_Credits_DebugPrintLine, Credits_DebugPrintLine);
using Print2Fn = decltype(&Credits_DebugPrint2);
S3RE_HOOK(0x0059e720, Credits_DebugPrint2, Print2Fn, Original_Credits_DebugPrint2, Credits_DebugPrint2);
using FileLineFn = decltype(&Credits_DebugPrintFileLine);
S3RE_HOOK(0x0059e730, Credits_DebugPrintFileLine, FileLineFn, Original_Credits_DebugPrintFileLine,
          Credits_DebugPrintFileLine);
S3RE_HOOK(0x0059e760, Credits_ReportCaughtUnknown, decltype(&Credits_ReportCaughtUnknown), Original_Credits_ReportCaughtUnknown,
          Credits_ReportCaughtUnknown);
using ReportExceptionFn = decltype(&Credits_ReportCaughtException);
S3RE_HOOK(0x0059e790, Credits_ReportCaughtException, ReportExceptionFn, Original_Credits_ReportCaughtException,
          Credits_ReportCaughtException);
S3RE_HOOK(0x0059e7d0, Credits_ReportCreatingException, decltype(&Credits_ReportCreatingException), Original_Credits_ReportCreatingException,
          Credits_ReportCreatingException);
using TimerConstructFn = decltype(&cmy_impuls_Timer_Construct);
S3RE_HOOK(0x0059f210, cmy_impuls_Timer_Construct, TimerConstructFn, Original_cmy_impuls_Timer_Construct,
          cmy_impuls_Timer_Construct);
using TimerNowFn = decltype(&cmy_impuls_Timer_Fire);
S3RE_HOOK(0x0059f230, cmy_impuls_Timer_Fire, TimerNowFn, Original_cmy_impuls_Timer_Fire, cmy_impuls_Timer_Fire);
S3RE_HOOK(0x0059f250, cmy_impuls_Timer_Update, decltype(&cmy_impuls_Timer_Update), Original_cmy_impuls_Timer_Update, cmy_impuls_Timer_Update);
S3RE_HOOK(0x0059f2a0, cmy_impuls_Timer_Restart, decltype(&cmy_impuls_Timer_Restart), Original_cmy_impuls_Timer_Restart,
          cmy_impuls_Timer_Restart);
using FileHandleFn = decltype(&Credits_FileHandle_Destroy);
S3RE_HOOK(0x0059fdf0, Credits_FileHandle_Destroy, FileHandleFn, Original_Credits_FileHandle_Destroy,
          Credits_FileHandle_Destroy);

// Purpose: The credits code's debug output of a text.
void __fastcall Credits_DebugPrint(const char* text) { TellDebugger(text); }

// Purpose: The credits code's debug output of a text and a line break.
void __fastcall Credits_DebugPrintLine(const char* text) {
    TellDebugger(text);
    TellDebugger(texts::kNewline.c_str());
}

// Purpose: The credits code's debug output of two texts.
void __fastcall Credits_DebugPrint2(const char* a, const char* b) {
    Print(a);
    Print(b);
}

// Purpose: The credits code's debug output of a source file and line.
void __fastcall Credits_DebugPrintFileLine(const char* file, std::uint32_t line) {
    char text[kFileLineBuffer];
    msvc6::Sprintf(
        text, texts::kFileLineFormat.c_str(), file, line);
    S3RE_CALL(kDebugPrintLine, Credits_DebugPrintLine)(text);
}

// Purpose: The credits code's report of an unknown exception it caught.
void __fastcall Credits_ReportCaughtUnknown(const char* message, const char* file, std::uint32_t line) {
    Print(texts::kCaughtUnknown.c_str());
    Print(message);
    PrintFileLine(file, line);
}

// Purpose: The exception's description, which this build compiled empty:
// NoOp (0x59f200) under this type (S3RE_FOLDED, game/call.h).
void __fastcall Credits_DescribeException(const void* /*exception*/) {}
S3RE_FOLDED(0x0059f200, NoOp, Credits_DescribeException);

// Purpose: The credits code's report of one of its own exceptions it caught.
void __fastcall Credits_ReportCaughtException(void* exception, const char* message, const char* file,
                                              std::uint32_t line) {
    Print(texts::kCaughtCmy.c_str());
    Print(message);
    Print(texts::kColonSpace.c_str());
    S3RE_CALL(kDescribeException, Credits_DescribeException)(exception);
    PrintFileLine(file, line);
}

// Purpose: The credits code's report of an exception it is about to throw.
void __fastcall Credits_ReportCreatingException(const char* message, const char* file, std::uint32_t line) {
    S3RE_CALL(kDebugPrint2, Credits_DebugPrint2)(texts::kCreatingException.c_str(), message);
    PrintFileLine(file, line);
}

// Purpose: Constructor of the credits' tick timer.
cmy::Timer* __fastcall cmy_impuls_Timer_Construct(cmy::Timer* self, void* /*edx*/, credits::Taktbar* owner) {
    self->owner = owner;
    self->catch_up = 0;
    self->clamp = 0;
    return self;
}

// Purpose: One tick of the credits' timer: tells its owner and schedules
// the next tick.
std::uint32_t __fastcall cmy_impuls_Timer_Fire(cmy::Timer* self, void* /*edx*/, std::int32_t now) {
    self->owner->Tick(now);
    self->next += self->interval;
    return static_cast<std::uint32_t>(self->interval);
}

// Purpose: Lets the credits' timer tick when its time has come (catching
// up on missed ticks, or skipping them).
void __fastcall cmy_impuls_Timer_Update(cmy::Timer* self, void* /*edx*/, std::int32_t now) {
    if (self->next > now) {
        return;
    }
    const auto fire = S3RE_CALL(kTimerFire, cmy_impuls_Timer_Fire);
    if (self->catch_up != 0) {
        do {
            fire(self, nullptr, now);
        } while (self->next <= now);
        return;
    }
    fire(self, nullptr, now);
    if (self->clamp != 0 && self->next < now) {
        self->next = now;
    }
}

// Purpose: Restarts the credits' timer: the next tick one interval from now.
void __fastcall cmy_impuls_Timer_Restart(cmy::Timer* self, void* /*edx*/, std::int32_t now) {
    self->next = self->interval + now;
}

// Purpose: Closes the credits text loader's file when an exception leaves it
// (the destructor of its local file holder).
std::uint32_t __fastcall Credits_FileHandle_Destroy(msvc6::Msvc6File** self, void* /*edx*/) {
    msvc6::Msvc6File* const file = *self;
    if (file == nullptr) {
        return 0;
    }
    return static_cast<std::uint32_t>(S3RE_CALL(kFclose, msvc6::HostCrt_Fclose)(file));
}

}  // namespace s3re::game
