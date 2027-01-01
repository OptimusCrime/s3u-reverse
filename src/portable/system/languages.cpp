// Texts and languages (system/languages.h): code page 1252 (Western European, the
// game's) and English names, whatever the system's language is
// (docs/portable_plan.md).

#include "system/languages.h"

#include "platform/platform.h"
#include "system/program.h"
#include "system/texts.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string>

namespace s3re {
namespace portable {
namespace {

constexpr std::uint32_t kErrorInvalidParameter = 87;
constexpr std::uint32_t kErrorTooSmall = 122;
constexpr std::uint32_t kErrorInvalidFlags = 1004;

constexpr std::uint32_t kCodePage = 1252;
constexpr std::uint32_t kOemCodePage = 850;

// Code page 1252 from 0x80 to 0x9f; the rest is Latin-1. (The five unused
// ones stand for themselves, as in Windows.)
constexpr char16_t kHigh[32] = {0x20ac, 0x81,   0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160,
                                0x2039, 0x0152, 0x8d,   0x017d, 0x8f,   0x90,   0x2018, 0x2019, 0x201c, 0x201d, 0x2022,
                                0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0x9d,   0x017e, 0x0178};

int NarrowOf(char32_t c) {
    if (c < 0x80 || (c >= 0xa0 && c < 0x100)) {
        return static_cast<int>(c);
    }
    const auto* const found = std::find(std::begin(kHigh), std::end(kHigh), static_cast<char16_t>(c));
    return c < 0x10000 && found != std::end(kHigh) ? static_cast<int>(0x80 + (found - kHigh)) : -1;
}

char32_t Lower(char32_t c) {
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7)) {
        return c + 0x20;
    }
    switch (c) {
    case 0x0152:
    case 0x0160:
    case 0x017d: return c + 1;
    case 0x0178: return 0xff;
    default: return c;
    }
}

char32_t Upper(char32_t c) {
    if ((c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7)) {
        return c - 0x20;
    }
    switch (c) {
    case 0x0153:
    case 0x0161:
    case 0x017e: return c - 1;
    case 0xff: return 0x0178;
    case 0x0192: return 0x0191;
    default: return c;
    }
}

// CharacterKinds of one.
std::uint16_t KindOf(char32_t c) {
    constexpr std::uint16_t kUpper = 1, kLower = 2, kDigit = 4, kSpace = 8, kPunctuation = 0x10, kControl = 0x20,
                            kBlank = 0x40, kHex = 0x80, kLetter = 0x100, kDefined = 0x200;
    std::uint16_t kind = kDefined;
    if (c == 0x20ac || c == 0x2c6 || c == 0x2dc || c == 0x2122) {
        return kind;  // (signs newer than this function)
    }
    if (c == 0xad) {
        return kind | kControl | kPunctuation;
    }
    if (c == 0xaa || c == 0xba || c == 0xb5) {
        return kind | kLower | kLetter | kPunctuation;
    }
    if (c < 0x20 || (c >= 0x7f && c < 0xa0)) {
        kind |= kControl;
        if ((c >= 9 && c <= 13) || c == 0x85) {
            kind |= kSpace;
        }
        if (c == 9) {
            kind |= kBlank;
        }
    } else if (c == ' ' || c == 0xa0) {
        kind |= kSpace | kBlank;
    } else if (c >= '0' && c <= '9') {
        kind |= kDigit | kHex;
    } else if (Lower(c) != c) {
        kind |= kUpper | kLetter;
    } else if (Upper(c) != c || c == 0xdf || c == 0x0192) {
        kind |= kLower | kLetter;
    } else {
        kind |= kPunctuation;
        if (c == 0xb2 || c == 0xb3 || c == 0xb9) {
            kind |= kDigit;
        }
    }
    if ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) {
        kind |= kHex;
    }
    return kind;
}

template <typename Char>
int LengthWithEnd(const Char* text) {
    int length = 0;
    while (text[length] != 0) {
        ++length;
    }
    return length + 1;
}

const char* TextOf(LanguageItem item) {
    const auto after = [item](LanguageItem first) {  // how many places behind it
        return static_cast<std::uint32_t>(item) - static_cast<std::uint32_t>(first);
    };
    static const char* const kDays[] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
    static const char* const kShortDays[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    static const char* const kMonths[] = {"January", "February", "March",     "April",   "May",      "June",
                                          "July",    "August",   "September", "October", "November", "December"};
    static const char* const kShortMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                               "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    if (after(LanguageItem::FirstDay) < 7) {
        return kDays[after(LanguageItem::FirstDay)];
    }
    if (after(LanguageItem::FirstShortDay) < 7) {
        return kShortDays[after(LanguageItem::FirstShortDay)];
    }
    if (after(LanguageItem::FirstMonth) < 12) {
        return kMonths[after(LanguageItem::FirstMonth)];
    }
    if (after(LanguageItem::FirstShortMonth) < 12) {
        return kShortMonths[after(LanguageItem::FirstShortMonth)];
    }
    switch (item) {
    case LanguageItem::WindowsCodePage: return "1252";
    case LanguageItem::DosCodePage: return "850";
    case LanguageItem::Decimal: {
        static const std::string sign = platform::DecimalSign();
        return sign.c_str();
    }
    case LanguageItem::Thousands: return ",";
    case LanguageItem::Grouping: return "3;0";
    case LanguageItem::Morning: return "AM";
    case LanguageItem::Afternoon: return "PM";
    case LanguageItem::ShortDate: {
        static const std::string pattern = platform::DatePattern();
        return pattern.c_str();
    }
    case LanguageItem::LongDate: return "dd MMMM yyyy";
    case LanguageItem::TimeFormat: {
        static const std::string pattern = platform::TimePattern();
        return pattern.c_str();
    }
    case LanguageItem::EnglishLanguage: return "English";
    case LanguageItem::EnglishCountry: return "United Kingdom";
    default: return nullptr;
    }
}

}  // namespace

char32_t WideOf(char c) {
    const auto byte = static_cast<unsigned char>(c);
    return byte >= 0x80 && byte < 0xa0 ? kHigh[byte - 0x80] : byte;
}

std::string Utf8Of(const char* text) {
    std::string out;
    for (; *text != '\0'; ++text) {
        const char32_t c = WideOf(*text);
        if (c < 0x80) {
            out += static_cast<char>(c);
        } else if (c < 0x800) {
            out += static_cast<char>(0xc0 | c >> 6);
            out += static_cast<char>(0x80 | (c & 0x3f));
        } else {
            out += static_cast<char>(0xe0 | c >> 12);
            out += static_cast<char>(0x80 | (c >> 6 & 0x3f));
            out += static_cast<char>(0x80 | (c & 0x3f));
        }
    }
    return out;
}

std::string FromUtf8(const std::string& text) {
    std::string out;
    for (std::size_t k = 0; k < text.size();) {
        const auto first = static_cast<unsigned char>(text[k]);
        const std::size_t more = first < 0x80 ? 0 : first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
        char32_t c = more == 0 ? first : first & (0x3f >> more);
        for (std::size_t j = 1; j <= more && k + j < text.size(); ++j) {
            c = c << 6 | (static_cast<unsigned char>(text[k + j]) & 0x3f);
        }
        k += more + 1;
        const int narrow = NarrowOf(c);
        out += narrow < 0 ? '?' : static_cast<char>(narrow);
    }
    return out;
}

std::u32string Capitals(const std::string& text) {
    std::u32string out;
    std::transform(text.begin(), text.end(), std::back_inserter(out), [](char c) { return Upper(WideOf(c)); });
    return out;
}

bool SameLetters(const std::string& a, const std::string& b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(),
                      [](char x, char y) { return Lower(WideOf(x)) == Lower(WideOf(y)); });
}

}  // namespace portable

using namespace portable;

int BytesToWide(std::uint32_t, bool, const char* text, int bytes, char16_t* wide, int size) {
    const int count = bytes < 0 ? LengthWithEnd(text) : bytes;
    if (count == 0) {
        SetLastSystemError(kErrorInvalidParameter);
        return 0;
    }
    if (size == 0) {
        return count;
    }
    if (size < count) {
        SetLastSystemError(kErrorTooSmall);
        return 0;
    }
    std::transform(text, text + count, wide, [](char c) { return static_cast<char16_t>(WideOf(c)); });
    return count;
}

int WideToBytes(std::uint32_t, bool, const char16_t* wide, int count, char* text, int size, bool* replaced) {
    const int length = count < 0 ? LengthWithEnd(wide) : count;
    if (replaced != nullptr) {
        *replaced = false;
    }
    if (length == 0) {
        SetLastSystemError(kErrorInvalidParameter);
        return 0;
    }
    if (size == 0) {
        return length;
    }
    if (size < length) {
        SetLastSystemError(kErrorTooSmall);
        return 0;
    }
    for (int k = 0; k < length; ++k) {
        const int c = NarrowOf(static_cast<char32_t>(wide[k]));
        if (c < 0 && replaced != nullptr) {
            *replaced = true;
        }
        text[k] = c >= 0 ? static_cast<char>(c) : '?';
    }
    return length;
}

bool LastTextWasTooLong() { return LastSystemError() == kErrorTooSmall; }

bool CharacterKinds(const char16_t* text, int count, std::uint16_t* kinds) {
    const int length = count < 0 ? LengthWithEnd(text) : count;
    std::transform(text, text + length, kinds, [](char16_t c) { return KindOf(static_cast<char32_t>(c)); });
    return true;
}

int ChangeCase(std::uint32_t, LetterCase to, const char16_t* text, int count, char16_t* changed, int size) {
    const int length = count < 0 ? LengthWithEnd(text) : count;
    if (size == 0) {
        return length;
    }
    if (size < length) {
        SetLastSystemError(kErrorTooSmall);
        return 0;
    }
    std::transform(text, text + length, changed, [to](char16_t c) {
        const auto wide = static_cast<char32_t>(c);
        return static_cast<char16_t>(to == LetterCase::Upper ? Upper(wide) : Lower(wide));
    });
    return length;
}

int LanguageText(std::uint32_t, LanguageItem item, char* buffer, int size) {
    const char* const text = TextOf(item);
    if (text == nullptr) {
        SetLastSystemError(kErrorInvalidFlags);
        return 0;
    }
    const int length = LengthWithEnd(text);
    if (size == 0) {
        return length;
    }
    if (size < length) {
        SetLastSystemError(kErrorTooSmall);
        return 0;
    }
    std::copy(text, text + length, buffer);
    return length;
}

std::uint32_t UserLanguage() { return 0x809; }  // English (United Kingdom)
std::uint32_t WindowsCodePage() { return kCodePage; }

}  // namespace s3re
