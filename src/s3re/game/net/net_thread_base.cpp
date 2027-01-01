// What the two in-game network threads have in common (Dirk\MenuShared.cpp).

#include "game/net/net_thread_base.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/framework/app_thread.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNetThreadPriority = 2;         // THREAD_PRIORITY_HIGHEST
constexpr std::uint32_t kMessageThreadStarted = 0x800;  // to the application's message thread

using net::NetThreadBase;

}  // namespace

net::NetThreadBase::NetThreadBase() = default;

net::NetThreadBase::~NetThreadBase() noexcept(false) = default;

// Hands a network thread the session and the message queues it connects (set when a game starts).
void CNetThreadBase_SetConnections(NetThreadBase* self, net::NetSession* session, s3re::game::MessageQueue* toNetQueue,
                                   s3re::game::MessageQueue* fromNetQueue, std::uint32_t gameCounter) {
    self->session = session;
    self->to_net_queue = toNetQueue;
    self->from_net_queue = fromNetQueue;
    self->game_counter = gameCounter;
}

// The network thread's start-up: raises its priority and tells the application's message thread that it runs.
void net::NetThreadBase::OnStart() {
    framework::CGameThread::OnStart();
    SetPriority(kNetThreadPriority);
    framework::AppMessagedThread()->Post(kMessageThreadStarted, game_counter, 0);
    DebugLog(texts::kNetThreadInitDone);
}

S3RE_FUNCTION(0x0046a070, CNetThreadBase_SetConnections);
S3RE_METHOD(0x0046a090, net::NetThreadBase::OnStart);

}  // namespace s3re::game
