// The multiplayer savegame's two-step save (Volker\GameDataSave.cpp):
//
// CLogicThread::CommitMultiplayerSave (0x0050af70), thiscall, no arguments,
// returns a bool in AL. ExecuteCommands' message 0xf8 (every player has
// saved into its temporary file) calls it. It names the file after the
// game's GUID: g_gameFolder + "Save\" + "Multi\" + <GUID text> + ".mps",
// deletes that file (DeleteFileA, result ignored) and renames
// g_gameFolder + "Save\" + "Multi\temp.mps" to it (MoveFileA); the result is
// MoveFileA's success.
//
// CLogicThread::DiscardMultiplayerTempSave (0x0050b3c0), thiscall, no
// arguments, returns a bool in AL. ExecuteCommands' message 0xf9 (a player's
// save failed) calls it: DeleteFileA(g_gameFolder + "Save\" + "Multi\temp.mps");
// the result is its success. It formats the GUID text too and never uses it.
//
// Both build the GUID text with GameSettings::GameGuid (0x437400, verified)
// on g_gameSettings, UuidToStringA and RpcStringFreeA, copied into a string
// (or "" when UuidToStringA gave no text). The strings are built through the
// MSVC 6 string members exactly as the original's inlined code does (the
// same temporaries, so the same heap blocks and the same order of
// operator new/delete); the comments name the members the original calls.

#include "game/call.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "system/files.h"
#include "system/program.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using msvc6::String;

// The GUID's text from UuidToStringA (null when it gave none); the caller
// frees it with RpcStringFreeA.
char* FormatGameGuid() {
    std::uint32_t guid[4];
    char* text = nullptr;  // (an uninitialized local in the original; UuidToStringA sets it)
    TextOfUniqueNumber(g_gameSettings->GameGuid(guid), &text);
    return text;
}

// "Multi\temp.mps" or "Multi\" + GUID + ".mps" under the save folder:
// g_gameFolder + "Save\" (0x401c70), then + name (0x4077f0).
String SavePath(const char* name) { return g_gameFolder.get() + texts::kSaveFolderPrefix.c_str() + name; }

}  // namespace

S3RE_METHOD(0x0050af70, CLogicThread::CommitMultiplayerSave);
S3RE_METHOD(0x0050b3c0, CLogicThread::DiscardMultiplayerTempSave);

// Purpose: Ends a multiplayer save once every player has saved: the
// temporary file "Save\Multi\temp.mps" becomes the game's own save file
// (named after the game's GUID), replacing an older one.
std::uint32_t CLogicThread::CommitMultiplayerSave() {
    char* guidText = FormatGameGuid();
    const String target =
        SavePath(texts::kMultiFolderPrefix.c_str()) + OrEmpty(guidText) + texts::kMultiplayerSaveExtension.c_str();
    FreeUniqueNumberText(&guidText);

    RemoveFile(target.c_str());
    const String tempPath = SavePath(texts::kMultiplayerSaveName.c_str());
    const bool moved = MoveFileTo(tempPath.c_str(), target.c_str()) != 0;
    return moved ? 1 : 0;
}

// Purpose: Rolls a failed multiplayer save back by deleting the temporary
// file "Save\Multi\temp.mps".
std::uint32_t CLogicThread::DiscardMultiplayerTempSave() {
    const bool deleted = RemoveFile(SavePath(texts::kMultiplayerSaveName.c_str()).c_str()) != 0;
    return deleted ? 1 : 0;
}

}  // namespace s3re::game
