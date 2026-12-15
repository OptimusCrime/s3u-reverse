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

#include "game/debug_log.h"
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
#include <string>
#include <type_traits>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::uint32_t __fastcall String_Find(const String* self, void*, const char* s, std::uint32_t pos,
                                     std::uint32_t n);  // ../msvc6/string_search.cpp
}  // namespace s3re::msvc6

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
Ostream* __fastcall Host_Ostream_PutText(Ostream* self, void*, const char* text);   // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutInt(Ostream* self, void*, std::int32_t value);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutChar(Ostream* self, void*, std::uint32_t c);    // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ofstream_Ctor(Ostream* self, void*,
                                       std::int32_t mostDerived);  // ../msvc6/host_crt_iostream.cpp
void __fastcall Host_Ofstream_Open(Ostream* self, void*, const char* name, std::int32_t mode,
                                   std::int32_t prot);  // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/host_mode.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void* __fastcall ostream_ApplyManipulator(
    void* self, void*, void(__cdecl* manipulator)(void* stream));  // framework/console_thread_small.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kFindText = 0x00409b40;         // find(s, pos, n) (ours)
constexpr std::uintptr_t kCharAt = 0x00414370;           // operator[](pos) const (ours)
constexpr std::uintptr_t kConstructSubstr = 0x004078a0;  // string(x, pos, n, alloc) (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;     // assign(x, pos, n) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;            // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;             // _Tidy(built) (ours)
// The old iostream library (MSVCIRT, statically linked; platform).
constexpr std::uintptr_t kOfstreamConstruct = 0x0061ccc8;  // ofstream::ofstream() (+ vbase flag)
constexpr std::uintptr_t kOfstreamOpen = 0x0061cdba;       // ofstream::open(name, mode, prot)
constexpr std::uintptr_t kStreamPutText = 0x0061c6b2;      // ostream::operator<<(const char*)
constexpr std::uintptr_t kStreamPutInt = 0x0061cc17;       // ostream::operator<<(int)
constexpr std::uintptr_t kStreamPut = 0x0061c4f0;          // ostream::put(char)
constexpr std::uintptr_t kApplyManipulator = 0x004063f0;   // ostream_ApplyManipulator (ours)
S3RE_CODE_CONSTANT std::uintptr_t kFlushManipulator = S3RE_CODE(0x00406410, ostream_Flush);   // flush(ostream&)
S3RE_CODE_CONSTANT std::uintptr_t kIosLock = S3RE_CODE(0x00411490, Ios_Lock);            // ios::lock (cdecl, ours)
S3RE_CODE_CONSTANT std::uintptr_t kIosUnlock = S3RE_CODE(0x004114b0, Ios_Unlock);          // ios::unlock (cdecl, ours)
S3RE_CODE_CONSTANT std::uintptr_t kIosSetf = S3RE_CODE(0x004114d0, Ios_Setf);            // ios::setf(f, mask) (ours)
constexpr std::uintptr_t kExit = 0x0061f097;               // exit (CRT)

constexpr std::uint32_t kNotFound = 0xffffffffu;
constexpr std::uint32_t kNewline = '\n';
constexpr std::uint32_t kModeOut = 2;     // ios::out
constexpr std::uint32_t kIosDec = 0x10;   // ios::dec
constexpr std::uint32_t kIosHex = 0x40;   // ios::hex
constexpr std::uint32_t kMesseWidth = 640;
constexpr std::uint32_t kMesseHeight = 480;
constexpr std::uint32_t kMapOptionLength = 5;      // "-map "
constexpr std::uint32_t kVersionOptionLength = 9;  // "-version "
constexpr std::uint32_t kOfstreamBytes = 0x58;     // the original's frame slot for the ofstream
constexpr std::uint8_t kAllocator = 0;             // uninitialized stack byte in the original
const std::uint8_t kAllocatorByte = kAllocator;

// ios (MSVCIRT): the flags the inlined "<< hex" changes.
#pragma pack(push, 1)
struct Ios {
    std::uint8_t unk00[0x24];
    std::uint32_t flags;  // +0x24 x_flags
};
#pragma pack(pop)
static_assert(offsetof(Ios, flags) == 0x24);

template <typename T>
std::uint32_t ArgWord(T value) {
    if constexpr (std::is_pointer_v<T>) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(value));
    } else {
        return static_cast<std::uint32_t>(value);
    }
}
template <typename T>
using WordOf = std::uint32_t;

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, WordOf<Args>...);
    return reinterpret_cast<Fn>(address)(self, nullptr, ArgWord(args)...);
}
template <typename Target, typename... Args>
std::uint32_t CallCdecl(Target address, Args... args) {
    using Fn = std::uint32_t(__cdecl*)(WordOf<Args>...);
    return reinterpret_cast<Fn>(address)(ArgWord(args)...);
}
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t Find(const String* line, const GameText& text, std::uint32_t from) {
    const char* s = text.c_str();
    return CallThis(S3RE_CALL(kFindText, msvc6::String_Find), line, s, from, msvc6::detail::Length(s));
}
char CharAt(const String* line, std::uint32_t pos) {
    return *static_cast<const char*>(AsPointer(CallThis(S3RE_CALL(kCharAt, msvc6::String_IndexConst), line, pos)));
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
    CallThis(S3RE_CALL(kConstructSubstr, msvc6::String_FromSubstr), &argument, line, begin, last - begin + 1,
             &kAllocatorByte);
    CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), target, &argument, 0u, msvc6::detail::Npos());
    CallThis(S3RE_CALL(kErase, msvc6::String_Erase), &argument, 0u, msvc6::detail::Npos());
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), &argument, 1u);
    return true;
}

void* PutText(void* stream, const GameText& text) {
    return AsPointer(CallThis(S3RE_CALL(kStreamPutText, msvc6::old_ios::Host_Ostream_PutText), stream, text.c_str()));
}
void* PutInt(void* stream, std::int32_t value) {
    return AsPointer(CallThis(S3RE_CALL(kStreamPutInt, msvc6::old_ios::Host_Ostream_PutInt), stream, value));
}
void EndLine(void* stream) {
    const std::uint32_t afterNewline =
        CallThis(S3RE_CALL(kStreamPut, msvc6::old_ios::Host_Ostream_PutChar), stream, kNewline);
    CallThis(S3RE_CALL(kApplyManipulator, ostream_ApplyManipulator), AsPointer(afterNewline), kFlushManipulator);
}

// The ios virtual base of a stream (its vbtable's second entry); null for a
// null stream (the compiler's check).
Ios* IosOf(void* stream) {
    if (stream == nullptr) {
        return nullptr;
    }
    const auto* vbtable = *static_cast<const std::int32_t* const*>(stream);
    return reinterpret_cast<Ios*>(static_cast<std::uint8_t*>(stream) + vbtable[1]);
}

// The inlined "<< hex": setf(ios::hex, ios::basefield) under the lock.
void SetHex(void* stream) {
    Ios* ios = IosOf(stream);
    const std::uint32_t basefield = static_cast<std::uint32_t>(g_iosBasefield.get());
    CallCdecl(kIosLock, ios);
    ios->flags = (ios->flags & ~basefield) | (basefield & kIosHex);
    CallCdecl(kIosUnlock, ios);
}

// 0x411250..0x4113e0: the version file, then exit(0).
void WriteVersionFile(const String* fileName) {
    alignas(4) std::uint8_t file[kOfstreamBytes];
    CallThis(S3RE_CALL(kOfstreamConstruct, msvc6::old_ios::Host_Ofstream_Ctor), file, 1u);
    CallThis(S3RE_CALL(kOfstreamOpen, msvc6::old_ios::Host_Ofstream_Open), file, msvc6::detail::CStr(fileName),
             kModeOut, g_filebufOpenprot.get());
    EndLine(PutText(file, texts::kVersionInfosTitle));

    const std::int32_t version = g_versionNumber;
    void* stream = PutText(file, texts::kVersionLabel);
    stream = PutInt(stream, version / 100);
    stream = PutText(stream, texts::kFullStop);
    EndLine(PutInt(stream, version % 100));

    stream = PutText(file, texts::kBuildLabel);
    SetHex(stream);
    stream = PutText(PutInt(stream, static_cast<std::int32_t>(g_buildInfo[0])), texts::kColon);
    SetHex(stream);
    stream = PutInt(stream, static_cast<std::int32_t>(g_buildInfo[1]));
    CallThis(kIosSetf, IosOf(stream), kIosDec, g_iosBasefield.get());
    EndLine(stream);
    CallCdecl(S3RE_CALL(kExit, host::HostExit), 0);
}

}  // namespace

// Purpose: Reads the command-line switches that change the configuration:
// -messe, -mouse, -blit, -noalpha, -map <start map>, and -version <file>
// (writes the version and build numbers to the file and quits).
std::uint32_t __fastcall GameConfig_ParseCommandLine(GameConfig* self, void*, const String* line) {
    String fileName;
    fileName.allocator = kAllocator;
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), &fileName, 0u);
    if (Find(line, texts::kOptionMesse, 0) != kNotFound) {
        self->dwords74[6] = kMesseWidth;   // +0x8c
        self->dwords74[7] = kMesseHeight;  // +0x90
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
    return CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), &fileName, 1u);
}

using ParseFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, const String* line);
S3RE_HOOK(0x00410da0, GameConfig_ParseCommandLine, ParseFn, Original_GameConfig_ParseCommandLine,
          GameConfig_ParseCommandLine);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the configuration and the command line string in the
// scene; lines of random switches, near misses, map names (quoted, unquoted,
// with an open quote) and "-version" only where it finds no file name: the
// version file path ends in exit, which does not return (the original leaves
// its argument on the stack), so it is the emulator spec's. Compared: EAX,
// the scene, the heap, DebugLog.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kLine = 0x400;
constexpr std::size_t kLineBuffer = 0x1000;

// Whether the original would reach the version file (and exit) on `text`.
bool ReachesExit(const std::string& text) {
    const std::size_t at = text.find("-version ");
    if (at == std::string::npos) {
        return false;
    }
    const std::size_t begin = at + 9;
    if (begin < text.size() && text[begin] == '"') {
        return text.find('"', begin + 1) != std::string::npos;
    }
    return true;
}

std::string MakeLine(test::Rng& r) {
    static const char* const kWords[] = {"-messe", "-mouse", "-blit", "-noalpha", "-map ", "-map  ", "-map \"",
                                         "-map", "-mess", "-version ", "-version \"", "-version", "\"",
                                         "abc", "My Map.map", "x\"y", "  ", "-debug"};
    for (;;) {
        std::string text;
        const std::uint32_t words = r.Below(7);
        for (std::uint32_t w = 0; w < words; ++w) {
            text += kWords[r.Below(18)];
            if (r.Chance(2, 3)) {
                text += ' ';
            }
        }
        if (!ReachesExit(text)) {
            return text;
        }
    }
}

void Compare(test::Context& ctx, ParseFn ours, int cases) {
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        const std::string text = MakeLine(fill);
        // The line: a std::string with a buffer (count byte, text, zero), or empty.
        if (text.empty() && fill.Chance(1, 2)) {
            scene::Put32(kLine + 4, 0);
            scene::Put32(kLine + 8, 0);
            scene::Put32(kLine + 12, 0);
        } else {
            s[kLineBuffer] = 0;
            std::memcpy(s + kLineBuffer + 1, text.c_str(), text.size() + 1);
            scene::Put32(kLine + 4, scene::SceneAt(kLineBuffer + 1));
            scene::Put32(kLine + 8, static_cast<std::uint32_t>(text.size()));
            scene::Put32(kLine + 12, static_cast<std::uint32_t>(text.size()) + fill.Below(8));
        }
        // The start map: empty or a string of its own.
        auto* config = reinterpret_cast<GameConfig*>(s + kThis);
        if (fill.Chance(1, 2)) {
            scene::PutRandomString(fill, kThis + offsetof(GameConfig, start_map), 0x1800);
        } else {
            msvc6::detail::Clear(&config->start_map);
        }
        std::memcpy(initial, s, sizeof(initial));
        const auto self = reinterpret_cast<GameConfig*>(scene::SceneAt(kThis));
        const auto* line = reinterpret_cast<const String*>(scene::SceneAt(kLine));
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            return scene::Norm(Original_GameConfig_ParseCommandLine(self, nullptr, line));
        });
        const scene::Result b = scene::Run(initial, options, [&] { return scene::Norm(ours(self, nullptr, line)); });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "GameConfig_ParseCommandLine", i)) {
            break;
        }
    }
}

// Wrong: -noalpha leaves +0x5d alone.
std::uint32_t __fastcall WrongParse(GameConfig* self, void* edx, const String* line) {
    const std::uint8_t before = self->bytes58[5];
    const std::uint32_t eax = GameConfig_ParseCommandLine(self, edx, line);
    self->bytes58[5] = before;
    return eax;
}

}  // namespace

S3RE_TEST(ConfigCommandLine_MatchOriginal) {
    Compare(ctx, &GameConfig_ParseCommandLine, 3000);
}

S3RE_TEST(ConfigCommandLine_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongParse, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
