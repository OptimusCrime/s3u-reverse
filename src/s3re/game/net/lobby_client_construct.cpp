// LobbyClient::CLobbyClient::CLobbyClient (0x005dc870; Dirk\lobbyclient.cpp).
// thiscall (WCValOrderedVector<String> servers (by value, 0x1c bytes), const
// GUID* application) ret 0x20; EAX = this.
//   Win32::CObject (0x610320); +4 = 0; three Watcom vectors built with
//   capacity 10, grow 5: +8 (0x5ddf90, WCValOrderedVector<CSocketAddress>
//   0x65d0f4), +0x24 (0x5de090, WCValSortedVector<CLobbyServer> 0x65d204),
//   +0x40 (0x5ddf90, 0x65d0f4); the GUID copied to +0x5c; the strings
//   +0x6c, +0x80, +0x90, +0xa0 made empty by _Tidy(false) with the low byte
//   of `application` (its stack slot) as allocator byte; +0xb0 = +0xb1 = 0;
//   the vtable 0x65d284. Then for each server text ("host:port"): its index
//   checked (0x428c80), a local CSocketAddress built from it (0x5eca70) and
//   inserted at the end of +8 (0x5def20; the copy's host name gets the low
//   byte of the local's address as allocator byte, see below), the local's
//   host name erased (0x407b10) and freed (_Tidy(true)). At the end the
//   by-value vector gets the WCVectorBase<String> vtable 0x655a24 and is
//   destroyed (0x414770).
// The local sits at the entry ESP - 0x30 in the original's frame (entry ESP
// = the address of the return address), so the inserted copy's allocator
// byte is the low byte of that address; ours sets it from
// _AddressOfReturnAddress() (the same slot, as lobby_message_readers.cpp
// does).
// Known difference: the sockaddr padding (+0xc..+0x13) of the inserted
// copies comes from the original local's frame leftovers (0x5eca70 does not
// write it); ours is 0 (docs/reimplementation_notes.md; nothing reads it, the
// address comparisons use family, port and address). The test masks it.
// Unwinding (0x64bab6): the members built so far and the by-value vector on
// a throw (out of memory, or a bad index); ours destroys the members only.

#include "game/call.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"
#include "watcom/value_vectors.h"

#include <cstdint>
#include <cstring>
#include <new>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall SocketAddressVector_InsertAt(VectorBase* self, void*, std::uint32_t index,
                                                      const s3re::game::lobby::SocketAddress* value);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {

lobby::SocketAddress* __fastcall Lobby_CSocketAddress_ConstructFromText(s3re::game::lobby::SocketAddress* self, void* edx, const msvc6::String* text);

using msvc6::String;

namespace {

using ServerTexts = watcom::WCValOrderedVector<String>;

using lobby::LobbyClientArgs;

constexpr std::uintptr_t kAddressInsertAt = 0x005def20;    // WCValOrderedVector<CSocketAddress>::insertAt
constexpr std::uintptr_t kTextIndexCheck = 0x00428c80;     // WCValOrderedVector<String>::operator[]'s index
constexpr std::uint32_t kLocalFromEntry = 0x30;  // the local CSocketAddress: entry ESP - 0x30 in the original

void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

}  // namespace

lobby::LobbyClient* __fastcall LobbyClient_CLobbyClient_Construct(s3re::game::lobby::LobbyClient* self, void* edx, LobbyClientArgs args);
using LobbyClientConstructFn = decltype(&LobbyClient_CLobbyClient_Construct);
S3RE_HOOK(0x005dc870, LobbyClient_CLobbyClient_Construct, LobbyClientConstructFn,
          Original_LobbyClient_CLobbyClient_Construct, LobbyClient_CLobbyClient_Construct);

lobby::LobbyClient::LobbyClient(ServerTexts& serverTexts, const framework::Guid* game,
                                std::uint8_t addressAllocator)
    : session(nullptr) {
    S3RE_ORIGINAL_VTABLE(this, kCLobbyClient);
    application = *game;
    const auto allocator = msvc6::AllocatorByteFrom(game);
    for (String* text : {&logon6c, &logon80, &logon90, &serverName}) {
        MakeEmpty(text, allocator);
    }
    loggedIn = 0;
    unkB1 = 0;

    for (std::uint32_t i = 0; i < serverTexts.length; ++i) {
        const std::uint32_t at = S3RE_CALL(kTextIndexCheck, WCValOrderedVector_String_IndexCheck)(
            serverTexts.Plain(), nullptr, static_cast<std::int32_t>(i));
        const String* const text = &serverTexts[at];
        msvc6::ObjectBytes<SocketAddress> address{};  // (zeroed: the padding the parse leaves, frame leftovers in the original)
        Lobby_CSocketAddress_ConstructFromText(address.get(), nullptr, text);
        const std::uint32_t length = indexServerAddresses.length;
        S3RE_CALL(kAddressInsertAt, watcom::SocketAddressVector_InsertAt)(indexServerAddresses.Plain(), nullptr, length,
                                                                          address.get());
        if (indexServerAddresses.length > length && indexServerAddresses.data != nullptr) {
            indexServerAddresses[length].host.allocator = addressAllocator;
        }
        msvc6::String_Erase(&address->host, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&address->host, nullptr, 1);
    }
}

// Purpose: builds the lobby client: its address and server lists, the game's
// GUID, and the lobby server addresses from "host:port" texts.
lobby::LobbyClient* __fastcall LobbyClient_CLobbyClient_Construct(s3re::game::lobby::LobbyClient* self, void* /*edx*/, LobbyClientArgs args) {
    // The inserted copies' allocator byte: the original local's address.
    const char* const entry = static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT());
    ::new (self) lobby::LobbyClient(*args.servers, args.application, msvc6::AllocatorByteFrom(entry - kLocalFromEntry));
    watcom::DestroyInPlace(args.servers.get());
    return self;
}

}  // namespace s3re::game
