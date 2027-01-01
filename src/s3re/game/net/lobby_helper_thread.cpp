// The start and body of the lobby client's worker thread.

#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/framework/framework_layout.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::CHelperThread;

namespace {

constexpr std::uint32_t kHelperPriority = 2;  // THREAD_PRIORITY_HIGHEST

}  // namespace

S3RE_METHOD(0x005c44f0, CHelperThread::OnStart);

// The messaged thread's start-up, then a high thread priority.
void CHelperThread::OnStart() {
    framework::CMessagedThread::OnStart();
    SetPriority(kHelperPriority);
}

S3RE_METHOD(0x005c4510, CHelperThread::Main);

// The worker thread's body: the message loop of its queue.
std::uint32_t CHelperThread::Main() { return RunWithIdle(); }

}  // namespace s3re::game
