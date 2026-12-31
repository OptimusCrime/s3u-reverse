#pragma once
// The credits code's timer (cmy::impuls::Timer; ui/credits_debug.cpp).

#include <cstddef>
#include <cstdint>

namespace s3re::game::credits {
struct Taktbar;
}

namespace s3re::game::cmy {

// cmy::impuls::Timer (our name; embedded at +0x18 of the credits' Taktbar).
#pragma pack(push, 1)
struct Timer {
    credits::Taktbar* owner;  // 0x0 its Tick(now) is called on each tick
    std::int32_t interval;    // 0x4
    std::int32_t next;        // 0x8 the next time it fires
    std::uint8_t catch_up;    // 0xc Update fires until next is past now
    std::uint8_t clamp;       // 0xd Update pulls a late next up to now
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(Timer, next) == 8);
static_assert(sizeof(void*) != 4 || offsetof(Timer, clamp) == 0xd);

}  // namespace s3re::game::cmy
