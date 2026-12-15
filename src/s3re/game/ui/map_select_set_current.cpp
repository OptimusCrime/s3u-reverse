// Menus::priv::CMapSelectDialog::SetCurrentMap (0x00481ae0;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall (const string* directory,
// const string* name, CMapFile* map) ret 0xc; EAX not used by the caller
// (CGameSetupDialog::OnChooseMap 0x4878b0; ours leaves 0).
//
//   +0x263c = 1 (busy) for the duration;
//   the map type +0x2618 from the directory: "" 0, "Single" 1, "Multi" 2,
//     "User" 3, "Save\Multi" 4 (the static strings 0x7a9688.. through
//     compare(0, length, chars, count) 0x40a140, a null buffer as the
//     shared empty buffer 0x6553a0), otherwise ASSERT "Invalid directory"
//     line 2140 (Win32::ThrowAssertmentFailed 0x6119b0);
//   +0x261c = directory, +0x262c = name (assign 0x401d60); +0x2654 = map;
//   the map's chunk 5 (CMapFile::GetChunk 0x4a60f0, 24 bytes) copied to
//     +0x2678 when present;
//   the three dropdowns (+0xa20, +0x10f0, +0x17c0) get
//     (+0x2680 - 0x180) >> 6 (unsigned), +0x2684, +0x2688 (SetSelection
//     0x422120); the edit control +0x1e90 the text of +0x268c ("%u",
//     sprintf, then string(string(string(text))) inlined; SetText 0x418b40,
//     then the temporary's inlined destructor);
//   FillMapList 0x4821a0, UpdateMapTypeTabs 0x482d00, the list box +0x4d8
//     SelectString(&name, 1) 0x41f4f0, OpenSelectedMap 0x483760;
//   +0x263c = 0.
// The temporaries' allocator bytes are an uninitialized byte of the
// original's frame; ours use 0 (docs/reimplementation_notes.md,
// "Uninitialized stack data in general"): the strings are locals and the
// byte is never read. Unwinding (funcinfo 0x678640): the temporaries
// (_Tidy_free 0x401d20; ~string 0x401b60 around SetText).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
// fileformats/map_file.cpp
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// ui/map_select_fill_list.cpp
std::uint32_t __fastcall CMapSelectDialog_FillMapList(std::uintptr_t self, void*);
// ui/map_select_open.cpp
std::uint32_t __fastcall CMapSelectDialog_OpenSelectedMap(std::uintptr_t self, void*);
// ui/map_select_type_tabs.cpp
std::uint32_t __fastcall CMapSelectDialog_UpdateMapTypeTabs(std::uintptr_t self, void*);
// ui/ui_dropdown_text.cpp
std::uint32_t __fastcall CEditControl_SetText(std::uintptr_t self, void*, std::uint32_t text);
// ui/ui_list_items.cpp
std::uint32_t __fastcall CDropdown_SetSelection(std::uintptr_t self, void*, std::uint32_t index);
// ui/ui_list_selection.cpp
std::uint32_t __fastcall CListBox_SelectString(std::uintptr_t self, void*, std::uint32_t text,
                                               std::uint32_t ensureVisible);

namespace {

using msvc6::String;

constexpr std::uintptr_t kCompareChars = 0x0040a140;    // std::string::compare(pos, n0, s, count) (ours)
constexpr std::uintptr_t kAssert = 0x006119b0;          // Win32::ThrowAssertmentFailed (ours)
constexpr std::uintptr_t kGetChunk = 0x004a60f0;        // Dirk::CMapFile::GetChunk (ours)
constexpr std::uintptr_t kSetSelection = 0x00422120;    // CDropdown::SetSelection (ours)
constexpr std::uintptr_t kSetText = 0x00418b40;         // CEditControl::SetText (ours)
constexpr std::uintptr_t kFillMapList = 0x004821a0;     // CMapSelectDialog::FillMapList (original)
constexpr std::uintptr_t kUpdateTabs = 0x00482d00;      // CMapSelectDialog::UpdateMapTypeTabs (original)
constexpr std::uintptr_t kSelectString = 0x0041f4f0;    // CListBox::SelectString (ours)
constexpr std::uintptr_t kOpenSelected = 0x00483760;    // CMapSelectDialog::OpenSelectedMap (original)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;  // std::string::_Tidy_free (ours)

constexpr std::size_t kDropdownA = 0xa20;
constexpr std::size_t kDropdownB = 0x10f0;
constexpr std::size_t kDropdownC = 0x17c0;
constexpr std::size_t kMapList = 0x4d8;
constexpr std::size_t kEdit = 0x1e90;
constexpr std::size_t kMapType = 0x2618;
constexpr std::size_t kDirectory = 0x261c;  // std::string
constexpr std::size_t kName = 0x262c;       // std::string
constexpr std::size_t kBusy = 0x263c;
constexpr std::size_t kMap = 0x2654;
constexpr std::size_t kChunk = 0x2678;      // 24 bytes: the map's chunk 5
constexpr std::size_t kChunkA = 0x2680;
constexpr std::size_t kChunkB = 0x2684;
constexpr std::size_t kChunkC = 0x2688;
constexpr std::size_t kChunkNumber = 0x268c;
constexpr std::size_t kChunkBytes = 24;
constexpr std::uint32_t kChunkId = 5;
constexpr std::uint32_t kChunkABase = 0x180;
constexpr int kChunkAShift = 6;
constexpr std::uint32_t kInvalidDirectoryLine = 2140;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 of the inlined copy

std::uint32_t& Dword(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(self + offset);  // raw-ok: the dialog's fields
}
String* StringAt(std::uintptr_t self, std::size_t offset) {
    return reinterpret_cast<String*>(self + offset);  // raw-ok: the dialog's string members
}

bool Equals(const String* directory, const char* chars, std::uint32_t count) {
    return S3RE_CALL(kCompareChars, msvc6::String_CompareChars)(directory, nullptr, 0, directory->len, chars, count) ==
           0;
}
bool EqualsStatic(const String* directory, const String& name) {
    const char* chars = name.ptr != nullptr ? name.ptr : g_stringNullBuffer.get();
    return Equals(directory, chars, name.len);
}

std::uint32_t MapType(const String* directory) {
    const char* empty = texts::kEmpty.c_str();
    if (Equals(directory, empty, msvc6::detail::Length(empty))) {
        return 0;
    }
    const String* types[] = {&g_mapDirSingle.get(), &g_mapDirMulti.get(), &g_mapDirUser.get(),
                             &g_mapDirSavedMulti.get()};
    for (std::uint32_t i = 0; i < 4; ++i) {
        if (EqualsStatic(directory, *types[i])) {
            return i + 1;
        }
    }
    S3RE_CALL(kAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidDirectory, texts::kNetdialogsFile,
                                                    kInvalidDirectoryLine);
    return 0;  // not reached
}

struct Frame {
    String result;  // ebp-0x43c
    String copy;    // ebp-0x42c
    String text;    // ebp-0x41c
};

void Unwind(Frame& frame, int state) {
    switch (state) {
    case 2:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(&frame.copy, nullptr);
        [[fallthrough]];
    case 1:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(&frame.text, nullptr);
        [[fallthrough]];
    case 0:
    case 4:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(&frame.result, nullptr);
        break;
    case 3:
        msvc6::String_Destroy(&frame.result, nullptr);
        break;
    default:
        break;
    }
}

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_SetCurrentMap(std::uintptr_t self, void* edx, const String* directory,
                                                        const String* name, std::uintptr_t map);
using SetCurrentMapFn = decltype(&CMapSelectDialog_SetCurrentMap);

S3RE_HOOK(0x00481ae0, CMapSelectDialog_SetCurrentMap, SetCurrentMapFn, Original_CMapSelectDialog_SetCurrentMap,
          CMapSelectDialog_SetCurrentMap);

// Purpose: Opens the map selection screen on a given map: picks the tab of
// the map's directory, shows the map's stored settings (from its chunk 5)
// in the controls, fills the map list and selects the map in it.
std::uint32_t __fastcall CMapSelectDialog_SetCurrentMap(std::uintptr_t self, void*, const String* directory,
                                                        const String* name, std::uintptr_t map) {
    *reinterpret_cast<std::uint8_t*>(self + kBusy) = 1;  // raw-ok: the dialog's busy flag
    Dword(self, kMapType) = MapType(directory);
    msvc6::String_AssignSubstr(StringAt(self, kDirectory), nullptr, directory, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(StringAt(self, kName), nullptr, name, 0, msvc6::detail::Npos());
    Dword(self, kMap) = static_cast<std::uint32_t>(map);
    const auto chunk = static_cast<std::uintptr_t>(reinterpret_cast<std::uint32_t>(S3RE_CALL(
        kGetChunk, CMapFile_GetChunk)(reinterpret_cast<game::fileformats::CMapFile*>(map), nullptr, kChunkId, 0)));
    if (chunk != 0) {
        std::memcpy(reinterpret_cast<void*>(self + kChunk), reinterpret_cast<const void*>(chunk), kChunkBytes);
    }
    char number[16];
    std::snprintf(number, sizeof(number), "%u", Dword(self, kChunkNumber));
    S3RE_CALL(kSetSelection, CDropdown_SetSelection)(self + kDropdownA, nullptr,
                                                     (Dword(self, kChunkA) - kChunkABase) >> kChunkAShift);
    S3RE_CALL(kSetSelection, CDropdown_SetSelection)(self + kDropdownB, nullptr, Dword(self, kChunkB));
    S3RE_CALL(kSetSelection, CDropdown_SetSelection)(self + kDropdownC, nullptr, Dword(self, kChunkC));

    Frame frame;
    const std::uint8_t allocator = 0;  // the original's uninitialized byte (see the header)
    volatile int state = -1;
    __try {
        frame.result.allocator = allocator;
        msvc6::String_Tidy(&frame.result, nullptr, 0);
        state = 0;
        frame.text.allocator = allocator;
        msvc6::String_Tidy(&frame.text, nullptr, 0);
        msvc6::String_AssignChars(&frame.text, nullptr, number, msvc6::detail::Length(number));
        frame.copy.allocator = allocator;
        state = 1;
        msvc6::String_Tidy(&frame.copy, nullptr, 0);
        msvc6::String_AssignSubstr(&frame.copy, nullptr, &frame.text, 0, kAll);
        state = 2;
        msvc6::String_AssignSubstr(&frame.result, nullptr, &frame.copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.copy, nullptr, 1);
        msvc6::String_Tidy(&frame.text, nullptr, 1);
        state = 3;
        S3RE_CALL(kSetText, CEditControl_SetText)(
            self + kEdit, nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&frame.result)));
        state = 4;
        msvc6::String_Destroy(&frame.result, nullptr);  // the inlined erase() and _Tidy(true)
        state = -1;
    } __finally {
        if (AbnormalTermination()) {
            Unwind(frame, state);
        }
    }
    S3RE_CALL(kFillMapList, CMapSelectDialog_FillMapList)(self, nullptr);
    S3RE_CALL(kUpdateTabs, CMapSelectDialog_UpdateMapTypeTabs)(self, nullptr);
    S3RE_CALL(kSelectString, CListBox_SelectString)(
        self + kMapList, nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(StringAt(self, kName))),
        1);
    S3RE_CALL(kOpenSelected, CMapSelectDialog_OpenSelectedMap)(self, nullptr);
    *reinterpret_cast<std::uint8_t*>(self + kBusy) = 0;  // raw-ok: the dialog's busy flag
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog and the two argument strings in the
// scene (the directory one of the five names, a near miss or random:
// the ASSERT throws for real on the fake heap); the dialog's two strings
// random; the string members ours on the fake heap; the other callees
// recording stubs (GetChunk returns null or 24 random bytes in the scene;
// SetText records the text). One case in four makes the n-th stub throw a
// game exception (real Win32::ThrowOutOfMemory).
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::size_t kThis = 0x100;
constexpr std::size_t kDirArg = 0x2a00;
constexpr std::size_t kDirBuffer = 0x2a40;
constexpr std::size_t kNameArg = 0x2b00;
constexpr std::size_t kNameBuffer = 0x2b40;
constexpr std::size_t kChunkAt = 0x2c00;
constexpr std::size_t kMapAt = 0x2c40;
constexpr std::size_t kOldDirBuffer = 0x2d00;
constexpr std::size_t kOldNameBuffer = 0x2d80;

int g_stubCalls = 0;
int g_throwAt = -1;

void Step() {
    if (g_stubCalls++ == g_throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
}
std::uint32_t N(std::uintptr_t v) { return scene::Norm(static_cast<std::uint32_t>(v)); }

std::uint32_t Contents(const String* s) {
    std::uint32_t hash = 0x811c9dc5u ^ s->len;
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        hash = (hash ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
    }
    return hash;
}

std::uint32_t __fastcall GetChunkStub(std::uintptr_t self, void*, std::uint32_t id, std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kGetChunk), N(self), id, flag});
    Step();
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 4)) {
        return 0;
    }
    for (std::size_t i = 0; i < kChunkBytes; i += 4) {
        scene::Put32(kChunkAt + i, rng.Chance(1, 2) ? rng.Below(0x400) : rng.Next32());
    }
    return scene::SceneAt(kChunkAt);
}
std::uint32_t __fastcall Stub1(std::uintptr_t self, void*, std::uint32_t a) {
    scene::Log({static_cast<std::uint32_t>(kSetSelection), N(self), a});
    Step();
    return 0;
}
std::uint32_t __fastcall SetTextStub(std::uintptr_t self, void*, std::uint32_t text) {
    scene::Log({static_cast<std::uint32_t>(kSetText), N(self), N(text),
                Contents(reinterpret_cast<const String*>(static_cast<std::uintptr_t>(text)))});
    Step();
    return 0;
}
template <std::uint32_t Id>
std::uint32_t __fastcall Stub0(std::uintptr_t self, void*) {
    scene::Log({Id, N(self)});
    Step();
    return 0;
}
std::uint32_t __fastcall SelectStringStub(std::uintptr_t self, void*, std::uint32_t text, std::uint32_t exact) {
    scene::Log({static_cast<std::uint32_t>(kSelectString), N(self), N(text), exact});
    Step();
    return 0;
}

void PutChars(test::Rng& rng, std::size_t offset, std::size_t buffer, const char* chars, std::uint32_t length) {
    scene::PutString(rng, offset, buffer, length, 0);
    std::memcpy(scene::ScenePtr(buffer + 1), chars, length);
}

void PutDirectory(test::Rng& rng) {
    const String* names[] = {&g_mapDirSingle.get(), &g_mapDirMulti.get(), &g_mapDirUser.get(),
                             &g_mapDirSavedMulti.get()};
    const std::uint32_t pick = rng.Below(8);
    if (pick < 4) {
        const String& n = *names[pick];
        PutChars(rng, kDirArg, kDirBuffer, n.ptr, n.len);
    } else if (pick == 4) {
        if (rng.Chance(1, 2)) {
            scene::PutString(rng, kDirArg, kDirBuffer, 0, 0);
        } else {
            std::memset(scene::ScenePtr(kDirArg), 0, 16);
            *scene::ScenePtr(kDirArg) = static_cast<std::uint8_t>(rng.Next32());
        }
    } else if (pick == 5) {  // a near miss
        const String& n = *names[rng.Below(4)];
        PutChars(rng, kDirArg, kDirBuffer, n.ptr, n.len - 1);
    } else {
        scene::PutRandomString(rng, kDirArg, kDirBuffer);
    }
}

void Compare(test::Context& ctx, SetCurrentMapFn ours, int cases) {
    test::ScopedJump j1(kGetChunk, reinterpret_cast<const void*>(&GetChunkStub));
    test::ScopedJump j2(kSetSelection, reinterpret_cast<const void*>(&Stub1));
    test::ScopedJump j3(kSetText, reinterpret_cast<const void*>(&SetTextStub));
    test::ScopedJump j4(kFillMapList, reinterpret_cast<const void*>(&Stub0<kFillMapList>));
    test::ScopedJump j5(kUpdateTabs, reinterpret_cast<const void*>(&Stub0<kUpdateTabs>));
    test::ScopedJump j6(kSelectString, reinterpret_cast<const void*>(&SelectStringStub));
    test::ScopedJump j7(kOpenSelected, reinterpret_cast<const void*>(&Stub0<kOpenSelected>));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        PutDirectory(fill);
        scene::PutRandomString(fill, kNameArg, kNameBuffer);
        scene::PutRandomString(fill, kThis + kDirectory, kOldDirBuffer);
        scene::PutRandomString(fill, kThis + kName, kOldNameBuffer);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const auto* dir = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(scene::SceneAt(kDirArg)));
        const auto* name = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(scene::SceneAt(kNameArg)));
        const std::uintptr_t map = scene::SceneAt(kMapAt);
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(9)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            g_stubCalls = 0;
            g_throwAt = throwAt;
            Original_CMapSelectDialog_SetCurrentMap(self, nullptr, dir, name, map);
            return 0u;
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            g_stubCalls = 0;
            g_throwAt = throwAt;
            ours(self, nullptr, dir, name, map);
            return 0u;
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "SetCurrentMap", i)) {
            return;
        }
    }
}

// Wrong: the first dropdown without the base.
std::uint32_t __fastcall WrongSetCurrentMap(std::uintptr_t self, void* edx, const String* directory,
                                            const String* name, std::uintptr_t map) {
    const std::uint32_t result = CMapSelectDialog_SetCurrentMap(self, edx, directory, name, map);
    Dword(self, kChunkA) += 1;
    return result;
}

}  // namespace

S3RE_TEST(MapSelectSetCurrentMap_MatchOriginal) {
    Compare(ctx, &CMapSelectDialog_SetCurrentMap, 2000);
}

S3RE_TEST(MapSelectSetCurrentMap_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongSetCurrentMap, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
