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

#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "msvc6/host_crt_iostream.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::uint32_t __fastcall String_Find(const String* self, void*, const char* s, std::uint32_t pos,
                                     std::uint32_t n);  // ../msvc6/string_search.cpp
}  // namespace s3re::msvc6

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
Ostream* __fastcall Host_Ostream_PutText(Ostream* self, void*, const char* text);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutChar(Ostream* self, void*, std::uint32_t c);   // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/host_mode.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void* __fastcall ostream_ApplyManipulator(
    void* self, void*, void(__cdecl* manipulator)(void* stream));  // framework/console_thread_small.cpp
std::uint32_t __fastcall GameConfig_SetDword2C(GameConfig* self, void*,
                                               std::uint32_t value);  // framework/game_config_fields.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kFindText = 0x00409b40;        // find(s, pos, n) (ours)
constexpr std::uintptr_t kSetDword2C = 0x004120c0;      // GameConfig::SetDword2C (ours)
constexpr std::uintptr_t kStreamPutText = 0x0061c6b2;   // ostream::operator<<(const char*) (MSVCIRT)
constexpr std::uintptr_t kStreamPut = 0x0061c4f0;       // ostream::put(char) (MSVCIRT)
constexpr std::uintptr_t kApplyManipulator = 0x004063f0;  // ostream_ApplyManipulator (ours)
S3RE_CODE_CONSTANT std::uintptr_t kFlushManipulator = S3RE_CODE(0x00406410, ostream_Flush);  // flush(ostream&)
constexpr std::uintptr_t kExit = 0x0061f097;            // exit (CRT)
constexpr std::uintptr_t kConstructEmpty = 0x00407880;  // string(alloc) (ours)
constexpr std::uintptr_t kConstructText = 0x00407a50;   // string(const char*, alloc) (ours)
constexpr std::uintptr_t kConstructSubstr = 0x004078a0; // string(x, pos, n, alloc) (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // assign(x, pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;            // _Tidy(built) (ours)
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kNotFound = 0xffffffffu;
constexpr std::uint32_t kNewline = '\n';
constexpr std::uint32_t kDetachAlways = 2;  // GameConfig +0x2c: copy files to the swap file always
constexpr std::uint32_t kDetachNever = 1;   //   never
constexpr std::uint8_t kAllocator = 0;      // uninitialized stack bytes in the original
const std::uint8_t kAllocatorByte = kAllocator;

#pragma pack(push, 1)
struct ConsoleThreadFields {
    std::uint8_t unk000[0x14];
    const char* commandLine;  // 0x14
    std::uint8_t unk018[0x2c];
    std::uint32_t demo;       // 0x44 set by -demo
};
#pragma pack(pop)
static_assert(offsetof(ConsoleThreadFields, commandLine) == 0x14);
static_assert(offsetof(ConsoleThreadFields, demo) == 0x44);

template <typename R, typename Target, typename... Args>
R CallThis(Target address, const void* self, Args... args) {
    using Fn = R(__fastcall*)(const void*, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

bool Has(const String* line, const char* option) {
    return CallThis<std::uint32_t>(S3RE_CALL(kFindText, msvc6::String_Find), line, option, 0u,
                                   msvc6::detail::Length(option)) != kNotFound;
}

void PrintHelp() {
    static const GameText* const kLines[] = {&texts::kHelpTitle,   &texts::kHelpHelp,     &texts::kHelpNoPatch,
                                             &texts::kHelpDetach,  &texts::kHelpNoDetach, &texts::kHelpVersion,
                                             &texts::kHelpDemo,    &texts::kHelpPlay,     &texts::kHelpRecord,
                                             &texts::kHelpNetMon,  &texts::kHelpDebug,    &texts::kHelpCdAudio};
    const void* cout = &g_cout.get();
    for (const GameText* line : kLines) {
        const auto stream = CallThis<std::uintptr_t>(S3RE_CALL(kStreamPutText, msvc6::old_ios::Host_Ostream_PutText),
                                                     cout, line->c_str());
        const auto afterNewline = CallThis<std::uintptr_t>(S3RE_CALL(kStreamPut, msvc6::old_ios::Host_Ostream_PutChar),
                                                           reinterpret_cast<const void*>(stream), kNewline);
        CallThis<std::uintptr_t>(S3RE_CALL(kApplyManipulator, ostream_ApplyManipulator),
                                 reinterpret_cast<const void*>(afterNewline), kFlushManipulator);
    }
    S3RE_CALL(kExit, host::HostExit)(0);
}

}  // namespace

// Purpose: Reads the game's command line switches (-debug, -netmon,
// -record, -play, -demo, -detach, -nodetach, -nopatch; -help prints them
// and quits).
std::uint32_t __fastcall CConsoleThread_ParseCommandLine(std::uintptr_t self, void*) {
    auto* thread = reinterpret_cast<ConsoleThreadFields*>(self);
    const char* commandLine = thread->commandLine;
    String line;
    CallThis<String*>(S3RE_CALL(kConstructEmpty, msvc6::String_Default), &line, &kAllocatorByte);
    if (commandLine != nullptr) {
        String first;
        CallThis<String*>(S3RE_CALL(kConstructText, msvc6::String_FromText), &first, commandLine, &kAllocatorByte);
        String second;
        CallThis<String*>(S3RE_CALL(kConstructSubstr, msvc6::String_FromSubstr), &second,
                          static_cast<const String*>(&first), 0u, kAll, &kAllocatorByte);
        CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &line,
                          static_cast<const String*>(&second), 0u, msvc6::detail::Npos());
        CallThis<void>(S3RE_CALL(kTidy, msvc6::String_Tidy), &second, 1u);
        CallThis<void>(S3RE_CALL(kTidy, msvc6::String_Tidy), &first, 1u);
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
        thread->demo = 1;
    }
    if (Has(&line, texts::kOptionDetach.c_str())) {
        CallThis<std::uint32_t>(S3RE_CALL(kSetDword2C, GameConfig_SetDword2C), &g_config.get(), kDetachAlways);
    }
    if (Has(&line, texts::kOptionNoDetach.c_str())) {
        CallThis<std::uint32_t>(S3RE_CALL(kSetDword2C, GameConfig_SetDword2C), &g_config.get(), kDetachNever);
    }
    if (Has(&line, texts::kOptionNoPatch.c_str())) {
        g_optionNoPatch = 1;
    }
    if (Has(&line, texts::kOptionHelp.c_str())) {
        PrintHelp();
    }
    msvc6::detail::Erase(&line, 0, msvc6::detail::Npos());
    return CallThis<std::uint32_t>(S3RE_CALL(kTidy, msvc6::String_Tidy), &line, 1u);
}

using ParseFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
S3RE_HOOK(0x00405e50, CConsoleThread_ParseCommandLine, ParseFn, Original_CConsoleThread_ParseCommandLine,
          CConsoleThread_ParseCommandLine);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the thread in the scene with a command line of
// random options (and near misses, junk, or none) but -help: exit does not
// return (the original leaves its argument on the stack), so the help path
// is the emulator spec's (exit ends the run there); SetDword2C and the
// stream calls are recording stubs; the globals zeroed before each run and
// compared after it. Compared: EAX, the scene, the heap, the call log, the globals.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kLine = 0x400;

struct Flags {
    std::uint32_t debug;
    std::uint8_t netmon, record, play, demo, nopatch;
    bool operator==(const Flags& o) const {
        return debug == o.debug && netmon == o.netmon && record == o.record && play == o.play && demo == o.demo &&
               nopatch == o.nopatch;
    }
};
Flags g_saved;
Flags g_after;

void ZeroFlags() {
    g_debugSwitch = 0;
    g_optionNetMon = 0;
    g_optionRecord = 0;
    g_optionPlay = 0;
    g_optionDemo = 0;
    g_optionNoPatch = 0;
}
Flags ReadFlags() {
    return {g_debugSwitch.get(), g_optionNetMon.get(), g_optionRecord.get(), g_optionPlay.get(), g_optionDemo.get(),
            g_optionNoPatch.get()};
}
void WriteFlags(const Flags& f) {
    g_debugSwitch = f.debug;
    g_optionNetMon = f.netmon;
    g_optionRecord = f.record;
    g_optionPlay = f.play;
    g_optionDemo = f.demo;
    g_optionNoPatch = f.nopatch;
}

std::uint32_t __fastcall SetStub(const void* config, void*, std::uint32_t value) {
    scene::Log({static_cast<std::uint32_t>(kSetDword2C), config == &g_config.get() ? 1u : 0u, value});
    return 0x2c00u ^ value;
}
std::uint32_t __fastcall PutTextStub(const void* stream, void*, const char* text) {
    scene::Log({static_cast<std::uint32_t>(kStreamPutText), stream == &g_cout.get() ? 1u : 0u,
                static_cast<std::uint32_t>(std::strlen(text)), static_cast<std::uint8_t>(text[2])});
    return 0xc0170000u;
}
std::uint32_t __fastcall PutStub(const void* stream, void*, std::uint32_t c) {
    scene::Log({static_cast<std::uint32_t>(kStreamPut), scene::Address(stream), c});
    return 0xc0180000u;
}
std::uint32_t __fastcall ManipulatorStub(const void* stream, void*, std::uint32_t manipulator) {
    scene::Log({static_cast<std::uint32_t>(kApplyManipulator), scene::Address(stream), manipulator});
    return scene::Address(stream);
}
void __cdecl ExitStub(int code) { scene::Log({static_cast<std::uint32_t>(kExit), static_cast<std::uint32_t>(code)}); }

void PutLine(test::Rng& r, std::uint8_t* s) {
    static const char* const kWords[] = {"-debug", "-netmon", "-record", "-play",  "-player", "-demo",  "-detach",
                                         "-nodetach", "-nopatch", "-hel",  "-deb",  "-x",      "map.map", "-version"};
    std::size_t at = kLine;
    const std::uint32_t words = r.Below(6);
    for (std::uint32_t w = 0; w < words; ++w) {
        const char* word = kWords[r.Below(14)];
        const std::size_t n = std::strlen(word);
        std::memcpy(s + at, word, n);
        at += n;
        s[at++] = ' ';
    }
    s[at] = 0;
}

void Compare(test::Context& ctx, ParseFn ours, int cases) {
    test::ScopedJump j1(kSetDword2C, reinterpret_cast<const void*>(&SetStub));
    test::ScopedJump j2(kStreamPutText, reinterpret_cast<const void*>(&PutTextStub));
    test::ScopedJump j3(kStreamPut, reinterpret_cast<const void*>(&PutStub));
    test::ScopedJump j4(kApplyManipulator, reinterpret_cast<const void*>(&ManipulatorStub));
    test::ScopedJump j5(kExit, reinterpret_cast<const void*>(&ExitStub));
    g_saved = ReadFlags();
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        PutLine(fill, s);
        scene::Put32(kThis + 0x14, fill.Chance(1, 8) ? 0 : scene::SceneAt(kLine));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            ZeroFlags();
            const std::uint32_t eax = scene::Norm(Original_CConsoleThread_ParseCommandLine(self, nullptr));
            g_after = ReadFlags();
            return eax;
        });
        const Flags afterOriginal = g_after;
        const scene::Result b = scene::Run(initial, options, [&] {
            ZeroFlags();
            const std::uint32_t eax = scene::Norm(ours(self, nullptr));
            g_after = ReadFlags();
            return eax;
        });
        if (!S3RE_EXPECT(afterOriginal == g_after) ||
            !scene::Same(ctx, a, b, 0xffffffffu, "CConsoleThread_ParseCommandLine", i)) {
            break;
        }
    }
    WriteFlags(g_saved);
}

// Wrong: -nodetach sets 2 as well.
std::uint32_t __fastcall WrongParse(std::uintptr_t self, void* edx) {
    const std::uint32_t eax = CConsoleThread_ParseCommandLine(self, edx);
    const auto* thread = reinterpret_cast<const ConsoleThreadFields*>(self);
    if (thread->commandLine != nullptr && std::strstr(thread->commandLine, "-nodetach") != nullptr) {
        CallThis<std::uint32_t>(kSetDword2C, &g_config.get(), kDetachAlways);
    }
    return eax;
}

}  // namespace

S3RE_TEST(ConsoleCommandLine_MatchOriginal) {
    Compare(ctx, &CConsoleThread_ParseCommandLine, 3000);
}

S3RE_TEST(ConsoleCommandLine_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongParse, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
