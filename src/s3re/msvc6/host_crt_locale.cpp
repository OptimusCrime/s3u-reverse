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
//              __lc_codepage (byte <-> wchar_t 0..255 in the C locale).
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
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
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
constexpr DWORD kStrictMbFlags = MB_PRECOMPOSED | MB_ERR_INVALID_CHARS;  // 9
constexpr DWORD kWcFlags = WC_COMPOSITECHECK | WC_SEPCHARS;              // 0x220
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

// __crtGetStringTypeA 0x62bd7a.
bool CrtGetStringTypeA(DWORD infoType, const char* source, int count, WORD* types, UINT codePage, bool strict) {
    if (codePage == 0) {
        codePage = g_crtCodePage;
    }
    const int wideCount = MultiByteToWideChar(codePage, strict ? kStrictMbFlags : MB_PRECOMPOSED, source, count,
                                              nullptr, 0);
    if (wideCount == 0) {
        return false;
    }
    std::vector<wchar_t> wide(static_cast<std::size_t>(wideCount));
    const int converted = MultiByteToWideChar(codePage, MB_PRECOMPOSED, source, count, wide.data(), wideCount);
    if (converted == 0) {
        return false;
    }
    return GetStringTypeW(infoType, wide.data(), converted, types) != FALSE;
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
int CrtLCMapStringA(LCID locale, DWORD flags, const char* source, int count, char* destination, int destinationCount,
                    UINT codePage, bool strict) {
    if (count > 0) {
        count = StrNCount(source, count);
    }
    if (codePage == 0) {
        codePage = g_crtCodePage;
    }
    const int inCount = MultiByteToWideChar(codePage, strict ? kStrictMbFlags : MB_PRECOMPOSED, source, count,
                                            nullptr, 0);
    if (inCount == 0) {
        return 0;
    }
    std::vector<wchar_t> in(static_cast<std::size_t>(inCount));
    if (MultiByteToWideChar(codePage, MB_PRECOMPOSED, source, count, in.data(), inCount) == 0) {
        return 0;
    }
    const int outCount = LCMapStringW(locale, flags, in.data(), inCount, nullptr, 0);
    if (outCount == 0) {
        return 0;
    }
    std::vector<wchar_t> out(static_cast<std::size_t>(outCount));
    if (LCMapStringW(locale, flags, in.data(), inCount, out.data(), outCount) == 0) {
        return 0;
    }
    return WideCharToMultiByte(codePage, kWcFlags, out.data(), outCount, destinationCount != 0 ? destination : nullptr,
                               destinationCount, nullptr, nullptr);
}

// __crtGetLocaleInfoA 0x62e08c.
int CrtGetLocaleInfoA(LCID locale, LCTYPE type, char* buffer, int size) {
    const int wideSize = GetLocaleInfoW(locale, type, nullptr, 0);
    if (wideSize == 0) {
        return 0;
    }
    std::vector<wchar_t> wide(static_cast<std::size_t>(wideSize));
    if (GetLocaleInfoW(locale, type, wide.data(), wideSize) == 0) {
        return 0;
    }
    return WideCharToMultiByte(g_crtCodePage, kWcFlags, wide.data(), -1, size != 0 ? buffer : nullptr, size,
                               nullptr, nullptr);
}

// __getlocaleinfo(LC_STR_TYPE, ...) 0x62bf40: a copy on the host heap,
// null when Windows has no answer.
char* LocaleString(LCID locale, LCTYPE type) {
    constexpr int kStaticBuffer = 128;
    char buffer[kStaticBuffer];
    int size = CrtGetLocaleInfoA(locale, type, buffer, kStaticBuffer);
    std::vector<char> large;
    const char* text = buffer;
    if (size == 0) {
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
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
void ForEachLeadByte(const CPINFO& info, Visit visit) {
    for (const BYTE* pair = info.LeadByte; pair[0] != 0 && pair[1] != 0; pair += 2) {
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
        wchar_t digits[4] = {};
        if (GetLocaleInfoW(g_crtLcId[kLcCtype].language, LOCALE_IDEFAULTANSICODEPAGE, digits, 4) == 0) {
            return 1;
        }
        std::uint8_t value = 0;
        for (wchar_t digit : digits) {
            if (digit < L'0' || digit > L'9') {
                break;
            }
            value = static_cast<std::uint8_t>(value * 10 + (digit - L'0'));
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
    CPINFO info{};
    if (!GetCPInfo(g_crtCodePage, &info) || info.MaxCharSize > kLargestMbCharSize) {
        ReleaseTables(ctype, wideCtype);
        return 1;
    }
    g_mbCurMax = static_cast<std::int32_t>(info.MaxCharSize);
    if (g_mbCurMax > 1) {
        ForEachLeadByte(info, [&](std::uint32_t c) { bytes[c] = 0; });
    }
    if (!CrtGetStringTypeA(CT_CTYPE1, bytes, kByteValues, ctype + 1, 0, false)) {
        ReleaseTables(ctype, wideCtype);
        return 1;
    }
    ctype[0] = 0;
    wchar_t wide[kByteValues];
    for (std::uint32_t c = 0; c < kByteValues; ++c) {
        wide[c] = static_cast<wchar_t>(c);
    }
    if (!GetStringTypeW(CT_CTYPE1, wide, kByteValues, wideCtype + 1)) {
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
        const LCID locale = g_crtLcId[kLcNumeric].country;
        names.decimalPoint = LocaleString(locale, LOCALE_SDECIMAL);
        names.thousandsSeparator = LocaleString(locale, LOCALE_STHOUSAND);
        names.grouping = LocaleString(locale, LOCALE_SGROUPING);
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

// _get_lc_time 0x626740: day names Sunday first (LOCALE_S...DAYNAME7 is
// Sunday), months, AM / PM in the language; the date and time formats in
// the country.
bool ReadTimeNames(TimeNames* names) {
    constexpr int kAbbreviatedDays = 0, kDays = 7, kAbbreviatedMonths = 14, kMonths = 26, kAmPm = 38;
    constexpr int kShortDate = 40, kLongDate = 41, kTimeFormat = 42;
    const LCID language = g_crtLcId[kLcTime].language;
    const LCID country = g_crtLcId[kLcTime].country;
    struct Field {
        int index;
        LCID locale;
        LCTYPE type;
    };
    std::vector<Field> fields;
    for (int day = 0; day < 7; ++day) {
        const int windowsDay = day == 0 ? 6 : day - 1;  // Monday is LOCALE_SDAYNAME1
        fields.push_back({kAbbreviatedDays + day, language, static_cast<LCTYPE>(LOCALE_SABBREVDAYNAME1 + windowsDay)});
    }
    for (int day = 0; day < 7; ++day) {
        const int windowsDay = day == 0 ? 6 : day - 1;
        fields.push_back({kDays + day, language, static_cast<LCTYPE>(LOCALE_SDAYNAME1 + windowsDay)});
    }
    for (int month = 0; month < 12; ++month) {
        fields.push_back({kAbbreviatedMonths + month, language,
                          static_cast<LCTYPE>(LOCALE_SABBREVMONTHNAME1 + month)});
    }
    for (int month = 0; month < 12; ++month) {
        fields.push_back({kMonths + month, language, static_cast<LCTYPE>(LOCALE_SMONTHNAME1 + month)});
    }
    fields.push_back({kAmPm, language, LOCALE_S1159});
    fields.push_back({kAmPm + 1, language, LOCALE_S2359});
    fields.push_back({kShortDate, country, LOCALE_SSHORTDATE});
    fields.push_back({kLongDate, country, LOCALE_SLONGDATE});
    fields.push_back({kTimeFormat, country, LOCALE_STIMEFORMAT});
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
    const LCID locale = GetUserDefaultLCID();
    char digits[8];
    const char* codePageText = in.codePage.c_str();
    if (in.codePage.empty() || in.codePage == "ACP") {
        if (GetLocaleInfoA(locale, LOCALE_IDEFAULTANSICODEPAGE, digits, sizeof(digits)) == 0) {
            return false;
        }
        codePageText = digits;
    } else if (in.codePage == "OCP") {
        if (GetLocaleInfoA(locale, LOCALE_IDEFAULTCODEPAGE, digits, sizeof(digits)) == 0) {
            return false;
        }
        codePageText = digits;
    }
    const long codePage = std::atol(codePageText);
    if (codePage == 0 || !IsValidCodePage(static_cast<WORD>(codePage))) {
        return false;
    }
    if (!IsValidLocale(locale, LCID_INSTALLED)) {
        return false;
    }
    if (id != nullptr) {
        id->language = LANGIDFROMLCID(locale);
        id->country = LANGIDFROMLCID(locale);
        id->codePage = static_cast<std::uint16_t>(codePage);
    }
    if (out != nullptr) {
        char language[kMaxLanguage];
        char country[kMaxCountry];
        if (GetLocaleInfoA(locale, LOCALE_SENGLANGUAGE, language, sizeof(language)) == 0 ||
            GetLocaleInfoA(locale, LOCALE_SENGCOUNTRY, country, sizeof(country)) == 0) {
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
        return static_cast<int>(GetOEMCP());
    }
    if (codePage == kSetMbcpAnsi) {
        g_systemCodePageAsked = true;
        return static_cast<int>(GetACP());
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
    CPINFO info{};
    if (GetCPInfo(g_crtMbCodePage, &info) == TRUE) {
        char bytes[kByteValues];
        for (std::uint32_t c = 0; c < kByteValues; ++c) {
            bytes[c] = static_cast<char>(c);
        }
        bytes[0] = ' ';
        for (const BYTE* pair = info.LeadByte; pair[0] != 0; pair += 2) {
            if (pair[0] <= pair[1]) {
                std::memset(bytes + pair[0], ' ', pair[1] - pair[0] + 1u);
            }
        }
        WORD types[kByteValues] = {};
        char lower[kByteValues] = {};
        char upper[kByteValues] = {};
        CrtGetStringTypeA(CT_CTYPE1, bytes, kByteValues, types, g_crtMbCodePage, false);
        CrtLCMapStringA(g_crtMbLocaleId, LCMAP_LOWERCASE, bytes, kByteValues, lower, kByteValues, g_crtMbCodePage,
                        false);
        CrtLCMapStringA(g_crtMbLocaleId, LCMAP_UPPERCASE, bytes, kByteValues, upper, kByteValues, g_crtMbCodePage,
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
        CPINFO info{};
        if (GetCPInfo(codePage, &info) == TRUE) {
            g_crtMbLocaleId = 0;
            std::memset(&g_crtMbCtype, 0, sizeof(g_crtMbCtype.get()));
            g_crtMbCodePage = codePage;
            if (info.MaxCharSize > 1) {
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
            MultiByteToWideChar(g_crtCodePage, kStrictMbFlags, text, largest, nullptr, 0) == 0) {
            return -1;
        }
        return g_mbCurMax;
    }
    return MultiByteToWideChar(g_crtCodePage, kStrictMbFlags, text, 1, nullptr, 0) != 0 ? 1 : -1;
}

// Purpose: mbtowc: one multi-byte character as a wide character (the
// window's character input, sscanf's %C).
std::int32_t __cdecl HostCrt_Mbtowc(wchar_t* wide, const char* text, std::uint32_t count) {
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
            MultiByteToWideChar(g_crtCodePage, kStrictMbFlags, text, largest, wide, wide != nullptr ? 1 : 0) != 0) {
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
    if (MultiByteToWideChar(g_crtCodePage, kStrictMbFlags, text, 1, wide, wide != nullptr ? 1 : 0) != 0) {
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
    const auto character = static_cast<wchar_t>(wide);
    if (g_crtLcHandle[kLcCtype] == 0) {
        if (static_cast<std::uint16_t>(character) > kLargestByte) {
            host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
            return -1;
        }
        *text = static_cast<char>(character);
        return 1;
    }
    BOOL defaultUsed = FALSE;
    const int size = WideCharToMultiByte(g_crtCodePage, kWcFlags, &character, 1, text, g_mbCurMax, nullptr,
                                         &defaultUsed);
    if (size == 0 || defaultUsed) {
        host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
        return -1;
    }
    return size;
}

namespace {

// wcsncnt 0x622514.
std::uint32_t WideNCount(const wchar_t* text, std::uint32_t count) {
    if (count == 0) {
        return count;
    }
    const wchar_t* p = text;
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
std::int32_t __cdecl HostCrt_Wcstombs(char* text, const wchar_t* wide, std::uint32_t count) {
    const auto failed = [] {
        host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
        return -1;
    };
    if (text == nullptr) {
        if (g_crtLcHandle[kLcCtype] == 0) {
            return static_cast<std::int32_t>(std::wcslen(wide));
        }
        BOOL defaultUsed = FALSE;
        const int size = WideCharToMultiByte(g_crtCodePage, kWcFlags, wide, -1, nullptr, 0, nullptr, &defaultUsed);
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
    BOOL defaultUsed = FALSE;
    if (g_mbCurMax == 1) {
        const std::uint32_t characters = WideNCount(wide, count);
        const int size = WideCharToMultiByte(g_crtCodePage, kWcFlags, wide, static_cast<int>(characters), text,
                                             static_cast<int>(characters), nullptr, &defaultUsed);
        if (size == 0 || defaultUsed) {
            return failed();
        }
        return text[size - 1] == '\0' ? size - 1 : size;
    }
    const int size = WideCharToMultiByte(g_crtCodePage, kWcFlags, wide, -1, text, static_cast<int>(count), nullptr,
                                         &defaultUsed);
    if (size != 0) {
        if (defaultUsed) {
            return failed();
        }
        return size - 1;
    }
    if (defaultUsed || GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
        return failed();
    }
    // The buffer is too small: character by character while they fit.
    std::uint32_t stored = 0;
    while (stored < count) {
        char bytes[4];
        const int one = WideCharToMultiByte(g_crtCodePage, 0, wide, 1, bytes, g_mbCurMax, nullptr, &defaultUsed);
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
std::int32_t __cdecl HostCrt_Mbstowcs(wchar_t* wide, const char* text, std::uint32_t count) {
    const auto failed = [] {
        host_crt::SetErrno(host_crt::kErrnoIllegalSequence);
        return -1;
    };
    if (wide == nullptr) {
        if (g_crtLcHandle[kLcCtype] == 0) {
            return static_cast<std::int32_t>(std::strlen(text));
        }
        const int size = MultiByteToWideChar(g_crtCodePage, kStrictMbFlags, text, -1, nullptr, 0);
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
    const int size = MultiByteToWideChar(g_crtCodePage, kStrictMbFlags, text, -1, wide, static_cast<int>(count));
    if (size != 0) {
        return size - 1;
    }
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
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
    const int converted = MultiByteToWideChar(g_crtCodePage, MB_PRECOMPOSED, text, static_cast<int>(p - text), wide,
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
                CrtLCMapStringA(g_crtMbLocaleId, LCMAP_UPPERCASE, bytes, 2, upper, 2, g_crtMbCodePage, true);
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
    WORD type;
    if (character < kByteValues) {
        type = g_crtPwctype[character];
    } else {
        const wchar_t text = static_cast<wchar_t>(character);
        if (!GetStringTypeW(CT_CTYPE1, &text, 1, &type)) {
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
    WORD type[2] = {};
    if (!CrtGetStringTypeA(CT_CTYPE1, bytes, length, type, 0, true)) {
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


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the original (at its address, with the original C runtime of the
// injected build) against the host versions on the same inputs. Both read
// and write the same static locale data, so every case starts from the C
// locale and the data is put back afterwards.

namespace {

using SetlocaleFn = const char*(__cdecl*)(std::int32_t category, const char* locale);
using SetMbcpFn = std::int32_t(__cdecl*)(std::int32_t codePage);
using MblenFn = std::int32_t(__cdecl*)(const char* text, std::uint32_t count);
using MbtowcFn = std::int32_t(__cdecl*)(wchar_t* wide, const char* text, std::uint32_t count);
using WctombFn = std::int32_t(__cdecl*)(char* text, std::uint32_t wide);
using WcstombsFn = std::int32_t(__cdecl*)(char* text, const wchar_t* wide, std::uint32_t count);
using MbstowcsFn = std::int32_t(__cdecl*)(wchar_t* wide, const char* text, std::uint32_t count);
using MbsnbcntFn = std::uint32_t(__cdecl*)(const unsigned char* text, std::uint32_t characters);
using MbsrchrFn = const unsigned char*(__cdecl*)(const unsigned char* text, std::uint32_t character);
using MbsuprFn = unsigned char*(__cdecl*)(unsigned char* text);
using IswasciiFn = std::int32_t(__cdecl*)(std::uint32_t wide);
using IswctypeFn = std::int32_t(__cdecl*)(std::uint32_t wide, std::uint32_t mask);
using IsctypeFn = std::int32_t(__cdecl*)(std::int32_t c, std::int32_t mask);

const auto OriginalSetlocale = reinterpret_cast<SetlocaleFn>(0x00620001);
const auto OriginalSetMbcp = reinterpret_cast<SetMbcpFn>(0x00625ed2);

struct MbFunctions {
    MblenFn mblen;
    MbtowcFn mbtowc;
    WctombFn wctomb;
    WcstombsFn wcstombs;
    MbstowcsFn mbstowcs;
    MbsnbcntFn mbsnbcnt;
    MbsrchrFn mbsrchr;
    MbsuprFn mbsupr;
    IswasciiFn iswascii;
    IswctypeFn iswctype;
    IsctypeFn isctype;
};

const MbFunctions kOriginalMb{
    reinterpret_cast<MblenFn>(0x0062079d),    reinterpret_cast<MbtowcFn>(0x00620677),
    reinterpret_cast<WctombFn>(0x0062b832),   reinterpret_cast<WcstombsFn>(0x00622308),
    reinterpret_cast<MbstowcsFn>(0x00622587), reinterpret_cast<MbsnbcntFn>(0x00622543),
    reinterpret_cast<MbsrchrFn>(0x0061f783),  reinterpret_cast<MbsuprFn>(0x0061febf),
    reinterpret_cast<IswasciiFn>(0x0061fe38), reinterpret_cast<IswctypeFn>(0x0061fe44),
    reinterpret_cast<IsctypeFn>(0x006256cf)};

const MbFunctions kHostMb{&HostCrt_Mblen,   &HostCrt_Mbtowc,  &HostCrt_Wctomb,  &HostCrt_Wcstombs,
                          &HostCrt_Mbstowcs, &HostCrt_MbsCharacterBytes, &HostCrt_Mbsrchr,
                          &HostCrt_Mbsupr,  &HostCrt_Iswascii, &HostCrt_Iswctype, &HostCrt_Isctype};

// The locale data both versions write.
struct LocaleGlobals {
    std::uint32_t handle[kLcCount];
    CrtLocaleId id[kLcCount];
    std::uint32_t codePage;
    std::uint32_t collateCodePage;
    const std::uint16_t* ctype;
    const std::uint16_t* wideCtype;
    std::int32_t mbCurMax;
    char decimalPoint;
    std::int32_t decimalPointLength;
    void* timeNames;
};

LocaleGlobals SaveLocale() {
    LocaleGlobals saved{};
    std::memcpy(saved.handle, &g_crtLcHandle, sizeof(saved.handle));
    std::memcpy(saved.id, &g_crtLcId, sizeof(saved.id));
    saved.codePage = g_crtCodePage;
    saved.collateCodePage = g_crtLcCollateCodePage;
    saved.ctype = g_pctype;
    saved.wideCtype = g_crtPwctype;
    saved.mbCurMax = g_mbCurMax;
    saved.decimalPoint = g_crtDecimalPoint;
    saved.decimalPointLength = g_crtDecimalPointLength;
    saved.timeNames = g_crtLcTimeCurrent;
    return saved;
}

void RestoreLocale(const LocaleGlobals& saved) {
    std::memcpy(&g_crtLcHandle, saved.handle, sizeof(saved.handle));
    std::memcpy(&g_crtLcId, saved.id, sizeof(saved.id));
    g_crtCodePage = saved.codePage;
    g_crtLcCollateCodePage = saved.collateCodePage;
    g_pctype = saved.ctype;
    g_crtPwctype = saved.wideCtype;
    g_mbCurMax = saved.mbCurMax;
    g_crtDecimalPoint = saved.decimalPoint;
    g_crtDecimalPointLength = saved.decimalPointLength;
    g_crtLcTimeCurrent = saved.timeNames;
}

void AppendHex(std::string& out, const void* data, std::size_t size) {
    static const char kDigits[] = "0123456789abcdef";
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    for (std::size_t k = 0; k < size; ++k) {
        out += kDigits[bytes[k] >> 4];
        out += kDigits[bytes[k] & 15];
    }
}

// Everything a setlocale call left behind, as text (its own tables by
// content, names by value).
std::string DescribeLocale(SetlocaleFn setlocale, const char* result) {
    std::string out = result != nullptr ? std::string("result=") + result : std::string("result=null");
    for (int category = kLcAll; category <= kLcTime; ++category) {
        const char* name = setlocale(category, nullptr);
        out += "\nquery";
        out += static_cast<char>('0' + category);
        out += '=';
        out += name != nullptr ? name : "(null)";
    }
    out += "\nhandles=";
    AppendHex(out, &g_crtLcHandle, sizeof(g_crtLcHandle.get()));
    out += "\nids=";
    AppendHex(out, &g_crtLcId, sizeof(g_crtLcId.get()));
    out += "\ncodepages=";
    AppendHex(out, &g_crtCodePage, 4);
    AppendHex(out, &g_crtLcCollateCodePage, 4);
    out += "\nmbcurmax=";
    AppendHex(out, &g_mbCurMax, 4);
    out += "\ndecimal=";
    AppendHex(out, &g_crtDecimalPoint, 1);
    AppendHex(out, &g_crtDecimalPointLength, 4);
    const bool cCtype = g_pctype == &game::g_crtCtypeC[1];
    out += cCtype ? "\nctype=C" : "\nctype=";
    if (!cCtype) {
        AppendHex(out, g_pctype - 1, (kByteValues + 1) * 2);
    }
    const bool cWide = g_crtPwctype == &game::g_crtCtypeC[1];
    out += cWide ? "\nwctype=C" : "\nwctype=";
    if (!cWide) {
        AppendHex(out, g_crtPwctype - 1, (kByteValues + 1) * 2);
    }
    if (g_crtLcTimeCurrent == &game::g_crtLcTimeC) {
        out += "\ntime=C";
    } else {
        const auto* names = static_cast<const TimeNames*>(g_crtLcTimeCurrent.get());
        for (const char* text : names->text) {
            out += "\ntime:";
            out += text != nullptr ? text : "(null)";
        }
    }
    return out;
}

struct SetlocaleCall {
    std::int32_t category;
    const char* locale;
};

void ReportDifference(test::Context& ctx, int line, const char* what, const std::string& a, const std::string& b) {
    std::size_t at = 0;
    while (at < a.size() && at < b.size() && a[at] == b[at]) {
        ++at;
    }
    const std::size_t from = at > 40 ? at - 40 : 0;
    ctx.Fail(__FILE__, line, "%s differs at %u:\n  original ...%.120s\n  host     ...%.120s", what,
             static_cast<unsigned>(at), a.c_str() + from, b.c_str() + from);
}

void CompareSetlocale(test::Context& ctx, SetlocaleFn host) {
    static const char* const kNames[] = {"C", ".ACP", "", ".OCP", ".1252", ".437", ".850", ".932", ".936",
                                         ".65001", ".99999", ".", "1252", "ACP"};
    std::vector<std::vector<SetlocaleCall>> sequences;
    for (const char* name : kNames) {
        for (std::int32_t category = kLcAll; category <= kLcTime; ++category) {
            sequences.push_back({{category, name}});
        }
    }
    sequences.push_back({{-1, "C"}});
    sequences.push_back({{6, "C"}});
    sequences.push_back({{kLcNumeric, ".ACP"}, {kLcTime, ".OCP"}, {kLcAll, nullptr}});
    sequences.push_back({{kLcCollate, ".1252"}, {kLcAll, ".ACP"}});
    sequences.push_back({{kLcAll, ".ACP"}, {kLcCtype, "C"}, {kLcAll, nullptr}});
    sequences.push_back({{kLcAll, ".932"}, {kLcAll, ".ACP"}, {kLcAll, ".932"}});
    sequences.push_back({{kLcAll, ".ACP"}, {kLcAll, ".65001"}});
    sequences.push_back({{kLcAll, ".437"}, {kLcAll, ""}, {kLcTime, ""}});

    const char* initial = OriginalSetlocale(kLcAll, nullptr);
    const std::string initialName = initial != nullptr ? initial : "C";
    const LocaleGlobals initialGlobals = SaveLocale();
    for (const auto& sequence : sequences) {
        // Both sides start from the same data: the original's after its
        // "C" (a failed category keeps its LC_ID and __mb_cur_max is never
        // reset, so earlier sequences leave traces).
        std::vector<std::string> original;
        OriginalSetlocale(kLcAll, "C");
        const LocaleGlobals start = SaveLocale();
        for (const SetlocaleCall& call : sequence) {
            original.push_back(DescribeLocale(OriginalSetlocale, OriginalSetlocale(call.category, call.locale)));
        }
        OriginalSetlocale(kLcAll, "C");
        const LocaleGlobals reset = SaveLocale();

        std::vector<std::string> ours;
        host(kLcAll, "C");
        RestoreLocale(start);
        for (const SetlocaleCall& call : sequence) {
            ours.push_back(DescribeLocale(host, host(call.category, call.locale)));
        }
        host(kLcAll, "C");
        RestoreLocale(reset);

        for (std::size_t k = 0; k < sequence.size(); ++k) {
            if (original[k] != ours[k]) {
                ReportDifference(ctx, __LINE__, "setlocale", original[k], ours[k]);
                ctx.Fail(__FILE__, __LINE__, "  call %u of a sequence: setlocale(%d, \"%s\")", static_cast<unsigned>(k),
                         sequence[k].category, sequence[k].locale != nullptr ? sequence[k].locale : "(null)");
                break;
            }
        }
    }
    OriginalSetlocale(kLcAll, initialName.c_str());
    g_mbCurMax = initialGlobals.mbCurMax;
}

// Deliberately wrong: forgets LC_COLLATE's code page.
const char* __cdecl WrongSetlocale(std::int32_t category, const char* locale) {
    const char* result = HostCrt_Setlocale(category, locale);
    g_crtLcCollateCodePage = 0;
    return result;
}

// The multi-byte tables _setmbcp fills.
struct MbGlobals {
    std::uint8_t ctype[257];
    std::uint8_t caseMap[256];
    std::uint32_t codePage;
    std::int32_t isMb;
    std::uint32_t ulInfo[3];
    std::uint32_t locale;

    static MbGlobals Save() {
        MbGlobals saved;
        std::memcpy(saved.ctype, &g_crtMbCtype, sizeof(saved.ctype));
        std::memcpy(saved.caseMap, &g_crtMbCaseMap, sizeof(saved.caseMap));
        saved.codePage = g_crtMbCodePage;
        saved.isMb = g_crtIsMbCodePage;
        std::memcpy(saved.ulInfo, &g_crtMbUlInfo, sizeof(saved.ulInfo));
        saved.locale = g_crtMbLocaleId;
        return saved;
    }
    void Restore() const {
        std::memcpy(&g_crtMbCtype, ctype, sizeof(ctype));
        std::memcpy(&g_crtMbCaseMap, caseMap, sizeof(caseMap));
        g_crtMbCodePage = codePage;
        g_crtIsMbCodePage = isMb;
        std::memcpy(&g_crtMbUlInfo, ulInfo, sizeof(ulInfo));
        g_crtMbLocaleId = locale;
    }
};

std::string DescribeMb(std::int32_t result) {
    std::string out = "result=";
    AppendHex(out, &result, 4);
    out += " tables=";
    const MbGlobals now = MbGlobals::Save();
    AppendHex(out, &now, sizeof(now));
    return out;
}

constexpr std::uint32_t kForgetCodePage = 0x5eed;  // not a code page: forces _setmbcp to recompute

void CompareSetMbcp(test::Context& ctx, SetMbcpFn host) {
    static const std::int32_t kCodePages[] = {0,   1252, 932,   936,   949,  950,   437, 850, 1250,
                                              874, 1361, 65001, 12345, kSetMbcpOem, kSetMbcpAnsi, kSetMbcpLocale};
    const MbGlobals initial = MbGlobals::Save();
    for (std::int32_t codePage : kCodePages) {
        for (int locale = 0; locale < 2; ++locale) {
            // -4 takes LC_CTYPE's code page: once from the C locale (0), once from 932.
            if (codePage == kSetMbcpSbcs && locale != 0) {
                // Not comparable: setSBUpLow 0x626125 asks GetCPInfo(0) (the
                // ANSI code page, no lead bytes) but __crtGetStringTypeA
                // converts with __lc_codepage 932, whose lead bytes merge
                // pairs, so fewer than 256 types are written and the rest of
                // the original's stack array is uninitialized (the full
                // --test of 2026-12-14 failed here at byte 0xe5, alone it
                // passed). The game never runs with LC_CTYPE 932.
                continue;
            }
            const std::uint32_t savedLcCodePage = g_crtCodePage;
            g_crtCodePage = locale == 0 ? 0 : 932;
            g_crtMbCodePage = kForgetCodePage;
            const std::string original = DescribeMb(OriginalSetMbcp(codePage));
            initial.Restore();
            g_crtMbCodePage = kForgetCodePage;
            const std::string ours = DescribeMb(host(codePage));
            initial.Restore();
            g_crtCodePage = savedLcCodePage;
            if (original != ours) {
                ReportDifference(ctx, __LINE__, "_setmbcp", original, ours);
                ctx.Fail(__FILE__, __LINE__, "  _setmbcp(%d), __lc_codepage %d", codePage, locale == 0 ? 0 : 932);
            }
        }
    }
}

// Deliberately wrong: _setmbcp without the single-byte case map.
std::int32_t __cdecl WrongSetMbcp(std::int32_t codePage) {
    const std::int32_t result = HostCrt_SetMbcp(codePage);
    std::memset(&g_crtMbCaseMap, 0, sizeof(g_crtMbCaseMap.get()));
    return result;
}

std::int32_t& OriginalErrno() {
    return CrtGetPtd()->errnoValue;
}

std::int32_t& HostErrno() {
    return host_crt::CurrentThreadData()->errnoValue;
}

// A random text of bytes likely to matter: ASCII, lead bytes of the
// double-byte code pages, high bytes, zeros.
void RandomText(test::Rng& rng, unsigned char* text, std::size_t size) {
    for (std::size_t k = 0; k < size; ++k) {
        switch (rng.Below(6)) {
        case 0: text[k] = static_cast<unsigned char>('a' + rng.Below(26)); break;
        case 1: text[k] = static_cast<unsigned char>('A' + rng.Below(26)); break;
        case 2: text[k] = static_cast<unsigned char>(0x81 + rng.Below(0x1f)); break;  // 932 lead bytes
        case 3: text[k] = static_cast<unsigned char>(0xe0 + rng.Below(0x1d)); break;
        case 4: text[k] = static_cast<unsigned char>(rng.Chance(1, 8) ? 0 : rng.Below(256)); break;
        default: text[k] = static_cast<unsigned char>(0x40 + rng.Below(0x80)); break;
        }
    }
}

wchar_t RandomWide(test::Rng& rng) {
    static const wchar_t kInteresting[] = {0x3042, 0x65e5, 0x672c, 0x20ac, 0x00e4, 0x00df, 0x0152, 0x4e2d,
                                           0xac00, 0xff21, 0xfffe, 0xd800, 0x0391};
    switch (rng.Below(5)) {
    case 0: return static_cast<wchar_t>(rng.Below(0x80));
    case 1: return static_cast<wchar_t>(0x80 + rng.Below(0x80));
    case 2: return kInteresting[rng.Below(sizeof(kInteresting) / sizeof(kInteresting[0]))];
    case 3: return static_cast<wchar_t>(rng.Below(0x10000));
    default: return static_cast<wchar_t>('a' + rng.Below(26));
    }
}

constexpr std::size_t kTextSize = 24;
constexpr std::uint8_t kGuard = 0xcd;

void CompareMultiByte(test::Context& ctx, const MbFunctions& host, const char* locale) {
    test::Rng& rng = ctx.rng();
    const auto check = [&](bool same, const char* function, int line) {
        if (!same) {
            ctx.Fail(__FILE__, line, "  %s in locale \"%s\"", function, locale);
        }
        return same;
    };
    for (int i = 0; i < 400; ++i) {
        unsigned char text[kTextSize + 1];
        RandomText(rng, text, kTextSize);
        text[rng.Below(kTextSize) + 1] = 0;
        text[kTextSize] = 0;
        const char* source = reinterpret_cast<const char*>(text);
        const std::uint32_t count = rng.Below(6);
        const bool nullText = rng.Chance(1, 20);

        OriginalErrno() = 0;
        HostErrno() = 0;
        const std::int32_t lenA = kOriginalMb.mblen(nullText ? nullptr : source, count);
        const std::int32_t lenB = host.mblen(nullText ? nullptr : source, count);
        if (!check(lenA == lenB, "mblen", __LINE__)) {
            return;
        }

        wchar_t wideA[2] = {0xcccc, 0xcccc};
        wchar_t wideB[2] = {0xcccc, 0xcccc};
        const bool nullWide = rng.Chance(1, 5);
        const std::int32_t toA = kOriginalMb.mbtowc(nullWide ? nullptr : wideA, nullText ? nullptr : source, count);
        const std::int32_t toB = host.mbtowc(nullWide ? nullptr : wideB, nullText ? nullptr : source, count);
        if (!check(toA == toB && std::memcmp(wideA, wideB, sizeof(wideA)) == 0 && OriginalErrno() == HostErrno(),
                   "mbtowc", __LINE__)) {
            return;
        }

        const std::uint32_t wide = RandomWide(rng) | (rng.Next32() & 0xffff0000u);
        char bytesA[8];
        char bytesB[8];
        std::memset(bytesA, kGuard, sizeof(bytesA));
        std::memset(bytesB, kGuard, sizeof(bytesB));
        const bool nullBytes = rng.Chance(1, 10);
        const std::int32_t fromA = kOriginalMb.wctomb(nullBytes ? nullptr : bytesA, wide);
        const std::int32_t fromB = host.wctomb(nullBytes ? nullptr : bytesB, wide);
        if (!check(fromA == fromB && std::memcmp(bytesA, bytesB, sizeof(bytesA)) == 0 && OriginalErrno() == HostErrno(),
                   "wctomb", __LINE__)) {
            return;
        }

        wchar_t wideText[16];
        const std::uint32_t wideLength = rng.Below(12);
        for (std::uint32_t k = 0; k < wideLength; ++k) {
            wideText[k] = RandomWide(rng);
            if (wideText[k] == 0) {
                wideText[k] = L'x';
            }
        }
        wideText[wideLength] = 0;
        const std::uint32_t limit = rng.Below(28);
        char outA[40];
        char outB[40];
        std::memset(outA, kGuard, sizeof(outA));
        std::memset(outB, kGuard, sizeof(outB));
        const bool nullOut = rng.Chance(1, 8);
        const std::int32_t convA = kOriginalMb.wcstombs(nullOut ? nullptr : outA, wideText, limit);
        const std::int32_t convB = host.wcstombs(nullOut ? nullptr : outB, wideText, limit);
        if (!check(convA == convB && std::memcmp(outA, outB, sizeof(outA)) == 0 && OriginalErrno() == HostErrno(),
                   "wcstombs", __LINE__)) {
            return;
        }

        wchar_t wideOutA[32];
        wchar_t wideOutB[32];
        std::memset(wideOutA, kGuard, sizeof(wideOutA));
        std::memset(wideOutB, kGuard, sizeof(wideOutB));
        const std::uint32_t wideLimit = rng.Below(28);
        const std::int32_t backA = kOriginalMb.mbstowcs(nullOut ? nullptr : wideOutA, source, wideLimit);
        const std::int32_t backB = host.mbstowcs(nullOut ? nullptr : wideOutB, source, wideLimit);
        if (!check(backA == backB && std::memcmp(wideOutA, wideOutB, sizeof(wideOutA)) == 0 &&
                       OriginalErrno() == HostErrno(),
                   "mbstowcs", __LINE__)) {
            return;
        }

        const std::uint32_t characters = rng.Below(30);
        if (!check(kOriginalMb.mbsnbcnt(text, characters) == host.mbsnbcnt(text, characters), "_mbsnbcnt",
                   __LINE__)) {
            return;
        }

        std::uint32_t wanted;
        const std::size_t at = rng.Below(kTextSize);
        switch (rng.Below(4)) {
        case 0: wanted = text[at]; break;
        case 1: wanted = (static_cast<std::uint32_t>(text[at]) << 8) | text[at + 1]; break;
        case 2: wanted = 0; break;
        default: wanted = rng.Below(0x10000); break;
        }
        if (!check(kOriginalMb.mbsrchr(text, wanted) == host.mbsrchr(text, wanted), "_mbsrchr", __LINE__)) {
            return;
        }

        unsigned char upperA[kTextSize + 1];
        unsigned char upperB[kTextSize + 1];
        std::memcpy(upperA, text, sizeof(upperA));
        std::memcpy(upperB, text, sizeof(upperB));
        const unsigned char* resultA = kOriginalMb.mbsupr(upperA);
        const unsigned char* resultB = host.mbsupr(upperB);
        if (!check((resultA == nullptr) == (resultB == nullptr) && std::memcmp(upperA, upperB, sizeof(upperA)) == 0,
                   "_mbsupr", __LINE__)) {
            return;
        }

        const std::uint32_t character = rng.Chance(1, 10) ? 0xffffu : (RandomWide(rng) | (rng.Next32() & 0xffff0000u));
        const std::uint32_t mask = rng.Chance(1, 2) ? rng.Below(0x200) : (1u << rng.Below(10));
        if (!check(kOriginalMb.iswascii(character) == host.iswascii(character), "iswascii", __LINE__) ||
            !check(kOriginalMb.iswctype(character, mask) == host.iswctype(character, mask), "iswctype", __LINE__)) {
            return;
        }
        std::int32_t c;
        switch (rng.Below(3)) {
        case 0: c = rng.Range(-1, 255); break;
        case 1: c = static_cast<std::int32_t>((static_cast<std::uint32_t>(text[at]) << 8) | text[at + 1]); break;
        default: c = static_cast<std::int32_t>(rng.Below(0x10000)); break;
        }
        if (!check(kOriginalMb.isctype(c, static_cast<std::int32_t>(mask)) ==
                       host.isctype(c, static_cast<std::int32_t>(mask)),
                   "_isctype", __LINE__)) {
            return;
        }
    }
}

// Runs the multi-byte comparison in several locales (set by the original
// setlocale and _setmbcp, which both versions read).
void CompareMultiByteLocales(test::Context& ctx, const MbFunctions& host) {
    static const char* const kLocales[] = {"C", ".ACP", ".1252", ".932", ".936", ".949", ".437"};
    const char* initial = OriginalSetlocale(kLcAll, nullptr);
    const std::string initialName = initial != nullptr ? initial : "C";
    const std::int32_t initialMbCurMax = g_mbCurMax;
    const MbGlobals initialMb = MbGlobals::Save();
    for (const char* locale : kLocales) {
        if (OriginalSetlocale(kLcAll, locale) == nullptr) {
            continue;  // code page not installed
        }
        g_crtMbCodePage = kForgetCodePage;
        OriginalSetMbcp(locale[0] == 'C' ? kSetMbcpAnsi : kSetMbcpLocale);
        CompareMultiByte(ctx, host, locale);
        initialMb.Restore();
    }
    OriginalSetlocale(kLcAll, initialName.c_str());
    g_mbCurMax = initialMbCurMax;
}

// Deliberately wrong: mbtowc that ignores the bytes after a lead byte.
std::int32_t __cdecl WrongMbtowc(wchar_t* wide, const char* text, std::uint32_t count) {
    if (text != nullptr && count != 0 && *text != '\0' && IsLeadByte(static_cast<std::uint8_t>(*text))) {
        if (wide != nullptr) {
            *wide = static_cast<std::uint8_t>(*text);
        }
        return 1;
    }
    return HostCrt_Mbtowc(wide, text, count);
}

// Deliberately wrong: _mbsrchr that does not find the terminator.
const unsigned char* __cdecl WrongMbsrchr(const unsigned char* text, std::uint32_t character) {
    return character == 0 ? nullptr : HostCrt_Mbsrchr(text, character);
}

}  // namespace

S3RE_TEST(HostCrtLocale_SetlocaleMatchesOriginal) {
    CompareSetlocale(ctx, &HostCrt_Setlocale);
}

S3RE_TEST(HostCrtLocale_SetMbcpMatchesOriginal) {
    CompareSetMbcp(ctx, &HostCrt_SetMbcp);
}

S3RE_TEST(HostCrtLocale_MultiByteMatchesOriginal) {
    CompareMultiByteLocales(ctx, kHostMb);
}

S3RE_TEST(HostCrtLocale_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x4C0A2001, true);
    CompareSetlocale(probe, &WrongSetlocale);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 0x4C0A2002, true);
    CompareSetMbcp(probe2, &WrongSetMbcp);
    S3RE_EXPECT(probe2.failures() > 0);
    MbFunctions wrong = kHostMb;
    wrong.mbtowc = &WrongMbtowc;
    test::Context probe3(ctx.name(), 0x4C0A2003, true);
    CompareMultiByteLocales(probe3, wrong);
    S3RE_EXPECT(probe3.failures() > 0);
    wrong = kHostMb;
    wrong.mbsrchr = &WrongMbsrchr;
    test::Context probe4(ctx.name(), 0x4C0A2004, true);
    CompareMultiByteLocales(probe4, wrong);
    S3RE_EXPECT(probe4.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
