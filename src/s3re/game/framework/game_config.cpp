// Members of the game's configuration object (g_config 0x7a7af0, struct
// GameConfig in game/globals.h; Dirk\DGlobals.cpp). Not a polymorphic
// class, so the name is ours. All thiscall unless noted; the getters are
// followed by nop padding, which Detours uses (CLAUDE.md, "Detours and
// tiny functions").
//
// GameConfig::LobbyValue68 (0x00413b60): () -> the dword at +0x68.
// GameConfig::SetLobbyValue68 (0x00413b70): (value) ret 4: +0x68 = value;
//   EAX = value. Callers: the lobby dialogs.
// GameConfig::GetLobbyPair148 (0x00413b80): (a*, b*) ret 8: *a = +0x148,
//   *b = +0x14c. EAX = the +0x14c value. Caller: CLobbyDialog's constructor.
// GameConfig::SetLobbyPair148 (0x00413ba0): (a, b) ret 8: +0x148 = a,
//   +0x14c = b. EAX = a. Caller: Lobby_sub_448960.
// GameConfig::HasMissionCD (0x00413bc0), HasAmazons (0x00413bd0),
//   GfxGroup61 (0x00413be0): () -> the byte at +0x150 / +0x158 / +0x159 in
//   AL (the rest of EAX is the caller's; ours zero-extends: every caller
//   tests AL or passes it on as a byte, checked for 0x413be0's callers in
//   CGraphicsData::Open and PathIndexForFileKind).
// GameConfig::CampaignMissionCD (0x00413bf0): (mission) ret 4, ECX unused:
//   3 for missions below 24, 4 below 48, else 5. The callers (CCampaignDialog,
//   CDrawThread::SetActualScreen / OnGameEnded) pass the result to
//   CDrawThread::PromptForCD 0x497040 as the CD to ask for, so probably the
//   CD a campaign mission is on (the base game, the Mission CD, the Quest of
//   the Amazons).
// GameConfig::StartMap (0x00413c20): (std::string* out) ret 4: out = a copy
//   of the string at +0x15c (the copy constructor inlined: the allocator
//   byte is the low byte of `out`, as in the original's stack slot, then
//   assign(x, 0, npos)). EAX = out. Callers: CDrawThread::OnStart / Update,
//   which pass it to GameSettings 0x431ab0, so probably the map to start.
// GameConfig::ClearStartMap (0x00413d50): () the string at +0x15c =
//   "" (assign_cstr_or_empty 0x413d70 with 0x7a7868); EAX = its.
// GameConfig::PathIndexForFileKind (0x00414050): (kind) ret 4 on g_config
//   itself (ECX unused, the original loads 0x7a7af0 for GfxGroup61): maps a
//   file kind 1..16 to a path slot through one of two tables, picked by
//   GfxGroup61 0x413be0 (called through its address); other kinds: the
//   DGlobals.cpp assert (Win32::ThrowAssertmentFailed 0x6119b0, "Unknown
//   function", line 0x652 or 0x67a), which throws.

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/replacements.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl Crt_isdigit(std::int32_t c);  // ../msvc6/crt_misc.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;   // Win32::ThrowAssertmentFailed (ours)
constexpr std::uintptr_t kIsDigit = 0x0061f824;                 // the CRT's isdigit

constexpr std::int32_t kFirstMissionCDMission = 24;  // missions 0..23: CD 3
constexpr std::int32_t kSecondMissionCDMission = 48;  // 24..47: CD 4, then 5

// PathIndexForFileKind's two tables (0x4140f4 and 0x414134 dispatch to
// these results), for kinds 1..16.
constexpr std::int32_t kPathSlotDefault[16] = {0, -1, 1, 2, 3, -1, -1, -1, 3, -1, -2, 3, 3, -1, -2, 3};
constexpr std::int32_t kPathSlotGroup61[16] = {4, 4, 5, 5, 4, 4, -3, -3, 4, -3, -3, 4, 4, -3, 4, 4};
constexpr std::int32_t kAssertLineDefault = 0x652;
constexpr std::int32_t kAssertLineGroup61 = 0x67a;

}  // namespace

using ConfigGetterFn = std::uint32_t(__fastcall*)(const GameConfig* self, void* edx);
using ConfigSetFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, std::uint32_t value);
using ConfigSetPairFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, std::uint32_t a, std::uint32_t b);
using ConfigMissionCDFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, std::int32_t mission);
using ConfigStartMapFn = msvc6::String*(__fastcall*)(const GameConfig* self, void* edx, msvc6::String* out);
using ConfigClearFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx);
using ConfigPathIndexFn = std::int32_t(__fastcall*)(const GameConfig* self, void* edx, std::int32_t kind);
using ConfigCheckDigitFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, const char* text);

// Purpose: Reads a configuration value the lobby dialogs use.
std::uint32_t __fastcall GameConfig_LobbyValue68(const GameConfig* self, void*) {
    return self->game_zone_selection;
}

// Purpose: Stores a configuration value the lobby dialogs use.
void __fastcall GameConfig_SetLobbyValue68(GameConfig* self, void*, std::uint32_t value) {
    self->game_zone_selection = value;
}

// Purpose: Gives two configuration values the lobby dialog shows (probably
// remembered between sessions).
std::uint32_t __fastcall GameConfig_GetLobbyPair148(const GameConfig* self, void*, std::uint32_t* a,
                                                    std::uint32_t* b) {
    *a = self->banner_ids[0];
    const std::uint32_t second = self->banner_ids[1];
    *b = second;
    return second;
}

// Purpose: Stores the two configuration values the lobby dialog keeps.
void __fastcall GameConfig_SetLobbyPair148(GameConfig* self, void*, std::uint32_t a, std::uint32_t b) {
    self->banner_ids[0] = a;
    self->banner_ids[1] = b;
}

// Purpose: Reads a configuration flag the main menu and the load dialog
// check. The original only loads AL (see the header).
std::uint32_t __fastcall GameConfig_HasMissionCD(const GameConfig* self, void*) {
    return self->has_mission_cd;
}

// Purpose: Reads a configuration flag (the game settings copy it as their
// "random race may be Amazons" flag; the menus check it too).
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*) {
    return self->has_amazons;
}

// Purpose: Reads the configuration flag that makes the graphics loader load
// GFX group 61 and picks the second path table.
std::uint32_t __fastcall GameConfig_GfxGroup61(const GameConfig* self, void*) {
    return self->gfx_group61;
}

// Purpose: The CD the game asks for before a campaign mission (probably).
std::uint32_t __fastcall GameConfig_CampaignMissionCD(GameConfig*, void*, std::int32_t mission) {
    if (mission < kFirstMissionCDMission) {
        return 3;
    }
    return mission >= kSecondMissionCDMission ? 5 : 4;
}

// Purpose: Gives a copy of the configuration's start map name (probably the
// map given on the command line).
msvc6::String* __fastcall GameConfig_StartMap(const GameConfig* self, void*, msvc6::String* out) {
    // The inlined copy constructor: the allocator byte comes from the
    // argument's stack slot (the low byte of `out`), then _Tidy(false) and
    // assign(x, 0, npos).
    out->allocator = msvc6::AllocatorByteFrom(out);
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    const std::uint32_t npos = g_stringNpos.get();  // read from its static member, as the original does
    out->AssignSubstr(&self->start_map, 0, npos);
    return out;
}

// Purpose: Forgets the start map name once the menu has used it.
void __fastcall GameConfig_ClearStartMap(GameConfig* self, void*) {
    self->start_map.AssignTextOrEmpty(texts::kEmpty);
}

// Purpose: Which of the configured data paths holds the files of a kind
// (maps, savegames, ...); negative values are special slots.
std::int32_t __fastcall GameConfig_PathIndexForFileKind(const GameConfig*, void*, std::int32_t kind) {
    const bool group61 = static_cast<std::uint8_t>(
                             g_config->GfxGroup61()) != 0;
    const std::uint32_t index = static_cast<std::uint32_t>(kind - 1);
    if (index < 16) {
        return group61 ? kPathSlotGroup61[index] : kPathSlotDefault[index];
    }
    S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
        texts::kUnknownFunction, texts::kDGlobalsFile, group61 ? kAssertLineGroup61 : kAssertLineDefault);
    return 0;  // (not reached: the assert throws)
}

// Purpose: Gives a copy of the configuration's serial number (CMainMenu::
// CheckSerialNumber and the lobby read it).
msvc6::String* __fastcall GameConfig_SerialNumber(const GameConfig* self, void*, msvc6::String* out) {
    // The same inlined copy constructor as StartMap's.
    out->allocator = msvc6::AllocatorByteFrom(out);
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    const std::uint32_t npos = g_stringNpos.get();
    out->AssignSubstr(&self->serial, 0, npos);
    return out;
}

// Purpose: Gives a copy of one of the configured data paths (the slot
// PathIndexForFileKind picks; 5 and anything else give the last one).
msvc6::String* __fastcall GameConfig_PathString(const GameConfig* self, void*, msvc6::String* out,
                                                std::uint32_t index) {
    out->allocator = msvc6::AllocatorByteFrom(out);
    constexpr std::uint32_t kLastPath = 5;
    if (index < kLastPath) {
        out->Tidy(0);
    } else {
        out->ptr = nullptr;  // (the last case has _Tidy(false) inlined)
        out->len = 0;
        out->res = 0;
    }
    // n is the constant -1 here, not read from npos.
    out->AssignSubstr(&self->paths[index < kLastPath ? index : kLastPath], 0, 0xffffffffu);
    return out;
}

namespace {

// A dword of one of the serial tables at `index` (any index: the original
// reads past the tables).
std::int32_t SerialTable(const std::int32_t& table, std::int32_t index) {
    return (&table)[index];
}

constexpr std::int32_t kSerialPositions = 12;
constexpr std::int32_t kSerialRow = 10;

}  // namespace

// Purpose: Computes the check digit of a serial number (or of one part of
// it): a Verhoeff-like checksum over the digits; a non-digit starts a second
// sum, the second non-digit ends the text. Returns the digit as a character.
std::uint32_t __fastcall GameConfig_SerialCheckDigit(GameConfig*, void*, const char* text) {
    std::int32_t first = 0;    // the sum before the separator
    std::int32_t second = -1;  // the sum after it (-1: no separator yet)
    std::int32_t separator = -1;
    for (std::int32_t i = 0; text[i] != 0; ++i) {
        const int c = static_cast<signed char>(text[i]);
        if (S3RE_CALL(kIsDigit, msvc6::Crt_isdigit)(c) != 0 && i != separator) {
            // The character code, not the digit, indexes the row (reads
            // past the position table; reproduced).
            const std::int32_t permuted = SerialTable(g_serialPermute.get(), (i % kSerialPositions) * kSerialRow + c);
            if (second >= 0) {
                second = SerialTable(g_serialMultiply.get(), second * kSerialRow + permuted);
            } else {
                first = SerialTable(g_serialMultiply.get(), first * kSerialRow + permuted);
            }
            continue;
        }
        if (separator >= 0 && i != separator) {
            break;
        }
        separator = i;
        second = 0;
    }
    const std::int32_t combined = SerialTable(g_serialInverse.get(), first) * kSerialRow +
                                  SerialTable(g_serialInverse.get(), second);
    const std::int32_t value = SerialTable(g_serialMultiply.get(), combined);
    return static_cast<std::uint32_t>(SerialTable(g_serialFinal.get(), (separator % kSerialPositions) * kSerialRow + value) + '0');
}

S3RE_HOOK(0x00413b60, GameConfig_LobbyValue68, decltype(&GameConfig_LobbyValue68), Original_GameConfig_LobbyValue68,
          GameConfig_LobbyValue68);
S3RE_HOOK(0x00413b70, GameConfig_SetLobbyValue68, decltype(&GameConfig_SetLobbyValue68), Original_GameConfig_SetLobbyValue68,
          GameConfig_SetLobbyValue68);
using ConfigGetPairFn = decltype(&GameConfig_GetLobbyPair148);
S3RE_HOOK(0x00413b80, GameConfig_GetLobbyPair148, ConfigGetPairFn, Original_GameConfig_GetLobbyPair148,
          GameConfig_GetLobbyPair148);
S3RE_HOOK(0x00413ba0, GameConfig_SetLobbyPair148, decltype(&GameConfig_SetLobbyPair148), Original_GameConfig_SetLobbyPair148,
          GameConfig_SetLobbyPair148);
S3RE_HOOK(0x00413bc0, GameConfig_HasMissionCD, decltype(&GameConfig_HasMissionCD), Original_GameConfig_HasMissionCD, GameConfig_HasMissionCD);
S3RE_HOOK(0x00413bd0, GameConfig_HasAmazons, decltype(&GameConfig_HasAmazons), Original_GameConfig_HasAmazons,
          GameConfig_HasAmazons);
S3RE_HOOK(0x00413be0, GameConfig_GfxGroup61, decltype(&GameConfig_GfxGroup61), Original_GameConfig_GfxGroup61, GameConfig_GfxGroup61);
S3RE_HOOK(0x00413bf0, GameConfig_CampaignMissionCD, decltype(&GameConfig_CampaignMissionCD), Original_GameConfig_CampaignMissionCD,
          GameConfig_CampaignMissionCD);
S3RE_HOOK(0x00413c20, GameConfig_StartMap, decltype(&GameConfig_StartMap), Original_GameConfig_StartMap, GameConfig_StartMap);
S3RE_HOOK(0x00413d50, GameConfig_ClearStartMap, decltype(&GameConfig_ClearStartMap), Original_GameConfig_ClearStartMap,
          GameConfig_ClearStartMap);
S3RE_HOOK(0x00414050, GameConfig_PathIndexForFileKind, decltype(&GameConfig_PathIndexForFileKind), Original_GameConfig_PathIndexForFileKind,
          GameConfig_PathIndexForFileKind);
S3RE_HOOK(0x00411a90, GameConfig_SerialNumber, decltype(&GameConfig_SerialNumber), Original_GameConfig_SerialNumber,
          GameConfig_SerialNumber);
using ConfigPathStringFn = decltype(&GameConfig_PathString);
S3RE_HOOK(0x00412b00, GameConfig_PathString, ConfigPathStringFn, Original_GameConfig_PathString, GameConfig_PathString);
S3RE_HOOK(0x00411fd0, GameConfig_SerialCheckDigit, decltype(&GameConfig_SerialCheckDigit), Original_GameConfig_SerialCheckDigit,
          GameConfig_SerialCheckDigit);

}  // namespace s3re::game
