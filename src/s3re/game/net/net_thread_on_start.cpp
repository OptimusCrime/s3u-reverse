// CNetThread::OnStart (0x0046a710, thread slot 4; Dirk\Net.cpp, b3-part3).
// thiscall, no arguments; EAX not read by Win32::CThread::Execute.
//
// A local WCValSortedVector<int> `ids` (0x4376b0(10, 5), vtable 0x655a0c).
//   InitCrcTable (0x46dc20). +0x98 = the session's local player (0x424580,
//   a folded getter of +0xf8), +0x9c = GameSettings::NetIdOfPlayer(its
//   +8) (0x434ec0). When the settings say host (0x470e00, a folded
//   IsHost): log "NET: Ich bin der TimeServer" (with +0x88), +0xa4 = 1,
//   +0xa0 = 0, the reported player is the local one; otherwise +0xa4 = 0,
//   +0xa0 = CNetSession::RemotePlayer (0x470df0), reported. +0xa8 =
//   NetIdOfPlayer(reported +8).
//   ids = GameSettings::SortedPlayerIdsOfType1 (0x434cd0 into a temporary;
//   unless it is `ids` itself: resize 0x437fe0(0) (result not read), assign
//   0x463ab0); the temporary destroyed (vtable 0x6559f8, 0x414590).
//   For each of the 20 players: +0x23d[i] = 0, +0xe20[i] = timeGetTime()
//   (the import read once). For each index i < ids.length (re-read):
//   operator[]'s index check 0x428ee0 before each of the three uses:
//   +0x23d[id] = 1, +0x268[id] = timeGetTime(), +0x2b8[id] = 0; then the
//   inlined operator[](i) (its out-of-range paths unreachable, left out):
//   +0x251[id] = 0.
//   Two links into the waitable bag's intrusive list (+0xb0; allocator
//   function +0xc0 called with ECX = 8, else operator new(8)): for the
//   local player's +0x2c (0 without one), then for the to-net queue
//   (+0x48): Net_LinkInit(link, &value) (0x473270), WCIsvList::insert
//   (0x60b430), list +8 = link; a failed allocation calls the list's empty
//   error hook (0x59f200, a bare ret).
//   +0x54..+0x87 (13 dwords) zeroed. -record (+0x89): the event file
//   (+0x94) opened for writing with the settings' map path (String18
//   0x431880); else -play (+0x8a): opened for reading, +0x8c = its header
//   value (0x49dec0). +0x308 = by GameSettings::ValueC8 (0x436f70): 1 ->
//   60000, 2 -> 240000, else 30000 (ms; probably the timeout for a silent
//   player). CNetThreadBase::OnStart (0x46a090). With +0x88: log
//   "NET: Spielerzahl: %i" (ids.length). `ids` destroyed inline (vtable
//   0x655a5c, the block freed when there is one, after the empty hook).
//
// EH map 0x675d78: while unwinding, `ids` is destroyed by 0x4143b0 (states
// 0..3) and the temporary by 0x4143b0 (state 1); ours: the C++ objects. The
// states around Net_LinkInit (2, 3) call a folded empty
// function (DebugLog 0x428720, a bare ret in this build) for the link:
// left out; state 4 (the inline destructor) calls 0x423a10.

#include "watcom/isv_slist.h"
#include "game/framework/waitable_bag.h"
#include "game/net/event_file_layout.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "system/clock.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall CNetThreadBase_OnStart(net::NetThreadBase* self, void*);  // game/net/net_thread_base.cpp
}  // namespace s3re::game
namespace s3re::game {
void NoOp();                                                               // game/ai/ai_constant_slots.cpp
s3re::watcom::SLink* __fastcall Net_LinkInit(s3re::watcom::SLink* self, void*, void* const* source);  // game/net/net_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void*,
                                          s3re::watcom::SLink* node);  // game/framework/framework_small.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uint32_t __cdecl StaticInit_7a7a18_470e00();  // msvc6/static_stub_others.cpp
}  // namespace s3re::msvc6
namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kSettingsIsHost = 0x00470e00;     // folded: GameSettings::IsHost of the global settings
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;    // DwordVector_Assign
constexpr std::uintptr_t kLinkInit = 0x00473270;           // Net_LinkInit(&value)
constexpr std::uintptr_t kListInsert = 0x0060b430;         // WCIsvList::insert(link)
constexpr std::uintptr_t kEventFileOpen = 0x0049db10;      // CEventFile::Open(path, mode)
constexpr std::uintptr_t kEventFileHeaderValue = 0x0049dec0;  // GetMemberDword70 (the header's last step)
constexpr std::uintptr_t kNetThreadBaseOnStart = 0x0046a090;  // CNetThreadBase::OnStart

constexpr std::uint32_t kReadMode = 0;            // CEventFile::Open
constexpr std::uint32_t kWriteMode = 1;
constexpr std::uint32_t kTimeoutDefault = 30000;  // ms
constexpr std::uint32_t kTimeout1 = 60000;
constexpr std::uint32_t kTimeout2 = 240000;
constexpr std::size_t kClearedDwords = 13;       // +0x54..+0x87 zeroed

// The CNetThread fields this function touches beyond net::NetThread's names.

std::uint32_t PlayerNetId(const framework::CPlayer* player) {
    return g_gameSettings->NetIdOfPlayer(player->id);
}
// 0x46a749..0x46a7d7: the local player, which player is the time server.
void FindPlayers(NetThread* thread) {
    thread->InitCrcTable();
    thread->local_player = thread->session->LocalPlayer();
    thread->local_index = PlayerNetId(thread->local_player);
    const framework::CPlayer* reported;
    if ((S3RE_CALL(kSettingsIsHost, CNetSession_IsTimeServer)(thread->session, nullptr) & 0xff) != 0) {
        if (thread->debug_log != 0) {
            GameDebugLog(texts::kNetTimeServer);
        }
        reported = thread->local_player;
        thread->is_host = 1;
        thread->host_player = nullptr;
    } else {
        thread->is_host = 0;
        thread->host_player =
            thread->session->RemotePlayer();
        reported = thread->host_player;
    }
    thread->host_index = PlayerNetId(reported);
}

// 0x46a81b..0x46a927: the per-player times and marks.
void ResetPlayers(NetThread* thread, watcom::WCValSortedVector<int>& ids) {
    for (int i = 0; i < net::kNetPlayers; ++i) {
        thread->player_active[i] = 0;
        thread->bad_packet_times[i] = Milliseconds();
    }
    // The library's operator[]: the index check, then the element.
    const auto at = [&](std::uint32_t i) { return ids.Plain()->Index(static_cast<std::int32_t>(i)); };
    for (std::uint32_t i = 0; i < ids.length; ++i) {
        thread->player_active[ids[at(i)]] = 1;
        const std::uint32_t timed = at(i);
        const std::uint32_t time = Milliseconds();
        thread->player_times[ids[timed]] = time;
        thread->player_misses[ids[at(i)]] = 0;
        thread->player_marks[ids[i]] = 0;
    }
}

// 0x46a948..0x46a9f7: one link of the waitable bag's list for `value`.
void AddWaitable(net::NetThread* view, void* value) {
    watcom::IsvSList* const waitables = view->waits.get();
    watcom::SLink* const link = framework::AllocateLink(waitables);
    if (link != nullptr) {
        S3RE_CALL(kLinkInit, Net_LinkInit)(link, nullptr, &value);
    }
    framework::AppendLink(waitables, link);
}

// 0x46aa09..0x46aa5b: the -record / -play event file.
void OpenEventFile(NetThread* thread) {
    if (thread->recording != 0) {
        thread->event_file
            ->Open(g_gameSettings->String18(), kWriteMode);
    } else if (thread->playing != 0) {
        thread->event_file
            ->Open(g_gameSettings->String18(), kReadMode);
        thread->play_last_step = thread->event_file->GetLastStep();
    }
}

std::uint32_t SilenceTimeout() {
    switch (g_gameSettings->ValueC8()) {
        case 1:
            return kTimeout1;
        case 2:
            return kTimeout2;
        default:
            return kTimeoutDefault;
    }
}

}  // namespace

// Purpose: Prepares the in-game network thread when it starts: finds the
// local player and the time server, resets every player's network times,
// makes the thread wait on its player and its message queue, opens the
// -record / -play event file and sets the timeout for silent players.
void __fastcall CNetThread_OnStart(net::NetThread* self, void*) {
    self->NetThread::OnStart();
}

void net::NetThread::OnStart() {
    watcom::WCValSortedVector<int> ids;
    FindPlayers(this);
    // 0x46a7cb..0x46a816: the settings' player ids of type 1.
    watcom::AssignDwordsClamped(&ids, SortedPlayerIds(&g_gameSettings.get()).get());
    ResetPlayers(this, ids);
    AddWaitable(this, framework::CLocalPlayer::WaitableOf(local_player));
    AddWaitable(this, to_net_queue);
    auto* const cleared = &packets_received;  // the 13 counters up to tick_count
    for (std::size_t i = 0; i < kClearedDwords; ++i) {
        cleared[i] = 0;
    }
    OpenEventFile(this);
    silence_timeout = SilenceTimeout();
    S3RE_CALL(kNetThreadBaseOnStart, CNetThreadBase_OnStart)(this, nullptr);
    if (debug_log != 0) {
        GameDebugLog(texts::kNetPlayerCount, ids.length);
    }
}

S3RE_HOOK(0x0046a710, CNetThread_OnStart, decltype(&CNetThread_OnStart), Original_CNetThread_OnStart,
          CNetThread_OnStart);

}  // namespace s3re::game
