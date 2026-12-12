// Looking for the game CD's drive (Dirk\DGlobals.cpp; console-r11).
//
// GameConfig::FindCDDrive (0x004137e0): fastcall (String* result in ECX,
//   const String* file in EDX) -> EAX = result. A root text is built from
//   the template ".\\" (0x697684: '.', '\', '\', 0) whose first character
//   runs from '.' to 'Z' (signed char compare, so also '/', the digits,
//   ':' ... '@'). For each: GetDriveTypeA(root), whose result is not used
//   (its compare jumps to the next instruction either way); then
//   _access(root + file, 0) (CRT 0x61f874; the sum built by 0x408e50, its
//   text or "" (0x6553a0) when it has no buffer, then erased and freed).
//   At the first one that exists: _access(root + file, 2) as well, whose
//   result is not used either (the test of it is overwritten before the
//   jump), and the result is the root text. None: "". The result string's
//   allocator byte is the character reached ('[' after the loop), the
//   temporaries get the same byte (the second copy of the root text an
//   uninitialized one in the original; temporaries' allocator bytes never
//   leave the function).
//
// GameConfig::GetCDVideoDirectory (0x00412c30): thiscall (String* result,
//   int which) ret 8 -> EAX = result. The folder of a video set: which 0
//   and 1 take the path of file kind 1 / 3 (PathIndexForFileKind 0x414050,
//   PathString 0x412b00) + "S3\\Add\\002\\" (0x697624) when the
//   configuration is not GfxGroup61 (0x413be0) and its +0x88 is set, else
//   + "S3\\Add\\001\\" (0x697618); 2 gives ""; 3 the path of kind 5 +
//   "S3Qota\\Add\\1\\Datap0_" (0x697600); anything else asserts "Invalid
//   Video" (DGlobals.cpp line 1407, ThrowAssertmentFailed 0x6119b0). Then
//   DebugLog("DGLOB: GetCDVideoDirectory %i %s", which, folder) and the
//   result is a copy of the folder (0x408cc0, whose allocator byte is the
//   low byte of the folder's stack address). The temporaries of the cases
//   0 and 1 are destroyed with the out-of-line erase (0x407b10) and
//   _Tidy(true), those of case 3 with ~string (0x401b60). The folder's
//   allocator byte is an uninitialized local in the original, 0 in ours (it
//   never leaves the function).

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/replacements.h"

#include <intrin.h>

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl HostCrt_Access(const char* path, std::uint32_t mode);           // ../msvc6/host_crt_files.cpp
std::uint32_t __fastcall String_NotEqualText(const String* self, const char* text);  // ../msvc6/string_search.cpp
std::int32_t __fastcall String_CompareText(const String* self, void* /*edx*/, const char* s);  // ../msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __fastcall GameConfig_PathIndexForFileKind(const void*, void*,
                                                        std::int32_t kind);  // framework/game_config.cpp
msvc6::String* __fastcall GameConfig_PathString(const GameConfig* self, void*, msvc6::String* out,
                                                std::uint32_t index);           // framework/game_config.cpp
std::uint32_t __fastcall GameConfig_GfxGroup61(const GameConfig* self, void*);  // framework/game_config.cpp
std::uint32_t __fastcall GameConfig_FindCDByValue(GameConfig* self, void*,
                                                  std::int32_t which);  // framework/game_config_fields.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kAccess = 0x0061f874;            // CRT _access(path, mode)
constexpr std::uintptr_t kConcatTextLeft = 0x00408e50;    // self = text + string

constexpr char kFirstLetter = '.';
constexpr char kLastLetter = 'Z';
constexpr std::int32_t kAccessFailed = -1;
constexpr std::uint32_t kAccessExists = 0;
constexpr std::uint32_t kAccessWrite = 2;

constexpr std::uintptr_t kPathIndexForFileKind = 0x00414050;  // GameConfig::PathIndexForFileKind
constexpr std::uintptr_t kPathString = 0x00412b00;            // GameConfig::PathString
constexpr std::uintptr_t kGfxGroup61 = 0x00413be0;            // GameConfig::GfxGroup61
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;
constexpr std::uintptr_t kDebugLog = 0x00428720;

constexpr std::int32_t kKindVideoMain = 1;  // file kinds of the video folders
constexpr std::int32_t kKindVideoAddOn = 3;
constexpr std::int32_t kKindVideoQuota = 5;
constexpr std::uint32_t kLineInvalidVideo = 1407;  // Dirk\DGlobals.cpp
constexpr std::uint32_t kStringNposLiteral = 0xFFFFFFFFu;
constexpr std::uintptr_t kFolderBelowReturnAddress = 0xc0;  // GetCDVideoDirectory's folder (esp+0x10 in its frame)

using AccessFn = std::int32_t(__cdecl*)(const char* path, std::uint32_t mode);
using ConcatTextLeftFn = String*(__fastcall*)(String* self, const char* left, const String* right);

const char* TextOf(const String& s) {
    return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get();
}

// _access(root + file, mode); the sum is destroyed as the original does it
// (the out-of-line erase for the existence test, the inlined one for the
// write test).
std::int32_t AccessJoined(const char* root, const String* file, std::uint32_t mode, bool callErase) {
    String path;
    S3RE_CALL_AS(kConcatTextLeft, msvc6::String_ConcatCharsLeft, ConcatTextLeftFn)(&path, root, file);
    const std::int32_t result = S3RE_CALL_AS(kAccess, msvc6::HostCrt_Access, AccessFn)(TextOf(path), mode);
    if (callErase) {
        framework::CallEraseAndFree(&path);
    } else {
        framework::EraseAndFree(&path);
    }
    return result;
}

}  // namespace

String* __fastcall GameConfig_FindCDDrive(String* result, const String* file);
using FindCDDriveFn = decltype(&GameConfig_FindCDDrive);

S3RE_HOOK(0x004137e0, GameConfig_FindCDDrive, FindCDDriveFn, Original_GameConfig_FindCDDrive, GameConfig_FindCDDrive);

// Purpose: finds the drive (or the current folder, ".") on which a file of
// the game CD exists and returns its root, or "" when there is none.
String* __fastcall GameConfig_FindCDDrive(String* result, const String* file) {
    char root[4];
    std::memcpy(root, texts::kCDRootTemplate.c_str(), sizeof(root));
    char letter = kFirstLetter;
    bool found = false;
    for (; letter <= kLastLetter; ++letter) {
        root[0] = letter;
        g_importGetDriveTypeA.get()(root);  // result not used (see the header)
        if (AccessJoined(root, file, kAccessExists, true) != kAccessFailed) {
            AccessJoined(root, file, kAccessWrite, false);  // result not used
            found = true;
            break;
        }
    }
    const auto allocator = static_cast<std::uint8_t>(letter);
    framework::MakeEmpty(result, allocator);
    if (found) {
        framework::AssignThroughConstructors(result, root, &allocator);
    } else {
        framework::AssignThroughAssigns(result, texts::kEmpty.c_str(), allocator);
    }
    return result;
}

// ---------------------------------------------------------------------------
// Tests: GetDriveTypeA (import 0x6550a4) and _access (0x61f874) are
// recording fakes; _access says "exists" for a scripted set of roots (each
// root's first character) and returns random results for the write test.
// Compared: EAX (the result's address), the result's allocator byte, text
// and length, and the calls with their texts.
// ---------------------------------------------------------------------------

namespace {

struct CDScript {
    test::Rng rng{1};
    std::uint32_t existing[4] = {};  // bit per character '.'..'Z' (and beyond)
    std::vector<std::string> log;
};
CDScript* g_cdScript = nullptr;

std::uint32_t __stdcall FakeCDDriveType(const char* root) {
    g_cdScript->log.push_back(std::string("type ") + root);
    return g_cdScript->rng.Below(7);
}

std::int32_t __cdecl FakeCDAccess(const char* path, std::uint32_t mode) {
    g_cdScript->log.push_back("access " + std::to_string(mode) + " " + path);
    if (mode != kAccessExists) {
        return g_cdScript->rng.Chance(1, 2) ? kAccessFailed : 0;
    }
    const auto c = static_cast<std::uint8_t>(path[0]);
    return (c < 128 && (g_cdScript->existing[c / 32] >> (c % 32) & 1) != 0) ? 0 : kAccessFailed;
}

struct CDOutcome {
    std::uint32_t eax = 0;
    std::uint8_t allocator = 0;
    std::string text;
    std::uint32_t len = 0;
    std::vector<std::string> log;
};

CDOutcome RunFindCDDrive(FindCDDriveFn fn, const char* fileText, const CDScript& setup, std::uint64_t seed) {
    CDOutcome out;
    CDScript script = setup;
    script.rng = test::Rng(seed);
    g_cdScript = &script;
    String file;
    framework::MakeEmpty(&file, 0);
    msvc6::String_AssignChars(&file, nullptr, fileText, static_cast<std::uint32_t>(std::strlen(fileText)));
    String result;
    std::memset(&result, 0xcd, sizeof(result));
    const GetDriveTypeAImport driveFake = &FakeCDDriveType;
    test::PatchBytes(g_importGetDriveTypeA.address(), &driveFake, sizeof(driveFake));
    {
        test::ScopedJump access(kAccess, reinterpret_cast<const void*>(&FakeCDAccess));
        out.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(&result, &file)) -
                                             reinterpret_cast<std::uintptr_t>(&result));
    }
    test::UnpatchBytes(g_importGetDriveTypeA.address());
    out.allocator = result.allocator;
    out.text = result.ptr != nullptr ? std::string(result.ptr, result.len) : std::string("<null>");
    out.len = result.len;
    msvc6::String_Tidy(&result, nullptr, 1);
    msvc6::String_Tidy(&file, nullptr, 1);
    out.log = std::move(script.log);
    g_cdScript = nullptr;
    return out;
}

int CompareFindCDDrive(test::Context& ctx, FindCDDriveFn fn, int cases) {
    static const char* const kFiles[] = {"", "S3CD\\Siedler3.ico", ":\\S3\\GFX\\0.gfx", "x"};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        CDScript setup;
        if (!rng.Chance(1, 5)) {
            const std::uint32_t c = '.' + rng.Below(kLastLetter - '.' + 1);
            setup.existing[c / 32] |= 1u << (c % 32);
            if (rng.Chance(1, 2)) {
                const std::uint32_t d = '.' + rng.Below(kLastLetter - '.' + 1);
                setup.existing[d / 32] |= 1u << (d % 32);
            }
        }
        const char* fileText = kFiles[rng.Below(4)];
        const std::uint64_t seed = rng.Next64();
        const CDOutcome expected = RunFindCDDrive(Original_GameConfig_FindCDDrive, fileText, setup, seed);
        const CDOutcome actual = RunFindCDDrive(fn, fileText, setup, seed);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT_EQ(expected.allocator, actual.allocator) && same;
        same = S3RE_EXPECT(expected.text == actual.text) && same;
        same = S3RE_EXPECT_EQ(expected.len, actual.len) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: file '%s'", i, fileText);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: stops before 'Z' (an unsigned loop bound one short).
String* __fastcall WrongFindCDDrive(String* result, const String* file) {
    char root[4];
    std::memcpy(root, texts::kCDRootTemplate.c_str(), sizeof(root));
    char letter = kFirstLetter;
    bool found = false;
    for (; letter < kLastLetter; ++letter) {
        root[0] = letter;
        g_importGetDriveTypeA.get()(root);
        if (AccessJoined(root, file, kAccessExists, true) != kAccessFailed) {
            AccessJoined(root, file, kAccessWrite, false);
            found = true;
            break;
        }
    }
    const auto allocator = static_cast<std::uint8_t>(letter);
    framework::MakeEmpty(result, allocator);
    if (found) {
        framework::AssignThroughConstructors(result, root, &allocator);
    } else {
        framework::AssignThroughAssigns(result, texts::kEmpty.c_str(), allocator);
    }
    return result;
}

}  // namespace

S3RE_TEST(GameConfigFindCDDrive_MatchOriginal) {
    CompareFindCDDrive(ctx, &GameConfig_FindCDDrive, 400);
}

S3RE_TEST(GameConfigFindCDDrive_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareFindCDDrive(probe, &WrongFindCDDrive, 400) > 0);
}

// ---------------------------------------------------------------------------
// GameConfig::GetCDVideoDirectory
// ---------------------------------------------------------------------------

namespace {

using PathIndexFn = std::int32_t(__fastcall*)(const GameConfig* self, void* edx, std::int32_t kind);
using PathStringFn = String*(__fastcall*)(const GameConfig* self, void* edx, String* out, std::int32_t index);
using GetterFn = std::uint32_t(__fastcall*)(const GameConfig* self, void* edx);
using AssertFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line);
using DebugLogFn = void(__cdecl*)(const char* format, ...);

// folder = PathString(PathIndexForFileKind(kind)) + suffix; the temporaries
// destroyed with erase + _Tidy (callErase) or ~string.
void AssignPathPlus(const GameConfig* config, String* folder, std::int32_t kind, const char* suffix,
                    bool callErase) {
    const std::int32_t index =
        S3RE_CALL_AS(kPathIndexForFileKind, GameConfig_PathIndexForFileKind, PathIndexFn)(config, nullptr, kind);
    String path;
    S3RE_CALL_AS(kPathString, GameConfig_PathString, PathStringFn)(config, nullptr, &path, index);
    String joined;
    msvc6::String_ConcatChars(&joined, &path, suffix);
    msvc6::String_AssignSubstr(folder, nullptr, &joined, 0, msvc6::detail::Npos());
    if (callErase) {
        framework::CallEraseAndFree(&joined);
        framework::CallEraseAndFree(&path);
    } else {
        msvc6::String_Destroy(&joined, nullptr);
        msvc6::String_Destroy(&path, nullptr);
    }
}

// The add-on CD's folder (002) when the configuration says so, else 001.
const char* AddOnSuffix(const GameConfig* config) {
    const bool group61 =
        static_cast<std::uint8_t>(S3RE_CALL_AS(kGfxGroup61, GameConfig_GfxGroup61, GetterFn)(config, nullptr)) != 0;
    const bool secondAddOn = !group61 && config->dwords74[5] != 0;  // +0x88
    return secondAddOn ? texts::kVideoFolderAddOn2.c_str() : texts::kVideoFolderAddOn1.c_str();
}

}  // namespace

String* __fastcall GameConfig_GetCDVideoDirectory(const GameConfig* self, void* edx, String* result,
                                                   std::int32_t which);
using GetCDVideoDirectoryFn = decltype(&GameConfig_GetCDVideoDirectory);

S3RE_HOOK(0x00412c30, GameConfig_GetCDVideoDirectory, GetCDVideoDirectoryFn, Original_GameConfig_GetCDVideoDirectory,
          GameConfig_GetCDVideoDirectory);

// Purpose: gives the folder (on the CD or the installation) that holds the
// videos of the main game, the add-on or the quota add-on.
String* __fastcall GameConfig_GetCDVideoDirectory(const GameConfig* self, void*, String* result, std::int32_t which) {
    const std::uint8_t allocator = 0;
    String folder;
    msvc6::String_Default(&folder, nullptr, &allocator);
    switch (static_cast<std::uint32_t>(which)) {
    case 0:
        AssignPathPlus(self, &folder, kKindVideoMain, AddOnSuffix(self), true);
        break;
    case 1:
        AssignPathPlus(self, &folder, kKindVideoAddOn, AddOnSuffix(self), true);
        break;
    case 2:
        break;
    case 3:
        AssignPathPlus(self, &folder, kKindVideoQuota, texts::kVideoFolderQuota.c_str(), false);
        break;
    default:
        S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, AssertFn)(
            texts::kInvalidVideo.c_str(), texts::kDGlobalsFile.c_str(), kLineInvalidVideo);
        break;
    }
    const char* text = folder.ptr != nullptr ? folder.ptr : g_stringNullBuffer.get();
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kGetCDVideoDirectoryLog.c_str(), which, text);
    // The copy constructor with the default allocator (0x408cc0) takes the
    // low byte of the folder's address as the result's allocator byte; the
    // original's folder lies 0xc0 bytes below its return address slot, so
    // that byte is reproduced from ours (deterministic: the same caller
    // gives the same stack).
    const auto copyAllocator = static_cast<std::uint8_t>(
        reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()) - kFolderBelowReturnAddress);
    msvc6::String_FromSubstr(result, nullptr, &folder, 0, kStringNposLiteral, &copyAllocator);
    msvc6::String_Destroy(&folder, nullptr);
    return result;
}

namespace {

// Tests: a fake configuration (random fields, the six path strings valid
// texts or empty); PathIndexForFileKind, PathString, GfxGroup61 and the
// string members run (verified); DebugLog is a recording fake; the assert
// (which > 3) throws and is caught. Compared: EAX, the result's text and
// length, the log and the throw.
struct VideoLog {
    std::vector<std::string> lines;
};
VideoLog* g_videoLog = nullptr;

void __cdecl FakeVideoDebugLog(const char* format, ...) {
    va_list list;
    va_start(list, format);
    const int which = va_arg(list, int);
    const char* text = va_arg(list, const char*);
    va_end(list);
    g_videoLog->lines.push_back(std::string(format) + "|" + std::to_string(which) + "|" + text);
}

struct VideoOutcome {
    std::uint32_t eax = 0;
    std::uint8_t allocator = 0;
    std::string text;
    std::uint32_t len = 0;
    std::vector<std::string> log;
    test::CaughtException caught;
};

String* RunVideoGuarded(GetCDVideoDirectoryFn fn, const GameConfig* config, String* result, std::int32_t which,
                        test::CaughtException* caught) {
    __try {
        return fn(config, nullptr, result, which);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
        return nullptr;
    }
}

VideoOutcome RunVideo(GetCDVideoDirectoryFn fn, const GameConfig& config, std::int32_t which) {
    VideoOutcome out;
    VideoLog log;
    g_videoLog = &log;
    String result;
    std::memset(&result, 0xcd, sizeof(result));
    String* eax = nullptr;
    {
        test::ScopedJump debugLog(kDebugLog, reinterpret_cast<const void*>(&FakeVideoDebugLog));
        eax = RunVideoGuarded(fn, &config, &result, which, &out.caught);
    }
    out.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(eax) -
                                         reinterpret_cast<std::uintptr_t>(&result));
    if (!out.caught.threw) {
        out.allocator = result.allocator;
        out.text = result.ptr != nullptr ? std::string(result.ptr, result.len) : std::string("<null>");
        out.len = result.len;
        msvc6::String_Tidy(&result, nullptr, 1);
    }
    out.log = std::move(log.lines);
    g_videoLog = nullptr;
    return out;
}

int CompareVideo(test::Context& ctx, GetCDVideoDirectoryFn fn, int cases) {
    static const char* const kPaths[] = {"", "C:\\S3\\", "D:\\", "E:\\Siedler3\\Data\\"};
    int failures = 0;
    static GameConfig config;  // one configuration (its paths own their buffers)
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(&config, sizeof(config));
        for (String& path : config.paths) {
            framework::MakeEmpty(&path, 0);
            const char* text = kPaths[rng.Below(4)];
            msvc6::String_AssignChars(&path, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
        }
        if (rng.Chance(1, 2)) {
            config.dwords74[5] = 0;
        }
        const std::int32_t which = rng.Chance(1, 10) ? static_cast<std::int32_t>(rng.Next32())
                                                     : static_cast<std::int32_t>(rng.Below(4));
        const VideoOutcome expected = RunVideo(Original_GameConfig_GetCDVideoDirectory, config, which);
        const VideoOutcome actual = RunVideo(fn, config, which);
        for (String& path : config.paths) {
            msvc6::String_Tidy(&path, nullptr, 1);
        }
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT_EQ(expected.allocator, actual.allocator) && same;
        same = S3RE_EXPECT(expected.text == actual.text) && same;
        same = S3RE_EXPECT_EQ(expected.len, actual.len) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.caught == actual.caught) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: which %d", i, which);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: case 1 uses the main game's file kind.
String* __fastcall WrongVideo(const GameConfig* self, void* edx, String* result, std::int32_t which) {
    return GameConfig_GetCDVideoDirectory(self, edx, result, which == 1 ? 0 : which);
}

}  // namespace

S3RE_TEST(GameConfigCDVideoDirectory_MatchOriginal) {
    CompareVideo(ctx, &GameConfig_GetCDVideoDirectory, 1000);
}

S3RE_TEST(GameConfigCDVideoDirectory_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareVideo(probe, &WrongVideo, 400) > 0);
}

// ---------------------------------------------------------------------------
// GameConfig::SetCDDrive (0x00412830): thiscall (int which, const String&
// path) ret 8. DebugLog("DGLOB: SetCDDrive %i %s", which, path's text or
// ""), then paths[which] = path (assign(path, 0, npos)) for which 0..4,
// paths[5] for anything else. The original calls assign (0x401d60) for 0..2
// and has it inlined for the others (the same steps: erase when assigning
// to itself, share the buffer when its count allows, else _Grow + copy +
// _Eos); callers don't use EAX.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kLastPathSlot = 5;

}  // namespace

String* __fastcall GameConfig_SetCDDrive(GameConfig* self, void* edx, std::int32_t which, const String* path);
using SetCDDriveFn = decltype(&GameConfig_SetCDDrive);

S3RE_HOOK(0x00412830, GameConfig_SetCDDrive, SetCDDriveFn, Original_GameConfig_SetCDDrive, GameConfig_SetCDDrive);

// Purpose: remembers where one of the game's data sets (CD or
// installation folder) was found.
String* __fastcall GameConfig_SetCDDrive(GameConfig* self, void*, std::int32_t which, const String* path) {
    const char* text = path->ptr != nullptr ? path->ptr : g_stringNullBuffer.get();
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kSetCDDriveLog.c_str(), which, text);
    const std::uint32_t slot = static_cast<std::uint32_t>(which) < kLastPathSlot ? static_cast<std::uint32_t>(which)
                                                                                 : kLastPathSlot;
    return msvc6::String_AssignSubstr(&self->paths[slot], nullptr, path, 0, msvc6::detail::Npos());
}

namespace {

// Tests: a configuration whose six paths and the argument are strings in
// several states (empty, own buffer, shared with a frozen or nearly full
// count, the argument being the target itself); DebugLog is the recording
// fake of the video test. Compared: the six paths (allocator, text, length,
// capacity, shared or not, the buffers' count bytes) and the log.
struct DriveSide {
    GameConfig config;
    String argument;
    std::vector<std::string> log;
};

std::string Describe(const String& s, const String* const* others, int count) {
    std::string out = std::to_string(s.allocator) + "/" + std::to_string(s.len) + "/" + std::to_string(s.res) + "/";
    if (s.ptr == nullptr) {
        return out + "null";
    }
    out += std::string(s.ptr, s.len) + "/c" + std::to_string(static_cast<std::uint8_t>(s.ptr[-1]));
    for (int i = 0; i < count; ++i) {
        if (others[i] != &s && others[i]->ptr == s.ptr) {
            out += "/shares" + std::to_string(i);
        }
    }
    return out;
}

void MakePathString(test::Rng& rng, String* s) {
    static const char* const kTexts[] = {"", "C:\\", "D:\\S3\\", "E:\\a much longer installation folder\\"};
    framework::MakeEmpty(s, static_cast<std::uint8_t>(rng.Next32()));
    const char* text = kTexts[rng.Below(4)];
    msvc6::String_AssignChars(s, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
}

std::vector<std::string> RunSetCDDrive(SetCDDriveFn fn, std::uint64_t seed, std::int32_t which, int argumentKind) {
    static DriveSide side;
    test::Rng rng(seed);
    rng.Fill(&side.config, sizeof(side.config));
    for (String& p : side.config.paths) {
        MakePathString(rng, &p);
    }
    MakePathString(rng, &side.argument);
    const String* argument = &side.argument;
    if (argumentKind == 1) {
        argument = &side.config.paths[rng.Below(6)];  // the target itself or another slot
    } else if (argumentKind == 2 && side.argument.ptr != nullptr) {
        side.argument.ptr[-1] = static_cast<char>(rng.Chance(1, 2) ? 0xfe : 0xfd);  // nearly frozen / frozen
    }
    VideoLog log;
    g_videoLog = &log;
    {
        test::ScopedJump debugLog(kDebugLog, reinterpret_cast<const void*>(&FakeVideoDebugLog));
        fn(&side.config, nullptr, which, argument);
    }
    g_videoLog = nullptr;
    const String* all[7] = {&side.config.paths[0], &side.config.paths[1], &side.config.paths[2],
                            &side.config.paths[3], &side.config.paths[4], &side.config.paths[5], &side.argument};
    std::vector<std::string> out = std::move(log.lines);
    for (const String* s : all) {
        out.push_back(Describe(*s, all, 7));
    }
    // Free everything (a shared buffer once per owner, as ~string does).
    for (String& p : side.config.paths) {
        msvc6::String_Tidy(&p, nullptr, 1);
    }
    msvc6::String_Tidy(&side.argument, nullptr, 1);
    return out;
}

int CompareSetCDDrive(test::Context& ctx, SetCDDriveFn fn, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint64_t seed = rng.Next64();
        const std::int32_t which = rng.Chance(1, 8) ? static_cast<std::int32_t>(rng.Next32())
                                                    : static_cast<std::int32_t>(rng.Below(7));
        const int argumentKind = static_cast<int>(rng.Below(3));
        const std::vector<std::string> expected = RunSetCDDrive(Original_GameConfig_SetCDDrive, seed, which,
                                                                argumentKind);
        const std::vector<std::string> actual = RunSetCDDrive(fn, seed, which, argumentKind);
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: which %d, argument kind %d", i, which, argumentKind);
            for (std::size_t k = 0; k < expected.size() && k < actual.size(); ++k) {
                if (expected[k] != actual[k]) {
                    ctx.Fail(__FILE__, __LINE__, "    %s | %s", expected[k].c_str(), actual[k].c_str());
                }
            }
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: negative slots go to paths[0].
String* __fastcall WrongSetCDDrive(GameConfig* self, void* edx, std::int32_t which, const String* path) {
    return GameConfig_SetCDDrive(self, edx, which < 0 ? 0 : which, path);
}

}  // namespace

S3RE_TEST(GameConfigSetCDDrive_MatchOriginal) {
    CompareSetCDDrive(ctx, &GameConfig_SetCDDrive, 2000);
}

S3RE_TEST(GameConfigSetCDDrive_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareSetCDDrive(probe, &WrongSetCDDrive, 400) > 0);
}

// ---------------------------------------------------------------------------
// GameConfig::FindCD (0x004131d0): thiscall (int* which) ret 4 -> AL (the
// callers test AL only; ours returns 0 / 1).
//   *which -1, -2, -3: a group; its CDs are tried one by one through
//   FindCDByValue (0x4131b0, which calls FindCD again with a copy) until one
//   is found, and *which becomes that CD: -1: 0, 1, 2 (only with +0x150 set),
//   3 (only with +0x158 set); -2: 0, 3 (with +0x158); -3: 4, 5. AL = the
//   last search's result (0 when +0x150 / +0x158 skip the last ones).
//   Any other value: the CD's marker file (0 "S3CD1.DAT", 1 "S3CD2.DAT", 2
//   "S3MCD1.DAT", 3 "S3QOTA1.DAT" with "S3PLUS1.DAT" as a second one, 4
//   "S3GOLD1.DAT", 5 "S3GOLD2.DAT", others none) is looked for with
//   FindCDDrive (0x4137e0); if that gives "" and there is a second file,
//   FindCDDrive again with it. SetCDDrive(*which, root) (0x412830); AL =
//   the root != "" (0x413ad0).
// The three strings' allocator bytes: the first two get the low byte of the
// `which` pointer (the compiler used its stack slot for them), the root an
// uninitialized local (0 in ours; none of them leaves the function).
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kFindCDByValue = 0x004131b0;  // GameConfig::FindCDByValue (thiscall which)
constexpr std::uintptr_t kFindCDDrive = 0x004137e0;
constexpr std::uintptr_t kSetCDDrive = 0x00412830;
constexpr std::uintptr_t kCompareText = 0x0040a0e0;   // std::string::compare(const char*)
constexpr std::uintptr_t kNotEqualText = 0x00413ad0;  // operator!=(const string&, const char*)

constexpr std::int32_t kGroupMain = -1;    // CD 1, CD 2, the mission CD, the Amazons CD
constexpr std::int32_t kGroupAmazons = -2;  // CD 1, the Amazons CD
constexpr std::int32_t kGroupGold = -3;    // the two Gold Edition CDs
constexpr std::int32_t kCD1 = 0;
constexpr std::int32_t kCD2 = 1;
constexpr std::int32_t kMissionCD = 2;
constexpr std::int32_t kAmazonsCD = 3;
constexpr std::int32_t kGoldCD1 = 4;
constexpr std::int32_t kGoldCD2 = 5;

using FindByValueFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, std::int32_t which);
using FindCDDriveCallFn = String*(__fastcall*)(String* result, const String* file);
using SetCDDriveCallFn = String*(__fastcall*)(GameConfig* self, void* edx, std::int32_t which, const String* path);
using CompareTextFn = std::int32_t(__fastcall*)(const String* self, void* edx, const char* text);
using NotEqualTextFn = std::uint32_t(__fastcall*)(const String* left, const char* right);

bool FindByValue(GameConfig* config, std::int32_t which) {
    return static_cast<std::uint8_t>(
               S3RE_CALL_AS(kFindCDByValue, GameConfig_FindCDByValue, FindByValueFn)(config, nullptr, which)) != 0;
}

bool NotEmptyText(const String* s) {
    return static_cast<std::uint8_t>(
               S3RE_CALL_AS(kNotEqualText, msvc6::String_NotEqualText, NotEqualTextFn)(s, texts::kEmpty.c_str())) != 0;
}

// Tries the CDs of a group in order (each only when its flag allows), sets
// *which to the first one found; the last search's result.
bool FindInGroup(GameConfig* config, std::int32_t* which, std::initializer_list<std::pair<std::int32_t, bool>> cds) {
    bool found = false;
    for (const auto& [cd, allowed] : cds) {
        if (!allowed) {
            continue;
        }
        found = FindByValue(config, cd);
        if (found) {
            *which = cd;
            break;
        }
    }
    return found;
}

// target = string(text) through a temporary (0x407a50, the allocator byte
// at `allocator`), assign (0x401d60) and _Tidy(true).
void AssignFromText(String* target, const char* text, const std::uint8_t* allocator) {
    String temporary;
    msvc6::String_FromText(&temporary, nullptr, text, allocator);
    msvc6::String_AssignSubstr(target, nullptr, &temporary, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&temporary, nullptr, 1);
}

}  // namespace

std::uint32_t __fastcall GameConfig_FindCD(GameConfig* self, void* edx, std::int32_t* which);
using FindCDFn = decltype(&GameConfig_FindCD);

S3RE_HOOK(0x004131d0, GameConfig_FindCD, FindCDFn, Original_GameConfig_FindCD, GameConfig_FindCD);

// Purpose: looks for one of the game's CDs (or the first CD of a group) in
// the drives and remembers where it is (the start-up and the "insert CD"
// prompt use it).
std::uint32_t __fastcall GameConfig_FindCD(GameConfig* self, void*, std::int32_t* which) {
    const auto pointerByte = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(which));
    String file;
    framework::MakeEmpty(&file, pointerByte);
    String secondFile;
    framework::MakeEmpty(&secondFile, pointerByte);
    const std::uint8_t rootAllocator = 0;
    String root;
    msvc6::String_Default(&root, nullptr, &rootAllocator);

    const std::int32_t value = *which;
    if (value == kGroupMain || value == kGroupAmazons || value == kGroupGold) {
        bool found = false;
        if (value == kGroupMain) {
            found = FindInGroup(self, which, {{kCD1, true}, {kCD2, true}, {kMissionCD, self->has_mission_cd != 0},
                                              {kAmazonsCD, self->has_amazons != 0}});
        } else if (value == kGroupAmazons) {
            found = FindInGroup(self, which, {{kCD1, true}, {kAmazonsCD, self->has_amazons != 0}});
        } else {
            found = FindInGroup(self, which, {{kGoldCD1, true}, {kGoldCD2, true}});
        }
        // 0x4132b8 / 0x413353 / 0x4133e4: the strings with the out-of-line erase.
        framework::CallEraseAndFree(&root);
        framework::CallEraseAndFree(&secondFile);
        framework::CallEraseAndFree(&file);
        return found ? 1 : 0;
    }

    switch (value) {
    case kCD1: AssignFromText(&file, texts::kMarkerCD1.c_str(), &pointerByte); break;
    case kCD2: AssignFromText(&file, texts::kMarkerCD2.c_str(), &pointerByte); break;
    case kMissionCD: AssignFromText(&file, texts::kMarkerMissionCD.c_str(), &pointerByte); break;
    case kAmazonsCD:
        AssignFromText(&file, texts::kMarkerAmazonsCD.c_str(), &pointerByte);
        AssignFromText(&secondFile, texts::kMarkerPlusCD.c_str(), &pointerByte);
        break;
    case kGoldCD1: AssignFromText(&file, texts::kMarkerGoldCD1.c_str(), &pointerByte); break;
    case kGoldCD2: AssignFromText(&file, texts::kMarkerGoldCD2.c_str(), &pointerByte); break;
    default: break;
    }
    {
        String found;
        S3RE_CALL_AS(kFindCDDrive, GameConfig_FindCDDrive, FindCDDriveCallFn)(&found, &file);
        msvc6::String_AssignSubstr(&root, nullptr, &found, 0, msvc6::detail::Npos());
        framework::CallEraseAndFree(&found);
    }
    const bool rootEmpty = S3RE_CALL_AS(kCompareText, msvc6::String_CompareText, CompareTextFn)(
                               &root, nullptr, texts::kEmpty.c_str()) == 0;
    if (rootEmpty && NotEmptyText(&secondFile)) {
        String found;
        S3RE_CALL_AS(kFindCDDrive, GameConfig_FindCDDrive, FindCDDriveCallFn)(&found, &secondFile);
        msvc6::String_AssignSubstr(&root, nullptr, &found, 0, msvc6::detail::Npos());
        msvc6::String_Destroy(&found, nullptr);
    }
    S3RE_CALL_AS(kSetCDDrive, GameConfig_SetCDDrive, SetCDDriveCallFn)(self, nullptr, *which, &root);
    const bool result = NotEmptyText(&root);
    msvc6::String_Destroy(&root, nullptr);
    msvc6::String_Destroy(&secondFile, nullptr);
    msvc6::String_Destroy(&file, nullptr);
    return result ? 1 : 0;
}

namespace {

// Tests: FindCDDrive and SetCDDrive replaced by recording fakes
// (FindCDDrive gives "X:\\" or "" by a script; the log keeps the file names
// and SetCDDrive's arguments), FindCDByValue runs (verified) and recurses
// into the function under test's original or ours alike (both through
// 0x4131d0, which is hooked: the original's group searches reach ours for
// the single CDs, so each side's single-CD path is compared by the direct
// cases). Compared: AL, *which, the log.
struct FindCDScript {
    test::Rng rng{1};
    std::vector<std::string> log;
};
FindCDScript* g_findCDScript = nullptr;

String* __fastcall FakeFindCDDrive(String* result, const String* file) {
    const std::string name = file->ptr != nullptr ? std::string(file->ptr, file->len) : std::string();
    g_findCDScript->log.push_back("find " + name);
    framework::MakeEmpty(result, 0);
    const char* text = g_findCDScript->rng.Chance(1, 3) ? "D:\\\\" : "";
    msvc6::String_AssignChars(result, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
    return result;
}

String* __fastcall FakeSetCDDrive(GameConfig*, void*, std::int32_t which, const String* path) {
    const std::string text = path->ptr != nullptr ? std::string(path->ptr, path->len) : std::string();
    g_findCDScript->log.push_back("set " + std::to_string(which) + " " + text);
    return nullptr;
}

struct FindCDOutcome {
    std::uint32_t al = 0;
    std::int32_t which = 0;
    std::vector<std::string> log;
};

FindCDOutcome RunFindCD(FindCDFn fn, GameConfig* config, std::int32_t which, std::uint64_t seed) {
    FindCDOutcome out;
    FindCDScript script;
    script.rng = test::Rng(seed);
    g_findCDScript = &script;
    {
        test::ScopedJump find(kFindCDDrive, reinterpret_cast<const void*>(&FakeFindCDDrive));
        test::ScopedJump set(kSetCDDrive, reinterpret_cast<const void*>(&FakeSetCDDrive));
        out.al = fn(config, nullptr, &which) & 0xff;
    }
    out.which = which;
    out.log = std::move(script.log);
    g_findCDScript = nullptr;
    return out;
}

int CompareFindCD(test::Context& ctx, FindCDFn fn, int cases) {
    static GameConfig config;
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        config.has_mission_cd = rng.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + rng.Below(255));
        config.has_amazons = rng.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + rng.Below(255));
        const std::int32_t which = rng.Chance(1, 10) ? static_cast<std::int32_t>(rng.Next32())
                                                     : static_cast<std::int32_t>(rng.Below(11)) - 4;
        const std::uint64_t seed = rng.Next64();
        const FindCDOutcome expected = RunFindCD(Original_GameConfig_FindCD, &config, which, seed);
        const FindCDOutcome actual = RunFindCD(fn, &config, which, seed);
        bool same = S3RE_EXPECT_EQ(expected.al, actual.al);
        same = S3RE_EXPECT_EQ(expected.which, actual.which) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: which %d", i, which);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the Amazons CD's second marker file is not tried.
std::uint32_t __fastcall WrongFindCD(GameConfig* self, void* edx, std::int32_t* which) {
    if (*which == kAmazonsCD) {
        std::int32_t other = kCD2;
        const std::uint32_t result = GameConfig_FindCD(self, edx, &other);
        return result;
    }
    return GameConfig_FindCD(self, edx, which);
}

}  // namespace

S3RE_TEST(GameConfigFindCD_MatchOriginal) {
    CompareFindCD(ctx, &GameConfig_FindCD, 2000);
}

S3RE_TEST(GameConfigFindCD_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareFindCD(probe, &WrongFindCD, 400) > 0);
}

}  // namespace s3re::game
