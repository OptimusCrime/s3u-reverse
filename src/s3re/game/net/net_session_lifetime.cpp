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

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SkipNonTempBase;  // watcom/skiplist_base.cpp
SkipNonTempBase* __fastcall WCSkipNonTempBase_Construct(SkipNonTempBase* self, void* edx, std::uint32_t probability,
                                                        std::uint32_t levels,
                                                        std::uint32_t allocatorArg);  // watcom/skiplist_base.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr,
                                                const char* where);  // game/graphics/directx_surface.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kGameNetSessionConstruct = S3RE_CODE(0x005bb410, DirectX_CGameNetSession_Construct);  // DirectX::CGameNetSession(value) (ours)
constexpr std::uintptr_t kSkipNonTempConstruct = 0x0060b9f0;     // WCSkipNonTempBase(probability, levels, dups)
S3RE_CODE_CONSTANT std::uintptr_t kSkipListClear = S3RE_CODE(0x0060bd80, WCSkipNonTempBase_Clear);            // WCSkipNonTempBase::clear (ours)
S3RE_CODE_CONSTANT std::uintptr_t kReturnThis = S3RE_CODE(0x005b6c20, ReturnThis);               // ReturnThis (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);            // Win32::CLock::CLock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestruct = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);             // Win32::CLock::~CLock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSettingsReset = S3RE_CODE(0x00433810, GameSettings_Reset);            // GameSettings::Reset (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDPClose = S3RE_CODE(0x005bb950, DirectX_CGameNetSession_DPClose);                  // DirectX::CGameNetSession::DPClose (ours)
constexpr std::uintptr_t kDebugLog = 0x00428720;
S3RE_CODE_CONSTANT std::uintptr_t kErrorHook = S3RE_CODE(0x0059f200, NoOp);               // the Watcom containers' (empty) error hook
S3RE_CODE_CONSTANT std::uintptr_t kGameNetSessionDestruct = S3RE_CODE(0x005bb520, DirectX_CGameNetSession_Destroy);  // DirectX::CGameNetSession::~CGameNetSession (ours)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint32_t kSkipListProbability = 3;
constexpr std::uint32_t kSkipListLevels = 8;
constexpr std::uint32_t kSkipListDuplicates = 0;
constexpr std::uint8_t kFrameAllocatorByte = 0;  // the original's uninitialized frame byte (see above)

#pragma pack(push, 1)
struct EmptyString {  // MSVC 6.0 std::string
    std::uint8_t allocator;
    std::uint8_t pad01[3];  // (not written by the constructor)
    std::uint32_t ptr;
    std::uint32_t len;
    std::uint32_t res;
};
struct SyncDictionary {  // WCValSkipListDict<unsigned long, CNetSession::CSyncInfo>
    std::uint32_t vtable;
    std::uint8_t unk004[0x74 - 0x04];
    std::uint32_t unk074;  // +0x74 when set, the destructor calls the error hook first
    std::uint32_t key;     // +0x78
    std::uint32_t unk07c;
    std::uint32_t unk080;
};
static_assert(offsetof(SyncDictionary, unk07c) == 0x7c);
static_assert(offsetof(SyncDictionary, unk074) == 0x74);
// The members of CNetSession the two functions touch.
struct NetSessionLifetime {
    std::uint32_t vtable;
    std::uint8_t unk004[0xf8 - 0x04];
    std::uint32_t local_player;  // +0xf8
    std::uint32_t unk0fc;
    std::uint8_t flags100[8];    // +0x100 (+0x100: CloseJoining's "closed")
    EmptyString long_name;       // +0x108
    EmptyString short_name;      // +0x118
    std::uint8_t unk128[0x928 - 0x128];
    SyncDictionary sync_list;    // +0x928
};
#pragma pack(pop)
static_assert(sizeof(EmptyString) == 16);
static_assert(offsetof(NetSessionLifetime, local_player) == 0xf8);
static_assert(offsetof(NetSessionLifetime, flags100) == 0x100);
static_assert(offsetof(NetSessionLifetime, long_name) == 0x108);
static_assert(offsetof(NetSessionLifetime, short_name) == 0x118);
static_assert(offsetof(NetSessionLifetime, sync_list) == 0x928);

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Call0(std::uintptr_t function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
std::uint32_t Call1(std::uintptr_t function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
NetSessionLifetime* AsSession(std::uintptr_t self) {
    return reinterpret_cast<NetSessionLifetime*>(self);
}

void MakeEmpty(EmptyString* s) {
    s->allocator = kFrameAllocatorByte;
    s->ptr = 0;
    s->len = 0;
    s->res = 0;
}

// +0xf8, +0xfc and the eight bytes after them (both functions).
void ResetPlayerFields(NetSessionLifetime* session) {
    session->local_player = 0;
    session->unk0fc = 0;
    std::memset(session->flags100, 0, sizeof(session->flags100));
}

}  // namespace

using SessionFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
std::uint32_t __fastcall CNetSession_Construct(std::uintptr_t self, void* edx);
std::uint32_t __fastcall CNetSession_CloseSession(std::uintptr_t self, void* edx);

S3RE_HOOK(0x0046f9c0, CNetSession_Construct, SessionFn, Original_CNetSession_Construct, CNetSession_Construct);
std::uint32_t __fastcall CNetSession_Destroy(std::uintptr_t self, void* edx);
S3RE_HOOK(0x0046fad0, CNetSession_Destroy, SessionFn, Original_CNetSession_Destroy, CNetSession_Destroy);
S3RE_HOOK(0x00470170, CNetSession_CloseSession, SessionFn, Original_CNetSession_CloseSession,
          CNetSession_CloseSession);

// Purpose: builds the game's network session object (the DirectPlay
// session with the game's GUID, its player names and the sync table).
std::uint32_t __fastcall CNetSession_Construct(std::uintptr_t self, void*) {
    Call1(kGameNetSessionConstruct, self, static_cast<std::uint32_t>(g_applicationGuid.address()));
    NetSessionLifetime* const session = AsSession(self);
    ResetPlayerFields(session);
    MakeEmpty(&session->long_name);
    MakeEmpty(&session->short_name);
    S3RE_CALL_AS(kSkipNonTempConstruct, watcom::WCSkipNonTempBase_Construct, Member3)(
        reinterpret_cast<std::uintptr_t>(&session->sync_list), nullptr, kSkipListProbability, kSkipListLevels,
        kSkipListDuplicates);
    session->sync_list.unk07c = 0;
    session->sync_list.unk080 = 0;
    session->sync_list.vtable = vtables::kWCValSkipListDict_ULongSyncInfo;
    session->vtable = vtables::kCNetSession;
    return static_cast<std::uint32_t>(self);
}

namespace {

// The inlined destruction of a string member: split, erase(0, npos).
void EraseAll(EmptyString* s) {
    msvc6::detail::Erase(reinterpret_cast<msvc6::String*>(s), 0, msvc6::detail::Npos());
}

}  // namespace

// Purpose: destroys the game's network session object (frees the player
// names and the sync table, then the DirectPlay session part).
std::uint32_t __fastcall CNetSession_Destroy(std::uintptr_t self, void*) {
    NetSessionLifetime* const session = AsSession(self);
    session->vtable = vtables::kCNetSession;
    SyncDictionary* const sync = &session->sync_list;
    const std::uintptr_t syncAddress = reinterpret_cast<std::uintptr_t>(sync);
    sync->vtable = vtables::kWCSkipListBase_ULongSyncInfo;
    if (sync->unk074 != 0) {
        Call0(kErrorHook, syncAddress);
    }
    Call0(kSkipListClear, syncAddress);
    sync->vtable = vtables::kWCExcept;
    EraseAll(&session->short_name);
    msvc6::String_Tidy(reinterpret_cast<msvc6::String*>(&session->short_name), nullptr, 1);
    EraseAll(&session->long_name);
    msvc6::detail::TidyFreeReturningEax(reinterpret_cast<msvc6::String*>(&session->long_name));
    return Call0(kGameNetSessionDestruct, self);
}

// Purpose: closes the network session when a multiplayer game is left:
// resets the game settings, forgets the local player and the sync entries
// and closes the DirectPlay session.
namespace {

constexpr const char* kDirectPlayExceptionName = ".PAVCDirectPlayException@DirectX@@";

int CatchDirectPlay(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectPlayExceptionPointer, kDirectPlayExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x47020b..0x470246: try { DPClose } catch (CDirectPlayException* e)
// { delete e; } (slot 0 with 1, when not null). DPClose rethrows what
// Close or the reconnect throws (the "NET: Close end exception" path; on a
// LAN host after New Game, every time); other exceptions go on.
void CloseDirectPlay(std::uintptr_t self) {
    void* caught = nullptr;
    __try {
        Call0(kDPClose, self);
    } __except (CatchDirectPlay(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

// CloseSession's work under the lock.
void CloseUnderLock(std::uintptr_t self) {
    GameDebugLog(texts::kNetCloseSession);
    Call0(kSettingsReset, g_gameSettings.address());
    NetSessionLifetime* const session = AsSession(self);
    ResetPlayerFields(session);
    Call0(kSkipListClear, reinterpret_cast<std::uintptr_t>(&session->sync_list));
    CloseDirectPlay(self);
}

}  // namespace

std::uint32_t __fastcall CNetSession_CloseSession(std::uintptr_t self, void*) {
    std::uint32_t lock = 0;  // Win32::CLock (its critical section)
    const std::uintptr_t lockAddress = reinterpret_cast<std::uintptr_t>(&lock);
    const std::uint32_t settings = Call0(kReturnThis, g_gameSettings.address());
    Call1(kLockConstruct, lockAddress, settings);
    // The original's CLock is a C++ local: an exception unwinding out of
    // the body (one that is not a CDirectPlayException*) runs ~CLock, so
    // the settings' lock is released.
    __try {
        CloseUnderLock(self);
    } __finally {
        if (AbnormalTermination()) {
            Call0(kLockDestruct, lockAddress);
        }
    }
    return Call0(kLockDestruct, lockAddress);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kLongNameAllocator = kThis + 0x108;
constexpr std::size_t kShortNameAllocator = kThis + 0x118;

int CompareConstruct(test::Context& ctx, SessionFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kGameNetSessionConstruct, 1>().This<kSkipNonTempConstruct, 3>();
    // The two allocator bytes are masked (the original's are frame bytes).
    const auto call = [](SessionFn fn, std::uintptr_t base) {
        const std::uint32_t eax = fn(base + kThis, nullptr);
        reinterpret_cast<std::uint8_t*>(base)[kLongNameAllocator] = 0;
        reinterpret_cast<std::uint8_t*>(base)[kShortNameAllocator] = 0;
        return eax;
    };
    kit::Compare(
        ctx, "Construct", cases, [](test::Rng&, std::uint8_t*) {},
        [&](std::uintptr_t base, test::Rng&) { return call(Original_CNetSession_Construct, base); },
        [&](std::uintptr_t base, test::Rng&) { return call(ours, base); });
    return ctx.failures() - before;
}

// DPClose throwing (its rethrow after "NET: Close end exception"): both
// must leave the lock (~CLock on the unwind) and let the exception go on.
struct DPCloseFailed {};

enum class DPCloseThrows { No, DirectPlayException, Other };
DPCloseThrows g_dpCloseThrows = DPCloseThrows::No;
constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;  // DirectX::ThrowIfDPFailed(hr, where) stdcall
constexpr std::uint32_t kConnectionLost = 0x887700a0;   // an HRESULT < 0 (DPERR_CONNECTIONLOST)

// DPClose throwing a game CDirectPlayException* (caught by CloseSession)
// or another exception (goes on; ~CLock on the unwind).
std::uint32_t ThrowInDPClose(const kit::Call& call, const std::uint32_t*) {
    if (call.callee == kDPClose) {
        if (g_dpCloseThrows == DPCloseThrows::DirectPlayException) {
            S3RE_CALL(kThrowIfDPFailed, DirectX_ThrowIfDPFailed)(static_cast<std::int32_t>(kConnectionLost),
                                                                 texts::kNetCloseSession.c_str());
        }
        throw DPCloseFailed{};
    }
    return call.callee * 2654435761u ^ call.self;
}

// Runs `fn`; 0xdeadbeef when DPCloseFailed went through it, 0xbadc0de0
// for any other exception.
std::uint32_t CatchingDPCloseFailure(SessionFn fn, std::uintptr_t self) {
    try {
        return fn(self, nullptr);
    } catch (const DPCloseFailed&) {
        return 0xdeadbeefu;
    } catch (...) {  // e.g. a game CDirectPlayException* that was not caught inside
        return 0xbadc0de0u;
    }
}

int CompareCloseSession(test::Context& ctx, SessionFn ours, int cases,
                        DPCloseThrows dpCloseThrows = DPCloseThrows::No) {
    const int before = ctx.failures();
    g_dpCloseThrows = dpCloseThrows;
    kit::Stubs stubs;
    stubs.This<kReturnThis, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestruct, 0>()
        .Cdecl<kDebugLog, 1>()
        .This<kSettingsReset, 0>()
        .This<kSkipListClear, 0>()
        .This<kDPClose, 0>();
    kit::Compare(
        ctx, dpCloseThrows == DPCloseThrows::No ? "CloseSession" : "CloseSession (DPClose throws)", cases,
        [](test::Rng&, std::uint8_t*) {},
        [&](std::uintptr_t base, test::Rng&) {
            return CatchingDPCloseFailure(Original_CNetSession_CloseSession, base + kThis);
        },
        [&](std::uintptr_t base, test::Rng&) { return CatchingDPCloseFailure(ours, base + kThis); }, 0xffffffffu,
        dpCloseThrows == DPCloseThrows::No ? nullptr : &ThrowInDPClose);
    return ctx.failures() - before;
}

constexpr std::size_t kTexts = 0x3100;      // the strings' buffers (0x40 bytes each, the count byte first)
constexpr std::size_t kNewBlocks = 0x3800;  // operator new's blocks (0x80 bytes each)
constexpr std::size_t kNewCount = 0x37fc;   // how many were handed out

// operator new hands out fixed blocks in the buffer; the rest are hashes.
std::uint32_t DestroyEffects(const kit::Call& call, const std::uint32_t*) {
    if (call.callee == kOperatorNew) {
        auto* const count = reinterpret_cast<std::uint32_t*>(kit::Current().base + kNewCount);
        return static_cast<std::uint32_t>(kit::Current().base + kNewBlocks + 0x80 * ((*count)++ % 8));
    }
    return call.callee * 2654435761u ^ call.args[0] ^ call.self * 40503u;
}

// The two strings: null, or a text of up to 0x30 characters with a
// reference count byte (0 / 0xff: unshared, else shared).
void DestroySetup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kNewCount, 0);
    if (r.Chance(1, 2)) {
        kit::Put(b, kThis + 0x928 + 0x74, 0);
    }
    for (int i = 0; i < 2; ++i) {
        const std::size_t string = kThis + 0x108 + 0x10 * i;
        const std::size_t text = kTexts + 0x40 * i;
        if (r.Chance(1, 5)) {
            kit::Put(b, string + 4, 0);
            continue;
        }
        constexpr std::uint8_t kCounts[] = {0, 0xff, 1, 2};
        b[text] = r.Chance(1, 5) ? static_cast<std::uint8_t>(r.Range(0, 255)) : kCounts[r.Range(0, 3)];
        const std::int32_t length = r.Range(0, 0x30);
        for (std::int32_t k = 0; k < length; ++k) {
            b[text + 1 + k] = static_cast<std::uint8_t>(r.Range(1, 255));
        }
        b[text + 1 + length] = 0;
        kit::Link(b, string + 4, text + 1);
        kit::Put(b, string + 8, static_cast<std::uint32_t>(length));
        kit::Put(b, string + 12, static_cast<std::uint32_t>(length + r.Range(0, 8)));
    }
}

int CompareDestroy(test::Context& ctx, SessionFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kErrorHook, 0>()
        .This<kSkipListClear, 0>()
        .This<kGameNetSessionDestruct, 0>()
        .Cdecl<kOperatorNew, 1>()
        .Cdecl<kOperatorDelete, 1>();
    kit::Compare(
        ctx, "Destroy", cases, DestroySetup,
        [&](std::uintptr_t base, test::Rng&) { return Original_CNetSession_Destroy(base + kThis, nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours(base + kThis, nullptr); }, 0xffffffffu, &DestroyEffects);
    return ctx.failures() - before;
}

// Wrong: the second string's buffer is never released.
std::uint32_t __fastcall WrongDestroy(std::uintptr_t self, void* edx) {
    AsSession(self)->long_name.ptr = 0;
    return CNetSession_Destroy(self, edx);
}

// Wrong: leaves the dictionary's +0x80 alone.
std::uint32_t __fastcall WrongConstruct(std::uintptr_t self, void* edx) {
    const std::uint32_t keep = AsSession(self)->sync_list.unk080;
    const std::uint32_t eax = CNetSession_Construct(self, edx);
    AsSession(self)->sync_list.unk080 = keep;
    return eax;
}

// Wrong: skips the last of the eight bytes.
// Without the catch (the bug found 2026-12-10: the menus' net thread
// ended when a LAN host's New Game closed the old session).
std::uint32_t __fastcall CloseSessionNotCatching(std::uintptr_t self, void*) {
    std::uint32_t lock = 0;
    const std::uintptr_t lockAddress = reinterpret_cast<std::uintptr_t>(&lock);
    Call1(kLockConstruct, lockAddress, Call0(kReturnThis, g_gameSettings.address()));
    __try {
        GameDebugLog(texts::kNetCloseSession);
        Call0(kSettingsReset, g_gameSettings.address());
        ResetPlayerFields(AsSession(self));
        Call0(kSkipListClear, reinterpret_cast<std::uintptr_t>(&AsSession(self)->sync_list));
        Call0(kDPClose, self);
    } __finally {
        if (AbnormalTermination()) {
            Call0(kLockDestruct, lockAddress);
        }
    }
    return Call0(kLockDestruct, lockAddress);
}

// Leaves the lock only on the normal path.
std::uint32_t __fastcall CloseSessionKeepingLockOnThrow(std::uintptr_t self, void*) {
    std::uint32_t lock = 0;
    const std::uintptr_t lockAddress = reinterpret_cast<std::uintptr_t>(&lock);
    Call1(kLockConstruct, lockAddress, Call0(kReturnThis, g_gameSettings.address()));
    CloseUnderLock(self);
    return Call0(kLockDestruct, lockAddress);
}

std::uint32_t __fastcall WrongCloseSession(std::uintptr_t self, void* edx) {
    const std::uint8_t keep = AsSession(self)->flags100[7];
    const std::uint32_t eax = CNetSession_CloseSession(self, edx);
    AsSession(self)->flags100[7] = keep;
    return eax;
}

}  // namespace

S3RE_TEST(NetSessionLifetime_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareConstruct(ctx, &CNetSession_Construct, 500), 0);
    S3RE_EXPECT_EQ(CompareCloseSession(ctx, &CNetSession_CloseSession, 500), 0);
    S3RE_EXPECT_EQ(CompareCloseSession(ctx, &CNetSession_CloseSession, 100, DPCloseThrows::DirectPlayException), 0);
    S3RE_EXPECT_EQ(CompareCloseSession(ctx, &CNetSession_CloseSession, 100, DPCloseThrows::Other), 0);
    S3RE_EXPECT_EQ(CompareDestroy(ctx, &CNetSession_Destroy, 3000), 0);
}

S3RE_TEST(NetSessionLifetime_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareConstruct(probe, &WrongConstruct, 200) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(CompareCloseSession(probe2, &WrongCloseSession, 200) > 0);
    test::Context probe4(ctx.name(), 4, /*quiet=*/true);
    S3RE_EXPECT(CompareCloseSession(probe4, &CloseSessionKeepingLockOnThrow, 50, DPCloseThrows::Other) > 0);
    test::Context probe5(ctx.name(), 5, /*quiet=*/true);
    S3RE_EXPECT(CompareCloseSession(probe5, &CloseSessionNotCatching, 50, DPCloseThrows::DirectPlayException) > 0);
    test::Context probe3(ctx.name(), 3, /*quiet=*/true);
    S3RE_EXPECT(CompareDestroy(probe3, &WrongDestroy, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
