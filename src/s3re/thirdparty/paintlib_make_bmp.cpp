// PaintLib's CPicDecoder::MakeBmp (libs-r11; re/picture_code.md):
//
//   0x005a4ba0 MakeBmp(CDataSource* source, CBmp* bitmap, int bppWanted)
//              thiscall, ret 0xc: stores the source (+4), the bitmap (+8),
//              no palette yet (+0xc), the wanted depth (+0x10) and the busy
//              flag (+0x14 = 1), calls the decoder's DoDecode (vtable slot
//              0xc), then frees the decoder's palette (operator delete, if
//              set; the pointer is left as it is) and clears the busy flag.
//              Its catch (...) does the same (busy flag first) and rethrows;
//              ours runs it in a __finally on the way out of a throw, which
//              differs only for an exception nobody catches (the original
//              would run it before the crash).
// EAX is not used by the callers (CPicDecoder::MakeBmpFromFile 0x5a4a00 and
// the lobby banner).

#include "thirdparty/paintlib_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <excpt.h>

namespace s3re::thirdparty {

void __fastcall CPicDecoder_MakeBmp(CPicDecoder* self, void* edx, CDataSource* source, CBmp* bitmap, std::int32_t bppWanted);

using MakeBmpFn = decltype(&CPicDecoder_MakeBmp);
S3RE_HOOK(0x005a4ba0, CPicDecoder_MakeBmp, MakeBmpFn, Original_CPicDecoder_MakeBmp, CPicDecoder_MakeBmp);

// Purpose: Decodes a picture from a data source into a bitmap (PaintLib;
// the lobby's banner PNG).
void CPicDecoder::MakeBmp(CDataSource* dataSource, CBmp* target, std::int32_t bppWanted) {
    bitmap = target;
    source = dataSource;
    palette = nullptr;
    dest_bpp = bppWanted;
    busy = 1;
    S3RE_TRY {
        DoDecode();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // the catch (...) 0x5a4c14
            busy = 0;
            if (palette != nullptr) {
                msvc6::GameOperatorDelete(palette);
            }
        }
    } S3RE_END;
    if (palette != nullptr) {
        msvc6::GameOperatorDelete(palette);
    }
    busy = 0;
}

void __fastcall CPicDecoder_MakeBmp(CPicDecoder* self, void* /*edx*/, CDataSource* source, CBmp* bitmap,
                                    std::int32_t bppWanted) {
    self->CPicDecoder::MakeBmp(source, bitmap, bppWanted);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a decoder with a fake vtable whose DoDecode allocates a palette
// (or not) and records what it saw; random fields before. Compared: every
// field after, and DoDecode's view of them.

namespace {

// The decoders' bytes: CPicDecoder members would run the real class's
// constructor and destructor (paintlib_layout.h).
struct FakeDecoder {
    msvc6::ObjectBytes<CPicDecoder> state;
    msvc6::ObjectBytes<CPicDecoder> seen;
    bool allocate;
};

void __fastcall FakeDoDecode(CPicDecoder* self, void* /*edx*/) {
    FakeDecoder* const decoder = reinterpret_cast<FakeDecoder*>(self);
    std::memcpy(decoder->seen.bytes, self, sizeof(decoder->seen.bytes));
    if (decoder->allocate) {
        self->palette = msvc6::GameOperatorNew(0x400);
    }
}

const std::uintptr_t kFakeVtable[4] = {0, 0, 0, reinterpret_cast<std::uintptr_t>(&FakeDoDecode)};

void CompareMakeBmp(test::Context& ctx, MakeBmpFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        FakeDecoder a;
        rng.Fill(&a, sizeof(a));
        msvc6::StoreVtableWord(a.state.get(), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kFakeVtable)));
        a.allocate = rng.Chance(1, 2);
        FakeDecoder b = a;
        auto* const source = reinterpret_cast<CDataSource*>(static_cast<std::uintptr_t>(rng.Next32()));
        auto* const bitmap = reinterpret_cast<CBmp*>(static_cast<std::uintptr_t>(rng.Next32()));
        const std::int32_t bpp = static_cast<std::int32_t>(rng.Next32());
        Original_CPicDecoder_MakeBmp(a.state.get(), nullptr, source, bitmap, bpp);
        candidate(b.state.get(), nullptr, source, bitmap, bpp);
        // The freed palette pointers differ (each run's own block): compare whether set.
        const bool palettesSet[2] = {a.state->palette != nullptr, b.state->palette != nullptr};
        a.state->palette = b.state->palette = nullptr;
        if (!S3RE_EXPECT_EQ(palettesSet[0], palettesSet[1]) || !S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return;
        }
    }
}

void __fastcall WrongMakeBmp(CPicDecoder* self, void* edx, CDataSource* source, CBmp* bitmap, std::int32_t bppWanted) {
    CPicDecoder_MakeBmp(self, edx, source, bitmap, bppWanted);
    self->busy = 1;  // wrong: still busy
}

}  // namespace

S3RE_TEST(PaintLibMakeBmp_MatchOriginal) {
    CompareMakeBmp(ctx, &CPicDecoder_MakeBmp, 2000);
}

S3RE_TEST(PaintLibMakeBmp_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareMakeBmp(probe, &WrongMakeBmp, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::thirdparty
