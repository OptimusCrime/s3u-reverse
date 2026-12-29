// Menus::CNetThread's handlers of two menu requests (Dirk\MenuNetThread.cpp,
// wip/net-r16; called by its step, slot 9 0x45f4c0). thiscall; the thread's
// fields in menu_net_thread.cpp (+0x44 the CMenuSharedData, layout in
// net/menu_shared_layout.h; +0x48 the CNetSession; +0x70 the chosen
// DirectX::CRunningSession, its string at +0xc0). Both take their argument
// by value and destroy it at the end.
//
// Menus::CNetThread::OpenConnection (0x004602d0; was Menu_sub_4602d0):
//   (CConnectionShortcut shortcut, 0x40 bytes by value) ret 0x40:
//   BeginNetOperation(0) 0x468270, CGameNetSession::Connect(&shortcut)
//   0x5bb810; then under the shared data's lock (GetLock 0x4672d0, CLock
//   0x60da00 / 0x60da20): net state = kConnectionOpen, the session list
//   (+0x34, 0x60-byte entries) emptied (each entry's string at +0x50
//   destroyed, ~string 0x401b60; the block freed; data, capacity and
//   length 0, filled 0 unless it was negative), the pointer vector +0x50
//   emptied (each non-null pointer deleted through its slot 0 with 1, then
//   the same), last error 0, status text 0x90011; after the lock
//   EndNetOperation(0) 0x4682a0 and ~CConnectionShortcut(&shortcut)
//   0x5ba7b0. EAX: its.
// Menus::CNetThread::SelectSession (0x00460420; was Menu_sub_460420):
//   (CRunningSession session, 0x60 bytes by value) ret 0x60: under the
//   lock: the first 0x50 bytes copied to +0x70, its string (+0xc0) assigned
//   from the argument's (+0x50; assign(x, 0, npos) 0x401d60), net state =
//   kSessionSelected, the session list emptied (each entry destroyed by
//   0x4639c0(0)), the pointer vector emptied, last error 0, status text
//   0x90013; then the argument's string destroyed (the inlined ~string:
//   _Split 0x4020a0, erase(0, npos) with memmove 0x61e860, _Grow(len - n,
//   0) 0x401f80 and on success _Eos 0x401f60, then _Tidy(true) 0x402170).
//   EAX: _Tidy's.
//
// Known difference (as in menu_net_thread.cpp): when Connect throws, the
// original's EH frame destroys the argument; ours doesn't (its string's
// block stays allocated).

#include "game/framework/critical_section.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here.
namespace s3re::game {
}  // namespace s3re::game
namespace s3re::msvc6 {
void* Crt_memmove(void* to, const void* from, std::size_t n);            // msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatusConnectionOpen = 0x90011;   // status text ids (+0x78)  // raw-ok: text id
constexpr std::uint32_t kStatusSessionSelected = 0x90013;  // raw-ok: text id

}  // namespace

void MenuCNetThread_OpenConnection(menus::CNetThread* self, const framework::CConnectionShortcut& shortcut);
void MenuCNetThread_SelectSession(menus::CNetThread* self, const framework::CRunningSession& session);

S3RE_FUNCTION(0x004602d0, MenuCNetThread_OpenConnection);
S3RE_FUNCTION(0x00460420, MenuCNetThread_SelectSession);

// Purpose: Opens the chosen connection (service provider) for the
// multiplayer menus and forgets the sessions listed so far.
void MenuCNetThread_OpenConnection(menus::CNetThread* self, const framework::CConnectionShortcut& shortcut) {
    MenuSharedData* const shared = self->shared;
    shared->BeginNetOperation(0);
    self->session->Connect(shortcut);
    {
        const GameLock locked(shared->GetLock());
        shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
        shared->ForgetSessions();
        shared->last_error = 0;
        shared->status_text = kStatusConnectionOpen;
    }
    shared->EndNetOperation(0);
}

// Purpose: Remembers the session the player chose in the multiplayer menu's
// list and forgets the list.
void MenuCNetThread_SelectSession(menus::CNetThread* self, const framework::CRunningSession& session) {
    MenuSharedData* const shared = self->shared;
    const GameLock locked(shared->GetLock());
    self->chosen = session;
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    shared->ForgetSessions();
    shared->last_error = 0;
    shared->status_text = kStatusSessionSelected;
}

}  // namespace s3re::game
