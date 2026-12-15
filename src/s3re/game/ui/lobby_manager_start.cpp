// The lobby manager's start (Menus::priv::CLobbyManager, Dirk\LobbyManager.cpp;
// r18-part2). Thiscall; field map in lobby_manager_members.cpp and
// re/ui_classes.md.
//
//   0x00450e60 CLobbyManager::Start  (const string* playerName, value, offline)
//              ret 0xc. Called by CMenuSharedData's constructor 0x466dd0 and
//              ConnectToLobby 0x4676e0 with the player name (+0x13c of the
//              shared data) and a game-config value (0x4120a0 on 0x7a7af0):
//              - the name string +0x10 = *playerName (inlined
//                assign(x, 0, npos): the self-assignment's two erases, the
//                shared-buffer path or _Grow + copy + _Eos; behaves exactly
//                as the out-of-line assign 0x401d60 with pos 0);
//              - +0xde0 = value;
//              - offline != 0: the state +0xc = 1 and nothing else;
//              - otherwise ChangeState(1, &group, &text) 0x4520e0 with a
//                default CGroup (0x5da750; its constructor's EAX is what is
//                passed) and an empty string built from "" (0x7a7868)
//                through two empty temporaries (no allocations); then the
//                group destroyed (0x5dac50), the text erased (inlined
//                erase(0, npos): _Split 0x4020a0, memmove, _Grow(n, 0)) and
//                freed. Unwind states 0..5 (0x6379c2). EAX: no caller uses it.
//
// The local text's allocator byte comes from an uninitialized byte of the
// original's frame ([esp+13h]); the string is freed before the function
// returns and the byte is never read, so ours uses 0
// (docs/reimplementation_notes.md, allocator bytes (b)).

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace start {
constexpr std::int32_t kState = 0xc;
constexpr std::int32_t kPlayerName = 0x10;   // std::string
constexpr std::int32_t kConfigValue = 0xde0;
constexpr std::uint32_t kStateLobby = 1;     // state 1: the lobby (its group +0x20)

S3RE_CODE_CONSTANT std::uint32_t kGroupConstruct = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);  // LobbyClient::CGroup::CGroup()
S3RE_CODE_CONSTANT std::uint32_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);    // LobbyClient::CGroup::~CGroup
S3RE_CODE_CONSTANT std::uint32_t kChangeState = S3RE_CODE(0x004520e0, CLobbyManager_ChangeState);     // CLobbyManager::ChangeState
constexpr std::size_t kGroupBytes = 0x11c;             // sizeof(LobbyClient::CGroup)
}  // namespace start

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: lobby manager fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

}  // namespace

// Purpose: Starts the lobby screen for a player: remembers the player's name
// and a config value, then enters the lobby state (or, offline, only marks
// the state).
std::uint32_t __fastcall CLobbyManager_Start(CLobbyManager* self, void*, const msvc6::String* playerName,
                                             std::uint32_t value, std::uint32_t offline) {
    // 0x450e7d..0x450f39: the name, an inlined assign(*playerName, 0, npos).
    msvc6::String_AssignSubstr(&self->player_name, nullptr, playerName, 0,
                               g_stringNpos.get());
    self->chat_count = value;
    if (static_cast<std::uint8_t>(offline) != 0) {
        self->state = start::kStateLobby;  // 0x4510d9
        return reinterpret_cast<std::uintptr_t>(self);
    }
    // 0x450f59..0x451022: an empty text (from "" through two empty temporaries).
    msvc6::String text;
    text.allocator = 0;  // the original's is an uninitialized frame byte (see the header)
    msvc6::String_Tidy(&text, nullptr, 0);
    // 0x451027..0x45105e: ChangeState(1, group, &text) with a default group.
    alignas(4) std::uint8_t group[start::kGroupBytes];
    const std::uint32_t constructed = CallThis(start::kGroupConstruct, reinterpret_cast<std::uintptr_t>(group));
    CallThis(start::kChangeState, reinterpret_cast<std::uintptr_t>(self), start::kStateLobby, constructed, reinterpret_cast<std::uintptr_t>(&text));
    CallThis(start::kGroupDestroy, reinterpret_cast<std::uintptr_t>(group));
    // 0x451063..0x4510d2: an inlined text.erase(0, npos), then the text freed.
    msvc6::String_Split(&text, nullptr);
    std::uint32_t count = g_stringNpos.get();
    if (text.len < count) {
        count = text.len;
    }
    if (count != 0) {
        S3RE_CALL(0x0061e860, msvc6::Crt_memmove)(text.ptr, text.ptr + count, text.len - count);
        const std::uint32_t rest = text.len - count;
        if (msvc6::String_Grow(&text, nullptr, rest, 0)) {
            text.len = rest;
            text.ptr[rest] = 0;
        }
    }
    msvc6::String_Tidy(&text, nullptr, 1);
    return reinterpret_cast<std::uintptr_t>(self);
}

using StartFn = std::uint32_t(__fastcall*)(CLobbyManager* self, void* edx, const msvc6::String* playerName,
                                           std::uint32_t value, std::uint32_t offline);

S3RE_HOOK(0x00450e60, CLobbyManager_Start, decltype(&CLobbyManager_Start), Original_CLobbyManager_Start, CLobbyManager_Start);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

using kit::kThis;

constexpr std::size_t kSource = 0x2c00;       // the player name argument
constexpr std::size_t kSourceChars = 0x2c40;  // its characters (count byte before)
constexpr std::size_t kOldChars = 0x2d40;     // the name's old characters (count byte before)
constexpr std::uint32_t kChangeStateId = start::kChangeState;

// ChangeState: records (state, group, text's pointer, length, capacity)
// without the text's first bytes (its allocator byte is uninitialized in
// the original).
std::uint32_t __fastcall FakeChangeState(std::uintptr_t self, void*, std::uint32_t state, std::uint32_t group,
                                         std::uint32_t text) {
    const auto* string = reinterpret_cast<const msvc6::String*>(text);
    const std::uint32_t args[] = {state, group, text, reinterpret_cast<std::uint32_t>(string->ptr), string->len,
                                  string->res};
    return kit::Record(kChangeStateId, static_cast<std::uint32_t>(self), args, 6, /*pointees=*/false);
}

// A string at `offset`: no buffer, or a buffer at `chars` with a reference
// count byte that never frees (0 only for the source: shared, not freed).
void PutString(test::Rng& rng, std::uint8_t* b, std::size_t offset, std::size_t chars, bool source) {
    b[offset] = static_cast<std::uint8_t>(rng.Next32());
    if (rng.Below(5) == 0) {
        kit::Put(b, offset + 4, 0);
        kit::Put(b, offset + 8, 0);
        kit::Put(b, offset + 12, 0);
        return;
    }
    const std::uint32_t length = source ? rng.Below(16) : rng.Below(16) + 1;
    kit::Link(b, offset + 4, chars);
    kit::Put(b, offset + 8, length);
    kit::Put(b, offset + 12, length + rng.Below(8));
    static constexpr std::uint8_t kSourceCounts[] = {0, 1, 9, 0x7f};
    static constexpr std::uint8_t kOldCounts[] = {1, 9, 0x7f};
    b[chars - 1] = source ? kSourceCounts[rng.Below(4)] : kOldCounts[rng.Below(3)];
    for (std::uint32_t k = 0; k < length; ++k) {
        b[chars + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
    }
    b[chars + length] = 0;
}

void StartSetup(test::Rng& rng, std::uint8_t* b) {
    PutString(rng, b, kSource, kSourceChars, true);
    PutString(rng, b, kThis + start::kPlayerName, kOldChars, false);
}

// Self-assignment: the name is passed as the argument (no buffer, or one
// that is not shared: the erases change nothing and never split).
void SelfSetup(test::Rng& rng, std::uint8_t* b) {
    StartSetup(rng, b);
    kit::Put(b, kThis + start::kPlayerName + 4, 0);
    if (rng.Below(2) == 0) {
        const std::uint32_t length = rng.Below(16);
        kit::Link(b, kThis + start::kPlayerName + 4, kOldChars);
        kit::Put(b, kThis + start::kPlayerName + 8, length);
        kit::Put(b, kThis + start::kPlayerName + 12, length + rng.Below(8));
        b[kOldChars - 1] = 0;
        b[kOldChars + length] = 0;
    } else {
        kit::Put(b, kThis + start::kPlayerName + 8, 0);
        kit::Put(b, kThis + start::kPlayerName + 12, 0);
    }
}

std::uint32_t Offline(test::Rng& rng) {
    switch (rng.Below(4)) {
    case 0: return rng.Next32() & 0xffffff00u;  // only the low byte counts
    case 1: return rng.Next32() | 1;
    default: return 0;
    }
}

int CompareStart(test::Context& ctx, StartFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<start::kGroupConstruct, 0>().This<start::kGroupDestroy, 0>();
    test::PatchJump(kChangeStateId, reinterpret_cast<const void*>(&FakeChangeState));
    bool ok = true;
    for (const bool self : {false, true}) {
        const std::size_t source = self ? kThis + start::kPlayerName : kSource;
        auto run = [&](StartFn fn) {
            return [fn, source](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t value = r.Next32();
                const std::uint32_t offline = Offline(r);
                fn(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, reinterpret_cast<const msvc6::String*>(base + source), value, offline);
                return 0u;  // EAX unused by the callers
            };
        };
        if (self) {
            ok &= kit::Compare(ctx, "StartSelf", cases, SelfSetup, run(Original_CLobbyManager_Start), run(ours));
        } else {
            ok &= kit::Compare(ctx, "Start", cases, StartSetup, run(Original_CLobbyManager_Start), run(ours));
        }
    }
    test::UnpatchJump(kChangeStateId);
    return ok ? 0 : 1;
}

// Wrong: enters state 2 instead of 1.
std::uint32_t __fastcall WrongStart(CLobbyManager* self, void* edx, const msvc6::String* playerName,
                                    std::uint32_t value, std::uint32_t offline) {
    if (static_cast<std::uint8_t>(offline) != 0) {
        return CLobbyManager_Start(self, edx, playerName, value, offline);
    }
    CLobbyManager_Start(self, edx, playerName, value, 1);
    self->state += 1;
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}

}  // namespace

S3RE_TEST(LobbyManagerStart_MatchOriginal) {
    CompareStart(ctx, &CLobbyManager_Start, 3000);
}

S3RE_TEST(LobbyManagerStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareStart(probe, &WrongStart, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
