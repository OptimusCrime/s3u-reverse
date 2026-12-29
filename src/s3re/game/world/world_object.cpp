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

void CGameData_Destroy(CGameData* self, void* edx);
CGameData* CGameData_DeletingDestroy(CGameData* self, void* edx, std::uint32_t flags);
S3RE_FUNCTION(0x004fce80, CGameData_Destroy);
S3RE_FUNCTION(0x004fce60, CGameData_DeletingDestroy);

CGameData::~CGameData() noexcept(false) {
}

// Purpose: Destructor of the world object (when a game ends).
void CGameData_Destroy(CGameData* self, void*) {
    self->CGameData::~CGameData();
}

// Purpose: The compiler-generated "delete this world" entry of its vtable.
CGameData* CGameData_DeletingDestroy(CGameData* self, void*, std::uint32_t flags) {
    self->Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

}  // namespace s3re::game
