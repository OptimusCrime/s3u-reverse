// The renaming of multiplayer maps that came with version 1.58 (the original's Dirk\Console.cpp).

#include "game/framework/console_thread_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/files.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr int kMapPairs = 19;
constexpr int kNames = 2 * kMapPairs;

// 19 pairs: the old name, the new name.
constexpr const GameText* kMapNames[kNames] = {
    &texts::kMapRename00, &texts::kMapRename01, &texts::kMapRename02, &texts::kMapRename03, &texts::kMapRename04,
    &texts::kMapRename05, &texts::kMapRename06, &texts::kMapRename07, &texts::kMapRename08, &texts::kMapRename09,
    &texts::kMapRename10, &texts::kMapRename11, &texts::kMapRename12, &texts::kMapRename13, &texts::kMapRename14,
    &texts::kMapRename15, &texts::kMapRename16, &texts::kMapRename17, &texts::kMapRename18, &texts::kMapRename19,
    &texts::kMapRename20, &texts::kMapRename21, &texts::kMapRename22, &texts::kMapRename23, &texts::kMapRename24,
    &texts::kMapRename25, &texts::kMapRename26, &texts::kMapRename27, &texts::kMapRename28, &texts::kMapRename29,
    &texts::kMapRename30, &texts::kMapRename31, &texts::kMapRename32, &texts::kMapRename33, &texts::kMapRename34,
    &texts::kMapRename35, &texts::kMapRename36, &texts::kMapRename37,
};

void RenamePair(const std::string& folder, const char* from, const char* to) {
    DebugLog(texts::kCheckFileLog, from);
    const std::string oldPath = folder + from;
    const std::string newPath = folder + to;
    const int result = MoveFileTo(oldPath.c_str(), newPath.c_str()) != 0 ? 0 : -1;
    if (result == 0) {
        DebugLog(texts::kRenameOkLog);
    } else {
        DebugLog(texts::kRenameErrorReason, result, texts::kFileNotFoundOrTargetExists.c_str());
    }
}

}  // namespace

// At startup, renames the multiplayer maps of an installation older than version 1.58 to their new file names
// (Map\Multi\), logging each step.
void CConsoleThread::RenameOldMultiplayerMaps() {
    const std::string folder = g_gameFolder.get() + texts::kMultiMapFolder.c_str();
    DebugLog(texts::kMapRenamingStart);
    for (int pair = 0; pair < kMapPairs; ++pair) {
        RenamePair(folder, kMapNames[2 * pair]->c_str(), kMapNames[2 * pair + 1]->c_str());
    }
    DebugLog(texts::kMapRenamingDone);
}

S3RE_METHOD(0x00406420, CConsoleThread::RenameOldMultiplayerMaps);

}  // namespace s3re::game
