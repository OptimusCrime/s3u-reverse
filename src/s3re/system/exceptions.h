#pragma once

// The system's exceptions (access violation, division by zero, ...): their
// record, the processor's state at that moment, and their numbers.

#include "common/word_size.h"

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

// The processor's registers, by the processor's names for them
// (thirdparty/exception_report.cpp prints them).
#if S3RE_64BIT()
struct alignas(16) ProcessorState {
    std::uint64_t parameters[6];
    std::uint32_t parts;  // which of the fields are set
    std::uint32_t mxcsr;
    std::uint16_t cs;  // +0x38
    std::uint16_t ds;
    std::uint16_t es;
    std::uint16_t fs;
    std::uint16_t gs;
    std::uint16_t ss;
    std::uint32_t flags;
    std::uint64_t debug[6];  // +0x48
    std::uint64_t rax;       // +0x78
    std::uint64_t rcx;
    std::uint64_t rdx;
    std::uint64_t rbx;
    std::uint64_t rsp;
    std::uint64_t rbp;
    std::uint64_t rsi;
    std::uint64_t rdi;
    std::uint64_t r8To15[8];
    std::uint64_t rip;  // +0xf8
    std::uint8_t vectors[0x3d0];
};
static_assert(sizeof(ProcessorState) == 0x4d0);
#else
struct ProcessorState {
    std::uint32_t parts;  // which of the fields are set
    std::uint32_t debug[6];
    std::uint8_t x87[0x70];  // +0x1c
    std::uint32_t gs;        // +0x8c
    std::uint32_t fs;
    std::uint32_t es;
    std::uint32_t ds;
    std::uint32_t edi;
    std::uint32_t esi;
    std::uint32_t ebx;
    std::uint32_t edx;
    std::uint32_t ecx;
    std::uint32_t eax;
    std::uint32_t ebp;
    std::uint32_t eip;  // +0xb8
    std::uint32_t cs;
    std::uint32_t flags;
    std::uint32_t esp;
    std::uint32_t ss;
    std::uint8_t extended[0x200];
};
static_assert(sizeof(ProcessorState) == 0x2cc);
#endif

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
