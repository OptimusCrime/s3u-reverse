"""Emulator-based differential testing of original functions against ours.

Loads S3.EXE (the original code) and s3re.dll (our reimplementations) into a
Unicorn x86 emulator and calls an original function and its replacement on
identical arguments, registers and memory. See tools/emutest/run.py for what
is compared.

Memory model. The world object (ECX of the CGameData methods) is mapped at
WORLD_BASE. Its contents are random but lazy: the first time a byte is read
or written it is materialized from a deterministic function of (case seed,
address), so both functions see the same random world without any setup,
and only the touched bytes cost anything. Values are drawn per aligned dword
from a pool of small numbers, random numbers and constants that appear in
the original function's code, so comparisons against those constants are
hit. Tests can pin specific bytes (presets).

Every run logs the bytes it overwrote; afterwards the writes are undone so
the other function starts from the same state.

Calls of the game's DebugLog (DEBUG_LOG, a bare `ret`) are recorded with
their format address and as many argument dwords as the format string has
conversions, so replacements must log the same messages with the same
arguments in the same order. A format in the stack (a text sprintf'd into
a buffer first) is recorded as its text.

The game's operator new and delete are replaced by a bump allocator in the
world area (HEAP_OFFSET; reset for every call, so both functions get the
same addresses, and the blocks are lazily random and compared like the
world); every call is recorded ("new", size, address) / ("delete",
address) and must match. std::_Xlen and std::_Xran (which throw a C++
exception in the game) are recorded as ("throw", address) and end the run;
the stack and callee-saved registers are then not compared.
_CxxThrowException (CXX_THROW) is a thrower too; it is recorded with the
first dword of the thrown object (read through its first argument, which
points into the frame of the function that throws) and the throw info, or,
with Spec.thrown_object, with the object's contents (given byte ranges).

Callee probes (Spec.callees): calls of chosen S3.EXE functions that are not
reimplemented (and whose own code the emulator can't run, e.g. constructors
of exception objects or the C runtime's free) are recorded with their
arguments instead of being run; see Emulator.set_callees.

FS points at a fake thread information block (outside the compared memory),
so code with exception-handling frames (fs:[0]) runs.
"""

from __future__ import annotations

import bisect
import os
import re
import struct
from dataclasses import dataclass, field

import capstone
import pefile
from unicorn import (UC_ARCH_X86, UC_HOOK_BLOCK, UC_HOOK_CODE, UC_HOOK_INSN, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE, UC_MODE_32, Uc, UcError)
from unicorn.x86_const import (UC_X86_INS_CPUID, UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_ECX,
                               UC_X86_REG_EDI, UC_X86_REG_EDX, UC_X86_REG_EIP, UC_X86_REG_ESI,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FS, UC_X86_REG_GDTR,
                               UC_X86_REG_DS, UC_X86_REG_EFLAGS, UC_X86_REG_ES, UC_X86_REG_FPSW,
                               UC_X86_REG_FP0, UC_X86_REG_FPTAG, UC_X86_REG_SS)

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

WORLD_BASE = 0x40000000
WORLD_SIZE = 0x02000000  # 32 MB covers every world offset used so far
DEBUG_LOG = 0x00428720
_CONVERSION = re.compile(rb"%[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?[hlL]*([a-zA-Z%])")
STACK_BASE = 0x00200000
STACK_SIZE = 0x00100000
RETURN_ADDRESS = 0x00010000  # sentinel: emulation stops when it is reached
ST0_PRELUDE, ST0_DATA = 0x100, 0x200  # in the sentinel page: Emulator.call's st0 loader
OPERATOR_NEW = 0x0061efb9
OPERATOR_DELETE = 0x0061e4ef
CXX_THROW = 0x0061f027  # _CxxThrowException(object, throw info)
THROWERS = (0x0061e4fa, 0x0061e646, CXX_THROW)  # std::_Xlen, std::_Xran, _CxxThrowException
HEAP_OFFSET = 0x01fc0000  # world offset of the fake heap (after specs.SCRATCH)
HEAP_SIZE = 0x00030000
TEB_BASE = 0x00300000
STACK_WINDOW = (64, 32)  # Outcome.registers["stack"]: bytes below / above the return address
GDT_BASE = 0x00310000
FLAT_SELECTOR = 2 << 3    # GDT entry 2, RPL 0
FS_SELECTOR = (3 << 3) | 3  # GDT entry 3, RPL 3
MAX_INSTRUCTIONS = 20_000_000
# Probes: a fake vtable whose slot k points at VIRTUAL_CODE + k, and stub
# addresses for imported Windows functions (API_CODE + 4 * n, written into
# the import tables of S3.EXE and s3re.dll). Calling one records the call
# instead of running anything (see Emulator._on_virtual / _on_api).
PROBE_BASE = 0x00340000
FAKE_VTABLE = PROBE_BASE              # 0x400 slots
VIRTUAL_CODE = PROBE_BASE + 0x1000
API_CODE = PROBE_BASE + 0x2000
PROBE_SIZE = 0x3000
SCRATCH_PAGE = 0x00020000  # mapped and unmapped once at start (see new_uc)


def _rect(machine, address):
    return struct.unpack("<4i", machine.guest_read(address, 16))


def _api_intersect_rect(machine, uc, args):
    """IntersectRect(dst, a, b), as user32 does it: an empty result (all 0)
    and FALSE unless both are non-empty and overlap."""
    dst, a, b = args
    ra, rb = _rect(machine, a), _rect(machine, b)
    empty = lambda r: r[2] <= r[0] or r[3] <= r[1]
    result = (max(ra[0], rb[0]), max(ra[1], rb[1]), min(ra[2], rb[2]), min(ra[3], rb[3]))
    ok = not empty(ra) and not empty(rb) and not empty(result)
    machine.guest_write(dst, struct.pack("<4i", *(result if ok else (0, 0, 0, 0))))
    return int(ok), ("IntersectRect", *ra, *rb)


def _api_is_rect_empty(machine, uc, args):
    r = _rect(machine, args[0])
    return int(r[2] <= r[0] or r[3] <= r[1]), ("IsRectEmpty", *r)


def _api_pt_in_rect(machine, uc, args):
    r = _rect(machine, args[0])
    x, y = (struct.unpack("<i", struct.pack("<I", v))[0] for v in args[1:3])
    return int(r[0] <= x < r[2] and r[1] <= y < r[3]), ("PtInRect", *r, x, y)


def _api_sleep(machine, uc, args):
    return 0, ("Sleep", args[0])


def _api_output_debug_string(machine, uc, args):
    """OutputDebugStringA(text): records the text (up to its zero byte, at most
    256 bytes; the buffer's address differs between the two frames)."""
    text = machine.guest_read(args[0], 256).split(b"\0")[0]
    return 0, ("OutputDebugStringA", text)


def _api_close_handle(machine, uc, args):
    return 1, ("CloseHandle", args[0])


def _api_time_get_time(machine, uc, args):
    """timeGetTime(): a value fixed by the case and the number of probe calls
    so far (both functions get the same times as long as they make the same
    calls)."""
    value = _mix((machine.seed << 32) ^ (0x71AE0000 + len(machine.probe_calls))) & 0xFFFFFFFF
    return value, ("timeGetTime",)


def _api_get_drive_type(machine, uc, args):
    """GetDriveTypeA(root): a drive type 0..6 (sometimes any value) fixed by
    the case and the root's first four bytes, which are recorded (the
    buffer's address differs between the two frames)."""
    root = machine.guest_read(args[0], 4)
    value = _mix((machine.seed << 32) ^ 0x6D7E0000 ^ int.from_bytes(root, "little"))
    return (value % 7 if value & 0x700 else value & 0xFFFFFFFF), ("GetDriveTypeA", root)


# The text UuidToStringA hands out: world memory below specs.SCRATCH, after
# FormatMessageA's text (logic-r9: CommitMultiplayerSave copies it into a
# string; before, the pointer was never dereferenced).
RPC_STRING = WORLD_BASE + 0x01F81000


def _api_uuid_to_string(machine, uc, args):
    """UuidToStringA(uuid, &text): records the 16 GUID bytes; mostly writes
    the GUID's text ("xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx", lowercase) at
    RPC_STRING and stores that pointer (RPC_S_OK); about one call in eight
    stores null and returns RPC_S_OUT_OF_MEMORY (14), so the callers' null
    checks are reached."""
    guid = machine.guest_read(args[0], 16)
    h = _api_hash(machine, 0x55000000)
    if (h & 7) == 0:
        uc.mem_write(args[1], bytes(4))
        return 14, ("UuidToStringA", guid)
    d1, d2, d3 = struct.unpack("<IHH", guid[:8])
    text = "%08x-%04x-%04x-%s-%s" % (d1, d2, d3, guid[8:10].hex(), guid[10:].hex())
    machine.guest_write(RPC_STRING, text.encode() + b"\0")
    uc.mem_write(args[1], struct.pack("<I", RPC_STRING))
    return 0, ("UuidToStringA", guid)


def _api_rpc_string_free(machine, uc, args):
    """RpcStringFreeA(&text): records the text pointer and clears it, as
    RPCRT4 does."""
    text = struct.unpack("<I", machine.guest_read(args[0], 4))[0]
    uc.mem_write(args[0], bytes(4))
    return 0, ("RpcStringFreeA", text)
def _api_hash(machine, salt):
    """A value fixed by the case, the probe calls so far and a salt."""
    return _mix((machine.seed << 32) ^ (salt + len(machine.probe_calls)))


def _api_text(machine, address, size=64):
    """A C string argument by content (null: None); its buffer may differ
    between the two frames."""
    if address == 0:
        return None
    return machine.guest_read(address, size).split(b"\0")[0]


def _api_fails(h):
    """True for about one call in four."""
    return (h & 3) == 0


def _api_value(h):
    """A 32-bit result that is never -1."""
    v = (h >> 8) & 0xFFFFFFFF
    return 0 if v == 0xFFFFFFFF else v


def _api_co_create_guid(machine, uc, args):
    """CoCreateGuid(guid): mostly S_OK with 16 random bytes written, about
    one call in four an error HRESULT (bit 31 set) without writing (session
    58, GameSettings::LoadSaveGame)."""
    h = _api_hash(machine, 0x60110000)
    if _api_fails(h):
        return 0x80000000 | ((h >> 8) & 0xFFFF), ("CoCreateGuid", args[0])
    guid = struct.pack("<QQ", _mix(h ^ 0x1111), _mix(h ^ 0x2222))
    machine.guest_write(args[0], guid)
    return 0, ("CoCreateGuid", args[0])


def _api_create_file(machine, uc, args):
    """CreateFileA: INVALID_HANDLE_VALUE or a handle."""
    h = _api_hash(machine, 0xCF000000)
    record = ("CreateFileA", _api_text(machine, args[0]), *args[1:])
    return (0xFFFFFFFF if _api_fails(h) else _api_value(h)), record


def _api_delete_file(machine, uc, args):
    """DeleteFileA(path): the path by contents; fails about one call in four
    (logic-r9)."""
    h = _api_hash(machine, 0xDE000000)
    return (0 if _api_fails(h) else 1), ("DeleteFileA", _api_text(machine, args[0], 300))


def _api_move_file(machine, uc, args):
    """MoveFileA(existing, new): both paths by contents; fails about one call
    in four (logic-r9)."""
    h = _api_hash(machine, 0x30000000)
    return (0 if _api_fails(h) else 1), ("MoveFileA", _api_text(machine, args[0], 300),
                                         _api_text(machine, args[1], 300))


def _api_get_last_error(machine, uc, args):
    """GetLastError: mostly 0, 2, 3 or 5 (the codes the callers test), else
    any value."""
    h = _api_hash(machine, 0x6E000000)
    choices = (0, 2, 3, 5)
    return (choices[(h >> 4) & 3] if h & 7 else (h >> 8) & 0xFFFFFFFF), ("GetLastError",)


def _api_file_transfer(name, salt):
    def handler(machine, uc, args):
        """ReadFile / WriteFile(file, buffer, size, done, overlapped): fails
        or not; `done` (when given) gets a random count."""
        h = _api_hash(machine, salt)
        if args[3] != 0:
            machine.guest_write(args[3], struct.pack("<I", (h >> 16) & 0xFFFFFFFF))
        return (0 if _api_fails(h) else _api_value(h) | 1), (name, *args)
    return handler


def _api_set_file_pointer(machine, uc, args):
    """SetFilePointer(file, low, high*, method): -1 or a position; *high
    (when given) is recorded and gets a random value."""
    h = _api_hash(machine, 0x5E000000)
    high = None
    if args[2] != 0:
        high = machine.guest_read(args[2], 4)
        machine.guest_write(args[2], struct.pack("<I", (h >> 16) & 0xFFFFFFFF))
    return (0xFFFFFFFF if _api_fails(h) else _api_value(h)), ("SetFilePointer", *args, high)


def _api_get_file_size(machine, uc, args):
    """GetFileSize(file, high*): -1 or a size; *high gets a random value."""
    h = _api_hash(machine, 0x65000000)
    if args[1] != 0:
        machine.guest_write(args[1], struct.pack("<I", (h >> 16) & 0xFFFFFFFF))
    return (0xFFFFFFFF if _api_fails(h) else _api_value(h)), ("GetFileSize", *args)


def _api_create_file_mapping(machine, uc, args):
    h = _api_hash(machine, 0xC3000000)
    record = ("CreateFileMappingA", *args[:5], _api_text(machine, args[5]))
    return (0 if _api_fails(h) else _api_value(h) | 1), record


def _api_map_view(machine, uc, args):
    h = _api_hash(machine, 0x3A000000)
    return (0 if _api_fails(h) else _api_value(h) | 1), ("MapViewOfFile", *args)


def _api_unmap_view(machine, uc, args):
    h = _api_hash(machine, 0x0A000000)
    return (h >> 8) & 0xFFFFFFFF, ("UnmapViewOfFile", *args)


def _api_get_system_info(machine, uc, args):
    """GetSystemInfo(info): random fields, a page size of 0x800..0x2000 at
    +4 (the buffer is the caller's stack)."""
    h = _api_hash(machine, 0x51000000)
    info = bytearray(_mix(h + i) & 0xFF for i in range(36))
    info[4:8] = struct.pack("<I", (0x800, 0x1000, 0x2000, 0x1000)[h & 3])
    machine.guest_write(args[0], bytes(info))
    return 0, ("GetSystemInfo",)


# The memory DetachMemory walks in its spec (world offsets): VirtualQuery
# reports committed regions inside it.
DETACH_LOW = 0x01E00000
DETACH_HIGH = 0x01E40000
_PROTECTS = (0x02, 0x04, 0x08, 0x80, 0x01, 0x104, 0x20, 0x40, 0x202)


def _api_virtual_query(machine, uc, args):
    """VirtualQuery(address, info, size): a committed region from up to two
    pages below the address to past it, inside the DETACH area of the
    world (or reaching past its end), with one of a set of protections;
    sometimes a short count (the caller's error check)."""
    h = _api_hash(machine, 0x71000000)
    address, info, size = args
    low, high = WORLD_BASE + DETACH_LOW, WORLD_BASE + DETACH_HIGH
    page = address & ~0xFFF
    if address >= 0x80000000:
        return 0, ("VirtualQuery", address, size)  # kernel space: fails, as in Windows
    if not low <= address < high:
        # Outside the area: one inaccessible region up to the area or
        # 0x80000000 (nothing is touched).
        # (libs-r10: below the area the region ends at it, so that an
        # address-space walk such as RecordModuleList's reaches the area.)
        end = low if address < low else 0x80000000
        machine.guest_write(info, struct.pack("<7I", page, page, 0x01, end - page, 0x1000, 0x01, 0x20000))
        machine.last_protect = 0x01
        return 28, ("VirtualQuery", address, size)
    base = max(low, page - ((h >> 4) % 3) * 0x1000)
    below = page - base
    room = max(1, (high - page) // 0x1000)
    if (h >> 20) & 3 == 0:
        region = (high - base) + ((h >> 8) & 0x2FFF)
    else:
        region = below + (((h >> 24) % room) + 1) * 0x1000
    protect = _PROTECTS[(h >> 32) % len(_PROTECTS)]
    machine.last_protect = protect
    machine.guest_write(info, struct.pack("<7I", base, base, 0x04, region, 0x1000, protect, 0x40000))
    result = 28 if (h >> 40) & 15 else (h >> 44) % 28
    return result, ("VirtualQuery", address, size)


def _api_virtual_protect(machine, uc, args):
    """VirtualProtect(address, size, protect, old*): *old is the protection
    the last VirtualQuery reported (or sometimes another); fails sometimes."""
    h = _api_hash(machine, 0x7B000000)
    old = getattr(machine, "last_protect", 4) if h & 7 else (h >> 8) & 0xFFFFFFFF
    machine.guest_write(args[3], struct.pack("<I", old))
    return (0 if (h >> 40) & 15 == 0 else 1), ("VirtualProtect", *args[:3])


def _api_get_current_directory(machine, uc, args):
    """GetCurrentDirectoryA(size, buffer): 0 (failure) or a path."""
    h = _api_hash(machine, 0x6C000000)
    if _api_fails(h):
        return 0, ("GetCurrentDirectoryA", args[0])
    text = b"C:\\Games\\S3\\Gfx%u" % ((h >> 8) & 3)
    machine.guest_write(args[1], text + b"\0")
    return len(text), ("GetCurrentDirectoryA", args[0])


def _api_set_current_directory(machine, uc, args):
    h = _api_hash(machine, 0x5C000000)
    return (0 if _api_fails(h) else 1), ("SetCurrentDirectoryA", _api_text(machine, args[0]))


def _api_find_first_file(machine, uc, args):
    """FindFirstFileA(name, data): INVALID_HANDLE_VALUE or a handle; the
    data buffer (the caller's stack) is left alone."""
    h = _api_hash(machine, 0xFF000000)
    return (0xFFFFFFFF if (h & 1) == 0 else _api_value(h)), ("FindFirstFileA", _api_text(machine, args[0]))


def _api_find_close(machine, uc, args):
    h = _api_hash(machine, 0xFC000000)
    return (0 if _api_fails(h) else 1), ("FindClose", *args)


FAKE_MODULE = 0x7FFE0000
# GetProcAddress hands out this probe (a slot of the fake vtable's code):
# calling the returned function is recorded as a virtual call of slot
# PROC_SLOT, which the spec declares (session 56: DirectSoundCreate in
# CDirectSound::Connect).
PROC_SLOT = 0x3F0


def _api_load_library(machine, uc, args):
    """LoadLibraryA(name): null or a fake module handle."""
    h = _api_hash(machine, 0x11000000)
    return (0 if _api_fails(h) else FAKE_MODULE), ("LoadLibraryA", _api_text(machine, args[0]))


def _api_get_proc_address(machine, uc, args):
    """GetProcAddress(module, name): null or the PROC_SLOT probe."""
    h = _api_hash(machine, 0x9A000000)
    return (0 if _api_fails(h) else VIRTUAL_CODE + PROC_SLOT), ("GetProcAddress", args[0],
                                                                 _api_text(machine, args[1]))


# FormatMessageA's text (session 58): world memory below specs.SCRATCH.
FORMAT_MESSAGE_TEXT = WORLD_BASE + 0x01F80000


def _api_text_bytes(h, length):
    """`length` non-zero bytes fixed by the hash `h`."""
    return bytes((_mix(h + i) & 0xFF) | 1 for i in range(length))


def _api_format_message(machine, uc, args):
    """FormatMessageA(flags, source, id, language, buffer, size, arguments)
    with FORMAT_MESSAGE_ALLOCATE_BUFFER: *buffer = FORMAT_MESSAGE_TEXT, a
    text of 0..39 bytes (mostly ending in CR LF; sometimes 0 or 1 bytes),
    written also when the call fails (returns 0 in about one call in four;
    otherwise the length)."""
    h = _api_hash(machine, 0xF0000000)
    length = (h >> 8) % 2 if (h >> 4) % 6 == 0 else (h >> 8) % 40
    text = bytearray(_api_text_bytes(h, length))
    if length >= 2 and (h >> 40) & 3:
        text[-2:] = b"\r\n"
    machine.guest_write(FORMAT_MESSAGE_TEXT, bytes(text) + b"\0")
    machine.guest_write(args[4], struct.pack("<I", FORMAT_MESSAGE_TEXT))
    record = ("FormatMessageA", args[0], args[1], args[2], args[3], args[5], args[6])
    return (0 if _api_fails(h) else length), record


def _api_local_free(machine, uc, args):
    return 0, ("LocalFree", args[0])


def _api_mci_get_error_string(machine, uc, args):
    """mciGetErrorStringA(error, text, size): records the buffer's first and
    last four bytes (as the caller prepared it), then mostly writes a text
    of 0..49 bytes; returns 0 or 1."""
    h = _api_hash(machine, 0x3C000000)
    error, text, size = args
    record = ("mciGetErrorStringA", error, size, machine.guest_read(text, 4), machine.guest_read(text + size - 4, 4))
    if (h >> 4) & 3:
        machine.guest_write(text, _api_text_bytes(h, (h >> 8) % 50) + b"\0")
    return (h >> 12) & 1, record


def _api_paint(name, salt):
    """BeginPaint / EndPaint(window, PAINTSTRUCT*): a DC or 0 (BeginPaint) /
    TRUE; the structure (a stack local) is not recorded."""
    def handler(machine, uc, args):
        h = _api_hash(machine, salt)
        return (0 if _api_fails(h) else _api_value(h) | 1), (name, args[0])
    return handler


def _api_success(name, salt, texts=()):
    """A Windows call that returns success (1, or a random non-zero value:
    a handle, a count) or 0 (failure, about one call in four); records its
    arguments (those in `texts` by their C text)."""
    def handler(machine, uc, args):
        h = _api_hash(machine, salt)
        record = tuple(_api_text(machine, a) if i in texts else a for i, a in enumerate(args))
        return (0 if _api_fails(h) else (1 if h & 0x10 else _api_value(h) | 1)), (name, *record)
    return handler


def _api_mci_send_command(machine, uc, args):
    """mciSendCommandA(device, message, flags, parameters) (session 58):
    records the parameter fields the callers set (MCI_OPEN 0x803: all five,
    then writes a device id; MCI_PLAY 0x806: callback, from, to;
    MCI_STATUS 0x814: the item, then writes the result), returns 0 or an
    MCI error."""
    h = _api_hash(machine, 0x3C100000)
    device, message, flags, block = args
    fields = ()
    if block:
        if message == 0x803:
            fields = struct.unpack("<5I", machine.guest_read(block, 20))
            machine.guest_write(block + 4, struct.pack("<I", (h >> 20) & 7 if h & 0x100 else (h >> 24) & 0xFFFFFFFF))
        elif message == 0x806:
            fields = struct.unpack("<3I", machine.guest_read(block, 12))
        elif message == 0x814:
            fields = struct.unpack("<I", machine.guest_read(block + 8, 4))
            machine.guest_write(block + 4, struct.pack("<I", (h >> 12) & 0x7F))
    result = (0, 0, 0x106, 0x101, 0x10000, (h >> 8) & 0xFFFFFFFF)[(h >> 4) % 6]
    return result, ("mciSendCommandA", device, message, flags, block != 0, *fields)


def _api_wait_for_single_object(machine, uc, args):
    """WaitForSingleObject: WAIT_OBJECT_0, WAIT_TIMEOUT, WAIT_ABANDONED,
    WAIT_FAILED, or any value."""
    h = _api_hash(machine, 0x3A170000)
    choices = (0, 0, 0x102, 0x102, 0x80, 0xFFFFFFFF, 1, (h >> 8) & 0xFFFFFFFF)
    return choices[(h >> 4) & 7], ("WaitForSingleObject", *args)
# -- GDI text functions and critical sections (wip/ui-gdi, session 57) -------
# Device contexts are plain numbers; the text functions record their text
# by contents (at most 256 bytes: the buffers differ between the frames).

def _api_counted_text(machine, address, length):
    if address == 0:
        return None
    n = max(0, min(length if length < 0x80000000 else 0, 256))
    return machine.guest_read(address, n) if n else b""


def _api_select_object(machine, uc, args):
    """SelectObject(dc, object): a random previous object; null (failure)
    about one call in sixteen (wip/text-r6)."""
    h = _api_hash(machine, 0x5E100000)
    return (0 if (h >> 44) & 15 == 0 else (h >> 8) & 0xFFFFFFFF), ("SelectObject", *args)


def _api_get_text_extent_point(machine, uc, args):
    """GetTextExtentPoint32A(dc, text, length, size*): text-like sizes (cx
    0..700, cy 0..40), sometimes any; FALSE about one call in eight."""
    dc, text, length, size = args
    h = _api_hash(machine, 0x7E100000)
    if (h >> 40) & 7 == 0:
        cx, cy = (h >> 8) & 0xFFFFFFFF, (h >> 24) & 0xFFFFFFFF
    else:
        cx, cy = ((h >> 8) & 0xFFFF) % 701, ((h >> 24) & 0xFF) % 41
    if size != 0:
        machine.guest_write(size, struct.pack("<II", cx, cy))
    ok = 0 if (h >> 44) & 7 == 0 else 1
    return ok, ("GetTextExtentPoint32A", dc, _api_counted_text(machine, text, length), length, size != 0)


def _api_set_bk_mode(machine, uc, args):
    return (_api_hash(machine, 0xB4000000) >> 8) % 3, ("SetBkMode", *args)


def _api_set_colour(name, salt):
    def handler(machine, uc, args):
        """SetTextColor / SetBkColor(dc, colour): a random previous colour;
        CLR_INVALID about one call in sixteen (wip/text-r6)."""
        h = _api_hash(machine, salt)
        return (0xFFFFFFFF if (h >> 44) & 15 == 0 else (h >> 8) & 0xFFFFFF), (name, *args)
    return handler


def _api_create_font(machine, uc, args):
    """CreateFontIndirectA(logFont) (wip/text-r6): records the 60 bytes of
    the LOGFONTA; a font handle, null about one call in four."""
    h = _api_hash(machine, 0xF0700000)
    font = bytes(machine.guest_read(args[0], 60)) if args[0] else None
    return (0 if _api_fails(h) else _api_value(h) | 1), ("CreateFontIndirectA", font)


def _api_create_dib_section(machine, uc, args):
    """CreateDIBSection(dc, info, usage, bits*, section, offset)
    (wip/text-r6): records the 48 bytes of the BITMAPINFO; a bitmap handle
    and a bits pointer written to *bits, or null (about one call in four;
    *bits then sometimes null, sometimes untouched)."""
    dc, info, usage, bits, section, offset = args
    h = _api_hash(machine, 0xD1B00000)
    header = bytes(machine.guest_read(info, 48)) if info else None
    record = ("CreateDIBSection", dc, header, usage, bits, section, offset)
    if _api_fails(h):
        if bits and (h >> 40) & 1:
            machine.guest_write(bits, bytes(4))
        return 0, record
    if bits:
        machine.guest_write(bits, struct.pack("<I", (h >> 24) & 0xFFFFFFFF))
    return _api_value(h) | 1, record


def _api_draw_text(machine, uc, args):
    """DrawTextA(dc, text, length, rect, format) (wip/text-r6): records the
    text by contents and the rect's four values; returns a text-like
    height, sometimes any value."""
    dc, text, length, rect, fmt = args
    h = _api_hash(machine, 0xD7000000)
    box = struct.unpack("<4I", machine.guest_read(rect, 16)) if rect else None
    height = (h >> 8) & 0xFFFFFFFF if (h >> 40) & 7 == 0 else ((h >> 8) & 0xFF) % 61
    return height, ("DrawTextA", dc, _api_counted_text(machine, text, length), length, box, fmt)


def _api_text_out(machine, uc, args):
    """TextOutA(dc, x, y, text, length): TRUE mostly."""
    dc, x, y, text, length = args
    ok = 0 if (_api_hash(machine, 0x70000000) & 7) == 0 else 1
    return ok, ("TextOutA", dc, x, y, _api_counted_text(machine, text, length), length)


# -- wip/dialog-r10: the dialog controls' GDI text calls --------------------

def _api_get_text_metrics(machine, uc, args):
    """GetTextMetricsA(dc, metrics): writes a TEXTMETRICA (0x38 bytes; the
    first five fields text-like, sometimes any) even when it fails (FALSE
    about one call in eight)."""
    dc, metrics = args
    h = _api_hash(machine, 0x5E000120)
    words = []
    for k in range(14):
        v = _mix(h + k)
        words.append(v & 0xFFFFFFFF if k >= 5 or v & 0xF00 == 0 else (v >> 12) % 31)
    if metrics:
        machine.guest_write(metrics, struct.pack("<14I", *words))
    return (0 if (h >> 40) & 7 == 0 else 1), ("GetTextMetricsA", dc, metrics != 0)


def _api_get_text_extent_ex_point(machine, uc, args):
    """GetTextExtentExPointA(dc, text, length, maxExtent, fit*, dx*, size*):
    writes a fit count 0..length (sometimes any) and a size; dx is not
    written; FALSE about one call in eight."""
    dc, text, length, max_extent, fit, dx, size = args
    h = _api_hash(machine, 0x5E000121)
    n = length if 0 < length < 1000 else 0
    count = (h >> 28) & 0xFFFFFFFF if (h >> 24) & 15 == 0 else ((h >> 8) & 0xFFFF) % (n + 1)
    if fit:
        machine.guest_write(fit, struct.pack("<I", count))
    if size:
        machine.guest_write(size, struct.pack("<II", ((h >> 24) & 0xFFFF) % 701, ((h >> 40) & 0xFF) % 41))
    ok = 0 if (h >> 50) & 7 == 0 else 1
    return ok, ("GetTextExtentExPointA", dc, _api_counted_text(machine, text, length), length, max_extent,
                fit != 0, dx != 0, size != 0)


def _api_get_device_caps(machine, uc, args):
    """GetDeviceCaps(dc, index): a dpi-like value, sometimes any."""
    h = _api_hash(machine, 0x5E000122)
    value = (h >> 8) & 0xFFFFFFFF if (h >> 40) & 7 == 0 else 60 + ((h >> 8) & 0xFF) % 81
    return value, ("GetDeviceCaps", *args)


def _api_peek_message(machine, uc, args):
    """PeekMessageA(msg, window, first, last, remove) (wip/menus-r5): the
    message buffer is a stack local (recorded by presence); returns
    success like _api_success (nothing is written: Win32::HasPendingMessage
    only tests the result)."""
    h = _api_hash(machine, 0x5E00000E)
    eax = 0 if _api_fails(h) else (1 if h & 0x10 else _api_value(h) | 1)
    return eax, ("PeekMessageA", args[0] != 0, *args[1:])


# --- wip/drawer-r10: the COM start-up of the threads (GetModuleHandleA,
# CoInitialize) and the SurfaceCopy timing (QueryPerformanceFrequency /
# QueryPerformanceCounter, GetTickCount). The clocks are fixed by the case
# and the number of probe calls so far, so both functions see the same
# times as long as they make the same calls; per case a frequency and a
# step per call (with jitter) make the measured routines' sums cross the
# 0.2 s limit after 1..50 calls in varying order.
def _api_get_module_handle(machine, uc, args):
    """GetModuleHandleA(name): null (about one call in four) or FAKE_MODULE."""
    h = _api_hash(machine, 0x5E000110)
    return (0 if _api_fails(h) else FAKE_MODULE), ("GetModuleHandleA", _api_text(machine, args[0]))


def _api_co_initialize(machine, uc, args):
    """CoInitialize(reserved): an HRESULT fixed by the case (S_OK, S_FALSE,
    RPC_E_CHANGED_MODE or any value)."""
    h = _api_hash(machine, 0x5E000111)
    value = [0, 1, 0x80010106, (h >> 8) & 0xFFFFFFFF][(h >> 4) & 3]
    return value, ("CoInitialize", args[0])


def _api_clock_frequency(machine):
    """The case's performance-counter frequency (counts per second)."""
    return 1000 + _mix((machine.seed << 32) ^ 0x5E000112) % 10_000_000


def _api_query_performance_frequency(machine, uc, args):
    """QueryPerformanceFrequency(out): FALSE (no counter, out untouched) in
    about one case in four, else the case's frequency."""
    if (_mix((machine.seed << 32) ^ 0x5E000113) & 3) == 0:
        return 0, ("QueryPerformanceFrequency",)
    machine.guest_write(args[0], struct.pack("<Q", _api_clock_frequency(machine)))
    return 1, ("QueryPerformanceFrequency",)


def _api_clock(machine, salt, rate):
    """A counter value for probe call n: the case's base + n * step +
    jitter, with a step of about 0.0005..0.25 s at `rate` counts/s."""
    n = len(machine.probe_calls)
    case = _mix((machine.seed << 32) ^ salt)
    step = max(1, int(rate * (0.0005 + (case % 1000) / 4000)))
    jitter = _mix((machine.seed << 32) ^ (salt + 1 + n)) % (step + 1)
    return (case >> 16) % (1 << 40) + n * step + jitter


def _api_query_performance_counter(machine, uc, args):
    """QueryPerformanceCounter(out): the case's clock (TRUE)."""
    value = _api_clock(machine, 0x5E000114, _api_clock_frequency(machine))
    machine.guest_write(args[0], struct.pack("<Q", value & 0xFFFFFFFFFFFFFFFF))
    return 1, ("QueryPerformanceCounter",)


def _api_get_tick_count(machine, uc, args):
    """GetTickCount(): the case's millisecond clock (wraps at 32 bits)."""
    return _api_clock(machine, 0x5E000116, 1000) & 0xFFFFFFFF, ("GetTickCount",)


def _api_co_uninitialize(machine, uc, args):
    """CoUninitialize() (wip/menus-r5): recorded, returns nothing (EAX 0)."""
    return 0, ("CoUninitialize",)


def _api_critical_section(name):
    def handler(machine, uc, args):
        """Enter/LeaveCriticalSection(section): recorded (the section lies in
        the compared memory, its address is the same for both). A section on
        the stack (the lock of a local ostrstream's ios, framework-r12:
        CStructuredException::Describe) is recorded as "stack": it sits at
        different addresses in the two frames."""
        section = args[0]
        if STACK_BASE <= section < STACK_BASE + STACK_SIZE:
            section = "stack"
        return 0, (name, section)
    return handler


# -- the registry (Win32::CRegistryKey, wip/app-r4) ---------------------------
# Results are Windows error codes: 0 mostly, else ERROR_FILE_NOT_FOUND,
# ERROR_ACCESS_DENIED, ERROR_MORE_DATA, ERROR_NO_MORE_ITEMS or any value.
# Out-parameters are written on success. Pointers into the world are
# recorded as numbers, others (stack locals, which differ between the two
# frames) by presence.

def _api_reg_result(h):
    if (h & 3) != 0:
        return 0
    return (2, 5, 234, 259, 6, (h >> 16) & 0xFFFFFFFF)[(h >> 4) % 6]


def _api_reg_pointer(p):
    if WORLD_BASE <= p < WORLD_BASE + WORLD_SIZE:
        return p
    return "local" if p else 0


def _api_reg_write32(machine, p, value):
    if p:
        machine.guest_write(p, struct.pack("<I", value & 0xFFFFFFFF))


def _api_reg_bytes(machine, h, buffer, length):
    """A name or data of up to *length bytes (at most 12); *length = the count."""
    if not length:
        return
    n = min(struct.unpack("<I", machine.guest_read(length, 4))[0], 12)
    k = (h >> 24) % (n + 1) if n else 0
    if buffer:
        machine.guest_write(buffer, bytes(((h >> (i % 7)) + i * 37) & 0xFF for i in range(k)))
    machine.guest_write(length, struct.pack("<I", k))


def _api_reg_open(machine, uc, args):
    key, sub, options, sam, result = args
    h = _api_hash(machine, 0x4E600000)
    r = _api_reg_result(h)
    if r == 0:
        _api_reg_write32(machine, result, h >> 20)
    return r, ("RegOpenKeyExA", key, _api_text(machine, sub), options, sam, _api_reg_pointer(result))


def _api_reg_create(machine, uc, args):
    key, sub, reserved, cls, options, sam, security, result, disposition = args
    h = _api_hash(machine, 0x4E610000)
    r = _api_reg_result(h)
    if r == 0:
        _api_reg_write32(machine, result, h >> 20)
        _api_reg_write32(machine, disposition, 1 + ((h >> 8) & 1))
    return r, ("RegCreateKeyExA", key, _api_text(machine, sub), reserved, _api_text(machine, cls), options, sam,
               security, _api_reg_pointer(result), disposition != 0)


def _api_reg_close(machine, uc, args):
    return _api_reg_result(_api_hash(machine, 0x4E620000)), ("RegCloseKey", args[0])


def _api_reg_delete(machine, uc, args):
    return (_api_reg_result(_api_hash(machine, 0x4E630000)),
            ("RegDeleteKeyA", args[0], _api_text(machine, args[1])))


def _api_reg_query_info(machine, uc, args):
    key, cls, cls_length, reserved, *counts, last_write = args
    h = _api_hash(machine, 0x4E640000)
    r = _api_reg_result(h)
    if r == 0:
        _api_reg_bytes(machine, h, cls, cls_length)
        for i, p in enumerate(counts):
            _api_reg_write32(machine, p, (h >> i) % 64 if (h >> (20 + i)) & 1 else _mix(h + i) >> 32)
        if last_write:
            machine.guest_write(last_write, struct.pack("<Q", _mix(h ^ 0x77)))
    return r, ("RegQueryInfoKeyA", key, _api_reg_pointer(cls), _api_reg_pointer(cls_length), reserved,
               *(_api_reg_pointer(p) for p in counts), _api_reg_pointer(last_write))


def _api_reg_enum_key(machine, uc, args):
    """RegEnumKeyExA: the FILETIME is written on every call (EnumKey copies
    its local also after ERROR_NO_MORE_ITEMS, when it would be
    uninitialized)."""
    key, index, name, name_length, reserved, cls, cls_length, last_write = args
    h = _api_hash(machine, 0x4E650000)
    if last_write:
        machine.guest_write(last_write, struct.pack("<Q", _mix(h ^ 0x55)))
    r = _api_reg_result(h)
    if r == 0:
        _api_reg_bytes(machine, h, name, name_length)
        _api_reg_bytes(machine, h >> 3, cls, cls_length)
    return r, ("RegEnumKeyExA", key, index, _api_reg_pointer(name), _api_reg_pointer(name_length), reserved,
               _api_reg_pointer(cls), _api_reg_pointer(cls_length), last_write != 0)


def _api_reg_enum_value(machine, uc, args):
    key, index, name, name_length, reserved, type_, data, data_size = args
    h = _api_hash(machine, 0x4E660000)
    r = _api_reg_result(h)
    if r == 0:
        _api_reg_bytes(machine, h, name, name_length)
        _api_reg_write32(machine, type_, (h >> 8) % 12)
        _api_reg_bytes(machine, h >> 5, data, data_size)
    return r, ("RegEnumValueA", key, index, _api_reg_pointer(name), _api_reg_pointer(name_length), reserved,
               _api_reg_pointer(type_), _api_reg_pointer(data), _api_reg_pointer(data_size))


def _api_reg_query_value(machine, uc, args):
    key, name, reserved, type_, data, data_size = args
    h = _api_hash(machine, 0x4E670000)
    size_in = struct.unpack("<I", machine.guest_read(data_size, 4))[0] if data_size else None
    r = _api_reg_result(h)
    if r == 0:
        _api_reg_write32(machine, type_, (h >> 8) % 12)
        if data == 0 and data_size:
            # The size query (QueryString): at least 1, as for a REG_SZ with
            # its terminator (a zero-size block would share the bump
            # allocator's next address).
            _api_reg_write32(machine, data_size, 1 + (h >> 24) % 12)
        else:
            _api_reg_bytes(machine, h >> 5, data, data_size)
    return r, ("RegQueryValueExA", key, _api_text(machine, name), reserved, _api_reg_pointer(type_),
               _api_reg_pointer(data), _api_reg_pointer(data_size), size_in)


def _api_reg_set_value(machine, uc, args):
    key, name, reserved, type_, data, size = args
    h = _api_hash(machine, 0x4E680000)
    first = struct.unpack("<I", machine.guest_read(data, 4))[0] if data and size >= 4 else None
    return _api_reg_result(h), ("RegSetValueExA", key, _api_text(machine, name), reserved, type_,
                                _api_reg_pointer(data), first, size)
def _api_interlocked_exchange(machine, uc, args):
    """InterlockedExchange(target, value) (wip/logic-r4): stores value at
    target, returns the old value (the target lies in the compared memory)."""
    target, value = args
    old = struct.unpack("<I", bytes(machine.guest_read(target, 4)))[0]
    machine.guest_write(target, struct.pack("<I", value))
    return old, ("InterlockedExchange", target, value)


def _api_interlocked_step(name, step):
    def handler(machine, uc, args):
        """InterlockedIncrement / InterlockedDecrement(target) (wip/text-r6:
        the CRT's locale counters in wcstombs): adds `step`, returns the new
        value (the target lies in S3.EXE's data, the same for both)."""
        value = (struct.unpack("<I", bytes(machine.guest_read(args[0], 4)))[0] + step) & 0xFFFFFFFF
        machine.guest_write(args[0], struct.pack("<I", value))
        return value, (name, args[0])
    return handler


# name -> (stack argument dwords, handler(emulator, uc, args) -> (EAX, record)). The
# record holds what the call saw (rectangle contents, not pointers, which
# differ between the original's and our stack frames).

# -- console-r10: CTimer, CMessageQueue::ProcessMessage, CCDAudio's callback
# window, DetachModule, the main window's cursor calls (salts 0x5E00014x).
def _api_mm_result(name, salt):
    """A multimedia call returning an MMRESULT: 0 (TIMERR_NOERROR), or 97
    (TIMERR_NOCANDO) about one call in four; records its arguments."""
    def handler(machine, uc, args):
        h = _api_hash(machine, salt)
        return (97 if _api_fails(h) else 0), (name, *args)
    return handler


def _api_get_message(machine, uc, args):
    """GetMessageA(msg, window, first, last): writes a MSG (hwnd null about
    half the time, the rest from the hash) and returns -1 (one call in
    eight), 0 (WM_QUIT, one in eight) or a positive value; the buffer is a
    stack local (recorded by presence)."""
    h = _api_hash(machine, 0x5E000141)
    hwnd = 0 if h & 0x100 else (_mix(h ^ 1) & 0xFFFFFFFF) | 1
    message = struct.pack("<7I", hwnd, *(_mix(h + i) & 0xFFFFFFFF for i in range(2, 8)))
    machine.guest_write(args[0], message)
    kind = (h >> 4) & 7
    eax = 0xFFFFFFFF if kind == 0 else (0 if kind == 1 else ((h >> 12) & 0xFFFF) + 1)
    return eax, ("GetMessageA", args[0] != 0, *args[1:])


def _api_message_call(name, salt):
    """TranslateMessage / DispatchMessageA(msg): records the MSG's 28 bytes
    (a stack local), returns a value."""
    def handler(machine, uc, args):
        h = _api_hash(machine, salt)
        return _api_value(h), (name, bytes(machine.guest_read(args[0], 28)))
    return handler


def _api_register_class_ex(machine, uc, args):
    """RegisterClassExA(wc): records the WNDCLASSEXA's 48 bytes with the
    class name by contents (the structure is a stack local); returns an atom
    or 0."""
    h = _api_hash(machine, 0x5E000144)
    wc = bytes(machine.guest_read(args[0], 48))
    name = struct.unpack_from("<I", wc, 40)[0]
    record = ("RegisterClassExA", wc[:40], _api_text(machine, name), wc[44:])
    return (0 if _api_fails(h) else (h >> 8) & 0xFFFF | 1), record


def _api_get_module_file_name(machine, uc, args):
    """GetModuleFileNameA(module, buffer, size): fails (0) about one call in
    four; otherwise writes min(size, length + 1) bytes of a path (a drive
    letter path, a UNC path or one of _MODULE_PATHS, with and without
    extension and folders, by the hash), without a terminator when it is
    cut, and returns the count. One probe for console-r10's DetachModule
    (4-byte buffer) and libs-r10's crash report (merged in session 59)."""
    h = _api_hash(machine, 0x5E000145)
    module, buffer, size = args
    record = ("GetModuleFileNameA", _api_reg_pointer(module) if module else 0, size)
    if _api_fails(h):
        return 0, record
    paths = (rb"\srv\s3\S3.EXE", bytes([0x41 + (h >> 12) % 26]) + rb":\Games\S3.EXE") + _MODULE_PATHS
    path = paths[(h >> 8) % len(paths)]
    data = path + bytes(1)
    count = min(size, len(data))
    machine.guest_write(buffer, data[:count])
    return (count if count < len(data) else len(path)), record



def _api_get_message_pos(machine, uc, args):
    """GetMessagePos(): a position (two 16-bit screen coordinates) fixed by
    the hash."""
    h = _api_hash(machine, 0x5E00014B)
    return (h >> 8) & 0xFFFFFFFF, ("GetMessagePos",)


def _api_show_cursor(machine, uc, args):
    """ShowCursor(show): records the flag, returns a display count."""
    h = _api_hash(machine, 0x5E00014C)
    return ((h >> 8) % 5 - 2) & 0xFFFFFFFF, ("ShowCursor", args[0])


def _api_client_to_screen(machine, uc, args):
    """ClientToScreen(window, point): records the window and the POINT (a
    stack local, by contents); fails (0) about one call in four, otherwise
    adds an offset fixed by the hash to both coordinates."""
    h = _api_hash(machine, 0x5E00014D)
    x, y = struct.unpack("<ii", bytes(machine.guest_read(args[1], 8)))
    record = ("ClientToScreen", args[0], x, y)
    if _api_fails(h):
        return 0, record
    dx, dy = (h >> 8) % 2000 - 300, (h >> 24) % 1500 - 200
    machine.guest_write(args[1], struct.pack("<ii", (x + dx + 2**31) % 2**32 - 2**31,
                                             (y + dy + 2**31) % 2**32 - 2**31))
    return 1, record



def _api_get_cursor_pos(machine, uc, args):
    """GetCursorPos(point): writes a position fixed by the hash; fails (0)
    about one call in four (the POINT is a stack local)."""
    h = _api_hash(machine, 0x5E00014F)
    machine.guest_write(args[0], struct.pack("<II", (h >> 8) & 0xFFFFFFFF, (h >> 40) & 0xFFFFFF))
    return (0 if _api_fails(h) else 1), ("GetCursorPos",)


def _api_multi_byte_to_wide_char(machine, uc, args):
    """MultiByteToWideChar(codepage, flags, text, count, wide, size) (the
    CRT's mbtowc / mblen in a multibyte code page): records the code page,
    the flags, the count bytes of text (count -1: up to its terminator) and
    the size; fails (0) about one call in four, otherwise writes one wide
    character fixed by the hash when there is room and returns 1."""
    h = _api_hash(machine, 0x5E00015B)
    codepage, flags, text, count, wide, size = args
    data = _api_text(machine, text) if count == 0xFFFFFFFF else bytes(machine.guest_read(text, count & 0xFF))
    record = ("MultiByteToWideChar", codepage, flags, data, count, wide != 0, size)
    if _api_fails(h):
        return 0, record
    if wide != 0 and size != 0:
        machine.guest_write(wide, struct.pack("<H", (h >> 8) & 0xFFFF))
    return 1, record


def _api_clip_cursor(machine, uc, args):
    """ClipCursor(rect): records the RECT by contents (null: None); fails
    (0) about one call in four."""
    h = _api_hash(machine, 0x5E00015A)
    rect = None if args[0] == 0 else bytes(machine.guest_read(args[0], 16))
    return (0 if _api_fails(h) else 1), ("ClipCursor", rect)


API_HANDLERS = {
    "IntersectRect": (3, _api_intersect_rect),
    "IsRectEmpty": (1, _api_is_rect_empty),
    "PtInRect": (3, _api_pt_in_rect),
    "timeGetTime": (0, _api_time_get_time),
    "Sleep": (1, _api_sleep),
    "CloseHandle": (1, _api_close_handle),
    "OutputDebugStringA": (1, _api_output_debug_string),
    # framework-r12: the unhandled-exception handlers' error box (text and
    # caption recorded by contents).
    "MessageBoxA": (4, _api_success("MessageBoxA", 0x5E220001, texts=(1, 2))),
    "GetDriveTypeA": (1, _api_get_drive_type),
    "UuidToStringA": (2, _api_uuid_to_string),
    "RpcStringFreeA": (1, _api_rpc_string_free),
    "CoCreateGuid": (1, _api_co_create_guid),
    "CreateFileA": (7, _api_create_file),
    "GetLastError": (0, _api_get_last_error),
    "ReadFile": (5, _api_file_transfer("ReadFile", 0x4E000000)),
    "WriteFile": (5, _api_file_transfer("WriteFile", 0x3F000000)),
    "SetFilePointer": (4, _api_set_file_pointer),
    "GetFileSize": (2, _api_get_file_size),
    "CreateFileMappingA": (6, _api_create_file_mapping),
    "MapViewOfFile": (5, _api_map_view),
    "UnmapViewOfFile": (1, _api_unmap_view),
    "GetSystemInfo": (1, _api_get_system_info),
    "VirtualQuery": (3, _api_virtual_query),
    "VirtualProtect": (4, _api_virtual_protect),
    "GetCurrentDirectoryA": (2, _api_get_current_directory),
    "SetCurrentDirectoryA": (1, _api_set_current_directory),
    "FindFirstFileA": (2, _api_find_first_file),
    "FindClose": (1, _api_find_close),
    "LoadLibraryA": (1, _api_load_library),
    "GetProcAddress": (2, _api_get_proc_address),
    "FormatMessageA": (7, _api_format_message),
    "LocalFree": (1, _api_local_free),
    "mciGetErrorStringA": (3, _api_mci_get_error_string),
    "SetEvent": (1, _api_success("SetEvent", 0x5E000001)),
    "ResetEvent": (1, _api_success("ResetEvent", 0x5E000002)),
    "PulseEvent": (1, _api_success("PulseEvent", 0x5E000003)),
    "ReleaseSemaphore": (3, _api_success("ReleaseSemaphore", 0x5E000004)),
    "CreateEventA": (4, _api_success("CreateEventA", 0x5E000005, texts=(3,))),
    "CreateSemaphoreA": (4, _api_success("CreateSemaphoreA", 0x5E000006, texts=(3,))),
    "CreateMutexA": (3, _api_success("CreateMutexA", 0x5E000007, texts=(2,))),
    "SetThreadPriority": (2, _api_success("SetThreadPriority", 0x5E000008)),
    "PostThreadMessageA": (4, _api_success("PostThreadMessageA", 0x5E000009)),
    "DestroyWindow": (1, _api_success("DestroyWindow", 0x5E00000A)),
    "PostMessageA": (4, _api_success("PostMessageA", 0x5E00000B)),
    "InterlockedExchange": (2, _api_interlocked_exchange),
    "InterlockedIncrement": (1, _api_interlocked_step("InterlockedIncrement", 1)),
    "InterlockedDecrement": (1, _api_interlocked_step("InterlockedDecrement", -1)),
    "SendMessageA": (4, _api_success("SendMessageA", 0x5E00000D)),
    "DeleteCriticalSection": (1, _api_critical_section("DeleteCriticalSection")),
    "WaitForSingleObject": (2, _api_wait_for_single_object),
    "mciSendCommandA": (4, _api_mci_send_command),
    "SelectObject": (2, _api_select_object),
    "GetTextExtentPoint32A": (4, _api_get_text_extent_point),
    "SetBkMode": (2, _api_set_bk_mode),
    "SetTextColor": (2, _api_set_colour("SetTextColor", 0x7C000000)),
    "SetBkColor": (2, _api_set_colour("SetBkColor", 0xBC000000)),
    "TextOutA": (5, _api_text_out),
    "CreateCompatibleDC": (1, _api_success("CreateCompatibleDC", 0x5E00000E)),
    "DeleteDC": (1, _api_success("DeleteDC", 0x5E00000F)),
    "GdiFlush": (0, _api_success("GdiFlush", 0x5E000010)),
    "DrawTextA": (5, _api_draw_text),
    "GetStockObject": (1, _api_success("GetStockObject", 0x5E000011)),
    "CreateFontIndirectA": (1, _api_create_font),
    "GetDC": (1, _api_success("GetDC", 0x5E000012)),
    "ReleaseDC": (2, _api_success("ReleaseDC", 0x5E000013)),
    "DeleteObject": (1, _api_success("DeleteObject", 0x5E000014)),  # wip/drawer-r9: CTextSurface's bitmap and fonts
    # wip/drawer-r9: CGameMainWindow's handlers. Begin/EndPaint get a stack
    # PAINTSTRUCT: recorded by the window only.
    "DefWindowProcA": (4, _api_success("DefWindowProcA", 0x5E000015)),
    "BeginPaint": (2, _api_paint("BeginPaint", 0x5E000016)),
    "EndPaint": (2, _api_paint("EndPaint", 0x5E000017)),
    "CreateDIBSection": (6, _api_create_dib_section),
    "EnterCriticalSection": (1, _api_critical_section("EnterCriticalSection")),
    "InitializeCriticalSection": (1, _api_critical_section("InitializeCriticalSection")),
    "ShowWindow": (2, _api_success("ShowWindow", 0x5E00000C)),
    "ResumeThread": (1, _api_success("ResumeThread", 0x5E00000D)),
    "PeekMessageA": (5, _api_peek_message),
    "CoUninitialize": (0, _api_co_uninitialize),
    "LeaveCriticalSection": (1, _api_critical_section("LeaveCriticalSection")),
    "RegOpenKeyExA": (5, _api_reg_open),
    "RegCreateKeyExA": (9, _api_reg_create),
    "RegCloseKey": (1, _api_reg_close),
    "RegDeleteKeyA": (2, _api_reg_delete),
    "RegQueryInfoKeyA": (12, _api_reg_query_info),
    "RegEnumKeyExA": (8, _api_reg_enum_key),
    "RegEnumValueA": (8, _api_reg_enum_value),
    "RegQueryValueExA": (6, _api_reg_query_value),
    "RegSetValueExA": (6, _api_reg_set_value),
    "DeleteFileA": (1, _api_delete_file),
    "MoveFileA": (2, _api_move_file),
    # wip/drawer-r10
    "GetModuleHandleA": (1, _api_get_module_handle),
    "CoInitialize": (1, _api_co_initialize),
    "QueryPerformanceFrequency": (1, _api_query_performance_frequency),
    "QueryPerformanceCounter": (1, _api_query_performance_counter),
    "GetTickCount": (0, _api_get_tick_count),
    # console-r10
    "timeBeginPeriod": (1, _api_mm_result("timeBeginPeriod", 0x5E000146)),
    "timeEndPeriod": (1, _api_mm_result("timeEndPeriod", 0x5E000147)),
    "timeKillEvent": (1, _api_mm_result("timeKillEvent", 0x5E000148)),
    "timeSetEvent": (5, _api_success("timeSetEvent", 0x5E000149)),
    "GetMessageA": (4, _api_get_message),
    "TranslateMessage": (1, _api_message_call("TranslateMessage", 0x5E000142)),
    "DispatchMessageA": (1, _api_message_call("DispatchMessageA", 0x5E000143)),
    "RegisterClassExA": (1, _api_register_class_ex),
    "CreateWindowExA": (12, _api_success("CreateWindowExA", 0x5E00014A, texts=(1, 2))),
    "GetModuleFileNameA": (3, _api_get_module_file_name),
    "GetMessagePos": (0, _api_get_message_pos),
    "ShowCursor": (1, _api_show_cursor),
    "SetCursor": (1, _api_success("SetCursor", 0x5E00014E)),
    "ClientToScreen": (2, _api_client_to_screen),
    "GetCursorPos": (1, _api_get_cursor_pos),
    "ClipCursor": (1, _api_clip_cursor),
    "MultiByteToWideChar": (6, _api_multi_byte_to_wide_char),
    # wip/dialog-r10: the dialog controls' GDI text calls.
    "CreateRectRgn": (4, _api_success("CreateRectRgn", 0x5E000123)),
    "SelectClipRgn": (2, _api_success("SelectClipRgn", 0x5E000124)),
    "GetTextMetricsA": (2, _api_get_text_metrics),
    "GetTextExtentExPointA": (7, _api_get_text_extent_ex_point),
    "MoveToEx": (4, _api_success("MoveToEx", 0x5E000125)),
    "LineTo": (3, _api_success("LineTo", 0x5E000126)),
    "CreatePen": (3, _api_success("CreatePen", 0x5E000127)),
    "GetDeviceCaps": (2, _api_get_device_caps),
}


# -- the crash report (Dawson's ExceptionHandler.cpp, libs-r10) --------------
# wvsprintfA / wsprintfA format like USER32 (no floating point; at most 1024
# characters), lstrlenA / lstrcpyA work on the guest's text; the recorded
# values are texts and numbers, never the callers' stack addresses.

_WSPRINTF_LIMIT = 1024


def _api_guest_text(machine, address, limit=_WSPRINTF_LIMIT):
    """The C text at a guest address (at most `limit` bytes)."""
    out = bytearray()
    while len(out) < limit:
        chunk = machine.guest_read(address + len(out), 64)
        end = chunk.find(b"\0")
        if end >= 0:
            out += chunk[:end]
            break
        out += chunk
    return bytes(out[:limit])


def _wsprintf(machine, fmt: bytes, next_arg) -> bytes:
    """USER32's wsprintf formatting: %[-][#][0][width][.precision][l|h]
    c, C, d, i, u, x, X, s, S, %%."""
    out = bytearray()
    i = 0
    while i < len(fmt):
        c = fmt[i]
        if c != 0x25:  # '%'
            out.append(c)
            i += 1
            continue
        i += 1
        left = alt = zero = False
        while i < len(fmt) and fmt[i] in b"-#0":
            left |= fmt[i] == 0x2D
            alt |= fmt[i] == 0x23
            zero |= fmt[i] == 0x30
            i += 1
        width = 0
        while i < len(fmt) and 0x30 <= fmt[i] <= 0x39:
            width = width * 10 + fmt[i] - 0x30
            i += 1
        precision = None
        if i < len(fmt) and fmt[i] == 0x2E:
            i += 1
            precision = 0
            while i < len(fmt) and 0x30 <= fmt[i] <= 0x39:
                precision = precision * 10 + fmt[i] - 0x30
                i += 1
        short = False
        while i < len(fmt) and fmt[i] in b"lhI":
            short |= fmt[i] == 0x68
            i += 1
        if i >= len(fmt):
            break
        kind = chr(fmt[i])
        i += 1
        if kind in "sS":
            pointer = next_arg()
            text = b"(null)" if pointer == 0 else _api_guest_text(machine, pointer)
            if precision is not None:
                text = text[:precision]
        elif kind in "cC":
            text = bytes([next_arg() & 0xFF])
        elif kind in "diuxX":
            value = next_arg() & (0xFFFF if short else 0xFFFFFFFF)
            negative = False
            if kind in "di":
                bits = 16 if short else 32
                if value >> (bits - 1):
                    value -= 1 << bits
                negative = value < 0
                value = abs(value)
            digits = ("%x" % value if kind == "x" else "%X" % value if kind == "X" else "%d" % value).encode()
            if precision is not None:
                digits = digits.rjust(precision, b"0")
            prefix = b"-" if negative else (b"0x" if alt and kind == "x" and value else
                                             b"0X" if alt and kind == "X" and value else b"")
            if zero and not left and precision is None:
                digits = digits.rjust(width - len(prefix), b"0")
            text = prefix + digits
        else:
            text = kind.encode()  # %% and unknown types: the character itself
        if len(text) < width:
            text = text.ljust(width) if left else text.rjust(width)
        out += text
    return bytes(out[:_WSPRINTF_LIMIT - 1])


def _api_varargs(machine, address):
    position = [address]

    def next_arg():
        value = struct.unpack("<I", machine.guest_read(position[0], 4))[0]
        position[0] += 4
        return value
    return next_arg


def _api_wvsprintf(machine, uc, args):
    """wvsprintfA(buffer, format, va_list)."""
    buffer, fmt, va = args
    fmt_text = _api_guest_text(machine, fmt)
    text = _wsprintf(machine, fmt_text, _api_varargs(machine, va))
    machine.guest_write(buffer, text + b"\0")
    return len(text), ("wvsprintfA", fmt_text, text)


# cdecl API functions (the caller pops): name -> stack argument dwords read.
API_CDECL = {"wsprintfA": 12}


def _api_wsprintf(machine, uc, args):
    """wsprintfA(buffer, format, ...) (cdecl)."""
    buffer, fmt = args[0], args[1]
    fmt_text = _api_guest_text(machine, fmt)
    rest = iter(args[2:])
    text = _wsprintf(machine, fmt_text, lambda: next(rest))
    machine.guest_write(buffer, text + b"\0")
    return len(text), ("wsprintfA", fmt_text, text)


def _api_lstrlen(machine, uc, args):
    text = _api_guest_text(machine, args[0], 4096) if args[0] else b""
    return len(text), ("lstrlenA", text)


def _api_lstrcpy(machine, uc, args):
    text = _api_guest_text(machine, args[1], 4096)
    machine.guest_write(args[0], text + b"\0")
    return args[0], ("lstrcpyA", text)


def _api_write_file(machine, uc, args):
    """WriteFile(file, buffer, size, done, overlapped) (libs-r10: records the
    bytes written, at most 4 KB, and the pointers only by where they lie, so
    a stack buffer compares by contents); fails or not; `done` (when given)
    gets a random count."""
    h = _api_hash(machine, 0x3F000000)
    file, buffer, size, done, overlapped = args
    data = machine.guest_read(buffer, min(size, 4096)) if buffer and size < 0x80000000 else None
    if done != 0:
        machine.guest_write(done, struct.pack("<I", (h >> 16) & 0xFFFFFFFF))
    record = ("WriteFile", file, _api_reg_pointer(buffer), data, size, _api_reg_pointer(done), overlapped)
    return (0 if _api_fails(h) else _api_value(h) | 1), record


_MODULE_PATHS = (b"C:\\S3\\S3.EXE", b"C:\\Games\\S3\\bin\\s3_multi.exe", b"noext", b"D:\\a.b\\c")


def _api_get_file_time(machine, uc, args):
    file, creation, access, write = args
    h = _api_hash(machine, 0x5E000151)
    record = ("GetFileTime", file, creation != 0, access != 0, write != 0)
    if _api_fails(h):
        return 0, record
    if write:
        machine.guest_write(write, struct.pack("<Q", _mix(h)))
    return 1, record


def _api_file_time_to_local(machine, uc, args):
    """FileTimeToLocalFileTime(time, local): local = time + an hour (or the
    call fails, about one in eight); the input recorded by value."""
    value = struct.unpack("<Q", machine.guest_read(args[0], 8))[0]
    h = _api_hash(machine, 0x5E000152)
    if h & 7 == 0:
        return 0, ("FileTimeToLocalFileTime", value)
    machine.guest_write(args[1], struct.pack("<Q", (value + 36000000000) & 0xFFFFFFFFFFFFFFFF))
    return 1, ("FileTimeToLocalFileTime", value)


def _api_file_time_to_dos(machine, uc, args):
    """FileTimeToDosDateTime(time, date*, time*): two random WORDs (only the
    words are written), or fails about one call in eight."""
    value = struct.unpack("<Q", machine.guest_read(args[0], 8))[0]
    h = _api_hash(machine, 0x5E000153)
    if h & 7 == 0:
        return 0, ("FileTimeToDosDateTime", value)
    machine.guest_write(args[1], struct.pack("<H", (h >> 8) & 0xFFFF))
    machine.guest_write(args[2], struct.pack("<H", (h >> 24) & 0xFFFF))
    return 1, ("FileTimeToDosDateTime", value)


def _api_get_version_ex(machine, uc, args):
    """GetVersionExA(OSVERSIONINFOA*) (s5, the CD check): the platform id
    0..3 (2: NT) after the size; records the size field."""
    h = _api_hash(machine, 0x5E000156)
    size = struct.unpack("<I", machine.guest_read(args[0], 4))[0]
    machine.guest_write(args[0] + 4, struct.pack("<IIII", 4 + (h >> 8) % 3, (h >> 12) % 100, (h >> 16) & 0xFFFF, h & 3))
    return 1, ("GetVersionExA", size)


def _api_get_temp_path(machine, uc, args):
    """GetTempPathA(size, buffer) (s5): the buffer's old contents recorded,
    then a path written (or 0 returned, about one call in four)."""
    h = _api_hash(machine, 0x5E000157)
    old = bytes(machine.guest_read(args[1], min(args[0], 0x104)))
    if _api_fails(h):
        return 0, ("GetTempPathA", args[0], old)
    text = b"C:/TEMP%u/" % ((h >> 8) % 1000)
    machine.guest_write(args[1], text + bytes(1))
    return len(text), ("GetTempPathA", args[0], old)


def _api_get_temp_file_name(machine, uc, args):
    """GetTempFileNameA(folder, prefix, unique, name) (s5): the texts and the
    name buffer's old contents recorded; a name written (or 0, about one
    call in four)."""
    h = _api_hash(machine, 0x5E000158)
    record = ("GetTempFileNameA", _api_text(machine, args[0], 0x104), _api_text(machine, args[1]), args[2],
              bytes(machine.guest_read(args[3], 0x104)))
    if _api_fails(h):
        return 0, record
    machine.guest_write(args[3], b"C:/TEMP/swp%X.tmp" % ((h >> 8) & 0xFFFF) + bytes(1))
    return 1 + (h >> 8) % 0xFFFF, record


def _api_get_system_time(machine, uc, args):
    """GetSystemTime(SYSTEMTIME*) (s5, WinMain's year check): a year around
    the refusal from 2038 on, or any; the other fields from the hash."""
    h = _api_hash(machine, 0x5E000155)
    years = (1998, 2026, 2037, 2038, 2039, 2100, 65535)
    year = years[(h >> 4) % len(years)] if h & 1 else (h >> 8) & 0xFFFF
    rest = [(h >> (16 + 2 * i)) & 0xFFFF for i in range(7)]
    machine.guest_write(args[0], struct.pack("<8H", year, *rest))
    return 0, ("GetSystemTime",)


def _api_get_system_time_as_file_time(machine, uc, args):
    h = _api_hash(machine, 0x5E000154)
    machine.guest_write(args[0], struct.pack("<Q", _mix(h)))
    return 0, ("GetSystemTimeAsFileTime",)


def _api_get_user_name(machine, uc, args):
    """GetUserNameA(buffer, size*): fails about one call in four, else a name
    of 0..11 letters with *size = its length + 1."""
    buffer, size = args
    h = _api_hash(machine, 0x5E000155)
    available = struct.unpack("<I", machine.guest_read(size, 4))[0]
    record = ("GetUserNameA", available)
    if _api_fails(h):
        return 0, record
    name = bytes(0x61 + (_mix(h + k) % 26) for k in range((h >> 8) % 12))
    machine.guest_write(buffer, name + b"\0")
    machine.guest_write(size, struct.pack("<I", len(name) + 1))
    return 1, record


def _api_global_memory_status(machine, uc, args):
    """GlobalMemoryStatus(status): records dwLength, fills the other 28 bytes."""
    h = _api_hash(machine, 0x5E000156)
    length = struct.unpack("<I", machine.guest_read(args[0], 4))[0]
    machine.guest_write(args[0] + 4, bytes(_mix(h + k) & 0xFF for k in range(28)))
    return 0, ("GlobalMemoryStatus", length)


API_HANDLERS.update({
    "wvsprintfA": (3, _api_wvsprintf),
    "wsprintfA": (12, _api_wsprintf),
    "lstrlenA": (1, _api_lstrlen),
    "lstrcpyA": (2, _api_lstrcpy),
    "WriteFile": (5, _api_write_file),
    "GetModuleFileNameA": (3, _api_get_module_file_name),
    "GetFileTime": (4, _api_get_file_time),
    "FileTimeToLocalFileTime": (2, _api_file_time_to_local),
    "FileTimeToDosDateTime": (3, _api_file_time_to_dos),
    "GetSystemTimeAsFileTime": (1, _api_get_system_time_as_file_time),
    "GetSystemTime": (1, _api_get_system_time),
    "GetVersionExA": (1, _api_get_version_ex),
    "GetTempPathA": (2, _api_get_temp_path),
    "GetTempFileNameA": (4, _api_get_temp_file_name),
    "FreeLibrary": (1, _api_success("FreeLibrary", 0x5E000159)),
    "GetUserNameA": (2, _api_get_user_name),
    "GlobalMemoryStatus": (1, _api_global_memory_status),
})

# console-r11: CSiedlerMainWindow::OnDisplayChange (salts 0x5E11xxxx).
API_HANDLERS.update({
    "LoadCursorA": (2, _api_success("LoadCursorA", 0x5E110001)),
})

# libs-r11: the credits text's fonts (ui/credits_fonts.cpp).
def _api_get_current_object(machine, uc, args):
    """GetCurrentObject(dc, type): a handle, null about one call in eight."""
    h = _api_hash(machine, 0x5E150001)
    return (0 if (h >> 40) & 7 == 0 else _api_value(h) | 1), ("GetCurrentObject", *args)


def _api_create_font_a(machine, uc, args):
    """CreateFontA(height, ... 13 values ..., face): records the values and
    the face by contents; a font handle, null about one call in four."""
    h = _api_hash(machine, 0x5E150002)
    return (0 if _api_fails(h) else _api_value(h) | 1), ("CreateFontA", *args[:13], _api_text(machine, args[13]))


API_HANDLERS.update({
    "GetCurrentObject": (2, _api_get_current_object),
    "CreateFontA": (14, _api_create_font_a),
})
# --- framework-r11: the Win32 window classes (win32_windows.cpp).
def _api_register_class(machine, uc, args):
    """RegisterClassA(wc): records the WNDCLASSA's 40 bytes with the class
    name by contents (the structure is a stack local); returns an atom or 0
    (about one call in four)."""
    h = _api_hash(machine, 0x5E120001)
    wc = bytes(machine.guest_read(args[0], 40))
    name = struct.unpack_from("<I", wc, 36)[0]
    return (0 if _api_fails(h) else (h >> 8) & 0xFFFF | 1), ("RegisterClassA", wc[:36], _api_text(machine, name))


def _api_get_system_metrics(machine, uc, args):
    """GetSystemMetrics(index): a value fixed by the hash (a screen size,
    0, or any value)."""
    h = _api_hash(machine, 0x5E120002)
    value = [640, 800, 1024, 0, (h >> 8) & 0xFFFFFFFF][(h >> 4) % 5]
    return value, ("GetSystemMetrics", args[0])


def _api_post_quit_message(machine, uc, args):
    """PostQuitMessage(code): records the code (returns nothing: EAX is a
    hash value)."""
    return _api_hash(machine, 0x5E120003) & 0xFFFFFFFF, ("PostQuitMessage", args[0])


def _api_get_window_long(machine, uc, args):
    """GetWindowLongA(window, index): 0 (no object attached yet) or the
    world base (the window object specs put at world offset 0), about half
    each."""
    h = _api_hash(machine, 0x5E120004)
    return (0 if h & 0x10 else WORLD_BASE), ("GetWindowLongA", args[0], args[1])


def _api_msg_wait_for_multiple_objects(machine, uc, args):
    """MsgWaitForMultipleObjects(count, handles, all, timeout, mask)
    (wip/console-r13, the waitable bag's waits): a message (count),
    WAIT_TIMEOUT, an index, WAIT_FAILED or beyond the handles; after twelve
    probe calls always an index (or WAIT_TIMEOUT without handles), so that
    a waiting loop ends. Records the handles by content."""
    count = args[0]
    handles = (bytes(uc.mem_read(args[1], 4 * count)) if 0 < count <= 64 else b"")
    h = _api_hash(machine, 0x5E130001)
    if len(machine.probe_calls) > 12:
        value = (h >> 8) % count if count else 0x102
    else:
        roll = (h >> 4) % 20
        if roll < 7:
            value = count
        elif roll < 8:
            value = 0x102
        elif roll < 14:
            value = (h >> 12) % count if count else count + 1
        elif roll < 17:
            value = 0xFFFFFFFF
        else:
            value = count + 1 + (h >> 12) % 0x90
    return value, ("MsgWaitForMultipleObjects", count, handles, args[2], args[3], args[4])


def _api_wait_for_multiple_objects(machine, uc, args):
    """WaitForMultipleObjects(count, handles, all, timeout) (s5,
    CWin32WaitableBag::WaitFor): the answers of MsgWaitForMultipleObjects
    (count there is an index past the handles)."""
    value, record = _api_msg_wait_for_multiple_objects(machine, uc, list(args) + [0])
    return value, ("WaitForMultipleObjects",) + record[1:5]


API_HANDLERS.update({
    "MsgWaitForMultipleObjects": (5, _api_msg_wait_for_multiple_objects),
    "WaitForMultipleObjects": (4, _api_wait_for_multiple_objects),
    "RegisterClassA": (1, _api_register_class),
    "LoadIconA": (2, _api_success("LoadIconA", 0x5E120005)),
    # LoadCursorA: the console-r11 probe above (salt 0x5E110001) serves both.
    "GetSystemMetrics": (1, _api_get_system_metrics),
    "PostQuitMessage": (1, _api_post_quit_message),
    "GetWindowLongA": (2, _api_get_window_long),
    "SetWindowLongA": (3, _api_success("SetWindowLongA", 0x5E120007)),
    # (CApplication's constructor: the current thread's pseudo handle and id)
    "GetCurrentThread": (0, lambda machine, uc, args: (0xFFFFFFFE, ("GetCurrentThread",))),
    "GetCurrentThreadId": (0, lambda machine, uc, args: (_api_hash(machine, 0x5E120008) & 0xFFFF, ("GetCurrentThreadId",))),
})

# --- libs-r12: __RTtypeid's check of the type descriptor (msvc6/crt_rtti.cpp).
API_HANDLERS.update({
    # IsBadReadPtr(pointer, size): 1 ("not readable") about one call in four, else 0.
    "IsBadReadPtr": (2, lambda machine, uc, args: (1 if _api_fails(_api_hash(machine, 0x5E240001)) else 0,
                                                   ("IsBadReadPtr", *args))),
})


def _api_raise_exception(machine, uc, args):
    """RaiseException(code, flags, count, arguments): recorded with the
    arguments' contents (count dwords; they lie in the raiser's frame), then
    returns as if a handler continued (libs-r13: _CxxThrowException run as
    code, Spec.not_intercepted)."""
    code, flags, count, pointer = args
    words = struct.unpack(f"<{min(count, 15)}I", machine.guest_read(pointer, 4 * min(count, 15))) if pointer else ()
    return 0, ("RaiseException", code, flags, count, *words)


API_HANDLERS["RaiseException"] = (4, _api_raise_exception)


# --- t3: the menu video (Menus::priv::CDrawer::PlayVideo 0x4988d0).
def _api_mci_send_string(machine, uc, args):
    """mciSendStringA(command, answer, size, callback): records the command
    by contents, whether there is an answer buffer (a stack local), its size
    and the callback window; returns 0 (mostly), an MCI error in the low
    word, or a value with only the high word set. With an answer buffer and
    a result 0 writes an answer cut to size - 1: mostly a decimal number (a
    window handle for "status ... window handle"), sometimes a short text."""
    h = _api_hash(machine, 0x5E250001)
    command, answer, size, callback = args
    record = ("mciSendStringA", _api_text(machine, command, 256), answer != 0, size, callback)
    result = (0, 0, 0, 0, 0x106, 0x101, 0x30000, (h >> 8) & 0xFFFFFFFF)[(h >> 4) & 7]
    if answer != 0 and size != 0 and result == 0:
        text = (b"%d" % ((h >> 12) % 100000), b"%d" % ((h >> 12) & 0xFFFFFFFF), b"x7", b"")[(h >> 40) & 3]
        data = text[:size - 1] + b"\0"
        machine.guest_write(answer, data)
    return result, record


def _api_get_client_rect(machine, uc, args):
    """GetClientRect(window, rect): fails (0) about one call in four,
    otherwise writes (0, 0, width, height) fixed by the hash (the RECT is a
    stack local, not recorded)."""
    h = _api_hash(machine, 0x5E250002)
    record = ("GetClientRect", args[0])
    if _api_fails(h):
        return 0, record
    machine.guest_write(args[1], struct.pack("<iiii", 0, 0, (h >> 8) % 2000, (h >> 20) % 1500))
    return 1, record


API_HANDLERS.update({
    "mciSendStringA": (4, _api_mci_send_string),
    "GetClientRect": (2, _api_get_client_rect),
    "MoveWindow": (6, _api_success("MoveWindow", 0x5E250003)),
})

CALLEE_SAVED = {"ebx": UC_X86_REG_EBX, "esi": UC_X86_REG_ESI, "edi": UC_X86_REG_EDI,
                "ebp": UC_X86_REG_EBP}


def _mix(value: int) -> int:
    """SplitMix64 finalizer: a fast deterministic hash."""
    value = (value + 0x9E3779B97F4A7C15) & 0xFFFFFFFFFFFFFFFF
    value = ((value ^ (value >> 30)) * 0xBF58476D1CE4E5B9) & 0xFFFFFFFFFFFFFFFF
    value = ((value ^ (value >> 27)) * 0x94D049BB133111EB) & 0xFFFFFFFFFFFFFFFF
    return value ^ (value >> 31)


def _page_up(value: int) -> int:
    return (value + 0xFFF) & ~0xFFF


def new_uc() -> Uc:
    """A 32-bit x86 Unicorn whose mapped regions get disjoint RAM offsets.

    Unicorn 2.1.4 gives every mem_map region an offset in QEMU's ram_addr
    space (the dirty-memory bitmaps and the per-page lists of translated
    code are indexed by it). As long as no region was ever unmapped, it
    places a new region after `ram_list.last_block`, which is the last
    block of the size-sorted block list, not the one that ends highest
    (qemu/exec.c find_ram_offset_last). Map a region bigger than an
    earlier one and later regions overlap it: with S3.EXE (0x3ed000
    bytes) mapped before s3re.dll (0x629000), the world and the stack got
    the same ram_addr range as s3re.dll. A store to world+X then counts as
    a store to s3re.dll+X: if translated code came from there, QEMU's
    self-modifying-code handling throws it away and reports the store
    twice, and when it is the block being run, Unicorn calls no memory
    hooks any more (from then on stores aren't tracked or compared and
    reads don't fill in the lazy world). Whether it happens depends on
    where our code sits in the DLL, so unrelated code changes made it
    come and go (2026-11-25: GenerateRandomMap in the Release build, whose
    tile loop at s3re.dll+0x7dda0 stored to world+0x7dda2).

    Once a region has been unmapped (`ram_list.freed`), Unicorn uses
    QEMU's gap search for every later region, which is correct; hence the
    page mapped and unmapped here. `check_ram_offsets` tests the result
    (run.py --self-test)."""
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    uc.mem_map(SCRATCH_PAGE, 0x1000)
    uc.mem_unmap(SCRATCH_PAGE, 0x1000)
    return uc


def check_ram_offsets(uc: Uc, code: int, data: list[tuple[int, int]]) -> str | None:
    """Checks that no region in `data` ((start, size) pairs) shares RAM
    offsets with the code page at `code` (see new_uc): runs a loop at
    `code` that stores to every page of each region at the page offset of
    the loop's own bytes and expects each store to be reported exactly
    once (a store to memory that aliases the running code is reported
    twice). Overwrites the bytes at `code` and the stored-to bytes, so use
    it on a throwaway emulator. Returns the problem, or None."""
    body = (b"\x89\x07"                      # mov [edi], eax
            + b"\x81\xc7\x00\x10\x00\x00"    # add edi, 0x1000
            + b"\x39\xf7"                    # cmp edi, esi
            + b"\x72\xf4")                   # jb (the mov)
    uc.mem_write(code, body)
    uc.ctl_flush_tb()
    stores: list[int] = []
    handle = uc.hook_add(UC_HOOK_MEM_WRITE,
                         lambda uc_, access, address, size, value, user: stores.append(address))
    try:
        for start, size in data:
            stores.clear()
            uc.reg_write(UC_X86_REG_EDI, start + (code & 0xFFF))
            uc.reg_write(UC_X86_REG_ESI, start + size)
            uc.emu_start(code, code + len(body))
            pages = size // 0x1000
            if len(stores) != pages or len(set(stores)) != pages:
                repeated = sorted(a for a in set(stores) if stores.count(a) > 1)
                return (f"region {start:#x}+{size:#x}: {len(stores)} stores reported for {pages} "
                        f"pages (repeated: {', '.join(f'{a:#x}' for a in repeated[:4]) or 'none'}); "
                        f"it shares RAM offsets with the code at {code:#x}")
    finally:
        uc.hook_del(handle)
    return None


def map_pe(uc: Uc, path: str) -> tuple[int, int]:
    """Maps a PE image at its preferred base; returns (base, size). No
    relocation is needed: S3.EXE has none, and nothing else occupies
    s3re.dll's preferred base in our address space."""
    pe = pefile.PE(path, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    size = _page_up(pe.OPTIONAL_HEADER.SizeOfImage)
    uc.mem_map(base, size)
    uc.mem_write(base, pe.header[:pe.OPTIONAL_HEADER.SizeOfHeaders])
    for section in pe.sections:
        data = section.get_data()
        if section.Misc_VirtualSize:
            data = data[:section.Misc_VirtualSize]
        uc.mem_write(base + section.VirtualAddress, data)  # the rest stays zero (.bss)
    return base, size


def code_ranges(path: str) -> list[tuple[int, int]]:
    """(start, end) of the image's executable sections at its preferred base."""
    pe = pefile.PE(path, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    IMAGE_SCN_MEM_EXECUTE = 0x20000000
    return [(base + s.VirtualAddress, base + s.VirtualAddress + _page_up(s.Misc_VirtualSize or s.SizeOfRawData))
            for s in pe.sections if s.Characteristics & IMAGE_SCN_MEM_EXECUTE]


def read_function_starts() -> list[int]:
    starts = set()
    for name in ("ghidra_functions.tsv", "extra_functions.tsv"):
        for line in open(os.path.join(ROOT, "re", name), encoding="utf-8"):
            if line.startswith("0x") and "funclet" not in line:
                starts.add(int(line.split("\t")[0], 16))
    return sorted(starts)


def read_dll_symbols(map_path: str) -> dict[str, int]:
    """Decorated name -> address, from the linker map of s3re.dll."""
    symbols = {}
    pattern = re.compile(r"^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s", re.I)
    for line in open(map_path, encoding="utf-8", errors="replace"):
        match = pattern.match(line)
        if match:
            symbols[match.group(1)] = int(match.group(2), 16)
    return symbols


_SYMBOLS_BY_NAME: dict[int, tuple[dict[str, int], dict[str, list[tuple[str, int]]]]] = {}


def _symbols_named(symbols: dict[str, int], name: str) -> list[tuple[str, int]]:
    """The (symbol, address) pairs of `symbols` that start with `?name@`,
    from an index built once per symbol table (12,000 specs since
    stubs-r5: a linear scan per lookup took minutes)."""
    cached = _SYMBOLS_BY_NAME.get(id(symbols))
    if cached is None or cached[0] is not symbols:
        index: dict[str, list[tuple[str, int]]] = {}
        for symbol, address in symbols.items():
            if symbol.startswith("?"):
                at = symbol.find("@")
                if at > 1:
                    index.setdefault(symbol[1:at], []).append((symbol, address))
        cached = (symbols, index)
        _SYMBOLS_BY_NAME[id(symbols)] = cached
    return cached[1].get(name, [])


def find_our_function(symbols: dict[str, int], name: str) -> int:
    """Address of our replacement `name` in s3re.dll (see
    Emulator.our_function)."""
    named = _symbols_named(symbols, name)
    found = [address for symbol, address in named
             if "Counting" not in symbol and not symbol.startswith(f"?{name}@@3")]
    if len(found) > 1:
        # A helper of the same name in an anonymous namespace (e.g.
        # NextDirection in world_create.cpp) doesn't count; functions only
        # in an anonymous namespace (the self-test's Wrong*) still match.
        found = [address for symbol, address in named
                 if "Counting" not in symbol and not symbol.startswith(f"?{name}@@3")
                 and not symbol.startswith(f"?{name}@?A0x")]
    if len(found) != 1:
        raise KeyError(f"{name}: {len(found)} matching symbols in s3re.map")
    return found[0]


@dataclass
class Function:
    """Static facts about an original function."""
    start: int
    end: int             # next known function start
    leaders: list[int]   # basic block start addresses
    constants: list[int]  # immediate operands in its code


@dataclass
class Outcome:
    fault: str | None = None
    eax: int = 0
    popped: int = 0                  # bytes the callee removed from the stack (incl. return address)
    saved: dict[str, int] = field(default_factory=dict)
    initial: dict[int, int] = field(default_factory=dict)  # compared address -> byte before
    final: dict[int, int] = field(default_factory=dict)    # compared address -> byte after
    debug_logs: list[tuple[int, ...]] = field(default_factory=list)  # (format, args...) per DebugLog call
    heap_calls: list[tuple] = field(default_factory=list)  # ("new", size, address) / ("delete", address)
    thrown: int | tuple | None = None  # the thrower called, if any (see _on_throw)
    probe_calls: list[tuple] = field(default_factory=list)  # virtual and API calls, in order
    spec_error: str | None = None    # a call the spec didn't declare
    # Registers after the call that Spec.out_registers may compare (libs-r11:
    # the 64-bit helpers return EDX:EAX, _ftol pops ST(0)): edx, ecx, fptop
    # (the x87 stack top, FPSW bits 11..13) and fpcw (the control word);
    # libs-r13: st0 (the 80-bit top of the x87 stack) and eflags (CF PF AF ZF
    # SF OF).
    registers: dict[str, int] = field(default_factory=dict)


class Emulator:
    def __init__(self, exe_path: str, dll_path: str, map_path: str):
        self.uc = new_uc()
        self.exe_range = map_pe(self.uc, exe_path)
        self.dll_range = map_pe(self.uc, dll_path)
        self.code_ranges = code_ranges(exe_path) + code_ranges(dll_path)
        self.symbols = read_dll_symbols(map_path)
        self.function_starts = read_function_starts()
        self.uc.mem_map(WORLD_BASE, WORLD_SIZE)
        self.uc.mem_map(STACK_BASE, STACK_SIZE)
        self.uc.mem_map(RETURN_ADDRESS, 0x1000)
        self.disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.disassembler.detail = True

        # State of the current case.
        self.seed = 0
        self.pool: list[int] = [0]
        self.presets: dict[int, int] = {}       # address -> byte, overrides the random fill
        self.materialized: set[int] = set()     # world bytes given a value this case
        self.undo: dict[int, int] | None = None  # address -> byte before this run's first write
        self.blocks: set[tuple[int, int]] = set()  # executed (start, size) in cover_range
        self.cover_range = (0, 0)
        # How often a run enters the original function under test (run_spec):
        # ours must not call itself where the original calls something else.
        self.own_address = 0
        self.own_entries = 0

        self.uc.hook_add(UC_HOOK_MEM_READ, self._on_read, begin=WORLD_BASE,
                         end=WORLD_BASE + WORLD_SIZE - 1)
        self.uc.hook_add(UC_HOOK_MEM_WRITE, self._on_write)
        self.uc.hook_add(UC_HOOK_BLOCK, self._on_block)
        self.uc.hook_add(UC_HOOK_CODE, self._on_debug_log, begin=DEBUG_LOG, end=DEBUG_LOG)
        self.debug_logs: list[tuple[int, ...]] = []
        for address, handler in ((OPERATOR_NEW, self._on_new), (OPERATOR_DELETE, self._on_delete),
                                 *((a, self._on_throw) for a in THROWERS)):
            self.uc.hook_add(UC_HOOK_CODE, handler, begin=address, end=address)
        self.heap_calls: list[tuple] = []
        self.heap_next = 0
        self.new_fails = False  # this case: operator new returns null (Spec.new_fails)
        self.new_fails_size: int | None = None  # only for this block size (Spec.new_fails_size)
        self.huge_new: int | None = None  # world offset handed out for blocks above HEAP_SIZE (Spec.huge_new)
        self.thrown: int | None = None
        self.thrown_object: tuple = ()  # byte ranges of a thrown object recorded by contents (Spec.thrown_object)
        self.debug_log_bare = False  # Spec.debug_log_bare: calls of 0x428720 recorded without arguments
        self.not_intercepted: tuple = ()  # intercepted addresses run as code (Spec.not_intercepted)
        self._map_thread_block()
        # Virtual-call and API probes.
        self.virtuals: dict[int, int | tuple[int, tuple[int, ...]]] = {}
        self.virtual_effects: dict = {}  # offset -> effect(machine, ecx, args, h), see specs.Spec
        self.callees: dict = {}          # address -> (count, convention, returns), see set_callees
        self._callee_hooks: list = []
        self.probe_calls: list[tuple] = []
        self.spec_error: str | None = None
        self.uc.mem_map(PROBE_BASE, PROBE_SIZE)
        self.uc.mem_write(FAKE_VTABLE, b"".join(struct.pack("<I", VIRTUAL_CODE + 4 * k)
                                                for k in range(0x400)))
        self.uc.mem_write(VIRTUAL_CODE, b"\xc3" * 0x2000)
        self.uc.hook_add(UC_HOOK_CODE, self._on_virtual, begin=VIRTUAL_CODE, end=VIRTUAL_CODE + 0xFFF)
        self.uc.hook_add(UC_HOOK_CODE, self._on_api, begin=API_CODE, end=API_CODE + 0xFFF)
        # cpuid (wip/drawer-r10): values fixed by the case and the number of
        # cpuid instructions run so far (Cpu_GetSignature, Cpu_HasMmx).
        self.cpuid_count = 0
        self.uc.hook_add(UC_HOOK_INSN, self._on_cpuid, None, 1, 0, UC_X86_INS_CPUID)
        self.api_names: list[str] = []
        for path in (exe_path, dll_path):
            self._bind_imports(path)
        # The loaded images, to give every spec the same starting state
        # (see reset).
        self._pristine = [(base, bytes(self.uc.mem_read(base, size)))
                          for base, size in (self.exe_range, self.dll_range)]

    # cpuid(1) signatures: Pentium, Pentium Pro, Pentium II, another family 6
    # model, AMD 486 (family 4), another family 4, a random one.
    CPUID_SIGNATURES = (0x543, 0x611, 0x633, 0x652, 0x401, 0x435, None)

    def _on_cpuid(self, uc, user_data):
        """cpuid: EAX/EBX/ECX/EDX fixed by the case and the count of cpuid
        instructions so far (the leaf is ignored): ECX is 1 in about one case
        in eight (Cpu_HasMmx's quirk), EDX has the MMX bit about half the
        time. Returns 1: Unicorn skips its own cpuid."""
        h = _mix((self.seed << 32) ^ (0x5E000118 + self.cpuid_count))
        self.cpuid_count += 1
        signature = self.CPUID_SIGNATURES[h % 7]
        eax = (h >> 8) & 0xFFFFFFFF if signature is None else signature | ((h >> 8) & 0xFFFFC000)
        ecx = 1 if (h >> 40) & 7 == 0 else (h >> 20) & 0xFFFFFFFF
        edx = ((h >> 24) & 0xFF7FFFFF) | ((h >> 44) & 1) << 23
        uc.reg_write(UC_X86_REG_EAX, eax)
        uc.reg_write(UC_X86_REG_EBX, (h >> 28) & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_ECX, ecx)
        uc.reg_write(UC_X86_REG_EDX, edx)
        return 1

    def reset(self) -> None:
        """Back to the state right after loading: S3.EXE and s3re.dll as in
        their files (Spec.globals write S3.EXE globals directly and would
        otherwise carry over into later specs), the stack zeroed, no world
        bytes materialized, no probes declared, no translated code cached.
        run.py calls it before every spec, so a spec's result doesn't depend
        on which specs ran before it in the same process (serial and
        parallel runs agree).

        Unicorn keeps translated blocks of guest code and doesn't notice
        when Python's mem_write changes the bytes they came from: a spec
        that writes a stub over a function another spec ran (WalkSettler's
        FindPath stub after Pathing_FindPath, found 2026-11-22) would run
        the old code. Hence the flush here, write_image for writes made by
        specs, and the flush in set_callees (code hooks only take effect in
        blocks translated after they were added)."""
        chunk = 0x10000
        for base, image in self._pristine:
            for offset in range(0, len(image), chunk):
                want = image[offset:offset + chunk]
                if bytes(self.uc.mem_read(base + offset, len(want))) != want:
                    self.uc.mem_write(base + offset, want)
        self.uc.ctl_flush_tb()
        self.uc.mem_write(STACK_BASE, bytes(STACK_SIZE))
        self.begin_case(0, [0], {})
        self.blocks = set()
        self.cover_range = (0, 0)
        self.virtuals = {}
        self.virtual_effects = {}
        self.set_callees({})
        self.new_fails = False
        self.new_fails_size = None
        self.huge_new = None
        self.thrown_object = ()
        self.not_intercepted = ()
        self.debug_log_bare = False

    def _bind_imports(self, path: str) -> None:
        """Points every import of the image at an API probe."""
        pe = pefile.PE(path)
        for entry in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
            for imp in entry.imports:
                name = imp.name.decode() if imp.name else f"{entry.dll.decode()}#{imp.ordinal}"
                if name not in self.api_names:
                    self.api_names.append(name)
                stub = API_CODE + 4 * self.api_names.index(name)
                self.uc.mem_write(imp.address, struct.pack("<I", stub))

    def _probe_value(self) -> int:
        """EAX of a probed virtual call: 0, 1 or random, from the case seed
        and the call's position (so both functions get the same values as
        long as they make the same calls)."""
        h = _mix((self.seed << 32) ^ (0x5EED0000 + len(self.probe_calls)))
        choice = h & 3
        return 0 if choice == 0 else 1 if choice == 1 else (h >> 8) & 0xFFFFFFFF

    def _stack_args(self, uc, count: int) -> tuple[int, int, tuple[int, ...]]:
        esp = uc.reg_read(UC_X86_REG_ESP)
        values = struct.unpack(f"<{count + 1}I", bytes(uc.mem_read(esp, 4 * (count + 1))))
        return esp, values[0], values[1:]

    def _finish_probe(self, uc, esp: int, ret: int, count: int, eax: int) -> None:
        uc.reg_write(UC_X86_REG_EAX, eax & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_ESP, esp + 4 + 4 * count)
        uc.reg_write(UC_X86_REG_EIP, ret)

    def _on_virtual(self, uc, address, size, user_data):
        """A call through the fake vtable: recorded as ("virtual", slot
        offset, ECX, arguments...). The spec declares each slot's stack
        argument count (callee pops) and, optionally, which arguments are
        pointers into the stack whose first bytes are recorded instead of
        the address: virtuals = {offset: count} or {offset: (count, {arg:
        bytes})}."""
        offset = address - VIRTUAL_CODE
        declared = self.virtuals.get(offset)
        if declared is None:
            self.spec_error = f"virtual call to slot {offset:#x} not declared in the spec"
            uc.emu_stop()
            return
        options: dict = {}
        if isinstance(declared, int):
            count, pointers = declared, {}
        elif len(declared) == 2:
            count, pointers = declared
        else:
            count, pointers, options = declared
        esp, ret, args = self._stack_args(uc, count)
        shown = []
        # options["masks"] = {arg: mask}: only these bits of a stack
        # argument are recorded (a message passed by value whose bytes 1..11
        # the caller leaves uninitialized, CScreenElement::PostCommand).
        masks = options.get("masks", {})
        for i, value in enumerate(args):
            if i in masks:
                shown.append(value & masks[i])
            elif i in pointers and value == 0:
                shown.append(("null",))
            elif i in pointers and isinstance(pointers[i], int):
                shown.append(("contents", self.guest_read(value, pointers[i])))
            elif i in pointers:  # ((offset, size), ...): only these parts are defined
                shown.append(("contents", *(self.guest_read(value + o, n) for o, n in pointers[i])))
            else:
                shown.append(value)
        # COM methods (options["com"]) are stdcall with the interface as
        # their first stack argument; ECX is whatever the caller left there.
        ecx = None if options.get("com") else uc.reg_read(UC_X86_REG_ECX)
        self.probe_calls.append(("virtual", offset, ecx, *shown))
        eax = self._probe_value()
        if "returns" in options:  # returns(h) -> EAX, e.g. one of a set of HRESULTs
            eax = options["returns"](_mix((self.seed << 32) ^ (0x2E7C0000 + len(self.probe_calls))))
        effect = self.virtual_effects.get(offset)
        if effect is not None:
            result = effect(self, ecx, args, _mix((self.seed << 32) ^ (0xEFFEC700 + len(self.probe_calls))))
            # options["effect_eax"] (framework-r12): the effect's return value
            # becomes EAX (a Describe(String* result) that returns `result`).
            if options.get("effect_eax") and result is not None:
                eax = result & 0xFFFFFFFF
        self._finish_probe(uc, esp, ret, count, eax)

    def set_callees(self, callees: dict) -> None:
        """Probes calls of S3.EXE functions instead of running them:
        {address: (stack argument count, convention, returns)} with convention
        "cdecl" (caller pops), "stdcall" or "thiscall" (ECX recorded too) and
        returns "this" (EAX = ECX, a constructor), "probe" (0, 1 or random,
        as for virtual calls), "throw" (a function that never returns, such
        as Win32::ThrowWin32Error: the call is recorded and ends the run as
        a throw, compared like _CxxThrowException) or a function
        returns(h) -> EAX (h: a random
        64-bit value fixed by the case and the call's position). An optional
        fourth element effect(machine, ECX, arguments, h) runs after the
        call is recorded (a callee's side effects, written with
        guest_write); if it returns a value, that becomes EAX (a callee
        modelled in Python, e.g. a file read). An optional fifth element
        record(machine, ECX, arguments) -> tuple replaces the recorded
        arguments (e.g. a stack buffer's address, which differs between the
        original's and our frames). Recorded as ("callee", address, ECX or
        None, arguments...)."""
        for handle in self._callee_hooks:
            self.uc.hook_del(handle)
        self._callee_hooks = []
        self.callees = dict(callees)
        for address in self.callees:
            self._callee_hooks.append(self.uc.hook_add(UC_HOOK_CODE, self._on_callee, begin=address, end=address))
        self.uc.ctl_flush_tb()  # blocks translated without (or with) these hooks

    def _on_callee(self, uc, address, size, user_data):
        count, convention, returns = self.callees[address][:3]
        effect = self.callees[address][3] if len(self.callees[address]) > 3 else None
        record = self.callees[address][4] if len(self.callees[address]) > 4 else None
        esp, ret, args = self._stack_args(uc, count)
        ecx = uc.reg_read(UC_X86_REG_ECX) if convention == "thiscall" else None
        recorded = tuple(args) if record is None else tuple(record(self, ecx, args))
        # An object in the caller's frame (a local CMapFile) sits at different
        # addresses in the two frames: recorded as "stack" (logic-r9).
        shown_ecx = "stack" if ecx is not None and STACK_BASE <= ecx < STACK_BASE + STACK_SIZE else ecx
        self.probe_calls.append(("callee", address, shown_ecx, *recorded))
        if returns == "throw":  # never returns: ends the run like _CxxThrowException
            self.thrown = (address,)
            uc.emu_stop()
            return
        if callable(returns):
            eax = returns(_mix((self.seed << 32) ^ (0xCA11E000 + len(self.probe_calls))))
        else:
            eax = ecx if returns == "this" else self._probe_value()
        if effect is not None:
            result = effect(self, ecx, args, _mix((self.seed << 32) ^ (0xCA11EF00 + len(self.probe_calls))))
            if result is not None:
                eax = result  # an effect that models the callee's result
        self._finish_probe(uc, esp, ret, 0 if convention == "cdecl" else count, eax)

    def _on_api(self, uc, address, size, user_data):
        name = self.api_names[(address - API_CODE) // 4]
        if name not in API_HANDLERS:
            self.spec_error = f"call of {name}, which the emulator doesn't implement"
            uc.emu_stop()
            return
        count, handler = API_HANDLERS[name]
        esp, ret, args = self._stack_args(uc, count)
        eax, record = handler(self, uc, args)
        self.probe_calls.append(record)
        # A cdecl function (API_CDECL: wsprintfA) leaves its arguments to the caller.
        self._finish_probe(uc, esp, ret, 0 if name in API_CDECL else count, eax)

    def _map_thread_block(self) -> None:
        """A data segment for FS whose base is TEB_BASE. Unicorn can't set the
        FS base directly in 32-bit mode, so through a GDT; loading one needs
        flat DS/ES/SS descriptors as well."""
        def descriptor(base, limit, access, flags):
            return struct.pack("<Q", (limit & 0xFFFF) | ((base & 0xFFFFFF) << 16) | (access << 40)
                               | (((limit >> 16) & 0xF) << 48) | (flags << 52) | ((base >> 24) << 56))
        self.uc.mem_map(TEB_BASE, 0x1000)
        self.uc.mem_map(GDT_BASE, 0x1000)
        flat_data = (FLAT_SELECTOR >> 3, 0, 0xFFFFF, 0x93, 0xC)  # ring 0, read/write, 4 GB
        teb = (FS_SELECTOR >> 3, TEB_BASE, 0xFFF, 0xF3, 0x4)     # ring 3, read/write
        for index, base, limit, access, flags in (flat_data, teb):
            self.uc.mem_write(GDT_BASE + 8 * index, descriptor(base, limit, access, flags))
        self.uc.reg_write(UC_X86_REG_GDTR, (0, GDT_BASE, 0xFFF, 0))
        for register in (UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS):
            self.uc.reg_write(register, FLAT_SELECTOR)
        self.uc.reg_write(UC_X86_REG_FS, FS_SELECTOR)

    # -- symbols and static analysis ---------------------------------------

    def our_function(self, name: str) -> int:
        """Address of our replacement `name` (its C++ name, e.g.
        CGameData_AddStatistic), not of its counting thunk."""
        return find_our_function(self.symbols, name)

    def analyze(self, start: int, end: int | None = None) -> Function:
        """Basic blocks and constants of the function at `start`, which ends at
        the next known function start (or at `end`, for code that continues
        past a function start Ghidra put inside it)."""
        if end is None:
            end = self.function_starts[bisect.bisect_right(self.function_starts, start)]
        code = bytes(self.uc.mem_read(start, end - start))
        instructions = list(self.disassembler.disasm(code, start))
        # Without a ret (a stub that ends in a tail jump, stubs-r5), the
        # body ends at its last instruction that is not nop/int 3 padding.
        body = list(instructions)
        while body and body[-1].mnemonic in ("nop", "int3"):
            body.pop()
        last_ret = max((ins.address for ins in instructions
                        if capstone.CS_GRP_RET in ins.groups), default=body[-1].address if body else end)
        leaders = {start}
        constants = set()
        for i, ins in enumerate(instructions):
            if ins.address > last_ret:
                break  # padding after the last ret
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_IMM:
                    constants.add(op.imm & 0xFFFFFFFF)
            if set(ins.groups) & {capstone.CS_GRP_JUMP, capstone.CS_GRP_RET}:
                if ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
                    target = ins.operands[0].imm
                    if start <= target <= last_ret:
                        leaders.add(target)
                if i + 1 < len(instructions) and instructions[i + 1].address <= last_ret:
                    leaders.add(instructions[i + 1].address)
        return Function(start, end, sorted(leaders), sorted(constants))

    # -- lazy world --------------------------------------------------------

    def _fill_byte(self, address: int) -> int:
        if address in self.presets:
            return self.presets[address]
        dword = address & ~3
        h = _mix((self.seed << 32) ^ dword)
        choice = h & 7
        if choice < 3:
            value = (h >> 8) & 0xFFFFFFFF   # anything
        elif choice < 5:
            value = (h >> 8) % 9            # small numbers
        elif choice < 6:
            value = 0
        else:
            value = self.pool[(h >> 8) % len(self.pool)]
        return (value >> (8 * (address - dword))) & 0xFF

    def _materialize(self, address: int, size: int) -> None:
        for a in range(address, address + size):
            if WORLD_BASE <= a < WORLD_BASE + WORLD_SIZE and a not in self.materialized:
                self.materialized.add(a)
                self.uc.mem_write(a, bytes([self._fill_byte(a)]))

    def _on_read(self, uc, access, address, size, value, user_data):
        self._materialize(address, size)

    def _on_write(self, uc, access, address, size, value, user_data):
        self._materialize(address, size)
        if self.undo is not None:
            old = bytes(uc.mem_read(address, size))
            for i in range(size):
                self.undo.setdefault(address + i, old[i])

    def _code_changed(self, address: int, size: int) -> None:
        """Python wrote [address, address+size): drops the translated blocks
        made from those bytes if they are code (see reset)."""
        for start, end in self.code_ranges:
            if address < end and start < address + size:
                self.uc.ctl_remove_cache(max(address, start), min(address + size, end))

    def write_image(self, address: int, data: bytes) -> None:
        """A write by the harness (Spec.globals) into S3.EXE or s3re.dll,
        e.g. a stub over a function's first bytes; not tracked (it is the
        case's starting state)."""
        if bytes(self.uc.mem_read(address, len(data))) != data:
            self.uc.mem_write(address, data)
            self._code_changed(address, len(data))

    def guest_read(self, address: int, size: int) -> bytes:
        """A read made on the guest's behalf: lazy world bytes get their
        value first (Python's mem_read doesn't trigger the hooks)."""
        self._materialize(address, size)
        return bytes(self.uc.mem_read(address, size))

    def guest_write(self, address: int, data: bytes) -> None:
        """A write made on the guest's behalf (by a probe), tracked like the
        guest's own writes (Python's mem_write doesn't trigger the hooks)."""
        self._on_write(self.uc, None, address, len(data), 0, None)
        self.uc.mem_write(address, data)
        self._code_changed(address, len(data))

    def _on_debug_log(self, uc, address, size, user_data):
        if self.debug_log_bare:
            # Spec.debug_log_bare (libs-r13): here 0x428720 is the folded empty
            # destructor the code calls, not a DebugLog; what lies on the
            # stack where a format would be is the caller's saved register.
            self.debug_logs.append(("bare",))
            return
        esp = uc.reg_read(UC_X86_REG_ESP)
        fmt = struct.unpack("<I", bytes(uc.mem_read(esp + 4, 4)))[0]
        base, image_size = self.exe_range
        count = 0
        if STACK_BASE <= fmt < STACK_BASE + STACK_SIZE:
            # A text formatted into a stack buffer (sprintf, then DebugLog of
            # the buffer, e.g. 0x594d40): the text, not the frame's address.
            self.debug_logs.append(("stack text", bytes(uc.mem_read(fmt, 256)).split(b"\0", 1)[0]))
            return
        if base <= fmt < base + image_size:
            text = bytes(uc.mem_read(fmt, 256)).split(b"\0", 1)[0]
            count = sum(1 for m in _CONVERSION.finditer(text) if m.group(1) != b"%")
        args = struct.unpack(f"<{count}I", bytes(uc.mem_read(esp + 8, 4 * count))) if count else ()
        self.debug_logs.append((fmt, *args))

    def _return_from_cdecl(self, uc, eax: int) -> None:
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack("<I", bytes(uc.mem_read(esp, 4)))[0]
        uc.reg_write(UC_X86_REG_EAX, eax & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)
        uc.reg_write(UC_X86_REG_EIP, ret)

    def _on_new(self, uc, address, size, user_data):
        if address in self.not_intercepted:
            return  # the function under test itself (Spec.not_intercepted, libs-r12)
        esp = uc.reg_read(UC_X86_REG_ESP)
        count = struct.unpack("<I", bytes(uc.mem_read(esp + 4, 4)))[0]
        block = 0
        fails = self.new_fails and (self.new_fails_size is None or count == self.new_fails_size)
        if count < HEAP_SIZE - self.heap_next and not fails:
            block = WORLD_BASE + HEAP_OFFSET + self.heap_next
            self.heap_next += (count + 15) & ~15
        elif count >= HEAP_SIZE and self.huge_new is not None and not fails:
            block = WORLD_BASE + self.huge_new  # (Spec.huge_new: e.g. a new CGameData is the world)
        self.heap_calls.append(("new", count, block))
        self._return_from_cdecl(uc, block)

    def _on_delete(self, uc, address, size, user_data):
        if address in self.not_intercepted:
            return  # the function under test itself (Spec.not_intercepted, libs-r12)
        esp = uc.reg_read(UC_X86_REG_ESP)
        block = struct.unpack("<I", bytes(uc.mem_read(esp + 4, 4)))[0]
        self.heap_calls.append(("delete", block))
        self._return_from_cdecl(uc, 0)

    def _on_throw(self, uc, address, size, user_data):
        if address in self.not_intercepted:
            return  # the function under test itself (Spec.not_intercepted, libs-r12)
        self.thrown = address
        if address == CXX_THROW:
            esp = uc.reg_read(UC_X86_REG_ESP)
            pointer, info = struct.unpack("<II", bytes(uc.mem_read(esp + 4, 8)))
            self.thrown = (address, struct.unpack("<I", self.guest_read(pointer, 4))[0], info)
            if self.thrown_object:
                # Spec.thrown_object (libs-r10): an object thrown by value
                # lies in the thrower's own frame, at an address that differs
                # between two correct implementations; record its contents
                # (the given byte ranges, which leave out uninitialized
                # padding) instead of its first dword.
                self.thrown = (address, info, *(bytes(self.guest_read(pointer + offset, size))
                                                 for offset, size in self.thrown_object))
        uc.emu_stop()

    def _on_block(self, uc, address, size, user_data):
        if address == self.own_address:
            self.own_entries += 1
        low, high = self.cover_range
        if low <= address < high:
            self.blocks.add((address, size))

    def covered(self, leaders: list[int]) -> set[int]:
        """The basic block starts (from analyze) that lie in an executed block.
        Unicorn's own blocks don't always start at our leaders, hence the
        containment test."""
        return {leader for leader in leaders
                if any(start <= leader < start + size for start, size in self.blocks)}

    def compared(self, address: int) -> bool:
        """Writes that must match: the world and the game's own memory. Our
        DLL's internal data and the stack (locals) may differ."""
        if WORLD_BASE <= address < WORLD_BASE + WORLD_SIZE:
            return True
        base, size = self.exe_range
        return base <= address < base + size

    def begin_case(self, seed: int, pool: list[int], presets: dict[int, int]) -> None:
        """Forgets the previous case's world and starts a new random one."""
        for a in self.materialized:
            self.uc.mem_write(a, b"\0")
        self.materialized = set()
        self.seed = seed
        self.pool = pool or [0]
        self.presets = presets

    # -- calls -------------------------------------------------------------

    def call(self, address: int, ecx: int, edx: int, args: list[int],
             registers: dict[str, int], cover: tuple[int, int] = (0, 0),
             max_instructions: int = MAX_INSTRUCTIONS, st0: bytes | None = None) -> Outcome:
        """Calls `address` the way the game does (arguments on the stack, then a
        return address), records the outcome and undoes the writes. `st0`
        (10 bytes, an x87 extended value) is loaded into ST(0) first, by a
        prelude `fld tword ptr [...]; jmp address` in the sentinel page
        (libs-r11: _ftol takes its argument there)."""
        uc = self.uc
        esp = STACK_BASE + STACK_SIZE - 0x1000
        for arg in reversed(args):
            esp -= 4
            uc.mem_write(esp, struct.pack("<I", arg & 0xFFFFFFFF))
        esp -= 4
        uc.mem_write(esp, struct.pack("<I", RETURN_ADDRESS))
        uc.reg_write(UC_X86_REG_ESP, esp)
        uc.reg_write(UC_X86_REG_ECX, ecx & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_EDX, edx & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_EAX, registers["eax"])
        for name, reg in CALLEE_SAVED.items():
            uc.reg_write(reg, registers[name])
        # The x87 control word Windows gives every thread (53-bit precision,
        # round to nearest, exceptions masked); the game never changes it
        # (only _ftol does, and restores it). Unicorn starts with 0.
        uc.reg_write(UC_X86_REG_FPCW, 0x27F)
        # Nothing else of the CPU state carries over from earlier calls
        # (a case must not depend on the cases before it, see run_spec):
        # an empty x87 stack (a float result, or a run that faulted in the
        # middle, leaves values on it), cleared flags.
        uc.reg_write(UC_X86_REG_FPSW, 0)
        uc.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)

        self.undo = {}
        self.cover_range = cover
        self.debug_logs = []
        self.heap_calls = []
        self.heap_next = 0
        self.thrown = None
        self.probe_calls = []
        self.cpuid_count = 0
        self.spec_error = None
        outcome = Outcome()
        start = address
        if st0 is not None:
            data, prelude = RETURN_ADDRESS + ST0_DATA, RETURN_ADDRESS + ST0_PRELUDE
            uc.mem_write(data, bytes(st0[:10]).ljust(10, bytes(1)))
            jump = (address - (prelude + 11)) & 0xFFFFFFFF
            uc.mem_write(prelude, bytes((0xDB, 0x2D)) + struct.pack("<I", data) + bytes((0xE9,)) + struct.pack("<I", jump))
            uc.ctl_flush_tb()  # the prelude page's translated code is stale
            start = prelude
        try:
            uc.emu_start(start, RETURN_ADDRESS, count=max_instructions)
            pc = uc.reg_read(UC_X86_REG_EIP)
            if pc != RETURN_ADDRESS and self.thrown is None:
                outcome.fault = f"did not return within {max_instructions} instructions"
        except UcError as error:
            outcome.fault = f"{error} at {uc.reg_read(UC_X86_REG_EIP):#x}"
        outcome.eax = uc.reg_read(UC_X86_REG_EAX)
        outcome.debug_logs = self.debug_logs
        outcome.heap_calls = self.heap_calls
        outcome.thrown = self.thrown
        outcome.probe_calls = self.probe_calls
        outcome.spec_error = self.spec_error
        outcome.popped = uc.reg_read(UC_X86_REG_ESP) - esp
        outcome.saved = {name: uc.reg_read(reg) for name, reg in CALLEE_SAVED.items()}
        top = (uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7
        mantissa, exponent = uc.reg_read(UC_X86_REG_FP0 + top)
        outcome.registers = {"edx": uc.reg_read(UC_X86_REG_EDX), "ecx": uc.reg_read(UC_X86_REG_ECX),
                             "fptop": top, "fpcw": uc.reg_read(UC_X86_REG_FPCW),
                             # libs-r13: the 80-bit ST(0) as exponent << 64 | mantissa (a
                             # double returned by __frnd / __fload_withFB), and the
                             # arithmetic flags CF PF AF ZF SF OF (__fload_withFB's ZF).
                             "st0": (exponent & 0xFFFF) << 64 | mantissa,
                             "eflags": uc.reg_read(UC_X86_REG_EFLAGS) & 0x8D5,
                             # libs-r13: compiler support that works on its caller's frame
                             # (__EH_prolog, _chkstk): the stack from 64 bytes below the
                             # return address to 32 above it, and the SEH registration
                             # fs:[0] (STACK_WINDOW).
                             "stack": int.from_bytes(bytes(uc.mem_read(esp - STACK_WINDOW[0], sum(STACK_WINDOW))),
                                                     "little"),
                             "fs0": struct.unpack("<I", bytes(uc.mem_read(TEB_BASE, 4)))[0]}
        undo, self.undo = self.undo, None
        for a, old in undo.items():
            if self.compared(a):
                outcome.initial[a] = old
                outcome.final[a] = bytes(uc.mem_read(a, 1))[0]
        for a, old in undo.items():
            uc.mem_write(a, bytes([old]))
            if any(start <= a < end for start, end in self.code_ranges):
                self._code_changed(a, 1)  # e.g. a stub's data next to code
        return outcome
