// The Watcom vector of DirectX::CRunningSession (0x60-byte elements: 0x50
// bytes of session description, then an MSVC 6 string at +0x50), as
// Dirk\MenuNetThread.cpp instantiates it (wip/neta-r17; the session list of
// CMenuSharedData +0x34). thiscall.
//
// WCBareVectorBase<CRunningSession>::resize (0x00463510; was Menu_sub_463510)
//   (n) ret 4: keep = filled when filled < n (signed), else n; for n > 0
//   (unsigned) a block of n * 0x60 bytes from operator new (none: the
//   library's empty error hook 0x59f200, left out, and EAX 0, nothing
//   changed); the first `keep` elements copy-constructed into it (each
//   destination null-checked: its 0x50 bytes copied, its string's allocator
//   byte the low byte of n (the empty allocator shares n's stack slot), the
//   string emptied, then assign(x, 0, 0xffffffff) 0x401d60). Then every
//   `filled` old element (filled re-read) loses its string inline (the
//   destructor: a shared buffer is first split, inlined as _Tidy(true)
//   0x402170 and assign(old text, strlen) 0x4021c0; erase(0, npos): memmove
//   0x61e860 and _Grow(len - n, 0) 0x401f80, on success the length and the
//   terminator written; the buffer released (an unshared or frozen one
//   freed, else its count decremented); the fields zeroed), the old block
//   freed (also when null), filled = keep, data = the new block (null for
//   n = 0), capacity = n. EAX = 1.
// WCBareVectorBase<CRunningSession>::CopyPart (0x00463dd0; was
//   Menu_sub_463dd0) (const vector* from) ret 4: the base part of the
//   assignment (RunningSessionVector_Assign 0x463b80 does the rest): +4,
//   filled and capacity copied; capacity <= 0 (signed): data = 0, EAX =
//   the capacity; else a block of capacity * 0x60 bytes (none: filled =
//   capacity = 0, the empty error hook left out, EAX 0); the `filled`
//   elements (filled re-read; each destination null-checked) copy-
//   constructed: 0x50 bytes copied, the string built by the inlined
//   string(const string&) (allocator byte: the low byte of `from`, which
//   shares the empty allocator's stack slot; emptied; then for a non-empty
//   source whose count is below 0xfe the buffer shared (count + 1, the
//   fields copied), else _Grow(len, 1) 0x401f80 and on success the text
//   copied and _Eos(len) 0x401f60; a source without a buffer reads the
//   static empty string 0x6553a0). EAX: filled as last read (the loop's
//   bound).

#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {

namespace {

using msvc6::String;

constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // assign(x, pos, n)
constexpr std::uintptr_t kStringTidy = 0x00402170;          // _Tidy(built)
constexpr std::uintptr_t kStringAssignChars = 0x004021c0;   // assign(s, n)
constexpr std::uintptr_t kStringGrow = 0x00401f80;          // _Grow(n, trim) (AL)
constexpr std::uintptr_t kMemmove = 0x0061e860;             // memmove (cdecl)
constexpr std::uintptr_t kStringEos = 0x00401f60;           // _Eos(n)
constexpr std::uint8_t kShareLimit = 0xfe;                  // counts from here on are not shared
constexpr std::uint32_t kElementBytes = 0x60;
constexpr std::uint32_t kDescriptionBytes = 0x50;
constexpr std::uint32_t kCopyAll = 0xffffffff;  // the length the element copy passes
constexpr std::uint8_t kFrozen = 0xff;

struct RunningSession {
    std::uint8_t description[kDescriptionBytes];
    String name;
};
static_assert(sizeof(RunningSession) == kElementBytes);

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using MemmoveFn = void*(__cdecl*)(void*, const void*, std::uint32_t);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
RunningSession* Element(std::uint32_t data, std::int32_t i) {
    return reinterpret_cast<RunningSession*>(static_cast<std::uintptr_t>(data) +
                                             static_cast<std::uint32_t>(i) * kElementBytes);
}

// The inlined ~CRunningSession: its string destroyed (0x463603..0x4636cb).
void DestroyName(String* s) {
    const std::uint32_t npos = msvc6::detail::Npos();
    char* const old = s->ptr;
    if (old != nullptr) {
        const std::uint8_t count = static_cast<std::uint8_t>(old[-1]);
        if (count != 0 && count != kFrozen) {  // shared: split (inlined _Split)
            reinterpret_cast<Member1>(kStringTidy)(Word(s), nullptr, 1);
            reinterpret_cast<Member2>(kStringAssignChars)(Word(s), nullptr, Word(old), msvc6::detail::Length(old));
        }
    }
    const std::uint32_t n = s->len < npos ? s->len : npos;  // erase(0, npos)
    if (n > 0) {
        reinterpret_cast<MemmoveFn>(kMemmove)(s->ptr, s->ptr + n, s->len - n);
        const std::uint32_t rest = s->len - n;
        if (reinterpret_cast<Member2>(kStringGrow)(Word(s), nullptr, rest, 0) & 0xff) {
            s->len = rest;
            s->ptr[rest] = 0;
        }
    }
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

}  // namespace

std::uint32_t __fastcall RunningSessionVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall RunningSessionVector_CopyPart(VectorBase* self, void* edx, const VectorBase* from);
using ResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using CopyPartFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const VectorBase* from);
S3RE_HOOK(0x00463510, RunningSessionVector_BareResize, ResizeFn, Original_RunningSessionVector_BareResize,
          RunningSessionVector_BareResize);
S3RE_HOOK(0x00463dd0, RunningSessionVector_CopyPart, CopyPartFn, Original_RunningSessionVector_CopyPart,
          RunningSessionVector_CopyPart);

namespace {

// The inlined string(const string& x) (0x463e72..0x463f74), the destination
// a fresh element (never x itself).
void CopyName(String* to, const String* x, std::uint8_t allocator) {
    to->allocator = allocator;
    to->ptr = nullptr;
    to->len = 0;
    to->res = 0;
    const std::uint32_t n = x->len;
    const char* const text = msvc6::detail::CStr(x);
    if (n != 0 && static_cast<std::uint8_t>(text[-1]) < kShareLimit) {
        to->ptr = const_cast<char*>(text);
        to->len = x->len;
        to->res = x->res;
        ++reinterpret_cast<std::uint8_t*>(to->ptr)[-1];
        return;
    }
    if (reinterpret_cast<Member2>(kStringGrow)(Word(to), nullptr, n, 1) & 0xff) {
        std::memcpy(to->ptr, text, n);
        reinterpret_cast<Member1>(kStringEos)(Word(to), nullptr, n);
    }
}

}  // namespace

// Purpose: Resizes the multiplayer menu's list of found network sessions
// (emptied with 0 whenever the list is reset).
std::uint32_t __fastcall RunningSessionVector_BareResize(VectorBase* self, void*, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint32_t block = 0;
    if (n != 0) {
        block = Word(msvc6::GameOperatorNew(n * kElementBytes));
        if (block == 0) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            RunningSession* const to = Element(block, i);
            if (to == nullptr) {
                continue;
            }
            const RunningSession* const from = Element(self->data, i);
            std::memcpy(to->description, from->description, kDescriptionBytes);
            to->name.allocator = static_cast<std::uint8_t>(n);
            to->name.ptr = nullptr;
            to->name.len = 0;
            to->name.res = 0;
            reinterpret_cast<Member3>(kStringAssignSubstr)(Word(&to->name), nullptr, Word(&from->name), 0, kCopyAll);
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyName(&Element(self->data, i)->name);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->data)));
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// Purpose: Copies the multiplayer menu's session list (the element part of
// the list's assignment).
std::uint32_t __fastcall RunningSessionVector_CopyPart(VectorBase* self, void*, const VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return self->capacity;
    }
    self->data = Word(msvc6::GameOperatorNew(self->capacity * kElementBytes));
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return 0;
    }
    std::int32_t i = 0;
    for (; i < self->filled; ++i) {
        RunningSession* const to = Element(self->data, i);
        if (to == nullptr) {
            continue;
        }
        const RunningSession* const element = Element(from->data, i);
        std::memcpy(to->description, element->description, kDescriptionBytes);
        CopyName(&to->name, &element->name, static_cast<std::uint8_t>(Word(from)));
    }
    return static_cast<std::uint32_t>(self->filled);
}

// ---------------------------------------------------------------------------
// Tests: the kit (game/ui/member_test_kit.h): the vector at kThis, its old
// block of up to 6 elements whose strings point at NUL-terminated texts in
// the buffer (count bytes 0, 1, 5 or 0xff, some without a buffer); the
// string members, memmove, operator new (a block in the buffer or null)
// and delete are recording stubs. Compared: EAX, the calls, the buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = game::ui::kit;
using kit::kThis;

constexpr std::size_t kOldBlock = 0x2000;  // up to 8 elements
constexpr std::size_t kNewBlock = 0x2400;  // operator new's block
constexpr std::size_t kTexts = 0x2c00;     // 8 texts of 0x40 bytes (count byte first)
constexpr std::size_t kGrowArea = 0x3000;  // 8 buffers of 0x40 bytes for _Grow

struct Choices {
    bool newFails;
    std::uint32_t grow;
};
Choices g_choices;

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::int32_t filled = r.Chance(1, 8) ? r.Range(-2, -1) : r.Range(0, 6);
    kit::Put(b, kThis + 0x10, static_cast<std::uint32_t>(filled));
    kit::Link(b, kThis + 8, kOldBlock);
    if (filled <= 0 && r.Chance(1, 3)) {
        kit::Put(b, kThis + 8, 0);
    }
    static const std::uint8_t kCounts[] = {0, 1, 5, 0xff};
    for (std::uint32_t i = 0; i < 8; ++i) {
        const std::size_t text = kTexts + 0x40 * i;
        const std::uint32_t length = r.Below(0x30);
        b[text] = kCounts[r.Below(4)];
        for (std::uint32_t k = 0; k < length; ++k) {
            b[text + 1 + k] = static_cast<std::uint8_t>(1 + r.Below(255));
        }
        b[text + 1 + length] = 0;
        const std::size_t name = kOldBlock + kElementBytes * i + kDescriptionBytes;
        if (r.Chance(1, 6)) {
            kit::Put(b, name + 4, 0);
            kit::Put(b, name + 8, 0);
        } else {
            kit::Link(b, name + 4, text + 1);
            kit::Put(b, name + 8, r.Chance(1, 8) ? 0 : length);
        }
    }
    g_choices.newFails = r.Chance(1, 8);
    g_choices.grow = r.Chance(1, 3) ? 0 : r.Next32() | 1;
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    switch (call.callee) {
        case msvc6::kOperatorNew:
            return g_choices.newFails ? 0 : static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
        case kStringGrow: {
            // _Grow(n > 0) on a new element: on success give it room in the
            // buffer (the kit records the element as an offset).
            const std::uint32_t offset = call.self - 0xbe000000u;
            if (raw[0] != 0 && offset < kit::kBytes) {
                if (g_choices.grow == 0) {
                    return 0;
                }
                auto* const name = reinterpret_cast<String*>(kit::Current().base + offset);
                name->ptr = reinterpret_cast<char*>(kit::Current().base + kGrowArea +
                                                    0x40 * ((offset - kNewBlock) / kElementBytes % 8) + 1);
                return 1;
            }
            return g_choices.grow;
        }
        default:
            return 0x5a5a0000u ^ call.callee;
    }
}

// CopyPart: the source vector at kSource (its block the old block, filled
// at most 6), the destination at kThis.
constexpr std::size_t kSource = 0x1c00;
void SetupCopy(test::Rng& r, std::uint8_t* b) {
    Setup(r, b);
    std::memcpy(b + kSource, b + kThis, 0x1c);
    const std::int32_t capacity = r.Chance(1, 8) ? r.Range(-2, 0) : r.Range(1, 8);
    kit::Put(b, kSource + 0xc, static_cast<std::uint32_t>(capacity));
    // the static empty string's count byte stays below 0xfe
}

int Compare(test::Context& ctx, ResizeFn resize, int cases, CopyPartFn copy = &RunningSessionVector_CopyPart) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kStringAssignSubstr, 3>()
        .This<kStringTidy, 1>()
        .This<kStringAssignChars, 2>()
        .This<kStringGrow, 2>()
        .Cdecl<kMemmove, 3>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    const auto size = [](test::Rng& r) {
        return r.Chance(1, 10) ? static_cast<std::uint32_t>(r.Range(-3, -1)) : r.Below(9);
    };
    kit::Compare(
        ctx, "RunningSessionVector::resize", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_RunningSessionVector_BareResize(reinterpret_cast<VectorBase*>(base + kThis), nullptr, size(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return resize(reinterpret_cast<VectorBase*>(base + kThis), nullptr, size(r));
        },
        0xffffffffu, &Effect);
    stubs.This<kStringEos, 1>();
    kit::Compare(
        ctx, "RunningSessionVector::CopyPart", cases, SetupCopy,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_RunningSessionVector_CopyPart(reinterpret_cast<VectorBase*>(base + kThis), nullptr,
                                                          reinterpret_cast<const VectorBase*>(base + kSource));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return copy(reinterpret_cast<VectorBase*>(base + kThis), nullptr,
                        reinterpret_cast<const VectorBase*>(base + kSource));
        },
        0xffffffffu, &Effect);
    return ctx.failures() - before;
}

// Wrong: a count of 0xfd is not shared.
std::uint32_t __fastcall WrongCopy(VectorBase* self, void* edx, const VectorBase* from) {
    const std::uint32_t result = RunningSessionVector_CopyPart(self, edx, from);
    if (self->data != 0 && self->filled > 0) {
        String& name = Element(self->data, 0)->name;
        if (name.ptr != nullptr && static_cast<std::uint8_t>(name.ptr[-1]) == 1) {
            name.ptr[-1] = 0;  // as if the copy had not shared the buffer (count 0 before)
        }
    }
    return result;
}

// Wrong: the shared check misses count 1 (split only from 2 up).
std::uint32_t __fastcall WrongResize(VectorBase* self, void* edx, std::uint32_t n) {
    for (std::int32_t i = 0; i < self->filled && self->data != 0; ++i) {
        char* const ptr = Element(self->data, i)->name.ptr;
        if (ptr != nullptr && ptr[-1] == 1 && n != 0 && !g_choices.newFails) {
            ptr[-1] = 0;
        }
    }
    return RunningSessionVector_BareResize(self, edx, n);
}

}  // namespace

S3RE_TEST(RunningSessionVector_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &RunningSessionVector_BareResize, 3000), 0);
}

S3RE_TEST(RunningSessionVector_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongResize, 3000) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe2, &RunningSessionVector_BareResize, 3000, &WrongCopy) > 0);
}

}  // namespace s3re::watcom
