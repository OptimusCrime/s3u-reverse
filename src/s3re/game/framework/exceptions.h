#pragma once

// The framework's exceptions (Win32\Classes.cpp and neighbours, the DirectX
// wrappers): Win32::CException and the classes below it, real C++ classes
// with a virtual base (docs/history/virtual_bases_plan.md). Slot 0 is the
// destructor, slot 1 Describe, the text of the error report. They are thrown
// as pointers, built with `new`.

#include "game/framework/object.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::framework {

// What a thread let through, for HandleUnhandledException (the original's 1 was a crash caught as a C++ exception).
enum UnhandledKind : std::uint32_t {
    kUnhandledException = 0,    // a CException*
    kUnhandledOutOfMemory = 2,  // a thrown unsigned int
    kUnhandledUnknown = 3,      // anything else
};

// CTrace (RTTI; probably the framework's debug tracing): the empty virtual
// base of the exceptions, without a vtable. It lies at the object's end and
// takes no room. Not copied with an object: a copy builds its own.
struct CTrace {
    CTrace() = default;
    CTrace(const CTrace&) = delete;
    CTrace& operator=(const CTrace&) = delete;
};

// Win32::CException.
struct CException : CObject, virtual CTrace {
    explicit CException(const std::string& message);  // 0x611a20
    CException(const CException& other);              // 0x610690
    ~CException() noexcept(false) override;           // 0x610830; slot 0: 0x610810
    virtual std::string Describe();                   // slot 1: 0x611b90

    std::string message;  // +0x08 (the virtual-base pointer is at +0x04)

    std::uint32_t GetCode() const;
};

// Win32::CRunTimeError: the base of nearly all the others.
struct CRunTimeError : CException {
    explicit CRunTimeError(const std::string& message);  // 0x614c60
    CRunTimeError(const CRunTimeError& other);           // 0x610510
    std::string Describe() override;                     // 0x614c90
};

// Win32::CProgrammingError: the base of the failed assertions.
struct CProgrammingError : CException {
    explicit CProgrammingError(const std::string& message);  // 0x614eb0
    std::string Describe() override;                         // 0x614f00
};

// Win32::CAssertmentFailed: a failed assertion.
struct CAssertmentFailed : CProgrammingError {
    CAssertmentFailed(const char* expression, const char* file, std::uint32_t line);  // 0x612a20
    std::string Describe() override;                                                  // 0x612e80

    const char* expression;  // +0x18 C text
    const char* file;        // +0x1c C text
    std::uint32_t line;      // +0x20
};

// Win32::COutOfMemory.
struct COutOfMemory : CRunTimeError {
    explicit COutOfMemory(const std::string& message);  // 0x6124a0
    std::string Describe() override;                    // 0x612890
};

// Win32::CTimeout: a wait for a thread or event took too long.
struct CTimeout : CRunTimeError {
    explicit CTimeout(const std::string& message);  // 0x615120
    std::string Describe() override;                // 0x615270
};

// Win32::CFileNotFound: a file that could not be opened (thrown by the
// mapping, GFX, sound and event-file loaders).
struct CFileNotFound : CRunTimeError {
    explicit CFileNotFound(const char* name);   // 0x611db0
    ~CFileNotFound() noexcept(false) override;  // 0x612060
    std::string Describe() override;            // 0x6121f0

    std::string name;  // +0x18 the file that was not found
};

// Win32::CHResult: an HRESULT (a Windows error from ThrowWin32Error becomes
// 0x8007xxxx) and a second string, the "location" argument of the throwers
// (win32_throwers.cpp).
struct CHResult : CRunTimeError {
    CHResult(const std::string& message, std::uint32_t code, const std::string& location);  // 0x613220
    ~CHResult() noexcept(false) override;                                                   // 0x613340
    std::string Describe() override;                                                        // 0x6134d0

    std::uint32_t code;    // +0x18 the HRESULT
    std::string location;  // +0x1c
};

// Win32::CMMException: a failed multimedia (winmm) timer call.
struct CMMException : CRunTimeError {
    CMMException(const std::string& message, std::uint32_t code);  // 0x613a40
    std::string Describe() override;                               // 0x613cd0

    std::uint32_t code;  // +0x18 the MMRESULT
};

// Win32::CMCIException: a failed MCI command (the CD music).
struct CMCIException : CRunTimeError {
    CMCIException(const std::string& message, std::uint32_t code);  // 0x613fc0
    std::string Describe() override;                                // 0x614250

    std::uint32_t code;  // +0x18 the MCIERROR
};

// DirectX::CAppNotActiveException: lost sound or surface memory is to be
// restored while the game is not the active application.
struct CAppNotActiveException : CRunTimeError {
    explicit CAppNotActiveException(const std::string& message);  // 0x5b8890
    std::string Describe() override;                              // 0x5b89e0
};

}  // namespace s3re::game::framework
