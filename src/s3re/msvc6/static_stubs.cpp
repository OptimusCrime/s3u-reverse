// The helpers behind the static-initializer stubs (static_stub_*.cpp; what the
// compiler generates and why: static_stubs.h).

#include "msvc6/static_stubs.h"

#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/static_stub_callees.h"
#include "msvc6/string.h"

#include <cstring>
#include <utility>
#include <vector>

namespace s3re::msvc6 {

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_support.cpp).
std::int32_t __cdecl Crt_atexit(std::uintptr_t function);

std::uint32_t CallThenJump(std::uintptr_t init, std::uintptr_t reg) {
    reinterpret_cast<StubFn>(init)();
    return reinterpret_cast<StubFn>(reg)();
}

std::uint32_t RegisterAtexit(std::uintptr_t function) {
    return static_cast<std::uint32_t>(Crt_atexit(function));
}

std::uint32_t JumpWithThis(std::uintptr_t function, std::uintptr_t self) {
    using ThisFn = std::uint32_t(__fastcall*)(std::uintptr_t self, std::uintptr_t edx);
    return reinterpret_cast<ThisFn>(function)(self, 0);
}

std::uint32_t CallWithThis(std::uintptr_t function, std::uintptr_t self) {
    return JumpWithThis(function, self);
}

std::uint32_t CallWithThis(std::uintptr_t function, std::uintptr_t self, std::uintptr_t a1, std::uint32_t a2) {
    using ThisFn = std::uint32_t(__fastcall*)(std::uintptr_t self, std::uintptr_t edx, std::uintptr_t, std::uint32_t);
    return reinterpret_cast<ThisFn>(function)(self, 0, a1, a2);
}

std::uint32_t StringFromChars(std::uintptr_t self, std::uintptr_t text) {
    return CallWithThis(CallAddress(&String_FromChars), self, text, kNpos);
}

std::uint32_t GuardThenJump(std::uintptr_t guard, std::uintptr_t reg) {
    auto* const flags = reinterpret_cast<volatile std::uint8_t*>(guard);
    const std::uint8_t value = *flags;
    if ((value & 1) == 0) {
        *flags = static_cast<std::uint8_t>(value | 1);
    }
    return reinterpret_cast<StubFn>(reg)();
}

std::uint32_t JumpTo(std::uintptr_t init) {
    return reinterpret_cast<StubFn>(init)();
}

namespace {

int LoadUnsigned(RatioLoad load) {
    if (load.size == 1) {
        return *reinterpret_cast<const volatile std::uint8_t*>(load.address);
    }
    return *reinterpret_cast<const volatile std::uint16_t*>(load.address);
}

}  // namespace

void FloatRatio(std::uintptr_t destination, RatioLoad a1, RatioLoad a0, RatioLoad b1, RatioLoad b0) {
    const int numerator = LoadUnsigned(a1) - LoadUnsigned(a0);    // fild dword [esp]
    const int denominator = LoadUnsigned(b1) - LoadUnsigned(b0);  // fidiv dword [esp]
    const double ratio = static_cast<double>(numerator) / static_cast<double>(denominator);
    *reinterpret_cast<volatile float*>(destination) = static_cast<float>(ratio);  // fstp dword
}

}  // namespace s3re::msvc6
