// WCValOrderedVector<Lobby::CLMLobbyServerList::CServerData>::insertAt
// (0x005f40f0, was Lobby_sub_5f40f0; lobby-r16; between Dirk\Lobby.cpp and
// Dirk\graphicsdata.cpp). Layout in vector_base.h. The element (0x20
// bytes) is two std::strings, handled inline; GetServers 0x5e1710 fills such
// a vector. thiscall (index, const CServerData* value) ret 8:
//   The index clamped to 0..length (signed). A full vector (length ==
//   capacity) grows by its step (+0x18; 0: EAX 0) through the vector's bare
//   resize 0x5df470 (0: EAX 0), then length is clamped to the new capacity.
//   At the end: unless its address is null, the new element's strings are
//   constructed by string(x, 0, -1, allocator) 0x4078a0: the first with the
//   allocator argument's address = the value argument's stack slot (so its
//   allocator byte is the low byte of `value`), the second with an
//   uninitialized byte of the frame (not reproducible: ours is 0, see
//   docs/reimplementation_notes.md; the tests leave that byte out).
//   Otherwise the last element is copied into the slot after it (skipped for
//   a null address): its first string's allocator byte set to the low byte
//   of the clamped index, _Tidy(false), assign(x, 0, -1); the second by
//   string(x, 0, -1, allocator) with the index's stack slot as the allocator
//   (the same byte). Then elements length-2..index are assigned one up (both
//   strings, assign(x, 0, npos)) and value is assigned to `index` (the
//   first by assign 0x401d60, the second by an inlined operator=, i.e.
//   assign(x, 0, npos)). length and filled grow by one. EAX = 1.
// The unwinding (0x64f26b) only destroys a half-built element's first
// string when the second's construction throws (out of memory); the
// emulator ends the run at a throw and the in-process test doesn't throw.
// Ours does the same with a __finally.
// The second string-pair vector's insertAt (0x005e0ea0, was Lobby_sub_5e0ea0;
// lobby-r17) is the same code with its own bare resize 0x5e1460 (the same
// bytes as 0x5df470; lobby_pair_vectors.cpp), the same uninitialized byte
// and the unwinding 0x64c33b.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; lobby_pair_vectors.cpp).
std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

using msvc6::String;
using game::lobby::ServerData;

namespace {

constexpr std::uintptr_t kServerDataBareResize = 0x005df470;  // the CServerData vector's bare resize (original)
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;  // the inlined copies pass a literal -1

using ResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);

// The element at index of the vector's block.
ServerData* ServerAt(const VectorBase* vector, std::uint32_t index) {
    return static_cast<ServerData*>(vector->data) + index;
}

// string(x, 0, -1, allocator) into an unbuilt slot; the first string is
// destroyed again when the second's construction throws.
void ConstructSecond(ServerData* element, const ServerData* from, const std::uint8_t* allocator) {
    bool done = false;
    S3RE_TRY {
        msvc6::String_FromSubstr(&element->address, nullptr, &from->address, 0, kLiteralNpos, allocator);
        done = true;
    } S3RE_FINALLY {
        if (!done) {
            msvc6::String_Destroy(&element->name, nullptr);
        }
    } S3RE_END;
}

void AssignServer(ServerData* to, const ServerData* from) {
    msvc6::String_AssignSubstr(&to->name, nullptr, &from->name, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(&to->address, nullptr, &from->address, 0, msvc6::detail::Npos());
}

}  // namespace

std::uint32_t __fastcall ServerDataVector_InsertAt(VectorBase* self, void* edx, std::int32_t index,
                                                   const ServerData* value);
std::uint32_t __fastcall LobbyPairVector_InsertAt2(VectorBase* self, void* edx, std::int32_t index,
                                                   const ServerData* value);
using ServerInsertFn = decltype(&ServerDataVector_InsertAt);
S3RE_HOOK(0x005f40f0, ServerDataVector_InsertAt, decltype(&ServerDataVector_InsertAt), Original_ServerDataVector_InsertAt,
          ServerDataVector_InsertAt);
S3RE_HOOK(0x005e0ea0, LobbyPairVector_InsertAt2, decltype(&LobbyPairVector_InsertAt2), Original_LobbyPairVector_InsertAt2,
          LobbyPairVector_InsertAt2);

namespace {

constexpr std::uintptr_t kPairBareResize2 = 0x005e1460;  // the second pair vector's bare resize

std::uint32_t InsertPair(VectorBase* self, std::int32_t index, const ServerData* value, ResizeFn bareResize) {
    if (index > static_cast<std::int32_t>(self->length)) {
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        index = 0;
    }
    if (self->length == self->capacity) {
        if (self->grow == 0) {
            return 0;
        }
        const std::uint32_t capacity = self->capacity + self->grow;
        if (bareResize(self, nullptr, capacity) == 0) {
            return 0;
        }
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    const auto indexByte = static_cast<std::uint8_t>(index);  // (the clamped index's stack slot)
    if (at == self->length) {
        ServerData* const slot = ServerAt(self, at);
        if (slot != nullptr) {
            // (The allocator byte: the low byte of the value argument's stack slot, the address.)
            const auto valueByte = msvc6::AllocatorByteFrom(value);
            msvc6::String_FromSubstr(&slot->name, nullptr, &value->name, 0, kLiteralNpos, &valueByte);
            const std::uint8_t uninitialized = 0;  // (an uninitialized byte of the original's frame)
            ConstructSecond(slot, value, &uninitialized);
        }
    } else {
        ServerData* const last = ServerAt(self, self->length);
        if (last != nullptr) {
            String* const first = &last->name;
            first->allocator = indexByte;
            msvc6::String_Tidy(first, nullptr, 0);
            msvc6::String_AssignSubstr(first, nullptr, &(last - 1)->name, 0, kLiteralNpos);
            ConstructSecond(last, last - 1, &indexByte);
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            ServerData* const from = ServerAt(self, static_cast<std::uint32_t>(k));
            AssignServer(from + 1, from);
        }
        AssignServer(ServerAt(self, at), value);
    }
    ++self->length;
    ++self->filled;
    return 1;
}

}  // namespace

// Purpose: inserts a copy of a server record (two texts) into the lobby
// server list's vector at a position, growing it when full.
std::uint32_t __fastcall ServerDataVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                   const ServerData* value) {
    return InsertPair(self, index, value, S3RE_CALL(kServerDataBareResize, LobbyPairVector_BareResize));
}

// Purpose: the same for the second vector of string pairs (0x5e0ea0).
std::uint32_t __fastcall LobbyPairVector_InsertAt2(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                   const ServerData* value) {
    return InsertPair(self, index, value, S3RE_CALL(kPairBareResize2, LobbyPairVector_BareResize));
}

}  // namespace s3re::watcom
