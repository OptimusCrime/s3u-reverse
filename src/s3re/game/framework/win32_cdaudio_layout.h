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

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    void* Construct();
    std::uint32_t Destroy();
    std::uint32_t DoPlay(std::uint32_t from, std::uint32_t to);
    std::uint32_t DoStop();
    std::uint32_t GetTrackCount();
    std::uint32_t Init(void* instance, void* notifyWindow);
    std::uint32_t Open();
    std::uint32_t Play(std::uint32_t from, std::uint32_t to);
    std::uint32_t SetTimeFormatTMSF();
    std::uint32_t Stop();
    // </generated methods>
};

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/cd_audio_methods.h"
