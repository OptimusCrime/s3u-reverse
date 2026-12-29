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

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "system/exceptions.h"
#include "system/files.h"
#include "system/memory.h"
#include "system/program.h"
#include "system/threads.h"
#include "msvc6/exception_record.h"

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

std::uintptr_t CodeAddress(const ProcessorState* context) { return context->rip; }
std::uintptr_t StackAddress(const ProcessorState* context) { return context->rsp; }
std::uintptr_t StackBase() {
    return __readgsqword(FIELD_OFFSET(NT_TIB, StackBase));
}

// The module file names of the exception line: "Unknown" unless EIP lies in
// a region whose allocation base has a file name.
const char* CrashModuleName(const ProcessorState* context, char* path) {
    MEMORY_BASIC_INFORMATION info;
    if (DescribeMemory(msvc6::ContextPointer(CodeAddress(context)), &info, kMemoryInfoSize) != 0 &&
        FileOfLibrary(info.AllocationBase, path, kPathSize) > 0) {
        return Win32_GetFilePart(path, nullptr);
    }
    return t::kCrashUnknown.c_str();
}

// (The report's format has eight digits: the low half of each register.
// s3re.log has them whole, crash_log.cpp.)
void PrintRegisters(void* file, const ProcessorState* c) {
    Win32_hprintf(file, t::kCrashRegisters.c_str());
    Win32_hprintf(file, t::kCrashRegistersEax.c_str(), c->rax, c->cs, c->rip, c->flags);
    Win32_hprintf(file, t::kCrashRegistersEbx.c_str(), c->rbx, c->ss, c->rsp, c->rbp);
    Win32_hprintf(file, t::kCrashRegistersEcx.c_str(), c->rcx, c->ds, c->rsi, c->fs);
    Win32_hprintf(file, t::kCrashRegistersEdx.c_str(), c->rdx, c->es, c->rdi, c->gs);
}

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
    if (FileOfLibrary(module, path, kPathSize) == 0) {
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
    void* const image = OpenFileHandle(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                                  FILE_ATTRIBUTE_NORMAL, nullptr);
    char timeText[kTimeTextSize];
    timeText[0] = *t::kEmpty.c_str();
    std::memset(timeText + 1, 0, kTimeTextSize - 1);
    std::uint32_t fileSize = 0;
    if (image != INVALID_HANDLE_VALUE) {
        fileSize = SizeOfFile(image, nullptr);
        FILETIME lastWrite;
        if (g_importGetFileTime.get()(image, nullptr, nullptr, &lastWrite) != 0) {
            g_importWsprintfA.get()(timeText, t::kCrashFileDate.c_str());
            Win32_PrintTime(timeText + g_importLstrlenA.get()(timeText), nullptr, lastWrite);
        }
        CloseObject(image);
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
    WriteToFile(file, buffer, static_cast<std::uint32_t>(g_importLstrlenA.get()(buffer)), &written,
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
// (In 64 bits up to the program's highest address, region by region.)
void __fastcall Win32_RecordModuleList(void* file) {
    Win32_hprintf(file, t::kCrashModuleList.c_str());
    SYSTEM_INFO system;
    DescribeComputer(&system);
    const auto* address = static_cast<const std::uint8_t*>(nullptr);
    const auto* const end = static_cast<const std::uint8_t*>(system.lpMaximumApplicationAddress);
    const void* lastAllocationBase = nullptr;
    while (address < end) {
        MEMORY_BASIC_INFORMATION info;
        if (DescribeMemory(address, &info, kMemoryInfoSize) == 0 || info.RegionSize == 0) {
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

// Purpose: The crash report's system part: when, which program and user,
// the processors and the memory.
void __fastcall Win32_RecordSystemInformation(void* file) {
    FILETIME now;
    g_importGetSystemTimeAsFileTime.get()(&now);
    char timeText[kTimeTextSize];
    Win32_PrintTime(timeText, nullptr, now);
    Win32_hprintf(file, t::kCrashOccurredAt.c_str(), timeText);
    char moduleName[kPathSize];
    if (FileOfLibrary(nullptr, moduleName, kPathSize) == 0) {
        g_importLstrcpyA.get()(moduleName, t::kCrashUnknown.c_str());
    }
    char userName[kUserNameSize];
    std::uint32_t userNameSize = kUserNameSize;
    if (NameOfUser(userName, &userNameSize) == 0) {
        g_importLstrcpyA.get()(userName, t::kCrashUnknown.c_str());
    }
    Win32_hprintf(file, t::kCrashRunBy.c_str(), moduleName, userName);
    SYSTEM_INFO system;
    DescribeComputer(&system);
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
    if (FileOfLibrary(nullptr, modulePath, kPathSize) == 0) {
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
    void* const file = OpenFileHandle(modulePath, GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                                                 FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        TellDebugger(t::kCrashLogCreateError.c_str());
        return msvc6::kNotCaught;
    }
    MoveInFile(file, 0, nullptr, FILE_END);
    Win32_hprintf(file, t::kCrashSeparator.c_str());

    const ExceptionRecord* const exception = data->record;
    const ProcessorState* const context = data->state;
    char crashModulePath[kPathSize];
    const char* const crashModule = CrashModuleName(context, crashModulePath);
    Win32_hprintf(file, t::kCrashCaused.c_str(), fileName,
                  Win32_GetExceptionDescription(exception->code, nullptr), crashModule, context->cs,
                  CodeAddress(context));
    Win32_hprintf(file, t::kCrashHandlerCalledIn.c_str(), message);
    Win32_RecordSystemInformation(file);
    if (exception->code == kAccessViolation && exception->details_used >= 2) {
        char text[kAccessViolationTextSize];
        const char* const access =
            exception->details[0] != 0 ? t::kCrashWriteTo.c_str() : t::kCrashReadFrom.c_str();
        g_importWsprintfA.get()(text, t::kCrashAccessViolation.c_str(), access, exception->details[1]);
        Win32_hprintf(file, t::kPercentS.c_str(), text);
    }
    Win32_hprintf(file, t::kCrashNewLine.c_str());
    PrintRegisters(file, context);
    PrintCodeBytes(file, msvc6::ContextPointer(CodeAddress(context)));
    PrintStackDumpGuarded(file, StackAddress(context));
    Win32_RecordModuleList(file);
    CloseObject(file);
    return msvc6::kNotCaught;
}

}  // namespace s3re::thirdparty
