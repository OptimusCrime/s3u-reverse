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

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game
namespace s3re::msvc6 {
s3re::game::framework::CRunningSession* __fastcall ScalarDeletingDestructor_4639c0(s3re::game::framework::CRunningSession* self, void*,
                                                          std::uint32_t flags);  // msvc6/deleting_destructors.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);            // msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uintptr_t kBeginNetOperation = 0x00468270;  // CMenuSharedData::BeginNetOperation
constexpr std::uintptr_t kEndNetOperation = 0x004682a0;    // CMenuSharedData::EndNetOperation
constexpr std::uintptr_t kGetLock = 0x004672d0;            // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;      // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;        // Win32::CLock::~CLock
constexpr std::uintptr_t kConnect = 0x005bb810;            // DirectX::CGameNetSession::Connect
constexpr std::uintptr_t kShortcutDestroy = 0x005ba7b0;    // DirectX::CConnectionShortcut::~CConnectionShortcut
constexpr std::uintptr_t kRunningSessionDestroy = 0x004639c0;  // DirectX::CRunningSession destructor (flag)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;      // std::string::~string
constexpr std::uintptr_t kStringAssign = 0x00401d60;       // std::string::assign(x, pos, n)
constexpr std::uintptr_t kStringSplit = 0x004020a0;        // std::string::_Split
constexpr std::uintptr_t kStringGrow = 0x00401f80;         // std::string::_Grow(n, trim) (AL)
constexpr std::uintptr_t kStringEos = 0x00401f60;          // std::string::_Eos(n)
constexpr std::uintptr_t kStringTidy = 0x00402170;         // std::string::_Tidy(built)
constexpr std::uintptr_t kMemmove = 0x0061e860;            // memmove (cdecl)

constexpr std::uint32_t kStatusConnectionOpen = 0x90011;   // status text ids (+0x78)  // raw-ok: text id
constexpr std::uint32_t kStatusSessionSelected = 0x90013;  // raw-ok: text id

}  // namespace

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

// The inlined clear of a vector: the block freed, data, capacity and length
// 0, filled 0 unless it was negative.
void FreeVectorBlock(watcom::VectorBase& v) {
    const std::int32_t filled = v.filled >= 0 ? 0 : v.filled;
    msvc6::GameOperatorDelete(v.data);
    v.data = 0;
    v.filled = filled;
    v.capacity = 0;
    v.length = 0;
}

// The session list: each entry destroyed by `destroy`, then the block.
template <typename Destroy>
void ClearSessions(MenuSharedData* shared, Destroy destroy) {
    watcom::WCValSortedVector<framework::CRunningSession>& sessions = *shared->sessions;
    const std::int32_t filled = sessions.filled >= 0 ? 0 : sessions.filled;
    for (std::int32_t i = 0; i < sessions.filled; ++i) {
        destroy(sessions.Elements() + i);
    }
    msvc6::GameOperatorDelete(sessions.data);
    sessions.data = nullptr;
    sessions.filled = filled;
    sessions.capacity = 0;
    sessions.length = 0;
}

// The pointer vector +0x50: each non-null pointer deleted (slot 0 with 1).
void ClearPointers(MenuSharedData* shared) {
    watcom::WCPtrSortedVector<framework::CPlayer>& pointers = *shared->players;
    for (std::uint32_t i = 0; i < pointers.length; ++i) {
        framework::CPlayer* const object = pointers.At(i);
        delete object;
    }
    FreeVectorBlock(*pointers.Plain());
}

}  // namespace

using OpenConnectionFn = std::uint32_t(__fastcall*)(menus::CNetThread* self, void* edx, msvc6::ObjectBytes<framework::CConnectionShortcut> shortcut);
using SelectSessionFn = std::uint32_t(__fastcall*)(menus::CNetThread* self, void* edx, framework::CRunningSession session);

void __fastcall MenuCNetThread_OpenConnection(menus::CNetThread* self, void* edx, msvc6::ObjectBytes<framework::CConnectionShortcut> shortcut);
void __fastcall MenuCNetThread_SelectSession(menus::CNetThread* self, void* edx, framework::CRunningSession session);

S3RE_HOOK(0x004602d0, MenuCNetThread_OpenConnection,decltype(&MenuCNetThread_OpenConnection), Original_MenuCNetThread_OpenConnection,
          MenuCNetThread_OpenConnection);
S3RE_HOOK(0x00460420, MenuCNetThread_SelectSession,decltype(&MenuCNetThread_SelectSession), Original_MenuCNetThread_SelectSession,
          MenuCNetThread_SelectSession);

// Purpose: Opens the chosen connection (service provider) for the
// multiplayer menus and forgets the sessions listed so far.
void __fastcall MenuCNetThread_OpenConnection(menus::CNetThread* self, void*, msvc6::ObjectBytes<framework::CConnectionShortcut> shortcut) {
    const menus::CNetThread* const thread = self;
    thread->shared->BeginNetOperation(0);
    thread->session->Connect(shortcut.get());
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(thread->shared->GetLock());
    S3RE_TRY {
        MenuSharedData* const shared = thread->shared;
        shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
        ClearSessions(shared, [](framework::CRunningSession* entry) { entry->name.Destroy(); });
        ClearPointers(shared);
        thread->shared->last_error = 0;
        thread->shared->status_text = kStatusConnectionOpen;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 1
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    thread->shared->EndNetOperation(0);
    shortcut->Destroy();
}

// Purpose: Remembers the session the player chose in the multiplayer menu's
// list and forgets the list.
void __fastcall MenuCNetThread_SelectSession(menus::CNetThread* self, void*, framework::CRunningSession session) {
    framework::CLock lock{};
    lock.Lock(self->shared->GetLock());
    S3RE_TRY {
        self->chosen.desc = session.desc;
        self->chosen.name.AssignSubstr(&session.name, 0, g_stringNpos.get());
        MenuSharedData* const shared = self->shared;
        shared->net_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
        ClearSessions(shared, [](framework::CRunningSession* entry) {
            S3RE_CALL(kRunningSessionDestroy, msvc6::ScalarDeletingDestructor_4639c0)(entry, nullptr, 0);
        });
        ClearPointers(shared);
        self->shared->last_error = 0;
        self->shared->status_text = kStatusSessionSelected;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 1
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    // 0x460547..0x4605cb: the argument's string destroyed (inlined ~string).
    msvc6::String& name = session.name;
    (&name)->Split();
    const std::uint32_t npos = g_stringNpos.get();
    const std::uint32_t n = name.len < npos ? name.len : npos;
    if (n > 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(name.ptr, name.ptr + n, name.len - n);
        const std::uint32_t rest = name.len - n;
        if (static_cast<std::uint32_t>((&name)->Grow(rest, 0)) & 0xff) {
            (&name)->Eos(rest);
        }
    }
    name.Tidy(1);
}

}  // namespace s3re::game
