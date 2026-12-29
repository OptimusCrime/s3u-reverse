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
//   allocator argument's address = the value argument's stack slot, the second with an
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
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

// Our replacement called here (lobby_pair_vectors.cpp).
std::uint32_t LobbyPairVector_BareResize(VectorBase* self, std::uint32_t n);

using msvc6::String;
using game::lobby::ServerData;

namespace {

using ResizeFn = std::uint32_t (*)(VectorBase*, std::uint32_t n);

}  // namespace

}  // namespace s3re::watcom
