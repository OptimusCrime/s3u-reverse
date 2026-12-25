#!/usr/bin/env python3
"""What the game's code still takes from Windows (docs/windows_free_plan.md).

    python tools/windows_names.py              table per folder
    python tools/windows_names.py --groups     which names, by subject
    python tools/windows_names.py --imports    the Windows functions called (g_importX)
    python tools/windows_names.py --files [ui] each file with its names
    python tools/windows_names.py --check      exit code 1 if a file not in LEFT has any

Looks at src/s3re without comments, texts and test code (`*_tests.cpp`, `#if S3RE_WITH_TESTS`,
test/) and without what stays Windows by nature (host/, tooling/, the DLL itself). A Windows name is
one in tools/windows_names.txt or declared by src/portable's headers: together everything the game used.
"""

from __future__ import annotations

import argparse
import collections
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "src", "s3re")
NAMES = os.path.join(ROOT, "tools", "windows_names.txt")
WINDOWS_INCLUDE = re.compile(
    r"^\s*#\s*include\s*<(windows|windowsx|mmsystem|excpt|eh|intrin|objbase|unknwn|rpc|shellapi|winsock2|ws2tcpip"
    r"|ddraw|dsound|dinput|detours|commctrl|uxtheme|dwmapi|tlhelp32|process|io|share)\.h>", re.M)
# Folders of src/s3re that stay as they are, and the DLL's own files.
STAYS = ("host", "test", "tooling")
LAYOUT_CHECKS = "game/framework/windows_layouts.cpp"  # compares ours with Windows' own
# The only files that may still use them; --check keeps all others free (docs/windows_free_plan.md).
LEFT = re.compile(r"msvc6/host_crt_eh\.cpp|msvc6/system_c\.cpp|thirdparty/exception_report\.cpp"
                  r"|system/(environment_variables\.cpp|c_library\.cpp|languages\.cpp)")

GROUPS = (
    ("geometry", r"RECT|LPRECT|LPCRECT|tagRECT|POINT|SIZE|SetRect|PtInRect|IsRectEmpty|IntersectRect"),
    ("plain types", r"BYTE|WORD|DWORD|UINT|INT|LONG|ULONG|BOOL|TRUE|FALSE|ATOM|LONGLONG|LONG64|ULONGLONG|DWORD64|\w+_PTR"
                    r"|SIZE_T|LP\w+|WINAPI|CALLBACK|APIENTRY|HRESULT|LCID|LCTYPE|FARPROC"),
    ("COM and DirectX", r"_?GUID|IID|REFGUID|REFIID|IUnknown|DI\w+|IDirect\w+|GUID_\w+|Co[A-Z]\w+|\w*Uuid\w*|Rpc\w+"),
    ("exceptions", r"EXCEPTION_\w+|_EXCEPTION_\w+|_?CONTEXT|RaiseException|DebugBreak|SetErrorMode"),
    ("registry", r"HKEY\w*|KEY_\w+|REG_\w+|Reg[A-Z]\w+"),
    ("sound and CD", r"MCI\w*|mci\w+|MM_\w+"),
    ("time", r"FILETIME|SYSTEMTIME|FileTime\w+|GetSystemTime\w*|GetLocalTime|GetTickCount|time[A-Z]\w+|Query\w+"),
    ("threads and locks", r"CRITICAL_SECTION|\w*CriticalSection|\w*Event|\w*EventA|\w*Semaphore\w*|\w*Mutex\w*|WaitFor\w+|WAIT_\w+"
                          r"|INFINITE|\w*Thread\w*|Tls\w+|Interlocked\w+|CREATE_SUSPENDED|Sleep|_?SECURITY_ATTRIBUTES|LPTHREAD\w+"),
    ("files", r"\w*FILE_\w+|FILE_\w+|GENERIC_\w+|CREATE_\w+|OPEN_\w+|TRUNCATE\w+|MAX_PATH|WIN32_FIND\w+|\w*File\w*|Find\w+"
              r"|\w*Directory\w*|GetDriveType\w|GetTemp\w+"),
    ("errors", r"ERROR_\w+|GetLastError|SetLastError|FormatMessageA|OutputDebugStringA|LocalFree"),
    ("memory", r"MEM\w+|PAGE_\w+|IMAGE_\w+|HEAP\w*|Heap\w+|Virtual\w+|SYSTEM_INFO|GetSystemInfo|GlobalMemoryStatus"),
    ("texts and languages", r"CP_\w+|MB_PRECOMPOSED|MB_ERR\w+|WC_\w+|CT_\w+|LCMAP\w+|NORM_\w+|CSTR\w+|LOCALE\w+|CPINFO|LANGID\w+|LC\w+"
                            r"|MultiByte\w+|WideChar\w+|Compare\w+|Get\w*CP|IsValid\w+|GetLocale\w+|GetStringType\w|lstr\w+|w[sv]\w+A|GetCPInfo"),
    ("drawing (GDI)", r"HDC(?:__)?|HFONT(?:__)?|HBITMAP|HRGN|HGDIOBJ|HBRUSH|BITMAP\w+|DIB_\w+|BI_\w+|LOGFONTA|TEXTMETRICA|PS_SOLID|COLORREF|PAINTSTRUCT"
                      r"|\w*Text\w*|Create(Font|DIB|Pen|Rect|Comp)\w*|Delete(DC|Object)|SelectObject|SelectClipRgn|GetDC|ReleaseDC|GetDeviceCaps"
                      r"|\w*Paint|SetBk\w+|LineTo|MoveToEx|Get(Stock|Current)Object|GdiFlush"),
    ("windows and input", r"HWND(?:__)?|HICON|HCURSOR|HMENU|(?:tag)?MSG|WNDPROC|WNDCLASS\w+|CREATESTRUCTA|[LW]PARAM|LRESULT|WM_\w+|MK_\w+|VK_\w+|PM_\w+|MB_\w+"
                          r"|SMTO_\w+|SM_\w+|SW_\w+|CW_\w+|MAKEINT\w+|\w*Window\w*|\w*Message\w*|\w*Cursor\w*|\w*Icon\w*|ClientToScreen|WNDENUMPROC"),
    ("process and modules", r"H(ANDLE|MODULE|INSTANCE)|INVALID_HANDLE_VALUE|\w+"),
)


def declared() -> set[str]:
    """Windows' names: those the game code used once (windows_names.txt)."""
    with open(NAMES, encoding="ascii") as f:
        return {"_SECURITY_ATTRIBUTES", "tagMSG"} | set(f.read().split())


def without_comments(text: str) -> str:
    """Without comments; texts become empty."""
    def replace(match: re.Match) -> str:
        found = match[0]
        if found.startswith("/"):
            return "\n" * found.count("\n") or " "
        return '""' if found.startswith('"') else "' '"
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|(?<![0-9a-fA-F])\'(?:\\.|[^\'\\\n])+\'', replace, text, flags=re.S)


def without_tests(text: str) -> str:
    """Without the `#if S3RE_WITH_TESTS` branches and the 32-bit halves of `#if S3RE_64BIT()` (line numbers kept)."""
    out, stack = [], []  # an entry per open #if: None (another condition) or whether we are in such a branch
    for line in text.split("\n"):
        directive = re.match(r"\s*#\s*(if\w*|elif|else|endif)\b(.*)", line)
        if directive:
            word, condition = directive[1], directive[2]
            if word.startswith("if"):
                test = re.search(r"(!?)\s*S3RE_WITH_TESTS\b", condition)
                wide = re.search(r"(!?)\s*S3RE_64BIT\(\)", condition)
                if "||" in condition or not (test or wide):
                    stack.append(None)
                elif test:
                    stack.append(not test[1])
                else:
                    stack.append(bool(wide[1]))
            elif word == "endif" and stack:
                stack.pop()
            elif word == "else" and stack and stack[-1] is not None:
                stack[-1] = not stack[-1]
        out.append("" if any(stack) else line)
    return "\n".join(out)


def own_functions(code: str) -> set[str]:
    """Functions and methods of ours, some of which have the name of a Windows function."""
    return set(re.findall(r"(?!return\b|else\b)\b\w+[*&]*\s+[*&]*(\w+)\(", code)) | set(re.findall(r"\bauto (\w+) =", code))


class File:
    def __init__(self, path: str, names: set[str]):
        self.path = os.path.relpath(path, SOURCE).replace("\\", "/")
        parts = self.path.split("/")
        self.folder = "/".join(parts[:2]) if parts[0] == "game" and len(parts) > 2 else parts[0] if len(parts) > 1 else "."
        code = without_tests(without_comments(open(path, encoding="utf-8").read()))
        self.headers = WINDOWS_INCLUDE.findall(code)
        body = re.sub(r"^\s*#\s*include.*", "", code, flags=re.M)
        words = collections.Counter(re.findall(r"(?<![\w.])(?<!->)(?<!\w::)[A-Za-z_]\w*", body))
        self.names = collections.Counter({w: c for w, c in words.items() if w in names})
        for name in own_functions(body) & set(self.names):
            del self.names[name]
        self.imports = collections.Counter(re.findall(r"\bg_import(\w+)", body))


def survey() -> list[File]:
    names = declared()
    for path in glob.glob(os.path.join(SOURCE, "game", "**", "*.h"), recursive=True):  # methods that others call
        names -= own_functions(without_tests(without_comments(open(path, encoding="utf-8").read())))
    files = []
    for path in sorted(glob.glob(os.path.join(SOURCE, "**", "*"), recursive=True)):
        relative = os.path.relpath(path, SOURCE).replace("\\", "/")
        if not path.endswith((".cpp", ".h")) or path.endswith("_tests.cpp") or relative.split("/")[0] in STAYS \
                or relative == LAYOUT_CHECKS:
            continue
        if "/" not in relative:
            continue
        files.append(File(path, names))
    return files


def group_of(name: str) -> str:
    return next(group for group, pattern in GROUPS if re.fullmatch(pattern, name))


def word_size_mistakes() -> list[str]:
    """Wrong ways to ask for the 64-bit build, which compile and mean something else (src/common/word_size.h)."""
    bad = []
    for path in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*"), recursive=True)):
        name = os.path.relpath(path, ROOT).replace("\\", "/")
        if not path.endswith((".cpp", ".h")) or name == "src/common/word_size.h":
            continue
        code = without_comments(open(path, encoding="utf-8").read())
        if re.search(r"\b_WIN64\b", code):
            bad.append(f"{name}: _WIN64 exists only on Windows: S3RE_64BIT() of common/word_size.h")
        if re.search(r"\bS3RE_64BIT\b(?!\(\))|defined\s*\(?\s*S3RE_64BIT", code):
            bad.append(f"{name}: S3RE_64BIT() is always defined and needs its brackets: `#if S3RE_64BIT()`")
        if "S3RE_64BIT" in code and "common/word_size.h" not in open(path, encoding="utf-8").read():
            bad.append(f'{name}: uses S3RE_64BIT() without including "common/word_size.h" itself')
    return bad


def long_in_headers(files) -> list[str]:
    """`long` in the declarations of the game's headers: 4 bytes on Windows, 8 on macOS and Linux
    (tools/portable_abi.py --long finds what a layout check sees)."""
    bad = []
    for file in files:
        # (watcom::Long is defined in the first; the second names an intrinsic of Microsoft's compiler)
        if not file.path.endswith(".h") or file.path in ("watcom/except.h", "system/compiler.h"):
            continue
        code = without_tests(without_comments(open(os.path.join(SOURCE, file.path), encoding="utf-8").read()))
        code = re.sub(r"\blong\s+(long|double)\b|\b\w+_cast<[^<>()]*>", "", code)
        if re.search(r"\blong\b", code):
            bad.append(f"{file.path}: `long` in a header: std::int32_t (or watcom::Long as a container's element)")
    return bad


def findings(files) -> list[str]:
    """The Windows names and headers in files that had none, wrong tests for 64 bits and `long` (inventory.py check)."""
    return word_size_mistakes() + long_in_headers(files) + [f"{f.path}: Windows names in a file that has to be free of them ({', '.join(f.headers + sorted(f.names))}): "
            "use src/s3re/system (docs/windows_free_plan.md)"
            for f in files if (f.headers or f.names) and not LEFT.fullmatch(f.path)]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--groups", action="store_true")
    parser.add_argument("--imports", action="store_true")
    parser.add_argument("--files", nargs="*")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    files = survey()
    if args.check:
        bad = findings(files)
        print("\n".join(bad) or f"windows names: only in the files of LEFT, {sum(1 for f in files if not LEFT.fullmatch(f.path))} files without any")
        return 1 if bad else 0
    if args.files is not None:
        for f in files:
            if (f.headers or f.names) and (not args.files or any(x in f.path for x in args.files)):
                print(f"{f.path}  <{' '.join(f.headers)}>  " + ", ".join(f"{n} {c}" for n, c in f.names.most_common()))
        return 0
    if args.imports:
        uses = collections.Counter()
        for f in files:
            if not f.path.startswith("game/globals.h"):
                uses += f.imports
        print(f"{len(uses)} functions, {sum(uses.values())} uses")
        by_group = collections.defaultdict(list)
        for name, count in uses.most_common():
            by_group[group_of(name)].append(f"{name} {count}")
        for group, _ in GROUPS:
            if by_group[group]:
                print(f"\n{group} ({len(by_group[group])}): " + ", ".join(by_group[group]))
        return 0
    if args.groups:
        uses, where = collections.defaultdict(collections.Counter), collections.defaultdict(set)
        for f in files:
            for name, count in f.names.items():
                uses[group_of(name)][name] += count
                where[group_of(name)].add(f.path)
        for group, _ in GROUPS:
            if uses[group]:
                print(f"\n{group}: {len(uses[group])} names, {sum(uses[group].values())} uses, {len(where[group])} files")
                print("  " + ", ".join(f"{n} {c}" for n, c in uses[group].most_common()))
        return 0
    rows = collections.defaultdict(lambda: [0] * 6)
    for f in files:
        for key in (f.folder, "total"):
            row = rows[key]
            row[0] += 1
            row[1] += bool(f.headers)
            row[2] += bool(f.headers) and not f.names
            row[3] += bool(f.names)
            row[4] += sum(f.names.values())
            row[5] += sum(f.imports.values())
    print(f"{'folder':24}{'files':>7}{'include':>9}{'no name':>9}{'names in':>10}{'uses':>7}{'calls':>7}")
    for key in sorted(rows, key=lambda k: (k == "total", k)):
        print(f"{key:24}" + "".join(f"{v:>{w}}" for v, w in zip(rows[key], (7, 9, 9, 10, 7, 7))))
    return 0


if __name__ == "__main__":
    sys.exit(main())
