// CNetSession::BecomeHost (0x00470b40, CNetSession slot 7; was
// CNetSession::vf07; Dirk\Net.cpp, wip/r18-part4). thiscall (unused) ret 4.
//
// A local WCValVector<int> (0x4376b0(10, 5), vtable 0x655a0c). When the
// session is closed (+0x100, CloseJoining 0x471510) and this has not run
// yet (+0x101 clear): +0xfc = 0; the game settings' is_host byte (+0x7c)
// set (0x5b7160(1), an identical-code-folded setter); the local assigned
// the settings' player ids of type 1 (0x434cd0 into a temporary; unless it
// is the local itself: resize 0x429a00(0), on success a non-zero length
// set to 0; assign 0x463ab0), the temporary destroyed (vtable 0x6559f8,
// 0x414590); for each id (the length re-read) other than LocalPlayerId()
// (0x434cb0, asked each time): GameSettings::DestroyPlayer(id, 1)
// (0x434a00; marks the setup as type 3). Always: +0x101 = 1. The local
// destroyed the same way. EAX: its destructor's (0x414590).
// Probably DirectPlay's host migration while a game runs: the local player
// becomes the host and the other players are marked as gone.
//
// The inlined operator[] paths for an index outside 0 .. length - 1 are
// left out (unreachable, as in net_thread_min_step.cpp).

#include "game/call.h"
#include "game/framework/directx_drawer.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;       // GameSettings::LocalPlayerId
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorResize = 0x00429a00;
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;
constexpr std::uintptr_t kSetIsHost = 0x005b7160;           // SetMemberByte7CToOne (+0x7c = 1)
constexpr std::uintptr_t kDestroyPlayer = 0x00434a00;       // GameSettings::DestroyPlayer(id, flag)
constexpr std::uint32_t kSetIsHostArgument = 1;  // ignored by the setter
constexpr std::uint32_t kMarkGone = 1;          // DestroyPlayer's flag: SetType(3)

}  // namespace

void __fastcall CNetSession_BecomeHost(net::NetSession* self, void* edx, const std::uint32_t* message);
using BecomeHostFn = decltype(&CNetSession_BecomeHost);

S3RE_HOOK(0x00470b40, CNetSession_BecomeHost, decltype(&CNetSession_BecomeHost), Original_CNetSession_BecomeHost, CNetSession_BecomeHost);

void net::NetSession::OnSessionLost(const std::uint32_t* message) { CNetSession_BecomeHost(this, nullptr, message); }

// Purpose: Probably called when the local player becomes the session's
// host while the game runs: marks the game settings as host and every
// other player as gone (once per session).
void __fastcall CNetSession_BecomeHost(net::NetSession* self, void*, const std::uint32_t* /*message*/) {
    watcom::WCValSortedVector<int> ids;
    if (self->closed != 0 && self->became_host == 0) {
        self->remote_player = nullptr;
        S3RE_CALL(0x005b7160, GameSettings_SetIsHost)(&g_gameSettings.get(), nullptr, kSetIsHostArgument);
        watcom::AssignDwords(&ids, SortedPlayerIds(&g_gameSettings.get()).get());
        for (std::uint32_t i = 0; i < ids.length; ++i) {
            const std::uint32_t local =
                g_gameSettings->LocalPlayerId();
            const auto id = static_cast<std::uint32_t>(ids[i]);
            if (id == local) {
                continue;
            }
            g_gameSettings->DestroyPlayer(id, kMarkGone);
        }
    }
    self->became_host = 1;
}

}  // namespace s3re::game
