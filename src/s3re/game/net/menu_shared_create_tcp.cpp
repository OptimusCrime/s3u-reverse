// CMenuSharedData::RequestCreateSessionTCP (0x00467c80, Dirk\MenuShared.cpp;
// was Menu_sub_467c80; r18-part3). thiscall (gameName, playerName) ret 8;
// the other host path of CGameSetupDialog::OnOk 0x488300.
//
//   Lock 0x467290; builds a std::string from "" (texts::kEmpty) the way the
//   inlined string(const char*) does it: the by-value argument string
//   _Tidy(false) 0x402170; a temporary _Tidy(false) and assign(ptr, n)
//   0x4021c0 with strlen; a second temporary _Tidy(false), assign(temp, 0,
//   -1) 0x401d60; the argument assign(second, 0, npos) 0x401d60; the second
//   _Tidy(true); the first destroyed inline (the reference count byte before
//   its characters: 0 or 0xff -> operator delete 0x61e4ef of the block, else
//   decremented; then ptr, len, res 0).
//   Then a local CTCPConnectionShortcut constructed from that string (ctor
//   0x5bacb0, the string by value, ret 0x10), the shared data's current
//   shortcut +0x7c assigned from the ctor's EAX (operator= 0x5ba9c0), the
//   local destroyed (0x5ba7b0), RequestCreateSession(gameName, playerName)
//   0x467900, Unlock 0x4672b0. EAX: Unlock's.
//
// Known difference (uninitialized stack data, docs/reimplementation_notes.md):
// the by-value string's first dword holds the allocator byte plus three
// uninitialized stack bytes in the original; ours are 0. The constructor
// never reads them. The test masks them.

#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

S3RE_METHOD(0x00467c80, MenuSharedData::RequestCreateSessionTCP);

// Purpose: Hosts a new multiplayer game over TCP/IP: makes a TCP connection
// shortcut (no address: this machine) the current one, then requests the
// session as for the other connection types.
std::uint32_t MenuSharedData::RequestCreateSessionTCP(const msvc6::String* gameName, const msvc6::String* playerName) {
    Lock();
    shortcut = framework::CTCPConnectionShortcut(texts::kEmpty.c_str());
    RequestCreateSession(gameName, playerName);
    return Unlock();
}

}  // namespace s3re::game
