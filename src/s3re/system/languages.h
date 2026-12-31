#pragma once

// Texts and languages as our C runtime (msvc6/host_crt_*.cpp) asks the system
// about them: code pages, kinds of characters, the user's way of writing. A
// language is Windows' number for it, a wide character has 16 bits.

#include <cstdint>

namespace s3re {

// From a code page to wide characters. `count` -1: up to and with the zero. Returns how many
// (`size` 0: how many it would be), 0 on failure. `strict`: an unknown character is a failure.
int BytesToWide(std::uint32_t codePage, bool strict, const char* text, int count, char16_t* wide, int size);
// And back; `composed`: a letter and its accent may be two characters in the wide text.
// `replaced`: whether a character was not in the code page.
int WideToBytes(std::uint32_t codePage, bool composed, const char16_t* wide, int count, char* text, int size,
                bool* replaced);
bool LastTextWasTooLong();  // why one of the functions here returned 0

struct CodePage {
    std::uint32_t largestCharacter;  // bytes
    std::uint8_t leadBytes[12];      // of two-byte characters: pairs first, last, until a zero
};
bool DescribeCodePage(std::uint32_t number, CodePage* page);
bool IsCodePageKnown(std::uint32_t number);
std::uint32_t WindowsCodePage();
std::uint32_t DosCodePage();

// The C1_* bits of each character: 1 upper case, 2 lower case, ...
bool CharacterKinds(const char16_t* wide, int count, std::uint16_t* kinds);

enum class LetterCase { Lower, Upper };
// Returns how many characters, 0 on failure.
int ChangeCase(std::uint32_t language, LetterCase to, const char16_t* wide, int count, char16_t* changed, int size);

// 1: a comes first, 2: the same, 3: b comes first, 0: failure.
constexpr int kTextComesFirst = 1;
constexpr int kTextsEqual = 2;
constexpr int kTextComesLater = 3;
int CompareTexts(std::uint32_t language, std::uint32_t flags, const char16_t* a, int lengthA, const char16_t* b,
                 int lengthB);

std::uint32_t UserLanguage();
bool IsLanguageInstalled(std::uint32_t language);

// What a language has a text for (Windows' LCTYPE numbers).
enum class LanguageItem : std::uint32_t {
    Thousands = 0x0f,
    Decimal = 0x0e,
    Grouping = 0x10,
    DosCodePage = 0x0b,
    ShortDate = 0x1f,
    LongDate = 0x20,
    Morning = 0x28,
    Afternoon = 0x29,
    FirstDay = 0x2a,  // Monday; the others follow
    FirstShortDay = 0x31,
    FirstMonth = 0x38,
    FirstShortMonth = 0x44,
    EnglishLanguage = 0x1001,
    EnglishCountry = 0x1002,
    TimeFormat = 0x1003,
    WindowsCodePage = 0x1004,
};
// With the zero at its end; how many characters, 0 on failure.
int LanguageText(std::uint32_t language, LanguageItem item, char16_t* wide, int size);
int LanguageText(std::uint32_t language, LanguageItem item, char* text, int size);

}  // namespace s3re
