#pragma once

// DirectX::CGameApp and CGameAppDraw, as their own members use them.

#include <cstddef>
#include <cstdint>

#include "game/framework/framework_layout.h"

namespace s3re::game::framework {

#pragma pack(push, 1)

// DirectX::CGameApp / CGameAppDraw as these members use them.
struct GameAppView {
    void* const* vtable;   // +0x00 the primary vtable
    std::uint8_t unk04[0x1c - 0x04];
    std::uint8_t active;   // +0x1c DirectX::CApplication's active flag
    std::uint8_t unk1d[3];
    std::uint32_t bagVtable;  // +0x20 CWin32WaitableBag<CGameThread>
    PtrSList threads;      // +0x24 its WCPtrSList<CGameThread>
    CWindowBase* mainWindow;  // +0x3c (CGameAppDraw) the main window
    std::uint8_t ownsWindow;  // +0x40 (CGameAppDraw) the application made the window (Shutdown destroys it)

    GameAppDrawVirtuals& Virtual() { return *reinterpret_cast<GameAppDrawVirtuals*>(this); }
};

#pragma pack(pop)

}  // namespace s3re::game::framework
