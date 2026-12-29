// Menus::CNetThread::LeaveSession (0x00461c00, Dirk\MenuNetThread.cpp; was
// Menu_sub_461c00; r18-part3). thiscall (state, bool setRequest) ret 8;
// called by Menus::CNetThread::Step (with (1, 1) three times and (1, 0)).
// Name provisional.
//
//   BeginNetOperation(setRequest) 0x468270. The local player's link (+0x4c
//   ? +0x4c + 0x2c : 0) searched in the list +0x54 (base_next 0x60b400
//   from (0, 1), then (link, 0); the list's slot 2 (link + 4, &value)
//   compares); when found, the search repeated for its index and the link
//   taken out (get 0x60b500(index)) and deleted through the list's slot 1.
//   Under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//   0x60da20): net state = state, with setRequest the request too; +0x74 =
//   0; +0x4c = 0; the pointer vector +0x50 resize(0) 0x429a00 and its length
//   0; last error 0; status text 0x90013. Under the lock again: when online
//   (+0x15c) and the lobby manager's (+0x164) state (0x601270, +0xc) is 5:
//   CLobbyManager::ChangeState 0x4520e0(-1, a local CGroup (0x5da750 /
//   ~CGroup 0x5dac50), &string("")) (string("") inlined as in
//   RequestCreateSessionTCP; the string's inlined destructor: _Split
//   0x4020a0, erase via memmove 0x61e860 and _Grow(n, 0) 0x401f80 with the
//   terminator written inline, _Tidy(true) 0x402170).
//   CNetSession::CloseSession 0x470170 on +0x48; EndNetOperation(setRequest)
//   0x4682a0. EAX: its.
//
// Known difference (uninitialized stack data): the strings' allocator byte
// comes from a never-written frame byte in the original (ours 0); never
// read (the empty allocator).

#include "watcom/isv_slist.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct IsvSList;
struct SLink;
}  // namespace s3re::watcom
namespace s3re::game {
}  // namespace s3re::game
namespace s3re::game::ui {
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);  // msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uintptr_t kListNext = 0x0060b400;           // WCIsvSListBase::base_next(link, first)
constexpr std::uintptr_t kListGet = 0x0060b500;            // WCIsvSListBase::get(index)
constexpr std::uintptr_t kMemmove = 0x0061e860;            // memmove (cdecl)

constexpr std::uint32_t kStatusLeft = 0x90013;   // status text id  // raw-ok: text id
constexpr std::uint32_t kCompareSlot = 2;        // the list's slots
constexpr std::uint32_t kDeleteSlot = 1;
constexpr std::uint32_t kManagerInGame = 5;      // the lobby manager's state that is told
constexpr std::uint32_t kNoState = 0xffffffffu;  // ChangeState's first argument

// The index of the link holding `value` in the list, or -1 (0x461c41..;
// the list's slot 2 compares the link's element with `value`).
std::uint32_t FindPlayer(watcom::WCPtrSList<framework::CWin32Waitable>* list, framework::CWin32Waitable* value) {
    std::uint32_t index = 0;
    for (watcom::SLink* link = list->Next(nullptr, 1); link != nullptr; link = list->Next(link, 0), ++index) {
        if (list->Equivalent(&list->ValueOf(link), &value) != 0) {
            return index;
        }
    }
    return 0xffffffffu;
}

framework::CWin32Waitable* PlayerLink(const menus::CNetThread* thread) {
    return framework::CLocalPlayer::WaitableOf(thread->local_player);
}

}  // namespace

using LeaveSessionFn = std::uint32_t(__fastcall*)(menus::CNetThread* self, void* edx, std::uint32_t state,
                                                  std::uint32_t setRequest);

void __fastcall MenuCNetThread_LeaveSession(menus::CNetThread* self, void* edx, std::uint32_t state,
                                                     std::uint32_t setRequest);

S3RE_HOOK(0x00461c00, MenuCNetThread_LeaveSession,decltype(&MenuCNetThread_LeaveSession), Original_MenuCNetThread_LeaveSession,
          MenuCNetThread_LeaveSession);

// Purpose: Probably leaves the multiplayer session from the menus: takes
// the local player out of the list, resets the shared state to `state`,
// tells the lobby when a lobby game was running and closes the session.
void __fastcall MenuCNetThread_LeaveSession(menus::CNetThread* self, void*, std::uint32_t state,
                                                     std::uint32_t setRequest) {
    self->shared->BeginNetOperation(setRequest);
    watcom::WCPtrSList<framework::CWin32Waitable>* const list = self->waits.get();
    if (FindPlayer(list, PlayerLink(self)) != 0xffffffffu) {
        const std::uint32_t index = FindPlayer(list, PlayerLink(self));
        watcom::SLink* const link = list->Get(static_cast<std::int32_t>(index));
        if (link != nullptr) {
            list->DestroyLink(link);
        }
    }

    // 0x461ce3: the shared state.
    {
        framework::CLock lock{};  // Win32::CLock (one dword)
        lock.Lock(self->shared->GetLock());
        S3RE_TRY {
            auto* const shared = self->shared;
            shared->net_state = static_cast<std::int32_t>(state);
            if ((setRequest & 0xff) != 0) {
                shared->requested_state = static_cast<std::int32_t>(state);
            }
            shared->unk074 = 0;
            self->local_player = nullptr;
            shared->players->Plain()->Resize(0);
            shared->players->length = 0;
            shared->last_error = 0;
            shared->status_text = kStatusLeft;
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
                lock.Unlock();
            }
        } S3RE_END;
        lock.Unlock();
    }

    // 0x461d5a: tell the lobby.
    framework::CLock lock{};
    lock.Lock(self->shared->GetLock());
    S3RE_TRY {
        auto* const shared = self->shared;
        if (shared->online != 0 &&
            shared->lobby_manager->GetState() == kManagerInGame) {
            msvc6::String text{};
            text.Tidy(0);
            const char* const empty = texts::kEmpty.c_str();
            msvc6::String chars{};
            chars.Tidy(0);
            (&chars)
                ->AssignChars(empty, static_cast<std::uint32_t>(std::strlen(empty)));
            msvc6::String copy{};
            copy.Tidy(0);
            (&copy)
                ->AssignSubstr(&chars, 0, 0xffffffffu);
            (&text)
                ->AssignSubstr(&copy, 0, g_stringNpos.get());
            copy.Tidy(1);
            chars.Tidy(1);

            msvc6::ObjectBytes<lobby::Group> group;
            const game::lobby::Group* const made = group->ConstructDefault();
            shared->lobby_manager->ChangeState(kNoState, made, &text);
            group->Destroy();

            // 0x461ea2: the string's inlined destructor.
            text.Split();
            const std::uint32_t npos = g_stringNpos.get();
            const std::uint32_t n = text.len < npos ? text.len : npos;
            if (n > 0) {
                S3RE_CALL(kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + n, text.len - n);
                const std::uint32_t rest = text.len - n;
                if ((static_cast<std::uint32_t>(text.Grow(rest, 0)) & 0xff) != 0) {
                    text.len = rest;
                    text.ptr[rest] = 0;
                }
            }
            text.Tidy(1);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 1
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    self->session->CloseSession();
    (self->shared)
        ->EndNetOperation(setRequest);
}

}  // namespace s3re::game
