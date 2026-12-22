// In-process tests of the credits text's fonts and drawing
// (credits_fonts.cpp): the original and ours against scripted GDI calls
// (test/fake_gdi.h, credits and dialog calls on, no failures: the throwing
// paths are covered by the emulator specs), on identical copies of random
// styles, pieces, font caches and scrollers. Compared: the GDI call logs,
// the fields, and font handles through their holders (holders come from the
// game's heap at different addresses).

#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "test/fake_gdi.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::credits {

using CreateFontFn = void(__stdcall*)(TextStyle* style);
using AddFn = TextStyle*(__fastcall*)(TextStyle** head, void* edx, const TextStyle* style);
using MeasureFn = void(__fastcall*)(TextPiece* self, void* edx, void* dc);
using DrawFn = void(__fastcall*)(TextPiece* self, void* edx, void* dc, void** current);
using ScrollerDrawFn = void(__fastcall*)(Scroller* self, void* edx, void* dc, const std::int32_t* rect);

extern CreateFontFn Original_Credits_TextStyle_CreateFont;
extern AddFn Original_Credits_FontCache_Add;
extern MeasureFn Original_Credits_TextStueck_Measure;
extern DrawFn Original_Credits_TextStueck_Draw;
extern ScrollerDrawFn Original_Credits_Scroller_Draw;

void __stdcall Credits_TextStyle_CreateFont(TextStyle* style);
TextStyle* __fastcall Credits_FontCache_Add(TextStyle** head, void* edx, const TextStyle* style);
void __fastcall Credits_TextStueck_Measure(TextPiece* self, void* edx, void* dc);
void __fastcall Credits_TextStueck_Draw(TextPiece* self, void* edx, void* dc, void** current);
void __fastcall Credits_Scroller_Draw(Scroller* self, void* edx, void* dc, const std::int32_t* rect);

namespace {

// One call of the test with SEH around it: Measure and CreateFont throw a
// cmy::exceptions::Exception when a (fake) GDI call fails.
struct Call {
    int op;
    const struct FontOps* ops;
    TextStyle* style;
    TextStyle** head;
    TextStyle** entry;
    TextPiece* piece;
    void* dc;
    void** current;
    Scroller* scroller;
    const std::int32_t* rect;
};

void RunCall(Call* call);

bool Guarded(Call* call) {
    __try {
        RunCall(call);
        return false;
    } __except (GetExceptionCode() == 0xE06D7363 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return true;
    }
}

struct FontOps {
    CreateFontFn createFont;
    AddFn add;
    MeasureFn measure;
    DrawFn draw;
    ScrollerDrawFn scrollerDraw;
};

void RunCall(Call* call) {
    switch (call->op) {
    case 0: call->ops->createFont(call->style); break;
    case 1: *call->entry = call->ops->add(call->head, nullptr, call->style); break;
    case 2: call->ops->measure(call->piece, nullptr, call->dc); break;
    case 3: call->ops->draw(call->piece, nullptr, call->dc, call->current); break;
    default: call->ops->scrollerDraw(call->scroller, nullptr, call->dc, call->rect); break;
    }
}

TextStyle RandomStyle(test::Rng& rng) {
    TextStyle style{};
    style.face = rng.Chance(1, 2) ? texts::kArial.c_str() : texts::kTimesNewRoman.c_str();
    style.flags = rng.Below(8);
    style.height = static_cast<std::int32_t>(rng.Below(5)) * 12;
    style.color = rng.Next32();
    return style;
}

// A font cache of 0..4 entries (fonts are fake handles in heap holders);
// one often has `like`'s font.
std::vector<TextStyle*> MakeCache(test::Rng& rng, const TextStyle& like, std::vector<std::uint32_t>& fonts) {
    std::vector<TextStyle*> entries;
    const int count = static_cast<int>(rng.Below(5));
    for (int k = 0; k < count; ++k) {
        TextStyle style = rng.Chance(2, 5) ? like : RandomStyle(rng);
        fonts.push_back(rng.Next32() | 1);
        entries.push_back(new TextStyle(style));
    }
    return entries;
}

TextStyle* LinkCache(const std::vector<TextStyle*>& templates, const std::vector<std::uint32_t>& fonts,
                     std::vector<TextStyle*>& owned) {
    TextStyle* head = nullptr;
    for (std::size_t k = templates.size(); k-- > 0;) {
        TextStyle* entry = static_cast<TextStyle*>(msvc6::GameOperatorNew(sizeof(TextStyle)));
        *entry = *templates[k];
        entry->font = static_cast<void**>(msvc6::GameOperatorNew(sizeof(void*)));
        *entry->font = reinterpret_cast<void*>(static_cast<std::uintptr_t>(fonts[k]));
        entry->next = head;
        head = entry;
        owned.push_back(entry);
    }
    return head;
}

void FreeCache(TextStyle* head) {
    while (head != nullptr) {
        TextStyle* next = head->next;
        msvc6::GameOperatorDelete(head->font);
        msvc6::GameOperatorDelete(head);
        head = next;
    }
}

// Compares two caches entry by entry (styles, font handles).
bool SameCache(test::Context& ctx, const TextStyle* a, const TextStyle* b) {
    bool same = true;
    for (; same && a != nullptr && b != nullptr; a = a->next, b = b->next) {
        same &= S3RE_EXPECT_MEM_EQ(a, b, 0x10);
        same &= S3RE_EXPECT_EQ(*a->font, *b->font);
    }
    return same && S3RE_EXPECT_EQ(a == nullptr, b == nullptr);
}

void CompareFonts(test::Context& ctx, const FontOps& candidate, int cases) {
    const FontOps original{Original_Credits_TextStyle_CreateFont, Original_Credits_FontCache_Add,
                           Original_Credits_TextStueck_Measure, Original_Credits_TextStueck_Draw,
                           Original_Credits_Scroller_Draw};
    TextStyle*& globalCache = g_creditsFontCache.get();
    TextStyle* const savedCache = globalCache;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const int op = static_cast<int>(rng.Below(5));
        const std::uint64_t seed = rng.Next64();
        void* const dc = reinterpret_cast<void*>(static_cast<std::uintptr_t>(rng.Next32()));
        const TextStyle style = RandomStyle(rng);
        std::vector<std::uint32_t> fonts;
        std::vector<TextStyle*> templates = MakeCache(rng, style, fonts);
        // Pieces for Measure / Draw / Scroller::Draw.
        const int pieceCount = 1 + static_cast<int>(rng.Below(5));
        std::vector<TextPiece> pieces(pieceCount);
        std::vector<std::uint32_t> pieceFonts(pieceCount);
        const char* const words[] = {"Blue", "Byte", "", "Siedler 3"};
        for (int k = 0; k < pieceCount; ++k) {
            rng.Fill(&pieces[k], sizeof(TextPiece));
            pieces[k].style = rng.Chance(1, 2) ? style : RandomStyle(rng);
            pieces[k].text = const_cast<char*>(words[rng.Below(4)]);
            pieces[k].x = rng.Range(-100, 700);
            pieces[k].y = rng.Range(-100, 600);
            pieces[k].width = rng.Range(0, 300);
            pieces[k].height = rng.Range(0, 60);
            pieceFonts[k] = rng.Chance(1, 3) ? 0x1234 : rng.Next32();
        }
        const std::int32_t rect[4] = {rng.Range(-50, 100), rng.Range(-50, 300), rng.Range(0, 700), rng.Range(0, 500)};
        const double offsets[] = {0.0, -0.5, -1.0, -12.75, -300.25, 2.5, -1e10, 5e9};
        const double offset = offsets[rng.Below(8)];
        const void* const startCurrent = reinterpret_cast<void*>(rng.Chance(1, 2) ? 0x1234u : rng.Next32());

        std::vector<std::uint32_t> logs[2];
        std::vector<std::uint8_t> results[2];
        for (int k = 0; k < 2; ++k) {
            const FontOps& ops = k == 0 ? original : candidate;
            test::FakeGdi gdi(seed);
            gdi.EnableDialogCalls();
            gdi.EnableCreditsCalls();
            gdi.Install();
            std::vector<TextStyle*> owned;
            TextStyle* head = LinkCache(templates, fonts, owned);
            auto record = [&](const void* p, std::size_t n) {
                const auto* bytes = static_cast<const std::uint8_t*>(p);
                results[k].insert(results[k].end(), bytes, bytes + n);
            };
            // Piece copies with heap font holders.
            std::vector<TextPiece> copies = pieces;
            std::vector<void*> holders;
            for (int j = 0; j < pieceCount; ++j) {
                void** holder = static_cast<void**>(msvc6::GameOperatorNew(sizeof(void*)));
                *holder = reinterpret_cast<void*>(static_cast<std::uintptr_t>(pieceFonts[j]));
                copies[j].style.font = holder;
                copies[j].next = j + 1 < pieceCount ? &copies[j + 1] : nullptr;
                holders.push_back(holder);
            }
            TextStyle s = style;
            TextStyle* entry = nullptr;
            void* current = const_cast<void*>(startCurrent);
            TextPiece first{};
            first.next = &copies[0];
            TextLayout layout{};
            layout.head = &first;
            msvc6::ObjectBytes<Scroller> scroller{};
            scroller->layout = &layout;
            scroller->offset = offset;
            if (op == 2) {
                globalCache = head;
            }
            Call call{op, &ops, op == 0 ? &s : const_cast<TextStyle*>(&style), &head, &entry, &copies[0], dc,
                      &current, scroller.get(), rect};
            const bool threw = Guarded(&call);
            if (op == 2) {
                head = globalCache;
                globalCache = savedCache;
            }
            record(&threw, sizeof(threw));
            switch (op) {
            case 0:
                record(&s, 0x10);
                if (!threw) {
                    record(s.font, sizeof(void*));
                }
                msvc6::GameOperatorDelete(s.font);
                break;
            case 1: {
                const bool front = entry == head;
                record(&front, sizeof(front));
                break;
            }
            case 2:
                record(&copies[0].width, 12);
                record(copies[0].style.font, sizeof(void*));  // the font handle
                break;
            case 3:
                record(&current, sizeof(current));
                break;
            default:
                for (const TextPiece& piece : copies) {
                    record(&piece.y, sizeof(piece.y));
                }
                break;
            }
            if (op <= 2) {
                // The cache after the call, by contents.
                for (const TextStyle* e = head; e != nullptr; e = e->next) {
                    record(e, 0x10);
                    record(e->font, sizeof(void*));
                }
            }
            gdi.Uninstall();
            logs[k] = gdi.log();
            FreeCache(head);
            for (void* holder : holders) {
                msvc6::GameOperatorDelete(holder);
            }
        }
        for (TextStyle* t : templates) {
            delete t;
        }
        if (!S3RE_EXPECT(logs[0] == logs[1]) || !S3RE_EXPECT(results[0] == results[1])) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d", i, op);
            break;
        }
    }
    globalCache = savedCache;
}

void __fastcall WrongDraw(TextPiece* self, void* edx, void* dc, void** current) {
    ++self->x;  // wrong: one pixel to the right
    Credits_TextStueck_Draw(self, edx, dc, current);
    --self->x;
}

}  // namespace

S3RE_TEST(CreditsFonts_MatchOriginal) {
    CompareFonts(ctx,
                 {&Credits_TextStyle_CreateFont, &Credits_FontCache_Add, &Credits_TextStueck_Measure,
                  &Credits_TextStueck_Draw, &Credits_Scroller_Draw},
                 5000);
}

S3RE_TEST(CreditsFonts_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFonts(probe,
                 {&Credits_TextStyle_CreateFont, &Credits_FontCache_Add, &Credits_TextStueck_Measure, &WrongDraw,
                  &Credits_Scroller_Draw},
                 2000);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game::credits
