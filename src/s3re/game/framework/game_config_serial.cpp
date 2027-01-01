// The check of the serial number (the original's Dirk\ConsoleInit.cpp).

#include "game/strings.h"
#include "game/tables.h"
#include "msvc6/format.h"
#include "registration.h"
#include "game/call.h"
#include "game/globals.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kSerialLength = 24;
constexpr std::uint32_t kDashPositions[] = {4, 9, 14, 19};
constexpr std::uint32_t kBlacklistEntries = 3;
// The characters each check digit covers, in the order they are copied.
constexpr std::uint32_t kFirstPart[] = {5, 12, 2, 20, 17, 8, 21, 7, 22};
constexpr std::uint32_t kSecondPart[] = {16, 0, 10, 11, 18, 23, 15, 1, 13};
constexpr std::uint32_t kFirstCheckPosition = 6;
constexpr std::uint32_t kSecondCheckPosition = 3;

char SerialChar(const std::string* serial, std::uint32_t pos) { return (*serial)[pos]; }

char InlineChar(const std::string* serial, std::uint32_t pos) { return (*serial)[pos]; }

bool IsBlacklisted(const std::string* serial) {
    for (std::uint32_t i = 0; i < kBlacklistEntries; ++i) {
        const char* entry = g_serialBlacklist.get()[i];
        if (*serial == OrEmpty(entry)) {
            return true;
        }
    }
    return false;
}

template <std::size_t N>
void CopyPart(const std::string* serial, const std::uint32_t (&positions)[N], char (&out)[N + 1]) {
    for (std::size_t i = 0; i < N; ++i) {
        out[i] = InlineChar(serial, positions[i]);
    }
    out[N] = 0;
}

}  // namespace

// Checks whether a serial number is well formed (24 characters, dashes, two check digits) and not one of the
// blacklisted ones; at startup, in the main menu and in the lobby.
bool GameConfig::IsValidSerial(const std::string* serial) {
    if (serial->size() != kSerialLength) {
        return false;
    }
    for (const std::uint32_t dash : kDashPositions) {
        if (SerialChar(serial, dash) != '-') {
            return false;
        }
    }
    if (IsBlacklisted(serial)) {
        return false;
    }
    const char firstCheck = SerialChar(serial, kFirstCheckPosition);
    const char secondCheck = InlineChar(serial, kSecondCheckPosition);
    char firstPart[std::size(kFirstPart) + 1];
    char secondPart[std::size(kSecondPart) + 1];
    CopyPart(serial, kFirstPart, firstPart);
    CopyPart(serial, kSecondPart, secondPart);
    if (static_cast<char>(SerialCheckDigit(firstPart)) != firstCheck) {
        return false;
    }
    if (static_cast<char>(SerialCheckDigit(secondPart)) != secondCheck) {
        return false;
    }
    msvc6::NumberOf(firstPart);
    msvc6::NumberOf(secondPart);
    return true;
}

S3RE_METHOD(0x00411d10, GameConfig::IsValidSerial);

}  // namespace s3re::game
