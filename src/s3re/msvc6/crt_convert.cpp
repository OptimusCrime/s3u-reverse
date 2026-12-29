// The MSVC 6.0 C runtime's integer-to-text conversions (cdecl):
//
// xtoa (0x00621324): (value, buffer, radix, negative): '-' and the negated
//   value if `negative`, the digits (0-9, then lower-case letters) in
//   reverse, the terminator, then the digits reversed in place. EAX: the
//   byte its last swap moved to the front half (callers don't use it; kept).
// _itoa (0x00621380): (value, buffer, radix) -> buffer; negative only for
//   radix 10 and a negative value.
// _ultoa (0x006213aa): (value, buffer, radix) -> buffer, never negative.
// _ltoa (0x006212f7): the same code as _itoa (a separate copy: CGraphicsData::Open
//   and the lobby call it).

#include "hooks.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

using ItoaFn = char*(__cdecl*)(std::uint32_t value, char* buffer, std::uint32_t radix);

std::uint32_t __cdecl Crt_xtoa(std::uint32_t value, char* buffer, std::uint32_t radix, int negative);
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);
char* __cdecl Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix);
char* __cdecl Crt_ltoa(std::uint32_t value, char* buffer, std::uint32_t radix);

using XtoaFn = decltype(&Crt_xtoa);
S3RE_HOOK(0x00621324, Crt_xtoa, XtoaFn, Original_Crt_xtoa, Crt_xtoa);
S3RE_HOOK(0x00621380, Crt_itoa, decltype(&Crt_itoa), Original_Crt_itoa, Crt_itoa);
S3RE_HOOK(0x006213aa, Crt_ultoa, decltype(&Crt_ultoa), Original_Crt_ultoa, Crt_ultoa);
S3RE_HOOK(0x006212f7, Crt_ltoa, decltype(&Crt_ltoa), Original_Crt_ltoa, Crt_ltoa);

namespace {
constexpr std::uint32_t kDecimal = 10;
}

// Purpose: Writes an unsigned value (or a negated one with a minus sign) as
// text in a radix (the helper of _itoa / _ultoa).
std::uint32_t __cdecl Crt_xtoa(std::uint32_t value, char* buffer, std::uint32_t radix, int negative) {
    char* p = buffer;
    if (negative != 0) {
        *p++ = '-';
        value = 0u - value;
    }
    char* first = p;
    do {
        const std::uint32_t digit = value % radix;
        value /= radix;
        *p++ = static_cast<char>(digit > 9 ? digit - 10 + 'a' : digit + '0');
    } while (value > 0);
    *p-- = 0;
    std::uint8_t moved;
    do {
        const char front = *first;
        moved = static_cast<std::uint8_t>(*p);
        *p = front;
        *first = static_cast<char>(moved);
        --p;
        ++first;
    } while (first < p);
    return moved;
}

// Purpose: A signed int as text (C runtime _itoa).
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix) {
    const int negative = radix == kDecimal && static_cast<std::int32_t>(value) < 0 ? 1 : 0;
    Crt_xtoa(value, buffer, radix, negative);
    return buffer;
}

// Purpose: An unsigned int as text (C runtime _ultoa).
char* __cdecl Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix) {
    Crt_xtoa(value, buffer, radix, 0);
    return buffer;
}

// Purpose: A signed long as text (C runtime _ltoa).
char* __cdecl Crt_ltoa(std::uint32_t value, char* buffer, std::uint32_t radix) {
    const int negative = radix == kDecimal && static_cast<std::int32_t>(value) < 0 ? 1 : 0;
    Crt_xtoa(value, buffer, radix, negative);
    return buffer;
}

}  // namespace s3re::msvc6
