// std::wstring::assign(const wchar_t* s, n) (wip/dialog-r11), the MSVC 6
// library code with _Grow(n, true) inlined; in its own file next to
// wstring.cpp (the other wstring members).
//
// WString_AssignChars (0x004a0f50; ret 8, EAX = this): n above max_size
//   (0x7ffffffd) -> std::_Xlen 0x61e4fa. _Grow(n, true): a shared buffer
//   (count byte not 0 / 0xff) loses a reference and the fields are cleared
//   when n is 0, else _Copy(n) 0x4289e0; otherwise n 0 -> _Tidy(true)
//   0x4286d0; a capacity above 31 or below n -> _Tidy(true), _Copy(n).
//   Then n characters copied one by one from s, length n, the zero. Called
//   by CLogicThread::ProcessEvents and the game-setup code.

#include "game/call.h"
#include "hooks.h"
#include "msvc6/wstring.h"
#include "test/difftest.h"
#include "test/callee_stub.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall WString_Tidy(WString* self, void* edx, std::uint32_t built);  // msvc6/wstring.cpp
void __cdecl Std_Xlen();                                                      // msvc6/std_xthrow.cpp

namespace {

constexpr std::uintptr_t kTidy = 0x004286d0;  // std::wstring::_Tidy (ours)
constexpr std::uintptr_t kCopy = 0x004289e0;  // std::wstring::_Copy (ours)
constexpr std::uintptr_t kXlen = 0x0061e4fa;  // std::_Xlen (ours)
constexpr std::uint32_t kMaxSize = 0x7ffffffd;
constexpr std::uint32_t kMinSize = 31;  // _MIN_SIZE: a capacity above it is trimmed
constexpr std::uint8_t kFrozen = 0xff;

std::uint8_t& Count(std::uint16_t* ptr) { return reinterpret_cast<std::uint8_t*>(ptr)[-1]; }

void Tidy(WString* self) {
    S3RE_CALL(kTidy, WString_Tidy)(self, nullptr, 1);
}
void Copy(WString* self, std::uint32_t n) {
    S3RE_CALL(kCopy, WString_Copy)(self, nullptr, n);
}

}  // namespace

// Purpose: Sets a wide string to n characters from a buffer.
WString* __fastcall WString_AssignChars(WString* self, void*, const std::uint16_t* s, std::uint32_t n) {
    if (n > kMaxSize) {
        S3RE_CALL(kXlen, Std_Xlen)();
    }
    std::uint16_t* ptr = self->ptr;
    const bool shared = ptr != nullptr && Count(ptr) != 0 && Count(ptr) != kFrozen;
    if (shared) {
        if (n == 0) {
            Count(ptr) = static_cast<std::uint8_t>(Count(ptr) - 1);
            self->ptr = nullptr;
            self->len = 0;
            self->res = 0;
            return self;
        }
        Copy(self, n);
    } else {
        if (n == 0) {
            Tidy(self);
            return self;
        }
        if (self->res > kMinSize || self->res < n) {
            Tidy(self);
            Copy(self, n);
        }
    }
    std::uint16_t* to = self->ptr;
    for (std::uint32_t i = 0; i < n; ++i) {
        to[i] = s[i];
    }
    self->len = n;
    self->ptr[n] = 0;
    return self;
}

using WStringAssignCharsFn = WString*(__fastcall*)(WString* self, void* edx, const std::uint16_t* s, std::uint32_t n);

S3RE_HOOK(0x004a0f50, WString_AssignChars, WStringAssignCharsFn, Original_WString_AssignChars, WString_AssignChars);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the string and the source characters in one buffer, set up alike
// for the original and ours; _Tidy and _Copy are recording stubs (the copy
// gives the string a block in the buffer, the tidy clears it), so the
// heap is not involved. Compared: EAX, the calls, the buffer.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kBytes = 0x400;
constexpr std::size_t kString = 0x10;
constexpr std::size_t kOld = 0x40;    // the string's old block (count byte first)
constexpr std::size_t kNew = 0x140;   // the block _Copy gives it
constexpr std::size_t kSource = 0x280;

std::uint8_t g_buffer[kBytes];
std::uint32_t g_calls[16];
std::size_t g_callCount = 0;

void Log(std::uint32_t value) {
    if (g_callCount < 16) {
        g_calls[g_callCount] = value;
    }
    ++g_callCount;
}

void __fastcall TidyStub(WString* self, void*, std::uint32_t built) {
    Log(0x71d70000u | built);
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;
}

void __fastcall CopyStub(WString* self, void*, std::uint32_t n) {
    Log(0xc0b70000u | n);
    self->ptr = reinterpret_cast<std::uint16_t*>(g_buffer + kNew + 2);
    self->res = n | 31;
}

struct Outcome {
    std::uint32_t eax;
    std::size_t calls;
    std::uint32_t log[16];
    std::uint8_t bytes[kBytes];
};

Outcome Run(WStringAssignCharsFn fn, std::uint64_t seed) {
    test::Rng r(seed);
    r.Fill(g_buffer, kBytes);
    auto* self = reinterpret_cast<WString*>(g_buffer + kString);
    if (r.Chance(1, 4)) {
        self->ptr = nullptr;
    } else {
        self->ptr = reinterpret_cast<std::uint16_t*>(g_buffer + kOld + 2);
        static const std::uint8_t kCounts[] = {0, 0, 1, 2, 0xfe, 0xff};
        g_buffer[kOld + 1] = kCounts[r.Below(6)];
    }
    self->len = r.Below(40);
    self->res = r.Chance(1, 3) ? r.Below(64) : self->len + r.Below(8);
    if (self->ptr == nullptr) {  // no block, no capacity (else the original writes through null)
        self->len = 0;
        self->res = 0;
    }
    const std::uint32_t n = r.Chance(1, 5) ? 0 : r.Below(60);
    g_callCount = 0;
    Outcome out{};
    out.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
        fn(self, nullptr, reinterpret_cast<const std::uint16_t*>(g_buffer + kSource), n)));
    out.calls = g_callCount;
    std::memcpy(out.log, g_calls, sizeof(out.log));
    std::memcpy(out.bytes, g_buffer, kBytes);
    return out;
}

void Compare(test::Context& ctx, WStringAssignCharsFn ours, int cases) {
    test::ScopedJump tidy(kTidy, reinterpret_cast<const void*>(&TidyStub));
    test::ScopedJump copy(kCopy, reinterpret_cast<const void*>(&CopyStub));
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        static Outcome a, b;
        a = Run(Original_WString_AssignChars, seed);
        b = Run(ours, seed);
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT_EQ(a.calls, b.calls) ||
            !S3RE_EXPECT_MEM_EQ(a.log, b.log, sizeof(a.log)) || !S3RE_EXPECT_MEM_EQ(a.bytes, b.bytes, kBytes)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return;
        }
    }
}

// Keeps a large capacity instead of trimming it.
WString* __fastcall WrongAssign(WString* self, void* edx, const std::uint16_t* s, std::uint32_t n) {
    if (self->res > kMinSize && self->res >= n && n != 0) {
        self->res = kMinSize;
    }
    return WString_AssignChars(self, edx, s, n);
}

}  // namespace

S3RE_TEST(WStringAssignChars_MatchOriginal) {
    Compare(ctx, &WString_AssignChars, 3000);
}

S3RE_TEST(WStringAssignChars_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongAssign, 500);
    if (probe.failures() == 0) {
        ctx.Fail(__FILE__, __LINE__, "  wrong assign not caught");
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
