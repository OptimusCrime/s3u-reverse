#pragma once

// The registry: its roots, its rights and the functions on its keys.

#include "system/handles.h"

#include <cstdint>

namespace s3re {

// A root key: a fixed number in place of a handle.
__forceinline RegistryKeyHandle RegistryRoot(std::uint32_t number) {
    return reinterpret_cast<RegistryKeyHandle>(static_cast<std::intptr_t>(static_cast<int>(number)));
}
__forceinline RegistryKeyHandle ClassesRootKey() { return RegistryRoot(0x80000000); }
__forceinline RegistryKeyHandle LocalMachineKey() { return RegistryRoot(0x80000002); }

constexpr std::uint32_t kRegistryAllAccess = 0xf003f;  // raw-ok: rights, not an offset

// Functions (Windows' own names: system/registry.cpp).

// Opens a key; 0: done.
int OpenSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t options, std::uint32_t sam,
                    RegistryKeyHandle* result);
// Opens it, or makes it.
int MakeSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t reserved, const char* keyClass,
                    std::uint32_t options, std::uint32_t sam, const void* security, RegistryKeyHandle* result,
                    std::uint32_t* disposition);
// Gives it back.
int CloseSettingsKey(RegistryKeyHandle key);
// Deletes it.
int RemoveSettingsKey(RegistryKeyHandle key, const char* subKey);
// The name of the key number `index` in it.
int NameOfSubkey(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                 std::uint32_t* reserved, char* keyClass, std::uint32_t* classLength, void* lastWrite);
// The value number `index` in it.
int SettingByNumber(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                    std::uint32_t* reserved, std::uint32_t* type, void* data, std::uint32_t* dataSize);
// How many keys and values it has, and the longest of them.
int DescribeSettingsKey(RegistryKeyHandle key, char* keyClass, std::uint32_t* classLength, std::uint32_t* reserved,
                        std::uint32_t* subKeys, std::uint32_t* maxSubKeyLength, std::uint32_t* maxClassLength,
                        std::uint32_t* values, std::uint32_t* maxValueNameLength, std::uint32_t* maxValueLength,
                        std::uint32_t* securityDescriptorSize, void* lastWrite);
// Reads a value.
int ReadSetting(RegistryKeyHandle key, const char* name, std::uint32_t* reserved, std::uint32_t* type, void* data,
                std::uint32_t* dataSize);
// Writes it.
int WriteSetting(RegistryKeyHandle key, const char* name, std::uint32_t reserved, std::uint32_t type, const void* data,
                 std::uint32_t size);

}  // namespace s3re
