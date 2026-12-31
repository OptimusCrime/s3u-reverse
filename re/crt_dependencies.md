# C runtime: what the game depends on

**2026-12-31: history.** The rewritten C runtime (`msvc6/crt_*`, `host_crt_*`) is deleted. The game calls the C++ standard
library, and where 1998's behaviour shows, small functions of ours (`src/s3re/msvc6/`, tests in `src/tests/runtime_tests.cpp`):

| Behaviour | Where |
|---|---|
| rand's sequence, one per thread | `random.h` |
| sprintf's formats, decimal sign of the user, "(null)"; sscanf "%d" and atoi wrap at 32 bits | `format.h` |
| dates by the user's pattern, asctime without its line end | `dates.h` |
| code page 1252, upper case, what a key may type | `characters.h` |
| _ftol: truncation through 64 bits | `truncate.h` |
| operator new: zeroed, null instead of an exception | `game_heap.h` |
| starting a program and ending | `start_program.h` |

Below: what was decided and verified before, with the file names of then.

User decision 2026-11-26 (CLAUDE.md "Library and compiler code"): the
statically linked MSVC 6 C runtime is not rewritten wholesale. CRT
functions whose behaviour the game (or one of our replacements) depends on
are verified like game code; the rest get inventory status `platform`
("provided by the platform library": understood, never reimplemented or
verified; the standalone build uses the platform's C library instead).
`inventory.py check` allows `platform` only for category `crt`, with hook
`none` and no `verified_by`; `inventory.py stats` and `tools/progress.py`
(grey, `#7d8590`) count it apart from verified.

## The split (2026-11-27)

`python tools/crt_dependencies.py report` (rule in its docstring, call graph
from `build/s3.asm`); `apply` writes the status. Of the 506 crt rows:

- **206 candidates** (keep their status, to be verified): 115 referenced
  directly from non-crt code (game, Watcom, STL, third-party, compiler
  stubs, or functions without a row), plus the crt functions those reach
  through crt-internal calls that don't touch the OS (the internals of
  formatting, conversion, string and math code), plus named rows.
- **300 platform**: everything else: startup and exit (WinMainCRTStartup,
  `_exit`, `_amsg_exit`), heap internals (HeapAlloc/VirtualAlloc
  wrappers, `_nh_malloc`), locks (critical sections), low-level file and
  console I/O (`_read`/`_write`/`_lseek`/`_open`, `_fclose_lk`,
  `_freebuf`), locale and code pages (GetLocaleInfo, LCMapString,
  GetStringType, CompareString), environment, the SEH runtime
  (`_global_unwind2`, `_local_unwind2`, `_CallSettingFrame`) and the
  iostream internals (vtable slots of streambuf, filebuf, strstreambuf
  that game code doesn't call directly).
- Trivial functions (tools/trivial.py) stay `identified` (done by their
  bytes).

## Depends-on list, by group (why each stays a candidate)

| Group | Functions | Why |
|---|---|---|
| Float to int | `_ftol` 0x61fe98 | every float-to-int conversion in the simulation (CLAUDE.md "Floating point") |
| Allocation | operator new 0x61efb9, operator delete 0x61e4ef, `_malloc` 0x621784 | our replacements call the game's operator new/delete where the original does (CLAUDE.md workflow, step 4) |
| Memory and strings | memmove 0x61e860, `_memset`, `_memchr`, `_strlen`, `_strcmp`, `_strncmp`, `_strncpy`, `_strchr`, `_strrchr`, `_mbsnbicoll` | called from game, Watcom and STL code; results feed names, file paths, savegames |
| Formatting and conversion | `_itoa` 0x621380, the sprintf family and its internals (`_cfltcvt`, `_fassign`, `_fload_withFB`, `_frnd`, `__add_12`; still unnamed CRT_sub_ rows) | text the game writes (savegame names, statistics, UI); float formatting |
| 64-bit arithmetic | `_alldiv`, `_allmul`, `_aulldiv`, `_aullrem`, `_allshl` | compiler helpers called from game code |
| Random numbers | `rand` 0x61f802 (and its seed) | 28 callers; not the simulation RNG (CGameData::Random), but game code calls it (what for is still to check) |
| Time | `___timet_from_ft` and the time functions game code calls (GetLocalTime wrapper 0x61f6a7) | called from game code (dates, probably savegame times); not read by the simulation as far as known |
| Startup registration | atexit 0x61e812 and the AtexitReg/StaticDtorReg stubs | already verified with the compiler stubs |
| Exceptions and stack | `_CxxThrowException`, `_EH_prolog`, `exception::~exception`, `_chkstk`, `setjmp3`/`longjmp` (libpng) | called directly; their effect on control flow is part of the caller's behaviour |
| iostream entry points | the IOS_sub_ rows game code calls directly, and their crt-internal callees (31 rows) | game code writes files and logs through the old iostream library |
| Other direct calls | the remaining unnamed CRT_sub_ rows referenced from game/library code (55) | not looked at yet: kept to be safe |

## Decided (libs-r11, 2026-11-29)

110 more rows set to `platform` by decision, although game code calls some
of them: `DECIDED` in `tools/crt_dependencies.py` (address, name, group;
`apply` writes the group's reason into the note and names the row). The
walk stops at them, so CRT internals only they reach became platform too
(memcpy 0x623470, strcat 0x627340, ...). Groups:

| Group | What | Why platform |
|---|---|---|
| iostream | the IOS_sub_ rows game code calls, ios::~ios | old iostream (MSVCIRT) used as a standard stream library: config reader App_sub_405e50 / 0x410da0, CEventFile (-record/-play), CStructuredException::Describe's text |
| stdio | fopen, _fsopen, fclose, fread, fseek, ftell, fprintf and their `_lk` / buffer internals, _read/_write/_lseek | file contents are the files'; the standalone build uses the platform's stdio |
| system | rename, _access, _mkdir, _findfirst/_findnext/_findclose, _execl/_spawnl and their internals, exit, _beginthreadex, setlocale, terminate, abort, raise, std::_Lockit, _errno | the operating system through the CRT |
| locale | mbtowc / wctomb style conversions, wcstombs, mbstowcs, _mbsnbcnt, _mbsrchr, _mbschr, _isctype, iswctype, iswascii | depend on the system's ANSI code page |
| time | time, localtime, gmtime, asctime, the tz set-up, ___timet_from_ft | values from the system clock and time zone |
| math | pow and its x87 error handling | only libpng's gamma code calls pow, never reached in the game |

Still candidates (96, `report`): operator new/delete and malloc/calloc/free,
the exception classes (exception, logic_error, length_error, bad_cast,
bad_typeid constructors), the eh vector iterators, type_info::operator==,
the RTTI runtime (__RTDynamicCast, __RTtypeid and helpers), the sprintf /
sscanf / strftime family with _output / _input and the float formatting,
atoi / atol, isdigit / isspace, wcslen / wcscpy / strcpy, _ltoa,
_set_se_translator, and the compiler support already named (_chkstk,
__EH_prolog, setjmp / longjmp, _CxxThrowException, atexit).

## Final round s3 (2026-12-09)

The trivial crt rows no longer keep status identified by their bytes (rule
4 of `tools/crt_dependencies.py` dropped): `strstreambuf::vf01` 0x61d9b2 and
`streambuf::vf03` 0x61e0ee (iostream vtable slots, reached from no game
code) became platform by the rule, `IOS_sub_61cb23` (the empty destructor
of the static Iostream_init objects, which the verified atexit stubs
0x61cab4 / 0x61d6c6 jump to) platform by decision (iostream group). The
other three crt rows of that round were verified instead:
`ImportThunk_622a41` (jmp [GetCurrentThreadId], msvc6/import_thunks.cpp)
and the eh vector iterators' __finally blocks 0x61ffe9 / 0x61f1f2
(msvc6/crt_eh_vector.cpp).

**Verified so far:** libs-r10 (2026-11-29): strlen, strcmp, strncmp,
strncpy, strchr, strrchr, memset, memchr, memmove (msvc6/crt_strings.cpp,
specs Crt_* in specs/msvc6.py, in-process CrtStrings_MatchOriginal); the
iostream initializers of cout / cerr (0x61ca14, 0x61ca85, 0x61d626,
0x61d697) were set to `platform` by hand (C runtime start-up).
libs-r11 (2026-11-29): the 64-bit helpers `_alldiv`, `_allmul`, `_aulldiv`,
`_aullrem`, `_allshl` and `_ftol` (msvc6/crt_arith.cpp; `_allshl` and `_ftol`
are naked thunks, S3RE_HOOK_NAKED, since they take registers / ST(0)),
`rand` and `srand` (msvc6/crt_random.cpp; 0x62293a is `_getptd`).
Also libs-r11: isdigit, isspace, atol, atoi, wcslen, wcscpy, strcpy,
type_info::operator== (named operator_equals in the inventory),
_set_se_translator, _ltoa (msvc6/crt_misc.cpp, crt_convert.cpp), and the
format entry points vsprintf, sprintf and sscanf (msvc6/crt_format.cpp;
sprintf / sscanf as naked thunks so that any number of arguments passes).
Still original: the engines _output 0x624cb0 and _input 0x629011 with the
float conversions, strftime 0x62082c, the exception classes, the eh vector
iterators, the RTTI runtime, operator new / delete / malloc / calloc /
free (the emulator models new / delete at their addresses, so they need an
in-process-only check), setjmp / longjmp.
Later in libs-r11: the CRT's `exception` class (ctor from text, copy, dtor),
std::length_error (copy, dtor, deleting dtor, _Doraise) and logic_error's
constructor from a string, __non_rtti_object and bad_cast constructors
(msvc6/exception_classes.cpp), the eh vector constructor / destructor
iterators and __ArrayUnwind (msvc6/crt_eh_vector.cpp; their __finally
blocks 0x61f1f2 / 0x61ffe9 are false starts).

libs-r12 (2026-12-02): operator new / delete and malloc
(msvc6/crt_heap.cpp; delete a naked thunk that keeps free's EAX; emulator
specs run them as code with Spec.not_intercepted, _nh_malloc / free
probes; in-process: blocks of one freed by the other), the RTTI runtime
(__RTDynamicCast, __RTtypeid, FindCompleteObject, PMDtoOffset, the SI / MI
/ VI searches, bad_typeid's constructor; msvc6/crt_rtti.cpp; in-process
over every vtable of S3.EXE plus made-up hierarchies and the SEH paths),
std::_Xlen / _Xran (msvc6/std_xthrow.cpp), the printf engine _output with
its helpers write_char / write_multi_char / write_string / get_int_arg /
get_int64_arg / get_short_arg (msvc6/crt_output.cpp), strftime
(msvc6/crt_time.cpp; _Strftime 0x620847 stays platform) and _setjmp3
(msvc6/crt_setjmp.cpp, assembly). free 0x621b7e and calloc 0x622199 are
`platform` by decision (group "heap" in DECIDED: the heap itself).

libs-r13 (2026-12-03): the scanf engine _input with its helpers
_hextodec / _inc / _un_inc / _whiteout (msvc6/crt_input.cpp), the float
internals _cfltcvt, _fassign, __frnd, ___add_12, __fload_withFB and
_mbsnbicoll (msvc6/crt_float.cpp), atexit and the CRT's registrations
0x61e6ca / 0x61e6d6, _CxxThrowException, and the compiler support
__EH_prolog, _chkstk and _longjmp as naked copies of the original
instructions (msvc6/crt_support.cpp; in-process on a separate stack area
and through nested __try frames, emulator specs compare the stack window
around the return address and fs:[0]). No candidates are left.
