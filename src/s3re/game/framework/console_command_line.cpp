// CConsoleThread::ParseCommandLine (0x00405e50, was App_sub_405e50)
// (Dirk\Console.cpp; r18-part1).
//
// () thiscall on the console thread (the application): the command line
// (+0x14, a char*; null: empty) is copied into a local string (string(alloc)
// 0x407880; string(const char*, alloc) 0x407a50 and string(x, 0, -1, alloc)
// 0x4078a0 temporaries, assign(x, 0, npos) 0x401d60, both freed with
// _Tidy(true) 0x402170) and searched (find(s, 0, strlen(s)) 0x409b40) for
// each option in turn:
//   -debug    g_debugSwitch = 1
//   -netmon   g_optionNetMon = 1
//   -record   g_optionRecord = 1
//   -play     g_optionPlay = 1
//   -demo     g_optionDemo = 1 and this+0x44 = 1
//   -detach   GameConfig::SetDword2C(2) 0x4120c0 on g_config
//   -nodetach GameConfig::SetDword2C(1)
//   -nopatch  g_optionNoPatch = 1
//   -help     the help text, 12 lines, to cout (ostream::operator<<(const
//             char*) 0x61c6b2, put('\n') 0x61c4f0, then the flush
//             manipulator 0x406410 through ostream_ApplyManipulator
//             0x4063f0), then exit(0) 0x61f097.
// The local is destroyed inline (_Split, erase(0, npos), _Tidy(true)).
// The options are found anywhere in the line ("-play" also matches
// "-player"). EAX: _Tidy's (the caller, OnStart, ignores it).
// The allocator bytes of the locals are uninitialized stack bytes in the
// original (0 in ours); they never leave the function.

#include "game/framework/old_stream.h"
#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "msvc6/host_crt_iostream.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
Ostream* __fastcall Host_Ostream_PutText(Ostream* self, void*, const char* text);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutChar(Ostream* self, void*, std::uint32_t c);   // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/game_start.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

using msvc6::String;

constexpr std::uintptr_t kSetDword2C = 0x004120c0;      // GameConfig::SetDword2C (ours)
constexpr std::uintptr_t kExit = 0x0061f097;            // exit (CRT)
constexpr std::uintptr_t kTidy = 0x00402170;            // _Tidy(built) (ours)
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kNotFound = 0xffffffffu;
constexpr std::uint32_t kDetachAlways = 2;  // GameConfig +0x2c: copy files to the swap file always
constexpr std::uint32_t kDetachNever = 1;   //   never
constexpr std::uint8_t kAllocator = 0;      // uninitialized stack bytes in the original
const std::uint8_t kAllocatorByte = kAllocator;

bool Has(const String* line, const char* option) {
    return line->Find(option, 0u, msvc6::detail::Length(option)) != kNotFound;
}

void PrintHelp() {
    static const GameText* const kLines[] = {&texts::kHelpTitle,   &texts::kHelpHelp,     &texts::kHelpNoPatch,
                                             &texts::kHelpDetach,  &texts::kHelpNoDetach, &texts::kHelpVersion,
                                             &texts::kHelpDemo,    &texts::kHelpPlay,     &texts::kHelpRecord,
                                             &texts::kHelpNetMon,  &texts::kHelpDebug,    &texts::kHelpCdAudio};
    for (const GameText* line : kLines) {
        EndLine(msvc6::old_ios::PutText(&g_cout.get(), line->c_str()));
    }
    S3RE_CALL(kExit, host::HostExit)(0);
}

}  // namespace

// Purpose: Reads the game's command line switches (-debug, -netmon,
// -record, -play, -demo, -detach, -nodetach, -nopatch; -help prints them
// and quits).
void __fastcall CConsoleThread_ParseCommandLine(CConsoleThread* self, void*) {
    auto* thread = self;
    const char* commandLine = thread->commandLine;
    String line;
    line.Default(&kAllocatorByte);
    if (commandLine != nullptr) {
        String first;
        first.FromText(commandLine, &kAllocatorByte);
        String second;
        second.FromSubstr(static_cast<const String*>(&first), 0u, kAll, &kAllocatorByte);
        line.AssignSubstr(static_cast<const String*>(&second), 0u, msvc6::detail::Npos());
        second.Tidy(1u);
        first.Tidy(1u);
    }
    if (Has(&line, texts::kOptionDebug.c_str())) {
        g_debugSwitch = 1;
    }
    if (Has(&line, texts::kOptionNetMon.c_str())) {
        g_optionNetMon = 1;
    }
    if (Has(&line, texts::kOptionRecord.c_str())) {
        g_optionRecord = 1;
    }
    if (Has(&line, texts::kOptionPlay.c_str())) {
        g_optionPlay = 1;
    }
    if (Has(&line, texts::kOptionDemo.c_str())) {
        g_optionDemo = 1;
        thread->game_state = 1;
    }
    if (Has(&line, texts::kOptionDetach.c_str())) {
        g_config.get().SetDword2C(kDetachAlways);
    }
    if (Has(&line, texts::kOptionNoDetach.c_str())) {
        g_config.get().SetDword2C(kDetachNever);
    }
    if (Has(&line, texts::kOptionNoPatch.c_str())) {
        g_optionNoPatch = 1;
    }
    if (Has(&line, texts::kOptionHelp.c_str())) {
        PrintHelp();
    }
    msvc6::detail::Erase(&line, 0, msvc6::detail::Npos());
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&line, nullptr, 1u);
}

using ParseFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
S3RE_HOOK(0x00405e50, CConsoleThread_ParseCommandLine, decltype(&CConsoleThread_ParseCommandLine), Original_CConsoleThread_ParseCommandLine,
          CConsoleThread_ParseCommandLine);

}  // namespace s3re::game
