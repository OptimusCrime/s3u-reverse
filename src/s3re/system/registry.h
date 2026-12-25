#pragma once

// The registry's roots and rights as g_importRegOpenKeyExA and its relatives
// take them.

#include "system/handles.h"

#include <cstdint>

namespace s3re {

// A root key: a fixed number in place of a handle.
__forceinline RegistryKeyHandle RegistryRoot(std::uint32_t number) {
    return reinterpret_cast<RegistryKeyHandle>(static_cast<std::intptr_t>(static_cast<std::int32_t>(number)));
}
__forceinline RegistryKeyHandle ClassesRootKey() { return RegistryRoot(0x80000000); }
__forceinline RegistryKeyHandle LocalMachineKey() { return RegistryRoot(0x80000002); }

constexpr std::uint32_t kRegistryAllAccess = 0xf003f;  // raw-ok: rights, not an offset

// Functions (Windows' own names: system/registry.cpp).

// Opens a key; 0: done.
std::int32_t OpenSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t options, std::uint32_t sam,
                             RegistryKeyHandle* result);
// Opens it, or makes it.
std::int32_t MakeSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t reserved, const char* keyClass,
                             std::uint32_t options, std::uint32_t sam, const void* security,
                             RegistryKeyHandle* result, std::uint32_t* disposition);
// Gives it back.
std::int32_t CloseSettingsKey(RegistryKeyHandle key);
// Deletes it.
std::int32_t RemoveSettingsKey(RegistryKeyHandle key, const char* subKey);
// The name of the key number `index` in it.
std::int32_t NameOfSubkey(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                          std::uint32_t* reserved, char* keyClass, std::uint32_t* classLength, void* lastWrite);
// The value number `index` in it.
std::int32_t SettingByNumber(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                             std::uint32_t* reserved, std::uint32_t* type, void* data, std::uint32_t* dataSize);
// How many keys and values it has, and the longest of them.
std::int32_t DescribeSettingsKey(RegistryKeyHandle key, char* keyClass, std::uint32_t* classLength,
                                 std::uint32_t* reserved, std::uint32_t* subKeys, std::uint32_t* maxSubKeyLength,
                                 std::uint32_t* maxClassLength, std::uint32_t* values,
                                 std::uint32_t* maxValueNameLength, std::uint32_t* maxValueLength,
                                 std::uint32_t* securityDescriptorSize, void* lastWrite);
// Reads a value.
std::int32_t ReadSetting(RegistryKeyHandle key, const char* name, std::uint32_t* reserved, std::uint32_t* type,
                         void* data, std::uint32_t* dataSize);
// Writes it.
std::int32_t WriteSetting(RegistryKeyHandle key, const char* name, std::uint32_t reserved, std::uint32_t type,
                          const void* data, std::uint32_t size);

}  // namespace s3re
