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

#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

#pragma pack(push, 1)
struct PlayerIndex {
    std::uint32_t vtable;    // +0
    std::uint32_t key;       // +4
    std::uint32_t protocol;  // +8 CPlayerProtocol*
};
#pragma pack(pop)
static_assert(sizeof(PlayerIndex) == 12);

constexpr std::uint32_t kProtocolSize = 0x2ac;
constexpr std::int32_t kLineProtocol = 1573;
constexpr std::int32_t kLineAssignProtocol = 1620;

// Member offsets of CPlayerProtocol.
constexpr std::uint32_t kMessages = 0x04;
constexpr std::uint32_t kBlocks = 0x20;
constexpr std::uint32_t kBlocksInner = 0x98;  // kBlocks + 0x78
constexpr std::uint32_t kRefs = 0xc0;
constexpr std::uint32_t kRefsInner = 0x138;  // kRefs + 0x78
constexpr std::uint32_t kSorted1 = 0x140;
constexpr std::uint32_t kSorted2 = 0x15c;
constexpr std::uint32_t kDwords = 0x178;
constexpr std::uint32_t kAcks = 0x1a4;

// The member constructors and copies.
constexpr std::uintptr_t kMessagesConstruct = 0x00609e50;
constexpr std::uintptr_t kMessagesCopy = 0x0060a350;
constexpr std::uintptr_t kBlocksConstruct = 0x00609ed0;
constexpr std::uintptr_t kBlocksInnerConstruct = 0x00609f00;
constexpr std::uintptr_t kDictCopy = 0x0060ba60;
constexpr std::uintptr_t kRefsConstruct = 0x00609f20;
constexpr std::uintptr_t kSortedConstruct = 0x00609f50;
constexpr std::uintptr_t kSortedAssign = 0x00463ab0;
constexpr std::uintptr_t kDwordsCopy = 0x005f3cc0;
constexpr std::uintptr_t kAcksCopy = 0x00609a20;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;

// The unwinding's destructors (FuncInfo 0x68d2b8).
constexpr std::uintptr_t kUnwindMessagesBase = 0x0060a630;  // state 1
constexpr std::uintptr_t kUnwindMessages = 0x00609940;      // 2
constexpr std::uintptr_t kUnwindBlocksBase = 0x00609bb0;    // 3
constexpr std::uintptr_t kUnwindBlocksInner = 0x0060b2d0;   // 4
constexpr std::uintptr_t kUnwindBlocks = 0x00609aa0;        // 5
constexpr std::uintptr_t kUnwindRefsBase = 0x004a6c40;      // 6
constexpr std::uintptr_t kUnwindRefsInner = 0x00428720;     // 7
constexpr std::uintptr_t kUnwindRefs = 0x004a6a40;          // 8
constexpr std::uintptr_t kUnwindSortedBase = 0x005de2d0;    // 9, 11
constexpr std::uintptr_t kUnwindSorted = 0x00457a10;        // 10, 12, 13

using Fn0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);
using ThrowOutOfMemoryFn = void(__fastcall*)(const char* expression, const char* file, std::int32_t line);

void Call0(std::uintptr_t f, std::uintptr_t self) {
    reinterpret_cast<Fn0>(f)(self, nullptr);
}
void Call1(std::uintptr_t f, std::uintptr_t self, std::uint32_t a) {
    reinterpret_cast<Fn1>(f)(self, nullptr, a);
}
void Call2(std::uintptr_t f, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    reinterpret_cast<Fn2>(f)(self, nullptr, a, b);
}
void Call3(std::uintptr_t f, std::uintptr_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    reinterpret_cast<Fn3>(f)(self, nullptr, a, b, c);
}

std::uint32_t Dword(std::uintptr_t at) {
    std::uint32_t v;
    std::memcpy(&v, reinterpret_cast<const void*>(at), 4);
    return v;
}

void CopyBytes(std::uintptr_t to, std::uintptr_t from, std::size_t n) {
    std::memcpy(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(from), n);
}

void PutVtable(std::uintptr_t at, std::uint32_t vtable) {
    std::memcpy(reinterpret_cast<void*>(at), &vtable, 4);
}

// The unwinding from `state` (the original's state numbers) to -1.
void Unwind(int state, std::uintptr_t block) {
    while (state >= 0) {
        switch (state) {
            case 0: msvc6::GameOperatorDelete(reinterpret_cast<void*>(block)); state = -1; break;
            case 1: Call0(kUnwindMessagesBase, block + kMessages); state = 0; break;
            case 2: Call0(kUnwindMessages, block + kMessages); state = 0; break;
            case 3: Call0(kUnwindBlocksBase, block + kBlocks); state = 2; break;
            case 4: Call0(kUnwindBlocksInner, block + kBlocksInner); state = 3; break;
            case 5: Call0(kUnwindBlocks, block + kBlocks); state = 2; break;
            case 6: Call0(kUnwindRefsBase, block + kRefs); state = 5; break;
            case 7: Call0(kUnwindRefsInner, block + kRefsInner); state = 6; break;
            case 8: Call0(kUnwindRefs, block + kRefs); state = 5; break;
            case 9: Call0(kUnwindSortedBase, block + kSorted1); state = 8; break;
            case 10: Call0(kUnwindSorted, block + kSorted1); state = 8; break;
            case 11: Call0(kUnwindSortedBase, block + kSorted2); state = 10; break;
            case 12: Call0(kUnwindSorted, block + kSorted2); state = 10; break;
            default: Call0(kUnwindSorted, block + kDwords); state = 12; break;  // 13
        }
    }
}

// The inlined CPlayerProtocol copy constructor on `block` from `p`.
void CopyProtocol(std::uintptr_t block, std::uintptr_t p) {
    int state = 0;
    bool done = false;
    __try {
        Call2(kMessagesConstruct, block + kMessages, 0, 0);
        state = 1;
        PutVtable(block + kMessages, vtables::kWCValOrderedVector_CLMGeneric);
        Call1(kMessagesCopy, block + kMessages, static_cast<std::uint32_t>(p + kMessages));
        state = 2;
        Call3(kBlocksConstruct, block + kBlocks, Dword(p + 0x88), Dword(p + 0x84), 0);
        state = 3;
        Call0(kBlocksInnerConstruct, block + kBlocksInner);
        state = 4;
        PutVtable(block + kBlocks, vtables::kWCValSkipListDict_UIntMessageBlock);
        Call1(kDictCopy, block + kBlocks, static_cast<std::uint32_t>(p + kBlocks));
        state = 5;
        Call3(kRefsConstruct, block + kRefs, Dword(p + 0x128), Dword(p + 0x124), 0);
        state = 7;
        PutVtable(block + kRefs, vtables::kReferenceDict);
        Call1(kDictCopy, block + kRefs, static_cast<std::uint32_t>(p + kRefs));
        state = 8;
        Call2(kSortedConstruct, block + kSorted1, 0, 0);
        state = 9;
        PutVtable(block + kSorted1, vtables::kWCValSortedVector_uint);
        Call1(kSortedAssign, block + kSorted1, static_cast<std::uint32_t>(p + kSorted1));
        state = 10;
        Call2(kSortedConstruct, block + kSorted2, 0, 0);
        state = 11;
        PutVtable(block + kSorted2, vtables::kWCValSortedVector_uint);
        Call1(kSortedAssign, block + kSorted2, static_cast<std::uint32_t>(p + kSorted2));
        state = 12;
        Call1(kDwordsCopy, block + kDwords, static_cast<std::uint32_t>(p + kDwords));
        state = 13;
        CopyBytes(block + 0x194, p + 0x194, 12);
        CopyBytes(block + 0x1a0, p + 0x1a0, 1);
        Call1(kAcksCopy, block + kAcks, static_cast<std::uint32_t>(p + kAcks));
        CopyBytes(block + 0x244, p + 0x244, 0x29c - 0x244);
        CopyBytes(block + 0x29c, p + 0x29c, 1);
        CopyBytes(block + 0x2a0, p + 0x2a0, 12);
        PutVtable(block, vtables::kCPlayerProtocol);
        done = true;
    } __finally {
        if (!done) {
            Unwind(state, block);
        }
    }
}

}  // namespace

using PlayerIndexCopyFn = void*(__fastcall*)(void* self, void* edx, const void* other);

// Purpose: Copies an entry of the lobby protocol's player index, cloning
// the player's whole protocol state (used when the index vector grows or is
// copied).
void* __fastcall Lobby_CPlayerIndex_Copy(void* selfPtr, void* /*edx*/, const void* otherPtr) {
    auto* self = static_cast<PlayerIndex*>(selfPtr);
    const auto* other = static_cast<const PlayerIndex*>(otherPtr);
    self->key = other->key;
    self->protocol = 0;
    self->vtable = vtables::kCPlayerIndex;
    if (other->protocol == 0) {
        return self;
    }
    void* const block = msvc6::GameOperatorNew(kProtocolSize);
    if (block != nullptr) {
        CopyProtocol(reinterpret_cast<std::uintptr_t>(block), other->protocol);
    }
    self->protocol = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(block));
    if (block == nullptr) {
        reinterpret_cast<ThrowOutOfMemoryFn>(kThrowOutOfMemory)(texts::kLpProtocol.c_str(),
                                                               texts::kProtocolFile.c_str(), kLineProtocol);
    }
    return self;
}

using DeletingFn = void*(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t flags);

// Purpose: Assigns an entry of the lobby protocol's player index: frees the
// player's protocol state and clones the other entry's.
void* __fastcall Lobby_CPlayerIndex_Assign(void* selfPtr, void* /*edx*/, const void* otherPtr) {
    auto* self = static_cast<PlayerIndex*>(selfPtr);
    const auto* other = static_cast<const PlayerIndex*>(otherPtr);
    self->key = other->key;
    if (self->protocol != 0) {
        const auto* vtable = reinterpret_cast<const DeletingFn*>(static_cast<std::uintptr_t>(Dword(self->protocol)));
        vtable[0](self->protocol, nullptr, 1);
    }
    if (other->protocol == 0) {
        return self;
    }
    void* const block = msvc6::GameOperatorNew(kProtocolSize);
    if (block != nullptr) {
        CopyProtocol(reinterpret_cast<std::uintptr_t>(block), other->protocol);
    }
    self->protocol = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(block));
    if (block == nullptr) {
        reinterpret_cast<ThrowOutOfMemoryFn>(kThrowOutOfMemory)(texts::kLpProtocol.c_str(),
                                                               texts::kProtocolFile.c_str(), kLineAssignProtocol);
    }
    return self;
}

S3RE_HOOK(0x00606ae0, Lobby_CPlayerIndex_Assign, PlayerIndexCopyFn, Original_Lobby_CPlayerIndex_Assign,
          Lobby_CPlayerIndex_Assign);

S3RE_HOOK(0x00606630, Lobby_CPlayerIndex_Copy, PlayerIndexCopyFn, Original_Lobby_CPlayerIndex_Copy,
          Lobby_CPlayerIndex_Copy);

// ---------------------------------------------------------------------------
// Tests (test/scene.h), for both: the index entry at scene 0x10 (its old
// protocol a fake object at 0x80 whose slot 0 records, or null), the other at 0x20
// (its protocol at 0x100, 0x2ac random bytes, or null). Every member
// constructor, copy and unwinding destructor is a recording stub; one of the
// first group may throw a SEH exception (the unwinding); operator new may
// fail (the check). Compared: EAX, the scene, the heap (the new block), the
// heap log, the stub calls (ECX and arguments) and the exception.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x10;
constexpr std::size_t kOther = 0x20;
constexpr std::size_t kProtocol = 0x100;
constexpr std::size_t kOldProtocol = 0x80;
constexpr std::uint32_t kThrowCode = 0xE0004444;

std::uintptr_t g_throwAt = 0;  // the stub that raises (0: none)

std::uint32_t MaybeThrow(std::uintptr_t callee) {
    if (callee == g_throwAt) {
        RaiseException(kThrowCode, 0, 0, nullptr);
    }
    return 0;
}

template <int N, std::uintptr_t A>
void InstallThrowing(test::CalleeStubs& stubs) {
    stubs.Install<N, A>([](CGameData*, std::uint32_t, const std::uint32_t*) { return MaybeThrow(A); });
}

void Compare(test::Context& ctx, PlayerIndexCopyFn original, PlayerIndexCopyFn ours, int cases) {
    static const std::uintptr_t kThrowers[] = {kMessagesConstruct, kMessagesCopy,  kBlocksConstruct,
                                               kBlocksInnerConstruct, kDictCopy,   kRefsConstruct,
                                               kSortedConstruct,   kSortedAssign,  kDwordsCopy,
                                               kAcksCopy};
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        rng.Fill(initial.data(), 0x400);
        const bool hasProtocol = !rng.Chance(1, 6);
        const bool hadProtocol = rng.Chance(1, 2);
        const std::uint32_t throwPick = rng.Chance(1, 2) ? 99 : rng.Below(10);
        // A SEH exception from the n-th call of a callee is enough: the
        // first call of the chosen one raises.
        const bool failNew = rng.Chance(1, 10);
        const auto run = [&](PlayerIndexCopyFn f) {
            g_throwAt = throwPick < 10 ? kThrowers[throwPick] : 0;
            test::CalleeStubs stubs;
            InstallThrowing<2, kMessagesConstruct>(stubs);
            InstallThrowing<1, kMessagesCopy>(stubs);
            InstallThrowing<3, kBlocksConstruct>(stubs);
            InstallThrowing<0, kBlocksInnerConstruct>(stubs);
            InstallThrowing<1, kDictCopy>(stubs);
            InstallThrowing<3, kRefsConstruct>(stubs);
            InstallThrowing<2, kSortedConstruct>(stubs);
            InstallThrowing<1, kSortedAssign>(stubs);
            InstallThrowing<1, kDwordsCopy>(stubs);
            InstallThrowing<1, kAcksCopy>(stubs);
            stubs.Install<0, kUnwindMessagesBase>();
            stubs.Install<0, kUnwindMessages>();
            stubs.Install<0, kUnwindBlocksBase>();
            stubs.Install<0, kUnwindBlocksInner>();
            stubs.Install<0, kUnwindBlocks>();
            stubs.Install<0, kUnwindRefsBase>();
            stubs.Install<0, kUnwindRefsInner>();
            stubs.Install<0, kUnwindRefs>();
            stubs.Install<0, kUnwindSortedBase>();
            stubs.Install<0, kUnwindSorted>();
            stubs.Install<1, kThrowOutOfMemory>([](CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                RaiseException(kThrowCode + 1, 0, 0, nullptr);
                return 0;
            });
            test::scene::RunOptions options;
            options.failAllocation = failNew ? 0 : -1;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    test::scene::Put32(kOther + 8, hasProtocol ? test::scene::SceneAt(kProtocol) : 0);
                    // The old protocol (operator=): a fake object whose slot 0 records, or null.
                    test::scene::Put32(kSelf + 8, hadProtocol ? test::scene::SceneAt(kOldProtocol) : 0);
                    test::scene::Put32(kOldProtocol, test::scene::ThisVtableAddress());
                    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                               f(test::scene::ScenePtr(kSelf), nullptr, test::scene::ScenePtr(kOther)))) -
                           test::scene::SceneAt(0);
                },
                &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        g_throwAt = 0;
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "CPlayerIndex copy", n)) {
            return;
        }
    }
}

// Wrong: the byte +0x29c is not copied.
void* __fastcall WrongCopy(void* self, void* edx, const void* other) {
    Lobby_CPlayerIndex_Copy(self, edx, other);
    const std::uint32_t block = static_cast<PlayerIndex*>(self)->protocol;
    if (block != 0) {
        *reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(block) + 0x29c) ^= 1;
    }
    return self;
}

}  // namespace

S3RE_TEST(LobbyPlayerIndexCopy_MatchOriginal) {
    test::scene::ThisSlot(0, 1);
    Compare(ctx, Original_Lobby_CPlayerIndex_Copy, &Lobby_CPlayerIndex_Copy, 1500);
    Compare(ctx, Original_Lobby_CPlayerIndex_Assign, &Lobby_CPlayerIndex_Assign, 1500);
}

S3RE_TEST(LobbyPlayerIndexCopy_ComparisonDetectsWrongImplementation) {
    test::scene::ThisSlot(0, 1);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_Lobby_CPlayerIndex_Copy, &WrongCopy, 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    Compare(probe2, Original_Lobby_CPlayerIndex_Assign, &Lobby_CPlayerIndex_Copy, 300);
    S3RE_EXPECT(probe2.failures() > 0);
}

}  // namespace s3re::game
