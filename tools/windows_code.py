#!/usr/bin/env python3
"""What is left of Windows in the game's code (docs/portable_plan.md; the "Windows code" tab
of docs/progress.html).

    python tools/windows_code.py                   the counts
    python tools/windows_code.py --list            every file and place left
    python tools/windows_code.py --list ui         only those of a folder, a topic, a function
                                                   or a file (part of the name)
    python tools/windows_code.py --record          also write today's point into
                                                   docs/windows_progress.json

Reads the sources as text (a second or two, no build) the way the compiler of a system without
Windows would: comments, texts and the branches of `#if` that such a build leaves out (tests,
the 32-bit builds, `#ifdef _WIN32`) don't count.

Counted, in the game code:
  files      that include a Windows or Microsoft-only header themselves (WINDOWS_HEADERS);
             "through ours": those that include none, but a header of ours that does
  functions  of Windows that the game calls through its table (S3RE_IMPORT in game/globals.h,
             g_import...), and at how many places
  direct     places that call Windows by a function's own name, past that table (mostly our C runtime
             in msvc6/host_crt_*.cpp); found by the names in DIRECT and TOPICS

Game code: src/s3re/{game,host,msvc6,system,thirdparty,watcom} and the parts of src/host that the
portable program has. Not game code, counted apart ("Windows by nature"): tests, the launcher, the
hooks of the build that runs inside S3.EXE, tooling, and what src/s3re/CMakeLists.txt leaves out of
the portable program (S3RE_PORTABLE). src/platform is the system layer (the "parts" of the json,
edited by hand), src/portable the stand-in for Windows' functions until they are gone.
"""

import argparse
import collections
import datetime
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "src")
RECORD = os.path.join(ROOT, "docs", "windows_progress.json")
CMAKE = os.path.join(SOURCE, "s3re", "CMakeLists.txt")

GAME_FOLDERS = ("s3re/game/", "s3re/host/", "s3re/msvc6/", "s3re/system/", "s3re/thirdparty/", "s3re/watcom/")
GAME_HOST_FILES = ("host/cd_audio.cpp", "host/cd_audio.h", "host/cd_audio_tracks.h")
TABLE_FILES = ("s3re/game/globals.h", "s3re/host/game_imports.cpp")  # declare the functions, don't call them

WINDOWS_HEADERS = set("""
    basetsd bcrypt combaseapi commctrl commdlg crtdbg d3d d3dtypes dbghelp ddraw detours digitalv dinput direct dplay
    dplay8 dplobby dsound dwmapi eh errhandlingapi excpt fileapi guiddef handleapi initguid intrin io iphlpapi
    libloaderapi malloc mbstring mciapi memoryapi minwinbase minwindef mmeapi mmreg mmsystem objbase objidl ole2
    oleauto playsoundapi process processthreadsapi profileapi psapi richedit rpc rpcdce rpcndr rtcapi share shellapi
    shlobj shlwapi shobjidl synchapi sysinfoapi tchar timeapi tlhelp32 unknwn uxtheme vfw winbase wincon windef windows
    windowsx winerror wingdi wininet winnls winnt winreg winsock winsock2 winspool winsvc winternl winuser ws2ipdef
    ws2tcpip conio dos fcntl sys/locking sys/timeb sys/utime
    """.split())
OTHER_HEADERS = {"stb_vorbis.c", "cpuid.h", "emmintrin.h", "mmintrin.h", "xmmintrin.h"}  # on every system

# What a build for another system defines. Names not here are undefined.
DEFINED = {"S3RE_PORTABLE": 1, "S3RE_DIRECT_CALLS": 1, "S3RE_WITH_TESTS": 0, "S3RE_64BIT": 1, "UINTPTR_MAX": 2**64 - 1, "__cplusplus": 202002,
           "__clang__": 1, "__x86_64__": 1}

# Every Windows function of the game's table at the start (2026-12-25), by topic. The total stays when
# one is removed from game/globals.h; a new one counts as "Other" until it is added here.
TOPICS = {
    "Files and folders": """CopyFileA CreateDirectoryA CreateFileA CreateFileMappingA DeleteFileA FileTimeToDosDateTime
        FileTimeToLocalFileTime FindClose FindFirstFileA GetCurrentDirectoryA GetDriveTypeA GetFileSize GetFileTime
        GetModuleFileNameA GetTempFileNameA GetTempPathA MapViewOfFile MoveFileA ReadFile SetCurrentDirectoryA
        SetFileAttributesA SetFilePointer UnmapViewOfFile WriteFile""",
    "Threads, locks and signals": """CloseHandle CreateEventA CreateMutexA CreateSemaphoreA DeleteCriticalSection
        DuplicateHandle EnterCriticalSection GetCurrentProcess GetCurrentThread GetCurrentThreadId
        InitializeCriticalSection InterlockedExchange LeaveCriticalSection PulseEvent ReleaseSemaphore ResetEvent
        ResumeThread SetEvent SetThreadPriority Sleep WaitForMultipleObjects WaitForSingleObject""",
    "Time": """GetSystemTime GetSystemTimeAsFileTime GetTickCount QueryPerformanceCounter QueryPerformanceFrequency
        TimeBeginPeriod TimeEndPeriod TimeGetTime TimeKillEvent TimeSetEvent""",
    "Settings (the registry)": """RegCloseKey RegCreateKeyExA RegDeleteKeyA RegEnumKeyExA RegEnumValueA RegOpenKeyExA
        RegQueryInfoKeyA RegQueryValueExA RegSetValueExA""",
    "Text and drawing": """CreateCompatibleDC CreateDIBSection CreateFontA CreateFontIndirectA CreatePen CreateRectRgn
        DeleteDC DeleteObject DrawTextA GdiFlush GetCurrentObject GetDC GetDeviceCaps GetStockObject
        GetTextExtentExPointA GetTextExtentPoint32A GetTextMetricsA IntersectRect LineTo MoveToEx ReleaseDC
        SelectClipRgn SelectObject SetBkColor SetBkMode SetRect SetTextColor TextOutA""",
    "Windows and messages": """BeginPaint ClientToScreen CreateWindowExA DefWindowProcA DestroyWindow DispatchMessageA
        EndPaint GetClientRect GetMessageA GetSystemMetrics GetWindowLongA LoadIconA MessageBoxA MoveWindow
        MsgWaitForMultipleObjects PeekMessageA PostMessageA PostQuitMessage PostThreadMessageA RegisterClassA
        RegisterClassExA SendMessageA SendMessageTimeoutA SetWindowLongA ShowWindow TranslateMessage""",
    "Mouse": "ClipCursor GetCursorPos GetMessagePos LoadCursorA SetCursor ShowCursor",
    "Music, films, DirectX": """CoCreateGuid CoCreateInstance CoInitialize CoUninitialize FreeLibrary GetProcAddress
        LoadLibraryA MciGetErrorStringA MciSendCommandA MciSendStringA""",
    "Memory": "GlobalMemoryStatus HeapAlloc LocalFree VirtualProtect VirtualQuery",
    "Other": """FormatMessageA GetLastError GetModuleHandleA GetSystemInfo GetUserNameA GetVersionExA LstrcpyA LstrlenA
        OutputDebugStringA RaiseException RpcStringFreeA SetErrorMode SetLastError ShellExecuteExA UuidToStringA
        WsprintfA WvsprintfA""",
}
TOPIC_OF = {name: topic for topic, names in TOPICS.items() for name in names.split()}

# More functions that some places call by name, without the table (as TOPICS' own are, too).
DIRECT = set("""CharNextA CompareStringA CompareStringW CreateThread DebugBreak ExitProcess ExitThread
    FileTimeToSystemTime FindNextFileA GetACP GetActiveWindow GetCPInfo GetCommandLineA GetEnvironmentVariableA
    GetEnvironmentVariableW GetFileAttributesA GetLastActivePopup GetLocaleInfoA GetLocaleInfoW GetOEMCP
    GetStringTypeW GetUserDefaultLCID HeapCreate HeapDestroy HeapFree IsValidCodePage IsValidLocale LCMapStringW
    MultiByteToWideChar TerminateProcess TlsAlloc TlsFree TlsGetValue TlsSetValue VirtualAlloc VirtualFree
    WideCharToMultiByte mciSendCommandA mciSendStringA mciGetErrorStringA timeBeginPeriod timeEndPeriod timeGetTime
    timeKillEvent timeSetEvent""".split()) | set(TOPIC_OF)
DIRECT -= {"SetCursor", "GetDC", "ReleaseDC", "SetRect"}  # also methods of the game's classes

TOKEN = re.compile(r'//(?:[^\n\\]|\\.|\\\n)*|/\*.*?\*/|\bR"([^()\s\\]*)\(.*?\)\1"|"(?:[^"\\\n]|\\.)*"'
                   r"|(?<![0-9a-fA-F])'(?:[^'\\\n]|\\.)+'", re.S)
DIRECTIVE = re.compile(r"\s*#\s*(\w+)\s*(.*)")
INCLUDED = re.compile(r'([<"])([^>"]+)[>"]')
NO_CALL = re.compile(r"\bstatic_assert\(|^S3RE_CHECK_SLOT\(")
IMPORTED = re.compile(r"\bg_import(\w+)")
# Group 1: a type before the name, which makes it a declaration.
CALLED = re.compile(r"(?:(?<![\w:])(?!return\b|else\b)(\w+[*&]?)\s+)?(?<![\w.>:])(?:(?<!\w)::)?\b(" +
                    "|".join(sorted(DIRECT)) + r")\s*\(")


def is_true(expression):
    """An #if expression as a build for another system sees it."""
    text = re.sub(r"\bdefined\s*(?:\(\s*(\w+)\s*\)|(\w+))", lambda m: str(int((m[1] or m[2]) in DEFINED)), expression)
    text = re.sub(r"\b__has_include\s*\([^)]*\)", "0", text)
    text = text.replace("S3RE_64BIT()", "S3RE_64BIT")  # (common/word_size.h)
    text = re.sub(r"\b[A-Za-z_]\w*", lambda m: str(DEFINED.get(m[0], 0)), text)
    text = re.sub(r"(?<=[0-9])[uUlL]+", "", text)
    text = re.sub(r"!(?!=)", " not ", text.replace("&&", " and ").replace("||", " or "))
    try:
        return bool(eval(text, {"__builtins__": {}}))  # digits and operators only by now
    except Exception:
        raise SystemExit(f"tools/windows_code.py: can't read `#if {expression}`") from None


def active_lines(text):
    """(line number, line without comments and texts, what it includes or None), of the lines
    that a build for another system compiles."""
    def blank(match):
        keep = match[0]
        if keep[0] == "/" or "\n" in keep:
            return re.sub(r"[^\n]", " ", keep)
        line = text[text.rfind("\n", 0, match.start()) + 1:match.start()]
        return keep if re.match(r"\s*#\s*include\s*$", line) else keep[0] + " " * (len(keep) - 2) + keep[-1]

    shown = []  # per open #if: [this branch is compiled, an earlier one was]
    lines = TOKEN.sub(blank, text).split("\n")
    number = 0
    while number < len(lines):
        line, start = lines[number], number + 1
        number += 1
        directive = DIRECTIVE.match(line)
        if not directive:
            if all(s[0] for s in shown):
                yield start, line, None
            continue
        while line.endswith("\\") and number < len(lines):
            line = line[:-1] + " " + lines[number]
            number += 1
        word, rest = DIRECTIVE.match(line).groups()
        if word in ("if", "ifdef", "ifndef"):
            value = is_true(rest) if word == "if" else (rest.split()[0] in DEFINED) == (word == "ifdef")
            shown.append([value, value])
        elif word in ("elif", "else"):
            value = not shown[-1][1] and (word == "else" or is_true(rest))
            shown[-1] = [value, shown[-1][1] or value]
        elif word == "endif":
            shown.pop()
        elif all(s[0] for s in shown):
            header = INCLUDED.match(rest) if word == "include" else None
            yield start, line, header.groups() if header else None


def left_out():
    """What src/s3re/CMakeLists.txt leaves out of the portable program (paths under src/s3re)."""
    text = open(CMAKE, encoding="utf-8").read()
    block = text[text.index("if(S3RE_PORTABLE)"):text.index("add_library(s3re_platform")]
    patterns = re.findall(r'EXCLUDE REGEX\s+"([^"]+)"', block)
    if not patterns:
        raise SystemExit("tools/windows_code.py: no EXCLUDE REGEX for S3RE_PORTABLE in src/s3re/CMakeLists.txt")
    # (and what portable/system/<subject>.cpp answers instead)
    answered = glob.glob(os.path.join(ROOT, "src", "portable", "system", "*.cpp"))
    patterns += [f"^system/{re.escape(os.path.basename(path))}$" for path in answered]
    return [re.compile(p.replace("\\\\", "\\")) for p in patterns]


def group_of(path, excluded):
    """(is game code, the folder it is listed under) of a path under src."""
    inside = path.removeprefix("s3re/")
    stem = os.path.splitext(inside)[0]
    if path.startswith("launcher/"):
        return False, "launcher"
    if path.startswith("s3re/tooling/"):
        return False, "tooling"
    if re.search(r"(^|_)tests?(_|$)", os.path.basename(stem)) or path.startswith("s3re/test/"):
        return False, "tests"
    if path.startswith("s3re/") and any(p.search(stem + ".cpp") for p in excluded):
        return False, "left out of the portable program"
    if path in GAME_HOST_FILES:
        return True, "host"
    if path.startswith(GAME_FOLDERS):
        parts = inside.split("/")
        return True, "/".join(parts[:2]) if parts[0] == "game" and len(parts) > 2 else parts[0]
    if path.startswith("s3re/"):
        return False, "hooks and logs"
    if path.startswith("host/"):
        return False, "host of the 32-bit build"
    return None, None  # src/platform, src/portable: not measured here


def is_windows(header):
    return header.lower().removesuffix(".h") in WINDOWS_HEADERS or header.lower() in WINDOWS_HEADERS


def measure():
    excluded = left_out()
    files, unknown = {}, set()
    for folder, _, names in os.walk(SOURCE):
        for name in names:
            if not name.endswith((".cpp", ".h", ".c", ".inc")):
                continue
            full = os.path.join(folder, name)
            path = os.path.relpath(full, SOURCE).replace("\\", "/")
            game, group = group_of(path, excluded)
            headers, ours, uses, direct, declared = [], [], [], [], set()
            for number, line, header in active_lines(open(full, encoding="utf-8").read()):
                if header:
                    kind, target = header
                    if is_windows(target.rsplit("/", 1)[-1] if kind == '"' else target):
                        headers.append((number, target))
                    elif kind == '"':
                        ours.append(target)
                    elif target.endswith((".h", ".c")) and target not in OTHER_HEADERS and game:
                        unknown.add(target)
                elif game and path not in TABLE_FILES and not NO_CALL.search(line):
                    uses += [(number, m) for m in IMPORTED.findall(line)]
                    for kind, called in CALLED.findall(line):
                        declared.add(called) if kind else direct.append((number, called))
            files[path] = {"game": game, "group": group, "headers": headers, "ours": ours, "uses": uses,
                           "direct": [(n, called) for n, called in direct if called not in declared]}

    def resolve(path, target):
        for base in (os.path.dirname(path), "s3re", ""):
            candidate = os.path.normpath(os.path.join(base, target)).replace("\\", "/")
            if candidate in files:
                return candidate
        return None

    includers = collections.defaultdict(list)
    for path, entry in files.items():
        for target in entry["ours"]:
            includers[resolve(path, target)].append(path)
    reached = {path for path, entry in files.items() if entry["headers"]}
    waiting = list(reached)
    while waiting:
        for path in includers[waiting.pop()]:
            if path not in reached:
                reached.add(path)
                waiting.append(path)
    for path, entry in files.items():
        entry["through"] = bool(entry["game"]) and not entry["headers"] and path in reached
    declared = set(re.findall(r"^\s*S3RE_IMPORT\(\s*g_import(\w+)", open(
        os.path.join(SOURCE, "s3re", "game", "globals.h"), encoding="utf-8").read(), re.M))
    functions = {name: [] for name in sorted(set(TOPIC_OF) | declared)}
    for path, entry in sorted(files.items()):
        for number, name in entry["uses"]:
            functions.setdefault(name, []).append((path, number))
    return files, functions, unknown


def summary(files, functions):
    """The part of the json that the page shows."""
    game = [f for f in files.values() if f["game"]]
    folders = collections.defaultdict(lambda: [0, 0])
    for entry in game:
        folders[entry["group"]][0] += 1
        folders[entry["group"]][1] += bool(entry["headers"])
    apart = collections.defaultdict(lambda: [0, 0])
    for entry in files.values():
        if entry["game"] is False:
            apart[entry["group"]][0] += 1
            apart[entry["group"]][1] += bool(entry["headers"])
    topics = {topic: [0, 0, 0] for topic in TOPICS}
    for name, places in functions.items():
        row = topics[TOPIC_OF.get(name, "Other")]
        row[0] += 1
        row[1] += bool(places)
        row[2] += len(places)
    left = lambda item: (-item[1][1], item[0])  # noqa: E731
    return {
        "point": {"date": datetime.date.today().isoformat(), "files": len(game),
                  "filesLeft": sum(bool(f["headers"]) for f in game), "through": sum(f["through"] for f in game),
                  "functions": len(functions), "functionsLeft": sum(bool(p) for p in functions.values()),
                  "uses": sum(map(len, functions.values())), "direct": sum(len(f["direct"]) for f in game),
                  "directFiles": sum(bool(f["direct"]) for f in game)},
        "folders": [{"name": n, "files": a, "left": b} for n, (a, b) in sorted(folders.items(), key=left)],
        "apart": [{"name": n, "files": a, "left": b} for n, (a, b) in sorted(apart.items(), key=left)],
        "topics": [{"name": n, "functions": a, "left": b, "uses": c} for n, (a, b, c) in topics.items()],
    }


def show_list(files, functions, wanted):
    wanted = wanted.lower()
    for path, entry in sorted(files.items()):
        group = entry["group"] or ""
        if entry["game"] and entry["headers"] and (not wanted or wanted in path.lower() or wanted in group.lower()):
            print(f"src/{path}: " + ", ".join(sorted({h for _, h in entry["headers"]})))
    for name, places in functions.items():
        topic = TOPIC_OF.get(name, "Other")
        shown = places if not wanted or wanted in name.lower() or wanted in topic.lower() else \
            [p for p in places if wanted in p[0].lower()]
        if shown:
            print(f"{name} ({topic}): " + ", ".join(f"{path}:{number}" for path, number in shown))
    for path, entry in sorted(files.items()):
        shown = [(n, called) for n, called in entry["direct"]
                 if not wanted or wanted in path.lower() or wanted in called.lower()]
        if shown:
            print(f"direct, {path}: " + ", ".join(f"{called}:{number}" for number, called in shown))


def record(measured):
    """Today's point (a later one of the day replaces it) and the tables, as they are now."""
    data = json.load(open(RECORD, encoding="utf-8"))
    point = measured["point"]
    data["points"] = [p for p in data["points"] if p["date"] != point["date"] or p.get("start")]
    data["points"].append(point if data["points"] else {**point, "start": True})
    data.update({key: measured[key] for key in ("folders", "topics", "apart")})
    with open(RECORD, "w", encoding="utf-8", newline="\n") as out:
        json.dump(data, out, indent=2, ensure_ascii=False)
        out.write("\n")
    print("recorded in docs/windows_progress.json")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--list", nargs="?", const="", metavar="GROUP", help="the files and places left")
    parser.add_argument("--record", action="store_true", help="write today's point into docs/windows_progress.json")
    args = parser.parse_args()
    files, functions, unknown = measure()
    if args.list is not None:
        show_list(files, functions, args.list)
        print()
    measured = summary(files, functions)
    now = measured["point"]
    if args.list is None:
        print("files with a Windows header, of all, per folder:")
        for row in measured["folders"]:
            print(f"{row['left']:6} of {row['files']:4}  {row['name']}")
        print("Windows by nature, not counted:")
        for row in measured["apart"]:
            print(f"{row['left']:6} of {row['files']:4}  {row['name']}")
        print("Windows functions still called, of all (places), per topic:")
        for row in measured["topics"]:
            print(f"{row['left']:6} of {row['functions']:4}  ({row['uses']:3})  {row['name']}")
    print(f"{now['filesLeft']} of {now['files']} game code files include a Windows header "
          f"({now['through']} more through one of ours); {now['functionsLeft']} of {now['functions']} "
          f"Windows functions still called, at {now['uses']} places; "
          f"{now['direct']} places in {now['directFiles']} files call Windows without the table")
    if unknown:
        print("headers this tool doesn't know (add them to WINDOWS_HEADERS or OTHER_HEADERS): " + ", ".join(sorted(unknown)))
    if args.record:
        record(measured)
    return 0


if __name__ == "__main__":
    sys.exit(main())
