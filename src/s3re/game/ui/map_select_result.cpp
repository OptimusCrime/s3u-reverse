// What the map selection dialog hands back (Dirk\netdialogs.cpp;
// netdialogs-r17).
//
// Menus::priv::CMapSelectDialog::GetSelectedMap (0x00481e90): (String*
//   directory, String* name, bool* isType1, CMapFile** map) ret 0x10,
//   thiscall; called by CGameSetupDialog::OnChooseMap 0x4878b0 after the
//   dialog closed.
//   - With +0x2690 set: *map = +0x2654, which is cleared; nothing else.
//   - Otherwise: directory = +0x261c (assign(x, 0, npos) 0x401d60); name =
//     +0x262c (the same assign inlined; its "name is the member" path calls
//     erase 0x407b10 twice, as the out-of-line one does). For the random
//     map type (+0x2660 == 2) the random-map chunk at +0x2678 is filled
//     (id 5, 0, size 0x18; map size (selection of the combo +0xa20 + 6)
//     << 6, the selections of +0x10f0 and +0x17c0, the seed atoi(text of
//     the edit control +0x1e90) with the text's temporary destroyed inline)
//     and added to the CMapFile +0x2650 (CMapFile::AddChunk 0x4a63f0 (5,
//     0, chunk)); then +0x2664 = min(((size - 32)^2 >> 14) + 1, 20) and
//     chunk 1 (+0x2658) is added. Then *isType1 = (+0x2660 == 1), *map =
//     +0x2650, which is cleared.
//   The combo selections come from 0x422110 (an adjustor thunk: +0x1c8,
//   then 0x41f3a0). EAX: the `map` argument on the main path; with +0x2690
//   set, AL = that flag and the rest of EAX the upper bytes of the SEH
//   chain head the prologue loaded (a stack address); ours returns the
//   flag zero-extended there. The callers (CGameSetupDialog 0x487988,
//   0x487cb9) do not use EAX.

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_misc.cpp
std::int32_t __cdecl Crt_atoi(const char* text);
// msvc6/thunks_adjustor.cpp
void __cdecl AdjustorThunk_422110();  // naked
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_AddChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex, const std::uint8_t* data);
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(std::uintptr_t self, void*, msvc6::String* result);

namespace {

using msvc6::String;
using GetSelectionFn = std::int32_t(__fastcall*)(std::uintptr_t combo, void* edx);

constexpr std::uintptr_t kGetSelection = 0x00422110;  // adjustor thunk (+0x1c8) to 0x41f3a0: the combo's selection
constexpr std::uintptr_t kEditGetText = 0x00418a10;   // CEditControl::GetText (ours)
constexpr std::uintptr_t kAtoi = 0x0061f39d;          // atoi (CRT, ours)
constexpr std::uintptr_t kAddChunk = 0x004a63f0;      // Dirk::CMapFile::AddChunk (ours)
constexpr std::uint32_t kMapTypeTyped1 = 1;           // the type *isType1 reports
constexpr std::uint32_t kMapTypeRandom = 2;           // a random map: the random-map chunk is added
constexpr std::uint16_t kRandomMapChunk = 5;
constexpr std::uint32_t kRandomMapChunkSize = 0x18;
constexpr std::uint32_t kSetupChunk = 1;
constexpr std::int32_t kSizeBase = 6;  // map size = (selection + 6) * 64
constexpr std::uint32_t kSizeShift = 6;
constexpr std::uint32_t kMinSize = 32;
constexpr std::uint32_t kAreaShift = 14;
constexpr std::uint32_t kMaxValue2664 = 20;

#pragma pack(push, 1)
struct RandomMapChunk {
    std::uint16_t id;          // 0x00: 5
    std::uint16_t index;       // 0x02: 0
    std::uint32_t size;        // 0x04: 0x18
    std::uint32_t mapSize;     // 0x08
    std::int32_t selection2;   // 0x0c: combo +0x10f0
    std::int32_t selection3;   // 0x10: combo +0x17c0
    std::int32_t seed;         // 0x14: the edit control's number
};
static_assert(sizeof(RandomMapChunk) == 0x18);

struct MapSelectFields {
    std::uint8_t unk0000[0xa20];
    std::uint8_t sizeCombo[0x10f0 - 0xa20];    // 0x0a20
    std::uint8_t combo2[0x17c0 - 0x10f0];      // 0x10f0
    std::uint8_t combo3[0x1e90 - 0x17c0];      // 0x17c0
    std::uint8_t seedEdit[0x261c - 0x1e90];    // 0x1e90: CEditControl
    String directory;                          // 0x261c
    String name;                               // 0x262c
    std::uint8_t unk263c[0x2650 - 0x263c];
    std::uintptr_t map;                        // 0x2650: Dirk::CMapFile*
    std::uintptr_t map2654;                    // 0x2654: handed out instead when +0x2690 is set
    std::uint8_t setupChunk[8];                // 0x2658: chunk 1
    std::uint32_t mapType;                     // 0x2660
    std::uint32_t value2664;                   // 0x2664
    std::uint8_t unk2668[0x2678 - 0x2668];
    RandomMapChunk randomMap;                  // 0x2678
    std::uint8_t useMap2654;                   // 0x2690
};
#pragma pack(pop)
static_assert(offsetof(MapSelectFields, directory) == 0x261c);
static_assert(offsetof(MapSelectFields, map) == 0x2650);
static_assert(offsetof(MapSelectFields, randomMap) == 0x2678);
static_assert(offsetof(MapSelectFields, useMap2654) == 0x2690);

std::int32_t Selection(std::uint8_t* combo) {
    return S3RE_CALL_AS(kGetSelection, msvc6::AdjustorThunk_422110, GetSelectionFn)(reinterpret_cast<std::uintptr_t>(combo),
                                                                                 nullptr);
}

}  // namespace

// Purpose: Hands the map chosen in the map selection dialog (directory,
// name, its type and the map file, with the random-map settings added for
// a random map) back to the game setup dialog.
std::uint32_t __fastcall MapSelectDialog_GetSelectedMap(std::uintptr_t self, void*, String* directory, String* name,
                                                        std::uint8_t* isType1, std::uintptr_t* map) {
    auto* dialog = reinterpret_cast<MapSelectFields*>(self);
    if (dialog->useMap2654 != 0) {
        *map = dialog->map2654;
        dialog->map2654 = 0;
        return dialog->useMap2654;  // AL as the original's (header)
    }
    msvc6::String_AssignSubstr(directory, nullptr, &dialog->directory, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(name, nullptr, &dialog->name, 0, msvc6::detail::Npos());
    if (dialog->mapType == kMapTypeRandom) {
        RandomMapChunk& chunk = dialog->randomMap;
        chunk.id = kRandomMapChunk;
        chunk.index = 0;
        chunk.size = kRandomMapChunkSize;
        chunk.mapSize = static_cast<std::uint32_t>(Selection(dialog->sizeCombo) + kSizeBase) << kSizeShift;
        chunk.selection2 = Selection(dialog->combo2);
        chunk.selection3 = Selection(dialog->combo3);
        String text;
        S3RE_CALL(kEditGetText, CEditControl_GetText)(reinterpret_cast<std::uintptr_t>(dialog->seedEdit), nullptr,
                                                      &text);
        chunk.seed = S3RE_CALL(kAtoi, msvc6::Crt_atoi)(msvc6::detail::CStr(&text));
        msvc6::String_Destroy(&text, nullptr);
        S3RE_CALL(kAddChunk, CMapFile_AddChunk)(reinterpret_cast<game::fileformats::CMapFile*>(dialog->map), nullptr,
                                                kRandomMapChunk, 0, reinterpret_cast<const std::uint8_t*>(&chunk));
        const std::uint32_t edge = chunk.mapSize - kMinSize;
        const std::uint32_t value = ((edge * edge) >> kAreaShift) + 1;
        dialog->value2664 = value < kMaxValue2664 ? value : kMaxValue2664;
        S3RE_CALL(kAddChunk, CMapFile_AddChunk)(reinterpret_cast<game::fileformats::CMapFile*>(dialog->map), nullptr,
                                                kSetupChunk, 0,
                                                reinterpret_cast<const std::uint8_t*>(dialog->setupChunk));
    }
    *isType1 = dialog->mapType == kMapTypeTyped1 ? 1 : 0;
    *map = dialog->map;
    dialog->map = 0;
    return reinterpret_cast<std::uintptr_t>(map);
}

using GetSelectedMapFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, String* directory, String* name,
                                                    std::uint8_t* isType1, std::uintptr_t* map);
S3RE_HOOK(0x00481e90, MapSelectDialog_GetSelectedMap, GetSelectedMapFn, Original_MapSelectDialog_GetSelectedMap,
          MapSelectDialog_GetSelectedMap);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog at scene 0x100 (its strings random, the
// name argument sometimes the member itself), the type 0..3, the flag
// +0x2690 sometimes set. The selections and AddChunk recording stubs (the
// chunk's bytes recorded), GetText building a number text (or not) on the
// fake heap; atoi runs. Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kDirectory = 0x3800;
constexpr std::size_t kName = 0x3840;
constexpr std::size_t kIsType1 = 0x3880;
constexpr std::size_t kMapOut = 0x3890;

std::int32_t __fastcall SelectionStub(std::uintptr_t combo, void*) {
    scene::Log({static_cast<std::uint32_t>(kGetSelection), scene::Norm(static_cast<std::uint32_t>(combo))});
    return static_cast<std::int32_t>(scene::Current().rng.Below(8)) - 1;
}

String* __fastcall GetTextStub(std::uintptr_t edit, void*, String* result) {
    scene::Log({static_cast<std::uint32_t>(kEditGetText), scene::Norm(static_cast<std::uint32_t>(edit))});
    test::Rng& rng = scene::Current().rng;
    result->allocator = static_cast<std::uint8_t>(rng.Next32());
    if (rng.Chance(1, 5)) {
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        return result;
    }
    const std::uint32_t length = rng.Below(10);
    auto* block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(33));
    block[0] = rng.Chance(3, 4) ? 0 : static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0xff : 1 + rng.Below(3));
    for (std::uint32_t i = 0; i < length; ++i) {
        block[1 + i] = static_cast<std::uint8_t>(rng.Chance(1, 8) ? 'a' + rng.Below(26) : '0' + rng.Below(10));
    }
    block[1 + length] = 0;
    result->ptr = reinterpret_cast<char*>(block + 1);
    result->len = length;
    result->res = 31;
    return result;
}

std::uint32_t __fastcall AddChunkStub(std::uintptr_t map, void*, std::uint32_t id, std::uint32_t index,
                                      const std::uint8_t* data) {
    scene::Log({static_cast<std::uint32_t>(kAddChunk), static_cast<std::uint32_t>(map), id, index,
                scene::Norm(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(data)))});
    for (int i = 0; i < 0x18; i += 4) {  // noqa-style: offsets
        std::uint32_t word;
        std::memcpy(&word, data + i, 4);
        scene::Log({word});
    }
    return 0xadd0000u + id;
}

void Compare(test::Context& ctx, GetSelectedMapFn ours, int cases) {
    test::ScopedJump selection(kGetSelection, reinterpret_cast<const void*>(&SelectionStub));
    test::ScopedJump getText(kEditGetText, reinterpret_cast<const void*>(&GetTextStub));
    test::ScopedJump addChunk(kAddChunk, reinterpret_cast<const void*>(&AddChunkStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::PutRandomString(fill, kThis + 0x261c, 0x3900);
        scene::PutRandomString(fill, kThis + 0x262c, 0x3940);
        scene::PutRandomString(fill, kDirectory, 0x3980);
        scene::PutRandomString(fill, kName, 0x39c0);
        s[kThis + 0x2690] = fill.Chance(1, 4) ? static_cast<std::uint8_t>(1 + fill.Below(255)) : 0;
        scene::Put32(kThis + 0x2660, fill.Chance(1, 8) ? fill.Next32() : fill.Below(4));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        auto* directory = reinterpret_cast<String*>(scene::SceneAt(kDirectory));
        auto* name = reinterpret_cast<String*>(fill.Chance(1, 8) ? scene::SceneAt(kThis + 0x262c) : scene::SceneAt(kName));
        auto* isType1 = reinterpret_cast<std::uint8_t*>(scene::SceneAt(kIsType1));
        auto* map = reinterpret_cast<std::uintptr_t*>(scene::SceneAt(kMapOut));
        scene::RunOptions options;
        options.seed = fill.Next64();
        // With +0x2690 set only AL is defined (header).
        const bool onlyAl = initial[kThis + 0x2690] != 0;
        auto Eax = [&](std::uint32_t eax) { return onlyAl ? eax & 0xffu : scene::Norm(eax); };
        const scene::Result a = scene::Run(initial, options, [&] {
            return Eax(Original_MapSelectDialog_GetSelectedMap(self, nullptr, directory, name, isType1, map));
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            return Eax(ours(self, nullptr, directory, name, isType1, map));
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MapSelectDialog_GetSelectedMap", i)) {
            return;
        }
    }
}

// Wrong: the limit of +0x2664 at 19.
std::uint32_t __fastcall WrongGetSelectedMap(std::uintptr_t self, void*, String* directory, String* name,
                                             std::uint8_t* isType1, std::uintptr_t* map) {
    const std::uint32_t eax = MapSelectDialog_GetSelectedMap(self, nullptr, directory, name, isType1, map);
    auto* dialog = reinterpret_cast<MapSelectFields*>(self);
    if (dialog->value2664 == kMaxValue2664) {
        dialog->value2664 = kMaxValue2664 - 1;
    }
    return eax;
}

}  // namespace

S3RE_TEST(MapSelectResult_MatchOriginal) {
    Compare(ctx, &MapSelectDialog_GetSelectedMap, 1500);
}

S3RE_TEST(MapSelectResult_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongGetSelectedMap, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
