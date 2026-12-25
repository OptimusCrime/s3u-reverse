// The text functions of <windows.h>: code page 1252 (Western European, the
// game's) and English names, whatever the system's language is
// (docs/portable_plan.md).

#include "objects.h"
#include "platform/platform.h"

#include <algorithm>
#include <string>

namespace s3re::portable {
namespace {

constexpr UINT kCodePage = 1252;
constexpr UINT kOemCodePage = 850;

// Code page 1252 from 0x80 to 0x9f; the rest is Latin-1. (The five unused
// ones stand for themselves, as in Windows.)
constexpr char16_t kHigh[32] = {0x20ac, 0x81,   0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021,
                                0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8d,   0x017d, 0x8f,
                                0x90,   0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,
                                0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0x9d,   0x017e, 0x0178};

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
    default: return c;
    }
}

// CT_CTYPE1 of a character.
WORD KindOf(char32_t c) {
    constexpr WORD kUpper = 1, kLower = 2, kDigit = 4, kSpace = 8, kPunctuation = 0x10, kControl = 0x20, kBlank = 0x40,
                   kHex = 0x80, kLetter = 0x100, kDefined = 0x200;
    WORD kind = kDefined;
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
    } else if (Upper(c) != c || c == 0xdf || c == 0xaa || c == 0xba || c == 0x0192) {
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

// Windows' language rules reduced to the letters: first without case, then small
// letters before capitals.
template <typename Get>
int Compare(DWORD flags, int countA, int countB, Get get) {
    for (const bool capitals : {false, true}) {
        if (capitals && (flags & NORM_IGNORECASE) != 0) {
            break;
        }
        for (int k = 0; k < countA && k < countB; ++k) {
            const char32_t a = get(0, k);
            const char32_t b = get(1, k);
            const char32_t left = capitals ? static_cast<char32_t>(Lower(a) != a) : Lower(a);
            const char32_t right = capitals ? static_cast<char32_t>(Lower(b) != b) : Lower(b);
            if (left != right) {
                return left < right ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
            }
        }
        if (countA != countB) {
            return countA < countB ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
        }
    }
    return CSTR_EQUAL;
}

const char* LocaleText(LCTYPE type) {
    static const char* const kDays[] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
    static const char* const kShortDays[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    static const char* const kMonths[] = {"January", "February", "March",     "April",   "May",      "June",
                                          "July",    "August",   "September", "October", "November", "December"};
    static const char* const kShortMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                               "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    if (type >= LOCALE_SDAYNAME1 && type < LOCALE_SDAYNAME1 + 7) {
        return kDays[type - LOCALE_SDAYNAME1];
    }
    if (type >= LOCALE_SABBREVDAYNAME1 && type < LOCALE_SABBREVDAYNAME1 + 7) {
        return kShortDays[type - LOCALE_SABBREVDAYNAME1];
    }
    if (type >= LOCALE_SMONTHNAME1 && type < LOCALE_SMONTHNAME1 + 12) {
        return kMonths[type - LOCALE_SMONTHNAME1];
    }
    if (type >= LOCALE_SABBREVMONTHNAME1 && type < LOCALE_SABBREVMONTHNAME1 + 12) {
        return kShortMonths[type - LOCALE_SABBREVMONTHNAME1];
    }
    switch (type) {
    case LOCALE_IDEFAULTANSICODEPAGE: return "1252";
    case LOCALE_IDEFAULTCODEPAGE: return "850";
    case LOCALE_SDECIMAL: {
        static const std::string sign = platform::DecimalSign();
        return sign.c_str();
    }
    case LOCALE_STHOUSAND: return ",";
    case LOCALE_SGROUPING: return "3;0";
    case LOCALE_S1159: return "AM";
    case LOCALE_S2359: return "PM";
    case LOCALE_SSHORTDATE: {
        static const std::string pattern = platform::DatePattern();
        return pattern.c_str();
    }
    case LOCALE_SLONGDATE: return "dd MMMM yyyy";
    case LOCALE_STIMEFORMAT: {
        static const std::string pattern = platform::TimePattern();
        return pattern.c_str();
    }
    case LOCALE_SENGLANGUAGE: return "English";
    case LOCALE_SENGCOUNTRY: return "United Kingdom";
    default: return nullptr;
    }
}

template <typename Char>
int GiveLocaleText(LCTYPE type, Char* buffer, int size) {
    const char* const text = LocaleText(type);
    if (text == nullptr) {
        SetLastError(1004);  // ERROR_INVALID_FLAGS
        return 0;
    }
    const int length = LengthWithEnd(text);
    if (size == 0) {
        return length;
    }
    if (size < length) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    std::copy(text, text + length, buffer);
    return length;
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

bool SameLetters(const std::string& a, const std::string& b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(),
                      [](char x, char y) { return Lower(WideOf(x)) == Lower(WideOf(y)); });
}

}  // namespace s3re::portable

using namespace s3re::portable;

int MultiByteToWideChar(UINT, DWORD, LPCSTR text, int bytes, LPWSTR wide, int size) {
    const int count = bytes < 0 ? LengthWithEnd(text) : bytes;
    if (count == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    if (size == 0) {
        return count;
    }
    if (size < count) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    std::transform(text, text + count, wide, [](char c) { return static_cast<wchar_t>(WideOf(c)); });
    return count;
}

int WideCharToMultiByte(UINT, DWORD, LPCWSTR wide, int count, LPSTR text, int size, LPCSTR unknown, BOOL* usedUnknown) {
    const int length = count < 0 ? LengthWithEnd(wide) : count;
    if (usedUnknown != nullptr) {
        *usedUnknown = FALSE;
    }
    if (length == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    if (size == 0) {
        return length;
    }
    if (size < length) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    for (int k = 0; k < length; ++k) {
        const int c = NarrowOf(static_cast<char32_t>(wide[k]));
        if (c < 0 && usedUnknown != nullptr) {
            *usedUnknown = TRUE;
        }
        text[k] = c >= 0 ? static_cast<char>(c) : unknown != nullptr ? *unknown : '?';
    }
    return length;
}

BOOL GetStringTypeW(DWORD kind, LPCWSTR text, int count, WORD* types) {
    if (kind != CT_CTYPE1) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const int length = count < 0 ? LengthWithEnd(text) : count;
    std::transform(text, text + length, types, [](wchar_t c) { return KindOf(static_cast<char32_t>(c)); });
    return TRUE;
}

int LCMapStringW(LCID, DWORD flags, LPCWSTR text, int count, LPWSTR mapped, int size) {
    const int length = count < 0 ? LengthWithEnd(text) : count;
    if (size == 0) {
        return length;
    }
    if (size < length) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    std::transform(text, text + length, mapped, [flags](wchar_t c) {
        const auto wide = static_cast<char32_t>(c);
        return static_cast<wchar_t>((flags & LCMAP_UPPERCASE) != 0   ? Upper(wide)
                                    : (flags & LCMAP_LOWERCASE) != 0 ? Lower(wide)
                                                                     : wide);
    });
    return length;
}

int CompareStringA(LCID, DWORD flags, LPCSTR a, int countA, LPCSTR b, int countB) {
    const int lengthA = countA < 0 ? LengthWithEnd(a) - 1 : countA;
    const int lengthB = countB < 0 ? LengthWithEnd(b) - 1 : countB;
    return Compare(flags, lengthA, lengthB, [&](int side, int k) { return WideOf(side == 0 ? a[k] : b[k]); });
}

int CompareStringW(LCID, DWORD flags, LPCWSTR a, int countA, LPCWSTR b, int countB) {
    const int lengthA = countA < 0 ? LengthWithEnd(a) - 1 : countA;
    const int lengthB = countB < 0 ? LengthWithEnd(b) - 1 : countB;
    return Compare(flags, lengthA, lengthB,
                   [&](int side, int k) { return static_cast<char32_t>(side == 0 ? a[k] : b[k]); });
}

int GetLocaleInfoA(LCID, LCTYPE type, LPSTR buffer, int size) { return GiveLocaleText(type, buffer, size); }
int GetLocaleInfoW(LCID, LCTYPE type, LPWSTR buffer, int size) { return GiveLocaleText(type, buffer, size); }

BOOL GetCPInfo(UINT, CPINFO* info) {
    *info = {1, {'?', 0}, {}};
    return TRUE;
}

BOOL IsValidCodePage(UINT codePage) { return codePage == kCodePage || codePage == kOemCodePage; }
BOOL IsValidLocale(LCID, DWORD) { return TRUE; }
LCID GetUserDefaultLCID() { return 0x809; }  // English (United Kingdom)
UINT GetACP() { return kCodePage; }
UINT GetOEMCP() { return kOemCodePage; }
