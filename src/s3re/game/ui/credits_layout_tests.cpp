// In-process tests of the credits text layout (credits_layout.cpp): the
// original (through its Original_ trampoline) and ours on identical copies
// of random scanners, layouts and piece chains; compared: results, every
// field, and texts by contents (blocks from the game's heap have different
// addresses in the two runs). AddToken runs with a real memory DC, so the
// original TextStueck::Measure measures real fonts in both runs.

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "system/files.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h).
void __cdecl HostCrt_Free(void* block);  // msvc6/host_crt_heap.cpp, naked
}  // namespace s3re::msvc6

namespace s3re::game::credits {

using ScannerConstructFn = Scanner*(__fastcall*)(Scanner* self, void* edx, FileData** source);
using NextTokenFn = std::uint32_t(__fastcall*)(Scanner* self, void* edx);
using EntityFn = char(__stdcall*)(const char* token, std::uint32_t length);
using SameFontFn = std::uint32_t(__fastcall*)(const TextStyle* self, void* edx, const TextStyle* other);
using LayoutFn = void(__fastcall*)(TextLayout* self, void* edx);
using PieceOwnedFn = void(__fastcall*)(TextLayout* self, void* edx, TextPiece** owned);
using AddTokenFn = void(__fastcall*)(TextLayout* self, void* edx, const char* token, std::uint32_t length, void* dc,
                                     std::int32_t width, std::int32_t height);
using ObjectFn = void*(__fastcall*)(void* self, void* edx);
using TickFn = void(__fastcall*)(Scroller* self, void* edx, std::int32_t now);
using ScrollerConstructFn = Scroller*(__fastcall*)(Scroller* self, void* edx, TextLayout* layout,
                                                   std::int32_t interval);

extern NextTokenFn Original_Credits_Scanner_NextToken;
extern EntityFn Original_Credits_DecodeEntity;
extern SameFontFn Original_Credits_TextStyle_SameFont;
extern LayoutFn Original_Credits_TextLayout_NewLine;
extern LayoutFn Original_Credits_TextLayout_AlignBaseline;
extern PieceOwnedFn Original_Credits_TextLayout_AppendPiece;
extern AddTokenFn Original_Credits_TextLayout_AddToken;
extern TickFn Original_Credits_Scroller_Tick;
extern ScrollerConstructFn Original_Credits_Scroller_Construct;
using FileDataConstructFn = FileData*(__fastcall*)(FileData* self, void* edx, const char* name);
using LoadFn = std::uint32_t(__fastcall*)(CreditsText* self, void* edx, const char* file, void* dc, std::int32_t width,
                                          std::int32_t height);
extern FileDataConstructFn Original_Credits_FileData_Construct;
extern LoadFn Original_Credits_CreditsText_Load;
s3re::game::credits::FileData* __fastcall Credits_FileData_Construct(FileData* self, void* edx, const char* name);
std::uint32_t __fastcall Credits_CreditsText_Load(CreditsText* self, void* edx, const char* file, void* dc,
                                                  std::int32_t width, std::int32_t height);

std::uint32_t __fastcall Credits_Scanner_NextToken(Scanner* self, void* edx);
char __stdcall Credits_DecodeEntity(const char* token, std::uint32_t length);
std::uint32_t __fastcall Credits_TextStyle_SameFont(const TextStyle* self, void* edx, const TextStyle* other);
void __fastcall Credits_TextLayout_NewLine(TextLayout* self, void* edx);
void __fastcall Credits_TextLayout_AlignBaseline(TextLayout* self, void* edx);
void __fastcall Credits_TextLayout_AppendPiece(TextLayout* self, void* edx, TextPiece** owned);
void __fastcall Credits_TextLayout_AddToken(TextLayout* self, void* edx, const char* token, std::uint32_t length,
                                            void* dc, std::int32_t width, std::int32_t height);
void* __fastcall Credits_TextLayout_Construct(s3re::game::credits::TextLayout* self, void* edx);
extern decltype(&Credits_TextLayout_Construct) Original_Credits_TextLayout_Construct;
void __fastcall Credits_Scroller_Tick(Scroller* self, void* edx, std::int32_t now);
Scroller* __fastcall Credits_Scroller_Construct(Scroller* self, void* edx, TextLayout* layout, std::int32_t interval);
void* __fastcall Credits_TextStueck_Destroy(s3re::game::credits::TextPiece* self, void* edx);
extern decltype(&Credits_TextStueck_Destroy) Original_Credits_TextStueck_Destroy;

namespace {

const char* const kTokens[] = {
    "<BODY>", "<BR>", "<P>", "<B>", "</B>", "<I>", "</I>", "<U>", "</U>", "<SUB>", "</SUB>", "<H2>", "</H2>", "<H3>",
    "</H3>", "<H1>", "</H1>", "<RED>", "<GREEN>", "<BLUE>", "<YELLOW>", "<ORANGE>", "<WHITE>", "<BLACK>",
    "<HANDSCHRIFT>", "<DRUCKSCHRIFT>", "</BODY>", "<MITTE>", "<LINKS-MITTE>", "<CENTER>", "</CENTER>",
    "<MAX-10-FRAMES>", "<MAX-15-FRAMES>", "<MAX-20-FRAMES>", "<MAX-30-FRAMES>", "<MAX-40-FRAMES>",
    "<MAX-60-FRAMES>", "<MAX-80-FRAMES>", "<MAX-IMAL-FRAMES>", "<LEFT=40>", "<LEFT=-5>", "<LEFT=", "&uuml;",
    "&lt;", "&nbsp;", "&x;", "&Auml;", "&ouml;", "\n", "\r", " ", "  ", "\t", "Siedler", "Blue", "Byte", "a", "Gr\xfc\xdf",
    "<BOD", "<b>", "Siedlerrrrrrrrrr"};
constexpr std::size_t kTokenCount = sizeof(kTokens) / sizeof(kTokens[0]);

// ---- scanner

void CompareScanner(test::Context& ctx, NextTokenFn candidate, int cases) {
    const char* const parts[] = {" ", "  ", "\t", "\r\n", "\n", "<B>", "<LEFT=4", "&uuml;", "&amp", "Wort", "a<b",
                                 "x&y", "\x80\xff", "<", "&", ";", ">"};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::string text;
        const int count = 1 + static_cast<int>(rng.Below(12));
        for (int k = 0; k < count; ++k) {
            text += parts[rng.Below(17)];
        }
        const std::size_t start = rng.Below(static_cast<std::uint32_t>(std::min<std::size_t>(4, text.size()) + 1));
        Scanner a{};
        a.cursor = text.data() + start;
        a.end = text.data() + text.size() - (rng.Chance(1, 3) ? std::min<std::size_t>(text.size() - start, rng.Below(3)) : 0);
        for (int step = 0; step < 6; ++step) {
            Scanner b = a;
            const std::uint32_t ra = Original_Credits_Scanner_NextToken(&a, nullptr) & 0xFF;
            const std::uint32_t rb = candidate(&b, nullptr) & 0xFF;
            if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a))) {
                ctx.Fail(__FILE__, __LINE__, "  case %d step %d: \"%s\" from %u", i, step, text.c_str(),
                         static_cast<unsigned>(start));
                return;
            }
            if (ra == 0) {
                break;
            }
        }
    }
}

std::uint32_t __fastcall WrongNextToken(Scanner* self, void* edx) {
    const std::uint32_t r = Credits_Scanner_NextToken(self, edx);
    if (self->tokenLength > 1) {
        --self->tokenLength;  // wrong
    }
    return r;
}

// ---- entities, fonts, scroller

void CompareSmall(test::Context& ctx, EntityFn entity, SameFontFn sameFont, TickFn tick, int cases) {
    const char* const entities[] = {"&lt;", "&uuml;", "&auml;", "&ouml;", "&Uuml;", "&Auml;", "&Ouml;", "&nbsp;",
                                    "&amp;", "&uuml", "&lt;;", ""};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const char* token = entities[rng.Below(12)];
        std::uint32_t length = static_cast<std::uint32_t>(std::strlen(token));
        if (rng.Chance(1, 8) && length > 0) {
            length += rng.Chance(1, 2) ? 1 : static_cast<std::uint32_t>(-1);
        }
        if (!S3RE_EXPECT_EQ(Original_Credits_DecodeEntity(token, length), entity(token, length))) {
            ctx.Fail(__FILE__, __LINE__, "  entity case %d: \"%s\" %u", i, token, length);
            return;
        }
        TextStyle a{}, b{};
        a.face = rng.Chance(1, 2) ? texts::kArial.c_str() : texts::kTimesNewRoman.c_str();
        a.flags = rng.Below(8);
        a.height = static_cast<std::int32_t>(rng.Below(4)) * 12;
        b = a;
        if (rng.Chance(1, 2)) {
            switch (rng.Below(4)) {
            case 0: b.face = texts::kArial.c_str() == a.face ? texts::kTimesNewRoman.c_str() : texts::kArial.c_str(); break;
            case 1: b.flags ^= 1u << rng.Below(3); break;
            case 2: b.height += 1; break;
            default: b.color = rng.Next32(); break;  // not compared
            }
        }
        if (!S3RE_EXPECT_EQ(Original_Credits_TextStyle_SameFont(&a, nullptr, &b), sameFont(&a, nullptr, &b))) {
            ctx.Fail(__FILE__, __LINE__, "  font case %d", i);
            return;
        }
        TextPiece last{};
        last.y = rng.Range(-100, 3000);
        last.height = rng.Range(0, 60);
        TextLayout layout{};
        layout.tail = &last;
        const double bottom = static_cast<double>(last.y + last.height);
        const double offsets[] = {-bottom, -bottom - 0.5, -bottom + 0.5, -bottom - 1.0, 0.0, -1e9, 12.25};
        msvc6::ObjectBytes<Scroller> sa{};
        sa->layout = &layout;
        sa->offset = offsets[rng.Below(7)];
        sa->speed = rng.Chance(1, 2) ? -1.0 : -0.5;
        msvc6::ObjectBytes<Scroller> sb = sa;
        Original_Credits_Scroller_Tick(sa.get(), nullptr, 0);
        tick(sb.get(), nullptr, 0);
        if (!S3RE_EXPECT_MEM_EQ(&sa, &sb, sizeof(sa))) {
            ctx.Fail(__FILE__, __LINE__, "  tick case %d", i);
            return;
        }
    }
}

void __fastcall WrongTick(Scroller* self, void* /*edx*/, std::int32_t /*now*/) {
    self->offset = self->speed + self->offset;  // wrong: never wraps
}

// ---- layouts: a chain of pieces with texts from the game's heap

struct Chain {
    TextLayout layout{};
    std::vector<TextPiece*> pieces;  // [0] is the head
};

char* HeapText(const char* text) {
    char* copy = static_cast<char*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(std::strlen(text) + 1)));
    std::strcpy(copy, text);
    return copy;
}

void MakeChain(test::Rng& rng, Chain& a, Chain& b, int count) {
    TextLayout layout{};
    rng.Fill(&layout, sizeof(layout));
    layout.current.face = rng.Chance(1, 2) ? texts::kArial.c_str() : texts::kTimesNewRoman.c_str();
    layout.defaults.face = texts::kTimesNewRoman.c_str();
    layout.current.height = 24;
    layout.defaults.height = 24;
    layout.inBody = static_cast<std::uint8_t>(rng.Chance(3, 4));
    layout.centering = static_cast<std::uint8_t>(rng.Chance(1, 4));
    layout.noMerge = static_cast<std::uint8_t>(rng.Chance(1, 4));
    layout.x = rng.Range(-20, 640);
    layout.y = rng.Range(0, 640);
    layout.lineHeight = rng.Range(0, 40);
    layout.lineAscent = rng.Range(0, 40);
    layout.indent = rng.Range(-10, 300);
    for (Chain* chain : {&a, &b}) {
        chain->layout = layout;
        chain->pieces.clear();
    }
    std::vector<TextPiece> templates(count + 1);
    for (TextPiece& piece : templates) {
        rng.Fill(&piece, sizeof(piece));
        piece.style.face = layout.current.face;
        piece.style.height = 24;
        piece.style.flags = rng.Below(2);
        piece.y = layout.y;
        piece.ascent = rng.Range(0, 30);
    }
    const int lineStart = static_cast<int>(rng.Below(static_cast<std::uint32_t>(count + 1)));
    for (Chain* chain : {&a, &b}) {
        for (int k = 0; k <= count; ++k) {
            TextPiece* piece = static_cast<TextPiece*>(msvc6::GameOperatorNew(sizeof(TextPiece)));
            *piece = templates[k];
            piece->text = HeapText(k == 0 ? "" : kTokens[(k * 7) % kTokenCount]);
            piece->next = nullptr;
            if (k > 0) {
                chain->pieces.back()->next = piece;
            }
            chain->pieces.push_back(piece);
        }
        chain->layout.head = chain->pieces.front();
        chain->layout.tail = chain->pieces.back();
        chain->layout.lineStart = chain->pieces[lineStart];
    }
}

void FreeChain(Chain& chain) {
    if (chain.layout.head != nullptr) {
        Original_Credits_TextStueck_Destroy(chain.layout.head, nullptr);
        msvc6::GameOperatorDelete(chain.layout.head);
    }
    chain.layout.head = nullptr;
}

// Compares the layouts' fields (pointers as positions in the chain) and
// every piece's fields and text.
bool SameLayout(test::Context& ctx, const Chain& a, const Chain& b) {
    auto index = [](const TextLayout& layout, const TextPiece* target) {
        int k = 0;
        for (const TextPiece* p = layout.head; p != nullptr; p = p->next, ++k) {
            if (p == target) {
                return k;
            }
        }
        return target == nullptr ? -1 : -2;
    };
    bool same = S3RE_EXPECT_EQ(index(a.layout, a.layout.tail), index(b.layout, b.layout.tail));
    same &= S3RE_EXPECT_EQ(index(a.layout, a.layout.lineStart), index(b.layout, b.layout.lineStart));
    same &= S3RE_EXPECT_MEM_EQ(reinterpret_cast<const std::uint8_t*>(&a.layout) + 0xc,
                               reinterpret_cast<const std::uint8_t*>(&b.layout) + 0xc, sizeof(TextLayout) - 0xc);
    const TextPiece* p = a.layout.head;
    const TextPiece* q = b.layout.head;
    for (; same && p != nullptr && q != nullptr; p = p->next, q = q->next) {
        same &= S3RE_EXPECT_MEM_EQ(reinterpret_cast<const std::uint8_t*>(p) + 8,
                                   reinterpret_cast<const std::uint8_t*>(q) + 8, sizeof(TextPiece) - 8);
        same &= S3RE_EXPECT_EQ(p->text == nullptr, q->text == nullptr);
        if (same && p->text != nullptr) {
            same &= S3RE_EXPECT_EQ(std::string(p->text), std::string(q->text));
            if (!same) {
                ctx.Fail(__FILE__, __LINE__, "  texts \"%s\" / \"%s\"", p->text, q->text);
            }
        }
    }
    same &= S3RE_EXPECT_EQ(p == nullptr, q == nullptr);
    return same;
}

struct LayoutOps {
    LayoutFn newLine, alignBaseline;
    PieceOwnedFn appendPiece;
    AddTokenFn addToken;
};

void CompareLayouts(test::Context& ctx, const LayoutOps& candidate, int cases) {
    const LayoutOps original{Original_Credits_TextLayout_NewLine, Original_Credits_TextLayout_AlignBaseline,
                             Original_Credits_TextLayout_AppendPiece, Original_Credits_TextLayout_AddToken};
    HDC dc = CreateCompatibleDC(nullptr);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        Chain a, b;
        MakeChain(rng, a, b, static_cast<int>(rng.Below(5)));
        const int op = static_cast<int>(rng.Below(4));
        const std::int32_t width = rng.Chance(3, 4) ? 640 : rng.Range(-100, 1200);
        // At most 8 words of at most 16 bytes: a merged text stays below the
        // 160-byte limit (more throws).
        const int steps = op == 3 ? 1 + static_cast<int>(rng.Below(8)) : 1;
        bool same = true;
        for (int step = 0; step < steps && same; ++step) {
            const char* token = kTokens[rng.Below(static_cast<std::uint32_t>(kTokenCount))];
            const std::uint32_t length = static_cast<std::uint32_t>(std::strlen(token));
            TextPiece* added[2] = {};
            if (op == 2) {
                // A piece like the tail (merge) or not.
                const char* const addedText = rng.Chance(1, 2) ? "Byte" : "";
                for (int k = 0; k < 2; ++k) {
                    Chain& chain = k == 0 ? a : b;
                    added[k] = static_cast<TextPiece*>(msvc6::GameOperatorNew(sizeof(TextPiece)));
                    *added[k] = *chain.layout.tail;
                    added[k]->next = nullptr;
                    added[k]->text = HeapText(addedText);
                }
                if (rng.Chance(1, 4)) {
                    added[0]->y += 1;
                    added[1]->y += 1;
                }
            }
            for (int k = 0; k < 2; ++k) {
                const LayoutOps& ops = k == 0 ? original : candidate;
                Chain& chain = k == 0 ? a : b;
                switch (op) {
                case 0: ops.newLine(&chain.layout, nullptr); break;
                case 1: ops.alignBaseline(&chain.layout, nullptr); break;
                case 2:
                    ops.appendPiece(&chain.layout, nullptr, &added[k]);
                    if (added[k] != nullptr) {  // merged: still the caller's
                        Original_Credits_TextStueck_Destroy(added[k], nullptr);
                        msvc6::GameOperatorDelete(added[k]);
                    }
                    break;
                default: ops.addToken(&chain.layout, nullptr, token, length, dc, width, 0); break;
                }
            }
            same = SameLayout(ctx, a, b);
            if (!same) {
                ctx.Fail(__FILE__, __LINE__, "  case %d op %d step %d token \"%s\"", i, op, step, token);
            }
        }
        FreeChain(a);
        FreeChain(b);
        if (!same) {
            break;
        }
    }
    DeleteDC(dc);
}

void __fastcall WrongAlignBaseline(TextLayout* self, void* /*edx*/) {
    for (TextPiece* piece = self->lineStart->next; piece != nullptr; piece = piece->next) {
        piece->y = self->lineAscent + self->y;  // wrong: ascent ignored
    }
}

// ---- constructors

void CompareConstructors(test::Context& ctx, ObjectFn layoutConstruct, ScrollerConstructFn scrollerConstruct) {
    for (int i = 0; i < 50; ++i) {
        test::Rng& rng = ctx.rng();
        TextLayout a, b;
        rng.Fill(&a, sizeof(a));
        b = a;
        S3RE_EXPECT_EQ(Original_Credits_TextLayout_Construct(&a, nullptr), static_cast<void*>(&a));
        S3RE_EXPECT_EQ(layoutConstruct(&b, nullptr), static_cast<void*>(&b));
        S3RE_EXPECT_MEM_EQ(&a.head->style, &b.head->style, sizeof(TextStyle));  // the rest of the head stays uninitialized
        S3RE_EXPECT_MEM_EQ(reinterpret_cast<std::uint8_t*>(&a) + 0xc, reinterpret_cast<std::uint8_t*>(&b) + 0xc,
                           sizeof(a) - 0xc);
        S3RE_EXPECT(a.tail == a.head && a.lineStart == a.head && b.tail == b.head && b.lineStart == b.head);
        msvc6::ObjectBytes<Scroller> sa, sb;
        rng.Fill(&sa, sizeof(sa));
        sb = sa;
        const std::int32_t interval = rng.Range(0, 100);
        Original_Credits_Scroller_Construct(sa.get(), nullptr, &a, interval);
        scrollerConstruct(sb.get(), nullptr, &a, interval);
        sa->timer.owner = sb->timer.owner = nullptr;  // each points at itself
        if (!S3RE_EXPECT_MEM_EQ(&sa, &sb, sizeof(sa))) {
            ctx.Fail(__FILE__, __LINE__, "  scroller case %d", i);
        }
        for (TextLayout* layout : {&a, &b}) {
            Original_Credits_TextStueck_Destroy(layout->head, nullptr);
            msvc6::GameOperatorDelete(layout->head);
        }
    }
}

// ---- loading a file: FileData's constructor and CreditsText::Load on a
// temporary file of random credits text (tags, words, entities, blanks).

std::string RandomCreditsText(test::Rng& rng) {
    std::string text = rng.Chance(1, 8) ? "" : "<BODY>";
    const int count = static_cast<int>(rng.Below(60));
    for (int k = 0; k < count; ++k) {
        text += kTokens[rng.Below(static_cast<std::uint32_t>(kTokenCount))];
        if (rng.Chance(1, 2)) {
            text += rng.Chance(1, 3) ? "\n" : " ";
        }
    }
    return text;
}

void CompareLoading(test::Context& ctx, FileDataConstructFn fileData, LoadFn load, int cases) {
    char folder[MAX_PATH];
    GetTempPathA(sizeof(folder), folder);
    const std::string path = std::string(folder) + "s3re_credits_test_" + std::to_string(GetCurrentProcessId()) + ".txt";
    HDC dc = CreateCompatibleDC(nullptr);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const std::string text = RandomCreditsText(rng);
        HANDLE file = CreateFileA(path.c_str(), kFileWriteAccess, 0, nullptr, kFileCreateAlways, kFileNormal, nullptr);
        DWORD written = 0;
        WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
        CloseHandle(file);
        // FileData reads in text mode: both sides get the same bytes.
        FileData da{}, db{};
        Original_Credits_FileData_Construct(&da, nullptr, path.c_str());
        fileData(&db, nullptr, path.c_str());
        bool same = S3RE_EXPECT_EQ(da.size, db.size) && S3RE_EXPECT_MEM_EQ(da.bytes, db.bytes, da.size);
        S3RE_CALL(0x00621b7e, msvc6::HostCrt_Free)(da.bytes);  // the CRT's free
        S3RE_CALL(0x00621b7e, msvc6::HostCrt_Free)(db.bytes);
        // Load into two fresh texts.
        CreditsText ta{}, tb{};
        const std::int32_t width = rng.Chance(3, 4) ? 640 : rng.Range(100, 1200);
        for (CreditsText* t : {&ta, &tb}) {
            t->notLoaded = 1;
            Original_Credits_TextLayout_Construct(&t->layout, nullptr);
            // The head piece's position and size stay uninitialized heap bytes.
            std::memset(&t->layout.head->x, 0, offsetof(TextPiece, style) - offsetof(TextPiece, x));
        }
        const std::uint32_t ra = Original_Credits_CreditsText_Load(&ta, nullptr, path.c_str(), dc, width, 480) & 0xFF;
        const std::uint32_t rb = load(&tb, nullptr, path.c_str(), dc, width, 480) & 0xFF;
        same &= S3RE_EXPECT_EQ(ra, rb) && S3RE_EXPECT_EQ(ta.notLoaded, tb.notLoaded);
        Chain a, b;
        a.layout = ta.layout;
        b.layout = tb.layout;
        same &= SameLayout(ctx, a, b);
        same &= S3RE_EXPECT_EQ(ta.scroller != nullptr, tb.scroller != nullptr);
        if (same && ta.scroller != nullptr) {
            msvc6::ObjectBytes<Scroller> sa = msvc6::BytesOf(*ta.scroller), sb = msvc6::BytesOf(*tb.scroller);
            sa->layout = sb->layout = nullptr;
            sa->timer.owner = sb->timer.owner = nullptr;
            sa->timer.next = sb->timer.next = 0;  // not set by the timer's constructor
            same &= S3RE_EXPECT_MEM_EQ(&sa, &sb, offsetof(Scroller, pad26));  // the padding stays uninitialized
        }
        // A second Load does nothing and returns 0.
        same &= S3RE_EXPECT_EQ(Original_Credits_CreditsText_Load(&ta, nullptr, path.c_str(), dc, width, 480) & 0xFF,
                               load(&tb, nullptr, path.c_str(), dc, width, 480) & 0xFF);
        FreeChain(a);
        FreeChain(b);
        msvc6::GameOperatorDelete(ta.scroller);
        msvc6::GameOperatorDelete(tb.scroller);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: \"%s\"", i, text.c_str());
            break;
        }
    }
    DeleteDC(dc);
    DeleteFileA(path.c_str());
}

std::uint32_t __fastcall WrongLoad(CreditsText* self, void* edx, const char* file, void* dc, std::int32_t width,
                                   std::int32_t height) {
    return Credits_CreditsText_Load(self, edx, file, dc, width + 1, height);  // wrong: width
}

}  // namespace

S3RE_TEST(CreditsLoad_MatchOriginal) {
    CompareLoading(ctx, test::AnyFunction(&Credits_FileData_Construct), &Credits_CreditsText_Load, 300);
}

S3RE_TEST(CreditsLoad_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareLoading(probe, test::AnyFunction(&Credits_FileData_Construct), test::AnyFunction(&WrongLoad), 100);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(CreditsLayout_MatchOriginal) {
    CompareScanner(ctx, &Credits_Scanner_NextToken, 5000);
    CompareSmall(ctx, &Credits_DecodeEntity, &Credits_TextStyle_SameFont, &Credits_Scroller_Tick, 5000);
    CompareLayouts(ctx,
                   {&Credits_TextLayout_NewLine, &Credits_TextLayout_AlignBaseline, &Credits_TextLayout_AppendPiece,
                    &Credits_TextLayout_AddToken},
                   3000);
    CompareConstructors(ctx, test::AnyFunction(&Credits_TextLayout_Construct), &Credits_Scroller_Construct);
}

S3RE_TEST(CreditsLayout_ComparisonDetectsWrongImplementation) {
    test::Context scanner(ctx.name(), 1, /*quiet=*/true);
    CompareScanner(scanner, &WrongNextToken, 2000);
    S3RE_EXPECT(scanner.failures() > 0);
    test::Context small(ctx.name(), 1, /*quiet=*/true);
    CompareSmall(small, &Credits_DecodeEntity, &Credits_TextStyle_SameFont, &WrongTick, 2000);
    S3RE_EXPECT(small.failures() > 0);
    test::Context layout(ctx.name(), 1, /*quiet=*/true);
    CompareLayouts(layout,
                   {&Credits_TextLayout_NewLine, &WrongAlignBaseline, &Credits_TextLayout_AppendPiece,
                    &Credits_TextLayout_AddToken},
                   500);
    S3RE_EXPECT(layout.failures() > 0);
}

}  // namespace s3re::game::credits
