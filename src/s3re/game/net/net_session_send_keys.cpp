// CNetSession::SendTypedKeys (0x00471ed0; was Net_sub_471ed0; Dirk\Net.cpp,
// wip/r18-part4). thiscall (WCValOrderedVector<unsigned short>* keys) ret 4;
// the only caller is Menus::CNetThread::SendTypedKeys 0x462650 (ours), which
// passes the keys the local player typed in the game setup's chat.
//
// The frame holds one message object: a WCValSortedVector<int> (bare
// constructor 0x437730(10), grow 5, length 0, vtable 0x655a0c; never used
// otherwise) followed by the packet at +0x1c:
//   +0x1c type 0x1b, +0x1d not written, +0x1e the low byte of the packet
//   size ((count + 2) * 2), +0x1f not written, +0x20 the keys (16 bits each).
// The keys are copied with the inlined bounds-checked operator[] (loop
// i = 0 .. length - 1, the length re-read each step). The packet goes
// through the local player (+0xf8) slot 4 (to 0, flags 1, packet,
// count * 2 + 4). The message is destroyed inline: vtable 0x655a5c, the
// (empty) error hook 0x59f200 and operator delete on the block, if any.
// EAX: operator delete's, or 0 without a block.
//
// Paths of the inlined operator[] that the loop can't reach are left out:
// an index outside 0 .. length - 1 (the empty vector's resize(1) 0x4731e0
// and its slot-1 call, the clamp to the last element). They would need a
// length of 0x80000001 or more, which overflows the frame first.
//
// Known difference (uninitialized stack data, docs/reimplementation_notes.md):
// the packet's bytes +1 and +3 are never written by the original, so it
// sends two bytes of its own stack; ours sends 0. The receiver
// (CNetSession's message handling) reads the type byte and the keys only.
// Known difference: more than 1022 keys overflow the original's frame
// (the keys run into its EH record and saved registers); ours copies at
// most 1022 and sends the same size. The typed keys of one menu tick are
// a handful.

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/net/net_session_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/value_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uint8_t kMessageTypedKeys = 0x1b;
constexpr std::uint32_t kHeaderBytes = 4;
constexpr std::uint32_t kMaxKeys = 1022;  // the room in the original's frame
constexpr framework::CPlayer* kSendTo = nullptr;      // everyone
constexpr std::uint32_t kSendGuaranteed = 1;

struct KeysMessage {
    watcom::WCValSortedVector<int> recipients{10, 5};  // +0x00 probably the recipients (unused here)
    std::uint8_t type;      // +0x1c
    std::uint8_t unk1d;     // never written (see the header)
    std::uint8_t size;      // +0x1e the packet size's low byte
    std::uint8_t unk1f;     // never written
    std::uint16_t keys[kMaxKeys];  // +0x20
};
// The members of CNetSession used here.
static_assert(sizeof(void*) != 4 || offsetof(KeysMessage, type) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(KeysMessage, keys) == 0x20);
static_assert(offsetof(KeysMessage, keys) == offsetof(KeysMessage, type) + kHeaderBytes);  // the sent part

}  // namespace

void __fastcall CNetSession_SendTypedKeys(net::NetSession* self, void* edx, const VectorBase* keys);
using SendTypedKeysFn = decltype(&CNetSession_SendTypedKeys);

S3RE_HOOK(0x00471ed0, CNetSession_SendTypedKeys, decltype(&CNetSession_SendTypedKeys), Original_CNetSession_SendTypedKeys,
          CNetSession_SendTypedKeys);

// Purpose: Sends the keys the local player typed in the network game setup
// (its chat line) to the other players as a message of type 0x1b.
void __fastcall CNetSession_SendTypedKeys(net::NetSession* self, void*, const VectorBase* keys) {
    KeysMessage message{};
    message.type = kMessageTypedKeys;
    message.size = static_cast<std::uint8_t>((static_cast<std::uint8_t>(keys->length) + 2) * 2);
    // 0x471f3d..0x471fad: the keys, through the inlined operator[].
    for (std::uint32_t i = 0; i < keys->length && i < kMaxKeys; ++i) {
        message.keys[i] = static_cast<const std::uint16_t*>(keys->data)[i];
    }
    const std::uint32_t count = keys->length;
    self->local_player->Send(kSendTo, kSendGuaranteed, &message.type, count * 2 + kHeaderBytes);
}

}  // namespace s3re::game
