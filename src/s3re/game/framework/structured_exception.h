#pragma once

// Win32::CStructuredException (0x338 bytes; RTTI name, Win32\Classes.cpp):
// the C++ exception the framework's SE translator (0x610380) throws for a
// Windows structured exception (access violation, division by zero, ...),
// with copies of the exception record and the processor context
// (framework-r12, win32_structured_exception.cpp).

#include "game/framework/framework_layout.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)
struct CStructuredException {
    CException base;          // +0x00 (a CRunTimeError; message "could not be specified")
    std::uint32_t code;       // +0x18 the exception code (EXCEPTION_RECORD::ExceptionCode)
    EXCEPTION_RECORD record;  // +0x1c copy of the exception record
    CONTEXT context;          // +0x6c copy of the processor context
};
#pragma pack(pop)
static_assert(offsetof(CStructuredException, code) == 0x18);
static_assert(offsetof(CStructuredException, record) == 0x1c);
static_assert(offsetof(CStructuredException, context) == 0x6c);
static_assert(sizeof(CStructuredException) == 0x338);

}  // namespace s3re::game::framework
