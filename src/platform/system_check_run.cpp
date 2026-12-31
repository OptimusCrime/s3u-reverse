// The same random calls on texts and settings, for system_check.cpp: compiled once with
// our own functions (src/portable/system) and once with Windows' (system_check_windows.cpp). One line for each call's result.

#include "system/c_library.h"
#include "system/files.h"
#include "system/languages.h"
#include "system/program.h"
#include "system/registry.h"
#include "system/threads.h"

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
#define RUN_FILES WindowsFiles
#else
#define RUN_TEXTS OurTexts
#define RUN_SETTINGS OurSettings
#define RUN_FILES OurFiles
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

// (Not the library's distributions: every C++ library has other numbers there.)
int Upto(std::mt19937& random, int last) { return static_cast<int>(random() % static_cast<unsigned>(last + 1)); }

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
    const auto upto = [&](int last) { return Upto(random, last); };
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
                        std::to_string(flags) + ": " +
                        std::to_string(CompareTexts(locale, flags, wideA, -1, wideB, -1)));
        char16_t wide[16] = {};
        const int room = upto(8);
        const int whole = upto(1) != 0 ? -1 : static_cast<int>(a.size());
        const int count = BytesToWide(kPage, false, a.c_str(), whole, wide, room);
        lines.push_back("widen " + Hex(a.data(), a.size()) + " " + std::to_string(whole) + " room " +
                        std::to_string(room) + ": " + std::to_string(count) +
                        (count != 0             ? " " + Hex(wide, sizeof(wide))
                         : LastTextWasTooLong() ? " too long"
                                                : " no"));
    }
    return lines;
}

Lines RUN_SETTINGS(unsigned seed, void* rootKey) {
    auto* const root = static_cast<RegistryKeyHandle>(rootKey);
    Lines lines;
    std::mt19937 random(seed);
    const auto upto = [&](int last) { return Upto(random, last); };
    const auto name = [&] {
        static const char* const kNames[] = {"General", "GENERAL", "Plus", "plus", "Playername",
                                             "a",       "B",       "c d",  "",     "Volume"};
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
            result =
                MakeSettingsKey(key, text.c_str(), 0, nullptr, 0, kRegistryAllAccess, nullptr, &made, &disposition);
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
            result = DescribeSettingsKey(key, nullptr, nullptr, nullptr, &keys, &longestKey, nullptr, &values,
                                         &longestName, &longestValue, nullptr, nullptr);
            line += "about: " + std::to_string(keys) + " keys, " + std::to_string(longestKey) + "; " +
                    std::to_string(values) + " values, " + std::to_string(longestName) + ", " +
                    std::to_string(longestValue);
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

// Files and folders in the (empty) current one, their names written with any capitals.
Lines RUN_FILES(unsigned seed) {
    Lines lines;
    std::mt19937 random(seed);
    const auto upto = [&](int last) { return Upto(random, last); };
    const auto anyCase = [&](std::string text) {
        for (char& c : text) {
            const auto letter = static_cast<unsigned char>(c);
            const bool isSmall =
                (letter >= 'a' && letter <= 'z') || (letter >= 0xe0 && letter != 0xf7 && letter != 0xff);
            c = isSmall && upto(3) == 0 ? static_cast<char>(letter - 0x20) : c;
        }
        return text;
    };
    const auto name = [&] {
        static const char* const kNames[] = {"slot 1.sav",
                                             "slot 10.sav",
                                             "slot 2.sav",
                                             "\xe4lg.sav",
                                             "\xe5r.map",
                                             "\xf6l",
                                             "_first.map",
                                             "zebra.sav",
                                             "[1].map",
                                             "a-b.sav",
                                             "ab.sav",
                                             "~x.map",
                                             "\x9cuvre.sav",
                                             "stra\xdf"
                                             "e.map",
                                             "\x80uro.sav",
                                             "\xe9t\xe9.map"};
        return anyCase(kNames[upto(15)]);
    };
    const auto folder = [&] { return anyCase(upto(1) != 0 ? "save" : "map\\multi"); };
    const auto path = [&] {  // (one random number at a time: compilers differ in the order inside a sum)
        std::string text;
        if (upto(2) != 0) {
            text = folder();
            text += upto(5) == 0 ? "/" : "\\";
        } else if (upto(5) == 0) {
            text = ".\\";
        }
        text += upto(12) == 0 ? "missing\\" : "";
        text += name();
        return text;
    };
    // The answer of a call: its error only where the game's C library asks for it.
    const auto answer = [&](bool good) {
        return good ? std::string("yes") : "no " + std::to_string(LastSystemError());
    };
    std::vector<std::pair<std::string, void*>> open;
    const auto isOpen = [&](const std::string& text) {  // (Windows keeps others from an open file)
        const std::string file = text.substr(text.find_last_of("\\/") + 1);
        return std::any_of(open.begin(), open.end(), [&](const auto& entry) {
            return entry.first.size() == file.size() &&
                   std::equal(file.begin(), file.end(), entry.first.begin(),
                              [](char a, char b) { return ((a ^ b) & ~0x20) == 0; });
        });
    };
    for (const char* const made : {"Save", "map", "Map\\Multi", "MAP"}) {
        lines.push_back(std::string("folder ") + made + ": " + answer(CreateFolder(made, nullptr) != 0));
    }
    for (int k = 0; k < 3000; ++k) {
        std::string line = std::to_string(k) + " ";
        switch (upto(9)) {
        case 0:
        case 1: {
            const std::string file = path();
            const auto disposition = static_cast<std::uint32_t>(1 + upto(4));
            const std::uint32_t access = kFileReadAccess | (upto(3) != 0 ? kFileWriteAccess : 0);
            line += "open " + file + " " + std::to_string(disposition) + (access == kFileReadAccess ? " to read" : "");
            if (isOpen(file) || (disposition == 5 && access == kFileReadAccess)) {
                break;
            }
            void* const handle = OpenFileHandle(file.c_str(), access, 0, nullptr, disposition, kFileNormal, nullptr);
            line +=
                ": " + answer(handle != NoFile()) + " " + std::to_string(handle != NoFile() ? LastSystemError() : 0);
            if (handle != NoFile()) {
                open.emplace_back(file.substr(file.find_last_of("\\/") + 1), handle);
            }
            break;
        }
        case 2:
        case 3:
        case 4: {
            if (open.empty()) {
                break;
            }
            const auto at = static_cast<std::size_t>(upto(static_cast<int>(open.size()) - 1));
            void* const file = open[at].second;
            const int action = upto(4);
            char data[64] = {};
            std::uint32_t done = 0;
            line += open[at].first;
            if (action == 0) {
                const bool good = ReadFromFile(file, data, static_cast<std::uint32_t>(upto(64)), &done, nullptr) != 0;
                line += " read: " + std::string(good ? "yes " : "no ") + std::to_string(done) + " " + Hex(data, done);
            } else if (action <= 2) {
                const auto size = static_cast<std::uint32_t>(upto(64));
                std::generate(data, data + size, [&] { return static_cast<char>(upto(255)); });
                const bool good = WriteToFile(file, data, size, &done, nullptr) != 0;
                line += " write: " + answer(good) + " " + std::to_string(done);
            } else if (action == 3) {
                const auto from = static_cast<std::uint32_t>(upto(2));
                const std::int32_t offset = upto(60) - (from == 0 ? 5 : 40);
                line += " move " + std::to_string(offset) + " " + std::to_string(from) + ": " +
                        std::to_string(MoveInFile(file, offset, nullptr, from));
                const std::uint32_t size = SizeOfFile(file, nullptr);
                line += " size " + std::to_string(size);
                if (MoveInFile(file, 0, nullptr, kSeekFromHere) > size) {
                    MoveInFile(file, 0, nullptr, kSeekFromEnd);  // (no gaps, whose bytes Windows leaves open)
                }
            } else {
                line += " close: " + answer(CloseObject(file) != 0);
                open.erase(open.begin() + static_cast<std::ptrdiff_t>(at));
            }
            break;
        }
        case 5: {
            const std::string from = path();
            const std::string to = path();
            const int kind = upto(2);
            line += (kind == 0 ? "move " : "copy ") + from + " to " + to;
            if (!isOpen(from) && !isOpen(to)) {
                line += ": " + answer((kind == 0 ? MoveFileTo(from.c_str(), to.c_str())
                                                 : CopyFileTo(from.c_str(), to.c_str(), kind - 1)) != 0);
            }
            break;
        }
        case 6: {
            const std::string file = upto(9) == 0 ? folder() : path();
            line += "remove " + file;
            if (!isOpen(file)) {
                line += ": " + answer(RemoveFile(file.c_str()) != 0);
            }
            break;
        }
        case 7: {
            const std::string file = path();
            if (upto(1) != 0) {
                line += "flags " + file;
                line += ": " + answer(SetFileFlags(file.c_str(), upto(1) != 0 ? kFileReadOnly : kFileNormal) != 0);
            }
            const std::uint32_t flags = FileAttributes(file.c_str());
            constexpr std::uint32_t kFolderOrReadOnly = 0x11;  // (Windows also marks files to be archived)
            line += " flags of " + file + ": " +
                    (flags == kNoAttributes ? answer(false) : std::to_string(flags & kFolderOrReadOnly));
            break;
        }
        default: {
            static const char* const kPatterns[] = {"*.sav",      "*.*", "*",         "*.map",    "slot*",
                                                    "SLOT ?.sav", "*a*", "zebra.sav", "none*.sav"};
            std::string pattern = anyCase(kPatterns[upto(8)]);
            pattern = (upto(3) != 0   ? folder() + "\\"
                       : upto(9) == 0 ? std::string("missing\\")
                                      : std::string()) +
                      pattern;
            FoundFile found{};
            line += "find " + pattern + ":";
            void* const search = FindFirst(pattern.c_str(), &found);
            if (search == NoFile()) {
                line += " " + answer(false);
                break;
            }
            do {
                constexpr std::uint32_t kFolder = 0x10;
                const std::string file = found.name;
                line += " " + file + ((found.attributes & kFolder) != 0 ? "/" : "") +
                        ((found.attributes & kFileReadOnly) != 0 ? "!" : "");
                if (!isOpen(file)) {  // (Windows tells an open file's size later)
                    line += "," + std::to_string(found.size_low);
                }
            } while (FindNextFileLike(search, &found));
            line += " end " + std::to_string(LastSystemError());
            FindEnd(search);
            break;
        }
        }
        lines.push_back(line);
    }
    for (const auto& [file, handle] : open) {
        CloseObject(handle);
    }
    return lines;
}

#if !S3RE_CHECK_WINDOWS
void* OpenOurSettings() { return LocalMachineKey(); }
#endif
