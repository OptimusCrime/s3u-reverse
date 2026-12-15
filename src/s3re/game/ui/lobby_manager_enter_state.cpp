// CLobbyManager::EnterState (0x00451160, Dirk\LobbyManager.cpp; r20-part2;
// was Lobby_sub_451160). thiscall (state, CGroup* group, string* name)
// ret 0xc; EAX is whatever the last call left (not compared).
//   state -1 goes one level back from the current state (+0xc): 0, 1 -> 0;
//   2, 4, 6 -> 1; 3 -> 2; 5 -> the saved state +0xb78; else
//   Win32::ThrowAssertmentFailed("Invalid zone", LobbyManager.cpp, 181)
//   (which throws); any other state is taken as it is. Then by the new
//   state:
//   1: group slot +0x20 = CGroup(1, 0, "", "", 0, CGroupEntry(), 0, 0)
//      with name "" (SetGroup 0x451120); +0xe00 = +0xf28 = -1, byte
//      +0xf2c = 1;
//   2: slot +0x13c = CGroup(2, ...) with "", slot +0x258 = the group
//      +0xb7c with ""; CGroup::Clear(+0xc98);
//   3: slot +0x490 = (group, name) and +0xdb4 = *name when the group is
//      valid (an id), else (+0xc98, +0xdb4);
//   4: slot +0x5ac = CGroup(3, ...) with ""; SetOptionMask(+0x6e4)
//      0x457030;
//   5: slot +0x6e8 = (group, ""); byte +0x820 = 0 when the group is not
//      valid;
//   6: +0xe00 = +0xf28 = -1, byte +0xf2c = 1; slot +0x824 = CGroup(4, ...)
//      with "".
// The empty strings are built inline (_Tidy or string(allocator), then
// from "" through two temporaries) or by string("", -1) 0x401a10, and
// destroyed by erase + _Tidy(true) or ~string, as the original does per
// case; the CGroupEntry's host string likewise.
// Known differences (uninitialized stack data): the strings' allocator
// bytes and the CGroupEntry's frame leftovers (ours 0; see
// lobby_manager_status.cpp). Not mirrored: the unwinding (funcinfo of
// 0x637c9b); the assert's throw leaves nothing allocated.

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace es {
constexpr Dword kBack = 0xffffffffu;
constexpr std::uint32_t kSavedState = 0xb78;
constexpr std::uint32_t kSlotState1 = 0x20;
constexpr std::uint32_t kSlotState2 = 0x13c;
constexpr std::uint32_t kSlotState2b = 0x258;
constexpr std::uint32_t kSlotChat = 0x490;
constexpr std::uint32_t kSlotState4 = 0x5ac;
constexpr std::uint32_t kSlotGame = 0x6e8;
constexpr std::uint32_t kSlotState6 = 0x824;
constexpr std::uint32_t kGroupB7c = 0xb7c;
constexpr std::uint32_t kLastChatGroup = 0xc98;
constexpr std::uint32_t kLastChatName = 0xdb4;
constexpr std::uint32_t kGameValid = 0x820;
constexpr std::uint32_t kOptionMask = 0x6e4;
constexpr std::uint32_t kSelectionA = 0xe00;
constexpr std::uint32_t kSelectionB = 0xf28;
constexpr std::uint32_t kSelectionFlag = 0xf2c;
constexpr std::int32_t kInvalidZoneLine = 181;

S3RE_CODE_CONSTANT std::uint32_t kSetGroup = S3RE_CODE(0x00451120, CLobbyManager_SetGroup);  // CLobbyManager::SetGroup(slot, group, name)
S3RE_CODE_CONSTANT std::uint32_t kSetOptionMask = S3RE_CODE(0x00457030, CLobbyManager_SetOptionMask);
constexpr std::uint32_t kThrowAssert = 0x006119b0;
}  // namespace es

// How one of the strings starts and ends.
enum class Make { kTidy, kDefault, kFromChars };
enum class End { kErase, kDestructor };

void MakeEmpty(String* s, Make make) {
    if (make == Make::kFromChars) {
        FromEmptyText(s);
    } else {
        BuildEmpty(s, make == Make::kTidy ? EmptyStart::kTidy : EmptyStart::kDefault);
    }
}

void EndString(String* s, End end) {
    if (end == End::kErase) {
        EraseAndTidy(s);
    } else {
        Destroy(s);
    }
}

struct NewGroupCase {
    Dword type;
    std::uint32_t slot;
    Make name, second, first;  // made in this order: name, second, first
    End entryHost, first_, second_, name_;  // destroyed in this order (after ~CGroup)
};

// slot = CGroup(type, 0, &first, &second, 0, CGroupEntry(), 0, 0) with `name`.
void SetNewGroup(std::uintptr_t self, const NewGroupCase& c) {
    String name, second, first;
    MakeEmpty(&name, c.name);
    MakeEmpty(&second, c.second);
    MakeEmpty(&first, c.first);
    alignas(4) std::uint8_t entry[kEntryBytes];
    std::memset(entry, 0, sizeof(entry));  // frame leftovers in the original
    const Dword entryAt = CallThis(fn::kEntryConstruct, Addr(entry));
    alignas(4) std::uint8_t group[kGroupBytes];
    CallThis(fn::kGroupFull, Addr(group), c.type, 0, Addr(&first), Addr(&second), 0, entryAt, 0, 0);
    CallThis(es::kSetGroup, self, self + c.slot, Addr(group), Addr(&name));
    CallThis(fn::kGroupDestroy, Addr(group));
    EndString(reinterpret_cast<String*>(entry + kEntryHost), c.entryHost);
    EndString(&first, c.first_);
    EndString(&second, c.second_);
    EndString(&name, c.name_);
}

void ResetSelection(std::uintptr_t self) {
    Field<Dword>(self, es::kSelectionA) = es::kBack;
    Field<Dword>(self, es::kSelectionB) = es::kBack;
    Field<std::uint8_t>(self, es::kSelectionFlag) = 1;
}

}  // namespace

std::uint32_t __fastcall CLobbyManager_EnterState(CLobbyManager* self, void* edx, Dword state, Dword group,
                                                  Dword name);
using EnterStateFn = decltype(&CLobbyManager_EnterState);

S3RE_HOOK(0x00451160, CLobbyManager_EnterState, EnterStateFn, Original_CLobbyManager_EnterState,
          CLobbyManager_EnterState);

// Purpose: Switches the lobby manager to another screen state (or one back)
// and resets that state's group slot to a fresh group.
std::uint32_t __fastcall CLobbyManager_EnterState(CLobbyManager* self, void*, Dword state, Dword group, Dword name) {
    Dword& current = self->state;
    if (state != es::kBack) {
        current = state;
    } else {
        switch (current) {
        case 0:
        case 1:
            current = 0;
            break;
        case 2:
        case 4:
        case 6:
            current = 1;
            break;
        case 3:
            current = 2;
            break;
        case 5:
            current = self->start_mode;
            break;
        default: {
            S3RE_CALL(es::kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidZone, texts::kLobbyManagerFile,
                                                                     es::kInvalidZoneLine);
            break;
        }
        }
    }
    switch (current) {
    case 1:
        SetNewGroup(reinterpret_cast<std::uintptr_t>(self), {1, es::kSlotState1, Make::kTidy, Make::kTidy, Make::kTidy, End::kErase, End::kErase,
                           End::kErase, End::kErase});
        ResetSelection(reinterpret_cast<std::uintptr_t>(self));
        break;
    case 2: {
        SetNewGroup(reinterpret_cast<std::uintptr_t>(self), {2, es::kSlotState2, Make::kTidy, Make::kTidy, Make::kDefault, End::kDestructor,
                           End::kErase, End::kErase, End::kErase});
        String empty;
        MakeEmpty(&empty, Make::kDefault);
        CallThis(es::kSetGroup, reinterpret_cast<std::uintptr_t>(self), reinterpret_cast<std::uintptr_t>(self) + es::kSlotState2b, reinterpret_cast<std::uintptr_t>(self) + es::kGroupB7c, Addr(&empty));
        EraseAndTidy(&empty);
        CallThis(fn::kGroupClear, reinterpret_cast<std::uintptr_t>(self) + es::kLastChatGroup);
        break;
    }
    case 3:
        if ((CallThis(fn::kGroupIsValid, group) & 0xff) != 0) {
            CallThis(es::kSetGroup, reinterpret_cast<std::uintptr_t>(self), reinterpret_cast<std::uintptr_t>(self) + es::kSlotChat, group, name);
            msvc6::String_AssignSubstr(&self->last_chat_name, nullptr,
                                       reinterpret_cast<const String*>(static_cast<std::uintptr_t>(name)), 0,
                                       msvc6::detail::Npos());
        } else {
            CallThis(es::kSetGroup, reinterpret_cast<std::uintptr_t>(self), reinterpret_cast<std::uintptr_t>(self) + es::kSlotChat, reinterpret_cast<std::uintptr_t>(self) + es::kLastChatGroup,
                     reinterpret_cast<std::uintptr_t>(self) + es::kLastChatName);
        }
        break;
    case 4:
        SetNewGroup(reinterpret_cast<std::uintptr_t>(self), {3, es::kSlotState4, Make::kDefault, Make::kDefault, Make::kDefault, End::kDestructor,
                           End::kErase, End::kErase, End::kErase});
        CallThis(es::kSetOptionMask, reinterpret_cast<std::uintptr_t>(self), self->option_mask);
        break;
    case 5: {
        String empty;
        FromEmptyText(&empty);
        CallThis(es::kSetGroup, reinterpret_cast<std::uintptr_t>(self), reinterpret_cast<std::uintptr_t>(self) + es::kSlotGame, group, Addr(&empty));
        EraseAndTidy(&empty);
        if ((CallThis(fn::kGroupIsValid, group) & 0xff) == 0) {
            self->game_flag820 = 0;
        }
        break;
    }
    case 6:
        ResetSelection(reinterpret_cast<std::uintptr_t>(self));
        SetNewGroup(reinterpret_cast<std::uintptr_t>(self), {4, es::kSlotState6, Make::kFromChars, Make::kFromChars, Make::kFromChars,
                           End::kDestructor, End::kErase, End::kDestructor, End::kDestructor});
        break;
    default:
        break;
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the manager in a separate buffer (state 0..7, the
// saved state 0..7); the argument state -1 or 0..7; the group a scene
// record with id 0 or not, the name a real string. Faked: SetGroup (the
// slot, the group's type and id, the name by contents), ~CGroup, Clear,
// SetOptionMask, the assert. CGroupEntry and CGroup(...) run. Compared:
// scene, heap, calls, the manager.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kManagerBytes = 0xf40;
constexpr std::size_t kGroupAt = 0x200;

alignas(16) std::uint8_t g_manager[kManagerBytes];
alignas(16) std::uint8_t g_managerInitial[kManagerBytes];

Dword Rel(std::uintptr_t p) {
    return p >= Addr(g_manager) && p < Addr(g_manager) + kManagerBytes ? static_cast<Dword>(p - Addr(g_manager))
                                                                        : scene::Norm(static_cast<Dword>(p));
}

Dword __fastcall FakeSetGroup(std::uintptr_t self, void*, Dword slot, Dword group, Dword name) {
    scene::Log({0x451120u, Rel(self), Rel(slot), Rel(group), Field<Dword>(group, 0), Field<Dword>(group, 4)});
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(name));
    scene::Log({Rel(name), s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    return 0x51;
}
Dword __fastcall FakeGroupDestroy(std::uintptr_t, void*) {
    scene::Log({0x5dac50u});
    return 0;
}
Dword __fastcall FakeClear(std::uintptr_t self, void*) {
    scene::Log({0x5dadf0u, Rel(self)});
    return 0;
}
Dword __fastcall FakeOptionMask(std::uintptr_t self, void*, Dword mask) {
    scene::Log({0x457030u, Rel(self), mask});
    return 0;
}
Dword __fastcall FakeAssert(const char* text, const char*, std::int32_t line) {
    scene::Log({0x6119b0u, static_cast<Dword>(Addr(text)), static_cast<Dword>(line)});
    return 0;
}

int Compare(test::Context& ctx, EnterStateFn ours, int cases) {
    test::ScopedJump j1(es::kSetGroup, reinterpret_cast<const void*>(&FakeSetGroup));
    test::ScopedJump j2(fn::kGroupDestroy, reinterpret_cast<const void*>(&FakeGroupDestroy));
    test::ScopedJump j3(fn::kGroupClear, reinterpret_cast<const void*>(&FakeClear));
    test::ScopedJump j4(es::kSetOptionMask, reinterpret_cast<const void*>(&FakeOptionMask));
    test::ScopedJump j5(es::kThrowAssert, reinterpret_cast<const void*>(&FakeAssert));
    static std::uint8_t initial[scene::kSceneBytes];
    static std::uint8_t managerAfter[kManagerBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_managerInitial, sizeof(g_managerInitial));
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_managerInitial + offset, &value, 4); };
        put(manager::kState, fill.Below(8));
        put(es::kSavedState, fill.Below(8));
        // The last chat name: a string without buffer.
        put(es::kLastChatName + 4, 0);
        put(es::kLastChatName + 8, 0);
        put(es::kLastChatName + 12, 0);
        const Dword groupId = fill.Chance(1, 2) ? 0 : 1 + fill.Below(9);
        std::memcpy(initial + kGroupAt + 4, &groupId, 4);
        const Dword state = fill.Chance(1, 2) ? es::kBack : fill.Below(8);
        const Dword nameLength = fill.Below(4);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](EnterStateFn f) {
            std::memcpy(g_manager, g_managerInitial, sizeof(g_manager));
            return scene::Run(initial, options, [&] {
                String name;
                msvc6::String_FromChars(&name, nullptr, "Raum", nameLength);
                f(reinterpret_cast<CLobbyManager*>(Addr(g_manager)), nullptr, state, scene::SceneAt(kGroupAt), Addr(&name));
                msvc6::String_Tidy(&name, nullptr, 1);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CLobbyManager_EnterState);
        std::memcpy(managerAfter, g_manager, sizeof(managerAfter));
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "EnterState", i)) {
            ++failures;
        } else {
            // The last chat name's buffer pointer is a heap address (same
            // offsets in both runs: compared by the heap log); compare the rest.
            std::memcpy(managerAfter + es::kLastChatName + 4, g_manager + es::kLastChatName + 4, 4);
            if (std::memcmp(managerAfter, g_manager, sizeof(managerAfter)) != 0) {
                ctx.Fail(__FILE__, __LINE__, "EnterState case %d: the manager differs", i);
                ++failures;
            }
        }
    }
    return failures;
}

}  // namespace

// Wrong: one level back from state 3 goes to 1.
std::uint32_t __fastcall WrongEnterState(std::uintptr_t self, void* edx, Dword state, Dword group, Dword name) {
    if (state == es::kBack && Field<Dword>(self, manager::kState) == 3) {
        state = 1;
    }
    return CLobbyManager_EnterState(reinterpret_cast<CLobbyManager*>(self), edx, state, group, name);
}

S3RE_TEST(LobbyEnterState_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, &CLobbyManager_EnterState, 3000), 0); }

S3RE_TEST(LobbyEnterState_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<EnterStateFn>(&WrongEnterState), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
