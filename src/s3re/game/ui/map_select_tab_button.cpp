// CMapSelectDialog::OnTabButton (0x00482fb0; Dirk\netdialogs.cpp; a start
// Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall (sender)
// ret 4: the functor of the map select dialog's map type tabs.
//
// Guarded by the byte +0x263c (set: EAX's low byte = it, nothing else;
// otherwise set for the call and cleared at the end, not on unwinding:
// there is no EH frame). The sender is compared with the tab buttons'
// elements (null checks on the controls' addresses, vbptrs at +4):
// +0x15c "Single" (type 1), +0x1f0 "Multi" (2), +0x284 "User" (3), +0xc8
// none (0, the directory ""), +0x318 "Save\Multi" (4). The directory
// string +0x261c = that global (g_mapDir*; assign_substr 0x401d60(x, 0,
// npos), inlined but for "Single": the same steps), or assign_cstr_or_empty
// 0x413d70 ("") for type 0; the type +0x2618. Another sender changes
// neither. Then UpdateMapTypeTabs 0x482d00, FillMapList 0x4821a0,
// OpenSelectedMap 0x483760 (EAX = its).

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignTextOrEmpty(String* self, void*, const char* s);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/map_select_fill_list.cpp
std::uint32_t __fastcall CMapSelectDialog_FillMapList(std::uintptr_t self, void*);
// ui/map_select_open.cpp
std::uint32_t __fastcall CMapSelectDialog_OpenSelectedMap(std::uintptr_t self, void*);
// ui/map_select_type_tabs.cpp
std::uint32_t __fastcall CMapSelectDialog_UpdateMapTypeTabs(std::uintptr_t self, void*);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kAssignCstrOrEmpty = 0x00413d70;  // string::assign_cstr_or_empty
constexpr std::uintptr_t kUpdateTabs = 0x00482d00;         // CMapSelectDialog::UpdateMapTypeTabs
constexpr std::uintptr_t kFillMapList = 0x004821a0;        // CMapSelectDialog::FillMapList
constexpr std::uintptr_t kOpenSelected = 0x00483760;       // CMapSelectDialog::OpenSelectedMap

constexpr std::size_t kMapType = 0x2618;
constexpr std::size_t kDirectory = 0x261c;  // std::string
constexpr std::size_t kInHandler = 0x263c;
constexpr std::size_t kTabSingle = 0x15c;
constexpr std::size_t kTabMulti = 0x1f0;
constexpr std::size_t kTabUser = 0x284;
constexpr std::size_t kTabNone = 0xc8;
constexpr std::size_t kTabSavedMulti = 0x318;
constexpr std::uint32_t kTypeNone = 0;
constexpr std::uint32_t kTypeSingle = 1;
constexpr std::uint32_t kTypeMulti = 2;
constexpr std::uint32_t kTypeUser = 3;
constexpr std::uint32_t kTypeSavedMulti = 4;

String* Directory(std::uintptr_t self) { return reinterpret_cast<String*>(self + kDirectory); }

void SetDirectory(std::uintptr_t self, const String& name, std::uint32_t type) {
    msvc6::String_AssignSubstr(Directory(self), nullptr, &name, 0, g_stringNpos.get());
    *reinterpret_cast<std::uint32_t*>(self + kMapType) = type;
}

bool Is(std::uintptr_t self, std::uint32_t sender, std::size_t tab) {
    return sender == static_cast<std::uint32_t>(ElementOf(self, tab));
}

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_OnTabButton(std::uintptr_t self, void* edx, std::uint32_t sender);
using OnTabButtonFn = decltype(&CMapSelectDialog_OnTabButton);

S3RE_HOOK(0x00482fb0, CMapSelectDialog_OnTabButton, OnTabButtonFn, Original_CMapSelectDialog_OnTabButton,
          CMapSelectDialog_OnTabButton);

// Purpose: A map type tab of the map select dialog (single player, multi
// player, user maps, saved multi player games): switches the directory the
// map list shows, refills the list and opens the selected map.
std::uint32_t __fastcall CMapSelectDialog_OnTabButton(std::uintptr_t self, void*, std::uint32_t sender) {
    if (Byte(self, kInHandler) != 0) {
        return Byte(self, kInHandler);
    }
    *reinterpret_cast<std::uint8_t*>(self + kInHandler) = 1;
    if (Is(self, sender, kTabSingle)) {
        SetDirectory(self, g_mapDirSingle.get(), kTypeSingle);
    } else if (Is(self, sender, kTabMulti)) {
        SetDirectory(self, g_mapDirMulti.get(), kTypeMulti);
    } else if (Is(self, sender, kTabUser)) {
        SetDirectory(self, g_mapDirUser.get(), kTypeUser);
    } else if (Is(self, sender, kTabNone)) {
        CallThis(S3RE_CALL(kAssignCstrOrEmpty, msvc6::String_AssignTextOrEmpty), Directory(self),
                 texts::kEmpty.c_str());
        *reinterpret_cast<std::uint32_t*>(self + kMapType) = kTypeNone;
    } else if (Is(self, sender, kTabSavedMulti)) {
        SetDirectory(self, g_mapDirSavedMulti.get(), kTypeSavedMulti);
    }
    CallThis(S3RE_CALL(kUpdateTabs, CMapSelectDialog_UpdateMapTypeTabs), self);
    CallThis(S3RE_CALL(kFillMapList, CMapSelectDialog_FillMapList), self);
    const std::uint32_t result = CallThis(S3RE_CALL(kOpenSelected, CMapSelectDialog_OpenSelectedMap), self);
    *reinterpret_cast<std::uint8_t*>(self + kInHandler) = 0;
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene (the guard byte set now and then), its directory string random
// (empty, a scene string or sharing a global's buffer), the five tabs'
// vbptrs leading to scene elements (the sender one of them or random).
// Recording stubs for the three callees (any may throw). The real
// directory globals are used: their buffers' reference counts are set
// before each run (random, near the frozen limit now and then) and
// compared after it. Compared: EAX (low byte only with the guard set: the
// original leaves the rest of EAX), the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kVbTables = 0x3800;
constexpr std::size_t kElements = 0x3900;
constexpr std::size_t kDirBuffer = 0x3c00;
constexpr std::size_t kTabs[] = {kTabSingle, kTabMulti, kTabUser, kTabNone, kTabSavedMulti};

char* CountOf(const String& s) { return s.ptr != nullptr ? s.ptr - 1 : nullptr; }

const String* const kGlobals[] = {&g_mapDirSingle.get(), &g_mapDirMulti.get(), &g_mapDirUser.get(),
                                  &g_mapDirSavedMulti.get()};

void Compare(test::Context& ctx, OnTabButtonFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kUpdateTabs, 0>().This<kFillMapList, 0>().This<kOpenSelected, 0>();
    char saved[4] = {};
    for (int k = 0; k < 4; ++k) {
        if (char* c = CountOf(*kGlobals[k])) {
            saved[k] = *c;
        }
    }
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        s[kThis + kInHandler] = fill.Chance(1, 8) ? static_cast<std::uint8_t>(1 + fill.Below(255)) : 0;
        char counts[4];
        for (int k = 0; k < 4; ++k) {
            counts[k] = static_cast<char>(fill.Chance(1, 4) ? 0xfc + fill.Below(4) : fill.Below(4));
        }
        const std::uint32_t pick = fill.Below(4);
        if (pick == 0) {
            std::memset(s + kThis + kDirectory, 0, sizeof(String));
        } else if (pick == 1) {
            const String& g = *kGlobals[fill.Below(4)];
            String shared{};
            shared.allocator = static_cast<std::uint8_t>(fill.Next32());
            shared.ptr = g.ptr;
            shared.len = g.len;
            shared.res = g.res;
            std::memcpy(s + kThis + kDirectory, &shared, sizeof(String));
        } else {
            scene::PutRandomString(fill, kThis + kDirectory, kDirBuffer);
        }
        std::uint32_t elements[5];
        for (int k = 0; k < 5; ++k) {
            const std::size_t table = kVbTables + 8 * k;
            const std::size_t vbptr = kThis + kTabs[k] + 4;
            scene::Put32(vbptr, scene::SceneAt(table));
            scene::Put32(table + 4, static_cast<std::uint32_t>(kElements + 0x40 * k - vbptr));
            elements[k] = scene::SceneAt(kElements + 0x40 * k);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Chance(1, 8) ? fill.Next32() : elements[fill.Below(5)];
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? 0 : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(3)) : -1;
        char after[2][4] = {};
        auto run = [&](OnTabButtonFn fn, int which) {
            return dt::RunCase(initial, options, throwAt, [&] {
                for (int k = 0; k < 4; ++k) {
                    if (char* c = CountOf(*kGlobals[k])) {
                        *c = counts[k];
                    }
                }
                std::uint32_t eax = 0;
                __try {
                    eax = fn(self, nullptr, sender);
                } __finally {
                    for (int k = 0; k < 4; ++k) {
                        if (char* c = CountOf(*kGlobals[k])) {
                            after[which][k] = *c;
                        }
                    }
                }
                return eax;
            });
        };
        const scene::Result r1 = run(Original_CMapSelectDialog_OnTabButton, 0);
        const scene::Result r2 = run(ours, 1);
        const std::uint32_t mask = initial[kThis + kInHandler] != 0 ? 0xffu : 0xffffffffu;
        bool same = scene::Same(ctx, r1, r2, mask, "OnTabButton", i);
        if (same && std::memcmp(after[0], after[1], sizeof(after[0])) != 0) {
            ctx.Fail(__FILE__, __LINE__, "OnTabButton case %d: the directory globals' reference counts differ", i);
            same = false;
        }
        if (!same) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    for (int k = 0; k < 4; ++k) {
        if (char* c = CountOf(*kGlobals[k])) {
            *c = saved[k];
        }
    }
}

// Wrong: the user maps tab sets the multi player type.
std::uint32_t __fastcall WrongOnTabButton(std::uintptr_t self, void* edx, std::uint32_t sender) {
    if (Byte(self, kInHandler) == 0 && Is(self, sender, kTabUser) && !Is(self, sender, kTabSingle) &&
        !Is(self, sender, kTabMulti)) {
        sender = static_cast<std::uint32_t>(ElementOf(self, kTabMulti));
    }
    return CMapSelectDialog_OnTabButton(self, edx, sender);
}

}  // namespace

S3RE_TEST(MapSelectTabButton_MatchOriginal) {
    Compare(ctx, &CMapSelectDialog_OnTabButton, 4000);
}

S3RE_TEST(MapSelectTabButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnTabButton, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
