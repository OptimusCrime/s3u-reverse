// Menus::CNetThread::RefreshSessionLists (0x00461f60; was Menu_sub_461f60;
// Dirk\MenuNetThread.cpp, r20-part3): thiscall () ret 0, called by
// Menus::CNetThread::Step 0x45f4c0 (EAX not used). The rows 0x462127 and
// 0x46241f are continuations inside it (after the catch blocks).
//
//   A local session list L (WCValSortedVector<CRunningSession>, 0x462cf0(10,
//   5), vtable 0x657384). Under the shared data's lock: enumerate when the
//   net state (+8) is 2 or 3 (connection open / session selected):
//   - try: EnumSessions 0x5bbd60 on the session (+0x48) with a session
//     description (0x50 bytes: size 0x50, the application GUID 0x6970f8,
//     the password +0xe0's text or "") and flags 0x11; L = the result when
//     it differs (resize(0) 0x463bc0, assign 0x463b80); the result destroyed
//     (vtable 0x6573ec, 0x463730). catch (CDirectPlayException* e): the
//     message "NET: Caught DPlay-Exception " + e->Describe() built and
//     dropped (no log), hr = e's HRESULT (+0x18), e deleted.
//   - Under the lock: last error (+0x6c) = hr, status text (+0x78) =
//     0x90013; error != NetworkError::kNone: LeaveSession 0x461c00(1, 1) and SetNetError 0x468200
//     (hr); the shared session list (+0x34) = L when it differs.
//   Under the lock again, with net state >= 3 and no error flag (+0x70):
//   - state 3: the selected session (+0xcc) looked up in the shared list
//     (its slot 3 (key, 0, &index)); found: `selected` (and with error != NetworkError::kNone the
//     reset below); not found (or the list empty): hr = 0x88770136
//     (DPERR_SESSIONLOST) and the reset: the selected session = a fresh
//     description (Init_5bb040 0x5bb040; its words 1.. are stack leftovers,
//     see below), its name (+0x11c) = "" , net state 2, last error
//     0x88770136, status text 0x90012.
//   - states 4..: the player vector (+0x50) = GetPlayers 0x5bbfe0(0) when
//     it differs (resize(0) 0x437fe0, assign 0x463ab0); the result
//     destroyed (vtable 0x6573d4, 0x462f10).
//   - otherwise (state < 3 or the error flag): the player vector emptied
//     (each non-null entry deleted through its slot 0 with 1, resize(0)
//     0x429a00, length 0).
//   With `selected`: a local vector V (0x462c70(10, 5), vtable 0x6573bc);
//   a copy D of the selected session (under the lock); try: V = GetPlayers
//   (&D) when it differs; catch (CDirectPlayException* e): hr = its
//   HRESULT, e deleted. Under the lock: the player vector emptied and = V;
//   with error != NetworkError::kNone the reset (a second fresh description). D's name destroyed,
//   V destroyed (vtable 0x6573a8, 0x462eb0).
//   L destroyed (vtable 0x65739c; the empty hook 0x59f200, each of its
//   `filled` elements (0x60 bytes) 0x4639c0(0), its block deleted).
//
// Uninitialized stack data: the fresh descriptions' words 1..19 are left
// by Init_5bb040 as they were. The first one lies over the enumeration's
// description (words 4.. of it); ours keeps the same overlap in a zeroed
// frame area, the second one is zeros (known difference: the original
// copies its caller's leftovers into the selected session +0xd0..+0x11b).
// Other exceptions than CDirectPlayException don't
// destroy L, V and D (no unwinding; known difference).

#include "containers/vector.h"
#include "game/framework/directx_input_layout.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/network_error.h"
#include "game/globals.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/net_session_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/framework/critical_section.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/framework/running_session.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kEnumFlags = 0x11;                // DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_ASYNC
constexpr std::uint32_t kStatusSessionsListed = 0x90013;  // raw-ok: text id
constexpr std::uint32_t kStatusSessionLost = 0x90012;     // raw-ok: text id

using SessionVector = containers::SortedVector<framework::CRunningSession>;
using PlayerVector = containers::SortedPointerVector<framework::CPlayer>;

using framework::CRunningSession;
using framework::NetworkError;
using framework::SessionDescription;
using Member1 = std::uint32_t (*)(std::uint32_t, std::uint32_t a);
using Member3 = std::uint32_t (*)(std::uint32_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);

// 0x461fe4..0x46209d: the enumeration (the try block); the error from the catch.
NetworkError EnumerateSessions(const menus::CNetThread* thread, SessionDescription* desc, SessionVector* list) {
    std::memset(desc, 0, sizeof(*desc));
    desc->size = sizeof(*desc);
    desc->application = g_applicationGuid.get();
    desc->password = thread->password.c_str();
    try {
        *list = thread->session->EnumSessions(*desc, kEnumFlags);
        return NetworkError::kNone;
    } catch (framework::NetworkException* caught) {
        return framework::TakeError(caught);
    }
}

// The reset to "no session selected" (0x462213 / 0x4624a5).
void ResetSelectedSession(MenuSharedData* shared) {
    shared->session = CRunningSession();
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
    shared->last_error = NetworkError::kSessionLost;
    shared->status_text = kStatusSessionLost;
}

// 0x46239a..0x4623fb: the selected session's players (the second try);
// the error from the catch.
void FetchSelectedPlayers(const menus::CNetThread* thread, PlayerVector* players, CRunningSession* copy,
                          NetworkError* error) {
    try {
        *players = thread->session->GetPlayers(copy);
    } catch (framework::NetworkException* caught) {
        *error = framework::TakeError(caught);
    }
}

// 0x46233b..0x46257d: the selected session's players.
void RefreshSelectedPlayers(const menus::CNetThread* thread, NetworkError error) {
    MenuSharedData* const shared = thread->shared;
    CRunningSession selected;
    {
        const GameLock locked(shared->GetLock());
        selected = shared->session;
    }
    PlayerVector players;
    FetchSelectedPlayers(thread, &players, &selected, &error);
    const GameLock locked(shared->GetLock());
    shared->ForgetPlayers();
    shared->players = players;
    if (error != NetworkError::kNone) {
        ResetSelectedSession(shared);
    }
}

}  // namespace

S3RE_METHOD(0x00461f60, menus::CNetThread::RefreshSessionLists);

// Purpose: In the network game menu, refreshes the list of open sessions
// (games) and the players of the selected one for the dialogs, and falls
// back to "no session" when the selected game disappeared.
void menus::CNetThread::RefreshSessionLists() {
    const menus::CNetThread* const thread = this;
    SessionDescription enumerated{};

    SessionVector list;
    NetworkError error = NetworkError::kNone;
    bool enumerate = false;
    bool selected = false;
    {
        const GameLock locked(thread->shared->GetLock());
        const std::int32_t state = thread->shared->net_state;
        enumerate = state == static_cast<std::int32_t>(MenuNetState::kConnectionOpen) ||
                    state == static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    }
    if (enumerate) {
        error = EnumerateSessions(thread, &enumerated, &list);
        const GameLock locked(thread->shared->GetLock());
        MenuSharedData* const shared = thread->shared;
        shared->last_error = error;
        shared->status_text = kStatusSessionsListed;
        if (error != NetworkError::kNone) {
            LeaveSession(1, 1);
            (thread->shared)->SetNetError(error);
        }
        shared->sessions = list;
    }
    {
        const GameLock locked(thread->shared->GetLock());
        MenuSharedData* const shared = thread->shared;
        const std::int32_t state = shared->net_state;
        if (state >= static_cast<std::int32_t>(MenuNetState::kSessionSelected) && shared->error_flag == 0) {
            if (state == static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
                const bool found = shared->sessions.Contains(shared->session);
                if (found) {
                    selected = true;
                    if (error != NetworkError::kNone) {
                        ResetSelectedSession(shared);
                    }
                } else {
                    error = NetworkError::kSessionLost;
                    ResetSelectedSession(shared);
                }
            } else {
                shared->players = thread->session->GetPlayers(nullptr);
            }
        } else {
            shared->ForgetPlayers();
        }
    }
    if (selected) {
        RefreshSelectedPlayers(thread, error);
    }
}  // L destroyed (0x46257d)

}  // namespace s3re::game
