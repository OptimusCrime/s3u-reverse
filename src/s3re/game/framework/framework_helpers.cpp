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

using framework::CMemoryBlock;
using framework::CWin32Handle;

}  // namespace

s3re::game::framework::CMemoryBlock* Lobby_CMemoryBlock_Construct(s3re::game::framework::CMemoryBlock* self);
void Lobby_FreeBlock_601250(s3re::game::framework::CMemoryBlock* self);

S3RE_METHOD(0x006065f0, lobby_protocol::PlayerIndex::PlayerIndex);

lobby_protocol::PlayerIndex::PlayerIndex(lobby::SocketAddress* key_) {
    key = key_;
    protocol = nullptr;
}

S3RE_FUNCTION(0x00600e00, Lobby_CMemoryBlock_Construct);

s3re::game::framework::CMemoryBlock* Lobby_CMemoryBlock_Construct(CMemoryBlock* block) {
    return ::new (block) CMemoryBlock();
}

framework::CMemoryBlock::CMemoryBlock() {
    data = nullptr;
    reserved = 0;
    used = 0;
}

S3RE_METHOD(0x006195c0, framework::CFile::CFile);

framework::CFile::CFile() : CWin32Handle(nullptr, 0) {}

S3RE_FUNCTION(0x00601250, Lobby_FreeBlock_601250);

// Frees the buffer of a lobby memory block and empties it.
void Lobby_FreeBlock_601250(CMemoryBlock* block) {
    msvc6::GameOperatorDelete(block->data);
    block->data = nullptr;
    block->used = 0;
    block->reserved = 0;
}

S3RE_METHOD(0x0060bf20, framework::CWin32Handle::Close);

// Closes the system object a framework object owns (events, threads, files) and forgets it. Returns whether there was a
// handle; for one closed here, the system's answer.
std::uint32_t framework::CWin32Handle::Close() {
    std::uint32_t result = handle != nullptr ? 1 : 0;
    if (handle != nullptr && owned == 1) {
        result = static_cast<std::uint32_t>(CloseObject(handle));
    }
    handle = nullptr;
    owned = 0;
    return result;
}

S3RE_METHOD(0x0060df70, framework::CThread::CThread);

// The thread itself is started later.
framework::CThread::CThread(std::uint32_t a, std::uint32_t b)
    : CWin32Waitable(nullptr, 0), threadId(0), state(1), unk1c(a), unk20(b), unk24(nullptr) {}

}  // namespace s3re::game
