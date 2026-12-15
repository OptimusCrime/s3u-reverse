// CLobbyManager::StartGame (0x00455340, Dirk\LobbyManager.cpp; r20-part2;
// was Lobby_sub_455340). thiscall (mask) ret 4; EAX is what ~CGroup left
// (one caller, CGameLaunchDialog::OnWarp 0x48c820, ignores it).
//   CGroup option (CGroup() 0x5da750);
//   the lowest set bit k of the mask's 9 option bits (none: skipped):
//     option = CGroup(30 + k, 0, &second, &first, 0, CGroupEntry(), 0, 0)
//     (the types SetOptionMask 0x457030 gives the option groups), built
//     in a temporary and assigned (operator= 0x5db590);
//   client (+4)->CreateGroup(&option, &game group +0x6e8) 0x5dd610;
//   client->UpdateGroup(+0x6e8, 12, &c, &b, &a, the game group's flags
//     (GetMemberDword2C 0x49d8f0) without 0x1000, 0, CGroupInfo(), 0, 0)
//     0x5dd5d0 (a, b, c: string("", -1));
//   the started list (+0x804) gets the option (insert 0x458a20);
//   byte +0x821 = 1.
// The two strings of the option group are empty, built and destroyed per
// bit as the original does (_Tidy start or string(allocator), then from ""
// through two temporaries, or string("", -1) 0x401a10; erase + _Tidy(true)
// or ~string): bits 0, 1 _Tidy/_Tidy; 2 _Tidy/allocator; 3..6
// allocator/allocator; 7 allocator/string("") (first ~string); 8
// string("")/string("") (both ~string).
// Known differences (uninitialized stack data): the strings' allocator
// bytes and the CGroupEntry's frame leftovers (ours 0; see
// lobby_manager_status.cpp). Not mirrored: the unwinding (funcinfo of
// 0x638967; only out-of-memory can throw).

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

namespace sg {
constexpr std::uint32_t kGameGroup = 0x6e8;
constexpr std::uint32_t kStartedList = 0x804;
constexpr std::uint32_t kStarted = 0x821;
constexpr std::uint32_t kOptionBits = 9;
constexpr Dword kFirstOptionType = 30;
constexpr Dword kUpdateKind = 12;
constexpr Dword kFlagToClear = 0x1000;
constexpr std::uint32_t kGroupInfoBytes = 0x88;
constexpr std::uint32_t kGroupInfoHost = 0x14;

S3RE_CODE_CONSTANT std::uint32_t kCreateGroup = S3RE_CODE(0x005dd610, LobbyClient_CLobbyClient_CreateGroup);  // CLobbyClient::CreateGroup
S3RE_CODE_CONSTANT std::uint32_t kUpdateGroup = S3RE_CODE(0x005dd5d0, LobbyClient_CLobbyClient_UpdateGroup);  // CLobbyClient::UpdateGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupFlags = S3RE_CODE(0x0049d8f0, GetMemberDword2C);   // GetMemberDword2C
S3RE_CODE_CONSTANT std::uint32_t kGroupInfo = S3RE_CODE(0x005e2d20, Lobby_CGroupInfo_Construct);    // Lobby::CGroupInfo::CGroupInfo
S3RE_CODE_CONSTANT std::uint32_t kListInsert = S3RE_CODE(0x00458a20, LobbyGroupVector_Insert);   // WCValSortedVector<CGroup>::insert
}  // namespace sg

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

struct OptionStrings {
    Make first, second;
    End firstEnd, secondEnd;
};

// Per option bit: how the two strings are built and destroyed.
constexpr OptionStrings kOptionStrings[sg::kOptionBits] = {
    {Make::kTidy, Make::kTidy, End::kErase, End::kErase},
    {Make::kTidy, Make::kTidy, End::kErase, End::kErase},
    {Make::kTidy, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kFromChars, End::kDestructor, End::kErase},
    {Make::kFromChars, Make::kFromChars, End::kDestructor, End::kDestructor},
};

// 0x455384..0x456368: option = the group of the option bit `bit`.
void AssignOptionGroup(std::uintptr_t option, std::uint32_t bit) {
    const OptionStrings& how = kOptionStrings[bit];
    String first, second;
    MakeEmpty(&first, how.first);
    MakeEmpty(&second, how.second);
    alignas(4) std::uint8_t entry[kEntryBytes];
    std::memset(entry, 0, sizeof(entry));  // frame leftovers in the original
    const Dword entryAt = CallThis(fn::kEntryConstruct, Addr(entry));
    alignas(4) std::uint8_t group[kGroupBytes];
    CallThis(fn::kGroupFull, Addr(group), sg::kFirstOptionType + bit, 0, Addr(&second), Addr(&first), 0, entryAt, 0,
             0);
    CallThis(fn::kGroupAssign, option, Addr(group));
    CallThis(fn::kGroupDestroy, Addr(group));
    Destroy(reinterpret_cast<String*>(entry + kEntryHost));
    EndString(&second, how.secondEnd);
    EndString(&first, how.firstEnd);
}

}  // namespace

std::uint32_t __fastcall CLobbyManager_StartGame(CLobbyManager* self, void* edx, Dword mask);
using StartGameFn = decltype(&CLobbyManager_StartGame);

S3RE_HOOK(0x00455340, CLobbyManager_StartGame, StartGameFn, Original_CLobbyManager_StartGame, CLobbyManager_StartGame);

// Purpose: Starts the lobby game: creates the group of the game's first
// chosen option in the game group, updates the game group (no longer
// flag 0x1000, probably "open") and remembers the game as started.
std::uint32_t __fastcall CLobbyManager_StartGame(CLobbyManager* self, void*, Dword mask) {
    alignas(4) std::uint8_t option[kGroupBytes];
    std::memset(option, 0, sizeof(option));  // CGroup() leaves bytes unset: frame leftovers in the original
    CallThis(fn::kGroupDefault, Addr(option));
    for (std::uint32_t bit = 0; bit < sg::kOptionBits; ++bit) {
        if ((mask & (1u << bit)) != 0) {
            AssignOptionGroup(Addr(option), bit);
            break;
        }
    }
    const Dword client = self->client;
    const std::uintptr_t game = reinterpret_cast<std::uintptr_t>(self) + sg::kGameGroup;
    CallThis(sg::kCreateGroup, client, Addr(option), game);
    String a, b, c;
    FromEmptyText(&a);
    FromEmptyText(&b);
    FromEmptyText(&c);
    alignas(4) std::uint8_t info[sg::kGroupInfoBytes];
    std::memset(info, 0, sizeof(info));  // frame leftovers in the original
    const Dword infoAt = CallThis(sg::kGroupInfo, Addr(info));
    const Dword flags = CallThis(sg::kGroupFlags, game) & ~sg::kFlagToClear;
    CallThis(sg::kUpdateGroup, client, game, sg::kUpdateKind, Addr(&c), Addr(&b), Addr(&a), flags, 0, infoAt, 0, 0);
    Destroy(reinterpret_cast<String*>(info + sg::kGroupInfoHost));
    Destroy(&c);
    Destroy(&b);
    Destroy(&a);
    CallThis(sg::kListInsert, reinterpret_cast<std::uintptr_t>(self) + sg::kStartedList, Addr(option));
    self->game_flag821 = 1;
    CallThis(fn::kGroupDestroy, Addr(option));
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the manager in a separate buffer (client +4 a scene
// address); the mask: no option bit, or a lowest bit 0..8 with random
// higher bits. Faked: CreateGroup (the option group's vtable, id and
// strings),
// UpdateGroup (its arguments, the strings by contents), the flags getter
// (a random value), insert (likewise). CGroup(),
// CGroup(...), operator=, ~CGroup, CGroupEntry, CGroupInfo run. Compared:
// scene, heap, calls, the manager.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kManagerBytes = 0x900;

alignas(16) std::uint8_t g_manager[kManagerBytes];
alignas(16) std::uint8_t g_managerInitial[kManagerBytes];
Dword g_flags = 0;

Dword Rel(std::uintptr_t p) {
    return p >= Addr(g_manager) && p < Addr(g_manager) + kManagerBytes ? static_cast<Dword>(p - Addr(g_manager))
                                                                        : scene::Norm(static_cast<Dword>(p));
}

void LogGroup(Dword group) {
    for (std::uint32_t i = 0; i < 10; ++i) {
        if (i == 2 || i == 6) {
            continue;  // the strings' allocator bytes (frame leftovers in the original)
        }
        scene::Log({scene::Norm(Field<Dword>(group, 4 * i))});
    }
}

void LogString(Dword s) {
    const auto* str = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(s));
    scene::Log({str->len, str->ptr == nullptr ? 0u : 1u});
}

Dword __fastcall FakeCreateGroup(std::uintptr_t self, void*, Dword group, Dword game) {
    scene::Log({0x5dd610u, Rel(self), Rel(game)});
    LogGroup(group);
    return 0x61;
}
Dword __fastcall FakeUpdateGroup(std::uintptr_t self, void*, Dword game, Dword kind, Dword c, Dword b, Dword a,
                                 Dword flags, Dword x, Dword info, Dword y, Dword z) {
    scene::Log({0x5dd5d0u, Rel(self), Rel(game), kind, flags, x, y, z, scene::Norm(info)});
    LogString(c);
    LogString(b);
    LogString(a);
    return 0x62;
}
Dword __fastcall FakeFlags(std::uintptr_t self, void*) {
    scene::Log({0x49d8f0u, Rel(self)});
    return g_flags;
}
Dword __fastcall FakeInsert(std::uintptr_t self, void*, Dword group) {
    scene::Log({0x458a20u, Rel(self)});
    LogGroup(group);
    return 0x63;
}

int Compare(test::Context& ctx, StartGameFn ours, int cases) {
    test::ScopedJump j1(sg::kCreateGroup, reinterpret_cast<const void*>(&FakeCreateGroup));
    test::ScopedJump j2(sg::kUpdateGroup, reinterpret_cast<const void*>(&FakeUpdateGroup));
    test::ScopedJump j3(sg::kGroupFlags, reinterpret_cast<const void*>(&FakeFlags));
    test::ScopedJump j4(sg::kListInsert, reinterpret_cast<const void*>(&FakeInsert));
    static std::uint8_t initial[scene::kSceneBytes];
    static std::uint8_t managerAfter[kManagerBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_managerInitial, sizeof(g_managerInitial));
        const Dword lowest = fill.Below(sg::kOptionBits + 1);
        const Dword mask = lowest == sg::kOptionBits ? fill.Next32() & ~0x1ffu  // raw-ok: the nine option bits
                                                     : (fill.Next32() << (lowest + 1)) | (1u << lowest);
        g_flags = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](StartGameFn f) {
            std::memcpy(g_manager, g_managerInitial, sizeof(g_manager));
            const Dword client = scene::SceneAt(0x100);
            std::memcpy(g_manager + manager::kClient, &client, 4);
            return scene::Run(initial, options, [&] {
                f(reinterpret_cast<CLobbyManager*>(Addr(g_manager)), nullptr, mask);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CLobbyManager_StartGame);
        std::memcpy(managerAfter, g_manager, sizeof(managerAfter));
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "StartGame", i)) {
            ++failures;
        } else if (std::memcmp(managerAfter, g_manager, sizeof(managerAfter)) != 0) {
            ctx.Fail(__FILE__, __LINE__, "StartGame case %d: the manager differs", i);
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: the highest option bit wins instead of the lowest.
std::uint32_t __fastcall WrongStartGame(std::uintptr_t self, void* edx, Dword mask) {
    Dword top = 0;
    for (std::uint32_t bit = 0; bit < sg::kOptionBits; ++bit) {
        if ((mask & (1u << bit)) != 0) {
            top = 1u << bit;
        }
    }
    return CLobbyManager_StartGame(reinterpret_cast<CLobbyManager*>(self), edx, top);
}

S3RE_TEST(LobbyStartGame_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, &CLobbyManager_StartGame, 3000), 0); }

S3RE_TEST(LobbyStartGame_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<StartGameFn>(&WrongStartGame), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
