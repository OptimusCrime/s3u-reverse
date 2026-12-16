// Container helpers of the lobby protocol (the unnamed code after
// Dirk\protocol.cpp): the assignment of a vector of messages, a skip-list
// dictionary's find-or-insert and the removal of an element from two
// Watcom vectors. All thiscall; names are ours. The members they call (the
// message vector's reallocation 0x60a1d0 and copy 0x60b0c0, base_find
// 0x60bab0, base_insert 0x60bbe0) and CPlayerIndex's assignment (0x606ae0)
// are called through their S3.EXE addresses.
//
// The message vector (a Watcom value vector of CLMGeneric, 20 bytes each):
// +0x08 the elements, +0x0c the allocated count, +0x10 the constructed
// count, +0x14 the length (cut by a resize, see protocol_players.cpp:
// 0x60b1c0), +0x18 a value copied by the assignments.
//
// Lobby_MessageVector_Assign_60a2f0 (0x0060a2f0): (other) ret 4: unless the
//   same object: 0x60a1d0(0) (and +0x14 = 0 when that is non-zero and +0x14
//   is above 0; the inlined 0x60b1c0), then 0x60a350's body.
// Lobby_MessageVector_CopyContents_60a350 (0x0060a350): (other) ret 4:
//   0x60b0c0(other) (the elements), +0x18 = other's; +0x14 = other's when
//   +8 (the elements) is set, else 0. EAX = +8. (EAX of 0x60a2f0 on the
//   same object: the caller's leftover; no caller reads either.)
// Lobby_DictFindOrInsert_60a7a0 (0x0060a7a0): (const dword* key) ret 4:
//   +0x78 = *key; node = base_find(&+0x78), or base_insert(&+0x78) when not
//   found; EAX = node - 4 (the value part), or 0 when the insert failed.
// Lobby_DwordVector_RemoveAt_60b1e0 (0x0060b1e0): (index) ret 4: a vector of
//   dwords (+8 data, +0x10 and +0x14 two counts): the elements after index
//   move down one (signed loop, the count re-read each time), then both
//   counts - 1. EAX = the new +0x10.
// Lobby_PlayerIndexVector_RemoveAt_60b220 (0x0060b220): (index) ret 4: the
//   same for a vector of CPlayerIndex (12 bytes): each later element is
//   assigned to the one before (0x606ae0), then the last one is destroyed
//   through its vtable slot 0 (flag 0). EAX = the new +0x10.

#include "game/call.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"
#include "game/net/protocol_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_CopyPart(
    ::s3re::watcom::VectorBase* self, void*,
    const ::s3re::watcom::VectorBase* from);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void*,
                                                    std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
}  // namespace s3re::watcom
namespace s3re::game {
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Assign(s3re::game::lobby_protocol::PlayerIndex* selfPtr, void*,
                                           const s3re::game::lobby_protocol::PlayerIndex* otherPtr);  // game/net/protocol_player_index_copy.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

#pragma pack(push, 1)
// The vector of messages of 0x60a2f0 / 0x60a350.
struct MessageVector {
    std::uint32_t vtable;       // +0x00
    std::uint32_t unk04;        // +0x04
    std::uint32_t elements;     // +0x08
    std::uint32_t allocated;    // +0x0c
    std::uint32_t constructed;  // +0x10
    std::uint32_t length;       // +0x14
    std::uint32_t unk18;        // +0x18 copied by the assignments
};
static_assert(offsetof(MessageVector, length) == 0x14);

// The skip-list dictionary of 0x60a7a0 (a WCSkipNonTempBase and a key slot).
struct ProtocolDict {
    std::uint8_t unknown00[0x78];  // +0x00 the WCSkipNonTempBase
    std::uint32_t lookupKey;       // +0x78 the key of the last lookup
};
static_assert(offsetof(ProtocolDict, lookupKey) == 0x78);

// A Watcom vector as these removals use it.
struct RemovalVector {
    std::uint32_t vtable;        // +0x00
    std::uint32_t unk04;         // +0x04
    std::uint8_t* data;          // +0x08
    std::uint32_t unk0c;         // +0x0c
    std::int32_t count10;        // +0x10 decremented with +0x14
    std::int32_t count;          // +0x14 the element count
};
static_assert(offsetof(RemovalVector, count) == 0x14);
#pragma pack(pop)

constexpr std::uint32_t kPlayerIndexBytes = 12;  // sizeof (Lobby::priv::CPlayerIndex)
constexpr std::uint32_t kValueOffset = 4;        // a node's value lies 4 bytes before what base_find returns

constexpr std::uintptr_t kMessageVectorResize_60a1d0 = 0x0060a1d0;
constexpr std::uintptr_t kMessageVectorCopy_60b0c0 = 0x0060b0c0;
constexpr std::uintptr_t kBaseFind = 0x0060bab0;
constexpr std::uintptr_t kBaseInsert = 0x0060bbe0;
constexpr std::uintptr_t kPlayerIndexAssign = 0x00606ae0;

using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);


std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

MessageVector* Messages(void* self) {
    return static_cast<MessageVector*>(self);
}

RemovalVector* Vector(void* self) {
    return static_cast<RemovalVector*>(self);
}

// 0x60a350's body (also the end of 0x60a2f0).
std::uint32_t CopyMessages(void* self, const void* other) {
    S3RE_CALL(kMessageVectorCopy_60b0c0, watcom::LobbyMessageVector_CopyPart)(
        reinterpret_cast<watcom::VectorBase*>(self), nullptr, reinterpret_cast<const watcom::VectorBase*>(other));
    const MessageVector* const from = static_cast<const MessageVector*>(other);
    Messages(self)->unk18 = from->unk18;
    const std::uint32_t elements = Messages(self)->elements;
    Messages(self)->length = elements != 0 ? from->length : 0;
    return elements;
}

}  // namespace

std::uint32_t __fastcall Lobby_MessageVector_Assign_60a2f0(s3re::watcom::VectorBase* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall Lobby_MessageVector_CopyContents_60a350(s3re::watcom::VectorBase* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall Lobby_DictFindOrInsert_60a7a0(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(void* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall Lobby_PlayerIndexVector_RemoveAt_60b220(void* self, void* edx, std::uint32_t index);

S3RE_HOOK(0x0060a2f0, Lobby_MessageVector_Assign_60a2f0, decltype(&Lobby_MessageVector_Assign_60a2f0), Original_Lobby_MessageVector_Assign_60a2f0, Lobby_MessageVector_Assign_60a2f0);

// Purpose: Assignment of a vector of protocol messages (empties it, then
// copies the other's elements and fields).
std::uint32_t __fastcall Lobby_MessageVector_Assign_60a2f0(watcom::VectorBase* self, void* /*edx*/, std::uint32_t other) {
    if (Address(self) == other) {
        return 0;  // EAX: the caller's leftover in the original (no caller reads it)
    }
    if (S3RE_CALL(kMessageVectorResize_60a1d0, watcom::LobbyMessageVector_BareResize)(
            self, nullptr, 0) != 0 &&
        Messages(self)->length > 0) {
        Messages(self)->length = 0;
    }
    return CopyMessages(self, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(other)));
}

S3RE_HOOK(0x0060a350, Lobby_MessageVector_CopyContents_60a350, decltype(&Lobby_MessageVector_CopyContents_60a350), Original_Lobby_MessageVector_CopyContents_60a350, Lobby_MessageVector_CopyContents_60a350);

// Purpose: Copies another vector of protocol messages into this one (the
// copy constructor's part).
std::uint32_t __fastcall Lobby_MessageVector_CopyContents_60a350(s3re::watcom::VectorBase* self, void* /*edx*/, std::uint32_t other) {
    return CopyMessages(self, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(other)));
}

S3RE_HOOK(0x0060a7a0, Lobby_DictFindOrInsert_60a7a0, This1Fn, Original_Lobby_DictFindOrInsert_60a7a0,
          Lobby_DictFindOrInsert_60a7a0);

// Purpose: The value stored under a key in a protocol dictionary, adding an
// entry for the key when there is none (operator[]).
std::uint32_t __fastcall Lobby_DictFindOrInsert_60a7a0(void* self, void* /*edx*/, std::uint32_t key) {
    ProtocolDict* const dict = static_cast<ProtocolDict*>(self);
    dict->lookupKey = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(key));
    std::uint32_t node =
        S3RE_CALL(kBaseFind, watcom::WCSkipNonTempBase_BaseFind)(self, nullptr, Address(&dict->lookupKey));
    if (node == 0) {
        node =
            S3RE_CALL(kBaseInsert, watcom::WCSkipNonTempBase_BaseInsert)(self, nullptr, Address(&dict->lookupKey));
        if (node == 0) {
            return 0;
        }
    }
    return node - kValueOffset;
}

S3RE_HOOK(0x0060b1e0, Lobby_DwordVector_RemoveAt_60b1e0, This1Fn, Original_Lobby_DwordVector_RemoveAt_60b1e0,
          Lobby_DwordVector_RemoveAt_60b1e0);

// Purpose: Removes the element at an index from a vector of dwords.
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(void* self, void* /*edx*/, std::uint32_t index) {
    RemovalVector* const vector = Vector(self);
    auto* const elements = reinterpret_cast<std::uint32_t*>(vector->data);
    for (auto i = static_cast<std::int32_t>(index); i < vector->count - 1; ++i) {
        elements[i] = elements[i + 1];
    }
    vector->count -= 1;
    vector->count10 -= 1;
    return static_cast<std::uint32_t>(vector->count10);
}

S3RE_HOOK(0x0060b220, Lobby_PlayerIndexVector_RemoveAt_60b220, This1Fn,
          Original_Lobby_PlayerIndexVector_RemoveAt_60b220, Lobby_PlayerIndexVector_RemoveAt_60b220);

// Purpose: Removes the element at an index from a vector of player index
// entries (CPlayerIndex).
std::uint32_t __fastcall Lobby_PlayerIndexVector_RemoveAt_60b220(void* self, void* /*edx*/, std::uint32_t index) {
    RemovalVector* const vector = Vector(self);
    for (auto i = static_cast<std::int32_t>(index); i < vector->count - 1; ++i) {
        std::uint8_t* const element = vector->data + static_cast<std::uint32_t>(i) * kPlayerIndexBytes;
        S3RE_CALL(kPlayerIndexAssign, Lobby_CPlayerIndex_Assign)(reinterpret_cast<s3re::game::lobby_protocol::PlayerIndex*>(element), nullptr, reinterpret_cast<const s3re::game::lobby_protocol::PlayerIndex*>(element + kPlayerIndexBytes));
    }
    void* last = vector->data + static_cast<std::uint32_t>(vector->count - 1) * kPlayerIndexBytes;
    const std::uint32_t destroy = **static_cast<std::uint32_t**>(last);
    reinterpret_cast<This1Fn>(static_cast<std::uintptr_t>(destroy))(last, nullptr, 0);
    vector->count -= 1;
    vector->count10 -= 1;
    return static_cast<std::uint32_t>(vector->count10);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Each case runs one function through the original and through ours on two
// copies of a random buffer (the object at 0, other objects and vector data
// inside), with the vector and dictionary callees and CPlayerIndex's assignment
// replaced by recording stubs and the element destructor by a recording
// function; compared: EAX (relative to the buffer when it points into it),
// the buffers (pointers into them made relative) and the call logs.

namespace {

struct Ops {
    This1Fn assign;
    This1Fn copy;
    This1Fn findOrInsert;
    This1Fn removeDword;
    This1Fn removePlayerIndex;
};

Ops OriginalOps() {
    return {test::AnyFunction(Original_Lobby_MessageVector_Assign_60a2f0), test::AnyFunction(Original_Lobby_MessageVector_CopyContents_60a350), Original_Lobby_DictFindOrInsert_60a7a0,
            Original_Lobby_DwordVector_RemoveAt_60b1e0, Original_Lobby_PlayerIndexVector_RemoveAt_60b220};
}

Ops OurOps() {
    return {test::AnyFunction(&Lobby_MessageVector_Assign_60a2f0), test::AnyFunction(&Lobby_MessageVector_CopyContents_60a350), &Lobby_DictFindOrInsert_60a7a0,
            &Lobby_DwordVector_RemoveAt_60b1e0, &Lobby_PlayerIndexVector_RemoveAt_60b220};
}

constexpr std::size_t kBuffer = 0x400;
constexpr std::size_t kOther = 0x100;  // the other vector
constexpr std::size_t kData = 0x200;   // vector data (up to 0x1c0 bytes)
constexpr std::size_t kVtable = 0x3f0;  // the elements' fake vtable (slot 0)

struct DestroyLog {
    std::uintptr_t base = 0;
    std::vector<std::uint32_t> calls;
};
DestroyLog* g_destroyLog = nullptr;

std::uint32_t __fastcall RecordDestroy(void* self, void* /*edx*/, std::uint32_t flags) {
    g_destroyLog->calls.push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) - g_destroyLog->base));
    g_destroyLog->calls.push_back(flags);
    return 0;
}

void Relativize(std::uint8_t* buffer, std::uint32_t& value) {
    if (value >= Address(buffer) && value < Address(buffer) + kBuffer) {
        value -= Address(buffer);
    }
}

// Sets up the buffer for operation `op`; the pointers it stores are made
// buffer-relative again by Normalize.
void SetUp(test::Context& ctx, std::uint8_t* buffer, int op, std::uint32_t& count) {
    ctx.rng().Fill(buffer, kBuffer);
    if (ctx.rng().Chance(1, 2)) {
        std::memset(buffer + 8, 0, 4);  // no first node
    }
    if (ctx.rng().Chance(1, 3)) {
        std::memset(buffer + 0x14, 0, 4);
    }
    count = ctx.rng().Below(op == 4 ? 30 : 100) + 1;
    if (ctx.rng().Chance(1, 8)) {
        count = 0;
    }
}

void Point(std::uint8_t* buffer, int op, std::uint32_t count) {
    if (op >= 3) {
        RemovalVector* vector = reinterpret_cast<RemovalVector*>(buffer);
        vector->data = buffer + kData;
        vector->count = static_cast<std::int32_t>(count);
        if (op == 4) {
            const std::uint32_t vtable = Address(buffer + kVtable);
            for (std::uint32_t i = 0; i < count && i < 0x1c0 / kPlayerIndexBytes; ++i) {  // noqa-style: offsets
                std::memcpy(buffer + kData + i * kPlayerIndexBytes, &vtable, 4);
            }
            const std::uint32_t destroy = Address(reinterpret_cast<const void*>(&RecordDestroy));
            std::memcpy(buffer + kVtable, &destroy, 4);
        }
    }
}

void Normalize(std::uint8_t* buffer, int op) {
    if (op >= 3) {
        RemovalVector* vector = reinterpret_cast<RemovalVector*>(buffer);
        std::uint32_t data = Address(vector->data);
        Relativize(buffer, data);
        std::memcpy(buffer + 8, &data, 4);
        if (op == 4) {
            for (std::size_t at = kData; at + 4 <= kVtable; at += kPlayerIndexBytes) {
                std::uint32_t value;
                std::memcpy(&value, buffer + at, 4);
                Relativize(buffer, value);
                std::memcpy(buffer + at, &value, 4);
            }
            std::memset(buffer + kVtable, 0, 4);
        }
    }
}

void CompareProtocolLists(test::Context& ctx, const Ops& candidate, int cases) {
    const Ops original = OriginalOps();
    std::vector<std::uint8_t> bufferA(kBuffer), bufferB(kBuffer);
    test::CalleeStubs stubs;
    std::uint32_t seed = 0;
    std::uint8_t* current = nullptr;
    stubs.Install<1, kMessageVectorResize_60a1d0>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return (seed & 1) != 0 ? 0u : seed | 1;
    });
    stubs.Install<1, kMessageVectorCopy_60b0c0>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        // The copy may change the first node (as copying entries does).
        if ((seed & 2) != 0) {
            const std::uint32_t first = (seed & 4) != 0 ? 0u : seed;
            std::memcpy(current + 8, &first, 4);
        }
        return seed ^ 0x55;
    });
    stubs.Install<1, kBaseFind>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return (seed & 8) != 0 ? 0u : Address(current + 0x300);
    });
    stubs.Install<1, kBaseInsert>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return (seed & 16) != 0 ? 0u : Address(current + 0x340);
    });
    stubs.Install<1, kPlayerIndexAssign>([&](game::CGameData*, std::uint32_t self, const std::uint32_t* args) {
        // Copy the 12 bytes, as an assignment would.
        std::memcpy(current + self, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(args[0])),
                    kPlayerIndexBytes);
        return 0u;
    });
    for (int i = 0; i < cases; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(5));
        std::uint32_t count = 0;
        SetUp(ctx, bufferA.data(), op, count);
        bufferB = bufferA;
        Point(bufferA.data(), op, count);
        Point(bufferB.data(), op, count);
        seed = ctx.rng().Next32();
        std::uint32_t argA = 0, argB = 0;
        switch (op) {
            case 0:
            case 1:
                argA = Address(bufferA.data() + (ctx.rng().Chance(1, 8) ? 0 : kOther));
                argB = argA - Address(bufferA.data()) + Address(bufferB.data());
                break;
            case 2:
                argA = Address(bufferA.data() + 0x3e0);
                argB = Address(bufferB.data() + 0x3e0);
                break;
            default:
                argA = argB = count == 0 ? 0 : ctx.rng().Below(count);
                break;
        }
        DestroyLog logA, logB;
        logA.base = Address(bufferA.data());
        logB.base = Address(bufferB.data());

        stubs.SetWorld(reinterpret_cast<game::CGameData*>(bufferA.data()));
        current = bufferA.data();
        g_destroyLog = &logA;
        std::uint32_t ra = 0, rb = 0;
        auto call = [&](const Ops& ops, void* self, std::uint32_t arg) {
            switch (op) {
                case 0: return ops.assign(self, nullptr, arg);
                case 1: return ops.copy(self, nullptr, arg);
                case 2: return ops.findOrInsert(self, nullptr, arg);
                case 3: return ops.removeDword(self, nullptr, arg);
                default: return ops.removePlayerIndex(self, nullptr, arg);
            }
        };
        if (op == 4 && count == 0) {
            continue;  // the original destroys an element before the data
        }
        // Assigning an object to itself: EAX is a leftover, only the state counts.
        const bool sameObject = op == 0 && argA == Address(bufferA.data());
        ra = call(original, bufferA.data(), argA);
        std::vector<test::StubCall> callsA = stubs.Take();
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(bufferB.data()));
        current = bufferB.data();
        g_destroyLog = &logB;
        rb = call(candidate, bufferB.data(), argB);
        if (sameObject) {
            ra = rb = 0;
        }
        std::vector<test::StubCall> callsB = stubs.Take();
        g_destroyLog = nullptr;
        if (ra != rb) {  // equal: the stub's random value, which may look like an address in one of the buffers
            Relativize(bufferA.data(), ra);
            Relativize(bufferB.data(), rb);
        }
        for (int side = 0; side < 2; ++side) {
            std::uint8_t* base = side == 0 ? bufferA.data() : bufferB.data();
            for (test::StubCall& c : side == 0 ? callsA : callsB) {
                for (std::uint32_t& arg : c.args) {
                    Relativize(base, arg);
                }
            }
        }
        Normalize(bufferA.data(), op);
        Normalize(bufferB.data(), op);
        bool same = S3RE_EXPECT_EQ(ra, rb);
        same &= S3RE_EXPECT_MEM_EQ(bufferA.data(), bufferB.data(), kBuffer);
        same &= S3RE_EXPECT_EQ(callsA.size(), callsB.size());
        for (std::size_t c = 0; same && c < callsA.size(); ++c) {
            same &= S3RE_EXPECT(callsA[c] == callsB[c]);
        }
        same &= S3RE_EXPECT(logA.calls == logB.calls);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d count %u arg %u", i, op, count, argA);
            return;
        }
    }
}

std::uint32_t __fastcall WrongRemoveDword(void* self, void* edx, std::uint32_t index) {
    // Wrong: removing the only element decrements the count twice.
    if (Vector(self)->count == 1 && index == 0) {
        Vector(self)->count -= 1;
    }
    return Lobby_DwordVector_RemoveAt_60b1e0(self, edx, index);
}

}  // namespace

S3RE_TEST(LobbyProtocolLists_MatchOriginal) {
    CompareProtocolLists(ctx, OurOps(), 6000);
}

S3RE_TEST(LobbyProtocolLists_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Ops wrong = OurOps();
    wrong.removeDword = &WrongRemoveDword;
    CompareProtocolLists(probe, wrong, 3000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
