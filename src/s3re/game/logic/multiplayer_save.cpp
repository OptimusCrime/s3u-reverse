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
// The allocator bytes of the original's strings are uninitialized stack
// bytes, never read; ours pass 0.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/files.h"
#include "system/program.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

using framework::AssignThroughConstructors;
using framework::CallEraseAndFree;
using framework::EraseAndFree;
using framework::MakeEmpty;
using msvc6::String;

constexpr std::uint8_t kAllocator = 0;  // (uninitialized stack bytes in the original)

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
void SavePath(String* folder, String* path, const String* name) {
    msvc6::String_ConcatChars(folder, &g_gameFolder.get(), texts::kSaveFolderPrefix.c_str());
    msvc6::String_ConcatString(path, folder, name);
}

}  // namespace

using MultiplayerSaveFn = std::uint32_t(__fastcall*)(CLogicThread* self, void* edx);
std::uint32_t __fastcall CLogicThread_CommitMultiplayerSave(CLogicThread* self, void* edx);
std::uint32_t __fastcall CLogicThread_DiscardMultiplayerTempSave(CLogicThread* self, void* edx);

S3RE_HOOK(0x0050af70, CLogicThread_CommitMultiplayerSave, decltype(&CLogicThread_CommitMultiplayerSave), Original_CLogicThread_CommitMultiplayerSave,
          CLogicThread_CommitMultiplayerSave);
S3RE_HOOK(0x0050b3c0, CLogicThread_DiscardMultiplayerTempSave, decltype(&CLogicThread_DiscardMultiplayerTempSave),
          Original_CLogicThread_DiscardMultiplayerTempSave, CLogicThread_DiscardMultiplayerTempSave);

// Purpose: Ends a multiplayer save once every player has saved: the
// temporary file "Save\Multi\temp.mps" becomes the game's own save file
// (named after the game's GUID), replacing an older one.
std::uint32_t __fastcall CLogicThread_CommitMultiplayerSave(CLogicThread* /*self*/, void* /*edx*/) {
    // 0x50af8c..0x50b034: the GUID text, in a string built empty (0x407880).
    String guidText;
    msvc6::String_Default(&guidText, nullptr, &kAllocator);
    char* rpcText = FormatGameGuid();
    if (rpcText != nullptr) {
        String copy;  // string(text) 0x407a50, assign(copy, 0, npos) 0x401d60, _Tidy(true)
        msvc6::String_FromText(&copy, nullptr, rpcText, &kAllocator);
        msvc6::String_AssignSubstr(&guidText, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
    } else {
        msvc6::String_AssignChars(&guidText, nullptr, texts::kEmpty.c_str(), 0);
    }
    FreeUniqueNumberText(&rpcText);

    // 0x50b034..0x50b218: delete Save\Multi\<GUID>.mps.
    {
        String multi;  // string "Multi\" (0x407880 and the two constructed temporaries)
        framework::ConstructFromText(&multi, texts::kMultiFolderPrefix.c_str(), &kAllocator);
        String folder;
        String multiFolder;
        SavePath(&folder, &multiFolder, &multi);
        String withGuid;
        msvc6::String_ConcatString(&withGuid, &multiFolder, &guidText);
        String target;
        msvc6::String_ConcatChars(&target, &withGuid, texts::kMultiplayerSaveExtension.c_str());
        RemoveFile(msvc6::detail::CStr(&target));
        CallEraseAndFree(&target);
        CallEraseAndFree(&withGuid);
        CallEraseAndFree(&multiFolder);
        CallEraseAndFree(&folder);
        CallEraseAndFree(&multi);
    }

    // 0x50b21d..0x50b39f: move Save\Multi\temp.mps there. The target is
    // built again the same way, with "Multi\" from string(text, npos)
    // (0x401a10); all strings end with the destructor 0x401b60.
    String multi;
    msvc6::String_FromChars(&multi, nullptr, texts::kMultiFolderPrefix.c_str(), msvc6::detail::Npos());
    String folder;
    String multiFolder;
    SavePath(&folder, &multiFolder, &multi);
    String withGuid;
    msvc6::String_ConcatString(&withGuid, &multiFolder, &guidText);
    String target;
    msvc6::String_ConcatChars(&target, &withGuid, texts::kMultiplayerSaveExtension.c_str());
    String tempName;
    msvc6::String_FromChars(&tempName, nullptr, texts::kMultiplayerSaveName.c_str(), msvc6::detail::Npos());
    String tempFolder;
    String tempPath;
    SavePath(&tempFolder, &tempPath, &tempName);
    const bool moved = MoveFileTo(msvc6::detail::CStr(&tempPath), msvc6::detail::CStr(&target)) != 0;
    msvc6::String_Destroy(&tempPath, nullptr);
    msvc6::String_Destroy(&tempFolder, nullptr);
    msvc6::String_Destroy(&tempName, nullptr);
    msvc6::String_Destroy(&target, nullptr);
    msvc6::String_Destroy(&withGuid, nullptr);
    msvc6::String_Destroy(&multiFolder, nullptr);
    msvc6::String_Destroy(&folder, nullptr);
    msvc6::String_Destroy(&multi, nullptr);
    msvc6::String_Destroy(&guidText, nullptr);
    return moved ? 1 : 0;
}

// Purpose: Rolls a failed multiplayer save back by deleting the temporary
// file "Save\Multi\temp.mps".
std::uint32_t __fastcall CLogicThread_DiscardMultiplayerTempSave(CLogicThread* /*self*/, void* /*edx*/) {
    // 0x50b3d8..0x50b49f: the GUID text (unused), in a string built in place.
    String guidText;
    MakeEmpty(&guidText, kAllocator);
    char* rpcText = FormatGameGuid();
    if (rpcText != nullptr) {
        String copy;  // assign(text, n) 0x4021c0, then assign(copy, 0, npos), _Tidy(true)
        MakeEmpty(&copy, kAllocator);
        msvc6::String_AssignChars(&copy, nullptr, rpcText, msvc6::detail::Length(rpcText));
        msvc6::String_AssignSubstr(&guidText, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
    } else {
        msvc6::String_AssignChars(&guidText, nullptr, texts::kEmpty.c_str(), msvc6::detail::Length(texts::kEmpty.c_str()));
    }
    FreeUniqueNumberText(&rpcText);

    // 0x50b49f..0x50b5de: DeleteFileA(g_gameFolder + "Save\" + "Multi\temp.mps").
    String tempName;
    MakeEmpty(&tempName, kAllocator);
    AssignThroughConstructors(&tempName, texts::kMultiplayerSaveName.c_str(), &kAllocator);
    String folder;
    String path;
    SavePath(&folder, &path, &tempName);
    const bool deleted = RemoveFile(msvc6::detail::CStr(&path)) != 0;
    CallEraseAndFree(&path);
    CallEraseAndFree(&folder);
    CallEraseAndFree(&tempName);
    EraseAndFree(&guidText);  // (inlined erase and _Tidy(true), 0x50b5e3)
    return deleted ? 1 : 0;
}

}  // namespace s3re::game
