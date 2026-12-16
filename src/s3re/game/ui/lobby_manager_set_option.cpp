// CLobbyManager::SetOption (0x004564a0, Dirk\LobbyManager.cpp; r20-part2;
// was Lobby_sub_4564a0). thiscall (on, type) ret 8; EAX is what the last
// call left (the one caller, SetOptionMask 0x457030, ignores it).
// The option groups live in the sorted vector +0x6c8 (vtable slot 3 =
// find(group, mode, &position); count +0x6dc; data +0x6d0; index mapping
// 0x44d600).
//   on == 0: if the vector contains (0x5dfba0) the group of `type`, its
//     index (0x5dfca0) is looked up, the element released (ReleaseGroup
//     0x451eb0) and removed (removeAt 0x4588d0);
//   on != 0: unless the vector is not empty and find(group, 0) succeeds:
//     the group is inserted at the position find(group, 3) gives (0
//     when empty; insertAt 0x4591f0); its position p = find(group, 1)
//     (-1 when empty or not found); SetGroup 0x451120(element p, a
//     fresh group of `type`, "").
// Each lookup uses a fresh CGroup(type, 0, &second, &first, 0,
// CGroupEntry(), 0, 0) with empty strings: for on != 0 built by
// string(allocator) and "" through two temporaries, destroyed by erase +
// _Tidy(true); for on == 0 by string("", -1) 0x401a10 and ~string.
// Known differences (uninitialized stack data): the strings' allocator
// bytes and the CGroupEntry's frame leftovers (ours 0; see
// lobby_manager_status.cpp). Not mirrored: the unwinding (funcinfo of
// 0x638c1f; only out-of-memory can throw).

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

namespace so {
constexpr std::uint32_t kOptions = 0x6c8;  // WCValSortedVector<CGroup>
constexpr std::uint32_t kOptionsData = 0x6d0;
constexpr std::uint32_t kOptionsCount = 0x6dc;
constexpr std::uint32_t kFindSlot = 0xc;  // virtual slot 3: find(group, mode, &position)
constexpr Dword kFindExisting = 0;
constexpr Dword kFindPosition = 1;
constexpr Dword kFindInsertAt = 3;
constexpr Dword kNotFound = 0xffffffffu;

S3RE_CODE_CONSTANT std::uint32_t kContains = S3RE_CODE(0x005dfba0, SortedVector_Contains_5dfba0);  // WCValSortedVector::contains
S3RE_CODE_CONSTANT std::uint32_t kIndexOf = S3RE_CODE(0x005dfca0, SortedVector_Index_5dfca0);   // WCValSortedVector::index
S3RE_CODE_CONSTANT std::uint32_t kSlot = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);      // the element slot of an index
S3RE_CODE_CONSTANT std::uint32_t kReleaseGroup = S3RE_CODE(0x00451eb0, CLobbyManager_ReleaseGroup);
S3RE_CODE_CONSTANT std::uint32_t kRemoveAt = S3RE_CODE(0x004588d0, LobbyGroupVector_RemoveAt);
S3RE_CODE_CONSTANT std::uint32_t kInsertAt = S3RE_CODE(0x004591f0, LobbyGroupVector_InsertAt);
S3RE_CODE_CONSTANT std::uint32_t kSetGroup = S3RE_CODE(0x00451120, CLobbyManager_SetGroup);
}  // namespace so

enum class Strings { kBuilt, kFromChars };

// A CGroup(type, ...) with empty strings, alive for one lookup.
class TypeGroup {
public:
    TypeGroup(Dword type, Strings how) : how_(how) {
        if (how == Strings::kBuilt) {
            BuildEmpty(&first_, EmptyStart::kDefault);
            BuildEmpty(&second_, EmptyStart::kDefault);
        } else {
            FromEmptyText(&first_);
            FromEmptyText(&second_);
        }
        std::memset(entry_, 0, sizeof(entry_));  // frame leftovers in the original
        const Dword entry = CallThis(fn::kEntryConstruct, Addr(entry_));
        CallThis(fn::kGroupFull, Addr(group_), type, 0, Addr(&second_), Addr(&first_), 0, entry, 0, 0);
    }
    ~TypeGroup() {
        CallThis(fn::kGroupDestroy, Addr(group_));
        Destroy(reinterpret_cast<String*>(entry_ + kEntryHost));
        if (how_ == Strings::kBuilt) {
            EraseAndTidy(&second_);
            EraseAndTidy(&first_);
        } else {
            Destroy(&second_);
            Destroy(&first_);
        }
    }
    TypeGroup(const TypeGroup&) = delete;
    TypeGroup& operator=(const TypeGroup&) = delete;

    std::uintptr_t get() { return Addr(group_); }

private:
    Strings how_;
    String first_;
    String second_;
    alignas(4) std::uint8_t entry_[kEntryBytes];
    alignas(4) std::uint8_t group_[kGroupBytes];
};

Dword Find(std::uintptr_t options, std::uintptr_t group, Dword mode, Dword* position) {
    return CallThis(Field<Dword>(Field<Dword>(options, 0), so::kFindSlot), options, group, mode, Addr(position));
}

std::uintptr_t Element(CLobbyManager* self, Dword index) {
    const Dword slot = CallThis(so::kSlot, reinterpret_cast<std::uintptr_t>(self) + so::kOptions, index);
    return Field<Dword>(reinterpret_cast<std::uintptr_t>(self), so::kOptionsData) + slot * kGroupBytes;
}

// 0x456e40..0x45700c.
void RemoveOption(CLobbyManager* self, Dword type) {
    const std::uintptr_t options = reinterpret_cast<std::uintptr_t>(self) + so::kOptions;
    Dword contains;
    {
        TypeGroup group(type, Strings::kFromChars);
        contains = CallThis(so::kContains, options, group.get());
    }
    if (contains == 0) {
        return;
    }
    Dword index;
    {
        TypeGroup group(type, Strings::kFromChars);
        index = CallThis(so::kIndexOf, options, group.get());
    }
    reinterpret_cast<CLobbyManager*>(reinterpret_cast<std::uintptr_t>(self))->ReleaseGroup(Element(self, index));
    CallThis(so::kRemoveAt, options, index);
}

// 0x4564d9..0x456e3b.
void AddOption(CLobbyManager* self, Dword type) {
    const std::uintptr_t options = reinterpret_cast<std::uintptr_t>(self) + so::kOptions;
    bool found;
    {
        TypeGroup group(type, Strings::kBuilt);
        Dword position = 0;
        found = self->zone_groups.length != 0 &&
                Find(options, group.get(), so::kFindExisting, &position) != 0;
    }
    if (found) {
        return;
    }
    {
        TypeGroup group(type, Strings::kBuilt);
        Dword position = 0;
        if (self->zone_groups.length != 0) {
            Find(options, group.get(), so::kFindInsertAt, &position);
        }
        CallThis(so::kInsertAt, options, position, group.get());
    }
    Dword index;
    {
        TypeGroup group(type, Strings::kBuilt);
        Dword position = 0;
        index = self->zone_groups.length != 0 &&
                        Find(options, group.get(), so::kFindPosition, &position) != 0
                    ? position
                    : so::kNotFound;
    }
    String name;
    BuildEmpty(&name, EmptyStart::kDefault);
    {
        TypeGroup group(type, Strings::kBuilt);
        reinterpret_cast<CLobbyManager*>(reinterpret_cast<std::uintptr_t>(self))->SetGroup(Element(self, index), group.get(), Addr(&name));
    }
    EraseAndTidy(&name);
}

}  // namespace

std::uint32_t __fastcall CLobbyManager_SetOption(CLobbyManager* self, void* edx, Dword on, Dword type);
using SetOptionFn = decltype(&CLobbyManager_SetOption);

S3RE_HOOK(0x004564a0, CLobbyManager_SetOption, SetOptionFn, Original_CLobbyManager_SetOption,
          CLobbyManager_SetOption);

// Purpose: Turns one game option on or off in the lobby: adds or removes the
// option's group (type 30 + option) in the manager's list of option groups.
std::uint32_t __fastcall CLobbyManager_SetOption(CLobbyManager* self, void*, Dword on, Dword type) {
    if (on == 0) {
        RemoveOption(self, type);
    } else {
        AddOption(self, type);
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the manager in a separate buffer (the vector's
// vtable a scene vtable whose slot 3 is faked, count 0..3, data a scene
// address); on 0 or not, the type 30..38. Faked: find (the group's id and
// the mode; a random result and position), contains, index, the slot
// mapping, ReleaseGroup, removeAt, insertAt, SetGroup (the group's id, the
// name's length). CGroupEntry, CGroup(...), ~CGroup run. Compared: scene,
// heap, calls, the manager.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kManagerBytes = 0x700;
constexpr std::size_t kVtable = 0x40;

alignas(16) std::uint8_t g_manager[kManagerBytes];
alignas(16) std::uint8_t g_managerInitial[kManagerBytes];
test::Rng g_answers(1);

Dword Rel(std::uintptr_t p) {
    return p >= Addr(g_manager) && p < Addr(g_manager) + kManagerBytes ? static_cast<Dword>(p - Addr(g_manager))
                                                                        : scene::Norm(static_cast<Dword>(p));
}
Dword GroupId(Dword group) { return Field<Dword>(group, 4); }

Dword __fastcall FakeFind(std::uintptr_t self, void*, Dword group, Dword mode, Dword position) {
    const Dword result = g_answers.Below(2);
    const Dword at = g_answers.Below(4);
    scene::Log({0xf1du, Rel(self), GroupId(group), mode, result, at});
    Field<Dword>(position, 0) = at;
    return result;
}
Dword __fastcall FakeContains(std::uintptr_t self, void*, Dword group) {
    const Dword result = g_answers.Below(2);
    scene::Log({0x5dfba0u, Rel(self), GroupId(group), result});
    return result;
}
Dword __fastcall FakeIndexOf(std::uintptr_t self, void*, Dword group) {
    const Dword result = g_answers.Below(4);
    scene::Log({0x5dfca0u, Rel(self), GroupId(group), result});
    return result;
}
Dword __fastcall FakeSlot(std::uintptr_t self, void*, Dword index) {
    scene::Log({0x44d600u, Rel(self), index});
    return index & 3;
}
Dword __fastcall FakeRelease(std::uintptr_t self, void*, Dword group) {
    scene::Log({0x451eb0u, Rel(self), Rel(group)});
    return 0;
}
Dword __fastcall FakeRemoveAt(std::uintptr_t self, void*, Dword index) {
    scene::Log({0x4588d0u, Rel(self), index});
    return 0;
}
Dword __fastcall FakeInsertAt(std::uintptr_t self, void*, Dword position, Dword group) {
    scene::Log({0x4591f0u, Rel(self), position, GroupId(group)});
    return 0;
}
Dword __fastcall FakeSetGroup(std::uintptr_t self, void*, Dword slot, Dword group, Dword name) {
    scene::Log({0x451120u, Rel(self), Rel(slot), GroupId(group), Field<Dword>(name, 8)});
    return 0;
}

int Compare(test::Context& ctx, SetOptionFn ours, int cases) {
    test::ScopedJump j1(so::kContains, reinterpret_cast<const void*>(&FakeContains));
    test::ScopedJump j2(so::kIndexOf, reinterpret_cast<const void*>(&FakeIndexOf));
    test::ScopedJump j3(so::kSlot, reinterpret_cast<const void*>(&FakeSlot));
    test::ScopedJump j4(so::kReleaseGroup, reinterpret_cast<const void*>(&FakeRelease));
    test::ScopedJump j5(so::kRemoveAt, reinterpret_cast<const void*>(&FakeRemoveAt));
    test::ScopedJump j6(so::kInsertAt, reinterpret_cast<const void*>(&FakeInsertAt));
    test::ScopedJump j7(so::kSetGroup, reinterpret_cast<const void*>(&FakeSetGroup));
    static std::uint8_t initial[scene::kSceneBytes];
    static std::uint8_t managerAfter[kManagerBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_managerInitial, sizeof(g_managerInitial));
        const Dword find = static_cast<Dword>(Addr(&FakeFind));
        std::memcpy(initial + kVtable + so::kFindSlot, &find, 4);
        const Dword on = fill.Chance(1, 2) ? 0 : 1 + fill.Below(0x100);
        const Dword type = 30 + fill.Below(9);
        const Dword count = fill.Below(4);
        const std::uint64_t answers = fill.Next64();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](SetOptionFn f) {
            std::memcpy(g_manager, g_managerInitial, sizeof(g_manager));
            const Dword vtable = scene::SceneAt(kVtable);
            const Dword data = scene::SceneAt(0x400);
            std::memcpy(g_manager + so::kOptions, &vtable, 4);
            std::memcpy(g_manager + so::kOptionsData, &data, 4);
            std::memcpy(g_manager + so::kOptionsCount, &count, 4);
            g_answers = test::Rng(answers);
            return scene::Run(initial, options, [&] {
                f(reinterpret_cast<CLobbyManager*>(Addr(g_manager)), nullptr, on, type);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CLobbyManager_SetOption);
        std::memcpy(managerAfter, g_manager, sizeof(managerAfter));
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "SetOption", i)) {
            ++failures;
        } else if (std::memcmp(managerAfter, g_manager, sizeof(managerAfter)) != 0) {
            ctx.Fail(__FILE__, __LINE__, "SetOption case %d: the manager differs", i);
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: an existing option is added a second time.
std::uint32_t __fastcall WrongSetOption(std::uintptr_t self, void* edx, Dword on, Dword type) {
    if (on != 0) {
        TypeGroup group(type, Strings::kBuilt);
        CallThis(so::kInsertAt, self + so::kOptions, 0, group.get());
    }
    return CLobbyManager_SetOption(reinterpret_cast<CLobbyManager*>(self), edx, on, type);
}

S3RE_TEST(LobbySetOption_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, &CLobbyManager_SetOption, 3000), 0); }

S3RE_TEST(LobbySetOption_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<SetOptionFn>(&WrongSetOption), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
