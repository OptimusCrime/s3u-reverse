#pragma once

// Win32::CCDAudio: the CD music player.

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

struct CCDAudio {
    std::uint32_t vtable;    // +0x00
    void* instance;          // +0x04 HINSTANCE (Init)
    std::uint32_t device;    // +0x08 MCI device id (0: closed)
    void* window;            // +0x0c the hidden callback window
    void* notifyWindow;      // +0x10 MM_MCINOTIFY is forwarded there (Init)
    std::uint32_t notified;  // +0x14 the last MM_MCINOTIFY wParam
};

#pragma pack(pop)

}  // namespace s3re::game::framework
