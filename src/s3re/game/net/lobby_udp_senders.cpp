// Lobby::CUDPSession's sender list (Dirk\Lobby.cpp; layout in
// lobby_udp_session.cpp): the addresses the lobby's UDP socket has received
// from, a WCPtrSortedVector<CSocketAddress> at +0x2c (vtable slot 3: the
// sorted vector's base_find_with_index (const T** key, mode, int* index),
// mode 0 an exact lookup, 3 the insertion point). lobby-r16.
//
// AddSender (0x005ee8a0, was Lobby_sub_5ee8a0) (const CSocketAddress*
//   address) ret 4: the argument's stack slot becomes the index (0). When
//   the list is not empty, find(&address, 0, &index); found: on to the
//   lookup. Otherwise a copy: operator new(0x24) and CSocketAddress's copy
//   constructor 0x5ecd50 (when the constructor throws, the block is freed
//   on the way out); none: Win32::ThrowOutOfMemory("lpAddr", Lobby.cpp,
//   2508). Then the insertion point (find(&copy, 3, &index) when the list
//   is not empty, else 0), clamped to 0..length (signed); a full list
//   (length == capacity) grows by its step (+0x18; 0: no insert) through
//   the pointer vector resize 0x437fe0 (0: no insert; no length clamp
//   here); the pointer inserted (at the end: stored unless its address is
//   null; else the last moved up (destination null-checked), the others
//   from length-2 down to the index one up, the pointer stored); length
//   and filled + 1. (A copy that wasn't inserted is leaked, as in the
//   original.) The lookup: index = 0, find(&address, 0, &index) when the
//   list is not empty; found: EAX = the entry at the index, else 0.

#include "game/call.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void* __fastcall Lobby_CSocketAddress_Copy(void* self, void*,
                                           const void* other);  // game/net/lobby_socket_address.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kAddressCopy = 0x005ecd50;       // CSocketAddress(const CSocketAddress&)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kSendersResize = 0x00437fe0;     // watcom::PtrVector::resize_437fe0
constexpr std::uint32_t kSocketAddressBytes = 0x24;
constexpr std::uint32_t kSendersAt = 0x2c;
constexpr std::uint32_t kSlotFindWithIndex = 3;
constexpr std::uint32_t kFindExact = 0;        // AddSender's lookups
constexpr std::uint32_t kFindInsertPoint = 3;  // the insertion point
constexpr std::uint32_t kLineAddSender = 2508;

using FindFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const std::uint32_t* key, std::uint32_t mode,
                                          std::int32_t* index);

VectorBase* Senders(void* session) {
    return reinterpret_cast<VectorBase*>(static_cast<std::uint8_t*>(session) + kSendersAt);
}

std::uint32_t Find(VectorBase* senders, const std::uint32_t* key, std::uint32_t mode, std::int32_t* index) {
    const auto* const vtable = reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(senders->vtable));
    return vtable[kSlotFindWithIndex](senders, nullptr, key, mode, index);
}

int FreeAndPass(void* block) {
    msvc6::GameOperatorDelete(block);
    return EXCEPTION_CONTINUE_SEARCH;
}

// operator new + the copy constructor (the block freed when it throws).
std::uint32_t NewCopy(std::uint32_t address) {
    void* const block = msvc6::GameOperatorNew(kSocketAddressBytes);
    if (block == nullptr) {
        return 0;
    }
    std::uint32_t copy = 0;
    __try {
        copy = static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(S3RE_CALL(kAddressCopy, Lobby_CSocketAddress_Copy)(
                block, nullptr, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(address)))));
    } __finally {
        if (AbnormalTermination()) {
            FreeAndPass(block);
        }
    }
    return copy;
}

// The sorted insert of `entry` (WCPtrSortedVector::insert inlined).
void Insert(VectorBase* senders, std::uint32_t entry) {
    std::int32_t index = 0;
    if (senders->length != 0) {
        Find(senders, &entry, kFindInsertPoint, &index);
    }
    if (index > static_cast<std::int32_t>(senders->length)) {
        index = static_cast<std::int32_t>(senders->length);
    } else if (index < 0) {
        index = 0;
    }
    if (senders->length == senders->capacity) {
        if (senders->grow == 0) {
            return;
        }
        if (S3RE_CALL(kSendersResize, watcom::PtrVector_ResizeClampLength)(
                reinterpret_cast<watcom::PtrVector*>(senders), nullptr, senders->capacity + senders->grow) == 0) {
            return;
        }
    }
    auto* const slots = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(senders->data));
    const auto at = static_cast<std::uint32_t>(index);
    if (at == senders->length) {
        if (slots + at != nullptr) {
            slots[at] = entry;
        }
    } else {
        if (slots + senders->length != nullptr) {
            slots[senders->length] = slots[senders->length - 1];
        }
        for (std::int32_t k = static_cast<std::int32_t>(senders->length) - 2; k >= index; --k) {
            slots[k + 1] = slots[k];
        }
        slots[at] = entry;
    }
    ++senders->length;
    ++senders->filled;
}

}  // namespace

using AddSenderFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t address);
std::uint32_t __fastcall Lobby_CUDPSession_AddSender(void* self, void* edx, std::uint32_t address);
S3RE_HOOK(0x005ee8a0, Lobby_CUDPSession_AddSender, AddSenderFn, Original_Lobby_CUDPSession_AddSender,
          Lobby_CUDPSession_AddSender);

// Purpose: Returns the session's entry for a sender address, adding a copy
// of the address to the sorted sender list first when it is not there yet
// (probably called for each datagram received from a lobby peer).
std::uint32_t __fastcall Lobby_CUDPSession_AddSender(void* self, void* /*edx*/, std::uint32_t address) {
    VectorBase* const senders = Senders(self);
    std::int32_t index = 0;
    const std::uint32_t key = address;
    if (senders->length == 0 || Find(senders, &key, kFindExact, &index) == 0) {
        const std::uint32_t copy = NewCopy(address);
        if (copy == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpAddr.c_str(), texts::kLobbyFile.c_str(),
                                                                 kLineAddSender);
        }
        Insert(senders, copy);
    }
    index = 0;
    if (senders->length == 0) {
        return 0;
    }
    const std::uint32_t lookupKey = address;
    if (Find(senders, &lookupKey, kFindExact, &index) == 0) {
        return 0;
    }
    return reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(senders->data))[index];
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a session whose sender list has a fake vtable (slot 3 records its
// calls (the key's value normalized: the argument, "a new copy", or the
// value), mode and incoming index, and answers from the case's script:
// found or not, an index -2..7 or any), a heap block of 0..6 entries
// (capacity 0..6, grow 0..3); the address argument with an empty host name
// (the copy constructor and the resize run for real). Compared: EAX
// (normalized the same way), the list's fields (data as null or not), its
// entries, the copy's bytes and the find calls.
// ---------------------------------------------------------------------------

namespace {

struct Script {
    std::uint32_t found[3];
    std::int32_t index[3];
};

struct Probe {
    Script script;
    std::uint32_t calls = 0;
    std::uint32_t argument = 0;
    std::vector<std::uint32_t> entries;  // the case's entries
    std::uint32_t copy = 0;              // the new copy, once seen
    std::vector<std::uint32_t> log;
};
Probe* g_probe = nullptr;

constexpr std::uint32_t kArgumentMark = 0xA000;
constexpr std::uint32_t kCopyMark = 0xC000;

// The argument and the new copy (any other pointer than the case's
// entries; their addresses differ between the two runs) as marks.
std::uint32_t Normalize(std::uint32_t value) {
    if (value == 0) {
        return 0;
    }
    if (value == g_probe->argument) {
        return kArgumentMark;
    }
    for (const std::uint32_t entry : g_probe->entries) {
        if (entry == value) {
            return value;
        }
    }
    g_probe->copy = value;
    return kCopyMark;
}

std::uint32_t __fastcall FakeFind(VectorBase* self, void*, const std::uint32_t* key, std::uint32_t mode,
                                  std::int32_t* index) {
    const std::uint32_t k = g_probe->calls < 3 ? g_probe->calls : 2;
    ++g_probe->calls;
    g_probe->log.insert(g_probe->log.end(), {Normalize(*key), mode, static_cast<std::uint32_t>(*index), self->length});
    *index = g_probe->script.index[k];
    if (g_probe->script.found[k] != 0 && mode == kFindExact) {
        // A found entry is a valid one (the lookup reads it).
        *index = static_cast<std::int32_t>(static_cast<std::uint32_t>(*index) % self->length);
    }
    return g_probe->script.found[k];
}

const void* const kFakeVtable[4] = {nullptr, nullptr, nullptr, reinterpret_cast<const void*>(&FakeFind)};

#pragma pack(push, 1)
struct Session {
    std::uint8_t head[kSendersAt];
    VectorBase senders;
};
struct Address {
    std::uint32_t vtable;
    std::uint8_t sockaddr[16];
    msvc6::String host;
};
#pragma pack(pop)
static_assert(sizeof(Address) == kSocketAddressBytes);

struct Outcome {
    std::uint32_t eax = 0;
    VectorBase fields{};
    std::vector<std::uint32_t> entries;
    std::vector<std::uint8_t> copy;
    std::vector<std::uint32_t> log;
};

Outcome RunOne(AddSenderFn fn, const Session& start, const std::vector<std::uint32_t>& entries, const Script& script,
               Address* argument) {
    Outcome out;
    Session session = start;
    if (start.senders.data != 0) {
        auto* const block = static_cast<std::uint32_t*>(msvc6::GameOperatorNew(4 * 8));
        std::memcpy(block, entries.data(), 4 * entries.size());
        session.senders.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(block));
    }
    Probe probe;
    probe.script = script;
    probe.argument = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(argument));
    probe.entries = entries;
    g_probe = &probe;
    out.eax = fn(&session, nullptr, probe.argument);
    out.eax = Normalize(out.eax);
    out.fields = session.senders;
    out.fields.data = session.senders.data != 0 ? 1 : 0;
    for (std::uint32_t i = 0; session.senders.data != 0 && i < session.senders.length && i < 12; ++i) {
        out.entries.push_back(Normalize(reinterpret_cast<const std::uint32_t*>(session.senders.data)[i]));
    }
    if (probe.copy != 0) {
        const auto* const copy = reinterpret_cast<const Address*>(static_cast<std::uintptr_t>(probe.copy));
        out.copy.assign(reinterpret_cast<const std::uint8_t*>(copy), reinterpret_cast<const std::uint8_t*>(copy) + 20);
        out.copy.push_back(copy->host.allocator);
        out.copy.push_back(copy->host.ptr != nullptr ? 1 : 0);
    }
    out.log = probe.log;
    g_probe = nullptr;
    return out;  // (the blocks and the copy are leaked: a few bytes per case)
}

int Compare(test::Context& ctx, AddSenderFn fn, int cases) {
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        Session start{};
        rng.Fill(&start, sizeof(start));
        start.senders.vtable = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kFakeVtable));
        start.senders.capacity = rng.Below(7);
        start.senders.length = rng.Below(start.senders.capacity + 1);
        start.senders.filled = static_cast<std::int32_t>(start.senders.length);
        start.senders.grow = rng.Chance(1, 5) ? 0 : rng.Below(4);
        start.senders.data = start.senders.capacity != 0 || rng.Chance(1, 2) ? 1 : 0;
        std::vector<std::uint32_t> entries(8);
        for (std::uint32_t& e : entries) {
            e = rng.Next32() | 0x10000;
        }
        Script script{};
        for (int k = 0; k < 3; ++k) {
            script.found[k] = rng.Chance(1, 2) ? 0 : rng.Next32() | 1;
            script.index[k] = rng.Chance(5, 6) ? rng.Range(-2, 7) : static_cast<std::int32_t>(rng.Next32());
        }
        Address argument{};
        rng.Fill(&argument, sizeof(argument));
        argument.host.ptr = nullptr;
        argument.host.len = 0;
        argument.host.res = 0;
        const Outcome a = RunOne(Original_Lobby_CUDPSession_AddSender, start, entries, script, &argument);
        const Outcome b = RunOne(fn, start, entries, script, &argument);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT_MEM_EQ(&a.fields, &b.fields, sizeof(VectorBase));
        same &= S3RE_EXPECT(a.entries == b.entries);
        same &= S3RE_EXPECT(a.copy == b.copy);
        same &= S3RE_EXPECT(a.log == b.log);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (length %u, capacity %u)", i, start.senders.length,
                     start.senders.capacity);
            ++failures;
        }
    }
    return failures;
}

// Wrong: the insertion point not clamped to the length.
std::uint32_t __fastcall WrongAddSender(void* self, void* edx, std::uint32_t address) {
    VectorBase* const senders = Senders(self);
    const std::uint32_t length = senders->length;
    const std::uint32_t eax = Lobby_CUDPSession_AddSender(self, edx, address);
    if (senders->length == length + 1 && length >= 2) {
        auto* const slots = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(senders->data));
        const std::uint32_t t = slots[0];
        slots[0] = slots[1];
        slots[1] = t;
    }
    return eax;
}

}  // namespace

S3RE_TEST(LobbyUDPSenders_MatchOriginal) {
    Compare(ctx, &Lobby_CUDPSession_AddSender, 4000);
}

S3RE_TEST(LobbyUDPSenders_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongAddSender, 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
