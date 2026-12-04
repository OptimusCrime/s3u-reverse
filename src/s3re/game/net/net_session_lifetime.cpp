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
//   returns its EAX) and Menu_sub_461c00): under the game settings' lock
//   (CLock(ReturnThis(&g_gameSettings)) 0x60da00): DebugLog "NET:
//   CloseSession"; GameSettings::Reset 0x433810; +0xf8, +0xfc and the bytes
//   +0x100..+0x107 = 0; the sync dictionary cleared (0x60bd80);
//   CGameNetSession::DPClose 0x5bb950. EAX: ~CLock's 0x60da20.
//
// Known difference (docs/reimplementation_notes.md "Uninitialized stack
// data in general"): the constructor's two allocator bytes (+0x108, +0x118)
// are an uninitialized byte of the original's frame ([esp+0xf]); ours
// stores 0. The byte is never read (MSVC 6 std::string's empty allocator).

#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGameNetSessionConstruct = 0x005bb410;  // DirectX::CGameNetSession(value) (ours)
constexpr std::uintptr_t kSkipNonTempConstruct = 0x0060b9f0;     // WCSkipNonTempBase(probability, levels, dups)
constexpr std::uintptr_t kSkipListClear = 0x0060bd80;            // WCSkipNonTempBase::clear (ours)
constexpr std::uintptr_t kReturnThis = 0x005b6c20;               // ReturnThis (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;            // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestruct = 0x0060da20;             // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kSettingsReset = 0x00433810;            // GameSettings::Reset (ours)
constexpr std::uintptr_t kDPClose = 0x005bb950;                  // DirectX::CGameNetSession::DPClose (ours)
constexpr std::uintptr_t kDebugLog = 0x00428720;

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
    std::uint8_t unk004[0x7c - 0x04];
    std::uint32_t unk07c;
    std::uint32_t unk080;
};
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
static_assert(offsetof(SyncDictionary, unk07c) == 0x7c);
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
    reinterpret_cast<Member3>(kSkipNonTempConstruct)(reinterpret_cast<std::uintptr_t>(&session->sync_list),
                                                     nullptr, kSkipListProbability, kSkipListLevels,
                                                     kSkipListDuplicates);
    session->sync_list.unk07c = 0;
    session->sync_list.unk080 = 0;
    session->sync_list.vtable = vtables::kWCValSkipListDict_ULongSyncInfo;
    session->vtable = vtables::kCNetSession;
    return static_cast<std::uint32_t>(self);
}

// Purpose: closes the network session when a multiplayer game is left:
// resets the game settings, forgets the local player and the sync entries
// and closes the DirectPlay session.
std::uint32_t __fastcall CNetSession_CloseSession(std::uintptr_t self, void*) {
    std::uint32_t lock = 0;  // Win32::CLock (its critical section)
    const std::uint32_t settings = Call0(kReturnThis, g_gameSettings.address());
    Call1(kLockConstruct, reinterpret_cast<std::uintptr_t>(&lock), settings);
    GameDebugLog(texts::kNetCloseSession);
    Call0(kSettingsReset, g_gameSettings.address());
    NetSessionLifetime* const session = AsSession(self);
    ResetPlayerFields(session);
    Call0(kSkipListClear, reinterpret_cast<std::uintptr_t>(&session->sync_list));
    Call0(kDPClose, self);
    return Call0(kLockDestruct, reinterpret_cast<std::uintptr_t>(&lock));
}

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

int CompareCloseSession(test::Context& ctx, SessionFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kReturnThis, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestruct, 0>()
        .Cdecl<kDebugLog, 1>()
        .This<kSettingsReset, 0>()
        .This<kSkipListClear, 0>()
        .This<kDPClose, 0>();
    kit::Compare(
        ctx, "CloseSession", cases, [](test::Rng&, std::uint8_t*) {},
        [&](std::uintptr_t base, test::Rng&) { return Original_CNetSession_CloseSession(base + kThis, nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours(base + kThis, nullptr); });
    return ctx.failures() - before;
}

// Wrong: leaves the dictionary's +0x80 alone.
std::uint32_t __fastcall WrongConstruct(std::uintptr_t self, void* edx) {
    const std::uint32_t keep = AsSession(self)->sync_list.unk080;
    const std::uint32_t eax = CNetSession_Construct(self, edx);
    AsSession(self)->sync_list.unk080 = keep;
    return eax;
}

// Wrong: skips the last of the eight bytes.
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
}

S3RE_TEST(NetSessionLifetime_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareConstruct(probe, &WrongConstruct, 200) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(CompareCloseSession(probe2, &WrongCloseSession, 200) > 0);
}

}  // namespace s3re::game
