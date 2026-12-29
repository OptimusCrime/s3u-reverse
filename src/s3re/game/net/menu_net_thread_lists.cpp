// Menus::CNetThread members that refresh or send lists, and a text getter of
// the FTP transfer object (Dirk\MenuNetThread.cpp, wip/neta-r17). thiscall;
// the thread's fields in menu_net_thread.cpp (+0x44 the CMenuSharedData,
// layout in net/menu_shared_layout.h; +0x48 the CNetSession).
//
// Menus::CNetThread::RefreshConnectionShortcuts (0x00460120) () ret 0:
//   under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//   0x60da20): net state = kIdle; the session's connection list fetched
//   into a local WCValOrderedVector<CConnectionShortcut> (0x46fca0, hidden
//   result; EAX = the vector to copy from); unless that is the shared
//   list (+0x18) itself, the inlined operator=: bare resize 0x463c10(0)
//   (on success a non-zero length set to 0), +4, filled and capacity
//   copied, a block of capacity * 0x40 bytes when the capacity is
//   positive (signed; operator new failing: filled = capacity = 0, then
//   the library's empty error hook 0x59f200, left out), the filled
//   elements copy-constructed (0x5ba5f0; each destination null-checked,
//   filled and the source block re-read), grow copied, length copied when
//   there is a block, else 0. Then the local destroyed (vtable 0x657364;
//   with a block: the empty hook (left out), each filled element's slot 0
//   with 0, the block freed; the root vtable 0x655438), last error 0,
//   status text 0x90010, ~CLock. EAX: ~CLock's.
// Menus::CNetThread::SendTypedKeys (0x00462650; was Menu_sub_462650) ()
//   ret 0: a local WCValOrderedVector<unsigned short> (bare constructor
//   0x462df0(10), grow 5, length 0, vtable 0x657410); under
//   CMenuSharedData::Lock / Unlock (0x467290 / 0x4672b0) the net state and
//   the local player id (GameSettings::LocalPlayerId 0x434cb0); when the
//   state is kJoin or kCreate and the id is not -1: under the lock again,
//   the player's setup (PlayerSetupById 0x435390) gives up its typed keys
//   (TakeTypedKeys 0x49f9d0 into a second local), the local assigned from
//   them unless it is the same vector (bare resize 0x463d30(0), on success
//   a non-zero length set to 0; assign 0x463a10), the second local
//   destroyed (vtable 0x657404, the empty hook left out, its block freed);
//   after the unlock, a non-empty local is sent through the session
//   (CNetSession::SendTypedKeys 0x471ed0). The local destroyed the same way. EAX: operator
//   delete's, or 0 without a block.
// Menu_FtpResponseText (0x004653f0; was Menu_sub_4653f0) (string* result)
//   ret 4: the FTP transfer object's string at +0x94 copied into result
//   (allocator byte: the low byte of `result`; the inlined
//   string(const string&): emptied, then assign(x, 0, npos)). Its caller
//   (Lobby_sub_43d1e0) reads it after the status 0x80072ee3
//   (ERROR_INTERNET_EXTENDED_ERROR), so probably the server's response
//   text. EAX = result.
// Menus::CNetThread::ResetSessions (0x00461a20; was Menu_sub_461a20)
//   (state) ret 4: under the shared data's lock: net state = state, the
//   session list (+0x34) resized to 0 (0x463510) and its length 0, the
//   pointer vector +0x50 emptied (each non-null pointer deleted through its
//   slot 0 with 1; the block freed; data, capacity and length 0, filled 0
//   unless it was negative), +0x74 = 0, last error 0, status text 0x90010;
//   the chosen session (+0xcc) reset from a local CRunningSession made by
//   NetSession::Init_5bb040 (its first 0x50 bytes copied, the string at
//   +0x11c assigned from the local's (0x401d60, assign(x, 0, npos))); the
//   local's string, empty after Init, destroyed inline (nothing to do: no
//   buffer). EAX: ~CLock's.
//   Known difference (uninitialized stack data, docs/reimplementation_notes.md):
//   Init sets only the local's dword +0 and its string, so the original
//   copies 0x4c bytes of its own stack (+4..+0x4f) into the chosen
//   session; ours copies zeros. The menus read the chosen session only
//   after SelectSession 0x460420 overwrites it, so the bytes are never used.
//
// Known difference (as in menu_net_thread_requests.cpp): when a callee
// throws, the original's EH frames destroy the local vectors; ours don't
// (their blocks stay allocated). Only on fatal-error paths.

#include "game/net/ftp_thread_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/framework/running_session.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall ConnectionShortcutVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                             std::uint32_t n);  // watcom/vector_copies.cpp
std::uint32_t __fastcall UShortVectorBareResize(::s3re::watcom::VectorBase* self, void*,
                                                std::uint32_t n);  // watcom/vector_insert.cpp
std::uint32_t __fastcall UShortVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                             const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall RunningSessionVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t n);  // watcom/running_session_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructEmpty(s3re::game::framework::CRunningSession* self, void*);       // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kGetLock = 0x004672d0;          // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;    // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;      // Win32::CLock::~CLock
constexpr std::uintptr_t kSharedLock = 0x00467290;       // CMenuSharedData::Lock
constexpr std::uintptr_t kSharedUnlock = 0x004672b0;     // CMenuSharedData::Unlock
constexpr std::uintptr_t kGetConnections = 0x0046fca0;   // Net_sub_46fca0 (result vector*)
constexpr std::uintptr_t kShortcutResize = 0x00463c10;   // WCBareVectorBase<CConnectionShortcut>::resize
constexpr std::uintptr_t kShortcutCopy = 0x005ba5f0;     // CConnectionShortcut(const CConnectionShortcut&)
constexpr std::uintptr_t kKeysResize = 0x00463d30;       // WCBareVectorBase<unsigned short>::resize
constexpr std::uintptr_t kKeysAssign = 0x00463a10;       // WCValOrderedVector<unsigned short>::Assign
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;    // GameSettings::LocalPlayerId
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;  // GameSettings::PlayerSetupById
constexpr std::uintptr_t kTakeTypedKeys = 0x0049f9d0;    // Dirk::CPlayer::TakeTypedKeys
constexpr std::uintptr_t kSendKeys = 0x00471ed0;         // CNetSession::SendTypedKeys (ours)
constexpr std::uintptr_t kSessionsResize = 0x00463510;   // WCBareVectorBase<CRunningSession>::resize
constexpr std::uintptr_t kStringAssign = 0x00401d60;     // std::string::assign(x, pos, n)

using ShortcutVector = watcom::WCValOrderedVector<framework::CConnectionShortcut>;
using KeyVector = watcom::WCValOrderedVector<unsigned short>;
constexpr std::uint32_t kShortcutBytes = 0x40;
constexpr std::int32_t kNoPlayer = -1;
constexpr std::uint32_t kStatusConnectionsRefreshed = 0x90010;  // raw-ok: text id
constexpr std::uint32_t kFtpTextOffset = 0x94;                  // the FTP transfer object's string
constexpr std::uint32_t kStatusSessionsReset = 0x90010;         // raw-ok: text id

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

// The inlined WCValOrderedVector<CConnectionShortcut>::operator= into the
// shared list (0x460180..0x46023d).
void AssignShortcuts(ShortcutVector* to, const ShortcutVector* from) {
    if (S3RE_CALL(kShortcutResize, watcom::ConnectionShortcutVector_BareResize)(to->Plain(), nullptr, 0) != 0 &&
        to->length != 0) {
        to->length = 0;
    }
    to->exceptions = from->exceptions;
    to->filled = from->filled;
    to->capacity = from->capacity;
    if (static_cast<std::int32_t>(to->capacity) > 0) {
        to->data = static_cast<framework::CConnectionShortcut*>(
            msvc6::GameOperatorNew(to->capacity * sizeof(framework::CConnectionShortcut)));
        if (to->data != nullptr) {
            for (std::int32_t i = 0; i < to->filled; ++i) {
                framework::CConnectionShortcut* const element = to->data + i;
                if (element != nullptr) {
                    element->CopyConstruct(from->data + i);
                }
            }
        } else {
            to->filled = 0;
            to->capacity = 0;  // (then the library's empty error hook 0x59f200)
        }
    } else {
        to->data = nullptr;
    }
    to->grow = from->grow;
    to->length = to->data != nullptr ? from->length : 0;
}

// The pointer vector +0x50 emptied (0x461a77..0x461abd): each non-null
// pointer deleted (slot 0 with 1), then the block.
void ClearPointers(watcom::WCPtrSortedVector<framework::CPlayer>* pointers) {
    for (std::uint32_t i = 0; i < pointers->length; ++i) {
        framework::CPlayer* const object = pointers->At(i);
        delete object;
    }
    const std::int32_t filled = pointers->filled >= 0 ? 0 : pointers->filled;
    msvc6::GameOperatorDelete(pointers->data);
    pointers->filled = filled;
    pointers->data = nullptr;
    pointers->capacity = 0;
    pointers->length = 0;
}

}  // namespace

void __fastcall MenuCNetThread_RefreshConnectionShortcuts(menus::CNetThread* self, void* edx);
void __fastcall MenuCNetThread_SendTypedKeys(menus::CNetThread* self, void* edx);
void __fastcall MenuCNetThread_ResetSessions(menus::CNetThread* self, void* edx, std::uint32_t state);
String* __fastcall Menu_FtpResponseText(s3re::game::menus::CFTPThread* self, void* edx, String* result);

using RefreshFn = std::uint32_t(__fastcall*)(menus::CNetThread* self, void* edx);
using ResetFn = std::uint32_t(__fastcall*)(menus::CNetThread* self, void* edx, std::uint32_t state);

S3RE_HOOK(0x00460120, MenuCNetThread_RefreshConnectionShortcuts,decltype(&MenuCNetThread_RefreshConnectionShortcuts),
          Original_MenuCNetThread_RefreshConnectionShortcuts, MenuCNetThread_RefreshConnectionShortcuts);
S3RE_HOOK(0x00462650, MenuCNetThread_SendTypedKeys,decltype(&MenuCNetThread_SendTypedKeys), Original_MenuCNetThread_SendTypedKeys,
          MenuCNetThread_SendTypedKeys);
S3RE_HOOK(0x00461a20, MenuCNetThread_ResetSessions,decltype(&MenuCNetThread_ResetSessions), Original_MenuCNetThread_ResetSessions,
          MenuCNetThread_ResetSessions);
using TextFn = decltype(&Menu_FtpResponseText);
S3RE_HOOK(0x004653f0, Menu_FtpResponseText, TextFn, Original_Menu_FtpResponseText, Menu_FtpResponseText);

// Purpose: Fetches the list of available connections (DirectPlay service
// providers) for the multiplayer menu and stores it in the shared menu data.
void __fastcall MenuCNetThread_RefreshConnectionShortcuts(menus::CNetThread* self, void*) {
    const menus::CNetThread* const thread = self;
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(thread->shared->GetLock());
    S3RE_TRY {
        thread->shared->net_state = static_cast<std::int32_t>(MenuNetState::kIdle);
        msvc6::ObjectBytes<ShortcutVector> list;  // built by the callee
        const auto* const from =
            watcom::VectorOf<ShortcutVector>(thread->session->GetUsableConnections(list->Plain()));
        ShortcutVector* const to = thread->shared->shortcuts.get();
        if (to != from) {
            AssignShortcuts(to, from);
        }
        watcom::DestroyInPlace(list.get());  // 0x46023d..0x46029b
        thread->shared->last_error = 0;
        thread->shared->status_text = kStatusConnectionsRefreshed;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

// Purpose: While joining or hosting a network game, sends the keys the
// local player typed (in the game setup's chat) through the net session.
void __fastcall MenuCNetThread_SendTypedKeys(menus::CNetThread* self, void*) {
    const menus::CNetThread* const thread = self;
    KeyVector keys;
    thread->shared->Lock();
    const auto state = static_cast<MenuNetState>(thread->shared->net_state);
    const auto player = static_cast<std::int32_t>(g_gameSettings->LocalPlayerId());
    thread->shared->Unlock();
    if ((state == MenuNetState::kJoin || state == MenuNetState::kCreate) && player != kNoPlayer) {
        thread->shared->Lock();
        msvc6::ObjectBytes<KeyVector> typed;  // built by TakeTypedKeys
        auto* setup =
            g_gameSettings->PlayerSetupById(static_cast<std::uint32_t>(player));
        const VectorBase* const from = setup->TakeTypedKeys(typed->Plain());
        if (keys.Plain() != from) {
            if (S3RE_CALL(kKeysResize, watcom::UShortVectorBareResize)(
                    keys.Plain(), nullptr, 0) != 0 &&
                keys.length != 0) {
                keys.length = 0;
            }
            S3RE_CALL(kKeysAssign, watcom::UShortVector_Assign)(
                keys.Plain(), nullptr, from);
        }
        watcom::DestroyInPlace(typed.get());
        thread->shared->Unlock();
        if (keys.length != 0) {
            (thread->session)
                ->SendTypedKeys(keys.Plain());
        }
    }
}

// Purpose: Moves the multiplayer menu's net state to `state` and forgets
// the listed sessions and the chosen one (used by the menu net thread's step
// when a connection or session is closed or fails).
void __fastcall MenuCNetThread_ResetSessions(menus::CNetThread* self, void*, std::uint32_t state) {
    const menus::CNetThread* const thread = self;
    framework::CLock lock{};
    lock.Lock(thread->shared->GetLock());
    S3RE_TRY {
        thread->shared->net_state = static_cast<std::int32_t>(state);
        S3RE_CALL(kSessionsResize, watcom::RunningSessionVector_BareResize)(
            thread->shared->sessions->Plain(), nullptr, 0);
        thread->shared->sessions->length = 0;
        ClearPointers(thread->shared->players.get());
        thread->shared->unk074 = 0;
        thread->shared->last_error = 0;
        thread->shared->status_text = kStatusSessionsReset;
        framework::CRunningSession empty{};  // the bytes the constructor leaves alone: 0 (see the header)
        empty.ConstructEmpty();
        MenuSharedData* const shared = thread->shared;
        shared->session.desc = empty.desc;
        shared->session.name.AssignSubstr(&empty.name, 0, msvc6::detail::Npos());
        // 0x461b12..0x461bd3: the local's string destroyed inline; Init left it
        // without a buffer, so only its fields are zeroed (a local).
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

// Purpose: A copy of the FTP transfer's text, probably the server's last
// response (read when the transfer failed with an extended error).
String* __fastcall Menu_FtpResponseText(s3re::game::menus::CFTPThread* self, void*, String* result) {
    result->allocator = msvc6::AllocatorByteFrom(result);
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    msvc6::String_AssignSubstr(result, nullptr, &self->status, 0, msvc6::detail::Npos());
    return result;
}

}  // namespace s3re::game
