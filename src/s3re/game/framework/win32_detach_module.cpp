// Win32::DetachModule (Win32\Detach.cpp; console-r10): makes the pages of a
// loaded module private copies (Win32::DetachMemory 0x61ab60 per part), so
// that the executable no longer needs its medium (the game started from
// CD); called by Win32::CApplication::DetachFromMedium 0x60edb0.
//
// DetachModule (0x0061b190): stdcall (module, flags) ret 8 -> HRESULT:
//   a module <= 0 (signed): E_INVALIDARG. GetModuleFileNameA(module, root,
//   4) into a 4-byte buffer (0: VERIFY "retval", line 356, ThrowWin32Error);
//   the drive bit: 4 (remote) when every drive bit of flags (0x1f) is set
//   or the path starts with '\' (UNC), else root[3] = 0 and 1 <<
//   (GetDriveTypeA(root) - 2) masked to 0x1f (removable 1, fixed 2, remote
//   4, CD-ROM 8, RAM disk 16; the shift count is taken mod 32 as by `shl`).
//   No flag for the drive: 1 (S_FALSE). Then, with flag 0x1000, the module
//   header (SizeOfHeaders, NT headers +0x54) is detached, else DebugLog
//   "Not detaching the module header"; every section whose
//   GetSectionDetachFlag 0x61b130 is in flags is detached (its
//   VirtualAddress and VirtualSize), the others DebugLog "Not detaching a
//   section". A negative DetachMemory result goes to ThrowHResult("error
//   check", line 380 / 399, result). EAX: the last DetachMemory result (0
//   when none ran).
//
// Quirk kept: GetModuleFileNameA writes at most 4 bytes and the buffer is
//   not initialized, so a path shorter than 3 characters would pass stack
//   leftovers to GetDriveTypeA (module paths are never that short).
// The locations (empty strings) get an allocator byte from an
//   uninitialized local in the original, 0 in ours; the code after the
//   throwers, which destroys them, is not reached.

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/files.h"
#include "system/program.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "msvc6/leftover_register.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_DetachMemory(void* start, std::uint32_t size);  // framework/win32_detach.cpp
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                                   const msvc6::String* location);  // framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp
std::uint32_t __fastcall Win32_GetSectionDetachFlag(const std::uint8_t* section,
                                                    const std::uint8_t* ntHeaders);  // framework/win32_detach.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kThrowHResult = 0x00611050;
constexpr std::uintptr_t kDetachMemory = 0x0061ab60;         // Win32::DetachMemory (fastcall start, size)
constexpr std::uintptr_t kGetSectionDetachFlag = 0x0061b130;  // Win32::priv::GetSectionDetachFlag
constexpr std::uintptr_t kDebugLog = 0x00428720;

constexpr std::uint32_t kInvalidArg = 0x80070057;  // E_INVALIDARG
constexpr std::uint32_t kFalse = 1;                // S_FALSE: not on a selected drive
constexpr std::uint32_t kDriveFlags = 0x1f;        // removable, fixed, remote, CD-ROM, RAM disk
constexpr std::uint32_t kRemoteBit = 4;
constexpr std::uint32_t kDriveRemovable = 2;  // DRIVE_REMOVABLE: the first type with a bit
constexpr std::uint32_t kDetachHeader = 0x1000;
constexpr std::uint32_t kRootSize = 4;  // "X:\" and its terminator

// Source lines (Win32\Detach.cpp).
constexpr std::uint32_t kLineFileName = 356;
constexpr std::uint32_t kLineHeader = 380;
constexpr std::uint32_t kLineSection = 399;

// The parts of the PE headers DetachModule reads.
constexpr std::uint32_t kLfanew = 0x3c;           // IMAGE_DOS_HEADER::e_lfanew
constexpr std::uint32_t kSectionCount = 0x06;     // IMAGE_NT_HEADERS::FileHeader.NumberOfSections
constexpr std::uint32_t kOptionalSize = 0x14;     // FileHeader.SizeOfOptionalHeader
constexpr std::uint32_t kSizeOfHeaders = 0x54;    // OptionalHeader.SizeOfHeaders
constexpr std::uint32_t kFirstSection = 0x18;     // the optional header's start
constexpr std::uint32_t kSectionSize = 0x28;      // IMAGE_SECTION_HEADER
constexpr std::uint32_t kSectionVirtualSize = 0x08;
constexpr std::uint32_t kSectionAddress = 0x0c;

template <typename T>
T Read(const std::uint8_t* p, std::uint32_t offset) {
    T value;
    std::memcpy(&value, p + offset, sizeof(T));
    return value;
}

// The empty location, as the original builds it: _Tidy, then string(text)
// through _Tidy + assign(text, n) and the copy constructor (0x4078a0).
void MakeLocation(String* location) {
    const std::uint8_t allocator = 0;
    framework::MakeEmpty(location, allocator);
    String fromText;
    framework::MakeEmpty(&fromText, allocator);
    msvc6::String_AssignChars(&fromText, nullptr, texts::kEmpty.c_str(), msvc6::detail::Length(texts::kEmpty.c_str()));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &allocator);
    msvc6::String_AssignSubstr(location, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

// DetachMemory, with a negative result reported as ThrowHResult.
std::int32_t Detach(std::uint8_t* start, std::uint32_t size, std::uint32_t line) {
    const std::int32_t result = static_cast<std::int32_t>(S3RE_CALL(kDetachMemory, Win32_DetachMemory)(start, size));
    if (result < 0) {
        String location;
        MakeLocation(&location);
        S3RE_CALL(kThrowHResult, Win32_ThrowHResult)(texts::kErrorCheck.c_str(),
                                                                         texts::kDetachFile.c_str(), line,
                                                                         static_cast<std::uint32_t>(result), &location);
        framework::CallEraseAndFree(&location);  // not reached
    }
    return result;
}

// The drive kind bit of the module's file (see the header comment).
std::uint32_t DriveBit(char* root, std::uint32_t flags) {
    if ((flags & kDriveFlags) == kDriveFlags || root[0] == '\\') {
        return kRemoteBit;
    }
    root[3] = 0;  // the root ("X:\")
    const std::uint32_t type = KindOfDrive(root);
    return (1u << ((type - kDriveRemovable) & 31)) & kDriveFlags;
}

}  // namespace

std::uint32_t __stdcall Win32_DetachModule(void* module, std::uint32_t flags);

using DetachModuleFn = decltype(&Win32_DetachModule);
S3RE_HOOK(0x0061b190, Win32_DetachModule, DetachModuleFn, Original_Win32_DetachModule, Win32_DetachModule);

// Purpose: copies a loaded module's pages into memory, so that the game
// keeps running when its CD is taken out ("detach from medium").
std::uint32_t __stdcall Win32_DetachModule(void* module, std::uint32_t flags) {
    if (!msvc6::IsPositiveAddress(module)) {
        return kInvalidArg;
    }
    char root[kRootSize];
    if (FileOfLibrary(module, root, kRootSize) == 0) {
        String location;
        MakeLocation(&location);
        const std::uint32_t error = LastSystemError();
        framework::DestroyedOnUnwind(&location, [&] {  // (the location's EH state, b2-part4)
            S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
                texts::kVerifyRetval.c_str(), texts::kDetachFile.c_str(), kLineFileName, error, &location);
        });
        framework::CallEraseAndFree(&location);  // not reached
    }
    const std::uint32_t driveBit = DriveBit(root, flags);
    if ((flags & driveBit) == 0) {
        return kFalse;
    }
    auto* const base = static_cast<std::uint8_t*>(module);
    const std::uint8_t* nt = base + Read<std::int32_t>(base, kLfanew);
    std::int32_t result = 0;
    if ((flags & kDetachHeader) != 0) {
        result = Detach(base, Read<std::uint32_t>(nt, kSizeOfHeaders), kLineHeader);
    } else {
        GameDebugLog(texts::kNotDetachingHeader);
    }
    const std::uint32_t sections = Read<std::uint16_t>(nt, kSectionCount);
    for (std::uint32_t i = 0; i < sections; ++i) {
        const std::uint8_t* section = nt + kFirstSection + Read<std::uint16_t>(nt, kOptionalSize) + i * kSectionSize;
        if ((flags & S3RE_CALL(kGetSectionDetachFlag, Win32_GetSectionDetachFlag)(section, nt)) !=
            0) {
            result = Detach(base + Read<std::uint32_t>(section, kSectionAddress),
                            Read<std::uint32_t>(section, kSectionVirtualSize), kLineSection);
        } else {
            GameDebugLog(texts::kNotDetachingSection);
        }
    }
    return static_cast<std::uint32_t>(result);
}

}  // namespace s3re::game
