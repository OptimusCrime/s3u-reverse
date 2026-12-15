// The MSVC 6.0 C runtime's string formatting and scanning entry points
// (cdecl). Each wraps the CRT's format engine in a string "FILE":
//
// vsprintf (0x00621408): (buffer, format, va_list) -> count. A FILE with
//   _ptr = _base = buffer, _cnt = INT_MAX, _flag = _IOWRT | _IOSTRG goes to
//   _output (0x624cb0); then the terminator: stored if the count is still
//   >= 0 after --_cnt, otherwise through _flsbuf (0x624b98).
// sprintf  (0x0061f27e): (buffer, format, ...): the same with the caller's
//   arguments. Ours is a naked thunk that passes their address to vsprintf
//   (any number of arguments; S3RE_HOOK_NAKED, not counted).
// sscanf   (0x00621a4c): (text, format, ...) -> fields assigned: a FILE with
//   _ptr = _base = text, _cnt = strlen(text) (0x622c50), _flag = _IOREAD |
//   _IOSTRG | _IOMYBUF, to _input (0x629011). Naked thunk as well.
//
// The format engines themselves (_output with the float conversions,
// _input) stay the original's (re/crt_dependencies.md); the FILE's other
// fields are never read for string streams and are left uninitialized as
// in the original.

#include "game/call.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h). Their FILE
// structs are this file's CrtFile, so they are called with this file's
// function types.
struct OutputFile;
struct InputFile;
struct Msvc6File;
std::int32_t __cdecl Crt_Output(OutputFile* stream, const char* format, char* argptr);         // msvc6/crt_output.cpp
std::int32_t __cdecl Crt_Input(InputFile* stream, const std::uint8_t* format, char* arglist);  // msvc6/crt_input.cpp
std::int32_t __cdecl HostCrt_Flsbuf(std::uint32_t character, Msvc6File* file);  // msvc6/host_crt_stdio.cpp (_flsbuf)
std::size_t __cdecl Crt_strlen(const char* s);                                  // msvc6/crt_strings.cpp

namespace {

// The CRT's FILE (_iobuf).
#pragma pack(push, 1)
struct CrtFile {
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
static_assert(sizeof(CrtFile) == 0x20);

constexpr std::int32_t kIoRead = 0x01;
constexpr std::int32_t kIoWrite = 0x02;
constexpr std::int32_t kIoMyBuf = 0x08;
constexpr std::int32_t kIoString = 0x40;
constexpr std::int32_t kUnlimited = 0x7FFFFFFF;

using OutputFn = std::int32_t(__cdecl*)(CrtFile* stream, const char* format, va_list args);
const auto CrtOutput = S3RE_CALL_AS(0x00624cb0, Crt_Output, OutputFn);  // _output
using InputFn = std::int32_t(__cdecl*)(CrtFile* stream, const char* format, va_list args);
const auto CrtInput = S3RE_CALL_AS(0x00629011, Crt_Input, InputFn);  // _input
using FlsbufFn = std::int32_t(__cdecl*)(std::int32_t ch, CrtFile* stream);
const auto CrtFlsbuf = S3RE_CALL_AS(0x00624b98, HostCrt_Flsbuf, FlsbufFn);  // _flsbuf
const auto CrtStrlen = S3RE_CALL(0x00622c50, Crt_strlen);                   // strlen

}  // namespace

using VsprintfFn = std::int32_t(__cdecl*)(char* buffer, const char* format, va_list args);
using VariadicFn = void(__cdecl*)();

std::int32_t __cdecl Crt_vsprintf(char* buffer, const char* format, va_list args);
std::int32_t __cdecl Crt_vsscanf(const char* text, const char* format, va_list args);
void __cdecl Crt_sprintf();
void __cdecl Crt_sscanf();

S3RE_HOOK(0x00621408, Crt_vsprintf, VsprintfFn, Original_Crt_vsprintf, Crt_vsprintf);
S3RE_HOOK_NAKED(0x0061f27e, Crt_sprintf, VariadicFn, Original_Crt_sprintf, Crt_sprintf);
S3RE_HOOK_NAKED(0x00621a4c, Crt_sscanf, VariadicFn, Original_Crt_sscanf, Crt_sscanf);

// Purpose: Formats text into a buffer from an argument list (C runtime
// vsprintf; DrawTextF and the sound code).
std::int32_t __cdecl Crt_vsprintf(char* buffer, const char* format, va_list args) {
    CrtFile stream;
    stream.ptr = buffer;
    stream.base = buffer;
    stream.flag = kIoWrite | kIoString;
    stream.cnt = kUnlimited;
    const std::int32_t count = CrtOutput(&stream, format, args);
    if (--stream.cnt >= 0) {
        *stream.ptr = 0;
    } else {
        CrtFlsbuf(0, &stream);
    }
    return count;
}

// Scans fields from a text (the work of sscanf; not an S3.EXE function).
std::int32_t __cdecl Crt_vsscanf(const char* text, const char* format, va_list args) {
    CrtFile stream;
    stream.flag = kIoRead | kIoString | kIoMyBuf;
    stream.base = const_cast<char*>(text);
    stream.ptr = const_cast<char*>(text);
    stream.cnt = static_cast<std::int32_t>(CrtStrlen(text));
    return CrtInput(&stream, format, args);
}

// Purpose: Formats text into a buffer (C runtime sprintf: names, numbers and
// paths all over the game). The thunk hands the caller's arguments to
// Crt_vsprintf.
__declspec(naked) void __cdecl Crt_sprintf() {
    __asm {
        lea eax, [esp + 12]        // the first variable argument
        push eax
        push dword ptr [esp + 12]  // format
        push dword ptr [esp + 12]  // buffer
        call Crt_vsprintf
        add esp, 12
        ret
    }
}

// Purpose: Reads values from a text by a format (C runtime sscanf; the
// credits text's tags). The thunk hands the caller's arguments to
// Crt_vsscanf.
__declspec(naked) void __cdecl Crt_sscanf() {
    __asm {
        lea eax, [esp + 12]
        push eax
        push dword ptr [esp + 12]  // format
        push dword ptr [esp + 12]  // text
        call Crt_vsscanf
        add esp, 12
        ret
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: formats with %d %i %u %x %X %o %c %s %p %e %f %g %%, flags, widths,
// precisions, '*' and long / short modifiers over random integers, doubles
// and texts; sscanf of the produced texts back with %d %x %s %c %n and
// literal parts. Compared: the count, the buffer with guard bytes and every
// value scanned.

namespace {

using SprintfFn = std::int32_t(__cdecl*)(char* buffer, const char* format, ...);
using SscanfFn = std::int32_t(__cdecl*)(const char* text, const char* format, ...);

struct FormatOps {
    VsprintfFn vsprintf;
    SprintfFn sprintf;
    SscanfFn sscanf;
};

std::int32_t __cdecl CallVsprintf(VsprintfFn fn, char* buffer, const char* format, ...) {
    va_list args;
    va_start(args, format);
    const std::int32_t count = fn(buffer, format, args);
    va_end(args);
    return count;
}

void RandomFormat(test::Rng& rng, char* format, std::size_t size, int* kinds, int* count) {
    // kinds: 0 int, 1 double, 2 text, 3 int for '*'
    const char* conversions[] = {"d", "i", "u", "x", "X", "o", "c", "s", "p", "e", "f", "g", "G", "E", "%"};
    const char* flags[] = {"", "", "-", "+", " ", "#", "0", "-0", "+ "};
    std::size_t pos = 0;
    *count = 0;
    const int parts = 1 + static_cast<int>(rng.Below(4));
    for (int part = 0; part < parts && pos + 24 < size; ++part) {
        if (rng.Chance(1, 2)) {
            format[pos++] = static_cast<char>('a' + rng.Below(26));
        }
        format[pos++] = '%';
        const int conversion = static_cast<int>(rng.Below(15));
        const char* f = flags[rng.Below(9)];
        while (*f && conversion != 14) {
            format[pos++] = *f++;
        }
        if (conversion != 14 && rng.Chance(1, 3)) {
            if (rng.Chance(1, 4)) {
                format[pos++] = '*';
                kinds[(*count)++] = 3;
            } else {
                format[pos++] = static_cast<char>('1' + rng.Below(9));
            }
        }
        if (conversion != 14 && conversion != 6 && rng.Chance(1, 3)) {
            format[pos++] = '.';
            format[pos++] = static_cast<char>('0' + rng.Below(10));
        }
        if (conversion < 6 && rng.Chance(1, 5)) {
            format[pos++] = rng.Chance(1, 2) ? 'l' : 'h';
        }
        format[pos++] = *conversions[conversion];
        if (conversion != 14) {
            kinds[(*count)++] = conversion >= 9 ? 1 : conversion == 7 ? 2 : 0;
        }
    }
    format[pos] = 0;
}

void CompareFormatting(test::Context& ctx, const FormatOps& candidate, int cases) {
    const FormatOps original{Original_Crt_vsprintf, reinterpret_cast<SprintfFn>(Original_Crt_sprintf),
                             reinterpret_cast<SscanfFn>(Original_Crt_sscanf)};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        char format[160];
        int kinds[16] = {};
        int count = 0;
        RandomFormat(rng, format, sizeof(format), kinds, &count);
        // Up to 4 arguments of each case, as dwords (a double takes two).
        std::uint32_t words[8] = {};
        std::size_t w = 0;
        const char* texts[] = {"", "abc", "Siedler", "\xe4\xf6\xfc", "a b c"};
        for (int k = 0; k < count && k < 4; ++k) {
            if (kinds[k] == 1) {
                const double edges[] = {0.0, -0.0, 1.5, -2.25, 1e300, 123456.789, 1e-300, 0.5, 999999.5};
                double d = rng.Chance(1, 2) ? edges[rng.Below(9)]
                                            : static_cast<double>(static_cast<std::int32_t>(rng.Next32())) / 1000;
                std::memcpy(&words[w], &d, 8);
                w += 2;
            } else if (kinds[k] == 2) {
                words[w++] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(texts[rng.Below(5)]));
            } else if (kinds[k] == 3) {
                words[w++] = rng.Below(12);
            } else {
                words[w++] = rng.Chance(1, 4) ? rng.Below(100) : rng.Next32();
            }
        }
        if (count > 4) {
            format[0] = 0;  // keep the argument list within the 8 words
        }
        char a[2048], b[2048];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        const int op = static_cast<int>(rng.Below(3));
        std::int32_t ra, rb;
        if (op == 0) {
            ra = CallVsprintf(original.vsprintf, a + 1, format, words[0], words[1], words[2], words[3], words[4],
                              words[5], words[6], words[7]);
            rb = CallVsprintf(candidate.vsprintf, b + 1, format, words[0], words[1], words[2], words[3],
                              words[4], words[5], words[6], words[7]);
        } else if (op == 1) {
            ra = original.sprintf(a + 1, format, words[0], words[1], words[2], words[3], words[4], words[5],
                                  words[6], words[7]);
            rb = candidate.sprintf(b + 1, format, words[0], words[1], words[2], words[3], words[4], words[5],
                                   words[6], words[7]);
        } else {
            // Scan a formatted text back.
            char text[300];
            original.sprintf(text, "%d %x %s;%c%u", static_cast<std::int32_t>(words[0]), words[1],
                             texts[rng.Below(5)], 'a' + static_cast<int>(rng.Below(26)), words[2]);
            if (rng.Chance(1, 4)) {
                text[rng.Below(20)] = static_cast<char>(rng.Chance(1, 2) ? 0 : '-');
            }
            const char* scans[] = {"%d %x %s;%c%u", "%d%n", "%3d %2x", "%s %s", "%*d %x %c", "x%d"};
            const char* scan = scans[rng.Below(6)];
            std::int32_t va[5], vb[5];
            char sa[64], sb[64];
            std::memset(va, 0x5a, sizeof(va));
            std::memset(vb, 0x5a, sizeof(vb));
            std::memset(sa, 0x5a, sizeof(sa));
            std::memset(sb, 0x5a, sizeof(sb));
            if (scan == scans[0]) {
                ra = original.sscanf(text, scan, &va[0], &va[1], sa, &va[2], &va[3]);
                rb = candidate.sscanf(text, scan, &vb[0], &vb[1], sb, &vb[2], &vb[3]);
            } else if (scan == scans[3]) {
                ra = original.sscanf(text, scan, sa, sa + 32);
                rb = candidate.sscanf(text, scan, sb, sb + 32);
            } else {
                ra = original.sscanf(text, scan, &va[0], &va[1], &va[2]);
                rb = candidate.sscanf(text, scan, &vb[0], &vb[1], &vb[2]);
            }
            std::memcpy(a, va, sizeof(va));
            std::memcpy(b, vb, sizeof(vb));
            std::memcpy(a + 100, sa, sizeof(sa));
            std::memcpy(b + 100, sb, sizeof(sb));
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT_MEM_EQ(a, b, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d format \"%s\"", i, op, format);
            return;
        }
    }
}

std::int32_t __cdecl WrongVsprintf(char* buffer, const char* format, va_list args) {
    const std::int32_t count = Crt_vsprintf(buffer, format, args);
    return count > 0 ? count - 1 : count;  // wrong: count
}

}  // namespace

S3RE_TEST(CrtFormat_MatchOriginal) {
    CompareFormatting(ctx, {&Crt_vsprintf, reinterpret_cast<SprintfFn>(&Crt_sprintf),
                            reinterpret_cast<SscanfFn>(&Crt_sscanf)}, 20000);
}

S3RE_TEST(CrtFormat_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFormatting(probe, {&WrongVsprintf, reinterpret_cast<SprintfFn>(&Crt_sprintf),
                              reinterpret_cast<SscanfFn>(&Crt_sscanf)}, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
