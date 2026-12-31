// The settings (system/registry.h) as a tree in memory, kept in a text file
// (docs/portable_plan.md): S3RE_SETTINGS, or s3re_settings.txt next to the
// program. The file looks like Windows' own .reg files:
//
//   [HKEY_LOCAL_MACHINE\SOFTWARE\BlueByte\Siedler3\1.0\General]
//   "Plus"=dword:00000001
//   "Playername"="Settler"
//
// At the first start the settings of GOG's installer are added to it (installer_settings.h). Without
// those either, the game finds no settings, as where it was never installed: its own defaults, no add-ons.

#include "system/registry.h"

#include "system/c_library.h"
#include "system/clock.h"
#include "system/installer_settings.h"
#include "system/texts.h"

#include "log.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace s3re {
namespace portable {
namespace {

// Kinds of values and answers, in Windows' numbers.
constexpr std::uint32_t kSettingText = 1;
constexpr std::uint32_t kSettingNumber = 4;
constexpr std::int32_t kDone = 0;
constexpr std::int32_t kNotFound = 2;
constexpr std::int32_t kAccessDenied = 5;
constexpr std::int32_t kInvalidHandle = 6;
constexpr std::int32_t kInvalidParameter = 87;
constexpr std::int32_t kMoreData = 234;
constexpr std::int32_t kNoMoreItems = 259;
constexpr std::uint32_t kMade = 1;
constexpr std::uint32_t kWasThere = 2;

struct Value {
    std::string name;
    std::uint32_t type = 0;
    std::vector<std::uint8_t> data;
};

struct Key {
    std::string name;
    std::vector<std::shared_ptr<Key>> keys;
    std::vector<Value> values;
    std::uint32_t longestKey = 0;  // of all keys and values it ever had, as Windows counts
    std::uint32_t longestName = 0;
    std::uint32_t longestValue = 0;

    std::shared_ptr<Key> Find(const std::string& wanted) const {
        const auto it =
            std::find_if(keys.begin(), keys.end(), [&](const auto& k) { return SameLetters(k->name, wanted); });
        return it == keys.end() ? nullptr : *it;
    }
    void Count(const Value& value) {
        longestName = (std::max)(longestName, static_cast<std::uint32_t>(value.name.size()));
        longestValue = (std::max)(longestValue,
                                  static_cast<std::uint32_t>(value.data.size() * (value.type == kSettingText ? 2 : 1)));
    }  // (texts are kept with 16 bits a letter)
    Value* FindValue(const std::string& wanted) {
        const auto it =
            std::find_if(values.begin(), values.end(), [&](const Value& v) { return SameLetters(v.name, wanted); });
        return it == values.end() ? nullptr : &*it;
    }
};

std::string Capitals(std::string text) {
    for (char& letter : text) {
        letter = letter >= 'a' && letter <= 'z' ? static_cast<char>(letter - 0x20) : letter;
    }
    return text;
}

std::mutex g_lock;
std::vector<std::shared_ptr<Key>*> g_open;  // what the handles point to
bool g_changed = false;                     // since the file was read or written
constexpr const char* kInstallerRead = "; the installer's settings (regs.cmd) were added";
bool g_installerRead = false;  // the file has that line

std::shared_ptr<Key> Walk(std::shared_ptr<Key> key, const std::string& text, bool* made);

fs::path SettingsFile() {
    if (const char* const named = std::getenv("S3RE_SETTINGS")) {
        return FileOf(named);
    }
    char program[1040] = {};
    ProgramPath(program, sizeof(program));  // (not FileOfLibrary: that tells the game S3.EXE's)
    return FileOf(program).parent_path() / "s3re_settings.txt";
}

// `text` in quotes, and back: from the quote at `at`, which moves behind it.
std::string Quoted(const std::string& text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') {
            out += '\\';
        }
        out += c;
    }
    return out + '"';
}
std::string Unquoted(const std::string& line, std::size_t* at) {
    std::string out;
    for (std::size_t k = *at + 1; k < line.size(); ++k) {
        if (line[k] == '"') {
            *at = k + 1;
            return out;
        }
        if (line[k] == '\\' && k + 1 < line.size()) {
            ++k;
        }
        out += line[k];
    }
    *at = line.size();
    return out;
}

// The part of a value's line behind the "=".
std::string Written(const Value& value) {
    char text[16];
    if (value.type == kSettingNumber && value.data.size() == 4) {
        std::uint32_t number;
        std::memcpy(&number, value.data.data(), 4);
        std::snprintf(text, sizeof(text), "dword:%08x", number);
        return text;
    }
    const auto end = std::find(value.data.begin(), value.data.end(), std::uint8_t{0});
    const bool plain = value.type == kSettingText && !value.data.empty() && end == value.data.end() - 1 &&
                       std::none_of(value.data.begin(), end, [](std::uint8_t c) { return c < 0x20; });
    if (plain) {
        return Quoted(std::string(value.data.begin(), end));
    }
    std::snprintf(text, sizeof(text), "hex(%x):", value.type);
    std::string out = text;
    for (const std::uint8_t byte : value.data) {
        std::snprintf(text, sizeof(text), "%02x,", byte);
        out += text;
    }
    return out;
}

void ReadValue(const std::string& text, Value* value) {
    if (text.starts_with("dword:")) {
        const auto number = static_cast<std::uint32_t>(std::strtoul(text.c_str() + 6, nullptr, 16));
        value->type = kSettingNumber;
        value->data.resize(4);
        std::memcpy(value->data.data(), &number, 4);
    } else if (text.starts_with("hex(")) {
        char* p = nullptr;
        value->type = static_cast<std::uint32_t>(std::strtoul(text.c_str() + 4, &p, 16));
        for (p += 2; p < text.c_str() + text.size() && *p != '\0'; p += 3) {
            value->data.push_back(static_cast<std::uint8_t>(std::strtoul(std::string(p, 2).c_str(), nullptr, 16)));
        }
    } else if (text.starts_with('"')) {
        std::size_t at = 0;
        const std::string plain = Unquoted(text, &at);
        value->type = kSettingText;
        value->data.assign(plain.begin(), plain.end());
        value->data.push_back(0);
    }
}

struct Root {
    RegistryKeyHandle handle;
    std::shared_ptr<Key> key;
};

// A first start: what GOG's installer writes into Windows' registry, from its script in the game's
// folder (the current one). Settings that are there stay. Once: what the game clears later stays cleared.
void AddInstallerSettings(const std::vector<Root>& roots) {
    std::ifstream script(FileOf("regs.cmd"), std::ios::binary);
    if (!script) {
        return;
    }
    g_installerRead = true;
    std::error_code error;
    std::string folder = GamePath(fs::current_path(error));
    while (folder.ends_with('\\')) {
        folder.pop_back();
    }
    unsigned added = 0;
    for (const InstallerSetting& setting : ReadInstallerSettings(script, folder)) {
        const std::size_t slash = (std::min)(setting.key.find('\\'), setting.key.size());
        for (const Root& root : roots) {
            if (root.key->name != setting.key.substr(0, slash)) {
                continue;
            }
            bool made = false;
            const std::shared_ptr<Key> key = Walk(root.key, setting.key.substr(slash), &made);
            if (key->FindValue(setting.name) == nullptr) {
                const Value value{setting.name, setting.type, setting.data};
                key->Count(value);
                key->values.push_back(value);
                ++added;
            }
        }
    }
    g_changed = true;
    S3RE_LOG("settings: %u of the installer's (regs.cmd in the game's folder) added", added);
}

std::vector<Root>& Roots() {
    static std::vector<Root> roots = [] {
        std::vector<Root> made;
        for (const auto& [handle, name] : {std::pair{ClassesRootKey(), "HKEY_CLASSES_ROOT"},
                                           {RegistryRoot(0x80000001), "HKEY_CURRENT_USER"},
                                           {LocalMachineKey(), "HKEY_LOCAL_MACHINE"}}) {
            made.push_back({handle, std::make_shared<Key>()});
            made.back().key->name = name;
        }
        std::ifstream file(SettingsFile());
        std::shared_ptr<Key> key;
        for (std::string line; std::getline(file, line);) {
            if (line.ends_with('\r')) {
                line.pop_back();
            }
            if (line.starts_with('[') && line.ends_with(']')) {
                const std::string path = line.substr(1, line.size() - 2);
                const std::size_t slash = (std::min)(path.find('\\'), path.size());
                key = nullptr;
                for (const Root& root : made) {
                    if (root.key->name == path.substr(0, slash)) {
                        bool added = false;
                        key = Walk(root.key, path.substr(slash), &added);
                    }
                }
            } else if (line == kInstallerRead) {
                g_installerRead = true;
            } else if (line.starts_with('"') && key != nullptr) {
                std::size_t at = 0;
                Value value;
                value.name = Unquoted(line, &at);
                if (at < line.size() && line[at] == '=') {
                    ReadValue(line.substr(at + 1), &value);
                    key->Count(value);
                    key->values.push_back(value);
                }
            }
        }
        if (!g_installerRead) {
            AddInstallerSettings(made);
        }
        return made;
    }();
    return roots;
}

void WriteKey(std::ostream& out, const std::string& path, const Key& key) {
    out << '[' << path << "]\n";
    for (const Value& value : key.values) {
        out << Quoted(value.name) << '=' << Written(value) << '\n';
    }
    out << '\n';
    for (const auto& sub : key.keys) {
        WriteKey(out, path + '\\' + sub->name, *sub);
    }
}

// (Under another name first, so that a crash never leaves half a file.)
void Save() {
    g_changed = false;
    const fs::path path = SettingsFile();
    fs::path fresh = path;
    fresh += ".new";
    {
        std::ofstream file(fresh, std::ios::trunc);
        if (g_installerRead) {
            file << kInstallerRead << '\n';
        }
        for (const Root& root : Roots()) {
            WriteKey(file, root.key->name, *root.key);
        }
        if (!file) {
            S3RE_LOG("the settings can't be written to %s", path.string().c_str());
            return;
        }
    }
    std::error_code error;
    fs::rename(fresh, path, error);
}

std::shared_ptr<Key> KeyOf(RegistryKeyHandle handle) {
    for (const Root& root : Roots()) {
        if (handle == root.handle) {
            return root.key;
        }
    }
    auto* const open = reinterpret_cast<std::shared_ptr<Key>*>(handle);
    return std::find(g_open.begin(), g_open.end(), open) == g_open.end() ? nullptr : *open;
}

RegistryKeyHandle Open(std::shared_ptr<Key> key) {
    g_open.push_back(new std::shared_ptr<Key>(std::move(key)));
    return reinterpret_cast<RegistryKeyHandle>(g_open.back());
}

// The key `path` below `key`; `made`: missing ones are made, and whether the
// last one was.
std::shared_ptr<Key> Walk(std::shared_ptr<Key> key, const std::string& text, bool* made) {
    for (std::size_t start = 0; key != nullptr && start < text.size();) {
        const std::size_t end = (std::min)(text.find('\\', start), text.size());
        if (end > start) {
            const std::string name = text.substr(start, end - start);
            std::shared_ptr<Key> next = key->Find(name);
            if (made != nullptr) {
                *made = next == nullptr;
                if (next == nullptr) {
                    next = std::make_shared<Key>();
                    next->name = name;
                    key->longestKey = (std::max)(key->longestKey, static_cast<std::uint32_t>(name.size()));
                    // (in the alphabet's order, as Windows counts them)
                    const auto before = [](const auto& a, const auto& b) {
                        return Capitals(a->name) < Capitals(b->name);
                    };
                    key->keys.insert(std::upper_bound(key->keys.begin(), key->keys.end(), next, before), next);
                }
            }
            key = next;
        }
        start = end + 1;
    }
    return key;
}

std::int32_t GiveName(const std::string& text, char* name, std::uint32_t* length) {
    if (text.size() >= *length) {
        return kMoreData;
    }
    std::memcpy(name, text.c_str(), text.size() + 1);
    *length = static_cast<std::uint32_t>(text.size());
    return kDone;
}

std::int32_t GiveData(const Value& value, std::uint32_t* type, std::uint8_t* data, std::uint32_t* size) {
    if (type != nullptr) {
        *type = value.type;
    }
    if (size == nullptr) {
        return data == nullptr ? kDone : kInvalidParameter;
    }
    const std::uint32_t room = *size;
    *size = static_cast<std::uint32_t>(value.data.size());
    if (data == nullptr) {
        return kDone;
    }
    if (room < value.data.size()) {
        return kMoreData;
    }
    std::copy(value.data.begin(), value.data.end(), data);
    return kDone;
}

}  // namespace
}  // namespace portable

using namespace portable;

std::int32_t OpenSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t, std::uint32_t,
                             RegistryKeyHandle* result) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = Walk(KeyOf(key), subKey == nullptr ? "" : subKey, nullptr);
    if (found == nullptr) {
        return kNotFound;
    }
    *result = Open(found);
    return kDone;
}

std::int32_t MakeSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t, const char*, std::uint32_t,
                             std::uint32_t, const void*, RegistryKeyHandle* result, std::uint32_t* disposition) {
    std::lock_guard lock(g_lock);
    bool made = false;
    const std::shared_ptr<Key> found = Walk(KeyOf(key), subKey == nullptr ? "" : subKey, &made);
    if (found == nullptr) {
        return kInvalidHandle;
    }
    g_changed = g_changed || made;
    *result = Open(found);
    if (disposition != nullptr) {
        *disposition = made ? kMade : kWasThere;
    }
    return kDone;
}

std::int32_t CloseSettingsKey(RegistryKeyHandle key) {
    std::lock_guard lock(g_lock);
    auto* const open = reinterpret_cast<std::shared_ptr<Key>*>(key);
    const auto it = std::find(g_open.begin(), g_open.end(), open);
    if (it == g_open.end()) {
        return KeyOf(key) != nullptr ? kDone : kInvalidHandle;
    }
    g_open.erase(it);
    delete open;
    if (g_changed) {
        Save();
    }
    return kDone;
}

std::int32_t RemoveSettingsKey(RegistryKeyHandle key, const char* subKey) {
    std::lock_guard lock(g_lock);
    const std::string path = subKey;
    const std::size_t slash = path.rfind('\\');
    const std::shared_ptr<Key> parent =
        slash == std::string::npos ? KeyOf(key) : Walk(KeyOf(key), path.substr(0, slash), nullptr);
    const std::shared_ptr<Key> found =
        parent == nullptr ? nullptr : parent->Find(slash == std::string::npos ? path : path.substr(slash + 1));
    if (found == nullptr) {
        return kNotFound;
    }
    if (!found->keys.empty()) {
        return kAccessDenied;  // (Windows deletes only keys without sub keys)
    }
    std::erase(parent->keys, found);
    g_changed = true;
    return kDone;
}

std::int32_t DescribeSettingsKey(RegistryKeyHandle key, char* keyClass, std::uint32_t* classLength, std::uint32_t*,
                                 std::uint32_t* subKeys, std::uint32_t* longestSubKey, std::uint32_t* longestClass,
                                 std::uint32_t* values, std::uint32_t* longestName, std::uint32_t* longestValue,
                                 std::uint32_t* security, void* written) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return kInvalidHandle;
    }
    const auto give = [](std::uint32_t* out, std::uint32_t value) {
        if (out != nullptr) {
            *out = value;
        }
    };
    if (keyClass != nullptr) {
        *keyClass = '\0';
    }
    give(classLength, 0);
    give(subKeys, static_cast<std::uint32_t>(found->keys.size()));
    give(longestSubKey, found->longestKey);
    give(longestClass, 0);
    give(values, static_cast<std::uint32_t>(found->values.size()));
    give(longestName, found->longestName);
    give(longestValue, found->longestValue);
    give(security, 0);
    if (written != nullptr) {
        *static_cast<FileTime*>(written) = {};  // (not kept)
    }
    return kDone;
}

std::int32_t NameOfSubkey(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                          std::uint32_t*, char*, std::uint32_t*, void*) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return kInvalidHandle;
    }
    return index >= found->keys.size() ? kNoMoreItems : GiveName(found->keys[index]->name, name, nameLength);
}

std::int32_t SettingByNumber(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                             std::uint32_t*, std::uint32_t* type, void* data, std::uint32_t* size) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return kInvalidHandle;
    }
    if (index >= found->values.size()) {
        return kNoMoreItems;
    }
    const std::int32_t result = GiveName(found->values[index].name, name, nameLength);
    return result != kDone ? result : GiveData(found->values[index], type, static_cast<std::uint8_t*>(data), size);
}

std::int32_t ReadSetting(RegistryKeyHandle key, const char* name, std::uint32_t*, std::uint32_t* type, void* data,
                         std::uint32_t* size) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return kInvalidHandle;
    }
    const Value* const value = found->FindValue(name == nullptr ? "" : name);
    if (Tracing()) {
        S3RE_LOG("ReadSetting(%s, %s): %s", found->name.c_str(), name == nullptr ? "" : name,
                 value == nullptr ? "none" : "found");
    }
    return value == nullptr ? kNotFound : GiveData(*value, type, static_cast<std::uint8_t*>(data), size);
}

std::int32_t WriteSetting(RegistryKeyHandle key, const char* name, std::uint32_t, std::uint32_t type, const void* data,
                          std::uint32_t size) {
    const auto* const bytes = static_cast<const std::uint8_t*>(data);
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return kInvalidHandle;
    }
    const std::string text = name == nullptr ? "" : name;
    Value* value = found->FindValue(text);
    if (value == nullptr) {
        value = &found->values.emplace_back();
        value->name = text;
    }
    value->type = type;
    value->data.assign(bytes, bytes + size);
    found->Count(*value);
    g_changed = true;
    return kDone;
}

}  // namespace s3re
