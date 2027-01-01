// Small members of the framework's and the lobby's base classes: handles, threads, memory blocks.

#include "game/framework/framework_helpers.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol_layout.h"
#include "game/globals.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/threads.h"
#include "game/framework/running_session.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using framework::CWin32Handle;

}  // namespace

S3RE_METHOD(0x006065f0, lobby_protocol::PlayerIndex::PlayerIndex);

lobby_protocol::PlayerIndex::PlayerIndex(lobby::SocketAddress* key_) { key = key_; }

S3RE_METHOD(0x006195c0, framework::CFile::CFile);

framework::CFile::CFile() : CWin32Handle(nullptr, 0) {}

S3RE_METHOD(0x0060bf20, framework::CWin32Handle::Close);

// Closes the system object a framework object owns (events, threads, files) and forgets it.
void framework::CWin32Handle::Close() {
    if (handle != nullptr && owned == 1) {
        CloseObject(handle);
    }
    handle = nullptr;
    owned = 0;
}

S3RE_METHOD(0x0060df70, framework::CThread::CThread);

// The thread itself is started later.
framework::CThread::CThread(std::uint32_t a, std::uint32_t b)
    : CWin32Waitable(nullptr, 0), threadId(0), state(1), unk1c(a), unk20(b), parent(nullptr) {}

}  // namespace s3re::game
