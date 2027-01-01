// The in-game draw thread: takes the draw data the logic thread prepares and draws it with its CDrawer.

#include "game/framework/wait_times.h"
#include "game/graphics/draw_thread_layout.h"
#include "game/graphics/draw_data_slot.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/threads.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>
#include <utility>
#include <memory>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kDrawDataWaitKind = 3;  // App::WaitTime's kind for the draw data
constexpr std::uint32_t kNoDrawerSleep = 60;    // ms per step without a drawer

void LogNoDrawData() { DebugLog(texts::kDrawNoData, g_unk7dfd28.get(), g_pathPhase.get()); }

}  // namespace

S3RE_METHOD(0x0042c2d0, gfx::CDrawThread::CDrawThread);
S3RE_METHOD(0x0042c350, gfx::CDrawThread::Setup);
S3RE_METHOD(0x0042c670, gfx::CDrawThread::OnExit);
S3RE_METHOD(0x0042c710, gfx::CDrawThread::Draw);
S3RE_METHOD(0x0042c780, gfx::CDrawThread::FetchDrawData);

// Constructor of the in-game draw thread.
gfx::CDrawThread::CDrawThread()
    : drawer_arg(nullptr),
      shared_slot(nullptr),
      producer(nullptr),
      frame_done(nullptr),
      no_drawer(0),
      initialized(0),
      lobby(0) {
    wait_inactive = 1;
}

// Hands the draw thread the objects it shares with the logic thread (the draw-data slot and the two events) and its
// options.
std::uint32_t gfx::CDrawThread::Setup(DrawDataSlot* slot, s3re::game::framework::CEvent* producer,
                                      s3re::game::framework::CEvent* frameDone,
                                      s3re::game::framework::CDirectDraw* drawerArg, std::uint32_t noDrawer,
                                      std::uint32_t startWParam, std::uint32_t lobby) {
    shared_slot = slot;
    this->producer = producer;
    frame_done = frameDone;
    drawer_arg = drawerArg;
    no_drawer = static_cast<std::uint8_t>(noDrawer);
    start_wparam = startWParam;
    this->lobby = static_cast<std::uint8_t>(lobby);
    return this->lobby;
}

// The draw thread's shutdown: frees its draw data, then the framework part's shutdown (the drawer).
void gfx::CDrawThread::OnExit() {
    draw_data.reset();
    framework::CGameDrawThread::OnExit();
}

// 0x42c6a0
framework::CGameDrawer* gfx::CDrawThread::CreateDrawer() {
    drawer = std::make_unique<CDrawer>(this, drawer_arg, lobby);
    return drawer.get();
}

// One frame of the draw thread: takes the newest draw data and draws it (or, without a drawer, only takes it).
std::uint32_t gfx::CDrawThread::Draw(std::uint32_t fullRedraw) {
    if (initialized == 0) {
        OnStart();
    }
    if (no_drawer != 0) {
        FetchDrawData();
        SignalFrameDone();
        PauseThread(kNoDrawerSleep);
        return 0;
    }
    FetchDrawData();
    if (draw_data != nullptr) {
        return static_cast<CDrawer*>(drawer.get())->DrawFrame(draw_data.get(), fullRedraw);
    }
    LogNoDrawData();
    return 0;
}

// Waits (with a timeout) for the logic thread's next draw data and takes it, leaving the old one in the shared slot for
// refilling.
void gfx::CDrawThread::FetchDrawData() {
    try {
        producer->Wait(App_WaitTime(kDrawDataWaitKind), 1);
        draw_data = shared_slot->Exchange(std::move(draw_data));
    } catch (framework::CTimeout* timeout) {
        LogNoDrawData();
        const std::unique_ptr<framework::CTimeout> owned(timeout);
    }
}

}  // namespace s3re::game
