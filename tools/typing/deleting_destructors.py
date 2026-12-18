"""Gives the compiler-generated deleting destructors of
src/s3re/msvc6/deleting_destructors.cpp a typed `self` (stage 4).

Each of them calls one class destructor; that destructor's first parameter
(its declaration in src/, fully qualified) is the class of `self`. Where it
is a `void*` or a number, OBJECTS below names the class (from the
destructor's name and the RTTI class in the file's header comment), or the
function stays as it is. The virtual-base kind gets the place of the
CScreenElement virtual base (`ui::ElementThis<X>*`) and returns the object
(`X*`); the "sub" kind gets its second base at +4 (`CWin32Handle*`) and
returns the object. Destructors reached through a jump thunk (a naked
`void __cdecl()` declaration) are called through S3RE_CALL_AS with the
type of what the thunk jumps to.

Writes build/typing/deleting_destructors_spec.txt for retype.py (which then
changes every declaration, the definitions too) and rewrites the bodies in
deleting_destructors.cpp. Usage:
    python tools/typing/deleting_destructors.py [--write]
    python tools/typing/retype.py build/typing/deleting_destructors_spec.txt
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
FILE = ROOT / "src/s3re/msvc6/deleting_destructors.cpp"
SPEC = ROOT / "build/typing/deleting_destructors_spec.txt"

FRAMEWORK = "s3re::game::framework::"
# Destructors whose callee takes `void*` (or a thunk): the class of `self`.
OBJECTS = {
    # DirectX/Win32 exceptions: all derive from Win32::CException (RTTI)
    "ScalarDeletingDestructor_5b88c0": FRAMEWORK + "CException",  # DirectX::CAppNotActiveException
    "ScalarDeletingDestructor_614130": FRAMEWORK + "CException",  # Win32::CMCIException
    "ScalarDeletingDestructor_5be3c0": FRAMEWORK + "CException",  # DirectX::CDirectDrawException
    "ScalarDeletingDestructor_5bfff0": FRAMEWORK + "CException",  # DirectX::CDirectPlayException
    "ScalarDeletingDestructor_613bb0": FRAMEWORK + "CException",  # Win32::CMMException
    # Win32::CWin32WaitableBag<...>: CWaitableBag's generated methods are these destructors
    "ScalarDeletingDestructor_4639a0": FRAMEWORK + "CWaitableBag",
    "ScalarDeletingDestructor_5b8440": FRAMEWORK + "CWaitableBag",
    # through jump thunks
    "ScalarDeletingDestructor_49cb50": FRAMEWORK + "CLMGeneric",  # jmp ~CLMGeneric
    "ScalarDeletingDestructor_5c2780": FRAMEWORK + "CMemorySoundFile",  # jmp ~CSoundFile
    # its destructor 0x49dab0 takes the object too (also found from it)
    "ScalarDeletingDestructor_49da90": "s3re::game::net::CEventFile",
}
# The "sub" kind: `self` is the CWin32Handle at +4, the result the object.
SUB_OBJECTS = {
    "ScalarDeletingDestructor_5b6070": FRAMEWORK + "CGameThread",
    "ScalarDeletingDestructor_5b6570": FRAMEWORK + "CGameDrawThread",
    "ScalarDeletingDestructor_60bf90": FRAMEWORK + "CWaitable",
    "ScalarDeletingDestructor_60ca00": FRAMEWORK + "CEvent",
    "ScalarDeletingDestructor_60cf70": FRAMEWORK + "CTimer",
    "ScalarDeletingDestructor_60dfc0": FRAMEWORK + "CThread",
    "ScalarDeletingDestructor_42c310": "s3re::game::gfx::CDrawThread",  # jmp to its destructor
    "ScalarDeletingDestructor_4308b0": "s3re::game::MessageQueue",  # CEventQueue
}
# The virtual-base kind through an adjustor thunk: the element place.
VBASE_THUNKS = {
    "ScalarDeletingDestructor_42a250": "s3re::game::ui::ElementThis<s3re::game::ui::CAnimatedButton>*",
    "ScalarDeletingDestructor_42aa60": "s3re::game::ui::ElementThis<s3re::game::ui::CImageButton>*",
    "CompleteDestructor_441720": "s3re::game::ui::ElementThis<s3re::game::ui::CAnimatedButton>*",
    "CompleteDestructor_41e270": "s3re::game::ui::ElementThis<s3re::game::ui::CImageButton>*",
}
HANDLE = FRAMEWORK + "CWin32Handle"

DEFINITION = re.compile(
    r"^std::uintptr_t __fastcall (ScalarDeletingDestructor_\w+)\(std::uintptr_t self, void\*, std::uint32_t flags\) \{\n"
    r"    return (DeletingDestructor|VirtualBaseDeletingDestructor|SubobjectDeletingDestructor)"
    r"\(CallAddress\(S3RE_CALL\((0x\w+), ([\w:]+)\)\)", re.M)


# The complete-object destructors of a member with the CScreenElement virtual
# base: `self` is the member (its class), the destructor gets its element place.
COMPLETE = re.compile(
    r"^std::uint32_t __fastcall (CompleteDestructor_\w+)\(std::uintptr_t self, void\*\) \{\n"
    r"    return (VirtualBaseDestructor)\(CallAddress\(S3RE_CALL\((0x\w+), ([\w:]+)\)\)", re.M)


def first_parameters():
    """callee name -> its fully qualified first parameter type (s3re::...)."""
    found = {}
    pattern = re.compile(r"__fastcall (\w+)\((s3re::[\w:<>]+\*|game::[\w:<>]+\*)")
    for path in (ROOT / "src").rglob("*"):
        if path.suffix in (".h", ".cpp"):
            for name, type_ in pattern.findall(path.read_text(encoding="utf-8", errors="replace")):
                if type_.startswith("s3re::") or name not in found:
                    found[name] = type_ if type_.startswith("s3re::") else "s3re::" + type_
    return found


def main():
    write = "--write" in sys.argv
    text = FILE.read_bytes().decode("utf-8")
    types = first_parameters()
    spec, edits, skipped = [], {}, []
    for m in list(DEFINITION.finditer(text)) + list(COMPLETE.finditer(text)):
        name, kind, address, callee = m[1], m[2], m[3], m[4]
        short = callee.split("::")[-1]
        thunk = short.startswith(("JmpThunk_", "AdjustorThunk_"))
        callee_type = types.get(short)
        call = f"S3RE_CALL({address}, {callee})"
        if kind == "DeletingDestructor":
            obj = OBJECTS.get(name) or (callee_type[:-1] if callee_type else None)
            if obj is None or (thunk and name not in OBJECTS):
                skipped.append((name, callee))
                continue
            self_type = ret = obj + "*"
            if thunk:
                call = f"S3RE_CALL_AS({address}, {callee}, void(__fastcall*)({self_type}, void*))"
        elif kind == "VirtualBaseDestructor":
            element = VBASE_THUNKS.get(name) if thunk else callee_type
            if not element or "ElementThis<" not in element:
                skipped.append((name, callee))
                continue
            if thunk:
                call = f"S3RE_CALL_AS({address}, {callee}, void(__fastcall*)({element}, void*))"
            self_type = re.search(r"ElementThis<(.*)>\*$", element)[1] + "*"
            spec.append(f"{name}  0={self_type}")
            edits[m.start(2)] = (m[0][m.start(2) - m.start():], f"{kind}({call}")
            continue
        elif kind == "VirtualBaseDeletingDestructor":
            if thunk and name in VBASE_THUNKS:
                callee_type = VBASE_THUNKS[name]
                call = f"S3RE_CALL_AS({address}, {callee}, void(__fastcall*)({callee_type}, void*))"
            elif thunk or not callee_type or "ElementThis<" not in callee_type:
                skipped.append((name, callee))
                continue
            self_type = callee_type
            ret = re.search(r"ElementThis<(.*)>\*$", callee_type)[1] + "*"
        else:
            if name not in SUB_OBJECTS:
                skipped.append((name, callee))
                continue
            self_type, ret = HANDLE + "*", SUB_OBJECTS[name] + "*"
            if thunk:
                call = f"S3RE_CALL_AS({address}, {callee}, void(__fastcall*)({self_type}, void*))"
        spec.append(f"{name}  0={self_type}  ret={ret}")
        helper = kind + (f"<{ret[:-1]}>" if kind == "SubobjectDeletingDestructor" else "")
        edits[m.start(2)] = (m[0][m.start(2) - m.start():], f"{helper}({call}")
    print(len(spec), "typed;", len(skipped), "left:", " ".join(n[-6:] + "(" + c.split("::")[-1] + ")" for n, c in skipped))
    if write:
        SPEC.parent.mkdir(parents=True, exist_ok=True)
        SPEC.write_bytes(("\n".join(spec) + "\n").encode("utf-8"))
        out, at = [], 0
        for start in sorted(edits):
            old, new = edits[start]
            assert text.startswith(old, start), text[start:start + 80]
            out += [text[at:start], new]
            at = start + len(old)
        FILE.write_bytes(("".join(out) + text[at:]).encode("utf-8"))


if __name__ == "__main__":
    main()
