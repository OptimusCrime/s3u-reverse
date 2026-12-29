// Two Watcom vector members of WCValOrderedVector<Lobby::CImageDescription>
// (the vector at LobbyClient::CGroup +0x100; between Dirk\lobbyclient.cpp
// and Dirk\Lobby.cpp). Layout in vector_base.h. The element (0x18 bytes):
// two dwords, then a std::string at +8, all handled inline (no element
// functions). thiscall; names are ours; the library's empty error hook
// 0x59f200 is left out.
//
// bare_resize(n) (0x005de720, was Lobby_sub_5de720) ret 4: keep = min(
//   filled, n) (signed); n != 0: a block of n * 0x18 bytes (operator new
//   0x61efb9; null: EAX 0, nothing changed), the first `keep` elements
//   copied into it (destination null-checked: the two dwords, the string
//   made empty (allocator byte: the low byte of n, from its stack slot) and
//   assigned (0x401d60 (x, 0, npos))); then each of the `filled` old
//   elements' strings destroyed inline (_Split, erase(0, npos), _Tidy(true));
//   the old block freed; filled = keep, data = the block, capacity = n. EAX
//   = 1. Unwinding (0x64bee1): state 0 (an element's copy) DebugLog 0x428720
//   (a bare `ret`, the folded element destructor), state 1 (an old string)
//   _Tidy(true) 0x401d20 on it.
// base copy (const vector& from) (0x005e07b0, was Lobby_sub_5e07b0) ret 4:
//   +4, filled and capacity from `from`; capacity > 0 (signed): a block of
//   capacity * 0x18 bytes (null: filled = capacity = 0, EAX 0), the `filled`
//   elements copied (data and filled re-read, destination null-checked; the
//   string copy-constructed inline with the allocator byte from the low
//   byte of `from`); capacity <= 0: data = 0, EAX = the capacity. EAX:
//   filled after the loop. Unwinding (0x64c2ac): state 0 DebugLog.
// insertAt(index, const CImageDescription* value) (0x005f4390, was
//   Lobby_sub_5f4390; lobby-r16) ret 8: the index clamped to 0..length
//   (signed); a full vector (length == capacity) grows by its step (+0x18;
//   0: EAX 0) through bare_resize above (0: EAX 0), then length is clamped
//   to the new capacity. At the end: the new element (unless its address is
//   null) gets the two dwords and its string made empty and
//   assigned (x, 0, -1). Otherwise the last element is copied into the slot
//   after it the same way (allocator byte: the low byte of that slot's
//   address, kept in the same stack slot; skipped for a null address),
//   elements length-2..index are assigned one up (dwords, assign(x, 0,
//   npos)), and value is assigned to `index` (the dwords; the string by an
//   inlined operator=, i.e. assign(x, 0, npos)). length and filled grow by
//   one. EAX = 1. The unwinding (0x64f2bb) only calls DebugLog (a bare
//   `ret`), so ours has none.

#include "game/call.h"
#include "game/debug_log.h"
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

using msvc6::String;
using game::lobby::ImageDescription;

}  // namespace s3re::watcom
