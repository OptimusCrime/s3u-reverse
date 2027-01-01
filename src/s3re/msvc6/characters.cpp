#include "msvc6/characters.h"

#include "system/languages.h"

#include <cstdint>

namespace s3re::msvc6 {
namespace {

// The bits of CharacterKinds.
constexpr std::uint16_t kLower = 0x002;
constexpr std::uint16_t kControl = 0x020;
constexpr std::uint16_t kVisible = 0x157;  // a letter, a digit, punctuation, a blank

std::uint16_t KindsOf(char16_t c) {
    std::uint16_t kinds = 0;
    return CharacterKinds(&c, 1, &kinds) ? kinds : std::uint16_t{0};
}

}  // namespace

char16_t WideCharacter(char c) {
    char16_t wide = 0;
    BytesToWide(WindowsCodePage(), true, &c, 1, &wide, 1);
    return wide;
}

std::u16string WideText(std::string_view text) {
    std::u16string wide;
    for (const char c : text) {
        wide += WideCharacter(c);
    }
    return wide;
}

std::string NarrowText(std::u16string_view text) {
    std::string narrow(text.size(), '\0');
    if (!text.empty()) {
        bool replaced = false;
        const auto length = static_cast<int>(text.size());
        // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage): its length goes with it
        WideToBytes(WindowsCodePage(), true, text.data(), length, narrow.data(), length, &replaced);
    }
    return narrow;
}

char UpperCaseOf(char c) {
    const char16_t wide = WideCharacter(c);
    char16_t upper = wide;
    if ((KindsOf(wide) & kLower) == 0 || ChangeCase(UserLanguage(), LetterCase::Upper, &wide, 1, &upper, 1) == 0) {
        return c;
    }
    return NarrowText({&upper, 1})[0];
}

bool IsPrintable(char16_t c) {
    const std::uint16_t kinds = KindsOf(c);
    return (kinds & kVisible) != 0 && (kinds & kControl) == 0;
}

}  // namespace s3re::msvc6
