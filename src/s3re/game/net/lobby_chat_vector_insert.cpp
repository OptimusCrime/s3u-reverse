// WCValOrderedVector<LobbyClient::CChatMessage>::insertAt (0x00458ad0, the
// Watcom template in Dirk\LobbyManager.cpp's unit; was
// LobbyClient::CChatMessage::CChatMessage_458ad0; r18-part3).
// thiscall (index, const CChatMessage* value) ret 8; 3 callers.
//
//   Elements of 0x20 bytes: vtable 0x657184, dwords +4 and +8, a string at
//   +0xc, a dword +0x1c. The index clamped to 0..length (each clamp calls
//   the empty hook 0x59f200). A full vector (length == capacity): the hook;
//   no step (+0x18) or a failing bare_resize 0x44e980(capacity + step) ->
//   EAX 0; else length clamped to the new capacity. At the end: the new
//   element copy-constructed from value (when its address is not null; the
//   string's allocator byte = the low byte of the clamped index, whose stack
//   slot it shares; _Tidy(false) 0x402170 + assign(x, 0, -1) 0x401d60).
//   Otherwise the last element copy-constructed into the slot after it
//  , elements length-2..index assigned one up (dwords, string
//   assign(x, 0, npos)), and value assigned to `index` (the string's inlined
//   operator=: the same as assign(x, 0, npos)). length and filled grow by
//   one. EAX = 1.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here.
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t LobbyChatMessageVector_BareResize(::s3re::watcom::VectorBase* self,
                                                std::uint32_t n);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::ChatMessage;  // LobbyClient::CChatMessage

namespace {

struct ChatVector {  // WCValOrderedVector<CChatMessage>
    watcom::VectorBase base;  // the step at +0x18
};
static_assert(sizeof(void*) != 4 || sizeof(ChatMessage) == 0x20);

using Member0 = std::uint32_t (*)(std::uint32_t);

}  // namespace

}  // namespace s3re::game
