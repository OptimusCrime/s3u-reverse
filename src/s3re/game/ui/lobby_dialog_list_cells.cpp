// CLobbyDialog::OnRoomListCell (0x00442a30) and OnGroupListCell
// (0x00445d30), Dirk\LobbyDialogs.cpp; starts Ghidra missed (wip/b1-part3:
// re/extra_functions.tsv). thiscall (a, index) ret 8: the functors of the
// lobby's room list and group (game) list; identical code apart from the
// group vector (+0x5d8c rooms, +0x5de0 groups) and JoinStateGroup's first
// argument (1, 2).
//
// index -1: nothing (EAX: the SEH chain head the prologue loaded; the
// functor's callers ignore it). Otherwise, under the shared data's (+0xc8)
// lock (CMenuSharedData::GetLock 0x4672d0, Win32::CLock 0x60da00 built in
// the argument slot of `a`):
// - a string s = string(string(""), 0, -1) built inline: s, the temporary
//   holding the text and its copy start by _Tidy(false) 0x402170 (their
//   allocator bytes: the lock's first byte, i.e. the low byte of the
//   critical section's address); the text 0x7a7868 assigned
//   (assign_cstr_n 0x4021c0, strlen), the copy assign_substr(text, 0, -1)
//   0x401d60, s assign_substr(copy, 0, npos); both temporaries _Tidy(true);
// - the index checked as the Watcom library does it inline (out of range:
//   NoOp 0x59f200 and 0 or length - 1; an empty vector: NoOp twice, a
//   vector without capacity grows to one entry (bare_resize 0x44d4e0; when
//   that fails the index is 0 and nothing else happens), the length clamped
//   to 1, virtual slot 4 (0), length 1, index 0);
// - the manager's (shared +0x164) JoinStateGroup 0x452160 (kind, &group[i]
//   (entries of 0x11c bytes), &s);
// - s destroyed inline (erase(0, npos) with _Split inlined, _Tidy(true));
//   ~CLock 0x60da20; EAX = its.
// Unwinding (funcinfos 0x670bf0 / 0x671370): the lock (state 0), s
// (_Tidy_free 0x401d20 while being built, ~string 0x401b60 once built,
// _Tidy_free while destroyed), the temporaries (_Tidy_free).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
std::uint32_t __fastcall CLobbyManager_JoinStateGroup(std::uintptr_t self, void*, std::uint32_t, std::uintptr_t group,
                                                      std::uint32_t flag);
}  // namespace s3re::game::ui

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kGetLock = 0x004672d0;        // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;  // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;    // Win32::CLock::~CLock
constexpr std::uintptr_t kVectorError = 0x0059f200;    // NoOp (the library's error hook)
constexpr std::uintptr_t kGroupsResize = 0x0044d4e0;   // WCValVector<CGroup>::bare_resize
S3RE_CODE_CONSTANT std::uintptr_t kJoinStateGroup = S3RE_CODE(0x00452160, CLobbyManager_JoinStateGroup); // CLobbyManager::JoinStateGroup
constexpr std::uintptr_t kStringDestroy = 0x00401b60;  // ~string
constexpr std::uintptr_t kStringTidyFree = 0x00401d20; // string::_Tidy_free

constexpr std::size_t kSharedData = 0xc8;
constexpr std::size_t kSharedManager = 0x164;
constexpr std::size_t kRooms = 0x5d8c;   // WCValVector<LobbyClient::CGroup>
constexpr std::size_t kGroups = 0x5de0;  // WCValVector<LobbyClient::CGroup>
constexpr std::uint32_t kGroupBytes = 0x11c;  // sizeof(LobbyClient::CGroup)
constexpr std::uint32_t kKindRoom = 1;   // JoinStateGroup's first argument
constexpr std::uint32_t kKindGroup = 2;
constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the literal -1 of the inlined copy
constexpr int kLengthChangedSlot = 1;             // vtable slot 4: "length changed" (0)

#pragma pack(push, 1)
struct GroupVector {
    std::uint32_t vtable;
    std::uint32_t unknown04;
    std::uint32_t data;
    std::uint32_t capacity;
    std::uint32_t filled;
    std::uint32_t length;
};
#pragma pack(pop)

void TidyFree(String* s) { CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s); }

void StartEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

// s = string(string(""), 0, -1) as inlined (0x442a70..0x442b25), with the
// original's states: the text's temporary is freed from its copy's start
// on, the copy from s's assignment on (both temporaries' _Tidy(true) run in
// that last state).
void BuildEmpty(String* s, std::uint8_t allocator) {
    StartEmpty(s, allocator);
    __try {
        const char* text = texts::kEmpty.c_str();
        String held;
        StartEmpty(&held, allocator);
        msvc6::String_AssignChars(&held, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
        __try {
            String copy;
            StartEmpty(&copy, allocator);
            msvc6::String_AssignSubstr(&copy, nullptr, &held, 0, kAllChars);
            __try {
                msvc6::String_AssignSubstr(s, nullptr, &copy, 0, g_stringNpos.get());
                msvc6::String_Tidy(&copy, nullptr, 1);
                msvc6::String_Tidy(&held, nullptr, 1);
            } __finally {
                if (AbnormalTermination()) {
                    TidyFree(&copy);
                }
            }
        } __finally {
            if (AbnormalTermination()) {
                TidyFree(&held);
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(s);
        }
    }
}

// The inlined index check (0x442b2a); the entry's index.
std::uint32_t CheckedIndex(GroupVector* v, std::uint32_t index) {
    const std::int32_t i = static_cast<std::int32_t>(index);
    const std::int32_t last = static_cast<std::int32_t>(v->length) - 1;
    if (i >= 0 && i <= last) {
        return index;
    }
    if (v->length != 0) {
        CallThis(S3RE_CALL(kVectorError, NoOp), v);
        return i < 0 ? 0 : static_cast<std::uint32_t>(last);
    }
    CallThis(S3RE_CALL(kVectorError, NoOp), v);
    CallThis(S3RE_CALL(kVectorError, NoOp), v);
    if (v->capacity == 0) {
        if (CallThis(S3RE_CALL(kGroupsResize, watcom::LobbyGroupVector_BareResize), v, 1u) == 0) {
            return 0;
        }
        if (v->length > 1) {
            v->length = 1;
        }
    }
    CallVirtual(reinterpret_cast<std::uintptr_t>(v), kLengthChangedSlot, 0u);
    v->length = 1;
    return 0;
}

// The inlined destructor of s (0x442bcc): erase(0, npos), _Tidy(true);
// _Tidy_free when it throws.
void DestroyInline(String* s) {
    __try {
        msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(s, nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(s);
        }
    }
}

void JoinUnderLock(std::uintptr_t self, std::size_t vectorAt, std::uint32_t kind, std::uint32_t index,
                   std::uint8_t allocator) {
    String s;
    BuildEmpty(&s, allocator);
    __try {
        auto* groups = reinterpret_cast<GroupVector*>(self + vectorAt);
        const std::uint32_t at = CheckedIndex(groups, index);
        const std::uintptr_t shared = Field(self, kSharedData);
        CallThis(S3RE_CALL(kJoinStateGroup, game::ui::CLobbyManager_JoinStateGroup), Field(shared, kSharedManager),
                 kind, groups->data + at * kGroupBytes, &s);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &s);
        }
    }
    DestroyInline(&s);
}

std::uint32_t OnListCell(std::uintptr_t self, std::size_t vectorAt, std::uint32_t kind, std::uint32_t index) {
    if (index == kNone) {
        return kNone;  // the original's EAX is its SEH chain head here (ignored by the callers)
    }
    std::uint32_t lock = 0;  // a Win32::CLock: the critical section's address
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kSharedData)));
    __try {
        JoinUnderLock(self, vectorAt, kind, index, static_cast<std::uint8_t>(lock));
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
        }
    }
    return CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnRoomListCell(std::uintptr_t self, void* edx, std::uint32_t a,
                                                     std::uint32_t index);
std::uint32_t __fastcall CLobbyDialog_OnGroupListCell(std::uintptr_t self, void* edx, std::uint32_t a,
                                                      std::uint32_t index);
using OnListCellFn = decltype(&CLobbyDialog_OnRoomListCell);

S3RE_HOOK(0x00442a30, CLobbyDialog_OnRoomListCell, OnListCellFn, Original_CLobbyDialog_OnRoomListCell,
          CLobbyDialog_OnRoomListCell);
S3RE_HOOK(0x00445d30, CLobbyDialog_OnGroupListCell, OnListCellFn, Original_CLobbyDialog_OnGroupListCell,
          CLobbyDialog_OnGroupListCell);

// Purpose: A click on a room in the lobby's room list: joins that chat room.
std::uint32_t __fastcall CLobbyDialog_OnRoomListCell(std::uintptr_t self, void*, std::uint32_t, std::uint32_t index) {
    return OnListCell(self, kRooms, kKindRoom, index);
}

// Purpose: A click on a game in the lobby's game list: joins that game's
// group.
std::uint32_t __fastcall CLobbyDialog_OnGroupListCell(std::uintptr_t self, void*, std::uint32_t, std::uint32_t index) {
    return OnListCell(self, kGroups, kKindGroup, index);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in a buffer
// of its own (compared too), the shared data in the scene, the vectors'
// blocks in the scene (0..4 entries, sometimes no capacity), their vtable
// the scene's fake one (slot 4 recorded). Recording stubs: GetLock (a
// varying address), CLock, ~CLock, JoinStateGroup (s by contents), the
// group vector's bare_resize (fails now and then) and NoOp; any stub call
// may throw a game exception. The string code runs on the fake heap.
// Compared: EAX (not for index -1), the dialog, the scene, the heap and the
// calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kDialogBytes = 0x5e00;
constexpr std::size_t kShared = 0x100;
constexpr std::size_t kEntries = 0x400;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

int Compare(test::Context& ctx, OnListCellFn ours, OnListCellFn original, std::size_t vectorAt, int cases) {
    dt::Stubs stubs;
    stubs.This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>();
    stubs.This<kJoinStateGroup, 3>().This<kGroupsResize, 1>().This<kVectorError, 0>();
    dt::Ctl().stringArgs[kJoinStateGroup] = 4;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int, std::uint32_t* eax) {
        if (id == kLockConstruct) {
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(self)) = args[0];
            *eax = self;
        } else if (id == kGroupsResize) {
            *eax = scene::Current().rng.Chance(1, 3) ? 0 : 1;
        }
        return true;
    };
    scene::ThisSlot(4, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, std::uint32_t value) {
            std::memcpy(g_dialogInitial + offset, &value, 4);
        };
        put(kSharedData, scene::SceneAt(kShared));
        const std::uint32_t count = fill.Chance(1, 5) ? 0 : 1 + fill.Below(4);
        put(vectorAt, scene::ThisVtableAddress());
        put(vectorAt + 8, scene::SceneAt(kEntries));
        put(vectorAt + 0xc, fill.Chance(1, 2) ? 0 : count + fill.Below(2));
        put(vectorAt + 0x10, count);
        put(vectorAt + 0x14, count);
        const std::uint32_t index = fill.Chance(1, 8) ? kNone : fill.Chance(1, 6) ? fill.Next32() : fill.Below(count + 2);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const int throwAt = fill.Chance(1, 5) ? static_cast<int>(fill.Below(6)) : -1;
        const auto run = [&](OnListCellFn f, std::vector<std::uint8_t>* dialog) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            scene::Result r = dt::RunCase(
                initial, options, throwAt, [&] { return f(reinterpret_cast<std::uintptr_t>(g_dialog), nullptr, 3, index); });
            dialog->assign(g_dialog, g_dialog + kDialogBytes);
            return r;
        };
        std::vector<std::uint8_t> da;
        std::vector<std::uint8_t> db;
        const scene::Result a = run(original, &da);
        const scene::Result b = run(ours, &db);
        bool same = scene::Same(ctx, a, b, index == kNone ? 0u : 0xffffffffu, "OnListCell", i);
        same &= S3RE_EXPECT_MEM_EQ(da.data(), db.data(), kDialogBytes);
        if (!same) {
            dt::ReportLogDifference(ctx, a, b);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    return failures;
}

// Wrong: the room list joins as a game group (kind 2).
std::uint32_t __fastcall WrongOnRoomListCell(std::uintptr_t self, void*, std::uint32_t, std::uint32_t index) {
    return OnListCell(self, kRooms, kKindGroup, index);
}

}  // namespace

S3RE_TEST(LobbyListCells_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnRoomListCell, Original_CLobbyDialog_OnRoomListCell, kRooms, 2000), 0);
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnGroupListCell, Original_CLobbyDialog_OnGroupListCell, kGroups, 2000),
                   0);
}

S3RE_TEST(LobbyListCells_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongOnRoomListCell, Original_CLobbyDialog_OnRoomListCell, kRooms, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
