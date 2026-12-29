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
//
// Known difference (uninitialized stack data): the strings' allocator
// bytes come from two never-written frame bytes in the original (ours 0);
// the empty allocator carries no behaviour. CreateLocalPlayer's string
// arguments are compared without that byte.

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
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
std::uint32_t __fastcall Net_CallSession5bb910(s3re::game::framework::CGameNetSession* self, void*);  // 0x470160
}  // namespace s3re::game
namespace s3re::watcom {
struct IsvSList;
struct SLink;
struct VectorBase;
std::uint32_t __fastcall RunningSessionVector_BareResize(s3re::watcom::VectorBase* self, void*, std::uint32_t n);  // 0x463510
s3re::watcom::SLink* __fastcall WCPtrListBase_NewLink(s3re::watcom::IsvSList* self, void*, void* const* value);  // 0x463b50
}  // namespace s3re::watcom

namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kSessionCall = S3RE_CODE(0x00470160, Net_CallSession5bb910);        // Net_CallSession5bb910
S3RE_CODE_CONSTANT std::uintptr_t kNewLink = S3RE_CODE(0x00463b50, WCPtrListBase_NewLink);            // WCPtrListBase::base_new_link
S3RE_CODE_CONSTANT std::uintptr_t kListInsert = S3RE_CODE(0x0060b430, WCIsvList_Insert);         // WCIsvList::insert
S3RE_CODE_CONSTANT std::uintptr_t kSessionsResize = S3RE_CODE(0x00463510, RunningSessionVector_BareResize);     // WCBareVectorBase<CRunningSession>::resize

constexpr std::uint32_t kStatusEntering = 0x90012;  // status text id  // raw-ok: text id
constexpr std::uint32_t kEnterCountdown = 5;

// string("") as the compiler inlined it (0x460eb8..0x460f66).
void MakeEmptyString(msvc6::String& result) {
    std::uint8_t allocator = 0;  // the original's is a never-written frame byte
    result = msvc6::String{};
    result.Tidy(0);
    const char* const empty = texts::kEmpty.c_str();
    msvc6::String chars{};
    chars.Tidy(0);
    chars.AssignChars(empty,
                                                             static_cast<std::uint32_t>(std::strlen(empty)));
    msvc6::String copy;
    const msvc6::String* const made =
        copy.FromSubstr(&chars, 0, 0xffffffffu, &allocator);
    result.AssignSubstr(made, 0, g_stringNpos.get());
    copy.Tidy(1);
    chars.Tidy(1);
}

void DestroyString(msvc6::String& s) {
    s.Erase(0, g_stringNpos.get());
    s.Tidy(1);
}

}  // namespace

using EnterSessionFn = std::uint32_t(__fastcall*)(menus::CNetThread* self, void* edx);

void __fastcall MenuCNetThread_EnterSession(menus::CNetThread* self, void* edx);

S3RE_HOOK(0x00460e80, MenuCNetThread_EnterSession,decltype(&MenuCNetThread_EnterSession), Original_MenuCNetThread_EnterSession,
          MenuCNetThread_EnterSession);

// Purpose: Probably enters the chosen or new multiplayer session from the
// menus: creates the local player, lists it and switches the shared state
// to "create" (host) or "join".
void __fastcall MenuCNetThread_EnterSession(menus::CNetThread* self, void*) {
    self->shared->BeginNetOperation(0);
    self->RefreshConnectionShortcuts();
    S3RE_CALL(kSessionCall, Net_CallSession5bb910)(self->session, nullptr);
    msvc6::String first;
    MakeEmptyString(first);
    msvc6::String second;
    MakeEmptyString(second);
    self->local_player = self->session->CreateLocalPlayer(&second, 0, &first);
    DestroyString(second);
    DestroyString(first);

    // 0x4610a6: the local player into the list.
    void* link = framework::CLocalPlayer::WaitableOf(self->local_player);
    framework::AppendLink(self->waits.get(),
                          S3RE_CALL(kNewLink, watcom::WCPtrListBase_NewLink)(self->waits.get(), nullptr, &link));
    self->poll_countdown = kEnterCountdown;

    // 0x4610e3: the shared state.
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(self->shared->GetLock());
    S3RE_TRY {
        auto* const shared = self->shared;
        shared->net_state = static_cast<std::int32_t>(
            (g_gameSettings.get().IsHost() & 0xff) != 0 ? MenuNetState::kCreate : MenuNetState::kJoin);
        shared->requested_state = shared->net_state;
        S3RE_CALL(kSessionsResize, watcom::RunningSessionVector_BareResize)(shared->sessions->Plain(), nullptr, 0);
        shared->sessions->length = 0;
        watcom::WCPtrSortedVector<framework::CPlayer>& pointers = *shared->players;
        for (std::uint32_t i = 0; i < pointers.length; ++i) {
            framework::CPlayer* const object = pointers.At(i);
            delete object;
        }
        const std::int32_t filled = pointers.filled >= 0 ? 0 : pointers.filled;
        msvc6::GameOperatorDelete(pointers.data);
        pointers.filled = filled;
        pointers.data = nullptr;
        pointers.capacity = 0;
        pointers.length = 0;
        shared->unk074 = self->local_player;
        shared->last_error = 0;
        shared->status_text = kStatusEntering;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 10
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    self->shared->EndNetOperation(0);
}

}  // namespace s3re::game
