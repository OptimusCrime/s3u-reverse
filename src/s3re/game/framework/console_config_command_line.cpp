// GameConfig::ParseCommandLine (0x00410da0, was App_sub_410da0)
// (Dirk\ConsoleInit.cpp; r20-part1).
//
// (const string& line) thiscall ret 4 on the configuration (g_config; called
// once by CConsoleThread::OnStart 0x40b6d2 with the command line). Searches
// the line (find(s, 0, strlen(s)) 0x409b40) for these switches, anywhere in
// the line:
//   -messe    +0x8c = 640, +0x90 = 480, +0x58 = 1 (trade-fair mode, probably)
//   -mouse    +0x59 = 1 (the GDI mouse, registry "GDIMouse")
//   -blit     +0x5a = 1
//   -noalpha  +0x5a, +0x5b and +0x5d = 1
//   -map X    the start map name into +0x15c, then DebugLog "CFG: StartupMap %s"
//   -version X  writes a version file named X (an ofstream: "Siedler3 Version
//             Infos:", "Version: <v / 100>.<v % 100>", "Build: <hex>:<hex>"
//             from g_buildInfo) and calls exit(0); DebugLog "CFG:
//             VersionFilename %s" after it (reached only when no name was
//             found, exit does not return).
// An argument X starts after the switch: in double quotes (up to the next
// quote; no closing quote: nothing is taken), or after any spaces up to and
// including the next space (or to the end of the line). It is cut out with
// string(line, pos, n) 0x4078a0 and copied with assign(x, 0, npos) 0x401d60;
// the temporary is erased (0x407b10) and freed (_Tidy(true) 0x402170). The
// file name's local string is destroyed inline at the end (_Split, erase(0,
// npos), _Tidy(true)); EAX is _Tidy's (OnStart ignores it).
// The allocator bytes of the two local strings are an uninitialized stack
// byte in the original (0 in ours); they never leave the function.

#include "game/framework/old_stream.h"
#include "game/debug_log.h"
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
#include <string>
#include <type_traits>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
Ostream* __fastcall Host_Ostream_PutText(Ostream* self, void*, const char* text);   // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutInt(Ostream* self, void*, std::int32_t value);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutChar(Ostream* self, void*, std::uint32_t c);    // ../msvc6/host_crt_iostream.cpp
Ofstream* __fastcall Host_Ofstream_Ctor(Ofstream* self, void*,
                                       std::int32_t mostDerived);  // ../msvc6/host_crt_iostream.cpp
void __fastcall Host_Ofstream_Open(Ofstream* self, void*, const char* name, std::int32_t mode,
                                   std::int32_t prot);  // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/game_start.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

using msvc6::String;

// The old iostream library (MSVCIRT, statically linked; platform).
constexpr std::uintptr_t kOfstreamConstruct = 0x0061ccc8;  // ofstream::ofstream() (+ vbase flag)
constexpr std::uintptr_t kOfstreamOpen = 0x0061cdba;       // ofstream::open(name, mode, prot)
constexpr std::uintptr_t kStreamPutInt = 0x0061cc17;       // ostream::operator<<(int)
constexpr std::uintptr_t kExit = 0x0061f097;               // exit (CRT)

constexpr std::uint32_t kNotFound = 0xffffffffu;
constexpr std::uint32_t kModeOut = 2;     // ios::out
constexpr std::uint32_t kIosDec = 0x10;   // ios::dec
constexpr std::uint32_t kIosHex = 0x40;   // ios::hex
constexpr std::uint32_t kMesseWidth = 640;
constexpr std::uint32_t kMesseHeight = 480;
constexpr std::uint32_t kMapOptionLength = 5;      // "-map "
constexpr std::uint32_t kVersionOptionLength = 9;  // "-version "
constexpr std::uint8_t kAllocator = 0;             // uninitialized stack byte in the original
const std::uint8_t kAllocatorByte = kAllocator;

using msvc6::old_ios::Ios;
using msvc6::old_ios::Ostream;

std::uint32_t Find(const String* line, const GameText& text, std::uint32_t from) {
    const char* s = text.c_str();
    return line->Find(s, from, msvc6::detail::Length(s));
}
char CharAt(const String* line, std::uint32_t pos) {
    return *line->IndexConst(pos);
}

// 0x410f4b..0x41109e (-map) and 0x4110fb..0x41124b (-version): the switch's
// argument into `target`; false if there is none.
bool TakeArgument(const String* line, const GameText& option, std::uint32_t optionLength, String* target) {
    std::uint32_t begin = Find(line, option, 0) + optionLength;
    std::uint32_t last;
    if (CharAt(line, begin) == '"') {
        ++begin;
        const std::uint32_t quote = Find(line, texts::kDoubleQuote, begin);
        if (quote == kNotFound) {
            return false;
        }
        last = quote - 1;
    } else {
        while (begin < line->len && CharAt(line, begin) == ' ') {
            ++begin;
        }
        const std::uint32_t space = Find(line, texts::kSpace, begin);
        last = space != kNotFound ? space : line->len;  // the space itself is taken
    }
    if (last == kNotFound) {
        return false;
    }
    String argument;
    argument.FromSubstr(line, begin, last - begin + 1,
             &kAllocatorByte);
    target->AssignSubstr(&argument, 0u, msvc6::detail::Npos());
    argument.Erase(0u, msvc6::detail::Npos());
    argument.Tidy(1u);
    return true;
}

Ostream* PutText(Ostream* stream, const GameText& text) { return msvc6::old_ios::PutText(stream, text.c_str()); }
Ostream* PutInt(Ostream* stream, std::int32_t value) {
    return S3RE_CALL(kStreamPutInt, msvc6::old_ios::Host_Ostream_PutInt)(stream, nullptr, value);
}

// The inlined "<< hex": setf(ios::hex, ios::basefield) under the lock.
void SetHex(Ostream* stream) {
    Ios* ios = stream;
    const std::uint32_t basefield = static_cast<std::uint32_t>(g_iosBasefield.get());
    S3RE_CALL(0x00411490, msvc6::Ios_Lock)(ios);
    ios->flags = (ios->flags & ~basefield) | (basefield & kIosHex);
    S3RE_CALL(0x004114b0, msvc6::Ios_Unlock)(ios);
}

// 0x411250..0x4113e0: the version file, then exit(0).
void WriteVersionFile(const String* fileName) {
    msvc6::ObjectBytes<msvc6::old_ios::Ofstream> object;  // (exit doesn't destroy it)
    msvc6::old_ios::Ofstream* const file = object.get();
    S3RE_CALL(kOfstreamConstruct, msvc6::old_ios::Host_Ofstream_Ctor)(file, nullptr, 1u);
    S3RE_CALL(kOfstreamOpen, msvc6::old_ios::Host_Ofstream_Open)(file, nullptr, msvc6::detail::CStr(fileName), kModeOut, g_filebufOpenprot.get());
    EndLine(PutText(file, texts::kVersionInfosTitle));

    const std::int32_t version = g_versionNumber;
    Ostream* stream = PutText(file, texts::kVersionLabel);
    stream = PutInt(stream, version / 100);
    stream = PutText(stream, texts::kFullStop);
    EndLine(PutInt(stream, version % 100));

    stream = PutText(file, texts::kBuildLabel);
    SetHex(stream);
    stream = PutText(PutInt(stream, static_cast<std::int32_t>(g_buildInfo[0])), texts::kColon);
    SetHex(stream);
    stream = PutInt(stream, static_cast<std::int32_t>(g_buildInfo[1]));
    S3RE_CALL(0x004114d0, msvc6::Ios_Setf)(stream, nullptr, kIosDec, g_iosBasefield.get());
    EndLine(stream);
    S3RE_CALL(kExit, host::HostExit)(0);
}

}  // namespace

// Purpose: Reads the command-line switches that change the configuration:
// -messe, -mouse, -blit, -noalpha, -map <start map>, and -version <file>
// (writes the version and build numbers to the file and quits).
void __fastcall GameConfig_ParseCommandLine(GameConfig* self, void*, const String* line) {
    String fileName;
    fileName.allocator = kAllocator;
    fileName.Tidy(0u);
    if (Find(line, texts::kOptionMesse, 0) != kNotFound) {
        self->window_width = kMesseWidth;   // +0x8c
        self->window_height = kMesseHeight;  // +0x90
        self->bytes58[0] = 1;
    }
    if (Find(line, texts::kOptionMouse, 0) != kNotFound) {
        self->bytes58[1] = 1;
    }
    if (Find(line, texts::kOptionBlit, 0) != kNotFound) {
        self->bytes58[2] = 1;
    }
    if (Find(line, texts::kOptionNoAlpha, 0) != kNotFound) {
        self->bytes58[2] = 1;
        self->bytes58[3] = 1;
        self->bytes58[5] = 1;
    }
    if (Find(line, texts::kOptionMap, 0) != kNotFound) {
        TakeArgument(line, texts::kOptionMap, kMapOptionLength, &self->start_map);
        GameDebugLog(texts::kCfgStartupMap, msvc6::detail::CStr(&self->start_map));
    }
    if (Find(line, texts::kOptionVersion, 0) != kNotFound) {
        if (TakeArgument(line, texts::kOptionVersion, kVersionOptionLength, &fileName)) {
            WriteVersionFile(&fileName);
        }
        GameDebugLog(texts::kCfgVersionFilename, msvc6::detail::CStr(&fileName));
    }
    msvc6::detail::Erase(&fileName, 0, msvc6::detail::Npos());
    fileName.Tidy(1u);
}

using ParseFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, const String* line);
S3RE_HOOK(0x00410da0, GameConfig_ParseCommandLine, decltype(&GameConfig_ParseCommandLine), Original_GameConfig_ParseCommandLine,
          GameConfig_ParseCommandLine);

}  // namespace s3re::game
