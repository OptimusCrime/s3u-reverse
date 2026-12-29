// Watcom vector operator[] (non-const) of WCValOrderedVector<
// LobbyClient::CChatMessage> (0x20-byte elements; round 13; Volker\
// LogicInit.cpp, used by CLogicThread::PollLobbyChat). Layout in
// vector_base.h. The same template code as PtrVector_Index 0x428ee0, but it
// returns the element's address and grows through its own resize.
//
// 0x005415b0 (index) thiscall ret 4: an index in 0..length-1 gives
//   &data[index]. Otherwise: a non-empty vector clamps the index (below 0:
//   0, else length - 1) after the library's empty error hook 0x59f200; an
//   empty one calls the hook twice, then, without capacity, resize(1)
//   0x44e980 (on failure: returns &data[0] at once; on success the length
//   is clamped to 1, dead here since it is 0), then vtable slot 1 (0) (the
//   "length changed" call), length = 1, and returns &data[0]. The data
//   pointer is read after these calls. We leave the empty hook calls out
//   (as the vector destructors do, vector_base.h).

#include "watcom/vector_base.h"

#include "game/net/lobby_client_layout.h"

#include "game/call.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; watcom/lobby_record_vectors.cpp).
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

namespace {

constexpr std::uintptr_t kChatResize = 0x0044e980;  // WCValOrderedVector<CChatMessage>::resize (ours)
constexpr std::uint32_t kChatMessageBytes = 0x20;
static_assert(sizeof(void*) != 4 || sizeof(game::lobby::ChatMessage) == kChatMessageBytes);

game::lobby::ChatMessage* ElementAddress(const VectorBase* self, std::uint32_t index) {
    return static_cast<game::lobby::ChatMessage*>(self->data) + index;
}

std::uint32_t Resize(VectorBase* self, std::uint32_t n) {
    return S3RE_CALL(kChatResize, LobbyChatMessageVector_BareResize)(self, nullptr, n);
}

void LengthChanged(VectorBase* self) {
    self->LengthChanged();
}

}  // namespace

s3re::game::lobby::ChatMessage* __fastcall ChatMessageVector_Index(VectorBase* self, void* edx, std::int32_t index);
using ChatIndexFn = decltype(&ChatMessageVector_Index);

S3RE_HOOK(0x005415b0, ChatMessageVector_Index, ChatIndexFn, Original_ChatMessageVector_Index,
          ChatMessageVector_Index);

// Purpose: Access to an entry of the lobby chat's message list: an index
// outside the list is replaced by the nearest valid one, and an empty list
// first gets one entry.
s3re::game::lobby::ChatMessage* __fastcall ChatMessageVector_Index(VectorBase* self, void* /*edx*/, std::int32_t index) {
    const std::uint32_t length = self->length;
    const std::int32_t last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return ElementAddress(self, static_cast<std::uint32_t>(index));
    }
    if (length != 0) {
        return ElementAddress(self, index < 0 ? 0 : static_cast<std::uint32_t>(last));
    }
    if (self->capacity == 0) {
        if (Resize(self, 1) == 0) {
            return ElementAddress(self, 0);
        }
        if (self->length > 1) {
            self->length = 1;
        }
    }
    LengthChanged(self);
    self->length = 1;
    return ElementAddress(self, 0);
}

}  // namespace s3re::watcom
