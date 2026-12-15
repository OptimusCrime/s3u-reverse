// CLobbyManager::TakeStatusMessage (0x00452510, Dirk\LobbyManager.cpp;
// r20-part2; was Lobby_sub_452510). thiscall (DirkPlayer* message)
// ret 4 -> AL: whether the lobby client had a status message
// (CLobbyClient::TakeStatusMessage 0x5dd530 on +4 fills `message`). Callers:
// CLobbyDialog 0x4482d0, CGameLaunchDialog::CheckLobbyConnection 0x490f30,
// CLogicThread::PollLobbyStatus 0x540980 (they loop while it returns true).
// With a message (kind = NetPlayer 0x49fbb0, value = GetMember4 0x618250,
// group id = GetMember8 0x451100):
// - kind 1, value 0 (probably "a group request failed"): a group with that
//   id and otherwise empty (two empty strings, a default CGroupEntry
//   0x5e3aa0, CGroup_full 0x5da8a0(id, 0, &second, &first, 0, entry, 0,
//   0)); in state 3 (chat, the group +0x490) and state 5 (game, +0x6e8):
//   when the state's group is not valid (0x5da3a0) it becomes that group
//   (operator= 0x5db590), otherwise the client leaves it (LeaveGroup
//   0x5dd520); in other states the client leaves it. The group, the
//   entry's host string and the two strings destroyed.
// - kind 2 with a value: only in state 3: the same group (the second string
//   from string("", -1) 0x401a10); when it has the chat group's id (0x606ac0)
//   the chat group is cleared (0x5dadf0) and ChangeState 0x4520e0(2, new
//   CGroup() 0x5da750, string("")): back to the zone.
// - kind 6 with a value (the lobby connection is lost): ChangeState(0, new
//   CGroup(), string("")).
//
// Not mirrored: the unwinding (funcinfo of 0x638013, 73 states) of the
// local strings and groups; none of the callees throws in the lobby (as in
// lobby_manager_create_game.cpp).
// Known differences (uninitialized stack data, docs/reimplementation_notes.md):
// the strings' allocator bytes (ours 0); the group's entry fields that
// CGroupEntry 0x5e3aa0 leaves unset (+0x3c, +0x40, +0x68, +0x6c of the
// group) are frame leftovers in the original, ours 0 (the entry buffer is
// zeroed); operator= copies them into the state's group, where nothing
// reads them (the address part is sockaddr padding, as for CreateGame).
// Likewise the dwords +0x78..+0x80 that CGroup() 0x5da750 leaves unset in
// the group ChangeState gets (ours 0).

#include "game/ui/game_settings_layout.h"
#include "game/call.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

S3RE_CODE_CONSTANT std::uint32_t kTakeStatusMessage = S3RE_CODE(0x005dd530, LobbyClient_CLobbyClient_TakeStatusMessage);  // CLobbyClient::TakeStatusMessage

constexpr std::uint32_t kStateChat = 3;  // CLobbyManager states
constexpr std::uint32_t kStateGame = 5;
constexpr std::uint32_t kStateZone = 2;
constexpr std::uint32_t kStateOffline = 0;

constexpr Dword kKindGroupFailed = 1;  // Dirk::CPlayer::NetPlayer of a status message
constexpr Dword kKindGroupGone = 2;
constexpr Dword kKindDisconnected = 6;

// The two strings, the entry and the group of the "group with this id".
struct GroupFrame {
    String first;
    String second;
    alignas(4) std::uint8_t entry[kEntryBytes];
    alignas(4) std::uint8_t group[kGroupBytes];
};

enum class SecondString { kEmpty, kFromChars };

void BuildGroup(GroupFrame& f, Dword message, EmptyStart start, SecondString second) {
    BuildEmpty(&f.first, start);
    if (second == SecondString::kEmpty) {
        BuildEmpty(&f.second, start);
    } else {
        FromEmptyText(&f.second);
    }
    std::memset(f.entry, 0, sizeof(f.entry));  // frame leftovers in the original (see the header)
    const Dword entry = CallThis(fn::kEntryConstruct, Addr(f.entry));
    const Dword id = CallThis(fn::kGetMember8, message);
    CallThis(fn::kGroupFull, Addr(f.group), id, 0, Addr(&f.second), Addr(&f.first), 0, entry, 0, 0);
}

enum class EntryEnd { kErase, kDestructor };

void DestroyGroup(GroupFrame& f, EntryEnd entryEnd, bool stringsByDestructor) {
    CallThis(fn::kGroupDestroy, Addr(f.group));
    auto* const host = reinterpret_cast<String*>(f.entry + kEntryHost);
    if (entryEnd == EntryEnd::kErase) {
        EraseAndTidy(host);
    } else {
        Destroy(host);
    }
    if (stringsByDestructor) {
        Destroy(&f.second);
        Destroy(&f.first);
    } else {
        EraseAndTidy(&f.second);
        EraseAndTidy(&f.first);
    }
}

// 0x45256b..0x45304c: kind 1, value 0.
void OnGroupFailed(std::uintptr_t self, Dword message) {
    const Dword state = Field<Dword>(self, manager::kState);
    const Dword client = Field<Dword>(self, manager::kClient);
    GroupFrame f;
    if (state == kStateChat || state == kStateGame) {
        const std::uintptr_t current = self + (state == kStateChat ? manager::kChatGroup : manager::kGameGroup);
        const bool valid = (CallThis(fn::kGroupIsValid, current) & 0xff) != 0;
        // State 5 builds its strings with string(allocator) when the group
        // is valid; state 3 always with _Tidy(false).
        const EmptyStart start = state == kStateGame && valid ? EmptyStart::kDefault : EmptyStart::kTidy;
        BuildGroup(f, message, start, SecondString::kEmpty);
        if (valid) {
            CallThis(fn::kLeaveGroup, client, Addr(f.group));
        } else {
            CallThis(fn::kGroupAssign, current, Addr(f.group));
        }
        DestroyGroup(f, state == kStateChat ? EntryEnd::kErase : EntryEnd::kDestructor, false);
        return;
    }
    BuildGroup(f, message, EmptyStart::kDefault, SecondString::kEmpty);
    CallThis(fn::kLeaveGroup, client, Addr(f.group));
    DestroyGroup(f, EntryEnd::kDestructor, false);
}

// ChangeState(state, a new CGroup(), string("")).
void ChangeStateEmpty(std::uintptr_t self, Dword state) {
    String text;
    FromEmptyText(&text);
    alignas(4) std::uint8_t group[kGroupBytes] = {};  // +0x78..+0x80 stay frame leftovers in the original
    const Dword made = CallThis(fn::kGroupDefault, Addr(group));
    reinterpret_cast<CLobbyManager*>(self)->ChangeState(state, made, Addr(&text));
    CallThis(fn::kGroupDestroy, Addr(group));
    Destroy(&text);
}

// 0x453070..0x453245: kind 2 with a value.
void OnGroupGone(std::uintptr_t self, Dword message) {
    if (Field<Dword>(self, manager::kState) != kStateChat) {
        return;
    }
    GroupFrame f;
    BuildGroup(f, message, EmptyStart::kDefault, SecondString::kFromChars);
    const std::uintptr_t chat = self + manager::kChatGroup;
    const bool same = (CallThis(fn::kGroupEquals, chat, Addr(f.group)) & 0xff) != 0;
    CallThis(fn::kGroupDestroy, Addr(f.group));
    Destroy(reinterpret_cast<String*>(f.entry + kEntryHost));
    Destroy(&f.second);
    Destroy(&f.first);
    if (same) {
        CallThis(fn::kGroupClear, chat);
        ChangeStateEmpty(self, kStateZone);
    }
}

}  // namespace

std::uint32_t __fastcall CLobbyManager_TakeStatusMessage(CLobbyManager* self, void* edx, Dword message);
using TakeStatusMessageFn = decltype(&CLobbyManager_TakeStatusMessage);

S3RE_HOOK(0x00452510, CLobbyManager_TakeStatusMessage, TakeStatusMessageFn, Original_CLobbyManager_TakeStatusMessage,
          CLobbyManager_TakeStatusMessage);

// Purpose: Takes the next status message of the lobby connection and
// reacts to it: a failed group request (keep or leave that group), the
// chat group closed (back to the zone) or the connection lost (offline).
std::uint32_t __fastcall CLobbyManager_TakeStatusMessage(CLobbyManager* self, void*, Dword message) {
    const Dword taken = CallThis(kTakeStatusMessage, self->client, message) & 0xff;
    if (taken == 0) {
        return taken;
    }
    // The kind is read again for every test, as the original does.
    if (reinterpret_cast<DirkPlayer*>(message)->NetPlayer() == kKindGroupFailed &&
        CallThis(fn::kGetMember4, message) == 0) {
        OnGroupFailed(reinterpret_cast<std::uintptr_t>(self), message);
    } else if (reinterpret_cast<DirkPlayer*>(message)->NetPlayer() == kKindGroupGone &&
               CallThis(fn::kGetMember4, message) != 0) {
        OnGroupGone(reinterpret_cast<std::uintptr_t>(self), message);
    } else if (reinterpret_cast<DirkPlayer*>(message)->NetPlayer() == kKindDisconnected &&
               CallThis(fn::kGetMember4, message) != 0) {
        ChangeStateEmpty(reinterpret_cast<std::uintptr_t>(self), kStateOffline);
    }
    return taken;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the manager at scene +0x400 (state 0..6, mostly 3
// or 5; the chat and game groups' ids random or 0), the message at +0x40.
// TakeStatusMessage, LeaveGroup, ChangeState, CGroup::operator= and Clear
// are fakes (the message's kind 1, 2, 6 or other, its value 0 or not, its
// id sometimes the chat group's); the group passed is recorded by contents
// (testing::RecordGroup). The strings, the entry and the group code run.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
using testing::N;
using testing::Record;
using testing::RecordGroup;
using testing::RecordString;

constexpr std::size_t kThis = 0x400;
constexpr std::size_t kMessage = 0x40;

Dword __fastcall FakeTakeStatus(Dword client, void*, Dword message) {
    Record({0x5dd530u, client, N(message)});
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 6)) {
        return 0x1200;  // AL 0: nothing taken
    }
    static constexpr Dword kKinds[] = {1, 1, 2, 2, 6, 6, 0, 3};
    auto* const words = reinterpret_cast<Dword*>(static_cast<std::uintptr_t>(message));
    words[0] = kKinds[rng.Below(8)];
    words[1] = rng.Chance(1, 2) ? 0 : rng.Next32();
    words[2] = rng.Chance(1, 2) ? Field<Dword>(scene::SceneAt(kThis), manager::kChatGroup + 4) : rng.Next32();
    return 0x3400 | (1 + rng.Below(255));
}
Dword __fastcall FakeLeaveGroup(Dword client, void*, Dword group) {
    Record({0x5dd520u, client});
    RecordGroup(group);
    return scene::Current().rng.Next32();
}
Dword __fastcall FakeChangeState(std::uintptr_t self, void*, Dword state, Dword group, Dword text) {
    Record({0x4520e0u, N(static_cast<Dword>(self)), state});
    RecordGroup(group);
    RecordString(text);
    return 0;
}
Dword __fastcall FakeGroupAssign(std::uintptr_t self, void*, Dword group) {
    Record({0x5db590u, N(static_cast<Dword>(self))});
    RecordGroup(group);
    return static_cast<Dword>(self);
}
Dword __fastcall FakeGroupClear(std::uintptr_t self, void*) {
    Record({0x5dadf0u, N(static_cast<Dword>(self))});
    return 0;
}

int Compare(test::Context& ctx, TakeStatusMessageFn ours, int cases) {
    test::ScopedJump j1(kTakeStatusMessage, reinterpret_cast<const void*>(&FakeTakeStatus));
    test::ScopedJump j2(fn::kLeaveGroup, reinterpret_cast<const void*>(&FakeLeaveGroup));
    test::ScopedJump j3(fn::kChangeState, reinterpret_cast<const void*>(&FakeChangeState));
    test::ScopedJump j4(fn::kGroupAssign, reinterpret_cast<const void*>(&FakeGroupAssign));
    test::ScopedJump j5(fn::kGroupClear, reinterpret_cast<const void*>(&FakeGroupClear));
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(scene::Current().scene, scene::kSceneBytes);
        const std::uintptr_t self = scene::SceneAt(kThis);
        static constexpr Dword kStates[] = {3, 3, 5, 5, 0, 1, 2, 4, 6};
        Field<Dword>(self, manager::kState) = kStates[fill.Below(9)];
        if (fill.Chance(1, 3)) {
            Field<Dword>(self, manager::kChatGroup + 4) = 0;
        }
        if (fill.Chance(1, 3)) {
            Field<Dword>(self, manager::kGameGroup + 4) = 0;
        }
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        scene::RunOptions options;
        options.seed = fill.Next64();
        std::vector<Dword> recorded[2];
        const auto run = [&](TakeStatusMessageFn f, std::vector<Dword>* out) {
            testing::Recorded().clear();
            scene::Result result = scene::Run(initial, options,
                                              [&] { return f(reinterpret_cast<CLobbyManager*>(self), nullptr, scene::SceneAt(kMessage)) & 0xff; });
            *out = testing::Recorded();
            return result;
        };
        const scene::Result a = run(Original_CLobbyManager_TakeStatusMessage, &recorded[0]);
        const scene::Result b = run(ours, &recorded[1]);
        bool same = scene::Same(ctx, a, b, 0xff, "TakeStatusMessage", i);
        same &= testing::SameRecorded(ctx, recorded[0], recorded[1]);
        if (!same) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: in state 5 the game group is always replaced.
std::uint32_t __fastcall WrongTakeStatus(std::uintptr_t self, void* edx, Dword message) {
    if (Field<Dword>(self, manager::kState) == kStateGame) {
        const Dword saved = Field<Dword>(self, manager::kGameGroup + 4);
        Field<Dword>(self, manager::kGameGroup + 4) = 0;
        const std::uint32_t result = CLobbyManager_TakeStatusMessage(reinterpret_cast<CLobbyManager*>(self), edx, message);
        Field<Dword>(self, manager::kGameGroup + 4) = saved;
        return result;
    }
    return CLobbyManager_TakeStatusMessage(reinterpret_cast<CLobbyManager*>(self), edx, message);
}

}  // namespace

S3RE_TEST(LobbyTakeStatusMessage_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyManager_TakeStatusMessage, 2000), 0);
}

S3RE_TEST(LobbyTakeStatusMessage_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<TakeStatusMessageFn>(&WrongTakeStatus), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
