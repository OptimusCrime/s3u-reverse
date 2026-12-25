// The same random calls on texts and settings, for system_check.cpp: compiled once with
// our <windows.h> (src/portable) and once with Windows'. One line for each call's result.

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#if S3RE_CHECK_WINDOWS
constexpr UINT kPage = 1252;  // (ours knows no other)
#define RUN_TEXTS WindowsTexts
#define RUN_SETTINGS WindowsSettings
#else
constexpr UINT kPage = CP_ACP;
#define RUN_TEXTS OurTexts
#define RUN_SETTINGS OurSettings
#endif

using Lines = std::vector<std::string>;

namespace {

std::string Hex(const void* data, std::size_t size) {
    std::string text;
    for (std::size_t k = 0; k < size; ++k) {
        constexpr char kDigits[] = "0123456789abcdef";
        const auto byte = static_cast<const std::uint8_t*>(data)[k];
        text += {kDigits[byte >> 4], kDigits[byte & 15]};
    }
    return text;
}

}  // namespace

Lines RUN_TEXTS(unsigned seed) {
    Lines lines;
    constexpr LCID locale = 0x809;  // English (United Kingdom)
    for (int c = 0; c < 256; ++c) {
        const char narrow = static_cast<char>(c);
        wchar_t wide = 0;
        MultiByteToWideChar(kPage, 0, &narrow, 1, &wide, 1);
        wchar_t upper = 0;
        wchar_t lower = 0;
        LCMapStringW(locale, LCMAP_UPPERCASE, &wide, 1, &upper, 1);
        LCMapStringW(locale, LCMAP_LOWERCASE, &wide, 1, &lower, 1);
        WORD kind = 0;
        GetStringTypeW(CT_CTYPE1, &wide, 1, &kind);
        char back = 0;
        WideCharToMultiByte(kPage, 0, &wide, 1, &back, 1, nullptr, nullptr);
        lines.push_back("letter " + std::to_string(c) + ": wide " + std::to_string(wide) + " upper " +
                        std::to_string(upper) + " lower " + std::to_string(lower) + " kind " + std::to_string(kind) +
                        " back " + std::to_string(static_cast<unsigned char>(back)));
    }
    // Texts of the game's letters: lengths, room and what is left when it is too small.
    std::mt19937 random(seed);
    const auto upto = [&](int last) { return std::uniform_int_distribution<int>(0, last)(random); };
    for (int k = 0; k < 4000; ++k) {
        std::string a;
        std::string b;
        for (int n = upto(6); n > 0; --n) {
            a += "AaBbZz019\xc4\xe4\xdf\xe9"[upto(12)];
        }
        b = upto(1) != 0 ? a : b;
        for (int n = upto(3); n > 0; --n) {
            b += "AaBbZz019\xc4\xe4\xdf\xe9"[upto(12)];
        }
        const DWORD flags = upto(1) != 0 ? NORM_IGNORECASE : 0;
        lines.push_back("compare " + Hex(a.data(), a.size()) + " " + Hex(b.data(), b.size()) + " " +
                        std::to_string(flags) + ": " + std::to_string(CompareStringA(locale, flags, a.c_str(), -1, b.c_str(), -1)));
        wchar_t wide[16] = {};
        const int room = upto(8);
        const int whole = upto(1) != 0 ? -1 : static_cast<int>(a.size());
        SetLastError(0);
        const int count = MultiByteToWideChar(kPage, 0, a.c_str(), whole, wide, room);
        lines.push_back("widen " + Hex(a.data(), a.size()) + " " + std::to_string(whole) + " room " + std::to_string(room) +
                        ": " + std::to_string(count) + " error " + std::to_string(GetLastError()) +
                        (count != 0 ? " " + Hex(wide, sizeof(wide)) : ""));
    }
    return lines;
}

Lines RUN_SETTINGS(unsigned seed, HKEY root) {
    Lines lines;
    std::mt19937 random(seed);
    const auto upto = [&](int last) { return std::uniform_int_distribution<int>(0, last)(random); };
    const auto name = [&] {
        static const char* const kNames[] = {"General", "GENERAL", "Plus", "plus", "Playername", "a", "B", "c d", "", "Volume"};
        return std::string(kNames[upto(9)]);
    };
    const auto path = [&] {
        std::string text = name();
        for (int n = upto(2); n > 0; --n) {
            text += "\\" + name();
        }
        while (text.find("\\\\") != std::string::npos || text.ends_with('\\') || text.starts_with('\\') ||
               text.empty()) {
            text = "x" + std::to_string(upto(3));  // (no empty names)
        }
        return text;
    };
    std::vector<HKEY> open{root};
    for (int k = 0; k < 6000; ++k) {
        const HKEY key = open[static_cast<std::size_t>(upto(static_cast<int>(open.size()) - 1))];
        const std::string text = path();
        std::string line = std::to_string(k) + " ";
        LONG result = 0;
        switch (upto(8)) {
        case 0:
        case 1: {
            HKEY made = nullptr;
            DWORD disposition = 0;
            result = RegCreateKeyExA(key, text.c_str(), 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &made, &disposition);
            line += "create " + text + ": " + std::to_string(disposition);
            if (result == 0) {
                open.push_back(made);
            }
            break;
        }
        case 2: {
            HKEY found = nullptr;
            result = RegOpenKeyExA(key, text.c_str(), 0, KEY_ALL_ACCESS, &found);
            line += "open " + text;
            if (result == 0) {
                open.push_back(found);
            }
            break;
        }
        case 3:
            if (open.size() > 6) {
                const auto at = static_cast<std::size_t>(1 + upto(static_cast<int>(open.size()) - 2));
                result = RegCloseKey(open[at]);
                open.erase(open.begin() + static_cast<std::ptrdiff_t>(at));
                line += "close";
            }
            break;
        case 4: {
            BYTE data[24];
            std::generate(std::begin(data), std::end(data), [&] { return static_cast<BYTE>('a' + upto(25)); });
            const bool isNumber = upto(1) != 0;
            const DWORD size = isNumber ? 4 : static_cast<DWORD>(1 + upto(20));
            data[size - 1] = isNumber ? data[size - 1] : BYTE{0};
            const std::string value = name();
            result = RegSetValueExA(key, value.c_str(), 0, isNumber ? REG_DWORD : REG_SZ, data, size);
            line += "set " + value + " " + Hex(data, size);
            break;
        }
        case 5: {
            BYTE data[24] = {};
            DWORD size = static_cast<DWORD>(upto(24));
            DWORD type = 0;
            const std::string value = name();
            const bool onlySize = upto(3) == 0;
            line += "get " + value + " room " + std::to_string(size);
            result = RegQueryValueExA(key, value.c_str(), nullptr, &type, onlySize ? nullptr : data, &size);
            if (result == ERROR_SUCCESS || result == ERROR_MORE_DATA) {
                line += ": type " + std::to_string(type) + " size " + std::to_string(size) + " " +
                        (result == ERROR_SUCCESS && !onlySize ? Hex(data, size) : "");
            }
            break;
        }
        case 6: {
            char found[40] = {};
            DWORD length = static_cast<DWORD>(upto(12));
            const auto index = static_cast<DWORD>(upto(4));
            line += "key number " + std::to_string(index) + " room " + std::to_string(length);
            result = RegEnumKeyExA(key, index, found, &length, nullptr, nullptr, nullptr, nullptr);
            line += result == 0 ? ": " + std::string(found) + " " + std::to_string(length) : "";
            break;
        }
        case 7: {
            DWORD keys = 0;
            DWORD longestKey = 0;
            DWORD values = 0;
            DWORD longestName = 0;
            DWORD longestValue = 0;
            result = RegQueryInfoKeyA(key, nullptr, nullptr, nullptr, &keys, &longestKey, nullptr, &values, &longestName,
                                      &longestValue, nullptr, nullptr);
            line += "about: " + std::to_string(keys) + " keys, " + std::to_string(longestKey) + "; " +
                    std::to_string(values) + " values, " + std::to_string(longestName) + ", " + std::to_string(longestValue);
            break;
        }
        default:
            // (A deleted key's open handles are of no use on Windows: only keys nobody has open.)
            result = 0;
            if (open.size() == 1) {
                result = RegDeleteKeyA(root, text.c_str());
                line += "delete " + text;
            } else if (upto(60) == 0) {
                while (open.size() > 1) {
                    RegCloseKey(open.back());
                    open.pop_back();
                }
                for (int n = 0; n < 5; ++n) {
                    const std::string gone = path();
                    line += " delete " + gone + " " + std::to_string(RegDeleteKeyA(root, gone.c_str()));
                }
            }
            break;
        }
        lines.push_back(line + " -> " + std::to_string(result));
    }
    while (open.size() > 1) {
        RegCloseKey(open.back());
        open.pop_back();
    }
    return lines;
}

#if S3RE_CHECK_WINDOWS
// A registry of its own in a file; the user's is not touched.
HKEY OpenWindowsSettings(const char* file) {
    HKEY root = nullptr;
    return RegLoadAppKeyA(file, &root, KEY_ALL_ACCESS, 0, 0) == ERROR_SUCCESS ? root : nullptr;
}
#else
// (log.cpp asks for the program's name to put its log next to it: no log here.)
DWORD GetModuleFileNameA(HMODULE, LPSTR, DWORD) { return 0; }

HKEY OpenOurSettings() { return HKEY_LOCAL_MACHINE; }
#endif
