// The mouse pointer (system/windowing.h): its pictures from S3.EXE's resources, whether
// it is shown, and where it is.

#include "system/windowing.h"

#include "host/our_data.h"
#include "log.h"
#include "system/objects.h"
#include "system/texts.h"
#include "platform/platform.h"
#include "system/program.h"
#include "window_events.h"
#include "window_state.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <utility>

namespace s3re::portable::windows {
namespace {

struct Pointer {
    bool arrow = true;
    platform::PointerPicture picture;
};

// SetPointerPicture's shape and CountPointerShown's count; brought to the platform by the
// window's thread.
std::atomic<const Pointer*> g_pointer{nullptr};
std::atomic<int> g_pointerCount{0};
std::atomic<bool> g_pointerChanged{false};

// ---------------------------------------------------------------------------
// The resources of S3.EXE
// ---------------------------------------------------------------------------

template <typename T>
T At(const std::uint8_t* bytes, std::size_t offset) {
    T value;
    std::memcpy(&value, bytes + offset, sizeof(T));
    return value;
}

// A cursor: the size and the hot spot, then a bitmap of two colours (or 16, 256) twice as
// high as the cursor, its lower half the mask, both from the bottom up.
bool ReadPointer(const std::uint8_t* data, platform::PointerPicture* picture) {
    picture->hotX = At<std::uint16_t>(data, 0);
    picture->hotY = At<std::uint16_t>(data, 2);
    const std::uint8_t* const header = data + 4;
    const int width = At<std::int32_t>(header, 4);
    const int height = At<std::int32_t>(header, 8) / 2;
    const int bits = At<std::uint16_t>(header, 14);
    if (At<std::uint32_t>(header, 0) != 40 || (bits != 1 && bits != 4 && bits != 8) || width <= 0 || height <= 0) {
        return false;
    }
    std::uint32_t colours = At<std::uint32_t>(header, 32);
    if (colours == 0) {
        colours = 1u << bits;
    }
    const std::uint8_t* const palette = header + 40;
    const std::uint8_t* const shape = palette + colours * 4;
    const std::size_t shapePitch = static_cast<std::size_t>((width * bits + 31) / 32 * 4);
    const std::uint8_t* const mask = shape + shapePitch * static_cast<std::size_t>(height);
    const std::size_t maskPitch = static_cast<std::size_t>((width + 31) / 32 * 4);
    picture->width = width;
    picture->height = height;
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const std::uint8_t byte =
                shape[static_cast<std::size_t>(y) * shapePitch + static_cast<std::size_t>(x * bits / 8)];
            const int index = byte >> (8 - bits - x * bits % 8) & ((1 << bits) - 1);
            const bool clear =
                (mask[static_cast<std::size_t>(y) * maskPitch + static_cast<std::size_t>(x / 8)] >> (7 - x % 8) & 1) !=
                0;
            const std::uint32_t colour = At<std::uint32_t>(palette, static_cast<std::size_t>(index) * 4) & 0xffffff;
            // (Mask and colour both set: "invert what is there"; shown black.)
            picture->pixels.push_back(!clear ? 0xff000000 | colour : colour != 0 ? 0xff000000 : 0);
        }
    }
    return true;
}

// A resource: its bytes, or null.
const std::uint8_t* ResourceOf(unsigned type, unsigned name, std::size_t* bytes) {
    const auto* const image = reinterpret_cast<const std::uint8_t*>(host::ImageBase());
    const std::size_t header = At<std::uint32_t>(image, 0x3c);
    constexpr std::size_t kResourceDirectory = 24 + 96 + 2 * 8;  // after the signature and the file header
    const std::uint8_t* const root = image + At<std::uint32_t>(image, header + kResourceDirectory);
    // Three levels: the type, the name, the language (the first one).
    std::size_t directory = 0;
    for (int level = 0; level < 3; ++level) {
        const unsigned named = At<std::uint16_t>(root, directory + 12);
        const unsigned numbered = At<std::uint16_t>(root, directory + 14);
        const unsigned wanted = level == 0 ? type : name;
        std::uint32_t next = 0;
        for (unsigned k = level == 2 ? 0 : named; k < named + numbered; ++k) {
            const std::size_t entry = directory + 16 + k * 8;
            if (level == 2 || At<std::uint32_t>(root, entry) == wanted) {
                next = At<std::uint32_t>(root, entry + 4);
                break;
            }
        }
        if (next == 0) {
            return nullptr;
        }
        directory = next & 0x7fffffff;
    }
    *bytes = At<std::uint32_t>(root, directory + 4);
    return image + At<std::uint32_t>(root, directory);
}

}  // namespace

void PointerChanged() { g_pointerChanged = true; }

void ShowPointer() {
    if (g_pointerChanged.exchange(false)) {
        const Pointer* const pointer = g_pointer;
        platform::SetPointer(pointer != nullptr && g_pointerCount >= 0,
                             pointer == nullptr || pointer->arrow ? nullptr : &pointer->picture);
    }
}

}  // namespace s3re::portable::windows

namespace s3re {

using namespace portable;
using namespace portable::windows;

std::int32_t PointerPlace(void* point) {
    *static_cast<PixelPoint*>(point) = {g_mouseX, g_mouseY};
    return 1;
}

std::int32_t KeepPointerInside(const void* rect) {
    OnWindowThread([&] { platform::HoldPointer(rect != nullptr); });
    return 1;
}

void* SetPointerPicture(void* cursor) {
    const Pointer* const before = g_pointer.exchange(static_cast<const Pointer*>(cursor));
    PointerChanged();
    return const_cast<Pointer*>(before);
}

std::int32_t CountPointerShown(std::int32_t show) {
    PointerChanged();
    return g_pointerCount += show != 0 ? 1 : -1;
}

void* LoadPointerPicture(void* instance, const char* name) {
    static Pointer arrow;
    static auto* const loaded = new std::map<unsigned, std::unique_ptr<Pointer>>;  // (under Lock)
    if (instance == nullptr) {
        return &arrow;
    }
    const auto id = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(name));
    const std::lock_guard lock(Lock());
    std::unique_ptr<Pointer>& pointer = (*loaded)[id];
    if (pointer == nullptr) {
        constexpr unsigned kPointer = 1;  // kinds of resources
        constexpr unsigned kPointerGroup = 12;
        constexpr std::uint32_t kNoSuchResource = 1814;  // LastSystemError
        std::size_t bytes = 0;
        const std::uint8_t* const group = ResourceOf(kPointerGroup, id, &bytes);
        const std::uint8_t* const data =
            group == nullptr ? nullptr : ResourceOf(kPointer, At<std::uint16_t>(group, 6 + 12), &bytes);
        auto made = std::make_unique<Pointer>();
        made->arrow = false;
        if (data == nullptr || !ReadPointer(data, &made->picture)) {
            S3RE_LOG("window: no cursor %u", id);
            SetLastSystemError(kNoSuchResource);
            return nullptr;
        }
        pointer = std::move(made);
    }
    return pointer.get();
}

void* LoadIconPicture(void*, std::uintptr_t) {
    static char icon = 0;  // (the window has the system's)
    return &icon;
}

}  // namespace s3re
