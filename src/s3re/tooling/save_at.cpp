// --save-at <tick> --save-dir <folder> (S3RE_SAVE_AT, S3RE_SAVE_DIR): the
// game saves itself during a run, through its own save code, into a folder
// of ours instead of Settlers3Ultimate\Save (tools/check_save_during_run.py
// compares the files of the original and ours and loads them back).
//
// At the first logic step that ends with g_gameTick >= <tick> (counted from
// the savegame's start tick with --load-save, as --exit-after-ticks; on the logic
// thread, after the step, in original mode too) the tooling does what the
// save menu of ProcessEvents (events_message_menus.cpp) and the multiplayer
// save commands do, calling the game's functions at their S3.EXE addresses
// (so ours in ours mode, the original's with --original):
//   1. CLogicThread::SaveGameToSlot 0x50ac40 (single player, slot 3):
//      "Save\slot 3.sav";
//   2. CLogicThread::ReadSaveSlotInfo 0x50b670 for the eight slots, as the
//      save menu does to show their captions (label, race, date: logged;
//      the date is the save's time() and differs between runs);
//   3. SaveGameToSlot (multiplayer): "Save\Multi\temp.mps", then
//      CLogicThread::CommitMultiplayerSave 0x50af70 (as message 0xf8):
//      renamed to "Save\Multi\<game GUID>.mps";
//   4. SaveGameToSlot (multiplayer) again, then
//      CLogicThread::DiscardMultiplayerTempSave 0x50b3c0 (as message 0xf9):
//      temp.mps deleted again.
// Every result is logged ("save-at:" lines).
//
// The redirection: all these functions build their paths from g_gameFolder
// (0x7a7c80, a std::string: the folder prefix of the game's files). For the
// time of the calls it holds <folder>\ (a string of the game's own string
// code, the original's object put back afterwards, as the in-process tests
// do: save_game_tests.cpp), so nothing is written to or read from the
// game's Save folder. Other threads don't build paths during a running game
// (graphics, sounds and texts are loaded before it starts); the check also
// verifies that Settlers3Ultimate\Save did not change.
//
// Side effects on the game: none on the simulation (SaveGame and the slot
// reader only read the world). ReadSaveSlotInfo's chunk cache draws CRT
// rand() numbers on the logic thread (skip-list levels,
// re/file_formats.md), which the map effects' delays also use: identically
// in both modes.

#include "game/call.h"
#include "system/environment_variables.h"
#include "system/files.h"
#include "tooling/save_at.h"

#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "log.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace s3re::tooling {

namespace {

using U = std::uint32_t;
using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kSaveGameToSlot = S3RE_CODE(0x0050ac40, CLogicThread_SaveGameToSlot);              // (multiplayer, slot) -> AL
S3RE_CODE_CONSTANT std::uintptr_t kReadSaveSlotInfo = S3RE_CODE(0x0050b670, CLogicThread_ReadSaveSlotInfo);            // (slot, unused, label, race, date) -> AL
S3RE_CODE_CONSTANT std::uintptr_t kCommitMultiplayerSave = S3RE_CODE(0x0050af70, CLogicThread_CommitMultiplayerSave);       // () -> AL
S3RE_CODE_CONSTANT std::uintptr_t kDiscardMultiplayerTempSave = S3RE_CODE(0x0050b3c0, CLogicThread_DiscardMultiplayerTempSave);  // () -> AL
S3RE_CODE_CONSTANT std::uintptr_t kStringFromChars = S3RE_CODE(0x00401a10, String_FromChars);             // std::string(const char*, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);               // ~std::string

constexpr U kSinglePlayer = 0;
constexpr U kMultiplayer = 1;
constexpr U kSaveSlot = 3;
constexpr U kSlots = 8;

// S3RE_SAVE_AT, or 0 if unset.
U SaveAtTick() {
    static const U value = [] {
        char text[32] = {};
        const std::uint32_t length = LauncherOption("S3RE_SAVE_AT", text, sizeof(text));
        return (length > 0 && length < sizeof(text)) ? static_cast<U>(std::strtoul(text, nullptr, 10)) : 0U;
    }();
    return value;
}

// S3RE_SAVE_DIR with a trailing backslash, or "" if unset.
std::string SaveFolder() {
    char text[260] = {};
    const std::uint32_t length = LauncherOption("S3RE_SAVE_DIR", text, sizeof(text));
    if (length == 0 || length >= sizeof(text)) {
        return {};
    }
    std::string folder(text);
    if (folder.back() != '\\' && folder.back() != '/') {
        folder += '\\';
    }
    return folder;
}

bool g_done = false;  // only touched by the logic thread

void MakeString(String* self, const char* text) {
    using Fn = String*(__fastcall*)(String*, void*, const char*, U);
    reinterpret_cast<Fn>(kStringFromChars)(self, nullptr, text, static_cast<U>(std::strlen(text)));
}

void DestroyString(String* self) {
    using Fn = void(__fastcall*)(String*, void*);
    reinterpret_cast<Fn>(kStringDestroy)(self, nullptr);
}

const char* Text(const String& s) {
    return s.ptr != nullptr ? s.ptr : "";
}

// g_gameFolder pointed at `folder` while the object lives.
class RedirectedGameFolder {
public:
    explicit RedirectedGameFolder(const std::string& folder) {
        std::memcpy(&saved_, &game::g_gameFolder.get(), sizeof(saved_));
        MakeString(&game::g_gameFolder.get(), folder.c_str());
    }
    ~RedirectedGameFolder() {
        DestroyString(&game::g_gameFolder.get());
        std::memcpy(&game::g_gameFolder.get(), &saved_, sizeof(saved_));
    }
    RedirectedGameFolder(const RedirectedGameFolder&) = delete;
    RedirectedGameFolder& operator=(const RedirectedGameFolder&) = delete;

private:
    String saved_{};
};

U Low8(U value) {
    return value & 0xff;
}

U SaveToSlot(game::CLogicThread* self, U multiplayer, U slot) {
    using Fn = U(__fastcall*)(game::CLogicThread*, void*, U, U);
    return Low8(reinterpret_cast<Fn>(kSaveGameToSlot)(self, nullptr, multiplayer, slot));
}

U CallNoArgs(game::CLogicThread* self, std::uintptr_t address) {
    using Fn = U(__fastcall*)(game::CLogicThread*, void*);
    return Low8(reinterpret_cast<Fn>(address)(self, nullptr));
}

void LogSlotInfos(game::CLogicThread* self) {
    using Fn = U(__fastcall*)(game::CLogicThread*, void*, U, U, String*, String*, String*);
    for (U slot = 1; slot <= kSlots; ++slot) {
        String label{}, race{}, date{};
        MakeString(&label, "");
        MakeString(&race, "");
        MakeString(&date, "");
        const U valid = Low8(reinterpret_cast<Fn>(kReadSaveSlotInfo)(self, nullptr, slot, 0, &label, &race, &date));
        S3RE_LOG("save-at: slot %u: valid %u, label \"%s\", race \"%s\", date \"%s\"", slot, valid, Text(label),
                 Text(race), Text(date));
        DestroyString(&date);
        DestroyString(&race);
        DestroyString(&label);
    }
}

// The tick --save-at counts from: 0 for a new game, the first tick seen for
// a game loaded with --load-save (as --exit-after-ticks).
U TickBase(U tick) {
    static const U base = HasLauncherOption("S3RE_LOAD_SAVE") ? tick : 0;
    return base;
}

}  // namespace

void SaveIfDue(game::CLogicThread* self) {
    const U at = SaveAtTick();
    if (at == 0 || g_done || self->world == nullptr) {
        return;
    }
    const U base = TickBase(game::g_gameTick);
    if (game::g_gameTick - base < at) {
        return;
    }
    g_done = true;
    const std::string folder = SaveFolder();
    if (folder.empty()) {
        S3RE_LOG("save-at: no S3RE_SAVE_DIR; not saving (the game's Save folder is never used)");
        return;
    }
    CreateFolder(folder.c_str(), nullptr);
    S3RE_LOG("save-at: tick %lu (%lu after %lu): saving into %s", static_cast<unsigned long>(game::g_gameTick),
             static_cast<unsigned long>(game::g_gameTick - base), static_cast<unsigned long>(base), folder.c_str());
    RedirectedGameFolder redirect(folder);
    const U saved = SaveToSlot(self, kSinglePlayer, kSaveSlot);
    S3RE_LOG("save-at: SaveGameToSlot(single player, slot %u) = %u", kSaveSlot, saved);
    LogSlotInfos(self);
    const U multi = SaveToSlot(self, kMultiplayer, 0);
    const U committed = CallNoArgs(self, kCommitMultiplayerSave);
    S3RE_LOG("save-at: SaveGameToSlot(multiplayer) = %u, CommitMultiplayerSave = %u", multi, committed);
    const U multi2 = SaveToSlot(self, kMultiplayer, 0);
    const U discarded = CallNoArgs(self, kDiscardMultiplayerTempSave);
    S3RE_LOG("save-at: SaveGameToSlot(multiplayer) = %u, DiscardMultiplayerTempSave = %u", multi2, discarded);
    S3RE_LOG("save-at: done");
}

}  // namespace s3re::tooling
