// The crash report of Bruce Dawson's public ExceptionHandler.cpp (Game
// Developer, 1998) as compiled into S3.EXE (Win32\Detach.cpp's object
// file, Win32::priv): errorlog.txt next to the executable. Its two lookup
// helpers (GetFilePart, GetExceptionDescription) are in
// exception_handler.cpp.
//
// RecordExceptionInfo (0x0061b990): cdecl (EXCEPTION_POINTERS* data,
//   const char* message) -> 0 (EXCEPTION_CONTINUE_SEARCH). Only the first
//   call writes (g_crashReportWritten 0x7e9224): the exception line, the
//   system information, an access violation's address, the registers, 16
//   code bytes at EIP (each read under SEH: "?? "), a stack dump of up to
//   0x800 dwords up to the thread's stack base fs:[4] (under SEH), and the
//   module list. Called by the Win32::CStructuredException constructor
//   0x6147ac.
// hprintf (0x0061be90): cdecl (HANDLE, format, ...): wvsprintfA into a
//   2000-byte buffer, WriteFile of its lstrlenA bytes.
// RecordModuleList (0x0061bee0): ECX = the file: walks the address space
//   (VirtualQuery from 0 in pages of GetSystemInfo's page size, up to
//   4 * 0x40000000 / page size pages) and shows every committed region with
//   a new, higher allocation base as a module.
// ShowModuleInfo (0x0061bf80): fastcall (file, module): under SEH (the
//   module's headers are read): its path, and for an MZ / PE image its size
//   on disk, its time stamp and its file date.
// PrintTime (0x0061c110): ECX = the output, a FILETIME by value on the stack
//   (ret 8): local time as "month/day/year hh:mm:ss" (empty on failure).
// RecordSystemInformation (0x0061c1b0): ECX = the file: the time, the
//   program and user, the processors and the physical memory.
//
// The Windows functions are called through S3.EXE's import slots.

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "system/exceptions.h"
#include "test/callee_stub.h"
#include "msvc6/exception_record.h"
#include "test/difftest.h"

#include <windows.h>
#include <intrin.h>

#include <cstdarg>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
char* __cdecl Crt_strrchr(const char* s, int c);  // msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

const char* __fastcall Win32_GetFilePart(const char* path, void* edx);
const char* __fastcall Win32_GetExceptionDescription(std::uint32_t code, void* edx);

using RecordFileFn = void(__fastcall*)(void* file);

void __cdecl Win32_hprintf(void* file, const char* format, ...);
void __fastcall Win32_PrintTime(char* output, void* edx, FILETIME time);
void __fastcall Win32_ShowModuleInfo(void* file, const std::uint8_t* module);
void __fastcall Win32_RecordModuleList(void* file);
void __fastcall Win32_RecordSystemInformation(void* file);
int __cdecl Win32_RecordExceptionInfo(const ExceptionPointers* data, const char* message);

using HprintfFn = decltype(&Win32_hprintf);
S3RE_HOOK(0x0061be90, Win32_hprintf, HprintfFn, Original_Win32_hprintf, Win32_hprintf);
using PrintTimeFn = decltype(&Win32_PrintTime);
S3RE_HOOK(0x0061c110, Win32_PrintTime, PrintTimeFn, Original_Win32_PrintTime, Win32_PrintTime);
using ShowModuleInfoFn = decltype(&Win32_ShowModuleInfo);
S3RE_HOOK(0x0061bf80, Win32_ShowModuleInfo, ShowModuleInfoFn, Original_Win32_ShowModuleInfo, Win32_ShowModuleInfo);
S3RE_HOOK(0x0061bee0, Win32_RecordModuleList, decltype(&Win32_RecordModuleList), Original_Win32_RecordModuleList, Win32_RecordModuleList);
S3RE_HOOK(0x0061c1b0, Win32_RecordSystemInformation, decltype(&Win32_RecordSystemInformation), Original_Win32_RecordSystemInformation,
          Win32_RecordSystemInformation);
using RecordExceptionInfoFn = decltype(&Win32_RecordExceptionInfo);
S3RE_HOOK(0x0061b990, Win32_RecordExceptionInfo, RecordExceptionInfoFn, Original_Win32_RecordExceptionInfo,
          Win32_RecordExceptionInfo);

namespace {

namespace t = game::texts;
using namespace game;

constexpr std::uint32_t kPathSize = 260;          // MAX_PATH
constexpr std::uint32_t kPrintBufferSize = 2000;  // hprintf's buffer
constexpr std::uint32_t kTimeTextSize = 100;
constexpr std::uint32_t kUserNameSize = 200;
constexpr std::uint32_t kAccessViolationTextSize = 1000;
constexpr std::uint32_t kMemoryInfoSize = sizeof(MEMORY_BASIC_INFORMATION);  // 28
constexpr std::uint32_t kMemoryStatusSize = sizeof(MEMORYSTATUS);            // 32
constexpr std::uint32_t kAddressSpacePages = 0x40000000;  // times 4 pages of 1 byte: the whole 4 GB
constexpr std::uint32_t kSkipWhenUnknown = 0x10000;  // bytes skipped where VirtualQuery fails
constexpr std::uint16_t kMzSignature = 0x5A4D;
constexpr std::uint32_t kPeSignature = 0x4550;
constexpr std::uint32_t kPeHeaderOffset = 0x3c;      // IMAGE_DOS_HEADER::e_lfanew
constexpr std::uint32_t kPeTimeStampOffset = 8;      // IMAGE_NT_HEADERS: FileHeader.TimeDateStamp
constexpr std::uint32_t kAccessViolation = 0xC0000005;
constexpr int kCodeBytes = 16;
constexpr std::uint32_t kMaxStackDump = 0x800;  // dwords
constexpr int kStackColumns = 8;
constexpr std::uint32_t kStackTextSize = 1000;
constexpr std::uint32_t kStackSafetyZone = 50;
constexpr std::uintptr_t kStrrchr = 0x00622aa0;  // CRT strrchr, cdecl
constexpr int kPeriod = '.';
constexpr std::uint32_t kDosYearBase = 1980;
constexpr std::uint32_t kBytesPerMegabyte = 1024 * 1024;

std::uint32_t ReadDword(const void* address) {
    std::uint32_t value;
    std::memcpy(&value, address, 4);
    return value;
}

// MS-DOS date and time fields (FileTimeToDosDateTime).
std::uint32_t DosMonth(std::uint32_t date) { return (date >> 5) & 15; }
std::uint32_t DosDay(std::uint32_t date) { return date & 31; }
std::uint32_t DosYear(std::uint32_t date) { return (date >> 9) + kDosYearBase; }
// The report walks the address space page by page.
const void* PageAddress(std::uint32_t page, std::uint32_t pageSize) {
    return reinterpret_cast<const void*>(static_cast<std::uintptr_t>(page * pageSize));
}

std::uint32_t DosHour(std::uint32_t time) { return time >> 11; }
std::uint32_t DosMinute(std::uint32_t time) { return (time >> 5) & 63; }
std::uint32_t DosSecond(std::uint32_t time) { return (time & 31) * 2; }

#ifdef _WIN64
std::uintptr_t CodeAddress(const CONTEXT* context) { return context->Rip; }
std::uintptr_t StackAddress(const CONTEXT* context) { return context->Rsp; }
std::uintptr_t StackBase() {
    return __readgsqword(FIELD_OFFSET(NT_TIB, StackBase));
}
#else
std::uintptr_t CodeAddress(const CONTEXT* context) { return context->Eip; }
std::uintptr_t StackAddress(const CONTEXT* context) { return context->Esp; }
std::uintptr_t StackBase() { return __readfsdword(4); }  // NT_TIB::StackBase
#endif

// The module file names of the exception line: "Unknown" unless EIP lies in
// a region whose allocation base has a file name.
const char* CrashModuleName(const CONTEXT* context, char* path) {
    MEMORY_BASIC_INFORMATION info;
    if (g_importVirtualQuery.get()(msvc6::ContextPointer(CodeAddress(context)), &info, kMemoryInfoSize) != 0 &&
        g_importGetModuleFileNameA.get()(info.AllocationBase, path, kPathSize) > 0) {
        return Win32_GetFilePart(path, nullptr);
    }
    return t::kCrashUnknown.c_str();
}

#ifdef _WIN64
// (The report's format has eight digits: the low half of each register.
// s3re.log has them whole, crash_log.cpp.)
void PrintRegisters(void* file, const CONTEXT* c) {
    Win32_hprintf(file, t::kCrashRegisters.c_str());
    Win32_hprintf(file, t::kCrashRegistersEax.c_str(), c->Rax, c->SegCs, c->Rip, c->EFlags);
    Win32_hprintf(file, t::kCrashRegistersEbx.c_str(), c->Rbx, c->SegSs, c->Rsp, c->Rbp);
    Win32_hprintf(file, t::kCrashRegistersEcx.c_str(), c->Rcx, c->SegDs, c->Rsi, c->SegFs);
    Win32_hprintf(file, t::kCrashRegistersEdx.c_str(), c->Rdx, c->SegEs, c->Rdi, c->SegGs);
}
#else
void PrintRegisters(void* file, const CONTEXT* c) {
    Win32_hprintf(file, t::kCrashRegisters.c_str());
    Win32_hprintf(file, t::kCrashRegistersEax.c_str(), c->Eax, c->SegCs, c->Eip, c->EFlags);
    Win32_hprintf(file, t::kCrashRegistersEbx.c_str(), c->Ebx, c->SegSs, c->Esp, c->Ebp);
    Win32_hprintf(file, t::kCrashRegistersEcx.c_str(), c->Ecx, c->SegDs, c->Esi, c->SegFs);
    Win32_hprintf(file, t::kCrashRegistersEdx.c_str(), c->Edx, c->SegEs, c->Edi, c->SegGs);
}
#endif

// The 16 bytes at EIP, each read under SEH ("?? " for an unreadable one).
void PrintCodeBytes(void* file, const std::uint8_t* code) {
    Win32_hprintf(file, t::kCrashCodeBytes.c_str());
    for (int i = 0; i < kCodeBytes; ++i) {
        __try {
            Win32_hprintf(file, t::kCrashCodeByte.c_str(), code[i]);
        } __except (msvc6::kCaught) {
            Win32_hprintf(file, t::kCrashUnreadableByte.c_str());
        }
    }
}

// The stack from ESP up to the thread's stack base (at most 0x800 dwords),
// 8 per line, written in parts of at most ~950 characters.
void PrintStackDump(void* file, std::uintptr_t esp) {
    const std::uint8_t* const dump = msvc6::ContextPointer(esp);
    std::uintptr_t stack = esp;
    std::uintptr_t top = StackBase();
    if (top > stack + kMaxStackDump * 4) {
        top = stack + kMaxStackDump * 4;
    }
    int count = 0;
    char text[kStackTextSize];
    text[0] = *t::kEmpty.c_str();
    std::memset(text + 1, 0, kStackTextSize - 1);
    char* const nearEnd = text + kStackTextSize - kStackSafetyZone;
    for (;;) {
        char* output = text;
        while (stack + 4 <= top) {
            if (count % kStackColumns == 0) {
                output += g_importWsprintfA.get()(output, t::kCrashStackAddress.c_str(), stack);
            }
            const char* suffix = t::kSpace.c_str();
            ++count;
            if (count % kStackColumns == 0 || stack + 8 > top) {
                suffix = t::kCrashNewLine.c_str();
            }
            output += g_importWsprintfA.get()(output, t::kCrashStackValue.c_str(),
                                              ReadDword(dump + (stack - esp)), suffix);
            stack += 4;
            if (output > nearEnd) {
                break;
            }
        }
        if (output <= nearEnd) {
            Win32_hprintf(file, t::kPercentS.c_str(), text);
            return;
        }
        Win32_hprintf(file, t::kPercentS.c_str(), text);
        text[0] = 0;
    }
}

void PrintStackDumpGuarded(void* file, std::uintptr_t esp) {
    Win32_hprintf(file, t::kCrashStackDump.c_str());  // (before the original's __try)
    __try {
        PrintStackDump(file, esp);
    } __except (msvc6::kCaught) {
        Win32_hprintf(file, t::kCrashStackDumpFailed.c_str());
    }
}

// ShowModuleInfo's body (read under SEH by the caller).
void ShowModule(void* file, const std::uint8_t* module) {
    char path[kPathSize];
    if (g_importGetModuleFileNameA.get()(module, path, kPathSize) == 0) {
        return;
    }
    std::uint16_t mz;
    std::memcpy(&mz, module, 2);
    if (mz != kMzSignature) {
        return;
    }
    const std::uint8_t* const headers = module + static_cast<std::int32_t>(ReadDword(module + kPeHeaderOffset));
    if (ReadDword(headers) != kPeSignature) {
        return;
    }
    void* const image = g_importCreateFileA.get()(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                                  FILE_ATTRIBUTE_NORMAL, nullptr);
    char timeText[kTimeTextSize];
    timeText[0] = *t::kEmpty.c_str();
    std::memset(timeText + 1, 0, kTimeTextSize - 1);
    std::uint32_t fileSize = 0;
    if (image != INVALID_HANDLE_VALUE) {
        fileSize = g_importGetFileSize.get()(image, nullptr);
        FILETIME lastWrite;
        if (g_importGetFileTime.get()(image, nullptr, nullptr, &lastWrite) != 0) {
            g_importWsprintfA.get()(timeText, t::kCrashFileDate.c_str());
            Win32_PrintTime(timeText + g_importLstrlenA.get()(timeText), nullptr, lastWrite);
        }
        g_importCloseHandle.get()(image);
    }
    Win32_hprintf(file, t::kCrashModuleLine.c_str(), path, module, fileSize,
                  ReadDword(headers + kPeTimeStampOffset), timeText);
}

}  // namespace

// Purpose: The printf of the crash report: formats into a buffer and
// writes it to the report file.
void __cdecl Win32_hprintf(void* file, const char* format, ...) {
    char buffer[kPrintBufferSize];
    va_list arguments;
    va_start(arguments, format);
    g_importWvsprintfA.get()(buffer, format, arguments);
    va_end(arguments);
    std::uint32_t written;
    g_importWriteFile.get()(file, buffer, static_cast<std::uint32_t>(g_importLstrlenA.get()(buffer)), &written,
                            nullptr);
}

// Purpose: A file time as local "month/day/year hh:mm:ss" for the crash
// report (an empty text when it can't be converted).
void __fastcall Win32_PrintTime(char* output, void* /*edx*/, FILETIME time) {
    std::uint16_t date;
    std::uint16_t timeOfDay;
    if (g_importFileTimeToLocalFileTime.get()(&time, &time) == 0 ||
        g_importFileTimeToDosDateTime.get()(&time, &date, &timeOfDay) == 0) {
        output[0] = 0;
        return;
    }
    g_importWsprintfA.get()(output, t::kCrashTime.c_str(), DosMonth(date), DosDay(date), DosYear(date),
                            DosHour(timeOfDay), DosMinute(timeOfDay), DosSecond(timeOfDay));
}

// Purpose: One line of the crash report's module list: a loaded module's
// path, address, size on disk, time stamp and file date.
void __fastcall Win32_ShowModuleInfo(void* file, const std::uint8_t* module) {
    __try {
        ShowModule(file, module);
    } __except (msvc6::kCaught) {
    }
}

// Purpose: The crash report's module list: every module found by walking
// the address space.
#ifdef _WIN64
// (In 64 bits up to the program's highest address, region by region.)
void __fastcall Win32_RecordModuleList(void* file) {
    Win32_hprintf(file, t::kCrashModuleList.c_str());
    SYSTEM_INFO system;
    g_importGetSystemInfo.get()(&system);
    const auto* address = static_cast<const std::uint8_t*>(nullptr);
    const auto* const end = static_cast<const std::uint8_t*>(system.lpMaximumApplicationAddress);
    const void* lastAllocationBase = nullptr;
    while (address < end) {
        MEMORY_BASIC_INFORMATION info;
        if (g_importVirtualQuery.get()(address, &info, kMemoryInfoSize) == 0 || info.RegionSize == 0) {
            address += kSkipWhenUnknown;
            continue;
        }
        address = static_cast<const std::uint8_t*>(info.BaseAddress) + info.RegionSize;
        if (info.State == MEM_COMMIT && info.AllocationBase > lastAllocationBase) {
            lastAllocationBase = info.AllocationBase;
            Win32_ShowModuleInfo(file, static_cast<const std::uint8_t*>(info.AllocationBase));
        }
    }
}
#else
void __fastcall Win32_RecordModuleList(void* file) {
    Win32_hprintf(file, t::kCrashModuleList.c_str());
    SYSTEM_INFO system;
    g_importGetSystemInfo.get()(&system);
    const std::uint32_t pageSize = system.dwPageSize;
    const std::uint32_t pageLimit = kAddressSpacePages / pageSize * 4;
    const void* lastAllocationBase = nullptr;
    std::uint32_t page = 0;
    while (page < pageLimit) {
        MEMORY_BASIC_INFORMATION info;
        if (g_importVirtualQuery.get()(PageAddress(page, pageSize), &info, kMemoryInfoSize) != 0 &&
            info.RegionSize > 0) {
            page += static_cast<std::uint32_t>(info.RegionSize) / pageSize;
            if (info.State == MEM_COMMIT && info.AllocationBase > lastAllocationBase) {
                lastAllocationBase = info.AllocationBase;
                Win32_ShowModuleInfo(file, static_cast<const std::uint8_t*>(info.AllocationBase));
            }
        } else {
            page += kSkipWhenUnknown / pageSize;
        }
    }
}
#endif

// Purpose: The crash report's system part: when, which program and user,
// the processors and the memory.
void __fastcall Win32_RecordSystemInformation(void* file) {
    FILETIME now;
    g_importGetSystemTimeAsFileTime.get()(&now);
    char timeText[kTimeTextSize];
    Win32_PrintTime(timeText, nullptr, now);
    Win32_hprintf(file, t::kCrashOccurredAt.c_str(), timeText);
    char moduleName[kPathSize];
    if (g_importGetModuleFileNameA.get()(nullptr, moduleName, kPathSize) == 0) {
        g_importLstrcpyA.get()(moduleName, t::kCrashUnknown.c_str());
    }
    char userName[kUserNameSize];
    std::uint32_t userNameSize = kUserNameSize;
    if (g_importGetUserNameA.get()(userName, &userNameSize) == 0) {
        g_importLstrcpyA.get()(userName, t::kCrashUnknown.c_str());
    }
    Win32_hprintf(file, t::kCrashRunBy.c_str(), moduleName, userName);
    SYSTEM_INFO system;
    g_importGetSystemInfo.get()(&system);
    Win32_hprintf(file, t::kCrashProcessors.c_str(), system.dwNumberOfProcessors, system.dwProcessorType);
    MEMORYSTATUS memory;
    memory.dwLength = kMemoryStatusSize;
    g_importGlobalMemoryStatus.get()(&memory);
    Win32_hprintf(file, t::kCrashMemory.c_str(),
                  (memory.dwTotalPhys + kBytesPerMegabyte - 1) / kBytesPerMegabyte);
}

// Purpose: Writes the crash report errorlog.txt next to the game's
// executable for the first exception that reaches the game's structured
// exception handler; the exception goes on to the next handler.
int __cdecl Win32_RecordExceptionInfo(const ExceptionPointers* data, const char* message) {
    if (g_crashReportWritten.get() != 0) {
        return msvc6::kNotCaught;
    }
    g_crashReportWritten.get() = 1;
    char fileName[kPathSize];
    std::memcpy(fileName, t::kCrashUnknown.c_str(), 8);  // "Unknown" and its zero
    std::memset(fileName + 8, 0, kPathSize - 8);
    char modulePath[kPathSize];
    if (g_importGetModuleFileNameA.get()(nullptr, modulePath, kPathSize) == 0) {
        modulePath[0] = 0;
    }
    // The program's name without its extension; the report goes next to it.
    char* const filePart = const_cast<char*>(Win32_GetFilePart(modulePath, nullptr));
    g_importLstrcpyA.get()(fileName, filePart);
    char* const period = S3RE_CALL(kStrrchr, msvc6::Crt_strrchr)(fileName, kPeriod);
    if (period != nullptr) {
        *period = 0;
    }
    g_importLstrcpyA.get()(filePart, t::kCrashLogFile.c_str());
    void* const file = g_importCreateFileA.get()(modulePath, GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                                                 FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        g_importOutputDebugStringA.get()(t::kCrashLogCreateError.c_str());
        return msvc6::kNotCaught;
    }
    g_importSetFilePointer.get()(file, 0, nullptr, FILE_END);
    Win32_hprintf(file, t::kCrashSeparator.c_str());

    const auto* const exception = reinterpret_cast<const EXCEPTION_RECORD*>(data->record);
    const auto* const context = reinterpret_cast<const CONTEXT*>(data->state);
    char crashModulePath[kPathSize];
    const char* const crashModule = CrashModuleName(context, crashModulePath);
    Win32_hprintf(file, t::kCrashCaused.c_str(), fileName,
                  Win32_GetExceptionDescription(exception->ExceptionCode, nullptr), crashModule, context->SegCs,
                  CodeAddress(context));
    Win32_hprintf(file, t::kCrashHandlerCalledIn.c_str(), message);
    Win32_RecordSystemInformation(file);
    if (exception->ExceptionCode == kAccessViolation && exception->NumberParameters >= 2) {
        char text[kAccessViolationTextSize];
        const char* const access =
            exception->ExceptionInformation[0] != 0 ? t::kCrashWriteTo.c_str() : t::kCrashReadFrom.c_str();
        g_importWsprintfA.get()(text, t::kCrashAccessViolation.c_str(), access, exception->ExceptionInformation[1]);
        Win32_hprintf(file, t::kPercentS.c_str(), text);
    }
    Win32_hprintf(file, t::kCrashNewLine.c_str());
    PrintRegisters(file, context);
    PrintCodeBytes(file, msvc6::ContextPointer(CodeAddress(context)));
    PrintStackDumpGuarded(file, StackAddress(context));
    Win32_RecordModuleList(file);
    g_importCloseHandle.get()(file);
    return msvc6::kNotCaught;
}

}  // namespace s3re::thirdparty

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the original and ours with the same scripted Windows functions
// (import slots patched; wvsprintfA, wsprintfA, lstrlenA, lstrcpyA and the
// file-time conversions stay real): every call logged, WriteFile by the
// text written. Fake modules are VirtualAlloc'ed blocks with random MZ / PE
// headers (sometimes an e_lfanew that faults, so ShowModuleInfo's SEH runs);
// RecordExceptionInfo gets code bytes that are readable, unreadable or cut
// off, and a stack dump of 0x800 dwords deep below the test's own frames
// (filled with random values right before the call), or one below the
// thread's committed stack (StackLimit - 64 KB: the dump faults).
// The originals' calls of the other report functions reach ours (hooked).

namespace s3re::thirdparty {
namespace {

constexpr int kFakeModules = 3;
constexpr std::uint32_t kFakeModuleSize = 0x10000;
constexpr std::uint32_t kDumpBytes = 0x2000;
constexpr std::uint32_t kDumpDepth = 0x18000;  // below the test's ESP

struct ReportFake {
    explicit ReportFake(std::uint64_t seed) : rng(seed) {}
    test::Rng rng;
    std::vector<std::string> log;
    std::uint32_t pageSize = 0x1000;
    std::uint32_t handles = 0;
};

ReportFake* g_fake = nullptr;
std::uint8_t* g_modules[kFakeModules] = {};
std::uint8_t* g_reserved = nullptr;  // reserved, not committed: reading it faults

void Log(const char* format, ...) {
    char text[700];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    g_fake->log.push_back(text);
}

void* __stdcall FakeCreateFile(const char* name, std::uint32_t access, std::uint32_t share, void* security,
                               std::uint32_t disposition, std::uint32_t flags, void* templateFile) {
    Log("CreateFileA %s %x %x %p %x %x %p", name, access, share, security, disposition, flags, templateFile);
    if (g_fake->rng.Chance(1, 6)) {
        return INVALID_HANDLE_VALUE;
    }
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x100 + ++g_fake->handles));
}

std::uint32_t __stdcall FakeSetFilePointer(void* file, std::int32_t low, std::int32_t* high, std::uint32_t method) {
    Log("SetFilePointer %p %d %p %u", file, low, high, method);
    return 0;
}

int __stdcall FakeWriteFile(void* file, char* buffer, std::uint32_t size, std::uint32_t* done,
                            void* overlapped) {
    Log("WriteFile %p %u %d %p [%s]", file, size, done != nullptr, overlapped,
        std::string(buffer, size).c_str());
    *done = size;
    return g_fake->rng.Chance(1, 8) ? 0 : 1;
}

int __stdcall FakeCloseHandle(void* file) {
    Log("CloseHandle %p", file);
    return 1;
}

std::uint32_t __stdcall FakeGetModuleFileName(const void* module, char* buffer, std::uint32_t size) {
    Log("GetModuleFileNameA %p %u", module, size);
    if (g_fake->rng.Chance(1, 8)) {
        return 0;
    }
    const char* const names[] = {"C:\\S3\\S3.EXE", "C:\\Games\\S3\\bin\\s3_multi.exe", "noext", "D:\\a.b\\c"};
    std::strcpy(buffer, names[g_fake->rng.Below(4)]);
    return static_cast<std::uint32_t>(std::strlen(buffer));
}

void FillRegion(MEMORY_BASIC_INFORMATION* info, std::uintptr_t page, std::uintptr_t base, std::uintptr_t end,
                std::uint32_t state) {
    std::memset(info, 0, sizeof(*info));
    info->BaseAddress = reinterpret_cast<void*>(page);
    info->AllocationBase = reinterpret_cast<void*>(base);
    info->RegionSize = end - page;
    info->State = state;
}

std::uint32_t __stdcall FakeVirtualQuery(const void* address, MEMORY_BASIC_INFORMATION* info, std::uint32_t size) {
    const std::uintptr_t a = reinterpret_cast<std::uintptr_t>(address);
    if (a >= 0x80000000u) {
        return 0;  // not logged: the walk makes 32,768 such calls (the next logged call shows where it went on)
    }
    Log("VirtualQuery %p %u", address, size);
    if (g_fake->rng.Chance(1, 16)) {
        return 0;
    }
    const std::uintptr_t page = a & ~static_cast<std::uintptr_t>(0xfff);
    std::uintptr_t next = 0x80000000u;
    for (std::uint8_t* module : g_modules) {
        const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(module);
        if (base <= a && a < base + kFakeModuleSize) {
            FillRegion(info, page, base, base + kFakeModuleSize, MEM_COMMIT);
            return sizeof(*info);
        }
        if (base > a && base < next) {
            next = base;
        }
    }
    const bool empty = g_fake->rng.Chance(1, 8);
    const bool committed = g_fake->rng.Chance(1, 8);
    FillRegion(info, page, page, empty ? page : next, committed ? MEM_COMMIT : MEM_FREE);
    return sizeof(*info);
}

void __stdcall FakeGetSystemInfo(SYSTEM_INFO* info) {
    Log("GetSystemInfo");
    g_fake->rng.Fill(info, sizeof(*info));
    info->dwPageSize = g_fake->pageSize;
}

std::uint32_t __stdcall FakeGetFileSize(void* file, std::uint32_t* high) {
    Log("GetFileSize %p %p", file, high);
    return g_fake->rng.Next32();
}

void RandomFileTime(FILETIME* time, std::uint32_t high) {
    time->dwLowDateTime = g_fake->rng.Next32();
    time->dwHighDateTime = g_fake->rng.Chance(1, 8) ? g_fake->rng.Next32() : high + g_fake->rng.Below(0x80000);
}

int __stdcall FakeGetFileTime(void* file, void* creation, void* access, FILETIME* write) {
    Log("GetFileTime %p %p %p %d", file, creation, access, write != nullptr);
    if (g_fake->rng.Chance(1, 5)) {
        return 0;
    }
    RandomFileTime(write, 0x01b00000);
    return 1;
}

void __stdcall FakeGetSystemTimeAsFileTime(FILETIME* time) {
    Log("GetSystemTimeAsFileTime");
    RandomFileTime(time, 0x01d00000);
}

int __stdcall FakeGetUserName(char* buffer, std::uint32_t* size) {
    Log("GetUserNameA %u", *size);
    if (g_fake->rng.Chance(1, 4)) {
        return 0;
    }
    std::strcpy(buffer, g_fake->rng.Chance(1, 2) ? "Siedler" : "");
    *size = static_cast<std::uint32_t>(std::strlen(buffer)) + 1;
    return 1;
}

void __stdcall FakeGlobalMemoryStatus(MEMORYSTATUS* status) {
    Log("GlobalMemoryStatus %u", status->dwLength);
    const std::uint32_t length = status->dwLength;
    g_fake->rng.Fill(status, sizeof(*status));
    status->dwLength = length;
}

void __stdcall FakeOutputDebugString(const char* text) {
    Log("OutputDebugStringA %s", text);
}

struct FakeSlot {
    std::uintptr_t slot;
    const void* fake;
};

const FakeSlot kFakeSlots[] = {
    {g_importCreateFileA.address(), reinterpret_cast<const void*>(&FakeCreateFile)},
    {g_importSetFilePointer.address(), reinterpret_cast<const void*>(&FakeSetFilePointer)},
    {g_importWriteFile.address(), reinterpret_cast<const void*>(&FakeWriteFile)},
    {g_importCloseHandle.address(), reinterpret_cast<const void*>(&FakeCloseHandle)},
    {g_importGetModuleFileNameA.address(), reinterpret_cast<const void*>(&FakeGetModuleFileName)},
    {g_importVirtualQuery.address(), reinterpret_cast<const void*>(&FakeVirtualQuery)},
    {g_importGetSystemInfo.address(), reinterpret_cast<const void*>(&FakeGetSystemInfo)},
    {g_importGetFileSize.address(), reinterpret_cast<const void*>(&FakeGetFileSize)},
    {g_importGetFileTime.address(), reinterpret_cast<const void*>(&FakeGetFileTime)},
    {g_importGetSystemTimeAsFileTime.address(), reinterpret_cast<const void*>(&FakeGetSystemTimeAsFileTime)},
    {g_importGetUserNameA.address(), reinterpret_cast<const void*>(&FakeGetUserName)},
    {g_importGlobalMemoryStatus.address(), reinterpret_cast<const void*>(&FakeGlobalMemoryStatus)},
    {g_importOutputDebugStringA.address(), reinterpret_cast<const void*>(&FakeOutputDebugString)},
};

// The fake module blocks (allocated once) get new random headers.
void PrepareModules(test::Rng& rng) {
    for (std::uint8_t*& module : g_modules) {
        if (module == nullptr) {
            module = static_cast<std::uint8_t*>(
                VirtualAlloc(nullptr, kFakeModuleSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        }
        rng.Fill(module, 0x400);
        if (rng.Chance(3, 4)) {
            module[0] = 0x4d;  // "MZ"
            module[1] = 0x5a;
            const std::uint32_t lfanew = rng.Chance(1, 6) ? 0x7ff00000u : 0x80 + 8 * rng.Below(32);
            std::memcpy(module + 0x3c, &lfanew, 4);
            if (lfanew < 0x400 && rng.Chance(3, 4)) {  // noqa-style: PE header offsets
                const std::uint32_t pe = 0x4550;
                std::memcpy(module + lfanew, &pe, 4);
            }
        }
    }
    if (g_reserved == nullptr) {
        g_reserved = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, 0x10000, MEM_RESERVE, PAGE_NOACCESS));
    }
}

struct Exception {
    EXCEPTION_RECORD record;
    CONTEXT context;
    EXCEPTION_POINTERS pointers;
    bool dumped;  // the dump reads `stack` (copied below ESP before the call)
    std::uint8_t stack[kDumpBytes];
};

// Commits the stack far enough below the caller (__chkstk touches every page).
__declspec(noinline) void CommitStack() {
    volatile std::uint8_t pages[kDumpDepth + 0x2000];
    pages[0] = 0;
    pages[sizeof(pages) - 1] = 0;
}

void MakeException(test::Rng& rng, Exception* e) {
    rng.Fill(&e->record, sizeof(e->record));
    rng.Fill(&e->context, sizeof(e->context));
    const std::uint32_t codes[] = {0xC0000005, 0xC0000005, 0xC0000094, 0xE06D7363, 0x80000003, rng.Next32()};
    e->record.ExceptionCode = codes[rng.Below(6)];
    e->record.NumberParameters = rng.Below(4);
    e->record.ExceptionInformation[0] = rng.Below(2);
    const std::uintptr_t module = reinterpret_cast<std::uintptr_t>(g_modules[rng.Below(kFakeModules)]);
    const std::uintptr_t eips[] = {module + rng.Below(0x400), 0x10, module + kFakeModuleSize - 1 - rng.Below(16),
                                   reinterpret_cast<std::uintptr_t>(g_reserved)};
    e->context.Eip = static_cast<DWORD>(eips[rng.Below(4)]);
    CommitStack();
    const NT_TIB* const tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    const std::uintptr_t here = reinterpret_cast<std::uintptr_t>(&e);
    e->dumped = rng.Chance(4, 5);
    if (e->dumped) {
        rng.Fill(e->stack, sizeof(e->stack));
        e->context.Esp = static_cast<DWORD>(here - kDumpDepth + 4 * rng.Below(0x400));
    } else {
        e->context.Esp = static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(tib->StackLimit) - 0x10000);
    }
    e->pointers.ExceptionRecord = &e->record;
    e->pointers.ContextRecord = &e->context;
}

struct ReportOps {
    HprintfFn hprintf;
    PrintTimeFn printTime;
    ShowModuleInfoFn showModule;
    RecordFileFn moduleList;
    RecordFileFn systemInformation;
    RecordExceptionInfoFn exceptionInfo;
};

struct ReportOutcome {
    std::vector<std::string> log;
    std::uint32_t eax = 0;
    std::uint32_t written = 0;
    char text[100] = {};
};

// One call of operation `op` with fresh fakes made from `seed`.
ReportOutcome RunReport(const ReportOps& ops, int op, std::uint64_t seed, std::uint32_t pageSize, std::uint32_t a,
                        const FILETIME& time, const Exception* exception, std::uint32_t written) {
    ReportFake fake(seed);
    fake.pageSize = pageSize;
    g_fake = &fake;
    for (const FakeSlot& slot : kFakeSlots) {
        test::PatchBytes(slot.slot, &slot.fake, sizeof(slot.fake));
    }
    ReportOutcome out;
    void* const file = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x77));
    switch (op) {
    case 0:
        ops.hprintf(file, "%s|%d|%08x|%c|%u|%-5s|", "text", static_cast<int>(a), a, 'A' + static_cast<int>(a % 26),
                    a, a % 3 == 0 ? "" : "ab");
        break;
    case 1:
        std::memset(out.text, 0x5a, sizeof(out.text));
        ops.printTime(out.text, nullptr, time);
        break;
    case 2: {
        const std::uint8_t* modules[] = {g_modules[0], g_modules[1], g_modules[2], g_reserved};
        ops.showModule(file, modules[a % 4]);
        break;
    }
    case 3:
        ops.moduleList(file);
        break;
    case 4:
        ops.systemInformation(file);
        break;
    default: {
        g_crashReportWritten.get() = written;
        if (exception->dumped) {
            std::memcpy(reinterpret_cast<void*>(exception->context.Esp), exception->stack, sizeof(exception->stack));
        }
        out.eax = static_cast<std::uint32_t>(ops.exceptionInfo(reinterpret_cast<const ExceptionPointers*>(&exception->pointers), a % 2 ? "CLogicThread" : ""));
        out.written = g_crashReportWritten.get();
        break;
    }
    }
    for (const FakeSlot& slot : kFakeSlots) {
        test::UnpatchBytes(slot.slot);
    }
    g_fake = nullptr;
    out.log = std::move(fake.log);
    return out;
}

void CompareReports(test::Context& ctx, const ReportOps& candidate, int cases) {
    const ReportOps original{Original_Win32_hprintf, Original_Win32_PrintTime, Original_Win32_ShowModuleInfo,
                             Original_Win32_RecordModuleList, Original_Win32_RecordSystemInformation,
                             Original_Win32_RecordExceptionInfo};
    const std::uint32_t savedWritten = g_crashReportWritten.get();
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        PrepareModules(rng);
        const int op = static_cast<int>(rng.Below(6));
        const std::uint64_t seed = rng.Next64();
        const std::uint32_t pageSize = rng.Chance(1, 4) ? 0x10000 : 0x1000;
        const std::uint32_t a = rng.Next32();
        FILETIME time{rng.Next32(), rng.Chance(1, 6) ? rng.Next32() : 0x01c00000 + rng.Below(0x100000)};
        Exception exception;
        MakeException(rng, &exception);
        const std::uint32_t written = rng.Chance(1, 8) ? 1 : 0;
        const ReportOutcome x = RunReport(original, op, seed, pageSize, a, time, &exception, written);
        const ReportOutcome y = RunReport(candidate, op, seed, pageSize, a, time, &exception, written);
        bool same = S3RE_EXPECT_EQ(x.log.size(), y.log.size());
        for (std::size_t k = 0; same && k < x.log.size(); ++k) {
            if (x.log[k] != y.log[k]) {
                ctx.Fail(__FILE__, __LINE__, "  call %u: original \"%.300s\", ours \"%.300s\"",
                         static_cast<unsigned>(k), x.log[k].c_str(), y.log[k].c_str());
                same = false;
            }
        }
        same &= S3RE_EXPECT_EQ(x.eax, y.eax);
        same &= S3RE_EXPECT_EQ(x.written, y.written);
        same &= S3RE_EXPECT_MEM_EQ(x.text, y.text, sizeof(x.text));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d", i, op);
            break;
        }
    }
    g_crashReportWritten.get() = savedWritten;
}

// A deliberately wrong one: an extra line after the system information.
void __fastcall WrongSystemInformation(void* file) {
    Win32_RecordSystemInformation(file);
    Win32_hprintf(file, game::texts::kCrashNewLine.c_str());
}

}  // namespace

S3RE_TEST(ExceptionReport_MatchOriginal) {
    CompareReports(ctx, {&Win32_hprintf, &Win32_PrintTime, &Win32_ShowModuleInfo, &Win32_RecordModuleList,
                         &Win32_RecordSystemInformation, &Win32_RecordExceptionInfo},
                   1500);
}

S3RE_TEST(ExceptionReport_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareReports(probe, {&Win32_hprintf, &Win32_PrintTime, &Win32_ShowModuleInfo, &Win32_RecordModuleList,
                           &WrongSystemInformation, &Win32_RecordExceptionInfo},
                   200);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::thirdparty
#endif  // S3RE_WITH_TESTS
