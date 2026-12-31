// The registry: the user's settings, as keys with values.
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/registry.h"

#include "game/globals.h"

namespace s3re {

std::int32_t OpenSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t options, std::uint32_t sam,
                             RegistryKeyHandle* result) {
    return game::g_importRegOpenKeyExA.get()(key, subKey, options, sam, result);
}
std::int32_t MakeSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t reserved, const char* keyClass,
                             std::uint32_t options, std::uint32_t sam, const void* security, RegistryKeyHandle* result,
                             std::uint32_t* disposition) {
    return game::g_importRegCreateKeyExA.get()(key, subKey, reserved, keyClass, options, sam, security, result,
                                               disposition);
}
std::int32_t CloseSettingsKey(RegistryKeyHandle key) { return game::g_importRegCloseKey.get()(key); }
std::int32_t RemoveSettingsKey(RegistryKeyHandle key, const char* subKey) {
    return game::g_importRegDeleteKeyA.get()(key, subKey);
}
std::int32_t NameOfSubkey(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                          std::uint32_t* reserved, char* keyClass, std::uint32_t* classLength, void* lastWrite) {
    return game::g_importRegEnumKeyExA.get()(key, index, name, nameLength, reserved, keyClass, classLength, lastWrite);
}
std::int32_t SettingByNumber(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                             std::uint32_t* reserved, std::uint32_t* type, void* data, std::uint32_t* dataSize) {
    return game::g_importRegEnumValueA.get()(key, index, name, nameLength, reserved, type, data, dataSize);
}
std::int32_t DescribeSettingsKey(RegistryKeyHandle key, char* keyClass, std::uint32_t* classLength,
                                 std::uint32_t* reserved, std::uint32_t* subKeys, std::uint32_t* maxSubKeyLength,
                                 std::uint32_t* maxClassLength, std::uint32_t* values,
                                 std::uint32_t* maxValueNameLength, std::uint32_t* maxValueLength,
                                 std::uint32_t* securityDescriptorSize, void* lastWrite) {
    return game::g_importRegQueryInfoKeyA.get()(key, keyClass, classLength, reserved, subKeys, maxSubKeyLength,
                                                maxClassLength, values, maxValueNameLength, maxValueLength,
                                                securityDescriptorSize, lastWrite);
}
std::int32_t ReadSetting(RegistryKeyHandle key, const char* name, std::uint32_t* reserved, std::uint32_t* type,
                         void* data, std::uint32_t* dataSize) {
    return game::g_importRegQueryValueExA.get()(key, name, reserved, type, data, dataSize);
}
std::int32_t WriteSetting(RegistryKeyHandle key, const char* name, std::uint32_t reserved, std::uint32_t type,
                          const void* data, std::uint32_t size) {
    return game::g_importRegSetValueExA.get()(key, name, reserved, type, data, size);
}

}  // namespace s3re
