// The lobby dialog's game option check boxes (Dirk\LobbyDialogs.cpp;
// r18-part2). Thiscall, ret 4. No direct callers (a handler slot).
//
//   0x00444b40 CLobbyDialog_OnOptionBox (element):
//              - checked = CButton::IsChecked (0x41a9a0) of
//                __RTDynamicCast(element, 0, 0x6976a0, 0x697e48, 0)
//                (0x61f9f0; the result is used unchecked);
//              - the element of check box k (+0x4d28 + 0x80 k, k = 0..8;
//                virtual base through the vbptr at +4): Lobby_SetFlagBits
//                (0x444b00)(&mask +0x5e9c, 1 << k, checked);
//              - the "none" button (+0x51a8): mask = 0, the nine boxes
//                unchecked (CButton::SetCheck 0x41aa20 (0)); the "all"
//                button (+0x5228): mask = 0x1ff, the nine boxes checked;
//              - then (any element) under the menu shared data's CLock
//                (+0xc8): lobby manager (+0x164)->SetOptionMask(mask)
//                (0x457030), the game config (g_config) 0x413b70(mask).
//                EAX: ~CLock's.

#include "game/framework/framework_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
std::uint32_t __stdcall Lobby_SetFlagBits(std::uint32_t* flags, std::uint32_t bits, std::uint32_t set);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace ob {
constexpr std::int32_t kBoxCount = 9;
constexpr std::uint32_t kAllOptions = 0x1ff;
constexpr std::uint32_t kDynamicCast = 0x0061f9f0;    // __RTDynamicCast (cdecl)
const std::uint32_t kSourceType = type_descriptor::kCScreenElement;  // the element's type
const std::uint32_t kButtonType = type_descriptor::kCButton;
constexpr std::uint32_t kSetFlagBits = 0x00444b00;    // Lobby_SetFlagBits (stdcall)
}  // namespace ob

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

void CheckAll(CLobbyDialog* self, std::uint32_t check) {
    for (auto& box : self->filter_buttons) {
        reinterpret_cast<CButton*>(&box)->SetChecked(check);
    }
}

}  // namespace

// Purpose: Reacts to the lobby dialog's game option check boxes (and the
// "none"/"all" buttons): updates the option mask and passes it to the
// lobby manager and the game configuration.
void __fastcall CLobbyDialog_OnOptionBox(CLobbyDialog* self, void*, std::uint32_t element) {
    auto* const button = static_cast<CButton*>(S3RE_CALL(ob::kDynamicCast, msvc6::Rtti_DynamicCast)(
        reinterpret_cast<void*>(element), 0, reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(ob::kSourceType),
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(ob::kButtonType), 0));
    const auto checked = button->IsChecked();
    bool done = false;
    for (std::int32_t k = 0; k < ob::kBoxCount && !done; ++k) {
        if (element == Address(self->filter_buttons[k].Element())) {
            S3RE_CALL(ob::kSetFlagBits, Lobby_SetFlagBits)(&self->option_mask, 1u << k, checked);
            done = true;
        }
    }
    if (!done) {
        if (element == Address(self->none_button.Element())) {
            self->option_mask = 0;
            CheckAll(self, 0);
        } else if (element == Address(self->all_button.Element())) {
            self->option_mask = ob::kAllOptions;
            CheckAll(self, 1);
        }
    }
    WithSharedLock(self->shared, [&] {
        self->shared->lobby_manager->SetOptionMask(self->option_mask);
        g_config.get().SetLobbyValue68(self->option_mask);
    });
}

using OptionBoxFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx, std::uint32_t element);

S3RE_HOOK(0x00444b40, CLobbyDialog_OnOptionBox, decltype(&CLobbyDialog_OnOptionBox), Original_LobbyDialog_OnOptionBox,
          CLobbyDialog_OnOptionBox);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

namespace ob {
constexpr std::int32_t kSharedData = 0xc8;      // CMenuSharedData*
constexpr std::int32_t kFirstBox = 0x4d28;      // nine CButtons, 0x80 bytes apart
constexpr std::int32_t kBoxStride = 0x80;
constexpr std::int32_t kNoneButton = 0x51a8;
constexpr std::int32_t kAllButton = 0x5228;
constexpr std::int32_t kMask = 0x5e9c;
constexpr std::int32_t kVbPtr = 4;
S3RE_CODE_CONSTANT std::uint32_t kIsChecked = S3RE_CODE(0x0041a9a0, CButton_IsChecked);      // CButton::IsChecked
S3RE_CODE_CONSTANT std::uint32_t kSetCheck = S3RE_CODE(0x0041aa20, CButton_SetChecked);       // CButton::SetCheck
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);        // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);  // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);    // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kSetOptionMask = S3RE_CODE(0x00457030, CLobbyManager_SetOptionMask);  // CLobbyManager::SetOptionMask
S3RE_CODE_CONSTANT std::uint32_t kConfigSetOptions = S3RE_CODE(0x00413b70, GameConfig_SetLobbyValue68);  // the game config's lobby options
}  // namespace ob

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

constexpr std::size_t kShared = 0x2000;  // the menu shared data (in the kit's buffer)
constexpr std::int32_t kVbTables = 0x5ec0;
constexpr std::int32_t kParts = ob::kBoxCount + 2;

// The dialog lies outside the kit's buffer (fields up to +0x5e9c). The
// mask is the only field written; it is folded into the result.
alignas(16) std::uint8_t g_dialog[kVbTables + 8 * kParts + 0x10];

std::int32_t PartOffset(std::int32_t k) {
    return k < ob::kBoxCount ? ob::kFirstBox + ob::kBoxStride * k : k == ob::kBoxCount ? ob::kNoneButton : ob::kAllButton;
}

std::uintptr_t PrepareDialog(std::uintptr_t base, test::Rng& r) {
    std::memset(g_dialog, 0x5a, sizeof(g_dialog));
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    Field<std::uint32_t>(self, ob::kSharedData) = static_cast<std::uint32_t>(base + kShared);
    Field<std::uint32_t>(self, ob::kMask) = r.Next32() & 0x3ff;
    for (std::int32_t k = 0; k < kParts; ++k) {
        const std::uintptr_t vbtable = self + kVbTables + 8 * k;
        Field<std::uint32_t>(self, PartOffset(k) + ob::kVbPtr) = static_cast<std::uint32_t>(vbtable);
        Field<std::int32_t>(vbtable, 4) = 0x10;
    }
    return self;
}

void NoSetup(test::Rng&, std::uint8_t*) {}

int CompareOptionBox(test::Context& ctx, OptionBoxFn ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<ob::kDynamicCast, 5>()
        .This<ob::kIsChecked, 0>()
        .This<ob::kSetCheck, 1>()
        .Std<ob::kSetFlagBits, 3>()
        .This<ob::kGetLock, 0>()
        .This<ob::kLockConstruct, 1>()
        .This<ob::kLockDestroy, 0>()
        .This<ob::kSetOptionMask, 1>()
        .This<ob::kConfigSetOptions, 1>();
    auto make = [](OptionBoxFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uintptr_t self = PrepareDialog(base, r);
            const std::uint32_t pick = r.Below(kParts + 2);
            const std::uint32_t element =
                pick < static_cast<std::uint32_t>(kParts)
                    ? static_cast<std::uint32_t>(self + PartOffset(static_cast<std::int32_t>(pick)) + ob::kVbPtr + 0x10)
                    : r.Next32();
            const std::uint32_t eax = fn(reinterpret_cast<CLobbyDialog*>(self), nullptr, element);
            return eax ^ (Field<std::uint32_t>(self, ob::kMask) * 0x9e3779b9u);
        };
    };
    const bool ok = kit::Compare(ctx, "OptionBox", cases, NoSetup, make(test::AnyFunction(Original_LobbyDialog_OnOptionBox)), make(ours));
    return ok ? 0 : 1;
}

// Wrong: "all" sets only eight options.
std::uint32_t __fastcall WrongOptionBox(CLobbyDialog* self, void* edx, std::uint32_t element) {
    CLobbyDialog_OnOptionBox(self, edx, element);
    const std::uint32_t eax = 0;
    if (self->option_mask == ob::kAllOptions) {
        self->option_mask = 0xff;
    }
    return eax;
}

}  // namespace

S3RE_TEST(LobbyOptionBox_MatchOriginal) {
    CompareOptionBox(ctx, test::AnyFunction(&CLobbyDialog_OnOptionBox), 3000);
}

S3RE_TEST(LobbyOptionBox_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareOptionBox(probe, &WrongOptionBox, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
