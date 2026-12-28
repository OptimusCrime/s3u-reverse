"""Emulator specs, part `framework`: specs of the replacements in src/s3re/game/framework/.

Not a standalone module: specs/__init__.py executes every part, in
PARTS order, into one shared namespace (common first), so a part uses
the names of common.py and of its own earlier lines without imports.
"""


def session_desc(rng, pool, args):
    """The DirectPlay record at STRING_OTHER: its session name (+0x30) is the
    C text or null."""
    fields = member_strings(())(rng, pool, args)
    fields.append((STRING_OTHER + 0x30, rng.choice([STRING_TEXT_PTR, STRING_TEXT_PTR, 0]), 4))
    return fields


BY_VALUE_BUFFER = SCRATCH + 6 * SCRATCH_SLOT_BYTES
TDF_FORMAT = SCRATCH + 20 * SCRATCH_SLOT_BYTES
TDF_FORMATS = (b"id %d, field %s (%x) %c", b"%d %s", b"bad message %08x: %s, %u/%c", b"no conversions")


def tdf_format(rng):
    """A printf format for Lobby_ThrowDataErrorFormatted (its variable
    arguments: a number, a text or null, a number, a character)."""
    text = rng.choice(TDF_FORMATS) + b"\0"
    return [(TDF_FORMAT + i, c, 1) for i, c in enumerate(text)]



def by_value_string(rng, pool, args):
    """The buffer of the string passed by value (args 0..3): count byte, text,
    sometimes a zero earlier or later than its length."""
    fields = member_strings(())(rng, pool, args)
    fields.append((BY_VALUE_BUFFER, rng.choice([0, 0, 1, 2, 0xfd, 0xfe, 0xff]), 1))
    text = args[2] if rng.random() < 0.8 else rng.randrange(0x66)
    for i in range(text):
        fields.append((BY_VALUE_BUFFER + 1 + i, rng.randint(1, 255), 1))
    fields.append((BY_VALUE_BUFFER + 1 + text, 0, 1))
    return fields

SPECS += [
    # DESTROY: the blocks at +0xbc (_Eos) and +0xdd (decrement) of each.
    Spec(name, address, "thiscall", [], eax_mask=0, presets=member_strings(offsets),
         exempt_blocks=(address + 0xbc, address + 0xdd) if len(offsets) == 1 else
         (0x005e1bb5, 0x005e1bd5, 0x005e1c60, 0x005e1c7d))
    for name, address, offsets in (
        ("DestroyStringMember14_411980", 0x00411980, (0x14,)),
        ("DestroyStringMember08_441740", 0x00441740, (0x08,)),
        ("DestroyStringMember14_450ae0", 0x00450ae0, (0x14,)),
        ("DestroyStringMember14_455170", 0x00455170, (0x14,)),
        ("DestroyStringMember04_4581a0", 0x004581a0, (0x04,)),
        ("DestroyStringMember04_459440", 0x00459440, (0x04,)),
        ("DestroyStringMember50_45f060", 0x0045f060, (0x50,)),
        ("DestroyStringMember04_499470", 0x00499470, (0x04,)),
        ("DestroyStringMember04_49a070", 0x0049a070, (0x04,)),
        ("DestroyStringMembers10And00_5e1b10", 0x005e1b10, (0x10, 0x00)),
    )
]

SPECS += [
    Spec("SetStringMember14_412130", 0x00412130, "thiscall",
         [one_of(WORLD_BASE + 0x14, STRING_OTHER_PTR + 0x14, STRING_OTHER_PTR + 0x14)], eax_mask=0,
         presets=member_strings((0x14,), (0x14,)), globals=null_string_count,
         exempt_blocks=(0x0041214a, 0x00412155)),  # NPOS
    Spec("SetStringMember10_4181f0", 0x004181f0, "thiscall",
         [one_of(WORLD_BASE + 0x10, STRING_OTHER_PTR + 0x10, STRING_OTHER_PTR + 0x10)], eax_mask=0,
         presets=member_strings((0x10,), (0x10,)), globals=null_string_count,
         exempt_blocks=(0x0041820a, 0x00418215)),  # NPOS
    Spec("AssignTwoDwordsAndString_4499e0", 0x004499e0, "thiscall", [SELF_OR_OTHER],
         presets=member_strings((0x08,), (0x08,)), globals=null_string_count,
         exempt_blocks=(0x00449a0e, 0x00449a1d)),  # NPOS
    Spec("DirectX_CRunningSession_Assign", 0x005be000, "thiscall", [SELF_OR_OTHER],
         presets=member_strings((0x50,), (0x50,)), globals=null_string_count,
         exempt_blocks=(0x005be02f, 0x005be03a)),  # NPOS
    # Dead: 0x5ed5d8 (NPOS) and the whole self-assignment path from 0x5ed5de
    # on: the function returns at once when this == x, so this + 0x14 ==
    # x + 0x14 never holds.
    Spec("LobbyRecord_Assign_5ed590", 0x005ed590, "thiscall", [SELF_OR_OTHER],
         presets=member_strings((0x14,), (0x14,)), globals=null_string_count,
         exempt_blocks=(0x005ed5d8, 0x005ed5de, 0x005ed5e7, 0x005ed5ec, 0x005ed5fc, 0x005ed5fe,
                        0x005ed602, 0x005ed62a, 0x005ed632)),
    Spec("DirectX_CRunningSession_ConstructFromDescription", 0x005bb0b0, "thiscall",
         [one_of(0, STRING_OTHER_PTR, STRING_OTHER_PTR, STRING_OTHER_PTR)], presets=session_desc,
         globals=empty_text),
    Spec("CDirectDrawDevice_Construct", 0x005b6790, "thiscall",
         [one_of(0, STRING_OTHER_PTR), text_or_null, text_or_null], presets=member_strings(()),
         exempt_blocks=(0x005b689a, 0x005b6978)),  # DROP (the first temporary)
    Spec("CRegistryValueInfo_Construct", 0x006161e0, "thiscall",
         [below(256), one_of(0, WORLD_BASE + BY_VALUE_BUFFER + 1, WORLD_BASE + BY_VALUE_BUFFER + 1),
          below(0x60), below(0x80), anything], presets=by_value_string,
         exempt_blocks=(0x006162ab, 0x006162cb)),  # DESTROY (of the parameter)
]


# -- batch 23: framework constructors (win32_classes.cpp) ------------------
SPECS += [
    Spec("Win32_CObject_Construct", 0x00610320, "thiscall", []),
    # Ghidra's function also takes in the unrelated code at 0x610340.
    Spec("Win32_CObject_Destroy", 0x00610330, "thiscall", [], eax_mask=0, cover_until=0x00610340),
    Spec("Win32_CObject_DeletingDestroy", 0x0060bfc0, "thiscall", [string_bool]),
    Spec("Win32_CWin32Handle_Construct", 0x0060be60, "thiscall", [anything, anything]),
    Spec("Win32_CWin32Waitable_Construct", 0x0060bf50, "thiscall", [anything, anything]),
    Spec("Win32_CWindowBase_Construct", 0x0060f960, "thiscall", []),
    Spec("Win32_CMessageQueue_Construct", 0x0060d690, "thiscall", [anything]),
    Spec("DirectX_CSimpleSurface_Construct", 0x005befb0, "thiscall", []),
    Spec("DirectX_CSimpleSurface_Construct4", 0x005befe0, "thiscall",
         [anything, anything, anything, anything]),
    Spec("DirectX_CDirectSoundBuffer_Construct", 0x005c1f70, "thiscall", []),
]

SPECS += [
    Spec("DirectX_CSurface_Construct", 0x005bf200, "thiscall", []),
]


def equal_ids(rng, pool, args):
    value = rng.getrandbits(32)
    other = value if rng.random() < 0.5 else value ^ (1 << rng.randrange(32))
    return [(4, value, 4), (SCRATCH + 4, other, 4)]

SPECS += [
    Spec("GameSettings_GameGuid", 0x00437400, "thiscall", [scratch(0)]),
    Spec("Watcom_CopyByte", 0x004584f0, "stdcall", [scratch(0), scratch(1)]),
    Spec("Lobby_EqualField4", 0x00606ac0, "thiscall", [scratch(0)], presets=equal_ids),
    # The C runtime's free (0x621b7e) locks the heap and calls HeapFree: probed.
    # EAX is left over: none of its 44 callers reads it.
    Spec("png_free", 0x005aa0a0, "stdcall", [one_of(0, WORLD_BASE + SCRATCH), one_of(0, WORLD_BASE + SCRATCH + 0x100)],
         callees={0x00621b7e: (1, "cdecl", "probe")}, eax_mask=0),
]


# -- batch 26: framework helpers (framework_helpers.cpp) ---------------------
#
# Objects at world offset 0 (ECX = the world). Freed pointers point into
# scratch (operator delete is recorded by the fake heap). CloseHandle is an
# API probe (emu.API_HANDLERS).

NET_WIDE = SCRATCH + 12 * SCRATCH_SLOT_BYTES
NET_VECTOR = SCRATCH + 13 * SCRATCH_SLOT_BYTES


def pointer_or_null(offset: int, target: int):
    return lambda rng, pool, args: [(offset, rng.choice([0, WORLD_BASE + target]), 4)]


def net_destroy_world(rng, pool, args):
    fields = member_strings((0x18, 0xbc))(rng, pool, args)
    fields.append((0x40, rng.choice([0, WORLD_BASE + NET_VECTOR]), 4))
    wide = rng.choice([0, WORLD_BASE + NET_WIDE + 2])
    fields.append((0x2c, wide, 4))
    fields.append((NET_WIDE + 1, rng.choice([0, 0, 1, 2, 0xfe, 0xff]), 1))
    return fields

SPECS += [
    Spec("DirectX_CPlayerIndex_ConstructFromId", 0x005bd200, "thiscall", [anything, anything]),
    Spec("LobbyClient_CStatusMessage_ConstructEmpty", 0x005dc810, "thiscall", []),
    Spec("Lobby_CPlayerIndex_Construct", 0x006065f0, "thiscall", [anything]),
    Spec("Lobby_CMemoryBlock_Construct", 0x00600e00, "thiscall", []),
    Spec("Lobby_CGamePlayerStatus_Construct", 0x005ec1e0, "thiscall", []),
    Spec("Credits_TextStyle_Construct", 0x005a0960, "thiscall", []),
    Spec("Win32_CFile_Construct", 0x006195c0, "thiscall", []),
    Spec("DirectX_CRunningSession_ConstructEmpty", 0x005bb040, "thiscall", []),
    Spec("Lobby_CImageDescription_Construct", 0x005ebfb0, "thiscall", []),
    Spec("Lobby_FreeBlock_601250", 0x00601250, "thiscall", [], presets=pointer_or_null(4, SCRATCH)),
    Spec("DirectX_CPlayer_Clear", 0x005c0ef0, "thiscall", [], presets=member_strings((0x0c, 0x1c))),
    Spec("Win32_CWin32Handle_Close", 0x0060bf20, "thiscall", [], presets=handle_world),
    Spec("Win32_CThread_Construct", 0x0060df70, "thiscall", [anything, anything]),
    # DEAD 0x49ecf7 / 0x49edbf: the inlined erase() of ~string removes every
    # character, so its _Grow(0, false) is false and the _Eos after it never
    # runs (as in String_Destroy).
    Spec("DirkPlayer_Destruct", 0x0049ec80, "thiscall", [], eax_mask=0, presets=net_destroy_world,
         exempt_blocks=(0x0049ecf7, 0x0049edbf)),
]


# -- batch 26: exception classes (win32_exceptions.cpp) -----------------------
#
# The constructors build the object at world offset 0 (its message string
# at +8) from the string in scratch slot 0 (string_world's second string;
# sometimes the object's own message member, the self-assignment path).
# ThrowDataError gets two strings from member_strings (STRING_OTHER and
# STRING_OTHER + 0x10) and throws through _CxxThrowException.


def message_ptr(rng, pool) -> int:
    return WORLD_BASE + 8 if rng.random() < 0.1 else STRING_OTHER_PTR


def mostly_derived(rng, pool) -> int:
    return rng.choice([0, 1, rng.getrandbits(32)])

SPECS += [
    # DEAD: 0x611a7d caps a length above 0xFFFFFFFF (`cmp ebx, -1; jbe`);
    # 0x611a8e, 0x611aa9 and 0x611ad1 are the _Xran, erase-memmove and _Eos
    # of the inlined self-assignment, whose length the constructor has just
    # set to 0 (the message member is cleared before assign() reads it).
    Spec("Win32_CException_Construct", 0x00611a20, "thiscall", [message_ptr, mostly_derived], presets=string_world,
         exempt_blocks=(0x00611a7d, 0x00611a8e, 0x00611aa9, 0x00611ad1)),
    Spec("Win32_CRunTimeError_Construct", 0x00614c60, "thiscall", [message_ptr, mostly_derived], presets=string_world),
    Spec("Lobby_CDataError_Construct", 0x006003b0, "thiscall", [message_ptr, mostly_derived], presets=string_world),
    Spec("Lobby_ThrowDataError", 0x005ffcc0, "fastcall",
         [one_of(STRING_OTHER_PTR), one_of(STRING_OTHER_PTR + 0x10), anything],
         presets=member_strings((), (0x0, 0x10)), new_fails=0.2, new_fails_size=0x18),
    Spec("Lobby_CSyncError_Construct", 0x00600720, "thiscall", [message_ptr, mostly_derived], presets=string_world),
    Spec("Lobby_CReparseError_Construct", 0x00600a90, "thiscall", [message_ptr, mostly_derived],
         presets=string_world),
    Spec("Lobby_ThrowSyncError", 0x00600170, "fastcall",
         [one_of(STRING_OTHER_PTR), one_of(STRING_OTHER_PTR + 0x10), anything],
         presets=member_strings((), (0x0, 0x10)), new_fails=0.2, new_fails_size=0x18),
    # cdecl (text, file, line, format, ...): the formatted text only goes to
    # DebugLog, which the emulator records by its text.
    Spec("Lobby_ThrowDataErrorFormatted", 0x005fff00, "cdecl",
         [one_of(STRING_OTHER_PTR), one_of(STRING_OTHER_PTR + 0x10), anything, one_of(WORLD_BASE + TDF_FORMAT),
          anything, text_or_null, anything, below(256)],
         presets=lambda rng, pool, args: member_strings((), (0x0, 0x10))(rng, pool, args) + tdf_format(rng),
         new_fails=0.2, new_fails_size=0x18),
]

SPECS += [
    Spec("Win32_CProgrammingError_Construct", 0x00614eb0, "thiscall", [message_ptr, mostly_derived],
         presets=string_world),
    # Dead: 0x612700 is the _Eos after erase(0, npos) of a temporary; the
    # new length is always 0, for which _Grow returns false.
    Spec("Win32_COutOfMemory_Construct", 0x006124a0, "thiscall", [message_ptr, mostly_derived],
         presets=string_world, exempt_blocks=(0x00612700,)),
    # ignore_bytes: the result's allocator byte is the low byte of the
    # address of the original's last stack temporary (0x408cc0 takes it from
    # its argument's slot), ours that of our own temporary; MSVC 6.0's
    # allocator is an empty class that is never read.
    Spec("Win32_CAssertmentFailed_Describe", 0x00612e80, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=assertment_object, ignore_bytes=(STRING_RESULT,)),
    # Dead: 0x612b72 and 0x612c2e are the _Eos after erase(0, npos) (as
    # above); 0x612bcd / 0x612bd1 split the text from 0x612e80 (called
    # directly) when its buffer is shared, but that function frees the
    # temporary its result shared with, so the count is always 0.
    Spec("Win32_CAssertmentFailed_Construct", 0x00612a20, "thiscall",
         [text_or_null, text_or_null, anything, mostly_derived], presets=string_world, globals=empty_text,
         exempt_blocks=(0x00612b72, 0x00612bcd, 0x00612bd1, 0x00612c2e)),
    Spec("Win32_ThrowAssertmentFailed", 0x006119b0, "fastcall", [text_or_null, text_or_null, anything],
         presets=string_world, globals=empty_text, new_fails=0.2, new_fails_size=0x24),
    Spec("Win32_ThrowOutOfMemory", 0x00610960, "fastcall", [text_or_null, text_or_null, anything],
         presets=string_world, new_fails=0.2, new_fails_size=0x18),
]


# -- batch 27: small framework, container, UI and graphics members
# (framework_small.cpp) and string::compare(const char*) -------------------
#
# Objects at world offset 0; nodes, outputs and data in scratch slots.


def field_or_zero(offset: int, target: int):
    return lambda rng, pool, args: [(offset, rng.choice([0, WORLD_BASE + target, rng.getrandbits(32)]), 4)]


def gfx_tables(table_field: int):
    def presets(rng, pool, args):
        return [(table_field + 4 * g, WORLD_BASE + SCRATCH + (1 + g) * SCRATCH_SLOT_BYTES, 4) for g in range(4)]
    return presets


def gfx_id(rng, pool) -> int:
    return rng.randrange(4) << 16 | rng.choice([0, 1, 2, 5, 9, rng.randrange(40)])

SPECS += [
    Spec("WCIsvListBase_Destroy", 0x0060b5a0, "thiscall", [], presets=field_or_zero(8, SCRATCH), eax_mask=0),
    Spec("WCIsvList_Insert", 0x0060b430, "thiscall", [one_of(WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES)],
         presets=lambda rng, pool, args: [(8, rng.choice([0, WORLD_BASE + SCRATCH]), 4)]),
    Spec("WCIntVector_Construct", 0x004376b0, "thiscall", [small_or_anything(0, 6), anything], new_fails=0.2),
    Spec("WCIntVector_Destroy", 0x00414590, "thiscall", [],
         presets=lambda rng, pool, args: [(8, rng.choice([0, WORLD_BASE + SCRATCH]), 4)]),
    Spec("Lobby_ScaleBy4_44c450", 0x0044c450, "stdcall", [scratch(0), anything, anything, anything, anything]),
    Spec("Win32_CWin32Handle_Set", 0x0060bf00, "thiscall", [anything, anything]),
    Spec("Lobby_MemoryBlock_Assign", 0x00600e80, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER, WORLD_BASE)],
         presets=block_world(0), new_fails=0.1),
    Spec("Win32_CRegistryKey_Construct", 0x00616430, "thiscall", []),
    Spec("Win32_CEvent_Construct", 0x0060c510, "thiscall", []),
    Spec("Lobby_HasField4_5da3a0", 0x005da3a0, "thiscall", [],
         presets=lambda rng, pool, args: [(4, rng.choice([0, rng.getrandbits(32)]), 4)]),
    Spec("UI_CopyWords_418fb0", 0x00418fb0, "fastcall", [scratch(0), scratch(1), below(20)]),
    Spec("std_wstring_Eos", 0x00428880, "thiscall", [below(30)],
         presets=lambda rng, pool, args: [(4, WORLD_BASE + SCRATCH, 4)]),
    Spec("CGraphicsData_GuiImagePointer", 0x005fac70, "thiscall", [scratch(6), gfx_id], presets=gfx_tables(0x5ac)),
    Spec("CGraphicsData_AnimationPointer", 0x005faaf0, "thiscall", [scratch(6), gfx_id],
         presets=gfx_tables(0x494)),
]


def message_block_source(rng, pool, args):
    """block_world(4) (the message at world 0, another in scratch slot 0)
    plus random fields +0x14..+0x20 of the source."""
    return block_world(4)(rng, pool, args)

SPECS += [
    Spec("WCUIntVector_Destroy", 0x00458590, "thiscall", [],
         presets=lambda rng, pool, args: [(8, rng.choice([0, WORLD_BASE + SCRATCH]), 4)]),
    Spec("WCIntVector_ConstructBare", 0x00437730, "thiscall", [small_or_anything(0, 6)], new_fails=0.2),
    Spec("Lobby_CLMMessageBlock_Copy", 0x00601470, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER)],
         presets=message_block_source, new_fails=0.1),
]

SPECS += [
    Spec("GetMemberDword64", 0x0049f510, "thiscall", []),
    Spec("GetMemberByte189", 0x00414030, "thiscall", [], eax_mask=0xFF),
    Spec("Folded_GetMember4", 0x00618250, "thiscall", []),
    Spec("GetMemberDword10", 0x0049f4d0, "thiscall", []),
    Spec("GetMemberDword14", 0x0049f590, "thiscall", []),
    Spec("GetMemberDword5C", 0x0049f350, "thiscall", []),
    Spec("GetMemberDword70", 0x0049dec0, "thiscall", []),
    Spec("GetMemberByte68", 0x0049f580, "thiscall", [], eax_mask=0xFF),
    # The three outputs: scratch slots, sometimes the same slot twice.
    Spec("DirkPlayer_SavedValues", 0x0049fed0, "thiscall",
         [scratch(0), lambda rng, pool: WORLD_BASE + SCRATCH + rng.choice([0, 0x1000]),
          lambda rng, pool: WORLD_BASE + SCRATCH + rng.choice([0x1000, 0x2000])]),
]


# -- final round s3: forwarding thunks (forwarding_thunks.cpp). Each adjusts
# ECX and jumps to a function that is probed here (recorded with ECX and its
# stack arguments, a random EAX returned; naked copies since wip/l3, ECX,
# EDX and the flags compared after the call too): the vtordisp thunks (sub ecx,
# [ecx-8]) to a deleting destructor (flags) ret 4, ECX pointing into scratch
# so that the vtordisp before it is random world data; the adjustor thunks
# (add ecx, 4) and the plain jumps to functions without stack arguments. --
FORWARDING_VTORDISP = (
    ("CConsoleThread_DeletingDestructorThunk", 0x0040a810, 0x0040a820),
    ("CFTPThread_DeletingDestructorThunk", 0x00466230, 0x00466240),
    ("CGameApp_DeletingDestructorThunk", 0x005b8750, 0x005b8760),
    ("CGameAppDraw_DeletingDestructorThunk", 0x005b8820, 0x005b8830),
    ("DirectXApplication_DeletingDestructorThunk", 0x005b90f0, 0x005b9100),
    ("CHelperThread_DeletingDestructorThunk", 0x005e1680, 0x005e1690),
    ("Win32Application_DeletingDestructorThunk", 0x00610190, 0x006101a0),
    ("CMessagedThread_DeletingDestructorThunk", 0x00610200, 0x00610210),
    ("CWindowedApp_DeletingDestructorThunk", 0x006102a0, 0x006102b0),
)
FORWARDING_NO_ARGUMENTS = (
    ("Win32Handle_DestroyMemberAt4", 0x004a5b40, 0x0060beb0),
    ("SoundEffectList_DestroyBufferAt4", 0x005c3730, 0x005c1fe0),
    ("Lobby_GetMemberOfPartAt4", 0x00601500, 0x00618250),
    ("Lobby_DestroyMessageBlockAt4", 0x0060b2d0, 0x006014b0),
    ("CNetBounceThread_OnStart", 0x0046f6a0, 0x0046a090),
    ("CLandscapeSurface_RestoreIfLost", 0x0054cbc0, 0x005bfb80),
)


def vtordisp_this(rng, pool):
    return WORLD_BASE + SCRATCH + 8 + 4 * rng.randrange(16)


SPECS += [Spec(_ours, _address, "fastcall", [vtordisp_this, anything, anything],
               callees={_target: (1, "thiscall", "probe")}, out_registers=("ecx", "edx", "eflags"))
          for _ours, _address, _target in FORWARDING_VTORDISP]
SPECS += [Spec(_ours, _address, "thiscall", [], callees={_target: (0, "thiscall", "probe")}, out_registers=("ecx", "edx", "eflags"))
          for _ours, _address, _target in FORWARDING_NO_ARGUMENTS]

# -- final round s3: framework functions that return a constant, g_app or
# nothing (framework_constant_slots.cpp, naked copies since wip/l3): all of
# EAX compared (an empty `ret N` leaves it), and ECX, EDX and the flags. --
FRAMEWORK_CONSTANTS = (
    ("CMessageQueue_vf02", 0x0041abd0, 3),
    ("CGameMainWindow_OnEraseBackground", 0x005b5de0, 2),
    ("CThread_IsMessagedThread", 0x00610310, 0),
    ("CMessagedThread_IsMessagedThread", 0x00466200, 0),
)
SPECS += [Spec(_ours, _address, "thiscall", [anything] * _count, out_registers=("ecx", "edx", "eflags"))
          for _ours, _address, _count in FRAMEWORK_CONSTANTS]
SPECS += [
    Spec("GetApp", 0x0053ba50, "cdecl", [],
         globals=lambda rng, pool, args: [(0x007e9168, rng.choice([0, rng.getrandbits(32)]), 4)],
         out_registers=("ecx", "edx", "eflags")),
]


# -- wip/ui-gdi: GameConfig members (game_config.cpp). `this` is the world
# (thiscall), the outputs in CONFIG_OUT; the start map string at +0x15c. --
CONFIG_OUT = 0x1f48000
CONFIG_TEXT = 0x1f48800


def config_mission(rng, pool):
    return rng.getrandbits(32) if rng.random() < 0.2 else rng.randint(-3, 52) & 0xFFFFFFFF


def config_start_map(rng, pool, args):
    fields, _ = string_fields(rng, 0x15c, CONFIG_TEXT)
    return fields


def config_kind(rng, pool):
    return rng.getrandbits(32) if rng.random() < 0.1 else rng.randint(-1, 18) & 0xFFFFFFFF


def config_group61(rng, pool, args):
    return [(0x7a7af0 + 0x159, rng.choice([0, 0, 1, 0x80]), 1)]


SPECS += [
    Spec("GameConfig_LobbyValue68", 0x00413b60, "thiscall", []),
    Spec("GameConfig_SetLobbyValue68", 0x00413b70, "thiscall", [anything], eax_mask=0),
    # The two outputs: sometimes the same address.
    Spec("GameConfig_GetLobbyPair148", 0x00413b80, "thiscall",
         [one_of(WORLD_BASE + CONFIG_OUT), one_of(WORLD_BASE + CONFIG_OUT, WORLD_BASE + CONFIG_OUT + 4)]),
    Spec("GameConfig_SetLobbyPair148", 0x00413ba0, "thiscall", [anything, anything], eax_mask=0),
    Spec("GameConfig_HasMissionCD", 0x00413bc0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_HasAmazons", 0x00413bd0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_GfxGroup61", 0x00413be0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_CampaignMissionCD", 0x00413bf0, "thiscall", [config_mission]),
    # The copy goes to a separate string or (rarely) to the config's own.
    # Dead: 0x413c4f (a length above npos), and in the copy-to-itself case
    # (whose fields are cleared first, so the length is 0) the _Xran call
    # 0x413c60 and the erase 0x413c7b / 0x413ca2.
    Spec("GameConfig_StartMap", 0x00413c20, "thiscall",
         [lambda rng, pool: WORLD_BASE + (0x15c if rng.random() < 0.1 else CONFIG_OUT + 4 * rng.randrange(8))],
         presets=config_start_map, globals=null_string_count,
         exempt_blocks=(0x00413c4f, 0x00413c60, 0x00413c7b, 0x00413ca2)),
    Spec("GameConfig_ClearStartMap", 0x00413d50, "thiscall", [], presets=config_start_map),
    Spec("GameConfig_PathIndexForFileKind", 0x00414050, "thiscall", [config_kind], globals=config_group61,
         callees={0x006119b0: (1, "thiscall", "throw")}),  # Win32::ThrowAssertmentFailed
]


def config_serial(rng, pool, args):
    fields, _ = string_fields(rng, 0x04, CONFIG_TEXT)
    return fields


def config_path(rng, pool, args):
    """The path string PathString(out, index) copies (index 5 and above: +0x110)."""
    index = args[1]
    fields, _ = string_fields(rng, 0xc0 + 0x10 * min(index, 5), CONFIG_TEXT)
    return fields


def config_path_out(rng, pool):
    return WORLD_BASE + CONFIG_OUT + 4 * rng.randrange(8)


def config_path_index(rng, pool):
    return rng.getrandbits(32) if rng.random() < 0.1 else rng.randrange(7)


CONFIG_SERIAL_TEXT = 0x1f48c00
CONFIG_SERIAL_CHARS = b"0123456789" * 4 + b"--- ABCxyz\xe4\xfc\x80\xff"


def config_serial_text(rng, pool, args):
    """A serial-like text at CONFIG_SERIAL_TEXT: digits only, or digits with
    separators, letters and high characters."""
    length = rng.randrange(30)
    digits = rng.random() < 0.35
    text = bytes(rng.choice(b"0123456789" if digits else CONFIG_SERIAL_CHARS) for _ in range(length))
    return [(CONFIG_SERIAL_TEXT + i, c, 1) for i, c in enumerate(text + b"\0")]


SPECS += [
    # Dead as in GameConfig_StartMap (the same inlined copy).
    Spec("GameConfig_SerialNumber", 0x00411a90, "thiscall",
         [lambda rng, pool: WORLD_BASE + (0x04 if rng.random() < 0.1 else CONFIG_OUT + 4 * rng.randrange(8))],
         presets=config_serial, globals=null_string_count,
         exempt_blocks=(0x00411abc, 0x00411acd, 0x00411ae8, 0x00411b0f)),
    Spec("GameConfig_PathString", 0x00412b00, "thiscall", [config_path_out, config_path_index],
         presets=config_path, globals=null_string_count),
    Spec("GameConfig_SerialCheckDigit", 0x00411fd0, "thiscall", [one_of(WORLD_BASE + CONFIG_SERIAL_TEXT)],
         presets=config_serial_text),
]


# -- wip/ui-gdi: GameConfig field accessors (game_config_fields.cpp); `this` is the world. --
SPECS += [
    Spec("GameConfig_Dword28", 0x004120a0, "thiscall", []),
    Spec("GameConfig_ScrollMode", 0x00412310, "thiscall", []),
    Spec("GameConfig_ScrollSpeed", 0x00412320, "thiscall", []),
    Spec("GameConfig_BuildHelp", 0x00412330, "thiscall", []),
    Spec("GameConfig_ColorBits", 0x00412370, "thiscall", []),
    Spec("GetMemberDword84", 0x00412340, "thiscall", []),
    Spec("GetMemberDword8C", 0x00412350, "thiscall", []),
    Spec("GetMemberDword90", 0x00412360, "thiscall", []),
    Spec("GameConfig_SetDword28", 0x004120b0, "thiscall", [anything], eax_mask=0),
    Spec("GameConfig_SetDword2C", 0x004120c0, "thiscall", [anything], eax_mask=0),
    Spec("GameConfig_HasDirectDraw", 0x004120d0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_HasDirectInput", 0x004120f0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte39", 0x00412100, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte24", 0x00412270, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte58", 0x00412290, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte59", 0x004122a0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte5A", 0x004122b0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte5B", 0x004122c0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte5C", 0x004122e0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte5D", 0x004122d0, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte5E", 0x00412810, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte5F", 0x00412820, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte6C", 0x00412800, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_Byte15A", 0x00414020, "thiscall", [], eax_mask=0xFF),
    Spec("GameConfig_SetByte24", 0x00412280, "thiscall", [anything], eax_mask=0),
    Spec("GameConfig_SetByte5C", 0x004122f0, "thiscall", [anything], eax_mask=0xFF),
    Spec("GameConfig_SetByte189", 0x00414040, "thiscall", [anything], eax_mask=0),
    Spec("GameConfig_Object3C", 0x00412110, "thiscall", []),
    Spec("GameConfig_String14", 0x00412120, "thiscall", []),
    Spec("GameConfig_HasDirectPlay", 0x004120e0, "thiscall", []),
    Spec("GameConfig_FontSize", 0x004131a0, "thiscall", []),
    # FindCD probed: recorded with the value its pointer argument (the
    # function's own stack copy) points to.
    Spec("GameConfig_FindCDByValue", 0x004131b0, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, 2, 3, 4, 5, 0xFFFFFFFF, 0xFFFFFFFE, 0xFFFFFFFD, rng.getrandbits(32)])],
         callees={0x004131d0: (1, "thiscall", "probe", None,
                               lambda m, ecx, args: (bytes(m.guest_read(args[0], 4)),))}),
]


# -- session 55 round 2 (gfx-open): Win32::CFile, Win32::CFileMapping and
# Win32::DetachMemory (win32_mapping.cpp, win32_detach.cpp) -------------
#
# The object is at world 0 (CFile: CWin32Handle layout; CFileMapping: the
# handle, the file at +0xc, the view list at +0x10). The Windows calls are
# API probes (emu.API_HANDLERS: results fixed by the case and the call's
# position, failures included). Win32::ThrowWin32Error 0x610de0 and
# ThrowHResult 0x611050 never return: probed as throwers (the run ends
# there, compared with ECX = the expression, EDX = the file, line, error
# and the message string's 16 bytes, whose buffer is on each frame's own
# stack). CFileNotFound's constructor 0x611db0 is probed (it builds a
# message string: not needed to show the thrower's own logic); the
# _CxxThrowException after it ends the run. The blocks after a thrower
# call are the original's never-reached clean-up of the message string.

MAPPING_FILE = SCRATCH + 8 * SCRATCH_SLOT_BYTES       # a fake CFile (vtable FAKE_VTABLE)
MAPPING_VIEWS = SCRATCH + 9 * SCRATCH_SLOT_BYTES      # the view list's entries
WIN32_TEXT = SCRATCH + 10 * SCRATCH_SLOT_BYTES        # a file name
WIN32_OUT = SCRATCH + 11 * SCRATCH_SLOT_BYTES         # out-parameters (done, high)
DETACH_AREA_LOW = 0x01E00000                          # emu.DETACH_LOW


def thrower_record(machine, ecx, args):
    """ECX, EDX, line, code and the message string's bytes."""
    from unicorn.x86_const import UC_X86_REG_EDX
    message = machine.guest_read(args[-1], 16) if args[-1] else None
    return (ecx, machine.uc.reg_read(UC_X86_REG_EDX), *args[:-1], message)


def file_not_found_record(machine, ecx, args):
    text = machine.guest_read(args[0], 64).split(b"\0")[0] if args[0] else None
    return (text, args[1])


WIN32_THROWERS = {
    0x00610de0: (3, "thiscall", "throw", None, thrower_record),   # ThrowWin32Error(line, error, &message)
    0x00611050: (3, "thiscall", "throw", None, thrower_record),   # ThrowHResult(line, hr, &message)
    0x00611db0: (2, "thiscall", "this", None, file_not_found_record),  # CFileNotFound(name, 1)
}


def win32_text(rng, pool, args):
    """A short file name at WIN32_TEXT."""
    text = rng.choice([b"Gfx\\siedler3_00.f8007e01f.dat", b"x", b"", b"..\\Snd\\Siedler3_00.dat"])
    return [(WIN32_TEXT + i, b, 1) for i, b in enumerate(text + b"\0")]


def name_or_null(rng, pool):
    return 0 if rng.random() < 0.15 else WORLD_BASE + WIN32_TEXT


def out_or_null(rng, pool):
    return 0 if rng.random() < 0.4 else WORLD_BASE + WIN32_OUT


def mapping_world(rng, pool, args):
    """A CFileMapping at world 0: a fake file or none, and a view list with
    entries at MAPPING_VIEWS (length sometimes negative or at capacity,
    growth sometimes 0; vtable the real WCValOrderedVector<void*> one, whose
    find (slot 3) runs)."""
    fields = win32_text(rng, pool, args)
    fields.append((0x0c, 0 if rng.random() < 0.3 else WORLD_BASE + MAPPING_FILE, 4))
    fields.append((MAPPING_FILE, FAKE_VTABLE, 4))
    capacity = rng.choice([0, 1, 2, 5, 10, 10])
    length = rng.choice([0, capacity, capacity, rng.randint(0, max(capacity, 1)), -rng.randint(1, 3)])
    if rng.random() < 0.05:
        capacity = length = 0xFFFFFFFE  # full; capacity + grow wraps: the length is clamped
    fields += [(0x10, 0x65D9D0, 4), (0x18, WORLD_BASE + MAPPING_VIEWS, 4), (0x1c, capacity, 4),
               (0x20, rng.choice([length, rng.getrandbits(32)]) & 0xFFFFFFFF, 4), (0x24, length & 0xFFFFFFFF, 4),
               (0x28, rng.choice([5, 5, 0, 1]), 4)]
    view_pool = [0x10000, 0x20000, 0x30000, 0x40000]
    for i in range(12):
        fields.append((MAPPING_VIEWS + 4 * i, rng.choice(view_pool), 4))
    return fields


def view_arg(rng, pool):
    return rng.choice([0x10000, 0x20000, 0x30000, 0x40000, rng.getrandbits(32)])


def detach_start(rng, pool):
    return WORLD_BASE + DETACH_AREA_LOW + rng.randrange(0x30000)


def detach_size(rng, pool):
    return rng.choice([0, rng.randrange(0x100), rng.randrange(0x8000), rng.randrange(0x30000),
                       rng.getrandbits(32)])


def detach_globals(rng, pool, args):
    return [(0x007E9220, rng.choice([0, 0, 0x1000, 0x800]), 4)]  # g_detachPageSize


# Never reached (exempt below): the clean-up of the message string after
# the thrower call (it never returns), and the frees of the temporaries the
# message is built from, which hold "" and never get a buffer. MapView's
# 0x61a9f7 (the shift loop of insertAt) needs index <= length - 2 with
# index = 0, which only happens with a negative length: dead.
CLEANUP_WIN32_CFILEMAPPING_MAPVIEW = (0x61a911, 0x61a930, 0x61a932, 0x61a936, 0x61a960, 0x61a96c, 0x61a9f7)
CLEANUP_WIN32_CFILEMAPPING_CREATE = (0x61a63b, 0x61a645, 0x61a649, 0x61a64f, 0x61a6a6, 0x61a6bc, 0x61a6c3, 0x61a6c8, 0x61a6f2, 0x61a6fa, 0x61a6fc, 0x61a700, 0x61a726, 0x61a732, 0x61a738, 0x61a744, 0x61a74e, 0x61a752, 0x61a758, 0x61a761)
CLEANUP_WIN32_CFILE_GETSIZE = (0x61a1b5, 0x61a1d4, 0x61a1d6, 0x61a1da, 0x61a204, 0x61a20e, 0x61a318, 0x61a337, 0x61a339, 0x61a33d, 0x61a367, 0x61a371, 0x61a37f)
CLEANUP_WIN32_CFILE_SEEK = (0x619e8f, 0x619eae, 0x619eb0, 0x619eb4, 0x619ede, 0x619ee8, 0x619ff2, 0x61a011, 0x61a013, 0x61a017, 0x61a041, 0x61a04b, 0x61a059)
CLEANUP_WIN32_CFILE_WRITE = (0x619c06, 0x619c10, 0x619c14, 0x619c1a, 0x619c6e, 0x619c85, 0x619c8c, 0x619c91, 0x619cb9, 0x619cc1, 0x619cc3, 0x619cc7, 0x619ced, 0x619cf9, 0x619cfd, 0x619d02, 0x619d0c, 0x619d10, 0x619d28)
CLEANUP_WIN32_CFILE_READ = (0x6199c6, 0x6199d0, 0x6199d4, 0x6199da, 0x619a2e, 0x619a45, 0x619a4c, 0x619a51, 0x619a79, 0x619a81, 0x619a83, 0x619a87, 0x619aad, 0x619ab9, 0x619abd, 0x619ac2, 0x619acc, 0x619ad0, 0x619ae8)
CLEANUP_WIN32_CFILE_OPEN = (0x619774, 0x61977e, 0x619782, 0x619788, 0x6197d8, 0x6197ee, 0x6197f5, 0x6197fa, 0x619822, 0x61982a, 0x61982c, 0x619830, 0x619856, 0x619862, 0x619868, 0x619874, 0x61987e, 0x619882, 0x619888, 0x619891)

SPECS += [
    Spec("Win32_CFile_Open", 0x00619610, "thiscall",
         [name_or_null, anything, anything, anything, anything, anything, anything],
         presets=win32_text, callees=WIN32_THROWERS, new_fails=0.1, new_fails_size=0x28,
         exempt_blocks=CLEANUP_WIN32_CFILE_OPEN),
    Spec("Win32_CFile_Read", 0x006198d0, "thiscall", [anything, anything, out_or_null, anything],
         callees=WIN32_THROWERS,
         exempt_blocks=CLEANUP_WIN32_CFILE_READ),
    Spec("Win32_CFile_Write", 0x00619b10, "thiscall", [anything, anything, out_or_null, anything],
         callees=WIN32_THROWERS,
         exempt_blocks=CLEANUP_WIN32_CFILE_WRITE),
    Spec("Win32_CFile_Seek", 0x00619d50, "thiscall", [anything, out_or_null, anything],
         callees=WIN32_THROWERS,
         exempt_blocks=CLEANUP_WIN32_CFILE_SEEK),
    Spec("Win32_CFile_GetSize", 0x0061a080, "thiscall", [out_or_null], callees=WIN32_THROWERS,
         exempt_blocks=CLEANUP_WIN32_CFILE_GETSIZE),
    Spec("Win32_CFileMapping_Construct", 0x0061a3a0, "thiscall", [], new_fails=0.2),
    Spec("Win32_CFileMapping_Destroy", 0x0061a460, "thiscall", [], presets=mapping_world,
         virtuals={0x00: 1}, exempt_blocks=(0x0061a4de,), eax_mask=0),  # data was just set to 0: base destructor's delete
    Spec("Win32_CFileMapping_DeletingDestroy", 0x0061a440, "thiscall", [anything], presets=mapping_world,
         virtuals={0x00: 1}),
    Spec("Win32_CFileMapping_Close", 0x0061a7a0, "thiscall", [], presets=mapping_world, virtuals={0x00: 1}),
    Spec("Win32_CFileMapping_Create", 0x0061a520, "thiscall",
         [one_of(0, 0, WORLD_BASE + MAPPING_FILE), anything, anything, anything, anything, name_or_null],
         presets=mapping_world, callees=WIN32_THROWERS,
         exempt_blocks=CLEANUP_WIN32_CFILEMAPPING_CREATE),
    Spec("Win32_CFileMapping_MapView", 0x0061a7d0, "thiscall", [anything, anything, anything, anything],
         presets=mapping_world, callees=WIN32_THROWERS,
         exempt_blocks=CLEANUP_WIN32_CFILEMAPPING_MAPVIEW),
    Spec("Win32_CFileMapping_UnmapView", 0x0061aa40, "thiscall", [view_arg], presets=mapping_world),
    Spec("Win32_DetachMemory", 0x0061ab60, "fastcall", [detach_start, detach_size], globals=detach_globals,
         callees=WIN32_THROWERS, exempt_blocks=(0x0061b111,)),  # the message's _Tidy after a thrower
]


# -- session 56 (wip/sound): the DirectSound wrappers (directx_sound.cpp) ---
#
# The object under test sits at world 0. COM interfaces point at
# FAKE_VTABLE (COM slots at their byte offsets, "com" virtuals); the game
# objects' own vtables point at FAKE_VTABLE + DS_GAME_SLOTS, so their
# thiscall slots (0x200 + 4 * slot) don't collide with the COM ones.
# g_directSound (0x7e8c0c) points at a fake game object whose +4 is the
# fake IDirectSound. CheckDSResult's exception constructor 0x5c15d0 is
# probed (it builds the message strings; the thrown object is compared as
# the constructor's `this`). GetProcAddress (emu.py) returns the probe of
# slot DS_PROC_SLOT, so Connect's call of DirectSoundCreate is a virtual.

DS_GAME_SLOTS = 0x200
DS_PROC_SLOT = 0x3F0                            # emu.PROC_SLOT
DS_IFACE = SCRATCH + 40 * SCRATCH_SLOT_BYTES   # fake COM interfaces (vtable FAKE_VTABLE), 0x10 apart
DS_GAME = SCRATCH + 41 * SCRATCH_SLOT_BYTES    # the fake g_directSound object
DS_OTHER = SCRATCH + 42 * SCRATCH_SLOT_BYTES   # a second buffer object (copy, assign)
DS_DESC = SCRATCH + 43 * SCRATCH_SLOT_BYTES    # a DSBUFFERDESC
DS_FORMAT = SCRATCH + 44 * SCRATCH_SLOT_BYTES  # a WAVEFORMATEX
DS_GLOBAL = 0x007E8C0C                         # g_directSound

DS_CODES = (0x88780096, 0x88780078, 0x8878000A, 0x80004005, 0x88780064, 0x80070057, 0x8007000E, 1)


def ds_hresult(h):
    """DS_OK half the time, else a DirectSound error (DSERR_BUFFERLOST
    first), a success code or a random value."""
    if h & 1:
        return 0
    choice = (h >> 1) % 10
    if choice < len(DS_CODES):
        return DS_CODES[choice]
    return (h >> 8) & 0xFFFFFFFF


def ds_hr_arg(rng, pool):
    return rng.choice((0, 0, 0) + DS_CODES) if rng.random() < 0.85 else rng.getrandbits(32)


def ds_write_out(index, value, always=False):
    """Virtual effect: writes value(h) to the pointer argument `index`
    (when given), but not always (the callers' uninitialized locals)."""
    def effect(machine, ecx, args, h):
        if args[index] != 0 and (always or h & 3):
            machine.guest_write(args[index], struct.pack("<I", value(h)))
    return effect


def ds_new_buffer(h):
    return WORLD_BASE + DS_IFACE + 0x10 * ((h >> 8) & 3)


def ds_world(null_iface=0.2):
    """The object at world 0: game vtable, interface (or null), flags; the
    other buffer object, g_directSound's object, the fake interfaces and a
    buffer description."""
    def presets(rng, pool, args):
        iface = 0 if rng.random() < null_iface else WORLD_BASE + DS_IFACE
        other = 0 if rng.random() < 0.3 else WORLD_BASE + DS_IFACE
        fields = [(0, FAKE_VTABLE + DS_GAME_SLOTS, 4), (4, iface, 4),
                  (DS_OTHER, rng.getrandbits(32), 4), (DS_OTHER + 4, other, 4),
                  (DS_GAME, FAKE_VTABLE + DS_GAME_SLOTS, 4), (DS_GAME + 4, WORLD_BASE + DS_IFACE, 4),
                  (DS_DESC, 0x14, 4), (DS_DESC + 4, rng.choice([0, rng.getrandbits(32)]), 4),
                  (DS_DESC + 16, rng.choice([0, WORLD_BASE + DS_FORMAT]), 4)]
        fields += [(DS_IFACE + 0x10 * k, FAKE_VTABLE, 4) for k in range(4)]
        return fields
    return presets


def ds_globals(rng, pool, args):
    return [(DS_GLOBAL, WORLD_BASE + DS_GAME, 4)]


DS_THROWERS = {0x005c15d0: (3, "thiscall", "this")}  # CDirectSoundException(hr, where, 1)
DS_RELEASE = {0x08: (1, {}, {"com": True})}
DS_ADDREF = {0x04: (1, {}, {"com": True})}
DS_GAME_VIRTUALS = {DS_GAME_SLOTS + 0x04: 0, DS_GAME_SLOTS + 0x08: 0, DS_GAME_SLOTS + 0x0c: 0}


def ds_com(offset, count, pointers=None):
    """A COM method returning an HRESULT, plus the game objects' slots."""
    v = dict(DS_GAME_VIRTUALS)
    v[offset] = (count, pointers or {}, {"com": True, "returns": ds_hresult})
    return v


SPECS += [
    Spec("DirectX_DSErrorText", 0x005c1c10, "fastcall", [ds_hr_arg]),
    Spec("DirectX_CheckDSResult", 0x005c1c40, "thiscall", [ds_hr_arg, anything], callees=DS_THROWERS,
         new_fails=0.1, new_fails_size=0x20),
    Spec("DirectX_CDirectSound_Construct", 0x005c1cc0, "thiscall", []),
    Spec("DirectX_CDirectSound_Destroy", 0x005c1d00, "thiscall", [], presets=ds_world(0.3),
         virtuals=DS_RELEASE, eax_mask=0),
    Spec("DirectX_CDirectSound_DeletingDestroy", 0x005c1ce0, "thiscall", [anything], presets=ds_world(0.3),
         virtuals=DS_RELEASE),
    Spec("DirectX_CDirectSound_Connect", 0x005c1d20, "thiscall", [one_of(0, WORLD_BASE + DS_FORMAT)],
         presets=ds_world(), callees=DS_THROWERS, new_fails=0.05, new_fails_size=0x20,
         virtuals={DS_PROC_SLOT: (3, {1: 4}, {"com": True, "returns": ds_hresult})},
         virtual_effects={DS_PROC_SLOT: ds_write_out(1, lambda h: WORLD_BASE + DS_IFACE)}),
    Spec("DirectX_CDirectSound_Disconnect", 0x005c1da0, "thiscall", [], presets=ds_world(0),
         virtuals={**DS_GAME_VIRTUALS, **DS_RELEASE}, eax_mask=0),
    Spec("DirectX_CDirectSound_DSDuplicateSoundBuffer", 0x005c1f40, "thiscall", [anything, anything],
         presets=ds_world(0), callees=DS_THROWERS, virtuals=ds_com(0x14, 3)),
    Spec("DirectX_CDirectSoundBuffer_Release", 0x005c2030, "thiscall", [], presets=ds_world(0),
         virtuals=DS_RELEASE),
    Spec("DirectX_CDirectSoundBuffer_Destroy", 0x005c1fe0, "thiscall", [], presets=ds_world(0.3),
         virtuals=DS_RELEASE, eax_mask=0),
    Spec("DirectX_CDirectSoundBuffer_DeletingDestroy", 0x005c1f90, "thiscall", [anything], presets=ds_world(0.3),
         virtuals=DS_RELEASE),
    Spec("DirectX_CPrimaryBuffer_DeletingDestroy", 0x005c21a0, "thiscall", [anything], presets=ds_world(0.3),
         virtuals=DS_RELEASE),
    Spec("DirectX_CDirectSoundBuffer_CopyConstruct", 0x005c1fb0, "thiscall", [one_of(WORLD_BASE + DS_OTHER)],
         presets=ds_world(), virtuals=DS_ADDREF),
    Spec("DirectX_CDirectSoundBuffer_Assign", 0x005c2120, "thiscall",
         [one_of(WORLD_BASE + DS_OTHER, WORLD_BASE + DS_OTHER, WORLD_BASE)], presets=ds_world(), virtuals=DS_ADDREF),
    Spec("DirectX_CDirectSoundBuffer_CheckResult", 0x005c2000, "thiscall", [ds_hr_arg, anything],
         presets=ds_world(), callees=DS_THROWERS, virtuals=DS_GAME_VIRTUALS),
    Spec("DirectX_CDirectSoundBuffer_SetCreateFlags", 0x005c2050, "thiscall", [anything], eax_mask=0),
    Spec("DirectX_CDirectSoundBuffer_DSCreateSoundBuffer", 0x005c2060, "thiscall", [one_of(WORLD_BASE + DS_DESC)],
         presets=ds_world(), globals=ds_globals, callees=DS_THROWERS, virtuals=ds_com(0x0c, 4, {2: 4}),
         virtual_effects={0x0c: ds_write_out(2, ds_new_buffer)}),
    Spec("DirectX_CDirectSoundBuffer_DSGetStatus", 0x005c20b0, "thiscall", [], presets=ds_world(0),
         callees=DS_THROWERS, virtuals=ds_com(0x24, 2, {1: 4}),
         virtual_effects={0x24: ds_write_out(1, lambda h: (h >> 8) & 0xF)}),
    Spec("DirectX_CDirectSoundBuffer_RestoreAll", 0x005c20f0, "thiscall", [], presets=ds_world(),
         globals=ds_globals, virtuals=DS_GAME_VIRTUALS,
         exempt_blocks=(0x5c20fb,)),  # the nop padding after its tail jump
    Spec("DirectX_CDirectSoundBuffer_DSRestore", 0x005c2100, "thiscall", [], presets=ds_world(0),
         callees=DS_THROWERS, virtuals=ds_com(0x50, 1)),
    Spec("DirectX_CDirectSoundBuffer_DSGetVolume", 0x005c2150, "thiscall", [anything], presets=ds_world(0),
         callees=DS_THROWERS, virtuals=ds_com(0x18, 2)),
    Spec("DirectX_CPrimaryBuffer_Construct", 0x005c2180, "thiscall", []),
    # Create's out local starts as the address of its own stack temporary
    # (DSCreateSoundBuffer's argument slot): different in any two
    # implementations, so it is not recorded and the fake always writes it,
    # as DirectSound does on success (the standalone DSCreateSoundBuffer
    # spec covers the not-written case).
    Spec("DirectX_CPrimaryBuffer_Create", 0x005c21c0, "thiscall", [], presets=ds_world(),
         globals=ds_globals, callees=DS_THROWERS, virtuals=ds_com(0x0c, 4, {1: 0x14, 2: ()}),
         virtual_effects={0x0c: ds_write_out(2, ds_new_buffer, always=True)}),
    Spec("DirectX_CSecondaryBuffer_Construct", 0x005c2200, "thiscall", []),
    Spec("DirectX_CSecondaryBuffer_Create", 0x005c2220, "thiscall", [one_of(0, WORLD_BASE + DS_FORMAT), anything],
         presets=ds_world(), globals=ds_globals, callees=DS_THROWERS,
         virtuals=ds_com(0x0c, 4, {1: 0x14, 2: ()}),
         virtual_effects={0x0c: ds_write_out(2, ds_new_buffer, always=True)}),
    Spec("DirectX_CSoundEffectBuffer_Construct", 0x005c28b0, "thiscall", [anything]),
]


# App::WaitTime (wait_times.cpp, session 57): kinds 0..8, the -debug
# switch (0x7e916c) zero or not.
SPECS += [
    Spec("App_WaitTime", 0x0040d0e0, "fastcall", [below(9), anything],
         globals=lambda rng, pool, args: [(0x7e916c, rng.choice([0, 0, 1, 0x100]), 4)]),
]


# -- session 57 (wip/sound-fx): the sound files and the DirectSound exception
# (directx_sound_files.cpp) ---------------------------------------------------
#
# Objects at world offset 0. CSoundFile's name is a copy of the string in
# scratch slot 0 (string_world; sometimes its own member at +4, the
# self-assignment path). CMemorySoundFile gets a WAVEFORMATEX in SFX_FORMAT;
# Read reads from SFX_DATA into SFX_OUT.

SFX_FORMAT = SCRATCH + 80 * SCRATCH_SLOT_BYTES
SFX_DATA = SCRATCH + 81 * SCRATCH_SLOT_BYTES
SFX_OUT = SCRATCH + 82 * SCRATCH_SLOT_BYTES


def sfx_name_ptr(rng, pool) -> int:
    return WORLD_BASE + 4 if rng.random() < 0.1 else STRING_OTHER_PTR


def sfx_format(rng, pool, args):
    """A WAVEFORMATEX: mostly 8- or 16-bit, rates around 22,050 Hz."""
    fields = [(SFX_FORMAT + k, rng.getrandbits(8), 1) for k in range(0x12)]
    fields.append((SFX_FORMAT + 4, rng.choice([22050, 22049, 22051, 44100, 11025, rng.getrandbits(32)]), 4))
    fields.append((SFX_FORMAT + 0xE, rng.choice([16, 16, 8, 24, rng.getrandbits(16)]), 2))
    return fields


def sfx_mode(rng, pool) -> int:
    return rng.choice([1, 2, 4, 4, 2, 0, 3, rng.getrandbits(32)])


def sfx_read_file(rng, pool, args):
    """A CMemorySoundFile reading SFX_DATA from a small position."""
    return [(0x28, WORLD_BASE + SFX_DATA, 4), (0x30, rng.randrange(0x40), 4),
            (0x34, rng.choice([1, 2, 4, 1, 2, 4, 0, 3, rng.getrandbits(32)]), 4)]


def sfx_exception(rng, pool, args):
    """A CDirectSoundException: its code and the call's name (or null)."""
    fields = string_world(rng, pool, args)
    fields.append((0x18, rng.choice(DS_CODES + (0, 0, rng.getrandbits(32))), 4))
    fields.append((0x1C, rng.choice([0, STRING_TEXT_PTR, STRING_TEXT_PTR]), 4))
    return fields


SPECS += [
    # Dead: 0x5c229e caps a length above 0xFFFFFFFF; 0x5c22af, 0x5c22ca and
    # 0x5c22f2 are the _Xran, erase-memmove and _Eos of the inlined
    # self-assignment, whose length the constructor has just set to 0 (as in
    # Win32_CException_Construct); 0x5c237c reads the static empty string
    # for a source without buffer but with a length, which string_fields
    # makes only as an over-long string (an invalid case: it faults).
    Spec("DirectX_CSoundFile_Construct", 0x005c2270, "thiscall", [sfx_name_ptr], presets=string_world,
         exempt_blocks=(0x005c229e, 0x005c22af, 0x005c22ca, 0x005c22f2, 0x005c237c)),
    # Dead: 0x5c2492 is the _Eos after erase(0, npos) (the new length is 0,
    # for which _Grow returns false); 0x5c24b3 decrements the count of a
    # buffer that the split before has just made unshared.
    Spec("DirectX_CSoundFile_Destroy", 0x005c23d0, "thiscall", [], eax_mask=0, presets=member_strings((0x04,)),
         exempt_blocks=(0x005c2492, 0x005c24b3)),
    # ignore_bytes: the name's allocator byte (+4) is the low byte of the
    # address of the constructor's own temporary (CSoundFile's copy takes it
    # from its argument's slot); never read. Dead: 0x5c25c6 deletes the
    # first temporary's buffer, which the name always shares by then (count
    # >= 1); 0x5c266b is the _Eos after erase(0, npos) (see above); 0x5c2689
    # / 0x5c268d test and decrement the count of the name's buffer after the
    # split made it unshared.
    Spec("DirectX_CMemorySoundFile_Construct", 0x005c24e0, "thiscall",
         [one_of(WORLD_BASE + SFX_FORMAT), anything, anything, sfx_mode], presets=sfx_format,
         ignore_bytes=(0x04,), exempt_blocks=(0x005c25c6, 0x005c266b, 0x005c2689, 0x005c268d)),
    Spec("DirectX_CMemorySoundFile_Rewind", 0x005c27b0, "thiscall", [], eax_mask=0),
    Spec("DirectX_CMemorySoundFile_GetFormat", 0x005c27c0, "thiscall",
         [one_of(WORLD_BASE + SFX_OUT), one_of(WORLD_BASE + SFX_OUT + 0x20)]),
    Spec("DirectX_CMemorySoundFile_Read", 0x005c2800, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, 2, 3, 4, 5, rng.randrange(0x100)]), one_of(WORLD_BASE + SFX_OUT)],
         presets=sfx_read_file),
    # Dead: 0x5c16f8 / 0x5c1722 erase the message "" (length 0: no memmove,
    # _Grow(0) false); 0x5c1776 / 0x5c177a split the description, whose
    # buffer is unshared (Describe frees the temporary it was copied from);
    # 0x5c17d7 is the _Eos after its erase(0, npos).
    Spec("DirectX_CDirectSoundException_Construct", 0x005c15d0, "thiscall",
         [lambda rng, pool: rng.choice(DS_CODES + (0, rng.getrandbits(32))), text_or_null, mostly_derived],
         presets=string_world, exempt_blocks=(0x005c16f8, 0x005c1722, 0x005c1776, 0x005c177a, 0x005c17d7)),
    # ignore_bytes: the result's allocator byte comes from an uninitialized
    # local of the original (never read), as in Win32_CAssertmentFailed_Describe.
    Spec("DirectX_CDirectSoundException_Describe", 0x005c1930, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=sfx_exception, ignore_bytes=(STRING_RESULT,)),
    # Dead (both destructors): the _Eos after erase(0, npos) (0x5c18cd,
    # 0x5b897d) and the count decrement after the split (0x5c18ef, 0x5b899f).
    Spec("DirectX_CDirectSoundException_Destroy", 0x005c1830, "thiscall", [], eax_mask=0,
         presets=member_strings((0x08,)), exempt_blocks=(0x005c18cd, 0x005c18ef)),
    Spec("DirectX_CAppNotActiveException_Destroy", 0x005b88e0, "thiscall", [], eax_mask=0,
         presets=member_strings((0x08,)), exempt_blocks=(0x005b897d, 0x005b899f)),
    Spec("DirectX_CAppNotActiveException_Construct", 0x005b8890, "thiscall", [message_ptr, mostly_derived],
         presets=string_world),
    Spec("Win32_CMCIException_Destroy", 0x00614150, "thiscall", [], eax_mask=0,
         presets=member_strings((0x08,)), exempt_blocks=(0x006141ed, 0x0061420f)),  # as ~CAppNotActiveException
]


# -- session 57: DirectX::CSoundEffect and its dictionary of duplicates
# (directx_sound_effect.cpp) --------------------------------------------------
#
# The effect sits at world 0 (0xc0 bytes): its dictionary (+4) is a level-0
# chain of SFX_NODES (0x20 apart: key, a CSoundEffectBuffer, next; a node
# pointer points at its next field), the master (+0x90) and the duplicates
# have the real CSoundEffectBuffer vtable (their Release / DSRestore /
# GetStatus run) and fake interfaces (DS_IFACE); the file (+0xa0) is a fake
# game object (FAKE_VTABLE + DS_GAME_SLOTS: delete, Open, Close, GetFormat,
# Read). The Watcom library's find / insert / remove / clear and the base
# constructor are probed (as in sound.py), so are the functions with specs
# of their own where these call them (Unload, Restore, the lost-buffer
# restore 0x5c28e0, PurgeStoppedDuplicates, DuplicateInto) and the
# exception constructors. Lock writes its four outputs (a lock area in
# SFX_LOCK).

SFX_NODES = SCRATCH + 83 * SCRATCH_SLOT_BYTES
SFX_FILE = SCRATCH + 84 * SCRATCH_SLOT_BYTES
SFX_LOCK = SCRATCH + 85 * SCRATCH_SLOT_BYTES
SFX_APP = SCRATCH + 86 * SCRATCH_SLOT_BYTES
SFX_PAIR = SCRATCH + 87 * SCRATCH_SLOT_BYTES
SFX_BLOCK = SCRATCH + 88 * SCRATCH_SLOT_BYTES
SFX_ALLOC_FN = 0x00401000   # code addresses the node allocator presets point at (probed)
SFX_FREE_FN = 0x00401004
SFX_EFFECT_VTABLE = 0x0065cf4c
SFX_BUFFER_VTABLE = 0x0065cf38
SFX_NODE_COUNT = 4


def sfx_node(k):
    return WORLD_BASE + SFX_NODES + 0x20 * k + 0x14


def sfx_buffer(fields, offset, rng, effect=WORLD_BASE):
    """A CSoundEffectBuffer at world `offset` with a fake interface."""
    iface = WORLD_BASE + DS_IFACE + 0x10 * rng.randrange(4)
    fields += [(offset, SFX_BUFFER_VTABLE, 4), (offset + 4, iface, 4),
               (offset + 8, rng.choice([0, 8, rng.getrandbits(32)]), 4),
               (offset + 0xC, rng.choice([effect, effect, 0, rng.getrandbits(32)]), 4)]
    return fields


def sfx_common(fields, rng):
    fields += [(DS_IFACE + 0x10 * k, FAKE_VTABLE, 4) for k in range(4)]
    fields += [(DS_GAME, FAKE_VTABLE + DS_GAME_SLOTS, 4), (DS_GAME + 4, WORLD_BASE + DS_IFACE, 4),
               (SFX_FILE, FAKE_VTABLE + DS_GAME_SLOTS, 4), (SFX_APP + 0x1C, rng.choice([1, 1, 0, 2]), 1)]
    return fields


def sfx_dict(fields, offset, rng, count=None):
    """The duplicates' dictionary at world `offset`: header, level-0 chain."""
    n = rng.choice([0, 1, 2, 3, 4]) if count is None else count
    header = offset + 8
    fields += [(offset + 0x70, WORLD_BASE + header, 4), (offset + 0x74, n, 4), (offset + 0x6C, 0, 4),
               (offset + 0x64, 8, 4), (offset + 0x5C, 0, 4), (offset + 0x60, 0, 4)]
    fields += [(header + 4 * k, 0, 4) for k in range(20)]
    previous = header
    keys = sorted(rng.sample(range(-3, 40), SFX_NODE_COUNT))
    for k in range(SFX_NODE_COUNT):
        node = SFX_NODES + 0x20 * k
        fields.append((node, keys[k] & 0xFFFFFFFF, 4))
        sfx_buffer(fields, node + 4, rng)
        fields.append((node + 0x14, 0, 4))
        if k < n:
            fields.append((previous, sfx_node(k), 4))
            previous = node + 0x14
    sfx_buffer(fields, offset + 0x7C, rng)
    return fields


def sfx_effect_world(rng, pool, args):
    fields = [(0, SFX_EFFECT_VTABLE, 4), (0xA0, rng.choice([WORLD_BASE + SFX_FILE] * 4 + [0]), 4),
              (0xB8, rng.choice([0, 1, 2, 4, rng.randrange(0x80)]), 4), (0xBC, rng.getrandbits(32), 4)]
    fields = sfx_dict(fields, 4, rng)
    sfx_buffer(fields, 0x90, rng)
    return sfx_common(fields, rng)


def sfx_globals(rng, pool, args):
    return [(DS_GLOBAL, WORLD_BASE + DS_GAME, 4), (0x007E9168, WORLD_BASE + SFX_APP, 4),
            (0x007A0C00, rng.choice([0, 7, rng.getrandbits(32)]), 4)]


def sfx_lookup(missing):
    """find / insert: one of the nodes, or none (find often, insert rarely)."""
    def returns(h):
        if (missing and h % 3 == 0) or (not missing and h % 17 == 0):
            return 0
        return sfx_node((h >> 8) % SFX_NODE_COUNT)
    return returns


def sfx_lock(machine, ecx, args, h):
    """Lock's outputs: the first part in SFX_LOCK, sometimes a second one."""
    size = args[2] & 0xFFFF
    first = size if h & 1 else size // 2
    second = size - first
    for index, value in ((3, WORLD_BASE + SFX_LOCK), (4, first),
                         (5, WORLD_BASE + SFX_LOCK + 0x800 if second else 0), (6, second)):
        if args[index]:
            machine.guest_write(args[index], struct.pack("<I", value & 0xFFFFFFFF))


def sfx_get_format(machine, ecx, args, h):
    """The file's GetFormat: a format and a small size."""
    if args[0]:
        machine.guest_write(args[0], bytes(((h >> (k % 56)) & 0xFF) for k in range(0x12)))
    if args[1]:
        machine.guest_write(args[1], struct.pack("<I", (h >> 20) & 0x7F))


def sfx_key_record(machine, ecx, args):
    """A find / insert / remove call: the dictionary and the key's value."""
    key = struct.unpack("<I", machine.guest_read(args[0], 4))[0] if args[0] else None
    return (ecx, key)


SFX_DICT_PROBES = {
    0x0060bab0: (1, "thiscall", sfx_lookup(True), None, sfx_key_record),   # base_find
    0x0060bbe0: (1, "thiscall", sfx_lookup(False), None, sfx_key_record),  # base_insert
    0x0060be20: (1, "thiscall", "probe", None, sfx_key_record),            # base_remove
    0x0060bd80: (0, "thiscall", "probe"),                                  # clear
}
SFX_CALLEES = {
    **DS_THROWERS, **SFX_DICT_PROBES,
    0x00610960: (1, "thiscall", "throw"),   # ThrowOutOfMemory(text, file, line)
    # CSoundEffectBuffer::Restore (a lost buffer; own spec), recorded
    # without ECX: on the duplicates it is a stack copy's address.
    0x005c28e0: (0, "stdcall", "probe"),
}


def sfx_com(*entries):
    """COM methods (offset, argument count, pointers) returning HRESULTs,
    plus the file's slots and AddRef / Release."""
    v = {DS_GAME_SLOTS + 0x00: 1, DS_GAME_SLOTS + 0x04: 0, DS_GAME_SLOTS + 0x08: 0,
         DS_GAME_SLOTS + 0x0c: (2, {}), DS_GAME_SLOTS + 0x10: 2,
         0x04: (1, {}, {"com": True}), 0x08: (1, {}, {"com": True})}
    for offset, count, pointers in entries:
        v[offset] = (count, pointers, {"com": True, "returns": ds_hresult})
    return v


SFX_LOCK_VIRTUAL = (0x2C, 8, {3: (), 4: (), 5: (), 6: ()})
SFX_UNLOCK_VIRTUAL = (0x4C, 5, {})
# GetStatus' out local starts as the stack slot of DSGetStatus' ECX, on the
# duplicates a stack copy's address: not recorded.
SFX_STATUS_VIRTUAL = (0x24, 2, {1: ()})
SFX_EFFECTS = {0x2C: sfx_lock, DS_GAME_SLOTS + 0x0c: sfx_get_format,
               0x24: ds_write_out(1, lambda h: (h >> 8) & 0xF),
               0x0C: ds_write_out(2, ds_new_buffer, always=True)}


def sfx_dict_world(rng, pool, args):
    fields = sfx_dict([], 0, rng)
    fields += [(0x5C, rng.choice([0, 0, SFX_ALLOC_FN]), 4), (0x60, rng.choice([0, 0, SFX_FREE_FN]), 4)]
    fields.append((SFX_PAIR, rng.choice([0, 5, rng.getrandbits(32)]), 4))
    sfx_buffer(fields, SFX_PAIR + 4, rng)
    return sfx_common(fields, rng)


def sfx_iter_world(rng, pool, args):
    fields = sfx_dict([], 0x40, rng, count=SFX_NODE_COUNT)
    fields += [(0, 0x0065cf8c, 4), (8, WORLD_BASE + 0x40, 4),
               (0x0C, rng.choice([0, sfx_node(0), sfx_node(1), sfx_node(3)]), 4), (0x10, 0, 4)]
    return sfx_common(fields, rng)


def sfx_buffer_world(rng, pool, args):
    fields = sfx_buffer([], 0, rng, effect=WORLD_BASE + 0x100)
    sfx_buffer(fields, SFX_PAIR, rng)
    return sfx_common(fields, rng)


def sfx_sound_world(rng, pool, args):
    return sfx_common([(0, FAKE_VTABLE + DS_GAME_SLOTS, 4)], rng)


SPECS += [
    # (The dictionary's constructors run.)
    Spec("DirectX_CSoundEffect_Construct", 0x005c2aa0, "thiscall", []),
    Spec("DirectX_CSoundEffect_Destroy", 0x005c2b00, "thiscall", [], eax_mask=0, presets=sfx_effect_world,
         callees={**SFX_CALLEES, 0x005c2ce0: (0, "thiscall", "probe")}, virtuals=sfx_com()),
    Spec("DirectX_CSoundEffect_Unload", 0x005c2ce0, "thiscall", [], eax_mask=0,  # its only caller (0x5c2b2b) ignores EAX
         presets=sfx_effect_world,
         callees=SFX_CALLEES, virtuals=sfx_com()),
    Spec("DirectX_CSoundEffect_Load", 0x005c2ba0, "thiscall", [one_of(WORLD_BASE + SFX_FILE), anything],
         eax_mask=0, presets=sfx_effect_world, globals=sfx_globals, callees=SFX_CALLEES, new_fails=0.05,
         virtuals=sfx_com(SFX_LOCK_VIRTUAL, SFX_UNLOCK_VIRTUAL, (0x0C, 4, {1: 0x14, 2: ()})),
         virtual_effects=SFX_EFFECTS),
    Spec("DirectX_CSoundEffect_Restore", 0x005c2d20, "thiscall", [], eax_mask=0, presets=sfx_effect_world,
         globals=sfx_globals, callees=SFX_CALLEES, new_fails=0.05,
         virtuals=sfx_com(SFX_LOCK_VIRTUAL, SFX_UNLOCK_VIRTUAL, (0x50, 1, {})), virtual_effects=SFX_EFFECTS),
    Spec("DirectX_CSoundEffect_Play", 0x005c2fc0, "thiscall",
         [lambda rng, pool: -rng.randrange(10001) & 0xFFFFFFFF,
          lambda rng, pool: rng.randint(-10000, 10000) & 0xFFFFFFFF, below(2)],
         presets=sfx_effect_world, globals=sfx_globals,
         callees={**SFX_CALLEES, 0x005c3210: (0, "thiscall", "probe"), 0x005c2a60: (1, "thiscall", "probe")},
         virtuals=sfx_com(SFX_STATUS_VIRTUAL, (0x30, 4, {}), (0x3C, 2, {}), (0x40, 2, {})),
         virtual_effects=SFX_EFFECTS,
         # The iterator's "no current node" branch right after a successful
         # operator++ (which leaves a node): dead (as in PurgeEffects).
         exempt_blocks=(0x005c30b3,)),
    Spec("DirectX_CSoundEffect_PurgeStoppedDuplicates", 0x005c3210, "thiscall", [], eax_mask=0xFF,
         presets=sfx_effect_world, globals=sfx_globals, callees=SFX_CALLEES,
         virtuals=sfx_com(SFX_STATUS_VIRTUAL), virtual_effects=SFX_EFFECTS,
         exempt_blocks=(0x005c32d4,)),   # the same dead branch as in Play
    Spec("DirectX_CSoundEffectBuffer_Restore", 0x005c28e0, "thiscall", [], presets=sfx_buffer_world,
         globals=sfx_globals, callees={0x005c2d20: (0, "thiscall", "probe")}, new_fails=0.1, new_fails_size=0x18),
    Spec("DirectX_CDirectSound_RestoreIfActive", 0x005c1dc0, "thiscall", [], presets=sfx_sound_world,
         globals=sfx_globals, virtuals={DS_GAME_SLOTS + 0x0c: 0}, new_fails=0.1, new_fails_size=0x18),
    Spec("DirectX_CSoundEffectBuffer_DuplicateInto", 0x005c2a60, "thiscall", [one_of(WORLD_BASE + SFX_PAIR)],
         presets=sfx_buffer_world, globals=sfx_globals, callees=DS_THROWERS,
         virtuals=sfx_com((0x14, 3, {}))),
    Spec("EffectBufferDict_NewNode", 0x005c3510, "thiscall", [one_of(WORLD_BASE + SFX_PAIR), below(8)],
         presets=sfx_dict_world, new_fails=0.1, virtuals=sfx_com(),
         callees={SFX_ALLOC_FN: (0, "thiscall", lambda h: 0 if h % 5 == 0 else WORLD_BASE + SFX_BLOCK)}),
    Spec("EffectBufferDict_DestroyNode", 0x005c35c0, "thiscall",
         [lambda rng, pool: rng.choice([0, sfx_node(0), sfx_node(2)]), below(8)],
         presets=sfx_dict_world, virtuals=sfx_com(), callees={SFX_FREE_FN: (0, "thiscall", "probe")}),
    Spec("EffectBufferDict_Index", 0x005c3600, "thiscall", [one_of(WORLD_BASE + SFX_PAIR)],
         presets=sfx_dict_world, callees=SFX_DICT_PROBES),
    # cover_until: Ghidra's function also takes in the padding and the
    # static initializer that follow it (0x5c3700).
    Spec("EffectBufferDictIter_Value", 0x005c3640, "thiscall", [one_of(WORLD_BASE + SFX_BLOCK)],
         presets=sfx_iter_world, virtuals=sfx_com(), cover_until=0x005c36f0),
]


# -- session 57: Win32::CCDAudio (win32_cdaudio.cpp) ----------------------------
# The object at world 0 (device +8, window +0xc, often 0). The import slots
# of mciSendCommandA and PostMessageA point at probe code (as GetProcAddress'
# PROC_SLOT), so the calls are recorded like COM calls: the MCI parameter
# block (on the stack) by the fields the original sets.
CD_MCI_SLOT = 0x3D0
CD_POST_SLOT = 0x3D4
CD_VIRTUAL_CODE = FAKE_VTABLE + 0x1000   # emu.VIRTUAL_CODE


def cd_world(rng, pool, args):
    return [(8, rng.choice([0, 1, rng.getrandbits(32)]), 4), (0xC, rng.choice([0, rng.getrandbits(32)]), 4)]


def cd_globals(rng, pool, args):
    return [(0x0065536C, CD_VIRTUAL_CODE + CD_MCI_SLOT, 4), (0x006552F0, CD_VIRTUAL_CODE + CD_POST_SLOT, 4)]


def cd_mci_result(h):
    return (0, 0, 0x106, 0x101, (h >> 8) & 0xFFFFFFFF)[h % 5]


def cd_status_return(machine, ecx, args, h):
    if args[3]:
        machine.guest_write(args[3] + 4, struct.pack("<I", (h >> 12) & 0x7F))


def cd_spec(name, address, args, parameter_fields):
    return Spec(name, address, "thiscall", args, presets=cd_world, globals=cd_globals,
                virtuals={CD_MCI_SLOT: (4, {3: parameter_fields}, {"com": True, "returns": cd_mci_result}),
                          CD_POST_SLOT: (4, {}, {"com": True})},
                virtual_effects={CD_MCI_SLOT: cd_status_return} if address == 0x00615fc0 else None)


SPECS += [
    Spec("Win32_CCDAudio_Construct", 0x006154c0, "thiscall", []),
    cd_spec("Win32_CCDAudio_SetTimeFormatTMSF", 0x00615e60, [], ((4, 4),)),
    cd_spec("Win32_CCDAudio_Play", 0x00615ea0, [anything, anything], ()),
    cd_spec("Win32_CCDAudio_Stop", 0x00615f70, [], ()),
    cd_spec("Win32_CCDAudio_DoStop", 0x00615f90, [], ()),
    cd_spec("Win32_CCDAudio_GetTrackCount", 0x00615fc0, [], ((8, 4),)),
]


# -- wip/ddraw-render: the DirectDraw wrappers (directx_draw.cpp) ------------
# Called "fastcall": args[0] = `this` (ECX), args[1] = EDX (ignored by both),
# so the virtual-base parts can point into the object. The object sits at
# DDW_OBJ (room below for a flip surface's parts), a second CDirectDraw or
# destination surface at DDW_OTHER, the argument buffers after it. COM
# objects (vtable FAKE_VTABLE): the IDirectDraw2 at DDW_COM, surfaces
# 0x10 apart after it, a palette at +0x100. The owner (a CDirectDraw: game
# vtable FAKE_VTABLE + DS_GAME_SLOTS, +4 the IDirectDraw2) at DDW_OWNER.
# Imports go to probes through their import slots (globals): SetRect,
# SendMessageA, CoCreateInstance; DirectDrawEnumerateA is GetProcAddress'
# PROC_SLOT. The surface descriptions the Creates build on the stack are
# recorded by the fields they set; CreateSurface's effect copies a named
# pixel format to DDW_PF_SEEN, so it is compared as memory.
DDW_OBJ = 0x100
DDW_OTHER = 0x200
DDW_DESC = 0x280
DDW_RECT = 0x300
DDW_CAPS_A = 0x400
DDW_CAPS_B = 0x580
DDW_PF = 0x700
DDW_OUT = 0x740
DDW_COM = SCRATCH + 60 * SCRATCH_SLOT_BYTES
DDW_OWNER = SCRATCH + 61 * SCRATCH_SLOT_BYTES
DDW_GAMEOBJ = SCRATCH + 62 * SCRATCH_SLOT_BYTES
DDW_PF_SEEN = SCRATCH + 63 * SCRATCH_SLOT_BYTES
DDW_APP = SCRATCH + 64 * SCRATCH_SLOT_BYTES
DDW_SETRECT_SLOT = 0x3C0
DDW_SENDMESSAGE_SLOT = 0x3C4
DDW_COCREATE_SLOT = 0x3C8
DDW_VIRTUAL_CODE = FAKE_VTABLE + 0x1000   # emu.VIRTUAL_CODE
DDW_GAME_VTABLE = FAKE_VTABLE + DS_GAME_SLOTS
DDW_CODES = (0x887601C2, 0x8876021C, 0x8876023F, 0x8876024B, 0x887600E1, 0x80004002, 0x80004005, 1)


def ddw_hresult(h):
    """DD_OK most often, else one of the codes the wrappers test (lost,
    still drawing, no blit hardware, wrong mode, no exclusive mode, no
    interface), E_FAIL or a success code."""
    choice = h % 16
    return 0 if choice < 8 else DDW_CODES[choice - 8]


def ddw_surface(h):
    return WORLD_BASE + DDW_COM + 0x10 * (1 + ((h >> 12) & 7))


def ddw_write(index, value):
    """Effect: *args[index] = value(h), when the pointer is given."""
    def effect(machine, ecx, args, h):
        if args[index]:
            machine.guest_write(args[index], struct.pack("<I", value(h) & 0xFFFFFFFF))
    return effect


def ddw_create_surface(machine, ecx, args, h):
    """CreateSurface(desc, out, outer): *out = a fake surface; a pixel
    format the flags name is copied to DDW_PF_SEEN."""
    flags = struct.unpack("<I", machine.guest_read(args[1] + 4, 4))[0]
    if flags & 0x1000:
        machine.guest_write(WORLD_BASE + DDW_PF_SEEN, machine.guest_read(args[1] + 0x48, 32))
    if args[2]:
        machine.guest_write(args[2], struct.pack("<I", ddw_surface(h)))


def ddw_fill_desc(index):
    """Effect: a surface description with random height, width, pitch,
    refresh rate and bit count."""
    def effect(machine, ecx, args, h):
        desc = args[index]
        if desc:
            for offset, value in ((8, (480, 600, 768, h & 0x7FF)[(h >> 2) & 3]),
                                  (0xC, (640, 800, 1024, (h >> 11) & 0x7FF)[(h >> 22) & 3]),
                                  (0x10, (h >> 24) & 0xFFF), (0x18, (0, 60, 75, (h >> 36) & 0x7F)[(h >> 34) & 3]),
                                  (0x54, (16, 16, 8, (h >> 44) & 0x3F)[(h >> 42) & 3])):
                machine.guest_write(desc + offset, struct.pack("<I", value))
    return effect


def ddw_com(*entries):
    """COM methods (offset, stack arguments incl. the interface, pointers)
    returning ddw_hresult, plus AddRef / Release, the owner's and the
    CDirectDraw's game slots (3 restore, 4 restore all, 5 and 6 release
    surfaces / palettes (bool), 0 the deleting destructor)."""
    v = {DS_GAME_SLOTS + 0x00: 1, DS_GAME_SLOTS + 0x0C: 0, DS_GAME_SLOTS + 0x10: 0,
         DS_GAME_SLOTS + 0x14: 1, DS_GAME_SLOTS + 0x18: 1,
         0x04: (1, {}, {"com": True}), 0x08: (1, {}, {"com": True})}
    for offset, count, pointers in entries:
        v[offset] = (count, pointers, {"com": True, "returns": ddw_hresult})
    return v


DDW_SETRECT = (DDW_SETRECT_SLOT, 5, {})
DDW_GET_SURFACE_DESC = (0x58, 2, {1: ((0, 4),)})   # its stack local: dwSize
DDW_QUERY = (0x00, 3, {1: 16, 2: ()})              # the IID, a stack out slot
DDW_THROWERS = {**EXCEPTION_CTORS,
                0x00610960: (1, "thiscall", "throw"),   # ThrowOutOfMemory(text, file, line)
                0x006119b0: (1, "thiscall", "throw")}   # ThrowAssertmentFailed(text, file, line)
DDW_SURFACE_EFFECTS = {0x58: ddw_fill_desc(1), 0x00: ddw_write(2, ddw_surface), 0x18: ddw_create_surface}


def ddw_globals(rng, pool, args):
    return [(0x00655330, DDW_VIRTUAL_CODE + DDW_SETRECT_SLOT, 4),
            (0x006552F4, DDW_VIRTUAL_CODE + DDW_SENDMESSAGE_SLOT, 4),
            (0x00655384, DDW_VIRTUAL_CODE + DDW_COCREATE_SLOT, 4),
            (0x007E9168, WORLD_BASE + DDW_APP, 4)]


def ddw_surface_fields(rng, at, null_interface=False):
    """A CSurface at world `at`: fake interfaces, the owner, a version, a
    pixel format or none."""
    fields = [(at + 4, 0 if null_interface else ddw_surface(rng.getrandbits(32)), 4),
              (at + 8, ddw_surface(rng.getrandbits(32)), 4), (at + 0xC, WORLD_BASE + DDW_OWNER, 4),
              (at + 0x10, rng.choice([1, 2, 3, 3, 0, 4, rng.getrandbits(32)]), 4)]
    if rng.random() < 0.5:
        fields.append((at + 0x18, 0, 4))
    return fields


def ddw_world(kind, null_interface=0.0):
    """The object at DDW_OBJ by kind ("draw", "surface", "flip", "primary",
    "primaryflip", "palette", None), the fake COM objects, the owner, a
    second object at DDW_OTHER and the argument buffers."""
    def presets(rng, pool, args):
        fields = [(DDW_COM + 0x10 * k, FAKE_VTABLE, 4) for k in range(9)]
        fields += [(DDW_COM + 0x100, FAKE_VTABLE, 4), (DDW_OWNER, DDW_GAME_VTABLE, 4),
                   (DDW_OWNER + 4, WORLD_BASE + DDW_COM, 4),
                   (DDW_GAMEOBJ, DDW_GAME_VTABLE, 4), (DDW_GAMEOBJ + 0x40, DDW_GAME_VTABLE, 4),
                   (DDW_APP + 0x1C, rng.choice([1, 1, 1, 0, rng.getrandbits(8)]), 1),
                   (DDW_OTHER + 4, ddw_surface(rng.getrandbits(32)), 4),
                   (DDW_DESC + 4, rng.choice([0x1027, 0x21, 1, rng.getrandbits(32)]), 4)]
        nulls = rng.random() < null_interface
        if kind == "draw":
            fields += [(DDW_OBJ, DDW_GAME_VTABLE, 4), (DDW_OBJ + 4, 0 if nulls else WORLD_BASE + DDW_COM, 4),
                       (DDW_OBJ + 8, rng.choice([0, 1, 1, rng.getrandbits(8)]), 1)]
        elif kind == "surface":
            fields += ddw_surface_fields(rng, DDW_OBJ, nulls)
        elif kind == "flip":
            fields += [(DDW_OBJ, 0x0065CDC4, 4),
                       (DDW_OBJ + 8, rng.choice([0, WORLD_BASE + DDW_GAMEOBJ]), 4),
                       (DDW_OBJ + 0xC, rng.choice([0, WORLD_BASE + DDW_GAMEOBJ + 0x40]), 4)]
            fields += ddw_surface_fields(rng, DDW_OBJ + 0x10, nulls)
        elif kind == "primary":
            fields += [(DDW_OBJ, 0x0065CDDC, 4)] + ddw_surface_fields(rng, DDW_OBJ + 4, nulls)
        elif kind == "primaryflip":
            fields += [(DDW_OBJ, 0x0065CDFC, 4), (DDW_OBJ + 4, 0x0065CDF4, 4),
                       (DDW_OBJ + 8, rng.choice([1, 1, 2, 2, 0, 3, rng.getrandbits(32)]), 4),
                       (DDW_OBJ + 0xC, rng.choice([0, WORLD_BASE + DDW_GAMEOBJ]), 4),
                       (DDW_OBJ + 0x10, rng.choice([0, WORLD_BASE + DDW_GAMEOBJ + 0x40]), 4)]
            fields += ddw_surface_fields(rng, DDW_OBJ + 0x14, nulls)
        elif kind == "palette":
            fields += [(DDW_OBJ + 4, rng.choice([0, WORLD_BASE + DDW_COM + 0x100]), 4)]
        return fields
    return presets


def ddw_self(offset=0):
    return lambda rng, pool: WORLD_BASE + DDW_OBJ + offset


def ddw_at(offset, null_chance=0.0):
    return lambda rng, pool: 0 if rng.random() < null_chance else WORLD_BASE + offset


def ddw_flags(rng, pool):
    return rng.choice([0, 0, rng.randrange(0x1000), rng.getrandbits(32)])


def ddw_count(rng, pool):
    return rng.choice([1, 1, 2, 2, 0, 3, rng.getrandbits(32)])


def ddw_size(rng, pool):
    return rng.choice([640, 800, 1024, rng.randrange(5000)])


def ddw_spec(name, address, args, kind, virtuals=None, effects=None, null_interface=0.0, self_offset=0,
             **kwargs):
    return Spec(name, address, "fastcall", [ddw_self(self_offset), anything] + args,
                presets=ddw_world(kind, null_interface), globals=ddw_globals, virtuals=virtuals or ddw_com(),
                virtual_effects=effects, callees=DDW_THROWERS, **kwargs)


def ddw_create(fields):
    """CreateSurface(desc, out, outer); out is the caller's stack local."""
    return (0x18, 4, {**fields, 2: ()})


DDW_SURFACE_DESC_FIELDS = {1: ((0, 16), (0x14, 4), (0x68, 4))}   # offscreen / overlay: size, flags, height, width
DDW_PRIMARY_DESC_FIELDS = {1: ((0, 8), (0x68, 4))}                # primary: size, flags, caps
DDW_FLIP_DESC_FIELDS = {1: ((0, 8), (0x14, 4), (0x68, 4))}        # flip chain: + the back buffer count

SPECS += [
    ddw_spec("DirectX_CDirectDraw_Construct", 0x005bead0, [ddw_at(DDW_OTHER, 0.5)], None),
    ddw_spec("DirectX_CDirectDraw_DeletingDestroy", 0x005beb10, [anything], "draw", null_interface=0.3),
    ddw_spec("DirectX_CDirectDraw_Destroy", 0x005beb30, [], "draw", null_interface=0.3, eax_mask=0),
    ddw_spec("DirectX_CDirectDraw_DDDirectDrawEnumerate", 0x005beb90, [anything, anything], "draw",
             virtuals=ddw_com((DS_PROC_SLOT, 2, {}))),
    ddw_spec("DirectX_CDirectDraw_Connect", 0x005bec00, [ddw_at(DDW_RECT, 0.5)], "draw",
             virtuals=ddw_com((DDW_COCREATE_SLOT, 5, {0: 16, 3: 16}), (0x48, 2, {})),
             effects={DDW_COCREATE_SLOT: ddw_write(4, lambda h: WORLD_BASE + DDW_COM)}),
    ddw_spec("DirectX_CDirectDraw_Disconnect", 0x005bec50, [], "draw"),
    ddw_spec("DirectX_CDirectDraw_DDCreateSurface", 0x005bec80, [ddw_at(DDW_DESC), ddw_at(DDW_OUT)], "draw",
             virtuals=ddw_com(ddw_create({}), DDW_QUERY), effects=DDW_SURFACE_EFFECTS),
    ddw_spec("DirectX_CDirectDraw_DDEnumDisplayModes", 0x005bed10,
             [ddw_flags, ddw_at(DDW_DESC, 0.3), anything, anything], "draw", virtuals=ddw_com((0x20, 5, {}))),
    ddw_spec("DirectX_CDirectDraw_DDRestoreDisplayMode", 0x005bed50, [], "draw", virtuals=ddw_com((0x4C, 1, {}))),
    ddw_spec("DirectX_CDirectDraw_DDGetDisplayMode", 0x005bed70, [ddw_at(DDW_DESC)], "draw",
             virtuals=ddw_com((0x30, 2, {})), effects={0x30: ddw_fill_desc(1)}),
    ddw_spec("DirectX_CDirectDraw_DDGetCaps", 0x005bedb0, [ddw_at(DDW_CAPS_A), ddw_at(DDW_CAPS_B)], "draw",
             virtuals=ddw_com((0x2C, 3, {}))),
    ddw_spec("DirectX_CDirectDraw_DDWaitForVerticalBlank", 0x005bee00, [ddw_flags, anything], "draw",
             virtuals=ddw_com((0x58, 3, {}))),
    ddw_spec("DirectX_CDirectDraw_RestoreLostSurfaces", 0x005bee30, [], "draw", new_fails=0.1, new_fails_size=0x18),
    ddw_spec("DirectX_CSimpleSurface_DDLock", 0x005bf010, [ddw_at(DDW_RECT, 0.3), ddw_at(DDW_DESC), ddw_flags, anything],
             "surface", virtuals=ddw_com((0x64, 5, {}))),
    ddw_spec("DirectX_CSimpleSurface_Lock", 0x005bf050, [ddw_at(DDW_RECT, 0.3), ddw_at(DDW_DESC), ddw_flags], "surface",
             virtuals=ddw_com((0x64, 5, {}))),
    ddw_spec("DirectX_CSimpleSurface_DDGetBltStatus", 0x005bf1a0, [ddw_flags], "surface",
             virtuals=ddw_com((0x34, 2, {}))),
    ddw_spec("DirectX_CSimpleSurface_GetInterface", 0x005bf1e0, [], "surface", null_interface=0.3),
    ddw_spec("DirectX_CSurface_UseOwnInterfaceForDrawing", 0x005bf2a0, [], "surface"),
    ddw_spec("DirectX_CSimpleSurface_SetDirectDraw", 0x005bf2b0, [anything], "surface", eax_mask=0),
    ddw_spec("DirectX_CSurface_DDGetSurfaceDesc", 0x005bf310, [], "surface",
             virtuals=ddw_com(DDW_GET_SURFACE_DESC, DDW_SETRECT), effects=DDW_SURFACE_EFFECTS),
    ddw_spec("DirectX_CSurface_RestoreIfLost", 0x005bf390, [], "surface",
             virtuals=ddw_com((0x60, 1, {}), (0x6C, 1, {})), new_fails=0.1),
    ddw_spec("DirectX_CSurface_SetCaps", 0x005bf3d0, [anything], "surface"),
    # SetPixelFormat leaves EAX as the caller had it (both callers ignore it).
    ddw_spec("DirectX_CSurface_SetPixelFormat", 0x005bf3e0, [ddw_at(DDW_PF)], "surface", eax_mask=0),
    ddw_spec("DirectX_CSurface_DDRestore", 0x005bf400, [], "surface", virtuals=ddw_com((0x6C, 1, {})),
             new_fails=0.1),
    ddw_spec("DirectX_CFlipSurface_Construct", 0x005bf5c0, [ddw_count, one_of(0, 1, 2, 0x100)], "flip"),
    ddw_spec("DirectX_CFlipSurface_DeletingDestroy", 0x005bf610, [anything], "flip", null_interface=0.3,
             self_offset=0x10),
    # The destructors' EAX is what their last call left; the deleting
    # destructors (their only callers) overwrite it.
    ddw_spec("DirectX_CFlipSurface_Destroy", 0x005bf640, [], "flip", self_offset=0x10, eax_mask=0),
    ddw_spec("DirectX_CFlipSurface_GetBackBuffer", 0x005bf670, [], "flip", new_fails=0.2),
    ddw_spec("DirectX_CFlipSurface_Flip", 0x005bf710, [one_of(0, WORLD_BASE + DDW_COM + 0x10)], "flip",
             virtuals=ddw_com((0x2C, 3, {}))),
    ddw_spec("DirectX_CFlipSurface_DDFlip", 0x005bf740, [one_of(0, WORLD_BASE + DDW_COM + 0x10), ddw_flags], "flip",
             virtuals=ddw_com((0x2C, 3, {}))),
    ddw_spec("DirectX_CPrimarySurface_Construct", 0x005bf790, [one_of(0, 1, 2, 0x100)], "primary"),
    ddw_spec("DirectX_CPrimarySurface_DeletingDestroy", 0x005bf7d0, [anything], "primary", null_interface=0.3,
             self_offset=4),
    ddw_spec("DirectX_CPrimarySurface_Create", 0x005bf800, [], "primary",
             virtuals=ddw_com(ddw_create(DDW_PRIMARY_DESC_FIELDS), DDW_QUERY, DDW_GET_SURFACE_DESC, DDW_SETRECT),
             effects=DDW_SURFACE_EFFECTS),
    ddw_spec("DirectX_CPrimaryFlipSurface_Construct", 0x005bf890, [ddw_count, one_of(0, 1, 2, 0x100)],
             "primaryflip"),
    ddw_spec("DirectX_CPrimaryFlipSurface_DeletingDestroy", 0x005bf930, [anything], "primaryflip",
             null_interface=0.3, self_offset=0x14),
    ddw_spec("DirectX_CPrimaryFlipSurface_Destroy", 0x005bf960, [], "primaryflip", self_offset=0x14, eax_mask=0),
    ddw_spec("DirectX_CPrimaryFlipSurface_Create", 0x005bf9b0, [], "primaryflip",
             virtuals=ddw_com(ddw_create(DDW_FLIP_DESC_FIELDS), DDW_QUERY, DDW_GET_SURFACE_DESC, DDW_SETRECT,
                              (0x30, 3, {1: 4})),   # GetAttachedSurface(&caps, &base->surface)
             effects={**DDW_SURFACE_EFFECTS, 0x30: ddw_write(2, ddw_surface)}),
    ddw_spec("DirectX_COffscreenSurface_Construct", 0x005bfab0, [], None),
    ddw_spec("DirectX_COffscreenSurface_DeletingDestroy", 0x005bfad0, [anything], "surface", null_interface=0.3),
    ddw_spec("DirectX_COffscreenSurface_Create", 0x005bfaf0, [ddw_size, ddw_size], "surface",
             virtuals=ddw_com(ddw_create(DDW_SURFACE_DESC_FIELDS), DDW_QUERY, DDW_GET_SURFACE_DESC, DDW_SETRECT),
             effects=DDW_SURFACE_EFFECTS),
    ddw_spec("DirectX_COffscreenSurface_RestoreIfLost", 0x005bfb80, [], "surface",
             virtuals=ddw_com((0x60, 1, {}), (0x6C, 1, {})), new_fails=0.1),
    ddw_spec("DirectX_COverlaySurface_Construct", 0x005bfba0, [], None),
    ddw_spec("DirectX_COverlaySurface_Create", 0x005bfbc0, [ddw_size, ddw_size], "surface",
             virtuals=ddw_com(ddw_create(DDW_SURFACE_DESC_FIELDS), DDW_QUERY, DDW_GET_SURFACE_DESC, DDW_SETRECT),
             effects=DDW_SURFACE_EFFECTS),
    ddw_spec("DirectX_COverlaySurface_Hide", 0x005bfc50, [ddw_at(DDW_OTHER, 0.4)], "surface",
             virtuals=ddw_com((0x84, 6, {}))),
    ddw_spec("DirectX_COverlaySurface_DDUpdateOverlay", 0x005bfc70,
             [ddw_at(DDW_RECT, 0.3), ddw_at(DDW_OTHER, 0.4), ddw_at(DDW_RECT, 0.3), ddw_flags, anything], "surface",
             virtuals=ddw_com((0x84, 6, {}))),
    # cover_until: Ghidra's function also takes in the padding and the
    # static initializer that follow it (0x5bfd80).
    ddw_spec("DirectX_CPalette_Release", 0x005bfd60, [], "palette", cover_until=0x005bfd79),
]


# -- wip/ddraw-render: CGameDrawer members (directx_drawer.cpp) --------------
# The drawer at DDW_OBJ (game vtable, the IDirectDraw2 at +4), its surface
# list (+0x10) and palette list (+0x28) with the list vtable FAKE_VTABLE +
# DGD_LIST_SLOTS (1 destroy a link, 2 compare), no allocator (the
# emulator's operator new), circles of links at DGD_LINKS to surface
# objects (game vtable: 0 delete, 1 Release, 2 RestoreIfLost) or to the
# primary's CSurface part (a CPrimarySurface at DGD_PRIMARY, real vbtable),
# and CPalettes at DGD_PALETTES (+4 a COM palette or 0).
DGD_LIST_SLOTS = 0x300
DGD_LINKS = 0x500
DGD_SURFACES = 0x600
DGD_PRIMARY = 0x6C0
DGD_PALETTES = 0x700
DGD_MODE_A = 0x280
DGD_MODE_B = DDW_RECT


def dgd_circle(fields, list_at, link_at, elements):
    fields += [(list_at, FAKE_VTABLE + DGD_LIST_SLOTS, 4), (list_at + 0xC, len(elements), 4), (list_at + 0x10, 0, 4)]
    for k, element in enumerate(elements):
        nxt = WORLD_BASE + link_at + 8 * ((k + 1) % len(elements))
        fields += [(link_at + 8 * k, nxt, 4), (link_at + 8 * k + 4, element, 4)]
    fields.append((list_at + 8, WORLD_BASE + link_at + 8 * (len(elements) - 1) if elements else 0, 4))


def dgd_world(rng, pool, args):
    fields = ddw_world("draw")(rng, pool, args)
    surfaces = [WORLD_BASE + DGD_SURFACES + 0x10 * k for k in range(rng.randrange(7))]
    if rng.random() < 0.5:
        surfaces.insert(rng.randrange(len(surfaces) + 1), WORLD_BASE + DGD_PRIMARY + 4)
    dgd_circle(fields, DDW_OBJ + 0x10, DGD_LINKS, surfaces)
    palettes = [WORLD_BASE + DGD_PALETTES + 8 * k for k in range(rng.randrange(6))]
    dgd_circle(fields, DDW_OBJ + 0x28, DGD_LINKS + 0x80, palettes)
    fields += [(DGD_SURFACES + 0x10 * k, DDW_GAME_VTABLE, 4) for k in range(7)]
    fields += [(DGD_PALETTES + 8 * k + 4, rng.choice([0, WORLD_BASE + DDW_COM + 0x100]), 4) for k in range(6)]
    fields += [(DGD_PRIMARY, 0x0065CDDC, 4), (DGD_PRIMARY + 4, DDW_GAME_VTABLE, 4),
               (DDW_OBJ + 0x78, rng.choice([0, WORLD_BASE + DGD_PRIMARY]), 4),
               (DDW_OBJ + 0x64, rng.choice([0, 0, WORLD_BASE + SCRATCH]), 4)]
    return fields


def dgd_surface_arg(rng, pool):
    return rng.choice([WORLD_BASE + DGD_SURFACES + 0x10 * rng.randrange(8), WORLD_BASE + DGD_PRIMARY + 4, 0,
                       rng.getrandbits(32)])


DGD_VIRTUALS = {**ddw_com(), DS_GAME_SLOTS + 0x04: 0, DS_GAME_SLOTS + 0x08: 0, DS_GAME_SLOTS + 0x28: 0,
                DS_GAME_SLOTS + 0x2C: 1, DGD_LIST_SLOTS + 0x04: 1, DGD_LIST_SLOTS + 0x08: (2, {0: 4, 1: 4})}


def dgd_spec(name, address, args, self_at=DDW_OBJ, virtuals=None, **kwargs):
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + self_at), anything] + args, presets=dgd_world,
                globals=ddw_globals, virtuals=virtuals or DGD_VIRTUALS, callees=DDW_THROWERS, **kwargs)


SPECS += [
    dgd_spec("DirectX_CDisplayMode_Construct", 0x005b6c30, [ddw_at(DGD_MODE_B, 0.3)], self_at=DGD_MODE_A),
    dgd_spec("DirectX_CDisplayMode_IsEqual", 0x005b6c60, [ddw_at(DGD_MODE_B)], self_at=DGD_MODE_A),
    dgd_spec("ReturnThis", 0x005b6c20, [], cover_until=0x005b6c23),
    dgd_spec("DirectX_CGameDrawer_Initialize", 0x005b6ed0, [anything],
             virtuals={**DGD_VIRTUALS, DS_PROC_SLOT: (2, {}, {"com": True, "returns": ddw_hresult})}),
    dgd_spec("DirectX_CGameDrawer_CreateOnDevice", 0x005b6f60, [ddw_at(DDW_RECT, 0.5)],
             virtuals={**DGD_VIRTUALS, DDW_COCREATE_SLOT: (5, {0: 16, 3: 16}, {"com": True, "returns": ddw_hresult}),
                       0x48: (2, {}, {"com": True, "returns": ddw_hresult}),
                       0x20: (5, {}, {"com": True, "returns": ddw_hresult})},
             virtual_effects={DDW_COCREATE_SLOT: ddw_write(4, lambda h: WORLD_BASE + DDW_COM)}),
    dgd_spec("DirectX_CGameDrawer_Connect", 0x005b6f90, [ddw_at(DDW_RECT, 0.5)],
             virtuals={**DGD_VIRTUALS, DDW_COCREATE_SLOT: (5, {0: 16, 3: 16}, {"com": True, "returns": ddw_hresult}),
                       0x48: (2, {}, {"com": True, "returns": ddw_hresult}),
                       0x20: (5, {}, {"com": True, "returns": ddw_hresult})},
             virtual_effects={DDW_COCREATE_SLOT: ddw_write(4, lambda h: WORLD_BASE + DDW_COM)}),
    # Destroy's EAX is what operator delete left (callers ignore it).
    dgd_spec("DirectX_CGameDrawer_Disconnect", 0x005b6fc0, [], eax_mask=0),
    dgd_spec("DirectX_CGameDrawer_AddSurface", 0x005b7000, [dgd_surface_arg], new_fails=0.2),
    # 0x5b704e: a null primary (both then crash reading its vbptr at 0x5b708b).
    dgd_spec("DirectX_CGameDrawer_SetPrimarySurface", 0x005b7040, [one_of(WORLD_BASE + DGD_PRIMARY)], new_fails=0.2,
             exempt_blocks=(0x5b704e,)),
    dgd_spec("DirectX_CGameDrawer_RemoveSurface", 0x005b70c0, [dgd_surface_arg]),
    # SetMemberByte7CToOne leaves EAX as the caller had it.
    dgd_spec("SetMemberByte7CToOne", 0x005b7160, [anything], eax_mask=0),
    # The exempt blocks are the iterators' "no list or no current link"
    # fallbacks: dead, since a successful += leaves both set.
    dgd_spec("DirectX_CGameDrawer_ReleaseSurfaces", 0x005b7170, [anything], exempt_blocks=(0x5b71e0, 0x5b7204)),
    dgd_spec("WCListIterBase_Construct", 0x005b72b0, [anything], self_at=DGD_MODE_A),
    dgd_spec("DirectX_CGameDrawer_RestoreSurfaces", 0x005b72e0, [], exempt_blocks=(0x5b7357,)),
    dgd_spec("DirectX_CGameDrawer_ReleasePalettes", 0x005b7390, [anything], exempt_blocks=(0x5b73fb,)),
    # RequestFullRedraw leaves EAX as the caller had it.
    dgd_spec("DirectX_CGameDrawThread_RequestFullRedraw", 0x005b6730, [], eax_mask=0),
]


# -- session 58 (wip/framework-errors): CHResult, CTimeout, CMMException,
# CMCIException, their throwers and the message destructors
# (win32_throwers.cpp) ----------------------------------------------------
#
# Constructors build the object at world offset 0 from the message in
# STRING_OTHER and (CHResult) the location in STRING_OTHER + 0x10
# (member_strings); the Describe functions read an object at world 0 (its
# message at +8 from string_fields, the code at +0x18) and write the result
# into STRING_RESULT. FormatMessageA, LocalFree and mciGetErrorStringA are
# API probes (emu.py). The throwers end in _CxxThrowException (compared).

THROWER_CODES = (0, 1, 2, 5, 0x57, 0x106, 0x113, 0x101, 0x80070002, 0x80070005, 0x8007000E, 0x80004005,
                 0x88780078, 0x00070005, 0x1FFF0000, 0x80060005)


def thrower_code(rng, pool) -> int:
    roll = rng.random()
    if roll < 0.25:
        return rng.getrandbits(32)
    if roll < 0.5:
        return (rng.getrandbits(32) & 0xE000FFFF) | 0x70000  # other Win32 HRESULTs
    return rng.choice(THROWER_CODES)


def code_exception(rng, pool, args):
    """An exception object at world 0: its message (+8) and code (+0x18)."""
    fields, _ = string_fields(rng, 0x08, STRING_SELF_BUFFER)
    return fields + [(0x18, thrower_code(rng, pool), 4)]


def message_or_location(rng, pool) -> int:
    return STRING_OTHER_PTR + 0x10 if rng.random() < 0.1 else STRING_OTHER_PTR


THROWER_STRINGS = member_strings((), (0x0, 0x10))


def message_destructor_spec(name, address):
    # Dead: start + 0x9d is the _Eos after erase(0, npos) (the new length is
    # 0, for which _Grow returns false); start + 0xbf decrements the count of
    # a buffer the split has just made unshared (as ~CDirectSoundException).
    return Spec(name, address, "thiscall", [], eax_mask=0, presets=member_strings((0x08,)),
                exempt_blocks=(address + 0x9d, address + 0xbf))


SPECS += [
    # Dead: 0x6132ed is the _Eos after erase(0, npos) of the description
    # temporary (the new length is 0, for which _Grow returns false).
    Spec("Win32_CHResult_Construct", 0x00613220, "thiscall",
         [message_or_location, thrower_code, one_of(STRING_OTHER_PTR + 0x10), mostly_derived],
         presets=THROWER_STRINGS, exempt_blocks=(0x006132ed,)),
    # ignore_bytes: the result's allocator byte is an uninitialized local of
    # the original (never read). Dead: 0x6137e5 is the _Eos after erase(0,
    # npos) of the system text (as above).
    Spec("Win32_CHResult_Describe", 0x006134d0, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=code_exception, ignore_bytes=(STRING_RESULT,), exempt_blocks=(0x006137e5,)),
    # Dead (both strings): the _Eos after erase(0, npos) (0x6133dd,
    # 0x61346f) and the count decrement after the split (0x6133ff, 0x613491).
    Spec("Win32_CHResult_Destroy", 0x00613340, "thiscall", [], eax_mask=0, presets=member_strings((0x08, 0x1c)),
         exempt_blocks=(0x006133dd, 0x006133ff, 0x0061346f, 0x00613491)),
    Spec("Win32_ThrowWin32Error", 0x00610de0, "fastcall",
         [text_or_null, text_or_null, anything, thrower_code, one_of(STRING_OTHER_PTR + 0x10)],
         presets=THROWER_STRINGS, new_fails=0.2, new_fails_size=0x2c),
    Spec("Win32_ThrowHResult", 0x00611050, "fastcall",
         [text_or_null, text_or_null, anything, thrower_code, one_of(STRING_OTHER_PTR + 0x10)],
         presets=THROWER_STRINGS, new_fails=0.2, new_fails_size=0x2c),
    Spec("Win32_CTimeout_Construct", 0x00615120, "thiscall", [message_ptr, mostly_derived], presets=string_world),
    Spec("Win32_ThrowTimeout", 0x00610ba0, "fastcall", [text_or_null, text_or_null, anything],
         presets=string_world, new_fails=0.2, new_fails_size=0x18),
    # Dead (both constructors): the inlined split of the description
    # temporary (0x613abb..0x613b0f, 0x61403b..0x61408f: Describe's result
    # never shares its buffer, its count is 0), the _Eos after erase(0, npos)
    # (0x613b47, 0x6140c7) and the count decrement (0x613b68 / 0x613b6c,
    # 0x6140e8 / 0x6140ec).
    Spec("Win32_CMMException_Construct", 0x00613a40, "thiscall", [message_ptr, thrower_code, mostly_derived],
         presets=string_world,
         exempt_blocks=(0x00613abb, 0x00613ac0, 0x00613aef, 0x00613b0f, 0x00613b47, 0x00613b68, 0x00613b6c)),
    Spec("Win32_CMMException_Describe", 0x00613cd0, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=code_exception, ignore_bytes=(STRING_RESULT,)),
    Spec("Win32_ThrowMMError", 0x006112a0, "fastcall", [text_or_null, text_or_null, anything, thrower_code],
         presets=string_world, new_fails=0.2, new_fails_size=0x1c),
    Spec("Win32_CMCIException_Construct", 0x00613fc0, "thiscall", [message_ptr, thrower_code, mostly_derived],
         presets=string_world,
         exempt_blocks=(0x0061403b, 0x00614040, 0x0061406f, 0x0061408f, 0x006140c7, 0x006140e8, 0x006140ec)),
    Spec("Win32_CMCIException_Describe", 0x00614250, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=code_exception, ignore_bytes=(STRING_RESULT,)),
    Spec("Win32_ThrowMCIError", 0x006114f0, "fastcall", [text_or_null, text_or_null, anything, thrower_code],
         presets=string_world, new_fails=0.2, new_fails_size=0x1c),
    message_destructor_spec("Win32_CRunTimeError_Destroy", 0x005b93c0),
    message_destructor_spec("Win32_COutOfMemory_Destroy", 0x00612790),
    message_destructor_spec("Win32_CProgrammingError_Destroy", 0x00612c80),
    message_destructor_spec("Win32_CAssertmentFailed_Destroy", 0x00612d80),
    message_destructor_spec("Win32_CTimeout_Destroy", 0x00615170),
    message_destructor_spec("Win32_CMMException_Destroy", 0x00613bd0),
    message_destructor_spec("Win32_CStructuredException_Destroy", 0x0060e490),
    message_destructor_spec("DirectX_CDirectInputException_Destroy", 0x005b94c0),
    message_destructor_spec("DirectX_CDirectDrawException_Destroy", 0x005be3e0),
    message_destructor_spec("DirectX_CDirectPlayException_Destroy", 0x005c0010),
    message_destructor_spec("Lobby_CDataError_Destroy", 0x00600400),
    message_destructor_spec("Lobby_CSyncError_Destroy", 0x00600770),
    message_destructor_spec("Lobby_CReparseError_Destroy", 0x00600ae0),
    # ~CException splits with _Grow + memcpy instead of assign (other block
    # addresses). Dead: the _Eos after erase (0x6108f7) and the count
    # decrement after the split (0x610919), as above.
    Spec("Win32_CException_Destroy", 0x00610830, "thiscall", [], eax_mask=0, presets=member_strings((0x08,)),
         exempt_blocks=(0x006108f7, 0x00610919)),
]


# -- session 58 (wip/framework-errors): the synchronization objects, threads
# and windows (win32_synchronize.cpp) --------------------------------------
#
# The object at world 0: handle at +8 (the CWin32Handle at +4), HWND at +4;
# a CMessagedThread's virtual-base table at SYNC_VBTABLE (entry 1 = the
# offset of its CThread part, whose thread id is at +0x14). The Windows
# calls are API probes (emu.py); a failed VERIFY runs the real
# ThrowWin32Error / ThrowTimeout and ends in _CxxThrowException. Their
# names are null or STRING_TEXT; 0x7a7868 (the location's "") is sometimes
# not empty (empty_text).
SYNC_VBTABLE = SCRATCH + 20 * SCRATCH_SLOT_BYTES


def sync_object(rng, pool, args):
    offset = rng.choice([0x10, 0x20, 0x24, 0x34])
    return [(0x04, rng.choice([0, 1, rng.getrandbits(32)]), 4), (0x08, rng.getrandbits(32), 4),
            (0x00, WORLD_BASE + SYNC_VBTABLE, 4), (SYNC_VBTABLE + 4, offset, 4),
            (offset + 0x14, rng.getrandbits(32), 4)]


def sync_name(rng, pool) -> int:
    return rng.choice([0, STRING_TEXT_PTR])


def sync_world(rng, pool, args):
    """sync_object and a name text at STRING_TEXT."""
    text = [(STRING_TEXT + i, rng.randint(1, 255), 1) for i in range(rng.randrange(0x20))]
    return sync_object(rng, pool, args) + text + [(STRING_TEXT + len(text), 0, 1)]


def sync_spec(name, address, args, exempt=()):
    # Dead (exempt): the first block is the free of the location's first
    # temporary, whose buffer (when 0x7a7868 is not empty) is always shared
    # with the location by then (count >= 1); the others are the code after
    # the ThrowWin32Error / ThrowTimeout call, which destroys the location
    # as if the throw returned.
    return Spec(name, address, "thiscall", args, presets=sync_world, globals=empty_text, exempt_blocks=exempt)


SPECS += [
    sync_spec("Win32_CEvent_Set", 0x0042cf80, [],
              exempt=(0x42d076, 0x42d0cd, 0x42d0e4, 0x42d0eb, 0x42d0f0, 0x42d118, 0x42d120, 0x42d122, 0x42d126, 0x42d14c, 0x42d158, 0x42d15c, 0x42d161, 0x42d16b, 0x42d16f, 0x42d185)),
    sync_spec("Win32_CEvent_Reset", 0x00523110, [],
              exempt=(0x523206, 0x52325d, 0x523274, 0x52327b, 0x523280, 0x5232a8, 0x5232b0, 0x5232b2, 0x5232b6, 0x5232dc, 0x5232e8, 0x5232ec, 0x5232f1, 0x5232fb, 0x5232ff, 0x523315)),
    sync_spec("Win32_CEvent_Pulse", 0x0047fc80, [],
              exempt=(0x47fd71, 0x47fdc8, 0x47fddf, 0x47fde6, 0x47fdeb, 0x47fe13, 0x47fe1b, 0x47fe1d, 0x47fe21, 0x47fe47, 0x47fe53, 0x47fe57, 0x47fe5c, 0x47fe66, 0x47fe6a, 0x47fe80)),
    sync_spec("Win32_CSemaphore_Release", 0x0053e830, [anything],
              exempt=(0x53e92d, 0x53e984, 0x53e99b, 0x53e9a2, 0x53e9a7, 0x53e9cf, 0x53e9d7, 0x53e9d9, 0x53e9dd, 0x53ea03, 0x53ea0f, 0x53ea13, 0x53ea18, 0x53ea22, 0x53ea26, 0x53ea3e)),
    sync_spec("Win32_CEvent_Create", 0x0060c530, [anything, anything, anything, sync_name],
              exempt=(0x60c63e, 0x60c695, 0x60c6ac, 0x60c6b3, 0x60c6b8, 0x60c6e0, 0x60c6e8, 0x60c6ea, 0x60c6ee, 0x60c714, 0x60c720, 0x60c724, 0x60c729, 0x60c733, 0x60c737, 0x60c73d)),
    sync_spec("Win32_CSemaphore_Create", 0x0060c7a0, [anything, anything, anything, sync_name],
              exempt=(0x60c8ae, 0x60c905, 0x60c91c, 0x60c923, 0x60c928, 0x60c950, 0x60c958, 0x60c95a, 0x60c95e, 0x60c984, 0x60c990, 0x60c994, 0x60c999, 0x60c9a3, 0x60c9a7, 0x60c9ad)),
    sync_spec("Win32_CMutex_Create", 0x0060ca30, [anything, anything, sync_name],
              exempt=(0x60cb3a, 0x60cb91, 0x60cba8, 0x60cbaf, 0x60cbb4, 0x60cbdc, 0x60cbe4, 0x60cbe6, 0x60cbea, 0x60cc10, 0x60cc1c, 0x60cc20, 0x60cc25, 0x60cc2f, 0x60cc33, 0x60cc39)),
    sync_spec("Win32_CWin32Waitable_Wait", 0x0060c060, [anything, lambda rng, pool: rng.choice([0, 1, 0x100, 0x101])],
              exempt=(0x60c1a3, 0x60c1f3, 0x60c20a, 0x60c211, 0x60c216, 0x60c23e, 0x60c246, 0x60c248, 0x60c24c, 0x60c272, 0x60c27e, 0x60c282, 0x60c287, 0x60c291, 0x60c295, 0x60c29b)),
    sync_spec("Win32_CThread_SetPriority", 0x0060e9d0, [anything],
              exempt=(0x60eacb, 0x60eb22, 0x60eb39, 0x60eb40, 0x60eb45, 0x60eb6d, 0x60eb75, 0x60eb77, 0x60eb7b, 0x60eba1, 0x60ebad, 0x60ebb3, 0x60ebb8, 0x60ebc2, 0x60ebc6, 0x60ebde)),
    sync_spec("Win32_CMessagedThread_PostThreadMessage", 0x0060f480, [anything, anything, anything],
              exempt=(0x60f59d, 0x60f5f4, 0x60f5fb, 0x60f600, 0x60f62a, 0x60f633, 0x60f635, 0x60f639, 0x60f65f, 0x60f66b, 0x60f671, 0x60f675, 0x60f67f, 0x60f683, 0x60f689)),
    sync_spec("Win32_CWindowBase_QueueMessage", 0x0060f9b0, [anything, anything, anything],
              exempt=(0x60fab6, 0x60fb0d, 0x60fb24, 0x60fb2b, 0x60fb30, 0x60fb58, 0x60fb60, 0x60fb62, 0x60fb66, 0x60fb8c, 0x60fb98, 0x60fb9c, 0x60fba1, 0x60fbab, 0x60fbaf, 0x60fbc7)),
    sync_spec("Win32_CWindowBase_Destroy", 0x0060fbf0, [],
              exempt=(0x60fced, 0x60fd44, 0x60fd5a, 0x60fd61, 0x60fd66, 0x60fd92, 0x60fd9a, 0x60fd9c, 0x60fda0, 0x60fdc6, 0x60fdd2, 0x60fdda, 0x60fde0, 0x60fdea, 0x60fdee, 0x60fe08, 0x60fe11)),
]


# -- session 58: CCDAudio Open, Close, DoPlay, ~CCDAudio (win32_cdaudio.cpp).
# mciSendCommandA is the emu.py API probe here (the import slot is left
# alone; it records the parameter blocks by message), so a failed check
# runs the real ThrowMCIError and ends in _CxxThrowException.
SPECS += [
    Spec("Win32_CCDAudio_Open", 0x00615740, "thiscall", [], presets=cd_world),
    Spec("Win32_CCDAudio_Close", 0x00615e20, "thiscall", [], presets=cd_world),
    Spec("Win32_CCDAudio_DoPlay", 0x00615ee0, "thiscall",
         [lambda rng, pool: rng.choice([0xFFFFFFFF, 1, 5, 99, rng.getrandbits(32)]),
          lambda rng, pool: rng.choice([0xFFFFFFFF, 0, 3, 50, 126, 127, rng.getrandbits(32)])], presets=cd_world, eax_mask=0),
    Spec("Win32_CCDAudio_Destroy", 0x00615500, "thiscall", [], presets=cd_world, eax_mask=0),
]


# -- wip/app-r4: Win32::CRegistryKey (win32_registry.cpp) --------------------
#
# The key object at world 0 (HKEY at +4: open or 0), a second key at
# REG_OTHER, a std::string at REG_STRING (no buffer, or STRING_TEXT), texts
# at STRING_TEXT; out-parameters point into REG_OUT (random lengths, so the
# probes write a few bytes). The registry functions are API probes (emu.py);
# a failed check runs the real ThrowWin32Error and ends in
# _CxxThrowException.
REG_OTHER = SCRATCH + 21 * SCRATCH_SLOT_BYTES
REG_STRING = REG_OTHER + 0x10
REG_OUT = SCRATCH + 22 * SCRATCH_SLOT_BYTES


def reg_world(rng, pool, args):
    text = [(STRING_TEXT + i, rng.randint(1, 255), 1) for i in range(rng.randrange(0x20))]
    key = lambda: rng.choice([0, 0, rng.getrandbits(32)]) if rng.random() < 0.3 else rng.getrandbits(32)
    sizes = [(REG_OUT + 4 * i, rng.choice([0, 1, 4, 8, 13, rng.getrandbits(32)]), 4) for i in range(32)]
    return text + [(STRING_TEXT + len(text), 0, 1), (0x04, key(), 4), (REG_OTHER + 4, key(), 4),
                   (REG_STRING + 4, rng.choice([0, WORLD_BASE + STRING_TEXT]), 4)] + sizes


def reg_out(rng, pool) -> int:
    return 0 if rng.random() < 0.25 else WORLD_BASE + REG_OUT + 4 * rng.randrange(32)


def reg_text(rng, pool) -> int:
    return 0 if rng.random() < 0.2 else STRING_TEXT_PTR


def reg_number(rng, pool) -> int:
    return rng.randrange(16) if rng.random() < 0.5 else rng.getrandbits(32)


def reg_spec(name, address, args, exempt=()):
    # Dead (exempt): as in sync_spec, the free of the location's first
    # temporary (its buffer is always shared by then) and the code after the
    # ThrowWin32Error call.
    return Spec(name, address, "thiscall", args, presets=reg_world, globals=empty_text, exempt_blocks=exempt)


REG_STRING_PTR = WORLD_BASE + REG_STRING
REG_OTHER_PTR = WORLD_BASE + REG_OTHER

# The dead blocks of each (see reg_spec): the free of the first temporary,
# then the code after the ThrowWin32Error call.
REG_DEAD = {
    0x006164a0: (0x6165bd, 0x61660b, 0x616621, 0x616628, 0x61662d, 0x616655, 0x61665d, 0x61665f, 0x616663,
                 0x616689, 0x616695, 0x61669b, 0x61669f, 0x6166a9, 0x6166ad, 0x6166b3),
    0x006166e0: (0x6167df, 0x61682d, 0x616843, 0x61684a, 0x61684f, 0x616877, 0x61687f, 0x616881, 0x616885,
                 0x6168ab, 0x6168b7, 0x6168bd, 0x6168c1, 0x6168cb, 0x6168cf, 0x6168d5),
    0x00616900: (0x616a0a, 0x616a58, 0x616a6e, 0x616a75, 0x616a7a, 0x616aa2, 0x616aaa, 0x616aac, 0x616ab0,
                 0x616ad6, 0x616ae2, 0x616ae8, 0x616aec, 0x616af6, 0x616afa, 0x616b00),
    0x00616b20: (0x616c26, 0x616c74, 0x616c8a, 0x616c91, 0x616c96, 0x616cc0, 0x616cc8, 0x616cca, 0x616cce,
                 0x616cf4, 0x616d00, 0x616d06, 0x616d0a, 0x616d14, 0x616d18, 0x616d1e),
    0x00616d50: (0x616e7c, 0x616eca, 0x616ee0, 0x616ee7, 0x616eec, 0x616f14, 0x616f1c, 0x616f1e, 0x616f22,
                 0x616f48, 0x616f54, 0x616f5a, 0x616f5e, 0x616f68, 0x616f6c, 0x616f72),
    0x00616f90: (0x6170bd, 0x61710e, 0x617125, 0x61712c, 0x617131, 0x617159, 0x617161, 0x617163, 0x617167,
                 0x61718d, 0x617199, 0x61719d, 0x6171a2, 0x6171ac, 0x6171b0, 0x6171b6),
    0x006175c0: (0x6176f5, 0x617746, 0x61775d, 0x617764, 0x617769, 0x617791, 0x617799, 0x61779b, 0x61779f,
                 0x6177c5, 0x6177d1, 0x6177d5, 0x6177da, 0x6177e4, 0x6177e8, 0x6177ee),
    0x00617810: (0x61791e, 0x61796f, 0x617985, 0x61798c, 0x617991, 0x6179b9, 0x6179c1, 0x6179c3, 0x6179c7,
                 0x6179ed, 0x6179f9, 0x6179ff, 0x617a03, 0x617a0d, 0x617a11, 0x617a17),
    0x00617c80: (0x617d8e, 0x617ddf, 0x617df5, 0x617dfc, 0x617e01, 0x617e29, 0x617e31, 0x617e33, 0x617e37,
                 0x617e5d, 0x617e69, 0x617e6f, 0x617e73, 0x617e7d, 0x617e81, 0x617e87),
    0x00618030: (0x61814a, 0x61819f, 0x6181a6, 0x6181ab, 0x6181d3, 0x6181dc, 0x6181de, 0x6181e2, 0x618208,
                 0x618214, 0x618218, 0x61821c, 0x618226, 0x61822a, 0x618230),
}
REG_RESULT = REG_OUT + 0x200
REG_RESULT_PTR = WORLD_BASE + REG_RESULT


def reg_by_value(rng, pool, args):
    """reg_world and the buffer of SetString's by-value string (args 1..4)."""
    fields = reg_world(rng, pool, args)
    fields.append((BY_VALUE_BUFFER, rng.choice([0, 0, 1, 2, 0xfd, 0xfe, 0xff]), 1))
    text = args[3] if rng.random() < 0.8 else rng.randrange(0x66)
    for i in range(text):
        fields.append((BY_VALUE_BUFFER + 1 + i, rng.randint(1, 255), 1))
    fields.append((BY_VALUE_BUFFER + 1 + text, 0, 1))
    return fields


SPECS += [
    reg_spec("Win32_CRegistryKey_Create", 0x006164a0,
             [reg_number, reg_text, reg_text, reg_number, reg_number, reg_number, reg_out], REG_DEAD[0x006164a0]),
    reg_spec("Win32_CRegistryKey_DeleteSubKey", 0x006166e0, [reg_text], REG_DEAD[0x006166e0]),
    reg_spec("Win32_CRegistryKey_Open", 0x00616900, [reg_number, reg_text, reg_number], REG_DEAD[0x00616900]),
    reg_spec("Win32_CRegistryKey_Close", 0x00616b20, [], REG_DEAD[0x00616b20]),
    reg_spec("Win32_CRegistryKey_QueryInfo", 0x00616d50, [reg_out] * 10, REG_DEAD[0x00616d50]),
    reg_spec("Win32_CRegistryKey_EnumKey", 0x00616f90, [reg_number, reg_out, reg_out, reg_out, reg_out, reg_out],
             REG_DEAD[0x00616f90]),
    reg_spec("Win32_CRegistryKey_EnumValue", 0x006175c0, [reg_number, reg_out, reg_out, reg_out, reg_out, reg_out],
             REG_DEAD[0x006175c0]),
    reg_spec("Win32_CRegistryKey_QueryValue", 0x00617810, [reg_text, reg_out, reg_out, reg_out],
             REG_DEAD[0x00617810]),
    reg_spec("Win32_CRegistryKey_SetValue", 0x00617c80, [reg_text, reg_number, reg_out, reg_number],
             REG_DEAD[0x00617c80]),
    reg_spec("Win32_CRegistryKey_ValueExists", 0x00618030, [reg_text], REG_DEAD[0x00618030]),
    reg_spec("Win32_CRegistryKey_GetSubKeyCount", 0x006171f0, []),
    reg_spec("Win32_CRegistryKey_GetValueCount", 0x00617320, []),
    reg_spec("Win32_CRegistryKey_QueryDword", 0x00617c40, [one_of(REG_STRING_PTR)]),
    reg_spec("Win32_CRegistryKey_SetDword", 0x00618000, [one_of(REG_STRING_PTR), anything]),
    # 0x61649b: alignment padding after the jmp.
    Spec("Win32_CRegistryKey_Destroy", 0x00616490, "thiscall", [], presets=reg_world, globals=empty_text,
         cover_until=0x0061649b, eax_mask=0),
    reg_spec("Win32_CRegistryKey_Copy", 0x00616460, [one_of(REG_OTHER_PTR)]),
    # From 0x61828e on: the next function (a static initializer) and padding.
    Spec("Win32_CRegistryKey_Assign", 0x00618260, "thiscall",
         [one_of(REG_OTHER_PTR, REG_OTHER_PTR, REG_OTHER_PTR, WORLD_BASE)], presets=reg_world, globals=empty_text,
         cover_until=0x0061828e),
    # Dead: 0x617b40.. the "" assigned when the buffer is null (after
    # ThrowOutOfMemory, which throws); 0x617c0a the _Eos of the text's
    # erase(0, npos) (_Grow(0) is false).
    Spec("Win32_CRegistryKey_QueryString", 0x00617a40, "thiscall", [one_of(REG_RESULT_PTR), one_of(REG_STRING_PTR)],
         presets=reg_world, globals=empty_text, new_fails=0.1, exempt_blocks=(0x617b40, 0x617b61, 0x617c0a)),
    # Dead (exempt): the _Eos of the value's erase(0, npos) (_Grow(0) is
    # false) and the count decrement (the erase unshares the buffer first).
    Spec("Win32_CRegistryKey_SetString", 0x00617eb0, "thiscall",
         [one_of(REG_STRING_PTR), below(256), one_of(0, WORLD_BASE + BY_VALUE_BUFFER + 1, WORLD_BASE + BY_VALUE_BUFFER + 1),
          below(0x60), below(0x80), lambda rng, pool: rng.choice([0, 1, 0x100, rng.getrandbits(32)])],
         presets=reg_by_value, globals=empty_text, eax_mask=0, exempt_blocks=(0x617fad, 0x617fcd)),
    Spec("Win32_CRegistryKey_GetSubKey", 0x00617220, "thiscall", [one_of(REG_RESULT_PTR), reg_number],
         presets=reg_world, globals=empty_text, new_fails=0.1),
    # Dead: 0x617445.. the "" assigned when the buffer is null (as above);
    # 0x617585 the _Eos of the name's erase(0, npos) (_Grow(0) is false).
    Spec("Win32_CRegistryKey_GetValueInfo", 0x00617350, "thiscall", [one_of(REG_RESULT_PTR), reg_number],
         presets=reg_world, globals=empty_text, new_fails=0.1, exempt_blocks=(0x617445, 0x617466, 0x617585)),
    # Dead (exempt): as in SetString, the _Eos and the count decrement.
    Spec("Win32_CRegistryValueInfo_Destroy", 0x00616320, "thiscall", [], eax_mask=0,
         presets=member_strings((0x04,)), exempt_blocks=(0x6163e2, 0x616403)),
    # From 0x61ab2e on: the next function (a static initializer).
    Spec("ScalarDeletingDestructor_61ab10", 0x0061ab10, "thiscall", [below(4)],
         callees={0x61aab0: (0, "thiscall", "probe")}, cover_until=0x0061ab2e),
]


# -- wip/logic-r4: the thread destructor chain (win32_thread_destructors.cpp) --
# ECX ("self", the CWin32Handle part at +4) = THREAD_SELF; each destructor's
# next base destructor and the list code are probed; the bag (+0x10), the
# owned object (+0x38, its +4 part) and the critical section (+0x34) are
# 0 or objects in the world with FAKE_VTABLE (slot 0 probed); the running
# flag (+0x18 bit 2) and CoInit flag (+0x40) random. ThrowAssertmentFailed
# ends the run as a throw.
THREAD_SELF_OFFSET = 0x10004
THREAD_SELF = WORLD_BASE + THREAD_SELF_OFFSET
THREAD_OBJECTS = 0x11000


def thread_parts(rng, pool, args):
    full = THREAD_SELF_OFFSET - 4
    fields = [(full + 0x18, rng.choice([0, 4, rng.getrandbits(8)]), 1),
              (full + 0x40, rng.choice([0, 0, 1, rng.getrandbits(32)]), 4)]
    for at, target, part in ((0x10, 0x000, 0), (0x34, 0x100, None), (0x38, 0x200, 4)):
        present = rng.random() < 0.7
        fields.append((full + at, WORLD_BASE + THREAD_OBJECTS + target if present else 0, 4))
        if part is not None:
            fields.append((THREAD_OBJECTS + target + part, FAKE_VTABLE, 4))
    return fields


def thread_self(rng, pool):
    return THREAD_SELF


SPECS += [
    Spec("Win32_CWin32Handle_Destroy", 0x0060beb0, "fastcall", [thread_self, anything], presets=thread_parts,
         callees={0x0060bf20: (0, "thiscall", "probe")}, eax_mask=0),
    Spec("Win32_CWin32Waitable_Destroy", 0x0060bfe0, "fastcall", [thread_self, anything], presets=thread_parts,
         callees={0x0060b560: (0, "thiscall", "probe"), 0x0060bf20: (0, "thiscall", "probe")}, virtuals={0: 1}, eax_mask=0),
    # EAX: ~CWin32Waitable's in the original, 0 in ours (callers ignore it).
    Spec("Win32_CThread_Destroy", 0x0060dff0, "fastcall", [thread_self, anything], presets=thread_parts,
         eax_mask=0, virtuals={0: 1},
         callees={0x0060b560: (0, "thiscall", "probe"), 0x0060bf20: (0, "thiscall", "probe"),
                  0x006119b0: (1, "thiscall", "throw")}),
    Spec("Win32_CCriticalSection_Destroy", 0x0060d660, "fastcall", [thread_self, anything], eax_mask=0),
    Spec("DirectX_CGameThread_Destroy", 0x005b60a0, "fastcall", [thread_self, anything], presets=thread_parts,
         eax_mask=0, callees={0x0060d660: (0, "thiscall", "probe"), 0x0060b560: (0, "thiscall", "probe"),
                                0x0060bf20: (0, "thiscall", "probe"), 0x006119b0: (1, "thiscall", "throw")},
         virtuals={0: 1}),
]


# -- wip/menus-r5: win32_app_members.cpp --------------------------------------
# Objects at world offset 0 (thiscall) or 0x100 (~CApplication, whose this
# is 0x14 into the object: its vbtable in scratch slot 0). GetTimeout's
# kinds 0..3 (2 and 3 read the data behind the tables, as the original);
# -debug 0, 1 or any value. The asserts end the run as a throw.
def am_debug(rng, pool, args):
    return [(0x007e916c, rng.choice([0, 1, rng.getrandbits(32)]), 4)]


def am_application(rng, pool, args):
    displacement = 0x10 + 4 * rng.randrange(8)
    return [(0x100 - 0x10, WORLD_BASE + SCRATCH, 4), (SCRATCH + 4, displacement, 4)]


AM_ASSERT = {0x006119b0: (1, "thiscall", "throw")}

SPECS += [
    Spec("Win32_CWindow_Construct", 0x0060fe50, "thiscall", []),
    Spec("Win32_CMainWindow_Construct", 0x006100a0, "thiscall", []),
    Spec("DirectX_CDirectXMainWindow_Construct", 0x005b8fc0, "thiscall", []),
    Spec("DirectX_CGameMainWindow_Construct", 0x005b5cf0, "thiscall", []),
    Spec("Win32_CSemaphore_Construct", 0x0060c770, "thiscall", []),
    Spec("Win32_CMutex_Construct", 0x0060c9e0, "thiscall", []),
    Spec("Win32_CWin32Waitable_IsSame", 0x0060c500, "thiscall", [one_of(WORLD_BASE, WORLD_BASE + 4, 0)]),
    Spec("Win32_GetTimeout", 0x0060df50, "fastcall", [below(4), anything], globals=am_debug),
    Spec("DirectX_GetTimeout", 0x005b8c10, "fastcall", [below(4), anything], globals=am_debug),
    Spec("Win32_CApplication_Destroy", 0x0060ed50, "fastcall", [one_of(WORLD_BASE + 0x100), anything],
         presets=am_application, eax_mask=0),
    Spec("Win32_CMessageQueue_OnIdle", 0x0060d720, "thiscall", [], eax_mask=0, callees=AM_ASSERT),
    Spec("Win32_CApplication_Start", 0x0060ed90, "thiscall", [], eax_mask=0, callees=AM_ASSERT),
    Spec("Win32_CWindowedApp_Start", 0x0060f860, "thiscall", [], eax_mask=0, callees=AM_ASSERT),
]


# -- wip/menus-r5: CThread::Start, Show, HasPendingMessage, CCriticalSection,
# CGameThread::OnExit (win32_synchronize.cpp). The object as in sync_spec;
# _beginthreadex 0x62279a probed (a CRT function that would start a thread;
# its handle 0 / 1 / random); the Windows calls are API probes.
SPECS += [
    # Dead as in sync_spec: 0x60e179 frees the location's first temporary,
    # still shared; 0x60e1cd..0x60e28a destroy the location after the
    # never-returning ThrowWin32Error.
    Spec("Win32_CThread_Start", 0x0060e060, "thiscall", [anything], presets=sync_world, globals=empty_text,
         callees={0x0062279a: (6, "cdecl", "probe")},
         exempt_blocks=(0x60e179, 0x60e1cd, 0x60e1e3, 0x60e1ea, 0x60e1ef, 0x60e217, 0x60e21f, 0x60e221, 0x60e225,
                        0x60e24b, 0x60e257, 0x60e25f, 0x60e26d, 0x60e277, 0x60e27b, 0x60e281, 0x60e28a)),
    Spec("Win32_CWindowBase_Show", 0x0060fe40, "thiscall", [], presets=sync_world, eax_mask=0),
    Spec("Win32_CMessageQueue_HasPendingMessage", 0x0060d9e0, "stdcall", []),
    Spec("Win32_CCriticalSection_Construct", 0x0060d650, "thiscall", []),
    Spec("DirectX_CGameThread_OnExit", 0x005b6470, "thiscall", []),
]


# -- wip/menus-r5: WideToNarrowString (wide_strings.cpp) ----------------------
# fastcall: ECX = the result object (scratch slot 1), EDX = the source at
# world 0x100, its buffer in scratch slot 2 (count byte 0): no zero
# characters (a zero piece loops for ever in both), ASCII, Latin-1 and
# characters above 0xff (wcstombs's -1; the unterminated buffer then reads
# the bump allocator's lazily random bytes, the same for both). The
# The CRT's wcstombs 0x622308 can't run here (its locale lock and errno
# need InterlockedIncrement and the thread's TLS): a probe modelling the C
# locale (characters up to 0xff copied, the zero included, at most `count`
# bytes; a larger one: -1, the bytes before it written); the in-process
# test runs the real one. The
# result's allocator byte (+0) is an uninitialized stack byte of the
# original: ignored (ours writes 0); the self-test pairs a wrong version
# that drops the last character, so the bytes next to it count.
W2N_RESULT = SCRATCH + SCRATCH_SLOT_BYTES
W2N_TEXT = SCRATCH + 2 * SCRATCH_SLOT_BYTES


def w2n_source(rng, pool, args):
    length = rng.choice([0, 0, 1, 2, rng.randrange(30), rng.randrange(30)])
    ptr = 0 if length == 0 and rng.random() < 0.5 else WORLD_BASE + W2N_TEXT + 2
    out = [(0x100, rng.getrandbits(8), 1), (0x104, ptr, 4), (0x108, length, 4), (0x10c, length, 4),
           (W2N_TEXT + 1, 0, 1)]
    for k in range(length):
        roll = rng.random()
        word = rng.randrange(0x20, 0x7f) if roll < 0.7 else (rng.randrange(0x80, 0x100) if roll < 0.9
                                                              else rng.randrange(0x100, 0x10000))
        out.append((W2N_TEXT + 2 + 2 * k, word, 2))
    out.append((W2N_TEXT + 2 + 2 * length, 0, 2))
    return out


def w2n_wcstombs(machine, ecx, args, h):
    to, source, count = args
    out, result = bytearray(), None
    for k in range(count):
        word = int.from_bytes(machine.guest_read(source + 2 * k, 2), "little")
        if word > 0xff:
            result = 0xFFFFFFFF
            break
        out.append(word)
        if word == 0:
            result = k
            break
    if out:
        machine.guest_write(to, bytes(out))
    return len(out) if result is None else result


W2N_CALLEES = {0x00622308: (3, "cdecl", "probe", w2n_wcstombs)}

SPECS += [
    Spec("WideToNarrowString", 0x0060b6a0, "fastcall", [one_of(WORLD_BASE + W2N_RESULT), one_of(WORLD_BASE + 0x100)],
         presets=w2n_source, globals=null_string_count, ignore_bytes=(W2N_RESULT,), new_fails=0.05,
         callees=W2N_CALLEES,
         # Dead: 0x60b710, a source without buffer but with a length (it
         # would convert "" for ever); 0x60b809, the local's _Eos after
         # erase(0, npos) (_Grow(0) is false).
         exempt_blocks=(0x0060b710, 0x0060b809)),
]
SELF_TEST += [
    Spec("WrongWideToNarrowString", 0x0060b6a0, "fastcall",
         [one_of(WORLD_BASE + W2N_RESULT), one_of(WORLD_BASE + 0x100)], presets=w2n_source,
         ignore_bytes=(W2N_RESULT,), callees=W2N_CALLEES),
    # Right results, but it calls itself by its original address.
    Spec("RecursingWideToNarrowString", 0x0060b6a0, "fastcall",
         [one_of(WORLD_BASE + W2N_RESULT), one_of(WORLD_BASE + 0x100)], presets=w2n_source,
         ignore_bytes=(W2N_RESULT,), callees=W2N_CALLEES),
]


# -- session-r17: NarrowToWideString (wide_strings.cpp) ---------------------
# The same shape: ECX = the result (scratch slot 1), EDX = the source at
# world 0x100 (a std::string), its buffer in scratch slot 2 (count byte 0):
# no zero characters (a zero piece loops for ever in both). The CRT's
# mbstowcs 0x622587 and _mbsnbcnt 0x622543 can't run here (locale lock):
# probes modelling the C locale (bytes widened, the zero included, at most
# `count` characters; _mbsnbcnt = strlen). The result's allocator byte is
# the original's stack garbage: ignored.
def n2w_source(rng, pool, args):
    length = rng.choice([0, 0, 1, 2, rng.randrange(30), rng.randrange(30)])
    ptr = 0 if length == 0 and rng.random() < 0.5 else WORLD_BASE + W2N_TEXT + 2
    out = [(0x100, rng.getrandbits(8), 1), (0x104, ptr, 4), (0x108, length, 4), (0x10c, length, 4),
           (W2N_TEXT + 1, 0, 1)]
    for k in range(length):
        out.append((W2N_TEXT + 2 + k, rng.randrange(0x20, 0x7f) if rng.random() < 0.7 else rng.randrange(0x80, 0x100), 1))
    out.append((W2N_TEXT + 2 + length, 0, 1))
    return out


def n2w_mbstowcs(machine, ecx, args, h):
    to, source, count = args
    out, written = bytearray(), 0
    for k in range(count):
        byte = machine.guest_read(source + k, 1)[0]
        out += bytes((byte, 0))
        if byte == 0:
            break
        written += 1
    if out:
        machine.guest_write(to, bytes(out))
    return written


def n2w_mbsnbcnt(machine, ecx, args, h):
    n = 0
    while machine.guest_read(args[0] + n, 1)[0] != 0:
        n += 1
    return n


N2W_CALLEES = {0x00622587: (3, "cdecl", "probe", n2w_mbstowcs), 0x00622543: (2, "cdecl", "probe", n2w_mbsnbcnt)}

SPECS += [
    Spec("NarrowToWideString", 0x0060b840, "fastcall", [one_of(WORLD_BASE + W2N_RESULT), one_of(WORLD_BASE + 0x100)],
         presets=n2w_source, globals=null_string_count, ignore_bytes=(W2N_RESULT,), new_fails=0.05,
         callees=N2W_CALLEES,
         # Dead: 0x60b8ac / 0x60b8c9, a source without buffer but with a
         # length (it would convert "" for ever); 0x60b97d, the local's
         # delete (the result's assign has shared its buffer, so its count
         # byte is at least 1; an empty piece would loop for ever).
         exempt_blocks=(0x0060b8ac, 0x0060b8c9, 0x0060b97d)),
]
SELF_TEST += [
    Spec("WrongNarrowToWideString", 0x0060b840, "fastcall",
         [one_of(WORLD_BASE + W2N_RESULT), one_of(WORLD_BASE + 0x100)], presets=n2w_source,
         ignore_bytes=(W2N_RESULT,), callees=N2W_CALLEES),
]

# -- Win32::CCriticalSection::Enter / Leave, Win32::CLock (win32_locks.cpp,
# wip/text-r6). The section / lock at world 0 (Enter/LeaveCriticalSection
# are API probes recording the section's address); the lock's section
# pointer is world 0x40 or anything.
def lock_world(rng, pool, args):
    return [(0, rng.choice([WORLD_BASE + 0x40, WORLD_BASE + 0x40, rng.getrandbits(32)]), 4)]


SPECS += [
    Spec("Win32_CCriticalSection_Enter", 0x0060d670, "thiscall", []),
    Spec("Win32_CCriticalSection_Leave", 0x0060d680, "thiscall", []),
    Spec("Win32_CLock_Construct", 0x0060da00, "thiscall", [one_of(WORLD_BASE + 0x40, WORLD_BASE + 0x80)]),
    Spec("Win32_CLock_Destroy", 0x0060da20, "thiscall", [], presets=lock_world,
         exempt_blocks=(0x60da27,), eax_mask=0),  # the alignment padding after the tail jump
]


# -- wip/cursor-r7: DirectX::CGameThread / CGameDrawThread (directx_draw_thread.cpp)
# The thread at world 0 (its vtable FAKE_VTABLE where virtual slots are
# called), the drawer +0x44 null or GDT_DRAWER (vtable FAKE_VTABLE too:
# slots 0 delete, 7 (0x1c) Initialize, 8 (0x20) Shutdown); slot 12 (0x30,
# CreateDrawer) may set +0x44, Shutdown may clear it. g_app (0x7e9168) null
# or GDT_APP, whose +4 points at a vbtable with a small offset.
# Win32::ThrowOutOfMemory ends the run as a throw. The catch handlers
# (OnStart 0x5b6641.., Step 0x5b66ee..) run only for exceptions thrown by
# the virtual calls (in-process: the *_MatchesOriginal tests throw
# CAppNotActiveException*, CTimeout* and CHResult* from them).
GDT_DRAWER = SCRATCH
GDT_APP = SCRATCH + SCRATCH_SLOT_BYTES
GDT_VBTABLE = SCRATCH + 2 * SCRATCH_SLOT_BYTES


def gdt_thread(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (0x44, rng.choice([0, WORLD_BASE + GDT_DRAWER]), 4), (GDT_DRAWER, FAKE_VTABLE, 4)]


def gdt_app_globals(rng, pool, args):
    return [(0x007e9168, rng.choice([0, WORLD_BASE + GDT_APP]), 4)]


def gdt_app(rng, pool, args):
    return [(GDT_APP + 4, WORLD_BASE + GDT_VBTABLE, 4), (GDT_VBTABLE + 4, rng.randrange(-8, 64) & 0xFFFFFFFF, 4)]


def gdt_set_drawer(machine, ecx, args, h):
    if h % 4:
        machine.guest_write(WORLD_BASE + 0x44, struct.pack("<I", WORLD_BASE + GDT_DRAWER))


def gdt_clear_drawer(machine, ecx, args, h):
    if h % 4 == 0:
        machine.guest_write(WORLD_BASE + 0x44, struct.pack("<I", 0))


SPECS += [
    Spec("DirectX_CGameThread_Start", 0x005b6130, "thiscall", [], presets=gdt_app, globals=gdt_app_globals,
         callees={0x0060e060: (1, "thiscall", "probe")}),
    # EAX of slots 9 and 10 (here and below): not used, CGameThread::Main 0x5b63d0 is their only caller.
    Spec("DirectX_CGameThread_OnActivate", 0x005b6520, "thiscall", [anything], eax_mask=0),
    # (with CGameThread's constructor, as DirectX_CGameThread_Construct below)
    Spec("DirectX_CGameDrawThread_Construct", 0x005b6530, "thiscall", [], new_fails=0.3,
         new_fails_size=(0x14, 0x18), callees={0x00610960: (1, "thiscall", "throw")}),
    # ECX = the CWin32Handle part, 4 bytes into the object.
    Spec("DirectX_CGameDrawThread_Destroy", 0x005b65a0, "fastcall", [thread_self, anything], presets=thread_parts,
         callees={0x0060d660: (0, "thiscall", "probe"), 0x0060b560: (0, "thiscall", "probe"),
                  0x0060bf20: (0, "thiscall", "probe"), 0x006119b0: (1, "thiscall", "throw")},
         virtuals={0: 1}, eax_mask=0),
    Spec("DirectX_CGameDrawThread_StartWithWindow", 0x005b65c0, "thiscall", [anything],
         callees={0x005b6130: (0, "thiscall", "probe")}),
    Spec("DirectX_CGameDrawThread_OnStart", 0x005b65d0, "thiscall", [], presets=gdt_thread,
         virtuals={0x30: 0, 0x1c: 1}, virtual_effects={0x30: gdt_set_drawer},
         callees={0x005b6160: (0, "thiscall", "probe"), 0x00610960: (1, "thiscall", "throw")},
         exempt_blocks=(0x5b6641, 0x5b664b, 0x5b6651)),  # catch (...) (see above)
    # EAX: without a drawer the caller's (CThread::Execute ignores slot 6's EAX).
    Spec("DirectX_CGameDrawThread_OnExit", 0x005b6670, "thiscall", [], presets=gdt_thread, eax_mask=0,
         virtuals={0x20: 0, 0x0: 1}, virtual_effects={0x20: gdt_clear_drawer},
         callees={0x005b6470: (0, "thiscall", "probe")}),
    Spec("DirectX_CGameDrawThread_Step", 0x005b66a0, "thiscall", [], presets=gdt_thread, virtuals={0x34: 1}, eax_mask=0,
         exempt_blocks=(0x5b66ee, 0x5b66f5, 0x5b66fb)),  # catch (CAppNotActiveException*) (see above)
    Spec("DirectX_CGameDrawThread_OnActivate", 0x005b6710, "thiscall", [anything], eax_mask=0),
]


# -- wip/cursor-r7: CDirectDrawDevice::IsEqual, CGameDrawer's constructor
# and Shutdown (directx_drawer_lifetime.cpp)
# IsEqual: the GUID at world 0 against one in the scratch area (equal, one
# byte apart, or random). The constructor's member constructors are
# probed. Shutdown: the drawer's slot 2 (0x08) probed; the palette list +0x28
# with vtable FAKE_VTABLE + 0x100 (its slot 1 probed as 0x104); get(0) is
# probed and hands out the links at GDL_LINKS (or none), emptying the list
# (+0x30 = 0) at random; the links' palettes null or objects with vtable
# FAKE_VTABLE + 0x200 (slot 0 probed as 0x200).
GDL_LINKS = SCRATCH
GDL_PALETTES = SCRATCH + 0x100


def gdl_guids(rng, pool, args):
    guid = rng.getrandbits(128)
    other = rng.choice([guid, guid ^ (rng.randrange(1, 256) << (8 * rng.randrange(16))), rng.getrandbits(128)])
    return [(0, guid & (2**64 - 1), 8), (8, guid >> 64, 8), (SCRATCH, other & (2**64 - 1), 8), (SCRATCH + 8, other >> 64, 8)]


def gdl_shutdown(rng, pool, args):
    fields = [(0, FAKE_VTABLE, 4), (0x28, FAKE_VTABLE + 0x100, 4),
              (0x30, rng.choice([0, WORLD_BASE + GDL_LINKS]), 4)]
    for i in range(4):
        fields.append((GDL_LINKS + 8 * i + 4, rng.choice([0, WORLD_BASE + GDL_PALETTES + 4 * i]), 4))
        fields.append((GDL_PALETTES + 4 * i, FAKE_VTABLE + 0x200, 4))
    return fields


def gdl_get_effect(machine, ecx, args, h):
    if h % 3 == 0:
        machine.guest_write(WORLD_BASE + 0x30, struct.pack("<I", 0))
    return 0 if (h >> 8) % 8 == 0 else WORLD_BASE + GDL_LINKS + 8 * ((h >> 16) % 4)


SPECS += [
    Spec("DirectX_CDirectDrawDevice_IsEqual", 0x005b69c0, "thiscall", [one_of(WORLD_BASE + SCRATCH)],
         presets=gdl_guids),
    Spec("DirectX_CGameDrawer_Construct", 0x005b6c80, "thiscall", [one_of(0, WORLD_BASE + SCRATCH)]),
    Spec("DirectX_CGameDrawer_Shutdown", 0x005b6f00, "thiscall", [], presets=gdl_shutdown,
         virtuals={0x08: 0, 0x104: 1, 0x200: 1},
         callees={0x0060b500: (1, "thiscall", "probe", gdl_get_effect), 0x0060b560: (0, "thiscall", "probe"),
                  0x005b8080: (1, "thiscall", "probe")}),
]


# -- GameConfig::IsValidSerial (game_config_serial.cpp, wip/console-r8) -------
# The serial is a std::string in scratch slot 5 (its buffer in slot 6):
# mostly 24 digits with the dashes in place (sometimes another character or
# length, a missing dash, no buffer), sometimes one of the three blacklisted
# serials (read from S3.EXE; never quoted). The check digits are random, so
# about one shaped case in a hundred passes both. Dead block 0x411d8c: the
# inlined compare("") of a null blacklist entry (all three are non-null);
# 0x411f3c: the inlined operator[]'s "no buffer" branch for character 13
# (a string without a buffer already failed at the first dash).
SERIAL_STRING = SCRATCH + 5 * SCRATCH_SLOT_BYTES
SERIAL_BUFFER = SCRATCH + 6 * SCRATCH_SLOT_BYTES
_SERIAL_BLACKLIST: list[bytes] = []


def serial_blacklist() -> list[bytes]:
    if not _SERIAL_BLACKLIST:
        import struct

        import pefile
        pe = pefile.PE(S3_EXE_PATH, fast_load=True)
        pointers = struct.unpack("<3I", pe.get_data(0x697108 - 0x400000, 12))
        for p in pointers:
            _SERIAL_BLACKLIST.append(pe.get_data(p - 0x400000, 64).split(b"\0")[0])
    return _SERIAL_BLACKLIST


def serial_world(rng, pool, args):
    roll = rng.random()
    if roll < 0.08:
        text = rng.choice(serial_blacklist())
    else:
        length = 24 if rng.random() < 0.85 else rng.randrange(30)
        chars = [rng.choice(b"0123456789") if rng.random() < 0.95 else rng.randint(1, 255) for _ in range(length)]
        if length == 24:
            for dash in (4, 9, 14, 19):
                if rng.random() < 0.97:
                    chars[dash] = ord("-")
        text = bytes(chars)
    fields = [(SERIAL_STRING, rng.getrandbits(8), 1)]
    if rng.random() < 0.03:
        fields += [(SERIAL_STRING + 4, 0, 4), (SERIAL_STRING + 8, rng.choice([0, 24]), 4), (SERIAL_STRING + 12, 0, 4)]
        return fields
    fields.append((SERIAL_BUFFER, rng.choice([0, 1, 0xff]), 1))
    for i, c in enumerate(text):
        fields.append((SERIAL_BUFFER + 1 + i, c, 1))
    fields.append((SERIAL_BUFFER + 1 + len(text), 0, 1))
    fields += [(SERIAL_STRING + 4, WORLD_BASE + SERIAL_BUFFER + 1, 4), (SERIAL_STRING + 8, len(text), 4),
               (SERIAL_STRING + 12, max(len(text), 0x1f), 4)]
    return fields


def serial_atoi_text(machine, ecx, args):
    """atoi's argument by contents (a stack buffer of each function's own)."""
    return (machine.guest_read(args[0], 10),)


SPECS += [
    # The CRT's atoi (0x61f39d) is probed (its locale tables aren't set up in
    # the emulator), its text recorded by contents.
    Spec("GameConfig_IsValidSerial", 0x00411d10, "thiscall", [lambda rng, pool: WORLD_BASE + SERIAL_STRING],
         eax_mask=0xff, presets=serial_world, exempt_blocks=(0x00411d8c, 0x00411f3c),
         callees={0x0061f39d: (1, "cdecl", "probe", None, serial_atoi_text)}),
]


# -- GameConfig constructor / destructor, FontName, the campaign ids
# (game_config_members.cpp, wip/console-r8). `this` is the world. ---------
# The constructor: the two vector constructors (verified) run, the font
# name's temporaries too. ignore_bytes: the strings' allocator bytes, an
# uninitialized byte of the original's frame. The destructor: consistent
# strings everywhere (string_fields, texts in scratch slots 10..23), the two
# out-of-line vector destructors probed (dead block 0x40d6ce: the inlined
# _Tidy(true) of +4 decrementing a shared count; the erase before it has
# split a shared buffer). FontName: as GameConfig_StartMap
# on +0x134 (the same inlined copy; dead: 0x41309f a length above npos, and
# in the copy-to-itself case the _Xran call 0x4130b0 and the erase
# 0x4130cb / 0x4130f2). The campaign ids: the sorted int vector +0x16c has
# its real vtable (WCValSortedVector<int>, whose find and comparison run as
# original code), 0..6 sorted small ids in scratch slot 24 with room for
# one more (insertAt grows it otherwise, also tested).
CONFIG_STRING_OFFSETS = (0x04, 0x14, 0x9c, 0xac, 0xc0, 0xd0, 0xe0, 0xf0, 0x100, 0x110, 0x134, 0x15c)
CONFIG_IDS = SCRATCH + 24 * SCRATCH_SLOT_BYTES


def config_all_strings(rng, pool, args):
    fields = []
    for n, offset in enumerate(CONFIG_STRING_OFFSETS):
        more, _ = string_fields(rng, offset, SCRATCH + (10 + n) * SCRATCH_SLOT_BYTES)
        fields += more
    # The two vectors: 0..2 empty strings, ids (or no block).
    names = SCRATCH + 9 * SCRATCH_SLOT_BYTES
    fields += [(0x3c + 8, rng.choice([0, WORLD_BASE + names, WORLD_BASE + names]), 4), (0x3c + 0x10, rng.randrange(3), 4),
               (names + 4, 0, 4), (names + 0x14, 0, 4),
               (0x16c + 8, rng.choice([0, WORLD_BASE + CONFIG_IDS]), 4), (0x16c + 0x10, rng.randrange(3), 4)]
    return fields


def config_font_name(rng, pool, args):
    fields, _ = string_fields(rng, 0x134, CONFIG_TEXT)
    return fields


def config_campaign_ids(rng, pool, args):
    length = rng.randrange(7)
    ids = sorted(rng.randrange(-2, 12) for _ in range(length))
    capacity = length + rng.choice([0, 1, 1, 3])
    fields = [(0x16c, 0x655a0c, 4), (0x170, 0, 4), (0x174, WORLD_BASE + CONFIG_IDS if capacity else 0, 4),
              (0x178, capacity, 4), (0x17c, length, 4), (0x180, length, 4), (0x184, rng.choice([0, 5]), 4)]
    for i, v in enumerate(ids):
        fields.append((CONFIG_IDS + 4 * i, v & 0xFFFFFFFF, 4))
    return fields


def config_campaign_id(rng, pool):
    return rng.randrange(-3, 13) & 0xFFFFFFFF


SPECS += [
    Spec("GameConfig_Construct", 0x0040d170, "thiscall", [], ignore_bytes=CONFIG_STRING_OFFSETS),
    Spec("GameConfig_Destruct", 0x0040d470, "thiscall", [], eax_mask=0, presets=config_all_strings,
         exempt_blocks=(0x0040d6ce,)),
    Spec("GameConfig_FontName", 0x00413070, "thiscall",
         [lambda rng, pool: WORLD_BASE + (0x134 if rng.random() < 0.1 else CONFIG_OUT + 4 * rng.randrange(8))],
         presets=config_font_name, globals=null_string_count,
         exempt_blocks=(0x0041309f, 0x004130b0, 0x004130cb, 0x004130f2)),
    Spec("GameConfig_HasCampaignId", 0x00413ee0, "thiscall", [config_campaign_id], eax_mask=0xFF,
         presets=config_campaign_ids),
    Spec("GameConfig_SetCampaignId", 0x00413f20, "thiscall", [config_campaign_id, string_bool], eax_mask=0,
         presets=config_campaign_ids),
]


# -- CConsoleThread::vf06 / vf07, String_Refcnt, the string vector's
# Equals, ostream_ApplyManipulator (console_thread_small.cpp, wip/console-r8).
# `this` is the world; vf07's state +0x44 is 0, 1 or another value (the
# assert is probed as a throw). Equals: two strings in scratch (string_world's
# `this` and second string; a's text pointer is used without a null check,
# as in the original, so a has a buffer whenever its length is not 0).
# ApplyManipulator: the manipulator is a small verified function of S3.EXE
# (String_Refcnt as a cdecl callee is not possible), so it is probed:
# std::string::c_str 0x411fc0 (recorded with its stack argument).
def cts_state(rng, pool, args):
    return [(0x44, rng.choice([0, 0, 1, 1, 2, rng.getrandbits(32)]), 4)]


SPECS += [
    Spec("CConsoleThread_vf06", 0x00405b00, "thiscall", [scratch(0)], max_cases=200),
    Spec("CConsoleThread_vf07", 0x00405b10, "thiscall", [], presets=cts_state,
         callees={0x006119b0: (1, "thiscall", "throw")}),
    Spec("String_Refcnt", 0x00409e50, "thiscall", [anything], max_cases=200),
    Spec("WCValOrderedVector_String_Equals", 0x00409bd0, "stdcall",
         [lambda rng, pool: WORLD_BASE + STRING_SELF, lambda rng, pool: WORLD_BASE + STRING_OTHER],
         eax_mask=0xff, presets=string_world),
    Spec("ostream_ApplyManipulator", 0x004063f0, "thiscall", [lambda rng, pool: 0x00411fc0],
         callees={0x00411fc0: (1, "cdecl", "probe")}),
]


# -- CConsoleThread's state handling (console_thread_small.cpp,
# wip/console-r8). The thread is the world: its vtable FAKE_VTABLE (slots 4
# and 5, offsets 0x10 / 0x14), the embedded objects +0x68 / +0x7c too (slot
# 1, offset 4), the objects +0x4c / +0x50 and g_graphicsDataLock (a global
# set per case) world objects whose +4 subobject has FAKE_VTABLE (slot 0,
# the deleting destructor with 1 argument), each sometimes null; +0x60 and
# +0xa4 world objects or null (freed with the emulator's operator delete).
# Every callee is probed (the window's Lobby_sub_45ae60, PostMessage, the
# base class's OnThreadMessage, Shutdown, App_sub_405a50,
# ~CMenuSharedData, Net_sub_470170, IsMultiplayer (0 or 1), Reset; in
# OnThreadMessage, CountStartupStep and SetGameState). OnThreadMessage's
# ECX is the world + 0x104 ("fastcall": args[0] in ECX).
CST_OBJECTS = SCRATCH + 29 * SCRATCH_SLOT_BYTES


def cst_thread(rng, pool, args):
    fields = [(0, FAKE_VTABLE, 4), (0x68, FAKE_VTABLE, 4), (0x7c, FAKE_VTABLE, 4),
              (0x44, rng.choice([0, 1, 1, 2, rng.getrandbits(32)]), 4), (0xb4, rng.randrange(5), 4)]
    key = rng.randrange(3)
    fields.append((0xb8, key, 4))
    for n, offset in enumerate((0x4c, 0x50)):
        obj = CST_OBJECTS + 0x40 * n
        fields += [(offset, 0 if rng.random() < 0.2 else WORLD_BASE + obj, 4), (obj + 4, FAKE_VTABLE, 4)]
    for n, offset in enumerate((0x60, 0xa4)):
        fields.append((offset, 0 if rng.random() < 0.2 else WORLD_BASE + CST_OBJECTS + 0x100 + 0x40 * n, 4))
    fields.append((CST_OBJECTS + 0x84, FAKE_VTABLE, 4))
    return fields


def cst_lock(rng, pool, args):
    return [(0x007a800c, 0 if rng.random() < 0.3 else WORLD_BASE + CST_OBJECTS + 0x80, 4)]


def cst_value(rng, pool):
    return rng.choice([0, 1, 2, rng.randrange(4), rng.getrandbits(32)])


def cst_message(rng, pool):
    return rng.choice([0x800, 0x800, 0x801, 0x801, 0x7ff, 0x802, rng.getrandbits(32)])


CST_CALLEES = {
    0x0045ae60: (2, "thiscall", "probe"),  # Lobby_sub_45ae60 (the main window)
    0x0060f9b0: (3, "thiscall", "probe"),  # Win32::CWindowBase::QueueMessage
    0x0060f940: (3, "thiscall", "probe"),  # Win32::CWindowedApp::OnThreadMessage
    0x005b5cb0: (0, "thiscall", "probe"),  # DirectX::CGameAppDraw::Shutdown
    0x00405a50: (0, "thiscall", "probe"),  # App_sub_405a50
    0x00467070: (0, "thiscall", "probe"),  # CMenuSharedData::~CMenuSharedData
    0x00470170: (0, "thiscall", "probe"),  # Net_sub_470170
    0x004318d0: (0, "thiscall", lambda h: h % 2),  # GameSettings::IsMultiplayer
    0x00433810: (0, "thiscall", "probe"),  # GameSettings::Reset
}
CST_MESSAGE_CALLEES = {
    **CST_CALLEES,
    0x00405d90: (1, "thiscall", "probe"),  # CConsoleThread::CountStartupStep
    0x00405de0: (2, "thiscall", "probe"),  # CConsoleThread::SetGameState
}
CST_VIRTUALS = {0: 1, 4: 0, 0x10: 0, 0x14: 0}

SPECS += [
    Spec("CConsoleThread_CountStartupStep", 0x00405d90, "thiscall", [cst_value], presets=cst_thread,
         callees=CST_CALLEES),
    Spec("CConsoleThread_SetGameState", 0x00405de0, "thiscall", [cst_value, string_bool], presets=cst_thread,
         callees=CST_CALLEES, virtuals=CST_VIRTUALS),
    Spec("CConsoleThread_OnThreadMessage", 0x00405c20, "fastcall",
         [lambda rng, pool: WORLD_BASE + 0x104, anything, cst_message, cst_value, string_bool],
         presets=cst_thread, callees=CST_MESSAGE_CALLEES),
    Spec("CConsoleThread_LeaveGame", 0x00405990, "thiscall", [], eax_mask=0, presets=cst_thread, globals=cst_lock,
         callees=CST_CALLEES, virtuals=CST_VIRTUALS),
    Spec("CConsoleThread_LeaveMenus", 0x00405600, "thiscall", [], eax_mask=0, presets=cst_thread,
         callees=CST_CALLEES),
]


# -- CConsoleThread::EnterMenus (console_thread_small.cpp, wip/console-r8):
# the thread as cst_thread (+0xb2 0 or 1); the three constructors probed
# (`this` or, about one call in eight, 0, which reaches the out-of-memory
# throw, probed as a throw), CNetSession::ReadConnectionSettings, the thread start 0x5b6130,
# 0x5b56e0, 0x5b5a40 and the window's Lobby_sub_45ae60 probed.
def cst_menus_thread(rng, pool, args):
    return cst_thread(rng, pool, args) + [(0xb2, rng.choice([0, 1, 1, 0x80]), 1)]


CST_MENUS_CALLEES = {
    **CST_CALLEES,
    0x004700e0: (0, "thiscall", "probe"),  # CNetSession::ReadConnectionSettings
    0x00466dd0: (2, "thiscall", "this", lambda m, ecx, args, h: 0 if h % 8 == 0 else None),  # CMenuSharedData()
    0x00492f50: (6, "thiscall", "this", lambda m, ecx, args, h: 0 if h % 8 == 0 else None),  # the menu draw thread
    0x0045eee0: (3, "thiscall", "this", lambda m, ecx, args, h: 0 if h % 8 == 0 else None),  # the menu net thread
    0x005b6130: (0, "thiscall", "probe"),  # starts a thread
    0x005b56e0: (1, "thiscall", "probe"),  # adds a thread to the application
    0x005b5a40: (0, "thiscall", "probe"),  # DirectX::CGameAppDraw member
    0x00610960: (1, "thiscall", "throw"),  # Win32::ThrowOutOfMemory
}

SPECS += [
    # new_fails: one of the three blocks per case (operator new returning
    # null; then the out-of-memory throw).
    Spec("CConsoleThread_EnterMenus", 0x00405450, "thiscall", [string_bool], eax_mask=0, presets=cst_menus_thread,
         callees=CST_MENUS_CALLEES, new_fails=0.2, new_fails_size=(0x2dc, 0x170, 0xfc)),
]


# -- CConsoleThread::EnterGame (console_thread_small.cpp, wip/console-r8):
# the thread as cst_thread; every callee probed: the constructors return
# `this` or, about one call in eight, 0 (then the out-of-memory throw), the
# event and semaphore Create calls, LocalPlayerId (random), IsMultiplayer
# (0 or 1), SetConnections, the thread starts and AddThread, the two Setup
# calls (ours verified on their own), Lobby_sub_5dd3a0 (0 or 1),
# CGameAppDraw::Initialize. new_fails: one of the blocks per case.
def _cst_this_or_null(m, ecx, args, h):
    return 0 if h % 8 == 0 else None


CST_GAME_CALLEES = {
    **CST_MENUS_CALLEES,
    0x00430780: (1, "thiscall", "this", _cst_this_or_null),   # CEventQueue::CEventQueue(size)
    0x0060c530: (4, "thiscall", "probe"),                    # Win32::CEvent::Create
    0x00434cb0: (0, "thiscall", "probe"),                    # GameSettings::LocalPlayerId
    0x0060c770: (0, "thiscall", "this", _cst_this_or_null),   # Win32::CSemaphore::CSemaphore
    0x0060c7a0: (4, "thiscall", "probe"),                    # Win32::CSemaphore::Create
    0x0046a0d0: (0, "thiscall", "this", _cst_this_or_null),   # CNetThread::CNetThread
    0x0046f4e0: (0, "thiscall", "this", _cst_this_or_null),   # CNetBounceThread::CNetBounceThread
    0x0046a070: (4, "thiscall", "probe"),                    # CNetThreadBase::SetConnections
    0x0042c2d0: (0, "thiscall", "this", _cst_this_or_null),   # CDrawThread::CDrawThread
    0x005dd3a0: (0, "thiscall", lambda h: h % 2),            # Lobby_sub_5dd3a0
    0x0042c350: (7, "thiscall", "probe"),                    # CDrawThread::Setup
    0x0053c5e0: (0, "thiscall", "this", _cst_this_or_null),   # CLogicThread::CLogicThread
    0x0053c970: (10, "thiscall", "probe"),                   # CLogicThread::Setup
}


def cst_game_thread(rng, pool, args):
    return cst_thread(rng, pool, args) + [(0xa8, rng.choice([0, WORLD_BASE + CST_OBJECTS + 0x200]), 4)]


def cst_draw_byte(rng, pool, args):
    return [(0x007a8008, rng.getrandbits(8), 1)]


SPECS += [
    Spec("CConsoleThread_EnterGame", 0x00405630, "thiscall", [], eax_mask=0, presets=cst_game_thread,
         globals=cst_draw_byte, callees=CST_GAME_CALLEES, new_fails=0.2,
         new_fails_size=(0x34, 0x14, 0x1278, 0x4074, 0x74, 0x678)),
]


# -- CConsoleThread::OnExit / CWindowedApp::HandleUnhandledException / DestroyMembers /
# the scalar deleting destructor (console_thread_small.cpp, wip/console-r8).
# The thread is the world (cst_thread); ECX is the part each one gets
# ("fastcall": args[0] = world + 0xd8 / 0xe8 / 0xdc); g_mouseTypeChanged is
# a world object whose +4 subobject has FAKE_VTABLE (slot 0: its deleting
# destructor), sometimes null. Every callee is probed (CGameApp::OnExit,
# App_sub_40f4a0 on g_config, App_sub_407c30, HandleUnhandledException,
# ~CWin32Waitable, ~CGameAppDraw, the thunk 0x5befd0, ~CThread,
# DestroyMembers in the deleting destructor).
def cst_mouse_event(rng, pool, args):
    return [(0x007a7c90, 0 if rng.random() < 0.3 else WORLD_BASE + CST_OBJECTS + 0x300, 4)]


def cst_exit_thread(rng, pool, args):
    return cst_thread(rng, pool, args) + [(CST_OBJECTS + 0x304, FAKE_VTABLE, 4)]


CST_EXIT_CALLEES = {
    0x005b5530: (0, "thiscall", "probe"),  # DirectX::CGameApp::OnExit
    0x0040f4a0: (0, "thiscall", "probe"),  # App_sub_40f4a0 (g_config)
    0x00407c30: (0, "thiscall", "probe"),  # App_sub_407c30
    0x0060f010: (2, "thiscall", "probe"),  # Win32::CApplication::HandleUnhandledException
    0x0060bfe0: (0, "thiscall", "probe"),  # Win32::CWin32Waitable::~CWin32Waitable
    0x005b59d0: (0, "thiscall", "probe"),  # DirectX::CGameAppDraw::~CGameAppDraw
    0x005befd0: (0, "thiscall", "probe"),  # JmpThunk_5befd0
    0x0060dff0: (0, "thiscall", "probe"),  # Win32::CThread::~CThread
}

SPECS += [
    Spec("CConsoleThread_OnExit", 0x00404b10, "fastcall", [lambda rng, pool: WORLD_BASE + 0xd8, anything],
         eax_mask=0, presets=cst_exit_thread, globals=cst_mouse_event, callees=CST_EXIT_CALLEES, virtuals={0: 1}),
    Spec("Win32_CWindowedApp_HandleUnhandledException", 0x0040a7f0, "fastcall",
         [lambda rng, pool: WORLD_BASE + 0xe8, anything, anything, anything], callees=CST_EXIT_CALLEES, eax_mask=0),
    Spec("CConsoleThread_ScalarDeletingDestructor", 0x0040a820, "fastcall",
         [lambda rng, pool: WORLD_BASE + 0xdc, anything, string_bool],
         callees={**CST_EXIT_CALLEES, 0x0040a860: (0, "thiscall", "probe")}),
]


# -- DirectX::CGameDrawer::~CGameDrawer (directx_drawer_destroy.cpp, wip/landscape-r8)
# The drawer at world 0: interface +0x04 set or not, the vectors' blocks
# (+0x64 modes, +0x48 devices) world pointers or 0, 0..4 devices (or a
# negative count), the lists' links set or not. The members' and
# CDirectDraw's destructors run, their callees are probed; operator delete is the harness's. Shutdown's throw path (the
# unwind actions) is covered by the in-process test.
def gdd_presets(rng, pool, args):
    return [(0x04, rng.choice([0, WORLD_BASE + 0xa000]), 4), (0xa000, FAKE_VTABLE, 4),
            (0x5c + 8, rng.choice([0, WORLD_BASE + 0x8000]), 4),
            (0x40 + 8, rng.choice([0, WORLD_BASE + 0x9000]), 4),
            (0x40 + 0x10, rng.choice([0, 1, 2, 4, -3 & 0xFFFFFFFF]), 4),
            (0x28 + 8, rng.choice([0, rng.getrandbits(32)]), 4),
            (0x10 + 8, rng.choice([0, rng.getrandbits(32)]), 4)]


SPECS += [
    Spec("DirectX_CGameDrawer_Destroy", 0x005b6d70, "thiscall", [], presets=gdd_presets,
         callees={0x005b6f00: (0, "thiscall", "probe"), 0x005b8540: (1, "thiscall", "probe"),
                  0x0060b560: (0, "thiscall", "probe"), 0x0060b5a0: LIST_BASE_DESTROY},
         virtuals={0x08: (1, {}, {"com": True})}, eax_mask=0),
]


# -- CConsoleThread::LeaveState, ReleaseDirectDraw, SetDisplayMode and
# DrawData::~DrawData (console_thread_members.cpp, wip/console-r9). The
# thread is the world. Its objects (+0x48 through its +4 subobject, +0x54,
# +0x58, +0x5c, +0x9c, +0xa8, +0xac) are world objects with FAKE_VTABLE
# (slot 0, the deleting destructor, 1 argument) or null; the CDirectDraw's
# +4 is a fake COM interface (SetCooperativeLevel offset 0x50,
# SetDisplayMode 0x54: HRESULTs from hresult_from). Probed: LeaveMenus,
# LeaveGame, ReleaseDirectDraw (ours on their own), the assert,
# DIUnacquire, the window's HWND getter, DDRestoreDisplayMode and the
# exception constructor (the throw ends the run, compared).
CTM_OBJECTS = SCRATCH + 30 * SCRATCH_SLOT_BYTES
CTM_COM = CTM_OBJECTS + 0x800


def ctm_thread(rng, pool, args):
    fields = [(0x44, rng.choice([0, 1, 1, 0, 2, rng.getrandbits(32)]), 4),
              (0xb1, rng.choice([0, 1, 1, 0x80]), 1), (CTM_COM, FAKE_VTABLE, 4)]
    for n, offset in enumerate((0x48, 0x54, 0x58, 0x5c, 0x9c, 0xa8, 0xac)):
        obj = CTM_OBJECTS + 0x40 * n
        fields += [(offset, 0 if rng.random() < 0.2 else WORLD_BASE + obj, 4), (obj, FAKE_VTABLE, 4),
                   (obj + 4, FAKE_VTABLE if offset == 0x48 else WORLD_BASE + CTM_COM, 4)]
    return fields


CTM_CALLEES = {
    **EXCEPTION_CTORS,
    0x00405600: (0, "thiscall", "probe"),   # CConsoleThread::LeaveMenus
    0x00405990: (0, "thiscall", "probe"),   # CConsoleThread::LeaveGame
    0x00405b40: (0, "thiscall", "probe"),   # CConsoleThread::ReleaseDirectDraw
    0x006119b0: (1, "thiscall", "throw"),   # Win32::ThrowAssertmentFailed(text, file, line)
    0x005b9fb0: (0, "thiscall", "probe"),   # CDirectInputDevice::DIUnacquire
    0x00618250: (0, "thiscall", "probe"),   # Folded_GetMember4 (the window's HWND)
    0x005bed50: (0, "thiscall", "probe"),   # CDirectDraw::DDRestoreDisplayMode
}
CTM_VIRTUALS = {0x00: 1, 0x50: (3, {}, {"com": True, "returns": hresult_from}),
                0x54: (6, {}, {"com": True, "returns": hresult_from})}


# The draw data's texts (+0xc65c0: 16 std::strings, +0xc66c0 the header
# line's std::wstring, +0xc66d8: 20 message lines of 0x1c bytes, each a
# std::wstring first): empty, shared (count 1..0xfe: decremented), frozen
# (0xff) or own (count 0) buffers, freed with the emulator's operator
# delete (compared). The CRT's vector destructor iterator runs.
def dd_texts(rng, pool, args):
    fields = []
    buffers = SCRATCH + 40 * SCRATCH_SLOT_BYTES
    def text(at, n, wide):
        roll = rng.random()
        if roll < 0.25:
            return [(at + 4, 0, 4), (at + 8, 0, 4), (at + 0xc, 0, 4)]
        block = buffers + 0x40 * n
        count = rng.choice([0, 0, 1, 2, 0xfe, 0xff, rng.getrandbits(8)])
        ptr = WORLD_BASE + block + (2 if wide else 1)
        length = rng.randrange(8)
        return [(at + 4, ptr, 4), (at + 8, length, 4), (at + 0xc, length + rng.randrange(8), 4),
                (block + (1 if wide else 0), count, 1)]
    for k in range(16):
        fields += text(0xc65c0 + 0x10 * k, k, False)
    fields += text(0xc66c0, 16, True)
    for k in range(20):
        fields += text(0xc66d8 + 0x1c * k, 17 + k, True)
    return fields


SPECS += [
    Spec("CConsoleThread_LeaveState", 0x00405380, "thiscall", [], eax_mask=0, presets=ctm_thread,
         callees=CTM_CALLEES, virtuals=CTM_VIRTUALS),
    # The code after the try block is the false start 0x405b9d (covered up
    # to its ret 0x405c1e). The catch block 0x405b87..0x405b9a is only
    # reachable by a C++ exception (the in-process test throws one).
    Spec("CConsoleThread_ReleaseDirectDraw", 0x00405b40, "thiscall", [], eax_mask=0, presets=ctm_thread,
         callees={k: v for k, v in CTM_CALLEES.items() if k != 0x00405b40}, virtuals=CTM_VIRTUALS,
         new_fails=0.1, new_fails_size=0x20, cover_until=0x00405c1f, exempt_blocks=(0x405b87, 0x405b8e, 0x405b94,
                                                                                    0x405b9a)),
    Spec("CConsoleThread_SetDisplayMode", 0x00405c80, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, 2, 3, rng.getrandbits(32)])], eax_mask=0xFF, presets=ctm_thread,
         callees=CTM_CALLEES, virtuals=CTM_VIRTUALS, new_fails=0.1, new_fails_size=0x20),
    Spec("DrawData_Destroy", 0x00405a50, "thiscall", [], eax_mask=0, presets=dd_texts),
]


# -- CSiedlerMainWindow's window procedure and input handlers
# (main_window.cpp, wip/console-r9). The window is the world: the console
# thread +8 a world object with FAKE_VTABLE (slot 3), the console queue +0xc
# a world address (MessageQueue::Push probed: recorded with the message
# bytes the original writes (type, modifiers, x, y; type and byte 2 for 0x20),
# the dword count and the signal byte), the software cursor +0x40 a world
# address or 0. The window's own vtable is FAKE_VTABLE (slot 30 the message
# switch, 29 the software cursor off). Probed besides: ReleaseDirectDraw,
# CGameMainWindow::OnClose, CMouseSurface::SetPosition, the two clipping
# functions, PostMouseDelta (for OnMouseData and FlushMouseDelta), the assert.
MW_THREAD = 0x200
MW_DATA = 0x300


def mw_window(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (8, WORLD_BASE + MW_THREAD, 4), (MW_THREAD, FAKE_VTABLE, 4),
            (0x0c, WORLD_BASE + 0x400, 4), (0x14, rng.getrandbits(8), 1),
            (0x1c, rng.choice([0, 1, 1, 1, 0x80]), 1), (0x20, rng.choice([0, 1, 1, 2, rng.getrandbits(32)]), 4),
            (0x25, rng.getrandbits(8), 1), (0x40, rng.choice([0, WORLD_BASE + 0x500]), 4),
            (0x34, rng.choice([0, 0, 1, -1 & 0xFFFFFFFF, rng.getrandbits(32)]), 4),
            (0x38, rng.choice([0, 0, 1, -3 & 0xFFFFFFFF, rng.getrandbits(32)]), 4),
            (MW_DATA, rng.choice([0, 4, 8, 12, 13, 14, 15, 1, 2, 3, 5, 9, 16, rng.getrandbits(32)]), 4)]


def mw_push_record(machine, ecx, args):
    message = bytes(machine.guest_read(args[0], 0x14))
    kept = message[0:1] + message[2:3] if message[0] == 0x20 else message[0:2] + message[8:12]
    return (kept, args[1], args[2] & 0xFF)


MW_CALLEES = {
    0x004309c0: (3, "thiscall", "probe", None, mw_push_record),  # MessageQueue::Push
    0x00405b40: (0, "thiscall", "probe"),   # CConsoleThread::ReleaseDirectDraw
    0x005b5dc0: (1, "thiscall", "probe"),   # DirectX::CGameMainWindow::OnClose
    0x004691e0: (2, "thiscall", "probe"),   # Dirk::CMouseSurface::SetPosition
    0x0045cf20: (0, "thiscall", "probe"),   # CSiedlerMainWindow::ClipCursorToPoint
    0x0045d2a0: (0, "thiscall", "probe"),   # CSiedlerMainWindow::ReleaseCursorClip
    0x006119b0: (1, "thiscall", "throw"),   # Win32::ThrowAssertmentFailed
}
MW_DELTA_CALLEES = {**MW_CALLEES, 0x0045cea0: (3, "thiscall", "probe")}  # PostMouseDelta
MW_VIRTUALS = {0x0c: 0, 0x74: 2, 0x78: 4}


def mw_globals(rng, pool, args):
    return [(0x007a8dd0, rng.choice([0, 1, 5, rng.getrandbits(32)]), 4)]


def mw_spec(name, address, args, **kwargs):
    return Spec(name, address, "thiscall", args, presets=mw_window, globals=mw_globals,
                callees=kwargs.pop("callees", MW_CALLEES), virtuals=MW_VIRTUALS, **kwargs)


SPECS += [
    mw_spec("CSiedlerMainWindow_WindowProc", 0x0045c820, [anything, anything, anything, anything]),
    mw_spec("CSiedlerMainWindow_OnClose", 0x0045c2c0, [anything]),
    # The code after the try block is the false start 0x45c26a (covered up to
    # its ret 0x45c2b4); the catch block 0x45c246..0x45c266 is only reachable
    # by a C++ exception.
    mw_spec("CSiedlerMainWindow_OnNcMouseMove", 0x0045c200, [anything, anything, anything, anything], eax_mask=0,
            cover_until=0x0045c2b7, exempt_blocks=(0x45c246, 0x45c24d, 0x45c253, 0x45c267)),
    mw_spec("CSiedlerMainWindow_OnNcLButtonDown", 0x0045c0a0, [anything, string_bool, anything, anything, anything],
            eax_mask=0),
    mw_spec("CSiedlerMainWindow_OnNcLButtonUp", 0x0045c0f0, [anything, anything, anything, anything], eax_mask=0),
    mw_spec("CSiedlerMainWindow_OnNcRButtonDown", 0x0045c140, [anything, string_bool, anything, anything, anything],
            eax_mask=0),
    mw_spec("CSiedlerMainWindow_OnNcRButtonUp", 0x0045c1a0, [anything, anything, anything, anything], eax_mask=0),
    mw_spec("CSiedlerMainWindow_OnMciNotify", 0x0045c350, [anything, anything, anything], eax_mask=0),
    mw_spec("CSiedlerMainWindow_PostMouseDelta", 0x0045cea0,
            [lambda rng, pool: rng.choice([0, 0, 1, -1 & 0xFFFFFFFF, rng.getrandbits(32)]),
             lambda rng, pool: rng.choice([0, 0, 2, -2 & 0xFFFFFFFF, rng.getrandbits(32)]), string_bool],
            eax_mask=0),
    mw_spec("CSiedlerMainWindow_FlushMouseDelta", 0x0045ce90, [], eax_mask=0, callees=MW_DELTA_CALLEES),
    mw_spec("CSiedlerMainWindow_OnMouseData", 0x0045ce10, [lambda rng, pool: WORLD_BASE + MW_DATA], eax_mask=0,
            callees=MW_DELTA_CALLEES),
]


# -- Win32::CMessageQueue::Run / RunWithIdle, CTimer::Create / StartPeriodic
# (win32_timer_queue.cpp) and Win32::priv::GetSectionDetachFlag
# (win32_detach.cpp), wip/console-r9. The object is the world (FAKE_VTABLE:
# slot 1 the idle work). ProcessMessage is probed: it writes a value to its
# out slot and returns 1 (the end) about one call in three. The timer's
# creator callback is a fake code address (recorded as a stdcall call),
# Set, CEvent::Create and the handle getter are probed, Start is recorded
# with the 64-bit due time its pointer argument points to.
TQ_CREATOR_SLOT = 0x3D0


def tq_process_effect(machine, ecx, args, h):
    machine.guest_write(args[0], struct.pack("<I", 0x51070000 | (h & 0xFFFF)))


def tq_object(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (0x20, rng.choice([0, FAKE_VTABLE + 0x1000 + TQ_CREATOR_SLOT]), 4)]


TQ_CALLEES = {
    0x0060d740: (1, "thiscall", lambda h: 1 if h % 3 == 0 else (h >> 8) % 3 * 2, tq_process_effect,
                 lambda m, ecx, args: ()),                     # CMessageQueue::ProcessMessage
    0x0060bf00: (2, "thiscall", "probe"),                      # CWin32Handle::Set
    0x0060c530: (4, "thiscall", "probe"),                      # CEvent::Create
    0x00618250: (0, "thiscall", "probe"),                      # Folded_GetMember4
    0x0060d0a0: (3, "thiscall", "probe", None,
                 lambda m, ecx, args: (bytes(m.guest_read(args[0], 8)), args[1], args[2])),  # CTimer::Start
}
TQ_VIRTUALS = {0x04: 0, TQ_CREATOR_SLOT: (3, {}, {"com": True})}

SPECS += [
    Spec("Win32_CMessageQueue_Run", 0x0060d6b0, "thiscall", [], presets=tq_object, callees=TQ_CALLEES,
         virtuals=TQ_VIRTUALS),
    Spec("Win32_CMessageQueue_RunWithIdle", 0x0060d6d0, "thiscall", [], presets=tq_object, callees=TQ_CALLEES,
         virtuals=TQ_VIRTUALS),
    Spec("Win32_CTimer_Create", 0x0060d040, "thiscall", [anything, anything, anything], presets=tq_object,
         callees=TQ_CALLEES, virtuals=TQ_VIRTUALS),
    Spec("Win32_CTimer_StartPeriodic", 0x0060d3a0, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, 20, 1000, 214748, 214749, rng.getrandbits(32)])],
         presets=tq_object, callees=TQ_CALLEES, virtuals=TQ_VIRTUALS),
    Spec("Win32_GetSectionDetachFlag", 0x0061b130, "fastcall",
         [lambda rng, pool: WORLD_BASE + 0x100, lambda rng, pool: WORLD_BASE + 0x200],
         presets=lambda rng, pool, args: [
             (0x124, rng.choice([rng.getrandbits(32), rng.randrange(16) << 28,
                                 (rng.randrange(16) << 28) | 0x02000000]), 4)]
         + ([(0x288, 0x1000, 4), (0x10c, 0x1000, 4)] if rng.random() < 0.3 else [])),
]


# -- GameConfig::DetectDirectX (game_config_directx.cpp, wip/console-r9): the
# configuration is the world; the four DirectX objects are each function's
# stack locals, so every callee is probed as stdcall (ECX not recorded; the
# counts are the thiscall argument counts). The catch blocks (and the code
# after each, which only a caught exception reaches) are exempt: only a C++
# exception reaches them; the in-process test throws one in every block.
DDX_CALLEES = {address: (count, "stdcall", "probe") for address, count in (
    (0x005bead0, 1), (0x005c0700, 0), (0x005c1cc0, 0), (0x005b9d80, 0), (0x005b9ec0, 1), (0x005b9f70, 0),
    (0x005bec00, 1), (0x005bec50, 0), (0x005c0770, 0), (0x005c07d0, 0), (0x005c1d20, 1),
    (0x005c1da0, 0), (0x005b9e40, 0), (0x005c1d00, 0), (0x005c0740, 0), (0x005beb30, 0))}


def ddx_play_version(m, ecx, args, h):
    """CDirectPlay::Connect sets the object's version (+0xc), which is read directly after it."""
    from unicorn.x86_const import UC_X86_REG_ECX
    m.guest_write(m.uc.reg_read(UC_X86_REG_ECX) + 0xc, struct.pack("<I", (0, 3, 4, 5, h & 0xffffffff)[h % 5]))


DDX_CALLEES[0x005c0770] = (0, "stdcall", "probe", ddx_play_version)

SPECS += [
    Spec("GameConfig_DetectDirectX", 0x00411540, "thiscall", [], eax_mask=0, callees=DDX_CALLEES,
         cover_until=0x004116c0,
         exempt_blocks=(0x4115b6, 0x4115bd, 0x4115c3, 0x4115c9, 0x4115ef, 0x4115f6, 0x4115fc, 0x411602,
                        0x41162f, 0x411636, 0x41163c, 0x411642, 0x4116ad, 0x4116b4, 0x4116ba)),
]


# -- wip/drawer-r9: the DirectInput wrappers (directx_input.cpp) ------------
# The device (or mouse, or exception) at world 0: +0x18 the IDirectInput,
# +0x1c the IDirectInputDevice (fake COM objects at DI_IFACE, 0x10 apart),
# the mouse's event (+0x20) at DI_EVENT (its CWin32Handle part +4 a fake
# game vtable). CheckResult runs (its failures throw through the probed
# exception constructor); DirectInputCreateA is GetProcAddress' PROC_SLOT.
DI_IFACE = SCRATCH + 90 * SCRATCH_SLOT_BYTES
DI_EVENT = SCRATCH + 91 * SCRATCH_SLOT_BYTES
DI_APP = SCRATCH + 92 * SCRATCH_SLOT_BYTES
DI_BUF = SCRATCH + 93 * SCRATCH_SLOT_BYTES
DI_CODES = (0x8007047E, 0x80070002, 0x80070005, 0x8007001E, 0x80004003, 0x80040208, 0x80004005, 1, 2, 3, 8, 0xC)
DI_THROWERS = {0x005b9160: (3, "thiscall", "this")}  # CDirectInputException(hr, where, 1)


def di_hresult(h):
    """DI_OK half the time, else an error from the table, a success code or
    a random value."""
    if h & 1:
        return 0
    choice = (h >> 1) % 14
    if choice < len(DI_CODES):
        return DI_CODES[choice]
    return (h >> 8) & 0xFFFFFFFF


def di_code_arg(rng, pool):
    return rng.choice((0, 0) + DI_CODES) if rng.random() < 0.85 else rng.getrandbits(32)


def di_world(rng, pool, args):
    fields = string_world(rng, pool, args)
    fields += [(DI_IFACE + 0x10 * k, FAKE_VTABLE, 4) for k in range(4)]
    fields += [(0x18, rng.choice([0, WORLD_BASE + DI_IFACE]), 4),
               (0x1C, rng.choice([0, WORLD_BASE + DI_IFACE + 0x10, WORLD_BASE + DI_IFACE + 0x10]), 4),
               (0x20, rng.choice([0, WORLD_BASE + DI_EVENT, WORLD_BASE + DI_EVENT]), 4),
               (DI_EVENT + 4, FAKE_VTABLE + DS_GAME_SLOTS, 4),
               (DI_APP + 8, rng.getrandbits(32), 4)]
    return fields


def di_device_world(rng, pool, args):
    """As di_world, with the device and the event always set (the wrappers
    call the device, Initialize reads the event)."""
    return di_world(rng, pool, args) + [(0x1C, WORLD_BASE + DI_IFACE + 0x10, 4),
                                        (0x20, WORLD_BASE + DI_EVENT, 4)]


def di_exception(rng, pool, args):
    """A CDirectInputException: its code and the call's name (or null)."""
    fields = string_world(rng, pool, args)
    fields.append((0x18, di_code_arg(rng, pool), 4))
    fields.append((0x1C, rng.choice([0, STRING_TEXT_PTR, STRING_TEXT_PTR]), 4))
    return fields


def di_destroy_world(rng, pool, args):
    """As di_world, for the destructors, which run ~CWin32Waitable and
    ~CWin32Handle too: no bag (Win32_CWin32Waitable_Destroy covers it)."""
    return di_world(rng, pool, args) + [(0x14, 0, 4)]


def di_globals(rng, pool, args):
    return [(0x007E9168, WORLD_BASE + DI_APP, 4)]


def di_com(*entries):
    v = {DS_GAME_SLOTS + 0x00: 1, 0x08: (1, {}, {"com": True})}
    for offset, count, pointers in entries:
        v[offset] = (count, pointers, {"com": True, "returns": di_hresult})
    return v


def di_write(index, value):
    """Virtual effect: *args[index] = value(h) (always: the callers' locals
    are uninitialized otherwise)."""
    def effect(machine, ecx, args, h):
        if args[index]:
            machine.guest_write(args[index], struct.pack("<I", value(h) & 0xFFFFFFFF))
    return effect


def di_spec(name, address, args, virtuals=None, effects=None, presets=di_device_world, callees=None,
            new_fails_size=0x20, **kwargs):
    return Spec(name, address, "thiscall", args, presets=presets, globals=di_globals,
                virtuals=virtuals or di_com(), virtual_effects=effects,
                callees={**DI_THROWERS, **(callees or {})}, new_fails=0.1, new_fails_size=new_fails_size,
                **kwargs)


DI_GET_DATA = (0x28, 5, {3: 4})
DI_COUNT_EFFECT = {0x28: di_write(3, lambda h: (h >> 4) & 3)}

SPECS += [
    # ignore_bytes: the result's allocator byte comes from an uninitialized
    # local of the original (never read).
    # Dead: 0x5b9ab8 is the _Eos after the inlined erase(0, npos) of the
    # "Unknown Error Code #" temporary (_Grow(0) is false).
    Spec("DirectX_CDirectInputException_ErrorCodeToString", 0x005b98e0, "fastcall",
         [one_of(STRING_RESULT_PTR), di_code_arg], ignore_bytes=(STRING_RESULT,), exempt_blocks=(0x005b9ab8,)),
    Spec("DirectX_CDirectInputException_GetDescription", 0x005b95c0, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=di_exception, ignore_bytes=(STRING_RESULT,)),
    # Dead (as in DirectX_CDirectSoundException_Construct): 0x5b9288 / 0x5b92b2
    # erase the message "" (length 0: no memmove, _Grow(0) false); 0x5b9306 /
    # 0x5b930a split the description, whose buffer is unshared (GetDescription
    # frees the temporary it was copied from); 0x5b9367 is the _Eos after its
    # erase(0, npos).
    Spec("DirectX_CDirectInputException_Construct", 0x005b9160, "thiscall",
         [di_code_arg, text_or_null, mostly_derived], presets=string_world,
         exempt_blocks=(0x005b9288, 0x005b92b2, 0x005b9306, 0x005b930a, 0x005b9367)),
    # Dead: 0x5b9cdd is the _Eos after the inlined erase(0, npos) of the
    # "... at " temporary; 0x5b9d1f / 0x5b9d23 decrement the count of the
    # first temporary's buffer, which operator+ has just allocated (count 0).
    Spec("DirectX_CDirectInputErrorHandler_CheckResult", 0x005b9bb0, "thiscall", [di_code_arg, text_or_null],
         presets=string_world, callees=DI_THROWERS, new_fails=0.1, new_fails_size=0x20,
         exempt_blocks=(0x005b9cdd, 0x005b9d1f, 0x005b9d23)),
    di_spec("DirectX_CDirectInputDevice_Construct", 0x005b9d80, [], presets=di_world),
    di_spec("DirectX_CDirectInputDevice_Destroy", 0x005b9e40, [], presets=di_destroy_world,
            callees={0x0060bf20: (0, "thiscall", "probe")}, eax_mask=0),
    di_spec("DirectX_CDirectInputDevice_Create", 0x005b9ec0, [one_of(WORLD_BASE + DI_BUF)], presets=di_world,
            virtuals={**di_com((0x0C, 4, {1: 16, 2: ()})),
                      DS_PROC_SLOT: (4, {2: ()}, {"com": True, "returns": di_hresult})},
            effects={DS_PROC_SLOT: di_write(2, lambda h: WORLD_BASE + DI_IFACE),
                     0x0C: di_write(2, lambda h: WORLD_BASE + DI_IFACE + 0x10 * (1 + (h >> 4) % 3))}),
    di_spec("DirectX_CDirectInputDevice_Release", 0x005b9f70, []),
    di_spec("DirectX_CDirectInputDevice_DIAcquire", 0x005b9f90, [], virtuals=di_com((0x1C, 1, {}))),
    di_spec("DirectX_CDirectInputDevice_DIUnacquire", 0x005b9fb0, [], virtuals=di_com((0x20, 1, {}))),
    di_spec("DirectX_CDirectInputDevice_DIGetDeviceData", 0x005b9fd0,
            [anything, one_of(WORLD_BASE + DI_BUF), one_of(0, WORLD_BASE + DI_BUF + 0x40), anything],
            virtuals=di_com(DI_GET_DATA), effects=DI_COUNT_EFFECT),
    di_spec("DirectX_CDirectInputDevice_DISetCooperativeLevel", 0x005ba010, [anything, anything],
            virtuals=di_com((0x34, 3, {}))),
    di_spec("DirectX_CDirectInputFormat_DISetDataFormat", 0x005ba040, [anything], virtuals=di_com((0x2C, 2, {}))),
    di_spec("DirectX_CDirectInputDevice_DISetEventNotification", 0x005ba070, [anything],
            virtuals=di_com((0x30, 2, {}))),
    di_spec("DirectX_CDirectInputDevice_DISetProperty", 0x005ba0a0, [anything, anything],
            virtuals=di_com((0x18, 3, {}))),
    # The event's Create (CreateEventA) and ThrowOutOfMemory (a failed new)
    # are probed.
    di_spec("DirectX_CDIMouse_Construct", 0x005ba0d0, [], presets=di_world, new_fails_size=0x14,
            callees={0x0060c530: (4, "thiscall", "probe"), 0x00610960: (1, "thiscall", "throw")}),
    di_spec("DirectX_CDIMouse_Destroy", 0x005ba1c0, [], presets=di_destroy_world,
            callees={0x0060bf20: (0, "thiscall", "probe")}, eax_mask=0),
    di_spec("DirectX_CDIMouse_Initialize", 0x005ba230, [],
            callees={0x005b9ec0: (1, "thiscall", "probe"), 0x005ba040: (1, "thiscall", "probe"),
                     0x005ba070: (1, "thiscall", "probe")}),
    di_spec("DirectX_CDIMouse_HasBufferedData", 0x005ba260, [], virtuals=di_com(DI_GET_DATA),
            effects=DI_COUNT_EFFECT),
    di_spec("DirectX_CDIMouse_ReadBufferedData", 0x005ba290, [one_of(WORLD_BASE + DI_BUF), anything, anything],
            virtuals=di_com(DI_GET_DATA), effects=DI_COUNT_EFFECT),
]


# -- wip/drawer-r9: the drawer's device and display-mode lists
# (directx_devices.cpp). A CDirectDrawDevice is 0x30 bytes (GUID, strings
# at +0x10 / +0x20); the vector (WCValOrderedVector: +8 block, +0xc
# capacity, +0x10 constructed count, +0x14 entries, +0x18 growth step) is
# at world 0 for the resizes and at +0x40 / +0x5c of the drawer (world 0)
# for the callbacks (both always set: a lazily random block pointer would
# let the copies write anywhere, S3.EXE's code included). Its block
# (DEV_DATA) holds consistent device records at indexes -2..7 (the negative
# ones for a count of -1) whose strings get buffers 0x80 apart in
# DEV_BUFFERS (some shared).
DEV_DATA = SCRATCH + 94 * SCRATCH_SLOT_BYTES + 0x100
DEV_BUFFERS = SCRATCH + 95 * SCRATCH_SLOT_BYTES
DEV_GUID = SCRATCH + 96 * SCRATCH_SLOT_BYTES


def dev_records(rng):
    fields, ptrs = [], []
    for i in range(-2, 8):
        for j, member in enumerate((0x10, 0x20)):
            f, ptr = string_fields(rng, DEV_DATA + 0x30 * i + member, DEV_BUFFERS + 0x80 * (2 * (i + 2) + j),
                                   shared_ptr=rng.choice(ptrs) if ptrs else None)
            fields += f
            if ptr:
                ptrs.append(ptr)
    return fields


def dev_vector(rng, at):
    """Vector fields at world `at` (its block DEV_DATA or null)."""
    constructed = rng.choice([0, 1, 2, 3, 4, 5, 6, -1 & 0xFFFFFFFF])
    entries = rng.choice([constructed, constructed, rng.randrange(7), -1 & 0xFFFFFFFF])
    capacity = rng.choice([entries, entries, 6, rng.randrange(8)])
    return [(at + 8, rng.choice([WORLD_BASE + DEV_DATA] * 5 + [0]), 4), (at + 0xC, capacity, 4),
            (at + 0x10, constructed, 4), (at + 0x14, entries, 4), (at + 0x18, rng.choice([5, 5, 0, 1]), 4)]


def dev_resize_world(rng, pool, args):
    return dev_vector(rng, 0) + dev_records(rng)


def dev_enum_world(rng, pool, args):
    return string_world(rng, pool, args) + dev_vector(rng, 0x40) + dev_vector(rng, 0x5c) + dev_records(rng)


def dev_count(rng, pool):
    return rng.choice([0, 1, 2, 3, 5, 6, 8, 10, 11])


SPECS += [
    Spec("DirectX_CDirectDrawDevice_DefaultConstruct", 0x005b6740, "thiscall", []),
    # Dead (both inlined assign(x, 0, npos)): 0x5b6a1c / 0x5b6b20 cap a
    # length above npos; 0x5b6a2b / 0x5b6b2f are the self-assignment's _Xran
    # (the count is the length); 0x5b6ae3 / 0x5b6bf4 read the static empty
    # string in the copying branch, which a source without buffer never
    # reaches (its count equals its length, so it takes the sharing branch).
    Spec("DirectX_CDirectDrawDevice_Assign", 0x005b69e0, "thiscall", [SELF_OR_OTHER],
         presets=member_strings((0x10, 0x20), (0x10, 0x20)),
         exempt_blocks=(0x005b6a1c, 0x005b6b20, 0x005b6a2b, 0x005b6b2f, 0x005b6ae3, 0x005b6bf4)),
    # Dead: 0x5b85e0 caps a length above 0xFFFFFFFF.
    Spec("DirectX_CDirectDrawDevice_CopyConstruct", 0x005b8560, "thiscall", [SELF_OR_OTHER],
         presets=member_strings((0x10, 0x20), (0x10, 0x20)), exempt_blocks=(0x005b85e0,)),
    # Dead (both strings): the _Eos after the inlined erase(0, npos)
    # (0x5b770d, 0x5b77c3: _Grow(0) is false) and the count decrement of the
    # free (0x5b772f, 0x5b77e2: erase has split a shared buffer).
    Spec("DirectX_CDirectDrawDevice_Destroy", 0x005b7670, "thiscall", [], presets=member_strings((0x10, 0x20)),
         exempt_blocks=(0x005b770d, 0x005b77c3, 0x005b772f, 0x005b77e2), eax_mask=0),
    # Dead: 0x5b81f3 decrements the count of an old name's buffer, which the
    # out-of-line erase before it has split.
    Spec("WCValOrderedVector_CDirectDrawDevice_Resize", 0x005b8080, "thiscall", [dev_count],
         presets=dev_resize_world, new_fails=0.1, exempt_blocks=(0x005b81f3,)),
    Spec("WCValOrderedVector_CDisplayMode_Resize", 0x005b8330, "thiscall", [dev_count],
         presets=dev_resize_world, new_fails=0.1),
    Spec("DirectX_CGameDrawer_EnumDevicesCallback", 0x005b7430, "stdcall",
         [one_of(0, WORLD_BASE + DEV_GUID), text_or_null, text_or_null, one_of(WORLD_BASE)],
         presets=dev_enum_world, new_fails=0.1,
         exempt_blocks=(0x005b75c8, 0x005b7638)),  # the _Eos after the local's inlined erase(0, npos)
    Spec("DirectX_CGameDrawer_EnumModesCallback", 0x005b7810, "stdcall",
         [one_of(0, WORLD_BASE + DEV_GUID), one_of(WORLD_BASE)], presets=dev_enum_world, new_fails=0.1),
]


# -- wip/drawer-r9: CGameThread's requests and loop, CGameMainWindow's
# handlers, GetApplication (directx_gamebase.cpp), and the DirectPlay error
# names (directx_input.cpp). The thread at world 0 (+0x34 its critical
# section at GT_SECTION: Enter/LeaveCriticalSection are API probes; +0x38
# its event at GT_EVENT, a fake game object). Main's Step (slot 9), its
# OnActivate (slot 10) and the event's wait (slot 0) are probes whose
# effects sometimes set the quit or stop request (or an activation), so the
# loop ends; CEvent::Set / Reset are probed.
GT_SECTION = SCRATCH + 102 * SCRATCH_SLOT_BYTES
GT_EVENT = SCRATCH + 103 * SCRATCH_SLOT_BYTES
GT_APP = SCRATCH + 104 * SCRATCH_SLOT_BYTES
GT_GAME_VTABLE = FAKE_VTABLE + DS_GAME_SLOTS


def gt_world(rng, pool, args):
    return [(0, GT_GAME_VTABLE, 4), (0x28, rng.choice([0, 0, 1, rng.getrandbits(8)]), 1),
            (0x29, rng.choice([0, 1, 1, rng.getrandbits(8)]), 1),
            (0x2C, rng.choice([0, 0, 1, 2, 4, 6, 7, rng.getrandbits(32)]), 4),
            (0x30, rng.getrandbits(8), 1), (0x34, WORLD_BASE + GT_SECTION, 4), (0x38, WORLD_BASE + GT_EVENT, 4),
            (GT_EVENT, GT_GAME_VTABLE, 4), (GT_APP, GT_GAME_VTABLE, 4)]


def gt_request_effect(machine, ecx, args, h):
    """Sometimes sets a request bit of the thread at world 0."""
    flags = struct.unpack("<I", machine.guest_read(WORLD_BASE + 0x2C, 4))[0]
    flags |= (0, 0, 1, 4, 2, 0)[h % 6]
    machine.guest_write(WORLD_BASE + 0x2C, struct.pack("<I", flags))


def gt_globals(rng, pool, args):
    # g_app is always the preset application: a random pointer could land in
    # memory that differs between the two runs (the stack: CGameMainWindow::
    # OnClose case 1435 under Release, 2026-12-09) and only adds faulting cases.
    return [(0x007E9168, WORLD_BASE + GT_APP, 4),
            (0x007E916C, rng.choice([0, 1]), 4)]


GT_VIRTUALS = {DS_GAME_SLOTS + 0x24: 0, DS_GAME_SLOTS + 0x28: 1, DS_GAME_SLOTS + 0x00: 2, DS_GAME_SLOTS + 0x0C: 0}
GT_EFFECTS = {DS_GAME_SLOTS + 0x24: gt_request_effect, DS_GAME_SLOTS + 0x28: gt_request_effect,
              DS_GAME_SLOTS + 0x00: gt_request_effect}
GT_EVENT_CALLS = {0x0042cf80: (0, "thiscall", "probe"), 0x00523110: (0, "thiscall", "probe")}


def gt_spec(name, address, args, **kwargs):
    return Spec(name, address, "thiscall", args, presets=gt_world, globals=gt_globals, virtuals=GT_VIRTUALS,
                virtual_effects=GT_EFFECTS, callees=GT_EVENT_CALLS, **kwargs)


def gt_window(rng, pool):
    return rng.getrandbits(32)


DP_CODES = (0x88770005, 0x8877000A, 0x88770014, 0x88770118, 0x80004005, 0x80070057, 1, 0)


def dp_code_arg(rng, pool):
    return rng.choice(DP_CODES) if rng.random() < 0.85 else rng.getrandbits(32)


SPECS += [
    gt_spec("DirectX_CGameThread_RequestQuit", 0x005b6490, []),
    gt_spec("DirectX_CGameThread_SetActive", 0x005b64b0, [string_bool]),
    gt_spec("DirectX_CGameThread_RequestStop", 0x005b64f0, [anything]),
    gt_spec("DirectX_CGameThread_Main", 0x005b63d0, []),
    gt_spec("DirectX_CGameMainWindow_OnClose", 0x005b5dc0, [gt_window]),
    gt_spec("DirectX_CGameMainWindow_OnPaint", 0x005b5df0, [gt_window]),
    gt_spec("DirectX_CGameMainWindow_OnSetCursor", 0x005b5e20, [gt_window, anything, anything, anything]),
    gt_spec("DirectX_CGameMainWindow_OnSysCommand", 0x005b5e50,
            [gt_window, lambda rng, pool: rng.choice([0xF100, 0xF105, 0xF060, 0xF020, rng.getrandbits(32)]),
             anything, anything]),
    Spec("DirectX_GetApplication", 0x005b8c00, "cdecl", [], globals=gt_globals),
    # As DirectX_CDirectInputException_ErrorCodeToString (the same code):
    # 0x5c0608 is the dead _Eos after the inlined erase(0, npos).
    Spec("DirectX_CDirectPlayException_ErrorCodeToString", 0x005c0430, "fastcall",
         [one_of(STRING_RESULT_PTR), dp_code_arg], ignore_bytes=(STRING_RESULT,), exempt_blocks=(0x005c0608,)),
]


# -- ddraw-r13: the DirectPlay and DirectDraw exceptions (directx_input.cpp),
# the code of CDirectInputException compiled twice more: the dead blocks sit
# at the same offsets from the start.
DD_CODES = (0, 0, 0x88760005, 0x8876000A, 0x887601C2, 0x80004005, 0x8007000E, 0x80004001, 0x800401F0,
            0x80040155, 0x88760237, 1)


def dd_code_arg(rng, pool):
    return rng.choice(DD_CODES) if rng.random() < 0.85 else rng.getrandbits(32)


def result_exception(code_arg):
    def preset(rng, pool, args):
        fields = string_world(rng, pool, args)
        fields.append((0x18, code_arg(rng, pool), 4))
        fields.append((0x1C, rng.choice([0, STRING_TEXT_PTR, STRING_TEXT_PTR]), 4))
        return fields
    return preset


SPECS += [
    Spec("DirectX_CDirectDrawException_ErrorCodeToString", 0x005be800, "fastcall",
         [one_of(STRING_RESULT_PTR), dd_code_arg], ignore_bytes=(STRING_RESULT,), exempt_blocks=(0x005be9d8,)),
]
for _name, _address, _code_arg in (("DirectX_CDirectPlayException", (0x005bfdb0, 0x005c0110), dp_code_arg),
                                   ("DirectX_CDirectDrawException", (0x005be180, 0x005be4e0), dd_code_arg)):
    _ctor, _describe = _address
    SPECS += [
        Spec(_name + "_GetDescription", _describe, "thiscall", [one_of(STRING_RESULT_PTR)],
             presets=result_exception(_code_arg), ignore_bytes=(STRING_RESULT,)),
        Spec(_name + "_Construct", _ctor, "thiscall", [_code_arg, text_or_null, mostly_derived],
             presets=string_world,
             exempt_blocks=tuple(_ctor + _offset for _offset in (0x128, 0x152, 0x1a6, 0x1aa, 0x207))),
    ]


# -- wip/drawer-r10: CGameThread::OnStart, CApplication::OnStart, SetActive,
# IsActive (directx_com_start.cpp). GetModuleHandleA / CoInitialize are API
# probes; CoInitializeEx is GetProcAddress' PROC_SLOT (a COM-style call with
# 2 arguments). CThread::OnStart's thunk and CWindowedApp::OnStart are
# probed callees (the base start-ups, not part of this batch). A failed
# GetModuleHandleA runs the real ThrowWin32Error, which ends in
# _CxxThrowException.
def com_hresult(h):
    return [0, 1, 0x80010106, h & 0xFFFFFFFF][(h >> 3) & 3]


COM_START_CALLEES = {
    0x0060e5d0: (0, "thiscall", "probe"),  # Win32::CThread::OnStart (jmp thunk)
    0x0060f880: (0, "thiscall", "probe"),  # Win32::CWindowedApp::OnStart
}


def com_start_spec(name, address, exempt):
    # Dead (exempt): as sync_spec's, the free of the location's first
    # temporary (its buffer is shared with the location by then) and the
    # code after ThrowWin32Error, which destroys the location as if the
    # throw returned.
    return Spec(name, address, "thiscall", [], presets=sync_world, globals=empty_text, callees=COM_START_CALLEES,
                virtuals={DS_PROC_SLOT: (2, {}, {"com": True, "returns": com_hresult})}, exempt_blocks=exempt)


SPECS += [
    com_start_spec("DirectX_CGameThread_OnStart", 0x005b6160,
                   (0x5b626a, 0x5b62c1, 0x5b62d7, 0x5b62de, 0x5b62e3, 0x5b630f, 0x5b6317, 0x5b6319, 0x5b631d,
                    0x5b6343, 0x5b634f, 0x5b6357, 0x5b6365, 0x5b636f, 0x5b6373, 0x5b6379, 0x5b6382)),
    com_start_spec("DirectX_CApplication_OnStart", 0x005b8d40,
                   (0x5b8e47, 0x5b8e9b, 0x5b8eb1, 0x5b8eb8, 0x5b8ebd, 0x5b8ee7, 0x5b8eef, 0x5b8ef1, 0x5b8ef5,
                    0x5b8f1b, 0x5b8f27, 0x5b8f2d, 0x5b8f39, 0x5b8f43, 0x5b8f47, 0x5b8f4d, 0x5b8f56)),
    # AL only: EAX's upper bytes are the caller's (see directx_com_start.cpp).
    Spec("DirectX_CApplication_SetActive", 0x005b8c30, "thiscall", [anything], eax_mask=0xFF),
    Spec("DirectX_CApplication_IsActive", 0x005b8c40, "thiscall", [], eax_mask=0xFF),
]


# -- wip/drawer-r10: the SurfaceCopy benchmark (directx_surface_copy.cpp).
# cpuid is the emulator's hook (emu.Emulator._on_cpuid: values fixed by the
# case and the count, sometimes ECX == 1 and sometimes the MMX bit). Two
# CSurfaces at SC_SURFACES (+0x40 apart), their IDirectDrawSurface fakes,
# a common owner (game slot 0x0c: CheckResult's restore on a lost
# surface). IDirectDrawSurface::Lock (COM 0x64) fills the description: a
# small size, a pitch, bits in a buffer per interface (sometimes the same
# buffer for both, so overlapping copies are compared too) and a bit
# count. Rectangle lists at SC_RECTS (source) / SC_RECTS + 0x100
# (destination). Not reachable here (exempt): the __except blocks of
# Cpu_GetSignature / Cpu_HasMmx (cpuid or emms faulting on CPUs without
# them) and LockedCopy's catch (...) handlers (the emulator ends a run at
# the throw; the in-process test SurfaceCopy_LockedCopyUnlocksOnException
# covers them).
SC = 0x1B00000
SC_SURFACES = SC
SC_IFACES = SC + 0x100
SC_OWNER = SC + 0x200
SC_RECTS = SC + 0x400
SC_OUT = SC + 0x800
SC_BITS = SC + 0x1000          # buffers 0x4000 apart
SC_ROW_SRC = SC + 0x20000      # the row copies' own buffers
SC_ROW_DST = SC + 0x30000
SC_ROUTINE_SLOT = 0x3E0         # MeasureTime's routine as a virtual probe


def sc_rect_fields(rng, at, count, small=False):
    fields = []
    for k in range(count):
        left, top = rng.randrange(0, 41), rng.randrange(0, 11)
        width = rng.choice([0, 1, 3, 11, 12, 16, 23, 24, 47, 64, 100]) if not small else rng.randrange(0, 13)
        if rng.random() < 0.3:
            width = rng.randrange(0, 101)
        height = rng.choice([0, 1, 2, 3, 6])
        for i, v in enumerate((left, top, left + width, top + height)):
            fields.append((at + 16 * k + 4 * i, v, 4))
        for i in range(4):   # the destination rectangle (right / bottom unused)
            fields.append((at + 0x100 + 16 * k + 4 * i, rng.randrange(0, 41) if i < 2 else rng.getrandbits(32), 4))
    return fields


def sc_surface_world(rng, pool, args):
    fields = [(SC_OWNER, FAKE_VTABLE, 4)]
    for k in range(2):
        surface, iface = SC_SURFACES + 0x40 * k, SC_IFACES + 0x40 * k
        fields += [(surface + 8, WORLD_BASE + iface, 4), (surface + 0xC, WORLD_BASE + SC_OWNER, 4),
                   (surface + 0x10, rng.choice([1, 2, 3, 3, 0, 4, rng.getrandbits(32)]), 4),
                   (iface, FAKE_VTABLE, 4)]
    if rng.random() < 0.2:   # both surfaces use the same interface (and buffer)
        fields.append((SC_SURFACES + 0x40 + 8, WORLD_BASE + SC_IFACES, 4))
    return fields + sc_rect_fields(rng, SC_RECTS, 3)


def sc_lock_desc(machine, ecx, args, h):
    """IDirectDrawSurface::Lock(rect, desc, flags, event): a description."""
    desc = args[2]
    which = 0 if args[0] == WORLD_BASE + SC_IFACES else 1
    for offset, value in ((8, h & 15), (0xC, (h >> 4) & 63), (0x10, (64, 128, 256, 96)[(h >> 10) & 3]),
                          (0x24, WORLD_BASE + SC_BITS + 0x4000 * which + ((h >> 12) & 31)),
                          (0x54, (8, 16, 24, 32, 32, 16, 8, (h >> 20) & 0xFF)[(h >> 17) & 7])):
        machine.guest_write(desc + offset, struct.pack("<I", value))


def sc_hresult(h):
    """DD_OK mostly (Lock and the blits retry until they get it), sometimes
    still drawing, lost, another error or a success code."""
    return hresult_from(h)


SC_COM = {0x0c: 0,
          # Blt (rectangles by contents: MeasureTime's is on its stack; fx:
          # size, DDFX, ROP) and BltFast (the source rectangle).
          0x14: (6, {1: 16, 3: 16, 5: ((0, 12),)}, {"com": True, "returns": sc_hresult}),
          0x1c: (6, {4: 16}, {"com": True, "returns": sc_hresult}),
          0x34: (2, {}, {"com": True, "returns": sc_hresult}),               # GetBltStatus
          0x64: (5, {2: ((0, 4),)}, {"com": True, "returns": sc_hresult}),   # Lock (desc: dwSize)
          0x80: (2, {}, {"com": True, "returns": sc_hresult})}               # Unlock
SC_EFFECTS = {0x64: sc_lock_desc}
SC_COM_OK = {offset: (entry if not isinstance(entry, tuple) else
                      (entry[0], entry[1], {**entry[2], "returns": lambda h: 0}))
             for offset, entry in SC_COM.items()}


def sc_surface(k):
    return lambda rng, pool: WORLD_BASE + SC_SURFACES + 0x40 * k


def sc_count(rng, pool):
    return rng.choice([1, 1, 2, 3, 0])


def sc_spec(name, address, args, **kwargs):
    return Spec(name, address, "fastcall", args, presets=sc_surface_world, virtuals=SC_COM,
                virtual_effects=SC_EFFECTS, callees=EXCEPTION_CTORS, **kwargs)


def sc_row_world(rng, pool, args):
    return sc_rect_fields(rng, SC_RECTS, 3)


def sc_bits(base, overlap_chance=0.0):
    def generate(rng, pool):
        if rng.random() < overlap_chance:   # inside the source buffer: an overlapping copy
            return WORLD_BASE + SC_ROW_SRC + 0x2000 + rng.randrange(-24, 25)
        return WORLD_BASE + base + 0x2000 + rng.randrange(0, 16)
    return generate


def sc_pitch(rng, pool):
    return rng.choice([64, 128, 256, 512, 96, 200, -128, -256])


def sc_row_spec(name, address, exempt=()):
    return Spec(name, address, "fastcall",
                [sc_bits(SC_ROW_SRC), sc_pitch, sc_bits(SC_ROW_DST, 0.15), sc_pitch, one_of(1, 2, 3, 4),
                 sc_count, one_of(WORLD_BASE + SC_RECTS), one_of(WORLD_BASE + SC_RECTS + 0x100)],
                presets=sc_row_world, exempt_blocks=exempt)


SPECS += [
    # 0x5c393e / 0x5c3944: the __except filter and handler (cpuid faulting).
    Spec("Cpu_GetSignature", 0x005c3900, "cdecl", [], exempt_blocks=(0x5c393e, 0x5c3944)),
    # 0x5c39ae / 0x5c39b4: cpuid faulting; 0x5c3a09 / 0x5c3a0f: emms faulting.
    Spec("Cpu_HasMmx", 0x005c3970, "cdecl", [], exempt_blocks=(0x5c39ae, 0x5c39b4, 0x5c3a09, 0x5c3a0f)),
    # Dead (exempt): the AMD K5 / K6 names (signature & 0xff0 = 0x500, 0x510,
    # 0x520, 0x530, 0x560 is family 5, which returned before the switch).
    Spec("Cpu_Detect", 0x005c3810, "cdecl", [], eax_mask=0,
         exempt_blocks=(0x5c38ac, 0x5c38b7, 0x5c38cd, 0x5c38e5, 0x5c38f0)),
    sc_row_spec("SurfaceCopy_CopyRectsMovs", 0x005c3a60),
    # Dead (exempt): the negative-remainder fix-ups of the alignment (the
    # destination address and 16 - remainder are below 2^31 here; for the
    # game's surfaces too), and the head clamped to the row (the head is
    # below 16, the row at least 46 bytes).
    sc_row_spec("SurfaceCopy_CopyRectsFpu", 0x005c3d60, (0x5c3dd6, 0x5c3de9, 0x5c3df5)),
    sc_row_spec("SurfaceCopy_CopyRectsMmx", 0x005c3f00, (0x5c3f76, 0x5c3f89, 0x5c3f95)),
    sc_spec("SurfaceCopy_LockedCopy", 0x005c3b40,
            [sc_surface(0), sc_surface(1), sc_count, one_of(WORLD_BASE + SC_RECTS),
             one_of(WORLD_BASE + SC_RECTS + 0x100), one_of(0x005c3a60, 0x005c3d60, 0x005c3f00)]),
    sc_spec("SurfaceCopy_Movs", 0x005c3a40, [sc_surface(0), sc_surface(1), sc_count, one_of(WORLD_BASE + SC_RECTS),
                                             one_of(WORLD_BASE + SC_RECTS + 0x100)]),
    sc_spec("SurfaceCopy_Fpu", 0x005c3d40, [sc_surface(0), sc_surface(1), sc_count, one_of(WORLD_BASE + SC_RECTS),
                                            one_of(WORLD_BASE + SC_RECTS + 0x100)]),
    sc_spec("SurfaceCopy_Mmx", 0x005c3ee0, [sc_surface(0), sc_surface(1), sc_count, one_of(WORLD_BASE + SC_RECTS),
                                            one_of(WORLD_BASE + SC_RECTS + 0x100)]),
    sc_spec("SurfaceCopy_Blt", 0x005c4070, [sc_surface(0), sc_surface(1), sc_count, one_of(WORLD_BASE + SC_RECTS),
                                            one_of(WORLD_BASE + SC_RECTS + 0x100)]),
    sc_spec("SurfaceCopy_BltFast", 0x005c40f0, [sc_surface(0), sc_surface(1), sc_count,
                                                one_of(WORLD_BASE + SC_RECTS), one_of(WORLD_BASE + SC_RECTS + 0x100)]),
    Spec("SurfaceCopy_MeasureTime", 0x005c4140, "fastcall",
         [one_of(FAKE_VTABLE + 0x1000 + SC_ROUTINE_SLOT), sc_surface(0), sc_surface(1),
          one_of(WORLD_BASE + SC_OUT)],
         presets=sc_surface_world, virtuals={**SC_COM, SC_ROUTINE_SLOT: (3, {1: 16, 2: 16})},
         virtual_effects=SC_EFFECTS, callees=EXCEPTION_CTORS, eax_mask=0),
    # DD_OK only: its hundreds of DirectDraw calls would almost always meet
    # an error that throws (the error paths are the callees' specs').
    Spec("SurfaceCopy_SelectFastest", 0x005c3740, "fastcall", [sc_surface(0), sc_surface(1)],
         presets=sc_surface_world, virtuals=SC_COM_OK, virtual_effects=SC_EFFECTS, callees=EXCEPTION_CTORS),
]


# -- Win32::CTimer constructor / destructor / Start / Stop and
# CMessageQueue::ProcessMessage (win32_timer.cpp, console-r10). The timer is
# the world (0x30 bytes); the Windows calls are API probes (GetModuleHandleA,
# GetProcAddress, timeBeginPeriod / EndPeriod / SetEvent / KillEvent,
# GetMessageA, TranslateMessage, DispatchMessageA). The Kernel32 function
# pointers at +0x28 / +0x2c are probe code addresses (stdcall, recorded);
# the event at +0x1c is a world object whose +4 part's vtable is
# FAKE_VTABLE (slot 0: the deleting destructor); the queue's vtable is
# FAKE_VTABLE (slot 2: the thread message). CWin32Waitable / CEvent's
# constructors, ~CWin32Waitable and Stop run (originals on both sides). A
# failed check runs the real thrower and ends in _CxxThrowException.
CT_SET_SLOT = 0x3D4
CT_CANCEL_SLOT = 0x3D8
CT_EVENT = 0x200
CT_DUE = 0x100


def ct_object(rng, pool, args):
    due = rng.choice([rng.randrange(3000) * 10000 + rng.randrange(10000), rng.getrandbits(64),
                      (1 << 64) - rng.getrandbits(32), 0x7FFFFFFF * 10000 - 1 + rng.randrange(3),
                      rng.choice(pool) * 10000 if pool else 0])
    return [(0x04, rng.getrandbits(32), 4), (0x08, rng.getrandbits(32), 4), (0x0C, rng.choice([0, 1]), 4),
            (0x10, 0, 4),  # no waiter list (~CWin32Waitable deletes it)
            (0x14, rng.choice([0, 0, rng.randrange(16), rng.getrandbits(32)]), 4),
            (0x18, rng.choice([0, rng.getrandbits(32)]), 4),
            (0x1C, rng.choice([0, WORLD_BASE + CT_EVENT]), 4),
            (0x20, rng.choice([0, rng.getrandbits(32) | 1]), 4),
            (0x28, FAKE_VTABLE + 0x1000 + CT_SET_SLOT, 4), (0x2C, FAKE_VTABLE + 0x1000 + CT_CANCEL_SLOT, 4),
            (CT_EVENT + 4, FAKE_VTABLE, 4), (CT_DUE, due & 0xFFFFFFFFFFFFFFFF, 8)]


def ct_queue(rng, pool, args):
    return [(0x00, FAKE_VTABLE, 4), (0x04, rng.choice([0, rng.getrandbits(32)]), 4)]


def ct_period(rng, pool):
    return rng.choice([0, 0, rng.randrange(3000), rng.getrandbits(32)])


def ct_returns(h):
    return 0 if h % 5 == 0 else (h >> 8) & 0xFFFFFFFF | 1


CT_VIRTUALS = {0x00: 1, 0x08: 3,
               CT_SET_SLOT: (6, {}, {"com": True, "returns": ct_returns}),
               CT_CANCEL_SLOT: (1, {}, {"com": True, "returns": ct_returns})}

# Dead (exempt), as at sync_spec: the first block of each list is the free
# of the location's first temporary (always shared by then); the others are
# the code after the ThrowWin32Error call, which destroys the location as if
# the throw returned. Stop's coverage ends at TimeProc 0x60d640, which
# follows it without a known function start.
SPECS += [
    Spec("Win32_CTimer_Construct", 0x0060cc70, "thiscall", [ct_period], presets=ct_object, globals=empty_text,
         virtuals=CT_VIRTUALS, new_fails=0.1,
         exempt_blocks=(0x60cda4, 0x60cdfa, 0x60ce0d, 0x60ce14, 0x60ce19, 0x60ce4b, 0x60ce53, 0x60ce55, 0x60ce59,
                        0x60ce7e, 0x60ce89, 0x60ce91, 0x60ce99, 0x60cea1, 0x60cea6, 0x60ceac)),
    Spec("Win32_CTimer_Destroy", 0x0060cfa0, "fastcall", [lambda rng, pool: WORLD_BASE + 4], presets=ct_object,
         globals=empty_text, virtuals=CT_VIRTUALS, eax_mask=0),
    Spec("Win32_CTimer_Start", 0x0060d0a0, "thiscall",
         [lambda rng, pool: WORLD_BASE + CT_DUE, ct_period, lambda rng, pool: rng.choice([0, 1])],
         presets=ct_object, globals=empty_text, virtuals=CT_VIRTUALS,
         exempt_blocks=(0x60d1b0, 0x60d207, 0x60d21d, 0x60d224, 0x60d229, 0x60d251, 0x60d259, 0x60d25b, 0x60d25f,
                        0x60d285, 0x60d291, 0x60d295, 0x60d29d, 0x60d2a7, 0x60d2ab, 0x60d2b4)),
    Spec("Win32_CTimer_Stop", 0x0060d3e0, "thiscall", [], presets=ct_object, globals=empty_text,
         virtuals=CT_VIRTUALS, cover_until=0x0060d640,
         exempt_blocks=(0x60d4de, 0x60d535, 0x60d54c, 0x60d553, 0x60d558, 0x60d580, 0x60d588, 0x60d58a, 0x60d58e,
                        0x60d5b4, 0x60d5c0, 0x60d5c4, 0x60d5c9, 0x60d5d3, 0x60d5d7, 0x60d5ed)),
    Spec("Win32_CMessageQueue_ProcessMessage", 0x0060d740, "thiscall",
         [lambda rng, pool: rng.choice([0, WORLD_BASE + 0x40])], presets=ct_queue, globals=empty_text,
         virtuals=CT_VIRTUALS,
         exempt_blocks=(0x60d84a, 0x60d8a5, 0x60d8bb, 0x60d8c2, 0x60d8c7, 0x60d8f1, 0x60d8f9, 0x60d8fb, 0x60d8ff,
                        0x60d925, 0x60d931, 0x60d937, 0x60d943, 0x60d94d, 0x60d951, 0x60d957, 0x60d960)),
]


# -- CCDAudio::CreateCallbackWindow and Win32::DetachModule (console-r10:
# win32_cdaudio_window.cpp, win32_detach_module.cpp). RegisterClassExA,
# CreateWindowExA, GetModuleFileNameA and GetDriveTypeA are API probes.
# DetachModule's module is the world (a PE header with random sections) or
# an invalid handle; DetachMemory 0x61ab60 (fastcall start, size) is probed
# with EDX recorded and a negative result about one call in eight (then the
# real ThrowHResult runs); GetSectionDetachFlag and the release DebugLog (a
# bare ret) run.
def _dm_edx(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_EDX
    return (machine.uc.reg_read(UC_X86_REG_EDX),)


DM_CALLEES = {0x0061ab60: (0, "thiscall", lambda h: 0x80004005 if h % 8 == 0 else h % 3, None, _dm_edx)}
DM_NT = 0x80


def dm_module(rng, pool):
    return rng.choice([WORLD_BASE] * 6 + [0, 0x80000000 | rng.getrandbits(31)])


def dm_flags(rng, pool):
    flags = rng.getrandbits(32)
    return flags | 0x1F if rng.random() < 0.3 else flags


def dm_world(rng, pool, args):
    sections = rng.randrange(7)
    fields = [(0x3C, DM_NT, 4), (DM_NT + 6, sections, 2), (DM_NT + 0x14, 0xE0, 2),
              (DM_NT + 0x54, rng.getrandbits(16), 4), (DM_NT + 0x88, rng.choice([0x1000, 0x2000, 0x3000]), 4)]
    for i in range(sections):
        section = DM_NT + 0x18 + 0xE0 + i * 0x28
        kind = rng.choice([0x20000000, 0x02000000, 0x80000000, 0x40000000, 0])
        fields += [(section + 8, rng.getrandbits(16), 4), (section + 0x0C, rng.choice([0x1000, 0x2000, 0x3000]), 4),
                   (section + 0x24, kind | rng.getrandbits(25), 4)]
    return fields


# Dead (exempt): the code after each ThrowWin32Error / ThrowHResult call,
# which destroys the location as if the throw returned.
SPECS += [
    Spec("Win32_CCDAudio_CreateCallbackWindow", 0x006157c0, "thiscall", [], eax_mask=0,
         presets=lambda rng, pool, args: [(4, rng.getrandbits(32), 4)], globals=empty_text,
         exempt_blocks=(0x615947, 0x61596e, 0x615970, 0x615974, 0x61599d, 0x6159a7, 0x615aed, 0x615b0f, 0x615b11,
                        0x615b15, 0x615b3e, 0x615b48)),
    Spec("Win32_DetachModule", 0x0061b190, "stdcall", [dm_module, dm_flags], presets=dm_world,
         globals=empty_text, callees=DM_CALLEES,
         exempt_blocks=(0x61b2c7, 0x61b460, 0x61b5e4, 0x61b60b, 0x61b615, 0x61b619, 0x61b62b, 0x61b634)),
]


# -- CSiedlerMainWindow's client-area buttons, keys, activation, destroy and
# cursor members (main_window_input.cpp, console-r10), on the mw_window
# world. Push's record keeps byte 4 (the virtual key) of the key messages 1
# / 2; ShowCursor, SetCursor, GetMessagePos and ClientToScreen are API
# probes (a failed ClientToScreen runs the real ThrowWin32Error);
# CMainWindow::OnDestroy, CDirectXMainWindow::OnActivateApp,
# CGameMainWindow::WindowProc, DIAcquire / DIUnacquire and CEvent::Set (on
# the lpMouseTypeChanged event, a global) are probed; slot 28 is a virtual.
# Dead (exempt) in the button handlers: the code after ThrowWin32Error,
# which destroys the location as if the throw returned.
def mwi_push_record(machine, ecx, args):
    message = bytes(machine.guest_read(args[0], 0x14))
    kept = message[0:2] + (message[4:5] if message[0] <= 2 else b"") + message[8:12]
    return (kept, args[1], args[2] & 0xFF)


MWI_CALLEES = {
    **MW_CALLEES,
    0x004309c0: (3, "thiscall", "probe", None, mwi_push_record),  # MessageQueue::Push
    0x006100d0: (1, "thiscall", "probe"),  # Win32::CMainWindow::OnDestroy
    0x005b9000: (3, "thiscall", "probe"),  # DirectX::CDirectXMainWindow::OnActivateApp
    0x005b5ea0: (4, "thiscall", "probe"),  # DirectX::CGameMainWindow::WindowProc
    0x005b9f90: (0, "thiscall", "probe"),  # DirectX::CDirectInputDevice::DIAcquire
    0x005b9fb0: (0, "thiscall", "probe"),  # DirectX::CDirectInputDevice::DIUnacquire
    0x0042cf80: (0, "thiscall", "probe"),  # Win32::CEvent::Set
}
MWI_VIRTUALS = {**MW_VIRTUALS, 0x70: 2}


def mwi_window(rng, pool, args):
    return mw_window(rng, pool, args) + [
        (0x10, rng.choice([0, rng.getrandbits(32)]), 4), (0x30, rng.choice([0, 1, 0x40]), 1),
        (0x44, rng.choice([0, 1, 0x10]), 1), (0x2c, rng.getrandbits(32), 4), (0x28, rng.getrandbits(32), 4)]


def mwi_key(rng, pool):
    return rng.choice([0x10, 0x11, 0x12, 0x13, 0x0f, rng.getrandbits(32)])


def mwi_spec(name, address, args, **kwargs):
    return Spec(name, address, "thiscall", args, presets=mwi_window, globals=kwargs.pop("globals", mw_globals),
                callees=MWI_CALLEES, virtuals=MWI_VIRTUALS, **kwargs)


SPECS += [
    mwi_spec("CSiedlerMainWindow_OnDestroy", 0x0045c300, [anything]),
    mwi_spec("CSiedlerMainWindow_OnActivateApp", 0x0045c780, [anything, string_bool, anything]),
    mwi_spec("CSiedlerMainWindow_OnSetCursor", 0x0045c330, [anything, anything, anything, anything]),
    mwi_spec("CSiedlerMainWindow_OnKey", 0x0045b370, [anything, mwi_key, string_bool, anything, anything],
             eax_mask=0),
    mwi_spec("CSiedlerMainWindow_OnSysKey", 0x0045b530, [anything, mwi_key, string_bool, anything, anything]),
    mwi_spec("CSiedlerMainWindow_OnLButtonDown", 0x0045b630, [anything, string_bool, anything, anything, anything],
             eax_mask=0, exempt_blocks=(0x45b79b, 0x45b7ba, 0x45b7bc, 0x45b7c1, 0x45b7eb, 0x45b7f7), globals=lambda rng, pool, args: mw_globals(rng, pool, args) + empty_text(rng, pool, args)),
    mwi_spec("CSiedlerMainWindow_OnLButtonUp", 0x0045b850, [anything, anything, anything, anything], eax_mask=0, exempt_blocks=(0x45b998, 0x45b9b7, 0x45b9b9, 0x45b9be, 0x45b9e8, 0x45b9f4),
             globals=lambda rng, pool, args: mw_globals(rng, pool, args) + empty_text(rng, pool, args)),
    mwi_spec("CSiedlerMainWindow_OnRButtonDown", 0x0045ba50, [anything, string_bool, anything, anything, anything],
             eax_mask=0, exempt_blocks=(0x45bba9, 0x45bbc8, 0x45bbca, 0x45bbcf, 0x45bbf9, 0x45bc05), globals=lambda rng, pool, args: mw_globals(rng, pool, args) + empty_text(rng, pool, args)),
    mwi_spec("CSiedlerMainWindow_OnRButtonUp", 0x0045bc70, [anything, anything, anything, anything], eax_mask=0, exempt_blocks=(0x45bdb8, 0x45bdd7, 0x45bdd9, 0x45bdde, 0x45be08, 0x45be14),
             globals=lambda rng, pool, args: mw_globals(rng, pool, args) + empty_text(rng, pool, args)),
    mwi_spec("CSiedlerMainWindow_SetSoftwareCursor", 0x0045c700,
             [anything, lambda rng, pool: rng.choice([0, WORLD_BASE + 0x500])]),
]


# -- CSiedlerMainWindow::ClipCursorToPoint / ReleaseCursorClip
# (main_window_input.cpp, console-r10): GetCursorPos and ClipCursor are API
# probes (a failure runs the real ThrowWin32Error). Dead (exempt): the code
# after ThrowWin32Error, which destroys the location as if the throw
# returned (ReleaseCursorClip's 0x45d3b6 is the free of the first
# temporary's buffer, always shared by then, as at sync_spec).
MWC_CALLEES = {k: v for k, v in MWI_CALLEES.items() if k not in (0x0045cf20, 0x0045d2a0)}


def mwc_window(rng, pool, args):
    return mwi_window(rng, pool, args) + [(0x20, rng.choice([0, 1, 1, 1, 2]), 4)]


def mwc_globals(rng, pool, args):
    return mw_globals(rng, pool, args) + empty_text(rng, pool, args)


SPECS += [
    Spec("CSiedlerMainWindow_ClipCursorToPoint", 0x0045cf20, "thiscall", [], eax_mask=0, exempt_blocks=(0x45d07a, 0x45d09e, 0x45d0a0, 0x45d0a4, 0x45d0ce, 0x45d0d8, 0x45d20e, 0x45d22d, 0x45d22f, 0x45d233,
                        0x45d25d, 0x45d267), presets=mwc_window,
         globals=mwc_globals, callees=MWC_CALLEES, virtuals=MWI_VIRTUALS),
    Spec("CSiedlerMainWindow_ReleaseCursorClip", 0x0045d2a0, "thiscall", [], eax_mask=0, exempt_blocks=(0x45d3b6, 0x45d40d, 0x45d424, 0x45d42b, 0x45d430, 0x45d45c, 0x45d464, 0x45d466, 0x45d46a, 0x45d490,
                        0x45d49c, 0x45d4a4, 0x45d4a9, 0x45d4b3, 0x45d4b7, 0x45d4bd), presets=mwc_window,
         globals=mwc_globals, callees=MWC_CALLEES, virtuals=MWI_VIRTUALS),
]


# -- CSiedlerMainWindow::OnMouseMove (main_window_input.cpp, console-r10):
# SetPosition is probed (MW_CALLEES). The code after the try block is the
# false start 0x45c050 (covered up to its ret 0x45c09a); the catch block
# 0x45c02c..0x45c04c is only reachable by a C++ exception; the code after
# ThrowWin32Error (destroying the location) is dead.
SPECS += [
    Spec("CSiedlerMainWindow_OnMouseMove", 0x0045be80, "thiscall", [anything, anything, anything, anything],
         eax_mask=0, presets=mwi_window, globals=mwc_globals, callees=MWI_CALLEES, virtuals=MWI_VIRTUALS,
         cover_until=0x0045c09d,
         exempt_blocks=(0x45bfa6, 0x45bfc2, 0x45bfc4, 0x45bfc8, 0x45bfef, 0x45bff9, 0x45bffc, 0x45c02c, 0x45c033,
                        0x45c039, 0x45c04d)),
]


# -- CSiedlerMainWindow::OnChar (main_window_input.cpp, console-r10): the
# CRT's mblen / mbtowc run (C locale: mbtowc copies the byte); __mb_cur_max
# 0x7a5808 is 1 or 2 (with 2, a zero character makes mblen give 0, so it
# is kept as a lead byte). Push's record keeps bytes 4 and 6..7 (the
# character and the wide character) of message 3.
def mwch_push_record(machine, ecx, args):
    message = bytes(machine.guest_read(args[0], 0x14))
    kept = message[0:2] + message[4:5] + (message[6:8] if message[0] == 3 else b"") + message[8:12]
    return (kept, args[1], args[2] & 0xFF)


MWCH_CALLEES = {**MWI_CALLEES, 0x004309c0: (3, "thiscall", "probe", None, mwch_push_record)}


def mwch_window(rng, pool, args):
    return mwi_window(rng, pool, args) + [(0x3c, rng.choice([0, 0, 1, 0x80]), 1), (0x3d, rng.getrandbits(8), 1),
                                          (0x3e, rng.getrandbits(8), 1)]


SPECS += [
    Spec("CSiedlerMainWindow_OnChar", 0x0045b420, "thiscall",
         [anything, lambda rng, pool: rng.choice([0, 0x41, 0xE4, rng.getrandbits(32)]), anything], eax_mask=0,
         presets=mwch_window, callees=MWCH_CALLEES, virtuals=MWI_VIRTUALS,
         globals=lambda rng, pool, args: mw_globals(rng, pool, args) + [(0x007a5808, rng.choice([1, 2]), 4)]),
]


# -- Win32::priv::ChecksumBlock and Win32::ChecksumModuleCode
# (win32_checksum.cpp, console-r11). ChecksumBlock: a block in the world
# (lazily random dwords), sizes mostly small (below 4: no loop), random
# seeds; EAX (the xor half) is compared, the sum half in EDX only by the
# in-process test (Win32Checksum_MatchOriginal) since run.py compares no
# EDX. ChecksumModuleCode: the module is the world (a PE header with
# random sections, code sections near the 2,000,000-byte limit) or <= 0
# (the ThrowHResult, which runs); ChecksumBlock is probed (fastcall: EDX
# recorded, EDX:EAX from the probe), so each section's chained seed is
# compared; GetSectionDetachFlag runs (verified).
def _cs_block_effect(machine, ecx, args, h):
    from unicorn.x86_const import UC_X86_REG_EDX
    machine.uc.reg_write(UC_X86_REG_EDX, (h >> 32) & 0xFFFFFFFF)
    return h & 0xFFFFFFFF


CS_CALLEES = {0x0061b6a0: (2, "thiscall", "probe", _cs_block_effect, lambda m, ecx, args: (*_dm_edx(m, ecx, args), *args))}
CS_LIMIT = 2000000


def cs_world(rng, pool, args):
    sections = rng.randrange(7)
    optional = rng.choice([0xE0, 0x60])
    fields = [(0x3C, DM_NT, 4), (DM_NT + 6, sections, 2), (DM_NT + 0x14, optional, 2),
              (DM_NT + 0x88, 0x3000, 4)]
    for i in range(sections):
        section = DM_NT + 0x18 + optional + i * 0x28
        kind = rng.choice([0x20000000, 0x20000000, 0x02000000, 0x80000000, 0x40000000, 0])
        size = rng.choice([CS_LIMIT, CS_LIMIT + 1, CS_LIMIT + rng.randrange(1, 5000), rng.randrange(CS_LIMIT),
                           rng.getrandbits(32)])
        fields += [(section + 8, size, 4), (section + 0x0C, rng.choice([0x1000, 0x3000, rng.getrandbits(20)]), 4),
                   (section + 0x24, kind | rng.getrandbits(25), 4)]
    return fields


SPECS += [
    Spec("Win32_ChecksumBlock", 0x0061b6a0, "fastcall",
         [lambda rng, pool: WORLD_BASE + 0x100 + rng.randrange(64),
          lambda rng, pool: rng.choice([rng.randrange(4), rng.randrange(400), rng.randrange(4, 9)]),
          anything, anything],
         out_registers=("edx",)),  # EDX:EAX (the sum in EDX)
    Spec("Win32_ChecksumModuleCode", 0x0061b6e0, "fastcall",
         [lambda rng, pool: rng.choice([WORLD_BASE] * 6 + [0, 0x80000000 | rng.getrandbits(31)])],
         presets=cs_world, globals=empty_text, callees=CS_CALLEES, out_registers=("edx",),
         # Dead (exempt): the code after ThrowHResult (which always
         # throws), destroying the location; and 0x61b847, the delete of
         # the first temporary: the location shares its buffer (assign
         # shares a fresh buffer), so its count is never 0 there.
         exempt_blocks=(0x61b847, 0x61b906, 0x61b888, 0x61b89e, 0x61b8a5, 0x61b8aa, 0x61b8d3, 0x61b8db, 0x61b8dd, 0x61b8e1, 0x61b912,
                        0x61b916, 0x61b91a, 0x61b924, 0x61b928, 0x61b92e)),
]


# -- GameConfig::FindCDDrive (game_config_cd.cpp, console-r11): the result
# string at world +0x200, the file name a std::string at +0x400 (buffer
# +0x500, from string_fields: sometimes without buffer, shared or odd);
# GetDriveTypeA is an API probe (root recorded); the CRT's _access
# (0x61f874, cdecl) is probed, recorded with the path's text and the mode,
# "exists" (0) about one call in twenty, so a case finds one of the 45
# roots or none. The string helpers (0x408e50 and the members) run.
def fcd_access_record(machine, ecx, args):
    return (tp_cstring(machine, args[0]), args[1])


FCD_CALLEES = {0x0061f874: (2, "cdecl", lambda h: 0 if h % 20 == 0 else 0xFFFFFFFF, None, fcd_access_record)}

SPECS += [
    Spec("GameConfig_FindCDDrive", 0x004137e0, "fastcall",
         [lambda rng, pool: WORLD_BASE + 0x200, lambda rng, pool: WORLD_BASE + 0x400],
         presets=lambda rng, pool, args: string_fields(rng, 0x400, 0x500)[0], globals=empty_text,
         callees=FCD_CALLEES,
         # Dead (exempt): 0x41385e / 0x4138c0, the "" for a path without
         # buffer (root + file always has the root's three characters);
         # 0x413925, the inlined erase's _Eos after _Grow (erasing all
         # leaves 0 characters, for which _Grow returns false); 0x413949,
         # an instruction nothing jumps to (the dropped test of the write
         # check).
         exempt_blocks=(0x41385e, 0x4138c0, 0x413925, 0x413949)),
]


# -- GameConfig::GetCDVideoDirectory (game_config_cd.cpp, console-r11): the
# configuration is the world, its six path strings from string_fields
# (buffers in CONFIG_TEXT), +0x88 zero or not; the result at CONFIG_OUT;
# PathIndexForFileKind (on g_config), PathString, GfxGroup61, the string
# members, the assert (which > 3) and the release DebugLog run.
def cvd_config(rng, pool, args):
    fields = []
    for i in range(6):
        fields += string_fields(rng, 0xc0 + 0x10 * i, CONFIG_TEXT + 0x80 * i)[0]
    fields.append((0x88, rng.choice([0, 0, rng.getrandbits(32)]), 4))
    return fields


SPECS += [
    Spec("GameConfig_GetCDVideoDirectory", 0x00412c30, "thiscall",
         [lambda rng, pool: WORLD_BASE + CONFIG_OUT,
          lambda rng, pool: rng.getrandbits(32) if rng.random() < 0.08 else rng.randrange(4)],
         presets=cvd_config, globals=null_string_count),
]


# -- GameConfig::SetCDDrive (game_config_cd.cpp, console-r11): the
# configuration is the world, its six paths and the argument (at +0x400,
# buffer +0x500, sometimes sharing the first path's buffer) from
# string_fields; the argument is sometimes one of the paths itself.
def scd_config(rng, pool, args):
    fields = []
    first = None
    for i in range(6):
        more, ptr = string_fields(rng, 0xc0 + 0x10 * i, CONFIG_TEXT + 0x80 * i)
        fields += more
        first = first or ptr
    fields += string_fields(rng, 0x400, 0x500, shared_ptr=first)[0]
    return fields


# The inlined assigns read npos from its static member (0x655390): a small
# value there sometimes, so their min(npos, length) takes npos (always
# written: globals keep what an earlier case wrote).
def scd_globals(rng, pool, args):
    npos = 0xFFFFFFFF if rng.random() < 0.8 else rng.randrange(4)
    return null_string_count(rng, pool, args) + [(0x00655390, npos, 4)]


SPECS += [
    Spec("GameConfig_SetCDDrive", 0x00412830, "thiscall",
         [lambda rng, pool: rng.getrandbits(32) if rng.random() < 0.08 else rng.randrange(7),
          lambda rng, pool: WORLD_BASE + (0x400 if rng.random() < 0.7 else 0xc0 + 0x10 * rng.randrange(6))],
         eax_mask=0, presets=scd_config, globals=scd_globals),
]


# -- GameConfig::FindCD (game_config_cd.cpp, console-r11): the
# configuration is the world (+0x150 / +0x158 zero or not), *which at
# CONFIG_OUT. FindCDByValue (0x4131b0) is probed (found about one call in
# three); FindCDDrive (fastcall result, file) is probed, recorded with the
# file string's text, and gives "" (no buffer) or "D:\\" (a buffer at
# CONFIG_TEXT with its count byte); SetCDDrive is probed, recorded with
# *which and the root's text; compare and != (0x40a0e0, 0x413ad0) run.
def fcd_string_text(machine, address):
    ptr, length = struct.unpack("<II", bytes(machine.guest_read(address + 4, 8)))
    return bytes(machine.guest_read(ptr, min(length, 64))) if ptr else None


def fcd_drive_record(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_EDX
    return (fcd_string_text(machine, machine.uc.reg_read(UC_X86_REG_EDX)),)


def fcd_drive_effect(machine, ecx, args, h):
    if h % 3 == 0:
        machine.guest_write(WORLD_BASE + CONFIG_TEXT, bytes([0]) + b"D:\\\x00")
        machine.guest_write(ecx, struct.pack("<IIII", h & 0xFF, WORLD_BASE + CONFIG_TEXT + 1, 3, 3))
    else:
        machine.guest_write(ecx, struct.pack("<IIII", h & 0xFF, 0, 0, 0))
    return ecx


FIND_CD_CALLEES = {
    0x004131b0: (1, "thiscall", lambda h: 1 if h % 3 == 0 else 0),                       # FindCDByValue
    0x004137e0: (0, "thiscall", "probe", fcd_drive_effect, fcd_drive_record),           # FindCDDrive
    0x00412830: (2, "thiscall", "probe", None,
                 lambda m, ecx, args: (args[0], fcd_string_text(m, args[1]))),          # SetCDDrive
}

SPECS += [
    Spec("GameConfig_FindCD", 0x004131d0, "thiscall", [lambda rng, pool: WORLD_BASE + CONFIG_OUT],
         eax_mask=0xFF, callees=FIND_CD_CALLEES, globals=null_string_count,
         # Dead (exempt): the "" assigns for a null marker text (the texts
         # are constants, `test eax,eax` on their addresses).
         exempt_blocks=(0x413593, 0x4135f6, 0x4136a6, 0x4136bf),
         presets=lambda rng, pool, args: [
             (CONFIG_OUT, rng.getrandbits(32) if rng.random() < 0.1 else (rng.randrange(11) - 4) & 0xFFFFFFFF, 4),
             (0x150, rng.choice([0, 1, rng.getrandbits(8)]), 1), (0x158, rng.choice([0, 1, rng.getrandbits(8)]), 1)]),
]


# -- CSiedlerMainWindow::OnDisplayChange (main_window_display.cpp,
# console-r11): the window is the world (+0x40 a software cursor or 0, +0x28
# -1 sometimes), g_app (0x7e9168) a world object (its instance +8 lazily
# random); LoadCursorA (fails one call in four: the real ThrowWin32Error
# throws), SetCursor and GetLastError are API probes; DebugLog runs.
SPECS += [
    Spec("CSiedlerMainWindow_OnDisplayChange", 0x0045b0d0, "thiscall", [anything, anything, anything, anything],
         eax_mask=0, globals=lambda rng, pool, args: [(0x007e9168, WORLD_BASE + 0x600, 4)] + empty_text(rng, pool, args),
         presets=lambda rng, pool, args: [
             (0x40, rng.choice([0, 0, WORLD_BASE + 0x500]), 4),
             (0x28, rng.choice([0xFFFFFFFF, 0x73, rng.getrandbits(32)]), 4)],
         # Dead (exempt): the code after ThrowWin32Error (never returns),
         # destroying the locations.
         exempt_blocks=(0x45b1eb, 0x45b329)),
]
# -- framework-r11: the exceptions' Describe functions and CFileNotFound
# (win32_describe.cpp). The object is at world 0: its message (+8) and the
# file name (+0x18) get buffers in scratch slots 5 and 6 (member_strings);
# the result goes to STRING_RESULT. The five "<text> + message" functions
# and COutOfMemory's give the result the low byte of its own address as
# allocator byte (compared); CFileNotFound's is an uninitialized stack byte
# of the original (ignore_bytes; never read: MSVC 6.0's allocator is an
# empty class).
FNF_STRINGS = member_strings((0x08, 0x18))

# Dead (all six): the _Eos after the inlined erase(0, npos) of the sum and
# of the head (start + 0x178 / + 0x1e1; COutOfMemory's head: 0x6129e8): the
# new length is 0, for which _Grow returns false.
SPECS += [
    Spec(_name, _address, "thiscall", [one_of(STRING_RESULT_PTR)], presets=FNF_STRINGS,
         exempt_blocks=((0x006129e8,) if _address == 0x00612890 else (_address + 0x178, _address + 0x1e1)))
    for _name, _address in (("Win32_CException_Describe", 0x00611b90), ("Win32_CRunTimeError_Describe", 0x00614c90),
                            ("Win32_CProgrammingError_Describe", 0x00614f00),
                            ("Win32_CTimeout_Describe", 0x00615270),
                            ("DirectX_CAppNotActiveException_GetDescription", 0x005b89e0),
                            ("Lobby_CDataError_Describe", 0x00600500), ("Lobby_CSyncError_Describe", 0x00600870),
                            ("Lobby_CReparseError_Describe", 0x00600be0),
                            ("Win32_COutOfMemory_Describe", 0x00612890))
]

SPECS += [
    # Dead: 0x612463 / 0x612467 decrement the count of " not found!" after
    # erase() (0x407b10), which has split it, so the count is always 0.
    Spec("Win32_CFileNotFound_Describe", 0x006121f0, "thiscall", [one_of(STRING_RESULT_PTR)], presets=FNF_STRINGS,
         ignore_bytes=(STRING_RESULT,), exempt_blocks=(0x00612463, 0x00612467)),
    # Dead: 0x611ed9 / 0x611edd the same for the message after erase(), and
    # 0x612001 the _Eos after erase(0, npos) of the description (length 0).
    Spec("Win32_CFileNotFound_Construct", 0x00611db0, "thiscall", [text_or_null, mostly_derived],
         presets=string_world, globals=empty_text, exempt_blocks=(0x00611ed9, 0x00611edd, 0x00612001)),
    # Dead (both strings): the _Eos after erase(0, npos) (0x6120fd, 0x61218f)
    # and the count decrement of a buffer the split has just made unshared
    # (0x61211f, 0x6121b1), as in the message destructors.
    Spec("Win32_CFileNotFound_Destroy", 0x00612060, "thiscall", [], eax_mask=0, presets=FNF_STRINGS,
         exempt_blocks=(0x006120fd, 0x0061211f, 0x0061218f, 0x006121b1)),
]


# -- framework-r11: the window classes (win32_windows.cpp). The window
# object is at world 0 with the fake vtable (slots by byte offset: 8
# GetWindowClass, 0xc WindowProc, 0x10 OnDestroy, 0x14 OnActivateApp, 0x18
# OnClose, 0x1c OnEraseBackground, 0x20 OnPaint, 0x24 OnSetCursor, 0x28
# OnSysCommand). GetWindowClass's probe returns WIN_CLASS, a WNDCLASSA
# with lazily random fields and a class name that is text or null; a
# CREATESTRUCT argument is at WIN_CREATE (its name text or null); the
# application g_app (0x7e9168) at WIN_APP (hInstance at +8; its slot 2 is
# a probe). RegisterClassA, CreateWindowExA, LoadIconA, LoadCursorA,
# GetSystemMetrics, PostQuitMessage, GetWindowLongA (0 or the world base)
# and SetWindowLongA are API probes (emu.py).
WIN_CLASS = SCRATCH + 109 * SCRATCH_SLOT_BYTES
WIN_CREATE = SCRATCH + 110 * SCRATCH_SLOT_BYTES
WIN_APP = SCRATCH + 111 * SCRATCH_SLOT_BYTES
WIN_TITLE = SCRATCH + 108 * SCRATCH_SLOT_BYTES
WIN_TITLE_BUFFER = SCRATCH + 107 * SCRATCH_SLOT_BYTES
WIN_MESSAGES = (0x2, 0xF, 0x10, 0x14, 0x1C, 0x20, 0x112, 0, 1, 0xE, 0x13, 0x15, 0x1B, 0x1D, 0x1F, 0x21, 0x111,
                0x113, 0x200)


def win_world(rng, pool, args):
    fields = [(0, FAKE_VTABLE, 4), (WIN_APP, FAKE_VTABLE + DS_GAME_SLOTS, 4),
              (WIN_CLASS + 0x24, text_or_null(rng, pool), 4), (WIN_CREATE + 0x24, text_or_null(rng, pool), 4)]
    title, _ = string_fields(rng, WIN_TITLE, WIN_TITLE_BUFFER)
    text = rng.randrange(0x40)
    fields += title + [(STRING_TEXT + i, rng.randint(1, 255), 1) for i in range(text)] + [(STRING_TEXT + text, 0, 1)]
    return fields


def win_globals(rng, pool, args):
    return [(0x007E9168, WORLD_BASE + WIN_APP, 4),
            (0x007E9170, rng.choice([0, 4, 8, 0x20, rng.getrandbits(32)]), 4),
            (0x007E9174, WORLD_BASE if rng.random() < 0.95 else 0, 4),
            (0x007E8BE8, rng.choice([0, WORLD_BASE, rng.getrandbits(32)]), 4)]


def win_message(rng, pool):
    return rng.choice(WIN_MESSAGES) if rng.random() < 0.85 else rng.getrandbits(32)


# GetWindowClass's argument is a stack buffer (recorded as 0: its address
# differs between the two functions).
WIN_VIRTUALS = {0x08: (1, {}, {"returns": lambda h: WORLD_BASE + WIN_CLASS, "masks": {0: 0}}), 0x0C: 4, 0x10: 1, 0x14: 3, 0x18: 1,
                0x1C: 2, 0x20: 1, 0x24: 4, 0x28: 4, DS_GAME_SLOTS + 0x08: 1}


def win_spec(name, address, args, convention="thiscall", **kwargs):
    return Spec(name, address, convention, args, presets=win_world, globals=win_globals, virtuals=WIN_VIRTUALS,
                **kwargs)


WIN_PROC_ARGS = [anything, win_message, anything, anything]
SPECS += [
    win_spec("Win32_CWindow_Create", 0x0060fea0, [one_of(WORLD_BASE + WIN_TITLE)]),
    win_spec("Win32_CWindow_CreateEx", 0x0060ff00, [one_of(WORLD_BASE + WIN_CREATE)]),
    win_spec("Win32_CWindow_GetWindowClass", 0x0060ffa0, [one_of(WORLD_BASE + WIN_CREATE)]),
    win_spec("Win32_CWindow_WindowProc", 0x00610020, WIN_PROC_ARGS),
    win_spec("Win32_CWindow_StaticWindowProc", 0x00610040, WIN_PROC_ARGS, convention="stdcall"),
    # EAX: what PostQuitMessage leaves (callers ignore it).
    win_spec("Win32_CMainWindow_OnDestroy", 0x006100d0, [anything], eax_mask=0),
    win_spec("Win32_CMainWindow_WindowProc", 0x006100e0, WIN_PROC_ARGS),
    win_spec("DirectX_CDirectXMainWindow_OnActivateApp", 0x005b9000,
             [anything, lambda rng, pool: rng.choice([0, 1, 0x100, rng.getrandbits(32)]), anything]),
    win_spec("DirectX_CDirectXMainWindow_WindowProc", 0x005b9020, WIN_PROC_ARGS),
    win_spec("DirectX_CGameMainWindow_Create", 0x005b5d50, [one_of(WORLD_BASE + WIN_TITLE)]),
    win_spec("DirectX_CGameMainWindow_WindowProc", 0x005b5ea0, WIN_PROC_ARGS),
    # EAX (the destructors): the caller's, passed through ~CObject; the
    # scalar deleting destructors (their only callers) set EAX themselves.
    win_spec("Win32_CWindowBase_Destructor", 0x0060f9a0, [], eax_mask=0),
    win_spec("Win32_CWindow_Destructor", 0x0060fe90, [], eax_mask=0),
    win_spec("DirectX_CGameMainWindow_Destructor", 0x005b5d30, [], eax_mask=0),
]


# -- framework-r11: CGameApp / CGameAppDraw members (directx_game_app.cpp).
# The application is at world 0 (the fake vtable: slots 3 StopThreads, 4
# Initialize, 5 Shutdown), its thread list at +0x24 with 0..5 links in
# GA_LINKS (a ring; sometimes a link without element), the threads in
# GA_THREADS, the main window at GA_WINDOW (fake vtable, slot 0 the
# deleting destructor). CGameThread::SetActive, CApplication::OnStart and
# CWindowBase::Destroy are probed; the list walk (0x60b5f0), base_new_link
# (the bump allocator), insert, IsActive, CApplication::SetActive and the
# CoUninitialize thunk run.
GA_LINKS = SCRATCH + 105 * SCRATCH_SLOT_BYTES
GA_THREADS = SCRATCH + 106 * SCRATCH_SLOT_BYTES
GA_WINDOW = SCRATCH + 107 * SCRATCH_SLOT_BYTES


def ga_world(rng, pool, args):
    count = rng.randrange(6)
    fields = [(0, FAKE_VTABLE, 4), (0x1C, rng.choice([0, 1, rng.getrandbits(8)]), 1),
              (0x24 + 0x08, WORLD_BASE + GA_LINKS + 8 * (count - 1) if count else 0, 4), (0x24 + 0x0C, count, 4),
              (0x24 + 0x10, 0, 4),
              (0x3C, 0 if rng.random() < 0.25 else WORLD_BASE + GA_WINDOW, 4),
              (0x40, rng.choice([0, 0, 1, rng.getrandbits(8)]), 1), (GA_WINDOW, FAKE_VTABLE + DS_GAME_SLOTS, 4)]
    for i in range(count):
        fields += [(GA_LINKS + 8 * i, WORLD_BASE + GA_LINKS + 8 * ((i + 1) % count), 4),
                   (GA_LINKS + 8 * i + 4, 0 if rng.random() < 0.06 else WORLD_BASE + GA_THREADS + 0x10 * i, 4)]
    return fields


GA_VIRTUALS = {0x0C: 0, 0x10: 0, 0x14: 0, DS_GAME_SLOTS + 0x00: 1}


def ga_set_active_record(machine, ecx, args):
    """CGameThread::SetActive's bool: only its low byte (the pushed dword's
    upper bytes are what IsActive / the caller left in EAX; SetActive reads
    only the byte)."""
    return (ecx, args[0] & 0xFF)


GA_CALLEES = {0x005b64b0: (1, "thiscall", "probe", None, ga_set_active_record),
              0x005b8d40: (0, "thiscall", "probe"), 0x0060fbf0: (0, "thiscall", "probe")}


def ga_spec(name, address, ecx_offset, args, **kwargs):
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + ecx_offset), anything] + args, presets=ga_world,
                virtuals=GA_VIRTUALS, callees=GA_CALLEES, **kwargs)


SPECS += [
    ga_spec("DirectX_CGameApp_OnStart", 0x005b5510, 0x40, []),
    # EAX: CoUninitialize's (a void probe value); OnExit's caller, Execute,
    # ignores it.
    ga_spec("DirectX_CGameApp_OnExit", 0x005b5530, 0x40, [], eax_mask=0),
    # Dead (Initialize, SetActive): 0x5b5577 / 0x5b5648 is the iterator's
    # list for a null bag (the object would be at -0x20); 0x5b55ca /
    # 0x5b569e the error hook for an iterator without list or current link,
    # which can't follow a successful advance. EAX of Initialize: the last
    # advance's 0.
    ga_spec("DirectX_CGameApp_Initialize", 0x005b5550, 0, [], exempt_blocks=(0x005b5577, 0x005b55ca)),
    ga_spec("DirectX_CGameApp_Shutdown", 0x005b5610, 0, []),
    # EAX: CApplication::SetActive's AL (its upper bytes are the caller's,
    # as at DirectX_CApplication_SetActive).
    ga_spec("DirectX_CGameApp_SetActive", 0x005b5620, 0, [lambda rng, pool: rng.choice([0, 1, rng.getrandbits(32)])],
            eax_mask=0xFF, exempt_blocks=(0x005b5648, 0x005b569e)),
    ga_spec("DirectX_CGameApp_AddThread", 0x005b56e0, 0, [one_of(WORLD_BASE + GA_THREADS + 0x40)], new_fails=0.2),
    ga_spec("DirectX_CGameAppDraw_OnStart", 0x005b5a30, 0x48, []),
    # EAX: not used by the caller (CGameApp::OnExit goes on with
    # CoUninitialize).
    ga_spec("DirectX_CGameAppDraw_Shutdown", 0x005b5cb0, 0, [], eax_mask=0),
]


# -- framework-r11: thread and application start-up (win32_app_start.cpp).
# A CMessagedThread member's `this` is world + 0xc; the object's first dword
# points at its vbtable AS_VBTABLE (entries 1 and 2: the CThread and
# CMessageQueue parts), +4 its started event (or null). _set_se_translator,
# the CThread::OnStart thunk, CEvent::Set, CMessageQueue::Run and
# ChecksumModuleCode are probed; PeekMessageA is an API probe. OnException
# rethrows by value (thrown_object: the 4-byte value). OnThreadMessage's
# object is at world 0 (`this` = world + 0x4c), slot 1 a probe.
AS_VBTABLE = SCRATCH + 105 * SCRATCH_SLOT_BYTES


def as_world(rng, pool, args):
    return [(0, rng.choice([WORLD_BASE + AS_VBTABLE, FAKE_VTABLE]), 4),
            (4, 0 if rng.random() < 0.3 else WORLD_BASE + 0x100, 4),
            (AS_VBTABLE, 0, 4), (AS_VBTABLE + 4, rng.randrange(0x40) - 8, 4),
            (AS_VBTABLE + 8, rng.randrange(0x40) - 8, 4),
            (0x114, rng.getrandbits(32), 4), (0x214, rng.getrandbits(32), 4)]


def as_equal_world(rng, pool, args):
    fields = as_world(rng, pool, args)
    if rng.random() < 0.5:
        fields.append((0x214, struct_dword_of(fields, 0x114), 4))
    return fields


def struct_dword_of(fields, offset):
    return next(v for o, v, n in reversed(fields) if o == offset)


AS_CALLEES = {0x00622a47: (1, "cdecl", "probe"), 0x0060e5d0: (0, "thiscall", "probe"),
              0x0042cf80: (0, "thiscall", "probe"), 0x0060d6b0: (0, "thiscall", "probe"),
              0x0061b6e0: (0, "thiscall", "probe")}


def as_spec(name, address, args, ecx, **kwargs):
    kwargs.setdefault("presets", as_world)
    return Spec(name, address, "fastcall", [one_of(ecx), anything] + args, callees=AS_CALLEES,
                virtuals={0x04: 2}, **kwargs)


SPECS += [
    as_spec("Win32_CThread_OnStart", 0x00610370, [], WORLD_BASE + 0x20),
    as_spec("Win32_CMessagedThread_OnStart", 0x0060f430, [], WORLD_BASE + 0xc),
    as_spec("Win32_CMessagedThread_Main", 0x0060f470, [], WORLD_BASE + 0xc),
    as_spec("Win32_CWindowedApp_OnStart", 0x0060f880, [], WORLD_BASE + 0x50),
    as_spec("Win32_CWindowedApp_OnException", 0x0060f8b0,
            [lambda rng, pool: rng.choice([0, 1, 2, 3, 4, rng.getrandbits(32)]), anything], WORLD_BASE,
            thrown_object=((0, 4),)),
    # EAX: the caller's for other messages (CMessageQueue::ProcessMessage
    # ignores it); the in-process test compares OnException's for 0x600.
    as_spec("Win32_CWindowedApp_OnThreadMessage", 0x0060f940,
            [lambda rng, pool: rng.choice([0x600, 0x600, 0x5FF, 0x601, 0, rng.getrandbits(32)]), anything,
             anything], WORLD_BASE + 0x4c, eax_mask=0,
            presets=lambda rng, pool, args: as_world(rng, pool, args) + [(0, FAKE_VTABLE, 4)]),
    as_spec("Win32_CThread_Equal", 0x0060ec00, [one_of(WORLD_BASE + 0x200)], WORLD_BASE + 0x100,
            presets=as_equal_world),
    # EDX (the checksum's high half) is not compared by the emulator; the
    # in-process test Win32AppStart_MatchOriginal compares EDX:EAX.
    as_spec("Win32_CApplication_ChecksumCode", 0x0060eff0, [], WORLD_BASE),
]

SPECS += [
    # The thread procedure (stdcall CThread*): its slot 7 (Execute) is a
    # probe (the object at world 0 with the fake vtable).
    Spec("Win32_CThread_ThreadProcedure", 0x0060ec20, "stdcall", [one_of(WORLD_BASE)],
         presets=lambda rng, pool, args: [(0, FAKE_VTABLE, 4)], virtuals={0x1C: 0}),
]


# -- framework-r11: the application classes' destructors
# (win32_app_destructors.cpp). The object is at world AD_OBJECT, its
# vbptrs (ad_vbases) lead to tables that put its virtual bases somewhere
# behind its own part, its thread list (+0x24) has 0..4 links in
# AD_LINKS whose threads' CWin32Handle part (+4) has the fake vtable, the
# started event (the CMessagedThread part's +4) likewise. The base classes'
# destructors run (ours are the compiler's calls), up to ~CApplication's
# store to g_app; the deleting destructors' callees are probes. get
# (0x60b500) and the list's real slot 1 (base_destroy_link) run.
AD_OBJECT = SCRATCH + 100 * SCRATCH_SLOT_BYTES
AD_VBTABLE = SCRATCH + 101 * SCRATCH_SLOT_BYTES
AD_LINKS = SCRATCH + 102 * SCRATCH_SLOT_BYTES
AD_THREADS = SCRATCH + 103 * SCRATCH_SLOT_BYTES
AD_EVENT = SCRATCH + 104 * SCRATCH_SLOT_BYTES
AD_DEALLOC_SLOT = 0x3B4  # the thread list's deallocator probe (VIRTUAL_CODE + slot)
# (~CObject 0x610330 and its thunk run: ~CObject keeps EAX, which the bag
# destructor returns.)
AD_DESTRUCTORS = (0x0060dff0, 0x005b53d0, 0x0060f7c0, 0x0060f340, 0x005b59d0, 0x0060ed50)


def ad_clear_effect(machine, ecx, args, h):
    """clearAndDestroy (probed): sometimes leaves a last link, so that the
    bag's WCValListBase part reaches its error hook."""
    if h % 3 == 0:
        machine.guest_write(ecx + 8, struct.pack("<I", WORLD_BASE + AD_LINKS))


def ad_vbases(rng, obj, vbptrs):
    """The object's vbptrs with tables that all lead to the same virtual
    bases, somewhere behind the largest own part (0x44 bytes and a vtordisp)."""
    thread = 0x4C + 4 * rng.randrange(8)
    queue = thread + 0x2C + 4 * rng.randrange(8)
    fields = []
    for k, at in enumerate(vbptrs):
        table = AD_VBTABLE + 0x10 * k
        fields += [(obj + at, WORLD_BASE + table, 4), (table, -at & 0xFFFFFFFF, 4),
                   (table + 4, thread - at, 4), (table + 8, queue - at, 4)]
    return fields


# A CMessagedThread's vbptr; the other classes' (their CApplication's and
# their CMessagedThread part's).
AD_MESSAGED = (0,)
AD_APPLICATION = (4, 0xC)


def ad_members(rng, obj, vbptrs):
    """The thread list, its links and threads, and the started event."""
    count = rng.randrange(5)
    fields = [(obj + 0x24 + 0x08, WORLD_BASE + AD_LINKS + 8 * (count - 1) if count else 0, 4),
              (obj + 0x24 + 0x0C, count, 4), (obj + 0x24 + 0x10, 0, 4),
              (obj + 0x24 + 0x14, 0, 4), (AD_EVENT + 4, FAKE_VTABLE, 4),
              (obj + vbptrs[-1] + 4, 0 if rng.random() < 0.3 else WORLD_BASE + AD_EVENT, 4)]
    for i in range(count):
        fields += [(AD_LINKS + 8 * i, WORLD_BASE + AD_LINKS + 8 * ((i + 1) % count), 4),
                   (AD_LINKS + 8 * i + 4, 0 if rng.random() < 0.1 else WORLD_BASE + AD_THREADS + 0x10 * i, 4),
                   (AD_THREADS + 0x10 * i + 4, FAKE_VTABLE, 4)]
    return fields


def ad_spec(name, address, self_offset, args=(), vbptrs=AD_APPLICATION, **kwargs):
    callees = {a: (0, "thiscall", "probe") for a in AD_DESTRUCTORS} if args else {}
    callees[0x0060b560] = (0, "thiscall", "probe", ad_clear_effect)
    callees[0x0060b5a0] = LIST_BASE_DESTROY
    callees[0x0059f200] = (0, "thiscall", "probe")
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + AD_OBJECT + self_offset), anything, *args],
                presets=lambda rng, pool, a: ad_vbases(rng, AD_OBJECT, vbptrs) + ad_members(rng, AD_OBJECT, vbptrs),
                callees=callees, virtuals={0x00: 1}, **kwargs)


def ad_flags(rng, pool):
    return rng.choice([0, 1, 2, 3, rng.getrandbits(32)])


# debug_log_bare: the list's slot 1 (0x5b7ff0) calls 0x428720 as the
# element's empty destructor; its "format" would be the caller's EDI.
SPECS += [
    ad_spec("DirectX_CGameApp_Destructor", 0x005b53d0, 0x44, eax_mask=0, debug_log_bare=True),
    ad_spec("Win32_CWin32WaitableBag_CGameThread_Destructor", 0x005b8460, 0x20, eax_mask=0, debug_log_bare=True),
    ad_spec("Win32_CWin32WaitableBag_Waitable_Destructor", 0x00463020, 0x20, eax_mask=0, debug_log_bare=True),
    ad_spec("DirectX_CGameAppDraw_Destructor", 0x005b59d0, 0x4c, eax_mask=0, debug_log_bare=True),
    ad_spec("Win32_CMessagedThread_Destructor", 0x0060f340, 0x10, vbptrs=AD_MESSAGED, eax_mask=0),
    ad_spec("Win32_CWindowedApp_Destructor", 0x0060f7c0, 0x24, eax_mask=0),
    ad_spec("DirectX_CGameApp_DeletingDestructor", 0x005b8760, 0x44, [ad_flags]),
    ad_spec("DirectX_CGameAppDraw_DeletingDestructor", 0x005b8830, 0x4c, [ad_flags]),
    ad_spec("DirectX_CApplication_DeletingDestructor", 0x005b9100, 0x28, [ad_flags]),
    ad_spec("Win32_CMessagedThread_DeletingDestructor", 0x00610210, 0x10, [ad_flags]),
    ad_spec("Win32_CWindowedApp_DeletingDestructor", 0x006102b0, 0x24, [ad_flags]),
    ad_spec("Win32_CApplication_DeletingDestructor", 0x006101a0, 0x14, [ad_flags]),
    # EAX without a link: the caller's (ignored: the list walks drop it).
    # The list's deallocator (+0x14): 0 (operator delete) or a probe slot
    # (__fastcall link, 8: no stack arguments). A random value there made
    # the original call into the lazy world's random bytes, whose stores
    # into the running block crashed Unicorn itself (merge of round 11).
    Spec("WCValListBase_CGameThread_DestroyLink", 0x005b7ff0, "thiscall",
         [lambda rng, pool: 0 if rng.random() < 0.2 else WORLD_BASE + AD_LINKS],
         presets=lambda rng, pool, args: [(0x14, rng.choice([0, FAKE_VTABLE + 0x1000 + AD_DEALLOC_SLOT]), 4)],
         virtuals={AD_DEALLOC_SLOT: 0}, eax_mask=0),
]


# -- ~CConsoleThread (console_thread_small.cpp), the application the game has.
def cst_destroy_world(rng, pool, args):
    """~CConsoleThread's object at world 0: the class's own vbtables, the
    application's members (ad_members) and its events and mutex (+0x64, +0x78,
    +0xc0) with or without an owned handle and a waitable bag."""
    fields = [(4, 0x00655428, 4), (0xC, 0x0065541C, 4)] + ad_members(rng, 0, AD_APPLICATION)
    for k, at in enumerate((0x64, 0x78, 0xC0)):
        bag = AD_EVENT + 0x100 + 0x20 * k
        fields += [(at + 0x0C, rng.choice([0, 1, 2]), 4), (bag, FAKE_VTABLE, 4),
                   (at + 0x10, WORLD_BASE + bag if rng.random() < 0.3 else 0, 4)]
    return fields


SPECS += [
    # The members' and base classes' destructors run (ours are the
    # compiler's calls); the object is a whole CConsoleThread (cst_destroy_world).
    Spec("CConsoleThread_DestroyMembers", 0x0040a860, "fastcall", [lambda rng, pool: WORLD_BASE + 0xdc, anything],
         eax_mask=0, presets=cst_destroy_world, virtuals={0x00: 1}, debug_log_bare=True,
         callees={0x0060b560: (0, "thiscall", "probe", ad_clear_effect), 0x0060b5a0: LIST_BASE_DESTROY,
                  0x0059f200: (0, "thiscall", "probe")}),
]


# -- framework-r11: the exception copy constructors and two folded getters
# (win32_exception_copies.cpp). The copy is built at world 0 from the
# exception at STRING_OTHER (its message at +8, member_strings); the getter
# copies the string at +0x1c of world 0 into STRING_RESULT.
# Dead (all three): the inlined assign's cap of a length above 0xFFFFFFFF
# (start + 0x5f / 0x2c) and its self-assignment path (the target is a new
# object or the result, never the source's own string; the blocks from
# start + 0x66 / 0x33 to the split after it). 0x6107fd is the padding after
# CException's last jmp (a function nobody calls starts at 0x610800).
# null_string_count (a full count on the static empty string) reaches the
# copy of a string without a buffer.
SPECS += [
    Spec("Win32_CException_CopyConstruct", 0x00610690, "thiscall", [one_of(STRING_OTHER_PTR), mostly_derived],
         presets=member_strings((), (0x08,)), globals=null_string_count,
         exempt_blocks=tuple(0x00610690 + d for d in (0x5f, 0x66, 0x70, 0x75, 0x85, 0x87, 0x8b, 0xb3,
                                                                    0xbb)) + (0x006107fd,)),
    Spec("Win32_CRunTimeError_CopyConstruct", 0x00610510, "thiscall", [one_of(STRING_OTHER_PTR), mostly_derived],
         presets=member_strings((), (0x08,)), globals=null_string_count,
         exempt_blocks=tuple(0x00610510 + d for d in (0x5f, 0x66, 0x70, 0x75, 0x85, 0x87, 0x8b, 0xb3, 0xbb))),
    Spec("GetMemberString1c", 0x00613910, "thiscall", [one_of(STRING_RESULT_PTR)], presets=member_strings((0x1c,)),
         globals=null_string_count,
         exempt_blocks=tuple(0x00613910 + d for d in (0x2c, 0x33, 0x3d, 0x42, 0x52, 0x54, 0x58, 0x7f, 0x87))),
    Spec("GetMemberDword18", 0x00613900, "thiscall", []),
]


# -- framework-r11: CGameAppDraw::Initialize (directx_game_app.cpp). The
# application at world 0 (ga_world); its slot 6 (GetMainWindow) returns
# the window GA_WINDOW or null, slot 7 the draw thread GA_THREADS or null
# (null: ThrowOutOfMemory, ends the run as a throw). The window's slot 1
# (Create) records the title string's pointer, length and capacity (its
# allocator byte is uninitialized in the original); the thread's slot 11 is
# a probe. Show, the HWND getter, AddThread and CGameApp::Initialize are
# probed.
def gai_world(rng, pool, args):
    return ga_world(rng, pool, args) + [(GA_THREADS, FAKE_VTABLE + DS_GAME_SLOTS, 4)]


GAI_VIRTUALS = {**GA_VIRTUALS,
                0x18: (1, {}, {"returns": lambda h: 0 if h % 8 == 0 else WORLD_BASE + GA_WINDOW}),
                0x1C: (0, {}, {"returns": lambda h: 0 if h % 8 == 0 else WORLD_BASE + GA_THREADS}),
                DS_GAME_SLOTS + 0x04: (1, {0: ((4, 12),)}), DS_GAME_SLOTS + 0x2C: 1}
GAI_CALLEES = {0x00610960: (1, "thiscall", "throw"), 0x0060fe40: (0, "thiscall", "probe"),
               0x00618250: (0, "thiscall", "probe"), 0x005b56e0: (1, "thiscall", "probe"),
               0x005b5550: (0, "thiscall", "probe")}

SPECS += [
    # Dead: 0x5b5b7e frees the first title temporary, whose buffer the title
    # still shares (count 1, so it is only decremented); 0x5b5bc6 / 0x5b5bcb
    # split the title when Create kept a share of it (the probe doesn't; the
    # game's CGameMainWindow::Create only reads it); 0x5b5c29 is the _Eos
    # after erase(0, npos) (length 0); 0x5b5c52 / 0x5b5c56 decrement the
    # count of the buffer the split has made unshared.
    Spec("DirectX_CGameAppDraw_Initialize", 0x005b5a40, "thiscall", [], presets=gai_world, virtuals=GAI_VIRTUALS,
         callees=GAI_CALLEES, exempt_blocks=(0x005b5b7e, 0x005b5bc6, 0x005b5bcb, 0x005b5c29, 0x005b5c52, 0x005b5c56)),
]


# -- framework-r11: CGameApp::StopThreads (directx_game_app.cpp). ga_world
# plus: the threads' vtable is the fake one (slot 0: Wait(timeout, all)),
# their CWin32Handle part (+4) the game-slot block (slot 0: the deleting
# destructor), +0x18 a random "running" bit; the list's vtable is the fake
# one + 0x100 (slot 1: destroy the link); the re-entry flag 0x7e8c08 0 or
# 1. RequestQuit, GetTimeout and clearAndDestroy are probed; the iterator
# constructor, its advance and get run.
# Dead here: the catch block 0x5b582e..0x5b585d (a CTimeout* thrown by a
# wait): the emulator ends a run at a throw; DirectXGameAppStopThreads_
# MatchOriginal throws real CTimeouts from the waits and compares the
# catch. 0x5b5764 is the iterator's list for a null bag (an object at
# -0x20); 0x5b57bc / 0x5b5808 the error hook without a current link,
# which can't follow a successful advance.
def gst_world(rng, pool, args):
    fields = ga_world(rng, pool, args) + [(0x24, FAKE_VTABLE + 0x100, 4)]
    for i in range(5):
        fields += [(GA_THREADS + 0x10 * i, FAKE_VTABLE, 4), (GA_THREADS + 0x10 * i + 4, FAKE_VTABLE + DS_GAME_SLOTS, 4),
                   (GA_THREADS + 0x10 * i + 0x18, rng.choice([0, 0, 4, rng.getrandbits(8)]), 1)]
    return fields


SPECS += [
    Spec("DirectX_CGameApp_StopThreads", 0x005b5730, "thiscall", [], eax_mask=0, presets=gst_world,
         globals=lambda rng, pool, args: [(0x007E8C08, 1 if rng.random() < 0.1 else 0, 1)],
         virtuals={0x00: 2, 0x104: 1, DS_GAME_SLOTS + 0x00: 1},
         callees={0x005b6490: (0, "thiscall", "probe"), 0x005b8c10: (0, "thiscall", "probe"),
                  0x0060b560: (0, "thiscall", "probe")},
         exempt_blocks=(0x005b5764, 0x005b57bc, 0x005b5808, 0x005b582e, 0x005b5842, 0x005b5848, 0x005b584e)),
]


# -- framework-r11: the application classes' constructors
# (win32_app_constructors.cpp). The object at world 0; its vbptrs are
# those of a larger object (ad_vbases) until a constructor with mostDerived
# stores its own. The base classes' constructors run (ours are the
# compiler's calls); CWin32Handle::Set is probed;
# ThrowAssertmentFailed ends the run as a throw. g_app 0x7e9168 is null or
# not (the "only one application" assertion). GetCurrentThread /
# GetCurrentThreadId are API probes.
AC_CALLEES = {0x0060bf00: (2, "thiscall", "probe"), 0x006119b0: (1, "thiscall", "throw")}


def ac_globals(rng, pool, args):
    return [(0x007E9168, 0 if rng.random() < 0.7 else rng.getrandbits(32) | 1, 4)]


def ac_spec(name, address, args, vbptrs=AD_APPLICATION):
    return Spec(name, address, "thiscall", args, callees=AC_CALLEES, globals=ac_globals,
                presets=lambda rng, pool, a: ad_vbases(rng, 0, vbptrs))


SPECS += [
    ac_spec("Win32_CMessagedThread_Construct", 0x0060f290, [anything, anything, mostly_derived], vbptrs=AD_MESSAGED),
    ac_spec("Win32_CApplication_Construct", 0x0060ec50, [anything, mostly_derived]),
    ac_spec("Win32_CWindowedApp_Construct", 0x0060f6b0, [anything, anything, anything, mostly_derived]),
    ac_spec("DirectX_CApplication_Construct", 0x005b8c50, [anything, anything, anything, mostly_derived]),
    ac_spec("DirectX_CGameApp_Construct", 0x005b52a0, [anything, anything, anything, mostly_derived]),
    ac_spec("DirectX_CGameAppDraw_Construct", 0x005b58d0, [anything, anything, anything, mostly_derived]),
]


# -- GameConfig::ReadSerial / WriteSerial (game_config_registry.cpp,
# console-r12): the configuration is the world (+0 serial_unencoded, +4 the
# serial, +0x188 campaign_ids_changed). The CRegistryKey is each function's
# stack local, so its members are probed as stdcall (ECX not recorded; the
# counts are the thiscall argument counts); names built in the frame are
# recorded by contents. QueryString writes a string of random text into its
# result slot and returns it. The registry name globals point at the image's
# texts (sometimes null: the static empty string). rand is probed. The catch
# clauses of ReadSerial are exempt: only a C++ exception reaches them; the
# in-process GameConfigReadSerial_* tests throw in every block.
SER_TEXT_BUFFER = SCRATCH + 40 * SCRATCH_SLOT_BYTES


def ser_string(machine, address):
    ptr, length = struct.unpack("<II", bytes(machine.guest_read(address + 4, 8)))
    return bytes(machine.guest_read(ptr, length)) if ptr else b""


def ser_query_string(machine, ecx, args, h):
    length = (h >> 8) % 120 if h & 1 else (0, 1, 4, 7, 24, 96, 100, 97)[(h >> 4) % 8]
    text = bytes(1 + ((h >> (i % 40)) + i * 37) % 255 for i in range(length))
    count = (0, 0, 1, 0xfe, 0xff)[(h >> 50) % 5]
    machine.guest_write(WORLD_BASE + SER_TEXT_BUFFER, bytes([count]) + text + b"\0")
    machine.guest_write(args[0], struct.pack("<BxxxIII", 0, WORLD_BASE + SER_TEXT_BUFFER + 1, length,
                                             length + (h >> 56) % 8))
    return args[0]


SER_CALLEES = {
    0x00616430: (0, "stdcall", "probe"),                       # CRegistryKey::CRegistryKey
    0x00616490: (0, "stdcall", "probe"),                       # ~CRegistryKey
    0x006164a0: (7, "stdcall", "probe"),                       # Create
    0x00616900: (3, "stdcall", "probe"),                       # Open
    0x00616b20: (0, "stdcall", "probe"),                       # Close
    0x00618030: (1, "stdcall", lambda h: (1 if h & 3 else 0) | (h & 0xFF00)),  # ValueExists
    0x00617a40: (2, "stdcall", "probe", ser_query_string,
                 lambda m, ecx, args: (ser_string(m, args[1]),)),           # QueryString(result, name)
    0x00617c40: (1, "stdcall", "probe", None, lambda m, ecx, args: (ser_string(m, args[0]),)),  # QueryDword
    0x00617eb0: (6, "stdcall", "probe", None,
                 lambda m, ecx, args: (ser_string(m, args[0]),
                                       bytes(m.guest_read(args[2], args[3])) if args[2] else b"",
                                       args[3], args[5])),                  # SetString(name, string, expand)
    0x00618000: (2, "stdcall", "probe", None,
                 lambda m, ecx, args: (ser_string(m, args[0]), args[1])),  # SetDword
    0x0061f802: (0, "cdecl", lambda h: h & 0x7FFF),            # rand
}


def ser_config(rng, pool, args):
    fields, _ = string_fields(rng, 4, SCRATCH + 41 * SCRATCH_SLOT_BYTES)
    return fields + [(0, rng.choice([0, 1, 1, rng.getrandbits(8)]), 1), (0x188, rng.getrandbits(8), 1)]


def ser_globals(rng, pool, args):
    fields = []
    for string, text in ((0x7a7fb8, 0x7a7fc8), (0x7a7f88, 0x695a1c), (0x7a7d68, 0x697230), (0x7a7d58, 0x69725c)):
        fields += [(string + 4, 0 if rng.random() < 0.1 else text, 4), (string + 8, 4, 4), (string + 12, 4, 4)]
    return fields + empty_text(rng, pool, args)


SPECS += [
    Spec("GameConfig_ReadSerial", 0x0040fb40, "thiscall", [], presets=ser_config, globals=ser_globals,
         # The code from 0x40fdec on (a false start) belongs to ReadSerial.
         # Exempt: the two catch clauses (0x40fdc6..0x40fde6, C++ exceptions
         # only); the decoding loop's operator[] for a null buffer (0x40fe48,
         # 0x40fe68: the loop only runs with raw.len > 0, so it has a
         # buffer); raw's inlined erase(0, npos) setting a new length
         # (0x40ff2e: after erasing everything the new length is 0).
         cover_until=0x0040ff65,
         exempt_blocks=(0x40fdc6, 0x40fdcd, 0x40fdd3, 0x40fdd9, 0x40fde0, 0x40fde6, 0x40fe48, 0x40fe68, 0x40ff2e),
         callees=SER_CALLEES, eax_mask=0),
    Spec("GameConfig_WriteSerial", 0x0040ff70, "thiscall", [], presets=ser_config, globals=ser_globals,
         callees=SER_CALLEES, eax_mask=0),
]


# -- GameConfig::ReadCampaigns / WriteSettings (game_config_registry.cpp,
# console-r12): as ReadSerial / WriteSerial above, plus QueryValue (writes a
# type, mostly 3 = REG_BINARY, up to 54 random bytes and a size, mostly 54,
# to its stack slots; recorded with the name and the size passed in) and
# GameConfig::WriteCampaigns 0x410910 (probed). The id vector +0x16c has FAKE_VTABLE: its sorted
# find (slot 3) is recorded with the value and index by contents and writes
# an index, mostly within 0..length. resize 0x429a00, insertAt 0x428d10,
# HasMissionCD and SetCampaignId run. The original's value types (ebp-0x48 /
# ebp-0x4c) are uninitialized locals: a missing value leaves stack garbage
# there, which ours replaces by 0 (known_differences.md), so the spec zeroes
# those two stack slots before each case (the original's frame: entry ESP
# 0x2feffc, EBP 0x2feff8).
RC_TYPE_SLOTS = (0x2FEFB0, 0x2FEFAC)


def rc_query_value(machine, ecx, args, h):
    kind = 3 if h & 7 else (h >> 3) % 5
    written = 54 if (h >> 6) & 7 else (h >> 9) % 60
    room = struct.unpack("<I", bytes(machine.guest_read(args[3], 4)))[0]
    data = bytes(((h >> (i % 48)) + i * 89) & 0xFF for i in range(min(written, room)))
    machine.guest_write(args[1], struct.pack("<I", kind))
    if data:
        machine.guest_write(args[2], data)
    machine.guest_write(args[3], struct.pack("<I", written))
    return 0


def rc_find_effect(machine, ecx, args, h):
    length = struct.unpack("<I", bytes(machine.guest_read(ecx + 0x14, 4)))[0]
    roll = h % 16
    index = length + 1 + (h >> 8) % 3 if roll == 0 else 0xFFFFFFFF if roll == 1 else (h >> 8) % (length + 1)
    machine.guest_write(args[2], struct.pack("<I", index & 0xFFFFFFFF))


RC_CALLEES = dict(SER_CALLEES)
RC_CALLEES.update({
    0x00617810: (4, "stdcall", "probe", rc_query_value,
                 lambda m, ecx, args: (args[0], bytes(m.guest_read(args[3], 4)))),  # QueryValue
    0x00410910: (0, "stdcall", "probe"),                                         # GameConfig::WriteCampaigns
})
RC_VIRTUALS = {0x0C: (3, {0: 4, 2: 4})}
RC_VECTOR_BUFFER = SCRATCH + 42 * SCRATCH_SLOT_BYTES


def rc_config(rng, pool, args):
    fields, _ = string_fields(rng, 4, SCRATCH + 41 * SCRATCH_SLOT_BYTES)
    more, _ = string_fields(rng, 0x14, SCRATCH + 43 * SCRATCH_SLOT_BYTES)
    fields += more
    more, _ = string_fields(rng, 0x134, SCRATCH + 44 * SCRATCH_SLOT_BYTES)
    fields += more
    capacity = rng.randrange(12)
    length = min(capacity, rng.randrange(12)) if rng.random() < 0.9 else rng.randrange(16)
    fields += [(0, rng.choice([0, 1, 1, rng.getrandbits(8)]), 1), (0x188, rng.getrandbits(8), 1),
               (0x150, rng.choice([0, 0, 1, rng.getrandbits(8)]), 1),
               (0x16c, FAKE_VTABLE, 4), (0x174, WORLD_BASE + RC_VECTOR_BUFFER, 4), (0x178, capacity, 4),
               (0x17c, length, 4), (0x180, length, 4),
               (0x184, rng.choice([5, 5, 5, 1, 0, rng.randrange(40)]), 4)]
    return fields


RC_NAMES = ((0x7a7ce8, 0x6972a0), (0x7a7cd8, 0x6972ac), (0x7a7f78, 0x695a2c), (0x7a7cb8, 0x6972c8),
            (0x7a7f48, 0x695a48), (0x7a7e48, 0x697188), (0x7a7dc8, 0x6971e4), (0x7a7e58, 0x69717c),
            (0x7a7da8, 0x6971fc), (0x7a7d98, 0x697210), (0x7a7d88, 0x69721c), (0x7a7d78, 0x697224),
            (0x7a7d48, 0x697264), (0x7a7d38, 0x697270), (0x7a7ca8, 0x6972d4))


def rc_globals(rng, pool, args):
    fields = ser_globals(rng, pool, args)
    for string, text in RC_NAMES:
        fields += [(string + 4, 0 if rng.random() < 0.05 else text, 4), (string + 8, 4, 4), (string + 12, 4, 4)]
    return fields + [(slot, 0, 4) for slot in RC_TYPE_SLOTS]


SPECS += [
    # Exempt: the two catch clauses (0x4105c0..0x4105d3, 0x410678..0x410685;
    # C++ exceptions only); in the seed name's inlined erase(0, npos) and
    # free, the new length (0x410640: after erasing everything it is 0) and
    # the shared-buffer decrement (0x41065b, 0x41065f: both temporaries are
    # freed by then, so the name's buffer is its own); in the inlined
    # insertAt, the length clamp after growing (0x410845: the vector was
    # full, so its length equals the old capacity, below the new one).
    Spec("GameConfig_ReadCampaigns", 0x00410370, "thiscall", [], presets=rc_config, globals=rc_globals,
         callees=RC_CALLEES, virtuals=RC_VIRTUALS, virtual_effects={0x0C: rc_find_effect},
         exempt_blocks=(0x4105c0, 0x4105c7, 0x4105cd, 0x4105d3, 0x410678, 0x41067f, 0x410685, 0x410640, 0x41065b,
                        0x41065f, 0x410845), eax_mask=0),
    Spec("GameConfig_WriteSettings", 0x0040f4a0, "thiscall", [], presets=rc_config, globals=rc_globals,
         callees=RC_CALLEES, virtuals=RC_VIRTUALS, virtual_effects={0x0C: rc_find_effect}, eax_mask=0),
]


# -- GameConfig::WriteCampaigns (game_config_registry.cpp, wip/console-r13):
# the configuration and globals as ReadCampaigns'; SetValue (0x617c80)
# probed with its name pointer, type, the data bytes and the size; the
# sorted find (slot 3) recorded with the value and index by contents, its
# EAX (found or not) from the call's hash, and it writes an index.
def wc_find_effect(machine, ecx, args, h):
    rc_find_effect(machine, ecx, args, h)
    return (0, 1, 0x100, h | 1)[(h >> 4) % 4]


WC_CALLEES = {address: entry for address, entry in RC_CALLEES.items() if address != 0x00410910}
WC_CALLEES[0x00617c80] = (4, "stdcall", "probe", None,
                          lambda m, ecx, args: (args[0], args[1], bytes(m.guest_read(args[2], args[3])), args[3]))
WC_VIRTUALS = {0x0C: (3, {0: 4, 2: 4}, {"effect_eax": True})}

SPECS += [
    # Exempt: the catch clause of try block 1 (0x410ab7..0x410ac4; C++
    # exceptions only); in the seed name's inlined erase and free, the
    # shared-buffer decrement (0x410a9e, 0x410aa2: erase(0, npos) has made the
    # buffer the name's own, count 0), as in ReadCampaigns.
    Spec("GameConfig_WriteCampaigns", 0x00410910, "thiscall", [], presets=rc_config, globals=rc_globals,
         callees=WC_CALLEES, virtuals=WC_VIRTUALS, virtual_effects={0x0C: wc_find_effect},
         exempt_blocks=(0x410ab7, 0x410abe, 0x410ac4, 0x410a9e, 0x410aa2), eax_mask=0),
]


# -- Win32::CTimer::TimeProc (win32_timer_proc.cpp) and
# Win32::CCDAudio::CallbackWindowProc (win32_cdaudio_proc.cpp), console-r12:
# two manual function starts. TimeProc's timer (dwUser) is the world;
# CEvent::Set is probed. The window procedure's dictionary members are
# probed (ECX the dictionary 0x7e9180, the key pointer the global
# 0x7e91f8): find returns 0 about one call in three, base_insert one in
# eight (then both dereference null: an invalid case, faulting in both),
# else one of two fake nodes in the world whose entry
# (4 bytes before) points at one of two CCDAudio objects in the world; the
# WM_CREATE insert records its key and value by contents; DoPlay / DoStop /
# GetTrackCount are probed; lParam of WM_CREATE is a CREATESTRUCT in the
# world.
CDW_NODES = (0x100, 0x110)   # world offsets of the fake nodes' entries
CDW_AUDIO = (0x200, 0x240)   # world offsets of the fake CCDAudio objects
CDW_CREATE = 0x300
CDW_MESSAGES = (1, 2, 0x3b9, 0x600, 0x601, 0x602, 0, 3, 0x5ff, 0x603, 0x3b8, 0x3ba)


def cdw_node(h):
    return WORLD_BASE + CDW_NODES[(h >> 4) & 1] + 4


def cdw_word(machine, address):
    return struct.unpack("<I", bytes(machine.guest_read(address, 4)))[0]


CDW_CALLEES = {
    0x0060bab0: (1, "thiscall", lambda h: 0 if h % 3 == 0 else cdw_node(h), None,
                 lambda m, ecx, args: (args[0], cdw_word(m, args[0]))),        # base_find
    0x0060bbe0: (1, "thiscall", lambda h: 0 if h % 8 == 0 else cdw_node(h), None,
                 lambda m, ecx, args: (args[0], cdw_word(m, args[0]))),  # base_insert
    0x0060be20: (1, "thiscall", "probe", None, lambda m, ecx, args: (args[0], cdw_word(m, args[0]))),  # base_remove
    0x006160b0: (2, "thiscall", "probe", None,
                 lambda m, ecx, args: (cdw_word(m, args[0]), cdw_word(m, args[1]))),  # insert(key, value)
    0x00615ee0: (2, "thiscall", "probe"),                      # DoPlay
    0x00615f90: (0, "thiscall", "probe"),                      # DoStop
    0x00615fc0: (0, "thiscall", "probe"),                      # GetTrackCount
}


def cdw_world(rng, pool, args):
    fields = [(CDW_NODES[i], WORLD_BASE + CDW_AUDIO[rng.randrange(2)], 4) for i in range(2)]
    fields += [(CDW_AUDIO[i] + 0x10, 0 if rng.random() < 0.3 else rng.getrandbits(32), 4) for i in range(2)]
    return fields


def cdw_lparam(rng, pool):
    return WORLD_BASE + CDW_CREATE if rng.random() < 0.5 else rng.getrandbits(32)


SPECS += [
    Spec("Win32_CTimer_TimeProc", 0x0060d640, "stdcall",
         [anything, anything, lambda rng, pool: WORLD_BASE, anything, anything],
         callees={0x0042cf80: (0, "thiscall", "probe")}),
    # WM_CREATE with a random lParam faults in both (invalid case).
    Spec("Win32_CCDAudio_CallbackWindowProc", 0x00615bd0, "stdcall",
         [anything, lambda rng, pool: rng.choice(CDW_MESSAGES) if rng.random() < 0.9 else rng.getrandbits(32),
          anything, cdw_lparam],
         presets=cdw_world, callees=CDW_CALLEES),
]


# -- Win32::CWin32Waitable::WaitForDispatchingMessages / MsgWaitFor
# (win32_waitable_wait.cpp, console-r12): the waitable is the world, its bag
# (+0x10) mostly none (then built: operator new, the constructors and the
# list insert run) or an old one in the world. The bag's waits are probed;
# ThrowOutOfMemory ends the run; operator new fails sometimes (the bag or
# the node). Exempt: the call through the list's allocator (0x60c373 /
# 0x60c493): the allocator was cleared just before, so it is never set.
WW_CALLEES = {
    0x0060da30: (3, "thiscall", "probe"),   # CWin32WaitableBag::WaitForDispatchingMessages
    0x0060dcd0: (2, "thiscall", lambda h: 0 if h & 1 else h >> 8),  # CWin32WaitableBag::MsgWaitFor
    0x00610960: (1, "thiscall", "throw"),   # ThrowOutOfMemory (what in ECX, file in EDX; line)
}


def ww_world(rng, pool, args):
    return [(0x10, 0 if rng.random() < 0.7 else WORLD_BASE + 0x100, 4)]


SPECS += [
    Spec("Win32_CWin32Waitable_WaitForDispatchingMessages", 0x0060c2c0, "thiscall", [anything, anything, anything],
         presets=ww_world, callees=WW_CALLEES, new_fails=0.2, new_fails_size=(0x1c, 8),
         exempt_blocks=(0x60c373,)),
    Spec("Win32_CWin32Waitable_MsgWaitFor", 0x0060c3e0, "thiscall", [anything, anything],
         presets=ww_world, callees=WW_CALLEES, new_fails=0.2, new_fails_size=(0x1c, 8),
         exempt_blocks=(0x60c493,)),
]


# -- framework-r12: Win32::CStructuredException and the SE translator
# (win32_structured_exception.cpp). The exception object is at world 0
# (0x338 bytes: code +0x18, EXCEPTION_RECORD +0x1c, CONTEXT +0x6c); the
# constructor's EXCEPTION_POINTERS at SE_POINTERS point at a record and a
# context in SE_RECORD / SE_CONTEXT (lazily random, the code and
# ExceptionInformation[0] pinned). RecordExceptionInfo 0x61b990 (writes
# errorlog.txt) is a probe; so is Describe 0x614870 when the constructor
# calls it (it has its own spec; run inside the constructor it would leave
# its stack buffer's address in the heap's strstreambuf, and the two frames
# differ): its effect gives the result string a buffer in SE_DESCRIPTION
# (or none), whose count byte decides the erase's split.
SE_POINTERS = SCRATCH + 20 * SCRATCH_SLOT_BYTES
SE_RECORD = SCRATCH + 21 * SCRATCH_SLOT_BYTES
SE_CONTEXT = SCRATCH + 22 * SCRATCH_SLOT_BYTES
SE_DESCRIPTION = SCRATCH + 23 * SCRATCH_SLOT_BYTES
SE_CODES = (0xC0000005, 0xC0000005, 0xC0000094, 0xC00000FD, 0xC000008E, 0xC000008D, 0xC0000090, 0xC0000091,
            0xC0000092, 0xC0000093, 0xC000008F, 0x80000003, 0xE06D7363, 0)


def se_code(rng, pool) -> int:
    return rng.getrandbits(32) if rng.random() < 0.15 else rng.choice(SE_CODES)


def se_pointers_world(rng, pool, args):
    fields = [(SE_POINTERS, WORLD_BASE + SE_RECORD, 4), (SE_POINTERS + 4, WORLD_BASE + SE_CONTEXT, 4),
              (SE_RECORD, args[0], 4), (SE_DESCRIPTION, rng.choice([0, 1, 2, 0xfe, 0xff]), 1)]
    if rng.random() < 0.6:
        fields.append((SE_RECORD + 0x14, rng.choice([0, 1]), 4))
    for i in range(0x40):
        fields.append((SE_DESCRIPTION + 1 + i, rng.randint(1, 255), 1))
    fields.append((SE_DESCRIPTION + 0x41, 0, 1))
    return fields


def se_describe_effect(machine, ecx, args, h):
    """Describe: the result string gets SE_DESCRIPTION's text (or no buffer)."""
    ptr = 0 if h & 3 == 0 else WORLD_BASE + SE_DESCRIPTION + 1
    length = 0 if ptr == 0 else (h >> 8) % 0x41
    machine.guest_write(args[0], struct.pack("<BxxxIII", h >> 40 & 0xff, ptr, length, length + (h >> 16) % 8))


SE_CALLEES = {0x0061b990: (2, "cdecl", "probe"),
              0x00614870: (1, "thiscall", "probe", se_describe_effect, lambda machine, ecx, args: ("local",))}


def se_object_world(rng, pool, args):
    """A structured exception at world 0 for Describe: a code, often an
    access violation with ExceptionInformation[0] 0 or 1, sometimes a null
    address."""
    fields = [(0x18, se_code(rng, pool), 4)]
    if rng.random() < 0.6:
        fields.append((0x30, rng.choice([0, 1]), 4))
    if rng.random() < 0.15:
        fields.append((0x28, 0, 4))
    return fields


# Describe's strstreambuf (0x64 bytes, the first block of the fake heap,
# emu.HEAP_OFFSET) keeps pointers into the caller's 0x4000-byte stack
# buffer (_base, _ebuf, _pbase, _pptr, _epptr, _eback, _gptr, _egptr at
# +0x10..+0x2f), which lies at different addresses in the two frames
# (ignore_bytes; the text written through them, pptr - pbase characters,
# is compared in the result string).
SE_STREAMBUF_POINTERS = tuple(range(0x01fc0000 + 0x10, 0x01fc0000 + 0x30))

# The thrown object (in the translator's frame): everything but the three
# padding bytes after the message's allocator byte (+9..+0xb, never written).
SE_THROWN = ((0x0, 0x9), (0xc, 0x338 - 0xc))

SPECS += [
    Spec("Win32_CStructuredException_Construct", 0x00614610, "thiscall",
         [se_code, one_of(WORLD_BASE + SE_POINTERS), mostly_derived], presets=se_pointers_world,
         callees=SE_CALLEES,
         # Dead: the _Eos after the inlined erase(0, npos) of the message and
         # of the description (new length 0, for which _Grow returns false).
         exempt_blocks=(0x00614761, 0x0061483c)),
    Spec("Win32_TranslateStructuredException", 0x00610380, "cdecl", [se_code, one_of(WORLD_BASE + SE_POINTERS)],
         presets=se_pointers_world, callees=SE_CALLEES, thrown_object=SE_THROWN),
    # The result's allocator byte is an uninitialized stack byte of the
    # original (ignore_bytes; MSVC 6.0's allocator is an empty class).
    Spec("Win32_CStructuredException_Describe", 0x00614870, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=se_object_world, ignore_bytes=(STRING_RESULT,) + SE_STREAMBUF_POINTERS,
         # Dead: the null checks of the stream that operator<< returns (it
         # returns *this; 0x61492c, 0x6149ab, 0x614a00) and pcount()'s
         # pptr < pbase (0x614ae9: the put pointer never moves back).
         exempt_blocks=(0x0061492c, 0x006149ab, 0x00614a00, 0x00614ae9)),
    Spec("Win32_CStructuredException_CopyConstruct", 0x006103c0, "thiscall", [one_of(STRING_OTHER_PTR), mostly_derived],
         presets=member_strings((), (0x08,)), globals=null_string_count,
         # Dead: the inlined assign's cap of a length above 0xFFFFFFFF and
         # its self-assignment path (as in the other exception copies).
         exempt_blocks=(0x0061041f, 0x00610426)),
    Spec("OstrstreamCompleteDestructor", 0x00614c40, "thiscall", [],
         callees={0x0061db5c: (0, "thiscall", "probe"), 0x0061cb9e: (0, "thiscall", "probe")}),
    Spec("Win32_CObject_CopyConstruct", 0x00610800, "thiscall", [anything]),
    Spec("CTrace_CopyConstruct", 0x006103b0, "thiscall", [anything]),
]


# -- framework-r12: the unhandled-exception handlers (win32_unhandled.cpp).
# The thread is at world 0 (+0x24: its parent UH_PARENT or null); the
# exception at UH_EXC; the application g_app (0x7e9168) at UH_APP (vbtable
# at +4 -> UH_VBTABLE, whose second entry 0x10 puts the CThread part at
# +0x14). Parent, application thread and exception use the fake vtable:
# slot 0 the deleting destructor, slot 4 Describe(String* result) (its
# effect gives the stack result a string on UH_TEXT's buffer, or none, and
# returns it), slot 0xc IsMessagedThread. Probed: __RTDynamicCast,
# CMessagedThread::PostThreadMessage, DebugLog, the cerr calls (text by
# contents; operator<< and put return the stream), ostream_ApplyManipulator
# and exit (ends the run like a throw). MessageBoxA is an API probe.
UH_PARENT = SCRATCH + 24 * SCRATCH_SLOT_BYTES
UH_EXC = SCRATCH + 25 * SCRATCH_SLOT_BYTES
UH_APP = SCRATCH + 26 * SCRATCH_SLOT_BYTES
UH_VBTABLE = SCRATCH + 27 * SCRATCH_SLOT_BYTES
UH_TEXT = SCRATCH + 28 * SCRATCH_SLOT_BYTES


def uh_kind(rng, pool) -> int:
    return rng.getrandbits(32) if rng.random() < 0.1 else rng.choice([0, 1, 2, 3, 4])


def uh_world(rng, pool, args):
    fields = [(0x24, 0 if rng.random() < 0.3 else WORLD_BASE + UH_PARENT, 4),
              (UH_PARENT, FAKE_VTABLE, 4), (UH_EXC, FAKE_VTABLE, 4),
              (UH_APP + 4, WORLD_BASE + UH_VBTABLE, 4), (UH_VBTABLE + 4, 0x10, 4), (UH_APP + 0x14, FAKE_VTABLE, 4),
              (UH_TEXT, rng.choice([0, 1, 2, 0xfe, 0xff]), 1)]
    for i in range(0x30):
        fields.append((UH_TEXT + 1 + i, rng.randint(0x20, 0x7e), 1))
    fields.append((UH_TEXT + 0x31, 0, 1))
    return fields


def uh_globals(rng, pool, args):
    return [(0x007E9168, WORLD_BASE + UH_APP, 4)]


def uh_describe_effect(machine, ecx, args, h):
    """Describe: the result string gets UH_TEXT's text (or no buffer); EAX = result."""
    ptr = 0 if h & 7 == 0 else WORLD_BASE + UH_TEXT + 1
    length = 0 if ptr == 0 else (h >> 8) % 0x31
    machine.guest_write(args[0], struct.pack("<BxxxIII", h >> 40 & 0xff, ptr, length, length + (h >> 16) % 8))
    return args[0]


def uh_text_record(machine, ecx, args):
    return (machine.guest_read(args[0], 0x100).split(b"\0")[0],)


UH_CALLEES = {0x0061f9f0: (5, "cdecl", "probe"),  # __RTDynamicCast
              0x0060f480: (3, "thiscall", "probe"),  # CMessagedThread::PostThreadMessage
              0x00428720: (1, "cdecl", "probe"),  # DebugLog
              0x0061c6b2: (1, "thiscall", "this", None, uh_text_record),  # cerr << text
              0x0061c4f0: (1, "thiscall", "this"),  # put('\n')
              0x004063f0: (1, "thiscall", "this"),  # ostream_ApplyManipulator(flush)
              0x0061f097: (1, "cdecl", "throw")}  # exit
UH_VIRTUALS = {0x0: 1, 0x4: (1, {0: ()}, {"effect_eax": True}), 0xc: 0}

SPECS += [
    # Dead (both): the null checks of the constant texts (a jump to the
    # assignment of "" at 0x60e8ed / 0x60f17d and 0x60f22f).
    Spec("Win32_CThread_HandleUnhandledException", 0x0060e5e0, "thiscall",
         [uh_kind, one_of(WORLD_BASE + UH_EXC)], eax_mask=0, presets=uh_world, globals=uh_globals,
         callees=UH_CALLEES, virtuals=UH_VIRTUALS, virtual_effects={0x4: uh_describe_effect},
         # and 0x60e989, the _Eos after the message's erase(0, npos) (new
         # length 0, for which _Grow returns false).
         exempt_blocks=(0x0060e8ed, 0x0060e989)),
    Spec("Win32_CApplication_HandleUnhandledException", 0x0060f010, "thiscall",
         [uh_kind, one_of(WORLD_BASE + UH_EXC)], eax_mask=0, presets=uh_world, globals=uh_globals,
         callees=UH_CALLEES, virtuals=UH_VIRTUALS, virtual_effects={0x4: uh_describe_effect},
         exempt_blocks=(0x0060f17d, 0x0060f1a2, 0x0060f22f)),
]


# -- framework-r12: thread and application members (win32_thread_members.cpp).
# The CGameThread constructor runs CThread's, CEvent's (CreateEventA probe)
# and CCriticalSection's constructors for real; operator new fails in some
# cases (the event's or the section's block), so ThrowOutOfMemory (a
# "throw" callee) is reached. CMessagedThread::Start: the object at world 0
# has its vbtable at TM_VBTABLE (the CThread part at +0xc); CThread::Start
# is a probe; the event is constructed, created, waited for
# (WaitForSingleObject) and closed for real. DetachFromMedium: the
# application at world 0 (+8 hInstance); DetachModule is a probe (any
# result, negative ones about half the time), ThrowHResult a "throw" callee
# whose message string is recorded by contents (it lies in the caller's
# frame).
TM_VBTABLE = SCRATCH + 29 * SCRATCH_SLOT_BYTES


def tm_messaged_world(rng, pool, args):
    return [(0x0, WORLD_BASE + TM_VBTABLE, 4), (TM_VBTABLE + 4, 0x0c, 4)]


def tm_hresult_record(machine, ecx, args):
    allocator = machine.guest_read(args[2], 1)
    ptr, length, capacity = struct.unpack("<III", machine.guest_read(args[2] + 4, 12))
    text = machine.guest_read(ptr, length + 1) if ptr else None
    return (args[0], args[1], allocator, length, capacity, text)


SPECS += [
    Spec("DirectX_CGameThread_Construct", 0x005b5f60, "thiscall", [], new_fails=0.3,
         new_fails_size=(0x14, 0x18), callees={0x00610960: (1, "thiscall", "throw")}),
    # Dead (exempt): 0x60f3cd, the null result of operator new (Start then
    # calls Create on null: out of memory crashes the original anyway).
    Spec("Win32_CMessagedThread_Start", 0x0060f390, "thiscall", [anything], presets=tm_messaged_world,
         callees={0x0060e060: (1, "thiscall", "probe")}, exempt_blocks=(0x0060f3cd,)),
    # Dead (exempt): 0x60eebe frees the first temporary's buffer when its
    # count is 0 or full, but the message and the second temporary share the
    # fresh buffer (count 2, one left after the second temporary's free);
    # everything from 0x60ef0f runs after ThrowHResult, which never returns
    # (the message's destruction).
    Spec("Win32_CApplication_DetachFromMedium", 0x0060edb0, "thiscall", [anything], globals=empty_text,
         callees={0x0061b190: (2, "stdcall", "probe"),
                  0x00611050: (3, "thiscall", "throw", None, tm_hresult_record)},
         exempt_blocks=(0x0060eebe, 0x0060ef0f, 0x0060ef26, 0x0060ef2d, 0x0060ef32, 0x0060ef5a, 0x0060ef62,
                        0x0060ef64, 0x0060ef68, 0x0060ef8e, 0x0060ef9a, 0x0060ef9e, 0x0060efa3, 0x0060efad,
                        0x0060efb1, 0x0060efc9), eax_mask=0),
]


# -- round 13 (wip/game-r13): CSiedlerMainWindow::SetGameCursor and
# OnMessage (main_window_display.cpp, main_window.cpp). SetGameCursor: the
# window is the world as for OnDisplayChange; the cursor cache's find and
# insert are probes recorded with the key / pair by contents, answering
# null or one of two fake nodes whose value (4 bytes before) is 0 now and
# then; an insert answers null rarely (the last lookup then reads address 0:
# both fault). OnMessage: the window's vtable is FAKE_VTABLE with every
# handler slot declared; SetDisplayMode and CGameMainWindow::WindowProc are
# probes.
GC_NODES = (0x700, 0x710)   # world offsets of the fake nodes' values


def gc_node(h):
    return WORLD_BASE + GC_NODES[(h >> 4) & 1] + 4


def gc_pair(m, ecx, args):
    return (ecx, bytes(m.guest_read(args[0], 8)))


GC_CALLEES = {
    0x0060bab0: (1, "thiscall", lambda h: 0 if h % 2 == 0 else gc_node(h), None,
                 lambda m, ecx, args: (ecx, bytes(m.guest_read(args[0], 4)))),   # base_find
    0x0060bbe0: (1, "thiscall", lambda h: 0 if h % 16 == 0 else gc_node(h), None, gc_pair),  # base_insert
}

GC_IDS = (0xFFFFFFFF, 0xFFFFFFFF, 0x73, 0x10001, 5)


def gc_id(rng, pool):
    return rng.choice(GC_IDS) if rng.random() < 0.6 else rng.getrandbits(32)


MSG_IDS = (0x1c, 0x20, 0x7e, 0x85, 0x86, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0x100, 0x101, 0x102, 0x104,
           0x105, 0x200, 0x201, 0x202, 0x203, 0x204, 0x205, 0x206, 0x3b9, 0x802, 0x803, 0x804,
           0, 0x1b, 0x1d, 0x7f, 0x87, 0x9f, 0xa7, 0x103, 0x106, 0x1ff, 0x207, 0x3b8, 0x3ba, 0x801, 0x805)
MSG_VIRTUALS = {5 * 4: 3, 9 * 4: 4, 11 * 4: 5, 12 * 4: 3, 13 * 4: 5, 14 * 4: 5, 15 * 4: 4, 16 * 4: 5, 17 * 4: 4,
                18 * 4: 4, 19 * 4: 4, 20 * 4: 5, 21 * 4: 4, 22 * 4: 5, 23 * 4: 4, 24 * 4: 2, 25 * 4: 4, 26 * 4: 4,
                27 * 4: 3, 28 * 4: 2, 29 * 4: 2}

SPECS += [
    Spec("CSiedlerMainWindow_SetGameCursor", 0x0045c3a0, "thiscall", [anything, gc_id],
         globals=lambda rng, pool, args: [(0x007e9168, WORLD_BASE + 0x600, 4)] + empty_text(rng, pool, args),
         presets=lambda rng, pool, args: [
             (0x40, rng.choice([0, 0, 0, WORLD_BASE + 0x500]), 4),
             (0x28, rng.choice([0xFFFFFFFF, 0x73, rng.getrandbits(32)]), 4),
             (GC_NODES[0], rng.choice([0, rng.getrandbits(32), rng.getrandbits(32)]), 4),
             (GC_NODES[1], rng.choice([0, rng.getrandbits(32), rng.getrandbits(32)]), 4)],
         callees=GC_CALLEES,
         # Dead (exempt): the code after ThrowWin32Error (never returns),
         # destroying the locations.
         exempt_blocks=(0x45c4a7, 0x45c66f)),
    Spec("CSiedlerMainWindow_OnMessage", 0x0045c860, "thiscall",
         [anything, lambda rng, pool: rng.choice(MSG_IDS) if rng.random() < 0.9 else rng.getrandbits(32),
          anything, anything],
         presets=lambda rng, pool, args: [(0, FAKE_VTABLE, 4)], virtuals=MSG_VIRTUALS,
         callees={0x00405c80: (1, "thiscall", "probe"),     # CConsoleThread::SetDisplayMode
                  0x005b5ea0: (4, "thiscall", "probe")},    # DirectX::CGameMainWindow::WindowProc
         # Not code (exempt): the switch's jump tables after the last ret.
         exempt_blocks=(0x45cceb, 0x45ccf0)),
]


# ddraw-r13: the DirectPlay wrapper DirectX::CDirectPlay and the network
# player record DirectX::CPlayer (directx_play.cpp). The CDirectPlay (or
# the CPlayer) is the world at 0; fake COM objects at DDW_COM (+0 the
# IDirectPlay4A, +0x10 the IDirectPlayLobby3A, +0x20 a lobby connection's
# IDirectPlay2, +0x30 its IDirectPlay4A); CoCreateInstance through its
# import slot (ddw_globals); ThrowIfDPFailed (0x5bb890, stdcall (hr,
# where), ret 8) and DebugLog probed. A CPlayer's CDirectPlay is at
# DPW_PLAY, the other CPlayer of the comparisons at STRING_OTHER.
DPW_PLAY = 0x100
DPW_CALLEES = {0x005bb890: (2, "stdcall", "probe"),   # DirectX::ThrowIfDPFailed
               0x00428720: (2, "cdecl", "probe")}     # DebugLog("DPLAY: DestroyPlayer %x", id)


def dpw_write(index, value, skip_chance=0):
    """Effect: *args[index] = value, except in about skip_chance/4 of the
    calls (a creator that succeeds without writing its out parameter)."""
    def effect(machine, ecx, args, h):
        if args[index] and (h >> 40) & 3 >= skip_chance:
            machine.guest_write(args[index], struct.pack("<I", value & 0xFFFFFFFF))
    return effect


def dpw_world(rng, pool, args):
    """The fake COM objects; the CDirectPlay at 0 with or without its
    interfaces, a second one at DPW_PLAY with both."""
    fields = [(DDW_COM + 0x10 * k, FAKE_VTABLE, 4) for k in range(4)]
    play = rng.choice([0, WORLD_BASE + DDW_COM, WORLD_BASE + DDW_COM])
    lobby = rng.choice([0, WORLD_BASE + DDW_COM + 0x10, WORLD_BASE + DDW_COM + 0x10])
    fields += [(4, play, 4), (8, lobby, 4),
               (DPW_PLAY + 4, WORLD_BASE + DDW_COM, 4), (DPW_PLAY + 8, WORLD_BASE + DDW_COM + 0x10, 4)]
    return fields


def dpw_lobby_world(rng, pool, args):
    """As dpw_world with the lobby interface always there (the functions
    that call it without a test)."""
    return dpw_world(rng, pool, args) + [(8, WORLD_BASE + DDW_COM + 0x10, 4)]


def dpw_play_world(rng, pool, args):
    return dpw_world(rng, pool, args) + [(4, WORLD_BASE + DDW_COM, 4)]


def dpw_com(*entries):
    v = {0x08: (1, {}, {"com": True, "returns": ddw_hresult})}
    for offset, count, pointers in entries:
        v[offset] = (count, pointers, {"com": True, "returns": ddw_hresult})
    return v


DPW_COCREATE = (DDW_COCREATE_SLOT, 5, {0: 16, 3: 16, 4: ()})   # the CLSID, the IID, the stack local
DPW_COCREATE_EFFECT = {DDW_COCREATE_SLOT: dpw_write(4, WORLD_BASE + DDW_COM, 1)}


def dpw_spec(name, address, args, presets=dpw_world, virtuals=None, effects=None, **kwargs):
    return Spec(name, address, "thiscall", args, presets=presets, globals=ddw_globals,
                virtuals=virtuals or dpw_com(), virtual_effects=effects, callees=DPW_CALLEES, **kwargs)


SPECS += [
    dpw_spec("DirectX_CDirectPlay_Construct", 0x005c0700, []),
    dpw_spec("DirectX_CDirectPlay_Destroy", 0x005c0740, []),
    # Dead: 0x5c07ba, the catch (...) handler (ThrowIfDPFailed is probed and
    # never throws; the in-process test DirectPlayWrapper_* runs the real
    # one and compares the release on the way out).
    dpw_spec("DirectX_CDirectPlay_Connect", 0x005c0770, [], virtuals=dpw_com(DPW_COCREATE),
             effects=DPW_COCREATE_EFFECT, exempt_blocks=(0x005c07ba,)),
    # Both interfaces: neither DPLDisconnect nor the folded Release (0x5c2030)
    # tests its pointer.
    dpw_spec("DirectX_CDirectPlay_Disconnect", 0x005c07d0, [],
             presets=lambda rng, pool, args: dpw_lobby_world(rng, pool, args) + [(4, WORLD_BASE + DDW_COM, 4)]),
    dpw_spec("DirectX_CDirectPlay_DPConnect", 0x005c07f0, [], virtuals=dpw_com(DPW_COCREATE),
             effects=DPW_COCREATE_EFFECT),
    dpw_spec("DirectX_CDirectPlay_DPLConnect", 0x005c0830, [], virtuals=dpw_com(DPW_COCREATE),
             effects=DPW_COCREATE_EFFECT),
    dpw_spec("DirectX_CDirectPlay_DPLDisconnect", 0x005c0870, [], presets=dpw_lobby_world),
    # Connect(flags, &slot, 0) writes the IDirectPlay2 into the argument's
    # own slot (always: the code calls through it); QueryInterface(IID, &local).
    dpw_spec("DirectX_CDirectPlay_DPLConnectApplication", 0x005c0af0, [anything], presets=dpw_lobby_world,
             virtuals=dpw_com((0x0C, 4, {2: ()}), (0x00, 3, {1: 16, 2: ()})),
             effects={0x0C: dpw_write(2, WORLD_BASE + DDW_COM + 0x20),
                      0x00: dpw_write(2, WORLD_BASE + DDW_COM + 0x30, 1)}),
]
SPECS += [
    dpw_spec(name, address, [anything] * count, presets=dpw_lobby_world if lobby else dpw_play_world,
             virtuals=dpw_com((slot, count + 1, {})))
    for name, address, count, slot, lobby in (
        ("DirectX_CDirectPlay_DPEnumConnections", 0x005c0890, 4, 0x8C, False),
        ("DirectX_CDirectPlay_DPInitializeConnection", 0x005c08d0, 2, 0x98, False),
        ("DirectX_CDirectPlay_DPGetSessionDesc", 0x005c0900, 2, 0x58, False),
        ("DirectX_CDirectPlay_DPSetSessionDesc", 0x005c0930, 2, 0x7C, False),
        ("DirectX_CDirectPlay_DPDestroyPlayer", 0x005c0960, 1, 0x24, False),
        ("DirectX_CDirectPlay_DPSetPlayerData", 0x005c09a0, 4, 0x74, False),
        ("DirectX_CDirectPlay_DPGetPlayerData", 0x005c09e0, 4, 0x50, False),
        ("DirectX_CDirectPlay_DPGetCaps", 0x005c0a20, 2, 0x38, False),
        ("DirectX_CDirectPlay_DPLCreateCompoundAddress", 0x005c0a50, 4, 0x38, True),
        ("DirectX_CDirectPlay_DPLGetConnectionSettings", 0x005c0a90, 3, 0x20, True),
        ("DirectX_CDirectPlay_DPLSetConnectionSettings", 0x005c0ac0, 3, 0x30, True),
    )
]

DPW_NAME_BUFFERS = (BY_VALUE_BUFFER, SCRATCH + 8 * SCRATCH_SLOT_BYTES)


def dpw_name_arg(which, word):
    """Word `word` of the by-value name `which` of CPlayer's constructor:
    allocator byte, text pointer (or none), length, capacity."""
    def generate(rng, pool):
        if word == 0:
            return rng.getrandbits(8)
        if word == 1:
            return rng.choice([0, WORLD_BASE + DPW_NAME_BUFFERS[which] + 1,
                               WORLD_BASE + DPW_NAME_BUFFERS[which] + 1])
        return rng.randrange(0x60) if word == 2 else rng.randrange(0x80)
    return generate


def dpw_player(rng, pool, args):
    """A CPlayer at 0 with its two names, its id and its CDirectPlay at
    DPW_PLAY; the other CPlayer's names and id at STRING_OTHER; the buffers
    of the constructor's by-value names (args 1..8)."""
    fields = member_strings((0x0C, 0x1C), (0x0C, 0x1C))(rng, pool, args)
    fields += [(DDW_COM + 0x10 * k, FAKE_VTABLE, 4) for k in range(4)]
    fields += [(DPW_PLAY + 4, WORLD_BASE + DDW_COM, 4), (DPW_PLAY + 8, WORLD_BASE + DDW_COM + 0x10, 4),
               (DPW_PLAY + 0xC, rng.choice([4, 0, rng.getrandbits(32)]), 4),
               (4, WORLD_BASE + DPW_PLAY, 4)]
    own = rng.choice([0, 1, 2, rng.getrandbits(32)])
    fields += [(8, own, 4), (STRING_OTHER + 8, rng.choice([own, own, own ^ 1, rng.getrandbits(32)]), 4)]
    if len(args) == 9:
        for which, buffer in enumerate(DPW_NAME_BUFFERS):
            fields.append((buffer, rng.choice([0, 0, 1, 2, 0xfd, 0xfe, 0xff]), 1))
            text = args[3 + 4 * which] if rng.random() < 0.8 else rng.randrange(0x66)
            for i in range(text):
                fields.append((buffer + 1 + i, rng.randint(1, 255), 1))
            fields.append((buffer + 1 + text, 0, 1))
    return fields


DPW_FOLD_BUFFERS = SCRATCH + 12 * SCRATCH_SLOT_BYTES


def dpw_fold_copy(machine, ecx, args, h):
    """Lobby_sub_444580 modelled (ECX a string, args[0] the result): a new
    string with the text lower-cased (a buffer per call, count byte 0, so
    the caller frees it), or none for a string without text. EAX = the
    result."""
    ptr, length = struct.unpack("<II", machine.guest_read(ecx + 4, 8))
    result = struct.pack("<III", 0, 0, 0)
    if ptr and length <= 0x60:
        text = bytes(c + 32 if 65 <= c <= 90 else c for c in machine.guest_read(ptr, length))
        buffer = WORLD_BASE + DPW_FOLD_BUFFERS + 0x80 * (len(machine.probe_calls) & 31)
        machine.guest_write(buffer, b"\0" + text + b"\0")
        result = struct.pack("<III", buffer + 1, length, length)
    machine.guest_write(args[0], machine.guest_read(ecx, 1))  # the allocator byte
    machine.guest_write(args[0] + 4, result)
    return args[0]


def dpw_stack_out(machine, ecx, args):
    """The result is a local of the caller's frame (recorded as "stack")."""
    return ("stack",)


def dpw_player_spec(name, address, args, globals=ddw_globals, callees=DPW_CALLEES, **kwargs):
    return Spec(name, address, "thiscall", args, presets=dpw_player, globals=globals,
                virtuals=dpw_com((0x50, 5, {}), (0x74, 5, {})), callees=callees, **kwargs)


SPECS += [
    dpw_player_spec("DirectX_CPlayer_ConstructDefault", 0x005c0b50, []),
    # Dead: 0x5c0c79 and 0x5c0ce1, the _Eos after erase(0, npos) of each
    # by-value name (the new length is 0, for which _Grow returns false).
    dpw_player_spec("DirectX_CPlayer_Construct", 0x005c0bb0,
                    [anything] + [dpw_name_arg(which, word) for which in range(2) for word in range(4)],
                    globals=null_string_count, exempt_blocks=(0x005c0c79, 0x005c0ce1)),
    # Dead (each name): the _Eos after erase(0, npos) (0x5c0dd5, 0x5c0e8b)
    # and the decrement of a buffer the split has just made unshared
    # (0x5c0df9, 0x5c0ea8), as in the message destructors.
    dpw_player_spec("DirectX_CPlayer_Destroy", 0x005c0d20, [],
                    exempt_blocks=(0x005c0dd5, 0x005c0df9, 0x005c0e8b, 0x005c0ea8)),
    dpw_player_spec("DirectX_CPlayer_SetDirectPlay", 0x005c0ee0, [anything]),
    dpw_player_spec("DirectX_CPlayer_GetName", 0x005c0f20, []),
    dpw_player_spec("DirectX_CPlayer_GetPlayerData", 0x005c0f30, [anything] * 3),
    dpw_player_spec("DirectX_CPlayer_SetPlayerData", 0x005c0f50, [anything] * 3),
    dpw_player_spec("DirectX_CPlayer_GetDirectPlayVersion", 0x005c0f70, []),
    dpw_player_spec("DirectX_CPlayer_Equals", 0x005c0f80, [one_of(STRING_OTHER_PTR)]),
    # EAX: callers test AL; the upper bytes are the last call's leftovers.
    # The case-folding copy (0x444580, its CRT case mapping reaches
    # HeapReAlloc) is probed: dpw_fold_copy.
    dpw_player_spec("DirectX_CPlayer_Less", 0x005c0fa0, [one_of(STRING_OTHER_PTR)], eax_mask=0xFF,
                    globals=null_string_count,
                    callees={**DPW_CALLEES, 0x00444580: (1, "thiscall", "probe", dpw_fold_copy, dpw_stack_out)}),
]


# -- Win32::priv::CWininetLoader's constructor (win32_wininet_loader.cpp,
# wip/console-r13): the two flags (0x7e9218 tried, 0x7e9219 failed) mostly
# clear, sometimes set; LoadLibraryA and GetProcAddress are API probes
# (each fails now and then), so every "not found" path is reached.
def wl_globals(rng, pool, args):
    return [(0x007e9218, rng.choice([0, 0, 0, 0, 1, 0x80]), 1), (0x007e9219, rng.choice([0, 0, 0, 0, 1, 0x80]), 1)]


SPECS += [
    # Dead: 0x61831f, InternetCloseHandle's "not found" (the original tests
    # the constant address 0x6183f0, never null).
    Spec("Win32_CWininetLoader_Construct", 0x006182c0, "thiscall", [], globals=wl_globals, case_scale=4,
         exempt_blocks=(0x0061831f,)),
]


# -- GameConfig::SetSerial / SetLobbyLogin / GetLobbyLogin (game_config_lobby.cpp,
# wip/console-r13): `this` is the world; the strings +4, +0x9c, +0xac and two
# outside strings (CONFIG_OUT, CONFIG_OUT + 0x10), some sharing a buffer; each
# string argument is one of the five (so assigning a string to itself runs).
LOGIN_STRINGS = (0x04, 0x9c, 0xac, CONFIG_OUT, CONFIG_OUT + 0x10)


def login_strings(rng, pool, args):
    fields, ptrs = [], []
    for k, offset in enumerate(LOGIN_STRINGS):
        shared = rng.choice(ptrs) if ptrs and rng.random() < 0.5 else None
        f, ptr = string_fields(rng, offset, CONFIG_TEXT + 0x80 * k, shared_ptr=shared)
        fields += f
        if ptr:
            ptrs.append(ptr)
    return fields


def login_string(rng, pool):
    return WORLD_BASE + rng.choice(LOGIN_STRINGS)


def login_out(rng, pool):
    return WORLD_BASE + (rng.choice(LOGIN_STRINGS) if rng.random() < 0.2 else rng.choice(LOGIN_STRINGS[3:]))


# Dead in each inlined assign(x, 0, npos): the clamp of the length to npos
# (never above it) and the _Xran call (position 0 is never past the end);
# SetSerial's 0x411be1 is the else of a test of a constant address.
SPECS += [
    Spec("GameConfig_SetSerial", 0x00411bc0, "thiscall", [login_string], presets=login_strings,
         globals=null_string_count, callees={0x0040f4a0: (0, "thiscall", "probe")},
         exempt_blocks=(0x00411be1, 0x00411bf4, 0x00411c03), eax_mask=0),
    Spec("GameConfig_SetLobbyLogin", 0x00412380, "thiscall", [string_bool, login_string, login_string, anything],
         presets=login_strings, globals=null_string_count, eax_mask=0,
         exempt_blocks=(0x004123ae, 0x004123bd, 0x004124b1, 0x004124c0)),
    Spec("GameConfig_GetLobbyLogin", 0x004125c0, "thiscall",
         [login_out, login_out, one_of(WORLD_BASE + CONFIG_OUT + 0x40)], presets=login_strings,
         globals=null_string_count, eax_mask=0xFF,
         exempt_blocks=(0x004125e2, 0x004125f5, 0x004126e8, 0x004126fb)),
]


# -- Win32::CWin32WaitableBag<CWin32Waitable>'s waits and its list's find
# (win32_waitable_bag.cpp, wip/console-r13). The bag is the world (vtable,
# its WCPtrSList at +4: last link +0xc, count +0x10), 0..5 circular links at
# +0x200 (link i: next, element), the waitables at +0x300 (+8 the handle).
# MsgWaitForMultipleObjects / GetLastError / PostQuitMessage are API probes
# (the wait ends after twelve probe calls); ProcessMessage is probed (its out
# slot written, 1 about one call in three); the throwers end a case.
WB_LINKS = 0x200
WB_WAITABLES = 0x300
WB_NEW_SIZES = (0x18, 0, 4, 8, 12, 16, 20)  # the CTimeout and the handle arrays


def wb_bag(rng, pool, args):
    n = rng.randrange(6)
    fields = [(0, 0x0065733c, 4), (4, 0x0065732c, 4), (8, 0x7f, 4),
              (0x0c, WORLD_BASE + WB_LINKS + 8 * (n - 1) if n else 0, 4), (0x10, n, 4), (0x14, 0, 4), (0x18, 0, 4)]
    for i in range(n):
        fields += [(WB_LINKS + 8 * i, WORLD_BASE + WB_LINKS + 8 * ((i + 1) % n), 4),
                   (WB_LINKS + 8 * i + 4, WORLD_BASE + WB_WAITABLES + 0x10 * i, 4),
                   (WB_WAITABLES + 0x10 * i + 8, rng.getrandbits(32), 4)]
    return fields


def wb_index(rng, pool):
    return rng.choice([0, 1, 2, 3, 4, 5, 6, 0xFFFFFFFF, rng.getrandbits(32)])


def wb_throw_flag(rng, pool):
    """WaitFor's throwOnTimeout: tested as a byte (0x4631ef)."""
    return rng.choice([0, 1, rng.getrandbits(32) & 0xFFFFFF00, rng.getrandbits(32)])


WB_CALLEES = {
    0x0060d740: (1, "thiscall", lambda h: 1 if h % 3 == 0 else (h >> 8) % 3 * 2, tq_process_effect,
                 lambda m, ecx, args: ()),                  # CMessageQueue::ProcessMessage
    0x00610960: (1, "thiscall", "throw"),                   # ThrowOutOfMemory(text, file, line)
    0x00610de0: (3, "thiscall", "throw", None, thrower_record),  # ThrowWin32Error(line, error, &message)
    0x0061f027: (2, "stdcall", "throw"),                    # _CxxThrowException (the CTimeout)
}

SPECS += [
    # operator new fails now and then (the handle array, the CTimeout).
    # Exempt: the catch(...) clause (0x60dc8a / 0x60df04: C++ exceptions
    # only), the destruction of the error location string after
    # ThrowWin32Error (0x60dc69 / 0x60ded0: it never returns), the null bag
    # (0x60da68 / 0x60dd01: the callers pass their own) and the iterator's
    # error hook (0x60dac9 / 0x60dd65: while += returns nonzero it has a
    # list and a link).
    Spec("Win32_CWin32WaitableBag_WaitForDispatchingMessages", 0x0060da30, "thiscall",
         [anything, anything, anything], presets=wb_bag, callees=WB_CALLEES, new_fails=0.25,
         new_fails_size=WB_NEW_SIZES, exempt_blocks=(0x0060dc8a, 0x0060dc69, 0x0060da68, 0x0060dac9)),
    Spec("Win32_CWin32WaitableBag_MsgWaitFor", 0x0060dcd0, "thiscall", [anything, anything], presets=wb_bag,
         callees=WB_CALLEES, new_fails=0.25, new_fails_size=WB_NEW_SIZES,
         exempt_blocks=(0x0060df04, 0x0060ded0, 0x0060dd01, 0x0060dd65)),
    # WaitFor (s5; the hook is S3RE_HOOK_ALWAYS in tooling/fast.cpp):
    # WaitForMultipleObjects is an API probe like the Msg variant; the second
    # argument's low byte decides whether a timeout throws. Exempt: the
    # catch(...) clause 0x463336, the location string's destruction after
    # ThrowWin32Error 0x463302 (it never returns), the null bag 0x463131 and
    # the iterator's error hook 0x463195 (as above).
    Spec("Win32_CWin32WaitableBag_WaitFor", 0x00463100, "thiscall", [anything, wb_throw_flag], presets=wb_bag,
         callees=WB_CALLEES, new_fails=0.25, new_fails_size=WB_NEW_SIZES,
         exempt_blocks=(0x00463336, 0x00463302, 0x00463131, 0x00463195)),
    # fastcall: ECX = the list (world + 4), EDX anything.
    Spec("WCPtrSList_CWin32Waitable_Find", 0x00463db0, "fastcall", [one_of(WORLD_BASE + 4), anything, wb_index],
         presets=wb_bag),
]


# -- Win32::CInternetHandle / CInternetConnection / CFTPSession and the
# CWininetLoader call wrappers (win32_internet.cpp, session-r14). The six
# WinINet entry-point globals point at probed addresses in the nop padding
# after CFTPSession's constructor (or are null: "not loaded"), and so do
# the import slots of SetLastError and GetLastError (GetLastError returns
# ERROR_INTERNET_EXTENDED_ERROR, 12003, half of the time). The probes'
# results come from the case; InternetGetLastResponseInfoA's probe writes a
# code and an answer text; pointers into a frame are recorded as "stack".
# The loader's "tried" flag is mostly set (the constructor then loads
# nothing). ThrowWin32Error runs; its _CxxThrowException ends the run. The
# object is at world 0; FTPConnect's result at INET_RESULT.
INET_ENTRY_GLOBALS = (0x007e921c, 0x007e9208, 0x007e920c, 0x007e9214, 0x007e9204, 0x007e9210)
INET_PROBE = 0x00619132          # +0..+5 the entry points, +6 SetLastError, +7 GetLastError
INET_ARG_COUNTS = (1, 2, 5, 8, 3, 7)
INET_RESULT = SCRATCH + 21 * SCRATCH_SLOT_BYTES
INET_OTHER = INET_RESULT + 0x40  # operator='s other object


def inet_stack(value):
    return "stack" if 0x00200000 <= value < 0x00300000 else value


def inet_record(machine, ecx, args):
    return tuple(inet_stack(a) for a in args)


def inet_response(machine, ecx, args, h):
    """InternetGetLastResponseInfoA(&code, buffer, &length): fails about one
    call in four; otherwise a code, an answer text (sometimes empty) and its
    length."""
    if h & 3 == 0:
        return 0
    if args[0]:
        machine.guest_write(args[0], struct.pack("<I", (h >> 8) & 0xFFFFFFFF))
    text = b"" if (h >> 40) & 7 == 0 else b"550 answer %d" % ((h >> 44) & 0xFFFF)
    if args[1]:
        machine.guest_write(args[1], text + b"\0")
    if args[2]:
        machine.guest_write(args[2], struct.pack("<I", len(text)))
    return 1


def inet_result(fail_mask, value=None):
    """A probe result: 0 when (h & fail_mask) == 0, else value or random."""
    return lambda h: 0 if h & fail_mask == 0 else (value if value is not None else ((h >> 16) & 0xFFFFFFFF) | 1)


INET_CALLEES = {
    INET_PROBE + 0: (1, "stdcall", inet_result(3), None, inet_record),       # InternetCloseHandle
    INET_PROBE + 1: (2, "stdcall", lambda h: 0xFFFFFFFF if h & 3 == 0 else (h >> 16) & 0xFFFFFFFF, None,
                     inet_record),                                           # InternetSetStatusCallback
    INET_PROBE + 2: (5, "stdcall", inet_result(3), None, inet_record),       # InternetOpenA
    INET_PROBE + 3: (8, "stdcall", inet_result(1), None, inet_record),       # InternetConnectA
    INET_PROBE + 4: (3, "stdcall", "probe", inet_response, inet_record),     # InternetGetLastResponseInfoA
    INET_PROBE + 5: (7, "stdcall", inet_result(1, 1), None, inet_record),    # FtpGetFileA
    INET_PROBE + 6: (1, "stdcall", "probe"),                                 # SetLastError
    INET_PROBE + 7: (0, "stdcall", lambda h: 12003 if h & 1 else (h >> 8) & 0x1F),  # GetLastError
}


def inet_globals(rng, pool, args):
    entries = [(g, 0 if rng.random() < 0.15 else INET_PROBE + k, 4) for k, g in enumerate(INET_ENTRY_GLOBALS)]
    return entries + [(0x006551f0, INET_PROBE + 6, 4), (0x006550e8, INET_PROBE + 7, 4),
                      (0x007e9218, 1 if rng.random() < 0.9 else 0, 1),
                      (0x007e9219, rng.choice([0, 0, 1]), 1)] + empty_text(rng, pool, args)


def inet_object(rng, pool, args):
    handle = 0 if rng.random() < 0.25 else rng.getrandbits(32)
    owns = rng.choice([0, 1, 1, rng.getrandbits(8)])
    return [(0x04, handle, 4), (0x08, owns, 1), (INET_OTHER + 4, rng.getrandbits(32), 4),
            (INET_OTHER + 8, rng.choice([0, 1, 0x80]), 1)]


def inet_spec(name, address, args, convention="thiscall", exempt=(), eax_mask=0xFFFFFFFF):
    return Spec(name, address, convention, args, presets=inet_object, globals=inet_globals, callees=INET_CALLEES,
                exempt_blocks=exempt, eax_mask=eax_mask)


INET_OTHER_PTR = WORLD_BASE + INET_OTHER

# Dead (exempt): the free of the "" location's first temporary (its buffer
# is always shared by then, as in reg_spec), then the code after the
# ThrowWin32Error calls (never return), destroying the locations.
INET_DEAD = {
    0x00618580: (0x618687, 0x6186de, 0x6186f4, 0x6186fb, 0x618700, 0x61872c, 0x618734, 0x618736, 0x61873a,
                 0x618760, 0x61876c, 0x618774, 0x618778, 0x618782, 0x618786, 0x61878c, 0x618795),
    0x006187e0: (0x6188e8, 0x61893f, 0x618956, 0x61895d, 0x618962, 0x61898a, 0x618992, 0x618994, 0x618998,
                 0x6189be, 0x6189ca, 0x6189ce, 0x6189d3, 0x6189dd, 0x6189e1, 0x6189f9),
    0x00618a90: (0x618ba4, 0x618bfb, 0x618c11, 0x618c18, 0x618c1d, 0x618c47, 0x618c4f, 0x618c51, 0x618c55,
                 0x618c7b, 0x618c87, 0x618c8d, 0x618c99, 0x618ca3, 0x618ca7, 0x618cad, 0x618cb6),
    0x00618cf0: (0x618e7a, 0x6190b4),
    0x00619140: (0x6192ca, 0x61950b),
}
INET_RESULT_PTR = WORLD_BASE + INET_RESULT

SPECS += [
    inet_spec("Win32_CWininetLoader_InternetCloseHandle", 0x006183f0, [anything], "fastcall"),
    inet_spec("Win32_CWininetLoader_InternetSetStatusCallback", 0x00618410, [anything] * 2, "fastcall"),
    inet_spec("Win32_CWininetLoader_InternetOpenA", 0x00618430, [anything] * 5, "fastcall"),
    inet_spec("Win32_CWininetLoader_InternetConnectA", 0x00618460, [anything] * 8, "fastcall"),
    inet_spec("Win32_CWininetLoader_InternetGetLastResponseInfoA", 0x006184a0, [one_of(INET_RESULT_PTR)] * 3,
              "fastcall"),
    inet_spec("Win32_CWininetLoader_FtpGetFileA", 0x006184d0, [anything] * 7, "fastcall"),
    inet_spec("Win32_CInternetHandle_Construct", 0x00618510, [anything, anything]),
    inet_spec("Win32_CInternetHandle_ScalarDeletingDestructor", 0x00618540, [anything]),
    # EAX: Close's (below), no caller reads it.
    inet_spec("Win32_CInternetHandle_Destroy", 0x00618560, [], eax_mask=0),
    # EAX without an owned handle: the low byte 0 over the original's SEH
    # frame link; no caller reads it.
    inet_spec("Win32_CInternetHandle_Close", 0x00618580, [], eax_mask=0, exempt=INET_DEAD[0x00618580]),
    inet_spec("Win32_CInternetHandle_Attach", 0x006187e0, [anything, anything], exempt=INET_DEAD[0x006187e0]),
    inet_spec("Win32_CInternetConnection_Open", 0x00618a90, [anything] * 5, exempt=INET_DEAD[0x00618a90]),
    inet_spec("Win32_CInternetConnection_FTPConnect", 0x00618cf0, [one_of(INET_RESULT_PTR)] + [anything] * 5,
              exempt=INET_DEAD[0x00618cf0]),
    inet_spec("Win32_CFTPSession_GetFile", 0x00619140, [anything] * 5, exempt=INET_DEAD[0x00619140]),
    inet_spec("Win32_CInternetHandle_Assign", 0x006187c0, [one_of(WORLD_BASE, INET_OTHER_PTR, INET_OTHER_PTR)]),
    # Analyzed up to its padding: the status-callback thunk 0x618a30 that
    # follows is not a known function start.
    Spec("Win32_CInternetHandle_OnStatusCallback", 0x00618a20, "thiscall", [anything] * 3, presets=inet_object,
         cover_until=0x00618a2a),
    inet_spec("Win32_CInternetConnection_Construct", 0x00618a50, []),
    inet_spec("Win32_CInternetConnection_ScalarDeletingDestructor", 0x00618a70, [anything]),
    inet_spec("Win32_CFTPSession_Construct", 0x00619110, [anything]),
]


# -- DirectX::CLocalPlayer / CRemotePlayer (directx_play_players.cpp,
# session-r14): the player is the world at 0 (dpw_player: names, id, its
# CDirectPlay at DPW_PLAY whose IDirectPlay4A is the fake COM object at
# DDW_COM); a CLocalPlayer's waitable part (+0x2c: real vtables, a handle,
# owned or not, no bag) and its message event at DPP_EVENT (a CEvent with
# its real vtables and a handle, or none); a DPNAME at DPP_NAME whose texts
# are STRING_TEXT or null. ThrowIfDPFailed and DebugLog are probed
# (DPW_CALLEES); CreateEventA, CloseHandle, WaitForSingleObject and
# GetLastError are API probes. The player's own virtual calls (Create,
# GetMessageCount, Clear) go to FAKE_VTABLE slots when the object's vtable
# is the fake one (dpp_fake_self).
DPP_EVENT = SCRATCH + 25 * SCRATCH_SLOT_BYTES
DPP_NAME = DPP_EVENT + 0x40
DPP_OUT = DPP_EVENT + 0x80


def dpp_local(rng, pool, args):
    fields = dpw_player(rng, pool, args)
    fields += [(0x00, 0x0065CE70, 4), (0x2C, 0x0065CE60, 4), (0x30, 0x0065CE54, 4),
               (0x34, rng.choice([0, rng.getrandbits(32)]), 4), (0x38, rng.choice([0, 1, 1, 2]), 4), (0x3C, 0, 4),
               (0x40, 0 if rng.random() < 0.15 else WORLD_BASE + DPP_EVENT, 4),
               (DPP_EVENT, 0x0065D690, 4), (DPP_EVENT + 4, 0x0065D684, 4),
               (DPP_EVENT + 8, rng.choice([0, rng.getrandbits(32)]), 4), (DPP_EVENT + 0xC, rng.choice([0, 1]), 4),
               (DPP_EVENT + 0x10, 0, 4),
               (DPP_NAME + 8, rng.choice([0, STRING_TEXT_PTR, STRING_TEXT_PTR]), 4),
               (DPP_NAME + 0xC, rng.choice([0, STRING_TEXT_PTR, STRING_TEXT_PTR]), 4),
               (STRING_OTHER + 8, rng.choice([0, rng.getrandbits(32)]), 4)]
    return fields


def dpp_with_event(rng, pool, args):
    return dpp_local(rng, pool, args) + [(0x40, WORLD_BASE + DPP_EVENT, 4)]


def dpp_fake_self(rng, pool, args):
    return dpp_local(rng, pool, args) + [(0x00, FAKE_VTABLE, 4)]


def dpp_remote(rng, pool, args):
    return dpp_local(rng, pool, args) + [(0x00, 0x0065CE90, 4)]


def dpp_remote_fake(rng, pool, args):
    return dpp_local(rng, pool, args) + [(0x00, FAKE_VTABLE, 4)]


def dpp_spec(name, address, args, presets=dpp_local, virtuals=None, **kwargs):
    return Spec(name, address, "thiscall", args, presets=presets, globals=ddw_globals,
                virtuals=virtuals or dpw_com((0x24, 2, {})), callees=DPW_CALLEES, **kwargs)


DPP_NAME_PTR = WORLD_BASE + DPP_NAME
DPP_OUT_PTR = WORLD_BASE + DPP_OUT
DPP_ID_OUT = dpw_write(1, 0x1234, 1)  # CreatePlayer's id (sometimes not written)

SPECS += [
    dpp_spec("DirectX_CLocalPlayer_Construct", 0x005c1140, [], new_fails=0.2, new_fails_size=0x14),
    dpp_spec("DirectX_CLocalPlayer_ScalarDeletingDestructor", 0x005c1200, [anything]),
    dpp_spec("DirectX_CLocalPlayer_Destroy", 0x005c1220, [], eax_mask=0),
    dpp_spec("DirectX_CLocalPlayer_CreateWithDefaultFlags", 0x005c12b0, [anything] * 3, presets=dpp_fake_self,
             virtuals={0x18: 4}),
    dpp_spec("DirectX_CLocalPlayer_Create", 0x005c12d0, [one_of(DPP_NAME_PTR), anything, anything, anything],
             presets=dpp_with_event, virtuals=dpw_com((0x18, 7, {})), virtual_effects={0x18: DPP_ID_OUT}, eax_mask=0),
    dpp_spec("DirectX_CLocalPlayer_Clear", 0x005c1350, []),
    # Receive answers DPERR_NOMESSAGES in about one call in four.
    dpp_spec("DirectX_CLocalPlayer_Receive", 0x005c1380, [anything, anything, anything],
             virtuals={0x64: (6, {2: 4}, {"com": True,
                                          "returns": lambda h: 0x887700BE if h & 3 == 0 else ddw_hresult(h >> 2)})}),
    dpp_spec("DirectX_CLocalPlayer_Send", 0x005c13f0, [one_of(0, STRING_OTHER_PTR), anything, anything, anything],
             virtuals=dpw_com((0x68, 6, {}))),
    dpp_spec("DirectX_CLocalPlayer_HasMessages", 0x005c1440, [], presets=dpp_fake_self, virtuals={0x14: 0}),
    dpp_spec("DirectX_CLocalPlayer_GetMessageCount", 0x005c1450, [], virtuals=dpw_com((0x44, 3, {2: ()})),
             virtual_effects={0x44: dpw_write(2, 3, 1)}),
    # this = the waitable part at +0x2c (ECX), EDX unused.
    Spec("DirectX_CLocalPlayer_Wait", 0x005c1480, "fastcall", [one_of(WORLD_BASE + 0x2C), anything, anything, anything],
         presets=dpp_fake_self, globals=ddw_globals, virtuals={0x14: 0}, callees=DPW_CALLEES),
    dpp_spec("DirectX_CRemotePlayer_ScalarDeletingDestructor", 0x005c14b0, [anything], presets=dpp_remote),
    dpp_spec("DirectX_CRemotePlayer_Construct", 0x005c14d0, [anything, one_of(DPP_NAME_PTR)], presets=dpp_remote),
    dpp_spec("DirectX_CRemotePlayer_Set", 0x005c1530, [anything, one_of(DPP_NAME_PTR)], presets=dpp_remote),
    dpp_spec("DirectX_CRemotePlayer_DestroyPlayer", 0x005c1560, [], presets=dpp_remote_fake,
             virtuals={**dpw_com((0x24, 2, {})), 0x04: 0}),
]


# CSiedlerMainWindow's constructor and destructor (lobbydialogs-r15,
# main_window_members.cpp; the base classes' run, not probed; Create and GetWindowClass call imports and
# rely on the in-process tests).
SMW_CALLEES = {address: (count, "thiscall", "probe") for address, count in (
    (0x0060bb80, 2), (0x0060bd80, 0))}
SPECS += [
    Spec("CSiedlerMainWindow_Construct", 0x0045aca0, "thiscall", [anything, anything], callees=SMW_CALLEES),
    Spec("CSiedlerMainWindow_Destroy", 0x0045ad60, "thiscall", [], callees=SMW_CALLEES, eax_mask=0),
]


# -- r18-part1: CConsoleThread::ParseCommandLine (console_command_line.cpp).
# this = world 0, its command line (+0x14) a string of random options (and
# near misses) at +0x400, or null. GameConfig::SetDword2C, the MSVCIRT
# stream calls and the manipulator probed; exit ends the run ("throw": it
# does not return, the original leaves its argument on the stack). Dead:
# the null checks of the constant option texts (0x405f0b .. 0x40615f), the
# inlined _Split's copy of a shared buffer (the local owns its copy:
# 0x40635b, 0x40635f), the _Eos after erase(0, npos)'s _Grow(0) (0x4063bb). The globals it sets are compared by the
# emulator.
def cmdline_presets(rng, pool, args):
    words = [b"-debug", b"-netmon", b"-record", b"-play", b"-player", b"-demo", b"-detach", b"-nodetach", b"-nopatch",
             b"-help", b"-deb", b"-x", b"map.map"]
    line = b" ".join(rng.choice(words) for _ in range(rng.randrange(6))) + b"\0"
    pointer = 0 if rng.random() < 0.1 else WORLD_BASE + 0x400
    return [(0x14, pointer, 4)] + [(0x400 + i, c, 1) for i, c in enumerate(line)]


SPECS += [
    Spec("CConsoleThread_ParseCommandLine", 0x00405e50, "thiscall", [], presets=cmdline_presets,
         exempt_blocks=(0x405f0b, 0x405f57, 0x405fa0, 0x405fe5, 0x40602e, 0x40607e, 0x4060c8, 0x406116, 0x40615f,
                        0x40635b, 0x40635f, 0x4063bb),
         callees={0x004120c0: (1, "thiscall", "probe"), 0x0061c6b2: (1, "thiscall", "probe"),
                  0x0061c4f0: (1, "thiscall", "probe"), 0x004063f0: (1, "thiscall", "this"),
                  0x0061f097: (1, "cdecl", "throw")}, eax_mask=0),
]


# -- r20-part1: GameConfig::ParseCommandLine 0x410da0
# (console_config_command_line.cpp). this = the configuration at world 0
# (its start map +0x15c empty or a string with a buffer), the line a
# std::string at CCL_LINE with its text at CCL_TEXT: random switches, near
# misses, quoted / unquoted / open-quoted arguments, "-version" with and
# without a name. The MSVCIRT calls of the version file are probed: the
# ofstream constructor and open, and the stream operators, which return a
# world stream CCL_STREAM (vbtable at CCL_VBTABLE, its ios at +0x20, LockFlg
# random) so that the inlined "<< hex" runs; exit ends the run ("throw").
# Dead: the null checks of the constant switch texts; the compiler's null
# checks of the streams before the inlined "<< hex" and setf (0x41131a,
# 0x41136b, 0x4113b0: the operators return their stream, never null); the
# inlined erase of a non-empty file name at the end (0x411428, 0x411452: a
# name is only taken on the way to exit, which does not return).
CCL_LINE = 0x2000
CCL_TEXT = 0x2101
CCL_STREAM = 0x3000
CCL_VBTABLE = 0x3100
CCL_START_MAP_BUFFER = 0x2400
CCL_WORDS = [b"-messe", b"-mouse", b"-blit", b"-noalpha", b"-map ", b"-map  ", b"-map \"", b"-map", b"-mess",
             b"-version ", b"-version \"", b"-version", b"\"", b"abc", b"My Map.map", b"x\"y", b"  ", b"-debug"]


def ccl_presets(rng, pool, args):
    text = b""
    for _ in range(rng.randrange(7)):
        text += rng.choice(CCL_WORDS)
        if rng.random() < 0.66:
            text += b" "
    fields = [(CCL_TEXT - 1, 0, 1)] + [(CCL_TEXT + i, c, 1) for i, c in enumerate(text + b"\0")]
    if not text and rng.random() < 0.5:
        fields += [(CCL_LINE + 4, 0, 4), (CCL_LINE + 8, 0, 4), (CCL_LINE + 12, 0, 4)]
    else:
        fields += [(CCL_LINE + 4, WORLD_BASE + CCL_TEXT, 4), (CCL_LINE + 8, len(text), 4),
                   (CCL_LINE + 12, len(text) + rng.randrange(8), 4)]
    if rng.random() < 0.5:
        fields += string_fields(rng, 0x15c, CCL_START_MAP_BUFFER)[0]
    else:
        fields += [(0x160, 0, 4), (0x164, 0, 4), (0x168, 0, 4)]
    lock = rng.choice([-1, 0, 1])
    fields += [(CCL_STREAM, WORLD_BASE + CCL_VBTABLE, 4), (CCL_VBTABLE + 4, 0x20, 4),
               (CCL_STREAM + 0x20 + 0x34, lock & 0xFFFFFFFF, 4)]
    return fields


def ccl_stream(h):
    return WORLD_BASE + CCL_STREAM


SPECS += [
    Spec("GameConfig_ParseCommandLine", 0x00410da0, "thiscall", [one_of(WORLD_BASE + CCL_LINE)],
         presets=ccl_presets,
         exempt_blocks=(0x410dfa, 0x410e55, 0x410e99, 0x410edd, 0x410f25, 0x410f69, 0x410fb5, 0x411012, 0x4110d5,
                        0x411119, 0x411165, 0x4111c2, 0x41131a, 0x41136b, 0x4113b0, 0x411428, 0x411452),
         callees={0x0061ccc8: (1, "thiscall", "this"), 0x0061cdba: (3, "thiscall", "probe"),
                  0x0061c6b2: (1, "thiscall", ccl_stream), 0x0061cc17: (1, "thiscall", ccl_stream),
                  0x0061c4f0: (1, "thiscall", ccl_stream), 0x004063f0: (1, "thiscall", "this"),
                  0x0061f097: (1, "cdecl", "throw")}, eax_mask=0),
]


# -- r20-part1: CConsoleThread::OnStart 0x40b3f0 (console_on_start.cpp).
# ECX = the CThread base at world +0xd8 ("fastcall": ours is __fastcall),
# so the console thread is world 0: its vbtable (+4) at COS_VBTABLE, its
# command line (+0x14) a text at COS_LINE or null. Every callee is a probe
# except the string members, the CRT's _mbsrchr and the folded getter
# GetMemberDword2C (g_config +0x2c set per case): ChecksumCode returns
# EDX:EAX (an effect sets EDX); operator new fails in some cases
# (ThrowOutOfMemory ends the run, "throw"); GetModuleFileNameA goes
# through its import slot to a probe at an int3 byte (COS_MODULE_PROBE)
# that writes a path into the buffer (the API probe's failures would leave
# the original's buffer uninitialized; ours starts it empty, see the
# header); time / localtime / asctime are probes (asctime: a text at
# COS_DATE or null), their stack pointer arguments not recorded;
# GameConfig::ParseCommandLine recorded with its line's text.
COS_VBTABLE = 0x100
COS_LINE = 0x400
COS_DATE = 0x500
COS_TM = 0x600
COS_MODULE_PROBE = 0x006308ea  # an int3 after an EH handler stub, never executed
COS_PATHS = [rb"C:\Spiele\Siedler3\S3.EXE", rb"D:\S3.EXE", b"S3.EXE", b"", rb"\\srv\s3\ "[:-1],
             rb"C:\a\b\Siedler 3 Ultimate Collection\S3.EXE"]
COS_DATES = [b"Sat Dec 05 17:30:00 2026\n", b"Mon Jan 01 00:00:00 2001\n", b"short\n", b"",
             b"Thu Mar 30 23:59:59 2000\nand more"]


def cos_presets(rng, pool, args):
    fields = [(4, WORLD_BASE + COS_VBTABLE, 4), (COS_VBTABLE + 4, 0x40 + 4 * rng.randrange(64), 4)]
    if rng.random() < 0.15:
        fields.append((0x14, 0, 4))
    else:
        line = bytes(rng.randint(1, 255) for _ in range(rng.randrange(40)))
        fields += [(0x14, WORLD_BASE + COS_LINE, 4)] + [(COS_LINE + i, c, 1) for i, c in enumerate(line + b"\0")]
    date = rng.choice(COS_DATES)
    fields += [(COS_DATE + i, c, 1) for i, c in enumerate(date + b"\0")]
    return fields


def cos_globals(rng, pool, args):
    detach = rng.choice([0, 1, 2, 3, 0x101, 0x102, 0xFFFFFF02])
    return [(0x007a7af0 + 0x2c, detach, 4), (0x006550ac, COS_MODULE_PROBE, 4)]


def cos_checksum_edx(machine, ecx, args, h):
    from unicorn.x86_const import UC_X86_REG_EDX
    machine.uc.reg_write(UC_X86_REG_EDX, (h >> 32) & 0xFFFFFFFF)


def cos_module_path(machine, ecx, args, h):
    path = COS_PATHS[h % len(COS_PATHS)]
    machine.guest_write(args[1], path + b"\0")
    return len(path)


def cos_time(machine, ecx, args, h):
    if args[0]:
        machine.guest_write(args[0], struct.pack("<I", h & 0xFFFFFFFF))
    return h & 0xFFFFFFFF


def cos_line_record(machine, ecx, args):
    ptr, length = struct.unpack("<II", bytes(machine.guest_read(args[0] + 4, 8)))
    return (bytes(machine.guest_read(ptr, min(length, 64))) if ptr else None, length)


def cos_no_args(machine, ecx, args):
    return ()


SPECS += [
    Spec("CConsoleThread_OnStart", 0x0040b3f0, "fastcall", [one_of(WORLD_BASE + 0xd8), anything],
         presets=cos_presets, globals=cos_globals, new_fails=0.1,
         callees={0x0060eff0: (0, "thiscall", lambda h: h & 0xFFFFFFFF, cos_checksum_edx),
                  0x0060ca30: (3, "thiscall", "probe"), 0x0060c510: (0, "thiscall", "this"),
                  0x00610960: (1, "thiscall", "throw"), 0x0060c530: (4, "thiscall", "probe"),
                  0x0040d700: (0, "thiscall", "probe"),
                  COS_MODULE_PROBE: (3, "stdcall", "probe", cos_module_path, cos_no_args),
                  0x00405e50: (0, "thiscall", "probe"),
                  0x00410da0: (1, "thiscall", "probe", None, cos_line_record),
                  0x0061f6a7: (1, "cdecl", "probe", cos_time, cos_no_args),
                  0x0061f547: (1, "cdecl", lambda h: WORLD_BASE + COS_TM, None, cos_no_args),
                  0x0061f455: (1, "cdecl", lambda h: 0 if h % 8 == 0 else WORLD_BASE + COS_DATE),
                  0x0060e9d0: (1, "thiscall", "probe"), 0x00409270: (0, "thiscall", "probe"),
                  0x00406420: (0, "thiscall", "probe"), 0x00407c30: (0, "thiscall", "probe"),
                  0x0060edb0: (1, "thiscall", "probe"), 0x005b5a30: (0, "thiscall", "probe")}),
]


# -- b1-part1: DirectX\netsession.cpp's connection and session records
# (framework/directx_netsession.cpp). A CConnectionShortcut at world 0
# (strings at +0x1c / +0x2c, member_strings), a second one at STRING_OTHER
# (its strings sometimes sharing buffers); connection data pointers into
# scratch slots 12 / 13 (random bytes) or null, sizes small. The DPNAME of
# the enumeration constructor at scratch slot 14 with its two texts (or
# null) at STRING_TEXT and slot 15.
NS_DATA = SCRATCH + 12 * SCRATCH_SLOT_BYTES
NS_OTHER_DATA = SCRATCH + 13 * SCRATCH_SLOT_BYTES
NS_NAME = SCRATCH + 14 * SCRATCH_SLOT_BYTES
NS_LONG_TEXT = SCRATCH + 15 * SCRATCH_SLOT_BYTES
NS_SHORTCUT_STRINGS = member_strings((0x1c, 0x2c), (0x1c, 0x2c))


def ns_size(rng) -> int:
    return rng.choice([0, 1, 4, 16, 17, rng.randrange(0x40)])


def ns_shortcut_pair(rng, pool, args):
    fields = NS_SHORTCUT_STRINGS(rng, pool, args)
    same = rng.random() < 0.3
    size = ns_size(rng)
    fields += [(0x14, rng.choice([0, WORLD_BASE + NS_DATA, WORLD_BASE + NS_DATA]), 4), (0x18, size, 4)]
    other_size = size if same else ns_size(rng)
    fields += [(STRING_OTHER + 0x14, rng.choice([0, WORLD_BASE + NS_OTHER_DATA, WORLD_BASE + NS_OTHER_DATA]), 4),
               (STRING_OTHER + 0x18, other_size, 4)]
    data = [rng.getrandbits(8) for _ in range(0x40)]
    fields += [(NS_DATA + i, b, 1) for i, b in enumerate(data)]
    if same and rng.random() < 0.7:
        other = list(data)
        if rng.random() < 0.3 and size:
            other[rng.randrange(size)] ^= 1 << rng.randrange(8)
    else:
        other = [rng.getrandbits(8) for _ in range(0x40)]
    fields += [(NS_OTHER_DATA + i, b, 1) for i, b in enumerate(other)]
    return fields


def ns_dpname(rng, pool, args):
    fields = member_strings(())(rng, pool, args)  # the short text at STRING_TEXT
    long_text = bytes(rng.randint(1, 255) for _ in range(rng.choice([0, 1, 0x1f, rng.randrange(0x50)])))
    fields += [(NS_LONG_TEXT + i, c, 1) for i, c in enumerate(long_text + b"\0")]
    fields += [(NS_NAME, 0x10, 4), (NS_NAME + 4, rng.getrandbits(32), 4),
               (NS_NAME + 8, rng.choice([0, STRING_TEXT_PTR, STRING_TEXT_PTR]), 4),
               (NS_NAME + 12, rng.choice([0, WORLD_BASE + NS_LONG_TEXT, WORLD_BASE + NS_LONG_TEXT]), 4)]
    return fields


def ns_session_pair(rng, pool, args):
    """Two CRunningSessions (world 0 and STRING_OTHER): dwSize 0 or 0x50,
    the application and instance GUIDs equal or with one byte changed,
    the names (+0x50) from member_strings."""
    fields = member_strings((0x50,), (0x50,))(rng, pool, args)
    guids = [rng.getrandbits(8) for _ in range(32)]
    other = list(guids)
    if rng.random() < 0.5:
        other[rng.randrange(32)] ^= 1 << rng.randrange(8)
    fields += [(0, rng.choice([0, 0x50, 0x50, rng.getrandbits(32)]), 4),
               (STRING_OTHER, rng.choice([0, 0x50, 0x50]), 4)]
    fields += [(8 + i, b, 1) for i, b in enumerate(guids)]
    fields += [(STRING_OTHER + 8 + i, b, 1) for i, b in enumerate(other)]
    return fields


def ns_shortcut_or_self(rng, pool) -> int:
    return WORLD_BASE if rng.random() < 0.1 else STRING_OTHER_PTR


SPECS += [
    Spec("DirectX_CConnectionShortcut_ConstructEmpty", 0x005ba300, "thiscall", []),
    Spec("DirectX_CConnectionShortcut_ScalarDeletingDestructor", 0x005ba360, "thiscall", [anything],
         presets=ns_shortcut_pair),
    # Dead: the inlined ~string's _Eos after erase (0x5ba865, 0x5ba91b: the
    # new length is always 0, for which _Grow returns false) and its
    # shared-count decrement (0x5ba889, 0x5ba938: _Split has made the buffer
    # the string's own, count 0), as in String_Destroy.
    Spec("DirectX_CConnectionShortcut_Destroy", 0x005ba7b0, "thiscall", [], presets=ns_shortcut_pair,
         exempt_blocks=(0x005ba865, 0x005ba889, 0x005ba91b, 0x005ba938), eax_mask=0),
    Spec("DirectX_CTCPConnectionShortcut_ScalarDeletingDestructor", 0x005bac90, "thiscall", [anything],
         presets=ns_shortcut_pair),
    # AL compared: callers read AL only.
    Spec("DirectX_CConnectionShortcut_SameConnection", 0x005ba970, "thiscall", [ns_shortcut_or_self],
         eax_mask=0xFF, presets=ns_shortcut_pair),
    # Dead: the inlined string assignments' clamp of the length to npos
    # (0x5baa21, 0x5bab25: an unsigned length is never above 0xffffffff)
    # and their self-assignment paths (0x5baa27..0x5baa7b, 0x5bab2b..
    # 0x5bab7f: the member strings are the same only when other == this,
    # which returns at once).
    Spec("DirectX_CConnectionShortcut_Assign", 0x005ba9c0, "thiscall", [ns_shortcut_or_self],
         presets=ns_shortcut_pair, globals=null_string_count, new_fails=0.1,
         exempt_blocks=(0x005baa21, 0x005baa27, 0x005baa30, 0x005baa35, 0x005baa45, 0x005baa47, 0x005baa4b,
                        0x005baa73, 0x005baa7b, 0x005bab25, 0x005bab2b, 0x005bab34, 0x005bab39, 0x005bab49,
                        0x005bab4b, 0x005bab4f, 0x005bab77, 0x005bab7f)),
    # Dead: the clamp of the length to npos (0x5ba683) and the string's
    # self-assignment (0x5ba693: a copy constructor's source is never the
    # object itself).
    Spec("DirectX_CConnectionShortcut_CopyConstruct", 0x005ba5f0, "thiscall", [one_of(STRING_OTHER_PTR)],
         presets=ns_shortcut_pair, globals=null_string_count, new_fails=0.1,
         exempt_blocks=(0x005ba683, 0x005ba693)),
    Spec("DirectX_CConnectionShortcut_Construct", 0x005ba380, "thiscall",
         [one_of(WORLD_BASE + NS_OTHER_DATA), one_of(WORLD_BASE + NS_DATA), lambda rng, pool: ns_size(rng),
          one_of(WORLD_BASE + NS_NAME), anything],  # DPNAME* (never null: read at once)
         presets=ns_dpname, new_fails=0.1,
         # Dead: the free of the temporaries' buffer (0x5ba46d, 0x5ba54d): the
         # name assigned from them always shares it (count >= 1 there).
         exempt_blocks=(0x005ba46d, 0x005ba54d)),
    Spec("DirectX_CConnectionShortcut_GetShortName", 0x005bac70, "thiscall", []),
    Spec("DirectX_CConnectionShortcut_GetServiceProvider", 0x005bac80, "thiscall", []),
    Spec("DirectX_CRunningSession_Construct", 0x005bb060, "thiscall", [one_of(WORLD_BASE + NS_DATA)]),
    Spec("DirectX_CRunningSession_GetInstance", 0x005bb200, "thiscall", [], presets=ns_session_pair),
    # `out` is sometimes the session's own name (the original constructs
    # it empty first, then takes the self-assignment path). Dead: the clamp
    # of the length to npos (0x5bb23c); in the self-assignment, the _Xran,
    # erase and _Eos blocks (0x5bb24d, 0x5bb268, 0x5bb28f): the name has just
    # been emptied, so the position and the length are 0.
    Spec("DirectX_CRunningSession_GetName", 0x005bb210, "thiscall",
         [one_of(STRING_RESULT_PTR, STRING_RESULT_PTR, WORLD_BASE + 0x50)],
         presets=ns_session_pair, globals=null_string_count, new_fails=0.1,
         exempt_blocks=(0x005bb23c, 0x005bb24d, 0x005bb268, 0x005bb28f)),
    Spec("DirectX_CRunningSession_Equals", 0x005bb340, "thiscall", [one_of(STRING_OTHER_PTR, WORLD_BASE)],
         eax_mask=0xFF, presets=ns_session_pair),
    Spec("DirectX_CRunningSession_Less", 0x005bb3a0, "thiscall", [one_of(STRING_OTHER_PTR, WORLD_BASE)],
         eax_mask=0xFF, presets=ns_session_pair),
    Spec("DirectX_CGameNetSession_IsLobbyConnected", 0x005bb800, "thiscall", [], eax_mask=0xFF),
]


# -- b1-part1: DirectX::CGameNetSession and its players
# (framework/directx_netsession_game.cpp). The session at world 0: its
# vtable FAKE_VTABLE + NSG_SESSION_SLOTS (its own virtuals: slot 1
# ReportError, 2 CreateRemotePlayer, 3.. the DPSYS handlers), the
# IDirectPlay4A at NSG_PLAY (vtable FAKE_VTABLE: COM methods at their
# offsets), the player index (+0x10; vtable FAKE_VTABLE + NSG_INDEX_SLOTS,
# its find slot 3) with entries in scratch slot 16 whose players (scratch
# slot 17, 0x40 apart) have the vtable FAKE_VTABLE + NSG_PLAYER_SLOTS, the
# connection list (+0x2c) with elements in scratch slot 18 (vtable
# FAKE_VTABLE + NSG_SHORTCUT_SLOTS), the connection in use at +0x50.
# Callees that reach DirectPlay or are covered by their own specs are
# probed; the catch blocks (C++ exceptions only) are exempt.
NSG_PLAY = 0x800
NSG_INDEX = SCRATCH + 16 * SCRATCH_SLOT_BYTES
NSG_PLAYERS = SCRATCH + 17 * SCRATCH_SLOT_BYTES
NSG_LIST = SCRATCH + 18 * SCRATCH_SLOT_BYTES
NSG_SESSION_SLOTS = 0x200
NSG_INDEX_SLOTS = 0x100
NSG_PLAYER_SLOTS = 0x380
NSG_SHORTCUT_SLOTS = 0x300


def nsg_vector(rng, at, data, vtable, element_bytes, max_length=8):
    length = rng.choice([0, 0, 1, 2, rng.randrange(max_length + 1)])
    capacity = rng.choice([length, length, length + rng.randrange(4)])
    filled = rng.choice([length, length, -1 & 0xFFFFFFFF, rng.randrange(max_length + 1)])
    has_block = rng.random() < 0.9 or length == 0
    return [(at, vtable, 4), (at + 4, 0, 4), (at + 8, WORLD_BASE + data if has_block else 0, 4),
            (at + 0xc, capacity, 4), (at + 0x10, filled, 4), (at + 0x14, length if has_block else 0, 4),
            (at + 0x18, rng.choice([0, 5, 5, 1, 0xFFFFFFFF]), 4)]  # -1: capacity + grow wraps


def nsg_session_at(rng, base):
    fields = [(base, FAKE_VTABLE + NSG_SESSION_SLOTS, 4), (base + 4, WORLD_BASE + NSG_PLAY, 4),
              (NSG_PLAY, FAKE_VTABLE, 4),
              (base + 0x4c, rng.choice([0, 1, 0x80]), 1), (base + 0x4d, rng.choice([0, 1]), 1)]
    fields += nsg_vector(rng, base + 0x10, NSG_INDEX, FAKE_VTABLE + NSG_INDEX_SLOTS, 8)
    fields += nsg_vector(rng, base + 0x2c, NSG_LIST, FAKE_VTABLE, 0x40)
    for i in range(16):
        player = NSG_PLAYERS + 0x40 * i
        fields += [(NSG_INDEX + 8 * i, rng.choice([i + 1, rng.getrandbits(32)]), 4),
                   (NSG_INDEX + 8 * i + 4, rng.choice([WORLD_BASE + player] * 5 + [0]), 4),
                   (player, FAKE_VTABLE + NSG_PLAYER_SLOTS, 4), (player + 4, WORLD_BASE, 4),
                   (player + 8, rng.choice([0, i + 1, rng.getrandbits(32)]), 4),
                   (NSG_LIST + 0x40 * i, FAKE_VTABLE + NSG_SHORTCUT_SLOTS, 4)]
    return fields


def nsg_world(rng, pool, args):
    return nsg_session_at(rng, 0)


def nsg_player_world(rng, pool, args):
    """A player at world 0 (id +8 zero or not) of the session at
    NSG_SESSION (its +4)."""
    return [(0, FAKE_VTABLE + NSG_PLAYER_SLOTS, 4), (4, WORLD_BASE + 0x1000, 4),
            (8, rng.choice([0, 0, 1, rng.getrandbits(32)]), 4), (0x44, rng.choice([0, 1]), 1),
            (0x1000, FAKE_VTABLE + NSG_SESSION_SLOTS, 4)]


def nsg_hr(h):
    return 0 if h % 3 else (0x88770000 | (h >> 8) & 0xFFFF)


# IDirectPlay4A methods (stdcall; the counts include the interface):
# Close, EnumPlayers, EnumSessions, Open.
NSG_COM = {0x10: (1, {}, {"com": True, "returns": nsg_hr}),
           0x30: (5, {}, {"com": True, "returns": nsg_hr}),
           0x34: (6, {}, {"com": True, "returns": nsg_hr}),
           0x60: (3, {}, {"com": True, "returns": nsg_hr})}
NSG_THROW_IF = {0x005bb890: (2, "stdcall", "probe")}   # ThrowIfDPFailed(hr, where): ECX unused
NSG_THROWERS = {0x006119b0: (1, "thiscall", "throw"),  # ThrowAssertmentFailed(text, file, line)
                0x00610960: (1, "thiscall", "throw")}  # ThrowOutOfMemory(text, file, line)


def nsg_spec(name, address, args, **kw):
    kw.setdefault("presets", nsg_world)
    return Spec(name, address, "thiscall", args, **kw)


# The players' members: the blocks after the call are the catch
# (CDirectPlayException*) handler, reachable only by a C++ exception
# (exempt; in-process tests DirectXGameNetSession_* cover them).
SPECS += [
    Spec("DirectX_CGameNetSession_Construct", 0x005bb410, "thiscall", [anything], new_fails=0.1),
    nsg_spec("DirectX_CGameNetSession_ScalarDeletingDestructor", 0x005bb500, [anything],
             callees={0x005bb520: (0, "thiscall", "probe")}),
    nsg_spec("DirectX_CGameNetSession_Destroy", 0x005bb520, [],
             callees={0x005bb790: (0, "thiscall", "probe"), 0x005ba7b0: (0, "thiscall", "probe"),
                      # ~CDirectPlay (the base class) runs: its two callees
                      0x005c2030: (0, "thiscall", "probe"), 0x005c0870: (0, "thiscall", "probe")},
             virtuals={NSG_SHORTCUT_SLOTS: 1}, eax_mask=0),
    nsg_spec("DirectX_CGameNetSession_Close", 0x005bb790, [],
             callees={0x005bb950: (0, "thiscall", "probe"), 0x00463c10: (1, "thiscall", "probe")}),
    nsg_spec("DirectX_CGameNetSession_Connect", 0x005bb810, [one_of(WORLD_BASE + 0x400)],
             callees={0x005c2030: (0, "thiscall", "probe"), 0x005c07f0: (0, "thiscall", "probe"),
                      0x005c08d0: (2, "thiscall", "probe"), 0x005ba9c0: (1, "thiscall", "probe")}),
    nsg_spec("DirectX_CGameNetSession_Open", 0x005bb840, [one_of(WORLD_BASE + 0x400), anything],
             callees=NSG_THROW_IF, virtuals=NSG_COM),
    nsg_spec("DirectX_CGameNetSession_OpenFromLobby", 0x005bb910, [anything],
             callees={**NSG_THROW_IF, 0x005c0af0: (1, "thiscall", "probe")}, virtuals=NSG_COM),
    nsg_spec("DirectX_CGameNetSession_ReportError", 0x005bd060, [anything]),
    nsg_spec("DirectX_CGameNetSession_CreateRemotePlayer", 0x005bc8e0, [anything, anything], new_fails=0.2,
             callees={0x005c14d0: (2, "thiscall", "this")}),
    nsg_spec("DirectX_CGameNetSession_OnSessionLost", 0x005bcd80, [anything], callees=NSG_THROWERS),
    nsg_spec("DirectX_CGameNetSession_OnHost", 0x005bcda0, [anything], callees=NSG_THROWERS),
    Spec("DirectX_CGameNetSession_ResizeIndex", 0x005bdcb0, "fastcall",
         [one_of(WORLD_BASE + 0x10), anything, lambda rng, pool: rng.choice([0, 1, 2, 5, 10, 15, rng.randrange(20)])],
         presets=nsg_world, new_fails=0.15),
    Spec("DirectX_CPlayerIndex_Construct", 0x005bd220, "thiscall", [one_of(0, WORLD_BASE + 0x400)]),
    Spec("DirectX_CPlayerIndex_DeletePlayer", 0x005bd240, "thiscall", [],
         presets=lambda rng, pool, args: [(4, rng.choice([0, WORLD_BASE + 0x400, WORLD_BASE + 0x400]), 4),
                                          (0x400, FAKE_VTABLE + NSG_PLAYER_SLOTS, 4)],
         virtuals={NSG_PLAYER_SLOTS: 1}, eax_mask=0),  # void: callers clobber EAX
    Spec("DirectX_CPlayerIndex_Less", 0x005bd260, "thiscall", [one_of(WORLD_BASE + 0x400)],
         presets=lambda rng, pool, args: [(0, rng.choice([0, 1, 2, 0x80000000, 0xFFFFFFFF]), 4),
                                          (0x400, rng.choice([0, 1, 2, 0x80000000, 0xFFFFFFFF]), 4)]),
    # (the base class's constructor and destructor run, as in their own specs)
    dpp_spec("DirectX_CGameLocalPlayer_Construct", 0x005bd270, [], new_fails=0.2, new_fails_size=0x14),
    Spec("DirectX_CGameLocalPlayer_ScalarDeletingDestructor", 0x005bd2a0, "thiscall", [anything],
         callees={0x005bd2c0: (0, "thiscall", "probe")}),
    Spec("DirectX_CGameLocalPlayer_Destroy", 0x005bd2c0, "thiscall", [], presets=dpp_local, globals=ddw_globals,
         virtuals=dpw_com((0x24, 2, {})),
         callees={**DPW_CALLEES, 0x005bd330: (0, "thiscall", "probe")}, eax_mask=0),
    Spec("DirectX_CGameRemotePlayer_ScalarDeletingDestructor", 0x005bd940, "thiscall", [anything],
         callees={0x005bd980: (0, "thiscall", "probe")}),
    # (the base class's constructor and destructor run: a DPNAME, real strings)
    dpp_spec("DirectX_CGameRemotePlayer_Construct", 0x005bd960, [anything, one_of(DPP_NAME_PTR)], presets=dpp_remote),
    Spec("DirectX_CGameRemotePlayer_Destroy", 0x005bd980, "thiscall", [], presets=dpp_remote, globals=ddw_globals,
         virtuals=dpw_com((0x24, 2, {})),
         callees={**DPW_CALLEES, 0x005bd9f0: (0, "thiscall", "probe")}, eax_mask=0),
    Spec("DirectX_CGameRemotePlayer_Clear", 0x005bd9f0, "thiscall", [], presets=nsg_player_world,
         callees={0x005c0ef0: (0, "thiscall", "probe")},
         exempt_blocks=(0x005bda31, 0x005bda67, 0x005bda6f,)),
    Spec("DirectX_CGameRemotePlayer_GetPlayerData", 0x005bdb10, "thiscall", [anything, anything, anything],
         presets=nsg_player_world, callees={0x005c0f30: (3, "thiscall", "probe")},
         exempt_blocks=(0x005bdb5f, 0x005bdb99, 0x005bdba1,)),
    Spec("DirectX_CGameRemotePlayer_DestroyPlayer", 0x005bda80, "thiscall", [], presets=nsg_player_world,
         callees={0x005c1560: (0, "thiscall", "probe")},
         exempt_blocks=(0x005bdac1, 0x005bdaf7, 0x005bdaff,)),
    Spec("DirectX_CGameLocalPlayer_GetPlayerData", 0x005bd7f0, "thiscall", [anything, anything, anything],
         presets=nsg_player_world, callees={0x005c0f30: (3, "thiscall", "probe")},
         exempt_blocks=(0x005bd83f, 0x005bd879, 0x005bd881,)),
    Spec("DirectX_CGameLocalPlayer_Send", 0x005bd5b0, "thiscall", [anything, anything, anything, anything],
         presets=nsg_player_world, callees={0x005c13f0: (4, "thiscall", "probe")},
         exempt_blocks=(0x005bd603, 0x005bd60a, 0x005bd633, 0x005bd656, 0x005bd66d, 0x005bd675,)),
    Spec("DirectX_CGameLocalPlayer_GetMessageCount", 0x005bd890, "thiscall", [], presets=nsg_player_world,
         callees={0x005c1450: (0, "thiscall", "probe")},
         exempt_blocks=(0x005bd8d1, 0x005bd907, 0x005bd90f, 0x005bd920,)),
]


# The index's find (slot 3: key*, mode, int* at): writes a position (in
# range, just outside or far off) and returns found or not, both from the
# call's hash; the key and the position recorded by contents.
def nsg_find_effect(machine, ecx, args, h):
    length = struct.unpack("<I", bytes(machine.guest_read(ecx + 0x14, 4)))[0]
    at = (0, 1, 2, length - 1, length, length + 1, -1, 3, 0x7FFFFFFF, h >> 40)[(h >> 8) % 10]
    machine.guest_write(args[2], struct.pack("<I", at & 0xFFFFFFFF))
    return (0, 1, 1, 0x100)[(h >> 4) % 4]


NSG_FIND = {NSG_INDEX_SLOTS + 0x0c: (3, {0: 8, 2: 4}, {"effect_eax": True}),
            NSG_INDEX_SLOTS + 0x04: 1}  # slot 1 (an empty index grown to one entry)
NSG_FIND_EFFECTS = {NSG_INDEX_SLOTS + 0x0c: nsg_find_effect}

SPECS += [
    # Dead: 0x5bd1b5, the clamp of the length to the new capacity 1 in the
    # branch of an empty index (its length is 0 there).
    nsg_spec("DirectX_CGameNetSession_GetPlayer", 0x005bd080, [anything], new_fails=0.15,
             virtuals=NSG_FIND, virtual_effects=NSG_FIND_EFFECTS, exempt_blocks=(0x005bd1b5,)),
]


# -- b1-part1: the session members around the index (OnSystemMessage,
# OnCreatePlayer, GetSessionDesc) and the local player's Create / Receive
# (its session at world 0x1000, nsg_player_session).
NSG_MESSAGE = 0x400
NSG_DPSYS = (3, 5, 0x31, 0x101, 0x102, 0x104, 0, 1, 4, 0x30, 0x100, 0x103, 0x105, 0x80000000)


def nsg_message_world(rng, pool, args):
    fields = nsg_world(rng, pool, args)
    fields += [(NSG_MESSAGE, rng.choice(NSG_DPSYS), 4), (NSG_MESSAGE + 4, rng.choice([1, 1, 2, 0]), 4),
               (NSG_MESSAGE + 8, rng.choice([1, 2, 3, rng.getrandbits(32)]), 4)]
    return fields


def nsg_player_session(rng, pool, args):
    fields = nsg_session_at(rng, 0x1000)
    fields += [(0, FAKE_VTABLE + NSG_PLAYER_SLOTS, 4), (4, WORLD_BASE + 0x1000, 4),
               (8, rng.choice([0, 1, 2, rng.getrandbits(32)]), 4), (0x44, rng.choice([0, 1]), 1)]
    return fields


NSG_HANDLERS = {NSG_SESSION_SLOTS + slot: 1 for slot in (0x0c, 0x10, 0x14, 0x18, 0x1c, 0x20, 0x24, 0x28, 0x2c)}


def nsg_new_player(h):
    """CreateRemotePlayer's result: null or one of the players."""
    return 0 if h % 5 == 0 else WORLD_BASE + NSG_PLAYERS + 0x40 * ((h >> 8) % 16)


# DPGetSessionDesc(buffer, &size): fills the 0x400-byte stack buffer with a
# description (its name pointer at +0x30 the text or null); recorded with
# the size passed in. The constructor from it (0x5bb0b0, its own spec) is
# probed with the description's bytes.
def nsg_desc_effect(machine, ecx, args, h):
    rng = random.Random(h)
    desc = bytearray(rng.getrandbits(8) for _ in range(0x50))
    desc[0x30:0x34] = struct.pack("<I", rng.choice([0, STRING_TEXT_PTR]))
    machine.guest_write(args[0], bytes(desc))


def nsg_size_record(machine, ecx, args):
    return (struct.unpack("<I", bytes(machine.guest_read(args[1], 4)))[0],)


def nsg_desc_record(machine, ecx, args):
    return (bytes(machine.guest_read(args[0], 0x50)),)


# CLocalPlayer::Receive(data, size*, DPID* from): writes the sender into
# its third argument (the caller's stack slot) and returns AL; recorded
# without that stack address.
def nsg_receive_effect(machine, ecx, args, h):
    machine.guest_write(args[2], struct.pack("<I", (0, 0, 1, 2, 3, h >> 32)[(h >> 4) % 6] & 0xFFFFFFFF))
    return (1, 1, 0, 0x101)[(h >> 12) % 4]


SPECS += [
    # Exempt: none of the DPSYS handlers' catch code; 0x6119b0 throws.
    nsg_spec("DirectX_CGameNetSession_OnSystemMessage", 0x005bcdc0, [one_of(WORLD_BASE + NSG_MESSAGE), anything],
             presets=nsg_message_world, eax_mask=0, callees=NSG_THROWERS,
             virtuals={**NSG_HANDLERS, **NSG_FIND}, virtual_effects=NSG_FIND_EFFECTS),
    nsg_spec("DirectX_CGameNetSession_OnCreatePlayer", 0x005bc950, [one_of(WORLD_BASE + NSG_MESSAGE)],
             presets=nsg_message_world, new_fails=0.1,
             callees={**NSG_THROWERS, 0x005c0ee0: (1, "thiscall", "probe")},
             virtuals={**NSG_FIND, NSG_SESSION_SLOTS + 0x08: (2, {}, {"returns": nsg_new_player})},
             virtual_effects=NSG_FIND_EFFECTS),
    nsg_spec("DirectX_CGameNetSession_GetSessionDesc", 0x005bbd10, [one_of(STRING_RESULT_PTR)],
             presets=lambda rng, pool, args: nsg_world(rng, pool, args) + member_strings(())(rng, pool, args),
             callees={0x005c0900: (2, "thiscall", "probe", nsg_desc_effect, nsg_size_record),
                      0x005bb0b0: (1, "thiscall", "this", None, nsg_desc_record)}),
    Spec("DirectX_CGameLocalPlayer_Create", 0x005bd680, "thiscall", [anything, anything, anything, anything],
         presets=nsg_player_session, new_fails=0.1, callees={0x005c12d0: (4, "thiscall", "probe")},
         virtuals=NSG_FIND, virtual_effects=NSG_FIND_EFFECTS, eax_mask=0),
    Spec("DirectX_CGameLocalPlayer_Receive", 0x005bd490, "thiscall",
         [one_of(WORLD_BASE + 0x400), one_of(WORLD_BASE + 0x500), one_of(0, WORLD_BASE + 0x600)],
         eax_mask=0xFF, presets=nsg_player_session,
         callees={0x005c1380: (3, "thiscall", "probe", nsg_receive_effect, lambda m, ecx, a: (a[0], a[1])),
                  0x005bcdc0: (2, "thiscall", "probe"), 0x005bd080: (1, "thiscall", "probe")},
         virtuals=NSG_FIND, virtual_effects=NSG_FIND_EFFECTS),
]


# -- b1-part1: CGameLocalPlayer::Clear, DPClose, CollectPlayer.
# The player list GetPlayers fills (session +0x90) at world 0x700 (sorted,
# 4-byte entries in scratch slot 19; its find is slot 3 of FAKE_VTABLE +
# NSG_INDEX_SLOTS, the key a player pointer recorded by contents); its bare
# resize 0x429a00 probed (fails about one call in four).
NSG_PLAYER_LIST = 0x700
NSG_PLAYER_LIST_DATA = SCRATCH + 19 * SCRATCH_SLOT_BYTES
NSG_LIST_FIND = {NSG_INDEX_SLOTS + 0x0c: (3, {0: 4, 2: 4}, {"effect_eax": True})}


def nsg_collect_world(rng, pool, args):
    fields = nsg_world(rng, pool, args)
    fields += [(0x90, WORLD_BASE + NSG_PLAYER_LIST, 4)]
    fields += nsg_vector(rng, NSG_PLAYER_LIST, NSG_PLAYER_LIST_DATA, FAKE_VTABLE + NSG_INDEX_SLOTS, 4)
    return fields


SPECS += [
    # Exempt: the catch handler 0x5bd448.. (C++ exceptions only).
    Spec("DirectX_CGameLocalPlayer_Clear", 0x005bd330, "thiscall", [], presets=nsg_player_session,
         callees={0x005c1350: (0, "thiscall", "probe")}, virtuals=NSG_FIND, virtual_effects=NSG_FIND_EFFECTS,
         exempt_blocks=(0x005bd448, 0x005bd47e, 0x005bd486)),
    # Exempt: the catch (...) handler (open = 0, DebugLog, rethrow). Dead:
    # the checked operator[]'s out-of-range paths (0x5bb9a9..0x5bb9f5): the
    # loop runs i < length (re-read each time) and the check reads the same
    # length, so i is always in range (i >= 2^31 would need a length above
    # it).
    nsg_spec("DirectX_CGameNetSession_DPClose", 0x005bb950, [], eax_mask=0, new_fails=0.1,
             exempt_blocks=(0x005bb9a9, 0x005bb9ad, 0x005bb9c7, 0x005bb9d3, 0x005bb9d8, 0x005bb9db, 0x005bb9e7,
                            0x005bb9eb, 0x005bb9ef, 0x005bb9f3, 0x005bb9f5),
             callees={0x005bd240: (0, "thiscall", "probe"), 0x005bb810: (1, "thiscall", "probe"),
                      0x005bfdb0: (3, "thiscall", "this")},  # CDirectPlayException(hr, where, 1)
             virtuals={**NSG_COM, NSG_INDEX_SLOTS + 0x04: 1}),
    Spec("DirectX_CGameNetSession_CollectPlayer", 0x005bc770, "stdcall",
         [anything, anything, one_of(WORLD_BASE + 0x400), anything, one_of(WORLD_BASE)],
         presets=nsg_collect_world, new_fails=0.1,
         callees={**NSG_THROWERS, 0x005c14d0: (2, "thiscall", "this"), 0x005c0ee0: (1, "thiscall", "probe"),
                  0x00429a00: (1, "thiscall", lambda h: 0 if h % 4 == 0 else 1)},
         virtuals=NSG_LIST_FIND, virtual_effects={NSG_INDEX_SLOTS + 0x0c: nsg_find_effect}),
]


# -- b1-part1: FindSession. timeGetTime goes through the import 0x655358,
# pointed at NSG_CLOCK (an int3 never executed) probed as a clock: a start
# and a step per call fixed by the case, the time from the number of probe
# calls so far (the same for both functions as long as they make the same
# calls), so the 20-second loop runs a few rounds. The EnumSessions call
# (slot 0x34) sets found (+0xf4) about one call in four.
NSG_CLOCK = 0x006308ec  # an int3 after an EH handler stub, never executed


def nsg_clock(machine, ecx, args, h):
    from emu import _mix
    start = _mix(machine.seed ^ 0xC10C) & 0xFFFFFFFF
    step = (machine.seed >> 3) % 9000 + 1
    return (start + step * len(machine.probe_calls)) & 0xFFFFFFFF


def nsg_found_effect(machine, ecx, args, h):
    if h % 4 == 0:
        machine.guest_write(WORLD_BASE + 0xf4, bytes([(h >> 8) & 0xFF | 1]))


SPECS += [
    nsg_spec("DirectX_CGameNetSession_FindSession", 0x005bbed0, [one_of(WORLD_BASE + 0x400), anything],
             eax_mask=0xFF, globals=lambda rng, pool, args: [(0x00655358, NSG_CLOCK, 4)],
             callees={**NSG_THROW_IF, NSG_CLOCK: (0, "stdcall", lambda h: 0, nsg_clock)},
             virtuals=NSG_COM, virtual_effects={0x34: nsg_found_effect}),
]

SPECS += [
    # DPLGetConnectionSettings(0, a stack buffer, &size) probed, recorded
    # with the flags and the size passed in. Its DPERR_NOTLOBBIED catch
    # handler is reachable only by a C++ exception (exempt).
    nsg_spec("DirectX_CGameNetSession_Startup", 0x005bb630, [], eax_mask=0xFF,
             callees={0x005c0830: (0, "thiscall", "probe"), 0x005c07f0: (0, "thiscall", "probe"),
                      0x005c0a90: (3, "thiscall", "probe", None,
                                   lambda m, ecx, a: (a[0], struct.unpack("<I", bytes(m.guest_read(a[2], 4)))[0]))},
             virtuals={NSG_SHORTCUT_SLOTS: 1}, exempt_blocks=(0x005bb726, 0x005bb737, 0x005bb73b, 0x005bb743)),
]


# -- b1-part1: CollectConnection (EnumConnections callback). The
# CConnectionShortcut members are probed (their own specs); the local
# shortcut's address (a stack address, different in the two frames) is
# recorded as "stack".
def nsg_stack_args(machine, ecx, args):
    import emu
    return tuple("stack" if emu.STACK_BASE <= a < emu.STACK_BASE + emu.STACK_SIZE else a for a in args)


NSG_SHORTCUT_PROBES = {0x005ba380: (5, "thiscall", "this", None, nsg_stack_args),
                       0x005ba5f0: (1, "thiscall", "this", None, nsg_stack_args),
                       0x005ba9c0: (1, "thiscall", "this", None, nsg_stack_args),
                       0x005ba7b0: (0, "thiscall", "probe"),
                       0x00463c10: (1, "thiscall", lambda h: 0 if h % 4 == 0 else 1)}

SPECS += [
    # The list's length is sometimes negative (the insert position is then
    # 0). Dead: the loop moving entries up (0x5bc29a, 0x5bc2a4): the
    # position is the length (or 0 for a negative one), never below
    # length - 1.
    Spec("DirectX_CGameNetSession_CollectConnection", 0x005bc1a0, "stdcall",
         [anything, anything, anything, anything, anything, one_of(WORLD_BASE)],
         presets=lambda rng, pool, args: nsg_world(rng, pool, args) + (
             [(0x40, rng.choice([0xFFFFFFFF, 0xFFFFFFFE]), 4)] if rng.random() < 0.15 else []),
         callees=NSG_SHORTCUT_PROBES, exempt_blocks=(0x005bc29a, 0x005bc2a4)),
]


# -- b1-part1: GetConnections. The connection list (+0x2c) empty or not;
# no IDirectPlay4A sometimes (DPConnect first, released at the end); the
# application GUID (+0x48 points at world 0x600) GUID_NULL or not.
# DPEnumConnections (probed) fills the list: length (+0x40) 0..4 with the
# block at NSG_LIST. Connect (0x5bb810) probed.
def nsg_connections_world(rng, pool, args):
    fields = nsg_world(rng, pool, args)
    if rng.random() < 0.7:
        fields.append((0x40, 0, 4))
    if rng.random() < 0.3:
        fields.append((4, 0, 4))
    fields.append((0x48, WORLD_BASE + 0x600, 4))
    guid = [0] * 16 if rng.random() < 0.5 else [rng.getrandbits(8) for _ in range(16)]
    if rng.random() < 0.2:
        guid[rng.randrange(16)] = 1
    fields += [(0x600 + i, b, 1) for i, b in enumerate(guid)]
    return fields


def nsg_enum_connections(machine, ecx, args, h):
    machine.guest_write(WORLD_BASE + 0x2c + 8, struct.pack("<I", WORLD_BASE + NSG_LIST))
    machine.guest_write(WORLD_BASE + 0x2c + 0x14, struct.pack("<I", h % 5))


SPECS += [
    # Exempt: the DPERR_UNAVAILABLE catch handler 0x5bbc1d..0x5bbcd9 (C++
    # exceptions only). Dead: the checked operator[]'s out-of-range paths
    # (0x5bbba3..0x5bbbf5): the loop runs i < length and the check reads
    # the same length.
    nsg_spec("DirectX_CGameNetSession_GetConnections", 0x005bbb00, [], presets=nsg_connections_world,
             callees={0x005c07f0: (0, "thiscall", "probe"), 0x005c2030: (0, "thiscall", "probe"),
                      0x005c0890: (4, "thiscall", "probe", nsg_enum_connections),
                      0x005bb810: (1, "thiscall", "probe")},
             exempt_blocks=(0x005bbba3, 0x005bbba7, 0x005bbbc1, 0x005bbbcd, 0x005bbbd2, 0x005bbbd5, 0x005bbbe5,
                            0x005bbbe9, 0x005bbbed, 0x005bbbf1, 0x005bbbf3, 0x005bbc1d, 0x005bbc32, 0x005bbc3f,
                            0x005bbc48, 0x005bbc50, 0x005bbc54, 0x005bbc58, 0x005bbc5c, 0x005bbc5e, 0x005bbc65,
                            0x005bbc6f, 0x005bbc72, 0x005bbc8e, 0x005bbcb4, 0x005bbcb8, 0x005bbcc0, 0x005bbcc6,
                            0x005bbcd5)),
]

SPECS += [
    # OnDestroyPlayer: the temporary CPlayer (0x5c0bb0 / ~CPlayer 0x5c0d20)
    # and its by-value strings run as code (their heap blocks compared;
    # the text 0x7a7868 empty or not, empty_text); DeletePlayer probed.
    nsg_spec("DirectX_CGameNetSession_OnDestroyPlayer", 0x005bcad0, [one_of(WORLD_BASE + NSG_MESSAGE)],
             presets=nsg_message_world, globals=empty_text, new_fails=0.05,
             callees={0x005bd240: (0, "thiscall", "probe")},
             virtuals=NSG_FIND, virtual_effects=NSG_FIND_EFFECTS,
             # Dead: 0x5bcc86, the clamp of an empty index's length to 1.
             exempt_blocks=(0x005bcc86,)),
]


# -- b1-part1: CollectSession (EnumSessions callback). The DPSESSIONDESC2
# at world 0x400 (its name pointer +0x30 the text or null); the sorted
# list of CRunningSessions (0x60 bytes, the name at +0x50 empty) at world
# 0x800 + 0x100 with its elements in scratch slot 20; its find (slot 3)
# records the local session by contents; the local's constructor, the
# copy constructor 0x45ffd0 and operator= 0x5be000 run as code; the bare
# resize 0x463bc0 probed (fails about one call in four).
NSG_SESSIONS = 0x900
NSG_SESSION_DATA = SCRATCH + 20 * SCRATCH_SLOT_BYTES


def nsg_sessions_world(rng, pool, args):
    fields = member_strings(())(rng, pool, args)
    fields += [(0x400 + 0x30, rng.choice([0, STRING_TEXT_PTR, STRING_TEXT_PTR]), 4)]
    fields += nsg_vector(rng, NSG_SESSIONS, NSG_SESSION_DATA, FAKE_VTABLE + NSG_INDEX_SLOTS, 0x60)
    for i in range(16):
        element = NSG_SESSION_DATA + 0x60 * i
        fields += [(element + 0x50 + 4, 0, 4), (element + 0x50 + 8, 0, 4), (element + 0x50 + 12, 0, 4)]
    return fields


def nsg_sessions_find(machine, ecx, args, h):
    return nsg_find_effect(machine, ecx, args, h)


SPECS += [
    Spec("DirectX_CDirectPlay_CollectSession", 0x005bc310, "stdcall",
         [one_of(WORLD_BASE + 0x400), anything, one_of(0, 1, 1, 2, 3), one_of(WORLD_BASE + NSG_SESSIONS)],
         presets=nsg_sessions_world, new_fails=0.05,
         callees={0x00463bc0: (1, "thiscall", lambda h: 0 if h % 4 == 0 else 1)},
         virtuals={NSG_INDEX_SLOTS + 0x0c: (3, {0: 0x50, 2: 4}, {"effect_eax": True})},
         virtual_effects={NSG_INDEX_SLOTS + 0x0c: nsg_sessions_find},
         # cover_until: the EnumSessions / EnumPlayers callbacks 0x5bc580 /
         # 0x5bc5f0 follow without function starts. Dead: the inlined
         # ~string's _Eos (0x5bc52b) and shared-count decrement (0x5bc549,
         # 0x5bc54d: _Split has made the buffer the local's own).
         cover_until=0x005bc573, exempt_blocks=(0x005bc52b, 0x005bc549, 0x005bc54d),
         # ignore_bytes: the copied elements' name allocator bytes (+0x50).
         # The copy constructor 0x45ffd0 reads its allocator byte from
         # [esp+8] at entry, one slot past its only argument: in the
         # original that is CollectSession's saved EDI (its caller's
         # register), in ours a slot of our frame (differs between the Debug
         # and Release builds). Known difference, no behaviour.
         ignore_bytes=tuple(NSG_SESSION_DATA + 0x60 * i + 0x50 for i in range(17))),
]


# -- b1-part1: CDirectPlay::EnumSessions (result, DPSESSIONDESC2 by value,
# flags). IDirectPlay4A::EnumSessions (slot 0x34) is recorded with the
# description and the temporary vector by contents; its effect fills the
# temporary with 0..capacity sessions (random descriptions, empty names),
# as the callback would. A failure throws (CDirectPlayException probed).
def nsg_enum_sessions_effect(machine, ecx, args, h):
    temp = args[4]
    data, capacity = struct.unpack("<II", bytes(machine.guest_read(temp + 8, 8)))
    if not data:
        return
    count = h % (min(capacity, 4) + 1)
    rng = random.Random(h)
    for i in range(count):
        element = bytes(rng.getrandbits(8) for _ in range(0x50)) + bytes([rng.getrandbits(8)]) + bytes(15)
        machine.guest_write(data + 0x60 * i, element)
    machine.guest_write(temp + 0x10, struct.pack("<II", count, count))


SPECS += [
    nsg_spec("DirectX_CDirectPlay_EnumSessions", 0x005bbd60, [one_of(WORLD_BASE + 0x400)] + [anything] * 21,
             new_fails=0.05, callees={0x005bfdb0: (3, "thiscall", "this")},
             virtuals={0x34: (6, {1: 0x50, 4: 0x1c}, {"com": True, "returns": nsg_hr})},
             virtual_effects={0x34: nsg_enum_sessions_effect},
             # ignore_bytes: the copied names' allocator bytes in the result's
             # block (the fake heap's second block, after the temporary's
             # 0x3c0 bytes): CopyPart 0x463dd0 takes them from the low byte of
             # the temporary's address, a stack address that differs between
             # the two frames (the known difference noted at the function).
             ignore_bytes=tuple(0x01fc0000 + 0x3c0 + 0x60 * i + 0x50 for i in range(5))),
]


# -- b1-part1: CDirectPlay::GetPlayers (result, CRunningSession* or null).
# With a session: IDirectPlay4A::EnumPlayers (slot 0x30, the instance GUID
# by contents) probed; without one the index's players are inserted into
# the temporary through the real sorted-vector code (their names empty or
# short: the players' operator< 0x5c0fa0 compares copies of them).
def nsg_players_world(rng, pool, args):
    fields = nsg_world(rng, pool, args)
    for i in range(16):
        player = NSG_PLAYERS + 0x40 * i
        for name in (0x0c, 0x1c):
            fields += [(player + name, rng.getrandbits(8), 1), (player + name + 4, 0, 4),
                       (player + name + 8, 0, 4), (player + name + 12, 0, 4)]
        if rng.random() < 0.5:
            text = player + 0x30 + (0 if rng.random() < 0.5 else 8)
            n = rng.randrange(1, 4)
            fields += [(text, 0, 1)] + [(text + 1 + k, rng.randint(0x41, 0x43), 1) for k in range(n)]
            fields += [(text + 1 + n, 0, 1), (player + 0x0c + 4, WORLD_BASE + text + 1, 4), (player + 0x0c + 8, n, 4),
                       (player + 0x0c + 12, n, 4)]
    # The index entries' players never null here (the original's operator<
    # dereferences them).
    for i in range(16):
        fields.append((NSG_INDEX + 8 * i + 4, WORLD_BASE + NSG_PLAYERS + 0x40 * i, 4))
    return fields


SPECS += [
    nsg_spec("DirectX_CDirectPlay_GetPlayers", 0x005bbfe0, [one_of(WORLD_BASE + 0x400), one_of(0, WORLD_BASE + 0x500)],
             presets=nsg_players_world, new_fails=0.05,
             callees={0x005bfdb0: (3, "thiscall", "this"), 0x005c0fa0: (1, "thiscall", lambda h: h & 1)},
             virtuals={0x30: (5, {1: 16}, {"com": True, "returns": nsg_hr})},
             # ignore_bytes: +0x90 holds the temporary's (stack) address while
             # EnumPlayers runs; a failure throws there, which ends the run
             # before the catch (...) clears it again (both frames' own stack
             # addresses). The operator< of the players (0x5c0fa0, its own
             # spec) is probed.
             ignore_bytes=(0x90, 0x91, 0x92, 0x93),
             exempt_blocks=(0x005bc0b0,)),  # the catch (...) handler (C++ exceptions only)
]


# -- b1-part1: CTCPConnectionShortcut(std::string host by value). The host
# string's four dwords are the stack arguments: its text (or none) in
# scratch slot 21 with a count byte before it. The local CDirectPlay's
# lobby calls are probed: DPLCreateCompoundAddress records both address
# elements by contents and writes an address of 0..0x40 bytes and its size
# (the buffer and size are the caller's locals); CDirectPlay's constructor
# runs, its destructor is probed.
NSG_HOST = SCRATCH + 21 * SCRATCH_SLOT_BYTES


def nsg_host_ptr(rng, pool) -> int:
    return 0 if rng.random() < 0.15 else WORLD_BASE + NSG_HOST + 1


def nsg_host_world(rng, pool, args):
    length = args[2] if args[1] else 0
    fields = [(NSG_HOST, rng.choice([0, 0, 1, 0xfe, 0xff]), 1)]
    fields += [(NSG_HOST + 1 + i, rng.randint(0x30, 0x7a), 1) for i in range(length)] + [(NSG_HOST + 1 + length, 0, 1)]
    return fields


def nsg_compound_effect(machine, ecx, args, h):
    size = h % 0x41
    machine.guest_write(args[2], bytes((h >> (i % 56)) & 0xFF for i in range(size)))
    machine.guest_write(args[3], struct.pack("<I", size))


def nsg_compound_record(machine, ecx, args):
    return (bytes(machine.guest_read(args[0], 0x30)), args[1],
            struct.unpack("<I", bytes(machine.guest_read(args[3], 4)))[0])


SPECS += [
    Spec("DirectX_CTCPConnectionShortcut_Construct", 0x005bacb0, "thiscall",
         [anything, nsg_host_ptr, lambda rng, pool: rng.choice([0, 1, 9, 15, rng.randrange(0x30)]), anything],
         presets=nsg_host_world, globals=null_string_count, new_fails=0.1,
         callees={**NSG_THROWERS, 0x005c0830: (0, "thiscall", "probe"), 0x005c0870: (0, "thiscall", "probe"),
                  0x005c0740: (0, "thiscall", "probe"),
                  0x005c0a50: (4, "thiscall", "probe", nsg_compound_effect, nsg_compound_record)},
         # Dead: the inlined string(const char*)'s null-text branch
         # (0x5bae95, 0x5baeb4, 0x5baed8: the text is the constant 0x79ef70)
         # and the _Eos after erase in the inlined destructors of the sum and
         # the host (0x5baf5c, 0x5baff4: the new length is always 0).
         exempt_blocks=(0x005bae95, 0x005baeb4, 0x005baed8, 0x005baf5c, 0x005baff4)),
]


# -- b2-part2: the EnumPlayers callback of Open (0x5bc5f0) and the
# EnumSessions callback of FindSession (0x5bc580), function starts Ghidra
# missed (directx_netsession_game.cpp). The first is OnCreatePlayer's
# insert with the id and name as arguments; the second compares the
# description's guidInstance (world 0x408) with the one looked for (+0x94),
# equal in about half the cases.
def nsg_match_world(rng, pool, args):
    fields = nsg_world(rng, pool, args)
    guid = [rng.getrandbits(32) for _ in range(4)]
    other = list(guid)
    if rng.random() < 0.5:
        other[rng.randrange(4)] ^= 1 << rng.randrange(32)
    fields += [(0x94 + 4 * i, guid[i], 4) for i in range(4)]
    fields += [(0x408 + 4 * i, other[i], 4) for i in range(4)]
    return fields


SPECS += [
    Spec("DirectX_CGameNetSession_IndexSessionPlayer", 0x005bc5f0, "stdcall",
         [anything, anything, one_of(WORLD_BASE + 0x400), anything, one_of(WORLD_BASE)],
         presets=nsg_world, new_fails=0.1,
         callees={**NSG_THROWERS, 0x005c0ee0: (1, "thiscall", "probe")},
         virtuals={**NSG_FIND, NSG_SESSION_SLOTS + 0x08: (2, {}, {"returns": nsg_new_player})},
         virtual_effects=NSG_FIND_EFFECTS),
    Spec("DirectX_CGameNetSession_MatchSession", 0x005bc580, "stdcall",
         [one_of(WORLD_BASE + 0x400), anything, one_of(0, 1, 1, 2, 3, 0x80000001), one_of(WORLD_BASE)],
         presets=nsg_match_world),
]


# -- b2-part2: WinINet's status callback thunk 0x618a30 (win32_internet.cpp):
# the context at world 0 with the fake vtable (slot 1 recorded) or the real
# CInternetHandle vtable 0x65d994 (OnStatusCallback stores the status).
SPECS += [
    Spec("Win32_CInternetHandle_StatusCallbackThunk", 0x00618a30, "stdcall",
         [anything, one_of(WORLD_BASE), anything, anything, anything],
         presets=lambda rng, pool, args: [(0, rng.choice((FAKE_VTABLE, 0x0065d994)), 4)],
         virtuals={0x04: 3}),
]


# -- b2-part2: the flush manipulator 0x406410 (console_thread_small.cpp): a
# tail jump to MSVCIRT's ostream::flush 0x61c6db (platform, probed with ECX).
SPECS += [
    Spec("ostream_Flush", 0x00406410, "cdecl", [anything], max_cases=50,
         callees={0x0061c6db: (0, "thiscall", "probe")}),
]


# -- b3-part4: CFTPSession::OnStatusCallback 0x619560 (win32_internet.cpp):
# the session at world 0 (the base's call 0x618a20 runs as code); info
# points at INET_OTHER (a random received count from inet_object) and the
# status is RESPONSE_RECEIVED (0x29) about half the time.
def ftp_status(rng, pool):
    return 0x29 if rng.random() < 0.5 else rng.getrandbits(32)


SPECS += [
    Spec("Win32_CFTPSession_OnStatusCallback", 0x00619560, "thiscall",
         [ftp_status, one_of(INET_OTHER_PTR + 4), anything], presets=inet_object),
]


# -- b3-part4: CConsoleThread::CConsoleThread 0x4043d0
# (console_thread_construct.cpp): the object at world 0 with the real
# vbptrs preset (for mostDerived 0); the base classes' and members'
# constructors run (ours are the compiler's calls); the string functions run
# and g_gameFolder (0x7a7c80) starts empty. The 200-byte leftover the
# original reads below its frame is the emulator's stack (the same for both
# runs; our naked entry thunk copies it).
# Dead (exempt, t6): 0x4047f0 / 0x4047f4, the inlined release of the copy
# after its erase(0, npos) 0x407b10 for a reference count other than 0: the
# erase leaves the copy with a buffer of its own (count 0; a shared one is
# copied first), and nothing freezes it (0xff), so the release always frees.
SPECS += [
    Spec("CConsoleThread_Construct", 0x004043d0, "thiscall", [anything, anything, anything, one_of(0, 1, 1)],
         exempt_blocks=(0x004047f0, 0x004047f4),
         presets=lambda rng, pool, args: [(4, 0x00655428, 4), (0xc, 0x0065541c, 4)],
         callees=AC_CALLEES),
]


# -- WinMain (s5, framework/winmain.cpp; ours is the naked S3_WinMain, the
# hook is S3RE_HOOK_ALWAYS). GetSystemTime and MessageBoxA are API probes
# (the year around 2038); the constructor, Execute through the vbase, the
# part destructors, setlocale and exit (ends the case) are probed. The
# callees' ECX lies in the frame (recorded as "stack"); the in-process test
# WinMain_MatchOriginal compares those addresses and the stack leftovers.
WINMAIN_CALLEES = {
    0x004043d0: (4, "thiscall", "this"),     # CConsoleThread::CConsoleThread(instance, cmdLine, show, 1)
    0x0060f000: (0, "thiscall", "probe"),    # Win32::CThread::Execute through the vbase
    0x0060bfe0: (0, "thiscall", "probe"),    # ~CWin32Waitable
    0x005b59d0: (0, "thiscall", "probe"),    # ~CGameAppDraw
    0x00610330: (0, "thiscall", "probe"),    # ~CObject
    0x0060dff0: (0, "thiscall", "probe"),    # ~CThread
    0x00620001: (2, "cdecl", "probe"),       # setlocale(LC_ALL, ".ACP")
    0x0061f097: (1, "cdecl", "throw"),       # exit
}

SPECS += [
    Spec("S3_WinMain", 0x0045a120, "stdcall", [anything, anything, anything, anything], callees=WINMAIN_CALLEES),
]


# -- ProtectCD_RunEmbeddedCheck (s5, framework/protect_cd.cpp): the CD
# check's loader, junk-obfuscated in the original. GetVersionExA,
# GetModuleHandleA, timeGetTime, GetTempPathA, GetSystemTime,
# GetTempFileNameA, CreateFileA, WriteFile, CloseHandle, LoadLibraryA
# (null or emu.FAKE_MODULE), FreeLibrary and DeleteFileA are API probes.
# The export's offset is set so that FAKE_MODULE + offset is the PROC_SLOT
# probe (declared as a stdcall "com" slot with the check's answer), or 0
# (the null-export path); the image size is kept small (WriteFile records
# the bytes); the cookie starts at -1 or not.
PCD_FAKE_MODULE = 0x7FFE0000                  # emu.FAKE_MODULE
PCD_PROC = FAKE_VTABLE + 0x1000 + 0x3F0       # emu.VIRTUAL_CODE + emu.PROC_SLOT


def pcd_globals(rng, pool, args):
    offset = rng.choice([(PCD_PROC - PCD_FAKE_MODULE) & 0xFFFFFFFF] * 3 + [(-PCD_FAKE_MODULE) & 0xFFFFFFFF])
    cookie = rng.choice([0xFFFFFFFF, rng.getrandbits(31), rng.getrandbits(32)])
    return [(0x0079db68, offset, 4), (0x0079db58, rng.randrange(0, 33), 4), (0x00735b1c, cookie, 4),
            (0x007e8bc0, rng.randrange(3), 1)]


def pcd_answer(h):
    return 0xFFCC8C89 if h & 1 else h >> 8


SPECS += [
    # The harness's linear block list is thrown off by the obfuscation's
    # junk bytes (it finds 5 "blocks"); the two exempt ones are garbage
    # jumped over (`jmp 0x5b2f9c` over 0x5b2f9a, `jmp 0x5b2fa6` over
    # 0x5b2fa3), never code. Every path, the null file handle included, is
    # compared by the in-process test ProtectCD_MatchOriginal.
    Spec("ProtectCD_RunEmbeddedCheck", 0x005b2f70, "stdcall", [one_of(0x006553a0, 0x00735b48), anything],
         globals=pcd_globals, virtuals={0x3F0: (2, {}, {"com": True, "returns": pcd_answer})},
         exempt_blocks=(0x005b2f9a, 0x005b2fa3), max_cases=300),
]


# -- u1: Win32::CThread::Execute 0x60e2d0 (win32_thread_execute.cpp). The
# thread at world 0 (vtable FAKE_VTABLE, state +0x18 1 or random); OnStart,
# Main and OnExit (slots 4..6) probed, OnStart sometimes changing the state;
# EAX = Main's result. The catch blocks (0x60e33f..0x60e458) and the
# continuation 0x60e459 run only when the game's C++ runtime dispatches an
# exception thrown inside the try block (ours: through the same runtime with
# our copy of the funcinfo); every clause, the translator path, the static
# copy and the unwinding order are compared in-process by
# Win32ThreadExecute_MatchOriginal.
def te_thread(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (0x18, rng.choice([1, 1, rng.getrandbits(32)]), 4)]


def te_onstart_effect(machine, ecx, args, h):
    if h % 3 == 0:
        machine.guest_write(WORLD_BASE + 0x18, struct.pack("<I", h & 0xFFFFFFFF))


SPECS += [
    Spec("Win32_CThread_Execute", 0x0060e2d0, "thiscall", [], presets=te_thread,
         virtuals={0x10: 0, 0x14: 0, 0x18: 0}, virtual_effects={0x10: te_onstart_effect},
         exempt_blocks=(0x60e33f, 0x60e353, 0x60e360, 0x60e3f8, 0x60e40d, 0x60e435, 0x60e447, 0x60e459)),
]
