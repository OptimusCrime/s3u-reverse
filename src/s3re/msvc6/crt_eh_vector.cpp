// The MSVC 6.0 compiler's array construction and destruction helpers
// (stdcall; the element constructors and destructors are thiscall), which
// the game's `new T[n]` / `delete[]` and static arrays call (libs-r11):
//
//   0x0061ff7f `eh vector constructor iterator`(ptr, size, count, ctor,
//              dtor) ret 0x14: ctor on each element in turn (signed count);
//              if one throws, its __finally (0x61ffe9, a start in the
//              function lists that is part of this one) destroys the ones
//              already built through __ArrayUnwind.
//   0x0061f18a `eh vector destructor iterator`(ptr, size, count, dtor) ret
//              0x10: dtor on each element from the last to the first; if one
//              throws, the __finally (0x61f1f2) destroys the elements before
//              it through __ArrayUnwind.
//   0x0061f20a __ArrayUnwind(ptr, size, count, dtor) ret 0x10: dtor on the
//              `count` elements before ptr, last first, inside an __except
//              whose filter (0x61f268) calls terminate() 0x6244ac for a C++
//              exception (a destructor throwing during unwinding) and lets
//              any other exception pass.

#include "hooks.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <vector>

namespace s3re::msvc6 {

namespace {

using ElementFn = void(__fastcall*)(void* self, void* edx);  // thiscall, no arguments
using ArrayUnwindFn = void(__stdcall*)(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor);
using TerminateFn = void(__cdecl*)();

constexpr std::uintptr_t kArrayUnwind = 0x0061f20a;
const auto CrtTerminate = reinterpret_cast<TerminateFn>(0x006244ac);  // terminate
constexpr DWORD kCppException = 0xE06D7363;

int UnwindFilter(const EXCEPTION_POINTERS* pointers) {
    if (pointers->ExceptionRecord->ExceptionCode == kCppException) {
        CrtTerminate();
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void Unwind(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor) {
    reinterpret_cast<ArrayUnwindFn>(kArrayUnwind)(ptr, size, count, dtor);
}

}  // namespace

using ConstructIteratorFn = void(__stdcall*)(char* ptr, std::uint32_t size, std::int32_t count, ElementFn ctor,
                                             ElementFn dtor);
using DestroyIteratorFn = void(__stdcall*)(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor);

void __stdcall EhVector_Construct(char* ptr, std::uint32_t size, std::int32_t count, ElementFn ctor, ElementFn dtor);
void __stdcall EhVector_Destroy(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor);
void __stdcall EhVector_ArrayUnwind(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor);

S3RE_HOOK(0x0061ff7f, EhVector_Construct, ConstructIteratorFn, Original_EhVector_Construct, EhVector_Construct);
S3RE_HOOK(0x0061f18a, EhVector_Destroy, DestroyIteratorFn, Original_EhVector_Destroy, EhVector_Destroy);
S3RE_HOOK(0x0061f20a, EhVector_ArrayUnwind, DestroyIteratorFn, Original_EhVector_ArrayUnwind, EhVector_ArrayUnwind);

// Purpose: Constructs the elements of an array (new T[n], static arrays);
// destroys the built ones again if a constructor throws.
void __stdcall EhVector_Construct(char* ptr, std::uint32_t size, std::int32_t count, ElementFn ctor, ElementFn dtor) {
    volatile bool done = false;
    volatile std::int32_t built = 0;
    char* volatile element = ptr;
    __try {
        for (; built < count; built = built + 1) {
            ctor(element, nullptr);
            element = element + size;
        }
        done = true;
    } __finally {
        if (!done) {
            Unwind(element, size, built, dtor);
        }
    }
}

// Purpose: Destroys the elements of an array, the last first (delete[]);
// a throwing destructor still lets the earlier elements be destroyed.
void __stdcall EhVector_Destroy(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor) {
    volatile bool done = false;
    char* volatile element = ptr + size * static_cast<std::uint32_t>(count);
    volatile std::int32_t left = count;
    __try {
        while ((left = left - 1) >= 0) {
            element = element - size;
            dtor(element, nullptr);
        }
        done = true;
    } __finally {
        if (!done) {
            Unwind(element, size, left, dtor);
        }
    }
}

// Purpose: Destroys the `count` array elements before ptr while an
// exception unwinds (a second C++ exception there ends the program).
void __stdcall EhVector_ArrayUnwind(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor) {
    __try {
        while (--count >= 0) {
            ptr -= size;
            dtor(ptr, nullptr);
        }
    } __except (UnwindFilter(GetExceptionInformation())) {
    }
}

// ---------------------------------------------------------------------------
// Tests: arrays of 0..8 elements of 1..12 bytes with recording element
// functions, which sometimes raise a (non-C++) structured exception at a
// chosen element; compared: the recorded calls (element index and kind) and
// whether the exception came through.

namespace {

struct Recorder {
    std::vector<int> calls;
    const char* base = nullptr;
    std::uint32_t size = 1;
    int throwAt = -1;  // call number that raises
};

Recorder* g_recorder = nullptr;
constexpr DWORD kTestException = 0x6e15e15e;  // bit 28 clear (RaiseException clears it)

void Record(void* self, int kind) {
    Recorder& r = *g_recorder;
    r.calls.push_back(kind * 1000 + static_cast<int>((static_cast<char*>(self) - r.base) / static_cast<int>(r.size)));
    if (static_cast<int>(r.calls.size()) - 1 == r.throwAt) {
        RaiseException(kTestException, 0, 0, nullptr);
    }
}

void __fastcall TestCtor(void* self, void* /*edx*/) { Record(self, 1); }
void __fastcall TestDtor(void* self, void* /*edx*/) { Record(self, 2); }

struct IteratorOps {
    ConstructIteratorFn construct;
    DestroyIteratorFn destroy, unwind;
};

bool RunGuarded(const IteratorOps& ops, int op, char* ptr, std::uint32_t size, std::int32_t count) {
    __try {
        if (op == 0) {
            ops.construct(ptr, size, count, &TestCtor, &TestDtor);
        } else if (op == 1) {
            ops.destroy(ptr, size, count, &TestDtor);
        } else {
            ops.unwind(ptr + size * static_cast<std::uint32_t>(count), size, count, &TestDtor);
        }
        return false;
    } __except (GetExceptionCode() == kTestException ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return true;
    }
}

void CompareIterators(test::Context& ctx, const IteratorOps& candidate, int cases) {
    const IteratorOps original{Original_EhVector_Construct, Original_EhVector_Destroy, Original_EhVector_ArrayUnwind};
    char array[8 * 12];
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const int op = static_cast<int>(rng.Below(3));
        const std::uint32_t size = 1 + rng.Below(12);
        const std::int32_t count = rng.Chance(1, 10) ? -static_cast<std::int32_t>(rng.Below(3)) : rng.Range(0, 8);
        const int throwAt = rng.Chance(1, 2) ? static_cast<int>(rng.Below(10)) : -1;
        Recorder records[2];
        bool raised[2];
        for (int k = 0; k < 2; ++k) {
            records[k].base = array;
            records[k].size = size;
            records[k].throwAt = throwAt;
            g_recorder = &records[k];
            raised[k] = RunGuarded(k == 0 ? original : candidate, op, array, size, count);
        }
        g_recorder = nullptr;
        if (!S3RE_EXPECT(records[0].calls == records[1].calls) || !S3RE_EXPECT_EQ(raised[0], raised[1])) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d size %u count %d throw at %d", i, op, size, count, throwAt);
            return;
        }
    }
}

void __stdcall WrongDestroy(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor) {
    for (std::int32_t k = 0; k < count; ++k) {
        dtor(ptr + size * static_cast<std::uint32_t>(k), nullptr);  // wrong: first to last
    }
}

}  // namespace

S3RE_TEST(EhVectorIterators_MatchOriginal) {
    CompareIterators(ctx, {&EhVector_Construct, &EhVector_Destroy, &EhVector_ArrayUnwind}, 4000);
}

S3RE_TEST(EhVectorIterators_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareIterators(probe, {&EhVector_Construct, &WrongDestroy, &EhVector_ArrayUnwind}, 500);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::msvc6
