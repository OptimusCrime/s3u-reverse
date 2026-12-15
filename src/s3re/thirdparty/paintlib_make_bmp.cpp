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

#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <excpt.h>

namespace s3re::thirdparty {

namespace {

#pragma pack(push, 1)
}  // namespace

// CPicDecoder's fields while it decodes (paintlib.cpp has the class).
struct DecoderState {
    const std::uintptr_t* vtable;  // +0x00
    void* source;                  // +0x04 the CDataSource
    void* bitmap;                  // +0x08 the CBmp
    void* palette;                 // +0x0c allocated by DoDecode
    std::int32_t bppWanted;        // +0x10
    std::int32_t busy;             // +0x14
};

namespace {
#pragma pack(pop)
static_assert(offsetof(DecoderState, busy) == 0x14);

constexpr std::size_t kDoDecodeSlot = 0xc / 4;

using DoDecodeFn = void(__fastcall*)(DecoderState* self, void* edx);

}  // namespace

using MakeBmpFn = void(__fastcall*)(DecoderState* self, void* edx, void* source, void* bitmap, std::int32_t bppWanted);

void __fastcall CPicDecoder_MakeBmp(DecoderState* self, void* edx, void* source, void* bitmap, std::int32_t bppWanted);

S3RE_HOOK(0x005a4ba0, CPicDecoder_MakeBmp, MakeBmpFn, Original_CPicDecoder_MakeBmp, CPicDecoder_MakeBmp);

// Purpose: Decodes a picture from a data source into a bitmap (PaintLib;
// the lobby's banner PNG).
void __fastcall CPicDecoder_MakeBmp(DecoderState* self, void* /*edx*/, void* source, void* bitmap,
                                    std::int32_t bppWanted) {
    self->bitmap = bitmap;
    self->source = source;
    self->palette = nullptr;
    self->bppWanted = bppWanted;
    self->busy = 1;
    __try {
        reinterpret_cast<DoDecodeFn>(self->vtable[kDoDecodeSlot])(self, nullptr);
    } __finally {
        if (_abnormal_termination()) {  // the catch (...) 0x5a4c14
            self->busy = 0;
            if (self->palette != nullptr) {
                msvc6::GameOperatorDelete(self->palette);
            }
        }
    }
    if (self->palette != nullptr) {
        msvc6::GameOperatorDelete(self->palette);
    }
    self->busy = 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a decoder with a fake vtable whose DoDecode allocates a palette
// (or not) and records what it saw; random fields before. Compared: every
// field after, and DoDecode's view of them.

namespace {

struct FakeDecoder {
    DecoderState state;
    DecoderState seen;
    bool allocate;
};

void __fastcall FakeDoDecode(DecoderState* self, void* /*edx*/) {
    FakeDecoder* const decoder = reinterpret_cast<FakeDecoder*>(self);
    decoder->seen = *self;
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
        a.state.vtable = kFakeVtable;
        a.allocate = rng.Chance(1, 2);
        FakeDecoder b = a;
        void* const source = reinterpret_cast<void*>(static_cast<std::uintptr_t>(rng.Next32()));
        void* const bitmap = reinterpret_cast<void*>(static_cast<std::uintptr_t>(rng.Next32()));
        const std::int32_t bpp = static_cast<std::int32_t>(rng.Next32());
        Original_CPicDecoder_MakeBmp(&a.state, nullptr, source, bitmap, bpp);
        candidate(&b.state, nullptr, source, bitmap, bpp);
        // The freed palette pointers differ (each run's own block): compare whether set.
        const bool palettesSet[2] = {a.state.palette != nullptr, b.state.palette != nullptr};
        a.state.palette = b.state.palette = nullptr;
        if (!S3RE_EXPECT_EQ(palettesSet[0], palettesSet[1]) || !S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return;
        }
    }
}

void __fastcall WrongMakeBmp(DecoderState* self, void* edx, void* source, void* bitmap, std::int32_t bppWanted) {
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
