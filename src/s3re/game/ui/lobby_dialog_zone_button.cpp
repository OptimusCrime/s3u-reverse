// The lobby dialog's zone buttons (Dirk\LobbyDialogs.cpp; r18-part2).
// Thiscall, ret 4. No direct callers (a handler slot).
//
//   0x004424a0 CLobbyDialog_OnZoneButton (button):
//              - under the menu shared data's CLock (+0xc8 -> GetLock
//                0x4672d0; 0x60da00 / 0x60da20; EAX is ~CLock's);
//              - the state: 1, 2, 4 or 6 when `button` is the element (the
//                virtual base through the vbptr at +4) of the button at
//                +0xfb0, +0x1044, +0x10d8 or +0x116c; otherwise the first
//                dword of the local CLock (what its constructor stored);
//              - an empty text built from "" (0x7a7868) through two
//                temporaries (no allocations), a default CGroup
//                (0x5da750), lobby manager (+0x164)->ChangeState(state,
//                the CGroup constructor's EAX, &text) (0x4520e0), the group
//                destroyed (0x5dac50), the text split, erased and freed
//                (all inlined);
//              - state 4: manager->SetOptionMask(+0x5e9c) (0x457030).
//   0x004427e0 CLobbyDialog_OnLeaveButton (button) (r20-part2; was
//              Lobby_sub_4427e0): the same with state -1 (`button` unused):
//              under the lock, ChangeState(-1, default CGroup, empty text)
//              (the text built the same way; no allocations). EAX is
//              ~CLock's. Stored as a handler by CLobbyDialog's constructor
//              (0x440199).
//
// The text's allocator byte is an uninitialized byte of the original's
// frame ([esp+13h]); the text is freed before the function returns and the
// byte is never read, so ours uses 0 (docs/reimplementation_notes.md,
// allocator bytes (b)); the tests record the text without it.

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace zb {
constexpr std::uint32_t kStates[] = {1, 2, 4, 6};
constexpr std::uint32_t kStateGameList = 4;
constexpr std::uint32_t kStateLeave = 0xffffffffu;  // OnLeaveButton's -1
constexpr std::uint32_t kMemmove = 0x0061e860;
}  // namespace zb

std::uintptr_t Address(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

void ReleaseInline(msvc6::String* s) {
    if (s->ptr != nullptr) {
        auto* count = reinterpret_cast<std::uint8_t*>(s->ptr - 1);
        if (*count == 0 || *count == 0xff) {
            msvc6::GameOperatorDelete(count);
        } else {
            --*count;
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

// 0x442584..0x44272f (0x442815..0x442a0a in OnLeaveButton): an empty text
// (from "" through two temporaries, no allocations), a default CGroup,
// manager->ChangeState(state, group, &text), the group destroyed, the text
// split, erased and released inline.
void ChangeStateWithEmptyText(CLobbyDialog* self, std::uint32_t state) {
    msvc6::String text;
    text.allocator = 0;  // an uninitialized frame byte in the original (see the header)
    msvc6::String_Tidy(&text, nullptr, 0);
    msvc6::ObjectBytes<game::lobby::Group> group;
    const game::lobby::Group* const made = group->ConstructDefault();
    self->shared->lobby_manager->ChangeState(state, made, &text);
    group->Destroy();
    // 0x4426a1..0x4426eb: the inlined split of a shared buffer.
    const std::uint32_t npos = g_stringNpos.get();
    if (text.ptr != nullptr) {
        const auto count = static_cast<std::uint8_t>(text.ptr[-1]);
        if (count != 0 && count != 0xff) {
            char* const shared = text.ptr;
            msvc6::String_Tidy(&text, nullptr, 1);
            msvc6::String_AssignChars(&text, nullptr, shared, static_cast<std::uint32_t>(std::strlen(shared)));
        }
    }
    // 0x4426ef..0x44272f: the inlined erase(0, npos), then the release.
    const std::uint32_t n = text.len < npos ? text.len : npos;
    if (n != 0) {
        S3RE_CALL(zb::kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + n, text.len - n);
        const std::uint32_t rest = text.len - n;
        if (msvc6::String_Grow(&text, nullptr, rest, 0)) {
            text.len = rest;
            text.ptr[rest] = 0;
        }
    }
    ReleaseInline(&text);
}

}  // namespace

// Purpose: Switches the lobby to the zone of the pressed button (probably
// the lobby rooms, groups, game list and game setup tabs).
void __fastcall CLobbyDialog_OnZoneButton(CLobbyDialog* self, void*, s3re::game::ui::CScreenElement* button) {
    WithSharedLock(self->shared, [&](const framework::CLock& lock) {
        std::uint32_t state = Address(lock.section);  // the original's leftover register value
        for (std::size_t k = 0; k < 4; ++k) {
            if (button == self->zone_buttons[k].Element()) {
                state = zb::kStates[k];
                break;
            }
        }
        ChangeStateWithEmptyText(self, state);
        if (state == zb::kStateGameList) {
            self->shared->lobby_manager->SetOptionMask(self->option_mask);
        }
    });
}

using ZoneButtonFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx, std::uint32_t button);

// Purpose: Leaves the current lobby zone (probably the dialog's back or
// leave button): the lobby manager changes to state -1.
void __fastcall CLobbyDialog_OnLeaveButton(CLobbyDialog* self, void*, std::uint32_t /*button*/) {
    WithSharedLock(self->shared, [&] { ChangeStateWithEmptyText(self, zb::kStateLeave); });
}

S3RE_HOOK(0x004427e0, CLobbyDialog_OnLeaveButton, decltype(&CLobbyDialog_OnLeaveButton), Original_LobbyDialog_OnLeaveButton,
          CLobbyDialog_OnLeaveButton);

S3RE_HOOK(0x004424a0, CLobbyDialog_OnZoneButton, decltype(&CLobbyDialog_OnZoneButton), Original_LobbyDialog_OnZoneButton,
          CLobbyDialog_OnZoneButton);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

namespace zb {
constexpr std::int32_t kSharedData = 0xc8;      // CMenuSharedData*
constexpr std::int32_t kOptionMask = 0x5e9c;    // the option mask for state 4
// The zone buttons and the state each one selects.
constexpr std::int32_t kButtons[] = {0xfb0, 0x1044, 0x10d8, 0x116c};
constexpr std::int32_t kButtonVbPtr = 0x4;
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);        // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);  // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);    // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kGroupConstruct = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);  // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);    // LobbyClient::CGroup::~CGroup
S3RE_CODE_CONSTANT std::uint32_t kChangeState = S3RE_CODE(0x004520e0, CLobbyManager_ChangeState);     // CLobbyManager::ChangeState
S3RE_CODE_CONSTANT std::uint32_t kSetOptionMask = S3RE_CODE(0x00457030, CLobbyManager_SetOptionMask);   // CLobbyManager::SetOptionMask
}  // namespace zb

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog and shared-data fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

constexpr std::size_t kShared = 0x2000;  // the menu shared data (in the kit's buffer)
constexpr std::int32_t kVbTables = 0x5ea0;  // in the dialog block: four vbtables

// The dialog lies outside the kit's buffer (fields up to +0x5e9c); the code
// only reads it.
alignas(16) std::uint8_t g_dialog[kVbTables + 0x40];

std::uintptr_t PrepareDialog(std::uintptr_t base, std::uint32_t mask) {
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    std::memset(g_dialog, 0x5a, sizeof(g_dialog));
    Field<std::uint32_t>(self, zb::kSharedData) = static_cast<std::uint32_t>(base + kShared);
    Field<std::uint32_t>(self, zb::kOptionMask) = mask;
    for (std::int32_t k = 0; k < 4; ++k) {
        const std::uintptr_t vbtable = self + kVbTables + 8 * k;
        Field<std::uint32_t>(self, zb::kButtons[k] + zb::kButtonVbPtr) = static_cast<std::uint32_t>(vbtable);
        Field<std::int32_t>(vbtable, 4) = 0x10 + 8 * k;
    }
    return self;
}

// The lock's constructor: recorded; stores a value in the lock's first
// dword (the original reads it back as the state for an unknown button).
std::uint32_t __fastcall FakeLockConstruct(std::uintptr_t self, void*, std::uint32_t lock) {
    const std::uint32_t h = kit::Record(zb::kLockConstruct, 0, &lock, 1, false);
    *reinterpret_cast<std::uint32_t*>(self) = h % 3 == 0 ? zb::kStateGameList : h;
    return h;
}

// ChangeState: (state, group, text's pointer and length; not its
// allocator byte).
std::uint32_t __fastcall FakeChangeState(std::uintptr_t self, void*, std::uint32_t state, std::uint32_t group,
                                         const msvc6::String* text) {
    const auto* s = text;
    const std::uint32_t args[5] = {state, group, reinterpret_cast<std::uint32_t>(s->ptr), s->len, s->res};
    return kit::Record(zb::kChangeState, static_cast<std::uint32_t>(self), args, 5, false);
}

void ZoneSetup(test::Rng&, std::uint8_t*) {}

int CompareZoneButton(test::Context& ctx, ZoneButtonFn original, ZoneButtonFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<zb::kGetLock, 0>()
        .This<zb::kLockDestroy, 0>()
        .This<zb::kGroupConstruct, 0>()
        .This<zb::kGroupDestroy, 0>()
        .This<zb::kSetOptionMask, 1>();
    test::PatchJump(zb::kLockConstruct, reinterpret_cast<const void*>(&FakeLockConstruct));
    test::PatchJump(zb::kChangeState, reinterpret_cast<const void*>(&FakeChangeState));
    auto run = [](ZoneButtonFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uintptr_t self = PrepareDialog(base, r.Next32());
            std::uint32_t button = r.Next32();
            const std::uint32_t pick = r.Below(6);
            if (pick < 4) {
                const std::uintptr_t vbptr = self + zb::kButtons[pick] + zb::kButtonVbPtr;
                button = static_cast<std::uint32_t>(vbptr + 0x10 + 8 * pick);
            }
            return fn(reinterpret_cast<CLobbyDialog*>(self), nullptr, button);
        };
    };
    const bool ok = kit::Compare(ctx, "ZoneButton", cases, ZoneSetup, run(original),
                                 run(ours));
    test::UnpatchJump(zb::kChangeState);
    test::UnpatchJump(zb::kLockConstruct);
    return ok ? 0 : 1;
}

// Wrong: the buttons' states in the wrong order for the last two.
std::uint32_t __fastcall WrongZoneButton(CLobbyDialog* self, void* edx, std::uint32_t button) {
    ui::CScreenElement* const fourth = self->zone_buttons[3].Element();
    ui::CScreenElement* const third = self->zone_buttons[2].Element();
    ui::CScreenElement* const pressed = reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(button));
    CLobbyDialog_OnZoneButton(self, edx, pressed == third ? fourth : pressed == fourth ? third : pressed);
    return 0;
}

}  // namespace

S3RE_TEST(LobbyZoneButton_MatchOriginal) {
    CompareZoneButton(ctx, test::AnyFunction(Original_LobbyDialog_OnZoneButton), test::AnyFunction(&CLobbyDialog_OnZoneButton), 3000);
}

S3RE_TEST(LobbyZoneButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareZoneButton(probe, test::AnyFunction(Original_LobbyDialog_OnZoneButton), test::AnyFunction(&WrongZoneButton), 300) > 0);
}

S3RE_TEST(LobbyLeaveButton_MatchOriginal) {
    CompareZoneButton(ctx, test::AnyFunction(Original_LobbyDialog_OnLeaveButton), test::AnyFunction(&CLobbyDialog_OnLeaveButton), 1000);
}

// Wrong: state 1 instead of -1 (ChangeState records the state).
std::uint32_t __fastcall WrongLeaveButton(CLobbyDialog* self, void* edx, std::uint32_t) {
    CLobbyDialog_OnZoneButton(self, edx, self->zone_buttons[0].Element());
    return 0;
}

S3RE_TEST(LobbyLeaveButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareZoneButton(probe, test::AnyFunction(Original_LobbyDialog_OnLeaveButton), test::AnyFunction(&WrongLeaveButton), 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
