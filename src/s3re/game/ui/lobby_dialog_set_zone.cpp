// The lobby dialog's zone switch (Menus::priv::CLobbyDialog,
// Dirk\LobbyDialogs.cpp; r18-part2). Thiscall, ret 4. Called by
// CLobbyDialog::OnChatCommandButton 0x446270. EAX: no caller uses it.
//
//   0x00447f00 CLobbyDialog::SetZone (zone):
//              - whether the element of the panel +0x2ac (virtual base
//                through its vbptr +0x2b0) is in the dialog's element
//                container +0x44 (when its count +0x58 is nonzero: virtual
//                slot 3 (&element, 0, &found)); remembered;
//              - the zone group +0x38 (CScreenGroup::ShowChild 0x417090)
//                shows the elements of +0x16c (always), +0xcc (zone 1),
//                +0x20c (zone 2), +0x2ac (zone 3), +0x34c (zone 4), +0x3ec
//                (zone 6);
//              - zone != 3: the text view +0x2608 cleared (0x420730), the
//                edit control +0x2a5c set to an empty text (built from ""
//                through two temporaries; allocator bytes: the low byte of
//                `zone`; CEditControl::SetText 0x418b40), the text split
//                (0x4020a0), erased (inlined) and freed;
//              - the zone buttons pressed (Lobby_SetButtonPressed 0x447ec0:
//                (1, zone, +0xfb0), (4, zone, +0x10d8), (6, zone, +0x116c),
//                (2, zone 2 and 3 count as 2, +0x1044));
//              - the panel +0x2ac wasn't in the container: looked up again
//                the same way (the element kept in `zone`'s argument slot);
//                when found, virtual slot 3 (0) of the edit control's
//                element (+0x2a60's virtual base) (probably: focus it).

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/lobby_dialog_layout.h"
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

namespace sz {
constexpr std::int32_t kZoneGroup = 0x38;     // CScreenGroup
constexpr std::int32_t kElements = 0x44;      // the dialog's element container (virtual slot 3: find)
constexpr std::int32_t kElementCount = 0x58;
constexpr std::int32_t kChatPanel = 0x2ac;    // the panel of zone 3 (its vbptr at +4)
constexpr std::int32_t kAlwaysShown = 0x16c;
constexpr std::int32_t kZonePanels[] = {0xcc, 0x20c, 0x2ac, 0x34c, 0x3ec};  // zones 1, 2, 3, 4, 6
constexpr std::uint32_t kPanelZones[] = {1, 2, 3, 4, 6};
constexpr std::int32_t kChatEdit = 0x2a5c;    // CEditControl (its vbptr at +4)
constexpr std::int32_t kButtonRooms = 0xfb0;
constexpr std::int32_t kButtonGroups = 0x1044;
constexpr std::int32_t kButtonGames = 0x10d8;
constexpr std::int32_t kButtonSetup = 0x116c;
constexpr std::uint32_t kZoneChat = 3;
constexpr std::uint32_t kZoneGroups = 2;
constexpr std::int32_t kVbPtr = 4;
constexpr std::int32_t kSlotFind = 3;         // the container's find (3 arguments)
constexpr std::int32_t kSlotFocus = 3;        // the element's slot 3 (1 argument)

S3RE_CODE_CONSTANT std::uint32_t kShowChild = S3RE_CODE(0x00417090, CScreenGroup_ShowChild);    // CScreenGroup::ShowChild(show, element)
S3RE_CODE_CONSTANT std::uint32_t kViewClear = S3RE_CODE(0x00420730, CTextView_Clear);    // CTextView::Clear
S3RE_CODE_CONSTANT std::uint32_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);  // CEditControl::SetText(const string&)
S3RE_CODE_CONSTANT std::uint32_t kSetButtonPressed = S3RE_CODE(0x00447ec0, Lobby_SetButtonPressed);  // Lobby_SetButtonPressed (stdcall)
constexpr std::uint32_t kMemmove = 0x0061e860;
}  // namespace sz

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

template <typename... Args>
std::uint32_t CallVirtual(std::uintptr_t object, std::int32_t slot, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(Field<std::uint32_t*>(object, 0)[slot])(object, nullptr, args...);
}

// The element (virtual base through the vbptr at +4) of the part at
// `offset` (0 for a null one).
std::uintptr_t Element(std::uintptr_t self, std::int32_t offset) {
    const std::uintptr_t part = self + offset;
    if (part == 0) {
        return 0;
    }
    const std::uintptr_t vbptr = part + sz::kVbPtr;
    return vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
}

// Whether `*element` is in the dialog's element container.
bool Contains(CLobbyDialog* self, std::uintptr_t* element) {
    std::uint32_t found = 0;
    if (Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), sz::kElementCount) == 0) {
        return false;
    }
    return CallVirtual(reinterpret_cast<std::uintptr_t>(self) + sz::kElements, sz::kSlotFind, reinterpret_cast<std::uintptr_t>(element), 0u,
                       reinterpret_cast<std::uintptr_t>(&found)) != 0;
}

}  // namespace

// Purpose: Switches the lobby dialog to another zone (rooms, groups, chat,
// games, game setup): shows that zone's panel, resets the chat input
// outside the chat zone and presses the matching tab button.
std::uint32_t __fastcall CLobbyDialog_SetZone(CLobbyDialog* self, void*, std::uint32_t zone) {
    std::uintptr_t chatPanel = Element(reinterpret_cast<std::uintptr_t>(self), sz::kChatPanel);
    const bool chatShown = Contains(self, &chatPanel);
    auto* group = reinterpret_cast<ui::CScreenGroup*>(reinterpret_cast<std::uintptr_t>(self) + sz::kZoneGroup);
    group->ShowChild(1u, reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(
                             Element(reinterpret_cast<std::uintptr_t>(self), sz::kAlwaysShown))));
    for (std::size_t k = 0; k < 5; ++k) {
        group->ShowChild(zone == sz::kPanelZones[k] ? 1u : 0u,
                         reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(
                             Element(reinterpret_cast<std::uintptr_t>(self), sz::kZonePanels[k]))));
    }
    if (zone != sz::kZoneChat) {
        // 0x44808b..0x4481ea: the chat view cleared, the input emptied.
        self->chat_view.Clear();
        msvc6::String text;
        text.allocator = static_cast<std::uint8_t>(zone);
        msvc6::String_Tidy(&text, nullptr, 0);  // (from "" through two empty temporaries)
        reinterpret_cast<ui::CEditControl*>(reinterpret_cast<std::uintptr_t>(self) + sz::kChatEdit)
            ->SetText(reinterpret_cast<std::uintptr_t>(&text));
        msvc6::String_Split(&text, nullptr);
        const std::uint32_t npos = g_stringNpos.get();
        const std::uint32_t n = text.len < npos ? text.len : npos;
        if (n != 0) {
            S3RE_CALL(sz::kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + n, text.len - n);
            const std::uint32_t rest = text.len - n;
            if (msvc6::String_Grow(&text, nullptr, rest, 0)) {
                text.len = rest;
                text.ptr[rest] = 0;
            }
        }
        msvc6::String_Tidy(&text, nullptr, 1);
    }
    using PressedFn = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uintptr_t);
    const auto pressed = reinterpret_cast<PressedFn>(sz::kSetButtonPressed);
    pressed(1, zone, reinterpret_cast<std::uintptr_t>(self) + sz::kButtonRooms);
    pressed(4, zone, reinterpret_cast<std::uintptr_t>(self) + sz::kButtonGames);
    pressed(6, zone, reinterpret_cast<std::uintptr_t>(self) + sz::kButtonSetup);
    pressed(2, zone == sz::kZoneGroups || zone == sz::kZoneChat ? sz::kZoneGroups : zone, reinterpret_cast<std::uintptr_t>(self) + sz::kButtonGroups);
    if (!chatShown) {
        // 0x448251..0x4482af: when the chat panel is (now) in the container,
        // the chat input's element gets slot 3 (0).
        std::uintptr_t panel = Element(reinterpret_cast<std::uintptr_t>(self), sz::kChatPanel);
        if (Contains(self, &panel)) {
            CallVirtual(Element(reinterpret_cast<std::uintptr_t>(self), sz::kChatEdit), sz::kSlotFocus, 0u);
        }
    }
    return 0;
}

using SetZoneFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx, std::uint32_t zone);

S3RE_HOOK(0x00447f00, CLobbyDialog_SetZone, decltype(&CLobbyDialog_SetZone), Original_CLobbyDialog_SetZone, CLobbyDialog_SetZone);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

// The dialog lies outside the kit's buffer (fields up to +0x2a60); the
// code only reads it. Its parts' vbptrs lead to vbtables at kVbTables + 8k
// (displacement 0x10); the container and the edit's element use the
// test's find table and the kit's fake vtable (in the buffer).
constexpr std::int32_t kVbTables = 0x2a80;
alignas(16) std::uint8_t g_dialog[kVbTables + 0x100];

constexpr std::int32_t kParts[] = {sz::kChatPanel, sz::kAlwaysShown, 0xcc, 0x20c, 0x34c, 0x3ec, sz::kChatEdit};

std::uint32_t Normalized(std::uint32_t value) {
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    return value - self < sizeof(g_dialog) ? 0xd1000000u + (value - static_cast<std::uint32_t>(self)) : value;
}

// The callees take dialog addresses: recorded as offsets.
std::uint32_t __fastcall FakeShowChild(std::uintptr_t self, void*, std::uint32_t show, std::uint32_t element) {
    const std::uint32_t args[2] = {show, Normalized(element)};
    return kit::Record(sz::kShowChild, Normalized(static_cast<std::uint32_t>(self)), args, 2, false);
}

std::uint32_t __fastcall FakeViewClear(std::uintptr_t self, void*) {
    return kit::Record(sz::kViewClear, Normalized(static_cast<std::uint32_t>(self)), nullptr, 0, false);
}

std::uint32_t __fastcall FakeEditSetText(std::uintptr_t self, void*, std::uint32_t text) {
    const auto* s = reinterpret_cast<const msvc6::String*>(text);
    const std::uint32_t args[4] = {s->allocator, reinterpret_cast<std::uint32_t>(s->ptr), s->len, s->res};
    return kit::Record(sz::kEditSetText, Normalized(static_cast<std::uint32_t>(self)), args, 4, false);
}

std::uint32_t __stdcall FakeSetButtonPressed(std::uint32_t a, std::uint32_t b, std::uint32_t button) {
    const std::uint32_t args[3] = {a, b, Normalized(button)};
    return kit::Record(sz::kSetButtonPressed, 0, args, 3, false);
}

// The container's find (slot 3 of its own fake vtable): records the
// element it is asked for (by value, as an offset) and answers by a hash.
std::uint32_t __fastcall FakeFind(std::uintptr_t self, void*, std::uint32_t element, std::uint32_t a,
                                  std::uint32_t found) {
    const std::uint32_t args[3] = {Normalized(*reinterpret_cast<const std::uint32_t*>(element)), a,
                                   kit::OnStack(found) ? kit::kStackTag : found};
    return kit::Record(0xf1d00003u, Normalized(static_cast<std::uint32_t>(self)), args, 3, false) % 2;
}

std::uint32_t g_findTable[4] = {0, 0, 0, 0};

std::uintptr_t PrepareDialog(std::uintptr_t base, test::Rng& r) {
    std::memset(g_dialog, 0x5a, sizeof(g_dialog));
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    g_findTable[sz::kSlotFind] = reinterpret_cast<std::uint32_t>(&FakeFind);
    Field<std::uint32_t>(self, sz::kElements) = reinterpret_cast<std::uint32_t>(g_findTable);
    Field<std::uint32_t>(self, sz::kElementCount) = r.Below(3) == 0 ? 0u : r.Next32();
    for (std::size_t k = 0; k < std::size(kParts); ++k) {
        const std::uintptr_t vbtable = self + kVbTables + 8 * k;
        Field<std::uint32_t>(self, kParts[k] + sz::kVbPtr) = static_cast<std::uint32_t>(vbtable);
        Field<std::int32_t>(vbtable, 4) = 0x10;
    }
    // The edit's element (+0x2a60 + 0x10) has the kit's fake vtable.
    Field<std::uint32_t>(self, sz::kChatEdit + sz::kVbPtr + 0x10) = static_cast<std::uint32_t>(base + kit::kVtable);
    return self;
}

void NoSetup(test::Rng&, std::uint8_t*) {}

int CompareSetZone(test::Context& ctx, SetZoneFn ours, int cases) {
    struct Patch {
        std::uint32_t address;
        const void* fake;
    };
    const Patch patches[] = {
        {sz::kShowChild, reinterpret_cast<const void*>(&FakeShowChild)},
        {sz::kViewClear, reinterpret_cast<const void*>(&FakeViewClear)},
        {sz::kEditSetText, reinterpret_cast<const void*>(&FakeEditSetText)},
        {sz::kSetButtonPressed, reinterpret_cast<const void*>(&FakeSetButtonPressed)},
    };
    for (const Patch& p : patches) {
        test::PatchJump(p.address, p.fake);
    }
    auto make = [](SetZoneFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            auto* self = reinterpret_cast<CLobbyDialog*>(PrepareDialog(base, r));
            const std::uint32_t zone = r.Below(4) == 0 ? r.Next32() : r.Below(8);
            fn(self, nullptr, zone);
            return 0u;  // EAX unused by the caller
        };
    };
    const bool ok = kit::Compare(ctx, "SetZone", cases, NoSetup, make(Original_CLobbyDialog_SetZone), make(ours));
    for (auto it = std::rbegin(patches); it != std::rend(patches); ++it) {
        test::UnpatchJump(it->address);
    }
    return ok ? 0 : 1;
}

// Wrong: zone 6 shows the panel of zone 4.
std::uint32_t __fastcall WrongSetZone(CLobbyDialog* self, void* edx, std::uint32_t zone) {
    return CLobbyDialog_SetZone(self, edx, zone == 6 ? 4 : zone);
}

}  // namespace

S3RE_TEST(LobbySetZone_MatchOriginal) {
    CompareSetZone(ctx, &CLobbyDialog_SetZone, 3000);
}

S3RE_TEST(LobbySetZone_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareSetZone(probe, &WrongSetZone, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
