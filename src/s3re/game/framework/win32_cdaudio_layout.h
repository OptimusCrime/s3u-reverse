#pragma once

// The CD music player (Win32::CCDAudio).

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

struct CCDAudio {
    CCDAudio();  // 0x6154c0
    CCDAudio(const CCDAudio&) = delete;
    CCDAudio& operator=(const CCDAudio&) = delete;
    virtual ~CCDAudio() noexcept(false);  // 0x615500

    void* instance;          // HINSTANCE (Init)
    std::uint32_t device;    // MCI device id (0: closed)
    void* window;            // the hidden callback window
    void* notifyWindow;      // MM_MCINOTIFY is forwarded there (Init)
    std::uint32_t notified;  // the last MM_MCINOTIFY wParam

    void Close();
    void CloseDevice();
    void CreateCallbackWindow();
    void DoPlay(std::uint32_t from, std::uint32_t to);
    void DoStop();
    std::uint32_t GetTrackCount();
    void Init(void* instance, void* notifyWindow);
    void Open();
    std::uint32_t Play(std::uint32_t from, std::uint32_t to);
    void SetTimeFormatTMSF();
    void Stop();
};

}  // namespace s3re::game::framework
