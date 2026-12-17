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
    std::uint8_t unk04[4];
    std::uint32_t value08;  // +0x08 (CConsoleThread) EnterState passes it to CCDAudio::Init (with the window's HWND)
    std::uint8_t unk00c[0x14 - 0xc];
    const char* command_line;  // +0x14 (CConsoleThread) the program's command line (ParseCommandLine)
    std::uint8_t unk18[0x1c - 0x18];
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
