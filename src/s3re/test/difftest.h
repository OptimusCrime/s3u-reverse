#pragma once

// Differential test harness.
//
// Tests run inside the real S3.EXE process (start it with
// `s3re_launcher --test [filter]`). Hooks are installed as usual, so the
// original code is reached through the trampoline pointer declared by
// S3RE_HOOK (e.g. Original_String_Eos) and our version is called directly.
// A typical test feeds both the same random inputs, from identical starting
// states, and compares return values and every byte of memory they touch.
//
//   S3RE_TEST(String_Eos_MatchesOriginal) {
//       for (int i = 0; i < 10000; ++i) {
//           uint32_t n = ctx.rng().Below(64);
//           ...
//           S3RE_EXPECT_EQ(originalResult, ourResult);
//       }
//   }
//
// Inputs are generated from a seed derived from the test name, so a failure
// reproduces on every run. Set S3RE_TEST_SEED to try other inputs.

#include "common/word_size.h"

#include <functional>
#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>

namespace s3re::test {

// SplitMix64: small, fast and fully deterministic across platforms.
class Rng {
public:
    explicit Rng(std::uint64_t seed) : state_(seed) {}

    std::uint64_t Next64();
    std::uint32_t Next32() { return static_cast<std::uint32_t>(Next64() >> 32); }
    // Uniform in [0, bound). bound must be > 0.
    std::uint32_t Below(std::uint32_t bound);
    // Uniform in [low, high], inclusive.
    std::int32_t Range(std::int32_t low, std::int32_t high);
    bool Chance(std::uint32_t numerator, std::uint32_t denominator) {
        return Below(denominator) < numerator;
    }
    void Fill(void* buffer, std::size_t size);

private:
    std::uint64_t state_;
};

class Context {
public:
    // A quiet context records failures without logging them (used to test
    // the harness itself).
    Context(const char* testName, std::uint64_t seed, bool quiet = false);

    Rng& rng() { return rng_; }
    int failures() const { return failures_; }
    const char* name() const { return name_; }

    // Records a failure. printf-style message.
    void Fail(const char* file, int line, const char* format, ...);

    bool Expect(bool condition, const char* expression, const char* file, int line);

    template <typename T>
    bool ExpectEq(const T& a, const T& b, const char* exprA, const char* exprB,
                  const char* file, int line) {
        if (a == b) {
            return true;
        }
        if constexpr (std::is_integral_v<T> || std::is_enum_v<T> || std::is_pointer_v<T>) {
            Fail(file, line, "%s != %s (0x%llx != 0x%llx)", exprA, exprB, ToBits(a),
                 ToBits(b));
        } else {
            Fail(file, line, "%s != %s", exprA, exprB);
        }
        return false;
    }

    // Byte-wise comparison; reports the first differing offset.
    bool ExpectMemEq(const void* a, const void* b, std::size_t size, const char* exprA,
                     const char* exprB, const char* file, int line);

private:
    template <typename T>
    static unsigned long long ToBits(const T& value) {
        if constexpr (std::is_pointer_v<T>) {
            return reinterpret_cast<std::uintptr_t>(value);
        } else {
            return static_cast<unsigned long long>(value);
        }
    }

    const char* name_;
    Rng rng_;
    bool quiet_;
    int failures_ = 0;
};

using TestFn = void (*)(Context&);

struct TestRegistrar {
    TestRegistrar(const char* name, TestFn fn, const char* file);
};

// True when the launcher started the game with --test.
bool IsTestMode();

// Runs all registered tests (or those whose name contains S3RE_TEST_FILTER).
// Returns the number of failed tests.
int RunAll();

// Checks the game's C runtime heap (the MSVC 6 small-block heap and the Win32
// heap under it); empty when consistent, otherwise what is wrong. RunAll
// calls it after every test when S3RE_TEST_HEAPCHECK is set.
std::string CheckGameHeap();

template <class R, class... Args>
using FastcallOf = R(__fastcall*)(Args...);

// A raw address as whatever object pointer a function under test takes.
class AnyPointer {
public:
    explicit AnyPointer(const void* p) : address_(reinterpret_cast<std::uintptr_t>(p)) {}
    explicit AnyPointer(std::uintptr_t address) : address_(address) {}
    template <class T>
    operator T*() const {
        return reinterpret_cast<T*>(address_);
    }
    operator std::uintptr_t() const { return address_; }

private:
    std::uintptr_t address_;
};

// A small piece of code that calls `function` (with stackBytes of stack
// arguments, which a __cdecl function leaves to its caller) and returns 0: the tests compare EAX, where a function
// that returns nothing leaves whatever it happened to use last. One per
// function; they are never freed.
std::uintptr_t ReturningZero(std::uintptr_t function, std::size_t stackBytes, bool callerCleans = false);

#if !S3RE_64BIT()  // (x64 has one calling convention)
// A function as the function type of a test's table, where that differs from
// its own only in how the object pointer is declared, or in returning
// nothing (then the table's function returns 0).
class AnyFunction {
public:
    template <class F>
    explicit AnyFunction(F* function) : address_(reinterpret_cast<std::uintptr_t>(function)) {}
    // ECX and EDX hold the first two arguments.
    template <class Ecx, class Edx, class... Stack>
    explicit AnyFunction(void(__fastcall* function)(Ecx, Edx, Stack...))
        : address_(ReturningZero(reinterpret_cast<std::uintptr_t>(function),
                                 StackBytes<Stack...>())) {
        static_assert(sizeof(Ecx) <= 4 && sizeof(Edx) <= 4);
    }
    // Only ECX.
    template <class Ecx>
    explicit AnyFunction(void(__fastcall* function)(Ecx))
        : address_(ReturningZero(reinterpret_cast<std::uintptr_t>(function), 0)) {
        static_assert(sizeof(Ecx) <= 4);
    }
    template <class... Stack>
    explicit AnyFunction(void(__stdcall* function)(Stack...))
        : address_(ReturningZero(reinterpret_cast<std::uintptr_t>(function), StackBytes<Stack...>())) {}
    template <class... Stack>
    explicit AnyFunction(void(__cdecl* function)(Stack...))
        : address_(ReturningZero(reinterpret_cast<std::uintptr_t>(function), StackBytes<Stack...>(), true)) {}
    template <class R, class... Args>
    operator FastcallOf<R, Args...>() const {
        return reinterpret_cast<FastcallOf<R, Args...>>(address_);
    }
    template <class R, class... Args>
    using StdcallOf = R(__stdcall*)(Args...);
    template <class R, class... Args>
    operator StdcallOf<R, Args...>() const {
        return reinterpret_cast<StdcallOf<R, Args...>>(address_);
    }
    template <class R, class... Args>
    using CdeclOf = R(__cdecl*)(Args...);
    template <class R, class... Args>
    operator CdeclOf<R, Args...>() const {
        return reinterpret_cast<CdeclOf<R, Args...>>(address_);
    }

    // For a test that keeps its functions as plain addresses.
    std::uintptr_t address() const { return address_; }

private:
    template <class... Stack>
    static constexpr std::size_t StackBytes() {
        return (std::size_t{0} + ... + ((sizeof(Stack) + 3) / 4 * 4));
    }
    std::uintptr_t address_;
};
#endif

// The parameter type of a comparison's original function, which takes the
// type of ours.
template <class T>
struct SameTypeOf {
    using Type = T;
};
template <class T>
using SameType = typename SameTypeOf<T>::Type;

// What a test runs: a function returning a number (compared as EAX) or
// nothing (then 0).
class Action {
public:
    template <class F, class = std::enable_if_t<!std::is_same_v<std::decay_t<F>, Action>>>
    Action(F function) {
        if constexpr (std::is_void_v<decltype(function())>) {
            call_ = [function]() mutable {
                function();
                return 0u;
            };
        } else {
            call_ = function;
        }
    }
    std::uint32_t operator()() const { return call_(); }

private:
    std::function<std::uint32_t()> call_;
};

}  // namespace s3re::test

// The direct build (S3RE_DIRECT_CALLS, only run by the standalone host) has
// no original code to compare with: its tests are compiled but not
// registered, so the compiler and linker drop them and their helpers.
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#define S3RE_TEST(name) \
    [[maybe_unused]] static void s3re_test_##name([[maybe_unused]] ::s3re::test::Context& ctx)
#else
#define S3RE_TEST(name)                                                            \
    static void s3re_test_##name(::s3re::test::Context& ctx);                       \
    static ::s3re::test::TestRegistrar s3re_test_registrar_##name{#name,             \
                                                                  &s3re_test_##name, \
                                                                  __FILE__};         \
    static void s3re_test_##name([[maybe_unused]] ::s3re::test::Context& ctx)
#endif

#define S3RE_EXPECT(condition) ctx.Expect((condition), #condition, __FILE__, __LINE__)

#define S3RE_EXPECT_EQ(a, b) ctx.ExpectEq((a), (b), #a, #b, __FILE__, __LINE__)

#define S3RE_EXPECT_MEM_EQ(a, b, size)                                             \
    ctx.ExpectMemEq((a), (b), (size), #a, #b, __FILE__, __LINE__)
