#pragma once

// Included before every file by `python tools/portable_names.py`: after the standard headers,
// each name below is an error wherever it is used. So what the portable program still takes
// from Microsoft's C library or compiler is known exactly (docs/portable_plan.md). Not for
// a build: only for that list.

#include "standard_headers.h"

// clang-format off
#pragma GCC poison fopen_s freopen_s _fsopen _wfopen _wfopen_s sscanf_s strcpy_s strcat_s strncpy_s strncat_s sprintf_s
#pragma GCC poison _snprintf _snprintf_s _vsnprintf vsprintf_s _vscprintf _vsnprintf_s memcpy_s memmove_s
#pragma GCC poison _stricmp _strnicmp _wcsicmp _wcsnicmp _memicmp _itoa _itoa_s _ltoa _ltoa_s _ultoa _ultoa_s _strdup _wcsdup
#pragma GCC poison _strlwr _strupr _strlwr_s _strupr_s _access _access_s _mkdir _rmdir _chdir _getcwd _getdrive _chdrive _unlink _tzset
#pragma GCC poison _findfirst _findnext _findclose _open _sopen _sopen_s _close _read _write _lseek _fileno _setmode _commit _filelength _chsize
#pragma GCC poison _spawnv _spawnl _execv _execl _beginthread _beginthreadex _endthread _endthreadex _get_osfhandle _open_osfhandle
#pragma GCC poison localtime_s gmtime_s ctime_s asctime_s strerror_s _localtime64_s _mktime64 _time64 _time32 _get_timezone _get_daylight _get_dstbias
#pragma GCC poison _controlfp _controlfp_s _control87 _clearfp _statusfp _msize _aligned_malloc _aligned_free _byteswap_ulong _byteswap_ushort _rotl _rotr
#pragma GCC poison _dupenv_s _putenv_s _putenv getenv_s _splitpath _splitpath_s _makepath _fullpath _fcvt _ecvt _gcvt _finite _isnan _fpclass
#pragma GCC poison _stat _stat64 _fstat _fstat64 _stat64i32 _heapmin _heapchk _CrtSetReportMode _set_se_translator _set_purecall_handler
#pragma GCC poison _set_new_mode _set_new_handler _set_abort_behavior _set_invalid_parameter_handler _set_error_mode _exit _cexit _c_exit
#pragma GCC poison __cpuid __cpuidex __readfsdword __readgsqword _BitScanForward _BitScanReverse
#pragma GCC poison _InterlockedExchange _InterlockedIncrement _InterlockedDecrement _InterlockedCompareExchange _InterlockedExchangeAdd
#pragma GCC poison __try __except __finally __leave _exception_code _exception_info GetExceptionCode GetExceptionInformation
#pragma GCC poison __RTDynamicCast __RTtypeid _CxxThrowException __CxxFrameHandler _create_locale _strtod_l _snprintf_l _isctype _pctype __crt_locale_pointers
#pragma GCC poison _get_errno _set_errno _doserrno __doserrno _sys_errlist _strerror _mbsinc _mbslen _ismbblead _countof
// (Words only Microsoft's compiler knows; ours for them are in system/compiler.h.)
#pragma GCC poison __assume __noop __pragma __declspec __debugbreak __fastfail __uuidof __super __asm _asm __if_exists __if_not_exists
#pragma GCC poison __int8 __int16 __int32 __int64 __unaligned __w64 __ptr32 __ptr64 __interface __FUNCSIG__ __FUNCDNAME__ __identifier _alloca
#pragma GCC poison _ReturnAddress _AddressOfReturnAddress _ReadWriteBarrier _InterlockedExchangePointer _InterlockedCompareExchangePointer
#pragma GCC poison __movsb __movsw __movsd __stosb __stosw __stosd __emul __emulu __ull_rshift _umul128 _mul128 _BitScanForward64 _BitScanReverse64
// (wchar_t has 2 bytes in Windows, 4 elsewhere: the game's wide texts are char16_t.)
#pragma GCC poison wchar_t wstring wstring_view wstringstream wcslen wcscpy wcsncpy wcscat wcsncat wcscmp wcsncmp wcschr wcsrchr wcsstr wcstol
#pragma GCC poison wcstombs mbstowcs mbtowc wctomb mbrtowc wcrtomb wmemcpy wmemset swprintf vswprintf swscanf iswalpha iswdigit iswspace iswctype iswprint
#pragma GCC poison towlower towupper _wcslwr _wcsupr _wtoi _wfsopen WCHAR
// clang-format on
