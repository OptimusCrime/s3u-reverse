// The network thread of the multiplayer menus: its construction, its end and the polling of the session
// (Dirk\MenuNetThread.cpp).

#include "game/framework/critical_section.h"
#include "game/framework/win32_internet_layout.h"
#include "system/clock.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/framework/game_new.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_timer.h"
#include "game/globals.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/framework/running_session.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kTimerPeriodMs = 500;
constexpr std::uint32_t kStateJoin = 4;  // CMenuSharedData +8 (requested state)
constexpr std::uint32_t kStateCreate = 5;
constexpr std::int32_t kPollIntervalMs = 2500;

using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);
using Member3 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);
std::uint32_t Now() { return Milliseconds(); }

}  // namespace

// Constructs the menu's network thread; the flag probably makes it start by refreshing the connection list.
menus::CNetThread::CNetThread(net::NetSession* session_, MenuSharedData* shared_) {
    session = session_;
    shared = shared_;
    local_player = nullptr;
    this->timer = nullptr;
    poll_countdown = -1;
    Now();
    poll_time = Now();
    framework::CTimer* const timer = new framework::CTimer(0);
    this->timer = timer;
}

menus::CNetThread::~CNetThread() noexcept(false) { delete timer; }

void menus::CNetThread::OnStart() {
    framework::CGameThread::OnStart();
    Win32_CTimer_Create(timer, nullptr, 0, nullptr);
    Win32_CTimer_StartPeriodic(timer, kTimerPeriodMs);
    {
        const GameLock locked(shared->GetLock());
        waits.Append(shared->net_to_event);
        waits.Append(timer);
    }
    DebugLog(texts::kMenuNetThreadInitDone);
}

// While a game is being joined or created, keeps the session polled (at once while the countdown lasts, then every 2.5
// seconds).
void menus::CNetThread::PollSession() {
    shared->Lock();
    const std::int32_t state = shared->net_state;
    shared->Unlock();
    if (state != kStateJoin && state != kStateCreate) {
        return;
    }
    if (poll_countdown <= 0 && static_cast<std::int32_t>(Now() - poll_time) < kPollIntervalMs) {
        return;
    }
    poll_time = Now();
    const std::int32_t left = poll_countdown - 1;
    poll_countdown = left < 0 ? 0 : left;
    session->SendAliveToPlayers();
}

// The FTP thread's destructor (its members' and the messaged thread's).
menus::CFTPThread::~CFTPThread() noexcept(false) = default;

S3RE_METHOD(0x0045eee0, menus::CNetThread::CNetThread);
S3RE_METHOD(0x004625e0, menus::CNetThread::PollSession);

}  // namespace s3re::game
