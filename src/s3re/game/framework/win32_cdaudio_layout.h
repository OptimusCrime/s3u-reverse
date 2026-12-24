#pragma once

// Win32::CCDAudio: the CD music player, a real C++ virtual class
// (docs/virtual_classes_plan.md).

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

struct CCDAudio {
    CCDAudio();                           // 0x6154c0
    CCDAudio(const CCDAudio&) = delete;
    CCDAudio& operator=(const CCDAudio&) = delete;
    virtual ~CCDAudio() noexcept(false);  // slot 0 (0x6154e0); 0x615500
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)            // +0x00
    void* instance;          // +0x04 HINSTANCE (Init)
    std::uint32_t device;    // +0x08 MCI device id (0: closed)
    void* window;            // +0x0c the hidden callback window
    void* notifyWindow;      // +0x10 MM_MCINOTIFY is forwarded there (Init)
    std::uint32_t notified;  // +0x14 the last MM_MCINOTIFY wParam

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    void* Construct();
    void CreateCallbackWindow();
    void Destroy();
    void DoPlay(std::uint32_t from, std::uint32_t to);
    void DoStop();
    std::uint32_t GetTrackCount();
    std::uint32_t Init(void* instance, void* notifyWindow);
    std::uint32_t Open();
    std::uint32_t Play(std::uint32_t from, std::uint32_t to);
    std::uint32_t SetTimeFormatTMSF();
    void Stop();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CCDAudio, instance) == 0x04);
static_assert(sizeof(void*) != 4 || sizeof(CCDAudio) == 0x18);

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/cd_audio_methods.h"
