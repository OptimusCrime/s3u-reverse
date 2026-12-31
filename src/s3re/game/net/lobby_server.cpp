// LobbyClient::priv::CLobbyServer, a lobby record of two strings (layout:
// framework_layout.h; the code sits in the DirectX\Dsound.cpp range). All
// thiscall; names are ours.
//
// CLobbyServer() (0x005c46b0): both strings empty; their allocator bytes
//   are the top byte of ECX (an uninitialized local sharing the pushed
//   ECX's slot). EAX = this.
// CLobbyServer(const string& first, const string& second) (0x005c46e0,
//   was Sound_sub_5c46e0) ret 8: first made empty and
//   assigned through assign(first, 0, npos) (0x401d60); second the same
//   with assign(second, 0, npos) inlined (the same
//   steps: share a whole unfrozen buffer, else _Grow and copy). EAX = this.
// GetSecond (0x005c4820, was Sound_sub_5c4820): EAX = this + 0x10 (4
//   bytes; the nop padding after it takes the Detours jump).
// operator< (0x005c4830) (const CLobbyServer& o) ret 4: second < o.second,
//   or equal seconds and first < o.first (std::string::compare inlined:
//   memcmp of the shorter length, then the lengths; a missing text of `o`
//   reads as ""). AL is the result; the upper bytes of EAX are leftovers
//   of the comparisons (callers test AL).
// ~CLobbyServer (0x005c5a70; b2-part2, a start Ghidra missed; only the
//   unwind funclet 0x647692 of GetLobbyServer's local reaches it): second,
//   then first: each erase(0, npos) (split a shared buffer, memmove,
//   _Grow(0, 0) and _Eos) and _Tidy(true) inlined. EAX = 0. EH map
//   0x6837b8: while second is erased (state 1) an exception frees second's
//   buffer (_Tidy_free 0x401d20) and destroys first (~string 0x401b60);
//   while first is erased (state 2) it frees first's buffer.

#include "game/framework/framework_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using framework::CLobbyServer;
using msvc6::String;

S3RE_METHOD(0x005c4830, framework::CLobbyServer::Less);

// Purpose: the order of the Watcom container of lobby servers: by the
// second string, then by the first.
std::uint32_t framework::CLobbyServer::Less(const s3re::game::framework::CLobbyServer* other) {
    if (name != other->name) {
        return name < other->name ? 1 : 0;
    }
    return address < other->address ? 1 : 0;
}

}  // namespace s3re::game
