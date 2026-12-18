// Watcom vector copies of the network and menu code (wip/net-r14; layout in
// vector_base.h). thiscall, (from) ret 4 unless noted. The library's empty
// error hook 0x59f200 calls are left out.
//
// The copy part of the copy constructors / operator= (no vtable stored, the
// old block not freed): +4, filled (+0x10) and capacity (+0xc) from
// `from`; capacity > 0 (signed): a new block of capacity * size bytes, the
// `filled` elements copied (filled re-read, each destination
// null-checked); operator new failing: filled = capacity = 0; capacity <=
// 0: data = 0. EAX: the capacity (capacity <= 0), 0 (operator new failed)
// or filled.
//   0x004a1350 WCValOrderedVector<unsigned short> (nethelp.cpp's copy;
//              Dirk::CPlayer::TakeVector38's)
//   0x00473120 WCValOrderedVector<DirectX::CConnectionShortcut> (0x40
//              bytes; elements copied by CConnectionShortcut's copy
//              constructor 0x5ba5f0; Net.cpp)
// The full assignments: the copy part, then +0x18 from `from` and length
// (+0x14) = from's when there is a block, else 0. EAX = length, or 0.
//   0x00463a10 WCValOrderedVector<unsigned short> (MenuNetThread.cpp)
//   0x00463ab0 a vector of dwords (MenuNetThread.cpp; the lobby dialogs)
// WCBareVectorBase<DirectX::CConnectionShortcut>::resize (0x00463c10): (n)
//   ret 4: keep = min(filled, n) (signed); n != 0: a block of n * 0x40
//   bytes (null: EAX 0, nothing changed), the first `keep` elements
//   copy-constructed into it (destination null-checked); then each of the
//   `filled` old elements destroyed through its vtable slot 0 (the
//   deleting destructor with 0), the old block freed, data, filled = keep,
//   capacity = n. EAX = 1. (The original's exception frame only tracks the
//   element under construction; nothing is undone.)
// WCValOrderedVector<Lobby::CLMLobbyServerList::CServerData>::operator=
//   (0x005f40b0, lobby-r16; 0x20-byte elements, two strings) (from) ret 4:
//   the base copy 0x5e1280 (called), then +0x18 from `from` and length =
//   from's when there is a block, else 0. EAX = data (+8).

#include "game/framework/running_session.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "watcom/vector_base.h"

#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::framework {
struct CConnectionShortcut;
}  // namespace s3re::game::framework

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h; framework/directx_netsession.cpp).
framework::CConnectionShortcut* __fastcall DirectX_CConnectionShortcut_CopyConstruct(s3re::game::framework::CConnectionShortcut* self, void* edx,
                                                           const framework::CConnectionShortcut* other);
}  // namespace s3re::game

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; lobby_pair_vectors.cpp).
std::uint32_t __fastcall LobbyPairVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);

namespace {

constexpr std::uintptr_t kShortcutCopy = 0x005ba5f0;  // DirectX::CConnectionShortcut copy constructor
constexpr std::uint32_t kShortcutSize = 0x40;
constexpr std::uintptr_t kServerDataBaseCopy = 0x005e1280;  // the CServerData vector's base copy (not ours yet)
constexpr std::uint32_t kServerDataSize = 0x20;

using CopyFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const VectorBase* from);

void CopyRaw(std::uint32_t to, std::uint32_t from, std::uint32_t size) {
    std::memcpy(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(from), size);
}

void CopyShortcut(std::uint32_t to, std::uint32_t from, std::uint32_t) {
    reinterpret_cast<s3re::game::framework::CConnectionShortcut*>(static_cast<std::uintptr_t>(to))->CopyConstruct(reinterpret_cast<const game::framework::CConnectionShortcut*>(static_cast<std::uintptr_t>(from)));
}

template <typename CopyElement>
std::uint32_t CopyPart(VectorBase* self, const VectorBase* from, std::uint32_t size, CopyElement copyElement) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return self->capacity;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * size);
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        const std::uint32_t to = reinterpret_cast<std::uintptr_t>(self->data) + static_cast<std::uint32_t>(i) * size;
        if (to != 0) {
            copyElement(to, reinterpret_cast<std::uintptr_t>(from->data) + static_cast<std::uint32_t>(i) * size, size);
        }
    }
    return static_cast<std::uint32_t>(self->filled);
}

std::uint32_t AssignAll(VectorBase* self, const VectorBase* from, std::uint32_t size) {
    CopyPart(self, from, size, CopyRaw);
    self->grow = from->grow;
    self->length = self->data != 0 ? from->length : 0;
    return self->length;
}

}  // namespace

// Purpose: Copies a vector of 16-bit values (the player setup's id list).
std::uint32_t __fastcall UShortVector_CopyPart(VectorBase* self, void*, const VectorBase* from) {
    return CopyPart(self, from, 2, CopyRaw);
}

// Purpose: Copies the session's vector of connection shortcuts.
std::uint32_t __fastcall ConnectionShortcutVector_CopyPart(VectorBase* self, void*, const VectorBase* from) {
    return CopyPart(self, from, kShortcutSize, CopyShortcut);
}

// Purpose: Assignment of a vector of 16-bit values (menu network code).
std::uint32_t __fastcall UShortVector_Assign(VectorBase* self, void*, const VectorBase* from) {
    return AssignAll(self, from, 2);
}

// Purpose: Assignment of a vector of dwords (menu and lobby code).
std::uint32_t __fastcall DwordVector_Assign(VectorBase* self, void*, const VectorBase* from) {
    return AssignAll(self, from, 4);
}

// Purpose: Resizes the bare vector of connection shortcuts (the network
// connections the menus offer).
std::uint32_t __fastcall ConnectionShortcutVector_BareResize(VectorBase* self, void*, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint32_t block = 0;
    if (n != 0) {
        block = reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(n * kShortcutSize));
        if (block == 0) {
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uint32_t to = block + static_cast<std::uint32_t>(i) * kShortcutSize;
            if (to != 0) {
                CopyShortcut(to, reinterpret_cast<std::uintptr_t>(self->data) + static_cast<std::uint32_t>(i) * kShortcutSize, kShortcutSize);
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        const std::uint32_t element = reinterpret_cast<std::uintptr_t>(self->data) + static_cast<std::uint32_t>(i) * kShortcutSize;
        game::framework::DestructorOf(static_cast<std::uintptr_t>(element)).DeletingDestructor(0);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(self->data));
    self->filled = keep;
    self->data = reinterpret_cast<void*>(block);
    self->capacity = n;
    return 1;
}

// Purpose: Assignment of the lobby server list's vector of server records
// (GetServers 0x5e1710 returns one).
std::uint32_t __fastcall ServerDataVector_Assign(VectorBase* self, void*, const VectorBase* from) {
    S3RE_CALL(kServerDataBaseCopy, LobbyPairVector_CopyPart)(
        self, nullptr, from);
    self->grow = from->grow;
    self->length = self->data != 0 ? from->length : 0;
    return reinterpret_cast<std::uintptr_t>(self->data);
}

S3RE_HOOK(0x005f40b0, ServerDataVector_Assign, decltype(&ServerDataVector_Assign), Original_ServerDataVector_Assign, ServerDataVector_Assign);
S3RE_HOOK(0x004a1350, UShortVector_CopyPart, decltype(&UShortVector_CopyPart), Original_UShortVector_CopyPart, UShortVector_CopyPart);
S3RE_HOOK(0x00473120, ConnectionShortcutVector_CopyPart, decltype(&ConnectionShortcutVector_CopyPart), Original_ConnectionShortcutVector_CopyPart,
          ConnectionShortcutVector_CopyPart);
S3RE_HOOK(0x00463a10, UShortVector_Assign, decltype(&UShortVector_Assign), Original_UShortVector_Assign, UShortVector_Assign);
S3RE_HOOK(0x00463ab0, DwordVector_Assign, decltype(&DwordVector_Assign), Original_DwordVector_Assign, DwordVector_Assign);
using ResizeFn = decltype(&ConnectionShortcutVector_BareResize);
S3RE_HOOK(0x00463c10, ConnectionShortcutVector_BareResize, ResizeFn, Original_ConnectionShortcutVector_BareResize,
          ConnectionShortcutVector_BareResize);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the same random source and target twice (blocks from the game's
// heap with the same contents; capacity -2..6, filled -1..capacity, sometimes
// no block). The shortcut copy constructor is a stub that copies the 0x40
// bytes and logs (to offset, from offset); the elements' vtables point at a
// table whose slot 0 logs the element's offset. Compared: EAX, the fields
// (data as null or not), the copied elements and the logs.
// ---------------------------------------------------------------------------

namespace {

struct Log {
    std::vector<std::uint32_t> entries;
    std::uint32_t base = 0;  // the current old block (offsets are relative to a block)
};
Log g_log;

std::uint32_t __fastcall StubShortcutCopy(std::uint32_t to, void*, std::uint32_t from) {
    std::memcpy(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(from), kShortcutSize);
    g_log.entries.push_back(0xc0000000u | ((from - g_log.base) & 0xffff));
    return to;
}
std::uint32_t __fastcall StubElementDestroy(std::uint32_t element, void*, std::uint32_t flags) {
    g_log.entries.push_back(0xd0000000u | ((element - g_log.base) & 0xffff) | flags << 20);
    return element;
}
std::uint32_t g_elementVtable[1];

struct Side {
    VectorBase self;
    VectorBase from;
};

Side Make(test::Rng& r, std::uint32_t size, bool shortcuts) {
    Side s{};
    r.Fill(&s.self, sizeof(s.self));
    r.Fill(&s.from, sizeof(s.from));
    for (VectorBase* v : {&s.self, &s.from}) {
        v->capacity = static_cast<std::uint32_t>(r.Range(-2, 6));
        const std::int32_t capacity = static_cast<std::int32_t>(v->capacity) > 0 ? static_cast<std::int32_t>(v->capacity) : 0;
        v->filled = r.Range(-1, capacity);
        v->length = r.Below(8);
        const std::uint32_t bytes = static_cast<std::uint32_t>(capacity + 1) * size;
        v->data = r.Chance(1, 6) && capacity == 0 ? 0 : msvc6::GameOperatorNew(bytes);
        if (v->data != 0) {
            r.Fill(reinterpret_cast<void*>(v->data), bytes);
            for (std::uint32_t k = 0; shortcuts && k < bytes / size; ++k) {
                *reinterpret_cast<std::uint32_t*>(v->Bytes() + k * size) =
                    static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_elementVtable));
            }
        }
    }
    return s;
}

Side Clone(const Side& s, std::uint32_t size) {
    Side c = s;
    for (VectorBase* v : {&c.self, &c.from}) {
        const VectorBase& original = v == &c.self ? s.self : s.from;
        if (original.data != 0) {
            const std::int32_t capacity =
                static_cast<std::int32_t>(original.capacity) > 0 ? static_cast<std::int32_t>(original.capacity) : 0;
            const std::uint32_t bytes = static_cast<std::uint32_t>(capacity + 1) * size;
            v->data = msvc6::GameOperatorNew(bytes);
            std::memcpy(v->data, static_cast<const void*>(original.data), bytes);
        }
    }
    return c;
}

// The defined part of a vector after the call: `filled` elements.
bool SameResult(test::Context& ctx, const VectorBase& a, const VectorBase& b, std::uint32_t size) {
    VectorBase x = a;
    VectorBase y = b;
    bool same = S3RE_EXPECT_EQ(a.data == 0, b.data == 0);
    for (std::int32_t k = 0; same && a.data != 0 && k < a.filled && k < static_cast<std::int32_t>(a.capacity); ++k) {
        same = S3RE_EXPECT_MEM_EQ(reinterpret_cast<void*>(a.Bytes() + k * size), reinterpret_cast<void*>(b.Bytes() + k * size),
                                  size);
    }
    x.data = y.data = 0;
    return same && S3RE_EXPECT_MEM_EQ(&x, &y, sizeof(x));
}

template <typename Call>
bool CompareOne(test::Context& ctx, const char* name, std::uint32_t size, bool shortcuts, bool freesOld, int cases,
                Call call) {
    for (int i = 0; i < cases; ++i) {
        Side a = Make(ctx.rng(), size, shortcuts);
        Side b = Clone(a, size);
        const std::uint32_t argument = ctx.rng().Below(8);
        const std::uint32_t oldA = reinterpret_cast<std::uintptr_t>(a.self.data);
        const std::uint32_t oldB = reinterpret_cast<std::uintptr_t>(b.self.data);
        const std::uint32_t fromA = reinterpret_cast<std::uintptr_t>(a.from.data);
        const std::uint32_t fromB = reinterpret_cast<std::uintptr_t>(b.from.data);
        g_log = Log{};
        g_log.base = shortcuts && reinterpret_cast<std::uintptr_t>(a.from.data) != 0 ? reinterpret_cast<std::uintptr_t>(a.from.data) : reinterpret_cast<std::uintptr_t>(a.self.data);
        const std::uint32_t ra = call(true, &a, argument);
        const std::vector<std::uint32_t> logA = g_log.entries;
        g_log = Log{};
        g_log.base = shortcuts && reinterpret_cast<std::uintptr_t>(b.from.data) != 0 ? reinterpret_cast<std::uintptr_t>(b.from.data) : reinterpret_cast<std::uintptr_t>(b.self.data);
        const std::uint32_t rb = call(false, &b, argument);
        const bool ok = S3RE_EXPECT_EQ(ra, rb) && S3RE_EXPECT(logA == g_log.entries) &&
                        SameResult(ctx, a.self, b.self, size);
        // Free what each side still owns (the copies leave the old block; the
        // resize freed it unless it failed).
        for (const std::uint32_t block : {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(a.self.data)),
                                          static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b.self.data)), fromA, fromB}) {
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(block));
        }
        if (!freesOld && a.self.data != reinterpret_cast<void*>(oldA)) {
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(oldA));
        }
        if (!freesOld && b.self.data != reinterpret_cast<void*>(oldB)) {
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(oldB));
        }
        if (!ok) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d", name, i);
            return false;
        }
    }
    return true;
}

struct Functions {
    CopyFn ushortCopy = &UShortVector_CopyPart;
    CopyFn shortcutCopy = &ConnectionShortcutVector_CopyPart;
    CopyFn ushortAssign = &UShortVector_Assign;
    CopyFn dwordAssign = &DwordVector_Assign;
    ResizeFn shortcutResize = &ConnectionShortcutVector_BareResize;
    CopyFn serverAssign = &ServerDataVector_Assign;
};

// The server records' base copy, as raw bytes (its strings are not looked at).
std::uint32_t __fastcall StubServerDataBaseCopy(VectorBase* self, void*, const VectorBase* from) {
    return CopyPart(self, from, kServerDataSize, CopyRaw);
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    g_elementVtable[0] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&StubElementDestroy));
    test::PatchJump(kShortcutCopy, reinterpret_cast<const void*>(&StubShortcutCopy));
    const auto copy = [](CopyFn original, CopyFn ours) {
        return [=](bool first, Side* s, std::uint32_t) { return (first ? original : ours)(&s->self, nullptr, &s->from); };
    };
    // A resize fails (operator new null) only for huge sizes; n stays small here.
    CompareOne(ctx, "UShortVector_CopyPart", 2, false, false, cases, copy(Original_UShortVector_CopyPart, f.ushortCopy)) &&
        CompareOne(ctx, "ConnectionShortcutVector_CopyPart", kShortcutSize, true, false, cases,
                   copy(Original_ConnectionShortcutVector_CopyPart, f.shortcutCopy)) &&
        CompareOne(ctx, "UShortVector_Assign", 2, false, false, cases, copy(Original_UShortVector_Assign, f.ushortAssign)) &&
        CompareOne(ctx, "DwordVector_Assign", 4, false, false, cases, copy(Original_DwordVector_Assign, f.dwordAssign)) &&
        CompareOne(ctx, "ConnectionShortcutVector_BareResize", kShortcutSize, true, true, cases,
                   [&](bool first, Side* s, std::uint32_t n) {
                       g_log.base = reinterpret_cast<std::uintptr_t>(s->self.data);
                       return (first ? Original_ConnectionShortcutVector_BareResize : f.shortcutResize)(&s->self, nullptr,
                                                                                                        n);
                   });
    test::PatchJump(kServerDataBaseCopy, reinterpret_cast<const void*>(&StubServerDataBaseCopy));
    // (EAX is the new block's address: compared as "the data pointer" or not.)
    CompareOne(ctx, "ServerDataVector_Assign", kServerDataSize, false, false, cases,
               [&](bool first, Side* s, std::uint32_t) {
                   const std::uint32_t eax =
                       (first ? Original_ServerDataVector_Assign : f.serverAssign)(&s->self, nullptr, &s->from);
                   return eax == reinterpret_cast<std::uintptr_t>(s->self.data) ? 0xDA7Au : eax;
               });
    test::UnpatchJump(kServerDataBaseCopy);
    test::UnpatchJump(kShortcutCopy);
}

// Wrong: the length kept without a block.
std::uint32_t __fastcall WrongAssign(VectorBase* self, void* edx, const VectorBase* from) {
    UShortVector_Assign(self, edx, from);
    self->length = from->length;
    return self->length;
}
// Wrong: the old elements not destroyed.
std::uint32_t __fastcall WrongResize(VectorBase* self, void* edx, std::uint32_t n) {
    const std::int32_t filled = self->filled;
    self->filled = 0;
    const std::uint32_t result = ConnectionShortcutVector_BareResize(self, edx, n);
    if (result == 0) {
        self->filled = filled;
    } else {
        self->filled = filled < static_cast<std::int32_t>(n) ? filled : static_cast<std::int32_t>(n);
    }
    return result;
}
// Wrong: the capacity test unsigned.
std::uint32_t __fastcall WrongCopyPart(VectorBase* self, void* edx, const VectorBase* from) {
    if (from->capacity == 0xffffffffu || from->capacity == 0xfffffffeu) {
        self->unk04 = from->unk04;
        self->filled = from->filled;
        self->capacity = 0;
        self->data = 0;
        return 0;
    }
    return UShortVector_CopyPart(self, edx, from);
}

}  // namespace

S3RE_TEST(WatcomNetVectorCopies_MatchOriginal) {
    CompareAll(ctx, Functions{}, 1500);
}

S3RE_TEST(WatcomNetVectorCopies_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        Functions wrong;
        if (k == 0) {
            wrong.ushortAssign = &WrongAssign;
        } else if (k == 1) {
            wrong.shortcutResize = &WrongResize;
        } else {
            wrong.ushortCopy = &WrongCopyPart;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
