// Lobby::priv::CPlayerIndex copy constructor (0x00606630, Dirk\protocol.cpp;
// was Lobby::priv::CPlayerIndex::ctor_or_dtor_606630; r18-part7):
// (const CPlayerIndex& other) ret 4. A CPlayerIndex is {vtable 0x65d5ec, +4
// key, +8 CPlayerProtocol*} (protocol_index.cpp).
//
// +4 = other+4, +8 = 0, the vtable. When other+8 is set: operator new(0x2ac)
// and the CPlayerProtocol copy constructor inlined into it (from p =
// other+8; each member's constructor, then the vtables as listed):
//   +4:     WCValOrderedVector<CLMGeneric>: 0x609e50(0, 0), vtable 0x65d518,
//           copy 0x60a350(p+4);
//   +0x20:  WCValSkipListDict<uint, CLMMessageBlock>: 0x609ed0(p+0x88,
//           p+0x84, 0), 0x609f00 on +0x98, vtable 0x65d56c, copy
//           0x60ba60(p+0x20);
//   +0xc0:  WCValSkipListDict<uint, int>: 0x609f20(p+0x128, p+0x124, 0),
//           vtable 0x658778, copy 0x60ba60(p+0xc0);
//   +0x140, +0x15c: WCValSortedVector<uint>: 0x609f50(0, 0), vtable
//           0x6571b8, assigned 0x463ab0(p+...);
//   +0x178: a dword vector copied by 0x5f3cc0(p+0x178);
//   +0x194..+0x19c dwords, the byte +0x1a0, then +0x1a4 copied by
//           0x609a20(p+0x1a4); +0x244..+0x2a8 copied (the byte +0x29c
//           alone); vtable 0x65d564.
// +8 = the new object (null when operator new failed: then the check
// "lpProtocol" fails, ThrowOutOfMemory 0x610960 (line 1573)). EAX = this.
// When a member constructor throws, the original's unwinding (FuncInfo
// 0x68d2b8) destroys the members built so far, in reverse, and frees the
// block (operator delete); ours follows the same state chain in a
// __finally block.
//
// CPlayerIndex::operator= (0x00606ae0, was CPlayerProtocol_606ae0): (const
// CPlayerIndex& other) ret 4: +4 = other+4; the old +8 deleted (its slot 0
// with 1, when set); when other+8 is set the same clone as above (unwinding
// FuncInfo 0x68d398, the same chain) stored in +8, a failed new failing the
// check at line 1620. Without other+8, +8 keeps the deleted pointer. EAX =
// this.

#include "game/framework/virtuals.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "watcom/value_vectors.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void* __fastcall Lobby_MessageVector_CopyContents_60a350(
    s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* other);                                   // game/net/protocol_lists.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
void __cdecl Lobby_DestroyMessageBlockAt4();  // game/framework/forwarding_thunks.cpp (naked)
}  // namespace s3re::game

namespace s3re::game {

namespace {

using lobby_protocol::PlayerIndex;
using lobby_protocol::PlayerProtocol;

constexpr std::uint32_t kProtocolSize = sizeof(PlayerProtocol);
constexpr std::int32_t kLineProtocol = 1573;
constexpr std::int32_t kLineAssignProtocol = 1620;

constexpr std::uintptr_t kMessagesCopy = 0x0060a350;
constexpr std::uintptr_t kDictCopy = 0x0060ba60;
constexpr std::uintptr_t kSortedAssign = 0x00463ab0;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;

}  // namespace

// Purpose: Destructor of a pair of the message block dictionary: the block's
// (0x60b2d0, an adjusting jump to ~CLMMessageBlock; the exceptions' unwinding
// calls it).
void __fastcall Lobby_MessageBlockPair_Destroy(lobby_protocol::MessageBlockPair* self, void* /*edx*/) {
    self->value->Destroy();
}
S3RE_FOLDED(0x0060b2d0, Lobby_DestroyMessageBlockAt4, Lobby_MessageBlockPair_Destroy);

namespace {

// The library's assignments the copy constructors go through.
void CopyMessages(watcom::VectorBase* to, const watcom::VectorBase* from) {
    S3RE_CALL(kMessagesCopy, Lobby_MessageVector_CopyContents_60a350)(to, nullptr, from);
}
void AssignIds(watcom::VectorBase* to, const watcom::VectorBase* from) {
    watcom::IntVectorOf(to)->Assign(from);
}

// A copy of a player's protocol state in a new block (null: no memory).
PlayerProtocol* CloneProtocol(const PlayerProtocol* from) {
    void* const block = msvc6::GameOperatorNew(kProtocolSize);
    if (block == nullptr) {
        return nullptr;
    }
    S3RE_TRY {
        msvc6::ConstructKeepingVtableWordOnThrow(block, [&] { ::new (block) PlayerProtocol(*from); });
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return static_cast<PlayerProtocol*>(block);
}

}  // namespace

// The copy constructor (the original's is inlined in both functions below).
lobby_protocol::PlayerProtocol::PlayerProtocol(const PlayerProtocol& other)
    : sendQueue(other.sendQueue, &CopyMessages),
      sentBlocks(other.sentBlocks),
      sends(other.sends),
      acknowledgedAhead(other.acknowledgedAhead, &AssignIds),
      receivedAhead(other.receivedAhead, &AssignIds),
      pending(other.pending),
      nextReceived(other.nextReceived),
      acknowledgedInOrder(other.acknowledgedInOrder),
      acknowledged(other.acknowledged),
      closeRequested(other.closeRequested),
      blocks(other.blocks),
      record258(other.record258) {
    S3RE_ORIGINAL_VTABLE(this, kCPlayerProtocol);  // the original stores it last
    // The plain fields from pendingBlocks to sentBytes.
    constexpr std::size_t kPlainBytes = offsetof(PlayerProtocol, unk29c) - offsetof(PlayerProtocol, pendingBlocks);
    std::memcpy(&pendingBlocks, &other.pendingBlocks, kPlainBytes);
    unk29c = other.unk29c;
    randomId = other.randomId;
    unk2a4 = other.unk2a4;
    timeout = other.timeout;
}

// Purpose: Copies an entry of the lobby protocol's player index, cloning
// the player's whole protocol state (used when the index vector grows or is
// copied).
lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Copy(lobby_protocol::PlayerIndex* selfPtr, void* /*edx*/, const s3re::game::lobby_protocol::PlayerIndex* otherPtr) {
    return ::new (selfPtr) PlayerIndex(*otherPtr);
}

lobby_protocol::PlayerIndex::PlayerIndex(const PlayerIndex& other) {
    S3RE_ORIGINAL_VTABLE(this, kCPlayerIndex);
    key = other.key;
    protocol = nullptr;
    if (other.protocol == nullptr) {
        return;
    }
    protocol = CloneProtocol(other.protocol);
    if (protocol == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpProtocol.c_str(),
                                                             texts::kProtocolFile.c_str(), kLineProtocol);
    }
}

using DeletingFn = void*(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t flags);

// Purpose: Assigns an entry of the lobby protocol's player index: frees the
// player's protocol state and clones the other entry's.
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Assign(PlayerIndex* self, void* /*edx*/, const s3re::game::lobby_protocol::PlayerIndex* otherPtr) {
    const auto* other = otherPtr;
    self->key = other->key;
    delete self->protocol;
    if (other->protocol == 0) {
        return self;
    }
    self->protocol = CloneProtocol(other->protocol);
    if (self->protocol == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpProtocol.c_str(),
                                                             texts::kProtocolFile.c_str(), kLineAssignProtocol);
    }
    return self;
}

S3RE_HOOK(0x00606ae0, Lobby_CPlayerIndex_Assign, decltype(&Lobby_CPlayerIndex_Assign), Original_Lobby_CPlayerIndex_Assign,
          Lobby_CPlayerIndex_Assign);

using PlayerIndexCopyFn = decltype(&Lobby_CPlayerIndex_Copy);
S3RE_HOOK(0x00606630, Lobby_CPlayerIndex_Copy, PlayerIndexCopyFn, Original_Lobby_CPlayerIndex_Copy,
          Lobby_CPlayerIndex_Copy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h), for both: the index entry at scene 0x10 (its old
// protocol a fake object at 0x80 whose slot 0 records, or null), the other at 0x20
// (its protocol at 0x100, 0x2ac random bytes, or null). Every member
// assignment is a recording stub, one call of which may throw a game
// exception (the unwinding, whose destructors run); operator new may
// fail (the check). Compared: EAX, the scene, the heap (the new block), the
// heap log, the stub calls (ECX and arguments) and the exception.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x10;
constexpr std::size_t kOther = 0x20;
constexpr std::size_t kProtocol = 0x100;
constexpr std::size_t kOldProtocol = 0x80;
constexpr std::size_t kPendingIds = 0x3c0;
constexpr std::uint32_t kThrowCode = 0xE0004444;

std::uintptr_t g_throwAt = 0;  // the stub that throws (0: none)
int g_throwAfter = 0;          // after this many calls of it

std::uint32_t MaybeThrow(std::uintptr_t callee) {
    if (callee == g_throwAt && g_throwAfter-- == 0) {
        lobby_handlers::testing::ThrowGameException();
    }
    return 0;
}

template <int N, std::uintptr_t A>
void InstallThrowing(test::CalleeStubs& stubs) {
    stubs.Install<N, A>([](CGameData*, std::uint32_t, const std::uint32_t*) { return MaybeThrow(A); });
}

void Compare(test::Context& ctx, PlayerIndexCopyFn original, PlayerIndexCopyFn ours, int cases) {
    static const std::uintptr_t kThrowers[] = {kMessagesCopy, kDictCopy, kSortedAssign};
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        rng.Fill(initial.data(), 0x400);
        const bool hasProtocol = !rng.Chance(1, 6);
        const bool hadProtocol = rng.Chance(1, 2);
        const std::uintptr_t thrower = rng.Chance(1, 2) ? 0 : kThrowers[rng.Below(3)];
        const int throwAfter = static_cast<int>(rng.Below(3));  // the dictionaries: 3 calls, the id lists 2
        const bool failNew = rng.Chance(1, 10);
        const std::uint32_t idCapacity = rng.Below(9);
        const std::uint32_t idCount = rng.Below(idCapacity + 1);
        const auto run = [&](PlayerIndexCopyFn f) {
            g_throwAt = thrower;
            g_throwAfter = throwAfter;
            test::CalleeStubs stubs;
            InstallThrowing<1, kMessagesCopy>(stubs);
            InstallThrowing<1, kDictCopy>(stubs);
            InstallThrowing<1, kSortedAssign>(stubs);
            stubs.Install<1, kThrowOutOfMemory>([](CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                RaiseException(kThrowCode + 1, 0, 0, nullptr);
                return 0;
            });
            test::scene::RunOptions options;
            options.failAllocation = failNew ? 0 : -1;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    // The ids waiting for an acknowledgement (copied for real).
                    auto* const from = reinterpret_cast<PlayerProtocol*>(test::scene::ScenePtr(kProtocol));
                    from->pending.data = reinterpret_cast<unsigned*>(test::scene::ScenePtr(kPendingIds));
                    from->pending.capacity = idCapacity;
                    from->pending.filled = static_cast<std::int32_t>(idCount);
                    from->pending.length = idCount;
                    test::scene::Put32(kOther + 8, hasProtocol ? test::scene::SceneAt(kProtocol) : 0);
                    // The old protocol (operator=): a fake object whose slot 0 records, or null.
                    test::scene::Put32(kSelf + 8, hadProtocol ? test::scene::SceneAt(kOldProtocol) : 0);
                    test::scene::Put32(kOldProtocol, test::scene::ThisVtableAddress());
                    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                               f(reinterpret_cast<lobby_protocol::PlayerIndex*>(test::scene::ScenePtr(kSelf)), nullptr, reinterpret_cast<const s3re::game::lobby_protocol::PlayerIndex*>(test::scene::ScenePtr(kOther))))) -
                           test::scene::SceneAt(0);
                },
                &stubs);
        };
        test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        g_throwAt = 0;
        // A throw while `sends` is copied: the original's unwinding (state 7
        // of FuncInfo 0x68d2b8) calls the empty destructor of its pair,
        // which the linker folded with DebugLog 0x428720.
        if (a.caught.threw && thrower == kDictCopy && throwAfter == 1 && a.debugLog.size() == 1) {
            a.debugLog.clear();
        }
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "CPlayerIndex copy", n)) {
            return;
        }
    }
}

// Wrong: the byte +0x29c is not copied.
lobby_protocol::PlayerIndex* __fastcall WrongCopy(PlayerIndex* self, void* edx, const s3re::game::lobby_protocol::PlayerIndex* other) {
    Lobby_CPlayerIndex_Copy(self, edx, other);
    const std::uint32_t block = reinterpret_cast<std::uintptr_t>(self->protocol);
    if (block != 0) {
        *reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(block) + 0x29c) ^= 1;
    }
    return self;
}

}  // namespace

S3RE_TEST(LobbyPlayerIndexCopy_MatchOriginal) {
    test::scene::ThisSlot(0, 1);
    Compare(ctx, test::AnyFunction(Original_Lobby_CPlayerIndex_Copy), test::AnyFunction(&Lobby_CPlayerIndex_Copy), 1500);
    Compare(ctx, test::AnyFunction(Original_Lobby_CPlayerIndex_Assign), test::AnyFunction(&Lobby_CPlayerIndex_Assign), 1500);
}

S3RE_TEST(LobbyPlayerIndexCopy_ComparisonDetectsWrongImplementation) {
    test::scene::ThisSlot(0, 1);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(Original_Lobby_CPlayerIndex_Copy), test::AnyFunction(&WrongCopy), 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    Compare(probe2, test::AnyFunction(Original_Lobby_CPlayerIndex_Assign), test::AnyFunction(&Lobby_CPlayerIndex_Copy), 300);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
