// CConsoleThread::RenameOldMultiplayerMaps (0x00406420, Dirk\Console.cpp;
// was App_sub_406420): thiscall, `this` unused, no arguments, void (the
// caller CConsoleThread::OnStart 0x40b3f0 ignores EAX). The "Version 1.58
// map renaming": 19 multiplayer maps in Map\Multi\ were renamed by the
// patch; this renames the files of an older installation:
//
//   folder = string(g_gameFolder + "Map\Multi\", 0, npos) (0x401c70, then
//     0x4078a0; the temporary erased and freed);
//   38 local strings, 19 (old name, new name) pairs: the first 20 built
//     with string_default (0x407880) and assigned through two constructed
//     temporaries (0x407a50, 0x4078a0, 0x401d60, both freed), the other 18
//     with string_from_cstr(text, -1) (0x401a10);
//   DebugLog "___ ***   Version 1.58/1.59 Map Renaming Start   ***";
//   per pair: DebugLog "CheckFile %s" (old name); newPath = folder + new,
//     oldPath = folder + old (0x4077f0); rc = rename(oldPath, newPath)
//     (0x61f2d0); oldPath, newPath destroyed (0x401b60);
//     rc == 0: DebugLog "   ***   OK   ***"; else a reason into a 1024-byte
//     buffer by sprintf (0x61f27e): rc == -1 "File not found or target
//     exists", rc == 13 "Target file already exists or could not be
//     created", other "Error renaming map file %s. Code: %i" (with the old
//     name's std::string passed by value, see below), then DebugLog
//     "   Error %i. Reason: %s" (rc, reason) and, for the third kind only,
//     MessageBoxA(0, reason, "Siedler3 Info", MB_ICONHAND);
//   DebugLog "___ ***   Version 1.58 Map Renaming Done   ***";
//   the 38 strings destroyed in reverse order (0x401b60), then folder.
//
// Known difference (unreachable): the "other" reason passes the 16 bytes
// of the old name's std::string to sprintf, which reads its first dword
// (the allocator byte and three bytes of padding, uninitialized frame
// bytes in the original) as the %s pointer and the buffer pointer as %i.
// The CRT's rename returns only 0 or -1, so that branch and its message
// box never run; ours passes its own bytes (allocator 0, padding 0). The
// allocator bytes of the 20 strings built through string_default come
// from uninitialized frame bytes in the original; ours are 0 (all these
// strings are freed before the function returns).

#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "game/call.h"
#include "game/fileformats/map_file_test_support.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl HostCrt_Rename(const char* oldName, const char* newName);  // ../msvc6/host_crt_files.cpp
void __cdecl Crt_sprintf();                                                     // ../msvc6/crt_format.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kConcatChars = 0x00401c70;   // std::string::string_concat_cstr (fastcall)
constexpr std::uintptr_t kConcatString = 0x004077f0;  // std::string::string_concat_string (fastcall)
constexpr std::uintptr_t kFromSubstr = 0x004078a0;    // std::string::string_substr
constexpr std::uintptr_t kFromCStr = 0x00401a10;      // std::string::string_from_cstr
constexpr std::uintptr_t kErase = 0x00407b10;         // std::string::erase
constexpr std::uintptr_t kTidy = 0x00402170;          // std::string::_Tidy
constexpr std::uintptr_t kDestroy = 0x00401b60;       // std::string::~string
constexpr std::uintptr_t kRename = 0x0061f2d0;        // rename (CRT)
constexpr std::uintptr_t kSprintf = 0x0061f27e;       // sprintf (CRT)

constexpr int kMapPairs = 19;
constexpr int kNames = 2 * kMapPairs;
constexpr int kNamesBuiltByDefault = 20;  // the first 20 through string_default, the rest string_from_cstr
constexpr std::size_t kReasonBytes = 0x400;
constexpr int kRenameFailed = -1;          // rename's only error result
constexpr int kAccessDenied = 13;          // EACCES (an errno, never returned by rename)
constexpr std::uint32_t kIconHand = 0x10;  // MB_ICONHAND

// The (old, new) names in the original's order.
constexpr const GameText* kMapNames[kNames] = {
    &texts::kMapRename00, &texts::kMapRename01, &texts::kMapRename02, &texts::kMapRename03,
    &texts::kMapRename04, &texts::kMapRename05, &texts::kMapRename06, &texts::kMapRename07,
    &texts::kMapRename08, &texts::kMapRename09, &texts::kMapRename10, &texts::kMapRename11,
    &texts::kMapRename12, &texts::kMapRename13, &texts::kMapRename14, &texts::kMapRename15,
    &texts::kMapRename16, &texts::kMapRename17, &texts::kMapRename18, &texts::kMapRename19,
    &texts::kMapRename20, &texts::kMapRename21, &texts::kMapRename22, &texts::kMapRename23,
    &texts::kMapRename24, &texts::kMapRename25, &texts::kMapRename26, &texts::kMapRename27,
    &texts::kMapRename28, &texts::kMapRename29, &texts::kMapRename30, &texts::kMapRename31,
    &texts::kMapRename32, &texts::kMapRename33, &texts::kMapRename34, &texts::kMapRename35,
    &texts::kMapRename36, &texts::kMapRename37,
};

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

// The compiler's __fastcall helpers: ECX = result, EDX = left, right on the stack.
template <typename Target, typename Left, typename Right>
void CallConcat(Target address, String* result, Left left, Right right) {
    using Fn = void*(__fastcall*)(String*, std::uint32_t, std::uint32_t);
    reinterpret_cast<Fn>(address)(result, Word(left), Word(right));
}

void Destroy(String* s) { CallThis(S3RE_CALL(kDestroy, msvc6::String_Destroy), s); }

// 0x40643f..0x406498: folder = string(g_gameFolder + "Map\Multi\").
void BuildFolder(String* folder) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String joined{};
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &joined, &g_gameFolder.get(),
               texts::kMultiMapFolder.c_str());
    CallThis(S3RE_CALL(kFromSubstr, msvc6::String_FromSubstr), folder, Word(&joined), 0, 0xffffffffu, Word(&allocator));
    CallThis(S3RE_CALL(kErase, msvc6::String_Erase), &joined, 0, msvc6::detail::Npos());
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), &joined, 1);
}

// 0x4064ab..0x40732f: the names. `built` counts the strings that exist
// (the original's EH states), so an exception destroys exactly those.
void BuildNames(String* names, int* built) {
    const std::uint8_t allocator = 0;  // the original's: uninitialized frame bytes
    for (int i = 0; i < kNamesBuiltByDefault; ++i) {
        msvc6::String_Default(&names[i], nullptr, &allocator);
        ++*built;
        framework::AssignThroughConstructors(&names[i], kMapNames[i]->c_str(), &allocator);
    }
    for (int i = kNamesBuiltByDefault; i < kNames; ++i) {
        CallThis(S3RE_CALL(kFromCStr, msvc6::String_FromChars), &names[i], Word(kMapNames[i]->c_str()), 0xffffffffu);
        ++*built;
    }
}

int Rename(const String* folder, const String* from, const String* to) {
    String newPath{};
    String oldPath{};
    int result = 0;
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &newPath, folder, to);
    __try {
        const char* const newText = msvc6::detail::CStr(&newPath);
        CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &oldPath, folder, from);
        __try {
            using RenameFn = int(__cdecl*)(const char*, const char*);
            result = S3RE_CALL_AS(kRename, msvc6::HostCrt_Rename, RenameFn)(msvc6::detail::CStr(&oldPath), newText);
        } __finally {
            Destroy(&oldPath);
        }
    } __finally {
        Destroy(&newPath);
    }
    return result;
}

// 0x407366..0x4074af: one pair.
void RenamePair(const String* folder, const String* from, const String* to) {
    GameDebugLog(texts::kCheckFileLog, msvc6::detail::CStr(from));
    const int result = Rename(folder, from, to);
    if (result == 0) {
        GameDebugLog(texts::kRenameOkLog);
        return;
    }
    char reason[kReasonBytes];
    bool showBox = false;
    if (result == kRenameFailed) {
        S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, int(__cdecl*)(char*, const char*))(
            reason, texts::kFileNotFoundOrTargetExists);
    } else if (result == kAccessDenied) {
        S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, int(__cdecl*)(char*, const char*))(reason,
                                                                                      texts::kTargetExistsOrNotCreated);
    } else {
        // The std::string by value (see the file comment).
        std::uint32_t words[4];
        std::memcpy(words, from, sizeof(words));
        using SprintfFn = int(__cdecl*)(char*, const char*, std::uint32_t, std::uint32_t, std::uint32_t,
                                        std::uint32_t, int);
        S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(reason, texts::kErrorRenamingMap, words[0], words[1],
                                                              words[2], words[3], result);
        showBox = true;
    }
    GameDebugLog(texts::kRenameErrorReason, result, static_cast<const char*>(reason));
    if (showBox) {
        g_importMessageBoxA.get()(nullptr, reason, texts::kSiedler3Info, kIconHand);
    }
}

}  // namespace

// Purpose: At startup, renames the multiplayer maps of an installation
// older than version 1.58 to their new file names (Map\Multi\), logging
// each step; probably part of the patch.
void __fastcall CConsoleThread_RenameOldMultiplayerMaps(void* /*self*/, void*) {
    String folder{};
    BuildFolder(&folder);
    String names[kNames] = {};
    int built = 0;
    __try {
        BuildNames(names, &built);
        GameDebugLog(texts::kMapRenamingStart);
        for (int pair = 0; pair < kMapPairs; ++pair) {
            RenamePair(&folder, &names[2 * pair], &names[2 * pair + 1]);
        }
        GameDebugLog(texts::kMapRenamingDone);
    } __finally {
        while (built > 0) {
            --built;
            Destroy(&names[built]);
        }
        Destroy(&folder);
    }
}

using RenameMapsFn = void(__fastcall*)(void* self, void* edx);
S3RE_HOOK(0x00406420, CConsoleThread_RenameOldMultiplayerMaps, RenameMapsFn,
          Original_CConsoleThread_RenameOldMultiplayerMaps, CConsoleThread_RenameOldMultiplayerMaps);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: rename and sprintf are recording fakes (rename answers 0, -1, 13
// or another code from the case's seed and the call's index; sprintf logs
// the format and, for the error message, the old name's buffer, length and
// capacity and the code, but not the string's first dword, see the file
// comment); MessageBoxA through its import slot. Strings on the scene
// heap with the real string members; g_gameFolder temporarily set to a
// scene string. Compared: the call log, DebugLog, the heap, the scene.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kFolderOffset = 0x100;       // the replacement g_gameFolder
constexpr std::size_t kFolderTextOffset = 0x200;

struct RenameCase {
    std::uint32_t seed = 0;
};
RenameCase g_renameCase;
std::uint32_t g_renameCalls = 0;

std::uint32_t RenameHash(std::uint32_t k) {
    std::uint32_t h = g_renameCase.seed ^ (k * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

std::uint32_t TextHash(const char* text) {
    std::uint32_t h = 2166136261u;
    for (; *text != 0; ++text) {
        h = (h ^ static_cast<std::uint8_t>(*text)) * 16777619u;
    }
    return h;
}

std::uint32_t RenameStep(std::initializer_list<std::uint32_t> words) {
    const std::uint32_t index = ++g_renameCalls;
    scene::Log({0xca110000u | index});
    scene::Log(words);
    return RenameHash(index);
}

int __cdecl FakeRename(const char* from, const char* to) {
    const std::uint32_t h = RenameStep({1, TextHash(from), TextHash(to)});
    switch (h % 8) {
    case 0:
    case 1:
    case 2: return 0;
    case 3:
    case 4: return kRenameFailed;
    case 5: return kAccessDenied;
    default: return static_cast<int>(h >> 20) + 1;
    }
}

int __cdecl FakeSprintf(char* buffer, const char* format, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                        std::uint32_t a3, std::uint32_t a4) {
    static_cast<void>(a0);  // the old name's first dword: the allocator byte and padding (not compared)
    if (format == texts::kErrorRenamingMap.c_str()) {
        RenameStep({2, Word(format), scene::Norm(a1), a2, a3, a4});
    } else {
        RenameStep({2, Word(format)});
    }
    std::memcpy(buffer, "reason", 7);
    return 6;
}

int __stdcall FakeMessageBox(void* window, const char* text, const char* caption, std::uint32_t type) {
    RenameStep({3, Word(window), TextHash(text), Word(caption), type});
    return 1;
}

void SetMessageBoxImport(MessageBoxAImport value) {
    DWORD old = 0;
    VirtualProtect(&g_importMessageBoxA, sizeof(value), PAGE_READWRITE, &old);
    g_importMessageBoxA.get() = value;
    VirtualProtect(&g_importMessageBoxA, sizeof(value), old, &old);
}

void RenameCompare(test::Context& ctx, RenameMapsFn ours, int cases) {
    test::ScopedJump j1(kRename, reinterpret_cast<const void*>(&FakeRename));
    test::ScopedJump j2(kSprintf, reinterpret_cast<const void*>(&FakeSprintf));
    const MessageBoxAImport savedBox = g_importMessageBoxA.get();
    SetMessageBoxImport(&FakeMessageBox);
    String& folder = g_gameFolder.get();
    const String savedFolder = folder;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        // g_gameFolder: a scene string (sometimes empty), "C:\Games\S3\..." style.
        if (fill.Chance(1, 4)) {
            scene::PutString(fill, kFolderOffset, kFolderTextOffset, 0xFFFFFFFFu, 0);
        } else {
            scene::PutString(fill, kFolderOffset, kFolderTextOffset, 1 + fill.Below(30), 0);
        }
        std::memcpy(initial, s, sizeof(initial));
        g_renameCase.seed = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](RenameMapsFn fn) {
            return scene::Run(initial, options, [&] {
                g_renameCalls = 0;
                std::memcpy(&folder, scene::ScenePtr(kFolderOffset), sizeof(String));
                fn(nullptr, nullptr);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CConsoleThread_RenameOldMultiplayerMaps);
        const scene::Result b = run(ours);
        folder = savedFolder;
        if (!scene::Same(ctx, a, b, 0, "CConsoleThread_RenameOldMultiplayerMaps", i)) {
            break;
        }
    }
    folder = savedFolder;
    SetMessageBoxImport(savedBox);
}

// Wrong: one more "OK" line at the end.
void __fastcall WrongRenameMaps(void* self, void* edx) {
    CConsoleThread_RenameOldMultiplayerMaps(self, edx);
    GameDebugLog(texts::kRenameOkLog);
}

}  // namespace

S3RE_TEST(ConsoleMapRenaming_MatchOriginal) {
    RenameCompare(ctx, &CConsoleThread_RenameOldMultiplayerMaps, 400);
}

S3RE_TEST(ConsoleMapRenaming_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    RenameCompare(probe, &WrongRenameMaps, 50);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
