// What Windows itself answers for system/languages.h (tools/check_portable_system.py compares ours), with the functions
// the original's C runtime calls.

#include "system/languages.h"

#include <windows.h>

#include <cstring>

namespace s3re {

static_assert(kTextComesFirst == CSTR_LESS_THAN && kTextsEqual == CSTR_EQUAL && kTextComesLater == CSTR_GREATER_THAN);
#define S3RE_ITEM(ours, theirs) static_assert(static_cast<LCTYPE>(LanguageItem::ours) == (theirs))
S3RE_ITEM(Thousands, LOCALE_STHOUSAND);
S3RE_ITEM(Decimal, LOCALE_SDECIMAL);
S3RE_ITEM(Grouping, LOCALE_SGROUPING);
S3RE_ITEM(DosCodePage, LOCALE_IDEFAULTCODEPAGE);
S3RE_ITEM(ShortDate, LOCALE_SSHORTDATE);
S3RE_ITEM(LongDate, LOCALE_SLONGDATE);
S3RE_ITEM(Morning, LOCALE_S1159);
S3RE_ITEM(Afternoon, LOCALE_S2359);
S3RE_ITEM(FirstDay, LOCALE_SDAYNAME1);
S3RE_ITEM(FirstShortDay, LOCALE_SABBREVDAYNAME1);
S3RE_ITEM(FirstMonth, LOCALE_SMONTHNAME1);
S3RE_ITEM(FirstShortMonth, LOCALE_SABBREVMONTHNAME1);
S3RE_ITEM(EnglishLanguage, LOCALE_SENGLANGUAGE);
S3RE_ITEM(EnglishCountry, LOCALE_SENGCOUNTRY);
S3RE_ITEM(TimeFormat, LOCALE_STIMEFORMAT);
S3RE_ITEM(WindowsCodePage, LOCALE_IDEFAULTANSICODEPAGE);
#undef S3RE_ITEM

// Our wide characters as Windows' type for them, and back: the same 16 bits.
static_assert(sizeof(wchar_t) == sizeof(char16_t));
static const wchar_t* Wide(const char16_t* text) { return reinterpret_cast<const wchar_t*>(text); }
static wchar_t* Wide(char16_t* text) { return reinterpret_cast<wchar_t*>(text); }

int BytesToWide(std::uint32_t codePage, bool strict, const char* text, int count, char16_t* wide, int size) {
    return MultiByteToWideChar(codePage, strict ? MB_PRECOMPOSED | MB_ERR_INVALID_CHARS : MB_PRECOMPOSED, text, count,
                               Wide(wide), size);
}

int WideToBytes(std::uint32_t codePage, bool composed, const char16_t* wide, int count, char* text, int size,
                bool* replaced) {
    BOOL used = FALSE;
    const int bytes = WideCharToMultiByte(codePage, composed ? WC_COMPOSITECHECK | WC_SEPCHARS : 0, Wide(wide), count,
                                          text, size, nullptr, replaced != nullptr ? &used : nullptr);
    if (replaced != nullptr) {
        *replaced = used != FALSE;
    }
    return bytes;
}

bool LastTextWasTooLong() { return GetLastError() == ERROR_INSUFFICIENT_BUFFER; }

bool DescribeCodePage(std::uint32_t number, CodePage* page) {
    CPINFO info{};
    if (!GetCPInfo(number, &info)) {
        return false;
    }
    page->largestCharacter = info.MaxCharSize;
    static_assert(sizeof(page->leadBytes) == sizeof(info.LeadByte));
    std::memcpy(page->leadBytes, info.LeadByte, sizeof(info.LeadByte));
    return true;
}

bool IsCodePageKnown(std::uint32_t number) { return IsValidCodePage(number) != FALSE; }
std::uint32_t WindowsCodePage() { return GetACP(); }
std::uint32_t DosCodePage() { return GetOEMCP(); }

bool CharacterKinds(const char16_t* wide, int count, std::uint16_t* kinds) {
    return GetStringTypeW(CT_CTYPE1, Wide(wide), count, kinds) != FALSE;
}

int ChangeCase(std::uint32_t language, LetterCase to, const char16_t* wide, int count, char16_t* changed, int size) {
    return LCMapStringW(language, to == LetterCase::Upper ? LCMAP_UPPERCASE : LCMAP_LOWERCASE, Wide(wide), count,
                        Wide(changed), size);
}

int CompareTexts(std::uint32_t language, std::uint32_t flags, const char16_t* a, int lengthA, const char16_t* b,
                 int lengthB) {
    return CompareStringW(language, flags, Wide(a), lengthA, Wide(b), lengthB);
}

std::uint32_t UserLanguage() { return GetUserDefaultLCID(); }
bool IsLanguageInstalled(std::uint32_t language) { return IsValidLocale(language, LCID_INSTALLED) != FALSE; }

int LanguageText(std::uint32_t language, LanguageItem item, char16_t* wide, int size) {
    return GetLocaleInfoW(language, static_cast<LCTYPE>(item), Wide(wide), size);
}
int LanguageText(std::uint32_t language, LanguageItem item, char* text, int size) {
    return GetLocaleInfoA(language, static_cast<LCTYPE>(item), text, size);
}

}  // namespace s3re
