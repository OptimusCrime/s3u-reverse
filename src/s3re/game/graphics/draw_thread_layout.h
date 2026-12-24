#pragma once

// The game's draw thread (class CDrawThread, Dirk\Draw.cpp; the menus have
// their own, menus::CDrawThread): takes the draw data the logic thread
// publishes and draws a frame from it. Constructor 0x42c2d0.

#include "game/class_types.h"
#include "game/framework/thread_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::gfx {

#pragma pack(push, 1)
struct CDrawThread : framework::CGameDrawThread {
    CDrawThread();                                            // 0x42c2d0
    void OnStart() override;                                  // slot 4: 0x42c390
    void OnExit() override;                                   // slot 6: 0x42c670
    framework::CGameDrawer* CreateDrawer() override;          // slot 12: 0x42c6a0
    std::uint32_t Draw(std::uint32_t fullRedraw) override;    // slot 13: 0x42c710

    framework::CDirectDraw* drawer_arg;  // +0x54 a CDirectDraw for the drawer (CDrawer::CDrawer passes it to CGameDrawer)
    DrawDataView** shared_slot;          // +0x58 where the logic thread puts the next draw data
    DrawDataView* draw_data;             // +0x5c the draw data being drawn
    framework::CEvent* producer;         // +0x60 signalled when new draw data is there
    framework::CEvent* frame_done;       // +0x64 set when a frame's draw data was taken
    std::uint8_t no_drawer;              // +0x68 OnStart makes no drawer (CGameThread's OnStart)
    std::uint8_t initialized;            // +0x69
    std::uint8_t unk6a[2];
    std::uint32_t start_wparam;          // +0x6c
    std::uint8_t lobby;                  // +0x70
    std::uint8_t unk71[3];

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::gfx::CDrawThread* Construct();
    void FetchDrawData();
    std::uint32_t Setup(void* slot, s3re::game::framework::CEvent* producer, s3re::game::framework::CEvent* frameDone, s3re::game::framework::CDirectDraw* drawerArg, std::uint32_t noDrawer, std::uint32_t startWParam, std::uint32_t lobby);
    void SignalFrameDone();
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(CDrawThread, drawer_arg) == 0x54);
static_assert(sizeof(void*) != 4 || offsetof(CDrawThread, frame_done) == 0x64);
static_assert(sizeof(void*) != 4 || offsetof(CDrawThread, start_wparam) == 0x6c);
static_assert(sizeof(void*) != 4 || sizeof(CDrawThread) == 0x74);

}  // namespace s3re::game::gfx

#include "game/graphics/draw_thread_methods.h"
