// The program's memory pages as the system describes them.
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/memory.h"

#include "game/globals.h"

namespace s3re {

int ChangeMemoryAccess(void* address, std::uintptr_t size, std::uint32_t protect, std::uint32_t* old) {
    return game::g_importVirtualProtect.get()(address, size, protect, old);
}
std::uint32_t DescribeMemory(const void* address, void* info, std::uintptr_t size) {
    return game::g_importVirtualQuery.get()(address, info, size);
}

}  // namespace s3re
