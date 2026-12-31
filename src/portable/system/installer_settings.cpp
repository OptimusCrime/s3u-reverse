// GOG's regs.cmd, which the game's folder holds: its installer runs it to write the game's settings
// into Windows' registry, among them the serial number GOG gives its copies, so that the game's own
// check finds one. Without Windows' registry the same file is read here (registry.cpp), from
// the user's own copy. Its values are never logged.
//
//     SET regpath="HKEY_LOCAL_MACHINE\SOFTWARE\..."
//     REG ADD %regpath% /v "Name" /t REG_SZ /d "text" /f /reg:32

#include "system/installer_settings.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <istream>
#include <map>

namespace s3re::portable {
namespace {

constexpr std::uint32_t kText = 1;
constexpr std::uint32_t kBytes = 3;
constexpr std::uint32_t kNumber = 4;

std::string SmallLetters(std::string text) {
    for (char& letter : text) {
        letter = letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter + 0x20) : letter;
    }
    return text;
}

// `line` with every %name% replaced by its value.
std::string WithVariables(const std::string& line, const std::map<std::string, std::string>& variables) {
    std::string out;
    for (std::size_t at = 0; at < line.size(); ++at) {
        const std::size_t end = line[at] == '%' ? line.find('%', at + 1) : std::string::npos;
        const auto found = end == std::string::npos ? variables.end()
                                                    : variables.find(SmallLetters(line.substr(at + 1, end - at - 1)));
        if (found == variables.end()) {
            out += line[at];
        } else {
            out += found->second;
            at = end;
        }
    }
    return out;
}

// The words of a command as Windows' programs get them: apart by spaces, but for those in quotes. Backslashes
// count only before a quote: two are one, and after an odd number the quote belongs to the word.
std::vector<std::string> Words(const std::string& line) {
    std::vector<std::string> words;
    std::string word;
    bool quoted = false;
    bool any = false;
    for (std::size_t at = 0; at < line.size(); ++at) {
        const char c = line[at];
        if (c == '\\') {
            const std::size_t end = (std::min)(line.find_first_not_of('\\', at), line.size());
            const std::size_t count = end - at;
            const bool beforeQuote = end < line.size() && line[end] == '"';
            word.append(beforeQuote ? count / 2 : count, '\\');
            at = end - 1;
            if (beforeQuote && count % 2 == 1) {
                word += '"';
                ++at;
            }
        } else if (c == '"') {
            quoted = !quoted;
            any = true;
        } else if (c == ' ' && !quoted) {
            if (any || !word.empty()) {
                words.push_back(word);
            }
            word.clear();
            any = false;
        } else {
            word += c;
        }
    }
    if (any || !word.empty()) {
        words.push_back(word);
    }
    return words;
}

bool SetData(const std::string& kind, const std::string& text, InstallerSetting* setting) {
    if (kind == "reg_sz") {
        setting->type = kText;
        setting->data.assign(text.begin(), text.end());
        setting->data.push_back(0);
    } else if (kind == "reg_dword") {
        const auto number = static_cast<std::uint32_t>(std::strtoul(text.c_str(), nullptr, 0));
        setting->type = kNumber;
        setting->data.resize(4);
        std::memcpy(setting->data.data(), &number, 4);
    } else if (kind == "reg_binary") {
        setting->type = kBytes;
        for (std::size_t at = 0; at + 1 < text.size(); at += 2) {
            setting->data.push_back(static_cast<std::uint8_t>(std::strtoul(text.substr(at, 2).c_str(), nullptr, 16)));
        }
    } else {
        return false;
    }
    return true;
}

// The serial number stands there as the game itself stores it: four times in a row, to be read with the
// "Seed" the game writes under HKEY_CLASSES_ROOT\CLSID when it saves its settings. Where the game never ran
// there is no seed, and it would take all four for one number. So it gets the number once, plain, as
// GameConfig::ReadSerial 0x40fb40 reads it without a seed; the game checks it and stores it its own way.
void MakeSerialPlain(InstallerSetting* setting) {
    constexpr std::size_t kCopies = 4;
    if (setting->name != "SingleNumber" || setting->type != kText || setting->data.size() % kCopies != 1) {
        return;
    }
    const std::size_t length = setting->data.size() / kCopies;
    for (std::size_t at = length; at + 1 < setting->data.size(); ++at) {
        if (setting->data[at] != setting->data[at - length]) {
            return;
        }
    }
    setting->data.resize(length);
    setting->data.push_back(0);
}

}  // namespace

std::vector<InstallerSetting> ReadInstallerSettings(std::istream& script, const std::string& folder) {
    std::vector<InstallerSetting> settings;
    std::map<std::string, std::string> variables;
    for (std::string line; std::getline(script, line);) {
        if (line.ends_with('\r')) {
            line.pop_back();
        }
        const std::string start = SmallLetters(line.substr(0, 8));
        if (start.starts_with("set ")) {
            const std::size_t equals = line.find('=');
            if (equals != std::string::npos) {
                const std::string name = SmallLetters(line.substr(4, equals - 4));
                // (%~dp0, and then the same without its last letter: the folder of the script)
                variables[name] = name == "locpath" ? folder : line.substr(equals + 1);
            }
            continue;
        }
        if (start != "reg add ") {
            continue;
        }
        const std::vector<std::string> words = Words(WithVariables(line, variables));
        InstallerSetting setting;
        std::string kind = "reg_sz";
        std::string data;
        setting.key = words.size() > 2 ? words[2] : "";
        bool known = setting.key.starts_with("HKEY_");
        for (std::size_t k = 3; k < words.size(); ++k) {
            const std::string option = SmallLetters(words[k]);
            const bool more = k + 1 < words.size();
            if (option == "/v" && more) {
                setting.name = words[++k];
            } else if (option == "/t" && more) {
                kind = SmallLetters(words[++k]);
            } else if (option == "/d" && more) {
                data = words[++k];
            } else if (option != "/ve" && option != "/f" && !option.starts_with("/reg:")) {
                known = false;
            }
        }
        if (known && SetData(kind, data, &setting)) {
            MakeSerialPlain(&setting);
            settings.push_back(setting);
        }
    }
    return settings;
}

}  // namespace s3re::portable
