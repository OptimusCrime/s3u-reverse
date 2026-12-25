// The registry of <windows.h> as a tree in memory, kept in a text file
// (docs/portable_plan.md): S3RE_SETTINGS, or s3re_settings.txt next to the
// program. The file looks like Windows' own .reg files:
//
//   [HKEY_LOCAL_MACHINE\SOFTWARE\BlueByte\Siedler3\1.0\General]
//   "Plus"=dword:00000001
//   "Playername"="Settler"
//
// Without one the game finds no settings, as where it was never installed: its
// own defaults, and no add-ons.

#include "objects.h"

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

namespace s3re::portable {
namespace {

struct Value {
    std::string name;
    DWORD type = 0;
    std::vector<BYTE> data;
};

struct Key {
    std::string name;
    std::vector<std::shared_ptr<Key>> keys;
    std::vector<Value> values;
    DWORD longestKey = 0;  // of all keys and values it ever had, as Windows counts
    DWORD longestName = 0;
    DWORD longestValue = 0;

    std::shared_ptr<Key> Find(const std::string& wanted) const {
        const auto it = std::find_if(keys.begin(), keys.end(), [&](const auto& k) { return SameLetters(k->name, wanted); });
        return it == keys.end() ? nullptr : *it;
    }
    void Count(const Value& value) {
        longestName = (std::max)(longestName, static_cast<DWORD>(value.name.size()));
        longestValue = (std::max)(longestValue, static_cast<DWORD>(value.data.size() * (value.type == REG_SZ ? 2 : 1)));
    }  // (texts are kept with 16 bits a letter)
    Value* FindValue(const std::string& wanted) {
        const auto it = std::find_if(values.begin(), values.end(), [&](const Value& v) { return SameLetters(v.name, wanted); });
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

std::shared_ptr<Key> Walk(std::shared_ptr<Key> key, const std::string& text, bool* made);

fs::path SettingsFile() {
    if (const char* const named = std::getenv("S3RE_SETTINGS")) {
        return FileOf(named);
    }
    char program[MAX_PATH * 4] = {};
    GetModuleFileNameA(nullptr, program, sizeof(program));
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
    if (value.type == REG_DWORD && value.data.size() == 4) {
        DWORD number;
        std::memcpy(&number, value.data.data(), 4);
        std::snprintf(text, sizeof(text), "dword:%08x", number);
        return text;
    }
    const auto end = std::find(value.data.begin(), value.data.end(), BYTE{0});
    const bool plain = value.type == REG_SZ && !value.data.empty() && end == value.data.end() - 1 &&
                       std::none_of(value.data.begin(), end, [](BYTE c) { return c < 0x20; });
    if (plain) {
        return Quoted(std::string(value.data.begin(), end));
    }
    std::snprintf(text, sizeof(text), "hex(%x):", value.type);
    std::string out = text;
    for (const BYTE byte : value.data) {
        std::snprintf(text, sizeof(text), "%02x,", byte);
        out += text;
    }
    return out;
}

void ReadValue(const std::string& text, Value* value) {
    if (text.starts_with("dword:")) {
        const auto number = static_cast<DWORD>(std::strtoul(text.c_str() + 6, nullptr, 16));
        value->type = REG_DWORD;
        value->data.resize(4);
        std::memcpy(value->data.data(), &number, 4);
    } else if (text.starts_with("hex(")) {
        char* p = nullptr;
        value->type = static_cast<DWORD>(std::strtoul(text.c_str() + 4, &p, 16));
        for (p += 2; p < text.c_str() + text.size() && *p != '\0'; p += 3) {
            value->data.push_back(static_cast<BYTE>(std::strtoul(std::string(p, 2).c_str(), nullptr, 16)));
        }
    } else if (text.starts_with('"')) {
        std::size_t at = 0;
        const std::string plain = Unquoted(text, &at);
        value->type = REG_SZ;
        value->data.assign(plain.begin(), plain.end());
        value->data.push_back(0);
    }
}

struct Root {
    HKEY handle;
    std::shared_ptr<Key> key;
};

std::vector<Root>& Roots() {
    static std::vector<Root> roots = [] {
        std::vector<Root> made;
        for (const auto& [handle, name] : {std::pair{HKEY_CLASSES_ROOT, "HKEY_CLASSES_ROOT"},
                                           {HKEY_CURRENT_USER, "HKEY_CURRENT_USER"},
                                           {HKEY_LOCAL_MACHINE, "HKEY_LOCAL_MACHINE"}}) {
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

std::shared_ptr<Key> KeyOf(HKEY handle) {
    for (const Root& root : Roots()) {
        if (handle == root.handle) {
            return root.key;
        }
    }
    auto* const open = reinterpret_cast<std::shared_ptr<Key>*>(handle);
    return std::find(g_open.begin(), g_open.end(), open) == g_open.end() ? nullptr : *open;
}

HKEY Open(std::shared_ptr<Key> key) {
    g_open.push_back(new std::shared_ptr<Key>(std::move(key)));
    return reinterpret_cast<HKEY>(g_open.back());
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
                    key->longestKey = (std::max)(key->longestKey, static_cast<DWORD>(name.size()));
                    // (in the alphabet's order, as Windows counts them)
                    const auto before = [](const auto& a, const auto& b) { return Capitals(a->name) < Capitals(b->name); };
                    key->keys.insert(std::upper_bound(key->keys.begin(), key->keys.end(), next, before), next);
                }
            }
            key = next;
        }
        start = end + 1;
    }
    return key;
}

LONG GiveName(const std::string& text, char* name, DWORD* length) {
    if (text.size() >= *length) {
        return ERROR_MORE_DATA;
    }
    std::memcpy(name, text.c_str(), text.size() + 1);
    *length = static_cast<DWORD>(text.size());
    return ERROR_SUCCESS;
}

LONG GiveData(const Value& value, DWORD* type, BYTE* data, DWORD* size) {
    if (type != nullptr) {
        *type = value.type;
    }
    if (size == nullptr) {
        return data == nullptr ? ERROR_SUCCESS : ERROR_INVALID_PARAMETER;
    }
    const DWORD room = *size;
    *size = static_cast<DWORD>(value.data.size());
    if (data == nullptr) {
        return ERROR_SUCCESS;
    }
    if (room < value.data.size()) {
        return ERROR_MORE_DATA;
    }
    std::copy(value.data.begin(), value.data.end(), data);
    return ERROR_SUCCESS;
}

}  // namespace
}  // namespace s3re::portable

using namespace s3re::portable;

LONG RegOpenKeyExA(HKEY key, LPCSTR subKey, DWORD, DWORD, HKEY* result) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = Walk(KeyOf(key), subKey == nullptr ? "" : subKey, nullptr);
    if (found == nullptr) {
        return ERROR_FILE_NOT_FOUND;
    }
    *result = Open(found);
    return ERROR_SUCCESS;
}

LONG RegCreateKeyExA(HKEY key, LPCSTR subKey, DWORD, LPCSTR, DWORD, DWORD, const SECURITY_ATTRIBUTES*, HKEY* result,
                     DWORD* disposition) {
    std::lock_guard lock(g_lock);
    bool made = false;
    const std::shared_ptr<Key> found = Walk(KeyOf(key), subKey == nullptr ? "" : subKey, &made);
    if (found == nullptr) {
        return ERROR_INVALID_HANDLE;
    }
    g_changed = g_changed || made;
    *result = Open(found);
    if (disposition != nullptr) {
        *disposition = made ? REG_CREATED_NEW_KEY : REG_OPENED_EXISTING_KEY;
    }
    return ERROR_SUCCESS;
}

LONG RegCloseKey(HKEY key) {
    std::lock_guard lock(g_lock);
    auto* const open = reinterpret_cast<std::shared_ptr<Key>*>(key);
    const auto it = std::find(g_open.begin(), g_open.end(), open);
    if (it == g_open.end()) {
        return KeyOf(key) != nullptr ? ERROR_SUCCESS : ERROR_INVALID_HANDLE;
    }
    g_open.erase(it);
    delete open;
    if (g_changed) {
        Save();
    }
    return ERROR_SUCCESS;
}

LONG RegDeleteKeyA(HKEY key, LPCSTR subKey) {
    std::lock_guard lock(g_lock);
    const std::string path = subKey;
    const std::size_t slash = path.rfind('\\');
    const std::shared_ptr<Key> parent =
        slash == std::string::npos ? KeyOf(key) : Walk(KeyOf(key), path.substr(0, slash), nullptr);
    const std::shared_ptr<Key> found =
        parent == nullptr ? nullptr : parent->Find(slash == std::string::npos ? path : path.substr(slash + 1));
    if (found == nullptr) {
        return ERROR_FILE_NOT_FOUND;
    }
    if (!found->keys.empty()) {
        return ERROR_ACCESS_DENIED;  // (Windows deletes only keys without sub keys)
    }
    std::erase(parent->keys, found);
    g_changed = true;
    return ERROR_SUCCESS;
}

LONG RegQueryInfoKeyA(HKEY key, LPSTR keyClass, DWORD* classLength, DWORD*, DWORD* subKeys, DWORD* longestSubKey,
                      DWORD* longestClass, DWORD* values, DWORD* longestName, DWORD* longestValue, DWORD* security,
                      FILETIME* written) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return ERROR_INVALID_HANDLE;
    }
    const auto give = [](DWORD* out, DWORD value) {
        if (out != nullptr) {
            *out = value;
        }
    };
    if (keyClass != nullptr) {
        *keyClass = '\0';
    }
    give(classLength, 0);
    give(subKeys, static_cast<DWORD>(found->keys.size()));
    give(longestSubKey, found->longestKey);
    give(longestClass, 0);
    give(values, static_cast<DWORD>(found->values.size()));
    give(longestName, found->longestName);
    give(longestValue, found->longestValue);
    give(security, 0);
    if (written != nullptr) {
        *written = {};
    }
    return ERROR_SUCCESS;
}

LONG RegEnumKeyExA(HKEY key, DWORD index, LPSTR name, DWORD* nameLength, DWORD*, LPSTR, DWORD*, FILETIME*) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return ERROR_INVALID_HANDLE;
    }
    return index >= found->keys.size() ? ERROR_NO_MORE_ITEMS : GiveName(found->keys[index]->name, name, nameLength);
}

LONG RegEnumValueA(HKEY key, DWORD index, LPSTR name, DWORD* nameLength, DWORD*, DWORD* type, BYTE* data, DWORD* size) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return ERROR_INVALID_HANDLE;
    }
    if (index >= found->values.size()) {
        return ERROR_NO_MORE_ITEMS;
    }
    const LONG result = GiveName(found->values[index].name, name, nameLength);
    return result != ERROR_SUCCESS ? result : GiveData(found->values[index], type, data, size);
}

LONG RegQueryValueExA(HKEY key, LPCSTR name, DWORD*, DWORD* type, BYTE* data, DWORD* size) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return ERROR_INVALID_HANDLE;
    }
    const Value* const value = found->FindValue(name == nullptr ? "" : name);
    if (Tracing()) {
        S3RE_LOG("RegQueryValueExA(%s, %s): %s", found->name.c_str(), name == nullptr ? "" : name,
                 value == nullptr ? "none" : "found");
    }
    return value == nullptr ? ERROR_FILE_NOT_FOUND : GiveData(*value, type, data, size);
}

LONG RegSetValueExA(HKEY key, LPCSTR name, DWORD, DWORD type, const BYTE* data, DWORD size) {
    std::lock_guard lock(g_lock);
    const std::shared_ptr<Key> found = KeyOf(key);
    if (found == nullptr) {
        return ERROR_INVALID_HANDLE;
    }
    const std::string text = name == nullptr ? "" : name;
    Value* value = found->FindValue(text);
    if (value == nullptr) {
        value = &found->values.emplace_back();
        value->name = text;
    }
    value->type = type;
    value->data.assign(data, data + size);
    found->Count(*value);
    g_changed = true;
    return ERROR_SUCCESS;
}
