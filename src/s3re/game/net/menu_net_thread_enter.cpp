// Menus::CNetThread::EnterSession (0x00460e80, Dirk\MenuNetThread.cpp; was
// Menu_sub_460e80; r18-part3). thiscall (), no stack arguments; called by
// Menus::CNetThread::Step 0x45f478. Name provisional.
//
//   BeginNetOperation(0) 0x468270 on the shared data (+0x44);
//   RefreshConnectionShortcuts 0x460120; Net_CallSession5bb910 0x470160 on
//   the session (+0x48). Two strings, each string("") made the inlined way
//   (_Tidy(false) 0x402170; a temporary _Tidy(false) + assign(ptr, n)
//   0x4021c0 of texts::kEmpty; a second temporary string(first, 0, -1,
//   allocator&) 0x4078a0; assign(second, 0, npos) 0x401d60; both
//   temporaries _Tidy(true)). +0x4c = CNetSession::CreateLocalPlayer
//   0x470250(&second, 0, &first) ret 0xc. Both strings destroyed (erase(0,
//   npos) 0x407b10, _Tidy(true)), the second first. The list +0x54:
//   base_new_link 0x463b50(&(+0x4c ? +0x4c + 0x2c : 0)); a link -> insert
//   0x60b430 and the list's +8 = the link; else the empty hook 0x59f200.
//   +0xf4 = 5. Under the shared data's lock (GetLock 0x4672d0, CLock
//   0x60da00 / 0x60da20): net state = GameSettings::IsHost 0x4318a0 ? 5
//   (create) : 4 (join); the request = the state; the session list
//   resize(0) 0x463510 and its length 0; the pointer vector +0x50 emptied
//   (each non-null pointer deleted through its slot 0 with 1; the block
//   freed; filled 0 unless negative); +0x74 = +0x4c; last error 0; status
//   text 0x90012. EndNetOperation(0) 0x4682a0. EAX: its.
// CreateLocalPlayer's string
// arguments are compared without that byte.

#include "game/framework/critical_section.h"
#include "watcom/isv_slist.h"
#include "game/framework/waitable_bag.h"
#include "game/ui/game_settings_layout.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here.
// The functions called here.
namespace s3re::game {
std::uint32_t Net_CallSession5bb910(s3re::game::framework::CGameNetSession* self);  // 0x470160
}  // namespace s3re::game
namespace s3re::watcom {
struct IsvSList;
struct SLink;
struct VectorBase;
std::uint32_t RunningSessionVector_BareResize(s3re::watcom::VectorBase* self, std::uint32_t n);  // 0x463510
s3re::watcom::SLink* WCPtrListBase_NewLink(s3re::watcom::IsvSList* self, void* const* value);  // 0x463b50
}  // namespace s3re::watcom

namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatusEntering = 0x90012;  // status text id  // raw-ok: text id
constexpr std::uint32_t kEnterCountdown = 5;

}  // namespace

S3RE_METHOD(0x00460e80, menus::CNetThread::EnterSession);

// Purpose: Probably enters the chosen or new multiplayer session from the
// menus: creates the local player, lists it and switches the shared state
// to "create" (host) or "join".
void menus::CNetThread::EnterSession() {
    this->shared->BeginNetOperation(0);
    RefreshConnectionShortcuts();
    Net_CallSession5bb910(session);
    msvc6::String empty(texts::kEmpty.c_str());
    msvc6::String name(empty);
    local_player = session->CreateLocalPlayer(&name, 0, &empty);

    // 0x4610a6: the local player into the list.
    void* link = framework::CLocalPlayer::WaitableOf(local_player);
    framework::AppendLink(waits.get(),
                          watcom::WCPtrListBase_NewLink(waits.get(), &link));
    poll_countdown = kEnterCountdown;

    // 0x4610e3: the shared state.
    {
        const GameLock locked(this->shared->GetLock());
        auto* const shared = this->shared;
        shared->net_state = static_cast<std::int32_t>(
            (g_gameSettings.get().IsHost() & 0xff) != 0 ? MenuNetState::kCreate : MenuNetState::kJoin);
        shared->requested_state = shared->net_state;
        shared->ForgetSessions();
        shared->unk074 = local_player;
        shared->last_error = 0;
        shared->status_text = kStatusEntering;
    }
    this->shared->EndNetOperation(0);
}

}  // namespace s3re::game
