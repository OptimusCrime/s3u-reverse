// A registry key (Win32\Registry.cpp). The game keeps its settings under HKLM\Software\BlueByte\Siedler3\1.0. Every
// member makes one registry call and throws when it fails.

#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "system/compiler.h"
#include "system/handles.h"
#include "system/registry.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using framework::CRegistryKey;

constexpr std::int32_t kErrorFileNotFound = 2;    // ERROR_FILE_NOT_FOUND
constexpr std::int32_t kErrorNoMoreItems = 259;   // ERROR_NO_MORE_ITEMS
constexpr std::uint32_t kKeyAllAccess = 0xF003F;  // KEY_ALL_ACCESS (an access mask, raw-ok)
constexpr std::uint32_t kRegDword = 4;            // REG_DWORD
constexpr std::uint32_t kRegSz = 1;               // REG_SZ
constexpr std::uint32_t kRegExpandSz = 2;         // REG_EXPAND_SZ
constexpr std::uint32_t kDwordSize = 4;

// Source lines of the checks (Win32\Registry.cpp).
constexpr std::uint32_t kLineCreate = 48;
constexpr std::uint32_t kLineDeleteSubKey = 62;
constexpr std::uint32_t kLineOpen = 74;
constexpr std::uint32_t kLineClose = 85;
constexpr std::uint32_t kLineQueryInfo = 126;
constexpr std::uint32_t kLineEnumKey = 153;
constexpr std::uint32_t kLineEnumValue = 250;
constexpr std::uint32_t kLineQueryValue = 297;
constexpr std::uint32_t kLineSetValue = 367;
constexpr std::uint32_t kLineValueExists = 418;

// The check failed: throws the registry call's result.
void ThrowRegistryError(std::int32_t result, std::uint32_t line) {
    std::string location = texts::kEmpty.c_str();
    Win32_ThrowWin32Error(texts::kErrorCheck.c_str(), texts::kRegistryFile.c_str(), line,
                          static_cast<std::uint32_t>(result), &location);
}

// The check of a call that must succeed.
std::uint32_t Check(std::int32_t result, std::uint32_t line) {
    if (result != 0) {
        ThrowRegistryError(result, line);
    }
    return static_cast<std::uint32_t>(result);
}

// Opens a second handle to `other`'s key into `self` (the copy and the
// assignment).
void Reopen(framework::CRegistryKey* self, const framework::CRegistryKey* other) {
    const RegistryKeyHandle key = other->key;
    if (key != nullptr) {
        self->Open(key, nullptr, kKeyAllAccess);
    }
}

}  // namespace

S3RE_METHOD(0x006164a0, framework::CRegistryKey::Create);

// Creates (or opens) a registry key below `parent`.
std::uint32_t* framework::CRegistryKey::Create(RegistryKeyHandle parent, const char* subKey, const char* keyClass,
                                               std::uint32_t options, std::uint32_t sam, const void* security,
                                               std::uint32_t* disposition) {
    std::uint32_t created = 0;  // (the slot of the `security` argument in the original; a successful call writes it)
    const std::int32_t result = MakeSettingsKey(parent, subKey, 0, keyClass, options, sam, security, &key, &created);
    Check(result, kLineCreate);
    if (disposition != nullptr) {
        *disposition = created;
        return disposition;
    }
    return nullptr;
}

S3RE_METHOD(0x006166e0, framework::CRegistryKey::DeleteSubKey);

// Deletes a sub key of this key.
std::uint32_t framework::CRegistryKey::DeleteSubKey(const char* subKey) {
    const std::int32_t result = RemoveSettingsKey(key, subKey);
    return Check(result, kLineDeleteSubKey);
}

S3RE_METHOD(0x00616900, framework::CRegistryKey::Open);

// Opens an existing registry key below `parent`.
std::uint32_t framework::CRegistryKey::Open(RegistryKeyHandle parent, const char* subKey, std::uint32_t sam) {
    const std::int32_t result = OpenSettingsKey(parent, subKey, 0, sam, &key);
    return Check(result, kLineOpen);
}

S3RE_METHOD(0x00616b20, framework::CRegistryKey::Close);

// Closes the key, if one is open.
std::uint32_t framework::CRegistryKey::Close() {
    CRegistryKey* const key = this;
    if (key->key == nullptr) {
        return 0;
    }
    Check(CloseSettingsKey(key->key), kLineClose);
    key->key = nullptr;
    return 0;
}

S3RE_METHOD(0x00616d50, framework::CRegistryKey::QueryInfo);

// Asks for the key's sizes and counts (sub keys, values, longest names).
std::uint32_t framework::CRegistryKey::QueryInfo(char* keyClass, std::uint32_t* classLength, std::uint32_t* subKeys,
                                                 std::uint32_t* maxSubKeyLength, std::uint32_t* maxClassLength,
                                                 std::uint32_t* values, std::uint32_t* maxValueNameLength,
                                                 std::uint32_t* maxValueLength, std::uint32_t* securityDescriptorSize,
                                                 void* lastWrite) {
    const std::int32_t result =
        DescribeSettingsKey(key, keyClass, classLength, nullptr, subKeys, maxSubKeyLength, maxClassLength, values,
                            maxValueNameLength, maxValueLength, securityDescriptorSize, lastWrite);
    return Check(result, kLineQueryInfo);
}

S3RE_METHOD(0x00616f90, framework::CRegistryKey::EnumKey);

// Reads the name of sub key number `index`; false when there is no such sub key.
std::uint32_t framework::CRegistryKey::EnumKey(std::uint32_t index, char* name, std::uint32_t* nameLength,
                                               char* keyClass, std::uint32_t* classLength, void* lastWrite) {
    std::uint32_t written[2] = {0, 0};  // a FILETIME
    const std::int32_t result = NameOfSubkey(key, index, name, nameLength, nullptr, keyClass, classLength, written);
    std::uint32_t found = 1;
    if (result == kErrorNoMoreItems) {
        found = 0;
    } else {
        Check(result, kLineEnumKey);
    }
    if (lastWrite != nullptr) {
        std::memcpy(lastWrite, written, sizeof(written));
    }
    return static_cast<std::uint8_t>(found);
}

S3RE_METHOD(0x006175c0, framework::CRegistryKey::EnumValue);

// Reads value number `index` (name, type, data); false when there is no such value.
std::uint32_t framework::CRegistryKey::EnumValue(std::uint32_t index, char* name, std::uint32_t* nameLength,
                                                 std::uint32_t* type, void* data, std::uint32_t* dataSize) {
    const std::int32_t result = SettingByNumber(key, index, name, nameLength, nullptr, type, data, dataSize);
    if (result == kErrorNoMoreItems) {
        return static_cast<std::uint32_t>(kErrorNoMoreItems) & 0xFFFFFF00u;
    }
    Check(result, kLineEnumValue);
    return 1;
}

S3RE_METHOD(0x00617810, framework::CRegistryKey::QueryValue);

// Reads a value's type and data.
std::uint32_t framework::CRegistryKey::QueryValue(const char* name, std::uint32_t* type, void* data,
                                                  std::uint32_t* dataSize) {
    const std::int32_t result = ReadSetting(key, name, nullptr, type, data, dataSize);
    return Check(result, kLineQueryValue);
}

S3RE_METHOD(0x00617c80, framework::CRegistryKey::SetValue);

// Writes a value.
std::uint32_t framework::CRegistryKey::SetValue(const char* name, std::uint32_t type, const void* data,
                                                std::uint32_t size) {
    const std::int32_t result = WriteSetting(key, name, 0, type, data, size);
    return Check(result, kLineSetValue);
}

S3RE_METHOD(0x00618030, framework::CRegistryKey::ValueExists);

// Tells whether the key has a value of this name (asked before the game reads one of its settings).
std::uint32_t framework::CRegistryKey::ValueExists(const char* name) {
    const std::int32_t result = ReadSetting(key, name, nullptr, nullptr, nullptr, nullptr);
    if (result == 0) {
        return 1;
    }
    if (result != kErrorFileNotFound) {
        ThrowRegistryError(result, kLineValueExists);
    }
    return 0;
}

S3RE_METHOD(0x006171f0, framework::CRegistryKey::GetSubKeyCount);

// The number of sub keys.
std::uint32_t framework::CRegistryKey::GetSubKeyCount() {
    std::uint32_t count = 0;  // uninitialized in the original; written by a successful query
    QueryInfo(nullptr, nullptr, &count, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    return count;
}

S3RE_METHOD(0x00617320, framework::CRegistryKey::GetValueCount);

// The number of values.
std::uint32_t framework::CRegistryKey::GetValueCount() {
    std::uint32_t count = 0;  // uninitialized in the original; written by a successful query
    QueryInfo(nullptr, nullptr, nullptr, nullptr, nullptr, &count, nullptr, nullptr, nullptr, nullptr);
    return count;
}

S3RE_METHOD(0x00617c40, framework::CRegistryKey::QueryDword);

// Reads a number setting.
std::uint32_t framework::CRegistryKey::QueryDword(const std::string* name) {
    const auto* text = name;
    std::uint32_t size = kDwordSize;
    std::uint32_t type;  // not read
    std::uint32_t value = 0;
    QueryValue(text->c_str(), &type, &value, &size);
    return value;
}

S3RE_METHOD(0x00618000, framework::CRegistryKey::SetDword);

// Writes a number setting.
std::uint32_t framework::CRegistryKey::SetDword(const std::string* name, std::uint32_t value) {
    const auto* text = name;
    return SetValue(text->c_str(), kRegDword, &value, kDwordSize);
}

framework::CRegistryKey::~CRegistryKey() noexcept(false) { Close(); }

framework::CRegistryKey::CRegistryKey(const CRegistryKey& other) : key(nullptr) { Reopen(this, &other); }

S3RE_METHOD(0x00618260, framework::CRegistryKey::operator=);
S3RE_METHOD(0x00616460, framework::CRegistryKey::CRegistryKey);  // the copy
S3RE_METHOD(0x00616490, framework::CRegistryKey::~CRegistryKey);
S3RE_METHOD(0x00617eb0, framework::CRegistryKey::SetString);
S3RE_METHOD(0x00616320, framework::CRegistryValueInfo::~CRegistryValueInfo);

// Assigns a key object (closes its key, opens the other's).
framework::CRegistryKey& framework::CRegistryKey::operator=(const CRegistryKey& other) {
    if (this != &other) {
        Close();
        Reopen(this, &other);
    }
    return *this;
}

S3RE_METHOD(0x00617a40, framework::CRegistryKey::QueryString);

// Reads a text setting.
std::string framework::CRegistryKey::QueryString(const std::string* name) {
    std::uint32_t size = 0;
    std::uint32_t type;  // not read
    QueryValue(name->c_str(), &type, nullptr, &size);
    std::vector<char> text(size + std::size_t{1});
    QueryValue(name->c_str(), nullptr, text.data(), &size);
    return std::string(text.data());
}

// Writes a text setting.
void framework::CRegistryKey::SetString(const std::string* name, const std::string& value, bool expand) {
    SetValue(name->c_str(), expand ? kRegExpandSz : kRegSz, value.c_str(),
             static_cast<std::uint32_t>(value.size() + 1));
}

S3RE_METHOD(0x00617220, framework::CRegistryKey::GetSubKey);

// Opens sub key number `index` (used to walk all sub keys).
framework::CRegistryKey framework::CRegistryKey::GetSubKey(std::uint32_t index) {
    std::uint32_t length = 0;
    QueryInfo(nullptr, nullptr, nullptr, &length, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    length += 1;
    std::vector<char> name(length);
    EnumKey(index, name.data(), &length, nullptr, nullptr, nullptr);
    CRegistryKey subKey;
    subKey.Open(key, name.data(), kKeyAllAccess);
    return subKey;
}

S3RE_METHOD(0x00617350, framework::CRegistryKey::GetValueInfo);

// The name and type of value number `index` (used to walk all values).
framework::CRegistryValueInfo framework::CRegistryKey::GetValueInfo(std::uint32_t index) {
    std::uint32_t longest = 0;
    QueryInfo(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &longest, nullptr, nullptr, nullptr);
    std::uint32_t length = longest + 1;
    std::vector<char> name(length);
    std::uint32_t type = 0;  // uninitialized in the original; written by a successful EnumValue
    EnumValue(index, name.data(), &length, &type, nullptr, nullptr);
    return CRegistryValueInfo(std::string(name.data()), type);
}

framework::CRegistryValueInfo::~CRegistryValueInfo() noexcept(false) = default;

}  // namespace s3re::game
