// The system's own printf (system/text_format.h).

#include "system/text_format.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re {

// A `long` has 32 bits there: the letter l is left out.
int FormatShortText(char* text, const char* format, ...) {
    std::string ours;
    for (const char* p = format; *p != '\0'; ++p) {
        ours += *p;
        if (*p != '%') {
            continue;
        }
        ++p;
        while (*p != '\0' && std::strchr("-+ #0123456789.lh", *p) != nullptr) {
            if (*p != 'l') {
                ours += *p;
            }
            ++p;
        }
        if (*p == '\0') {
            break;
        }
        ours += *p;
    }
    constexpr std::size_t kMost = 1025;
    char written[kMost];
    va_list arguments;
    va_start(arguments, format);
    const int length = std::vsnprintf(written, kMost, ours.c_str(), arguments);
    va_end(arguments);
    std::strcpy(text, written);
    return length < static_cast<int>(kMost) ? length : static_cast<int>(kMost) - 1;
}

}  // namespace s3re
