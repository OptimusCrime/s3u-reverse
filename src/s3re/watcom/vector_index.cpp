// Watcom vector operator[] (non-const) of WCValOrderedVector<
// LobbyClient::CChatMessage> (0x20-byte elements; round 13; Volker\
// LogicInit.cpp, used by CLogicThread::PollLobbyChat). Layout in
// vector_base.h. The same template code as PtrVector::Index 0x428ee0, but it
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
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

// Our replacement called here (watcom/lobby_record_vectors.cpp).
std::uint32_t LobbyChatMessageVector_BareResize(VectorBase* self, std::uint32_t n);

namespace {

constexpr std::uint32_t kChatMessageBytes = 0x20;
static_assert(sizeof(void*) != 4 || sizeof(game::lobby::ChatMessage) == kChatMessageBytes);

}  // namespace

}  // namespace s3re::watcom
