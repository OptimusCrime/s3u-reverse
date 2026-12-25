// The registry as a 32-bit program sees it, for the 64-bit build.
//
// The game keeps its settings below HKLM\SOFTWARE\BlueByte. Windows does two
// things there for S3.EXE and for our 32-bit builds that it does not do for a
// 64-bit program:
//   - HKLM\SOFTWARE is SOFTWARE\WOW6432Node (asked for with KEY_WOW64_32KEY);
//   - without administrator rights, writes to HKLM\SOFTWARE go to a copy per
//     user, HKCU\Software\Classes\VirtualStore\MACHINE\SOFTWARE\WOW6432Node,
//     and reads see that copy first, then the machine's key ("registry
//     virtualization").
// The functions below do the same, so the 64-bit game finds and saves its
// settings where the 32-bit ones do. The same for HKEY_CLASSES_ROOT, whose
// machine part is HKLM\SOFTWARE\Classes: the game opens the key of its
// serial's seed there with all rights, and a refusal makes it store the serial
// anew (GameConfig::ReadSerial, WriteSerial). A user who may write to the machine's key
// writes to it, as in the 32-bit programs.

#include "host/registry_view.h"
#include "common/word_size.h"

#if S3RE_64BIT()

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "game/globals.h"
#include "log.h"
#include "system/handles.h"

namespace s3re::host {

namespace {

constexpr char kSoftware[] = "SOFTWARE";
constexpr char kUserCopy[] = "Software\\Classes\\VirtualStore\\MACHINE\\SOFTWARE\\WOW6432Node";
constexpr char kClasses[] = "\\Classes\\";
constexpr DWORD kMaxName = 16384;  // the longest value name (keys: 255)

// An open key below HKLM\SOFTWARE (or HKEY_CLASSES_ROOT).
struct MachineKey {
    std::string path;           // below SOFTWARE, with a leading backslash ("" for SOFTWARE itself)
    bool inMachine = false;     // the handle is the machine's key (else the user's copy)
    bool writesToUser = false;  // opened for writing, which the machine's key refused
};

std::mutex g_lock;
std::map<HKEY, MachineKey> g_keys;

std::string UserPath(const std::string& path) { return kUserCopy + path; }

bool Find(HKEY key, MachineKey* found) {
    const std::lock_guard<std::mutex> guard(g_lock);
    const auto it = g_keys.find(key);
    if (it == g_keys.end()) return false;
    *found = it->second;
    return true;
}

// Whether `subKey` of `parent` is below HKLM\SOFTWARE (or
// HKEY_CLASSES_ROOT), and its path there.
bool MachinePath(HKEY parent, const char* subKey, std::string* path) {
    const std::string name = subKey != nullptr ? subKey : "";
    if (parent == HKEY_LOCAL_MACHINE) {
        constexpr std::size_t length = sizeof(kSoftware) - 1;
        if (_strnicmp(name.c_str(), kSoftware, length) != 0 || (name.size() > length && name[length] != '\\')) {
            return false;
        }
        *path = name.substr(length);
        return true;
    }
    if (parent == HKEY_CLASSES_ROOT) {
        *path = kClasses + name;
        return true;
    }
    MachineKey key;
    if (!Find(parent, &key)) return false;
    *path = name.empty() ? key.path : key.path + "\\" + name;
    return true;
}

// The user's copy of a key, or nullptr.
HKEY OpenUserCopy(const std::string& path, REGSAM sam) {
    HKEY key = nullptr;
    return RegOpenKeyExA(HKEY_CURRENT_USER, UserPath(path).c_str(), 0, sam, &key) == ERROR_SUCCESS ? key : nullptr;
}

bool AsksToWrite(std::uint32_t sam) {
    return (sam & (KEY_SET_VALUE | KEY_CREATE_SUB_KEY | DELETE | WRITE_DAC | WRITE_OWNER | GENERIC_WRITE |
                   GENERIC_ALL | MAXIMUM_ALLOWED)) != 0;
}

void Remember(HKEY key, MachineKey entry) {
    const std::lock_guard<std::mutex> guard(g_lock);
    g_keys[key] = std::move(entry);
}

std::int32_t __stdcall OpenKey(HKEY parent, const char* subKey, std::uint32_t options, std::uint32_t sam,
                               HKEY* result) {
    std::string path;
    const LONG status = RegOpenKeyExA(parent, subKey, options, sam | KEY_WOW64_32KEY, result);
    if (!MachinePath(parent, subKey, &path)) return status;
    if (status == ERROR_SUCCESS) {
        Remember(*result, {path, true, false});
        return status;
    }
    if (status == ERROR_ACCESS_DENIED && AsksToWrite(sam) &&
        RegOpenKeyExA(parent, subKey, options, KEY_READ | KEY_WOW64_32KEY, result) == ERROR_SUCCESS) {
        Remember(*result, {path, true, true});
        return ERROR_SUCCESS;
    }
    if (HKEY const copy = OpenUserCopy(path, AsksToWrite(sam) ? KEY_READ | KEY_WRITE : KEY_READ)) {
        *result = copy;
        Remember(copy, {path, false, false});
        return ERROR_SUCCESS;
    }
    return status;
}

std::int32_t __stdcall CreateKey(HKEY parent, const char* subKey, std::uint32_t reserved, const char* keyClass,
                                 std::uint32_t options, std::uint32_t sam, const void* security, HKEY* result,
                                 std::uint32_t* disposition) {
    std::string path;
    DWORD made = 0;
    auto* const attributes = static_cast<SECURITY_ATTRIBUTES*>(const_cast<void*>(security));
    if (!MachinePath(parent, subKey, &path)) {
        const LONG status = RegCreateKeyExA(parent, subKey, reserved, const_cast<char*>(keyClass), options,
                                            sam | KEY_WOW64_32KEY, attributes, result, &made);
        if (disposition != nullptr && status == ERROR_SUCCESS) *disposition = made;
        return status;
    }
    // An existing key is opened (the machine's, or the user's copy).
    LONG status = OpenKey(parent, subKey, 0, sam, result);
    made = REG_OPENED_EXISTING_KEY;
    if (status != ERROR_SUCCESS) {
        status = RegCreateKeyExA(parent, subKey, reserved, const_cast<char*>(keyClass), options,
                                 sam | KEY_WOW64_32KEY, attributes, result, &made);
        if (status == ERROR_SUCCESS) {
            Remember(*result, {path, true, false});
        } else if (status == ERROR_ACCESS_DENIED) {
            status = RegCreateKeyExA(HKEY_CURRENT_USER, UserPath(path).c_str(), 0, nullptr, 0, KEY_READ | KEY_WRITE,
                                     nullptr, result, &made);
            if (status == ERROR_SUCCESS) Remember(*result, {path, false, false});
        }
    }
    if (disposition != nullptr && status == ERROR_SUCCESS) *disposition = made;
    return status;
}

std::int32_t __stdcall CloseKey(HKEY key) {
    {
        const std::lock_guard<std::mutex> guard(g_lock);
        g_keys.erase(key);
    }
    return RegCloseKey(key);
}

std::int32_t __stdcall DeleteKey(HKEY key, const char* subKey) {
    std::string path;
    if (!MachinePath(key, subKey, &path)) return RegDeleteKeyExA(key, subKey, KEY_WOW64_32KEY, 0);
    if (HKEY const copy = OpenUserCopy(path, KEY_READ)) {
        RegCloseKey(copy);
        return RegDeleteKeyExA(HKEY_CURRENT_USER, UserPath(path).c_str(), 0, 0);
    }
    return RegDeleteKeyExA(key, subKey, KEY_WOW64_32KEY, 0);
}

std::int32_t __stdcall SetValue(HKEY key, const char* name, std::uint32_t reserved, std::uint32_t type,
                                const void* data, std::uint32_t size) {
    MachineKey entry;
    const auto* const bytes = static_cast<const BYTE*>(data);
    if (!Find(key, &entry) || !entry.writesToUser) return RegSetValueExA(key, name, reserved, type, bytes, size);
    HKEY copy = nullptr;
    LONG status = RegCreateKeyExA(HKEY_CURRENT_USER, UserPath(entry.path).c_str(), 0, nullptr, 0, KEY_SET_VALUE,
                                  nullptr, &copy, nullptr);
    if (status != ERROR_SUCCESS) return status;
    status = RegSetValueExA(copy, name, reserved, type, bytes, size);
    RegCloseKey(copy);
    return status;
}

std::int32_t __stdcall QueryValue(HKEY key, const char* name, std::uint32_t* /*reserved*/, std::uint32_t* type,
                                  void* data, std::uint32_t* size) {
    MachineKey entry;
    const std::uint32_t room = size != nullptr ? *size : 0;
    if (Find(key, &entry) && entry.inMachine) {
        if (HKEY const copy = OpenUserCopy(entry.path, KEY_QUERY_VALUE)) {
            const LONG status = RegQueryValueExA(copy, name, nullptr, reinterpret_cast<DWORD*>(type),
                                                 static_cast<BYTE*>(data), reinterpret_cast<DWORD*>(size));
            RegCloseKey(copy);
            if (status != ERROR_FILE_NOT_FOUND) return status;
            if (size != nullptr) *size = room;
        }
    }
    return RegQueryValueExA(key, name, nullptr, reinterpret_cast<DWORD*>(type), static_cast<BYTE*>(data),
                            reinterpret_cast<DWORD*>(size));
}

// The names of a key's sub keys or values: the machine's, then those only the
// user's copy has.
std::vector<std::string> Names(HKEY key, const MachineKey& entry, bool values) {
    std::vector<std::string> names;
    const auto add = [&](HKEY from) {
        std::string name(kMaxName, '\0');
        for (DWORD k = 0;; ++k) {
            DWORD length = kMaxName;
            const LONG status = values ? RegEnumValueA(from, k, name.data(), &length, nullptr, nullptr, nullptr, nullptr)
                                       : RegEnumKeyExA(from, k, name.data(), &length, nullptr, nullptr, nullptr, nullptr);
            if (status != ERROR_SUCCESS) return;
            const bool known = std::any_of(names.begin(), names.end(), [&](const std::string& other) {
                return _stricmp(other.c_str(), name.c_str()) == 0;
            });
            if (!known) names.emplace_back(name.c_str());
        }
    };
    add(key);
    if (HKEY const copy = OpenUserCopy(entry.path, KEY_READ)) {
        add(copy);
        RegCloseKey(copy);
    }
    return names;
}

std::int32_t CopyName(const std::string& from, char* name, std::uint32_t* length) {
    if (*length <= from.size()) return ERROR_MORE_DATA;
    std::copy_n(from.c_str(), from.size() + 1, name);
    *length = static_cast<std::uint32_t>(from.size());
    return ERROR_SUCCESS;
}

std::int32_t __stdcall EnumKey(HKEY key, std::uint32_t index, char* name, std::uint32_t* length,
                               std::uint32_t* /*reserved*/, char* keyClass, std::uint32_t* classLength,
                               void* lastWrite) {
    MachineKey entry;
    if (!Find(key, &entry) || !entry.inMachine) {
        return RegEnumKeyExA(key, index, name, reinterpret_cast<DWORD*>(length), nullptr, keyClass,
                             reinterpret_cast<DWORD*>(classLength), static_cast<FILETIME*>(lastWrite));
    }
    const std::vector<std::string> names = Names(key, entry, false);
    return index < names.size() ? CopyName(names[index], name, length) : ERROR_NO_MORE_ITEMS;
}

std::int32_t __stdcall EnumValue(HKEY key, std::uint32_t index, char* name, std::uint32_t* length,
                                 std::uint32_t* /*reserved*/, std::uint32_t* type, void* data, std::uint32_t* size) {
    MachineKey entry;
    if (!Find(key, &entry) || !entry.inMachine) {
        return RegEnumValueA(key, index, name, reinterpret_cast<DWORD*>(length), nullptr,
                             reinterpret_cast<DWORD*>(type), static_cast<BYTE*>(data),
                             reinterpret_cast<DWORD*>(size));
    }
    const std::vector<std::string> names = Names(key, entry, true);
    if (index >= names.size()) return ERROR_NO_MORE_ITEMS;
    const std::int32_t status = CopyName(names[index], name, length);
    return status != ERROR_SUCCESS ? status : QueryValue(key, names[index].c_str(), nullptr, type, data, size);
}

std::int32_t __stdcall QueryInfo(HKEY key, char* keyClass, std::uint32_t* classLength, std::uint32_t* /*reserved*/,
                                 std::uint32_t* subKeys, std::uint32_t* maxSubKeyLength,
                                 std::uint32_t* maxClassLength, std::uint32_t* values,
                                 std::uint32_t* maxValueNameLength, std::uint32_t* maxValueLength,
                                 std::uint32_t* securityDescriptorSize, void* lastWrite) {
    const auto ask = [&](HKEY from, DWORD* const sizes) {
        return RegQueryInfoKeyA(from, nullptr, nullptr, nullptr, &sizes[0], &sizes[1], &sizes[2], &sizes[3], &sizes[4],
                                &sizes[5], &sizes[6], nullptr);
    };
    DWORD sizes[7] = {};
    LONG status = RegQueryInfoKeyA(key, keyClass, reinterpret_cast<DWORD*>(classLength), nullptr, &sizes[0], &sizes[1],
                                   &sizes[2], &sizes[3], &sizes[4], &sizes[5], &sizes[6],
                                   static_cast<FILETIME*>(lastWrite));
    if (status != ERROR_SUCCESS) return status;
    MachineKey entry;
    if (Find(key, &entry) && entry.inMachine) {
        if (HKEY const copy = OpenUserCopy(entry.path, KEY_READ)) {
            DWORD user[7] = {};
            if (ask(copy, user) == ERROR_SUCCESS) {
                for (int k = 0; k < 7; ++k) sizes[k] = (std::max)(sizes[k], user[k]);
                sizes[0] = static_cast<DWORD>(Names(key, entry, false).size());
                sizes[3] = static_cast<DWORD>(Names(key, entry, true).size());
            }
            RegCloseKey(copy);
        }
    }
    std::uint32_t* const results[7] = {subKeys, maxSubKeyLength, maxClassLength, values,
                                       maxValueNameLength, maxValueLength, securityDescriptorSize};
    for (int k = 0; k < 7; ++k) {
        if (results[k] != nullptr) *results[k] = sizes[k];
    }
    return ERROR_SUCCESS;
}

// The game's name of a parameter's type (system/handles.h), so that a wrong function is still refused.
template <typename T> struct AsTheGame { using type = T; };
template <> struct AsTheGame<HKEY> { using type = RegistryKeyHandle; };
template <> struct AsTheGame<HKEY*> { using type = RegistryKeyHandle*; };

template <typename Slot, typename Result, typename... Parameters>
void Serve(const Slot& slot, Result(__stdcall* function)(Parameters...)) {
    slot = reinterpret_cast<Result(__stdcall*)(typename AsTheGame<Parameters>::type...)>(function);
}

}  // namespace

void InstallRegistryView() {
    Serve(game::g_importRegOpenKeyExA, &OpenKey);
    Serve(game::g_importRegCreateKeyExA, &CreateKey);
    Serve(game::g_importRegCloseKey, &CloseKey);
    Serve(game::g_importRegDeleteKeyA, &DeleteKey);
    Serve(game::g_importRegSetValueExA, &SetValue);
    Serve(game::g_importRegQueryValueExA, &QueryValue);
    Serve(game::g_importRegEnumKeyExA, &EnumKey);
    Serve(game::g_importRegEnumValueA, &EnumValue);
    Serve(game::g_importRegQueryInfoKeyA, &QueryInfo);
    S3RE_LOG("host: the registry as 32-bit programs see it (SOFTWARE\\WOW6432Node and the user's copy)");
}

}  // namespace s3re::host

#else

namespace s3re::host {

void InstallRegistryView() {}

}  // namespace s3re::host

#endif
