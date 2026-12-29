// Lobby::CUDPSession::Receive (0x005ee5d0, Dirk\Lobby.cpp; was
// Lobby_sub_5ee5d0; r19-part7): (char* buffer, int length, CSocketAddress**
// lplpFrom) ret 0Ch, on a CUDPSession (socket +0x28; the sender list, a
// WCPtrSortedVector<CSocketAddress> at +0x2c, see lobby_udp_senders.cpp).
//
// n = recvfrom(socket, buffer, length, 0, &from, &fromLength = 16) through
// CWinsockLoader 0x5ec990; SOCKET_ERROR: Lobby's socket error
// (0x5edd80("retval != SOCKET_ERROR", Lobby.cpp, 2486, WSAGetLastError
// 0x5ec8c0); throws). A temporary CSocketAddress(&from) 0x5ecd00 (its +0x14
// string's allocator byte: the low byte of &from, a local of the
// original's frame at the return slot - 0x64); the list is searched for it
// (slot 3 (&pointer, 0, &index), skipped when empty); the temporary's
// string destroyed (erase(0, npos) 0x407b10, _Tidy(true) 0x402170). Not
// found: *lplpFrom = new CSocketAddress(&from) (operator new(0x24); null:
// ThrowOutOfMemory("*lplpFrom", Lobby.cpp, 2492) 0x610960), inserted
// sorted (index 0, slot 3 (&pointer, 3, &index) unless empty, insertAt
// 0x428d10). Then a second temporary CSocketAddress(&from) is looked up
// (slot 3 (&pointer, 1, &index) unless empty; not found -1) and *lplpFrom
// = the entry at the inlined checked index (watcom::CheckedIndex with the
// pointer vector's resize 0x429a00 and the length clamp); the temporary's
// string destroyed (the inlined _Split 0x4020a0 + erase(0, npos), _Tidy).
// EAX = n.
// The temporaries' strings are always empty (the constructor leaves them
// so), so ours destroys both with erase 0x407b10 (which splits first) and
// _Tidy. The original's unwinding (FuncInfo 0x68a1d0) destroys a live
// temporary's string; ours does the same in __finally blocks.

#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "system/compiler.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_Winsock_recvfrom(std::uintptr_t s, void* buffer, std::uint32_t length,
                                                std::uint32_t flags, void* from,
                                                std::uint32_t* fromLength);  // game/net/lobby_winsock.cpp
std::uint32_t __stdcall Lobby_Winsock_WSAGetLastError();                    // game/net/lobby_winsock.cpp
void __fastcall Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line,
                                       std::int32_t code);  // game/net/lobby_socket_error.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

using lobby::SocketAddress;
using Senders = watcom::PointerVector<SocketAddress>;

constexpr std::uintptr_t kRecvFrom = 0x005ec990;         // CWinsockLoader::recvfrom (fastcall)
constexpr std::uintptr_t kLastError = 0x005ec8c0;        // WSAGetLastError wrapper
constexpr std::uintptr_t kThrowSocketError = 0x005edd80;  // (fastcall text, file; line, error)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall text, file; line)
constexpr std::uint32_t kSockAddrBytes = 16;
constexpr std::uint32_t kSocketError = 0xffffffffu;
constexpr std::int32_t kLineSocketError = 2486;
constexpr std::int32_t kLineOutOfMemory = 2492;
constexpr std::uint32_t kSlotFind = 3;
constexpr std::uint32_t kFindExact = 0;
constexpr std::uint32_t kFindIndex = 1;
constexpr std::uint32_t kFindInsertPosition = 3;
constexpr std::uintptr_t kFromBelowReturnSlot = 0x64;  // the original's `from` local: return slot - 0x64

constexpr std::uint32_t kNpos = 0xffffffffu;

void DestroyText(SocketAddress* address) {
    address->host.Erase(0, kNpos);
    address->host.Tidy(1);
}

// Whether the sender list holds an address equal to `from` (through a
// temporary CSocketAddress).
bool IsKnownSender(Senders* senders, const std::uint8_t* from) {
    msvc6::ObjectBytes<SocketAddress> temporary;
    temporary->ConstructFromSockAddr(from);
    bool found = false;
    S3RE_TRY {
        SocketAddress* key = temporary.get();
        std::uint32_t index = 0;
        found = senders->length != 0 && senders->Find(&key, kFindExact, &index) != 0;
    } S3RE_FINALLY {
        DestroyText(temporary.get());
    } S3RE_END;
    return found;
}

std::uint32_t SenderIndex(Senders* senders, const std::uint8_t* from) {
    msvc6::ObjectBytes<SocketAddress> temporary;
    temporary->ConstructFromSockAddr(from);
    std::uint32_t result = 0;
    S3RE_TRY {
        SocketAddress* key = temporary.get();
        std::uint32_t index = 0;
        std::int32_t found = -1;
        if (senders->length != 0 && senders->Find(&key, kFindIndex, &index) != 0) {
            found = static_cast<std::int32_t>(index);
        }
        result = watcom::CheckedIndex(senders, found, [senders] {
            return senders->Resize(1);
        });
    } S3RE_FINALLY {
        DestroyText(temporary.get());
    } S3RE_END;
    return result;
}

}  // namespace

// Purpose: Receives one datagram on the lobby's UDP socket and returns the
// sender's address object (added to the session's sender list the first
// time it is seen).
std::uint32_t __fastcall Lobby_CUDPSession_Receive(s3re::game::lobby::CUDPSession* self, void* /*edx*/, char* buffer, std::uint32_t length,
                                                   s3re::game::lobby::SocketAddress** lplpFrom) {
    // `from` at an address with the original's low byte (the constructor
    // stores it as the address string's allocator byte).
    alignas(4) std::uint8_t space[256 + kSockAddrBytes + 4];
    const auto wanted =
        msvc6::AllocatorByteFrom(static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT()) - kFromBelowReturnSlot);
    std::uint8_t* from = space;
    while (msvc6::AllocatorByteFrom(from) != wanted) {
        ++from;
    }
    std::uint32_t fromLength = kSockAddrBytes;
    const std::uint32_t n =
        S3RE_CALL(kRecvFrom, Lobby_Winsock_recvfrom)(self->socket, buffer, length, 0, from, &fromLength);
    if (n == kSocketError) {
        const std::uint32_t error = S3RE_CALL(kLastError, Lobby_Winsock_WSAGetLastError)();
        S3RE_CALL(kThrowSocketError, Lobby_ThrowSocketError)(texts::kRetvalNotSocketError, texts::kLobbyFile,
                                                             kLineSocketError, error);
    }
    Senders* const senders = &self->senders;
    if (!IsKnownSender(senders, from)) {
        void* const block = msvc6::GameOperatorNew(sizeof(SocketAddress));
        SocketAddress* address = nullptr;
        if (block != nullptr) {
            address = static_cast<SocketAddress*>(block)->ConstructFromSockAddr(from);
        }
        *lplpFrom = address;
        if (address == nullptr) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLplpFrom, texts::kLobbyFile,
                                                                 kLineOutOfMemory);
        }
        std::uint32_t index = 0;
        SocketAddress* value = *lplpFrom;
        if (senders->length != 0) {
            senders->Find(&value, kFindInsertPosition, &index);
        }
        senders->InsertAt(index, &value);
    }
    const std::uint32_t index = SenderIndex(senders, from);
    *lplpFrom = self->senders.Elements()[index];
    return n;
}

using ReceiveFn = decltype(&Lobby_CUDPSession_Receive);
S3RE_HOOK(0x005ee5d0, Lobby_CUDPSession_Receive, ReceiveFn, Original_Lobby_CUDPSession_Receive,
          Lobby_CUDPSession_Receive);

}  // namespace s3re::game
