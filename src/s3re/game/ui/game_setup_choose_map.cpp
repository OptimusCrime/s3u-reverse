// Menus::priv::CGameSetupDialog::OnChooseMap (0x004878b0;
// Dirk\netdialogs.cpp, b3-part9). thiscall (sender) ret 4: the functor of
// the map image button. EAX: UpdateControls'.
//
//   ReadControls 0x488ac0; a CMapSelectDialog (operator new 0x26bc;
//     constructor 0x47fea0 (+0xc8, the drawing thread +0xc0, +0x31b7 == 0,
//     1); operator delete when it throws, EH state 0); no dialog:
//     ThrowOutOfMemory("lpDialog", netdialogs.cpp, 3006);
//   SetCurrentMap 0x481ae0 (folder +0x3220, name +0x3230, the map file
//     +0x31b0); RunModalDialog 0x496cd0 on the drawing thread;
//   result 2 (OK): GetSelectedMap 0x481e90 (+0x3220, +0x3230, +0x31b4,
//     &+0x31b0);
//     - the folder equals "Save\Multi" (g_mapDirSavedMulti, the inlined
//       compare): OnOk 0x488300 (this's element);
//     - else: the player count +0x31c0 = chunk 1's +0xc (GetChunk 0x4a60f0
//       / ReleaseChunk 0x4a6310 on the map file); +0x31e1 = some of the
//       chunk 2 players (0x2d apart from +8) is an Amazon (3); the team
//       setup dictionary +0x3254 cleared (WCSkipNonTempBase::clear
//       0x60bd80); each chunk 3 (index 0, 1, ... until none) gives a pair
//       {index, its name (the text at +8)} inserted (base_insert 0x60bbe0;
//       the strings through the inlined string(const char*) and
//       substr_default 0x408cc0, their allocator bytes the chunk pointer's
//       low byte as in the original); +0x31b5 = +0x31b6 = +0x31b4 != 0;
//       +0x31b8 = 0 with team setups (+0x32c8), else 1; +0x31bc = 1 when
//       +0x31b8 is 1 and (+0x31b7 or not byte +0x15c of +0xc4's object),
//       else 0; ApplyTeamSetup 0x48a150;
//   otherwise: GetSelectedMap the same; when the sender is this's
//     element: PostCommand 0x416140 (1, 0) on it;
//   the map name text +0x2ec: SetText 0x41c810 of a copy of +0x3230 (by
//     value; its allocator byte is the low byte of its stack address in
//     the original, ours 0); the dialog deleted (its element's slot 0
//     with 1); UpdateControls 0x488dc0.
// Unwinding: the dialog's memory freed when its constructor throws (state
// 0); the string temporaries of the chunk 3 loop are not (msvc6/string.h).

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kReadControls = 0x00488ac0;    // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kOnOk = 0x00488300;            // CGameSetupDialog::OnOk(sender)
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;  // CGameSetupDialog::UpdateControls
constexpr std::uintptr_t kApplyTeamSetup = 0x0048a150;  // CGameSetupDialog::ApplyTeamSetup
constexpr std::uintptr_t kMapSelectConstruct = 0x0047fea0;  // CMapSelectDialog::CMapSelectDialog
constexpr std::uintptr_t kSetCurrentMap = 0x00481ae0;       // CMapSelectDialog::SetCurrentMap
constexpr std::uintptr_t kGetSelectedMap = 0x00481e90;      // CMapSelectDialog::GetSelectedMap
constexpr std::uintptr_t kRunModalDialog = 0x00496cd0;      // Menus::CDrawThread::RunModalDialog
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kMapGetChunk = 0x004a60f0;         // Dirk::CMapFile::GetChunk
constexpr std::uintptr_t kMapReleaseChunk = 0x004a6310;     // Dirk::CMapFile::ReleaseChunk
constexpr std::uintptr_t kDictClear = 0x0060bd80;           // WCSkipNonTempBase::clear
constexpr std::uintptr_t kDictInsert = 0x0060bbe0;          // WCSkipNonTempBase::base_insert(pair*)
constexpr std::uintptr_t kStringTidy = 0x00402170;          // std::string::_Tidy(built)
constexpr std::uintptr_t kAssignChars = 0x004021c0;         // std::string::assign(const char*, n)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;        // std::string::assign(const string&, pos, n)
constexpr std::uintptr_t kSubstrDefault = 0x00408cc0;       // string(const string&, pos, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;         // std::string::erase(pos, n)
constexpr std::uintptr_t kPostCommand = 0x00416140;         // CScreenElement::PostCommand
constexpr std::uintptr_t kStaticSetText = 0x0041c810;       // CStaticText::SetText (string by value)

constexpr std::size_t kGraphics = 0xc4;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kParent = 0xc8;
constexpr std::size_t kMapNameText = 0x2ec;
constexpr std::size_t kMapFile = 0x31b0;
constexpr std::size_t kSelectedFlag = 0x31b4;
constexpr std::size_t kFlag31b5 = 0x31b5;
constexpr std::size_t kFlag31b6 = 0x31b6;
constexpr std::size_t kMultiplayer = 0x31b7;  // the constructor gets its negation
constexpr std::size_t kTeamMode = 0x31b8;
constexpr std::size_t kTeamFlag = 0x31bc;
constexpr std::size_t kPlayerCount = 0x31c0;
constexpr std::size_t kHasAmazons = 0x31e1;
constexpr std::size_t kFolder = 0x3220;
constexpr std::size_t kName = 0x3230;
constexpr std::size_t kTeamSetups = 0x3254;
constexpr std::size_t kTeamSetupCount = 0x32c8;
constexpr std::size_t kGraphicsFlag15c = 0x15c;

constexpr std::uint32_t kMapSelectBytes = 0x26bc;
constexpr std::int32_t kOutOfMemoryLine = 3006;
constexpr std::uint32_t kResultOk = 2;
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkPlayers = 2;
constexpr std::uint32_t kChunkTeamSetup = 3;
constexpr std::size_t kMapInfoPlayers = 0xc;
constexpr std::size_t kPlayerRace = 0x8;
constexpr std::size_t kPlayerBytes = 0x2d;
constexpr std::uint32_t kRaceAmazons = 3;
constexpr std::size_t kTeamSetupName = 0x8;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kCommandCancel = 1;

struct TeamSetupPair {
    std::uint32_t index;
    String name;
};

String* Str(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<String*>(self + offset); }
std::uint32_t MapFile(std::uintptr_t self) { return Field(self, kMapFile); }

// This dialog's CScreenElement (0 for a null this, as the original checks).
std::uintptr_t Element(std::uintptr_t self) { return self == 0 ? 0 : ElementAt(self + 4); }

// The inlined compare of the folder with "Save\Multi".
bool IsSavedMultiFolder(std::uintptr_t self) {
    const String* folder = Str(self, kFolder);
    const String& saved = g_mapDirSavedMulti.get();
    const char* savedText = saved.ptr != nullptr ? saved.ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
    const std::uint32_t n = folder->len < saved.len ? folder->len : saved.len;
    if (n != 0 && std::memcmp(folder->ptr, savedText, n) != 0) {
        return false;
    }
    return folder->len == saved.len;
}

void ReadPlayers(std::uintptr_t self) {
    const std::uint32_t info = CallThis(kMapGetChunk, MapFile(self), kChunkMapInfo, 0u);
    Field(self, kPlayerCount) = *reinterpret_cast<const std::uint32_t*>(info + kMapInfoPlayers);
    CallThis(kMapReleaseChunk, MapFile(self), kChunkMapInfo, 0u);
    Byte(self, kHasAmazons) = 0;
    const std::uint32_t players = CallThis(kMapGetChunk, MapFile(self), kChunkPlayers, 0u);
    if (players == 0) {
        return;
    }
    std::int32_t count = Int(self, kPlayerCount);
    if (count > 0) {
        std::uintptr_t race = players + kPlayerRace;
        do {
            if (*reinterpret_cast<const std::uint32_t*>(race) == kRaceAmazons) {
                Byte(self, kHasAmazons) = 1;
            }
            race += kPlayerBytes;
        } while (--count != 0);
    }
    CallThis(kMapReleaseChunk, MapFile(self), kChunkPlayers, 0u);
}

// An empty string with the given allocator byte (_Tidy(false)).
void StartEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    CallThis(kStringTidy, s, 0u);
}

void AddTeamSetup(std::uintptr_t self, std::uint32_t chunk, std::uint32_t index) {
    const char* text = reinterpret_cast<const char*>(chunk + kTeamSetupName);
    const std::uint8_t allocator = static_cast<std::uint8_t>(chunk);
    String name;
    StartEmpty(&name, allocator);
    if (text != nullptr) {
        String whole;
        String part;
        StartEmpty(&whole, allocator);
        CallThis(kAssignChars, &whole, text, msvc6::detail::Length(text));
        StartEmpty(&part, allocator);
        CallThis(kAssignSubstr, &part, &whole, 0u, kAll);
        CallThis(kAssignSubstr, &name, &part, 0u, msvc6::detail::Npos());
        CallThis(kStringTidy, &part, 1u);
        CallThis(kStringTidy, &whole, 1u);
    }
    TeamSetupPair pair;
    CallThis(kSubstrDefault, &pair.name, &name, 0u, kAll);
    pair.index = index;
    CallThis(kDictInsert, self + kTeamSetups, &pair);
    CallThis(kStringErase, &pair.name, 0u, msvc6::detail::Npos());
    CallThis(kStringTidy, &pair.name, 1u);
    msvc6::detail::Erase(&name, 0, msvc6::detail::Npos());
    CallThis(kStringTidy, &name, 1u);
}

void ReadTeamSetups(std::uintptr_t self) {
    CallThis(kDictClear, self + kTeamSetups);
    std::uint32_t index = 0;
    std::uint32_t chunk;
    do {
        chunk = CallThis(kMapGetChunk, MapFile(self), kChunkTeamSetup, index);
        if (chunk != 0) {
            AddTeamSetup(self, chunk, index);
            CallThis(kMapReleaseChunk, MapFile(self), kChunkTeamSetup, index);
        }
        ++index;
    } while (chunk != 0);
}

void ApplyChosenMap(std::uintptr_t self) {
    ReadPlayers(self);
    ReadTeamSetups(self);
    const std::uint8_t selected = Byte(self, kSelectedFlag) != 0 ? 1 : 0;
    Byte(self, kFlag31b6) = selected;
    Byte(self, kFlag31b5) = selected;
    Field(self, kTeamMode) = Field(self, kTeamSetupCount) != 0 ? 0 : 1;
    Field(self, kTeamFlag) = 0;
    const bool eligible = Byte(self, kMultiplayer) != 0 || Byte(Field(self, kGraphics), kGraphicsFlag15c) == 0;
    if (eligible && Field(self, kTeamMode) == 1) {
        Field(self, kTeamFlag) = 1;
    }
    CallThis(kApplyTeamSetup, self);
}

std::uintptr_t NewMapSelectDialog(std::uintptr_t self) {
    const std::uint32_t memory = CallCdecl(kOperatorNew, kMapSelectBytes);
    if (memory == 0) {
        return 0;
    }
    const std::uint32_t singlePlayer = Byte(self, kMultiplayer) == 0 ? 1u : 0u;
    bool built = false;
    std::uint32_t dialog = 0;
    __try {
        dialog = CallThis(kMapSelectConstruct, memory, Field(self, kParent), Field(self, kDrawThread), singlePlayer, 1u);
        built = true;
    } __finally {
        if (!built) {
            CallCdecl(kOperatorDelete, memory);
        }
    }
    return dialog;
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnChooseMap(std::uintptr_t self, void* edx, std::uintptr_t sender);
using OnChooseMapFn = decltype(&CGameSetupDialog_OnChooseMap);

S3RE_HOOK_UNVERIFIED(0x004878b0, CGameSetupDialog_OnChooseMap, OnChooseMapFn, Original_CGameSetupDialog_OnChooseMap,
                     CGameSetupDialog_OnChooseMap);

// Purpose: Opens the map selection dialog from the game setup screen and,
// when the player picks a map, takes over its players and team setups.
std::uint32_t __fastcall CGameSetupDialog_OnChooseMap(std::uintptr_t self, void*, std::uintptr_t sender) {
    CallThis(kReadControls, self);
    const std::uintptr_t dialog = NewMapSelectDialog(self);
    if (dialog == 0) {
        using ThrowFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line);
        reinterpret_cast<ThrowFn>(kThrowOutOfMemory)(texts::kLpDialog.c_str(), texts::kNetdialogsFile.c_str(),
                                                     kOutOfMemoryLine);
    }
    CallThis(kSetCurrentMap, dialog, Str(self, kFolder), Str(self, kName), Field(self, kMapFile));
    const std::uint32_t result = CallThis(kRunModalDialog, Field(self, kDrawThread), dialog);
    CallThis(kGetSelectedMap, dialog, Str(self, kFolder), Str(self, kName), self + kSelectedFlag, self + kMapFile);
    if (result == kResultOk) {
        if (IsSavedMultiFolder(self)) {
            CallThis(kOnOk, self, Element(self));
        } else {
            ApplyChosenMap(self);
        }
    } else if (sender == Element(self)) {
        CallThis(kPostCommand, ElementAt(self + 4), kCommandCancel, 0u);
    }
    String argument{};
    CallThis(kAssignSubstr, &argument, Str(self, kName), 0u, kAll);
    using SetTextFn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, String);
    reinterpret_cast<SetTextFn>(kStaticSetText)(self + kMapNameText, nullptr, argument);
    if (dialog != 0) {
        CallVirtual(ElementAt(dialog + 4), 0, 1u);
    }
    return CallThis(kUpdateControls, self);
}

}  // namespace s3re::game
