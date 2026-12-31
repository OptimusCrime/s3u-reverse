#pragma once

// Win32::CStructuredException (0x338 bytes; RTTI name, Win32\Classes.cpp):
// the C++ exception the framework's SE translator (0x610380) throws for a
// Windows structured exception (access violation, division by zero, ...),
// with copies of the exception record and the processor context
// (framework-r12, win32_structured_exception.cpp).

#include "game/framework/exceptions.h"
#include "system/exceptions.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::framework {

struct CStructuredException : CRunTimeError {
    CStructuredException(std::uint32_t code, const ExceptionPointers* pointers);  // 0x614610
    CStructuredException(const CStructuredException& other);                      // 0x6103c0
    std::string Describe() override;                                              // 0x614870

    std::uint32_t code;      // +0x18 the exception code (EXCEPTION_RECORD::ExceptionCode)
    ExceptionRecord record;  // +0x1c copy of the exception record
    ProcessorState context;  // +0x6c copy of the processor context
};
static_assert(sizeof(void*) != 4 || sizeof(CStructuredException) == 0x338);

}  // namespace s3re::game::framework
