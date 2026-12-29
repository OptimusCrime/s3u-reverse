// Lobby::priv::CPlayerProtocol::ReceivedAcknowledge (0x006051d0,
// Dirk\protocol.cpp; was Lobby_sub_6051d0; r19-part7; our name): (msgid)
// ret 4, on a CPlayerProtocol: the other side acknowledged message block
// msgid. EAX: callers ignore it.
//
// The acknowledged ids: msgid == +0x198 + 1 (the next one in sequence):
// +0x198 = msgid, then while the sorted dword vector +0x140 (length +0x154)
// is not empty and its first entry (IndexCheck(0) 0x428ee0) is +0x198 + 1:
// the entry is removed (RemoveAt(IndexCheck(0)) 0x60b1e0; the vector cannot
// be empty there) and +0x198 += 1. msgid above +0x198 + 1: unless the vector
// holds it already (slot 3 (&msgid, 0, &index), skipped when empty; found:
// return at once) it is inserted sorted (slot 3 (&msgid, 3, &index) unless
// empty, insertAt(index, &msgid) 0x428d10). msgid below: return at once.
// Then: state +0x278 2 and msgid 1: state 3. The block must be in the
// dictionary of unacknowledged blocks +0x20 (a WCValSkipListDict<uint,
// CLMMessageBlock>; key slot +0x78 = msgid, base_find 0x60bab0): else
// CheckFailedFormatted("vNonAckMessages.contains (msgid)", 1291, "Ungültige
// ID %i", msgid). Then the statistics, each dictionary access a find-or-
// insert (the key into the dictionary's +0x78, base_find, else base_insert
// 0x60bbe0; the value just before the node, or null when the insert fails):
// sends = the resend counter dictionary +0xc0's value (a dword at node - 4);
// +0x294 += GetSize(the block at node - 0x24 of +0x20) 0x601550 * sends;
// +0x288 += +0xc0's value; +0x28c += 1; +0x290 = max(+0x290, *0x60a7a0(
// +0xc0, &msgid)) (signed, read twice); then msgid is removed from +0xc0 and
// +0x20 (0x609c10).
// The failed check's strings leak in ours (as in the other protocol checks,
// known_differences.md); the original's unwinding destroys them (FuncInfo
// 0x68cf88). The library's empty error-hook call (0x59f200) is left out.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t index);  // game/net/protocol_lists.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(framework::CLMMessageBlock* self, void* edx);    // game/net/protocol_lifetime.cpp
int* __fastcall Lobby_DictFindOrInsert_60a7a0(lobby_protocol::CountDict* self, void*,
                                                       const std::uint32_t* key);  // game/net/protocol_lists.cpp
void __fastcall Lobby_RemoveKey_609c10(lobby_protocol::CountDict* self, void*,
                                       const std::uint32_t* key);  // game/net/protocol_players.cpp
void __fastcall Lobby_MessageBlockDict_RemoveKey(lobby_protocol::MessageBlockDict* self, void*,
                                                 const std::uint32_t* key);  // game/net/protocol_players.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using watcom::VectorBase;

using lobby_protocol::PlayerProtocol;

constexpr std::uintptr_t kRemoveAt = 0x0060b1e0;      // Lobby_DwordVector_RemoveAt_60b1e0
constexpr std::uintptr_t kBaseFind = 0x0060bab0;      // WCSkipNonTempBase::base_find(&key) -> node
constexpr std::uintptr_t kBaseInsert = 0x0060bbe0;    // WCSkipNonTempBase::base_insert(&key) -> node
constexpr std::uintptr_t kFindOrInsert = 0x0060a7a0;  // Lobby_DictFindOrInsert_60a7a0(&key) -> value*
constexpr std::uintptr_t kRemoveKey = 0x00609c10;     // Lobby_RemoveKey_609c10(&key)
constexpr std::uintptr_t kBlockSize = 0x00601550;     // CLMMessageBlock::GetSize
constexpr std::int32_t kStateAnswered = 2;  // an incoming open answered (protocol_player_state.cpp lists the states)
constexpr std::int32_t kStateOpen = 3;
constexpr std::uint32_t kOpeningMessageId = 1;
constexpr std::int32_t kLineContains = 1291;

watcom::SkipLinks* Find(lobby_protocol::MessageBlockDict* dict, std::uint32_t key) {
    dict->last.key = key;
    return dict->Plain()->BaseFind(&dict->last.key);
}

// The ids acknowledged so far; false: msgid was acknowledged before.
bool RecordAcknowledged(PlayerProtocol* p, std::uint32_t* msgid) {
    lobby_protocol::IdVector* const ids = &p->acknowledgedAhead;
    if (*msgid == p->acknowledgedInOrder + 1) {
        p->acknowledgedInOrder = *msgid;
        while (ids->length != 0) {
            const std::uint32_t first = ids->Plain()->Index(0);
            if ((*ids)[first] != p->acknowledgedInOrder + 1) {
                break;
            }
            S3RE_CALL(kRemoveAt, Lobby_DwordVector_RemoveAt_60b1e0)(
                ids->Plain(), nullptr,
                ids->Plain()->Index(0));
            p->acknowledgedInOrder += 1;
        }
        return true;
    }
    if (*msgid <= p->acknowledgedInOrder + 1) {
        return false;
    }
    std::int32_t index = 0;
    if (ids->length != 0 && ids->Find(msgid, watcom::FindMode::First, &index) != 0) {
        return false;
    }
    index = 0;
    if (ids->length != 0) {
        ids->Find(msgid, watcom::FindMode::AfterLast, &index);
    }
    watcom::IntVectorOf(ids->Plain())->InsertAt(static_cast<std::uint32_t>(index), msgid);
    return true;
}

}  // namespace

using ReceivedAcknowledgeFn = std::uint32_t(__fastcall*)(lobby_protocol::PlayerProtocol* self, void* edx, std::uint32_t msgid);

// Purpose: Handles the acknowledgement of a sent message block: advances
// the in-sequence acknowledgement counter, adds the block's sends and bytes
// to the statistics and forgets the block.
void __fastcall Lobby_CPlayerProtocol_ReceivedAcknowledge(lobby_protocol::PlayerProtocol* self, void* /*edx*/, std::uint32_t msgid) {
    PlayerProtocol* const p = self;
    if (!RecordAcknowledged(p, &msgid)) {
        return;
    }
    if (p->state == kStateAnswered && msgid == kOpeningMessageId) {
        p->state = kStateOpen;
    }
    if (Find(&p->sentBlocks, msgid) == nullptr) {
        protocol::CheckFailedFormatted(texts::kNonAckContainsMsgid, kLineContains, texts::kInvalidId, msgid);
    }
    const int* const sends = p->sends.ValueOf(msgid);
    framework::CLMMessageBlock* const block = p->sentBlocks.ValueOf(msgid);
    p->ackedBytes +=
        S3RE_CALL(kBlockSize, Lobby_CLMMessageBlock_GetSize)(block, nullptr) * static_cast<std::uint32_t>(*sends);
    p->ackedSends += static_cast<std::uint32_t>(*p->sends.ValueOf(msgid));
    p->ackedBlocks += 1;
    const int* const most = S3RE_CALL(kFindOrInsert, Lobby_DictFindOrInsert_60a7a0)(&p->sends, nullptr, &msgid);
    if (p->maxSends < *most) {
        p->maxSends = *S3RE_CALL(kFindOrInsert, Lobby_DictFindOrInsert_60a7a0)(&p->sends, nullptr, &msgid);
    }
    S3RE_CALL(kRemoveKey, Lobby_RemoveKey_609c10)(&p->sends, nullptr, &msgid);
    S3RE_CALL(kRemoveKey, Lobby_MessageBlockDict_RemoveKey)(&p->sentBlocks, nullptr, &msgid);
}

S3RE_HOOK(0x006051d0, Lobby_CPlayerProtocol_ReceivedAcknowledge,decltype(&Lobby_CPlayerProtocol_ReceivedAcknowledge),
          Original_Lobby_CPlayerProtocol_ReceivedAcknowledge, Lobby_CPlayerProtocol_ReceivedAcknowledge);

}  // namespace s3re::game
