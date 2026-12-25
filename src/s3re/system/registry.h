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

}  // namespace s3re
