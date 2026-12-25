// Errors, settings, time and memory of <windows.h> with the C++ library
// (docs/portable_plan.md).

#include "objects.h"

#include <chrono>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <random>
#include <string>
#include <thread>

namespace s3re::portable {
namespace {

thread_local DWORD t_error = 0;
void (*g_exitHandler)() = nullptr;

std::string& CommandLine() {
    static std::string line;
    return line;
}

constexpr std::int64_t kUnitsPerSecond = 10'000'000;  // a FILETIME counts 100 ns
constexpr std::int64_t kSecondsTo1970 = 11'644'473'600;  // from 1601

std::int64_t UnitsOf(const FILETIME& time) {
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(time.dwHighDateTime) << 32 | time.dwLowDateTime);
}

FILETIME TimeOfUnits(std::int64_t units) {
    return {static_cast<DWORD>(units), static_cast<DWORD>(units >> 32)};
}

std::tm LocalFields(std::time_t seconds) {
    std::tm fields{};
#ifdef _WIN32
    localtime_s(&fields, &seconds);
#else
    localtime_r(&seconds, &fields);
#endif
    return fields;
}

// Days since 1970 of a date, and back (the proleptic Gregorian calendar).
std::int64_t DaysOf(int year, unsigned month, unsigned day) {
    return std::chrono::sys_days(std::chrono::year(year) / std::chrono::month(month) / std::chrono::day(day))
        .time_since_epoch()
        .count();
}

SYSTEMTIME SystemTimeOf(std::int64_t units) {
    const std::int64_t milliseconds = units / (kUnitsPerSecond / 1000) - kSecondsTo1970 * 1000;
    const auto time = std::chrono::sys_time<std::chrono::milliseconds>(std::chrono::milliseconds(milliseconds));
    const auto day = std::chrono::floor<std::chrono::days>(time);
    const std::chrono::year_month_day date(day);
    const std::chrono::hh_mm_ss clock(time - day);
    SYSTEMTIME out;
    out.wYear = static_cast<WORD>(static_cast<int>(date.year()));
    out.wMonth = static_cast<WORD>(static_cast<unsigned>(date.month()));
    out.wDayOfWeek = static_cast<WORD>(std::chrono::weekday(day).c_encoding());
    out.wDay = static_cast<WORD>(static_cast<unsigned>(date.day()));
    out.wHour = static_cast<WORD>(clock.hours().count());
    out.wMinute = static_cast<WORD>(clock.minutes().count());
    out.wSecond = static_cast<WORD>(clock.seconds().count());
    out.wMilliseconds = static_cast<WORD>(clock.subseconds().count());
    return out;
}

}  // namespace

DWORD CopyOut(const std::string& text, char* buffer, DWORD size) {
    if (text.size() >= size) {
        return static_cast<DWORD>(text.size() + 1);
    }
    std::memcpy(buffer, text.c_str(), text.size() + 1);
    return static_cast<DWORD>(text.size());
}

FILETIME FileTimeOf(std::int64_t secondsSince1970) {
    return TimeOfUnits((secondsSince1970 + kSecondsTo1970) * kUnitsPerSecond);
}

bool Tracing() {
    static const bool value = std::getenv("S3RE_PORTABLE_TRACE") != nullptr;
    return value;
}

void SetExitHandler(void (*handler)()) {
    g_exitHandler = handler;
}

void SetCommandLine(int count, char** arguments) {
    std::string& line = CommandLine();
    line.clear();
    for (int k = 0; k < count; ++k) {
        const std::string argument = arguments[k];
        const bool quoted = k == 0 || argument.empty() || argument.find(' ') != std::string::npos;
        line += (k == 0 ? "" : " ") + (quoted ? "\"" + argument + "\"" : argument);
    }
}

}  // namespace s3re::portable

using namespace s3re::portable;

DWORD GetLastError() { return t_error; }
void SetLastError(DWORD error) { t_error = error; }
UINT SetErrorMode(UINT) { return 0; }

DWORD FormatMessageA(DWORD, LPCVOID, DWORD, DWORD, LPSTR, DWORD, void*) {
    SetLastError(317);  // ERROR_MR_MID_NOT_FOUND: no text for this error
    return 0;
}

void* LocalFree(void* memory) {
    std::free(memory);
    return nullptr;
}

void OutputDebugStringA(LPCSTR) {}

void DebugBreak() { std::abort(); }

void ExitProcess(UINT code) {
    if (g_exitHandler != nullptr) {
        g_exitHandler();
    }
    std::fflush(nullptr);
    std::_Exit(static_cast<int>(code));  // (other threads may still run: nothing is taken apart)
}

BOOL TerminateProcess(HANDLE, UINT code) {
    std::fflush(nullptr);
    std::_Exit(static_cast<int>(code));
}

HANDLE GetCurrentProcess() {
    return reinterpret_cast<HANDLE>(static_cast<LONG_PTR>(-1));
}

DWORD GetCurrentProcessId() { return 1; }

LPSTR GetCommandLineA() { return CommandLine().data(); }

LPSTR CharNextA(LPCSTR text) { return const_cast<LPSTR>(*text == '\0' ? text : text + 1); }

DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR value, DWORD size) {
    const char* const text = std::getenv(name);
    if (text == nullptr) {
        SetLastError(ERROR_ENVVAR_NOT_FOUND);
        return 0;
    }
    return CopyOut(text, value, size);
}

BOOL SetEnvironmentVariableA(LPCSTR name, LPCSTR value) {
#ifdef _WIN32
    return _putenv_s(name, value == nullptr ? "" : value) == 0;
#else
    return (value == nullptr ? unsetenv(name) : setenv(name, value, 1)) == 0;
#endif
}

BOOL GetUserNameA(LPSTR buffer, DWORD* size) {
    const char* name = std::getenv("USER");
    if (name == nullptr) {
        name = std::getenv("USERNAME");
    }
    const std::string text = name == nullptr ? "Settler" : name;
    if (text.size() >= *size) {
        *size = static_cast<DWORD>(text.size() + 1);
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return FALSE;
    }
    std::memcpy(buffer, text.c_str(), text.size() + 1);
    *size = static_cast<DWORD>(text.size() + 1);
    return TRUE;
}

// The version the game was made for that has everything it asks for: Windows 2000.
BOOL GetVersionExA(OSVERSIONINFOA* info) {
    info->dwMajorVersion = 5;
    info->dwMinorVersion = 0;
    info->dwBuildNumber = 2195;
    info->dwPlatformId = 2;  // VER_PLATFORM_WIN32_NT
    info->szCSDVersion[0] = '\0';
    return TRUE;
}

void GetSystemInfo(SYSTEM_INFO* info) {
    *info = {};
    info->dwPageSize = 4096;
    info->dwAllocationGranularity = 65536;
    info->dwNumberOfProcessors = 1;
}

void GlobalMemoryStatus(void* status) {
    // MEMORYSTATUS: its size and the load in percent, then six sizes.
    struct Status {
        DWORD length;
        DWORD load;
        SIZE_T sizes[6];
    };
    auto* const out = static_cast<Status*>(status);
    *out = {sizeof(Status), 50, {}};
    for (SIZE_T& size : out->sizes) {
        size = SIZE_T{1} << 30;
    }
}

HMODULE LoadLibraryA(LPCSTR) {
    SetLastError(126);  // ERROR_MOD_NOT_FOUND
    return nullptr;
}

BOOL FreeLibrary(HMODULE) { return TRUE; }

FARPROC GetProcAddress(HMODULE, LPCSTR) {
    SetLastError(127);  // ERROR_PROC_NOT_FOUND
    return nullptr;
}

void Sleep(DWORD milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

DWORD GetTickCount() {
    using namespace std::chrono;
    return static_cast<DWORD>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

BOOL QueryPerformanceCounter(LONGLONG* value) {
    using namespace std::chrono;
    *value = duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
    return TRUE;
}

BOOL QueryPerformanceFrequency(LONGLONG* value) {
    *value = 1'000'000'000;
    return TRUE;
}

void GetSystemTimeAsFileTime(FILETIME* time) {
    using namespace std::chrono;
    const auto now = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
    *time = TimeOfUnits(now / 100 + kSecondsTo1970 * kUnitsPerSecond);
}

void GetSystemTime(SYSTEMTIME* time) {
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    *time = SystemTimeOf(UnitsOf(now));
}

void GetLocalTime(SYSTEMTIME* time) {
    FILETIME now;
    FILETIME local;
    GetSystemTimeAsFileTime(&now);
    FileTimeToLocalFileTime(&now, &local);
    *time = SystemTimeOf(UnitsOf(local));
}

// (Windows uses today's daylight saving time for every date.)
BOOL FileTimeToLocalFileTime(const FILETIME* time, FILETIME* local) {
    const std::time_t now = std::time(nullptr);
    const std::tm fields = LocalFields(now);
    const std::int64_t asUtc =
        DaysOf(fields.tm_year + 1900, static_cast<unsigned>(fields.tm_mon + 1), static_cast<unsigned>(fields.tm_mday)) *
            86400 +
        fields.tm_hour * 3600 + fields.tm_min * 60 + fields.tm_sec;
    *local = TimeOfUnits(UnitsOf(*time) + (asUtc - static_cast<std::int64_t>(now)) * kUnitsPerSecond);
    return TRUE;
}

BOOL FileTimeToSystemTime(const FILETIME* time, SYSTEMTIME* system) {
    if (UnitsOf(*time) < 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *system = SystemTimeOf(UnitsOf(*time));
    return TRUE;
}

BOOL FileTimeToDosDateTime(const FILETIME* time, WORD* date, WORD* timeOfDay) {
    // (rounded up to two seconds, as Windows does)
    const SYSTEMTIME t = SystemTimeOf(UnitsOf(*time) + 2 * kUnitsPerSecond - 1);
    if (t.wYear < 1980 || t.wYear > 2107) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *date = static_cast<WORD>((t.wYear - 1980) << 9 | t.wMonth << 5 | t.wDay);
    *timeOfDay = static_cast<WORD>(t.wHour << 11 | t.wMinute << 5 | t.wSecond / 2);
    return TRUE;
}

// Memory: ordinary blocks, always readable and writable, filled with zeros.

void* VirtualAlloc(void* address, SIZE_T bytes, DWORD, DWORD) {
    return address != nullptr ? address : std::calloc(1, bytes);
}

BOOL VirtualFree(void* address, SIZE_T, DWORD type) {
    if ((type & MEM_RELEASE) != 0) {
        std::free(address);
    }
    return TRUE;
}

BOOL VirtualProtect(void*, SIZE_T, DWORD, DWORD* old) {
    *old = PAGE_READWRITE;
    return TRUE;
}

// Every block the callers ask about is one of ours and in use to its end, which
// they know themselves: the answer covers more than any of them.
SIZE_T VirtualQuery(LPCVOID address, MEMORY_BASIC_INFORMATION* info, SIZE_T bytes) {
    *info = {};
    info->BaseAddress = const_cast<void*>(address);
    info->AllocationBase = info->BaseAddress;
    info->AllocationProtect = PAGE_READWRITE;
    info->RegionSize = SIZE_T{1} << 30;
    info->State = MEM_COMMIT;
    info->Protect = PAGE_READWRITE;
    info->Type = MEM_PRIVATE;
    return bytes;
}

HANDLE HeapCreate(DWORD, SIZE_T, SIZE_T) {
    static int heap;  // (one heap: the C library's)
    return &heap;
}

BOOL HeapDestroy(HANDLE) { return TRUE; }

void* HeapAlloc(HANDLE, DWORD flags, SIZE_T bytes) {
    return (flags & HEAP_ZERO_MEMORY) != 0 ? std::calloc(1, bytes) : std::malloc(bytes);
}

BOOL HeapFree(HANDLE, DWORD, void* block) {
    std::free(block);
    return TRUE;
}

int lstrlenA(LPCSTR text) { return text == nullptr ? 0 : static_cast<int>(std::strlen(text)); }

LPSTR lstrcpyA(LPSTR to, LPCSTR from) { return std::strcpy(to, from); }

// Windows' own printf: at most 1024 characters, and a `long` has 32 bits.
int wvsprintfA(LPSTR buffer, LPCSTR format, char* arguments) {
    std::string ours;
    for (const char* p = format; *p != '\0'; ++p) {
        ours += *p;
        if (*p != '%') {
            continue;
        }
        ++p;
        while (*p != '\0' && std::strchr("-+ #0123456789.lh", *p) != nullptr) {
            if (*p != 'l') {
                ours += *p;
            }
            ++p;
        }
        if (*p == '\0') {
            break;
        }
        ours += *p;
    }
    constexpr std::size_t kMost = 1025;
    char text[kMost];
    const int length = std::vsnprintf(text, kMost, ours.c_str(), reinterpret_cast<va_list&>(arguments));
    std::strcpy(buffer, text);
    return length < static_cast<int>(kMost) ? length : static_cast<int>(kMost) - 1;
}

int wsprintfA(LPSTR buffer, LPCSTR format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const int length = wvsprintfA(buffer, format, reinterpret_cast<char*&>(arguments));
    va_end(arguments);
    return length;
}

HRESULT CoCreateGuid(GUID* guid) {
    std::random_device random;
    for (std::uint32_t part[4]; auto& value : part) {
        value = random();
        std::memcpy(reinterpret_cast<char*>(guid) + (&value - part) * 4, &value, 4);
    }
    guid->Data3 = static_cast<std::uint16_t>((guid->Data3 & 0x0fff) | 0x4000);  // version 4: random
    guid->Data4[0] = static_cast<std::uint8_t>((guid->Data4[0] & 0x3f) | 0x80);
    return 0;
}
