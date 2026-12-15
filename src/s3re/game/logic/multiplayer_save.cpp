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
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void* __fastcall GameSettings_GameGuid(void* self, void*, std::uint32_t* out);  // framework/misc_helpers.cpp

namespace {

using framework::AssignThroughConstructors;
using framework::CallEraseAndFree;
using framework::EraseAndFree;
using framework::MakeEmpty;
using msvc6::String;

constexpr std::uintptr_t kGameGuid = 0x00437400;  // GameSettings::GameGuid (verified)

constexpr std::uint8_t kAllocator = 0;  // (uninitialized stack bytes in the original)

// The GUID's text from UuidToStringA (null when it gave none); the caller
// frees it with RpcStringFreeA.
char* FormatGameGuid() {
    std::uint32_t guid[4];
    char* text = nullptr;  // (an uninitialized local in the original; UuidToStringA sets it)
    g_importUuidToStringA.get()(S3RE_CALL(kGameGuid, GameSettings_GameGuid)(&g_gameSettings.get(), nullptr, guid),
                                &text);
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

S3RE_HOOK(0x0050af70, CLogicThread_CommitMultiplayerSave, MultiplayerSaveFn, Original_CLogicThread_CommitMultiplayerSave,
          CLogicThread_CommitMultiplayerSave);
S3RE_HOOK(0x0050b3c0, CLogicThread_DiscardMultiplayerTempSave, MultiplayerSaveFn,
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
    g_importRpcStringFreeA.get()(&rpcText);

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
        g_importDeleteFileA.get()(msvc6::detail::CStr(&target));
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
    const bool moved = g_importMoveFileA.get()(msvc6::detail::CStr(&tempPath), msvc6::detail::CStr(&target)) != 0;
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
    g_importRpcStringFreeA.get()(&rpcText);

    // 0x50b49f..0x50b5de: DeleteFileA(g_gameFolder + "Save\" + "Multi\temp.mps").
    String tempName;
    MakeEmpty(&tempName, kAllocator);
    AssignThroughConstructors(&tempName, texts::kMultiplayerSaveName.c_str(), &kAllocator);
    String folder;
    String path;
    SavePath(&folder, &path, &tempName);
    const bool deleted = g_importDeleteFileA.get()(msvc6::detail::CStr(&path)) != 0;
    CallEraseAndFree(&path);
    CallEraseAndFree(&folder);
    CallEraseAndFree(&tempName);
    EraseAndFree(&guidText);  // (inlined erase and _Tidy(true), 0x50b5e3)
    return deleted ? 1 : 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the original and ours on the real file system, under a temporary
// g_gameFolder (%TEMP%\s3re-mpsave-test\), with and without the temporary
// file and an older GUID-named save; compared: the result and which files
// exist afterwards (and the moved file's contents).
// ---------------------------------------------------------------------------

namespace {

class MultiplayerSaveFolder {
public:
    MultiplayerSaveFolder() {
        char buffer[MAX_PATH] = {};
        GetTempPathA(MAX_PATH, buffer);
        folder_ = std::string(buffer) + "s3re-mpsave-test-" + std::to_string(GetCurrentProcessId()) + "\\";
        CreateDirectoryA(folder_.c_str(), nullptr);
        CreateDirectoryA((folder_ + "Save").c_str(), nullptr);
        CreateDirectoryA((folder_ + "Save\\Multi").c_str(), nullptr);
        std::memcpy(&saved_, &g_gameFolder.get(), sizeof(saved_));
        msvc6::String_FromChars(&g_gameFolder.get(), nullptr, folder_.c_str(), static_cast<std::uint32_t>(folder_.size()));
        // The GUID-named file as the game names it.
        std::uint32_t guid[4];
        char* text = nullptr;
        g_importUuidToStringA.get()(S3RE_CALL(kGameGuid, GameSettings_GameGuid)(&g_gameSettings.get(), nullptr, guid), &text);
        guidPath_ = folder_ + "Save\\Multi\\" + (text != nullptr ? text : "") + ".mps";
        g_importRpcStringFreeA.get()(&text);
    }
    ~MultiplayerSaveFolder() {
        Clear();
        msvc6::String_Destroy(&g_gameFolder.get(), nullptr);
        std::memcpy(&g_gameFolder.get(), &saved_, sizeof(saved_));
        RemoveDirectoryA((folder_ + "Save\\Multi").c_str());
        RemoveDirectoryA((folder_ + "Save").c_str());
        RemoveDirectoryA(folder_.c_str());
    }
    MultiplayerSaveFolder(const MultiplayerSaveFolder&) = delete;
    MultiplayerSaveFolder& operator=(const MultiplayerSaveFolder&) = delete;

    std::string TempPath() const { return folder_ + "Save\\Multi\\temp.mps"; }
    const std::string& GuidPath() const { return guidPath_; }

    void Clear() const {
        DeleteFileA(TempPath().c_str());
        DeleteFileA(guidPath_.c_str());
    }
    // State 0..3: bit 0 the temporary file exists, bit 1 an older save.
    void Prepare(int state) const {
        Clear();
        if ((state & 1) != 0) {
            Write(TempPath(), "temporary");
        }
        if ((state & 2) != 0) {
            Write(guidPath_, "older save");
        }
    }
    // Which files exist and what they hold.
    std::string Describe() const { return "temp=" + Read(TempPath()) + " guid=" + Read(guidPath_); }

private:
    static void Write(const std::string& path, const char* text) {
        if (FILE* f = std::fopen(path.c_str(), "wb")) {
            std::fputs(text, f);
            std::fclose(f);
        }
    }
    static std::string Read(const std::string& path) {
        FILE* f = std::fopen(path.c_str(), "rb");
        if (f == nullptr) {
            return "(none)";
        }
        char buffer[64] = {};
        const std::size_t n = std::fread(buffer, 1, sizeof(buffer) - 1, f);
        std::fclose(f);
        return std::string(buffer, n);
    }

    std::string folder_;
    std::string guidPath_;
    msvc6::String saved_;
};

void CompareMultiplayerSave(test::Context& ctx, MultiplayerSaveFn original, MultiplayerSaveFn candidate) {
    MultiplayerSaveFolder folder;
    for (int state = 0; state < 4; ++state) {
        folder.Prepare(state);
        const std::uint32_t expected = original(nullptr, nullptr) & 0xff;
        const std::string expectedFiles = folder.Describe();
        folder.Prepare(state);
        const std::uint32_t actual = candidate(nullptr, nullptr) & 0xff;
        const std::string actualFiles = folder.Describe();
        if (!S3RE_EXPECT_EQ(expected, actual) || !S3RE_EXPECT(expectedFiles == actualFiles)) {
            ctx.Fail(__FILE__, __LINE__, "  state %d: files %s / %s", state, expectedFiles.c_str(), actualFiles.c_str());
            return;
        }
    }
}

// Wrong: deletes the temporary file instead of moving it.
std::uint32_t __fastcall WrongCommit(CLogicThread* self, void* edx) {
    return CLogicThread_DiscardMultiplayerTempSave(self, edx);
}

// Wrong: the result inverted.
std::uint32_t __fastcall WrongDiscard(CLogicThread* self, void* edx) {
    return CLogicThread_DiscardMultiplayerTempSave(self, edx) ^ 1;
}

}  // namespace

S3RE_TEST(CLogicThread_CommitMultiplayerSave_MatchesOriginal) {
    CompareMultiplayerSave(ctx, Original_CLogicThread_CommitMultiplayerSave, &CLogicThread_CommitMultiplayerSave);
}

S3RE_TEST(CLogicThread_DiscardMultiplayerTempSave_MatchesOriginal) {
    CompareMultiplayerSave(ctx, Original_CLogicThread_DiscardMultiplayerTempSave,
                           &CLogicThread_DiscardMultiplayerTempSave);
}

S3RE_TEST(CLogicThread_MultiplayerSave_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareMultiplayerSave(probe, Original_CLogicThread_CommitMultiplayerSave, &WrongCommit);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareMultiplayerSave(probe, Original_CLogicThread_DiscardMultiplayerTempSave, &WrongDiscard);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
