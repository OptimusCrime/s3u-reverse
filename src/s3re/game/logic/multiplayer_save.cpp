// The multiplayer savegame's two steps: every player saves into Save\Multi\temp.mps; then the file is renamed after the
// game's GUID, or deleted when one of them failed.

#include "game/call.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "system/files.h"
#include "system/program.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

// The GUID's text (null when there is none); the caller frees it.
char* FormatGameGuid() {
    std::uint32_t guid[4];
    char* text = nullptr;  // (an uninitialized local in the original; UuidToStringA sets it)
    TextOfUniqueNumber(g_gameSettings->GameGuid(guid), &text);
    return text;
}

// "Multi\temp.mps" or "Multi\" + GUID + ".mps" under the save folder.
std::string SavePath(const char* name) { return g_gameFolder.get() + texts::kSaveFolderPrefix.c_str() + name; }

}  // namespace

S3RE_METHOD(0x0050af70, CLogicThread::CommitMultiplayerSave);
S3RE_METHOD(0x0050b3c0, CLogicThread::DiscardMultiplayerTempSave);

// Ends a multiplayer save once every player has saved: the temporary file becomes the game's own save file, replacing
// an older one.
std::uint32_t CLogicThread::CommitMultiplayerSave() {
    char* guidText = FormatGameGuid();
    const std::string target =
        SavePath(texts::kMultiFolderPrefix.c_str()) + OrEmpty(guidText) + texts::kMultiplayerSaveExtension.c_str();
    FreeUniqueNumberText(&guidText);

    RemoveFile(target.c_str());
    const std::string tempPath = SavePath(texts::kMultiplayerSaveName.c_str());
    const bool moved = MoveFileTo(tempPath.c_str(), target.c_str()) != 0;
    return moved ? 1 : 0;
}

// Rolls a failed multiplayer save back by deleting the temporary file.
std::uint32_t CLogicThread::DiscardMultiplayerTempSave() {
    const bool deleted = RemoveFile(SavePath(texts::kMultiplayerSaveName.c_str()).c_str()) != 0;
    return deleted ? 1 : 0;
}

}  // namespace s3re::game
