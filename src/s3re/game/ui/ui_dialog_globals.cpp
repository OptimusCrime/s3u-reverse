// The dialog globals' teardown (Dirk\dialog.cpp, wip/dialog-r9; the globals
// in re/ui_classes.md "Dialog globals").
//
// Dialog::Shutdown (0x00416760; no arguments): for each index below the
//   length of the font vector g_dialogFontHandles (a Watcom pointer vector,
//   length re-read): DeleteObject (GDI32, through the import 0x65505c) of
//   its element, the index going through the inlined operator[] check
//   (in range: itself; a non-empty vector: clamped; an empty one, which
//   can't happen inside the loop: PtrVector::resize 0x429a00(1) when the
//   capacity is 0, then the vector's slot 1 with 0 and length 1, index 0).
//   Then the inlined clear(): filled = min(filled, 0), operator delete of
//   the block, data = capacity = length = 0. Last DeleteObject of the pen
//   g_dialogPen (not cleared). EAX = DeleteObject's.

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/globals.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;  // watcom::PtrVector::resize (ours)
constexpr std::uint32_t kLengthChangedSlot = 1;          // the vector's vtable slot (offset 4)

using Thiscall1 = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a);

VectorBase* Fonts() {
    return reinterpret_cast<VectorBase*>(&g_dialogFontHandles);
}

// The inlined operator[] check (see the header).
std::uint32_t CheckedIndex(VectorBase* fonts, std::int32_t index) {
    const auto last = static_cast<std::int32_t>(fonts->length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (fonts->length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (fonts->capacity == 0) {
        if (S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(fonts), nullptr,
                                                                  1) == 0) {
            return 0;
        }
        if (fonts->length > 1) {
            fonts->length = 1;
        }
    }
    const auto* vtable = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(fonts->vtable));
    reinterpret_cast<Thiscall1>(vtable[kLengthChangedSlot])(fonts, nullptr, 0);
    fonts->length = 1;
    return 0;
}

std::uint32_t DeleteGdiObject(std::uint32_t handle) {
    return static_cast<std::uint32_t>(
        g_importDeleteObject.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(handle))));
}

}  // namespace

using ShutdownFn = std::uint32_t(__cdecl*)();

// Purpose: Frees the dialog fonts and the pen when the UI shuts down.
std::uint32_t __cdecl Dialog_Shutdown() {
    VectorBase* fonts = Fonts();
    for (std::uint32_t i = 0; i < fonts->length; ++i) {
        const std::uint32_t index = CheckedIndex(fonts, static_cast<std::int32_t>(i));
        DeleteGdiObject(reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(fonts->data))[index]);
    }
    const std::int32_t filled = fonts->filled < 0 ? fonts->filled : 0;
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(fonts->data)));
    fonts->filled = filled;
    fonts->data = 0;
    fonts->capacity = 0;
    fonts->length = 0;
    return DeleteGdiObject(g_dialogPen);
}

S3RE_HOOK(0x00416760, Dialog_Shutdown, ShutdownFn, Original_Dialog_Shutdown, Dialog_Shutdown);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the real globals (saved and restored) set up per case: the vector
// with the kit's fake vtable, its data in the kit's buffer, small lengths
// (an empty vector too) and the pen random; DeleteObject's import slot,
// operator delete and the resize are recording stubs.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kData = 0x2000;
constexpr std::uint32_t kDeleteObjectId = 0xc0000300u;

std::uint32_t __stdcall DeleteObjectStub(std::uint32_t object) {
    const std::uint32_t args[1] = {object};
    return kit::Record(kDeleteObjectId, 0, args, 1, false);
}

struct Snapshot {
    std::uint32_t fonts[7];
    std::uint32_t pen;
};

Snapshot Save() {
    Snapshot s{};
    std::memcpy(s.fonts, &g_dialogFontHandles, sizeof(s.fonts));
    s.pen = g_dialogPen;
    return s;
}

void Restore(const Snapshot& s) {
    std::memcpy(&g_dialogFontHandles, s.fonts, sizeof(s.fonts));
    g_dialogPen.get() = s.pen;
}

void CompareShutdown(test::Context& ctx, ShutdownFn ours, int cases) {
    static std::uint8_t buffer[kit::kBytes], afterOriginal[kit::kBytes];
    const Snapshot saved = Save();
    kit::Stubs stubs;
    stubs.Cdecl<msvc6::kOperatorDelete, 1>().This<kPtrVectorResize, 1>();
    const auto stub = reinterpret_cast<std::uint32_t>(&DeleteObjectStub);
    const auto slot = reinterpret_cast<std::uintptr_t>(&g_importDeleteObject);
    test::PatchBytes(slot, &stub, 4);
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        Snapshot before{};
        auto prepare = [&] {
            test::Rng fill(seed);
            fill.Fill(buffer, kit::kBytes);
            kit::FakeVtable(buffer);
            const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(buffer));
            const std::uint32_t length = fill.Chance(1, 4) ? 0 : fill.Below(9);
            before.fonts[0] = base + static_cast<std::uint32_t>(kit::kVtable);
            before.fonts[1] = fill.Next32();
            before.fonts[2] = base + static_cast<std::uint32_t>(kData);
            before.fonts[3] = fill.Chance(1, 3) ? 0 : fill.Below(10);
            before.fonts[4] = static_cast<std::uint32_t>(fill.Range(-3, 9));
            before.fonts[5] = length;
            before.fonts[6] = fill.Next32();
            before.pen = fill.Next32();
            Restore(before);
        };
        prepare();
        const kit::Run a = kit::RunOn(buffer, nullptr, [&](std::uintptr_t) { return Original_Dialog_Shutdown(); });
        const Snapshot afterA = Save();
        std::memcpy(afterOriginal, buffer, kit::kBytes);
        prepare();
        const kit::Run b = kit::RunOn(buffer, nullptr, [&](std::uintptr_t) { return ours(); });
        const Snapshot afterB = Save();
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT(a.calls == b.calls) ||
            !S3RE_EXPECT_MEM_EQ(afterA.fonts, afterB.fonts, sizeof(afterA.fonts)) ||
            !S3RE_EXPECT_EQ(afterA.pen, afterB.pen) || !S3RE_EXPECT_MEM_EQ(afterOriginal, buffer, kit::kBytes)) {
            ctx.Fail(__FILE__, __LINE__, "  Shutdown case %d", i);
            break;
        }
    }
    test::UnpatchBytes(slot);
    Restore(saved);
}

std::uint32_t __cdecl WrongShutdown() {
    Fonts()->length = Fonts()->length > 0 ? Fonts()->length - 1 : 0;  // the last font is kept
    return Dialog_Shutdown();
}

}  // namespace

S3RE_TEST(UiDialogGlobals_MatchOriginal) {
    CompareShutdown(ctx, &Dialog_Shutdown, 1000);
}

S3RE_TEST(UiDialogGlobals_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareShutdown(probe, &WrongShutdown, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
