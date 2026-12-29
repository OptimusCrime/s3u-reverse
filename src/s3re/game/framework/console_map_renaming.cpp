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
#include "system/windowing.h"
#include "game/call.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl HostCrt_Rename(const char* oldName, const char* newName);  // ../msvc6/host_crt_files.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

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

void Destroy(String* s) { s->Destroy(); }

// 0x40643f..0x406498: folder = string(g_gameFolder + "Map\Multi\").
void BuildFolder(String* folder) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String joined{};
    msvc6::Join(&joined, &g_gameFolder.get(), texts::kMultiMapFolder.c_str());
    folder->FromSubstr(&joined, 0, 0xffffffffu, &allocator);
    joined.Erase(0, msvc6::detail::Npos());
    joined.Tidy(1);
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
        names[i].FromChars(kMapNames[i]->c_str(), 0xffffffffu);
        ++*built;
    }
}

int Rename(const String* folder, const String* from, const String* to) {
    String newPath{};
    String oldPath{};
    int result = 0;
    msvc6::Join(&newPath, folder, to);
    S3RE_TRY {
        const char* const newText = msvc6::detail::CStr(&newPath);
        msvc6::Join(&oldPath, folder, from);
        S3RE_TRY {
            result = S3RE_CALL(kRename, msvc6::HostCrt_Rename)(msvc6::detail::CStr(&oldPath), newText);
        } S3RE_FINALLY {
            Destroy(&oldPath);
        } S3RE_END;
    } S3RE_FINALLY {
        Destroy(&newPath);
    } S3RE_END;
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
        msvc6::Sprintf(
            reason, texts::kFileNotFoundOrTargetExists);
    } else if (result == kAccessDenied) {
        msvc6::Sprintf(reason,
                                                                                      texts::kTargetExistsOrNotCreated);
    } else {
        // The std::string by value (see the file comment).
        std::uint32_t words[4];
        std::memcpy(words, from, sizeof(words));
        msvc6::Sprintf(reason, texts::kErrorRenamingMap, words[0], words[1],
                                                              words[2], words[3], result);
        showBox = true;
    }
    GameDebugLog(texts::kRenameErrorReason, result, static_cast<const char*>(reason));
    if (showBox) {
        AskUser(nullptr, reason, texts::kSiedler3Info, kIconHand);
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
    S3RE_TRY {
        BuildNames(names, &built);
        GameDebugLog(texts::kMapRenamingStart);
        for (int pair = 0; pair < kMapPairs; ++pair) {
            RenamePair(&folder, &names[2 * pair], &names[2 * pair + 1]);
        }
        GameDebugLog(texts::kMapRenamingDone);
    } S3RE_FINALLY {
        while (built > 0) {
            --built;
            Destroy(&names[built]);
        }
        Destroy(&folder);
    } S3RE_END;
}

using RenameMapsFn = decltype(&CConsoleThread_RenameOldMultiplayerMaps);
S3RE_HOOK(0x00406420, CConsoleThread_RenameOldMultiplayerMaps, RenameMapsFn,
          Original_CConsoleThread_RenameOldMultiplayerMaps, CConsoleThread_RenameOldMultiplayerMaps);

}  // namespace s3re::game
