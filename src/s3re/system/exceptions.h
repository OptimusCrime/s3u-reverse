#pragma once

// The system's exceptions (access violation, division by zero, ...): their
// record, the processor's state at that moment, and their numbers.

#include <cstddef>
#include <cstdint>

namespace s3re {

struct ExceptionRecord {
    std::uint32_t code;
    std::uint32_t flags;
    ExceptionRecord* cause;
    void* address;
    std::uint32_t details_used;
    std::uintptr_t details[15];
};
static_assert(sizeof(void*) != 4 || sizeof(ExceptionRecord) == 0x50);

// The processor's registers; only copied here (thirdparty/exception_report.cpp prints them).
struct alignas(sizeof(void*) == 4 ? 4 : 16) ProcessorState {
    std::uint8_t bytes[sizeof(void*) == 4 ? 0x2cc : 0x4d0];
};

struct ExceptionPointers {
    const ExceptionRecord* record;
    const ProcessorState* state;
};

// The numbers of the exceptions the game names in its reports.
namespace fault {
constexpr std::uint32_t kAccessViolation = 0xC0000005;
constexpr std::uint32_t kFloatDenormalOperand = 0xC000008D;
constexpr std::uint32_t kFloatDivisionByZero = 0xC000008E;
constexpr std::uint32_t kFloatInexactResult = 0xC000008F;
constexpr std::uint32_t kFloatInvalidOperation = 0xC0000090;
constexpr std::uint32_t kFloatOverflow = 0xC0000091;
constexpr std::uint32_t kFloatStackCheck = 0xC0000092;
constexpr std::uint32_t kFloatUnderflow = 0xC0000093;
constexpr std::uint32_t kIntegerDivisionByZero = 0xC0000094;
constexpr std::uint32_t kStackOverflow = 0xC00000FD;
}  // namespace fault

}  // namespace s3re
