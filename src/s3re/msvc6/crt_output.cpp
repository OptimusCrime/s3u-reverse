// The MSVC 6.0 C runtime's printf engine (output.c, libs-r12): _output and
// its helpers, all cdecl. sprintf / vsprintf (msvc6/crt_format.cpp) and
// fprintf (platform) call it with a FILE; for sprintf it is a string FILE.
//
//   0x00624cb0 _output(stream, format, argptr) -> characters written, or
//              -1 once a write failed (the loop stops there). A state
//              machine over the format driven by the CRT's __lookuptable
//              0x65df18: per character its class (low nibble of the entry
//              at character - ' ', for ' '..'x'; class 0 otherwise) and the
//              next state (high nibble of the entry at class * 8 + state,
//              signed). States: 0 normal (copied; a DBCS lead byte by
//              _pctype takes the next byte with it), 1 percent (resets the
//              conversion), 2 flags " #+-0", 3 width (digits or '*'), 4 dot,
//              5 precision (digits or '*'), 6 size (h, l, w, I64; an 'I'
//              without "64" is copied as text), 7 the conversion:
//              c C s S Z (counted strings) d i u o x X p n e E f g G.
//              Unknown conversions write the previous conversion's text
//              again (text and length are kept across conversions, as in
//              the original). Numbers are written backwards into the end of
//              a 512-byte buffer (_aullrem / _aulldiv), floating point
//              through the CRT's conversion pointers (_cfltcvt 0x7a5d24,
//              _cropzeros 0x7a5d28, _forcdecpt 0x7a5d30), wide characters
//              through wctomb 0x62b832 (platform, called at its address).
//              Integer precisions above 511 write before the buffer in the
//              original (a stack overflow): not reproduced.
//   0x006253f1 write_char(ch, stream, pnumwritten): _putc_lk (through
//              _flsbuf 0x624b98 when the buffer is full); -1 on failure,
//              otherwise one more. EAX = pnumwritten.
//   0x00625426 write_multi_char(ch, num, stream, pnumwritten): num times,
//              stops at a failure.
//   0x00625457 write_string(string, len, stream, pnumwritten): the same per
//              character (signed char).
//   0x0062548f get_int_arg(&argptr), 0x0062549c get_int64_arg(&argptr),
//   0x006254ac get_short_arg(&argptr): the next argument; get_short_arg's
//              EAX keeps the high half of the advanced pointer (AX is the
//              value), as the original's `mov ax, [eax-4]`.

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h; msvc6/host_crt_stdio.cpp
// and msvc6/host_crt_locale.cpp, the host's _flsbuf and wctomb).
struct Msvc6File;
std::int32_t __cdecl HostCrt_Flsbuf(std::uint32_t character, Msvc6File* file);
std::int32_t __cdecl HostCrt_Wctomb(char* text, std::uint32_t wide);

// Outside the anonymous namespace: other files call Crt_Output (S3RE_CALL).
// The CRT's FILE (_iobuf).
#pragma pack(push, 1)
struct OutputFile {
    char* ptr;            // +0x00
    std::int32_t cnt;     // +0x04
    char* base;           // +0x08
    std::int32_t flag;    // +0x0c
    std::int32_t file;    // +0x10
    std::int32_t charbuf; // +0x14
    std::int32_t bufsiz;  // +0x18
    char* tmpfname;       // +0x1c
};
// The counted string of %Z (ANSI_STRING / UNICODE_STRING).
struct CountedString {
    std::uint16_t length;         // +0x00 in bytes
    std::uint16_t maximumLength;  // +0x02
    char* buffer;                 // +0x04
};
#pragma pack(pop)
static_assert(sizeof(OutputFile) == 0x20);
static_assert(sizeof(CountedString) == 8);

namespace {

// Conversion flags (output.c FL_*).
constexpr std::uint32_t kSign = 0x0001;        // '+'
constexpr std::uint32_t kSignSpace = 0x0002;   // ' '
constexpr std::uint32_t kLeft = 0x0004;        // '-'
constexpr std::uint32_t kLeadZero = 0x0008;    // '0'
constexpr std::uint32_t kLong = 0x0010;        // 'l'
constexpr std::uint32_t kShort = 0x0020;       // 'h'
constexpr std::uint32_t kSigned = 0x0040;      // a signed conversion
constexpr std::uint32_t kAlternate = 0x0080;   // '#'
constexpr std::uint32_t kNegative = 0x0100;    // the value is negative
constexpr std::uint32_t kForceOctal = 0x0200;  // '#' with 'o'
constexpr std::uint32_t kWideChar = 0x0800;    // 'w', or the default of C / S
constexpr std::uint32_t kInt64 = 0x8000;       // "I64"

// States of the format parser.
enum OutputState : std::int32_t {
    kStateNormal = 0,
    kStatePercent = 1,
    kStateFlag = 2,
    kStateWidth = 3,
    kStateDot = 4,
    kStatePrecision = 5,
    kStateSize = 6,
    kStateType = 7,
};

constexpr int kBufferSize = 512;
constexpr std::uint16_t kLeadByte = 0x8000;  // _pctype's _LEADBYTE
constexpr std::int32_t kEof = -1;
constexpr std::int32_t kIntMax = 0x7FFFFFFF;
constexpr std::int32_t kHexPrefixBase = 'X' - 7;  // + hexAdd: 'X' for 7, 'x' for 39

using FlsbufFn = std::int32_t(__cdecl*)(std::int32_t ch, OutputFile* stream);
const auto CrtFlsbuf = S3RE_CALL_AS(0x00624b98, HostCrt_Flsbuf, FlsbufFn);  // _flsbuf
const auto CrtWctomb = S3RE_CALL(0x0062b832, HostCrt_Wctomb);               // wctomb (wchar_t in the low half)

}  // namespace

using WriteCharFn = std::int32_t*(__cdecl*)(std::int32_t ch, OutputFile* stream, std::int32_t* written);
using WriteMultiCharFn = void(__cdecl*)(std::int32_t ch, std::int32_t num, OutputFile* stream, std::int32_t* written);
using WriteStringFn = void(__cdecl*)(const char* string, std::int32_t len, OutputFile* stream, std::int32_t* written);
using GetIntArgFn = std::uint32_t(__cdecl*)(char** argptr);
using GetInt64ArgFn = std::uint64_t(__cdecl*)(char** argptr);
using OutputFn = std::int32_t(__cdecl*)(OutputFile* stream, const char* format, char* argptr);

std::int32_t* __cdecl Crt_OutputWriteChar(std::int32_t ch, OutputFile* stream, std::int32_t* written);
void __cdecl Crt_OutputWriteMultiChar(std::int32_t ch, std::int32_t num, OutputFile* stream, std::int32_t* written);
void __cdecl Crt_OutputWriteString(const char* string, std::int32_t len, OutputFile* stream, std::int32_t* written);
std::uint32_t __cdecl Crt_OutputGetIntArg(char** argptr);
std::uint64_t __cdecl Crt_OutputGetInt64Arg(char** argptr);
std::uint32_t __cdecl Crt_OutputGetShortArg(char** argptr);
std::int32_t __cdecl Crt_Output(OutputFile* stream, const char* format, char* argptr);

S3RE_HOOK(0x006253f1, Crt_OutputWriteChar, WriteCharFn, Original_Crt_OutputWriteChar, Crt_OutputWriteChar);
S3RE_HOOK(0x00625426, Crt_OutputWriteMultiChar, WriteMultiCharFn, Original_Crt_OutputWriteMultiChar,
          Crt_OutputWriteMultiChar);
S3RE_HOOK(0x00625457, Crt_OutputWriteString, WriteStringFn, Original_Crt_OutputWriteString, Crt_OutputWriteString);
S3RE_HOOK(0x0062548f, Crt_OutputGetIntArg, GetIntArgFn, Original_Crt_OutputGetIntArg, Crt_OutputGetIntArg);
S3RE_HOOK(0x0062549c, Crt_OutputGetInt64Arg, GetInt64ArgFn, Original_Crt_OutputGetInt64Arg, Crt_OutputGetInt64Arg);
S3RE_HOOK(0x006254ac, Crt_OutputGetShortArg, GetIntArgFn, Original_Crt_OutputGetShortArg, Crt_OutputGetShortArg);
S3RE_HOOK(0x00624cb0, Crt_Output, OutputFn, Original_Crt_Output, Crt_Output);

// Purpose: printf's output of one character into the stream, counting it
// (or -1 once a write failed).
std::int32_t* __cdecl Crt_OutputWriteChar(std::int32_t ch, OutputFile* stream, std::int32_t* written) {
    std::int32_t result;
    if (--stream->cnt >= 0) {
        *stream->ptr = static_cast<char>(ch);
        ++stream->ptr;
        result = static_cast<std::uint8_t>(ch);
    } else {
        result = CrtFlsbuf(ch, stream);
    }
    if (result == kEof) {
        *written = -1;
    } else {
        ++*written;
    }
    return written;
}

// Purpose: printf's padding: a character `num` times.
void __cdecl Crt_OutputWriteMultiChar(std::int32_t ch, std::int32_t num, OutputFile* stream, std::int32_t* written) {
    while (num-- > 0) {
        Crt_OutputWriteChar(ch, stream, written);
        if (*written == -1) {
            break;
        }
    }
}

// Purpose: printf's output of `len` characters of a text.
void __cdecl Crt_OutputWriteString(const char* string, std::int32_t len, OutputFile* stream, std::int32_t* written) {
    while (len-- > 0) {
        Crt_OutputWriteChar(static_cast<signed char>(*string++), stream, written);
        if (*written == -1) {
            break;
        }
    }
}

// Purpose: printf's next 32-bit argument.
std::uint32_t __cdecl Crt_OutputGetIntArg(char** argptr) {
    *argptr += 4;
    return *reinterpret_cast<const std::uint32_t*>(*argptr - 4);
}

// Purpose: printf's next 64-bit argument (I64).
std::uint64_t __cdecl Crt_OutputGetInt64Arg(char** argptr) {
    *argptr += 8;
    return *reinterpret_cast<const std::uint64_t*>(*argptr - 8);
}

// Purpose: printf's next 16-bit argument (a wide character); the high half
// of EAX is the advanced pointer's.
std::uint32_t __cdecl Crt_OutputGetShortArg(char** argptr) {
    *argptr += 4;
    const auto pointer = reinterpret_cast<std::uintptr_t>(*argptr);
    return (pointer & 0xFFFF0000u) | *reinterpret_cast<const std::uint16_t*>(*argptr - 4);
}

namespace {

// One conversion's settings and the text it produced; kept across the
// whole format like the original's locals.
struct Conversion {
    std::uint32_t flags = 0;
    std::int32_t fieldWidth = 0;
    std::int32_t precision = 0;
    std::int32_t prefixLength = 0;
    char prefix[2] = {};
    std::int32_t capitalExponent = 0;
    std::int32_t hexAdd = 0;  // added to a digit above '9': 7 for 'X', 39 for 'x'
    std::int32_t textLength = 0;
    const char* text = nullptr;
    bool bufferIsWide = false;
    bool noOutput = false;
};

std::int32_t ClassOf(char ch) {
    if (ch < ' ' || ch > 'x') {
        return 0;
    }
    return game::g_outputLookupTable[ch - ' '] & 0x0F;
}

std::int32_t NextState(std::int32_t characterClass, std::int32_t state) {
    return game::g_outputLookupTable[characterClass * 8 + state] >> 4;  // 0..7 in the whole table
}

// 0x624f3e..0x6250b6: e E f g G.
void ConvertFloat(Conversion& c, char ch, char*& argptr, char* buffer) {
    c.flags |= kSigned;
    char* text = buffer;
    c.text = text;
    if (c.precision < 0) {
        c.precision = 6;
    } else if (c.precision == 0 && ch == 'g') {
        c.precision = 1;
    }
    argptr += 8;
    double value;
    std::memcpy(&value, argptr - 8, sizeof(value));
    game::g_crtFloatConvert(&value, buffer, static_cast<std::int32_t>(static_cast<signed char>(ch)), c.precision,
                            c.capitalExponent);
    const bool alternate = (c.flags & kAlternate) != 0;
    if (alternate && c.precision == 0) {
        game::g_crtForceDecimalPoint(buffer);
    }
    if (ch == 'g' && !alternate) {
        game::g_crtCropZeros(buffer);
    }
    if (*buffer == '-') {
        c.flags |= kNegative;
        text = buffer + 1;
        c.text = text;
    }
    c.textLength = static_cast<std::int32_t>(std::strlen(text));
}

// 0x624edd..0x625123: s S (the precision limits the length).
void ConvertString(Conversion& c, char*& argptr) {
    std::int32_t limit = c.precision == -1 ? kIntMax : c.precision;
    const char* text = reinterpret_cast<const char*>(Crt_OutputGetIntArg(&argptr));
    c.text = text;
    if ((c.flags & (kLong | kWideChar)) != 0) {
        if (text == nullptr) {
            text = reinterpret_cast<const char*>(game::g_crtWideNullString.get());
            c.text = text;
        }
        c.bufferIsWide = true;
        const auto* p = reinterpret_cast<const std::uint16_t*>(text);
        while (limit-- != 0 && *p != 0) {
            ++p;
        }
        c.textLength = static_cast<std::int32_t>(reinterpret_cast<const char*>(p) - text) >> 1;
    } else {
        if (text == nullptr) {
            text = game::g_crtNullString;
            c.text = text;
        }
        const char* p = text;
        while (limit-- != 0 && *p != 0) {
            ++p;
        }
        c.textLength = static_cast<std::int32_t>(p - text);
    }
}

// 0x624f6b..0x624fce: c C.
void ConvertChar(Conversion& c, char*& argptr, char* buffer) {
    if ((c.flags & (kLong | kWideChar)) != 0) {
        const std::uint32_t wideChar = Crt_OutputGetShortArg(&argptr);
        c.textLength = CrtWctomb(buffer, wideChar);
        if (c.textLength < 0) {
            c.noOutput = true;
        }
    } else {
        buffer[0] = static_cast<char>(Crt_OutputGetIntArg(&argptr));
        c.textLength = 1;
    }
    c.text = buffer;
}

// 0x624fd3..0x625014: Z (a counted string; its length in bytes).
void ConvertCountedString(Conversion& c, char*& argptr) {
    const auto* string = reinterpret_cast<const CountedString*>(Crt_OutputGetIntArg(&argptr));
    if (string == nullptr || string->buffer == nullptr) {
        c.text = game::g_crtNullString;
        c.textLength = static_cast<std::int32_t>(std::strlen(c.text));
        return;
    }
    const std::int32_t length = static_cast<std::int16_t>(string->length);
    c.text = string->buffer;
    if ((c.flags & kWideChar) != 0) {
        c.textLength = static_cast<std::int32_t>(static_cast<std::uint32_t>(length) >> 1);
        c.bufferIsWide = true;
    } else {
        c.bufferIsWide = false;
        c.textLength = length;
    }
}

// 0x6251a0..0x6252b7: d i u o x X p, `radix` set by the conversion.
void ConvertInteger(Conversion& c, std::int32_t radix, char*& argptr, char* buffer) {
    std::uint64_t number;
    if ((c.flags & kInt64) != 0) {
        number = Crt_OutputGetInt64Arg(&argptr);
    } else if ((c.flags & kShort) != 0) {
        const std::uint32_t value = Crt_OutputGetIntArg(&argptr);
        number = (c.flags & kSigned) != 0
                     ? static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(value)))
                     : static_cast<std::uint16_t>(value);
    } else if ((c.flags & kSigned) != 0) {
        number = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(
            Crt_OutputGetIntArg(&argptr))));
    } else {
        number = Crt_OutputGetIntArg(&argptr);
    }
    if ((c.flags & kSigned) != 0 && static_cast<std::int64_t>(number) < 0) {
        number = 0 - number;
        c.flags |= kNegative;
    }
    if ((c.flags & kInt64) == 0) {
        number &= 0xFFFFFFFFu;
    }
    if (c.precision < 0) {
        c.precision = 1;
    } else {
        c.flags &= ~kLeadZero;
    }
    if (number == 0) {
        c.prefixLength = 0;
    }
    char* const last = buffer + kBufferSize - 1;
    char* text = last;
    const auto divisor = static_cast<std::uint64_t>(static_cast<std::int64_t>(radix));
    while (c.precision-- > 0 || number != 0) {
        std::int32_t digit = static_cast<std::int32_t>(static_cast<std::uint32_t>(number % divisor)) + '0';
        number /= divisor;
        if (digit > '9') {
            digit += c.hexAdd;
        }
        *text-- = static_cast<char>(digit);
    }
    std::int32_t length = static_cast<std::int32_t>(last - text);
    ++text;
    if ((c.flags & kForceOctal) != 0 && (*text != '0' || length == 0)) {
        *--text = '0';
        ++length;
    }
    c.text = text;
    c.textLength = length;
}

// 0x624e4f..0x624e8e: a character of plain text (a DBCS lead byte by
// _pctype takes the next byte along, even the terminator).
void WriteNormalChar(Conversion& c, char& ch, const char*& format, OutputFile* stream, std::int32_t* written) {
    c.bufferIsWide = false;
    if ((game::g_pctype[static_cast<std::uint8_t>(ch)] & kLeadByte) != 0) {
        Crt_OutputWriteChar(static_cast<signed char>(ch), stream, written);
        ch = *format++;
    }
    Crt_OutputWriteChar(static_cast<signed char>(ch), stream, written);
}

// 0x6252ba..0x6253b5: sign or prefix, padding, the text.
void WriteConversion(Conversion& c, OutputFile* stream, std::int32_t* written) {
    if ((c.flags & kSigned) != 0) {
        char sign = 0;
        if ((c.flags & kNegative) != 0) {
            sign = '-';
        } else if ((c.flags & kSign) != 0) {
            sign = '+';
        } else if ((c.flags & kSignSpace) != 0) {
            sign = ' ';
        }
        if (sign != 0) {
            c.prefix[0] = sign;
            c.prefixLength = 1;
        }
    }
    const std::int32_t padding = c.fieldWidth - c.prefixLength - c.textLength;
    if ((c.flags & (kLeft | kLeadZero)) == 0) {
        Crt_OutputWriteMultiChar(' ', padding, stream, written);
    }
    Crt_OutputWriteString(c.prefix, c.prefixLength, stream, written);
    if ((c.flags & kLeadZero) != 0 && (c.flags & kLeft) == 0) {
        Crt_OutputWriteMultiChar('0', padding, stream, written);
    }
    if (c.bufferIsWide && c.textLength > 0) {
        // 0x625350: each wide character through wctomb; the high half of
        // the value passed is the loop counter's, as in the original.
        const auto* p = reinterpret_cast<const std::uint16_t*>(c.text);
        std::uint32_t counter = static_cast<std::uint32_t>(c.textLength);
        std::int32_t remaining = c.textLength - 1;
        for (;;) {
            char bytes[8];
            const std::int32_t count = CrtWctomb(bytes, (counter & 0xFFFF0000u) | *p++);
            if (count <= 0) {
                break;
            }
            Crt_OutputWriteString(bytes, count, stream, written);
            counter = static_cast<std::uint32_t>(remaining);
            if (remaining-- == 0) {
                break;
            }
        }
    } else {
        Crt_OutputWriteString(c.text, c.textLength, stream, written);
    }
    if ((c.flags & kLeft) != 0) {
        Crt_OutputWriteMultiChar(' ', padding, stream, written);
    }
}

}  // namespace

// Purpose: The C runtime's printf engine: writes the formatted text into
// the stream (sprintf: the game's names, numbers and paths).
std::int32_t __cdecl Crt_Output(OutputFile* stream, const char* format, char* argptr) {
    std::int32_t written = 0;
    std::int32_t state = kStateNormal;
    Conversion c;
    char buffer[kBufferSize];
    char ch = *format++;
    while (ch != 0 && written >= 0) {
        state = NextState(ClassOf(ch), state);
        switch (state) {
        case kStatePercent:
            c.noOutput = false;
            c.fieldWidth = 0;
            c.prefixLength = 0;
            c.capitalExponent = 0;
            c.flags = 0;
            c.precision = -1;
            c.bufferIsWide = false;
            break;
        case kStateFlag:
            switch (ch) {
            case ' ': c.flags |= kSignSpace; break;
            case '#': c.flags |= kAlternate; break;
            case '+': c.flags |= kSign; break;
            case '-': c.flags |= kLeft; break;
            case '0': c.flags |= kLeadZero; break;
            default: break;
            }
            break;
        case kStateWidth:
            if (ch == '*') {
                c.fieldWidth = static_cast<std::int32_t>(Crt_OutputGetIntArg(&argptr));
                if (c.fieldWidth < 0) {
                    c.flags |= kLeft;
                    c.fieldWidth = -c.fieldWidth;
                }
            } else {
                c.fieldWidth = c.fieldWidth * 10 + (ch - '0');
            }
            break;
        case kStateDot:
            c.precision = 0;
            break;
        case kStatePrecision:
            if (ch == '*') {
                c.precision = static_cast<std::int32_t>(Crt_OutputGetIntArg(&argptr));
                if (c.precision < 0) {
                    c.precision = -1;
                }
            } else {
                c.precision = c.precision * 10 + (ch - '0');
            }
            break;
        case kStateSize:
            switch (ch) {
            case 'I':
                if (format[0] == '6' && format[1] == '4') {
                    format += 2;
                    c.flags |= kInt64;
                } else {
                    // An 'I' without "64": back to normal text (0x624e4c).
                    state = kStateNormal;
                    WriteNormalChar(c, ch, format, stream, &written);
                }
                break;
            case 'h': c.flags |= kShort; break;
            case 'l': c.flags |= kLong; break;
            case 'w': c.flags |= kWideChar; break;
            default: break;  // F, L, N: no effect
            }
            break;
        case kStateType: {
            std::int32_t radix = 0;
            switch (ch) {
            case 'E':
            case 'G':
                c.capitalExponent = 1;
                ch = static_cast<char>(ch + ('a' - 'A'));
                ConvertFloat(c, ch, argptr, buffer);
                break;
            case 'e':
            case 'f':
            case 'g':
                ConvertFloat(c, ch, argptr, buffer);
                break;
            case 'C':
                if ((c.flags & (kShort | kLong | kWideChar)) == 0) {
                    c.flags |= kWideChar;
                }
                ConvertChar(c, argptr, buffer);
                break;
            case 'c':
                ConvertChar(c, argptr, buffer);
                break;
            case 'S':
                if ((c.flags & (kShort | kLong | kWideChar)) == 0) {
                    c.flags |= kWideChar;
                }
                ConvertString(c, argptr);
                break;
            case 's':
                ConvertString(c, argptr);
                break;
            case 'Z':
                ConvertCountedString(c, argptr);
                break;
            case 'n': {
                // 0x62516b: the count so far, nothing written.
                void* target = reinterpret_cast<void*>(Crt_OutputGetIntArg(&argptr));
                if ((c.flags & kShort) != 0) {
                    *static_cast<std::int16_t*>(target) = static_cast<std::int16_t>(written);
                } else {
                    *static_cast<std::int32_t*>(target) = written;
                }
                c.noOutput = true;
                break;
            }
            case 'd':
            case 'i':
                c.flags |= kSigned;
                radix = 10;
                break;
            case 'u':
                radix = 10;
                break;
            case 'o':
                radix = 8;
                if ((c.flags & kAlternate) != 0) {
                    c.flags |= kForceOctal;
                }
                break;
            case 'p':
                c.precision = 8;
                [[fallthrough]];
            case 'X':
            case 'x':
                c.hexAdd = ch == 'x' ? 'a' - '9' - 1 : 'A' - '9' - 1;
                radix = 16;
                if ((c.flags & kAlternate) != 0) {
                    c.prefix[0] = '0';
                    c.prefix[1] = static_cast<char>(c.hexAdd + kHexPrefixBase);  // 'x' or 'X'
                    c.prefixLength = 2;
                }
                break;
            default:
                break;  // unknown: the previous text again
            }
            if (radix != 0) {
                ConvertInteger(c, radix, argptr, buffer);
            }
            if (ch == 'n') {
                break;  // 0x625190: straight to the next character
            }
            if (!c.noOutput) {
                WriteConversion(c, stream, &written);
            }
            break;
        }
        default:  // kStateNormal (the table has no states above 7)
            WriteNormalChar(c, ch, format, stream, &written);
            break;
        }
        ch = *format++;
    }
    return written;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random formats (literal text, %%, flags, widths and precisions as
// digits or '*' with negative values, h / l / w / I64 / I / F sizes, all
// conversions plus unknown ones like %y and %B), each with matching
// arguments: integers near the edges, 64-bit values, doubles (edges,
// infinities, NaN), texts and wide texts (cut by precisions, null), wide
// characters (some not convertible: wctomb fails), counted strings (null,
// null buffer, "negative" lengths) and %n targets. Written into a string
// FILE whose room is sometimes too small (_flsbuf fails: -1). Compared:
// the result, the FILE, the output buffer with guard bytes and the %n
// targets. The helpers are compared directly as well.

namespace {

struct OutputOps {
    OutputFn output;
    WriteCharFn writeChar;
    WriteMultiCharFn writeMultiChar;
    WriteStringFn writeString;
    GetIntArgFn getInt;
    GetInt64ArgFn getInt64;
    GetIntArgFn getShort;
};

constexpr OutputOps kOurOutput{&Crt_Output,            &Crt_OutputWriteChar, &Crt_OutputWriteMultiChar,
                               &Crt_OutputWriteString, &Crt_OutputGetIntArg, &Crt_OutputGetInt64Arg,
                               &Crt_OutputGetShortArg};

OutputOps OriginalOutput() {
    return {Original_Crt_Output,            Original_Crt_OutputWriteChar, Original_Crt_OutputWriteMultiChar,
            Original_Crt_OutputWriteString, Original_Crt_OutputGetIntArg, Original_Crt_OutputGetInt64Arg,
            Original_Crt_OutputGetShortArg};
}

constexpr std::int32_t kStringStream = 0x02 | 0x40;  // _IOWRT | _IOSTRG
constexpr int kMaxArgs = 96;

struct OutputCase {
    char format[256];
    std::uint32_t args[kMaxArgs] = {};
    int argCount = 0;
    std::int32_t room = 0;
};

// Argument data shared by both runs; the %n targets are separate.
struct ArgumentData {
    char texts[4][16] = {"", "abc", "Siedler", "\xe4\xf6\xfc!"};
    std::uint16_t wide[3][8] = {{0}, {'a', 'b', 'c', 0}, {'x', 0x00e4, 0x263a, 'y', 0}};
    CountedString counted[4];
    std::int32_t nTargets[2][8];
};

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void AppendArg(OutputCase& c, std::uint32_t word) {
    if (c.argCount < kMaxArgs) {
        c.args[c.argCount++] = word;
    }
}

std::uint32_t RandomInt(test::Rng& rng) {
    const std::uint32_t edges[] = {0, 1, 7, 8, 9, 10, 15, 16, 0x7fffffff, 0x80000000u, 0xffffffffu, 0xfffe, 0x8000};
    return rng.Chance(1, 2) ? edges[rng.Below(13)] : rng.Next32();
}

void AppendDecimal(char* format, std::size_t& pos, std::uint32_t value) {
    char digits[12];
    const int n = std::snprintf(digits, sizeof(digits), "%u", value);
    for (int i = 0; i < n; ++i) {
        format[pos++] = digits[i];
    }
}

void BuildCase(test::Rng& rng, OutputCase& c, ArgumentData& data) {
    static const char kConversions[] = "diuoxXpcCsSZneEfgG%yBN";
    static const char* const kFlags[] = {"", "", "-", "+", " ", "#", "0", "-0", "+ ", "#0", "- +#0"};
    static const char* const kSizes[] = {"", "", "", "h", "l", "w", "I64", "I", "I6", "F", "L", "hl"};
    static const char kLiterals[] = "ab \xe4";
    c.argCount = 0;
    std::size_t pos = 0;
    int nCount = 0;
    const int parts = 1 + static_cast<int>(rng.Below(5));
    for (int part = 0; part < parts && pos + 40 < sizeof(c.format); ++part) {
        if (rng.Chance(1, 2)) {
            c.format[pos++] = kLiterals[rng.Below(4)];
        }
        c.format[pos++] = '%';
        const char conversion = kConversions[rng.Below(sizeof(kConversions) - 1)];
        for (const char* f = kFlags[rng.Below(11)]; *f; ++f) {
            c.format[pos++] = *f;
        }
        if (rng.Chance(1, 3)) {
            if (rng.Chance(1, 3)) {
                c.format[pos++] = '*';
                AppendArg(c, static_cast<std::uint32_t>(rng.Range(-12, 12)));
            } else {
                AppendDecimal(c.format, pos, rng.Below(25));
            }
        }
        if (rng.Chance(1, 3)) {
            c.format[pos++] = '.';
            if (rng.Chance(1, 4)) {
                c.format[pos++] = '*';
                AppendArg(c, static_cast<std::uint32_t>(rng.Range(-3, 12)));
            } else if (rng.Chance(3, 4)) {
                AppendDecimal(c.format, pos, rng.Below(20));
            }
        }
        const char* size = kSizes[rng.Below(12)];
        const bool int64 = std::strcmp(size, "I64") == 0;
        // An 'I' without "64" ends the conversion: the rest is plain text
        // (a '%' there would start a conversion: 'y' instead).
        const bool plain = size[0] == 'I' && !int64;
        for (const char* f = size; *f; ++f) {
            c.format[pos++] = *f;
        }
        c.format[pos++] = plain && conversion == '%' ? 'y' : conversion;
        if (conversion == 'N') {
            c.format[pos++] = 'a';  // 'N' is a size: back to plain text, so that the next '%' starts a conversion
        }
        const bool wide = std::strchr(size, 'l') != nullptr || std::strchr(size, 'w') != nullptr ||
                          ((conversion == 'S' || conversion == 'C') && std::strchr(size, 'h') == nullptr);
        switch (plain ? 0 : conversion) {
        case 'd': case 'i': case 'u': case 'o': case 'x': case 'X': case 'p':
            AppendArg(c, RandomInt(rng));
            if (int64) {
                AppendArg(c, RandomInt(rng));
            }
            break;
        case 'c': case 'C':
            AppendArg(c, wide ? ((rng.Below(4) == 0 ? 0x263au : rng.Below(300)) | (rng.Next32() & 0xffff0000u))
                              : rng.Next32());
            break;
        case 's': case 'S':
            if (rng.Chance(1, 8)) {
                AppendArg(c, 0);
            } else if (wide) {
                AppendArg(c, AddressOf(data.wide[rng.Below(3)]));
            } else {
                AppendArg(c, AddressOf(data.texts[rng.Below(4)]));
            }
            break;
        case 'Z': {
            const std::uint32_t k = rng.Below(5);
            AppendArg(c, k == 4 ? 0 : AddressOf(&data.counted[k]));
            break;
        }
        case 'n':
            AppendArg(c, AddressOf(&data.nTargets[0][nCount++ & 7]));
            break;
        case 'e': case 'E': case 'f': case 'g': case 'G': {
            const double edges[] = {0.0, -0.0, 1.5, -2.25, 1e300, 123456.789, 1e-300, 0.5, 999999.5, 1e15};
            double value = rng.Chance(1, 2) ? edges[rng.Below(10)]
                                            : static_cast<double>(static_cast<std::int32_t>(rng.Next32())) / 1000;
            if (rng.Chance(1, 20)) {
                const std::uint64_t bits = rng.Chance(1, 2) ? 0x7ff0000000000000ull : 0xfff8000000000001ull;
                std::memcpy(&value, &bits, sizeof(value));
            }
            std::uint32_t words[2];
            std::memcpy(words, &value, sizeof(words));
            AppendArg(c, words[0]);
            AppendArg(c, words[1]);
            break;
        }
        default:
            break;
        }
    }
    c.format[pos] = 0;
    c.room = rng.Chance(1, 5) ? static_cast<std::int32_t>(rng.Below(40)) : 1024;
}

bool CompareOutputCase(test::Context& ctx, const OutputOps& ours, const OutputCase& c, ArgumentData& data) {
    const OutputOps original = OriginalOutput();
    char bufferA[1100];
    char bufferB[1100];
    std::memset(bufferA, 0x5a, sizeof(bufferA));
    std::memset(bufferB, 0x5a, sizeof(bufferB));
    std::memset(data.nTargets, 0x77, sizeof(data.nTargets));
    OutputFile a{};
    a.ptr = bufferA;
    a.base = bufferA;
    a.cnt = c.room;
    a.flag = kStringStream;
    OutputFile b = a;
    b.ptr = bufferB;
    b.base = bufferB;
    // Ours writes its %n values into the second target set.
    std::uint32_t argsA[kMaxArgs];
    std::uint32_t argsB[kMaxArgs];
    std::memcpy(argsA, c.args, sizeof(argsA));
    std::memcpy(argsB, c.args, sizeof(argsB));
    const std::uint32_t lowN = AddressOf(&data.nTargets[0][0]);
    const std::uint32_t highN = AddressOf(&data.nTargets[1][0]);
    for (auto& word : argsB) {
        if (word >= lowN && word < highN) {
            word += highN - lowN;
        }
    }
    const std::int32_t resultA = original.output(&a, c.format, reinterpret_cast<char*>(argsA));
    const std::int32_t resultB = ours.output(&b, c.format, reinterpret_cast<char*>(argsB));
    bool same = S3RE_EXPECT_EQ(resultA, resultB);
    same &= S3RE_EXPECT_EQ(a.cnt, b.cnt) && S3RE_EXPECT_EQ(a.ptr - bufferA, b.ptr - bufferB) &&
            S3RE_EXPECT_EQ(a.flag, b.flag);
    same &= S3RE_EXPECT_EQ(std::memcmp(bufferA, bufferB, sizeof(bufferA)), 0);
    same &= S3RE_EXPECT_EQ(std::memcmp(data.nTargets[0], data.nTargets[1], sizeof(data.nTargets[0])), 0);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "format \"%s\"", c.format);
    }
    return same;
}

bool CompareHelpers(test::Context& ctx, const OutputOps& ours) {
    const OutputOps original = OriginalOutput();
    test::Rng& rng = ctx.rng();
    bool same = true;
    // Argument fetchers: the value and the advanced pointer.
    std::uint32_t words[4];
    rng.Fill(words, sizeof(words));
    char* pa = reinterpret_cast<char*>(words);
    char* pb = pa;
    same &= S3RE_EXPECT_EQ(original.getInt(&pa), ours.getInt(&pb)) && S3RE_EXPECT_EQ(pa, pb);
    same &= S3RE_EXPECT_EQ(original.getShort(&pa), ours.getShort(&pb)) && S3RE_EXPECT_EQ(pa, pb);
    same &= S3RE_EXPECT_EQ(original.getInt64(&pa), ours.getInt64(&pb)) && S3RE_EXPECT_EQ(pa, pb);
    // Writers into a string FILE with little room.
    char bufferA[64];
    char bufferB[64];
    std::memset(bufferA, 0x33, sizeof(bufferA));
    std::memset(bufferB, 0x33, sizeof(bufferB));
    OutputFile a{};
    a.ptr = bufferA;
    a.base = bufferA;
    a.cnt = static_cast<std::int32_t>(rng.Below(24));
    a.flag = kStringStream;
    OutputFile b = a;
    b.ptr = bufferB;
    b.base = bufferB;
    std::int32_t writtenA = rng.Chance(1, 4) ? -1 : static_cast<std::int32_t>(rng.Below(50));
    std::int32_t writtenB = writtenA;
    const char text[] = "Hello\xe4\xff world";
    for (int k = 0; k < 6; ++k) {
        const std::int32_t ch = static_cast<std::int32_t>(rng.Below(300)) - 20;
        const std::int32_t num = rng.Range(-2, 10);
        switch (rng.Below(3)) {
        case 0:
            same &= S3RE_EXPECT_EQ(original.writeChar(ch, &a, &writtenA) == &writtenA,
                                   ours.writeChar(ch, &b, &writtenB) == &writtenB);
            break;
        case 1:
            original.writeMultiChar(ch, num, &a, &writtenA);
            ours.writeMultiChar(ch, num, &b, &writtenB);
            break;
        default:
            original.writeString(text, num, &a, &writtenA);
            ours.writeString(text, num, &b, &writtenB);
            break;
        }
    }
    same &= S3RE_EXPECT_EQ(writtenA, writtenB) && S3RE_EXPECT_EQ(a.cnt, b.cnt) &&
            S3RE_EXPECT_EQ(a.ptr - bufferA, b.ptr - bufferB) && S3RE_EXPECT_EQ(a.flag, b.flag) &&
            S3RE_EXPECT_EQ(std::memcmp(bufferA, bufferB, sizeof(bufferA)), 0);
    return same;
}

void CompareOutput(test::Context& ctx, const OutputOps& ours, int cases) {
    static ArgumentData data;
    data.counted[0] = {3, 8, data.texts[2]};
    data.counted[1] = {0x8001, 8, data.texts[1]};  // a "negative" length: nothing written
    data.counted[2] = {7, 8, nullptr};
    data.counted[3] = {6, 8, reinterpret_cast<char*>(data.wide[2])};  // wide with 'w'
    for (int i = 0; i < cases; ++i) {
        OutputCase c;
        BuildCase(ctx.rng(), c, data);
        if (!CompareOutputCase(ctx, ours, c, data) || !CompareHelpers(ctx, ours)) {
            return;
        }
    }
}

// Deliberately wrong: ignores the '+' flag.
std::int32_t __cdecl WrongCrtOutput(OutputFile* stream, const char* format, char* argptr) {
    char copy[256];
    std::size_t n = 0;
    for (const char* p = format; *p != 0 && n + 1 < sizeof(copy); ++p) {
        if (*p != '+') {
            copy[n++] = *p;
        }
    }
    copy[n] = 0;
    return Crt_Output(stream, copy, argptr);
}

}  // namespace

S3RE_TEST(CrtOutput_MatchOriginal) {
    CompareOutput(ctx, kOurOutput, 20000);
}

S3RE_TEST(CrtOutput_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5E240005, true);
    OutputOps wrong = kOurOutput;
    wrong.output = &WrongCrtOutput;
    CompareOutput(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
