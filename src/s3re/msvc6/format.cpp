#include "msvc6/format.h"

#include "system/languages.h"

#include <charconv>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string_view>

namespace s3re::msvc6 {
namespace {

bool IsDigit(char c) { return c >= '0' && c <= '9'; }

// What stands between a % and its letter.
struct Directive {
    bool left = false;    // -
    bool plus = false;    // +
    bool space = false;   // a space in front of a positive number
    bool zeros = false;   // 0
    bool prefix = false;  // #: 0x in front
    int width = 0;
    int precision = -1;  // -1: none given
    bool isShort = false;
    bool is64Bit = false;
};

int ReadDigits(const char*& at, int number) {
    for (; IsDigit(*at); ++at) {
        number = number * 10 + (*at - '0');
    }
    return number;
}

char DecimalSign() {
    static const char sign = [] {
        char text[8] = ".";
        LanguageText(UserLanguage(), LanguageItem::Decimal, text, sizeof(text));
        return text[0];
    }();
    return sign;
}

class Writer {
public:
    Writer(char* buffer, std::va_list arguments) : start_(buffer), out_(buffer) { va_copy(arguments_, arguments); }
    ~Writer() { va_end(arguments_); }
    Writer(const Writer&) = delete;
    Writer& operator=(const Writer&) = delete;

    void Put(char c) { *out_++ = c; }
    std::int32_t End() {
        *out_ = '\0';
        return static_cast<std::int32_t>(out_ - start_);
    }

    // The directive after a %; returns where the format goes on.
    const char* Convert(const char* at) {
        Directive d;
        at = ReadDirective(at, d);
        switch (*at) {
        case '\0': return at;
        case 'd':
        case 'i': PutSigned(d); break;
        case 'u': PutNumber(d, NextUnsigned(d), 10, "", false); break;
        case 'x': PutNumber(d, NextUnsigned(d), 16, d.prefix ? "0x" : "", false); break;
        case 'X': PutNumber(d, NextUnsigned(d), 16, d.prefix ? "0X" : "", true); break;
        case 'c': {
            const char c = static_cast<char>(va_arg(arguments_, int));
            PutPadded(d, "", {&c, 1});
            break;
        }
        case 's': PutText(d); break;
        case 'f': PutDecimal(d); break;
        default:
            if (std::strchr("BCEGSZegnop", *at) == nullptr) {
                Put(*at);  // no letter of a conversion: "%%", "% K"
            }
            break;
        }
        return at + 1;
    }

private:
    const char* ReadDirective(const char* at, Directive& d) {
        for (;; ++at) {
            switch (*at) {
            case '-': d.left = true; continue;
            case '+': d.plus = true; continue;
            case ' ': d.space = true; continue;
            case '0': d.zeros = true; continue;
            case '#': d.prefix = true; continue;
            default: break;
            }
            break;
        }
        if (*at == '*') {
            ++at;
            d.width = va_arg(arguments_, int);
            if (d.width < 0) {
                d.left = true;
                d.width = -d.width;
            }
        }
        d.width = ReadDigits(at, d.width);
        if (*at == '.') {
            ++at;
            d.precision = 0;
            if (*at == '*') {
                ++at;
                d.precision = va_arg(arguments_, int);
            }
            d.precision = ReadDigits(at, d.precision);
        }
        while (*at != '\0' && std::strchr("FILNhlw", *at) != nullptr) {
            if (*at == 'h') {
                d.isShort = true;
            }
            if (*at == 'I') {
                if (at[1] != '6' || at[2] != '4') {
                    break;
                }
                d.is64Bit = true;
                at += 2;
            }
            ++at;
        }
        return at;
    }

    std::uint64_t NextUnsigned(const Directive& d) {
        if (d.is64Bit) {
            return va_arg(arguments_, std::uint64_t);
        }
        const std::uint32_t value = va_arg(arguments_, std::uint32_t);
        return d.isShort ? static_cast<std::uint16_t>(value) : value;
    }

    void PutSigned(const Directive& d) {
        const std::uint64_t bits = NextUnsigned(d);
        const std::int64_t value = d.is64Bit   ? static_cast<std::int64_t>(bits)
                                   : d.isShort ? static_cast<std::int16_t>(bits)
                                               : static_cast<std::int32_t>(bits);
        const bool negative = value < 0;
        PutNumber(d, negative ? 0 - static_cast<std::uint64_t>(value) : static_cast<std::uint64_t>(value), 10,
                  SignOf(d, negative), false);
    }

    static const char* SignOf(const Directive& d, bool negative) {
        return negative ? "-" : d.plus ? "+" : d.space ? " " : "";
    }

    void PutNumber(Directive d, std::uint64_t value, int base, const char* front, bool capitals) {
        char digits[24];
        const auto end = std::to_chars(std::begin(digits), std::end(digits), value, base).ptr;
        std::string text(digits, value == 0 && d.precision == 0 ? digits : end);
        if (capitals) {
            for (char& c : text) {
                c = c >= 'a' ? static_cast<char>(c - 'a' + 'A') : c;
            }
        }
        if (d.precision >= 0) {
            d.zeros = false;
            if (text.size() < static_cast<std::size_t>(d.precision)) {
                text.insert(0, static_cast<std::size_t>(d.precision) - text.size(), '0');
            }
        }
        PutPadded(d, value == 0 && base == 16 ? "" : front, text);
    }

    void PutText(const Directive& d) {
        const char* text = va_arg(arguments_, const char*);
        text = text != nullptr ? text : "(null)";
        std::size_t length = 0;
        while ((d.precision < 0 || length < static_cast<std::size_t>(d.precision)) && text[length] != '\0') {
            ++length;
        }
        PutPadded(d, "", {text, length});
    }

    void PutDecimal(const Directive& d) {
        const double value = va_arg(arguments_, double);
        const int places = d.precision < 0 ? 6 : d.precision;
        std::string text(static_cast<std::size_t>(std::snprintf(nullptr, 0, "%.*f", places, value)) + 1, '\0');
        std::snprintf(text.data(), text.size(), "%.*f", places, value);
        text.pop_back();
        const bool negative = text[0] == '-';
        if (negative) {
            text.erase(0, 1);
        }
        if (const std::size_t point = text.find('.'); point != std::string::npos) {
            text[point] = DecimalSign();
        }
        PutPadded(d, SignOf(d, negative), text);
    }

    void PutPadded(const Directive& d, std::string_view front, std::string_view text) {
        const auto used = static_cast<int>(front.size() + text.size());
        const int missing = d.width > used ? d.width - used : 0;
        if (!d.left && !d.zeros) {
            PutTimes(' ', missing);
        }
        PutAll(front);
        if (!d.left && d.zeros) {
            PutTimes('0', missing);
        }
        PutAll(text);
        if (d.left) {
            PutTimes(' ', missing);
        }
    }

    void PutTimes(char c, int count) {
        for (int k = 0; k < count; ++k) {
            Put(c);
        }
    }
    void PutAll(std::string_view text) {
        for (const char c : text) {
            Put(c);
        }
    }

    char* start_;
    char* out_;
    std::va_list arguments_;
};

}  // namespace

std::int32_t FormatText(char* buffer, const char* format, std::va_list arguments) {
    Writer writer(buffer, arguments);
    while (*format != '\0') {
        const char c = *format++;
        if (c == '%') {
            format = writer.Convert(format);
        } else {
            writer.Put(c);
        }
    }
    return writer.End();
}

std::int32_t FormatArguments(char* buffer, const char* format, ...) {
    std::va_list arguments;
    va_start(arguments, format);
    const std::int32_t length = FormatText(buffer, format, arguments);
    va_end(arguments);
    return length;
}

bool ReadNumber(const char* text, std::int32_t* number) {
    while (*text == ' ' || (*text >= '\t' && *text <= '\r')) {
        ++text;
    }
    const bool negative = *text == '-';
    if (negative || *text == '+') {
        ++text;
    }
    if (!IsDigit(*text)) {
        return false;
    }
    std::uint32_t value = 0;
    for (; IsDigit(*text); ++text) {
        value = value * 10 + static_cast<std::uint32_t>(*text - '0');
    }
    *number = static_cast<std::int32_t>(negative ? 0 - value : value);
    return true;
}

std::int32_t NumberOf(const char* text) {
    std::int32_t number = 0;
    ReadNumber(text, &number);
    return number;
}

std::string HexText(std::uint32_t number) {
    char digits[8];
    return {digits, std::to_chars(std::begin(digits), std::end(digits), number, 16).ptr};
}

}  // namespace s3re::msvc6
