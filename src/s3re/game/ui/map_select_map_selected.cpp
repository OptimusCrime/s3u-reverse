// CMapSelectDialog::OnMapSelected (0x004833a0; Dirk\netdialogs.cpp; a
// start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a, index) ret 8: the functor of the map select dialog's map list.
//
// The map name string +0x262c = the list's name `index` (the dialog's
// WCValOrderedVector<String> +0x257c, IndexCheck 0x428c80, 16-byte
// entries; assign_substr 0x401d60(x, 0, npos)), or "" for index -1 (by a
// temporary: _Tidy(false), assign_cstr_n 0x4021c0, assign_substr, then
// _Tidy(true); _Tidy_free 0x401d20 on unwinding). Then OpenSelectedMap
// 0x483760:
// - 1 (probably "the map can't be read"): the text 0x9009c, 2 (probably
//   "the map is too large / not allowed"): the text 0x90156, each in a
//   message box (TextAddress 0x5faaa0 on +0xc4 (id, -1), ShowMessageBox
//   0x496d50 on +0xc0 (&message, 1); built and destroyed inline,
//   inline_message_kit.h), then the name = "" again as above: EAX = the
//   temporary's _Tidy(true);
// - otherwise EAX = OpenSelectedMap's.
// The allocator bytes are the index's low byte, but for one uninitialized
// frame byte (0x48363d, a temporary's; ours 0).

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/map_select_open.cpp
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, void*, std::int32_t index);

namespace {

using namespace ui::dialog;
using msvc6::String;
using ui::message::CopyBy;
using ui::message::HeldBy;
using ui::message::MessageForm;

constexpr std::uintptr_t kIndexCheck = 0x00428c80;    // WCValOrderedVector<String>::IndexCheck
constexpr std::uintptr_t kOpenSelected = 0x00483760;  // CMapSelectDialog::OpenSelectedMap
constexpr std::uintptr_t kStringTidy = 0x00402170;    // string::_Tidy

constexpr std::size_t kMapNames = 0x257c;  // WCValOrderedVector<String>
constexpr std::size_t kVectorData = 8;
constexpr std::size_t kMapName = 0x262c;  // std::string
constexpr std::uint32_t kNoMap = 0xffffffffu;
constexpr std::uint32_t kOpenUnreadable = 1;
constexpr std::uint32_t kOpenRefused = 2;
constexpr std::uint32_t kTextUnreadable = 0x9009c;  // raw-ok: a text id
constexpr std::uint32_t kTextRefused = 0x90156;     // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;

String* MapName(std::uintptr_t self) { return reinterpret_cast<String*>(self + kMapName); }

// The name = "" through a temporary; EAX = its _Tidy(true).
std::uint32_t ClearName(CMapSelectDialog* self, std::uint8_t allocator) {
    String empty;
    ui::message::StartEmpty(&empty, allocator);
    msvc6::String_AssignChars(&empty, nullptr, texts::kEmpty.c_str(),
                              static_cast<std::uint32_t>(std::strlen(texts::kEmpty.c_str())));
    __try {
        msvc6::String_AssignSubstr(MapName(reinterpret_cast<std::uintptr_t>(self)), nullptr, &empty, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            ui::message::TidyFree(&empty);
        }
    }
    return CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &empty, 1u);
}

std::uint32_t Refuse(CMapSelectDialog* self, std::uint32_t textId, MessageForm form, std::uint8_t allocator) {
    ui::message::ShowTextMessage(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->graphics)), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->owner)), textId, kAnyRace, allocator, form);
    return ClearName(self, allocator);
}

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_OnMapSelected(CMapSelectDialog* self, void* edx, std::uint32_t a,
                                                        std::uint32_t index);
using OnMapSelectedFn = decltype(&CMapSelectDialog_OnMapSelected);

S3RE_HOOK(0x004833a0, CMapSelectDialog_OnMapSelected, OnMapSelectedFn, Original_CMapSelectDialog_OnMapSelected,
          CMapSelectDialog_OnMapSelected);

// Purpose: A map chosen in the map select dialog's list: remembers its name
// and opens it; when it can't be used a message says why and the choice is
// cleared.
std::uint32_t __fastcall CMapSelectDialog_OnMapSelected(CMapSelectDialog* self, void*, std::uint32_t, std::uint32_t index) {
    const auto allocator = static_cast<std::uint8_t>(index);
    if (index == kNoMap) {
        ClearName(self, allocator);
    } else {
        const std::uint32_t at =
            CallThis(S3RE_CALL(kIndexCheck, WCValOrderedVector_String_IndexCheck), reinterpret_cast<std::uintptr_t>(self) + kMapNames, index);
        const auto* names = reinterpret_cast<const String*>(self->file_names.data);
        msvc6::String_AssignSubstr(MapName(reinterpret_cast<std::uintptr_t>(self)), nullptr, &names[at], 0, g_stringNpos.get());
    }
    const std::uint32_t result = self->OpenSelectedMap();
    if (result == kOpenUnreadable) {
        MessageForm form;
        form.copy = CopyBy::kConstruct;
        return Refuse(self, kTextUnreadable, form, allocator);
    }
    if (result == kOpenRefused) {
        MessageForm form;
        form.held = HeldBy::kConstruct;
        form.copy = CopyBy::kConstruct;
        return Refuse(self, kTextRefused, form, allocator);
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene, its name vector's buffer a scene array of strings (empty or
// random), its map name random. Recording stubs: IndexCheck (the index or
// a random entry), OpenSelectedMap (0..3), TextAddress (null, "" or a
// scene text), ShowMessageBox (by contents; marks the buffer shared now
// and then); any stub may throw a game exception. Compared: EAX, the
// scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kNames = 0x2800;
constexpr int kNameCount = 4;
constexpr std::size_t kNameBuffers = 0x2900;
constexpr std::size_t kText = 0x3c00;
constexpr std::size_t kOldName = 0x3d00;

void Compare(test::Context& ctx, OnMapSelectedFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kIndexCheck, 1>().This<kOpenSelected, 0>();
    stubs.This<ui::message::kTextAddress, 2>().This<ui::message::kShowMessageBox, 2>();
    dt::Ctl().stringArgs[ui::message::kShowMessageBox] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kIndexCheck) {
            *eax = args[0] < kNameCount ? args[0] : rng.Below(kNameCount);
        } else if (id == kOpenSelected) {
            *eax = rng.Below(4);
        } else if (id == ui::message::kTextAddress) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 0 : pick == 1 ? texts::kEmpty.address() : scene::SceneAt(kText);
        } else if (id == ui::message::kShowMessageBox) {
            const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0]));
            if (s->ptr != nullptr && rng.Chance(1, 3)) {
                s->ptr[-1] = static_cast<char>(rng.Chance(1, 4) ? 0xff : 1 + rng.Below(3));
            }
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kMapNames + kVectorData, scene::SceneAt(kNames));
        for (int k = 0; k < kNameCount; ++k) {
            if (fill.Chance(1, 4)) {
                std::memset(s + kNames + 16 * k, 0, sizeof(String));
            } else {
                scene::PutRandomString(fill, kNames + 16 * k, kNameBuffers + 0x40 * k);
            }
        }
        if (fill.Chance(1, 4)) {
            std::memset(s + kThis + kMapName, 0, sizeof(String));
        } else {
            scene::PutRandomString(fill, kThis + kMapName, kOldName);
        }
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kText + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        auto* self = reinterpret_cast<CMapSelectDialog*>(scene::SceneAt(kThis));
        const std::uint32_t a = fill.Next32();
        const std::uint32_t index = fill.Chance(1, 3) ? kNoMap : fill.Chance(1, 2) ? fill.Below(kNameCount) : fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(4)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(5)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CMapSelectDialog_OnMapSelected(self, nullptr, a, index);
        });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, a, index); });
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "OnMapSelected", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the name is not cleared after a refused map.
std::uint32_t __fastcall WrongOnMapSelected(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t index) {
    String saved;
    std::memcpy(&saved, MapName(self), sizeof(saved));
    const std::uint32_t result = CMapSelectDialog_OnMapSelected(reinterpret_cast<CMapSelectDialog*>(self), edx, a, index);
    if (MapName(self)->len == 0 && saved.len != 0) {
        MapName(self)->len = 1;
    }
    return result;
}

}  // namespace

S3RE_TEST(MapSelectMapSelected_MatchOriginal) {
    Compare(ctx, &CMapSelectDialog_OnMapSelected, 4000);
}

S3RE_TEST(MapSelectMapSelected_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, reinterpret_cast<OnMapSelectedFn>(&WrongOnMapSelected), 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
