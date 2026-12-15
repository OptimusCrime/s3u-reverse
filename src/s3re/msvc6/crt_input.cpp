// The MSVC 6.0 C runtime's scanf engine (input.c, libs-r13): _input and its
// helpers, all cdecl. sscanf (msvc6/crt_format.cpp; the credits text's
// tags) calls it with a string FILE.
//
//   0x00629011 _input(stream, format, arglist) -> the number of fields
//              stored; -1 when the input ended (EOF) before anything was
//              stored or matched. Format: white space skips white space in
//              the input; '%' starts a conversion: '*' (suppress), width
//              digits, the sizes h l w L I64 (F and N ignored), then
//              d i u o x p n c s [set] e f g (case-insensitive: the
//              conversion character is or-ed with 0x20); anything else
//              must match the input literally (a DBCS lead byte by _pctype
//              together with the next byte). Integers are scanned into 32
//              bits (or 64 with I64), %i reads 0x / 0 prefixes, floating
//              point is collected as text (at most 349 characters) and
//              stored through the CRT's _fassign pointer (0x7a5d2c),
//              wide characters (%lc %ls %l[...], %C %S) through mbtowc
//              0x620677 (platform, called at its address).
//              Kept quirks: the character last read is uninitialized in
//              the original until the first read: a format that is empty,
//              or whose first conversion is a %n, sees stack garbage
//              there (ours: 0); "%I64n" stores the 64-bit number (0), not
//              the count; with "%I64p" the number is read as decimal; a
//              set that misses its ']' reads past the format's end.
//   0x00629a36 _hextodec(c): c if it is a decimal digit, otherwise
//              (c & ~0x20) - 7 (so that c - '0' is the hex digit's value).
//   0x00629a6d _inc(stream): the next character (getc: from the buffer, or
//              through _filbuf 0x62839f).
//   0x00629a87 _un_inc(c, stream): ungetc (_ungetc_lk 0x62c1af) unless c is
//              EOF. EAX is the caller's then (unused).
//   0x00629a9e _whiteout(counter, stream): reads characters, counting each,
//              until one that is not white space (isspace 0x61f84c).

#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h; the host's C
// runtime functions in msvc6/host_crt_*.cpp, isspace in msvc6/crt_misc.cpp).
struct Msvc6File;
std::int32_t __cdecl HostCrt_Isctype(std::int32_t c, std::int32_t mask);
std::int32_t __cdecl Crt_isspace(std::int32_t c);
std::int32_t __cdecl HostCrt_Filbuf(Msvc6File* file);
std::int32_t __cdecl HostCrt_UngetcLocked(std::int32_t character, Msvc6File* file);
std::int32_t __cdecl HostCrt_Mbtowc(wchar_t* wide, const char* text, std::uint32_t count);

// Outside the anonymous namespace: other files call Crt_Input (S3RE_CALL).
// The CRT's FILE (_iobuf).
#pragma pack(push, 1)
struct InputFile {
    char* ptr;            // +0x00
    std::int32_t cnt;     // +0x04
    char* base;           // +0x08
    std::int32_t flag;    // +0x0c
    std::int32_t file;    // +0x10
    std::int32_t charbuf; // +0x14
    std::int32_t bufsiz;  // +0x18
    char* tmpfname;       // +0x1c
};
#pragma pack(pop)
static_assert(sizeof(InputFile) == 0x20);

namespace {

constexpr std::int32_t kEof = -1;
constexpr std::int32_t kDigit = 0x04;       // _DIGIT
constexpr std::int32_t kSpace = 0x08;       // _SPACE
constexpr std::int32_t kHexDigit = 0x80;    // _HEX
constexpr std::uint16_t kLeadByte = 0x8000;  // _LEADBYTE
// The longest floating point text collected (the original's 350-byte
// buffer holds it with a sign, an exponent sign and the terminator).
constexpr std::int32_t kMaxFloatWidth = 349;
constexpr std::size_t kFloatTextSize = 352;
// The scan sets of %s (white space ends the field) and %c (an empty set:
// with reject every character fits), as at 0x7a6ad8 / 0x7a6ae0.
constexpr std::uint8_t kStringSet[] = " \t-\r]";
constexpr std::uint8_t kCharSet[] = "]";

const auto CrtIsCtype = S3RE_CALL(0x006256cf, HostCrt_Isctype);  // _isctype
const auto CrtIsSpace = S3RE_CALL(0x0061f84c, Crt_isspace);      // isspace
// The host's FILE struct is this file's InputFile, its wchar_t our uint16_t:
// called with this file's function types.
using FilbufFn = std::int32_t(__cdecl*)(InputFile* stream);
const auto CrtFilbuf = S3RE_CALL_AS(0x0062839f, HostCrt_Filbuf, FilbufFn);  // _filbuf
using UngetcFn = std::int32_t(__cdecl*)(std::int32_t c, InputFile* stream);
const auto CrtUngetcLocked = S3RE_CALL_AS(0x0062c1af, HostCrt_UngetcLocked, UngetcFn);  // _ungetc_lk
using MbtowcFn = std::int32_t(__cdecl*)(std::uint16_t* wide, const char* text, std::uint32_t size);
const auto CrtMbtowc = S3RE_CALL_AS(0x00620677, HostCrt_Mbtowc, MbtowcFn);  // mbtowc

// The class test the CRT's ctype macros expand to.
std::int32_t CharIs(std::int32_t c, std::int32_t mask) {
    if (game::g_mbCurMax > 1) {
        return CrtIsCtype(c, mask);
    }
    const auto* table = reinterpret_cast<const std::uint8_t*>(game::g_pctype.get());
    return table[static_cast<std::uint32_t>(c) * 2] & mask;  // the low byte of the entry
}

bool IsLeadByte(std::int32_t c) {
    return (game::g_pctype.get()[c] & kLeadByte) != 0;
}

}  // namespace

using HexToDecFn = std::int32_t(__cdecl*)(std::int32_t c);
using IncFn = std::int32_t(__cdecl*)(InputFile* stream);
using UnIncFn = void(__cdecl*)(std::int32_t c, InputFile* stream);
using WhiteOutFn = std::int32_t(__cdecl*)(std::int32_t* counter, InputFile* stream);
using InputFn = std::int32_t(__cdecl*)(InputFile* stream, const std::uint8_t* format, char* arglist);

std::int32_t __cdecl Crt_InputHexToDec(std::int32_t c);
std::int32_t __cdecl Crt_InputInc(InputFile* stream);
void __cdecl Crt_InputUnInc(std::int32_t c, InputFile* stream);
std::int32_t __cdecl Crt_InputWhiteOut(std::int32_t* counter, InputFile* stream);
std::int32_t __cdecl Crt_Input(InputFile* stream, const std::uint8_t* format, char* arglist);

S3RE_HOOK(0x00629a36, Crt_InputHexToDec, HexToDecFn, Original_Crt_InputHexToDec, Crt_InputHexToDec);
S3RE_HOOK(0x00629a6d, Crt_InputInc, IncFn, Original_Crt_InputInc, Crt_InputInc);
S3RE_HOOK(0x00629a87, Crt_InputUnInc, UnIncFn, Original_Crt_InputUnInc, Crt_InputUnInc);
S3RE_HOOK(0x00629a9e, Crt_InputWhiteOut, WhiteOutFn, Original_Crt_InputWhiteOut, Crt_InputWhiteOut);
S3RE_HOOK(0x00629011, Crt_Input, InputFn, Original_Crt_Input, Crt_Input);

namespace {

// The helpers through their S3.EXE addresses, as _input calls them.
const auto HexToDec = S3RE_CALL(0x00629a36, Crt_InputHexToDec);
const auto Inc = S3RE_CALL(0x00629a6d, Crt_InputInc);
const auto UnInc = S3RE_CALL(0x00629a87, Crt_InputUnInc);
const auto WhiteOut = S3RE_CALL(0x00629a9e, Crt_InputWhiteOut);

}  // namespace

// Purpose: Turns a hex digit into the character whose distance from '0' is
// its value (scanf's %x).
std::int32_t __cdecl Crt_InputHexToDec(std::int32_t c) {
    if (CharIs(c, kDigit) != 0) {
        return c;
    }
    return static_cast<std::int32_t>((static_cast<std::uint32_t>(c) & ~0x20u) - 7);
}

// Purpose: Reads the next character of scanf's input (getc).
std::int32_t __cdecl Crt_InputInc(InputFile* stream) {
    if (--stream->cnt >= 0) {
        return *reinterpret_cast<std::uint8_t*>(stream->ptr++);
    }
    return CrtFilbuf(stream);
}

// Purpose: Puts a character scanf read too far back into its input.
void __cdecl Crt_InputUnInc(std::int32_t c, InputFile* stream) {
    if (c != kEof) {
        CrtUngetcLocked(c, stream);
    }
}

// Purpose: Skips white space in scanf's input, counting the characters
// read; returns the first other character.
std::int32_t __cdecl Crt_InputWhiteOut(std::int32_t* counter, InputFile* stream) {
    std::int32_t c;
    do {
        ++*counter;
        c = Inc(stream);
    } while (CrtIsSpace(c) != 0);
    return c;
}

// Purpose: The scanf engine: reads fields from a stream by a format and
// stores them through the argument list (sscanf; the credits text's tags).
std::int32_t __cdecl Crt_Input(InputFile* stream, const std::uint8_t* format, char* arglist) {
    std::int32_t charCount = 0;  // characters read so far (%n)
    std::int32_t count = 0;      // fields stored
    std::int8_t match = 0;       // conversions and literals matched (a byte, as in the original)
    std::int32_t ch = 0;         // the character last read (uninitialized in the original, see above)
    std::uint8_t* pointer = nullptr;  // the current conversion's target
    char* savedArgs = arglist;
    std::uint64_t number64 = 0;

    while (*format != 0) {
        // 0x629040: white space in the format skips white space in the input.
        if (CharIs(*format, kSpace) != 0) {
            --charCount;
            UnInc(WhiteOut(&charCount, stream), stream);
            while (CrtIsSpace(*++format) != 0) {
            }
        }

        if (*format != '%') {
            // 0x629983: a literal character (a DBCS lead byte with the next).
            ++charCount;
            ch = Inc(stream);
            if (*format++ != ch) {
                --charCount;
                UnInc(ch, stream);
                break;
            }
            if (IsLeadByte(ch & 0xff)) {
                ++charCount;
                const std::int32_t trail = Inc(stream);
                if (*format++ != trail) {
                    --charCount;
                    UnInc(trail, stream);
                    --charCount;
                    UnInc(ch, stream);
                    break;
                }
                --charCount;  // the pair counts as one character
            }
        } else {
            // 0x6290aa: flags, width and size of a conversion.
            std::uint32_t number = 0;
            std::int32_t width = 0;
            std::int32_t widthSet = 0;
            std::int32_t started = 0;
            std::int32_t isInt64 = 0;
            std::uint8_t doneFlag = 0;
            std::uint8_t suppress = 0;
            std::uint8_t negative = 0;
            std::uint8_t wideArgument = 0;
            std::int8_t reject = 0;
            std::int8_t wideChar = 0;
            std::int8_t longOne = 1;
            while (doneFlag == 0) {
                const std::int32_t c = *++format;
                if (CharIs(c, kDigit) != 0) {
                    ++widthSet;
                    width = width * 10 + (c - '0');
                    continue;
                }
                switch (c) {
                case 'F':
                case 'N':
                    break;  // near / far: ignored
                case 'h':
                    --longOne;
                    --wideChar;
                    break;
                case 'I':
                    if (format[1] == '6' && format[2] == '4') {
                        format += 2;
                        ++isInt64;
                        number64 = 0;
                        break;
                    }
                    ++doneFlag;
                    break;
                case 'L':
                    ++longOne;
                    break;
                case 'l':
                    ++longOne;
                    ++wideChar;
                    break;
                case 'w':
                    ++wideChar;
                    break;
                case '*':
                    ++suppress;
                    break;
                default:
                    ++doneFlag;
                    break;
                }
            }
            if (suppress == 0) {
                savedArgs = arglist;
                pointer = *reinterpret_cast<std::uint8_t**>(arglist);
                arglist += 4;
            }
            doneFlag = 0;
            if (wideChar == 0) {
                wideChar = (*format == 'S' || *format == 'C') ? 1 : -1;
            }

            // 0x6291c2: the first character of the field.
            const std::int32_t conversion = *format | 0x20;
            if (conversion != 'n') {
                if (conversion != 'c' && conversion != '{') {
                    ch = WhiteOut(&charCount, stream);
                } else {
                    ++charCount;
                    ch = Inc(stream);
                }
            }
            if (widthSet != 0 && width == 0) {  // 0x6299e7: a zero width
                --charCount;
                UnInc(ch, stream);
                break;
            }

            std::int32_t kind = conversion;  // 'i' scans as 'd', or 'o' / 'x' by its prefix
            bool integer = false;
            switch (conversion) {
            case 'e':
            case 'f':
            case 'g': {
                // 0x62926f: floating point, collected as text.
                char text[kFloatTextSize];
                char* out = text;
                if (ch == '-' || ch == '+') {
                    if (ch == '-') {
                        *out++ = '-';
                    }
                    --width;
                    ++charCount;
                    ch = Inc(stream);
                }
                if (widthSet == 0 || width > kMaxFloatWidth) {
                    width = kMaxFloatWidth;
                }
                while (CharIs(ch, kDigit) != 0 && width-- != 0) {
                    ++started;
                    *out++ = static_cast<char>(ch);
                    ++charCount;
                    ch = Inc(stream);
                }
                const char decimalPoint = game::g_crtDecimalPoint;
                if (decimalPoint == static_cast<char>(ch) && width-- != 0) {
                    ++charCount;
                    ch = Inc(stream);
                    *out++ = decimalPoint;
                    while (CharIs(ch, kDigit) != 0 && width-- != 0) {
                        ++started;
                        *out++ = static_cast<char>(ch);
                        ++charCount;
                        ch = Inc(stream);
                    }
                }
                if (started != 0 && (ch == 'e' || ch == 'E') && width-- != 0) {
                    *out++ = 'e';
                    ++charCount;
                    ch = Inc(stream);
                    if (ch == '-' || ch == '+') {
                        if (ch == '-') {
                            *out++ = '-';
                        }
                        if (width-- == 0) {
                            width = 0;
                        } else {
                            ++charCount;
                            ch = Inc(stream);
                        }
                    }
                    while (CharIs(ch, kDigit) != 0 && width-- != 0) {
                        ++started;
                        *out++ = static_cast<char>(ch);
                        ++charCount;
                        ch = Inc(stream);
                    }
                }
                --charCount;
                UnInc(ch, stream);
                if (started == 0) {
                    goto finish;
                }
                if (suppress == 0) {
                    ++count;
                    *out = 0;
                    game::g_crtFloatAssign.get()(longOne - 1, pointer, text);
                }
                break;
            }

            case 'c':
            case 's':
            case '{': {
                // 0x62944f / 0x62956e / 0x6294c0: characters, a string, a set.
                const std::uint8_t* set;
                if (conversion == 'c') {
                    if (widthSet == 0) {
                        ++width;
                        widthSet = 1;
                    }
                    set = kCharSet;
                    reject = -1;
                } else if (conversion == 's') {
                    set = kStringSet;
                    reject = -1;
                } else {
                    set = ++format;
                    if (*set == '^') {
                        ++set;
                        reject = -1;
                    }
                }
                if (wideChar > 0) {
                    wideArgument = 1;
                }
                // 0x629581: the set as a bit table.
                std::uint8_t table[32] = {};
                std::uint8_t previous = 0;
                if (conversion == '{' && *set == ']') {
                    previous = ']';
                    ++set;
                    table[']' >> 3] = 1 << (']' & 7);
                }
                while (*set != ']') {
                    const std::uint8_t c = *set++;
                    if (c == '-' && previous != 0 && *set != ']') {
                        const std::uint8_t other = *set++;
                        const std::uint8_t low = previous < other ? previous : other;
                        const std::uint8_t high = previous < other ? other : previous;
                        for (std::int32_t k = low; k <= high; ++k) {
                            table[k >> 3] |= static_cast<std::uint8_t>(1 << (k & 7));
                        }
                        previous = 0;
                    } else {
                        table[c >> 3] |= static_cast<std::uint8_t>(1 << (c & 7));
                        previous = c;
                    }
                }
                // (0x62960d: the original's check for the format's end here
                // is dead, the loop stops only at ']'.)
                if (conversion == '{') {
                    format = set;
                }
                // 0x62961f: the field.
                std::uint8_t* start = pointer;
                --charCount;
                UnInc(ch, stream);
                while (widthSet == 0 || width-- != 0) {
                    ++charCount;
                    ch = Inc(stream);
                    const bool inSet =
                        ch != kEof &&
                        ((static_cast<std::int8_t>(table[ch >> 3]) ^ reject) & (1 << (ch & 7))) != 0;
                    if (!inSet) {
                        --charCount;
                        UnInc(ch, stream);
                        break;
                    }
                    if (suppress != 0) {
                        ++start;  // only shows that something matched
                    } else if (wideArgument != 0) {
                        char bytes[2] = {static_cast<char>(ch), 0};
                        if (IsLeadByte(ch & 0xff)) {
                            ++charCount;
                            bytes[1] = static_cast<char>(Inc(stream));
                        }
                        std::uint16_t wide = 0;  // uninitialized in the original if mbtowc fails
                        CrtMbtowc(&wide, bytes, static_cast<std::uint32_t>(game::g_mbCurMax.get()));
                        std::memcpy(pointer, &wide, 2);
                        pointer += 2;
                    } else {
                        *pointer++ = static_cast<std::uint8_t>(ch);
                    }
                }
                if (start == pointer) {
                    goto finish;
                }
                if (suppress == 0) {
                    ++count;
                    if (conversion != 'c') {
                        if (wideArgument != 0) {
                            pointer[0] = 0;
                            pointer[1] = 0;
                        } else {
                            *pointer = 0;
                        }
                    }
                }
                break;
            }

            case 'n':
                // 0x629245: the characters read so far, not counted as a field.
                number = static_cast<std::uint32_t>(charCount);
                if (suppress == 0) {
                    goto assign;
                }
                break;

            case 'i':
                kind = 'd';
                [[fallthrough]];
            case 'x':
                // 0x62925a: a sign, then a 0 / 0x prefix.
                if (ch == '-' || ch == '+') {
                    if (ch == '-') {
                        negative = 1;
                    }
                    if (--width == 0 && widthSet != 0) {
                        doneFlag = 1;
                    } else {
                        ++charCount;
                        ch = Inc(stream);
                    }
                }
                if (ch == '0') {
                    ++charCount;
                    ch = Inc(stream);
                    const std::uint8_t low = static_cast<std::uint8_t>(ch);
                    if (low == 'x' || low == 'X') {
                        ++charCount;
                        ch = Inc(stream);
                        kind = 'x';
                    } else {
                        started = 1;
                        if (kind != 'x') {
                            kind = 'o';
                        } else {
                            --charCount;
                            UnInc(ch, stream);
                            ch = '0';
                        }
                    }
                }
                integer = true;
                break;

            case 'p':
                longOne = 1;
                [[fallthrough]];
            case 'd':
            case 'o':
            case 'u':
                // 0x629724: a sign.
                if (ch == '-' || ch == '+') {
                    if (ch == '-') {
                        negative = 1;
                    }
                    if (--width == 0 && widthSet != 0) {
                        doneFlag = 1;
                    } else {
                        ++charCount;
                        ch = Inc(stream);
                    }
                }
                integer = true;
                break;

            default:
                // 0x62949c: anything else (e.g. "%%") must match the input.
                if (*format != ch) {
                    --charCount;
                    UnInc(ch, stream);
                    goto finish;
                }
                --match;
                if (suppress == 0) {
                    arglist = savedArgs;
                }
                break;
            }

            if (integer) {
                // 0x629759: the digits.
                if (doneFlag == 0) {
                    // 0x62976d (64 bits; only 'x' is hex) / 0x62987c (32 bits; 'x' and 'p').
                    const bool hex = isInt64 != 0 ? kind == 'x' : (kind == 'x' || kind == 'p');
                    for (;;) {
                        std::uint32_t shift = 0;  // 0: times ten
                        if (hex) {
                            if (CharIs(ch, kHexDigit) == 0) {
                                --charCount;
                                UnInc(ch, stream);
                                break;
                            }
                            shift = 4;
                            ch = HexToDec(ch);
                        } else if (CharIs(ch, kDigit) != 0) {
                            if (kind == 'o') {
                                if (ch >= '8') {
                                    --charCount;
                                    UnInc(ch, stream);
                                    break;
                                }
                                shift = 3;
                            }
                        } else {
                            --charCount;
                            UnInc(ch, stream);
                            break;
                        }
                        ++started;
                        if (isInt64 != 0) {
                            number64 = shift != 0 ? number64 << shift : number64 * 10;
                            number64 += static_cast<std::uint64_t>(static_cast<std::int64_t>(ch - '0'));
                        } else {
                            number = shift != 0 ? number << shift : number * 10;
                            number += static_cast<std::uint32_t>(ch - '0');
                        }
                        if (widthSet != 0 && --width == 0) {
                            break;
                        }
                        ++charCount;
                        ch = Inc(stream);
                    }
                }
                if (negative != 0) {
                    if (isInt64 != 0) {
                        number64 = 0 - number64;
                    } else {
                        number = 0 - number;
                    }
                }
                // (0x629936: the original clears `started` for an 'F'
                // conversion, which can't occur: the character is lower case.)
                if (started == 0) {
                    goto finish;
                }
                if (suppress == 0) {
                    ++count;
                assign:
                    // 0x629952
                    if (isInt64 != 0) {
                        std::memcpy(pointer, &number64, 8);
                    } else if (longOne != 0) {
                        std::memcpy(pointer, &number, 4);
                    } else {
                        const auto low = static_cast<std::uint16_t>(number);
                        std::memcpy(pointer, &low, 2);
                    }
                }
            }
            // 0x629978
            ++match;
            ++format;
        }

        // 0x6299c5: at the end of the input only a %n may follow.
        if (ch == kEof && (*format != '%' || format[1] != 'n')) {
            break;
        }
    }

finish:
    // 0x629a17
    if (ch == kEof && count == 0 && match == 0) {
        return -1;
    }
    return count;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random formats (literals with white space, every conversion with
// '*', widths including 0, the sizes h l w L I64 F N, sets with ranges, '^'
// and a leading ']', unknown conversions, "%%") over random texts made for
// them (numbers with signs and 0x / 0 prefixes, floating point with
// exponents, words, separators), read from a string FILE as sscanf makes
// it. Each conversion stores into its own slot of an output area. Compared:
// the result, the FILE (pointer, count, flags) and the whole output area.
// The helpers: random characters and FILE states.
//
// Not in-process (the original reads an uninitialized local there; the
// emulator's zeroed stack gives 0 as ours): an empty format, and a %n before
// anything was read.

namespace {

struct InputOps {
    InputFn input;
    HexToDecFn hexToDec;
    IncFn inc;
    UnIncFn unInc;
    WhiteOutFn whiteOut;
};

const InputOps kOurInput{&Crt_Input, &Crt_InputHexToDec, &Crt_InputInc, &Crt_InputUnInc, &Crt_InputWhiteOut};

InputOps OriginalInput() {
    return {Original_Crt_Input, Original_Crt_InputHexToDec, Original_Crt_InputInc, Original_Crt_InputUnInc,
            Original_Crt_InputWhiteOut};
}

constexpr std::int32_t kStringStream = 0x49;  // _IOREAD | _IOMYBUF | _IOSTRG, as sscanf's
constexpr int kSlots = 12;
constexpr int kSlotSize = 64;

struct InputCase {
    char format[200];
    char text[200];
    std::int32_t length = 0;  // the FILE's count
};

void Append(char* out, std::size_t& pos, const char* text) {
    while (*text != 0) {
        out[pos++] = *text++;
    }
}

void AppendRandomText(test::Rng& rng, char* out, std::size_t& pos, const char* alphabet, int maxLength) {
    const std::size_t size = std::strlen(alphabet);
    const int length = static_cast<int>(rng.Below(static_cast<std::uint32_t>(maxLength + 1)));
    for (int i = 0; i < length; ++i) {
        out[pos++] = alphabet[rng.Below(static_cast<std::uint32_t>(size))];
    }
}

void BuildInputCase(test::Rng& rng, InputCase& c) {
    static const char* const kConversions[] = {"d", "i", "u", "o", "x", "X", "p", "n", "c", "s", "e", "f",
                                               "g", "E", "G", "[", "%", "k", "C", "S", "D"};
    static const char* const kSizes[] = {"", "", "", "", "h", "l", "w", "L", "I64", "I6", "F", "N", "hh", "ll"};
    static const char* const kSets[] = {"a-z]", "^,]", "]a-]", "^ \t]", "0-9a-f]", "z-a]", "-ab-]", "^]]", "x]"};
    static const char* const kNumbers[] = {"0", "-0", "+7", "0x1F", "0X", "0x", "017", "089", "-12345678901",
                                           "4294967295", "ffff", "-x1", "+", "-", "1e5", "-2.5e-3", ".5", "1.",
                                           "3.25E+2", "1e", "e5", "12abc", "0xg"};
    std::size_t f = 0;
    std::size_t t = 0;
    bool readSomething = false;
    const int parts = 1 + static_cast<int>(rng.Below(5));  // at most 5 targets (kSlots)
    for (int part = 0; part < parts && f + 30 < sizeof(c.format) && t + 40 < sizeof(c.text); ++part) {
        // Literal text and white space (a case-sensitive match), sometimes
        // differing from the input.
        if (rng.Chance(1, 3)) {
            const char literal = "q,;: \t"[rng.Below(6)];
            c.format[f++] = literal;
            c.text[t++] = rng.Chance(1, 8) ? 'z' : literal;
            readSomething |= literal != ' ' && literal != '\t';  // white space doesn't set the last character
        }
        if (rng.Chance(1, 4)) {
            AppendRandomText(rng, c.text, t, " \t\n", 3);
        }
        const char* conversion = kConversions[rng.Below(21)];
        const bool isN = conversion[0] == 'n';
        if (isN && !readSomething) {
            c.format[f++] = 'q';  // the original's last character would be uninitialized
            c.text[t++] = 'q';
            readSomething = true;
        }
        c.format[f++] = '%';
        const bool suppress = rng.Chance(1, 6);
        if (suppress) {
            c.format[f++] = '*';
        }
        if (rng.Chance(1, 3)) {
            const std::uint32_t width = rng.Chance(1, 8) ? 0 : 1 + rng.Below(rng.Chance(1, 2) ? 4 : 400);
            char digits[12];
            int n = 0;
            std::uint32_t w = width;
            do {
                digits[n++] = static_cast<char>('0' + w % 10);
                w /= 10;
            } while (w != 0);
            while (n > 0) {
                c.format[f++] = digits[--n];
            }
        }
        Append(c.format, f, kSizes[rng.Below(14)]);
        Append(c.format, f, conversion);
        if (conversion[0] == '[') {
            Append(c.format, f, kSets[rng.Below(9)]);
        }
        // The input for it.
        if (rng.Chance(3, 4)) {
            Append(c.text, t, kNumbers[rng.Below(23)]);
        }
        AppendRandomText(rng, c.text, t, "0123456789abcdefxX+-.eE ,;:%kq\xe4\xff", 8);
        readSomething |= !isN;
    }
    c.format[f] = 0;
    c.text[t] = 0;
    c.length = static_cast<std::int32_t>(t);
    if (rng.Chance(1, 6)) {
        c.length = static_cast<std::int32_t>(rng.Below(static_cast<std::uint32_t>(t) + 1));
    }
}

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

bool CompareInputCase(test::Context& ctx, const InputOps& ours, const InputCase& c) {
    const InputOps original = OriginalInput();
    static std::uint8_t areaA[kSlots * kSlotSize + 16];
    static std::uint8_t areaB[kSlots * kSlotSize + 16];
    std::memset(areaA, 0x5a, sizeof(areaA));
    std::memset(areaB, 0x5a, sizeof(areaB));
    std::uint32_t argsA[kSlots];
    std::uint32_t argsB[kSlots];
    for (int k = 0; k < kSlots; ++k) {
        argsA[k] = AddressOf(areaA + kSlotSize * k);
        argsB[k] = AddressOf(areaB + kSlotSize * k);
    }
    char textA[sizeof(c.text)];
    char textB[sizeof(c.text)];
    std::memcpy(textA, c.text, sizeof(textA));
    std::memcpy(textB, c.text, sizeof(textB));
    InputFile a{};
    a.ptr = textA;
    a.base = textA;
    a.cnt = c.length;
    a.flag = kStringStream;
    InputFile b = a;
    b.ptr = textB;
    b.base = textB;
    const auto* format = reinterpret_cast<const std::uint8_t*>(c.format);
    const std::int32_t resultA = original.input(&a, format, reinterpret_cast<char*>(argsA));
    const std::int32_t resultB = ours.input(&b, format, reinterpret_cast<char*>(argsB));
    bool same = S3RE_EXPECT_EQ(resultA, resultB);
    same &= S3RE_EXPECT_EQ(a.cnt, b.cnt) && S3RE_EXPECT_EQ(a.ptr - textA, b.ptr - textB) &&
            S3RE_EXPECT_EQ(a.flag, b.flag);
    same &= S3RE_EXPECT_MEM_EQ(areaA, areaB, sizeof(areaA));
    same &= S3RE_EXPECT_MEM_EQ(textA, textB, sizeof(textA));
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "format \"%s\" text \"%s\" (%d)", c.format, c.text, c.length);
    }
    return same;
}

bool CompareHelpers(test::Context& ctx, const InputOps& ours) {
    const InputOps original = OriginalInput();
    test::Rng& rng = ctx.rng();
    bool same = true;
    const std::int32_t c = static_cast<std::int32_t>(rng.Below(300)) - 20;
    same &= S3RE_EXPECT_EQ(original.hexToDec(c), ours.hexToDec(c));
    char textA[32];
    char textB[32];
    const char alphabet[] = " \t\n\v0aZ\xe4\xff";
    for (char& ch : textA) {
        ch = alphabet[rng.Below(sizeof(alphabet) - 1)];
    }
    std::memcpy(textB, textA, sizeof(textA));
    InputFile a{};
    a.base = textA;
    a.ptr = textA + rng.Below(8);
    a.cnt = static_cast<std::int32_t>(rng.Below(20)) - 2;
    a.flag = kStringStream;
    InputFile b = a;
    b.base = textB;
    b.ptr = textB + (a.ptr - textA);
    std::int32_t counterA = static_cast<std::int32_t>(rng.Below(50));
    std::int32_t counterB = counterA;
    for (int k = 0; k < 6; ++k) {
        switch (rng.Below(3)) {
        case 0:
            same &= S3RE_EXPECT_EQ(original.inc(&a), ours.inc(&b));
            break;
        case 1: {
            const std::int32_t back = rng.Chance(1, 4) ? kEof : static_cast<std::int32_t>(rng.Below(256));
            original.unInc(back, &a);
            ours.unInc(back, &b);
            break;
        }
        default:
            same &= S3RE_EXPECT_EQ(original.whiteOut(&counterA, &a), ours.whiteOut(&counterB, &b));
            break;
        }
    }
    same &= S3RE_EXPECT_EQ(counterA, counterB) && S3RE_EXPECT_EQ(a.cnt, b.cnt) &&
            S3RE_EXPECT_EQ(a.ptr - textA, b.ptr - textB) && S3RE_EXPECT_EQ(a.flag, b.flag) &&
            S3RE_EXPECT_MEM_EQ(textA, textB, sizeof(textA));
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "helpers");
    }
    return same;
}

void CompareInput(test::Context& ctx, const InputOps& ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        InputCase c;
        BuildInputCase(ctx.rng(), c);
        if (!CompareInputCase(ctx, ours, c) || !CompareHelpers(ctx, ours)) {
            return;
        }
    }
}

// Deliberately wrong: a width digit counts one less.
std::int32_t __cdecl WrongCrtInput(InputFile* stream, const std::uint8_t* format, char* arglist) {
    std::uint8_t copy[256];
    std::size_t n = 0;
    for (const std::uint8_t* p = format; *p != 0 && n + 1 < sizeof(copy); ++p) {
        copy[n++] = (*p >= '2' && *p <= '9') ? static_cast<std::uint8_t>(*p - 1) : *p;
    }
    copy[n] = 0;
    return Crt_Input(stream, copy, arglist);
}

}  // namespace

S3RE_TEST(CrtInput_MatchOriginal) {
    CompareInput(ctx, kOurInput, 20000);
}

S3RE_TEST(CrtInput_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5E240013, true);
    InputOps wrong = kOurInput;
    wrong.input = &WrongCrtInput;
    CompareInput(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
