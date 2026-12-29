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
// as the %s pointer and the buffer pointer as %i.
// The CRT's rename returns only 0 or -1, so that branch and its message
// box never run; ours passes its own bytes.

#include "game/framework/console_thread_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstdint>

// Our replacements called here.
namespace s3re::msvc6 {
std::int32_t HostCrt_Rename(const char* oldName, const char* newName);  // ../msvc6/host_crt_files.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

constexpr int kMapPairs = 19;
constexpr int kNames = 2 * kMapPairs;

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

// 0x407366..0x4074af: one pair.
void RenamePair(const String& folder, const char* from, const char* to) {
    DebugLog(texts::kCheckFileLog, from);
    String oldPath;
    String newPath;
    msvc6::Join(&oldPath, &folder, from);
    msvc6::Join(&newPath, &folder, to);
    const int result = msvc6::HostCrt_Rename(msvc6::detail::CStr(&oldPath), msvc6::detail::CStr(&newPath));
    if (result == 0) {
        DebugLog(texts::kRenameOkLog);
    } else {  // (the original has texts for other results, but rename only gives -1)
        DebugLog(texts::kRenameErrorReason, result, texts::kFileNotFoundOrTargetExists.c_str());
    }
}

}  // namespace

// Purpose: At startup, renames the multiplayer maps of an installation
// older than version 1.58 to their new file names (Map\Multi\), logging
// each step; probably part of the patch.
void CConsoleThread::RenameOldMultiplayerMaps() {
    String folder;
    msvc6::Join(&folder, &g_gameFolder.get(), texts::kMultiMapFolder.c_str());
    DebugLog(texts::kMapRenamingStart);
    for (int pair = 0; pair < kMapPairs; ++pair) {
        RenamePair(folder, kMapNames[2 * pair]->c_str(), kMapNames[2 * pair + 1]->c_str());
    }
    DebugLog(texts::kMapRenamingDone);
}

S3RE_METHOD(0x00406420, CConsoleThread::RenameOldMultiplayerMaps);

}  // namespace s3re::game
