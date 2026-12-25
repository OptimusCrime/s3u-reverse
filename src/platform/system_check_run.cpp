// The same random calls on texts and settings, for system_check.cpp: compiled once with
// our own functions (src/portable/system) and once with Windows' (system_check_windows.cpp). One line for each call's result.

#include "system/languages.h"
#include "system/registry.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>
#include <vector>

constexpr std::uint32_t kPage = 1252;
constexpr std::int32_t kMoreData = 234;  // an answer: the room was too small
#if S3RE_CHECK_WINDOWS
#define RUN_TEXTS WindowsTexts
#define RUN_SETTINGS WindowsSettings
#else
#define RUN_TEXTS OurTexts
#define RUN_SETTINGS OurSettings
#endif

using namespace s3re;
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
    constexpr std::uint32_t locale = 0x809;  // English (United Kingdom)
    for (int c = 0; c < 256; ++c) {
        const char narrow = static_cast<char>(c);
        char16_t wide = 0;
        BytesToWide(kPage, false, &narrow, 1, &wide, 1);
        char16_t upper = 0;
        char16_t lower = 0;
        ChangeCase(locale, LetterCase::Upper, &wide, 1, &upper, 1);
        ChangeCase(locale, LetterCase::Lower, &wide, 1, &lower, 1);
        std::uint16_t kind = 0;
        CharacterKinds(&wide, 1, &kind);
        char back = 0;
        WideToBytes(kPage, false, &wide, 1, &back, 1, nullptr);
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
        const std::uint32_t flags = upto(1) != 0 ? 1 : 0;  // 1: capitals are as small letters
        char16_t wideA[16];
        char16_t wideB[16];
        BytesToWide(kPage, false, a.c_str(), -1, wideA, 16);
        BytesToWide(kPage, false, b.c_str(), -1, wideB, 16);
        lines.push_back("compare " + Hex(a.data(), a.size()) + " " + Hex(b.data(), b.size()) + " " +
                        std::to_string(flags) + ": " + std::to_string(CompareTexts(locale, flags, wideA, -1, wideB, -1)));
        char16_t wide[16] = {};
        const int room = upto(8);
        const int whole = upto(1) != 0 ? -1 : static_cast<int>(a.size());
        const int count = BytesToWide(kPage, false, a.c_str(), whole, wide, room);
        lines.push_back("widen " + Hex(a.data(), a.size()) + " " + std::to_string(whole) + " room " + std::to_string(room) +
                        ": " + std::to_string(count) + (count != 0 ? " " + Hex(wide, sizeof(wide)) : LastTextWasTooLong() ? " too long" : " no"));
    }
    return lines;
}

Lines RUN_SETTINGS(unsigned seed, void* rootKey) {
    auto* const root = static_cast<RegistryKeyHandle>(rootKey);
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
    std::vector<RegistryKeyHandle> open{root};
    for (int k = 0; k < 6000; ++k) {
        const RegistryKeyHandle key = open[static_cast<std::size_t>(upto(static_cast<int>(open.size()) - 1))];
        const std::string text = path();
        std::string line = std::to_string(k) + " ";
        std::int32_t result = 0;
        switch (upto(8)) {
        case 0:
        case 1: {
            RegistryKeyHandle made = nullptr;
            std::uint32_t disposition = 0;
            result = MakeSettingsKey(key, text.c_str(), 0, nullptr, 0, kRegistryAllAccess, nullptr, &made, &disposition);
            line += "create " + text + ": " + std::to_string(disposition);
            if (result == 0) {
                open.push_back(made);
            }
            break;
        }
        case 2: {
            RegistryKeyHandle found = nullptr;
            result = OpenSettingsKey(key, text.c_str(), 0, kRegistryAllAccess, &found);
            line += "open " + text;
            if (result == 0) {
                open.push_back(found);
            }
            break;
        }
        case 3:
            if (open.size() > 6) {
                const auto at = static_cast<std::size_t>(1 + upto(static_cast<int>(open.size()) - 2));
                result = CloseSettingsKey(open[at]);
                open.erase(open.begin() + static_cast<std::ptrdiff_t>(at));
                line += "close";
            }
            break;
        case 4: {
            std::uint8_t data[24];
            std::generate(std::begin(data), std::end(data), [&] { return static_cast<std::uint8_t>('a' + upto(25)); });
            const bool isNumber = upto(1) != 0;
            const std::uint32_t size = isNumber ? 4 : static_cast<std::uint32_t>(1 + upto(20));
            data[size - 1] = isNumber ? data[size - 1] : std::uint8_t{0};
            const std::string value = name();
            result = WriteSetting(key, value.c_str(), 0, isNumber ? 4 : 1, data, size);
            line += "set " + value + " " + Hex(data, size);
            break;
        }
        case 5: {
            std::uint8_t data[24] = {};
            std::uint32_t size = static_cast<std::uint32_t>(upto(24));
            std::uint32_t type = 0;
            const std::string value = name();
            const bool onlySize = upto(3) == 0;
            line += "get " + value + " room " + std::to_string(size);
            result = ReadSetting(key, value.c_str(), nullptr, &type, onlySize ? nullptr : data, &size);
            if (result == 0 || result == kMoreData) {
                line += ": type " + std::to_string(type) + " size " + std::to_string(size) + " " +
                        (result == 0 && !onlySize ? Hex(data, size) : "");
            }
            break;
        }
        case 6: {
            char found[40] = {};
            std::uint32_t length = static_cast<std::uint32_t>(upto(12));
            const auto index = static_cast<std::uint32_t>(upto(4));
            line += "key number " + std::to_string(index) + " room " + std::to_string(length);
            result = NameOfSubkey(key, index, found, &length, nullptr, nullptr, nullptr, nullptr);
            line += result == 0 ? ": " + std::string(found) + " " + std::to_string(length) : "";
            break;
        }
        case 7: {
            std::uint32_t keys = 0;
            std::uint32_t longestKey = 0;
            std::uint32_t values = 0;
            std::uint32_t longestName = 0;
            std::uint32_t longestValue = 0;
            result = DescribeSettingsKey(key, nullptr, nullptr, nullptr, &keys, &longestKey, nullptr, &values, &longestName,
                                      &longestValue, nullptr, nullptr);
            line += "about: " + std::to_string(keys) + " keys, " + std::to_string(longestKey) + "; " +
                    std::to_string(values) + " values, " + std::to_string(longestName) + ", " + std::to_string(longestValue);
            break;
        }
        default:
            // (A deleted key's open handles are of no use on Windows: only keys nobody has open.)
            result = 0;
            if (open.size() == 1) {
                result = RemoveSettingsKey(root, text.c_str());
                line += "delete " + text;
            } else if (upto(60) == 0) {
                while (open.size() > 1) {
                    CloseSettingsKey(open.back());
                    open.pop_back();
                }
                for (int n = 0; n < 5; ++n) {
                    const std::string gone = path();
                    line += " delete " + gone + " " + std::to_string(RemoveSettingsKey(root, gone.c_str()));
                }
            }
            break;
        }
        lines.push_back(line + " -> " + std::to_string(result));
    }
    while (open.size() > 1) {
        CloseSettingsKey(open.back());
        open.pop_back();
    }
    return lines;
}

#if !S3RE_CHECK_WINDOWS
void* OpenOurSettings() { return LocalMachineKey(); }
#endif
