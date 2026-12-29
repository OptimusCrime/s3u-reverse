// The world object's (CGameData) destructors.
//
// CGameData::~CGameData (0x004fce80): () thiscall: vtable = 0x658c18 (the
//   CGameData vtable), then a jump to Win32::CObject::~CObject 0x610330.
//   Nothing else is released (the members own no memory). EAX unchanged
//   (void).
// CGameData::scalar_deleting_destructor (0x004fce60; vtable slot 0):
//   (flags) ret 4: ~CGameData, then operator delete(this) if flags bit 0;
//   EAX = this.

#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/vtables.h"
#include "game/world.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

S3RE_METHOD(0x004fce80, CGameData::Destroy);
S3RE_METHOD(0x004fce60, CGameData::DeletingDestroy);

CGameData::~CGameData() noexcept(false) {
}

// Purpose: Destructor of the world object (when a game ends).
void CGameData::Destroy() {
    this->CGameData::~CGameData();
}

// Purpose: The compiler-generated "delete this world" entry of its vtable.
CGameData* CGameData::DeletingDestroy(std::uint32_t flags) {
    Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(this);
    }
    return this;
}

}  // namespace s3re::game
