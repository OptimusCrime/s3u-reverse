// Lobby_SetSessionFields (0x005dbf80, Dirk\lobbyclient.cpp; was
// Lobby_sub_5dbf80; r18-part7; our name): (flags, const string* a, const
// string* b, unused, d, e, const LobbyRecord* record, const void* bytes,
// count) ret 0x24, called by CLobbySession vf36/vf37's helpers (0x5d8a50,
// 0x5d9090) on a lobby record; sets the fields chosen by the flags:
//   1:    +8 = *a (std::string::assign(a, 0, npos) inlined: self-assignment
//         erases with 0x407b10 (n, npos) then (0, 0); a whole unfrozen
//         buffer is shared; otherwise _Grow(n, true), copy, _Eos);
//   2:    +0x18 = *b (the same);
//   4:    nothing (the fourth argument is unused);
//   8:    +0x2c = d;   0x10: +0x7c = e;
//   0x20: +0x30 = *record (LobbyRecord_Assign 0x5ed590), then the dwords
//         +0x54..+0x60 and +0x64..+0x74 from record+0x24.. and +0x34..;
//   0x40: the memory block at +0xf0 freed (0x601250) and AppendBytes(bytes,
//         count) (0x6011c0).
// EAX: callers ignore it.

#include "game/call.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void* __fastcall LobbyRecord_Assign_5ed590(void* self, void*, const void* x);  // game/framework/string_members.cpp
std::uint32_t __fastcall Lobby_FreeBlock_601250(void* self, void*);  // game/framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_AppendBytes(void* self, void*, const void* p,
                                                       std::uint32_t n);  // game/net/lobby_memory_block.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uint32_t kFlagA = 0x01;
constexpr std::uint32_t kFlagB = 0x02;
constexpr std::uint32_t kFlagD = 0x08;
constexpr std::uint32_t kFlagE = 0x10;
constexpr std::uint32_t kFlagRecord = 0x20;
constexpr std::uint32_t kFlagBytes = 0x40;

constexpr std::uintptr_t kRecordAssign = 0x005ed590;  // LobbyRecord_Assign
constexpr std::uintptr_t kFreeBlock = 0x00601250;     // Lobby::FreeBlock_601250
constexpr std::uintptr_t kAppendBytes = 0x006011c0;   // CMemoryBlock::AppendBytes(p, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;   // std::string::erase(pos, n)

#pragma pack(push, 1)
struct SessionFields {
    std::uint8_t unk00[8];
    String a;                 // +0x08
    String b;                 // +0x18
    std::uint8_t unk28[4];
    std::uint32_t d;          // +0x2c
    std::uint8_t record[0x24];  // +0x30 (LobbyRecord_Assign's part)
    std::uint32_t recordTail1[4];  // +0x54
    std::uint32_t recordTail2[5];  // +0x64
    std::uint8_t unk78[4];
    std::uint32_t e;          // +0x7c
    std::uint8_t unk80[0xf0 - 0x80];
    std::uint8_t block[0x10];  // +0xf0 Lobby::CMemoryBlock
};
#pragma pack(pop)
static_assert(offsetof(SessionFields, b) == 0x18);
static_assert(offsetof(SessionFields, d) == 0x2c);
static_assert(offsetof(SessionFields, recordTail1) == 0x54);
static_assert(offsetof(SessionFields, recordTail2) == 0x64);
static_assert(offsetof(SessionFields, e) == 0x7c);
static_assert(offsetof(SessionFields, block) == 0xf0);


// std::string::assign(x, 0, npos) as inlined here.
void AssignString(String* self, const String* x) {
    const std::uint32_t npos = msvc6::detail::Npos();
    const std::uint32_t n = x->len < npos ? x->len : npos;
    if (self == x) {
        S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(self), nullptr, n, npos);
        S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(self), nullptr, 0, 0);
        return;
    }
    if (n != 0 && n == x->len) {
        char* const text = msvc6::detail::CStr(x);
        if (static_cast<std::uint8_t>(text[-1]) < 0xfe) {  // noqa-style: string count byte markers
            msvc6::String_Tidy(self, nullptr, 1);
            char* const shared = msvc6::detail::CStr(x);
            self->ptr = shared;
            self->len = x->len;
            self->res = x->res;
            ++shared[-1];
            return;
        }
    }
    if (msvc6::String_Grow(self, nullptr, n, 1)) {
        std::memcpy(self->ptr, msvc6::detail::CStr(x), n);
        msvc6::String_Eos(self, nullptr, n);
    }
}

}  // namespace

using SetSessionFieldsFn = void(__fastcall*)(void* self, void* edx, std::uint32_t flags, const String* a,
                                             const String* b, std::uint32_t unused, std::uint32_t d,
                                             std::uint32_t e, const void* record, const void* bytes,
                                             std::uint32_t count);

// Purpose: Updates the chosen fields of a lobby session/game description
// record (names, two values, the embedded record and a data block),
// probably when the lobby server reports a change.
void __fastcall Lobby_SetSessionFields(void* selfPtr, void* /*edx*/, std::uint32_t flags, const String* a,
                                       const String* b, std::uint32_t /*unused*/, std::uint32_t d, std::uint32_t e,
                                       const void* record, const void* bytes, std::uint32_t count) {
    auto* self = static_cast<SessionFields*>(selfPtr);
    if ((flags & kFlagA) != 0) {
        AssignString(&self->a, a);
    }
    if ((flags & kFlagB) != 0) {
        AssignString(&self->b, b);
    }
    if ((flags & kFlagD) != 0) {
        self->d = d;
    }
    if ((flags & kFlagE) != 0) {
        self->e = e;
    }
    if ((flags & kFlagRecord) != 0) {
        S3RE_CALL(kRecordAssign, LobbyRecord_Assign_5ed590)(
            self->record, nullptr,
            reinterpret_cast<const void*>(static_cast<std::uintptr_t>(
                static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(record)))));
        const auto* source = static_cast<const std::uint8_t*>(record);
        std::memcpy(self->recordTail1, source + 0x24, sizeof(self->recordTail1));
        std::memcpy(self->recordTail2, source + 0x34, sizeof(self->recordTail2));
    }
    if ((flags & kFlagBytes) != 0) {
        S3RE_CALL(kFreeBlock, Lobby_FreeBlock_601250)(self->block, nullptr);
        S3RE_CALL(kAppendBytes, Lobby_MemoryBlock_AppendBytes)(
            self->block, nullptr,
            reinterpret_cast<const void*>(
                static_cast<std::uintptr_t>(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(bytes)))),
            count);
    }
}

S3RE_HOOK(0x005dbf80, Lobby_SetSessionFields, SetSessionFieldsFn, Original_Lobby_SetSessionFields,
          Lobby_SetSessionFields);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the record at scene 0x100 (random, its two strings
// random: null, unshared, shared or frozen buffers), the argument strings at
// 0x300 / 0x310 (or the record's own strings: self-assignment), the source
// record at 0x400; LobbyRecord_Assign, FreeBlock and AppendBytes are
// recording stubs. Compared: the scene, the heap, the heap log and the stub
// calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x100;
constexpr std::size_t kArgA = 0x300;
constexpr std::size_t kArgB = 0x310;
constexpr std::size_t kRecord = 0x400;

void Compare(test::Context& ctx, SetSessionFieldsFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        rng.Fill(state.scene, 0x500);
        test::scene::PutRandomString(rng, kSelf + 8, 0x800);
        test::scene::PutRandomString(rng, kSelf + 0x18, 0x880);
        test::scene::PutRandomString(rng, kArgA, 0x900);
        test::scene::PutRandomString(rng, kArgB, 0x980);
        std::memcpy(initial.data(), state.scene, initial.size());
        const std::uint32_t flags = rng.Next32() & 0x7f;
        const std::size_t a = rng.Chance(1, 6) ? kSelf + 8 : kArgA;
        const std::size_t b = rng.Chance(1, 6) ? kSelf + 0x18 : (rng.Chance(1, 8) ? kArgA : kArgB);
        const std::uint32_t args[] = {rng.Next32(), rng.Next32(), rng.Next32(), rng.Next32(), rng.Next32()};
        auto run = [&](SetSessionFieldsFn f) {
            test::CalleeStubs stubs;
            stubs.Install<1, kRecordAssign>();
            stubs.Install<0, kFreeBlock>();
            stubs.Install<2, kAppendBytes>();
            test::scene::RunOptions options;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    f(test::scene::ScenePtr(kSelf), nullptr, flags,
                      reinterpret_cast<const String*>(test::scene::ScenePtr(a)),
                      reinterpret_cast<const String*>(test::scene::ScenePtr(b)), args[0], args[1], args[2],
                      test::scene::ScenePtr(kRecord), test::scene::ScenePtr(args[3] & 0xfff), args[4]);
                    return 0u;
                },
                &stubs);
        };
        const test::scene::Result ra = run(Original_Lobby_SetSessionFields);
        const test::scene::Result rb = run(ours);
        if (!test::scene::Same(ctx, ra, rb, 0, "SetSessionFields", n)) {
            return;
        }
    }
}

// Wrong: flag 0x10 is ignored.
void __fastcall WrongSet(void* self, void* edx, std::uint32_t flags, const String* a, const String* b,
                         std::uint32_t unused, std::uint32_t d, std::uint32_t e, const void* record,
                         const void* bytes, std::uint32_t count) {
    Lobby_SetSessionFields(self, edx, flags & ~kFlagE, a, b, unused, d, e, record, bytes, count);
}

}  // namespace

S3RE_TEST(LobbySetSessionFields_MatchOriginal) {
    Compare(ctx, &Lobby_SetSessionFields, 3000);
}

S3RE_TEST(LobbySetSessionFields_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongSet, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
