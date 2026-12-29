// CNetSession's constructor and CloseSession (Dirk\Net.cpp, netb-r17).
// thiscall (ECX = the session). CNetSession is a DirectX::CGameNetSession
// with the game's own members from +0xf8 on (net/net_session_small.cpp).
//
// CNetSession::CNetSession (0x0046f9c0): () -> this: the base
//   CGameNetSession(&application GUID 0x6970f8) 0x5bb410; +0xf8 (the local
//   player's record) and +0xfc = 0, the eight bytes +0x100..+0x107 = 0; the
//   two std::strings +0x108 and +0x118 empty (their allocator bytes, +0x108
//   and +0x118, come from an uninitialized byte of the original's frame:
//   ours writes 0, see below); the sync dictionary at +0x928:
//   WCSkipNonTempBase(3, 8, 0) 0x60b9f0, its +0x7c / +0x80 = 0, then the
//   vtables of WCValSkipListDict<unsigned long, CSyncInfo> (0x657734) and
//   CNetSession (0x657700). EAX: this.
// CNetSession::CloseSession (0x00470170; was Net_sub_470170; callers
//   CConsoleThread::vf04 0x404b60, CConsoleThread::LeaveGame 0x405990 (which
//   returns its EAX) and Menus::CNetThread::LeaveSession 0x461c00): under the game settings' lock
//   (CLock(ReturnThis(&g_gameSettings)) 0x60da00): DebugLog "NET:
//   CloseSession"; GameSettings::Reset 0x433810; +0xf8, +0xfc and the bytes
//   +0x100..+0x107 = 0; the sync dictionary cleared (0x60bd80);
//   CGameNetSession::DPClose 0x5bb950 inside try { } catch
//   (CDirectPlayException* e) { delete e; } (0x470234: slot 0 with 1 when
//   not null); other exceptions go on (~CLock on the unwind). EAX:
//   ~CLock's 0x60da20. (The catch was missing in ours until 2026-12-10:
//   a LAN host's New Game, whose Close throws, ended the menus' net thread
//   and left the settings' lock taken.)
// CNetSession::~CNetSession (0x0046fad0): the vtables (CNetSession, then
//   the sync dictionary's WCSkipListBase<..., CSyncInfo> 0x657750); the
//   dictionary: its error hook 0x59f200 when +0x74 is set, clear 0x60bd80,
//   vtable WCExcept 0x655438; the string +0x118 destroyed as the compiler
//   inlines it (split, erase(0, npos), then _Tidy(true) 0x402170), the
//   string +0x108 the same with _Tidy(true) inlined too (operator delete
//   or the reference count decremented, fields zeroed);
//   ~CGameNetSession 0x5bb520. EAX: its.
//
// Known difference (docs/reimplementation_notes.md "Uninitialized stack
// data in general"): the constructor's two allocator bytes (+0x108, +0x118)
// are an uninitialized byte of the original's frame ([esp+0xf]); ours
// stores 0. The byte is never read (MSVC 6 std::string's empty allocator).

#include "game/framework/netsession_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/skip_list.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
void __cdecl NoOp();  // 0x59f200
void* __fastcall ReturnThis(void* self, void*);  // 0x5b6c20
}  // namespace s3re::game

namespace s3re::watcom {
struct SkipNonTempBase;  // watcom/skiplist_base.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr,
                                                const char* where);  // game/graphics/directx_surface.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kSkipNonTempConstruct = 0x0060b9f0;     // WCSkipNonTempBase(probability, levels, dups)
S3RE_CODE_CONSTANT std::uintptr_t kSkipListClear = S3RE_CODE(0x0060bd80, WCSkipNonTempBase_Clear);            // WCSkipNonTempBase::clear (ours)
S3RE_CODE_CONSTANT std::uintptr_t kReturnThis = S3RE_CODE(0x005b6c20, ReturnThis);               // ReturnThis (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);            // Win32::CLock::CLock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestruct = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);             // Win32::CLock::~CLock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSettingsReset = S3RE_CODE(0x00433810, GameSettings_Reset);            // GameSettings::Reset (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDPClose = S3RE_CODE(0x005bb950, DirectX_CGameNetSession_DPClose);                  // DirectX::CGameNetSession::DPClose (ours)
constexpr std::uintptr_t kDebugLog = 0x00428720;
S3RE_CODE_CONSTANT std::uintptr_t kErrorHook = S3RE_CODE(0x0059f200, NoOp);               // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint32_t kSkipListProbability = 3;
constexpr std::uint32_t kSkipListLevels = 8;
constexpr std::uint8_t kFrameAllocatorByte = 0;  // the original's uninitialized frame byte (see above)

// The members of CNetSession the two functions touch.

void MakeEmpty(msvc6::String* s) {
    s->allocator = kFrameAllocatorByte;
    s->ptr = 0;
    s->len = 0;
    s->res = 0;
}

// +0xf8, +0xfc and the eight bytes after them (both functions).
void ResetPlayerFields(net::NetSession* session) {
    session->local_player = nullptr;
    session->remote_player = nullptr;
    std::memset(&session->closed, 0, offsetof(net::NetSession, long_name) - offsetof(net::NetSession, closed));
}

}  // namespace

s3re::game::net::NetSession* __fastcall CNetSession_Construct(net::NetSession* self, void* edx);
void __fastcall CNetSession_CloseSession(net::NetSession* self, void* edx);
using SessionFn = decltype(&CNetSession_CloseSession);

S3RE_HOOK(0x0046f9c0, CNetSession_Construct, decltype(&CNetSession_Construct), Original_CNetSession_Construct, CNetSession_Construct);
void __fastcall CNetSession_Destroy(net::NetSession* self, void* edx);
S3RE_HOOK(0x0046fad0, CNetSession_Destroy, decltype(&CNetSession_Destroy), Original_CNetSession_Destroy, CNetSession_Destroy);
S3RE_HOOK(0x00470170, CNetSession_CloseSession,decltype(&CNetSession_CloseSession), Original_CNetSession_CloseSession,
          CNetSession_CloseSession);

net::NetSession::NetSession() : CGameNetSession(&g_applicationGuid.get()) {
    S3RE_ORIGINAL_VTABLE(this, kCNetSession);
    ResetPlayerFields(this);
    MakeEmpty(&long_name);
    MakeEmpty(&short_name);
    ::new (sync_list.get()) SyncInfoDictionary(kSkipListProbability, kSkipListLevels);
    *sync_list->last.Value() = SyncInfo{};
}

// Purpose: builds the game's network session object (the DirectPlay
// session with the game's GUID, its player names and the sync table).
s3re::game::net::NetSession* __fastcall CNetSession_Construct(net::NetSession* self, void*) {
    return ::new (self) net::NetSession();
}

namespace {

// The inlined destruction of a string member: split, erase(0, npos).
void EraseAll(msvc6::String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
}

}  // namespace

net::NetSession::~NetSession() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCNetSession);
    watcom::DestroyInPlace(sync_list.get());
    EraseAll(&short_name);
    msvc6::String_Tidy(&short_name, nullptr, 1);
    EraseAll(&long_name);
    msvc6::String_Tidy(&long_name, nullptr, 1);
}

// Purpose: destroys the game's network session object (frees the player
// names and the sync table, then the DirectPlay session part).
void __fastcall CNetSession_Destroy(net::NetSession* self, void*) {
    self->NetSession::~NetSession();
}

// Purpose: closes the network session when a multiplayer game is left:
// resets the game settings, forgets the local player and the sync entries
// and closes the DirectPlay session.
namespace {

constexpr const char* kDirectPlayExceptionName = ".PAVCDirectPlayException@DirectX@@";

int CatchDirectPlay(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectPlayExceptionPointer, kDirectPlayExceptionName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// 0x47020b..0x470246: try { DPClose } catch (CDirectPlayException* e)
// { delete e; } (slot 0 with 1, when not null). DPClose rethrows what
// Close or the reconnect throws (the "NET: Close end exception" path; on a
// LAN host after New Game, every time); other exceptions go on.
void CloseDirectPlay(net::NetSession* self) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        self->DPClose();
    } S3RE_CATCH(CatchDirectPlay(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

// CloseSession's work under the lock.
void CloseUnderLock(net::NetSession* self) {
    GameDebugLog(texts::kNetCloseSession);
    g_gameSettings.get().Reset();
    ResetPlayerFields(self);
    self->sync_list->Clear();
    CloseDirectPlay(self);
}

}  // namespace

void __fastcall CNetSession_CloseSession(net::NetSession* self, void*) {
    framework::CLock lock{};  // Win32::CLock (its critical section)
    framework::CCriticalSection* const settings = static_cast<framework::CCriticalSection*>(S3RE_CALL(kReturnThis, ReturnThis)(&g_gameSettings.get(), nullptr));
    lock.Lock(settings);
    // The original's CLock is a C++ local: an exception unwinding out of
    // the body (one that is not a CDirectPlayException*) runs ~CLock, so
    // the settings' lock is released.
    S3RE_TRY {
        CloseUnderLock(self);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

}  // namespace s3re::game
