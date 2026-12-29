// Host versions (S3RE_HOST_CRT, docs/standalone_plan.md "The host's C
// runtime") of the MSVC 6.0 C runtime's locale and multi-byte functions.
// They keep the original's state where the original keeps it, in S3.EXE's
// static data (game/globals.h): __lc_handle, __lc_id, __lc_codepage,
// _pctype / _pwctype, __mb_cur_max, __decimal_point, __lc_time_curr
// (setlocale writes them; our verified isdigit, _input, strftime and the
// functions below read them) and the multi-byte tables of _setmbcp
// (_mbctype, _mbcasemap, __mbcodepage, __mblcid). Tables and names the
// original allocates come from the host heap and are the host's own.
//
//   0x00620001 setlocale(category, locale): LC_ALL with a name: the name
//              expanded (_expandlocale 0x62041b: "C"; or __lc_strtolc
//              0x620558 "language_country.codepage", qualified by
//              __get_qualified_locale 0x627420 into "Language_Country.cp"
//              with an LC_ID; a cache of the last name), then every
//              category that differs set (_setlocale_set_cat 0x620247:
//              __lc_handle = the language id, __lc_id, __lc_codepage for
//              LC_CTYPE, __lc_collate_cp for LC_COLLATE, the category's
//              init function; failure restores the name, handle and code
//              page); the result is the common name or "LC_COLLATE=..;
//              LC_CTYPE=..;.." (_setlocale_get_all 0x620362). A null name
//              asks. The game calls setlocale(LC_ALL, ".ACP") once in
//              WinMain. Host limit: names with a language or country
//              ("German_Germany") and the "LC_x=..;" form fail (null); the
//              original looks them up in its language tables.
//   0x00627065 __init_ctype(): the C locale: _pctype = _pwctype = the
//              static table 0x7a5f8a; otherwise __mb_cur_max from
//              GetCPInfo (code pages of more than 2 bytes fail), _pctype
//              from __crtGetStringTypeA over bytes 0..255 (lead bytes
//              zeroed, then marked _LEADBYTE 0x8000), _pwctype from
//              GetStringTypeW over 0..255; entry -1 is 0.
//   0x006262aa __initmbctable() (a C initializer): _setmbcp(_MB_CP_ANSI)
//              0x625ed2 once.
//   0x0062079d mblen, 0x00620677 mbtowc, 0x0062b832 wctomb, 0x00622308
//              wcstombs, 0x00622587 mbstowcs: through
//              MultiByteToWideChar / WideCharToMultiByte with
//              __lc_codepage (byte <-> char16_t 0..255 in the C locale).
//   0x00622543 _mbsnbcnt(text, characters): the bytes of the first
//              `characters` characters (lead bytes from _mbctype); it is
//              _mbsnbcnt (named _mbstrlen in the inventory until 2026-12-11).
//   0x0061f783 _mbsrchr, 0x0061febf _mbsupr (in place: _mbcasemap for
//              single bytes marked lower case, __crtLCMapStringA for
//              double-byte characters).
//   0x0061fe38 iswascii, 0x0061fe44 iswctype, 0x006256cf _isctype.
//
// Windows' answers for a locale are the same for both, so the host calls
// the same functions with the same arguments as the original's Windows
// NT paths (the "W" paths of __crtGetStringTypeA, __crtLCMapStringA,
// __crtGetLocaleInfoA).

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "host/host_mode.h"
#include "log.h"
#include "msvc6/host_crt.h"

#include "system/languages.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace s3re::msvc6 {

namespace {

using game::CrtLocaleId;
using game::g_crtDecimalPoint;
using game::g_crtDecimalPointLength;
using game::g_crtIsMbCodePage;
using game::g_crtCodePage;
using game::g_crtLcCollateCodePage;
using game::g_crtLcHandle;
using game::g_crtLcId;
using game::g_crtLcTimeCurrent;
using game::g_crtMbCaseMap;
using game::g_crtMbCtype;
using game::g_crtMbLocaleId;
using game::g_crtMbCodePage;
using game::g_crtMbUlInfo;
using game::g_crtPwctype;
using game::g_mbCurMax;
using game::g_pctype;

constexpr int kLcAll = 0;
constexpr int kLcCollate = 1;
constexpr int kLcCtype = 2;
constexpr int kLcMonetary = 3;
constexpr int kLcNumeric = 4;
constexpr int kLcTime = 5;
constexpr int kLcCount = 6;

constexpr std::uint16_t kLeadByte = 0x8000;   // _LEADBYTE in _pctype
constexpr std::uint16_t kUpper = 0x1;         // _UPPER (C1_UPPER)
constexpr std::uint16_t kLower = 0x2;         // _LOWER (C1_LOWER)
constexpr std::uint8_t kMbLead = 0x04;        // _M1 in _mbctype
constexpr std::uint8_t kMbTrail = 0x08;       // _M2
constexpr std::uint8_t kMbSingleUpper = 0x10; // _SBUP
constexpr std::uint8_t kMbSingleLower = 0x20; // _SBLOW
constexpr std::uint32_t kByteValues = 256;
constexpr std::uint32_t kLargestByte = 0xff;
constexpr std::uint16_t kWideEof = 0xffff;    // WEOF
constexpr std::uint16_t kFirstNonAscii = 0x80;
constexpr std::uint32_t kLargestMbCharSize = 2;

constexpr int kSetMbcpSbcs = 0;     // _MB_CP_SBCS
constexpr int kSetMbcpOem = -2;     // _MB_CP_OEM
constexpr int kSetMbcpAnsi = -3;    // _MB_CP_ANSI
constexpr int kSetMbcpLocale = -4;  // _MB_CP_LOCALE
constexpr std::size_t kMaxLanguage = 64;     // MAX_LANG_LEN
constexpr std::size_t kMaxCountry = 64;      // MAX_CTRY_LEN

// ---------------------------------------------------------------------------
// The C runtime's Windows wrappers (their Windows NT paths).

// The item `steps` after another one: the days and months.
LanguageItem ItemAfter(LanguageItem first, int steps) {
    return static_cast<LanguageItem>(static_cast<std::uint32_t>(first) + static_cast<std::uint32_t>(steps));
}

// __crtGetStringTypeA 0x62bd7a.
bool CrtGetStringTypeA(const char* source, int count, std::uint16_t* types, std::uint32_t codePage, bool strict) {
    if (codePage == 0) {
        codePage = g_crtCodePage;
    }
    const int wideCount = BytesToWide(codePage, strict, source, count, nullptr, 0);
    if (wideCount == 0) {
        return false;
    }
    std::vector<char16_t> wide(static_cast<std::size_t>(wideCount));
    const int converted = BytesToWide(codePage, false, source, count, wide.data(), wideCount);
    if (converted == 0) {
        return false;
    }
    return CharacterKinds(wide.data(), converted, types);
}

// strncnt 0x62ec4b: the length of `text` within `count` bytes. (The original looks at the byte after
// them too, which changes nothing.)
int StrNCount(const char* text, int count) {
    int length = 0;
    while (length < count && text[length] != '\0') {
        ++length;
    }
    return length;
}

// __crtLCMapStringA 0x62648b (case mappings; no sort keys).
int CrtLCMapStringA(std::uint32_t locale, LetterCase to, const char* source, int count, char* destination, int destinationCount,
                    std::uint32_t codePage, bool strict) {
    if (count > 0) {
        count = StrNCount(source, count);
    }
    if (codePage == 0) {
        codePage = g_crtCodePage;
    }
    const int inCount = BytesToWide(codePage, strict, source, count, nullptr, 0);
    if (inCount == 0) {
        return 0;
    }
    std::vector<char16_t> in(static_cast<std::size_t>(inCount));
    if (BytesToWide(codePage, false, source, count, in.data(), inCount) == 0) {
        return 0;
    }
    const int outCount = ChangeCase(locale, to, in.data(), inCount, nullptr, 0);
    if (outCount == 0) {
        return 0;
    }
    std::vector<char16_t> out(static_cast<std::size_t>(outCount));
    if (ChangeCase(locale, to, in.data(), inCount, out.data(), outCount) == 0) {
        return 0;
    }
    return WideToBytes(codePage, true, out.data(), outCount, destinationCount != 0 ? destination : nullptr,
                               destinationCount, nullptr);
}

// __crtGetLocaleInfoA 0x62e08c.
int CrtGetLocaleInfoA(std::uint32_t locale, LanguageItem type, char* buffer, int size) {
    const int wideSize = LanguageText(locale, type, static_cast<char16_t*>(nullptr), 0);
    if (wideSize == 0) {
        return 0;
    }
    std::vector<char16_t> wide(static_cast<std::size_t>(wideSize));
    if (LanguageText(locale, type, wide.data(), wideSize) == 0) {
        return 0;
    }
    return WideToBytes(g_crtCodePage, true, wide.data(), -1, size != 0 ? buffer : nullptr, size, nullptr);
}

// __getlocaleinfo(LC_STR_TYPE, ...) 0x62bf40: a copy on the host heap,
// null when Windows has no answer.
char* LocaleString(std::uint32_t locale, LanguageItem type) {
    constexpr int kStaticBuffer = 128;
    char buffer[kStaticBuffer];
    int size = CrtGetLocaleInfoA(locale, type, buffer, kStaticBuffer);
    std::vector<char> large;
    const char* text = buffer;
    if (size == 0) {
        if (!LastTextWasTooLong()) {
            return nullptr;
        }
        size = CrtGetLocaleInfoA(locale, type, nullptr, 0);
        if (size == 0) {
            return nullptr;
        }
        large.resize(static_cast<std::size_t>(size));
        size = CrtGetLocaleInfoA(locale, type, large.data(), size);
        if (size == 0) {
            return nullptr;
        }
        text = large.data();
    }
    auto* copy = static_cast<char*>(host_crt::Allocate(static_cast<std::uint32_t>(size)));
    if (copy != nullptr) {
        std::strncpy(copy, text, static_cast<std::size_t>(size));
    }
    return copy;
}

// ---------------------------------------------------------------------------
// The categories' init functions.

// The host's own tables of the current LC_CTYPE (the original keeps them at
// 0x7e9554 / 0x7e9558) and LC_NUMERIC / LC_TIME data.
std::uint16_t* g_ctypeTable = nullptr;
std::uint16_t* g_wideCtypeTable = nullptr;

void ReleaseTables(std::uint16_t*& ctype, std::uint16_t*& wideCtype) {
    host_crt::Release(ctype);
    host_crt::Release(wideCtype);
    ctype = nullptr;
    wideCtype = nullptr;
}

// Lead-byte ranges of a code page: pairs [first, last] until a zero.
template <typename Visit>
void ForEachLeadByte(const CodePage& info, Visit visit) {
    for (const std::uint8_t* pair = info.leadBytes; pair[0] != 0 && pair[1] != 0; pair += 2) {
        for (std::uint32_t c = pair[0]; c <= pair[1]; ++c) {
            visit(c);
        }
    }
}

}  // namespace

// Purpose: LC_CTYPE's part of setlocale: the character-class tables and
// the largest character size of the locale's code page.
std::int32_t __cdecl HostCrt_InitCtype() {
    if (g_crtLcHandle[kLcCtype] == 0) {
        g_pctype = &game::g_crtCtypeC[1];
        g_crtPwctype = &game::g_crtCtypeC[1];
        ReleaseTables(g_ctypeTable, g_wideCtypeTable);
        return 0;
    }
    if (g_crtCodePage == 0) {
        // __getlocaleinfo(LC_INT_TYPE, ...): the digits of the default ANSI
        // code page, stored as a byte (as in the original).
        char16_t digits[4] = {};
        if (LanguageText(g_crtLcId[kLcCtype].language, LanguageItem::WindowsCodePage, digits, 4) == 0) {
            return 1;
        }
        std::uint8_t value = 0;
        for (char16_t digit : digits) {
            if (digit < u'0' || digit > u'9') {
                break;
            }
            value = static_cast<std::uint8_t>(value * 10 + (digit - u'0'));
        }
        // The original stores the value into the code page's low byte.
        g_crtCodePage = (g_crtCodePage & ~0xFFu) | value;
    }
    auto* ctype = static_cast<std::uint16_t*>(host_crt::Allocate((kByteValues + 1) * 2));
    auto* wideCtype = static_cast<std::uint16_t*>(host_crt::Allocate((kByteValues + 1) * 2));
    if (ctype == nullptr || wideCtype == nullptr) {
        ReleaseTables(ctype, wideCtype);
        return 1;
    }
    char bytes[kByteValues];
    for (std::uint32_t c = 0; c < kByteValues; ++c) {
        bytes[c] = static_cast<char>(c);
    }
    CodePage info{};
    if (!DescribeCodePage(g_crtCodePage, &info) || info.largestCharacter > kLargestMbCharSize) {
        ReleaseTables(ctype, wideCtype);
        return 1;
    }
    g_mbCurMax = static_cast<std::int32_t>(info.largestCharacter);
    if (g_mbCurMax > 1) {
        ForEachLeadByte(info, [&](std::uint32_t c) { bytes[c] = 0; });
    }
    if (!CrtGetStringTypeA(bytes, kByteValues, ctype + 1, 0, false)) {
        ReleaseTables(ctype, wideCtype);
        return 1;
    }
    ctype[0] = 0;
    char16_t wide[kByteValues];
    for (std::uint32_t c = 0; c < kByteValues; ++c) {
        wide[c] = static_cast<char16_t>(c);
    }
    if (!CharacterKinds(wide, kByteValues, wideCtype + 1)) {
        ReleaseTables(ctype, wideCtype);
        return 1;
    }
    wideCtype[0] = 0;
    if (g_mbCurMax > 1) {
        ForEachLeadByte(info, [&](std::uint32_t c) { ctype[c + 1] = kLeadByte; });
    }
    g_crtPwctype = wideCtype + 1;
    g_pctype = ctype + 1;
    ReleaseTables(g_ctypeTable, g_wideCtypeTable);
    g_ctypeTable = ctype;
    g_wideCtypeTable = wideCtype;
    return 0;
}

namespace {

// The numeric part of the host's lconv (__init_numeric 0x626c1e keeps it in
// __lconv; only __decimal_point is read by game code).
struct NumericNames {
    char* decimalPoint = nullptr;
    char* thousandsSeparator = nullptr;
    char* grouping = nullptr;
};
NumericNames g_numeric;

void ReleaseNumeric(NumericNames& names) {
    host_crt::Release(names.decimalPoint);
    host_crt::Release(names.thousandsSeparator);
    host_crt::Release(names.grouping);
    names = {};
}

// fix_grouping 0x626df3: "3;2;0" -> "\3\2" (digits to values, ';' dropped).
void FixGrouping(char* grouping) {
    char* p = grouping;
    while (*p != '\0') {
        if (*p >= '0' && *p <= '9') {
            *p = static_cast<char>(*p - '0');
            ++p;
        } else if (*p == ';') {
            char* q = p;
            do {
                q[0] = q[1];
                ++q;
            } while (*q != '\0');
        } else {
            ++p;
        }
    }
}

// __init_numeric 0x626c1e.
std::int32_t InitNumeric() {
    constexpr std::int32_t kFailed = -1;
    NumericNames names;
    if (g_crtLcHandle[kLcNumeric] != 0) {
        const std::uint32_t locale = g_crtLcId[kLcNumeric].country;
        names.decimalPoint = LocaleString(locale, LanguageItem::Decimal);
        names.thousandsSeparator = LocaleString(locale, LanguageItem::Thousands);
        names.grouping = LocaleString(locale, LanguageItem::Grouping);
        if (names.decimalPoint == nullptr || names.thousandsSeparator == nullptr || names.grouping == nullptr) {
            ReleaseNumeric(names);
            return kFailed;
        }
        FixGrouping(names.grouping);
    } else {
        names.decimalPoint = static_cast<char*>(host_crt::AllocateZeroed(1, 2));
        names.thousandsSeparator = static_cast<char*>(host_crt::AllocateZeroed(1, 2));
        names.grouping = static_cast<char*>(host_crt::AllocateZeroed(1, 2));
        if (names.decimalPoint == nullptr || names.thousandsSeparator == nullptr || names.grouping == nullptr) {
            ReleaseNumeric(names);
            return kFailed;
        }
        std::strcpy(names.decimalPoint, game::texts::kFullStop);
    }
    ReleaseNumeric(g_numeric);
    g_numeric = names;
    g_crtDecimalPointLength = 1;
    g_crtDecimalPoint = g_numeric.decimalPoint[0];
    return 0;
}

// __lc_time_data: the names and formats _Strftime uses (0xac bytes).
struct TimeNames {
    char* text[43];
};
constexpr int kTimeNameCount = 43;
TimeNames* g_timeNames = nullptr;

void ReleaseTimeNames(TimeNames* names) {
    if (names == nullptr) {
        return;
    }
    for (char* text : names->text) {
        host_crt::Release(text);
    }
    host_crt::Release(names);
}

// _get_lc_time 0x626740: day names Sunday first (Windows' seventh day is
// Sunday), months, AM / PM in the language; the date and time formats in
// the country.
bool ReadTimeNames(TimeNames* names) {
    constexpr int kAbbreviatedDays = 0, kDays = 7, kAbbreviatedMonths = 14, kMonths = 26, kAmPm = 38;
    constexpr int kShortDate = 40, kLongDate = 41, kTimeFormat = 42;
    const std::uint32_t language = g_crtLcId[kLcTime].language;
    const std::uint32_t country = g_crtLcId[kLcTime].country;
    struct Field {
        int index;
        std::uint32_t locale;
        LanguageItem type;
    };
    std::vector<Field> fields;
    for (int day = 0; day < 7; ++day) {
        const int windowsDay = day == 0 ? 6 : day - 1;  // Monday is the first
        fields.push_back({kAbbreviatedDays + day, language, ItemAfter(LanguageItem::FirstShortDay, windowsDay)});
    }
    for (int day = 0; day < 7; ++day) {
        const int windowsDay = day == 0 ? 6 : day - 1;
        fields.push_back({kDays + day, language, ItemAfter(LanguageItem::FirstDay, windowsDay)});
    }
    for (int month = 0; month < 12; ++month) {
        fields.push_back({kAbbreviatedMonths + month, language,
                          ItemAfter(LanguageItem::FirstShortMonth, month)});
    }
    for (int month = 0; month < 12; ++month) {
        fields.push_back({kMonths + month, language, ItemAfter(LanguageItem::FirstMonth, month)});
    }
    fields.push_back({kAmPm, language, LanguageItem::Morning});
    fields.push_back({kAmPm + 1, language, LanguageItem::Afternoon});
    fields.push_back({kShortDate, country, LanguageItem::ShortDate});
    fields.push_back({kLongDate, country, LanguageItem::LongDate});
    fields.push_back({kTimeFormat, country, LanguageItem::TimeFormat});
    bool ok = true;
    for (const Field& field : fields) {
        names->text[field.index] = LocaleString(field.locale, field.type);
        ok = ok && names->text[field.index] != nullptr;
    }
    return ok;
}

// __init_time 0x6266af.
std::int32_t InitTime() {
    if (g_crtLcHandle[kLcTime] != 0) {
        auto* names = static_cast<TimeNames*>(host_crt::AllocateZeroed(1, sizeof(TimeNames)));
        if (names == nullptr) {
            return 1;
        }
        if (!ReadTimeNames(names)) {
            ReleaseTimeNames(names);
            return 1;
        }
        g_crtLcTimeCurrent = names;
        ReleaseTimeNames(g_timeNames);
        g_timeNames = names;
        return 0;
    }
    g_crtLcTimeCurrent = &game::g_crtLcTimeC;
    ReleaseTimeNames(g_timeNames);
    g_timeNames = nullptr;
    return 0;
}

std::int32_t InitCategory(int category) {
    switch (category) {
    case kLcCtype: return HostCrt_InitCtype();
    case kLcNumeric: return InitNumeric();
    case kLcTime: return InitTime();
    default: return 0;  // LC_ALL, LC_COLLATE: 0x61d9b2 (xor eax, eax); LC_MONETARY: only lconv (see below)
    }
}

// ---------------------------------------------------------------------------
// Locale names.

struct LocaleNames {  // LC_STRINGS
    std::string language;
    std::string country;
    std::string codePage;
};

// __lc_strtolc 0x620558: "language_country.codepage[,modifier]" or ".codepage".
bool ParseLocale(LocaleNames& names, const char* locale) {
    names = {};
    if (*locale == '\0') {
        return true;
    }
    if (locale[0] == '.' && locale[1] != '\0') {
        names.codePage = locale + 1;
        return true;
    }
    for (int part = 0;; ++part) {
        const std::size_t length = std::strcspn(locale, "_.,");
        if (length == 0) {
            return false;
        }
        const char end = locale[length];
        if (part == 0 && length < kMaxLanguage && end != '.') {
            names.language.assign(locale, length);
        } else if (part == 1 && length < kMaxCountry && end != '_') {
            names.country.assign(locale, length);
        } else if (part == 2 && (end == '\0' || end == ',')) {
            names.codePage.assign(locale, length);
        } else {
            return false;
        }
        if (end == ',' || end == '\0') {
            return true;
        }
        locale += length + 1;
    }
}

// __get_qualified_locale 0x627420 for names without a language and country
// (the user's default locale; the code page as given, "ACP" / empty: its
// ANSI code page, "OCP": its OEM code page). Names with a language or a
// country need the original's language tables: not supported (false).
bool QualifyLocale(const LocaleNames& in, CrtLocaleId* id, LocaleNames* out) {
    if (!in.language.empty() || !in.country.empty()) {
        S3RE_LOG("host: setlocale: locale names with a language or country are not supported ('%s_%s')",
                 in.language.c_str(), in.country.c_str());
        return false;
    }
    const std::uint32_t locale = UserLanguage();
    char digits[8];
    const char* codePageText = in.codePage.c_str();
    if (in.codePage.empty() || in.codePage == "ACP") {
        if (LanguageText(locale, LanguageItem::WindowsCodePage, digits, sizeof(digits)) == 0) {
            return false;
        }
        codePageText = digits;
    } else if (in.codePage == "OCP") {
        if (LanguageText(locale, LanguageItem::DosCodePage, digits, sizeof(digits)) == 0) {
            return false;
        }
        codePageText = digits;
    }
    const long codePage = std::atol(codePageText);
    if (codePage == 0 || !IsCodePageKnown(static_cast<std::uint16_t>(codePage))) {
        return false;
    }
    if (!IsLanguageInstalled(locale)) {
        return false;
    }
    if (id != nullptr) {
        id->language = static_cast<std::uint16_t>(locale);
        id->country = static_cast<std::uint16_t>(locale);
        id->codePage = static_cast<std::uint16_t>(codePage);
    }
    if (out != nullptr) {
        char language[kMaxLanguage];
        char country[kMaxCountry];
        if (LanguageText(locale, LanguageItem::EnglishLanguage, language, sizeof(language)) == 0 ||
            LanguageText(locale, LanguageItem::EnglishCountry, country, sizeof(country)) == 0) {
            return false;
        }
        out->language = language;
        out->country = country;
        out->codePage = std::to_string(codePage);
    }
    return true;
}

// __lc_lctostr: "Language_Country.codepage".
std::string ComposeLocale(const LocaleNames& names) {
    std::string text = names.language;
    if (!names.country.empty()) {
        text += '_';
        text += names.country;
    }
    if (!names.codePage.empty()) {
        text += '.';
        text += names.codePage;
    }
    return text;
}

struct LocaleState {
    std::mutex lock;  // _SETLOCALE_LOCK
    std::string category[kLcCount] = {"", "C", "C", "C", "C", "C"};
    std::string all;  // the composite name of _setlocale_get_all
    // _expandlocale's cache: the last name asked for, its expansion, LC_ID and code page.
    std::string cacheIn = "C";
    std::string cacheOut = "C";
    CrtLocaleId cacheId{};
    std::uint32_t cacheCodePage = 0;
};
LocaleState& State() {
    static LocaleState state;
    return state;
}

// _expandlocale 0x62041b.
bool ExpandLocale(const char* expression, std::string& output, CrtLocaleId* id, std::uint32_t* codePage) {
    if (expression == nullptr) {
        return false;
    }
    if (expression[0] == 'C' && expression[1] == '\0') {
        output = "C";
        if (id != nullptr) {
            *id = {};
        }
        if (codePage != nullptr) {
            *codePage = 0;
        }
        return true;
    }
    LocaleState& state = State();
    if (state.cacheOut != expression && state.cacheIn != expression) {
        LocaleNames names;
        if (!ParseLocale(names, expression) || !QualifyLocale(names, &state.cacheId, &names)) {
            return false;
        }
        state.cacheCodePage = state.cacheId.codePage;
        state.cacheOut = ComposeLocale(names);
        state.cacheIn = *expression != '\0' ? expression : state.cacheOut;
    }
    if (id != nullptr) {
        *id = state.cacheId;
    }
    if (codePage != nullptr) {
        *codePage = state.cacheCodePage;
    }
    output = state.cacheOut;
    return true;
}

// _setlocale_set_cat 0x620247.
const char* SetCategory(int category, const char* locale) {
    std::string expanded;
    CrtLocaleId id{};
    std::uint32_t codePage = 0;
    if (!ExpandLocale(locale, expanded, &id, &codePage)) {
        return nullptr;
    }
    LocaleState& state = State();
    std::string previous = state.category[category];
    const std::uint32_t previousHandle = g_crtLcHandle[category];
    const std::uint32_t previousCodePage = g_crtCodePage;
    state.category[category] = expanded;
    g_crtLcHandle[category] = id.language;
    g_crtLcId[category] = id;
    if (category == kLcCtype) {
        g_crtCodePage = codePage;
    }
    if (category == kLcCollate) {
        g_crtLcCollateCodePage = codePage;
    }
    if (InitCategory(category) != 0) {
        state.category[category] = previous;
        g_crtLcHandle[category] = previousHandle;
        g_crtCodePage = previousCodePage;
        return nullptr;
    }
    return state.category[category].c_str();
}

// _setlocale_get_all 0x620362.
const char* GetAll() {
    LocaleState& state = State();
    std::string all;
    bool same = true;
    for (int category = kLcCollate; category <= kLcTime; ++category) {
        all += game::g_crtLcCategories[category].name;
        all += '=';
        all += state.category[category];
        if (category < kLcTime) {
            all += ';';
            if (state.category[category] != state.category[category + 1]) {
                same = false;
            }
        }
    }
    if (!same) {
        state.all = all;
        return state.all.c_str();
    }
    return state.category[kLcCtype].c_str();
}

}  // namespace

// Purpose: setlocale: switches the C runtime to a locale (the game: the
// system's ANSI code page and its user's language) or asks for the
// current one.
const char* __cdecl HostCrt_Setlocale(std::int32_t category, const char* locale) {
    if (category < kLcAll || category > kLcTime) {
        return nullptr;
    }
    LocaleState& state = State();
    std::lock_guard<std::mutex> guard(state.lock);
    if (category != kLcAll) {
        if (locale != nullptr) {
            return SetCategory(category, locale);
        }
        return state.category[category].c_str();
    }
    if (locale == nullptr) {
        return GetAll();
    }
    if (std::strncmp(locale, "LC_", 3) == 0) {
        S3RE_LOG("host: setlocale: the 'LC_x=...;' form is not supported ('%s')", locale);
        return nullptr;
    }
    std::string expanded;
    if (!ExpandLocale(locale, expanded, nullptr, nullptr)) {
        return nullptr;
    }
    bool allSet = true;
    int set = 0;
    for (int other = kLcCollate; other <= kLcTime; ++other) {
        if (expanded == state.category[other] || SetCategory(other, expanded.c_str()) != nullptr) {
            ++set;
        } else {
            allSet = false;
        }
    }
    if (allSet) {
        return GetAll();  // all categories alike: the common name
    }
    return set != 0 ? GetAll() : nullptr;
}

// ---------------------------------------------------------------------------
// The multi-byte code page (_setmbcp 0x625ed2).

namespace {

bool g_systemCodePageAsked = false;  // fSystemSet 0x7e9534

// getSystemCP 0x62607f.
int SystemCodePage(int codePage) {
    g_systemCodePageAsked = false;
    if (codePage == kSetMbcpOem) {
        g_systemCodePageAsked = true;
        return static_cast<int>(DosCodePage());
    }
    if (codePage == kSetMbcpAnsi) {
        g_systemCodePageAsked = true;
        return static_cast<int>(WindowsCodePage());
    }
    if (codePage == kSetMbcpLocale) {
        g_systemCodePageAsked = true;
        return static_cast<int>(g_crtCodePage.get());
    }
    return codePage;
}

// CPtoLCID 0x6260c9.
std::uint32_t CodePageLocale(std::uint32_t codePage) {
    switch (codePage) {
    case 932: return 0x411;
    case 936: return 0x804;
    case 949: return 0x412;
    case 950: return 0x404;
    default: return 0;
    }
}

// setSBCS 0x6260fc.
void SetSingleByte() {
    std::memset(&g_crtMbCtype, 0, sizeof(g_crtMbCtype.get()));
    g_crtMbCodePage = 0;
    g_crtIsMbCodePage = 0;
    g_crtMbLocaleId = 0;
    std::memset(&g_crtMbUlInfo, 0, sizeof(g_crtMbUlInfo.get()));
}

// setSBUpLow 0x626125: the case bits and the case map of single bytes.
void SetSingleByteCases() {
    std::uint8_t* const ctype = &g_crtMbCtype[1];
    CodePage info{};
    if (DescribeCodePage(g_crtMbCodePage, &info)) {
        char bytes[kByteValues];
        for (std::uint32_t c = 0; c < kByteValues; ++c) {
            bytes[c] = static_cast<char>(c);
        }
        bytes[0] = ' ';
        for (const std::uint8_t* pair = info.leadBytes; pair[0] != 0; pair += 2) {
            if (pair[0] <= pair[1]) {
                std::memset(bytes + pair[0], ' ', pair[1] - pair[0] + 1u);
            }
        }
        std::uint16_t types[kByteValues] = {};
        char lower[kByteValues] = {};
        char upper[kByteValues] = {};
        CrtGetStringTypeA(bytes, kByteValues, types, g_crtMbCodePage, false);
        CrtLCMapStringA(g_crtMbLocaleId, LetterCase::Lower, bytes, kByteValues, lower, kByteValues, g_crtMbCodePage,
                        false);
        CrtLCMapStringA(g_crtMbLocaleId, LetterCase::Upper, bytes, kByteValues, upper, kByteValues, g_crtMbCodePage,
                        false);
        for (std::uint32_t c = 0; c < kByteValues; ++c) {
            if ((types[c] & kUpper) != 0) {
                ctype[c] |= kMbSingleUpper;
                g_crtMbCaseMap[c] = static_cast<std::uint8_t>(lower[c]);
            } else if ((types[c] & kLower) != 0) {
                ctype[c] |= kMbSingleLower;
                g_crtMbCaseMap[c] = static_cast<std::uint8_t>(upper[c]);
            } else {
                g_crtMbCaseMap[c] = 0;
            }
        }
        return;
    }
    for (std::uint32_t c = 0; c < kByteValues; ++c) {
        if (c >= 'A' && c <= 'Z') {
            ctype[c] |= kMbSingleUpper;
            g_crtMbCaseMap[c] = static_cast<std::uint8_t>(c + ('a' - 'A'));
        } else if (c >= 'a' && c <= 'z') {
            ctype[c] |= kMbSingleLower;
            g_crtMbCaseMap[c] = static_cast<std::uint8_t>(c - ('a' - 'A'));
        } else {
            g_crtMbCaseMap[c] = 0;
        }
    }
}

std::int32_t SetMultiByteCodePage(int requested) {
    const std::uint32_t codePage = static_cast<std::uint32_t>(SystemCodePage(requested));
    if (codePage == g_crtMbCodePage) {
        return 0;
    }
    std::uint8_t* const ctype = &g_crtMbCtype[1];
    if (codePage != 0) {
        const auto& known = game::g_crtMbCodePages.get();
        for (const game::CrtMbCodePage& entry : known) {
            if (entry.codePage != codePage) {
                continue;
            }
            std::memset(&g_crtMbCtype, 0, sizeof(g_crtMbCtype.get()));
            for (int list = 0; list < 4; ++list) {
                for (const std::uint8_t* pair = entry.ranges[list]; pair[0] != 0 && pair[1] != 0; pair += 2) {
                    for (std::uint32_t c = pair[0]; c <= pair[1]; ++c) {
                        ctype[c] |= game::g_crtMbRangeFlags[list];
                    }
                }
            }
            g_crtIsMbCodePage = 1;
            g_crtMbCodePage = codePage;
            g_crtMbLocaleId = CodePageLocale(codePage);
            std::memcpy(&g_crtMbUlInfo, entry.ulInfo, sizeof(entry.ulInfo));
            SetSingleByteCases();
            return 0;
        }
        CodePage info{};
        if (DescribeCodePage(codePage, &info)) {
            g_crtMbLocaleId = 0;
            std::memset(&g_crtMbCtype, 0, sizeof(g_crtMbCtype.get()));
            g_crtMbCodePage = codePage;
            if (info.largestCharacter > 1) {
                ForEachLeadByte(info, [&](std::uint32_t c) { ctype[c] |= kMbLead; });
                for (std::uint32_t c = 1; c < kLargestByte; ++c) {
                    ctype[c] |= kMbTrail;
                }
                g_crtMbLocaleId = CodePageLocale(codePage);
                g_crtIsMbCodePage = 1;
            } else {
                g_crtIsMbCodePage = 0;
            }
            std::memset(&g_crtMbUlInfo, 0, sizeof(g_crtMbUlInfo.get()));
            SetSingleByteCases();
            return 0;
        }
        if (!g_systemCodePageAsked) {
            return -1;
        }
    }
    SetSingleByte();
    SetSingleByteCases();
    return 0;
}

bool g_mbTableInitialized = false;  // __mbctype_initialized 0x7eaabc

}  // namespace

// Purpose: The C runtime's start-up step that sets the multi-byte tables
// for the system's ANSI code page (once).
void __cdecl HostCrt_InitMbcTable() {
    if (!g_mbTableInitialized) {
        SetMultiByteCodePage(kSetMbcpAnsi);
        g_mbTableInitialized = true;
    }
}

// Purpose: _setmbcp: the multi-byte tables for a code page (the host's
// start-up calls it for the ANSI code page).
std::int32_t __cdecl HostCrt_SetMbcp(std::int32_t codePage) {
    return SetMultiByteCodePage(codePage);
}

// ---------------------------------------------------------------------------
// Multi-byte and wide characters.

namespace {

bool IsLeadByte(std::uint8_t c) {
    return (g_pctype[c] & kLeadByte) != 0;
}

bool IsMbLeadByte(std::uint8_t c) {
    return (g_crtMbCtype[c + 1u] & kMbLead) != 0;
}

}  // namespace

// Purpose: mblen: the size of the multi-byte character at `text` (the
// main window's character input).
std::int32_t __cdecl HostCrt_Mblen(const char* text, std::uint32_t count) {
    if (text == nullptr || *text == '\0' || count == 0) {
        return 0;
    }
    const std::int32_t largest = g_mbCurMax;
    if (IsLeadByte(static_cast<std::uint8_t>(*text))) {
        if (largest <= 1 || static_cast<std::int32_t>(count) < largest ||
            BytesToWide(g_crtCodePage, true, text, largest, nullptr, 0) == 0) {
            return -1;
        }
        return g_mbCurMax;
    }
    return BytesToWide(g_crtCodePage, true, text, 1, nullptr, 0) != 0 ? 1 : -1;
}

// Purpose: mbtowc: one multi-byte character as a wide character (the
// window's character input, sscanf's %C).
std::int32_t __cdecl HostCrt_Mbtowc(char16_t* wide, const char* text, std::uint32_t count) {
    if (text == nullptr || count == 0) {
        return 0;
    }
    if (*text == '\0') {
        if (wide != nullptr) {
            *wide = 0;
        }
        return 0;
    }
    if (g_crtLcHandle[kLcCtype] == 0) {
        if (wide != nullptr) {
            *wide = static_cast<std::uint8_t>(*text);
        }
        return 1;
    }
    if (IsLeadByte(static_cast<std::uint8_t>(*text))) {
        const std::int32_t largest = g_mbCurMax;
        if (largest > 1 && static_cast<std::int32_t>(count) >= largest &&
            BytesToWide(g_crtCodePage, true, text, largest, wide, wide != nullptr ? 1 : 0) != 0) {
            return g_mbCurMax;
        }
        // The original's check after a failed conversion: enough bytes and
        // a non-zero second one still count as a character.
        if (count >= static_cast<std::uint32_t>(g_mbCurMax.get()) && text[1] != '\0') {
            return g_mbCurMax;
        }
        host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
        return -1;
    }
    if (BytesToWide(g_crtCodePage, true, text, 1, wide, wide != nullptr ? 1 : 0) != 0) {
        return 1;
    }
    host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
    return -1;
}

// Purpose: wctomb: one wide character as multi-byte bytes (printf's %C).
std::int32_t __cdecl HostCrt_Wctomb(char* text, std::uint32_t wide) {
    if (text == nullptr) {
        return 0;
    }
    const auto character = static_cast<char16_t>(wide);
    if (g_crtLcHandle[kLcCtype] == 0) {
        if (static_cast<std::uint16_t>(character) > kLargestByte) {
            host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
            return -1;
        }
        *text = static_cast<char>(character);
        return 1;
    }
    bool defaultUsed = false;
    const int size = WideToBytes(g_crtCodePage, true, &character, 1, text, g_mbCurMax, &defaultUsed);
    if (size == 0 || defaultUsed) {
        host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
        return -1;
    }
    return size;
}

namespace {

// wcsncnt 0x622514.
std::uint32_t WideNCount(const char16_t* text, std::uint32_t count) {
    if (count == 0) {
        return count;
    }
    const char16_t* p = text;
    std::uint32_t left = count;
    while (*p != 0) {
        ++p;
        if (--left == 0) {
            break;
        }
    }
    if (left != 0 && *p == 0) {
        return static_cast<std::uint32_t>(p - text) + 1;
    }
    return count;
}

}  // namespace

// Purpose: wcstombs: a wide string as multi-byte text (the game's wide
// strings, CWString).
std::int32_t __cdecl HostCrt_Wcstombs(char* text, const char16_t* wide, std::uint32_t count) {
    const auto failed = [] {
        host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
        return -1;
    };
    if (text == nullptr) {
        if (g_crtLcHandle[kLcCtype] == 0) {
            return static_cast<std::int32_t>(std::char_traits<char16_t>::length(wide));
        }
        bool defaultUsed = false;
        const int size = WideToBytes(g_crtCodePage, true, wide, -1, nullptr, 0, &defaultUsed);
        if (size == 0 || defaultUsed) {
            return failed();
        }
        return size - 1;
    }
    if (count == 0) {
        return 0;
    }
    if (g_crtLcHandle[kLcCtype] == 0) {
        std::uint32_t stored = 0;
        while (stored < count) {
            if (static_cast<std::uint16_t>(wide[0]) > kLargestByte) {
                return failed();
            }
            text[stored] = static_cast<char>(wide[0]);
            if (*wide++ == 0) {
                break;
            }
            ++stored;
        }
        return static_cast<std::int32_t>(stored);
    }
    bool defaultUsed = false;
    if (g_mbCurMax == 1) {
        const std::uint32_t characters = WideNCount(wide, count);
        const int size = WideToBytes(g_crtCodePage, true, wide, static_cast<int>(characters), text,
                                             static_cast<int>(characters), &defaultUsed);
        if (size == 0 || defaultUsed) {
            return failed();
        }
        return text[size - 1] == '\0' ? size - 1 : size;
    }
    const int size = WideToBytes(g_crtCodePage, true, wide, -1, text, static_cast<int>(count), &defaultUsed);
    if (size != 0) {
        if (defaultUsed) {
            return failed();
        }
        return size - 1;
    }
    if (defaultUsed || !LastTextWasTooLong()) {
        return failed();
    }
    // The buffer is too small: character by character while they fit.
    std::uint32_t stored = 0;
    while (stored < count) {
        char bytes[4];
        const int one = WideToBytes(g_crtCodePage, false, wide, 1, bytes, g_mbCurMax, &defaultUsed);
        if (one == 0 || defaultUsed) {
            return failed();
        }
        if (static_cast<std::uint32_t>(one) + stored > count) {
            break;
        }
        for (int k = 0; k < one; ++k) {
            text[stored] = bytes[k];
            if (bytes[k] == '\0') {
                return static_cast<std::int32_t>(stored);
            }
            ++stored;
        }
        ++wide;
    }
    return static_cast<std::int32_t>(stored);
}

// Purpose: mbstowcs: multi-byte text as a wide string (CWString).
std::int32_t __cdecl HostCrt_Mbstowcs(char16_t* wide, const char* text, std::uint32_t count) {
    const auto failed = [] {
        host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
        return -1;
    };
    if (wide == nullptr) {
        if (g_crtLcHandle[kLcCtype] == 0) {
            return static_cast<std::int32_t>(std::strlen(text));
        }
        const int size = BytesToWide(g_crtCodePage, true, text, -1, nullptr, 0);
        return size == 0 ? failed() : size - 1;
    }
    if (count == 0) {
        return 0;
    }
    if (g_crtLcHandle[kLcCtype] == 0) {
        std::uint32_t stored = 0;
        while (stored < count) {
            wide[stored] = static_cast<std::uint8_t>(text[stored]);
            if (text[stored] == '\0') {
                break;
            }
            ++stored;
        }
        return static_cast<std::int32_t>(stored);
    }
    const int size = BytesToWide(g_crtCodePage, true, text, -1, wide, static_cast<int>(count));
    if (size != 0) {
        return size - 1;
    }
    if (!LastTextWasTooLong()) {
        return failed();
    }
    // The buffer is too small: the bytes of `count` characters.
    const char* p = text;
    for (std::uint32_t left = count; left != 0 && *p != '\0'; --left) {
        if (IsLeadByte(static_cast<std::uint8_t>(*p))) {
            ++p;
        }
        ++p;
    }
    const int converted = BytesToWide(g_crtCodePage, false, text, static_cast<int>(p - text), wide,
                                              static_cast<int>(count));
    return converted == 0 ? failed() : converted;
}

// Purpose: The bytes of the first `characters` characters of a text
// (_mbsnbcnt): CWString's conversion.
std::uint32_t __cdecl HostCrt_MbsCharacterBytes(const unsigned char* text, std::uint32_t characters) {
    const unsigned char* p = text;
    for (std::uint32_t left = characters; left != 0 && *p != 0; --left) {
        if (IsMbLeadByte(*p)) {
            ++p;
            if (*p == 0) {
                --p;
                break;
            }
        }
        ++p;
    }
    return static_cast<std::uint32_t>(p - text);
}

// Purpose: _mbsrchr: the last occurrence of a (multi-byte) character in a
// text (the program name in the command line).
const unsigned char* __cdecl HostCrt_Mbsrchr(const unsigned char* text, std::uint32_t character) {
    if (g_crtIsMbCodePage == 0) {
        // strrchr: the low byte of the character; 0 finds the end.
        const unsigned char* last = nullptr;
        for (const unsigned char* p = text;; ++p) {
            if (*p == static_cast<unsigned char>(character)) {
                last = p;
            }
            if (*p == 0) {
                return last;
            }
        }
    }
    const unsigned char* found = nullptr;
    const unsigned char* p = text;
    unsigned char c;
    do {
        c = *p;
        std::uint32_t value = c;
        if (IsMbLeadByte(c)) {
            c = *++p;
            if (c == 0) {
                if (found == nullptr) {
                    found = p;
                }
            } else if (character == ((value << 8) | c)) {
                found = p - 1;
            }
        } else if (character == value) {
            found = p;
        }
        ++p;
    } while (c != 0);
    return found;
}

// Purpose: _mbsupr: a text in upper case, in place (the lobby's player
// names).
unsigned char* __cdecl HostCrt_Mbsupr(unsigned char* text) {
    for (unsigned char* p = text; *p != 0; ++p) {
        const std::uint8_t type = g_crtMbCtype[*p + 1u];
        if ((type & kMbLead) != 0) {
            const char bytes[2] = {static_cast<char>(p[0]), static_cast<char>(p[1])};
            char upper[2];
            const int size =
                CrtLCMapStringA(g_crtMbLocaleId, LetterCase::Upper, bytes, 2, upper, 2, g_crtMbCodePage, true);
            if (size == 0) {
                return nullptr;
            }
            *p = static_cast<unsigned char>(upper[0]);
            if (size > 1) {
                *++p = static_cast<unsigned char>(upper[1]);
            }
        } else if ((type & kMbSingleLower) != 0) {
            *p = g_crtMbCaseMap[*p];
        }
    }
    return text;
}

// Purpose: iswascii: below 0x80 (the edit fields' character filter).
std::int32_t __cdecl HostCrt_Iswascii(std::uint32_t wide) {
    return static_cast<std::uint16_t>(wide) < kFirstNonAscii ? 1 : 0;
}

// Purpose: iswctype: the classes of a wide character (the edit fields and
// the message lines).
std::int32_t __cdecl HostCrt_Iswctype(std::uint32_t wide, std::uint32_t mask) {
    const auto character = static_cast<std::uint16_t>(wide);
    if (character == kWideEof) {
        return 0;
    }
    std::uint16_t type;
    if (character < kByteValues) {
        type = g_crtPwctype[character];
    } else {
        const char16_t text = static_cast<char16_t>(character);
        if (!CharacterKinds(&text, 1, &type)) {
            return 0;
        }
    }
    return static_cast<std::int32_t>(type & static_cast<std::uint16_t>(mask));
}

// Purpose: _isctype: the classes of a (multi-byte) character (isdigit and
// friends outside the single-byte range, sscanf).
std::int32_t __cdecl HostCrt_Isctype(std::int32_t c, std::int32_t mask) {
    if (static_cast<std::uint32_t>(c + 1) <= kByteValues) {
        return g_pctype[c] & mask;
    }
    char bytes[3];
    int length;
    if (IsLeadByte(static_cast<std::uint8_t>(c >> 8))) {
        bytes[0] = static_cast<char>(c >> 8);
        bytes[1] = static_cast<char>(c);
        bytes[2] = 0;
        length = 2;
    } else {
        bytes[0] = static_cast<char>(c);
        bytes[1] = 0;
        length = 1;
    }
    std::uint16_t type[2] = {};
    if (!CrtGetStringTypeA(bytes, length, type, 0, true)) {
        return 0;
    }
    return type[0] & mask;
}

S3RE_HOST_CRT(0x00620001, setlocale, HostCrt_Setlocale);
S3RE_HOST_CRT(0x00627065, __init_ctype, HostCrt_InitCtype);
S3RE_HOST_CRT(0x006262aa, __initmbctable, HostCrt_InitMbcTable);
S3RE_HOST_CRT(0x00625ed2, _setmbcp, HostCrt_SetMbcp);
S3RE_HOST_CRT(0x0062079d, mblen, HostCrt_Mblen);
S3RE_HOST_CRT(0x00620677, mbtowc, HostCrt_Mbtowc);
S3RE_HOST_CRT(0x0062b832, wctomb, HostCrt_Wctomb);
S3RE_HOST_CRT(0x00622308, wcstombs, HostCrt_Wcstombs);
S3RE_HOST_CRT(0x00622587, mbstowcs, HostCrt_Mbstowcs);
S3RE_HOST_CRT(0x00622543, _mbsnbcnt, HostCrt_MbsCharacterBytes);
S3RE_HOST_CRT(0x0061f783, _mbsrchr, HostCrt_Mbsrchr);
S3RE_HOST_CRT(0x0061febf, _mbsupr, HostCrt_Mbsupr);
S3RE_HOST_CRT(0x0061fe38, iswascii, HostCrt_Iswascii);
S3RE_HOST_CRT(0x0061fe44, iswctype, HostCrt_Iswctype);
S3RE_HOST_CRT(0x006256cf, _isctype, HostCrt_Isctype);

}  // namespace s3re::msvc6
