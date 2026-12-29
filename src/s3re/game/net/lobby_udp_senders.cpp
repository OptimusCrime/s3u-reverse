// Lobby::CUDPSession's sender list (Dirk\Lobby.cpp; layout in
// lobby_udp_session.cpp): the addresses the lobby's UDP socket has received
// from, a WCPtrSortedVector<CSocketAddress> at +0x2c (vtable slot 3: the
// sorted vector's base_find_with_index (const T** key, mode, int* index),
// mode 0 an exact lookup, 3 the insertion point). lobby-r16.
//
// AddSender (0x005ee8a0, was Lobby_sub_5ee8a0) (const CSocketAddress*
//   address) ret 4: the argument's stack slot becomes the index (0). When
//   the list is not empty, find(&address, 0, &index); found: on to the
//   lookup. Otherwise a copy: operator new(0x24) and CSocketAddress's copy
//   constructor 0x5ecd50 (when the constructor throws, the block is freed
//   on the way out); none: Win32::ThrowOutOfMemory("lpAddr", Lobby.cpp,
//   2508). Then the insertion point (find(&copy, 3, &index) when the list
//   is not empty, else 0), clamped to 0..length (signed); a full list
//   (length == capacity) grows by its step (+0x18; 0: no insert) through
//   the pointer vector resize 0x437fe0 (0: no insert; no length clamp
//   here); the pointer inserted (at the end: stored unless its address is
//   null; else the last moved up (destination null-checked), the others
//   from length-2 down to the index one up, the pointer stored); length
//   and filled + 1. (A copy that wasn't inserted is leaked, as in the
//   original.) The lookup: index = 0, find(&address, 0, &index) when the
//   list is not empty; found: EAX = the entry at the index, else 0.

#include "game/call.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (never returns)
constexpr std::uint32_t kSocketAddressBytes = sizeof(lobby::SocketAddress);  // 0x24
constexpr std::uint32_t kSendersAt = 0x2c;
constexpr std::uint32_t kFindExact = 0;        // AddSender's lookups
constexpr std::uint32_t kFindInsertPoint = 3;  // the insertion point
constexpr std::uint32_t kLineAddSender = 2508;

using Senders = watcom::PointerVector<lobby::SocketAddress>;

int FreeAndPass(void* block) {
    msvc6::GameOperatorDelete(block);
    return msvc6::kNotCaught;
}

// operator new + the copy constructor (the block freed when it throws).
lobby::SocketAddress* NewCopy(const lobby::SocketAddress* address) {
    void* const block = msvc6::GameOperatorNew(kSocketAddressBytes);
    if (block == nullptr) {
        return 0;
    }
    lobby::SocketAddress* copy = 0;
    S3RE_TRY {
        copy = static_cast<lobby::SocketAddress*>(block)->Copy(address);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            FreeAndPass(block);
        }
    } S3RE_END;
    return copy;
}

// The sorted insert of `entry` (WCPtrSortedVector::insert inlined).
void Insert(Senders* senders, lobby::SocketAddress* entry) {
    std::int32_t index = 0;
    if (senders->length != 0) {
        senders->Find(&entry, kFindInsertPoint, &index);
    }
    if (index > static_cast<std::int32_t>(senders->length)) {
        index = static_cast<std::int32_t>(senders->length);
    } else if (index < 0) {
        index = 0;
    }
    if (senders->length == senders->capacity) {
        if (senders->grow == 0) {
            return;
        }
        if (senders->ResizeClampLength(senders->capacity + senders->grow) == 0) {
            return;
        }
    }
    lobby::SocketAddress** const slots = senders->Elements();
    const auto at = static_cast<std::uint32_t>(index);
    if (at == senders->length) {
        if (slots + at != nullptr) {
            slots[at] = entry;
        }
    } else {
        if (slots + senders->length != nullptr) {
            slots[senders->length] = slots[senders->length - 1];
        }
        for (std::int32_t k = static_cast<std::int32_t>(senders->length) - 2; k >= index; --k) {
            slots[k + 1] = slots[k];
        }
        slots[at] = entry;
    }
    ++senders->length;
    ++senders->filled;
}

}  // namespace

s3re::game::lobby::SocketAddress* __fastcall Lobby_CUDPSession_AddSender(s3re::game::lobby::CUDPSession* self, void* edx, const lobby::SocketAddress* address);
using AddSenderFn = decltype(&Lobby_CUDPSession_AddSender);
S3RE_HOOK(0x005ee8a0, Lobby_CUDPSession_AddSender, AddSenderFn, Original_Lobby_CUDPSession_AddSender,
          Lobby_CUDPSession_AddSender);

// Purpose: Returns the session's entry for a sender address, adding a copy
// of the address to the sorted sender list first when it is not there yet
// (probably called for each datagram received from a lobby peer).
s3re::game::lobby::SocketAddress* __fastcall Lobby_CUDPSession_AddSender(s3re::game::lobby::CUDPSession* self, void* /*edx*/, const lobby::SocketAddress* address) {
    Senders* const senders = &self->senders;
    std::int32_t index = 0;
    const lobby::SocketAddress* const key = address;
    if (senders->length == 0 || senders->Find(&key, kFindExact, &index) == 0) {
        lobby::SocketAddress* const copy = NewCopy(address);
        if (copy == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpAddr.c_str(), texts::kLobbyFile.c_str(),
                                                                 kLineAddSender);
        }
        Insert(senders, copy);
    }
    index = 0;
    if (senders->length == 0) {
        return 0;
    }
    const lobby::SocketAddress* const lookupKey = address;
    if (senders->Find(&lookupKey, kFindExact, &index) == 0) {
        return 0;
    }
    return self->senders.Elements()[index];
}

}  // namespace s3re::game
