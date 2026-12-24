#pragma once

// The framework's exceptions (Win32\Classes.cpp and neighbours, the DirectX
// wrappers): Win32::CException and the classes below it, real C++ classes
// with a virtual base (docs/virtual_bases_plan.md). Slot 0 is the
// destructor, slot 1 Describe, the text of the error report. They are thrown
// as pointers, built with `new`; only CStructuredException
// (structured_exception.h) is thrown by value.
//
// The constructors leave the message's allocator byte 0; the hooked ones put
// in what the original has there: the low byte of its "most derived" flag
// (docs/reimplementation_notes.md; the byte is never read).

#include "game/framework/object.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

// CTrace (RTTI; probably the framework's debug tracing): the empty virtual
// base of the exceptions, without a vtable. It lies at the object's end and
// takes no room. Not copied with an object: a copy builds its own.
struct CTrace {
    explicit CTrace(msvc6::FromMostDerived) {}
    CTrace(const CTrace&) = delete;
    CTrace& operator=(const CTrace&) = delete;
};

// Win32::CException.
struct CException : CObject, virtual CTrace {
    explicit CException(const msvc6::String* message);  // 0x611a20
    CException(const CException& other);                // 0x610690
    virtual ~CException() noexcept(false);              // 0x610830; slot 0: 0x610810
    virtual msvc6::String* Describe(msvc6::String* result);  // slot 1: 0x611b90

    msvc6::String message;  // +0x08 (the virtual-base pointer is at +0x04)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t GetCode() const;
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CException) == 0x18);

// Win32::CRunTimeError: the base of nearly all the others.
struct CRunTimeError : CException {
    explicit CRunTimeError(const msvc6::String* message);  // 0x614c60
    CRunTimeError(const CRunTimeError& other);             // 0x610510
    msvc6::String* Describe(msvc6::String* result) override;  // 0x614c90
};
static_assert(sizeof(void*) != 4 || sizeof(CRunTimeError) == 0x18);

// Win32::CProgrammingError: the base of the failed assertions.
struct CProgrammingError : CException {
    explicit CProgrammingError(const msvc6::String* message);  // 0x614eb0
    msvc6::String* Describe(msvc6::String* result) override;   // 0x614f00
};
static_assert(sizeof(void*) != 4 || sizeof(CProgrammingError) == 0x18);

// Win32::CAssertmentFailed: a failed assertion.
struct CAssertmentFailed : CProgrammingError {
    CAssertmentFailed(const char* expression, const char* file, std::uint32_t line);  // 0x612a20
    msvc6::String* Describe(msvc6::String* result) override;                          // 0x612e80

    const char* expression;  // +0x18 C text
    const char* file;        // +0x1c C text
    std::uint32_t line;      // +0x20
};
static_assert(sizeof(void*) != 4 || sizeof(CAssertmentFailed) == 0x24);

// Win32::COutOfMemory.
struct COutOfMemory : CRunTimeError {
    explicit COutOfMemory(const msvc6::String* message);      // 0x6124a0
    msvc6::String* Describe(msvc6::String* result) override;  // 0x612890
};
static_assert(sizeof(void*) != 4 || sizeof(COutOfMemory) == 0x18);

// Win32::CTimeout: a wait for a thread or event took too long.
struct CTimeout : CRunTimeError {
    explicit CTimeout(const msvc6::String* message);          // 0x615120
    msvc6::String* Describe(msvc6::String* result) override;  // 0x615270
};
static_assert(sizeof(void*) != 4 || sizeof(CTimeout) == 0x18);

// Win32::CFileNotFound: a file that could not be opened (thrown by the
// mapping, GFX, sound and event-file loaders).
struct CFileNotFound : CRunTimeError {
    explicit CFileNotFound(const char* name);                 // 0x611db0
    ~CFileNotFound() noexcept(false) override;                // 0x612060
    msvc6::String* Describe(msvc6::String* result) override;  // 0x6121f0

    msvc6::String name;  // +0x18 the file that was not found
};
static_assert(sizeof(void*) != 4 || sizeof(CFileNotFound) == 0x28);

// Win32::CHResult: an HRESULT (a Windows error from ThrowWin32Error becomes
// 0x8007xxxx) and a second string, the "location" argument of the throwers
// (win32_throwers.cpp).
struct CHResult : CRunTimeError {
    CHResult(const msvc6::String* message, std::uint32_t code, const msvc6::String* location);  // 0x613220
    ~CHResult() noexcept(false) override;                                                       // 0x613340
    msvc6::String* Describe(msvc6::String* result) override;                                    // 0x6134d0

    std::uint32_t code;      // +0x18 the HRESULT
    msvc6::String location;  // +0x1c
};
static_assert(sizeof(void*) != 4 || sizeof(CHResult) == 0x2c);

// Win32::CMMException: a failed multimedia (winmm) timer call.
struct CMMException : CRunTimeError {
    CMMException(const msvc6::String* message, std::uint32_t code);  // 0x613a40
    msvc6::String* Describe(msvc6::String* result) override;         // 0x613cd0

    std::uint32_t code;  // +0x18 the MMRESULT
};
static_assert(sizeof(void*) != 4 || sizeof(CMMException) == 0x1c);

// Win32::CMCIException: a failed MCI command (the CD music).
struct CMCIException : CRunTimeError {
    CMCIException(const msvc6::String* message, std::uint32_t code);  // 0x613fc0
    msvc6::String* Describe(msvc6::String* result) override;          // 0x614250

    std::uint32_t code;  // +0x18 the MCIERROR
};
static_assert(sizeof(void*) != 4 || sizeof(CMCIException) == 0x1c);

// DirectX::CAppNotActiveException: lost sound or surface memory is to be
// restored while the game is not the active application.
struct CAppNotActiveException : CRunTimeError {
    explicit CAppNotActiveException(const msvc6::String* message);  // 0x5b8890
    msvc6::String* Describe(msvc6::String* result) override;        // 0x5b89e0
};
static_assert(sizeof(void*) != 4 || sizeof(CAppNotActiveException) == 0x18);

#if S3RE_WITH_TESTS
// The virtual-base pointer's word: which vbtable the object has.
inline std::uint32_t VbtableWord(const CException* exception) {
    return msvc6::VtableWord(reinterpret_cast<const std::uint8_t*>(exception) + sizeof(CObject));
}
#endif  // S3RE_WITH_TESTS

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/exception_methods.h"
