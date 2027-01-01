#pragma once

#include <cstdint>

namespace s3re::game::framework {

// What every DirectX interface begins with (IUnknown).
struct IUnknownVirtuals {
    virtual std::int32_t QueryInterface(const void* id, void** object) = 0;
    virtual std::uint32_t AddRef() = 0;
    virtual std::uint32_t Release() = 0;
};

}  // namespace s3re::game::framework
