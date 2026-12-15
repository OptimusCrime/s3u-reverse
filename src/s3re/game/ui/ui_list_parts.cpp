// The constructors of CListView's columns and lines (Dirk\dialog.cpp,
// wip/dialog-r9). Both thiscall, EAX = this. Layouts in re/ui_classes.md.
//
// CListView::CColumn::CColumn (0x004274c0): (a, text, c, width, e) ret 0x14:
//   +0 = a, +4 = c, +8 = width, +0xc = e, +0x10..+0x1c = 0; then the
//   header: operator new(0x44) and CStaticText::CStaticText 0x41c3e0(&{0,
//   0, 10, 10}, text, font 0x25) (a null block gives 0), stored at +0x1c;
//   null: Win32::ThrowOutOfMemory 0x610960("lpHeading", dialog.cpp, 0x102d).
//   Then the header's slot 6 (SetFlag1F) with 1. If the constructor throws,
//   the block is freed (the compiler's unwind action; ours a __finally).
// CListView::CLine::CLine (0x004276d0): (a, b, flag) ret 0xc: +0 = a, +4 =
//   b, +8 = 0, the byte +0xc = flag, +0x10 = 0; then the line's group:
//   operator new(0xa0) and CScreenGroup::CScreenGroup 0x416c70(&{0, 0, 0,
//   0}, 1) at +0x10; null: ThrowOutOfMemory("lpGroup", dialog.cpp,
//   0x1079); then the group's element part (vbptr +4) slot 6 with 1.

#include "game/call.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/controls.cpp
std::uintptr_t __fastcall CScreenGroup_Construct(std::uintptr_t self, void*, const RECT* rect,
                                                 std::uint32_t mostDerived);
// ui/ui_static_text.cpp
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);

namespace {

constexpr std::uintptr_t kStaticTextConstruct = 0x0041c3e0;   // CStaticText::CStaticText (ours)
constexpr std::uintptr_t kScreenGroupConstruct = 0x00416c70;  // CScreenGroup::CScreenGroup (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;      // Win32::ThrowOutOfMemory (ours; never returns)

constexpr std::uint32_t kStaticTextBytes = 0x44;
constexpr std::uint32_t kScreenGroupBytes = 0xa0;
constexpr std::uint32_t kHeaderFont = 0x25;
constexpr LONG kHeaderSize = 10;  // the header's initial rect {0, 0, 10, 10}
constexpr std::uint32_t kHeadingLine = 0x102d;  // dialog.cpp line of the out-of-memory checks
constexpr std::uint32_t kGroupLine = 0x1079;

#pragma pack(push, 1)
struct CColumn {
    std::uint32_t unk00;       // 0x00 the first constructor argument
    std::uint32_t unk04;       // 0x04 the third
    std::uint32_t width;       // 0x08
    std::uint32_t unk0c;       // 0x0c the fifth
    std::uint32_t unk10[3];    // 0x10
    std::uint32_t header;      // 0x1c the CStaticText
};
static_assert(sizeof(CColumn) == 0x20);

struct CLine {
    std::uint32_t unk00;       // 0x00
    std::uint32_t unk04;       // 0x04
    std::uint32_t unk08;       // 0x08
    std::uint8_t flag;         // 0x0c
    std::uint8_t pad0d[3];
    std::uint32_t group;       // 0x10 the CScreenGroup holding the line's cells
};
static_assert(sizeof(CLine) == 0x14);
#pragma pack(pop)

using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

template <typename Fn>
Fn Slot(std::uintptr_t object, std::uint32_t slot) {
    const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(object);
    return reinterpret_cast<Fn>(vtable[slot / 4]);
}

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void ThrowOutOfMemory(const char* expression, std::uint32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(expression, texts::kDialogFile.c_str(), line);
}

// operator new(size) and a constructor run on the block (none: 0); the
// block is freed if the constructor throws.
using ConstructFn = std::uint32_t (*)(std::uint32_t block, const void* arguments);

std::uint32_t NewObject(std::uint32_t size, ConstructFn construct, const void* arguments) {
    const std::uint32_t block = AddressOf(msvc6::GameOperatorNew(size));
    if (block == 0) {
        return 0;
    }
    std::uint32_t object = 0;
    __try {
        object = construct(block, arguments);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
        }
    }
    return object;
}

struct HeaderArguments {
    RECT rect;
    std::uint32_t text;
};

std::uint32_t ConstructHeader(std::uint32_t block, const void* arguments) {
    const auto* a = static_cast<const HeaderArguments*>(arguments);
    return reinterpret_cast<std::uint32_t>(S3RE_CALL(kStaticTextConstruct, CStaticText_Construct)(
        reinterpret_cast<void*>(block), nullptr, reinterpret_cast<const RECT*>(AddressOf(&a->rect)),
        reinterpret_cast<const msvc6::String*>(a->text), kHeaderFont));
}

std::uint32_t ConstructGroup(std::uint32_t block, const void* arguments) {
    return S3RE_CALL(kScreenGroupConstruct, CScreenGroup_Construct)(
        block, nullptr, reinterpret_cast<const RECT*>(AddressOf(arguments)), 1);
}

}  // namespace

using ColumnConstructFn = CColumn*(__fastcall*)(CColumn* self, void* edx, std::uint32_t a, std::uint32_t text,
                                                std::uint32_t c, std::uint32_t width, std::uint32_t e);
using LineConstructFn = CLine*(__fastcall*)(CLine* self, void* edx, std::uint32_t a, std::uint32_t b,
                                            std::uint32_t flag);

// Purpose: Constructs a list view column and its header text.
CColumn* __fastcall CListView_CColumn_CColumn(CColumn* self, void*, std::uint32_t a, std::uint32_t text,
                                              std::uint32_t c, std::uint32_t width, std::uint32_t e) {
    self->unk00 = a;
    self->unk04 = c;
    self->width = width;
    self->unk0c = e;
    self->unk10[0] = 0;
    self->unk10[1] = 0;
    self->unk10[2] = 0;
    self->header = 0;
    const HeaderArguments arguments{{0, 0, kHeaderSize, kHeaderSize}, text};
    self->header = NewObject(kStaticTextBytes, &ConstructHeader, &arguments);
    if (self->header == 0) {
        ThrowOutOfMemory(texts::kLpHeading.c_str(), kHeadingLine);
    }
    Slot<Thiscall1>(self->header, ui::element_slot::kSetFlag1F)(self->header, nullptr, 1);
    return self;
}

// Purpose: Constructs a list view line and the group holding its cells.
CLine* __fastcall CListView_CLine_CLine(CLine* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t flag) {
    self->unk00 = a;
    self->unk04 = b;
    self->unk08 = 0;
    self->flag = static_cast<std::uint8_t>(flag);
    self->group = 0;
    const RECT rect{0, 0, 0, 0};
    self->group = NewObject(kScreenGroupBytes, &ConstructGroup, &rect);
    if (self->group == 0) {
        ThrowOutOfMemory(texts::kLpGroup.c_str(), kGroupLine);
    }
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(self->group + 4);
    const std::uintptr_t element = self->group + 4 + vbtable[1];
    Slot<Thiscall1>(element, ui::element_slot::kSetFlag1F)(element, nullptr, 1);
    return self;
}

S3RE_HOOK(0x004274c0, CListView_CColumn_CColumn, ColumnConstructFn, Original_CListView_CColumn_CColumn,
          CListView_CColumn_CColumn);
S3RE_HOOK(0x004276d0, CListView_CLine_CLine, LineConstructFn, Original_CListView_CLine_CLine, CListView_CLine_CLine);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis; operator new
// returns a block in the buffer; the constructors are recording stubs that
// make it a fake object (its vtable, or a vbptr to an element with the
// fake vtable) and return it. The out-of-memory path throws (emulator
// spec only).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kBlock = 0x2800;  // what operator new returns

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    if (call.callee == msvc6::kOperatorNew) {
        return base + static_cast<std::uint32_t>(kBlock);
    }
    if (call.callee == kStaticTextConstruct) {
        kit::FakeObject(reinterpret_cast<std::uint8_t*>(kit::Current().base), kBlock);
        return base + static_cast<std::uint32_t>(kBlock);
    }
    if (call.callee == kScreenGroupConstruct) {
        auto* b = reinterpret_cast<std::uint8_t*>(kit::Current().base);
        kit::VbPtr(b, kBlock + 4, 0x40, 0);
        return base + static_cast<std::uint32_t>(kBlock);
    }
    (void)raw;
    return hash;
}

struct Members {
    ColumnConstructFn column = &CListView_CColumn_CColumn;
    LineConstructFn line = &CListView_CLine_CLine;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<msvc6::kOperatorNew, 1>().This<kStaticTextConstruct, 3>().This<kScreenGroupConstruct, 2>();
    kit::Compare(
        ctx, "CColumn", cases, [](test::Rng&, std::uint8_t*) {},
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Next32(), text = r.Next32(), c = r.Next32(), w = r.Next32();
            return AddressOf(Original_CListView_CColumn_CColumn(reinterpret_cast<CColumn*>(base + kThis), nullptr, a,
                                                                text, c, w, r.Next32()));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Next32(), text = r.Next32(), c = r.Next32(), w = r.Next32();
            return AddressOf(ours.column(reinterpret_cast<CColumn*>(base + kThis), nullptr, a, text, c, w, r.Next32()));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "CLine", cases, [](test::Rng&, std::uint8_t*) {},
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Next32(), b = r.Next32();
            return AddressOf(
                Original_CListView_CLine_CLine(reinterpret_cast<CLine*>(base + kThis), nullptr, a, b, r.Next32()));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Next32(), b = r.Next32();
            return AddressOf(ours.line(reinterpret_cast<CLine*>(base + kThis), nullptr, a, b, r.Next32()));
        },
        0xffffffffu, &Effect);
}

CColumn* __fastcall WrongColumn(CColumn* self, void* edx, std::uint32_t a, std::uint32_t text, std::uint32_t c,
                                std::uint32_t width, std::uint32_t e) {
    return CListView_CColumn_CColumn(self, edx, a, text, width, c, e);  // c and width swapped
}
CLine* __fastcall WrongLine(CLine* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t flag) {
    return CListView_CLine_CLine(self, edx, a, b, flag != 0);  // the flag as a bool
}

}  // namespace

S3RE_TEST(UiListParts_MatchOriginal) {
    CompareAll(ctx, Members{}, 400);
}

S3RE_TEST(UiListParts_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 2; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.column = &WrongColumn;
        } else {
            wrong.line = &WrongLine;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong constructor %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
