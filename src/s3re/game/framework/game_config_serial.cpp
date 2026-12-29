// The serial number check of the game's configuration (g_config 0x7a7af0;
// Dirk\ConsoleInit.cpp).
//
// GameConfig::IsValidSerial (0x00411d10): (const std::string* serial) ret 4
//   -> AL 1 when the serial is well formed, else 0. Thiscall; ECX is only
//   passed on to SerialCheckDigit 0x411fd0 (which ignores it). The serial
//   must be 24 characters with '-' at 4, 9, 14 and 19 (operator[] const
//   0x414370), differ from each of the three blacklisted serials of the
//   table at 0x697108 (compare(const char*) 0x40a0e0; a null entry is
//   compared as "" through compare(0, length, "", 0) 0x40a140), and carry
//   two check digits: character 6 is the check digit of the characters 5,
//   12, 2, 20, 17, 8, 21, 7, 22 and character 3 that of 16, 0, 10, 11, 18,
//   23, 15, 1, 13. Character 6 is read through operator[] const, the others
//   inline (the buffer + i, or the static empty string 0x6553a0 itself
//   without a buffer). Before returning 1 it converts both digit strings
//   with the CRT's atoi (0x61f39d) and drops the results. Callers:
//   GameConfig::ReadRegistry (App_sub_40d700), CMainMenu::CheckSerialNumber,
//   Lobby_sub_439540. Was App_sub_411d10.

#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/globals.h"

#include <cstdint>
#include <cstring>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl Crt_atoi(const char* text);                                  // ../msvc6/crt_misc.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall GameConfig_SerialCheckDigit(GameConfig* self, void*, const char* text);  // framework/game_config.cpp

namespace {

constexpr std::uint32_t kSerialLength = 24;
constexpr std::uint32_t kDashPositions[] = {4, 9, 14, 19};
constexpr std::uint32_t kBlacklistEntries = 3;
// The characters each check digit covers, in the order they are copied.
constexpr std::uint32_t kFirstPart[] = {5, 12, 2, 20, 17, 8, 21, 7, 22};
constexpr std::uint32_t kSecondPart[] = {16, 0, 10, 11, 18, 23, 15, 1, 13};
constexpr std::uint32_t kFirstCheckPosition = 6;
constexpr std::uint32_t kSecondCheckPosition = 3;

using CheckDigitFn = std::uint32_t(__fastcall*)(const void* self, void* edx, const char* text);
S3RE_CODE_CONSTANT std::uintptr_t kCheckDigit = S3RE_CODE(0x00411fd0, GameConfig_SerialCheckDigit);   // GameConfig::SerialCheckDigit (verified)
constexpr std::uintptr_t kAtoi = 0x0061f39d;         // the CRT's atoi

char SerialChar(const msvc6::String* serial, std::uint32_t pos) {
    return serial->IndexConst(pos)[0];
}

// The inlined operator[] const: the buffer + pos, or the static empty
// string itself (pos ignored) without a buffer.
char InlineChar(const msvc6::String* serial, std::uint32_t pos) {
    return serial->ptr != nullptr ? serial->ptr[pos] : g_stringNullBuffer.get()[0];
}

bool IsBlacklisted(const msvc6::String* serial) {
    for (std::uint32_t i = 0; i < kBlacklistEntries; ++i) {
        const char* entry = g_serialBlacklist.get()[i];
        std::int32_t order;
        if (entry != nullptr) {
            order = serial->CompareText(entry);
        } else {
            // 0x411d8c: the inlined compare("") of a null text.
            const char* empty = g_stringNullBuffer.get();
            order = serial->CompareChars(0, serial->len, empty, static_cast<std::uint32_t>(std::strlen(empty)));
        }
        if (order == 0) {
            return true;
        }
    }
    return false;
}

template <std::size_t N>
void CopyPart(const msvc6::String* serial, const std::uint32_t (&positions)[N], char (&out)[N + 1]) {
    for (std::size_t i = 0; i < N; ++i) {
        out[i] = InlineChar(serial, positions[i]);
    }
    out[N] = 0;
}

}  // namespace

// Purpose: Checks whether a serial number is well formed and not one of the
// blacklisted ones (at startup, in the main menu and in the lobby).
std::uint32_t __fastcall GameConfig_IsValidSerial(GameConfig* self, void*, const msvc6::String* serial) {
    if (serial->len != kSerialLength) {
        return 0;
    }
    for (const std::uint32_t dash : kDashPositions) {
        if (SerialChar(serial, dash) != '-') {
            return 0;
        }
    }
    if (IsBlacklisted(serial)) {
        return 0;
    }
    const char firstCheck = SerialChar(serial, kFirstCheckPosition);
    const char secondCheck = InlineChar(serial, kSecondCheckPosition);
    char firstPart[std::size(kFirstPart) + 1];
    char secondPart[std::size(kSecondPart) + 1];
    CopyPart(serial, kFirstPart, firstPart);
    CopyPart(serial, kSecondPart, secondPart);
    if (static_cast<char>(self->SerialCheckDigit(firstPart)) != firstCheck) {
        return 0;
    }
    if (static_cast<char>(self->SerialCheckDigit(secondPart)) != secondCheck) {
        return 0;
    }
    // 0x411f87: both parts are converted and the results dropped.
    S3RE_CALL(kAtoi, msvc6::Crt_atoi)(firstPart);
    S3RE_CALL(kAtoi, msvc6::Crt_atoi)(secondPart);
    return 1;
}

using IsValidSerialFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, const msvc6::String* serial);
S3RE_HOOK(0x00411d10, GameConfig_IsValidSerial, decltype(&GameConfig_IsValidSerial), Original_GameConfig_IsValidSerial,
          GameConfig_IsValidSerial);

}  // namespace s3re::game
