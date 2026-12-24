"""Emulator specs, part `ui`: specs of the replacements in src/s3re/game/ui/.

Not a standalone module: specs/__init__.py executes every part, in
PARTS order, into one shared namespace (common first), so a part uses
the names of common.py and of its own earlier lines without imports.
"""
UI_GROUP = UI_BASE + 0x300
UI_ENABLE = UI_BASE + 0x400
UI_MESSAGE = WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES


def message_type(rng, pool) -> int:
    return rng.choice(MESSAGE_TYPES) | (rng.getrandbits(24) << 8)


def message_position(rng, pool) -> int:
    return (small_coordinate(rng) & 0xFFFF) | ((small_coordinate(rng) & 0xFFFF) << 16)


MESSAGE = [message_type, anything, message_position, anything, anything]
small = lambda rng, pool: rng.choice([0, 1, 2]) if rng.random() < 0.5 else rng.getrandbits(32)  # noqa: E731


def dialog_globals(rng, pool, args):
    return [(0x007a8020 + 4 * i, rng.getrandbits(32), 4) for i in range(8)] + \
           [(address, rng.getrandbits(32), 4) for address in (0x007a8238, 0x007a823c, 0x007a8240)]

SPECS += [
    ui_spec("CScreenElement_Construct", 0x00415610, []),
    ui_spec("CScreenElement_ConstructRect", 0x00415660, [one_of(UI_RECTS, ELEMENT + 8)]),
    ui_spec("CScreenElement_Destroy", 0x004156b0, []),
    ui_spec("CScreenElement_DeletingDestroy", 0x00415640, [string_bool]),
    ui_spec("CScreenElement_Rect", 0x004156d0, []),
    ui_spec("CScreenElement_SetRect", 0x004156e0, [one_of(UI_RECTS, UI_RECTS, ELEMENT + 8)]),
    ui_spec("CScreenElement_MoveBy", 0x00415780, [small, small]),
    ui_spec("CScreenElement_SetParent", 0x004157d0, [one_of(0, UI_PARENT, UI_PARENT, 0x1234)]),
    ui_spec("CScreenElement_ContainsPoint", 0x00415800, [message_position, message_position]),
    ui_spec("CScreenElement_NeedsRedraw", 0x00415830, [], eax_mask=0xFF),
    ui_spec("CScreenElement_IsOffScreen", 0x00415840, []),
    ui_spec("CScreenElement_OnMessage", 0x00415850, MESSAGE),
    ui_spec("CScreenElement_WantsMessage", 0x00415890, [one_of(UI_MESSAGE)], eax_mask=0xFF),
    # The jump table's data (0x415a22..0x415a93) follows the last ret.
    ui_spec("CScreenElement_DispatchMessage", 0x004158d0, MESSAGE, cover_until=0x00415a22),
    ui_spec("CScreenElement_DrawClipped", 0x00415aa0, [anything, one_of(UI_RECTS + 16)]),
    ui_spec("CScreenElement_DrawRect", 0x00415af0, [anything, one_of(UI_RECTS, UI_RECTS + 16), anything]),
    ui_spec("CScreenElement_IntersectRects", 0x00415b20,
            [one_of(UI_BASE + 0x40), one_of(UI_RECTS), one_of(UI_RECTS + 16)]),
    ui_spec("CScreenElement_SetFocus", 0x00415ba0, [anything]),
    ui_spec("CScreenElement_KillFocus", 0x00415bd0, [], eax_mask=0xFF),
    ui_spec("CScreenElement_Invalidate", 0x00415bf0, []),
    ui_spec("CScreenElement_TrackMouse", 0x00415c10, MESSAGE),
    ui_spec("CScreenElement_OnParentChanged", 0x00415ca0, [small]),
    ui_spec("CScreenElement_GetScreen", 0x004160d0, []),
    ui_spec("CScreenElement_SetFlag1F", 0x00416c60, [anything], eax_mask=0),
    ui_spec("CScreenGroup_WantsMessage", 0x00417100, [one_of(UI_MESSAGE)], this=UI_GROUP, eax_mask=0xFF),
    ui_spec("CScreenGroup_SetFocus", 0x00417650, [one_of(0, UI_CHILD, UI_CHILD)], this=UI_GROUP),
    ui_spec("CScreenGroup_KillFocus", 0x00417680, [], this=UI_GROUP, eax_mask=0xFF),
    ui_spec("CGroupControl_SetFocus", 0x00429d70, [one_of(0, UI_CHILD, UI_CHILD)], this=UI_GROUP),
    ui_spec("CGroupControl_WantsMessage", 0x00429df0, [one_of(UI_MESSAGE)], this=UI_GROUP,
            eax_mask=0xFF),
    ui_spec("CGroupControl_OnParentChanged", 0x00429fd0, [small], this=UI_ENABLE),
    Spec("Dialog_Surface", 0x00416870, "stdcall", [], globals=dialog_globals),
    Spec("Dialog_GraphicsData", 0x004168c0, "stdcall", [], globals=dialog_globals),
    Spec("Dialog_Pen", 0x00416c50, "stdcall", [], globals=dialog_globals),
    Spec("Dialog_PixelFormat", 0x00416880, "stdcall", [scratch(0)], globals=dialog_globals),
    Spec("Dialog_Font", 0x004168a0, "stdcall", [below(14)]),
    Spec("Dialog_Color", 0x004168b0, "stdcall", [below(14)]),
]

# -- final round s3: UI virtual functions that return a constant or nothing
# (ui_constant_slots.cpp, naked copies since wip/l3): (ours, address, stack
# arguments). All of EAX compared (bools in AL: the rest of EAX stays, and
# CGroupControl::OnTimer passes it on), and ECX, EDX and the flags. --
UI_CONSTANT_SLOTS = (
    ("CScreenElement_OnLButtonDown", 0x00415c80, 5),
    ("CScreenElement_OnFocusChanged", 0x00415c90, 1),
    ("CScreenElement_AcceptsFocus", 0x00416180, 0),
    ("CControl_AcceptsFocus", 0x00418800, 0),
    ("NoOp_ret8", 0x0045c380, 2),
    ("CSiedlerMainWindow_vf25", 0x0045c390, 4),
    ("CDrawThread_vf24", 0x00495fa0, 5),
)
SPECS += [Spec(_ours, _address, "thiscall", [anything] * _count, out_registers=("ecx", "edx", "eflags"))
          for _ours, _address, _count in UI_CONSTANT_SLOTS]


# -- batch 24: CScreenGroup, CControl, CGroupControl (screen_element.cpp) ---
#
# On top of ui_objects: the group at UI_GROUP has its children vector at
# -0x74 (vtable = emu.FAKE_VTABLE, data in scratch 2 pointing at four child
# elements at UI_BASE + 0x800 + 0x40 * k), the captured child at -0x50, the
# "use the first rectangle" byte at -0x78. Child calls (virtual_effects)
# sometimes shorten the vector or make it huge (length 0x80000001: then
# every index is out of range, and data[0x80000000] wraps around to
# data[0]); a huge vector is always emptied by the next child call, which
# ends the loop. CControl: its CScreenElement part ("this") at UI_BASE +
# 0x600 (control at -0x3c, vbtable at -0x38 -> the element), and for the
# CGroupControl wrappers at UI_GROUP - 0x7c (vbtable at UI_GROUP - 0xb4).
#
# Exempt blocks (EMPTY): the inlined operator[] check's "vector is empty"
# branch (with the grow-to-one code after it) right after a loop's `index <
# length` check, with no call in between that could change the vector, is
# dead code. The same code is covered in PtrVector_Index and in
# CScreenGroup_DispatchMessage's second check (after the 0x20 call).

# NEG: the "index < 0" branch of the same check is dead too (the loop index
# starts at 0 and would need 2^31 iterations to turn negative). LEN0: the
# clamp of the length to 1 after growing an empty vector (the length is 0
# there).
EMPTY_417BE0 = (0x417c2b, 0x417c40, 0x417c48, 0x417c4d, 0x417c5d, 0x417c68, 0x417c6e, 0x417c70, 0x417c74,
                0x417c7c, 0x417c84, 0x417ca5, 0x417cb8, 0x417cbd, 0x417cd1)
EMPTY_417AB0 = (0x417b00, 0x417b15, 0x417b1d, 0x417b22, 0x417b32, 0x417b3d, 0x417b43, 0x417b45, 0x417b49,
                0x417b51, 0x417b59, 0x417b7a, 0x417b8d, 0x417b92, 0x417ba6)
EMPTY_417480 = (0x4174d2, 0x4174ec, 0x4174f8, 0x4174fd, 0x417500, 0x41750c, 0x417514,
                0x417545, 0x41755f, 0x41756b, 0x417570, 0x417573, 0x41757f, 0x417587,
                0x4175c4, 0x4175de, 0x4175ea, 0x4175ef, 0x4175f2, 0x4175fe, 0x417606)
EMPTY_417130 = (0x417224, 0x417239, 0x417246, 0x41724a, 0x417263,  # the 0x16 loop
                0x4172cf, 0x4172e4, 0x4172f5, 0x4172fa, 0x4172fd, 0x41730d, 0x417315,  # first check
                0x4173d0, 0x4173eb)  # second check: LEN0, NEG
EMPTY_4176B0 = (0x417706, 0x41771b, 0x417723, 0x417728, 0x417738, 0x417743, 0x417749, 0x41774b, 0x41774f,
                0x417757, 0x41775f, 0x417780, 0x417793, 0x417798, 0x4177ac)

GROUP_DATA = SCRATCH + 2 * SCRATCH_SLOT_BYTES
CHILDREN = [UI_BASE + 0x800 + 0x40 * k for k in range(4)]
CONTROL = UI_BASE + 0x600
CONTROL_VBTABLE = UI_VBTABLES + 24
GROUP_CONTROL_VBTABLE = UI_VBTABLES + 32
GROUP_VIRTUALS = dict(UI_VIRTUALS)
GROUP_VIRTUALS.update({0x00: 1, 0x18: 1})


def shrink_children(machine, ecx, args, h):
    """A child call that changes the group's vector length (see above)."""
    address = UI_GROUP - 0x60
    length = int.from_bytes(machine.guest_read(address, 4), "little")
    choice = h & 7
    if length >= 0x80000000 or choice == 0:
        value = 0
    elif choice == 1 and not machine.probe_calls[-1][1] in (0x5c, 0x60):
        # (not from TrackMouse's calls: later children may not call at all)
        value = 0x80000001
    elif choice == 2:
        value = (h >> 8) % 3
    else:
        return
    machine.guest_write(address, value.to_bytes(4, "little"))


GROUP_EFFECTS = {slot: shrink_children for slot in (0x18, 0x20, 0x24, 0x28, 0x5c, 0x60, 0x70, 0x74)}


def group_objects(rng, pool, args):
    fields = ui_objects(rng, pool, args)
    group = UI_GROUP - WORLD_BASE
    count = rng.choice([0, 1, 2, 3, 4, 4, 0x80000001])
    fields += [(group - 0x74, FAKE_VTABLE, 4), (group - 0x6c, WORLD_BASE + GROUP_DATA, 4),
               (group - 0x68, rng.choice([0, 1, 4, rng.getrandbits(32)]), 4),
               (group - 0x64, rng.randint(-1, 4) & 0xFFFFFFFF, 4), (group - 0x60, count, 4),
               (group - 0x50, 0 if rng.random() < 0.6 else rng.choice(CHILDREN), 4),
               (group - 0x78, rng.randrange(2), 1)]
    for k, child in enumerate(CHILDREN):
        offset = child - WORLD_BASE
        fields.append((GROUP_DATA + 4 * k, child, 4))
        fields += [(offset, FAKE_VTABLE, 4), (offset + 0x18, rng.choice([0, UI_PARENT]), 4),
                   (offset + 0x1c, rng.randrange(2), 1)]
        if count == 0x80000001 and k == 0:
            # The first child sees the mouse arrive (TrackMouse calls 0x5c),
            # so the huge vector is emptied by an effect in every loop.
            fields.append((offset + 0x1d, 0, 1))
            for i, v in enumerate((0, 0, 0x10000, 0x10000)):
                fields.append((offset + 8 + 4 * i, v & 0xFFFFFFFF, 4))
        else:
            fields.append((offset + 0x1d, rng.randrange(3), 1))
            for i in range(4):
                fields.append((offset + 8 + 4 * i, small_coordinate(rng), 4))
    # The CControl parts: vbtable, tooltip, where the tooltip was opened.
    for this, vbtable in ((CONTROL, CONTROL_VBTABLE), (UI_GROUP - 0x7c, GROUP_CONTROL_VBTABLE)):
        t = this - WORLD_BASE
        fields += [(t - 0x38, WORLD_BASE + vbtable, 4), (vbtable + 4, (ELEMENT - (this - 0x38)) & 0xFFFFFFFF, 4),
                   (t - 0x1c, 0 if rng.random() < 0.3 else UI_CHILD, 4)]
        for field in (-0xc, -0x8):
            value = rng.randint(-40, 120) if rng.random() < 0.9 else rng.getrandbits(32)
            fields.append((t + field, value & 0xFFFFFFFF, 4))
    # A non-zero move offset at scratch 0 + 0x40 (MoveBy calls 0x70 then).
    fields += [(SCRATCH + 0x40, rng.choice([1, -1, 5]) & 0xFFFFFFFF, 4),
               (SCRATCH + 0x44, rng.choice([0, 2, -3]) & 0xFFFFFFFF, 4)]
    return fields


def move_delta(rng, pool) -> int:
    return WORLD_BASE + SCRATCH + 0x40


def group_spec(name, address, args, this=UI_GROUP, **kwargs):
    return Spec(name, address, "fastcall", [one_of(this), anything, *args], presets=group_objects,
                virtuals=GROUP_VIRTUALS, virtual_effects=GROUP_EFFECTS, **kwargs)


DRAW_ARGS = [anything, one_of(UI_RECTS), one_of(UI_RECTS + 16)]

SPECS += [
    group_spec("CScreenGroup_SetFlag1F", 0x00417be0, [anything], exempt_blocks=EMPTY_417BE0),
    group_spec("CScreenGroup_OnMoved", 0x00417ab0, [one_of(UI_RECTS), move_delta], exempt_blocks=EMPTY_417AB0),
    group_spec("CScreenGroup_Draw", 0x00417480, DRAW_ARGS, exempt_blocks=EMPTY_417480),
    # AL is undefined in the original when the captured child declines the
    # message (an uninitialized stack byte), so EAX is not compared here; the
    # in-process test compares AL on every other path.
    group_spec("CScreenGroup_DispatchMessage", 0x00417130, MESSAGE, eax_mask=0, exempt_blocks=EMPTY_417130,
               new_fails=0.1),
    group_spec("CScreenGroup_OnMouseMove", 0x004176b0, MESSAGE, exempt_blocks=EMPTY_4176B0),
    group_spec("CGroupControl_SetFlag1F", 0x00429dd0, [anything]),
    group_spec("CGroupControl_OnMoved", 0x0042a030, [one_of(UI_RECTS), move_delta]),
    group_spec("CGroupControl_Draw", 0x0042a180, DRAW_ARGS),
    group_spec("CGroupControl_DispatchMessage", 0x00429e10, MESSAGE, eax_mask=0),
    group_spec("CScreen_DispatchMessage", 0x00417f60, MESSAGE, this=UI_GROUP + 0x18, eax_mask=0),
    # CControl (EAX: only AL is defined for the message handlers' results,
    # but ours reproduce the whole register where it is known).
    group_spec("CControl_DeleteTooltip", 0x004187b0, [], this=CONTROL - 0x3c, eax_mask=0),
    group_spec("CControl_OnLButtonDown", 0x00418380, MESSAGE, this=CONTROL),
    group_spec("CControl_OnMouseMove", 0x00418430, MESSAGE, this=CONTROL, eax_mask=0xFF),
    group_spec("CControl_OnMouseEnter", 0x004184b0, MESSAGE, this=CONTROL),
    group_spec("CControl_OnMouseLeave", 0x004184e0, MESSAGE, this=CONTROL),
    group_spec("CGroupControl_OnLButtonDown", 0x00429e80, MESSAGE),
    group_spec("CGroupControl_OnMouseMove", 0x00429ec0, MESSAGE, eax_mask=0xFF),
    group_spec("CGroupControl_OnMouseEnter", 0x00429f50, MESSAGE),
    group_spec("CGroupControl_OnMouseLeave", 0x00429f90, MESSAGE),
]

SPECS += [
    ui_spec("CStaticControl_Construct", 0x0041c3c0, [one_of(UI_RECTS, ELEMENT + 8)]),
]

# -- batch 25: background fill and "enabled changed" (screen_element.cpp) ---
#
# The fill (vf11) gets a surface: the world as a CSurface (surface_objects
# above, in the same world as the UI objects at UI_BASE). DDBlt (ours) runs
# inside; its Blt probe records the two DDBLTFX fields that are set (dwSize,
# dwFillColor at +0x50); the original leaves the rest uninitialized.

FILL_VIRTUALS = dict(UI_VIRTUALS)
FILL_VIRTUALS[0x14] = (6, {5: ((0, 4), (0x50, 4))}, {"com": True, "returns": hresult_from})
FILL_VIRTUALS[0x0c] = 0  # (also the owner's restore slot)


def fill_objects(rng, pool, args):
    return ui_objects(rng, pool, args) + surface_objects(rng, pool, args)


def fill_spec(name, address, this):
    return Spec(name, address, "fastcall", [one_of(this), anything, one_of(WORLD_BASE), one_of(0, UI_RECTS)],
                presets=fill_objects, virtuals=FILL_VIRTUALS, callees=EXCEPTION_CTORS, eax_mask=0xFF)


GROUP_EFFECTS[0x6c] = shrink_children

# Dead inlined-bounds-check blocks of 0x4177f0's loop (EMPTY: the
# "vector is empty" branch and its grow-to-one code, right after the loop's
# index < length check with no call in between; NEG: the index < 0 branch;
# see batch 24 above).
EMPTY_4177F0 = (0x417825, 0x41783a, 0x417842, 0x417847, 0x417857, 0x417862, 0x417868, 0x41786a, 0x41786e,
                0x417876, 0x41787e, 0x41789f, 0x4178b2, 0x4178b7, 0x4178cb)

SPECS += [
    fill_spec("CScreenElement_FillBackground", 0x00415b60, ELEMENT),
    fill_spec("CScreenGroup_FillBackground", 0x00417460, UI_GROUP),
    fill_spec("CGroupControl_FillBackground", 0x00429e50, UI_GROUP),
    group_spec("CScreenGroup_OnShow", 0x004177f0, [anything], exempt_blocks=EMPTY_4177F0),
    group_spec("CControl_OnShow", 0x00418520, [anything], this=CONTROL),
    group_spec("CGroupControl_OnShow", 0x0042a000, [anything]),
]


# -- batch 27: CStaticText (ui_static_text.cpp) ------------------------------
#
# The object at world offset 0; its text from string_world's second string
# (scratch slot 0); the rectangle in scratch slot 5 (lazily random). The
# text member's allocator byte is the low byte of the rectangle's address.
SPECS += [
    Spec("CStaticText_Construct", 0x0041c3e0, "thiscall",
         [one_of(WORLD_BASE + SCRATCH + 5 * SCRATCH_SLOT_BYTES, WORLD_BASE + SCRATCH + 5 * SCRATCH_SLOT_BYTES + 0x31),
          one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE + 0x28),
          one_of(0, 0, 0x24, 7, 0x12345678)],
         presets=string_world, globals=null_string_count,  # see String_FromSubstrDefault (0x41c4c6)
         # Dead: 0x41c434 caps a length above 0xFFFFFFFF; 0x41c445, 0x41c460
         # and 0x41c488 are the _Xran, erase-memmove and _Eos of the
         # self-assignment, whose length was just set to 0; 0x41c4f9 copies
         # from the static empty string when the source has no buffer but a
         # non-zero length (an inconsistent string).
         exempt_blocks=(0x0041c434, 0x0041c445, 0x0041c460, 0x0041c488, 0x0041c4f9)),
    Spec("CStaticText_SetFontType", 0x0041ca60, "thiscall", [anything], eax_mask=0),
]


# -- game_settings.cpp (session 53) -------------------------------------------------
SPECS += [
    Spec("GameSettings_StartGoods", 0x00412300, "fastcall", [scratch(0)], max_cases=200),
    Spec("GameSettings_NgoTimeout", 0x00437470, "fastcall", [scratch(0)], max_cases=200),
    Spec("DirkPlayer_Colour", 0x0049fec0, "fastcall", [scratch(0)], max_cases=200),
]


# -- GameSettings::MapName (game_settings.cpp, session 55) ---------------------
# ECX = the world as the settings object: its map name (+0x2c) any kind of
# string (common.string_fields: empty, consistent, odd, shared counts,
# frozen); the result a scratch string, sometimes the map name itself.
def map_name_settings(rng, pool, args):
    fields, _ = string_fields(rng, 0x2c, STRING_SELF_BUFFER)
    return fields


def name_null_string_count(rng, pool, args):
    """The count byte before the static empty string: a name with a length
    but no buffer is shared from there unless it is 0xfe or more."""
    return [(NULL_STRING_COUNT, rng.choice([0, 0, 1, 0xfe, 0xff]), 1)]


SPECS += [
    # Dead blocks: 0x436a8c (a length above 0xffffffff); when the result is
    # the map name itself, its fields were just cleared, so the length is 0:
    # 0x436a9d (std::_Xran for a position past it), 0x436ab8 and 0x436adf
    # (the erase of a non-empty tail).
    Spec("GameSettings_MapName", 0x00436a60, "thiscall",
         [lambda rng, pool: WORLD_BASE + 0x2c if rng.random() < 0.1 else STRING_RESULT_PTR],
         presets=map_name_settings, globals=name_null_string_count,
         exempt_blocks=(0x436a8c, 0x436a9d, 0x436ab8, 0x436adf)),
]


# -- GameSettings::PlayerSetup / SaveSetup (game_settings_players.cpp, session 55) --
# ECX = the world as the settings object; the player-setup vector at +0x58
# (vtable at emu.FAKE_VTABLE: slot 1 is the length notification), its data
# block at GS_SETUPS. The scoped lock (Win32::CLock ctor 0x60da00 / dtor
# 0x60da20) is probed: the lock object lives in the caller's frame, so ECX
# is not recorded ("stdcall"), only the critical section passed. The
# DirkPlayer members the vector code calls stay the original and are
# probed: the copy constructor 0x49eaf0 (records destination and source),
# the destructor 0x49ec80 (ours too, verified on its own) and, in SaveSetup,
# operator= 0x49edf0, whose effect copies the plain fields the saved values
# come from (+0x00..+0x18, +0x54..+0xbc) into the local copy; the local's
# constructor 0x49e8f0 and destructor run (empty strings, the vector at
# +0x38 from operator new).
GS_VECTOR = 0x58
GS_SETUPS = 0x20000          # world offset of the data block (lazily random elements)
GS_SETUP_BYTES = 0xcc
GS_STACK = (0x00200000, 0x00300000)  # emu.STACK_BASE, + STACK_SIZE


def _gs_stack(value):
    return "stack" if GS_STACK[0] <= value < GS_STACK[1] else value


def player_setup_vector(rng, pool, args):
    capacity = rng.choice([0, 0, 1, 2, 4, rng.getrandbits(32)])
    filled = rng.choice([0, 1, 2, -1, rng.randrange(5)])
    length = rng.choice([0, 0, 1, 2, 3, 5, 0x80000000 + rng.randrange(3), rng.getrandbits(32)])
    data = rng.choice([0, WORLD_BASE + GS_SETUPS])
    return [(GS_VECTOR, FAKE_VTABLE, 4), (GS_VECTOR + 8, data, 4), (GS_VECTOR + 0xc, capacity, 4),
            (GS_VECTOR + 0x10, filled & 0xFFFFFFFF, 4), (GS_VECTOR + 0x14, length, 4)]


def setup_index(rng, pool):
    return rng.choice([0, 1, 2, 4, -1, -3, rng.getrandbits(32)]) & 0xFFFFFFFF


GS_LOCK_CALLEES = {
    0x0060da00: (1, "stdcall", "probe"),   # Win32::CLock::CLock(cs)
    0x0060da20: (0, "stdcall", "probe"),   # Win32::CLock::~CLock
}
GS_ELEMENT_CALLEES = {
    0x0049eaf0: (1, "thiscall", "this"),   # DirkPlayer copy constructor
    0x0049ec80: (0, "thiscall", "probe"),  # DirkPlayer destructor
}


def _gs_assign(m, ecx, args, h):
    """Dirk::CPlayer::operator=(from) on the local copy: the plain fields."""
    from unicorn.x86_const import UC_X86_REG_ECX
    to = m.uc.reg_read(UC_X86_REG_ECX)
    for start, end in ((0x00, 0x18), (0x54, 0xbc)):
        m.guest_write(to + start, bytes(m.guest_read(args[0] + start, end - start)))
    return to


# Chunk 0x14's record byte +0xb and the records past the count, and chunk
# 0x1a's +0x22..+0x23, are the original's stack leftovers (ours writes 0):
# the recorded chunk bytes leave exactly those out (the in-process test
# GameSettings_SaveSetup_MatchesOriginal compares the same way, and its
# wrong-implementation check shows a changed record byte is caught).
def _gs_record_chunk(m, ecx, args):
    chunk_type, sub, buffer = args
    size = struct.unpack("<I", m.guest_read(buffer + 4, 4))[0]
    data = bytearray(m.guest_read(buffer, min(size, 0x400)))
    if chunk_type == 0x14:
        count = struct.unpack("<I", bytes(data[8:12]))[0]
        for r in range(20):
            at = 0xc + 0x18 * r
            if r < count:
                data[at + 0xb] = 0
            else:
                data[at:at + 0x18] = bytes(0x18)
    elif chunk_type == 0x1a:
        data[0x22:0x24] = b"\0\0"
    return (chunk_type, sub, bytes(data))


SAVE_SETUP_CALLEES = {
    0x0049edf0: (1, "stdcall", "probe", _gs_assign, lambda m, ecx, args: (args[0],)),  # operator=
    0x004a6540: (3, "stdcall", "probe", None, _gs_record_chunk),                    # CMapFile::WriteChunk
}


def save_setup_settings(rng, pool, args):
    count = rng.choice([0, 1, 2, 5, 8, 20, rng.randrange(21)])
    return [(GS_VECTOR, FAKE_VTABLE, 4), (GS_VECTOR + 8, WORLD_BASE + GS_SETUPS, 4),
            (GS_VECTOR + 0xc, count + rng.randrange(3), 4), (GS_VECTOR + 0x10, count, 4),
            (GS_VECTOR + 0x14, count, 4)]


# SaveSetup's inlined vector access runs only for indexes below the length
# (unsigned), so the growth of an empty vector (0x433520..0x43363b) is dead;
# the clamping of an out-of-range index (0x433518, 0x433642..0x43364c) needs
# a length of 0x80000001 or more (the signed range check), and such a loop
# would run 2^31 times. The same inlined code is covered by the
# GameSettings_PlayerSetup spec (our two functions share it).
SAVE_SETUP_DEAD_BLOCKS = (
    0x433518, 0x433520, 0x433539, 0x433545, 0x43354d, 0x433568, 0x433576, 0x433584, 0x4335a4, 0x4335b3,
    0x4335c8, 0x4335d1, 0x4335d3, 0x4335ed, 0x4335f1, 0x43361a, 0x43362d, 0x433632, 0x433642, 0x433646,
    0x43364a, 0x43364c)

SPECS += [
    # Dead block: 0x435315, the length clamp after the growth (the length is
    # 0 on that path).
    Spec("GameSettings_PlayerSetup", 0x004351e0, "thiscall", [setup_index], presets=player_setup_vector,
         callees={**GS_LOCK_CALLEES, **GS_ELEMENT_CALLEES}, virtuals={4: 1}, new_fails=0.1,
         new_fails_size=GS_SETUP_BYTES, exempt_blocks=(0x435315,)),
    Spec("GameSettings_SaveSetup", 0x00433490, "thiscall", [lambda rng, pool: WORLD_BASE + SCRATCH, anything,
                                                             anything],
         eax_mask=0, presets=save_setup_settings, callees=SAVE_SETUP_CALLEES, virtuals={4: 1},
         exempt_blocks=SAVE_SETUP_DEAD_BLOCKS),
]


# -- GameSettings::RandomMapSize / RandomMapSymmetry, DirkPlayer's
# deleting destructor (game_settings.cpp, session 55) -------------------------
# The settings object is the world; its map file (+0x84) a scratch pointer.
# CMapFile::GetChunk (verified) is probed: it returns chunk 5 (a lazily
# random scratch buffer) or 0; ReleaseChunk is probed. The destructor
# 0x49ec80 (verified) is probed in the deleting destructor.
GS_MAP_FILE = SCRATCH + 0x3000
GS_CHUNK5 = SCRATCH + 0x4000
GS_CHUNK_CALLEES = {
    0x004a60f0: (2, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + GS_CHUNK5),  # GetChunk
    0x004a6310: (2, "thiscall", "probe"),                                                # ReleaseChunk
}


def random_map_settings(rng, pool, args):
    return [(0x84, WORLD_BASE + GS_MAP_FILE, 4)]


SPECS += [
    Spec("GameSettings_RandomMapSize", 0x00436ff0, "thiscall", [], presets=random_map_settings,
         callees=GS_CHUNK_CALLEES),
    Spec("GameSettings_RandomMapSymmetry", 0x00437020, "thiscall", [], presets=random_map_settings,
         callees=GS_CHUNK_CALLEES),
    Spec("DirkPlayer_ScalarDeletingDestructor", 0x00437fc0, "thiscall", [below(4)],
         callees={0x0049ec80: (0, "thiscall", "probe")}),
]


# -- Dirk::CPlayer::CPlayer (game_settings_players.cpp, session 55) --
# The record is the world; the base vector constructor 0x462df0 (ours,
# verified) runs. ignore_bytes: the three allocator bytes are one
# uninitialized local byte of the original's frame (ours writes 0); the
# self-test pairs WrongDirkPlayerConstruct, which also writes the padding
# byte +0x19 next to the first.
SETUP_ALLOCATOR_BYTES = (0x18, 0x28, 0xbc)

SPECS += [
    Spec("DirkPlayer_Construct", 0x0049e8f0, "thiscall", [], ignore_bytes=SETUP_ALLOCATOR_BYTES,
         new_fails=0.1),
]
SELF_TEST += [
    Spec("WrongDirkPlayerConstruct", 0x0049e8f0, "thiscall", [], ignore_bytes=SETUP_ALLOCATOR_BYTES,
         max_cases=50),
]

# -- session 56 (wip/ai-agents): the credits' debug reports and timer (credits_debug.cpp) --
#
# Texts in scratch slots 0 / 1 (args point there); OutputDebugStringA is an
# API probe (records the text), sprintf runs. The timer at world +0 (ECX):
# its owner in scratch 2 with its vtable at emu.FAKE_VTABLE (slot 0: one
# stack argument).

CREDITS_WORDS = (b"", b"OutOfMemory", b"file klemmt(fehlt?)", b"E:/Siedler3/Credits/cmy_x.cpp", b"a%sb")


def credits_texts(rng, pool, args):
    fields = []
    for slot in (0, 1):
        text = rng.choice(CREDITS_WORDS) + b"\0"
        fields += [(SCRATCH + slot * SCRATCH_SLOT_BYTES + k, byte, 1) for k, byte in enumerate(text)]
    return fields


def credits_line(rng, pool):
    return rng.getrandbits(32) if rng.random() < 0.3 else rng.randrange(3000)


def credits_timer(rng, pool, args):
    interval = rng.randint(-3, 0) if rng.random() < 0.1 else rng.randint(1, 40)
    catch_up = 0 if rng.random() < 0.5 else rng.randint(1, 255)
    if catch_up and interval <= 0:
        interval = 1  # (the original would loop forever)
    now = args[0] if args else 0
    signed_now = now - (1 << 32) if now & 0x80000000 else now
    nxt = (signed_now + rng.randint(-200, 50)) & 0xFFFFFFFF
    return [(0, WORLD_BASE + SCRATCH + 2 * SCRATCH_SLOT_BYTES, 4), (4, interval & 0xFFFFFFFF, 4), (8, nxt, 4),
            (0xC, catch_up, 1), (0xD, 0 if rng.random() < 0.5 else rng.randint(1, 255), 1),
            (SCRATCH + 2 * SCRATCH_SLOT_BYTES, FAKE_VTABLE, 4)]


def credits_now(rng, pool):
    return rng.randint(-1000, 1000) & 0xFFFFFFFF


SPECS += [
    Spec("Credits_DebugPrint", 0x0059e6f0, "fastcall", [scratch(0)], eax_mask=0, presets=credits_texts),
    Spec("Credits_DebugPrintLine", 0x0059e700, "fastcall", [scratch(0)], eax_mask=0, presets=credits_texts),
    Spec("Credits_DebugPrint2", 0x0059e720, "fastcall", [scratch(0), scratch(1)], eax_mask=0,
         presets=credits_texts),
    Spec("Credits_DebugPrintFileLine", 0x0059e730, "fastcall", [scratch(0), credits_line], eax_mask=0,
         presets=credits_texts),
    Spec("Credits_ReportCaughtUnknown", 0x0059e760, "fastcall", [scratch(0), scratch(1), credits_line],
         eax_mask=0, presets=credits_texts),
    Spec("Credits_ReportCaughtException", 0x0059e790, "fastcall", [anything, scratch(0), scratch(1), credits_line],
         eax_mask=0, presets=credits_texts),
    Spec("Credits_ReportCreatingException", 0x0059e7d0, "fastcall", [scratch(0), scratch(1), credits_line],
         eax_mask=0, presets=credits_texts),
    Spec("cmy_impuls_Timer_Construct", 0x0059f210, "thiscall", [anything]),
    Spec("cmy_impuls_Timer_Fire", 0x0059f230, "thiscall", [credits_now], presets=credits_timer, virtuals={0: 1}),
    Spec("cmy_impuls_Timer_Update", 0x0059f250, "thiscall", [credits_now], eax_mask=0, presets=credits_timer,
         virtuals={0: 1}),
    Spec("cmy_impuls_Timer_Restart", 0x0059f2a0, "thiscall", [credits_now], presets=credits_timer),
    # round 13: the credits loader's FILE* holder (null a third of the time);
    # fclose is a probe (the CRT's, platform).
    Spec("Credits_FileHandle_Destroy", 0x0059fdf0, "thiscall", [],
         presets=lambda rng, pool, args: [(0, 0 if rng.random() < 0.3 else rng.getrandbits(32) | 1, 4)],
         callees={0x00621459: (1, "cdecl", "probe")}),
]


# -- Dirk::CTeam and the team/player comparisons (game_teams.cpp, session 56) --
# The team at world offset 0: its vectors' blocks in scratch slots 0 and 1
# (or none), filled -2..6; ~DirkPlayer probed.


def team_to_destroy(rng, pool, args):
    return [(0x8 + 8, rng.choice([0, WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH]), 4),
            (0x8 + 0x10, rng.randint(-2, 6) & 0xFFFFFFFF, 4),
            (0x24 + 8, rng.choice([0, WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES] * 2 + [0]), 4),
            (0x24 + 0x10, rng.randint(-2, 6) & 0xFFFFFFFF, 4)]


def equal_or_close_keys(offset):
    def presets(rng, pool, args):
        x = rng.getrandbits(32)
        y = rng.choice([x, x, (x + 1) & 0xFFFFFFFF, (x - 1) & 0xFFFFFFFF, rng.getrandbits(32), 0x80000000])
        return [(offset, x, 4), (SCRATCH + offset, y, 4)]
    return presets


SPECS += [
    Spec("CTeam_Construct", 0x004a0200, "thiscall", [], new_fails=0.2),
    Spec("CTeam_ConstructId", 0x004a02d0, "thiscall", [anything], new_fails=0.2),
    Spec("CTeam_Destroy", 0x004a04d0, "thiscall", [], presets=team_to_destroy,
         callees={0x0049ec80: (0, "thiscall", "probe")}, eax_mask=0),
    Spec("CTeam_Less", 0x004a05a0, "thiscall", [scratch(0)], presets=equal_or_close_keys(0)),
    Spec("DirkPlayer_Equal", 0x0049f100, "thiscall", [scratch(0)], presets=equal_or_close_keys(0x10)),
]


# -- small control members (ui_control_members.cpp, session 56) ------------
#
# `this` at MEMBER_THIS (world offset; the controls' own fields before it are
# lazily random), vbptrs at this + delta pointing at a vbtable in scratch
# slot 6 whose entry [1] keeps the virtual base near `this`. Every callee is
# probed (SetRect's rect argument recorded by its contents: it's a local of
# the caller).

MEMBER_THIS = SCRATCH + 4 * SCRATCH_SLOT_BYTES + 0x800
MEMBER_VBTABLE = SCRATCH + 6 * SCRATCH_SLOT_BYTES
MEMBER_CALLEES = {
    0x415af0: (3, "thiscall", "probe"), 0x4168c0: (0, "stdcall", "probe"), 0x5faaa0: (2, "thiscall", "probe"),
    0x413d70: (1, "thiscall", "probe"), 0x415c80: (5, "thiscall", "probe"), 0x418380: (5, "thiscall", "probe"),
    0x417ab0: (2, "thiscall", "probe"), 0x417be0: (1, "thiscall", "probe"),
    0x4156e0: (1, "thiscall", "probe", None, lambda m, ecx, args: (bytes(m.guest_read(args[0], 16)),)),
    0x41c3c0: (1, "thiscall", "probe"), 0x4180a0: (0, "thiscall", "probe"),
}


# ~CScreenElement's call of its container: CScreenGroup::RemoveChild.
ELEMENT_CONTAINER = {0x04: 1}
# The static controls' base constructor CStaticControl 0x41c3c0 (a real C++
# base class of ours) runs as code on both sides.
STATIC_CALLEES = {address: entry for address, entry in MEMBER_CALLEES.items() if address != 0x41c3c0}


def member_state(delta=None, fields=()):
    def presets(rng, pool, args):
        out = [(offset, value(rng) if callable(value) else value, size) for offset, value, size in fields]
        if delta is not None:
            out += [(MEMBER_THIS + delta, WORLD_BASE + MEMBER_VBTABLE, 4),
                    (MEMBER_VBTABLE + 4, (-delta + rng.randint(-0x40, 0x40)) & 0xFFFFFFFF, 4)]
        return out
    return presets


def member_vbptrs(*deltas):
    """Presets: vbptrs at this + delta, all pointing at the member vbtable
    (one displacement, so their bases sit at distinct places), plus the
    rect at MEMBER_A sometimes small (the up-down's halves round both
    ways)."""
    def presets(rng, pool, args):
        out = [(MEMBER_THIS + delta, WORLD_BASE + MEMBER_VBTABLE, 4) for delta in deltas]
        out.append((MEMBER_VBTABLE + 4, rng.randint(0x600, 0x700), 4))
        if rng.random() < 0.5:
            out += [(MEMBER_A + 4 * k, rng.randint(-9, 9) & 0xFFFFFFFF, 4) for k in range(4)]
        return out
    return presets


def member_spec(name, address, args, this=MEMBER_THIS, **kwargs):
    kwargs.setdefault("callees", MEMBER_CALLEES)
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + this), anything, *args], **kwargs)


MEMBER_A = SCRATCH + 4 * SCRATCH_SLOT_BYTES + 0x100   # a second object / a rect
MEMBER_B = SCRATCH + 4 * SCRATCH_SLOT_BYTES + 0x200
maybe_zero = lambda rng: rng.choice([0, rng.getrandbits(32)])  # noqa: E731


def words_move(rng, pool):
    return WORLD_BASE + MEMBER_A + 2 * rng.randrange(64)


SPECS += [
    member_spec("CControl_Draw", 0x004187d0, [anything, anything, anything], presets=member_state(-0x38)),
    # Only AL is defined in the original (the rest is the caller's EAX; both callers overwrite it).
    member_spec("CControl_SetEnabled", 0x00418810, [lambda rng, pool: rng.choice([0, 1, 0x100, rng.getrandbits(32)])],
                eax_mask=0xFF),
    member_spec("CControl_SetTooltipTextId", 0x00418330, [lambda rng, pool: maybe_zero(rng)],
                presets=member_state(4)),
    member_spec("CScreen_HasQueuedMessages", 0x00417f50, [],
                presets=member_state(fields=((MEMBER_THIS + 0x84, maybe_zero, 4),))),
    # 0x419b5f (the enabled branch) is listed as a function start, but is this function's code.
    member_spec("CEditControl_OnLButtonDown", 0x00419b30, [anything] * 5, cover_until=0x00419b7c,
                presets=member_state(-0x6c, ((MEMBER_THIS - 0x64, lambda rng: rng.choice([0, 1, 0x80]), 1),))),
    member_spec("CVScrollBar_OnMoved", 0x0041e9e0, [one_of(WORLD_BASE + MEMBER_A), anything]),
    member_spec("CDropdown_SetFlag1F", 0x00422490, [anything], presets=member_state(-0x668)),
    member_spec("CListView_GetHeaderHeight", 0x00424590, [], this=MEMBER_A,
                presets=member_state(fields=((MEMBER_A + 0x4f2, lambda rng: rng.choice([0, 1, 0xff]), 1),))),
    member_spec("CColumn_CopyConstruct", 0x004275a0, [one_of(WORLD_BASE + MEMBER_A)], this=MEMBER_B),
    # The assignments sometimes onto the source itself (which does nothing).
    Spec("CColumn_Assign", 0x00427600, "fastcall",
         [one_of(WORLD_BASE + MEMBER_A, WORLD_BASE + MEMBER_B), anything, one_of(WORLD_BASE + MEMBER_A)]),
    member_spec("CLine_CopyConstruct", 0x004277a0, [one_of(WORLD_BASE + MEMBER_A)], this=MEMBER_B),
    Spec("CLine_Assign", 0x00427800, "fastcall",
         [one_of(WORLD_BASE + MEMBER_A, WORLD_BASE + MEMBER_B), anything, one_of(WORLD_BASE + MEMBER_A)]),
    member_spec("CColumn_Equal", 0x00427830, [one_of(WORLD_BASE + MEMBER_B)], this=MEMBER_A,
                presets=lambda rng, pool, args: [(MEMBER_A, (x := rng.getrandbits(32)), 4),
                                                 (MEMBER_B, x if rng.random() < 0.5 else rng.getrandbits(32), 4)]),
    member_spec("CColumn_SetPosition", 0x00427650, [anything, anything, anything], this=MEMBER_A,
                presets=member_state(fields=((MEMBER_A + 0x1c, maybe_zero, 4),))),
    member_spec("CStaticImage_Construct", 0x0041d7a0, [one_of(WORLD_BASE + MEMBER_A), anything],
                callees=STATIC_CALLEES),
    member_spec("CStaticFrame_Construct", 0x0041d960, [one_of(WORLD_BASE + MEMBER_A), anything, anything],
                callees=STATIC_CALLEES),
    member_spec("CStaticColorIndexedFrame_Construct", 0x0041db90,
                [one_of(WORLD_BASE + MEMBER_A), anything, anything, anything], callees=STATIC_CALLEES),
    member_spec("CVScrollBar_OnResized", 0x0041e940, [one_of(WORLD_BASE + MEMBER_A), anything],
                presets=member_vbptrs(-0x238, -0x1b8)),
    member_spec("CDropdown_OnResized", 0x004224c0, [one_of(WORLD_BASE + MEMBER_A), anything],
                presets=member_vbptrs(-0x5b0, -0x520, -0x4a0)),
    member_spec("CUpDown_OnResized", 0x00422d90, [one_of(WORLD_BASE + MEMBER_A), anything],
                presets=member_vbptrs(-0x124, -0xa4)),
    # The text's buffer in MEMBER_B (count byte 0, 0xff or shared) or none.
    member_spec("CEditControl_Destroy", 0x00421f50, [],
                # ~CControl runs as code (no tooltip, no tooltip text).
                callees={address: entry for address, entry in MEMBER_CALLEES.items() if address != 0x4180a0},
                presets=member_state(fields=((MEMBER_THIS - 0x6c, WORLD_BASE + MEMBER_VBTABLE, 4),
                                             (MEMBER_VBTABLE + 4, lambda rng: 0x6c + 4 * rng.randrange(8), 4),
                                             (MEMBER_THIS - 0x20, lambda rng: rng.choice([0, WORLD_BASE + MEMBER_B + 2]), 4),
                                             (MEMBER_B + 1, lambda rng: rng.choice([0, 0xff, 1, 2, 0xfe]), 1),
                                             (MEMBER_THIS - 0x5c, 0, 4), (MEMBER_THIS - 0x58, 0, 4),
                                             (MEMBER_THIS - 0x54, 0, 4), (MEMBER_THIS - 0x50, 0, 4))), eax_mask=0),
    Spec("UI_MoveWords", 0x00418cf0, "fastcall",
         [lambda rng, pool: WORLD_BASE + MEMBER_A + 2 * rng.randrange(-20, 84), words_move,
          lambda rng, pool: rng.randrange(40)]),
]


# DirkPlayer(id) (session 56): the allocator bytes are the id's low byte.
SPECS += [
    Spec("DirkPlayer_ConstructId", 0x0049e9f0, "thiscall", [anything], new_fails=0.1),
]


# Dirk::CTeam::PlayerIds (session 56): the team at world offset 0, its int
# vector's block in scratch slot 0 (capacity 0..8 or not positive, filled
# -1..capacity), the result in scratch slot 5.
def team_ids_state(rng, pool, args):
    capacity = rng.choice([0x80000000, 0xFFFFFFFF] + list(range(9)))
    filled = rng.randint(-1, capacity if capacity <= 8 else 8)
    return [(8 + 8, WORLD_BASE + SCRATCH, 4), (8 + 0xc, capacity, 4), (8 + 0x10, filled & 0xFFFFFFFF, 4)]


SPECS += [Spec("CTeam_PlayerIds", 0x004a07b0, "thiscall", [scratch(5)], presets=team_ids_state, new_fails=0.1)]


# ~CStaticText (session 56): the label at world offset 0, its text at +0x28
# any kind of string (common.string_fields, buffer in scratch slot 0);
# ~CScreenElement 0x4156b0 (a real C++ base class of ours) runs as code: the
# label has no container or a fake one, whose RemoveChild is recorded.
def static_text_to_destroy(rng, pool, args):
    fields, _ = string_fields(rng, 0x28, SCRATCH)
    return fields + [(0x18, rng.choice([0, WORLD_BASE + MEMBER_A]), 4), (MEMBER_A, FAKE_VTABLE, 4)]


# Dead (DESTROY, see msvc6.py): the inlined ~string's _Eos after erase(0,
# npos) (_Grow(0) is false) and its release's decrement (_Split left the
# buffer unshared or frozen).
SPECS += [Spec("CStaticText_Destroy", 0x0041c580, "thiscall", [], presets=static_text_to_destroy,
               virtuals=ELEMENT_CONTAINER, exempt_blocks=(0x0041c61d, 0x0041c63f), eax_mask=0)]


# -- Dirk::CPlayer::Set, copy constructor, operator= (session 57) ----------
# Set: the record at world offset 0, its "initial" party and race (+0x70,
# +0x6c) often -1.
def setup_set_state(rng, pool, args):
    return [(at, rng.choice([0xFFFFFFFF, rng.getrandbits(32)]), 4) for at in (0x6c, 0x70)]


# Copy: `this` at world offset 0 (its strings' buffers in scratch slots
# 14..16), the source at scratch slot 10 (buffers in slots 11..13, the
# strings sometimes sharing `this`'s); std::string at +0x18 and +0xbc, the
# 16-bit string at +0x28. Both string assigns and the vector constructor
# 0x462df0 run (ours against the originals).
SETUP_COPY_FROM = SCRATCH + 10 * SCRATCH_SLOT_BYTES


def setup_copy_strings(rng, pool, args):
    fields, ptrs = [], {}
    for k, offset in enumerate((0x18, 0x28, 0xbc)):
        make = wstring_fields if offset == 0x28 else string_fields
        f, ptrs[offset] = make(rng, offset, SCRATCH + (14 + k) * SCRATCH_SLOT_BYTES)
        fields += f
    for k, offset in enumerate((0x18, 0x28, 0xbc)):
        make = wstring_fields if offset == 0x28 else string_fields
        f, _ = make(rng, SETUP_COPY_FROM + offset, SCRATCH + (11 + k) * SCRATCH_SLOT_BYTES, shared_ptr=ptrs[offset])
        fields += f
    return fields


def setup_copy_source(self_chance: float):
    def generate(rng, pool):
        return WORLD_BASE if rng.random() < self_chance else WORLD_BASE + SETUP_COPY_FROM
    return generate


SPECS += [
    Spec("DirkPlayer_Set", 0x0049f120, "thiscall", [anything] * 9, presets=setup_set_state),
    Spec("DirkPlayer_CopyConstruct", 0x0049eaf0, "thiscall", [setup_copy_source(0.0)],
         presets=setup_copy_strings, globals=null_string_count, new_fails=0.05),
    # Dead in the three inlined assigns: 0x49ee32, 0x49ef20, 0x49f038 (a
    # length above npos 0xffffffff) and 0x49ee3c, 0x49ef2a, 0x49f042 (the
    # member is its own source: `this` != from there).
    Spec("DirkPlayer_Assign", 0x0049edf0, "thiscall", [setup_copy_source(0.1)],
         presets=setup_copy_strings, globals=null_string_count,
         exempt_blocks=(0x0049ee32, 0x0049ee3c, 0x0049ef20, 0x0049ef2a, 0x0049f038, 0x0049f042)),
]


# -- The vectors of player setups and teams (game_settings_vectors.cpp, session 57) --
# The vector at world offset 0, its block at GV_BLOCK (lazily random
# elements); the element members are probed (verified on their own):
# copy constructors record destination and source.
GV_BLOCK = 0x10000
GV_VALUE = SCRATCH
GV_PLAYER_CALLEES = {
    0x0049eaf0: (1, "thiscall", "this"),   # DirkPlayer copy constructor
    0x0049edf0: (1, "thiscall", "this"),   # Dirk::CPlayer::operator=
    0x0049ec80: (0, "thiscall", "probe"),  # ~DirkPlayer
    0x00437fc0: (1, "thiscall", "probe"),  # DirkPlayer scalar deleting destructor
}
GV_TEAM_CALLEES = {
    0x004a03a0: (1, "thiscall", "this"),   # CTeam copy constructor
    0x004a05c0: (1, "thiscall", "this"),   # CTeam::operator=
    0x004a04d0: (0, "thiscall", "probe"),  # ~CTeam
    0x00414b90: (1, "thiscall", "probe"),  # CTeam scalar deleting destructor
}


def gv_vector_fields(at: int, block: int):
    def preset(rng, pool, args):
        capacity = rng.choice([0, 1, 2, 3, 5, rng.randrange(8)])
        filled = rng.choice([0, 1, 2, -1, rng.randrange(capacity + 1), capacity])
        length = rng.choice([capacity, capacity, rng.randrange(capacity + 1), rng.randrange(8)])
        data = rng.choice([0, WORLD_BASE + block, WORLD_BASE + block, WORLD_BASE + block])
        # Also steps that wrap the capacity around (to 0 or below the length).
        grow = rng.choice([0, 1, 2, 5, rng.getrandbits(32), 0xFFFFFFFF, (-capacity) & 0xFFFFFFFF])
        return [(at + 4, rng.getrandbits(32), 4), (at + 8, data, 4), (at + 0xc, capacity, 4),
                (at + 0x10, filled & 0xFFFFFFFF, 4), (at + 0x14, length, 4), (at + 0x18, grow, 4)]
    return preset


def gv_count(rng, pool):
    return rng.choice([0, 1, 2, 3, 4, 6, rng.randrange(10), 0x10000000 + rng.getrandbits(20)])


def gv_index(rng, pool):
    return rng.choice([0, 1, 2, 3, 5, -1, -2, rng.randrange(8), rng.getrandbits(32)]) & 0xFFFFFFFF


# CTeam at `at`: id, unk04, the id vector (ints at block) and the player
# vector (elements at block + 0x8000).
def gv_team(at: int, block: int, fake_ids_vtable: bool = False):
    ids = gv_vector_fields(at + 8, block)
    players = gv_vector_fields(at + 0x24, block + 0x8000)

    def preset(rng, pool, args):
        fields = [(at, rng.getrandbits(32), 4), (at + 4, rng.getrandbits(32), 4)]
        fields += ids(rng, pool, args) + players(rng, pool, args)
        if fake_ids_vtable:
            fields.append((at + 8, FAKE_VTABLE, 4))
        return fields
    return preset


def gv_both_teams(rng, pool, args):
    return gv_team(0, 0x10000)(rng, pool, args) + gv_team(SCRATCH, 0x30000)(rng, pool, args)


def gv_copy_source(rng, pool, args):
    return gv_vector_fields(SCRATCH, 0x30000)(rng, pool, args)


def gv_find_effect(machine, ecx, args, h):
    """The sorted vector's find (slot 3): writes an insert position (also
    out of range) to its third argument."""
    machine.guest_write(args[2], struct.pack("<i", (h % 10) - 2))


SPECS += [
    Spec("PlayerVector_Resize", 0x00437820, "thiscall", [gv_count], presets=gv_vector_fields(0, GV_BLOCK),
         callees=GV_PLAYER_CALLEES, new_fails=0.1),
    Spec("TeamVector_Resize", 0x00437d00, "thiscall", [gv_count], presets=gv_vector_fields(0, GV_BLOCK),
         callees=GV_TEAM_CALLEES, new_fails=0.1),
    Spec("PlayerVector_InsertAt", 0x004379e0, "thiscall", [gv_index, one_of(WORLD_BASE + GV_VALUE)],
         presets=gv_vector_fields(0, GV_BLOCK), callees=GV_PLAYER_CALLEES, new_fails=0.1),
    Spec("TeamVector_InsertAt", 0x00438090, "thiscall", [gv_index, one_of(WORLD_BASE + GV_VALUE)],
         presets=gv_vector_fields(0, GV_BLOCK), callees=GV_TEAM_CALLEES, new_fails=0.1),
    Spec("PlayerBareVector_CopyContents", 0x004a13d0, "thiscall", [one_of(WORLD_BASE + SCRATCH)],
         presets=gv_copy_source, callees=GV_PLAYER_CALLEES, new_fails=0.1, eax_mask=0, cover_until=0x004a14a0),
    Spec("CTeam_CopyConstruct", 0x004a03a0, "thiscall", [one_of(WORLD_BASE + SCRATCH)], presets=gv_both_teams,
         callees=GV_PLAYER_CALLEES, new_fails=0.1),
    Spec("CTeam_Assign", 0x004a05c0, "thiscall", [one_of(WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH, WORLD_BASE)],
         presets=gv_both_teams, callees=GV_PLAYER_CALLEES, new_fails=0.1),
    Spec("CTeam_AddPlayerId", 0x004a06d0, "thiscall", [anything], presets=gv_team(0, 0x10000, True),
         virtuals={0x0c: (3, {0: 4, 2: 4})}, virtual_effects={0x0c: gv_find_effect}, new_fails=0.1),
    Spec("DirkPlayer_LogSlot", 0x004a01c0, "thiscall", [],
         presets=lambda rng, pool, args: string_fields(rng, 0xbc, SCRATCH)[0]),
]


# -- CControl, CButton, CImageButton, the screen's message queue (button.cpp, screen.cpp, ..., session 57) --
#
# The object starts at world offset UICTL_OBJECT; its vbptr (+4) points at a
# vbtable in scratch slot 6 whose displacement puts the CScreenElement
# virtual base at the class's size or a little further (never inside the
# class's own fields: the vtable stores would overwrite them). Functors and
# the tooltip are fake objects (vtable emu.FAKE_VTABLE, slot 0 with one
# argument) in scratch slot 7. SetRect (rects recorded by contents),
# IsOffScreen and ShowTooltip (GDI) are probed; the constructors and
# destructors of the bases (real C++ classes of ours) run as code on both
# sides.

UICTL_OBJECT = 0x400
UICTL_VBTABLE = SCRATCH + 6 * SCRATCH_SLOT_BYTES
UICTL_FAKES = SCRATCH + 7 * SCRATCH_SLOT_BYTES
UICTL_RECT_PROBE = (1, "thiscall", "probe", None, lambda m, ecx, args: (bytes(m.guest_read(args[0], 16)),))
UICTL_CALLEES = {0x4156e0: UICTL_RECT_PROBE, 0x415840: (0, "thiscall", "probe"), 0x418550: (0, "thiscall", "probe"),
                 0x4183c0: (0, "thiscall", "probe"),
                 0x4168c0: (0, "stdcall", "probe"), 0x5faaa0: (2, "thiscall", lambda h: uictl_text(h)),
                 0x5fad20: (1, "thiscall", "probe")}
UICTL_TEXT = SCRATCH + 0x300  # TextAddress's text (random letters)


def uictl_text(h):
    return 0 if h % 4 == 0 else WORLD_BASE + UICTL_TEXT


# CStaticControl(rect) and CScreenElement(rect): real C++ base classes of
# ours, run as code on both sides in the static controls' specs.
STATIC_BASES = (0x41c3c0, 0x415660)


def uictl_callees(own):
    """The probed callees, without the function itself."""
    return {address: entry for address, entry in UICTL_CALLEES.items() if address != own}


def uictl_fake(k):
    return WORLD_BASE + UICTL_FAKES + 0x10 * k


def uictl_objects(size, fields=(), vbptr=UICTL_OBJECT + 4):
    """Presets: the vbtable (base at `size` from the object, +0..16) and the
    fake objects; `fields` (object offset, generator(rng, element), size),
    where element is the virtual base's world offset."""
    def presets(rng, pool, args):
        displacement = (UICTL_OBJECT + size) - vbptr + 4 * rng.randrange(5)
        element = vbptr + displacement
        out = [(vbptr, WORLD_BASE + UICTL_VBTABLE, 4), (UICTL_VBTABLE + 4, displacement & 0xFFFFFFFF, 4)]
        out += [(UICTL_FAKES + 0x10 * k, FAKE_VTABLE, 4) for k in range(3)]
        for offset, value, width in fields:
            out.append((UICTL_OBJECT + offset if offset is not None else element + 0x1d,
                        value(rng) & ((1 << (8 * width)) - 1), width))
        return out
    return presets


def uictl_rect(rng, pool):
    return rng.choice([0, 5, 0x7fffffff, 0x80000000, rng.randint(-50, 700) & 0xFFFFFFFF, rng.getrandbits(32)])


def uictl_most_derived(rng, pool):
    return rng.choice([0, 0, 1, 0x100, rng.getrandbits(32)])


def uictl_control_to_destroy(size, fields=(), string_at=None):
    """A control with a tooltip or none and any tooltip text; string_at: the
    offset of a derived class's own string."""
    base = uictl_objects(size, ((0x20, lambda rng: rng.choice([0, uictl_fake(0)]), 4), *fields))

    def presets(rng, pool, args):
        out = base(rng, pool, args) + string_fields(rng, UICTL_OBJECT + 0x10, SCRATCH)[0]
        if string_at is not None:
            out += string_fields(rng, UICTL_OBJECT + string_at, SCRATCH + SCRATCH_SLOT_BYTES)[0]
        return out
    return presets


def uictl_link(h):
    return 0 if h % 4 == 0 else WORLD_BASE + SCRATCH + 0x800


UICTL_OBJ = WORLD_BASE + UICTL_OBJECT
UICTL_ELEMENT = lambda size: one_of(UICTL_OBJ + size)  # noqa: E731  (this = the element part, no jitter: probes only)
UICTL_PRESSED_FIELDS = ((0x49, lambda rng: rng.choice([0, 1, 0x80]), 1),
                        (0x40, lambda rng: rng.choice([0, uictl_fake(2)]), 4))
UICTL_TIMER_FIELDS = ((None, lambda rng: rng.choice([0, 0, 1, 0x80]), 1),  # the element's mouse_inside
                      (0x20, lambda rng: rng.choice([0, 0, uictl_fake(0)]), 4),
                      (0x08, lambda rng: rng.choice([0, uictl_fake(1)]), 4))

SPECS += [
    Spec("CControl_Construct", 0x00417fe0, "fastcall",
         [one_of(UICTL_OBJ), anything] + [uictl_rect] * 4 + [uictl_most_derived],
         presets=uictl_objects(0x3c), callees=uictl_callees(0x00417fe0)),
    # Dead (as in CStaticText_Destroy): the inlined ~string's _Eos after
    # erase(0, npos) and its release's decrement.
    Spec("CControl_Destroy", 0x004180a0, "fastcall", [one_of(UICTL_OBJ + 0x3c), anything], eax_mask=0,
         presets=uictl_control_to_destroy(0x3c), virtuals={0: 1}, callees=uictl_callees(0x004180a0),
         exempt_blocks=(0x00418198, 0x004181b7)),
    # Exempt 0x41840d: the functor call for a null control (this == 0x3c),
    # whose fields would sit at address 0 (not a real control; ours keeps
    # the check).
    Spec("CControl_OnTimer", 0x004183c0, "fastcall", [one_of(UICTL_OBJ + 0x3c), anything], eax_mask=0xFF,
         presets=uictl_objects(0x3c, UICTL_TIMER_FIELDS), virtuals={0: 1}, callees=uictl_callees(0x004183c0),
         exempt_blocks=(0x0041840d,)),
    # The group part's element at object + 0x3c + 0x7c, its vbptr 0xb4 before.
    Spec("CGroupControl_OnTimer", 0x00429f10, "fastcall", [one_of(UICTL_OBJ + 0xb8), anything],
         presets=uictl_objects(0x100, vbptr=UICTL_OBJECT + 0xb8 - 0xb4), callees=uictl_callees(0x00429f10)),
    Spec("CButton_Construct", 0x0041a830, "fastcall",
         [one_of(UICTL_OBJ), anything] + [uictl_rect] * 4 + [anything, uictl_most_derived],
         presets=uictl_objects(0x50), callees=uictl_callees(0x0041a830)),
    Spec("CButton_Destroy", 0x0041a900, "fastcall", [one_of(UICTL_OBJ + 0x50), anything],
         presets=uictl_control_to_destroy(0x50, UICTL_PRESSED_FIELDS),
         virtuals={0: 1}, callees=uictl_callees(0x0041a900), eax_mask=0),
    Spec("CImageButton_Construct", 0x0041abe0, "fastcall",
         [one_of(UICTL_OBJ), anything, one_of(WORLD_BASE + SCRATCH + 0x100)] + [anything] * 5 + [uictl_most_derived],
         presets=uictl_objects(0x60), callees=uictl_callees(0x0041abe0)),
    # The list's allocator (+0x10): 0 (operator new, sometimes failing) or a
    # stand-in at 0x59f200 (an empty function; probed here) that hands out a
    # link in scratch or none.
    Spec("MsgConsoleList_NewLink", 0x00429900, "fastcall",
         [one_of(UICTL_OBJ), anything, one_of(WORLD_BASE + SCRATCH + 0x100)], new_fails=0.2,
         presets=lambda rng, pool, args: [(UICTL_OBJECT + 0x10, rng.choice([0, 0x59f200]), 4)],
         callees={0x59f200: (0, "thiscall", uictl_link)}),
    # NewLink gets the address of the by-value message (a stack slot):
    # recorded by its contents.
    Spec("CScreen_PostMessage", 0x00417fa0, "fastcall", [one_of(UICTL_OBJ + 0x1c), anything] + [anything] * 5,
         callees={0x429900: (1, "thiscall", uictl_link, None, lambda m, ecx, args: (bytes(m.guest_read(args[0], 20)),)),
                  0x60b430: (1, "thiscall", "probe")}),
]


# Session 57, second part: CScreenGroup, CTextButton, CStaticText (text id),
# CAnimatedButton (animated_button.cpp). TextAddress returns the text at
# UICTL_TEXT or null; CTextButton's string argument is a std::string at
# scratch + 0x400 (common.string_fields, buffer at scratch + 0x500).


def uictl_texts(size, string_at=None):
    base = uictl_objects(size)

    def presets(rng, pool, args):
        out = base(rng, pool, args)
        length = rng.choice([0, 1, rng.randrange(40)])
        out += [(UICTL_TEXT + i, rng.randint(1, 255), 1) for i in range(length)] + [(UICTL_TEXT + length, 0, 1)]
        if string_at is not None:
            fields, _ = string_fields(rng, string_at, SCRATCH + 0x500)
            out += fields
        return out
    return presets


def uictl_rect_ptr(rng, pool):
    return WORLD_BASE + SCRATCH + 0x100 + 4 * rng.randrange(4)


def uictl_sequence(rng, pool):
    return rng.choice([0xFFFFFFFF, 0, rng.randrange(300), rng.getrandbits(32)])


SPECS += [
    Spec("CScreenGroup_Construct", 0x00416c70, "fastcall", [one_of(UICTL_OBJ), anything, uictl_rect_ptr, uictl_most_derived],
         presets=uictl_objects(0x80), callees=uictl_callees(0x00416c70)),
    # Exempt: the inlined assign's "argument is this string" branch
    # (0x41b507..0x41b563; the argument would have to be the button's own
    # text member, which the constructor has only just cleared) and its
    # clamp of n to npos (0x41b500, n = the length can't exceed it). The
    # static empty string's count is varied (a null buffer then copies).
    Spec("CTextButton_Construct", 0x0041b470, "fastcall",
         [one_of(UICTL_OBJ), anything, uictl_rect_ptr, one_of(WORLD_BASE + SCRATCH + 0x400), anything, anything,
          uictl_most_derived],
         presets=uictl_texts(0x74, SCRATCH + 0x400), callees=uictl_callees(0x0041b470), globals=null_string_count,
         exempt_blocks=(0x0041b500, 0x0041b507, 0x0041b511, 0x0041b516, 0x0041b526, 0x0041b528, 0x0041b52c, 0x0041b554,
                        0x0041b55c)),
    # The text-id variants' dead blocks: the temporary's release by operator
    # delete (the member always shares the temporary's unshared buffer, so
    # the release only decrements) and the copy of "" (0x7a7868 is empty:
    # _Grow(0) is false).
    Spec("CTextButton_ConstructTextId", 0x0041b640, "fastcall",
         [one_of(UICTL_OBJ), anything, uictl_rect_ptr, anything, anything, anything, uictl_most_derived],
         presets=uictl_texts(0x74), callees=uictl_callees(0x0041b640), exempt_blocks=(0x0041b79f, 0x0041b7cd)),
    # Dead (as in CStaticText_Destroy): the inlined ~string's _Eos after
    # erase(0, npos) and its release's decrement.
    Spec("CTextButton_Destroy", 0x0042ab70, "fastcall", [one_of(UICTL_OBJ + 0x74), anything], eax_mask=0,
         presets=uictl_control_to_destroy(0x74, UICTL_PRESSED_FIELDS, string_at=0x5c), virtuals={0: 1},
         callees=uictl_callees(0x0042ab70),
         exempt_blocks=(0x0042ac0d, 0x0042ac2f)),
    Spec("CStaticText_ConstructTextId", 0x0041c680, "fastcall",
         [one_of(UICTL_OBJ), anything, uictl_rect_ptr, anything, lambda rng, pool: rng.choice([0, rng.getrandbits(32)])],
         presets=uictl_texts(0x44), callees=uictl_callees(0x0041c680),
         exempt_blocks=(0x0041c7a0, 0x0041c7ce)),
    Spec("CAnimatedButton_Construct", 0x0041b0a0, "fastcall",
         [one_of(UICTL_OBJ), anything, uictl_rect_ptr, anything, uictl_sequence, anything, anything, anything,
          uictl_most_derived],
         presets=uictl_objects(0x68), callees=uictl_callees(0x0041b0a0)),
]


def uictl_group_control(rng, pool, args):
    """CGroupControl: the control's vbptr (+4) and the group part's (+0x3c)
    share the vbtable, so the group's base lands 0x38 further."""
    return uictl_objects(0xb8)(rng, pool, args) + [(UICTL_OBJECT + 0x3c, WORLD_BASE + UICTL_VBTABLE, 4)]


SPECS += [
    Spec("CGroupControl_Construct", 0x0041a5a0, "fastcall",
         [one_of(UICTL_OBJ), anything] + [uictl_rect] * 4 + [uictl_most_derived],
         presets=uictl_group_control, callees=uictl_callees(0x0041a5a0)),
    Spec("CScreen_Construct", 0x00417d10, "fastcall", [one_of(UICTL_OBJ), anything, uictl_most_derived],
         presets=uictl_objects(0x98), callees=uictl_callees(0x00417d10)),
]


# CListView::Draw / FillBackground, the column vector's base_equivalent and
# WCListDelete (ui_control_members.cpp, session 57). The list view's vbptrs
# at this-0x598, -0xa4, -0x400 share the member vbtable; the rect callees
# are probed with their rects by contents; IntersectRects writes a result
# fixed by its inputs (so the callers' reads of it are compared).


def uictl_intersect(machine, ecx, args, h):
    a = [int.from_bytes(machine.guest_read(args[1] + 4 * k, 4), "little") for k in range(4)]
    b = [int.from_bytes(machine.guest_read(args[2] + 4 * k, 4), "little") for k in range(4)]
    out = [a[0] ^ b[1], (a[1] + b[0]) & 0xFFFFFFFF, (a[2] - b[3]) & 0xFFFFFFFF, a[3] ^ b[2]]
    machine.guest_write(args[0], b"".join(v.to_bytes(4, "little") for v in out))
    return args[0]


def uictl_rect_arg(index):
    return lambda m, ecx, args: tuple(bytes(m.guest_read(a, 16)) if i == index else a for i, a in enumerate(args))


LIST_VIEW_CALLEES = {
    0x415af0: (3, "thiscall", "probe"),
    0x415aa0: (2, "thiscall", "probe", None, uictl_rect_arg(1)),
    0x4156d0: (0, "thiscall", lambda h: WORLD_BASE + MEMBER_A + 0x40),
    0x415b20: (3, "thiscall", "probe", uictl_intersect,
               lambda m, ecx, args: (bytes(m.guest_read(args[1], 16)), bytes(m.guest_read(args[2], 16)))),
    0x417480: (3, "thiscall", "probe", None, uictl_rect_arg(1)),
    0x417460: (2, "thiscall", "probe"),
    0x5bf0c0: (5, "thiscall", "probe", None,
               lambda m, ecx, args: (bytes(m.guest_read(args[0], 16)), args[1], args[2], args[3],
                                     bytes(m.guest_read(args[4], 4)), bytes(m.guest_read(args[4] + 0x50, 4)))),
    0x427830: (1, "thiscall", "probe"),
}


def list_view_state(rng, pool, args):
    displacement = rng.randint(0x600, 0x700)
    out = [(MEMBER_THIS + d, WORLD_BASE + MEMBER_VBTABLE, 4) for d in (-0x598, -0xa4, -0x400)]
    out += [(MEMBER_VBTABLE + 4, displacement, 4),
            (MEMBER_THIS - 0x598 + displacement + 0x1f, rng.choice([0, 0, 1]), 1),
            (MEMBER_THIS - 0xaa, rng.choice([0, 1]), 1), (MEMBER_THIS - 0xac, rng.choice([0, 0x80]), 1)]
    return out


SPECS += [
    Spec("CListView_Draw", 0x004267c0, "fastcall",
         [one_of(WORLD_BASE + MEMBER_THIS), anything, anything, one_of(WORLD_BASE + MEMBER_A),
          one_of(WORLD_BASE + MEMBER_B)], presets=list_view_state, callees=LIST_VIEW_CALLEES),
    Spec("CListView_FillBackground", 0x004273f0, "fastcall",
         [one_of(WORLD_BASE + MEMBER_THIS), anything, anything, one_of(WORLD_BASE + MEMBER_A)],
         presets=list_view_state, callees=LIST_VIEW_CALLEES),
    Spec("CColumnVector_BaseEquivalent", 0x00427fc0, "stdcall", [one_of(WORLD_BASE + MEMBER_A), anything],
         callees=LIST_VIEW_CALLEES),
    Spec("WCIsvSListBase_ListDelete", 0x00428300, "stdcall", [one_of(0, WORLD_BASE + MEMBER_B, WORLD_BASE + MEMBER_B)],
         eax_mask=0),
]


# -- GameSettings::LoadSaveGame, SetupLocalPlayer and helpers (game_settings_load.cpp,
#    game_settings_local_player.cpp, the index checks in game_settings_vectors.cpp; session 58) --
# The settings object is the world (ECX = WORLD_BASE): teams at +0x3c,
# player setups at +0x58 (data block GS_SETUPS), net ids at +0x90; every
# vector's vtable is emu.FAKE_VTABLE (slot 1, offset 4: base_init_upto, the
# notification of an index check; slot 3, offset 0xc: the sorted find).
# Element copies, assignments and destructors are probed (verified on their
# own); a copy's source on the stack (a local of the function) is recorded
# as "stack".
GSL_TEAMS = 0x3c
GSL_PLAYERS = 0x58
GSL_NET_IDS = 0x90
GSL_TEAM_BLOCK = 0x28000
GSL_NET_BLOCK = 0x2c000


def gsl_stack_source(machine, ecx, args):
    return (_gs_stack(args[0]),)


GSL_ELEMENT_CALLEES = {
    0x0049eaf0: (1, "thiscall", "this", None, gsl_stack_source),  # DirkPlayer copy constructor
    0x0049edf0: (1, "thiscall", "this", None, gsl_stack_source),  # Dirk::CPlayer::operator=
    0x0049ec80: (0, "thiscall", "probe"),                         # ~DirkPlayer
    0x00437fc0: (1, "thiscall", "probe"),                         # DirkPlayer scalar deleting destructor
    0x004a03a0: (1, "thiscall", "this", None, gsl_stack_source),  # CTeam copy constructor
    0x004a05c0: (1, "thiscall", "this", None, gsl_stack_source),  # CTeam::operator=
    0x00414b90: (1, "thiscall", "probe"),                         # CTeam scalar deleting destructor
    0x004a04d0: (0, "thiscall", "probe"),                         # ~CTeam
}


def gsl_vector(at: int, block: int, empty_chance: float = 0.3):
    """A vector at world `at` with FAKE_VTABLE; mostly small, sometimes empty
    (the growth of the index checks)."""
    def preset(rng, pool, args):
        if rng.random() < empty_chance:
            capacity = rng.choice([0, 0, 1, 2])
            data = WORLD_BASE + block if capacity else rng.choice([0, WORLD_BASE + block])
            return [(at, FAKE_VTABLE, 4), (at + 8, data, 4), (at + 0xc, capacity, 4),
                    (at + 0x10, rng.choice([0, 0, 1, -1]) & 0xFFFFFFFF, 4), (at + 0x14, 0, 4),
                    (at + 0x18, rng.choice([0, 1, 5]), 4)]
        length = rng.choice([1, 1, 2, 3, 4, 6, rng.randrange(1, 9)])
        capacity = length + rng.choice([0, 0, 1, 3])
        return [(at, FAKE_VTABLE, 4), (at + 8, WORLD_BASE + block, 4), (at + 0xc, capacity, 4),
                (at + 0x10, length, 4), (at + 0x14, length, 4), (at + 0x18, rng.choice([1, 5]), 4)]
    return preset


def gsl_setup_values(rng, count: int = 10, clan_values=(0, 0, 1, 2, 3)):
    """Small types, parties, clans and net ids for the first setups of the
    player block (the rest of each setup stays lazily random)."""
    fields = []
    for i in range(count):
        at = GS_SETUPS + i * GS_SETUP_BYTES
        fields += [(at + 0x5c, rng.choice([0, 0, 1, 2, 3, rng.getrandbits(32)]), 4),
                   (at + 0x14, rng.choice([0, 1, 2, 3, rng.randrange(8)]), 4),
                   (at + 0xb8, rng.choice(clan_values), 4),
                   (at + 0x10, rng.choice([0xFFFFFFFF, 0, 1, 2, 3, 4, rng.randrange(10)]), 4)]
    return fields


def gsl_team_ids(rng, team_block: int, count: int = 6):
    """Each team's player-id vector (+8) with FAKE_VTABLE and a few small ids."""
    fields = []
    for t in range(count):
        at = team_block + t * 0x40
        ids = rng.choice([0, 1, 2, 3])
        block = 0x2e000 + t * 0x100
        fields += [(at + 8, FAKE_VTABLE, 4), (at + 0x10, WORLD_BASE + block, 4), (at + 0x14, ids + 1, 4),
                   (at + 0x18, ids, 4), (at + 0x1c, ids, 4), (at + 0x20, 5, 4)]
        fields += [(block + 4 * k, rng.randrange(8), 4) for k in range(ids)]
    return fields


def gsl_settings(rng, pool, args):
    fields = gsl_vector(GSL_TEAMS, GSL_TEAM_BLOCK)(rng, pool, args)
    fields += gsl_vector(GSL_PLAYERS, GS_SETUPS)(rng, pool, args)
    fields += gsl_vector(GSL_NET_IDS, GSL_NET_BLOCK)(rng, pool, args)
    fields += [(0x28, rng.choice([0, 1]), 1), (0x2b, rng.choice([0, 1]), 1),
               (0xac, rng.choice([0, 1, 2, 3, rng.getrandbits(32)]), 4)]
    fields += [(GSL_NET_BLOCK + 4 * k, rng.choice([0, 1, 2, 3, 4]), 4) for k in range(10)]
    fields += gsl_setup_values(rng) + gsl_team_ids(rng, GSL_TEAM_BLOCK)
    return fields


def gsl_clan(rng, pool):
    return rng.choice([0, 1, 2, 3, 4, rng.getrandbits(32)])


def gsl_net_player(rng, pool):
    return rng.choice([0, 0, WORLD_BASE + SCRATCH])


def gsl_player_setup_result(h):
    return WORLD_BASE + GS_SETUPS + (h % 6) * GS_SETUP_BYTES


GSL_PLAYER_SETUP_CALLEE = {0x004351e0: (1, "thiscall", gsl_player_setup_result)}  # g_gameSettings.PlayerSetup


def gsl_team(rng, pool, args):
    return gsl_team_ids(rng, 0, 1) + gsl_setup_values(rng, 6, (0, 0, 0, 1, 5, rng.getrandbits(32)))


def gsl_config(rng, pool, args):
    return [(0x158, rng.choice([0, 1, 2, 0xff]), 1)]


SETUP_LOCAL_CALLEES = {
    **GS_LOCK_CALLEES, **GSL_ELEMENT_CALLEES,
    0x00433a90: (1, "thiscall", "probe"),  # FindTeamForClan
    0x00433c80: (0, "thiscall", "probe"),  # LowestFreeNetId
    0x004a0e10: (1, "thiscall", "probe"),  # CTeam::CheckClans
    0x0049f360: (1, "thiscall", "probe"),  # Dirk::CPlayer::SetType
    0x0049f190: (4, "thiscall", "probe"),  # Dirk::CPlayer::AttachNetPlayer
    0x004a01c0: (0, "thiscall", "probe"),  # Dirk::CPlayer::LogSlot
}

SPECS += [
    Spec("DirkPlayer_Clan", 0x004a01b0, "thiscall", []),
    # Dead blocks: the length clamp after the growth (0x437995, 0x437e65): the
    # length is 0 on that path.
    Spec("PlayerVector_Index", 0x00437950, "thiscall", [gv_index], presets=gsl_vector(0, GV_BLOCK, 0.4),
         callees=GSL_ELEMENT_CALLEES, virtuals={4: 1}, new_fails=0.1, exempt_blocks=(0x437995,)),
    Spec("TeamVector_Index", 0x00437e20, "thiscall", [gv_index], presets=gsl_vector(0, GV_BLOCK, 0.4),
         callees=GSL_ELEMENT_CALLEES, virtuals={4: 1}, new_fails=0.1, exempt_blocks=(0x437e65,)),
    Spec("PlayerVector_ResizeClampLength", 0x00438070, "thiscall", [gv_count], presets=gv_vector_fields(0, GV_BLOCK),
         callees=GSL_ELEMENT_CALLEES, new_fails=0.1),
    # The team at world 0, its players' setups from the probed
    # g_gameSettings.PlayerSetup (one of the first setups of GS_SETUPS).
    # Dead blocks (these and FindTeamForClan's): the inlined index checks
    # inside loops that run only while the index is below the length; an
    # out-of-range index needs a length of 0x80000001 or more (the signed
    # check), and such a loop would run 2^31 times. The same check is
    # covered by PlayerVector_Index / TeamVector_Index / PtrVector_Index.
    Spec("CTeam_FirstClan", 0x004a0cd0, "thiscall", [], presets=gsl_team, callees=GSL_PLAYER_SETUP_CALLEE,
         virtuals={4: 1}, new_fails=0.1, exempt_blocks=(0x4a0d05, 0x4a0d0d, 0x4a0d22, 0x4a0d2a, 0x4a0d2f, 0x4a0d3f, 0x4a0d4a, 0x4a0d50, 0x4a0d52, 0x4a0d56, 0x4a0d5e, 0x4a0d66, 0x4a0d87, 0x4a0d9a, 0x4a0d9f, 0x4a0daf, 0x4a0db3, 0x4a0db7, 0x4a0db9)),
    Spec("CTeam_CheckClans", 0x004a0e10, "thiscall", [gsl_clan], presets=gsl_team, callees=GSL_PLAYER_SETUP_CALLEE,
         virtuals={4: 1}, new_fails=0.1, exempt_blocks=(0x4a0e47, 0x4a0e4f, 0x4a0e64, 0x4a0e6c, 0x4a0e71, 0x4a0e81, 0x4a0e8c, 0x4a0e92, 0x4a0e94, 0x4a0e98, 0x4a0ea0, 0x4a0ea8, 0x4a0ec9, 0x4a0edc, 0x4a0ee1, 0x4a0ef1, 0x4a0ef5, 0x4a0ef9, 0x4a0efb), eax_mask=0),
    Spec("GameSettings_FindTeamForClan", 0x00433a90, "thiscall", [gsl_clan], presets=gsl_settings,
         callees={**GSL_ELEMENT_CALLEES, 0x004a0cd0: (0, "thiscall", "probe")}, virtuals={4: 1}, new_fails=0.1,
         exempt_blocks=(0x433acd, 0x433ad1, 0x433ae6, 0x433af3, 0x433af7, 0x433b0b, 0x433b0f, 0x433b13, 0x433b15, 0x433b47, 0x433b4b, 0x433b60, 0x433b6d, 0x433b71, 0x433b85, 0x433b89, 0x433b8d, 0x433b8f, 0x433bf7, 0x433bfb, 0x433c15, 0x433c21, 0x433c26, 0x433c29, 0x433c39, 0x433c3d, 0x433c41, 0x433c45, 0x433c47)),
    # The settings' lock getters: AL (the rest of EAX is the lock's leftover).
    Spec("GameSettings_IsHost", 0x004318a0, "thiscall", [], callees=GS_LOCK_CALLEES, eax_mask=0xff),
    Spec("GameSettings_IsMultiplayer", 0x004318d0, "thiscall", [], callees=GS_LOCK_CALLEES, eax_mask=0xff),
    # Dead blocks: the second loop's inlined index check (as FirstClan's).
    Spec("GameSettings_LowestFreeNetId", 0x00433c80, "thiscall", [], presets=gsl_settings,
         callees={**GS_LOCK_CALLEES, **GSL_ELEMENT_CALLEES}, virtuals={4: 1}, new_fails=0.05,
         exempt_blocks=(0x433d7a, 0x433d7e, 0x433d98, 0x433da6, 0x433dac, 0x433db0, 0x433dc1, 0x433dc5, 0x433dc9,
                        0x433dcd, 0x433dcf)),
    # Dead blocks: the inlined index checks before AttachNetPlayer
    # (0x434034..0x434050, 0x4340b7..0x4340d7): SetType's access through
    # 0x437950 just before made the vector non-empty (or its growth failed,
    # and so does this one: operator new fails for the whole case), and the
    # slot is never negative; the LogSlot loop's inline growth
    # 0x434129..0x434248 (the loop runs only while the index is below the
    # length; see FirstClan).
    Spec("GameSettings_SetupLocalPlayer", 0x00433e50, "thiscall", [gsl_net_player, gsl_clan], presets=gsl_settings,
         callees=SETUP_LOCAL_CALLEES, virtuals={4: 1}, new_fails=0.1,
         exempt_blocks=(0x434034, 0x434039, 0x43403c, 0x434050, 0x4340b7, 0x4340bc, 0x4340bf, 0x4340d7, 0x434129,
                        0x434131, 0x43414a, 0x434152, 0x43415a, 0x434166, 0x43417d, 0x434193, 0x43419d, 0x4341ba,
                        0x4341c5, 0x4341d3, 0x4341dc, 0x4341de, 0x4341fa, 0x4341fe, 0x43421f, 0x434222, 0x43422a,
                        0x43423e, 0x434242, 0x434246, 0x434248), eax_mask=0),
]


# SetType / AttachNetPlayer on the setup at world 0: the std::string +0x18
# (buffer in scratch slot 14), the 16-bit string +0x28 (slot 15); the
# 16-bit text at 0x7a8248 they assign is set per case (empty in the image).
# The net player at scratch slot 0: its name, a std::string at +0xc (buffer
# in slot 1). IsHost, the host notification 0x49fea0, the net player's data
# read 0x49fbc0 and size 0x5c0f70 (network code) are probed, as is
# assign_cstr_or_empty 0x413d70 (verified; its text is the static "").
SETUP_WIDE_TEXT = 0x007a8248
GSL_NET_PLAYER = SCRATCH


def gsl_wide_text(rng, pool, args):
    n = rng.choice([0, 0, 1, 2, 5, 31, 32, rng.randrange(40)])
    chars = [rng.randint(1, 0xffff) for _ in range(n)] + [0]
    return [(SETUP_WIDE_TEXT + 2 * k, c, 2) for k, c in enumerate(chars)] + null_string_count(rng, pool, args)


def gsl_setup_state(rng, pool, args):
    fields, _ = string_fields(rng, 0x18, SCRATCH + 14 * SCRATCH_SLOT_BYTES)
    wide, _ = wstring_fields(rng, 0x28, SCRATCH + 15 * SCRATCH_SLOT_BYTES)
    name, _ = string_fields(rng, GSL_NET_PLAYER + 0xc, SCRATCH + 1 * SCRATCH_SLOT_BYTES)
    fields += wide + name
    fields += [(0x5c, rng.choice([0, 1, 1, 2, 3, rng.getrandbits(32)]), 4), (0x68, rng.choice([0, 1]), 1),
               (0x00, rng.choice([0, WORLD_BASE + GSL_NET_PLAYER, rng.getrandbits(32)]), 4)]
    return fields


def gsl_type(rng, pool):
    return rng.choice([0, 1, 2, 3, 4, rng.getrandbits(32)])


def gsl_attach_net_player(rng, pool):
    return rng.choice([0, 0, WORLD_BASE + GSL_NET_PLAYER, WORLD_BASE + GSL_NET_PLAYER])


SETUP_STATE_CALLEES = {
    0x004318a0: (0, "thiscall", "probe"),  # GameSettings::IsHost (on g_gameSettings)
    0x0049fea0: (0, "thiscall", "probe"),  # the host's notification (network)
    0x00413d70: (1, "thiscall", "this"),   # std::string::assign_cstr_or_empty
    0x0049fbc0: (0, "thiscall", "probe"),  # reads the net player's data (network)
    0x005c0f70: (0, "thiscall", "probe"),  # the net player's data size
}

SPECS += [
    # Dead block: std::_Xlen 0x49f3ac (a text of more than 0x7ffffffd characters).
    Spec("DirkPlayer_SetType", 0x0049f360, "thiscall", [gsl_type], presets=gsl_setup_state,
         globals=gsl_wide_text, callees=SETUP_STATE_CALLEES, eax_mask=0, exempt_blocks=(0x49f3ac,)),
    # Dead blocks: the name's length clamped to npos (0x49f258: npos is
    # 0xffffffff) and the self-assignment (0x49f262: the net player's name
    # is not the setup's own string).
    Spec("DirkPlayer_AttachNetPlayer", 0x0049f190, "thiscall",
         [anything, anything, gsl_attach_net_player, lambda rng, pool: rng.choice([0, 1, 0x100, 0x101])],
         presets=gsl_setup_state, globals=gsl_wide_text, callees=SETUP_STATE_CALLEES,
         exempt_blocks=(0x49f258, 0x49f262), eax_mask=0),
]


# LoadSaveGame: the CMapFile members are probed: the constructor (EAX =
# this; its vtable set to FAKE_VTABLE, slot 0 = the deleting destructor),
# Open, GetError (0 or negative), GetChunk (a chunk at a fixed world offset
# per type, or none), ReleaseChunk, Close; ThrowOutOfMemory and ThrowHResult
# end the run (the latter's string argument, a local, by its fields after
# the allocator byte). The vector members run (element copies probed); the
# CTeam and DirkPlayer constructors and destructors run;
# GameConfig's flag, Set, AddPlayerId, LogSlot and SetupLocalPlayer (each
# verified on its own) are probed.
GSL_CHUNK_AT = {0x00: 0x30000, 0x14: 0x31000, 0x1a: 0x32000, 0x1b: 0x33000, 0x1e: 0x34000}


def gsl_map_file_construct(machine, ecx, args, h):
    machine.guest_write(ecx, struct.pack("<I", FAKE_VTABLE))


def gsl_get_chunk(machine, ecx, args, h):
    at = GSL_CHUNK_AT.get(args[0])
    if at is None or h % 9 == 0:
        return 0
    return WORLD_BASE + at


def gsl_get_error(h):
    return (0, 0, 0, 0, 0xFFFFFFFF, 0x80004005)[h % 6]


def gsl_throw_hresult_record(machine, ecx, args):
    return (args[0], args[1], bytes(machine.guest_read(args[2] + 4, 12)))


LOAD_SAVE_CALLEES = {
    **GSL_ELEMENT_CALLEES,
    # The destructors also run on LoadSaveGame's locals (ECX on the stack):
    # recorded without ECX.
    0x0049ec80: (0, "stdcall", "probe"),                          # ~DirkPlayer
    0x004a04d0: (0, "stdcall", "probe"),                          # ~CTeam
    0x004a5a70: (1, "thiscall", "this", gsl_map_file_construct),  # Dirk::CMapFile::CMapFile
    0x004a5c80: (2, "thiscall", "probe"),                         # Open
    0x004a60d0: (0, "thiscall", gsl_get_error),                   # GetError
    0x004a60f0: (2, "thiscall", "probe", gsl_get_chunk),          # GetChunk
    0x004a6310: (2, "thiscall", "probe"),                         # ReleaseChunk
    0x004a5f40: (0, "thiscall", "probe"),                         # Close
    0x00610960: (1, "thiscall", "throw"),                         # Win32::ThrowOutOfMemory
    0x00611050: (3, "thiscall", "throw", None, gsl_throw_hresult_record),  # Win32::ThrowHResult
    0x00413bd0: (0, "thiscall", "probe"),                         # GameConfig::HasAmazons
    0x0049f120: (9, "thiscall", "probe"),                         # Dirk::CPlayer::Set
    0x004a06d0: (1, "thiscall", "probe"),                         # CTeam::AddPlayerId
    0x004a01c0: (0, "thiscall", "probe"),                         # Dirk::CPlayer::LogSlot
    0x00433e50: (2, "thiscall", "probe"),                         # SetupLocalPlayer
}


def gsl_load_settings(rng, pool, args):
    fields = gsl_vector(GSL_TEAMS, GSL_TEAM_BLOCK, 0.6)(rng, pool, args)
    fields += gsl_vector(GSL_PLAYERS, GS_SETUPS, 0.6)(rng, pool, args)
    fields += gsl_vector(GSL_NET_IDS, GSL_NET_BLOCK, 0.6)(rng, pool, args)
    for at in (GSL_TEAMS, GSL_PLAYERS, GSL_NET_IDS):  # nothing filled: Resize(0) frees only the block
        fields.append((at + 0x10, 0, 4))
        fields.append((at + 0x18, 5, 4))  # the game's growth step: with 0 the team loop never ends
    # The map name string (+0x2c): empty or a buffer in the world (a random
    # pointer could lead the original's refcount decrement into S3.EXE's
    # code, which the real game can't write).
    if rng.random() < 0.3:
        fields += [(0x2c + 4, 0, 4), (0x2c + 8, 0, 4), (0x2c + 0xc, 0, 4)]
    else:
        length = rng.randrange(40)
        fields += [(0x2c + 4, WORLD_BASE + 0x35001, 4), (0x2c + 8, length, 4),
                   (0x2c + 0xc, length + rng.randrange(40), 4), (0x35001 + length, 0, 1)]
    header = GSL_CHUNK_AT[0x00]
    name = rng.choice([0, 1, 5, 20, rng.randrange(60)])
    fields += [(header + 0x20 + k, rng.randint(1, 255), 1) for k in range(name)] + [(header + 0x20 + name, 0, 1)]
    players = GSL_CHUNK_AT[0x14]
    count = rng.choice([0, 1, 2, 3, 4, rng.randrange(9), rng.randrange(21), 0x80000000 | rng.getrandbits(8)])
    fields.append((players + 8, count, 4))
    for r in range(20):
        at = players + 0xc + 0x18 * r
        fields += [(at + 4, rng.randrange(8), 1), (at + 5, rng.choice([0, 1, 2, 3, rng.randrange(12)]), 1),
                   (at + 6, rng.choice([0, 0, 1, 2, 3, rng.randrange(12)]), 1),
                   (at + 7, rng.choice([0, 1, 2, 3, 4, rng.getrandbits(8)]), 1)]
    fields.append((GSL_CHUNK_AT[0x1e] + 8, rng.choice([0, 0, 1, 2]), 1))
    return fields


SPECS += [
    # Dead blocks (wip/logic-r4, after the first coverage run): the map name
    # from a null text 0x432c8b/0x432cab (the text lies inside chunk 0);
    # the cleanup after ThrowHResult 0x432f53..0x432fb3 (it never returns);
    # the index checks' out-of-range paths: teams 0x433193..0x4331e3 (the
    # party is below the length after the team loop), player setups
    # 0x433236..0x433281 and 0x4332ef..0x43332d (the setups were inserted
    # first, so the vector is not empty, and the slot is a byte, never
    # negative), net ids in the final loop 0x432d99..0x432ddb and
    # 0x4333e3..0x433441 (the loop runs only while the index is below the
    # length). LoadSaveGame was S3RE_HOOK_UNVERIFIED until this passed.
    Spec("GameSettings_LoadSaveGame", 0x00432b00, "thiscall",
         [lambda rng, pool: WORLD_BASE + SCRATCH, lambda rng, pool: rng.choice([0, 1, 0x100])],
         presets=gsl_load_settings, callees=LOAD_SAVE_CALLEES,
         # Only the map file's allocation fails (ThrowOutOfMemory): a failing
         # team insert makes the team loop run forever in both versions.
         virtuals={0: 1, 4: 1, 0x0c: (3, {0: 4, 2: 4})}, new_fails=0.05, new_fails_size=0x134,
         exempt_blocks=(0x432c8b, 0x432cab, 0x432d99, 0x432da1, 0x432dba, 0x432dc2, 0x432dc7, 0x432ddb,
                        0x432f53, 0x432f75, 0x432f77, 0x432f7b, 0x432fa5, 0x432faf, 0x432fb3,
                        0x433193, 0x433197, 0x4331b1, 0x4331bd, 0x4331c2, 0x4331c5, 0x4331d5, 0x4331d9,
                        0x4331dd, 0x4331e1, 0x4331e3, 0x433236, 0x43324b, 0x43325c, 0x433261, 0x433264,
                        0x433279, 0x433281, 0x4332ef, 0x433304, 0x433310, 0x433315, 0x433318, 0x433325,
                        0x43332d, 0x4333e3, 0x4333e9, 0x4333eb, 0x4333ef, 0x4333f7, 0x4333ff, 0x433420,
                        0x433423, 0x433437, 0x43343b, 0x43343f, 0x433441)),
]


# -- wip/ui-gdi: blits and GDI text of the UI controls (ui_gdi_members.cpp) --
# One region of the world for these specs (below SCRATCH): `this` of the
# member, the element its vbptr leads to, the vbtables, a parent element,
# the screen surface and its interface (FAKE_VTABLE: GetDC 0x44, ReleaseDC
# 0x68, the owner's restore 0x0c), the root screen (FAKE_VTABLE: AddChild
# 0x00; the control's element too: GetScreen 0x78), the rect argument and
# the tooltip text.
GDI_REGION = 0x1f40000
GDI_THIS = GDI_REGION + 0x1000
GDI_ELEMENT = GDI_REGION + 0x2000
GDI_PARENT = GDI_REGION + 0x2800
GDI_TABLE = GDI_REGION + 0x3000
GDI_SURFACE = GDI_REGION + 0x4000
GDI_IFACE = GDI_REGION + 0x4040
GDI_OWNER = GDI_REGION + 0x4080
GDI_SCREEN = GDI_REGION + 0x5000
GDI_SCREEN_ELEMENT = GDI_REGION + 0x5100
GDI_RECT = GDI_REGION + 0x6000
GDI_TEXT = GDI_REGION + 0x7000
GDI_RGB565 = (0xF800, 0x7E0, 0x1F)


def gdi_rect_value(rng):
    """Mostly an ordered rect on a screen, sometimes anything."""
    if rng.random() < 0.12:
        return [rng.getrandbits(32) for _ in range(4)]
    left, top = rng.randint(-20, 640), rng.randint(-20, 480)
    return [left & 0xFFFFFFFF, top & 0xFFFFFFFF, (left + rng.randint(-4, 300)) & 0xFFFFFFFF,
            (top + rng.randint(-4, 200)) & 0xFFFFFFFF]


def gdi_rect_fields(rng, offset):
    return [(offset + 4 * k, v, 4) for k, v in enumerate(gdi_rect_value(rng))]


def gdi_element_state(delta, client=None):
    """A FillBackground/Draw member: the vbptr at this + delta leading to
    the element (random flag1f, rect, parent null or set), the client rect
    at this + client, the rect argument."""
    def presets(rng, pool, args):
        out = [(GDI_THIS + delta, WORLD_BASE + GDI_TABLE, 4),
               (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS + delta)) & 0xFFFFFFFF, 4),
               (GDI_ELEMENT + 0x1f, rng.choice([0, 0, 1, 0x80]), 1),
               (GDI_ELEMENT + 0x18, rng.choice([0, WORLD_BASE + GDI_PARENT]), 4)]
        out += gdi_rect_fields(rng, GDI_ELEMENT + 8) + gdi_rect_fields(rng, GDI_RECT)
        if client is not None:
            out += gdi_rect_fields(rng, GDI_THIS + client)
        return out
    return presets


def gdi_progress_state(rng, pool, args):
    out = gdi_element_state(-0x108)(rng, pool, args)
    maximum = rng.choice([0, rng.randint(-5, 200), rng.randint(1, 200)])
    value = rng.randint(-10, 250)
    if rng.random() < 0.1:  # anything but INT_MIN / -1 (a divide fault in both)
        value, maximum = rng.getrandbits(32), rng.getrandbits(32) | 2
    return out + [(GDI_THIS - 0x8, maximum & 0xFFFFFFFF, 4), (GDI_THIS - 0xc, value & 0xFFFFFFFF, 4)]


def gdi_pixel_format(machine, ecx, args, h):
    """Dialog::PixelFormat(out): 8 dwords, half the time with the RGB565
    masks (sometimes one bit off)."""
    import struct
    words = [(h >> (k * 7)) & 0xFFFFFFFF for k in range(8)]
    if h & 1:
        words[4:7] = GDI_RGB565
        if (h >> 1) & 3 == 0:
            words[4 + (h >> 3) % 3] ^= 1 << ((h >> 5) & 31)
    machine.guest_write(args[0], struct.pack("<8I", *words))
    return args[0]


def gdi_rect_record(index):
    return lambda m, ecx, args: tuple(bytes(m.guest_read(a, 16)) if i == index else a for i, a in enumerate(args))


GDI_DRAW_CALLEES = {
    0x417460: (2, "thiscall", "probe", None, gdi_rect_record(1)),   # CScreenGroup::FillBackground
    0x417480: (3, "thiscall", "probe", None, gdi_rect_record(1)),   # CScreenGroup::Draw
    0x5bf0c0: (5, "thiscall", "probe", None,                         # CSurface::DDBlt
               lambda m, ecx, args: (bytes(m.guest_read(args[0], 16)), args[1], args[2], args[3],
                                     bytes(m.guest_read(args[4], 4)), bytes(m.guest_read(args[4] + 0x50, 4)))),
    0x5bf130: (5, "thiscall", "probe"),                              # CSurface::DDBltFast
    0x416880: (1, "stdcall", "probe", gdi_pixel_format, lambda m, ecx, args: ()),  # Dialog::PixelFormat
    # The CRT's __RTtypeid and type_info::operator== (CListBox's parent
    # check): recorded, typeid's result is what operator== gets in ECX.
    0x61f911: (1, "cdecl", lambda h: 0x7E000000 | (h & 0xFFF0)),
    0x61f00c: (1, "thiscall", "probe"),
}

SPECS += [
    Spec("CStaticSurface_Draw", 0x0041df40, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, anything, anything, anything],
         presets=lambda rng, pool, args: gdi_rect_fields(rng, GDI_THIS + 8), callees=GDI_DRAW_CALLEES),
    Spec("CTextView_FillBackground", 0x00421a20, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, anything, one_of(WORLD_BASE + GDI_RECT)],
         presets=gdi_element_state(-0x430, -0x44), callees=GDI_DRAW_CALLEES),
    Spec("CListBox_FillBackground", 0x00420340, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, anything, one_of(WORLD_BASE + GDI_RECT)],
         presets=gdi_element_state(-0x440, -0x48), callees=GDI_DRAW_CALLEES),
    Spec("CProgressBar_Draw", 0x004232f0, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, anything, one_of(WORLD_BASE + GDI_RECT), anything],
         presets=gdi_progress_state, callees=GDI_DRAW_CALLEES),
]


def gdi_tooltip_state(rng, pool, args):
    """The control at GDI_THIS: vbptr +4 -> its element (FAKE_VTABLE), a
    tooltip or none, the tooltip text, the mouse; the screen's element (its
    vbptr at +4) with a screen-sized rect; the surface and its interface."""
    out = [(GDI_THIS + 4, WORLD_BASE + GDI_TABLE, 4),
           (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS + 4)) & 0xFFFFFFFF, 4),
           (GDI_ELEMENT, FAKE_VTABLE, 4),
           (GDI_THIS + 0x20, rng.choice([0, 0, 0, 0, 0, rng.getrandbits(32) | 1]), 4),
           (GDI_SCREEN, FAKE_VTABLE, 4), (GDI_SCREEN + 4, WORLD_BASE + GDI_TABLE + 0x40, 4),
           (GDI_TABLE + 0x44, (GDI_SCREEN_ELEMENT - (GDI_SCREEN + 4)) & 0xFFFFFFFF, 4),
           (GDI_SURFACE + 8, WORLD_BASE + GDI_IFACE, 4), (GDI_SURFACE + 0xc, WORLD_BASE + GDI_OWNER, 4),
           (GDI_IFACE, FAKE_VTABLE, 4), (GDI_OWNER, FAKE_VTABLE, 4)]
    fields, _ = string_fields(rng, GDI_THIS + 0x10, GDI_TEXT)
    out += fields
    screen = [0, 0, rng.choice([640, 800, 1024]), rng.choice([480, 600, 768])]
    if rng.random() < 0.1:
        screen = [rng.getrandbits(32) for _ in range(4)]
    out += [(GDI_SCREEN_ELEMENT + 8 + 4 * k, v & 0xFFFFFFFF, 4) for k, v in enumerate(screen)]
    for offset, low, high in ((0x28, -20, 1100), (0x2c, -40, 800)):
        value = rng.getrandbits(32) if rng.random() < 0.1 else rng.randint(low, high) & 0xFFFFFFFF
        out.append((GDI_THIS + offset, value, 4))
    return out


def gdi_write_dc(machine, ecx, args, h):
    """IDirectDrawSurface::GetDC(iface, &dc): a device context."""
    import struct
    machine.guest_write(args[1], struct.pack("<I", 0xDC000000 | (h & 0xFFFF)))


SPECS += [
    # Exempt 0x41859c: the branch for a null "" literal (the compiler's
    # strlen guard on the constant 0x7a7868, never taken).
    Spec("CControl_ShowTooltip", 0x00418550, "fastcall", [one_of(WORLD_BASE + GDI_THIS), anything],
         presets=gdi_tooltip_state, new_fails=0.1, exempt_blocks=(0x0041859c,),
         virtuals={0x00: 1, 0x0c: 0, 0x78: (0, {}, {"returns": lambda h: WORLD_BASE + GDI_SCREEN}),
                   0x44: (2, {1: 0}, {"com": True, "returns": hresult_from}),
                   0x68: (2, {}, {"com": True, "returns": hresult_from})},
         virtual_effects={0x44: gdi_write_dc},
         callees={**EXCEPTION_CTORS,
                  0x416870: (0, "cdecl", lambda h: WORLD_BASE + GDI_SURFACE),      # Dialog::Surface
                  0x4168a0: (1, "stdcall", "probe"),                               # Dialog::Font
                  0x41c3e0: (3, "thiscall", "this", None, gdi_rect_record(0)),     # CStaticText::CStaticText
                  0x41ca60: (1, "thiscall", "probe"),                              # CStaticText::SetFontType
                  0x610960: (1, "thiscall", "throw")}, eax_mask=0),                            # Win32::ThrowOutOfMemory
]


# -- wip/ui-gdi: CButton, CVScrollBar, CDropdown members (ui_button_scroll.cpp).
# The object at BTN_OBJECT; its vbptr (+4) leads to its element (FAKE_VTABLE:
# Invalidate 0x1c, PostMessage 0x7c); functors and the dropdown's group use
# FAKE_VTABLE slot 0 (and RemoveChild 4). --
BTN_REGION = 0x1f50000
BTN_OBJECT = BTN_REGION + 0x400
BTN_TABLE = BTN_REGION + 0x2400
BTN_FUNCTORS = BTN_REGION + 0x2200
BTN_LIST_ELEMENT = BTN_REGION + 0x2600


def btn_small(rng):
    return rng.choice([0, 0, 1, rng.randint(2, 255)])


def btn_functor(rng):
    return rng.choice([0, WORLD_BASE + BTN_FUNCTORS, WORLD_BASE + BTN_FUNCTORS + 0x10])


def btn_common(element_offset):
    out = [(BTN_OBJECT + 4, WORLD_BASE + BTN_TABLE, 4),
           (BTN_TABLE + 4, (element_offset - 4) & 0xFFFFFFFF, 4),
           (BTN_OBJECT + element_offset, FAKE_VTABLE, 4),
           (BTN_FUNCTORS, FAKE_VTABLE, 4), (BTN_FUNCTORS + 0x10, FAKE_VTABLE, 4)]
    return out


def btn_button_state(commands):
    def presets(rng, pool, args):
        out = btn_common(0x50)
        out += [(BTN_OBJECT + 0x0c, btn_small(rng), 1), (BTN_OBJECT + 0x48, btn_small(rng), 1),
                (BTN_OBJECT + 0x49, btn_small(rng), 1), (BTN_OBJECT + 0x4a, btn_small(rng), 1),
                (BTN_OBJECT + 0x38, btn_functor(rng), 4), (BTN_OBJECT + 0x3c, btn_functor(rng), 4),
                (BTN_OBJECT + 0x40, btn_functor(rng), 4),
                (BTN_OBJECT + 0x44, rng.getrandbits(32) if commands and rng.random() < 0.6 else 0, 4)]
        return out
    return presets


def btn_scroll_state(rng, pool, args):
    out = btn_common(0x300)
    rng_range, page = rng.randint(0, 40), rng.randint(0, 12)
    position = rng.randint(-3, 40)
    if rng.random() < 0.1:
        rng_range, position = rng.getrandbits(32), rng.getrandbits(32)
    out += [(BTN_OBJECT + 0xb4, btn_functor(rng), 4), (BTN_OBJECT + 0x2e0, rng_range & 0xFFFFFFFF, 4),
            (BTN_OBJECT + 0x2e4, position & 0xFFFFFFFF, 4), (BTN_OBJECT + 0x2e8, page, 4)]
    return out


def btn_dropdown_state(rng, pool, args):
    out = btn_common(0x66c)
    out += [(BTN_OBJECT + 0x38, FAKE_VTABLE, 4),
            (BTN_OBJECT + 0x1cc, WORLD_BASE + BTN_TABLE + 0x10, 4),
            (BTN_TABLE + 0x14, (BTN_LIST_ELEMENT - (BTN_OBJECT + 0x1cc)) & 0xFFFFFFFF, 4),
            (BTN_OBJECT + 0x660, btn_small(rng), 1),
            (BTN_OBJECT + 0x664, rng.randint(-5, 300) & 0xFFFFFFFF, 4)]
    out += gdi_rect_fields(rng, BTN_OBJECT + 0x66c + 8)
    return out


def btn_open_dropdown(rng, pool, args):
    return [(0x7a8244, rng.choice([WORLD_BASE + BTN_OBJECT, 0, 0x12345678]), 4)]


def btn_small_arg(rng, pool):
    return rng.getrandbits(32) if rng.random() < 0.12 else rng.randint(-6, 45) & 0xFFFFFFFF


BTN_CALLEES = {
    0x4156e0: (1, "thiscall", "probe", None, lambda m, ecx, args: (bytes(m.guest_read(args[0], 16)),)),  # SetRect
    0x415bd0: (0, "thiscall", "probe"),   # CScreenElement::KillFocus
    0x417480: (3, "thiscall", "probe"),   # CScreenGroup::Draw
    0x418380: (5, "thiscall", "probe"),   # CControl::OnLButtonDown
    0x4184e0: (5, "thiscall", "probe"),   # CControl::OnMouseLeave
}
BTN_VIRTUALS_1 = {0x00: 1, 0x04: 1, 0x1c: 0}
BTN_VIRTUALS_2 = {0x00: 2, 0x1c: 0}
BTN_THIS = one_of(WORLD_BASE + BTN_OBJECT)
BTN_ELEMENT = one_of(WORLD_BASE + BTN_OBJECT + 0x50)
BTN_DROP_ELEMENT = one_of(WORLD_BASE + BTN_OBJECT + 0x66c)
# Exempt blocks below: the original's null-object branches (`this ? element
# : 0` with `this` the object itself, never null).

SPECS += [
    Spec("CButton_IsPressed", 0x0041a990, "fastcall", [BTN_THIS, anything], presets=btn_button_state(False),
         eax_mask=0xFF),
    # Exempt 0x41a9ee: the command message (its other 15 bytes are an
    # uninitialized local of the original's frame; compared in-process).
    Spec("CButton_Click", 0x0041a9b0, "fastcall", [BTN_THIS, anything], presets=btn_button_state(False),
         virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES, exempt_blocks=(0x0041a9ee, 0x0041a9d4)),
    Spec("CButton_SetChecked", 0x0041aa20, "fastcall", [BTN_THIS, anything, below(3)],
         presets=btn_button_state(False), virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES, eax_mask=0),
    Spec("CButton_KillFocus", 0x0041aa40, "fastcall", [BTN_ELEMENT, anything], presets=btn_button_state(False),
         virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES),
    Spec("CButton_OnLButtonDown", 0x0041aaa0, "fastcall", [BTN_ELEMENT, anything] + [anything] * 5,
         presets=btn_button_state(False), virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES, eax_mask=0xFF),
    Spec("CButton_OnLButtonUp", 0x0041ab10, "fastcall", [BTN_ELEMENT, anything] + [anything] * 5,
         presets=btn_button_state(False), virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES, eax_mask=0xFF),
    Spec("CButton_OnMouseLeave", 0x0041ab70, "fastcall", [BTN_ELEMENT, anything] + [anything] * 5,
         presets=btn_button_state(False), virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES, eax_mask=0xFF),
    Spec("CVScrollBar_ScrollBy", 0x0041e290, "fastcall", [BTN_THIS, anything, btn_small_arg],
         presets=btn_scroll_state, virtuals=BTN_VIRTUALS_2, exempt_blocks=(0x0041e2fa,)),
    # EAX: the caller's when the position doesn't change (every caller
    # overwrites it), so not compared.
    Spec("CVScrollBar_SetPosition", 0x0041e330, "fastcall", [BTN_THIS, anything, btn_small_arg],
         presets=btn_scroll_state, virtuals=BTN_VIRTUALS_2, eax_mask=0,
         exempt_blocks=(0x0041e353,)),
    Spec("CVScrollBar_SetRange", 0x0041e380, "fastcall",
         [BTN_THIS, anything, below(4), below(4), below(4)], presets=btn_scroll_state, virtuals=BTN_VIRTUALS_2,
         exempt_blocks=(0x0041e3ca,)),
    # GetPosition's body ends at 0x41e407; the button callback after it
    # (0x41e410) is not a listed function start.
    Spec("CVScrollBar_GetPosition", 0x0041e400, "fastcall", [BTN_THIS, anything], presets=btn_scroll_state,
         cover_until=0x0041e407),
    Spec("CDropdown_OnArrowClicked", 0x00422590, "fastcall", [BTN_THIS, anything, anything],
         presets=btn_dropdown_state, globals=btn_open_dropdown, virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES),
    Spec("CDropdown_OnFocusChanged", 0x00422770, "fastcall", [BTN_DROP_ELEMENT, anything, anything],
         presets=btn_dropdown_state, globals=btn_open_dropdown, virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES,
         eax_mask=0xFF),
    Spec("CDropdown_Draw", 0x004227d0, "fastcall", [BTN_DROP_ELEMENT, anything, anything, anything, anything],
         presets=btn_dropdown_state, globals=btn_open_dropdown, virtuals=BTN_VIRTUALS_1, callees=BTN_CALLEES),
]


# -- wip/menus-r5: CStaticText::SetText (ui_static_text.cpp), CUpDown --------
# (ui_updown.cpp)
#
# SetText: the label at world offset 0 (vtable = FAKE_VTABLE, Invalidate
# slot 0x1c probed), its text member at +0x28 (common.string_fields, buffer
# in scratch slot 0). The by-value argument's four dwords are the stack
# arguments: allocator, a buffer (none, its own in scratch slot 1, or the
# member's), length, capacity; the own buffer gets a count and a text of
# about the length.
SETTEXT_ARG_BUFFER = SCRATCH + SCRATCH_SLOT_BYTES


def settext_arg_ptr(rng, pool):
    return rng.choice([0, WORLD_BASE + SETTEXT_ARG_BUFFER + 1, WORLD_BASE + SETTEXT_ARG_BUFFER + 1,
                       WORLD_BASE + SCRATCH + 1])


def settext_length(rng, pool):
    return rng.choice([0, 1, 2, rng.randrange(40), rng.randrange(40)])


def settext_label(rng, pool, args):
    fields, ptr = string_fields(rng, 0x28, SCRATCH)
    out = [(0, FAKE_VTABLE, 4)] + fields
    if args[1] == WORLD_BASE + SCRATCH + 1 and ptr != args[1]:
        out += [(SCRATCH, rng.choice([0, 1, 0xff]), 1), (SCRATCH + 1, 0x41, 1), (SCRATCH + 2, 0, 1)]
    if args[1] == WORLD_BASE + SETTEXT_ARG_BUFFER + 1:
        length = args[2]
        text = length if rng.random() > 0.15 else rng.randrange(length + 4)
        out.append((SETTEXT_ARG_BUFFER, rng.choice([0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff]), 1))
        out += [(SETTEXT_ARG_BUFFER + 1 + i, rng.randint(1, 255), 1) for i in range(text)]
        out.append((SETTEXT_ARG_BUFFER + 1 + text, 0, 1))
    return out


def settext_capacity(rng, pool):
    return rng.choice([0, 31, 40, 63, rng.randrange(80)])


# CUpDown: the object at world offset 0x400 (UICTL_OBJECT); its vbtables in
# scratch slot 6 (UICTL_VBTABLE: the up-down's at +0, the up button's at +8,
# the down button's at +0x10), the listener a fake object in slot 7.
# OnButtonClicked's sender is one of the two buttons' usual elements (or a
# random place, from random displacements) or another element.
UD_OBJ = UICTL_OBJECT
UD_UP_ELEMENT = UD_OBJ + 0x300
UD_DOWN_ELEMENT = UD_OBJ + 0x380


def ud_number(rng, pool):
    return rng.choice([0, 1, 2, 5, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0x7FFFFFFE, rng.randrange(20),
                       rng.getrandbits(32)])


def ud_state(rng, pool, args):
    def number():
        return ud_number(rng, pool)
    lo = number()
    hi = (lo + rng.randrange(20)) & 0xFFFFFFFF if rng.random() < 0.5 else number()
    value = (lo + rng.randrange(20) - 2) & 0xFFFFFFFF if rng.random() < 0.5 else number()
    up = UD_UP_ELEMENT - (UD_OBJ + 0x100) if rng.random() < 0.8 else rng.randrange(0x400)
    down = UD_DOWN_ELEMENT - (UD_OBJ + 0x180) if rng.random() < 0.8 else rng.randrange(0x400)
    if rng.random() < 0.1:
        up = (UD_DOWN_ELEMENT - (UD_OBJ + 0x100)) & 0xFFFFFFFF  # both at the same element (up wins)
    return [(UD_OBJ + 4, WORLD_BASE + UICTL_VBTABLE, 4), (UICTL_VBTABLE + 4, 0x220 + 4 * rng.randrange(4), 4),
            (UD_OBJ + 0x100, WORLD_BASE + UICTL_VBTABLE + 8, 4), (UICTL_VBTABLE + 12, up, 4),
            (UD_OBJ + 0x180, WORLD_BASE + UICTL_VBTABLE + 16, 4), (UICTL_VBTABLE + 20, down, 4),
            (UD_OBJ + 0xb4, rng.choice([0, WORLD_BASE + UICTL_FAKES]), 4), (UICTL_FAKES, FAKE_VTABLE, 4),
            (UD_OBJ + 0x1fc, lo, 4), (UD_OBJ + 0x200, hi, 4), (UD_OBJ + 0x204, value, 4)]


def ud_sender(rng, pool):
    return rng.choice([WORLD_BASE + UD_UP_ELEMENT, WORLD_BASE + UD_DOWN_ELEMENT, WORLD_BASE + UD_UP_ELEMENT,
                       WORLD_BASE + UD_DOWN_ELEMENT, WORLD_BASE + UD_OBJ + 0x224])


def ud_settext_record(m, ecx, args):
    """SetText's argument without its allocator byte (stack garbage in the
    original), with its buffer's count byte and text."""
    ptr, length = args[1], args[2]
    contents = bytes(m.guest_read(ptr - 1, min(length, 40) + 2)) if ptr else b""
    return (ptr, length, args[3], contents)


UD_THIS = one_of(WORLD_BASE + UD_OBJ)
UD_SETVALUE_PROBE = {0x00422b90: (1, "thiscall", "probe")}

SPECS += [
    # Dead: 0x41c848 caps the length at npos (0xFFFFFFFF); 0x41c853..0x41c8a4
    # is assign()'s self-assignment branch (the argument is a copy on the
    # stack, never the member); 0x41c9bd the argument's ~string _Eos after
    # erase(0, npos) (_Grow(0) is false). The final _Tidy's decrement is in
    # 0x402170 (after the split the buffer is unshared or frozen).
    Spec("CStaticText_SetText", 0x0041c810, "thiscall",
         [anything, settext_arg_ptr, settext_length, settext_capacity], presets=settext_label,
         globals=null_string_count, virtuals={0x1c: 0},
         exempt_blocks=(0x0041c848, 0x0041c853, 0x0041c858, 0x0041c85d, 0x0041c86d, 0x0041c86f, 0x0041c873,
                        0x0041c89c, 0x0041c8a4, 0x0041c9bd), eax_mask=0),
    Spec("CUpDown_GetValue", 0x00422b80, "fastcall", [UD_THIS, anything], presets=ud_state),
    # UpdateText probed (its own spec). Dead: 0x422bd0, the listener call
    # for a null up-down (this == 0).
    Spec("CUpDown_SetValue", 0x00422b90, "fastcall", [UD_THIS, anything, ud_number], presets=ud_state,
         virtuals={0: 1}, callees={0x00422c20: (0, "thiscall", "probe")}, exempt_blocks=(0x00422bd0,), eax_mask=0),
    Spec("CUpDown_SetRange", 0x00422bf0, "fastcall", [UD_THIS, anything, ud_number, ud_number], presets=ud_state,
         callees=UD_SETVALUE_PROBE, eax_mask=0),
    # SetText probed, its argument recorded by contents. Dead: 0x422d19 and
    # 0x422d4a free the temporaries' buffer, which the argument still
    # shares (count 2, then 1: both releases only decrement).
    Spec("CUpDown_UpdateText", 0x00422c20, "fastcall", [UD_THIS, anything], presets=ud_state,
         callees={0x0041c810: (4, "thiscall", "probe", None, ud_settext_record)},
         exempt_blocks=(0x00422d19, 0x00422d4a), eax_mask=0),
    Spec("CUpDown_OnButtonClicked", 0x00422e50, "fastcall", [UD_THIS, anything, ud_sender], presets=ud_state,
         callees={**UD_SETVALUE_PROBE, 0x006119b0: (1, "thiscall", "throw")}, eax_mask=0),
]


# -- wip/menus-r5: ui_group_members.cpp ---------------------------------------
# Objects at UICTL_OBJECT (world 0x400), vbtables in UICTL_VBTABLE (one per
# 8 bytes), fake objects and vtables as in the specs above. The children
# vectors' find (slot 0xc) gets stack pointers: recorded by contents.
GM_VIRTUALS = {0: 1, 4: 1, 0xc: (3, {0: 4, 2: 4})}


def gm_vbptr(at, slot, displacement):
    return [(at, WORLD_BASE + UICTL_VBTABLE + 8 * slot, 4), (UICTL_VBTABLE + 8 * slot + 4, displacement & 0xFFFFFFFF, 4)]


def gm_group_to_destroy(rng, pool, args):
    return gm_vbptr(UICTL_OBJECT + 4, 0, 0x7c + 4 * rng.randrange(4)) + gm_group_lists(rng, UICTL_OBJECT)


def gm_group_lists(rng, obj):
    """The children and the three lists of the group at `obj`."""
    out = []
    data = rng.choice([0, WORLD_BASE + SCRATCH + 0x100, WORLD_BASE + SCRATCH + 0x100])
    length = 0 if data == 0 else rng.choice([0, 1, 2, 4, rng.randrange(6)])
    out += [(obj + 0xc + 8, data, 4), (obj + 0xc + 0xc, rng.choice([length, length + 1, 6]) if data else 0, 4),
            (obj + 0xc + 0x10, rng.randrange(-1, 6) & 0xFFFFFFFF, 4), (obj + 0xc + 0x14, length, 4)]
    for list_at in (0x34, 0x4c, 0x64):
        out.append((obj + list_at + 8, rng.choice([0, rng.getrandbits(32)]), 4))
    return out


def gm_remove_last_child(machine, ecx, args, h):
    """RemoveChild takes a child out: the vector's length - 1."""
    at = ecx + 0x20
    length = int.from_bytes(machine.guest_read(at, 4), "little")
    machine.guest_write(at, ((length - 1) & 0xFFFFFFFF).to_bytes(4, "little"))


def gm_group(rng, pool, args):
    obj = UICTL_OBJECT
    return [(obj, FAKE_VTABLE, 4), (obj + 0xc, FAKE_VTABLE, 4), (obj + 0x20, rng.choice([0, 1, 2]), 4)]


def gm_list_box(rng, pool, args):
    obj = UICTL_OBJECT
    visible = rng.choice([0, 1, 5, 9, rng.getrandbits(32)])
    count = rng.choice([visible, visible + 1, visible - 1, 0, rng.getrandbits(32)]) & 0xFFFFFFFF
    out = gm_vbptr(obj + 4, 0, 0x440 + 4 * rng.randrange(3)) + gm_vbptr(obj + 0xc4, 1, 0x200 + 4 * rng.randrange(3))
    out += [(obj + 0x38, FAKE_VTABLE, 4), (obj + 0x44, FAKE_VTABLE, 4), (obj + 0x58, rng.choice([0, 1, 2]), 4),
            (obj + 0x3f0, rng.choice([0, 1, 0x80]), 1), (obj + 0x3f1, rng.choice([0, 1, 0x80]), 1),
            (obj + 0x414, visible, 4), (obj + 0x434, count, 4),
            (obj + 0x3f4, rng.choice([1, 2, 13, 16, rng.randrange(1, 0x7FFFFFFF)]), 4)]
    return out


def gm_rect(rng, pool):
    return WORLD_BASE + SCRATCH + 0x200 + 16 * rng.randrange(4)


def gm_records(rng, pool, args):
    header = rng.choice([0, WORLD_BASE + SCRATCH + 0x300])
    cells = rng.choice([0, WORLD_BASE + SCRATCH + 0x400])
    displacement = 0x40 + 4 * rng.randrange(3)
    out = [(0x1c, header, 4), (0x10, cells, 4), (SCRATCH + 0x300, FAKE_VTABLE, 4)]
    out += gm_vbptr(SCRATCH + 0x404, 2, displacement) + [(SCRATCH + 0x404 + displacement, FAKE_VTABLE, 4)]
    return out


def gm_image_button(rng, pool, args):
    obj = UICTL_OBJECT
    displacement = 0x5c + 4 * rng.randrange(3)
    return gm_vbptr(obj + 4, 0, displacement) + [(obj + 4 + displacement, FAKE_VTABLE, 4),
                                                 (obj + 0x58, rng.choice([0xFFFFFFFF, 0, 0x2000a]), 4)]


def gm_dialog(rng, pool, args):
    obj = UICTL_OBJECT
    out = gm_vbptr(obj, 0, 0xc0 + 4 * rng.randrange(3))
    return out + [(obj + 0xc0 + 4 * k, FAKE_VTABLE, 4) for k in range(4)]


def gm_move_element(machine, ecx, args, h):
    """SetParent sometimes moves the dialog's element (its displacement + 4),
    to compare the re-read."""
    if h & 1:
        at = WORLD_BASE + UICTL_VBTABLE + 4
        displacement = int.from_bytes(machine.guest_read(at, 4), "little")
        machine.guest_write(at, (displacement + 4).to_bytes(4, "little"))


GM_OBJ = WORLD_BASE + UICTL_OBJECT

SPECS += [
    # The lists' clearAndDestroy / ~WCIsvListBase probed (their own specs;
    # the lists are random); RemoveChild 0x416fe0 probed, taking a child out.
    Spec("CScreenGroup_Destroy", 0x00416da0, "fastcall", [one_of(GM_OBJ + 0x80), anything],
         presets=gm_group_to_destroy,
         callees={0x00416fe0: (1, "thiscall", "probe", gm_remove_last_child),
                  0x0060b560: (0, "thiscall", "probe"), 0x0060b5a0: LIST_BASE_DESTROY}, eax_mask=0),
    Spec("CScreenGroup_ShowChild", 0x00417090, "fastcall", [one_of(GM_OBJ), anything, one_of(0, 1, 0x100, 0x80000000),
                                                            anything],
         presets=gm_group, virtuals=GM_VIRTUALS),
    # Dead: 0x41f561 and 0x41f5a6 (the scroll bar's element for a scroll bar
    # at address 0) and 0x41f629 (the same before AddChild). The body ends
    # at 0x41f6a1; 0x41f6b0 starts another member (not a listed start).
    Spec("CListBox_UpdateLayout", 0x0041f550, "fastcall", [one_of(GM_OBJ), anything], presets=gm_list_box,
         virtuals=GM_VIRTUALS, exempt_blocks=(0x0041f561, 0x0041f5a6, 0x0041f629), cover_until=0x0041f6a1),
    Spec("CListBox_Clear", 0x0041f1e0, "fastcall", [one_of(GM_OBJ), anything], presets=gm_list_box,
         callees={0x0040a580: (1, "thiscall", "probe"), 0x0041e380: (3, "thiscall", "probe"),
                  0x0041f550: (0, "thiscall", "probe")}),
    Spec("CListBox_OnResized", 0x004204d0, "fastcall", [one_of(GM_OBJ + 0x444), anything, gm_rect, anything],
         presets=gm_list_box, callees={0x0041f550: (0, "thiscall", "probe")}),
    Spec("CColumn_ConstructDefault", 0x004274a0, "thiscall", []),
    Spec("CLine_ConstructDefault", 0x004276b0, "thiscall", []),
    # EAX without a record is the caller's (unused).
    Spec("CColumn_Destroy", 0x004275e0, "thiscall", [], presets=gm_records, virtuals={0: 1}, eax_mask=0),
    Spec("CLine_Destroy", 0x004277d0, "thiscall", [], presets=gm_records, virtuals={0: 1}, eax_mask=0),
    Spec("CImageButton_OnMouseEnter", 0x0041acf0, "fastcall", [one_of(GM_OBJ + 0x60), anything] + [anything] * 5,
         presets=gm_image_button, virtuals={0x1c: 0}, callees={0x004184b0: (5, "thiscall", "probe")}),
    Spec("CImageButton_OnMouseLeave", 0x0041ad30, "fastcall", [one_of(GM_OBJ + 0x60), anything] + [anything] * 5,
         presets=gm_image_button, virtuals={0x1c: 0}, callees={0x0041ab70: (5, "thiscall", "probe")}),
    Spec("CDialog_SetParent", 0x00427d20, "fastcall", [one_of(GM_OBJ + 0xc0), anything, anything],
         presets=gm_dialog, virtuals={0xc: 1}, callees={0x004157d0: (1, "thiscall", "probe", gm_move_element)}),
]


# -- wip/menus-r5: ui_control_destructors.cpp ---------------------------------
# `this` at world 0x800: real C++ classes, the destructors of their bases and
# members run as code on both sides, what those call is probed; the strings
# they release from common.string_fields (buffers in scratch). The element's
# displacement is the whole object's. Dead in each: the base pointer's null
# check (an object at address 0xb8) and, in the inlined ~string, the _Eos
# after erase(0, npos) where it is a call (_Grow(0) is false).
CD_THIS = 0x800
CD_BASES_RUN = {0x00416fe0: (1, "thiscall", "probe", gm_remove_last_child),
                0x0060b560: (0, "thiscall", "probe"), 0x0060b5a0: LIST_BASE_DESTROY}


def cd_screen(rng, pool, args):
    group = CD_THIS - 0x98
    return gm_vbptr(group + 4, 0, 0x94) + gm_group_lists(rng, group) + \
        [(CD_THIS - 0x1c + 8, rng.choice([0, rng.getrandbits(32)]), 4)]


def cd_buffer(slot):
    """Where the buffer number `slot` lies: a scratch slot; from 100 on, for
    objects with many members, 0x200 bytes at a low world offset."""
    return SCRATCH + slot * SCRATCH_SLOT_BYTES if slot < 100 else 0x40000 + 0x200 * slot


def cd_string(rng, at, slot):
    """A string member at world `at`, its buffer number `slot` (cd_buffer)."""
    return string_fields(rng, at, cd_buffer(slot))[0]


# A complete control to destroy whose members are real C++ classes of ours,
# destroyed as code on both sides: number k takes vbtables 2 k and 2 k + 1,
# the fake objects 2 k (tooltip) and 2 k + 1 (state functor) and scratch slot
# 8 + k (the tooltip text).
def cd_control(rng, at, element, k):
    return gm_vbptr(at + 4, 2 * k, element - 4) + cd_string(rng, at + 0x10, 8 + k) + \
        [(at + 0x20, rng.choice([0, uictl_fake(2 * k)]), 4), (UICTL_FAKES + 0x20 * k, FAKE_VTABLE, 4),
         (UICTL_FAKES + 0x20 * k + 0x10, FAKE_VTABLE, 4)]


def cd_button(rng, at, k):
    """A CImageButton; no parent."""
    return cd_control(rng, at, 0x60, k) + \
        [(at + 0x49, rng.choice([0, 1, 0x80]), 1), (at + 0x40, rng.choice([0, uictl_fake(2 * k + 1)]), 4),
         (at + 0x60 + 0x18, 0, 4)]


def cd_label(rng, at, slot):
    """A CStaticText; no parent."""
    return cd_string(rng, at + 0x28, slot) + [(at + 0x18, 0, 4)]


def cd_group(rng, element, k=0, control=None):
    """The CGroupControl part of the control at `control` (default: the one
    under test, its element at CD_THIS; a member's element, destroyed with
    it, has no parent)."""
    parent = [] if control is None else [(control + element + 0x18, 0, 4)]
    if control is None:
        control = CD_THIS - element
    return parent + cd_control(rng, control, element, k) + gm_vbptr(control + 0x3c, 2 * k + 1, element - 0x3c) + \
        gm_group_lists(rng, control + 0x38)


def cd_group_control(rng, pool, args):
    return cd_group(rng, 0xb8)


def cd_dialog(rng, pool, args):
    return cd_group(rng, 0xc4)


def cd_scroll_bar_at(rng, bar, k=0):
    return cd_group(rng, 0x2f4, k, bar) + \
        [field for i in range(4) for field in cd_button(rng, bar + 0xb8 + 0x80 * i, k + 1 + i)]


def cd_scroll_bar(rng, pool, args):
    return cd_scroll_bar_at(rng, CD_THIS - 0x2f4)


def cd_text_view(rng, pool, args):
    view = CD_THIS - 0x434
    return cd_group(rng, 0x434) + cd_scroll_bar_at(rng, view + 0xc0, 1) + cd_string(rng, view + 0x410, 1)


CD_ITEMS = SCRATCH + 5 * SCRATCH_SLOT_BYTES  # a list box's item strings


def cd_list_box_at(rng, box, k=0):
    """A list box: no items or up to four (scratch slots 1..4), sometimes a
    negative count."""
    data, filled = (0, 0) if rng.random() < 0.2 else \
        (WORLD_BASE + CD_ITEMS, rng.choice([0, 1, 2, 4, 0x80000000 | rng.getrandbits(31)]))
    return cd_group(rng, 0x444, k, box) + cd_scroll_bar_at(rng, box + 0xc0, k + 1) + \
        [(box + 0x420 + 8, data, 4), (box + 0x420 + 0x10, filled, 4)] + \
        [field for i in range(4) for field in cd_string(rng, CD_ITEMS + 0x10 * i, 1 + i)]


def cd_list_box(rng, pool, args):
    return cd_list_box_at(rng, CD_THIS - 0x444)


def cd_dropdown_at(rng, dropdown, k=0, slot=18):
    """A drop-down list (nine controls: k .. k + 8; its field's text in scratch slot `slot`)."""
    text = SCRATCH + slot * SCRATCH_SLOT_BYTES + 0x200  # the field's wide text: count byte 1 before it
    return cd_group(rng, 0x66c, k, dropdown if k else None) + cd_control(rng, dropdown + 0xb8, 0x70, k + 1) + \
        [(text + 1, rng.choice([0, 0xff, 1, 2, 0xfe]), 1),
         (dropdown + 0xb8 + 0x50, rng.choice([0, WORLD_BASE + text + 2]), 4), (dropdown + 0xb8 + 0x70 + 0x18, 0, 4)] + \
        cd_button(rng, dropdown + 0x148, k + 2) + cd_list_box_at(rng, dropdown + 0x1c8, k + 3)


def cd_dropdown(rng, pool, args):
    return cd_dropdown_at(rng, CD_THIS - 0x66c)


def cd_progress_bar(rng, pool, args):
    return cd_group(rng, 0x10c) + cd_label(rng, CD_THIS - 0x10c + 0xb4, 1)


def cd_up_down_at(rng, spinner, k=0, slot=1):
    """An up-down (three controls: k .. k + 2; its text in scratch slot `slot`)."""
    return cd_group(rng, 0x224, k, spinner if k else None) + cd_label(rng, spinner + 0xb8, slot) + \
        cd_button(rng, spinner + 0xfc, k + 1) + cd_button(rng, spinner + 0x17c, k + 2)


def cd_up_down(rng, pool, args):
    return cd_up_down_at(rng, CD_THIS - 0x224)


CD_OBJ = one_of(WORLD_BASE + CD_THIS)

SPECS += [
    Spec("CGroupControl_Destroy", 0x0041e210, "fastcall", [CD_OBJ, anything], presets=cd_group_control, virtuals={0: 1},
         callees=CD_BASES_RUN, eax_mask=0),
    Spec("CDialog_Destroy", 0x0042a0a0, "fastcall", [CD_OBJ, anything], presets=cd_dialog, virtuals={0: 1},
         callees=CD_BASES_RUN, eax_mask=0),
    Spec("CScreen_Destroy", 0x0042a750, "fastcall", [CD_OBJ, anything], presets=cd_screen, callees=CD_BASES_RUN,
         eax_mask=0),
    Spec("CVScrollBar_Destroy", 0x0041f010, "fastcall", [CD_OBJ, anything], presets=cd_scroll_bar, virtuals={0: 1},
         callees=CD_BASES_RUN,
         exempt_blocks=(0x0041f0b4,), eax_mask=0),
    Spec("CProgressBar_Destroy", 0x00429c70, "fastcall", [CD_OBJ, anything], presets=cd_progress_bar,
         virtuals={0: 1}, callees=CD_BASES_RUN, exempt_blocks=(0x00429ced, 0x00429d2a), eax_mask=0),
    Spec("CUpDown_Destroy", 0x0042b100, "fastcall", [CD_OBJ, anything], presets=cd_up_down,
         virtuals={0: 1}, callees=CD_BASES_RUN, exempt_blocks=(0x0042b1ac, 0x0042b1e5), eax_mask=0),
    Spec("CTextView_Destroy", 0x0042a380, "fastcall", [CD_OBJ, anything], presets=cd_text_view,
         virtuals={0: 1}, callees=CD_BASES_RUN, exempt_blocks=(0x0042a3f6, 0x0042a491, 0x0042a4d4), eax_mask=0),
]


# -- wip/menus-r5: ui_text_getters.cpp -----------------------------------------
# The object at world offset 0, its member from string_fields /
# wstring_fields (buffer in scratch slot 0); the result object in scratch
# slot 1 at one of a few addresses (GetText's allocator byte is its low
# byte), its bytes lazily random.
def tg_text_view(rng, pool, args):
    fields, _ = string_fields(rng, 0x410, SCRATCH)
    return fields


def tg_edit(rng, pool, args):
    fields, _ = wstring_fields(rng, 0x4c, SCRATCH)
    return fields


def tg_result(rng, pool):
    return WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES + rng.choice([0, 4, 0x31, 0x80])


SPECS += [
    # Dead: 0x42078f caps the length at 0xFFFFFFFF; 0x420796..0x4207ea is
    # the self-assignment branch (the result is a new object).
    Spec("CTextView_GetText", 0x00420760, "fastcall", [one_of(WORLD_BASE), anything, tg_result],
         presets=tg_text_view, globals=null_string_count,
         exempt_blocks=(0x0042078f, 0x00420796, 0x004207a0, 0x004207a5, 0x004207b5, 0x004207b7, 0x004207bb,
                        0x004207e2, 0x004207ea)),
    # Dead: 0x418bef caps the length at npos (0xFFFFFFFF); 0x418bf5..0x418c44,
    # the self-assignment branch.
    Spec("CEditControl_GetTextW", 0x00418bc0, "fastcall", [one_of(WORLD_BASE), anything, tg_result],
         presets=tg_edit, globals=wstring_null_count,
         exempt_blocks=(0x00418bef, 0x00418bf5, 0x00418bfb, 0x00418c00, 0x00418c10, 0x00418c12, 0x00418c16, 0x00418c3c,
                        0x00418c44)),
]


# CEditControl::GetText (ui_text_getters.cpp): the object at world 0, its
# 16-bit text at +0x4c from framework's w2n_source pattern (moved to 0x4c);
# WideToNarrowString runs as original code in both (its own spec).
def eg_edit_text(rng, pool, args):
    return [(offset - 0x100 + 0x4c if offset < SCRATCH else offset, value, size)
            for offset, value, size in w2n_source(rng, pool, args)]


SPECS += [
    Spec("CEditControl_GetText", 0x00418a10, "fastcall", [one_of(WORLD_BASE), anything, tg_result],
         presets=eg_edit_text, globals=null_string_count, new_fails=0.05, callees=W2N_CALLEES,
         # Dead: the local's ~string: 0x418aed (_Eos after erase(0, npos))
         # and 0x418b0a/0x418b0e (the release's decrement: after the split
         # the buffer is unshared or frozen).
         exempt_blocks=(0x00418aed, 0x00418b0a, 0x00418b0e)),
]


# -- wip/dialog-r8 batch 1: small members of dialog.cpp (ui_dialog_setters.cpp)
#
# `this` at DLG_THIS (world offset; fields on both sides lazily random). An
# element part with the fake vtable sits at this (dlg_element) or behind a
# vbptr at this + delta (dlg_vb: vbtable in scratch slot 6, displacement
# 0x100). Every S3.EXE callee is probed (DLG_CALLEES); the allocator and
# the member-function pointer of NewLink / CFunctor2::Invoke point at
# trivial S3.EXE functions used as probe addresses (DLG_ALLOC_PROBE: 0
# arguments, ECX recorded; DLG_METHOD_PROBE: 2 arguments).
DLG_THIS = MEMBER_THIS
DLG_OTHER = MEMBER_A
DLG_LINKS = MEMBER_B
DLG_ALLOC_PROBE = 0x004289d0   # UI_sub_4289d0 (mov eax, 7FFFFFFDh; ret), not called by these functions
DLG_METHOD_PROBE = 0x0041abd0  # Win32::CMessageQueue::vf02 (ret 0Ch), not called by these functions


def dlg_pointer_or_null(h):
    return 0 if h % 4 == 0 else WORLD_BASE + DLG_LINKS + 4 * ((h >> 8) % 8)


def dlg_pointer(h):
    return WORLD_BASE + DLG_LINKS + 4 * ((h >> 8) % 8)


def dlg_check_result(h):
    return DDERR_SURFACELOST if h % 3 == 0 else hresult_from(h >> 2)


DLG_CALLEES = {
    0x416190: (2, "thiscall", "probe"), 0x4168c0: (0, "stdcall", "probe"), 0x5faaa0: (2, "thiscall", "probe"),
    0x413d70: (1, "thiscall", "probe"), 0x420eb0: (0, "thiscall", "probe"), 0x41e330: (1, "thiscall", "probe"),
    0x418810: (1, "thiscall", "probe"), 0x425b50: (0, "thiscall", "probe"), 0x4242a0: (1, "thiscall", "probe"),
    0x4243b0: (1, "thiscall", "probe"), 0x4252c0: (0, "thiscall", "probe"), 0x4258f0: (0, "thiscall", "probe"),
    0x60bab0: (1, "thiscall", dlg_pointer_or_null), 0x60bbe0: (1, "thiscall", dlg_pointer),
    0x429a80: (1, "thiscall", "probe"), 0x429b50: (1, "thiscall", "probe"),
    0x5bf2e0: (2, "thiscall", dlg_check_result), 0x6119b0: (1, "thiscall", "throw"),
    DLG_ALLOC_PROBE: (0, "thiscall", dlg_pointer_or_null), DLG_METHOD_PROBE: (2, "thiscall", "probe"),
}
DLG_VIRTUALS = {0x00: 1, 0x1c: 0, 0x7c: 5}


def dlg_vb(delta, at=DLG_THIS, displacement=0x100):
    """A vbptr at `at` + delta whose virtual base (with the fake vtable) is
    `displacement` bytes after it."""
    return [(at + delta, WORLD_BASE + MEMBER_VBTABLE, 4), (MEMBER_VBTABLE + 4, displacement, 4),
            (at + delta + displacement, FAKE_VTABLE, 4)]


def dlg_presets(*parts):
    """Presets from fixed lists and callables (rng -> list)."""
    def presets(rng, pool, args):
        out = []
        for part in parts:
            out += part(rng) if callable(part) else part
        return out
    return presets


def dlg_spec(name, address, args, presets=None, **kwargs):
    kwargs.setdefault("callees", DLG_CALLEES)
    kwargs.setdefault("virtuals", DLG_VIRTUALS)
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + DLG_THIS), anything, *args],
                presets=presets, **kwargs)


def dlg_small_or_any(rng, pool):
    return rng.choice([0, 1, 2, 3, rng.getrandbits(32)])


def dlg_count(offset):
    return lambda rng: [(DLG_THIS + offset, rng.randint(-2, 5) & 0xFFFFFFFF, 4)]


def dlg_field_choice(offset, *values):
    return lambda rng: [(DLG_THIS + offset, rng.choice(values), 4)]


DLG_ELEMENT = [(DLG_THIS, FAKE_VTABLE, 4)]
DLG_PARENT = [WORLD_BASE + DLG_OTHER] * 3 + [0]

SPECS += [
    dlg_spec("CScreen_GetScreen", 0x00417f90, []),
    dlg_spec("CButton_IsChecked", 0x0041a9a0, [], eax_mask=0xFF),
    dlg_spec("CStaticSurface_GetSurface", 0x0041df30, []),
    dlg_spec("CListBox_GetItems", 0x0041f240, []),
    dlg_spec("CListBox_GetSelection", 0x0041f3a0, []),
    dlg_spec("CListView_GetFullyVisibleLineCount", 0x00424570, []),
    dlg_spec("CListView_GetLineCount", 0x00424580, []),
    dlg_spec("CListView_GetDefaultLineHeight", 0x004245b0, []),
    dlg_spec("CImageButton_SetGfxFile", 0x0041acb0, [anything]),
    dlg_spec("CStaticText_SetFormat", 0x0041ca50, [anything]),
    dlg_spec("CColumn_SetTooltipTextId", 0x004276a0, [anything]),
    dlg_spec("CDialog_SetDefaultButton", 0x00427920, [anything]),
    dlg_spec("CDialog_SetCancelButton", 0x00427930, [anything]),
    dlg_spec("CStaticText_SetHighlight", 0x0041ca20, [anything], presets=dlg_presets(DLG_ELEMENT)),
    dlg_spec("CStaticText_SetColor", 0x0041ca30, [anything], presets=dlg_presets(DLG_ELEMENT)),
    dlg_spec("CStaticImage_SetImage", 0x0041d7c0, [anything], presets=dlg_presets(DLG_ELEMENT)),
    dlg_spec("CStaticFrame_SetFrame", 0x0041d9c0, [anything, anything], presets=dlg_presets(DLG_ELEMENT)),
    dlg_spec("CStaticColorIndexedFrame_SetFrame", 0x0041dbc0, [anything] * 3, presets=dlg_presets(DLG_ELEMENT)),
    dlg_spec("CImageButton_SetImages", 0x0041acc0, [anything] * 4, presets=dlg_presets(dlg_vb(4))),
    dlg_spec("CTextButton_SetStyle", 0x0041b960, [anything], presets=dlg_presets(dlg_vb(4))),
    dlg_spec("CEditControl_OnFocusChanged", 0x00419b10, [anything], presets=dlg_presets(dlg_vb(-0x6c))),
    dlg_spec("CScreen_InitDialogs", 0x00417f30, [anything, anything], presets=dlg_presets(dlg_vb(4))),
    dlg_spec("CTextView_SetMaxLines", 0x00420d40, [dlg_small_or_any],
             presets=dlg_presets(dlg_field_choice(0x420, 0, 1, 2, 3))),
    dlg_spec("CTextView_Clear", 0x00420730, []),
    dlg_spec("CTextView_ScrollTo", 0x00420d60, [anything], presets=dlg_presets(dlg_vb(4))),
    dlg_spec("CListView_ScrollTo", 0x00425110, [anything], presets=dlg_presets(dlg_vb(4))),
    dlg_spec("CStaticText_SetTextId", 0x0041c9f0, [anything], presets=dlg_presets(DLG_ELEMENT)),
    dlg_spec("CDropdown_SetEnabled", 0x00422460, [dlg_small_or_any],
             presets=dlg_presets([(DLG_THIS + 0x1c8, FAKE_VTABLE, 4)])),
    # 0x41a57d passes a null `this` to the functor: dead, `this` was just
    # dereferenced (+0x3c).
    dlg_spec("CEditControl_NotifyRejectedChar", 0x0041a570, [], exempt_blocks=(0x0041a57d,),
             presets=dlg_presets(dlg_vb(4), dlg_field_choice(0x3c, 0, WORLD_BASE + DLG_OTHER),
                                 [(DLG_OTHER, FAKE_VTABLE, 4)])),
    # The bound object at DLG_OTHER: its vbptr (+4) -> a vbtable with small
    # entries; the method a probe; the vbtable index 0 or 4.
    dlg_spec("CFunctor2_Invoke", 0x004281a0, [anything, anything],
             presets=dlg_presets(lambda rng: [
                 (DLG_THIS + 4, WORLD_BASE + DLG_OTHER, 4), (DLG_OTHER + 4, WORLD_BASE + MEMBER_VBTABLE, 4),
                 (MEMBER_VBTABLE, rng.randint(-0x80, 0x80) & 0xFFFFFFFF, 4),
                 (MEMBER_VBTABLE + 4, rng.randint(-0x80, 0x80) & 0xFFFFFFFF, 4),
                 (DLG_THIS + 8, DLG_METHOD_PROBE, 4), (DLG_THIS + 0xc, rng.randint(-0x40, 0x40) & 0xFFFFFFFF, 4),
                 (DLG_THIS + 0x10, rng.choice([0, 4]), 4)])),
    dlg_spec("CListView_OnResized", 0x004268c0, [anything, anything]),
    dlg_spec("CListView_Clear", 0x00423a20, [], presets=dlg_presets(dlg_count(0xdc), dlg_count(0xf8))),
    dlg_spec("CListView_RemoveAllLines", 0x00423a70, [], presets=dlg_presets(dlg_count(0xf8))),
    # 0x424e92: base_insert failed (only out of memory; find just failed, so
    # no duplicate): reads address 0.
    dlg_spec("CListView_GetCell", 0x00424e60, [anything, anything], exempt_blocks=(0x00424e92,)),
    dlg_spec("WCSkipListBase_insert", 0x00428180, [anything]),
    dlg_spec("WCValOrderedVector_CColumn_resize", 0x00429940, [dlg_small_or_any],
             presets=dlg_presets(dlg_field_choice(0x14, 0, 1, 2, 3, 4, 5))),
    dlg_spec("WCValOrderedVector_CLine_resize", 0x00429960, [dlg_small_or_any],
             presets=dlg_presets(dlg_field_choice(0x14, 0, 1, 2, 3, 4, 5))),
    dlg_spec("WCValSList_bool_NewLink", 0x004298d0, [one_of(WORLD_BASE + DLG_OTHER, WORLD_BASE + DLG_OTHER + 3)],
             presets=dlg_presets(dlg_field_choice(0x10, 0, DLG_ALLOC_PROBE)), new_fails=0.3),
    Spec("DirectX_CSurface_DDGetDC", 0x00419ae0, "thiscall", [anything], presets=surface_objects,
         virtuals={0x44: (2, {}, {"com": True, "returns": hresult_from})}, callees=DLG_CALLEES),
    Spec("CScreenElement_ReleaseDC", 0x00416080, "fastcall", [anything, anything, one_of(WORLD_BASE), anything],
         presets=surface_objects, virtuals={0x68: (2, {}, {"com": True, "returns": hresult_from})},
         callees=DLG_CALLEES),
    dlg_spec("CScreenElement_PostMessage", 0x004160f0, [anything] * 5,
             presets=dlg_presets(dlg_vb(4, at=DLG_OTHER), dlg_field_choice(0x18, *DLG_PARENT))),
]


# -- wip/dialog-r8 batch 2: list selection and cell getters
# (ui_list_selection.cpp), the screen queue and PopModal (ui_screen_queue.cpp).
# Same objects as batch 1. The selection fields small, -1 or near the top
# line, sometimes huge (the end of the visible range wraps). The vector's
# find (slot 3) writes the index through its third argument (a stack local,
# recorded by its contents). The queue links (from get(0), DLG_LINKS) hold
# 0 or one of two elements with the fake vtable (their low bytes 0 and 1,
# for the bool list).
DLG_LIST_CALLEES = dict(DLG_CALLEES)
DLG_LIST_CALLEES.update({0x61f9f0: (5, "cdecl", "probe"), 0x426f60: (1, "thiscall", "probe"),
                         0x425110: (1, "thiscall", "probe"), 0x420d60: (1, "thiscall", "probe"),
                         0x417f50: (0, "thiscall", "probe"),
                         0x60b500: (1, "thiscall", dlg_pointer_or_null), 0x415850: (5, "thiscall", "probe")})
DLG_SELECT_CALLEES = dict(DLG_LIST_CALLEES)
DLG_SELECT_CALLEES[0x41f3b0] = (2, "thiscall", "probe")  # CListBox::SetSelection (not for its own spec)
DLG_QUEUE_CALLEES = dict(DLG_LIST_CALLEES)
DLG_QUEUE_CALLEES[0x60b500] = (1, "thiscall", dlg_pointer)
DLG_FOCUS = [0, WORLD_BASE + DLG_OTHER, WORLD_BASE + DLG_OTHER + 0x101]


def dlg_selection(selection, top, visible):
    def part(rng):
        t = rng.getrandbits(32) if rng.random() < 0.1 else rng.randint(-3, 8)
        v = rng.getrandbits(32) if rng.random() < 0.1 else rng.randint(-2, 5)
        s = -1 if rng.random() < 0.15 else rng.getrandbits(32) if rng.random() < 0.1 else t + rng.randint(-4, 8)
        return [(DLG_THIS + top, t & 0xFFFFFFFF, 4), (DLG_THIS + visible, v & 0xFFFFFFFF, 4),
                (DLG_THIS + selection, s & 0xFFFFFFFF, 4)]
    return part


def dlg_find_index(machine, ecx, args, h):
    machine.guest_write(args[2], ((h >> 16) % 5).to_bytes(4, "little"))


def dlg_flag_byte(rng, pool):
    return rng.choice([0, 1, 0x100, rng.getrandbits(32)])


def dlg_focus_links(rng):
    return [(DLG_LINKS + 4 * k, rng.choice(DLG_FOCUS), 4) for k in range(10)] + \
           [(DLG_OTHER, FAKE_VTABLE, 4), (DLG_OTHER + 0x101, FAKE_VTABLE, 4)]


SPECS += [
    *[dlg_spec(name, address, [dlg_small_or_any, dlg_small_or_any], callees=DLG_LIST_CALLEES)
      for name, address in (("CListView_GetCellEdit", 0x00424eb0), ("CListView_GetCellStaticText", 0x00424f10),
                            ("CListView_GetCellImageButton", 0x00424f70), ("CListView_GetCellStaticFrame", 0x00424fd0),
                            ("CListView_GetCellUpDown", 0x00425030))],
    dlg_spec("CListView_SelectLine", 0x00425090, [dlg_small_or_any, dlg_flag_byte], callees=DLG_LIST_CALLEES,
             presets=dlg_presets(dlg_vb(4), dlg_selection(0x194, 0x190, 0x188))),
    # The list box takes the selection from its argument (stored first).
    dlg_spec("CListBox_SetSelection", 0x0041f3b0,
             [lambda rng, pool: rng.choice([0xFFFFFFFF, rng.getrandbits(32)] + list(range(-4, 10))) & 0xFFFFFFFF,
              dlg_flag_byte], callees=DLG_LIST_CALLEES,
             presets=dlg_presets(dlg_vb(4), lambda rng: [(DLG_THIS + 0x410, rng.choice([0, 1, 3, 0x7FFFFFFF]), 4),
                                                         (DLG_THIS + 0x414, rng.choice([0, 1, 2, 3, 5, 0x7FFFFFFF]), 4)])),
    dlg_spec("CListBox_SelectString", 0x0041f4f0, [anything, dlg_flag_byte], callees=DLG_SELECT_CALLEES,
             virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: dlg_find_index},
             presets=dlg_presets([(DLG_THIS + 0x420, FAKE_VTABLE, 4)], dlg_field_choice(0x434, 0, 0, 1, 3))),
    # 0x417e12: HasQueuedMessages was true but the queue had no link: an
    # uninitialized message would be dispatched (can't happen).
    dlg_spec("CScreen_ProcessQueuedMessage", 0x00417df0, [], callees=DLG_QUEUE_CALLEES, exempt_blocks=(0x00417e12,),
             virtuals={0x04: 1}, presets=dlg_presets(dlg_vb(4), [(DLG_THIS + 0x7c, FAKE_VTABLE, 4)])),
    dlg_spec("CScreen_OnMessage", 0x00417e70, [anything] * 5, callees=DLG_LIST_CALLEES, virtuals={0x04: 1},
             presets=dlg_presets(dlg_vb(-0x94), [(DLG_THIS - 0x1c, FAKE_VTABLE, 4)])),
    dlg_spec("CScreenGroup_PopModal", 0x00417a30, [anything], callees=DLG_LIST_CALLEES, virtuals={0x04: 1, 0x0c: 1},
             presets=dlg_presets([(DLG_THIS + o, FAKE_VTABLE, 4) for o in (0, 0x34, 0x4c, 0x64)], dlg_focus_links)),
]


# -- wip/dialog-r8 batch 3: CListView cell setters by column and the scroll
# bar layout (ui_list_view_cells.cpp). The column vector at this + 0xc8
# (fake vtable; its data in scratch, column types 5..8; capacity and length
# small, often 0); the line count small. UpdateScrollBar: the element and
# the bar's element through vbptrs +4 / +0x19c (one vbtable, displacement
# 0x100); the counts and the top line small or huge. SetRect's rect is a
# stack local: recorded by its contents.
DLG_COLUMNS = SCRATCH + 7 * SCRATCH_SLOT_BYTES
DLG_CELL_CALLEES = dict(DLG_LIST_CALLEES)
DLG_CELL_CALLEES.update({0x422bf0: (2, "thiscall", "probe"), 0x422b90: (1, "thiscall", "probe"),
                         0x423160: (2, "thiscall", "probe"), 0x4276a0: (1, "thiscall", "probe"),
                         0x418330: (1, "thiscall", "probe"), 0x41e380: (3, "thiscall", "probe"),
                         0x4156e0: (1, "thiscall", "probe", None, lambda m, ecx, args: (bytes(m.guest_read(args[0], 16)),)),
                         0x417090: (2, "thiscall", "probe")})
DLG_SCROLL_CALLEES = dict(DLG_CELL_CALLEES)
del DLG_SCROLL_CALLEES[0x425b50]  # UpdateScrollBar itself
# Dead: the inlined operator[] clamps the length to 1 after growing an
# empty vector (its length is 0 there, and the bare resize leaves it).
DLG_CLAMP_DEAD = {0x00424c70: (0x00424cc2,), 0x00424d70: (0x00424dc2,), 0x00423fe0: (0x00424037,)}


def dlg_columns(rng):
    out = [(DLG_THIS + 0xc8, FAKE_VTABLE, 4), (DLG_THIS + 0xc8 + 8, WORLD_BASE + DLG_COLUMNS, 4),
           (DLG_THIS + 0xc8 + 0xc, rng.choice([0, 0, 1, 3, 8]), 4),
           (DLG_THIS + 0xc8 + 0x14, rng.choice([0, 0, 1, 2, 5, 8]), 4),
           (DLG_THIS + 0xf8, rng.randrange(5), 4)]
    out += [(DLG_COLUMNS + 0x20 * k + 4, rng.randint(5, 8), 4) for k in range(8)]
    return out


def dlg_column_index(rng, pool):
    return rng.getrandbits(32) if rng.random() < 0.1 else rng.randint(-2, 9) & 0xFFFFFFFF


def dlg_scroll_counts(rng):
    def count():
        return rng.getrandbits(32) if rng.random() < 0.1 else rng.randrange(12)
    top = rng.getrandbits(32) if rng.random() < 0.1 else rng.randint(-2, 3) & 0xFFFFFFFF
    return [(DLG_THIS + 0xf8, count(), 4), (DLG_THIS + 0x18c, count(), 4), (DLG_THIS + 0x190, top, 4),
            (DLG_THIS + 0x4f2, rng.randrange(3), 1)]


SPECS += [
    dlg_spec("CListView_SetCellUpDown", 0x00424c70, exempt_blocks=DLG_CLAMP_DEAD[0x00424c70], args=[dlg_small_or_any, dlg_column_index, anything, anything, anything],
             callees=DLG_CELL_CALLEES, virtuals={0x04: 1}, eax_mask=0, presets=dlg_presets(dlg_columns)),
    dlg_spec("CListView_SetCellProgress", 0x00424d70, exempt_blocks=DLG_CLAMP_DEAD[0x00424d70], args=[dlg_small_or_any, dlg_column_index, anything, anything],
             callees=DLG_CELL_CALLEES, virtuals={0x04: 1}, eax_mask=0, presets=dlg_presets(dlg_columns)),
    dlg_spec("CListView_SetColumnTooltip", 0x00423fe0, exempt_blocks=DLG_CLAMP_DEAD[0x00423fe0], args=[dlg_column_index, anything],
             callees=DLG_CELL_CALLEES, virtuals={0x04: 1}, eax_mask=0, presets=dlg_presets(dlg_columns)),
    # 0x425c72: the scroll bar's address (this + 0x198) tested for null: dead.
    dlg_spec("CListView_UpdateScrollBar", 0x00425b50, [], callees=DLG_SCROLL_CALLEES, exempt_blocks=(0x00425c72,),
             presets=dlg_presets(dlg_vb(4), [(DLG_THIS + 0x19c, WORLD_BASE + MEMBER_VBTABLE, 4)], dlg_scroll_counts)),
]


# -- wip/dialog-r8 batch 4: text view layout, list box clicks
# (ui_text_view_layout.cpp). Counts small or huge, line heights never 0 (a
# division), rects small; OnResized's rect at DLG_OTHER. The list box's
# listener none or an object with the fake vtable (slot 0: 2 arguments).
DLG_TEXT_CALLEES = dict(DLG_CELL_CALLEES)
DLG_TEXT_CALLEES.update({0x420d90: (0, "thiscall", "probe"), 0x418380: (5, "thiscall", "probe")})
DLG_UPDATE_CALLEES = dict(DLG_TEXT_CALLEES)
del DLG_UPDATE_CALLEES[0x420d90]  # UpdateLayout itself


def dlg_small_count(rng):
    return (rng.getrandbits(31) if rng.random() < 0.1 else rng.randint(-3, 14)) & 0xFFFFFFFF


def dlg_line_height(rng):
    return (-rng.randint(1, 9) if rng.random() < 0.12 else rng.randint(1, 16)) & 0xFFFFFFFF


def dlg_text_view(at):
    def part(rng):
        return [(at + o, dlg_small_count(rng), 4) for o in (0x400, 0x404, 0x408)] + \
               [(at + 0x40c, dlg_line_height(rng), 4), (at + 0xc4, WORLD_BASE + MEMBER_VBTABLE, 4)]
    return part


def dlg_rect_at(at):
    return lambda rng: [(at + 4 * k, rng.randint(-20, 200) & 0xFFFFFFFF, 4) for k in range(4)]


def dlg_click_position(rng, pool):
    return (rng.randint(-5, 120) & 0xFFFF) | ((rng.randint(-5, 120) & 0xFFFF) << 16)


def dlg_list_box(rng):
    rect = [rng.randint(-5, 20), rng.randint(-5, 20), rng.randint(20, 120), rng.randint(20, 120)]
    return [(DLG_THIS - 0x48 + 4 * k, v & 0xFFFFFFFF, 4) for k, v in enumerate(rect)] + [
        (DLG_THIS - 0x438, rng.choice([0, 0, 0, 1]), 1), (DLG_THIS - 0x50, dlg_line_height(rng), 4),
        (DLG_THIS - 0x34, rng.randint(-3, 10) & 0xFFFFFFFF, 4), (DLG_THIS - 0x10, rng.randrange(20), 4),
        (DLG_THIS - 0x390, rng.choice([0, WORLD_BASE + DLG_OTHER, WORLD_BASE + DLG_OTHER]), 4),
        (DLG_OTHER, FAKE_VTABLE, 4)]


SPECS += [
    # 0x420df1, 0x420e50: the scroll bar (a member, this + 0xc0) tested for null: dead.
    dlg_spec("CTextView_UpdateLayout", 0x00420d90, [], callees=DLG_UPDATE_CALLEES,
             exempt_blocks=(0x00420df1, 0x00420e50), presets=dlg_presets(dlg_vb(4), dlg_text_view(DLG_THIS))),
    dlg_spec("CTextView_OnResized", 0x00421bb0, [one_of(WORLD_BASE + DLG_OTHER), anything], callees=DLG_TEXT_CALLEES,
             presets=dlg_presets(dlg_text_view(DLG_THIS - 0x434), dlg_rect_at(DLG_OTHER),
                                 [(MEMBER_VBTABLE + 4, 0x100, 4)])),
    # 0x420480: the list box's own address (this - 0x444) tested for null: dead.
    dlg_spec("CListBox_OnLButtonDown", 0x004203f0, [anything, anything, dlg_click_position, anything, anything],
             callees=DLG_TEXT_CALLEES, virtuals={0x00: 2, 0x1c: 0}, exempt_blocks=(0x00420480,),
             presets=dlg_presets(dlg_vb(-0x440), dlg_list_box)),
]


# -- wip/dialog-r8 batch 5: LayoutColumns (ui_list_view_cells.cpp), the
# scroll bar's click and the animated button's timer (ui_control_input.cpp).
# The scroll bar's track sometimes 0 high (x87 division by zero: inf/NaN
# through _ftol); OnTimer's states -1..5 (out-of-range ones index the
# sequence ids without a check), its jump table (0x41b2a0) after the code.
DLG_INPUT_CALLEES = dict(DLG_TEXT_CALLEES)
DLG_INPUT_CALLEES.update({0x427650: (3, "thiscall", "probe"), 0x41a990: (0, "thiscall", "probe"),
                          0x41a9a0: (0, "thiscall", "probe"), 0x5fad20: (1, "thiscall", "probe")})


def dlg_layout_columns(rng):
    out = dlg_columns(rng)
    out += [(DLG_COLUMNS + 0x20 * k + 8, rng.randint(-5, 60) & 0xFFFFFFFF, 4) for k in range(8)]
    out += [(DLG_THIS + 0x4e0, rng.randint(-10, 50) & 0xFFFFFFFF, 4),
            (DLG_THIS + 0x4e8, rng.randint(-10, 200) & 0xFFFFFFFF, 4)]
    return out


def dlg_scroll_track(rng):
    top = rng.randint(-5, 60)
    bottom = top if rng.random() < 0.1 else top + rng.randint(-3, 160)

    def value():
        return rng.getrandbits(32) if rng.random() < 0.12 else rng.randint(-3, 40) & 0xFFFFFFFF
    track = [rng.randint(-5, 20), top, rng.randint(20, 120), bottom]
    return [(DLG_THIS - 0x24 + 4 * k, v & 0xFFFFFFFF, 4) for k, v in enumerate(track)] + [
        (DLG_THIS - 0x14, 0 if rng.random() < 0.12 else value(), 4), (DLG_THIS - 0x0c, value(), 4),
        (DLG_THIS - 0x10, rng.randrange(20), 4),
        (DLG_THIS - 0x240, rng.choice([0, WORLD_BASE + DLG_OTHER, WORLD_BASE + DLG_OTHER]), 4),
        (DLG_OTHER, FAKE_VTABLE, 4)]


def dlg_track_click(rng, pool):
    return (rng.randint(-5, 120) & 0xFFFF) | ((rng.randint(-5, 220) & 0xFFFF) << 16)


def dlg_animated_button(rng):
    out = [(DLG_THIS - 0x1c, rng.randint(-1, 5) & 0xFFFFFFFF, 4),
           (DLG_THIS - 0x18, 0x80000000 if rng.random() < 0.1 else rng.randint(-2, 3) & 0xFFFFFFFF, 4)]
    out += [(DLG_THIS - 0x14 + 4 * k, 0xFFFFFFFF if rng.random() < 0.35 else rng.randrange(50), 4)
            for k in range(-1, 6)]
    return out


SPECS += [
    dlg_spec("CListView_LayoutColumns", 0x00425150, [], callees=DLG_INPUT_CALLEES, virtuals={0x04: 1}, eax_mask=0,
             # Dead: the column index runs below the column count, which is
             # the vector's length, so both operator[] checks never fail (all
             # their out-of-range and empty-vector blocks).
             exempt_blocks=(0x42519d, 0x4251a1, 0x4251bb, 0x4251c7, 0x4251cc, 0x4251cf, 0x4251df, 0x4251e3, 0x4251e7,
                            0x4251eb, 0x4251ed, 0x42521a, 0x42521e, 0x425238, 0x425244, 0x425249, 0x42524c, 0x42525c,
                            0x425260, 0x425264, 0x425268, 0x42526a),
             presets=dlg_presets(dlg_vb(4), dlg_layout_columns)),
    dlg_spec("CVScrollBar_OnLButtonDown", 0x0041e470, [anything, anything, dlg_track_click, anything, anything],
             callees=DLG_INPUT_CALLEES, virtuals={0x00: 2, 0x1c: 0},
             presets=dlg_presets(dlg_vb(-0x2f0), dlg_scroll_track)),
    dlg_spec("CAnimatedButton_OnTimer", 0x0041b1b0, [], callees=DLG_INPUT_CALLEES, cover_until=0x0041b2a0,
             presets=dlg_presets(dlg_vb(-0x64), dlg_animated_button)),
]


# -- wip/dialog-r8 batch 6: CEditControl::SetText, CDropdown::OnListSelect
# (ui_dropdown_text.cpp). NarrowToWideString (fastcall, no stack arguments)
# is probed: it fills the caller's local 16-bit string (ECX) with no buffer
# or one whose count byte is 0, 0xff or shared, and returns the local
# (recorded by its contents at SetTextW: a stack address); its source (EDX)
# is recorded. The dropdown's list box
# items (from the GetItems probe) are a string vector in scratch.
DLG_WIDE_BUFFER = DLG_LINKS + 0x12


def dlg_widen(machine, ecx, args, h):
    from unicorn.x86_const import UC_X86_REG_ECX
    local = machine.uc.reg_read(UC_X86_REG_ECX)
    choice = h % 6
    words = [h & 0xFF, 0 if choice == 0 else WORLD_BASE + DLG_WIDE_BUFFER, (h >> 8) % 9, 0]
    machine.guest_write(local, b"".join(w.to_bytes(4, "little") for w in words))
    if choice:
        machine.guest_write(WORLD_BASE + DLG_WIDE_BUFFER - 1, bytes([[0, 0xFF, 1, 2, 0xFE][choice - 1]]))
    return local  # the result object, as NarrowToWideString returns it


def dlg_widen_source(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_EDX
    return (machine.uc.reg_read(UC_X86_REG_EDX),)


DLG_STRINGS = SCRATCH + 7 * SCRATCH_SLOT_BYTES + 0x800
DLG_DROPDOWN_CALLEES = dict(DLG_INPUT_CALLEES)
DLG_DROPDOWN_CALLEES.update({0x60b840: (0, "stdcall", "probe", dlg_widen, dlg_widen_source),
                             0x418d40: (1, "thiscall", "probe", None,
                                        lambda m, ecx, args: (ecx, bytes(m.guest_read(args[0], 16)))),
                             0x41f240: (0, "thiscall", lambda h: WORLD_BASE + DLG_STRINGS),
                             0x40a580: (1, "thiscall", "probe"), 0x418b40: (1, "thiscall", "probe")})
DLG_SETTEXT_CALLEES = dict(DLG_DROPDOWN_CALLEES)
del DLG_SETTEXT_CALLEES[0x418b40]  # SetText itself


def dlg_dropdown(rng):
    return [(DLG_THIS + 0x38, FAKE_VTABLE, 4), (DLG_THIS + 0x1cc, WORLD_BASE + MEMBER_VBTABLE, 4),
            (DLG_THIS + 4, WORLD_BASE + MEMBER_VBTABLE, 4), (MEMBER_VBTABLE + 4, 0x100, 4),
            (DLG_THIS + 0xb4, rng.choice([0, WORLD_BASE + DLG_OTHER, WORLD_BASE + DLG_OTHER]), 4),
            (DLG_OTHER, FAKE_VTABLE, 4),
            (DLG_STRINGS, FAKE_VTABLE, 4), (DLG_STRINGS + 8, WORLD_BASE + DLG_STRINGS + 0x40, 4),
            (DLG_STRINGS + 0xc, rng.choice([0, 0, 1, 4]), 4), (DLG_STRINGS + 0x14, rng.choice([0, 0, 1, 2, 5]), 4)]


SPECS += [
    dlg_spec("CEditControl_SetText", 0x00418b40, [anything], callees=DLG_SETTEXT_CALLEES),
    # Dead: 0x422680 and 0x42273d test the list box member and `this` for
    # null; 0x4226f1 clamps the length after growing an empty vector
    # (DLG_CLAMP_DEAD).
    dlg_spec("CDropdown_OnListSelect", 0x00422670, [anything, dlg_column_index], callees=DLG_DROPDOWN_CALLEES,
             virtuals={0x00: 2, 0x04: 1}, exempt_blocks=(0x00422680, 0x0042273d, 0x004226f1),
             presets=dlg_presets(dlg_dropdown)),
]


# -- GameSettings accessors (game_settings_access.cpp, wip/console-r8) --------
# The settings object is the world (lazily random). The locked ones take the
# settings' Win32::CLock (probed, GS_LOCK_CALLEES). RandomMapParams: the map
# file +0x84 is a scratch pointer and GetChunk / ReleaseChunk are probed
# (GS_CHUNK_CALLEES: chunk 5 or none); the five out pointers are scratch
# slots. DeleteMapFile: the map file is none or an object whose vtable is
# emu.FAKE_VTABLE (slot 0, the deleting destructor, recorded).
GSA_MAP_FILE = SCRATCH + 0x5000


def gsa_map_file(rng, pool, args):
    if rng.random() < 0.25:
        return [(0x84, 0, 4)]
    return [(0x84, WORLD_BASE + GSA_MAP_FILE, 4), (GSA_MAP_FILE, FAKE_VTABLE, 4)]


GSA_SETUPS = SCRATCH + 25 * SCRATCH_SLOT_BYTES


def gsa_setups(rng, pool, args):
    length = rng.choice([0, 1, 2, 3, 0x80000001])
    return [(0x60, WORLD_BASE + GSA_SETUPS, 4), (0x6c, length, 4)]


def gsa_party(h):
    return 0xFFFFFFFF if h % 2 else h % 8


SPECS += [
    Spec("GameSettings_GetRandomSeed", 0x00437050, "thiscall", [], eax_mask=0xffff, max_cases=200),
    Spec("GameSettings_IsSavegame", 0x004373c0, "thiscall", [], eax_mask=0xff, max_cases=200),
    Spec("GameSettings_Option2A", 0x00435aa0, "thiscall", [], eax_mask=0xff, max_cases=200),
    Spec("GameSettings_ByClan", 0x00435ab0, "thiscall", [], eax_mask=0xff, max_cases=200),
    Spec("GameSettings_RandomRaceAmazons", 0x00437450, "thiscall", [], eax_mask=0xff, max_cases=200),
    Spec("GameSettings_GoodsObjective", 0x00437460, "thiscall", [], eax_mask=0xff, max_cases=200),
    Spec("GameSettings_String18", 0x00431880, "thiscall", [], callees=GS_LOCK_CALLEES, max_cases=200),
    Spec("GameSettings_LocalPlayerId", 0x00434cb0, "thiscall", [], callees=GS_LOCK_CALLEES, max_cases=200),
    Spec("GameSettings_TeamCount", 0x00435660, "thiscall", [], callees=GS_LOCK_CALLEES, max_cases=200),
    # EAX: the lock's leftover (the caller ignores it).
    Spec("GameSettings_SetValue80", 0x00435a70, "thiscall", [anything], eax_mask=0, callees=GS_LOCK_CALLEES,
         max_cases=200),
    Spec("GameSettings_RequestSlotInfos", 0x00437060, "thiscall", [], eax_mask=0, max_cases=200),
    # EAX: GetChunk's leftovers (the caller ignores it).
    Spec("GameSettings_RandomMapParams", 0x00436f80, "thiscall",
         [scratch(0), scratch(1), scratch(2), scratch(3), scratch(4)], eax_mask=0, presets=random_map_settings,
         callees=GS_CHUNK_CALLEES),
    Spec("GameSettings_DeleteMapFile", 0x004373d0, "thiscall", [], eax_mask=0, presets=gsa_map_file,
         virtuals={0: 1}),
    Spec("GameSettings_ValueC8", 0x00436f70, "thiscall", [], max_cases=200),
    # The setups in scratch slot 25 (0..3, or a huge length: element
    # length-1 at a wrapped address, so the party getter is probed). Dead
    # blocks: the inlined operator[]'s growth of an empty vector (0x431952..
    # 0x431a5a; the length was checked before).
    Spec("GameSettings_FirstSetupHasParty", 0x00431900, "thiscall", [], eax_mask=0xff,
         presets=gsa_setups, callees={**GS_LOCK_CALLEES, 0x0049f590: (0, "thiscall", gsa_party)},
         exempt_blocks=(0x00431952, 0x00431969, 0x00431971, 0x00431979, 0x00431985, 0x0043199c, 0x004319aa,
                        0x004319b4, 0x004319d1, 0x004319dc, 0x004319ea, 0x004319f3, 0x004319f5, 0x00431a0f,
                        0x00431a13, 0x00431a34, 0x00431a47, 0x00431a4c)),
]


# -- GameSettings constructor / Reset / destructor (game_settings_lifetime.cpp,
# wip/console-r8) --------------------------------------------------------------
# The settings object is the world. Reset: the two strings +0x18 / +0x2c are
# consistent strings (string_fields; buffers in scratch slots 7 / 8), the
# map file as for DeleteMapFile, the vector resizes probed; the net-id
# block is freed with the game's operator delete (recorded). Dead blocks
# 0x4338a4 / 0x43395f: the inlined string(const char*) constructors' null
# branches (the texts are constants), with 0x4338c7 / 0x433982 inside them.
# The destructor's dead blocks 0x40cffe / 0x40d060: the inlined erase(0,
# npos)'s _Eos after _Grow(0), which is always false. The constructor: the critical
# section's constructor, the lock, Reset, time and srand probed; the three
# vector constructors (verified) run. ignore_bytes: the two strings'
# allocator bytes are an uninitialized byte of the original's frame. The
# destructor: the int vector's destructor, ~CTeam, ~DirkPlayer and the
# critical section's destructor probed; the team and player vectors have a
# block of 0..3 elements in scratch slots 9 and 10 or none.
GSLT_STRING18_BUFFER = SCRATCH + 7 * SCRATCH_SLOT_BYTES
GSLT_NAME_BUFFER = SCRATCH + 8 * SCRATCH_SLOT_BYTES
GSLT_TEAMS = SCRATCH + 9 * SCRATCH_SLOT_BYTES
GSLT_PLAYERS = SCRATCH + 10 * SCRATCH_SLOT_BYTES
GSLT_NET_IDS = SCRATCH + 11 * SCRATCH_SLOT_BYTES
GSLT_RESET_CALLEES = {
    **GS_LOCK_CALLEES,
    0x00437d00: (1, "thiscall", "probe"),  # WCValSortedVector<CTeam>::resize
    0x00437820: (1, "thiscall", "probe"),  # WCValOrderedVector<CPlayer>::resize
}


def gslt_strings(rng):
    fields, _ = string_fields(rng, 0x18, GSLT_STRING18_BUFFER)
    other, _ = string_fields(rng, 0x2c, GSLT_NAME_BUFFER)
    return fields + other


def gslt_reset_world(rng, pool, args):
    return gslt_strings(rng) + gsa_map_file(rng, pool, args) + [
        (0xa0, rng.choice([0, 1, 5, 0xffffffff, rng.getrandbits(32)]), 4)]


def gslt_destroy_world(rng, pool, args):
    fields = gslt_strings(rng)
    if rng.random() < 0.2:
        fields.append((0x44, 0, 4))
    else:
        fields += [(0x44, WORLD_BASE + GSLT_TEAMS, 4), (0x4c, rng.choice([0, 1, 2, 3, 0xffffffff]), 4)]
    fields += [(0x60, rng.choice([0, WORLD_BASE + GSLT_PLAYERS, WORLD_BASE + GSLT_PLAYERS]), 4),
               (0x68, rng.choice([0, 1, 2, 3, 0xffffffff]), 4),
               (0x98, rng.choice([0, WORLD_BASE + GSLT_NET_IDS]), 4)]
    return fields


SPECS += [
    Spec("GameSettings_Reset", 0x00433810, "thiscall", [], eax_mask=0, presets=gslt_reset_world,
         callees=GSLT_RESET_CALLEES, virtuals={0: 1}, exempt_blocks=(0x004338a4, 0x004338c7, 0x0043395f, 0x00433982)),
    Spec("GameSettings_Construct", 0x00431780, "thiscall", [],
         callees={**GS_LOCK_CALLEES,
                  0x0060d650: (0, "thiscall", "this"),   # CCriticalSection::CCriticalSection
                  0x00433810: (0, "thiscall", "probe"),  # GameSettings::Reset
                  0x0061f6a7: (1, "cdecl", lambda h: h & 0x7fffffff),  # time
                  0x0061f7f5: (1, "cdecl", "probe")},    # srand
         ignore_bytes=(0x18, 0x2c)),
    Spec("GameSettings_Destruct", 0x0040cf10, "thiscall", [], eax_mask=0, presets=gslt_destroy_world,
         callees={0x0049ec80: (0, "thiscall", "probe"),  # ~DirkPlayer
                  0x004a04d0: (0, "thiscall", "probe"),  # ~CTeam
                  0x0060d660: (0, "thiscall", "probe")},  # ~CCriticalSection
         exempt_blocks=(0x0040cffe, 0x0040d060)),
]


# -- GameSettings::PlayerSetupById (game_settings_players.cpp, wip/console-r8)
# As GameSettings_PlayerSetup (the same inlined operator[], vector presets,
# element copies probed). The key setup is built on the stack by the real
# DirkPlayer(id) (ours, verified); its destructor and the elements'
# are probed as "stdcall" (ECX, the key's stack address in one frame or the
# other, not recorded; the calls' order is). The vector's find (slot 3,
# offset 0xc) records the key's id (+0x10), the occurrence and the index
# by contents and writes an index (also out of range) through gv_find_effect.
# Dead block 0x43551c: the length clamp after the growth (the length is 0
# on that path).
SPECS += [
    Spec("GameSettings_PlayerSetupById", 0x00435390, "thiscall", [setup_index], presets=player_setup_vector,
         callees={**GS_LOCK_CALLEES, 0x0049eaf0: (1, "thiscall", "this"),
                  0x0049ec80: (0, "stdcall", "probe")},
         virtuals={4: 1, 0x0c: (3, {0: ((0x10, 4),), 2: 4})}, virtual_effects={0x0c: gv_find_effect},
         new_fails=0.1, new_fails_size=GS_SETUP_BYTES, exempt_blocks=(0x0043551c,)),
]


# -- GameSettings::SortedPlayerIdsOfType1 (game_settings_ids.cpp,
# wip/console-r8). The settings are the world; 0..6 player setups (lazily
# random fields; the type +0x5c is 1 half of the time) in scratch slot 26,
# the result vector in scratch slot 27. The local sorted vector has its real
# vtable (its find and comparison run as original code); the index check,
# the getters, insertAt and base_copy (verified) run; the lock is probed.
# Dead blocks: the inlined operator[]'s out-of-range and growth paths
# (0x434d6a..0x434daf: the loop's index is below the length; only a length
# of 0x80000000 or more, a loop of 2^31 rounds, would reach the clamp).
GSI_SETUPS = SCRATCH + 26 * SCRATCH_SLOT_BYTES
GSI_RESULT = SCRATCH + 27 * SCRATCH_SLOT_BYTES


def gsi_setups(rng, pool, args):
    count = rng.randrange(7)
    fields = [(0x58, FAKE_VTABLE, 4), (0x60, WORLD_BASE + GSI_SETUPS, 4), (0x64, count, 4), (0x68, count, 4),
              (0x6c, count, 4)]
    for i in range(count):
        base = GSI_SETUPS + 0xcc * i
        fields += [(base + 0x5c, 1 if rng.random() < 0.5 else rng.randrange(4), 4),
                   (base + 0x10, rng.randrange(8) if rng.random() < 0.8 else rng.getrandbits(32), 4)]
    return fields


SPECS += [
    Spec("GameSettings_SortedPlayerIdsOfType1", 0x00434cd0, "thiscall", [lambda rng, pool: WORLD_BASE + GSI_RESULT],
         presets=gsi_setups, callees=GS_LOCK_CALLEES,
         exempt_blocks=(0x00434d6a, 0x00434d6e, 0x00434d81, 0x00434d8e, 0x00434d92, 0x00434da5, 0x00434da9,
                        0x00434dad, 0x00434daf)),
]


# -- GameSettings::HumanPlayerCount / ComputerPlayerCount / TeamAt
# (game_settings_counts.cpp, wip/console-r8). The settings are the world.
# The counts: 0..6 setups (lazily random, the type +0x5c 0..4) in scratch
# slot 26 (as gsi_setups); their inlined operator[] only sees indexes below
# the length, so its out-of-range and growth paths are dead (a length of
# 0x80000000 or more would loop 2^31 times). TeamAt: the team vector +0x3c
# set up like player_setup_vector's (FAKE_VTABLE, slot 1 the notification),
# CTeam's copy constructor and destructor probed, operator new failing in
# some cases.
def gsc_setups(rng, pool, args):
    count = rng.randrange(7)
    fields = [(0x58, FAKE_VTABLE, 4), (0x60, WORLD_BASE + GSI_SETUPS, 4), (0x64, count, 4), (0x68, count, 4),
              (0x6c, count, 4)]
    for i in range(count):
        fields.append((GSI_SETUPS + 0xcc * i + 0x5c, rng.randrange(5), 4))
    return fields


def gsc_team_vector(rng, pool, args):
    capacity = rng.choice([0, 0, 1, 2, 4, rng.getrandbits(32)])
    filled = rng.choice([0, 1, 2, -1, rng.randrange(5)])
    length = rng.choice([0, 0, 1, 2, 3, 5, 0x80000000 + rng.randrange(3), rng.getrandbits(32)])
    data = rng.choice([0, WORLD_BASE + GS_SETUPS])
    return [(0x3c, FAKE_VTABLE, 4), (0x3c + 8, data, 4), (0x3c + 0xc, capacity, 4),
            (0x3c + 0x10, filled & 0xFFFFFFFF, 4), (0x3c + 0x14, length, 4)]


GSC_COUNT_DEAD_HUMANS = (0x435b24, 0x435b2c, 0x435b45, 0x435b4d, 0x435b55, 0x435b61, 0x435b78, 0x435b8a,
                         0x435b94, 0x435bb1, 0x435bbc, 0x435bca, 0x435bd3, 0x435bd5, 0x435bef, 0x435bf3,
                         0x435c14, 0x435c17, 0x435c1b, 0x435c2f, 0x435c33, 0x435c37, 0x435c39)

GSC_COUNT_DEAD_COMPUTERS = (0x435cfc, 0x435d04, 0x435d1d, 0x435d25, 0x435d2d, 0x435d39, 0x435d50, 0x435d62,
                            0x435d6c, 0x435d89, 0x435d94, 0x435da2, 0x435dab, 0x435dad, 0x435dc7, 0x435dcb,
                            0x435dec, 0x435def, 0x435e03, 0x435e18, 0x435e1c, 0x435e20, 0x435e22)

SPECS += [
    Spec("GameSettings_HumanPlayerCount", 0x00435ac0, "thiscall", [], presets=gsc_setups,
         callees=GS_LOCK_CALLEES, exempt_blocks=GSC_COUNT_DEAD_HUMANS),
    Spec("GameSettings_ComputerPlayerCount", 0x00435ca0, "thiscall", [], presets=gsc_setups,
         callees=GS_LOCK_CALLEES, exempt_blocks=GSC_COUNT_DEAD_COMPUTERS),
    # Dead block 0x4357a7: the length clamp after the growth (the length is 0
    # on that path).
    Spec("GameSettings_TeamAt", 0x00435680, "thiscall", [setup_index], presets=gsc_team_vector,
         callees={**GS_LOCK_CALLEES, 0x004a03a0: (1, "thiscall", "this"), 0x004a04d0: (0, "thiscall", "probe")},
         virtuals={4: 1}, new_fails=0.1, new_fails_size=0x40, exempt_blocks=(0x004357a7,)),
]


# -- GameSettings::HasPlayerId (game_settings_players.cpp, wip/console-r8):
# PlayerSetupById's key and find without the access; find's result is the
# probe value (0, 1 or random).
SPECS += [
    Spec("GameSettings_HasPlayerId", 0x00435590, "thiscall", [setup_index], eax_mask=0xff,
         presets=player_setup_vector, callees={**GS_LOCK_CALLEES, 0x0049ec80: (0, "stdcall", "probe")},
         virtuals={0x0c: (3, {0: ((0x10, 4),), 2: 4})}),
]


# -- GameSettings::TeamLayoutKind / SetPlayerType (game_settings_counts.cpp,
# wip/console-r8). The settings are the world. TeamLayoutKind: the team
# vector +0x3c (FAKE_VTABLE, slot 1 the notification) with 0..3 teams (2
# most of the time) in scratch slot 28, sometimes an empty vector without
# capacity. The inlined operator[]'s clamp and growth are dead: with two
# teams it is asked for 0 and 1, otherwise for indexes below the length
# (0x436c84..0x436d2b, 0x436e2f..0x436f0b; a length of 0x80000000 or more
# would loop 2^31 times); the team test GameSetup_sub_4a0950 (4 arguments) is probed with
# a random AL (true 3 times in 4, so each "all teams pass" result occurs);
# the index check (verified) runs; the two resizes are probed (1 or 0);
# Option2A runs (ours). SetPlayerType: player_setup_vector's presets, the
# setup's type 0..3 read by its getter (probed: 0..3), the network call
# Net_sub_4717e0, SetType, the id getter, resize and TeamLayoutKind
# probed.
GSL_TEAM_BLOCK2 = SCRATCH + 28 * SCRATCH_SLOT_BYTES


def gstl_teams(rng, pool, args):
    count = 2 if rng.random() < 0.7 else rng.randrange(4)
    capacity = rng.choice([count, 0, 4])
    return [(0x3c, FAKE_VTABLE, 4), (0x3c + 8, WORLD_BASE + GSL_TEAM_BLOCK2, 4), (0x3c + 0xc, capacity, 4),
            (0x3c + 0x10, min(count, 4), 4), (0x3c + 0x14, count, 4), (0x2a, rng.choice([0, 1]), 1)]


def gstl_test(h):
    return 0 if h % 4 == 0 else 1


GSTL_LAYOUT_CALLEES = {
    0x004a0950: (4, "thiscall", gstl_test),                    # GameSetup_sub_4a0950 (the team test)
    0x004382a0: (1, "thiscall", lambda h: h % 2),              # a team vector resize (GameSetup_sub_4382a0)
    0x00437d00: (1, "thiscall", lambda h: h % 2),              # WCValSortedVector<CTeam>::resize
}

SPECS += [
    Spec("GameSettings_TeamLayoutKind", 0x00436b90, "thiscall", [], presets=gstl_teams, callees=GSTL_LAYOUT_CALLEES,
         virtuals={4: 1},
         exempt_blocks=(0x00436c84, 0x00436c88, 0x00436c9d, 0x00436ca9, 0x00436cad, 0x00436cbd, 0x00436cf2,
                        0x00436cf6, 0x00436d0b, 0x00436d17, 0x00436d1b, 0x00436d2b, 0x00436e33, 0x00436e48,
                        0x00436e59, 0x00436e5e, 0x00436e61, 0x00436e75, 0x00436e7d, 0x00436ebb, 0x00436ed0,
                        0x00436ee1, 0x00436ee6, 0x00436ee9, 0x00436efd, 0x00436f05, 0x00436e2f, 0x00436e79,
                        0x00436e81, 0x00436e83, 0x00436eb7, 0x00436f01, 0x00436f09, 0x00436f0b)),
    # Dead blocks 0x434869 / 0x4348f4 / 0x43497e: the length clamps after
    # the growth (the length is 0 on that path).
    Spec("GameSettings_SetPlayerType", 0x004347f0, "thiscall", [setup_index, lambda rng, pool: rng.randrange(4)],
         eax_mask=0, presets=player_setup_vector,
         callees={**GS_LOCK_CALLEES,
                  0x0049f350: (0, "thiscall", lambda h: h % 4),  # the type getter
                  0x0049f4d0: (0, "thiscall", "probe"),           # the network id getter
                  0x004717e0: (2, "thiscall", "probe"),           # Net_sub_4717e0
                  0x0049f360: (1, "thiscall", "probe"),           # Dirk::CPlayer::SetType
                  0x00437820: (1, "thiscall", lambda h: h % 2),   # WCValOrderedVector<CPlayer>::resize
                  0x00436b90: (0, "thiscall", lambda h: 1 if h % 2 else 4)},  # TeamLayoutKind
         virtuals={4: 1}, exempt_blocks=(0x00434869, 0x004348f4, 0x0043497e)),
]


# -- wip/dialog-r9 batch 1: the Watcom vector members of the list view's
# columns / lines and a string vector (ui_list_vectors.cpp). The vector at
# DLG_THIS (fake vtable: slot 1 the length notification, slot 2 the
# equality), its data at DLG_COLUMNS; capacity, filled and length small
# (often 0, sometimes negative or equal: a full vector), the growth step
# small or 0; the element members probed (the copy constructor returning
# this); operator new the emulator's bump allocator (sometimes failing).
DLG9_VECTOR_CALLEES = {
    0x40a580: (1, "thiscall", "probe"), 0x429a80: (1, "thiscall", "probe"), 0x429b50: (1, "thiscall", "probe"),
    0x4275a0: (1, "thiscall", "this"), 0x4275e0: (0, "thiscall", "probe"), 0x427600: (1, "thiscall", "this"),
    0x429730: (1, "thiscall", "probe"), 0x4277a0: (1, "thiscall", "this"), 0x4277d0: (0, "thiscall", "probe"),
}


def dlg9_callees_without(address):
    callees = dict(DLG9_VECTOR_CALLEES)
    del callees[address]
    return callees


def dlg9_vector(rng):
    length = rng.choice([0, 0, 1, 2, 3, 5, 8, 0xFFFFFFFF, rng.getrandbits(32)])
    capacity = length if rng.random() < 0.3 else rng.choice([0, 0, 1, 3, 8])
    filled = rng.choice([0, 1, 2, 4, 8, 0xFFFFFFFF])
    return [(DLG_THIS, FAKE_VTABLE, 4), (DLG_THIS + 8, WORLD_BASE + DLG_COLUMNS, 4), (DLG_THIS + 0xc, capacity, 4),
            (DLG_THIS + 0x10, filled, 4), (DLG_THIS + 0x14, length, 4),
            (DLG_THIS + 0x18, rng.choice([0, 0, 1, 2, 3, (-capacity) & 0xFFFFFFFF, 0xFFFFFFFE]), 4)]


def dlg9_small_vector(rng):
    """As dlg9_vector with a small length (insertAt's loop runs length -
    index times)."""
    out = dlg9_vector(rng)
    length = rng.randrange(8)
    out[4] = (DLG_THIS + 0x14, length, 4)
    if rng.random() < 0.5:
        out[2] = (DLG_THIS + 0xc, length, 4)
    return out


def dlg9_resize_count(rng, pool):
    return rng.choice([0, 0, 1, 2, 3, 5, 9])


def dlg9_start_index(rng):
    return [(DLG_OTHER, rng.randint(-2, 9) & 0xFFFFFFFF, 4)]


# Dead in the IndexChecks: the length clamp after growing an empty vector
# (its length is 0 there; the bare resize leaves it).
SPECS += [
    *[dlg_spec(name, address, [dlg_column_index], callees=DLG9_VECTOR_CALLEES, virtuals={0x04: 1},
               presets=dlg_presets(dlg9_vector), exempt_blocks=(dead,))
      for name, address, dead in (("WCValOrderedVector_String_IndexCheck", 0x00428c80, 0x00428cc5),
                                  ("WCValOrderedVector_CColumn_IndexCheck", 0x00429180, 0x004291c5),
                                  ("WCValOrderedVector_CLine_IndexCheck", 0x00429510, 0x00429555))],
    dlg_spec("WCBareVectorBase_CColumn_resize", 0x00429a80, [dlg9_resize_count], callees=dlg9_callees_without(0x429a80),
             virtuals={}, presets=dlg_presets(dlg9_vector), new_fails=0.25),
    dlg_spec("WCBareVectorBase_CLine_resize", 0x00429b50, [dlg9_resize_count], callees=dlg9_callees_without(0x429b50),
             virtuals={}, presets=dlg_presets(dlg9_vector), new_fails=0.25),
    dlg_spec("WCValOrderedVector_CColumn_insertAt", 0x00429210, [dlg_column_index, one_of(WORLD_BASE + DLG_OTHER)],
             callees=DLG9_VECTOR_CALLEES, virtuals={}, presets=dlg_presets(dlg9_small_vector), new_fails=0.25),
    dlg_spec("WCOrderedVectorBase_base_find", 0x004295a0, [anything, anything, one_of(WORLD_BASE + DLG_OTHER)],
             callees=DLG9_VECTOR_CALLEES, virtuals={0x08: 2}, presets=dlg_presets(dlg9_small_vector, dlg9_start_index)),
]


# -- wip/dialog-r9 batch 1: the children of a CScreenGroup, PushModal,
# PostCommand (ui_group_children.cpp). The group at DLG_THIS (fake vtable;
# its element part through dlg_vb(4)); the children vector at +0xc with
# its own part of the fake vtable (FAKE_VTABLE + 0x100: find is slot
# 0x10c, its value pointer recorded by contents, the index written by an
# effect), its data at DLG_COLUMNS; the child at DLG_OTHER (fake vtable),
# sometimes the focus. dynamic_cast returns DLG_LINKS (a group whose focus
# field is random). PostCommand's message: bytes 1..11 are the original's
# uninitialized stack, so only the type byte of dword 0 is recorded
# (options["masks"]).
DLG9_FIND_SLOT = 0x100 + 0x0c


def dlg9_find(machine, ecx, args, h):
    machine.guest_write(args[2], ((h >> 16) % 6).to_bytes(4, "little"))


DLG9_GROUP_CALLEES = dict(DLG_CALLEES)
DLG9_GROUP_CALLEES.update({
    0x429a00: (1, "thiscall", "probe"), 0x463b50: (1, "thiscall", dlg_pointer_or_null),
    0x60b430: (1, "thiscall", "probe"), 0x61f9f0: (5, "cdecl", lambda h: WORLD_BASE + DLG_LINKS),
    0x4298d0: (1, "thiscall", dlg_pointer_or_null, None, lambda m, ecx, args: (bytes(m.guest_read(args[0], 1)),)),
})
DLG9_GROUP_VIRTUALS = {0x00: 1, 0x04: 1, 0x0c: 1, 0x10: 0, 0x1c: 0, DLG9_FIND_SLOT: (3, {0: 4, 2: 4})}


def dlg9_group(rng):
    v = DLG_THIS + 0xc
    length = rng.choice([0, 0, 1, 2, 3, 5, 8, 0xFFFFFFFF])
    capacity = length if rng.random() < 0.35 else rng.choice([0, 1, 3, 8, 12])
    out = [(DLG_THIS, FAKE_VTABLE, 4), (v, FAKE_VTABLE + 0x100, 4), (v + 8, WORLD_BASE + DLG_COLUMNS, 4),
           (v + 0xc, capacity, 4), (v + 0x10, rng.choice([0, 1, 4, 8]), 4), (v + 0x14, length, 4),
           (v + 0x18, rng.choice([0, 0, 1, 2, 4, 0xFFFFFFFE]), 4), (DLG_OTHER, FAKE_VTABLE, 4)]
    if rng.random() < 0.5:
        out.append((DLG_THIS + 0x28, WORLD_BASE + DLG_OTHER, 4))
    return out


SPECS += [
    *[dlg_spec(name, address, [one_of(WORLD_BASE + DLG_OTHER)], callees=DLG9_GROUP_CALLEES,
               virtuals=DLG9_GROUP_VIRTUALS, virtual_effects={DLG9_FIND_SLOT: dlg9_find},
               presets=dlg_presets(dlg_vb(4), dlg9_group))
      for name, address in (("CScreenGroup_AddChild", 0x00416f10), ("CScreenGroup_RemoveChild", 0x00416fe0),
                            ("CScreenGroup_PushModal", 0x00417920))],
    dlg_spec("CScreenElement_PostCommand", 0x00416140, [anything, anything],
             virtuals={0x7c: (5, {}, {"masks": {0: 0xFF, 1: 0, 2: 0}})}, presets=dlg_presets(DLG_ELEMENT)),
]


# -- wip/dialog-r9 batch 2: the image Draws (ui_image_draws.cpp). `this` at
# DLG_THIS (the buttons' element through dlg_vb(-0x64) / dlg_vb(-0x5c)),
# the CSurface at DLG_OTHER with its IDirectDrawSurface (+8) at DLG_LINKS
# (fake vtable: Unlock 0x80 a COM probe returning DD_OK, DDERR_SURFACELOST
# or another error), the clip rect at DLG_OTHER + 0x40. Lock is probed: it
# writes a surface pointer into the (stack) description. Callees whose
# pointer arguments are stack locals record their values or contents;
# DrawSprite's `this` is a stack local holding the sprite (its contents
# recorded) or BodyImage's result. AnimationPointer leads to a table at
# DLG9_TABLE (count byte +7, offsets +8). The ids and frames -1 or small.
DLG9_TABLE_POINTER = DLG_OTHER + 0x80
DLG9_TABLE = DLG_OTHER + 0xa0


def dlg9_lock_effect(machine, ecx, args, h):
    machine.guest_write(args[1] + 0x24, struct.pack("<I", h & 0xFFFFFFFF))


def dlg9_sprite_record(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_ECX
    this = machine.uc.reg_read(UC_X86_REG_ECX)
    if 0x00200000 <= this < 0x00300000:  # emu.STACK_BASE ..: a local holding the sprite
        this = ("contents", bytes(machine.guest_read(this, 4)))
    return (this, bytes(machine.guest_read(args[0], 0x28)), bytes(machine.guest_read(args[1], 4)), *args[2:])


DLG9_DRAW_CALLEES = dict(DLG_CALLEES)
DLG9_DRAW_CALLEES.update({
    0x5bf050: (3, "thiscall", "probe", dlg9_lock_effect,
               lambda m, ecx, a: (a[0], bytes(m.guest_read(a[1], 0x6c)), a[2])),             # CSurface::Lock
    0x5fac70: (2, "thiscall", "probe", None, lambda m, ecx, a: (a[1],)),                   # GuiImagePointer
    0x5faaf0: (2, "thiscall", lambda h: WORLD_BASE + DLG9_TABLE_POINTER, None,
               lambda m, ecx, a: (a[1],)),                                                  # AnimationPointer
    0x5fac10: (2, "thiscall", "probe"),                                                     # PalettePointer
    0x5fad50: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[1], a[2])),              # GetSequenceFrame
    0x5fd9a0: (1, "thiscall", "probe", None, lambda m, ecx, a: ()),                         # SequenceFrame::BodyImage
    0x5fadb0: (5, "stdcall", "probe", None, dlg9_sprite_record),                           # GfxDword::DrawSprite
    0x5f64c0: (7, "thiscall", "probe", None,
               lambda m, ecx, a: (bytes(m.guest_read(a[0], 0x28)), *a[1:])),               # DrawGuiImage
    0x5fc540: (1, "stdcall", "probe"),                                                      # GfxDword::Construct
    0x415af0: (3, "thiscall", "probe"),                                                     # CScreenElement::DrawRect
    0x41a990: (0, "thiscall", "probe"), 0x41a9a0: (0, "thiscall", "probe"),                 # IsPressed / IsChecked
})
del DLG9_DRAW_CALLEES[DLG_METHOD_PROBE]  # 0x41abd0 is the buttons' empty fallback here: it runs
DLG9_DRAW_VIRTUALS = {0x80: (2, {}, {"com": True, "returns": ms_com_result})}


def dlg9_id(rng):
    return rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 1, 2, 3, 5, rng.getrandbits(31)])


def dlg9_draw_world(fields):
    def part(rng):
        out = [(DLG_OTHER + 8, WORLD_BASE + DLG_LINKS, 4), (DLG_LINKS, FAKE_VTABLE, 4),
               (DLG9_TABLE_POINTER, WORLD_BASE + DLG9_TABLE, 4), (DLG9_TABLE + 7, rng.randrange(6), 1)]
        out += [(DLG9_TABLE + 8 + 4 * k, rng.randrange(0x100), 4) for k in range(6)]
        out += [(DLG_THIS + offset, dlg9_id(rng), 4) for offset in fields]
        return out
    return part


def dlg9_button(rng):
    return [(DLG_THIS - 0x1c, rng.randrange(4), 4), (DLG_THIS - 0x5c + 0x100 + 0x1d, rng.randrange(2), 1)]


# Exempt in each: the catch (...) handler (unlock, rethrow), reached only
# by a C++ exception from the drawing calls.
def dlg9_draw_spec(name, address, presets, exempt):
    return dlg_spec(name, address, [one_of(WORLD_BASE + DLG_OTHER), one_of(WORLD_BASE + DLG_OTHER + 0x40), anything],
                    callees=DLG9_DRAW_CALLEES, virtuals=DLG9_DRAW_VIRTUALS, presets=presets, exempt_blocks=exempt)


SPECS += [
    dlg9_draw_spec("CStaticImage_Draw", 0x0041d7d0, dlg_presets(dlg9_draw_world((0x20,))), (0x0041d89d, 0x0041d8c6, 0x0041d8e0)),
    dlg9_draw_spec("CStaticFrame_Draw", 0x0041d9e0, dlg_presets(dlg9_draw_world((0x20, 0x24))), (0x0041dac8, 0x0041daf1, 0x0041db0b)),
    dlg9_draw_spec("CStaticColorIndexedFrame_Draw", 0x0041dbe0, dlg_presets(dlg9_draw_world((0x20, 0x24, 0x28))), ()),
    dlg9_draw_spec("CAnimatedButton_Draw", 0x0041b2b0,
                   dlg_presets(dlg_vb(-0x64), dlg9_draw_world((-0x18, -0x14, -0x10, -0xc, -8)), dlg9_button),
                   (0x0041b3ab, 0x0041b3d4, 0x0041b3ee)),
    dlg9_draw_spec("CImageButton_Draw", 0x0041ad70,
                   dlg_presets(dlg_vb(-0x5c), dlg9_draw_world((-0x14, -0x10, -0xc, -8)), dlg9_button),
                   (0x0041afb7, 0x0041afe0, 0x0041affa)),
]


# -- wip/dialog-r9 batch 3: CListView's CColumn and CLine constructors
# (ui_list_parts.cpp). The object at DLG_THIS; operator new the bump
# allocator (sometimes failing: ThrowOutOfMemory ends the run as a
# throw); the CStaticText / CScreenGroup constructors probed (EAX = this;
# their rect a stack local, recorded by contents), making the block a fake
# object (its vtable, or a vbptr to an element part with the fake vtable).
def dlg9_fake_object(machine, ecx, args, h):
    machine.guest_write(ecx, struct.pack("<I", FAKE_VTABLE))


def dlg9_fake_group(machine, ecx, args, h):
    machine.guest_write(ecx + 4, struct.pack("<I", WORLD_BASE + MEMBER_VBTABLE))
    machine.guest_write(WORLD_BASE + MEMBER_VBTABLE + 4, struct.pack("<I", 0x100))
    machine.guest_write(ecx + 4 + 0x100, struct.pack("<I", FAKE_VTABLE))


DLG9_PART_CALLEES = {
    0x41c3e0: (3, "thiscall", "this", dlg9_fake_object, lambda m, ecx, a: (bytes(m.guest_read(a[0], 16)), a[1], a[2])),
    0x416c70: (2, "thiscall", "this", dlg9_fake_group, lambda m, ecx, a: (bytes(m.guest_read(a[0], 16)), a[1])),
    0x610960: (1, "thiscall", "throw"),  # Win32::ThrowOutOfMemory (fastcall: the expression in ECX)
}

SPECS += [
    dlg_spec("CListView_CColumn_CColumn", 0x004274c0, [anything] * 5, callees=DLG9_PART_CALLEES,
             virtuals={0x18: 1}, new_fails=0.2),
    dlg_spec("CListView_CLine_CLine", 0x004276d0, [anything] * 3, callees=DLG9_PART_CALLEES,
             virtuals={0x18: 1}, new_fails=0.2),
]


# -- wip/dialog-r9 batch 3: CListView::SetCellTextColor (ui_list_view_cells.cpp),
# as SetCellUpDown with column types 1..5 (2 and 4 skip the cell).
# Dead: 0x4247d5 / 0x424844, the inlined operator[]'s length clamp after
# growing an empty vector (its length is 0 there).
def dlg9_text_columns(rng):
    out = dlg_columns(rng)
    return out + [(DLG_COLUMNS + 0x20 * k + 4, rng.randint(1, 5), 4) for k in range(8)]


DLG9_COLOUR_CALLEES = dict(DLG_CELL_CALLEES)
DLG9_COLOUR_CALLEES[0x41ca30] = (1, "thiscall", "probe")  # CStaticText::SetColor

SPECS += [
    dlg_spec("CListView_SetCellTextColor", 0x00424780, [dlg_small_or_any, dlg_column_index, anything],
             callees=DLG9_COLOUR_CALLEES, virtuals={0x04: 1}, eax_mask=0, presets=dlg_presets(dlg9_text_columns),
             exempt_blocks=(0x004247d5, 0x00424844)),
]


# -- wip/dialog-r9 batch 3: Dialog::Shutdown (ui_dialog_globals.cpp). The
# font vector g_dialogFontHandles (0x7a8048) with the fake vtable, its data
# in DLG_COLUMNS, small lengths (empty too), capacity and filled small;
# DeleteObject an API probe; PtrVector::resize probed.
def dlg9_font_globals(rng, pool, args):
    length = rng.choice([0, 0, 1, 2, 3, 5, 8])
    return [(0x7a8048, FAKE_VTABLE, 4), (0x7a8050, WORLD_BASE + DLG_COLUMNS, 4),
            (0x7a8054, rng.choice([0, 0, 1, 4, 9]), 4), (0x7a8058, rng.randint(-3, 8) & 0xFFFFFFFF, 4),
            (0x7a805c, length, 4)]


SPECS += [
    # Exempt: the operator[] check's out-of-range branches. The loop index
    # is below the length (unsigned), so they need a length above 2^31
    # (the clamp to length - 1, a loop of that many DeleteObjects) or an
    # empty vector inside the loop (dead: nothing in it changes the length).
    Spec("Dialog_Shutdown", 0x00416760, "cdecl", [], globals=dlg9_font_globals,
         callees={0x429a00: (1, "thiscall", "probe")}, virtuals={0x04: 1},
         exempt_blocks=(0x00416784, 0x00416788, 0x004167a5, 0x004167b4, 0x004167bc, 0x004167c2, 0x004167d7,
                        0x004167db, 0x004167df, 0x004167e3, 0x004167e5)),
]


# -- GameSettings::NewGame (game_settings_new_game.cpp, wip/console-r9). The
# world is g_gameSettings: the team vector +0x3c and the player setups +0x58
# as for LoadSaveGame (FAKE_VTABLE; the team vector's find, slot 3, writes a
# random position, also outside 0..length, to reach the clamps), the map
# name +0x2c empty or a world buffer. The two party vectors are world
# objects (FAKE_VTABLE: slot 1 is the notify of the inlined operator[]),
# the computers vector sometimes shorter or empty (its growth through
# 0x437fe0 runs). The map file's GetChunk returns chunks 1, 2, 3 at fixed
# world offsets or none; chunk 1's start positions are never fewer than
# the players (the random draw would loop forever, as in the game), chunk
# 3's slots name parties and types. Probed: the lock, rand, ReleaseChunk,
# Set (on the local setup: stdcall; its fifth argument by the low byte,
# the original pushes EDX's upper bytes with it), AddPlayerId (local team),
# SetupLocalPlayer, ThrowHResult (the GUID failure) and the vector element
# members as for LoadSaveGame. The local start-position vector, the setup's
# and team's constructors, the vector code and the map name copy run.
NG_PLAYERS = 0x40000
NG_COMPUTERS = 0x40040
NG_MAP_NAME = 0x40080
NG_PLAYERS_DATA = 0x41000
NG_COMPUTERS_DATA = 0x41800
NG_MAP_NAME_BUFFER = 0x42000
NG_CHUNK_AT = {1: 0x30000, 2: 0x31000, 3: 0x32000}


def ng_get_chunk(machine, ecx, args, h):
    at = NG_CHUNK_AT.get(args[0])
    if at is None or h % 4 == 0:
        return 0
    return WORLD_BASE + at


def ng_team_find(machine, ecx, args, h):
    if ecx != WORLD_BASE + GSL_TEAMS or args[2] == 0:
        return
    length = struct.unpack("<I", bytes(machine.guest_read(WORLD_BASE + GSL_TEAMS + 0x14, 4)))[0]
    index = (0, 0, 1, length, length, length + 1, -1, (h >> 8) % 4)[h % 8]
    machine.guest_write(args[2], struct.pack("<i", index))


def ng_set_record(machine, ecx, args):
    return (*args[:4], args[4] & 0xFF, *args[5:])


NEW_GAME_CALLEES = {
    **GSL_ELEMENT_CALLEES, **GS_LOCK_CALLEES,
    0x0049ec80: (0, "stdcall", "probe"),                    # ~DirkPlayer (the local)
    0x004a04d0: (0, "stdcall", "probe"),                    # ~CTeam (the local)
    0x0061f802: (0, "cdecl", lambda h: (h >> 8) & 0x7FFF),  # rand
    0x004a60f0: (2, "thiscall", "probe", ng_get_chunk),     # Dirk::CMapFile::GetChunk
    0x004a6310: (2, "thiscall", "probe"),                   # ReleaseChunk
    0x00611050: (3, "thiscall", "throw", None, gsl_throw_hresult_record),  # Win32::ThrowHResult
    0x0049f120: (9, "stdcall", "probe", None, ng_set_record),  # Dirk::CPlayer::Set
    0x004a06d0: (1, "stdcall", "probe"),                    # CTeam::AddPlayerId
    0x00433e50: (2, "thiscall", "probe"),                   # SetupLocalPlayer
}


def ng_int_vector(at, data, length, entries, capacity_extra):
    fields = [(at, FAKE_VTABLE, 4), (at + 8, WORLD_BASE + data if length + capacity_extra else 0, 4),
              (at + 0xc, length + capacity_extra, 4), (at + 0x10, length, 4), (at + 0x14, length, 4),
              (at + 0x18, 5, 4)]
    return fields + [(data + 4 * k, value & 0xFFFFFFFF, 4) for k, value in enumerate(entries)]


def ng_settings(rng, pool, args):
    fields = gsl_vector(GSL_TEAMS, GSL_TEAM_BLOCK, 0.4)(rng, pool, args)
    fields += gsl_vector(GSL_PLAYERS, GS_SETUPS, 0.4)(rng, pool, args)
    if rng.random() < 0.3:
        fields += [(0x2c + 4, 0, 4), (0x2c + 8, 0, 4), (0x2c + 0xc, 0, 4)]
    else:
        length = rng.randrange(40)
        fields += [(0x2c + 4, WORLD_BASE + 0x35001, 4), (0x2c + 8, length, 4),
                   (0x2c + 0xc, length + rng.randrange(40), 4), (0x35001 + length, 0, 1)]
    name, _ = string_fields(rng, NG_MAP_NAME, NG_MAP_NAME_BUFFER)
    fields += name
    parties = rng.choice([0, 1, 1, 2, 2, 3, 4, 5])
    players = [rng.choice([0, 1, 1, 2, 3, 4]) for _ in range(parties)]
    if parties and rng.random() < 0.05:
        players[rng.randrange(parties)] = -1
    computers = [rng.randrange(max(p, 0) + 2) for p in players]
    computer_parties = parties if rng.random() < 0.7 else rng.randrange(parties + 1)
    fields += ng_int_vector(NG_PLAYERS, NG_PLAYERS_DATA, parties, players, rng.choice([0, 0, 2]))
    fields += ng_int_vector(NG_COMPUTERS, NG_COMPUTERS_DATA, computer_parties, computers[:computer_parties],
                            rng.choice([0, 0, 1, 2]))
    total = sum(p for p in players if p > 0)
    info = NG_CHUNK_AT[1]
    fields += [(info + 0xc, rng.choice([max(total, 1), total + 1, total + 3, 20]), 4),
               (info + 0x10, rng.choice([0, 1, 2, 3, rng.getrandbits(32)]), 4),
               (0x74, 0, 4)]  # overwritten by the start goods argument first
    positions = NG_CHUNK_AT[2]
    for k in range(24):
        fields.append((positions + 0x2d * k + 8, rng.choice([0, 1, 2, 3, 0xff, 0xff, rng.getrandbits(32)]), 4))
    setups = NG_CHUNK_AT[3]
    for k in range(max(total, 1) + 2):
        fields += [(setups + 0x29 + 2 * k, rng.choice([rng.randrange(max(parties, 1)), rng.randrange(8)]), 1),
                   (setups + 0x2a + 2 * k, rng.choice([0, 1, 2, 2, 3, rng.getrandbits(8)]), 1)]
    return fields


SPECS += [
    # Dead blocks: the cleanup after ThrowHResult 0x431ca1 (it never
    # returns); the players vector's out-of-range paths 0x431e39..0x431e7c
    # (the party is below its length) and the computers' index below 0
    # 0x431ee2 (the party is never negative); the team vector's length clamp
    # after its growth 0x432159 (the length equalled the old capacity).
    # new_fails: the computers vector's resize(1) (4 bytes) fails sometimes.
    Spec("GameSettings_NewGame", 0x00431ab0, "thiscall",
         [lambda rng, pool: rng.choice([0, 0, 1, 0x100]), string_bool, string_bool,
          lambda rng, pool: WORLD_BASE + NG_PLAYERS, lambda rng, pool: WORLD_BASE + NG_COMPUTERS,
          lambda rng, pool: WORLD_BASE + 0x50000, lambda rng, pool: WORLD_BASE + NG_MAP_NAME,
          lambda rng, pool: rng.choice([-1, -1, 0, 1, 2]) & 0xFFFFFFFF,
          lambda rng, pool: rng.choice([0, 0, 1, 2, 3]), anything, string_bool, string_bool, anything],
         eax_mask=0, presets=ng_settings, callees=NEW_GAME_CALLEES,
         virtuals={4: 1, 0x0c: (3, {0: ((0, 4),), 2: 4})}, virtual_effects={0x0c: ng_team_find},
         new_fails=0.1, new_fails_size=4,
         exempt_blocks=(0x431ca1, 0x431e39, 0x431e3d, 0x431e54, 0x431e61, 0x431e72, 0x431e76, 0x431e7a, 0x431e7c,
                        0x431ee2, 0x432159)),
]


# -- wip/listview-r10 batch 1: CListView cell setters, selection, hit tests,
# cell layout and removal (ui_list_view_setters.cpp). The list view at
# DLG_THIS; its element (the virtual base, fake vtable) at DLG_THIS + 0x59c
# behind the vbptr +4; the column and line vectors (fake vtables, slot 1
# probed) with their data in scratch slot 7, lengths and capacities small
# (often 0); columns of types 0..9, small (sometimes huge) x and widths,
# lines with small y, heights and disabled bytes; the dictionary slots
# (find: one of them or none) holding a fake cell or 0; listeners 0 or
# fake objects whose slot 0 is probed (FAKE_VTABLE + 0x100: 2 arguments,
# + 0x200: 3); line groups with a vbptr. The skip-list iterator of
# OnCellClicked (a stack object) is walked by an effect over LV_NODES.
# The IndexChecks run (S3.EXE's code; their resizes are probed).
LV_COLUMNS = DLG_COLUMNS
LV_LINES = DLG_COLUMNS + 0x200
LV_SLOTS = DLG_COLUMNS + 0x400
LV_CELL = DLG_COLUMNS + 0x480
LV_LISTENER2 = DLG_COLUMNS + 0x4c0
LV_LISTENER3 = DLG_COLUMNS + 0x4e0
LV_GROUP = DLG_COLUMNS + 0x500
LV_NODES = DLG_COLUMNS + 0x600
LV_NODE_COUNT = DLG_COLUMNS + 0x6f0
LV_TEXT = DLG_COLUMNS + 0x700     # SetCellText's string
LV_VIRTUALS = {0x00: 1, 0x04: 1, 0x100: 2, 0x200: 3}


def lv_slot_or_null(h):
    return 0 if h % 4 == 0 else WORLD_BASE + LV_SLOTS + 4 + 4 * ((h >> 8) % 8)


def lv_iterate(machine, ecx, args, h):
    step = int.from_bytes(machine.guest_read(ecx + 4, 4), "little")
    machine.guest_write(ecx + 4, ((step + 1) & 0xFFFFFFFF).to_bytes(4, "little"))
    count = int.from_bytes(machine.guest_read(WORLD_BASE + LV_NODE_COUNT, 4), "little")
    if step >= count:
        machine.guest_write(ecx + 0xc, bytes(4))
        return 0
    machine.guest_write(ecx + 0xc, (WORLD_BASE + LV_NODES + 0x10 * step + 8).to_bytes(4, "little"))
    return 1


LV_CALLEES = dict(DLG_CELL_CALLEES)
LV_CALLEES.update({
    0x60bab0: (1, "thiscall", lv_slot_or_null), 0x60bbe0: (1, "thiscall", lambda h: WORLD_BASE + LV_SLOTS + 4),
    0x60be20: (1, "thiscall", "probe"), 0x429940: (1, "thiscall", "probe"), 0x429960: (1, "thiscall", "probe"),
    0x41b810: (1, "thiscall", "probe"), 0x418b40: (1, "thiscall", "probe"), 0x401d60: (3, "thiscall", "probe"),
    # CStaticText::SetText's string by value: its allocator byte (the low
    # byte of a stack address in the original, 0 in ours) is not recorded.
    0x41c810: (4, "thiscall", "probe", None, lambda m, ecx, args: tuple(args[1:])),
    0x41d7c0: (1, "thiscall", "probe"), 0x41acb0: (1, "thiscall", "probe"), 0x41d9c0: (2, "thiscall", "probe"),
    0x41dbc0: (3, "thiscall", "probe"), 0x41ca20: (1, "thiscall", "probe"), 0x418380: (5, "thiscall", "probe"),
    0x415c80: (5, "thiscall", "probe"), 0x427600: (1, "thiscall", "this"), 0x4275e0: (0, "thiscall", "probe"),
    0x427800: (1, "thiscall", "this"), 0x4277d0: (0, "thiscall", "probe"), 0x425150: (0, "thiscall", "probe"),
    0x499df0: (0, "thiscall", "probe", lv_iterate),
})


def lv_callees_without(address):
    callees = dict(LV_CALLEES)
    del callees[address]
    return callees


def lv_small(rng, low, high):
    return (rng.getrandbits(32) if rng.random() < 0.1 else rng.randint(low, high)) & 0xFFFFFFFF


def lv_world(rng):
    out = dlg_vb(4, displacement=0x598)
    for vector, data in ((0xc8, LV_COLUMNS), (0xe4, LV_LINES)):
        out += [(DLG_THIS + vector, FAKE_VTABLE, 4), (DLG_THIS + vector + 8, WORLD_BASE + data, 4),
                (DLG_THIS + vector + 0xc, rng.choice([0, 0, 1, 3, 8]), 4),
                (DLG_THIS + vector + 0x10, rng.choice([0, 1, 3, 8]), 4),
                (DLG_THIS + vector + 0x14, rng.choice([0, 0, 1, 2, 5, 8]), 4)]
    column_listeners = rng.random() < 0.6  # all or none (OnCellClicked tests one entry, calls another)
    for k in range(8):
        column = LV_COLUMNS + 0x20 * k
        out += [(column + 4, rng.randrange(10), 4), (column + 8, lv_small(rng, -5, 60), 4),
                (column + 0x14, lv_small(rng, -10, 200), 4),
                (column + 0x18, WORLD_BASE + LV_LISTENER3 if column_listeners else 0, 4)]
        line = LV_LINES + 0x14 * k
        out += [(line + 4, lv_small(rng, -5, 40), 4), (line + 8, lv_small(rng, -10, 200), 4),
                (line + 0xc, rng.choice([0, 0, 1, 2]), 1),
                (line + 0x10, rng.choice([0, WORLD_BASE + LV_GROUP, WORLD_BASE + LV_GROUP]), 4)]
        out += [(LV_SLOTS + 4 * k, rng.choice([0, WORLD_BASE + LV_CELL, WORLD_BASE + LV_CELL]), 4),
                (LV_NODES + 0x10 * k, ((rng.randint(-2, 4) << 16) + rng.randrange(0x20000)) & 0xFFFFFFFF, 4),
                (LV_NODES + 0x10 * k + 4, 0x1000 + rng.randrange(4), 4)]
    out += [(LV_SLOTS + 32, 0, 4), (LV_NODE_COUNT, rng.randrange(9), 4), (LV_CELL, FAKE_VTABLE, 4),
            (LV_LISTENER2, FAKE_VTABLE + 0x100, 4), (LV_LISTENER3, FAKE_VTABLE + 0x200, 4),
            (LV_GROUP + 4, WORLD_BASE + MEMBER_VBTABLE, 4), (DLG_THIS + 0x38, FAKE_VTABLE, 4)]
    for listener in (0xb4, 0xb8, 0xc0):
        value = WORLD_BASE + (LV_LISTENER3 if listener == 0xc0 else LV_LISTENER2)
        out.append((DLG_THIS + listener, rng.choice([0, value, value]), 4))
    out += [(DLG_THIS + 0x190, lv_small(rng, -2, 6), 4),
            (DLG_THIS + 0x194, rng.choice([0xFFFFFFFF, lv_small(rng, -2, 8)]), 4),
            (DLG_THIS + 0x4f1, rng.choice([0, 0, 1, 2]), 1)]
    out += [(DLG_THIS + 0x4e0 + 4 * k, (rng.randint(-20, 100) if k < 2 else rng.randint(0, 400)) & 0xFFFFFFFF, 4)
            for k in range(4)]
    return out


def lv_cell_or_index(rng, pool):
    return 0x1000 + rng.randrange(5) if rng.random() < 0.5 else dlg_column_index(rng, pool)


def lv_line_or_none(rng, pool):
    return 0xFFFFFFFF if rng.random() < 0.25 else dlg_column_index(rng, pool)


def lv_point(rng):
    def coordinate():
        return rng.getrandbits(16) if rng.random() < 0.1 else rng.randrange(300)
    return coordinate() | (coordinate() << 16)


def lv_message(rng, pool):
    return rng.getrandbits(32)


def lv_handler_spec(name, address, **kwargs):
    """A message handler: `this` the element part (DLG_THIS + 0x59c), the
    message 5 dwords, the point in its third."""
    return Spec(name, address, "fastcall",
                [one_of(WORLD_BASE + DLG_THIS + 0x59c), anything, lv_message, lv_message,
                 lambda rng, pool: lv_point(rng), lv_message, lv_message],
                presets=dlg_presets(lv_world), callees=LV_CALLEES, virtuals=LV_VIRTUALS, eax_mask=0xFF, **kwargs)


def lv_spec(name, address, args, **kwargs):
    kwargs.setdefault("callees", LV_CALLEES)
    kwargs.setdefault("eax_mask", 0)
    return dlg_spec(name, address, args, presets=dlg_presets(lv_world, [(LV_TEXT + 4, 0, 12)]), virtuals=LV_VIRTUALS,
                    **kwargs)


# Dead blocks (exempt):
# - LV_IN_LOOP: the inlined operator[] check's out-of-range code where the
#   index is a loop counter below the vector's own length (the loops of
#   LayoutCells, SetSelection's highlight, the hit tests' column search
#   and their check after `column < count`): nothing in between changes
#   the length.
# - the bare variant's length clamp after growing an empty vector (its
#   length is 0 there; the bare resize leaves it): 0x4249a5, 0x424a10,
#   0x424bce, 0x424496.
# - SetCellText 0x42472b: base_insert failed after find failed (only out
#   of memory; the other setters jump to the same read without a block).
# - null tests of `this` (an element or the list view's start) before the
#   listener calls: 0x4271a0, 0x427312, 0x42734e, 0x426ee4.
# - OnCellClicked 0x4272a2, 0x4272cd, 0x4272ec: operator++ returned true
#   with no current node (it always sets one then).
# SetSelection ends at 0x4271cf; 0x4271e0 (OnScrollBarMoved) is a function
# start missing from the lists (re/ui_classes.md).
LV_IN_LOOP = {
    0x004270b3: (0x4270c3, 0x4270c7, 0x4270e1, 0x4270ed, 0x4270f2, 0x4270f5, 0x427101, 0x427105, 0x427109,
                 0x42710d, 0x42710f),
    0x004258f0: (0x425996, 0x42599a, 0x4259af, 0x4259bc, 0x4259d0, 0x4259d4, 0x4259d8, 0x4259da, 0x425a01,
                 0x425a05, 0x425a1a, 0x425a27, 0x425a2b, 0x425a3f, 0x425a43, 0x425a47, 0x425a49, 0x425a62,
                 0x425a66, 0x425a80, 0x425a8c, 0x425a91, 0x425a94, 0x425aa4, 0x425aa8, 0x425aac, 0x425ab0,
                 0x425ab2),
    0x004268d0: (0x426a00, 0x426a04, 0x426a19, 0x426a26, 0x426a2a, 0x426a3e, 0x426a42, 0x426a46, 0x426a48,
                 0x426ab4, 0x426ab8, 0x426ad2, 0x426ade, 0x426ae3, 0x426ae6, 0x426af2, 0x426af6, 0x426afa,
                 0x426afe, 0x426b00, 0x426b28, 0x426b2c, 0x426b41, 0x426b4d, 0x426b52, 0x426b55, 0x426b61,
                 0x426b65, 0x426b69, 0x426b6d, 0x426b6f),
    0x00426bb0: (0x426ceb, 0x426cef, 0x426d04, 0x426d11, 0x426d15, 0x426d29, 0x426d2d, 0x426d31, 0x426d33,
                 0x426d4c, 0x426d50, 0x426d65, 0x426d72, 0x426d76, 0x426d8a, 0x426d8e, 0x426d92, 0x426d94,
                 0x426df0, 0x426df4, 0x426e0e, 0x426e1a, 0x426e1f, 0x426e22, 0x426e2e, 0x426e32, 0x426e36,
                 0x426e3a, 0x426e3c, 0x426e5f, 0x426e63, 0x426e78, 0x426e89, 0x426e8e, 0x426e91, 0x426ea5,
                 0x426ea9, 0x426ead, 0x426eb1, 0x426eb3),
}
LV_REMOVE_CALLEES = lv_callees_without(0x4242a0)
del LV_REMOVE_CALLEES[0x4243b0]

SPECS += [
    lv_spec("CListView_SetCellText", 0x004245c0, [dlg_small_or_any, dlg_column_index, one_of(WORLD_BASE + LV_TEXT)],
            exempt_blocks=(0x0042472b,)),
    lv_spec("CListView_SetCellImage", 0x004248e0, [dlg_small_or_any, dlg_column_index, anything],
            exempt_blocks=(0x004249a5, 0x00424a10)),
    lv_spec("CListView_SetCellFrame", 0x00424ab0, [dlg_small_or_any, dlg_column_index, anything, anything, anything],
            exempt_blocks=(0x00424bce,)),
    lv_spec("CListView_SetSelection", 0x00426f60, [lv_line_or_none], callees=lv_callees_without(0x426f60),
            cover_until=0x004271d0, exempt_blocks=LV_IN_LOOP[0x004270b3] + (0x004271a0,)),
    lv_spec("CListView_OnCellClicked", 0x00427240, [lv_cell_or_index],
            exempt_blocks=(0x004272a2, 0x004272cd, 0x004272ec, 0x00427312, 0x0042734e)),
    lv_spec("CListView_LayoutCells", 0x004258f0, [], callees=lv_callees_without(0x4258f0), eax_mask=0xFFFFFFFF,
            exempt_blocks=LV_IN_LOOP[0x004258f0]),
    lv_spec("CListView_RemoveColumn", 0x004242a0, [dlg_column_index], callees=LV_REMOVE_CALLEES),
    lv_spec("CListView_RemoveLine", 0x004243b0, [dlg_column_index], callees=LV_REMOVE_CALLEES,
            exempt_blocks=(0x00424496,)),
    lv_handler_spec("CListView_OnLButtonDown", 0x004268d0, exempt_blocks=LV_IN_LOOP[0x004268d0]),
    lv_handler_spec("CListView_OnMessage13", 0x00426bb0, exempt_blocks=LV_IN_LOOP[0x00426bb0] + (0x00426ee4,)),
]


# -- wip/listview-r10 batch 2: LayoutLines and AddLine (ui_list_view_lines.cpp).
# The list view of batch 1 (lv_world) with every line's group set (a line
# always has one: CLine's constructor throws otherwise; LayoutLines'
# SetRect reads it without a test), small heights, the element's rect
# small, the default line height never 0 (it divides), the line vector's
# growth step 0, small or -1 (the capacity wraps: the only way AddLine's
# index differs from the new length). AddLine's CLine temporary is a stack
# object: its constructor's probe writes the fields; pointers to it are
# recorded as "stack".


def lv_stack_or(value):
    return "stack" if GS_STACK[0] <= value < GS_STACK[1] else value


def lv_line_construct(machine, ecx, args, h):
    machine.guest_write(ecx, struct.pack("<IIIB3xI", args[0], args[1], 0, args[2] & 0xFF, 0))


def lv_lines_world(rng):
    out = lv_world(rng)
    out += [(LV_LINES + 0x14 * k + 0x10, WORLD_BASE + LV_GROUP, 4) for k in range(8)]
    out += [(LV_LINES + 0x14 * k + 4, lv_small(rng, 1, 40), 4) for k in range(8)]
    element = DLG_THIS + 0x59c
    out += [(element + 8 + 4 * k, (rng.randint(-20, 100) if k % 2 == 0 else rng.randint(-20, 300)) & 0xFFFFFFFF, 4)
            for k in range(4)]
    out += [(DLG_THIS + 0x180, lv_small(rng, 0, 30), 4), (DLG_THIS + 0x4f2, rng.randrange(3), 1),
            (DLG_THIS + 0x184, rng.choice([rng.randint(1, 30), rng.randint(-30, -1) & 0xFFFFFFFF]), 4),
            (DLG_THIS + 0xe4 + 0x18, rng.choice([0, 0, 1, 2, 0xFFFFFFFF]), 4)]
    length = rng.choice([0, 1, 2, 5])
    out += [(DLG_THIS + 0xe4 + 0x14, length, 4),
            (DLG_THIS + 0xe4 + 0xc, length if rng.random() < 0.5 else rng.choice([0, 3, 8]), 4),
            (DLG_THIS + 0xdc, rng.randrange(4), 4)]
    return out


LV_LINE_CALLEES = dict(LV_CALLEES)
LV_LINE_CALLEES.update({
    0x4276d0: (3, "thiscall", "this", lv_line_construct),
    0x4277a0: (1, "thiscall", "this", None, lambda m, ecx, args: (lv_stack_or(args[0]),)),
    0x427800: (1, "thiscall", "this", None, lambda m, ecx, args: (lv_stack_or(args[0]),)),
    0x425ca0: (2, "thiscall", "probe"),
})
del LV_LINE_CALLEES[0x4252c0]


def lv_height(rng, pool):
    return 0xFFFFFFFF if rng.random() < 0.3 else rng.getrandbits(32)


# Dead blocks (exempt). LayoutLines: every inlined operator[] check's
# out-of-range code (all three loops run below the line count, which is the
# vector's length) and the null tests of a line's group (0x425443,
# 0x425708: never null, see above). AddLine: 0x42415f, a negative line
# count (a vector of 2^31 lines); 0x424201..0x424222, the loop shifting
# lines up: the index is the old length and a clamped length is below it,
# so length - 2 < index always.
LV_LAYOUT_LINES_DEAD = (
    0x4253e5, 0x4253e9, 0x4253fe, 0x42540b, 0x42540f, 0x425423, 0x425427, 0x42542b, 0x42542d, 0x425443, 0x4254d7,
    0x4254db, 0x4254f0, 0x4254fd, 0x425501, 0x425515, 0x425519, 0x42551d, 0x42551f, 0x42554b, 0x42554f, 0x425564,
    0x425571, 0x425575, 0x425589, 0x42558d, 0x425591, 0x425593, 0x4255b9, 0x4255bd, 0x4255d2, 0x4255df, 0x4255f3,
    0x4255f7, 0x4255fb, 0x4255fd, 0x425634, 0x425638, 0x42564d, 0x42565a, 0x42565e, 0x425672, 0x425676, 0x42567a,
    0x42567c, 0x4256a6, 0x4256aa, 0x4256c4, 0x4256d0, 0x4256d5, 0x4256d8, 0x4256e4, 0x4256e8, 0x4256ec, 0x4256f0,
    0x4256f2, 0x425708, 0x425727, 0x42572b, 0x425745, 0x425751, 0x425756, 0x425759, 0x425765, 0x425769, 0x42576d,
    0x425771, 0x425773, 0x4257e7, 0x4257eb, 0x425800, 0x425811, 0x425816, 0x425819, 0x425829, 0x42582d, 0x425831,
    0x425835, 0x425837)

SPECS += [
    dlg_spec("CListView_LayoutLines", 0x004252c0, [], presets=dlg_presets(lv_lines_world), callees=LV_LINE_CALLEES,
             virtuals=LV_VIRTUALS, exempt_blocks=LV_LAYOUT_LINES_DEAD),
    dlg_spec("CListView_AddLine", 0x004240f0, [lv_height, anything], presets=dlg_presets(lv_lines_world),
             callees={**LV_LINE_CALLEES, 0x4252c0: (0, "thiscall", "probe")}, virtuals=LV_VIRTUALS,
             exempt_blocks=(0x0042415f, 0x00424201, 0x0042420c, 0x00424222)),
]


# -- wip/listview-r10 batch 3: AddColumn, AddColumnWithTextId
# (ui_list_view_columns.cpp). The list view of batch 1; the CColumn
# constructor, insertAt and ~CColumn probed (the temporary column and the
# caption are stack objects: recorded as "stack", the caption by its
# allocator byte, length and text); TextAddress returns a text in scratch
# or null; the string members run (S3.EXE's code, the bump allocator).
LV_CAPTION_TEXT = DLG_COLUMNS + 0x780


def lv_caption_record(machine, ecx, args):
    allocator, ptr, length = struct.unpack("<B3xII", machine.guest_read(args[1], 12))
    text = bytes(machine.guest_read(ptr, length)) if ptr else b""
    return (args[0], lv_stack_or(args[1]), allocator, length, text, *args[2:])


def lv_caption_world(rng):
    text = rng.choice([b"", b"Name", b"a much longer column caption"])
    return lv_world(rng) + [(LV_CAPTION_TEXT + k, c, 1) for k, c in enumerate(text + b"\0")] + \
        [(DLG_THIS + 0x4f4, FAKE_VTABLE, 4), (DLG_THIS + 0x4f2, rng.randrange(3), 1)]


LV_COLUMN_CALLEES = dict(LV_CALLEES)
LV_COLUMN_CALLEES.update({
    0x4274c0: (5, "thiscall", "this", None, lv_caption_record),
    0x429210: (2, "thiscall", "probe", None, lambda m, ecx, args: (args[0], lv_stack_or(args[1]))),
    0x425ca0: (2, "thiscall", "probe"),
    0x5faaa0: (2, "thiscall", lambda h: 0 if h % 3 == 0 else WORLD_BASE + LV_CAPTION_TEXT),
})
del LV_COLUMN_CALLEES[0x401d60]  # the caption's assign runs

# Dead blocks (exempt), both: the bare index check's length clamp after
# growth (0x423cc5, 0x423ec4) and its negative index (0x423cdc, 0x423edb:
# the index is the column count). The caption's inlined destructor:
# AddColumn's caption is empty, so its erase never runs (0x423bfa,
# 0x423c24, 0x423c2e); AddColumnWithTextId's caption is never shared or
# frozen (its temporary released its reference; 0x423f2c, 0x423f31,
# 0x423faa, 0x423faf) and erase(0, npos) leaves 0 characters, so _Grow(0)
# is false and _Eos never runs (0x423f8d).
SPECS += [
    dlg_spec("CListView_AddColumn", 0x00423ab0, [lambda rng, pool: rng.randrange(9), anything, anything, anything],
             presets=dlg_presets(lv_caption_world), callees=LV_COLUMN_CALLEES, virtuals=LV_VIRTUALS, eax_mask=0,
             exempt_blocks=(0x00423bfa, 0x00423c24, 0x00423c2e, 0x00423cc5, 0x00423cdc)),
    dlg_spec("CListView_AddColumnWithTextId", 0x00423d30,
             [anything, lambda rng, pool: rng.randrange(9), anything, anything, anything],
             presets=dlg_presets(lv_caption_world), callees=LV_COLUMN_CALLEES, virtuals=LV_VIRTUALS, eax_mask=0,
             exempt_blocks=(0x00423ec4, 0x00423edb, 0x00423f2c, 0x00423f31, 0x00423f8d, 0x00423faa, 0x00423faf)),
]


# -- wip/listview-r10 batch 4: CreateCell (ui_list_view_cell_create.cpp).
# The list view of batch 1 (lv_lines_world: every line has a group), the
# column types 0..10 (9 and 10: no control). operator new is the bump
# allocator (sometimes failing: the out-of-memory throws end the run, the
# throw probed); the control constructors are probed and make the block an
# object (fake vtable, a vbptr to an element with the fake vtable); their
# stack arguments (the rect, the caption) recorded by their 16 bytes; the
# string members run.


def lv_stack_bytes(machine, ecx, args):
    return tuple(bytes(machine.guest_read(a, 16)) if GS_STACK[0] <= a < GS_STACK[1] else a for a in args)


def lv_make_control(machine, ecx, args, h):
    machine.guest_write(ecx, struct.pack("<II", FAKE_VTABLE, WORLD_BASE + MEMBER_VBTABLE))
    machine.guest_write(ecx + 0x59c, struct.pack("<I", FAKE_VTABLE))


LV_CELL_CALLEES = dict(LV_LINE_CALLEES)
del LV_CELL_CALLEES[0x401d60]  # the captions' assigns run
del LV_CELL_CALLEES[0x425ca0]
for _address, _count in ((0x41c3e0, 3), (0x41d7a0, 2), (0x41d960, 3), (0x41db90, 4), (0x418820, 9), (0x41abe0, 7),
                         (0x41b470, 5), (0x422830, 4), (0x422ef0, 2)):
    LV_CELL_CALLEES[_address] = (_count, "thiscall", "this", lv_make_control, lv_stack_bytes)
LV_CELL_CALLEES[0x610960] = (1, "thiscall", "throw")  # Win32::ThrowOutOfMemory (fastcall: ECX the expression)


def lv_edit_record(machine, ecx, args):
    # The string argument's first dword: its allocator byte (0x68, from
    # string("")'s argument) and three bytes of padding, which are stack
    # leftovers in the original: only the byte is recorded.
    return lv_stack_bytes(machine, ecx, list(args[:4]) + [args[4] & 0xFF] + list(args[5:]))


LV_CELL_CALLEES[0x418820] = (9, "thiscall", "this", lv_make_control, lv_edit_record)


def lv_caption_cell_record(machine, ecx, args):
    # The caption (argument 2, a stack string): its allocator byte's three
    # padding bytes are stack leftovers in the original, left out.
    recorded = list(lv_stack_bytes(machine, ecx, args))
    caption = bytes(machine.guest_read(args[1], 16))
    recorded[1] = caption[:1] + caption[4:]
    return tuple(recorded)


for _address in (0x41c3e0, 0x41b470):
    LV_CELL_CALLEES[_address] = LV_CELL_CALLEES[_address][:4] + (lv_caption_cell_record,)
# The resizes fail mostly, so that an empty vector stays empty through the
# called IndexChecks and the inlined checks' own growth runs.
for _address in (0x429a80, 0x429940, 0x429b50, 0x429960):
    LV_CELL_CALLEES[_address] = (1, "thiscall", lambda h: 1 if h % 5 == 0 else 0)


def lv_cell_world(rng):
    return lv_lines_world(rng) + [(LV_COLUMNS + 0x20 * k + 4, rng.randrange(11), 4) for k in range(8)] +         [(LV_GROUP, FAKE_VTABLE, 4)]


# Dead blocks (exempt): the empty captions' erase (0x425f44, 0x425f6e,
# 0x42643f, 0x426469); negative column or line indexes (callers pass counts
# and indexes below them: 0x4261a9, 0x42625e, 0x4263d2, 0x426502, 0x42660a,
# 0x426762); a null control after the out-of-memory throw, which never
# returns (0x426281, 0x426525, 0x42662d); the bare checks' length clamp
# after growing an empty vector (0x4265ef, 0x42674b). case_scale: an empty
# column vector with capacity 0 reaches the inlined checks' growth only
# when every called IndexCheck's resize failed before.
SPECS += [
    dlg_spec("CListView_CreateCell", 0x00425ca0, [lambda rng, pool: rng.randrange(6), lambda rng, pool: rng.randrange(6)],
             presets=dlg_presets(lv_cell_world), callees=LV_CELL_CALLEES, virtuals={**LV_VIRTUALS, 0x18: 1},
             eax_mask=0, new_fails=0.1, case_scale=4,
             exempt_blocks=(0x00425f44, 0x00425f6e, 0x0042643f, 0x00426469, 0x004261a9, 0x0042625e, 0x004263d2,
                            0x00426502, 0x0042660a, 0x00426762, 0x00426281, 0x00426525, 0x0042662d, 0x004265ef,
                            0x0042674b)),
]


# -- wip/listview-r10 batch 5: the CDialog, CProgressBar, CUpDown and
# CListView constructors (ui_control_constructors.cpp), all real C++ classes
# (lvc_built_spec). The object at DLG_THIS; the vbptrs S3.EXE's vbtables of
# the class (when "most derived" is 0 they are not written). The unwinding (a
# throwing callee) is compared in-process only: here a throw ends the run.
# LVC_CALLEES: for the static controls' constructors (TCC_CALLEES).
LVC_CALLEES = dict(DLG_CELL_CALLEES)
LVC_CALLEES.update({
    0x415610: (0, "thiscall", "this"), 0x4156b0: (0, "thiscall", "probe"),
    0x41a5a0: (5, "thiscall", "this"), 0x41e210: (0, "thiscall", "probe"),
    0x41c3e0: (3, "thiscall", "this", None, lv_caption_cell_record), 0x41c580: (0, "thiscall", "probe"),
    0x41abe0: (7, "thiscall", "this", None, lv_stack_bytes), 0x41e270: (0, "thiscall", "probe"),
    0x416f10: (1, "thiscall", "probe"), 0x417be0: (1, "thiscall", "probe"), 0x422c20: (0, "thiscall", "probe"),
    0x4168d0: (1, "thiscall", "probe"), 0x41df70: (3, "thiscall", "this", None, lv_stack_bytes),
    0x416c70: (2, "thiscall", "this", None, lv_stack_bytes), 0x4252c0: (0, "thiscall", "probe"),
})
LVC_CALLEES.pop(0x401d60, None)  # the captions' assigns run


def lvc_most(rng, pool):
    return rng.choice([0, 1, 1, 0x100, rng.getrandbits(32)])


def lvc_coordinate(rng, pool):
    return (rng.randint(-50, 700) if rng.random() < 0.9 else rng.getrandbits(32)) & 0xFFFFFFFF


# A control that is a real C++ class: the constructors of its bases and
# members run as code on both sides, what they call is probed.
LVC_BUILT_CALLEES = {0x4156e0: UICTL_RECT_PROBE, 0x416f10: (1, "thiscall", "probe"),
                     0x417be0: (1, "thiscall", "probe"), 0x422c20: (0, "thiscall", "probe")}


def lvc_built_spec(name, address, args, vbtable, group_vbtable, callees=None, surface=None, this=DLG_THIS, **kwargs):
    def world(rng):
        return [(this + 4, vbtable, 4), (this + 0x3c, group_vbtable, 4)] + \
            [(DLG_OTHER + 4 * k, lvc_coordinate(rng, None), 4) for k in range(4)] + (surface(rng) if surface else [])
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + this), anything, *args],
                presets=dlg_presets(world), callees=callees or LVC_BUILT_CALLEES, **kwargs)


LVC_RECT = one_of(WORLD_BASE + DLG_OTHER)

SPECS += [
    lvc_built_spec("CDialog_Construct", 0x00427850, [lvc_coordinate] * 4 + [anything, lvc_most], 0x006569f4, 0x006569ec),
    # Dead: the empty caption's erase (0x42308a, 0x4230b4; 0x4229c4,
    # 0x4229ee) and the null tests of the buttons' addresses (this + 0xfc,
    # + 0x17c: 0x422b25, 0x422b45). ignore_bytes: the label's allocator byte
    # (the low byte of a stack address).
    lvc_built_spec("CProgressBar_Construct", 0x00422ef0, [LVC_RECT, lvc_most], 0x00656804, 0x006567fc,
                   exempt_blocks=(0x0042308a, 0x004230b4), ignore_bytes=(DLG_THIS + 0xb4 + 0x28,)),
    lvc_built_spec("CUpDown_Construct", 0x00422830, [LVC_RECT, anything, anything, lvc_most], 0x0065675c, 0x00656754,
                   exempt_blocks=(0x004229c4, 0x004229ee, 0x00422b25, 0x00422b45),
                   ignore_bytes=(DLG_THIS + 0xb8 + 0x28,)),
    lvc_built_spec("CListView_Construct", 0x00423540,
                   [LVC_RECT, anything, lambda rng, pool: rng.choice([0xFFFFFFFF, rng.randrange(30)]), lvc_most],
                   0x00656900, 0x006568f8, callees={**LVC_BUILT_CALLEES, 0x4168d0: (1, "thiscall", "probe"),
                                                    0x4252c0: (0, "thiscall", "probe")}),
]


# -- wip/listview-r10 batch 6: the CVScrollBar constructor.
SPECS += [
    lvc_built_spec("CVScrollBar_Construct", 0x0041df70, [LVC_RECT, anything, lvc_most], 0x00656494, 0x0065648c,
                   exempt_blocks=(0x0041e1b0,)),  # the up button's address (this + 0xb8) tested for null: dead
]


# -- wip/dialog-r10: the GDI text code (ui_text_draws.cpp, ui_dialog_fonts.cpp,
# ui_edit_text.cpp). The surfaces at DLGT_SURFACES (a few addresses: the
# VERIFY messages' allocator byte is the low byte of the surface or clip
# pointer) share one IDirectDrawSurface (FAKE_VTABLE: GetDC 0x44 writes a DC,
# ReleaseDC 0x68) and owner; GDI calls are API probes; a failed VERIFY ends
# the run in Win32::ThrowWin32Error's throw (the exception object compared).
# Dialog::Font / Color read random tables. --
DLGT_SURFACES = (GDI_SURFACE, GDI_SURFACE + 0x105, GDI_SURFACE + 0x2a9)
DLGT_CLIPS = (GDI_RECT, GDI_RECT + 0x37)


def dlgt_surface_fields(rng):
    out = [(GDI_IFACE, FAKE_VTABLE, 4), (GDI_OWNER, FAKE_VTABLE, 4)]
    for surface in DLGT_SURFACES:
        out += [(surface + 8, WORLD_BASE + GDI_IFACE, 4), (surface + 0xc, WORLD_BASE + GDI_OWNER, 4)]
    return out


def dlgt_globals(rng, pool, args):
    """The font table (16 fonts) and the colour table (14 colours)."""
    return ([(0x007a809c + 4 * i, rng.choice([0, rng.getrandbits(32)]), 4) for i in range(16)] +
            [(0x007a8064 + 4 * i, rng.getrandbits(32), 4) for i in range(14)] +
            [(0x007a823c, WORLD_BASE + rng.choice(DLGT_SURFACES), 4)])


def dlgt_coord(rng, pool):
    return rng.choice([0, rng.randint(-20, 700), rng.randint(-20, 700), rng.getrandbits(32)]) & 0xFFFFFFFF


DLGT_VIRTUALS = {0x00: 1, 0x0c: 0,
                 0x44: (2, {1: 0}, {"com": True, "returns": hresult_from}),
                 0x68: (2, {}, {"com": True, "returns": hresult_from})}
DLGT_VIRTUAL_EFFECTS = {0x44: gdi_write_dc}
DLGT_CALLEES = {**EXCEPTION_CTORS}


def dlgt_label_state(rng, pool, args):
    """A CStaticText at GDI_THIS: rect, own colour flag and colour,
    highlight, text, format, font type."""
    out = dlgt_surface_fields(rng) + gdi_rect_fields(rng, GDI_THIS + 8)
    for offset in DLGT_CLIPS:
        out += gdi_rect_fields(rng, offset)
    out += [(GDI_THIS + 0x20, rng.choice([0, 0, 1, 0x80]), 1), (GDI_THIS + 0x24, rng.getrandbits(32), 4),
            (GDI_THIS + 0x38, rng.choice([0, 0, 1, 0xff]), 1), (GDI_THIS + 0x3c, rng.getrandbits(32), 4),
            (GDI_THIS + 0x40, rng.choice([5, 5, 5, 5, 5, 5, 7, 7, 7, 12, 12, 12, 0, 1, 2, 6, 11, 13]), 4)]
    fields, _ = string_fields(rng, GDI_THIS + 0x28, GDI_TEXT)
    return out + fields


# The blocks after a VERIFY's Win32::ThrowWin32Error (destroying its
# message) run only if the throw returned: exempt (DLGT_AFTER_THROW).
DLGT_AFTER_THROW = {
    "CScreenElement_GetClippedDC": (0x00415e26, 0x00415f48, 0x0041603f),
    "CStaticText_Draw": (0x0041cbe9, 0x0041cd27, 0x0041ce4a, 0x0041cf6d, 0x0041d090, 0x0041d1b7, 0x0041d32a,
                         0x0041d4ae, 0x0041d5fa, 0x0041d62b, 0x0041d71e),
    "CScreenElement_GetLineHeight": (0x00416a42, 0x00416b82, 0x00416bad, 0x00416bb7, 0x00416bbb, 0x00416bc1, 0x00416bca),
}

SPECS += [
    Spec("CScreenElement_GetClippedDC", 0x00415cd0, "fastcall",
         [anything, anything, one_of(*[WORLD_BASE + s for s in DLGT_SURFACES]),
          dlgt_coord, dlgt_coord, dlgt_coord, dlgt_coord],
         presets=lambda rng, pool, args: dlgt_surface_fields(rng),
         exempt_blocks=DLGT_AFTER_THROW["CScreenElement_GetClippedDC"],
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS, callees=DLGT_CALLEES),
    Spec("CStaticText_Draw", 0x0041ca70, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, one_of(*[WORLD_BASE + s for s in DLGT_SURFACES]),
          one_of(*[WORLD_BASE + c for c in DLGT_CLIPS]), anything],
         presets=dlgt_label_state, globals=dlgt_globals, case_scale=3,
         exempt_blocks=DLGT_AFTER_THROW["CStaticText_Draw"],
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS, callees=DLGT_CALLEES),
    Spec("CScreenElement_GetLineHeight", 0x004168d0, "fastcall", [anything, anything, anything],
         presets=lambda rng, pool, args: dlgt_surface_fields(rng), globals=dlgt_globals,
         exempt_blocks=DLGT_AFTER_THROW["CScreenElement_GetLineHeight"],
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS, callees=DLGT_CALLEES),
]


def dlgt_text_view_state(rng, pool, args):
    """A CTextView at GDI_THIS: vbptr +4 to its element, client rect, line
    height (never 0), line limit (often none), format, a text with some
    newlines."""
    out = dlgt_surface_fields(rng) + gdi_rect_fields(rng, GDI_THIS + 0x3f0)
    out += [(GDI_THIS + 4, WORLD_BASE + GDI_TABLE, 4), (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS + 4)) & 0xFFFFFFFF, 4),
            (GDI_THIS + 0x40c, rng.choice([rng.randint(1, 30), rng.randint(1, 30), rng.randint(-5, -1)]) & 0xFFFFFFFF,
             4),
            (GDI_THIS + 0x420, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, rng.randint(0, 12), rng.getrandbits(32)]), 4),
            (GDI_THIS + 0x428, rng.getrandbits(32), 4)]
    fields, ptr = string_fields(rng, GDI_THIS + 0x410, GDI_TEXT)
    out += fields
    length = next(v for o, v, w in fields if o == GDI_THIS + 0x418)
    if ptr == WORLD_BASE + GDI_TEXT + 1 and length:
        for _ in range(rng.randrange(4)):
            out.append((GDI_TEXT + 1 + rng.randrange(length), 0x0A, 1))
    return out


DLGT_AFTER_THROW["CTextView_Reflow"] = (0x00421015,)
# Also dead in Reflow: 0x4210f3 (the newline string without a buffer: it
# always has one after assign(1, newline)) and 0x4211bd (its inlined
# destructor's _Grow(0, false) is never true: erase(0, npos) keeps nothing).
DLGT_REFLOW_DEAD = (0x004210f3, 0x004211bd)

SPECS += [
    # The code after its ret 4 (0x421260) is another function.
    Spec("DirectX_CSurface_ReleaseDC", 0x00421210, "fastcall",
         [one_of(*[WORLD_BASE + s for s in DLGT_SURFACES]), anything, anything], cover_until=0x00421252,
         presets=lambda rng, pool, args: dlgt_surface_fields(rng),
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS, callees=DLGT_CALLEES, eax_mask=0),
    Spec("CTextView_Reflow", 0x00420eb0, "fastcall", [one_of(WORLD_BASE + GDI_THIS), anything],
         presets=dlgt_text_view_state, globals=dlgt_globals,
         exempt_blocks=DLGT_AFTER_THROW["CTextView_Reflow"] + DLGT_REFLOW_DEAD,
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS, callees=DLGT_CALLEES),
]


def dlgt_text_view_draw_state(rng, pool, args):
    """CTextView::Draw's `this` at GDI_THIS (the view + 0x434): vbptr
    this - 0x430 to the element, client rect, first line, line height,
    format, text, the clip rects."""
    out = dlgt_surface_fields(rng) + gdi_rect_fields(rng, GDI_THIS - 0x44)
    for offset in DLGT_CLIPS:
        out += gdi_rect_fields(rng, offset)
    out += [(GDI_THIS - 0x430, WORLD_BASE + GDI_TABLE, 4),
            (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS - 0x430)) & 0xFFFFFFFF, 4),
            (GDI_THIS - 0x34, rng.choice([0, rng.randint(0, 20), rng.getrandbits(32)]), 4),
            (GDI_THIS - 0x28, rng.choice([rng.randint(1, 30), rng.getrandbits(32)]), 4),
            (GDI_THIS - 0xc, rng.getrandbits(32), 4)]
    fields, _ = string_fields(rng, GDI_THIS - 0x24, GDI_TEXT)
    return out + fields


DLGT_AFTER_THROW["CTextView_Draw"] = (0x0042145c, 0x00421557, 0x0042164d, 0x0042174a, 0x00421859, 0x0042196d)

SPECS += [
    Spec("CTextView_Draw", 0x004212b0, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, one_of(*[WORLD_BASE + s for s in DLGT_SURFACES]),
          one_of(*[WORLD_BASE + c for c in DLGT_CLIPS]), anything],
         presets=dlgt_text_view_draw_state, globals=dlgt_globals, case_scale=2,
         exempt_blocks=DLGT_AFTER_THROW["CTextView_Draw"],
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS,
         callees={**DLGT_CALLEES, 0x417480: GDI_DRAW_CALLEES[0x417480]}),
]


DLGT_ITEMS = GDI_TEXT + 0x800  # the list box's item strings (16 bytes each)
DLGT_ITEM_TEXT = GDI_TEXT + 0xc00  # their characters (0x40 each)


def dlgt_list_box_state(rng, pool, args):
    """CListBox::Draw's `this` at GDI_THIS (the element part): vbptr
    this - 0x440, the from-top flag, line height, item rect, first visible
    (at most the count: IndexCheck's out-of-range path is not this spec's),
    visible rows, selection, the item vector (this - 0x24: items at +8,
    count +0x14), the clip rects."""
    out = dlgt_surface_fields(rng) + gdi_rect_fields(rng, GDI_THIS - 0x48)
    for offset in DLGT_CLIPS:  # mostly the whole screen: the item box is then rarely empty
        if rng.random() < 0.7:
            out += [(offset + 4 * k, v, 4) for k, v in enumerate((0, 0, 1024, 768))]
        else:
            out += gdi_rect_fields(rng, offset)
    count = rng.choice([0, 1, 2, 5, 5, 8, 8, rng.randrange(9)])
    first = rng.randint(0, count)
    out += [(GDI_THIS - 0x440, WORLD_BASE + GDI_TABLE, 4),
            (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS - 0x440)) & 0xFFFFFFFF, 4),
            (GDI_THIS - 0x54, rng.choice([0, 0, 1, 0x80]), 1),
            (GDI_THIS - 0x50, rng.choice([rng.randint(0, 30), rng.getrandbits(32)]), 4),
            (GDI_THIS - 0x34, first, 4),
            (GDI_THIS - 0x30, rng.choice([0, 1, 3, 9, rng.randrange(12)]), 4),
            (GDI_THIS - 0x2c, rng.choice([0, 1, 2, first, first, first, first, first, first, first + 1,
                                          0xFFFFFFFF, rng.getrandbits(32)]), 4),
            (GDI_THIS - 0x24, FAKE_VTABLE, 4), (GDI_THIS - 0x24 + 8, WORLD_BASE + DLGT_ITEMS, 4),
            (GDI_THIS - 0x10, count, 4)]
    for k in range(count):
        item = DLGT_ITEMS + 16 * k
        length = rng.choice([0, 1, 5, 12, 0x30])
        text = DLGT_ITEM_TEXT + 0x40 * k
        out += [(item + 4, 0 if length == 0 and rng.random() < 0.5 else WORLD_BASE + text + 1, 4),
                (item + 8, length, 4), (item + 12, length, 4)]
        out += [(text + 1 + i, rng.randint(0x20, 0x7e), 1) for i in range(length)] + [(text + 1 + length, 0, 1)]
    return out


# CListBox::Draw: after-throw blocks, and 0x41f89a, the compiler's null
# test of the "" literal 0x7a7868 (never taken).
DLGT_AFTER_THROW["CListBox_Draw"] = (0x0041f89a, 0x0041f8e2, 0x0041f9f5, 0x0041fb03, 0x0041fc19, 0x0041fd8b,
                                     0x0041fecf, 0x0042000c, 0x00420140, 0x0042016d, 0x004202bb)

SPECS += [
    Spec("CListBox_Draw", 0x0041f700, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, one_of(*[WORLD_BASE + s for s in DLGT_SURFACES]),
          one_of(*[WORLD_BASE + c for c in DLGT_CLIPS]), anything],
         presets=dlgt_list_box_state, globals=dlgt_globals, case_scale=3,
         exempt_blocks=DLGT_AFTER_THROW["CListBox_Draw"],
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS,
         callees={**DLGT_CALLEES, 0x417480: GDI_DRAW_CALLEES[0x417480]}),
]


def dlgt_text_button_state(rng, pool, args):
    """CTextButton::Draw's `this` at GDI_THIS (the element part): vbptr
    this - 0x70, the pressed/checked bytes of the button part (this - 0x74),
    the text (this - 0x18), the font id (this - 8), the area rects."""
    out = dlgt_surface_fields(rng)
    for offset in DLGT_CLIPS:
        out += gdi_rect_fields(rng, offset)
    out += [(GDI_THIS - 0x70, WORLD_BASE + GDI_TABLE, 4),
            (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS - 0x70)) & 0xFFFFFFFF, 4),
            (GDI_THIS - 0x74 + 0x49, rng.choice([0, 0, 1]), 1), (GDI_THIS - 0x74 + 0x4a, rng.choice([0, 0, 1]), 1),
            (GDI_THIS - 0x8, rng.choice([10, 10, 0, 1, 2, 5, 8, 9, 11, 13]), 4)]
    fields, _ = string_fields(rng, GDI_THIS - 0x18, GDI_TEXT)
    return out + fields


SPECS += [
    Spec("CTextButton_Draw", 0x0041b980, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, one_of(*[WORLD_BASE + s for s in DLGT_SURFACES]),
          one_of(*[WORLD_BASE + c for c in DLGT_CLIPS]), anything],
         presets=dlgt_text_button_state, globals=dlgt_globals, case_scale=2,
         # After-throw blocks, and 0x41ba97, the "" literal's null test.
         exempt_blocks=(0x0041ba97, 0x0041badf, 0x0041bc07, 0x0041bd30, 0x0041be48, 0x0041bfd1, 0x0041c0fe,
                        0x0041c22b, 0x0041c356),
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS,
         callees={**DLGT_CALLEES, 0x41ad70: (3, "thiscall", "probe", None, gdi_rect_record(1))}),
]


# -- CEditControl's keys and characters (ui_edit_text.cpp): `this` (the
# element part) at GDI_THIS, the control at this - 0x70, vbptr this - 0x6c
# to the element (FAKE_VTABLE: Invalidate 0x1c), the change functor a fake
# object; ScrollToCursor is probed. --
DLGT_FUNCTOR = GDI_REGION + 0x4800


def dlgt_edit_state(rng, pool, args):
    out = [(GDI_THIS - 0x6c, WORLD_BASE + GDI_TABLE, 4),
           (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS - 0x6c)) & 0xFFFFFFFF, 4), (GDI_ELEMENT, FAKE_VTABLE, 4),
           (DLGT_FUNCTOR, FAKE_VTABLE, 4),
           (GDI_THIS - 0x64, rng.choice([0, 0, 0, 1]), 1), (GDI_THIS - 0x38, rng.choice([0, WORLD_BASE + DLGT_FUNCTOR]), 4),
           (GDI_THIS - 0x2c, rng.choice([0, 1, 1]), 1), (GDI_THIS - 0x28, rng.choice([0, 0, 0, 1]), 1)]
    fields, _ = wstring_fields(rng, GDI_THIS - 0x24, GDI_TEXT)
    out += fields
    length = next(v for o, v, w in fields if o == GDI_THIS - 0x24 + 8)
    cursor = rng.choice([0, length, length - 1, rng.randint(0, max(length, 0)), length + 1, rng.getrandbits(32)])
    return out + [(GDI_THIS - 0x10, cursor & 0xFFFFFFFF, 4)]


def dlgt_key(rng, pool):
    return rng.choice([0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x2d, 0x2e, 0x2e, 0x2e, 0x22, 0x2f, 0x41, 0x90,
                       rng.getrandbits(32)])


SPECS += [
    Spec("CEditControl_OnKeyDown", 0x00418fe0, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, one_of(1, 0x101, 0xab01), dlgt_key, anything, anything, anything],
         presets=dlgt_edit_state, cover_until=0x00419255,
         # Dead: 0x419088 (_Grow(0, true) for L"" is false), 0x41917b (the
         # joined text is always shared by the assign, so its release only
         # decrements), 0x4191dc/0x4191e0 (the tail, a part of the text, is
         # never shared, so it is always freed).
         exempt_blocks=(0x00419088, 0x0041917b, 0x004191dc, 0x004191e0),
         virtuals={0x00: 1, 0x1c: 0}, callees={0x419630: (0, "thiscall", "probe")}),
]


def dlgt_char_state(rng, pool, args):
    out = dlgt_edit_state(rng, pool, args)
    length = next(v for o, v, w in out if o == GDI_THIS - 0x24 + 8)
    return out + [(GDI_THIS - 0x2b, rng.choice([0, 0, 1]), 1), (GDI_THIS - 0x2a, rng.choice([0, 1]), 1),
                  (GDI_THIS - 0x8, rng.choice([0, length, length + 1, 0x20, rng.getrandbits(32)]) & 0xFFFFFFFF, 4)]


def dlgt_char_word(rng, pool):
    """Message dword 1: the backspace byte (+4) and the character's low word
    (+6): letters, digits, controls, Latin-1, 0xffff (the CRT's table path
    only: characters from 0x100 on would call GetStringTypeW)."""
    char = rng.choice([0x41, 0x7a, 0x35, 0x20, 0x2e, 0x08, 0x0d, 0x7f, 0xe4, 0xdf, 0xa0, 0xffff,
                       rng.randrange(0x100)])
    low = rng.choice([8, 8, 0, rng.getrandbits(8)])
    return (char << 16) | (rng.getrandbits(8) << 8) | low


SPECS += [
    Spec("CEditControl_OnChar", 0x00419280, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, one_of(3, 0x103), dlgt_char_word, anything, anything, anything],
         presets=dlgt_char_state,
         # MB_CUR_MAX 1 or 2; the CRT's ctype table pointer (0x7a5f84) half
         # the time at random world words, so that characters 0x80..0xff get
         # classes (the C locale gives them none).
         globals=lambda rng, pool, args: [(0x007a5808, rng.choice([1, 1, 2]), 4)] + (
             [(0x007a5f84, WORLD_BASE + GDI_REGION + 0x8000, 4)] if rng.random() < 0.5 else []),
         # Dead: 0x4195dd (the control part's null test), 0x41953c (the
         # joined text is shared by the assign: its release decrements),
         # 0x4195a0/0x4195a4 (the tail, a later part of the text, is never
         # shared: it is freed).
         exempt_blocks=(0x004195dd, 0x0041953c, 0x004195a0, 0x004195a4),
         virtuals={0x00: 1, 0x1c: 0},
         callees={0x419630: (0, "thiscall", "probe"), 0x41a570: (0, "thiscall", "probe")}),
]


def dlgt_scroll_state(rng, pool, args):
    """CEditControl::ScrollToCursor's control at GDI_THIS: vbptr +4 (the
    element at GDI_ELEMENT; its rect gives the width), the wide text +0x4c,
    first visible +0x5c, cursor +0x60 (at most a little past the end: from
    far past it the scroll would walk there in steps of 3)."""
    out = dlgt_surface_fields(rng) + gdi_rect_fields(rng, GDI_ELEMENT + 8)
    out += [(GDI_THIS + 4, WORLD_BASE + GDI_TABLE, 4), (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS + 4)) & 0xFFFFFFFF, 4)]
    # The text: no zero characters (WideToNarrowString would loop for ever),
    # ASCII, Latin-1 and some above 0xff (wcstombs's -1).
    length = rng.choice([0, 1, 3, 10, 25, rng.randrange(60)])
    out += [(GDI_THIS + 0x4c, rng.getrandbits(8), 1), (GDI_THIS + 0x4c + 4, WORLD_BASE + GDI_TEXT + 2, 4),
            (GDI_THIS + 0x4c + 8, length, 4), (GDI_THIS + 0x4c + 12, length, 4), (GDI_TEXT + 1, 0, 1)]
    for k in range(length):
        roll = rng.random()
        word = rng.randrange(0x20, 0x7f) if roll < 0.8 else (rng.randrange(0x80, 0x100) if roll < 0.95
                                                              else rng.randrange(0x100, 0x10000))
        out.append((GDI_TEXT + 2 + 2 * k, word, 2))
    out.append((GDI_TEXT + 2 + 2 * length, 0, 2))
    cursor = rng.randint(0, length + 4)
    first = rng.choice([0, cursor, cursor, cursor, cursor + 2, max(cursor - 10, 0), rng.randint(0, length + 4),
                        -3 & 0xFFFFFFFF])
    return out + [(GDI_THIS + 0x5c, first & 0xFFFFFFFF, 4), (GDI_THIS + 0x60, cursor, 4)]


SPECS += [
    # The CRT's wcstombs is probed as in WideToNarrowString's spec.
    Spec("CEditControl_ScrollToCursor", 0x00419630, "fastcall", [one_of(WORLD_BASE + GDI_THIS), anything],
         presets=dlgt_scroll_state, globals=dlgt_globals, case_scale=3,
         # After-throw blocks 0x41976e and 0x4199a0; dead 0x419871 (a
         # non-empty copy without a buffer). The step back (0x4199fc) needs
         # first == cursor and a negative fit count from the probe.
         exempt_blocks=(0x0041976e, 0x004199a0, 0x00419871),
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS, callees={**DLGT_CALLEES, **W2N_CALLEES}, eax_mask=0),
]


def dlgt_wide_text(rng, offset, buffer):
    """A wide string at world `offset`, characters at `buffer` + 2 (count
    byte 0): no zero characters (WideToNarrowString would loop for ever),
    ASCII, Latin-1, a few above 0xff. Returns (fields, length)."""
    length = rng.choice([0, 1, 3, 10, 25, rng.randrange(60)])
    out = [(offset, rng.getrandbits(8), 1), (offset + 4, WORLD_BASE + buffer + 2, 4), (offset + 8, length, 4),
           (offset + 12, length, 4), (buffer + 1, 0, 1)]
    for k in range(length):
        roll = rng.random()
        word = rng.randrange(0x20, 0x7f) if roll < 0.8 else (rng.randrange(0x80, 0x100) if roll < 0.95
                                                              else rng.randrange(0x100, 0x10000))
        out.append((buffer + 2 + 2 * k, word, 2))
    out.append((buffer + 2 + 2 * length, 0, 2))
    return out, length


def dlgt_edit_draw_state(rng, pool, args):
    """CEditControl::Draw's `this` at GDI_THIS (the element part): vbptr
    this - 0x6c to the element (its focus byte), the password byte, the
    text, first visible (within the text: past it substr throws), cursor."""
    out = dlgt_surface_fields(rng)
    for offset in DLGT_CLIPS:
        out += gdi_rect_fields(rng, offset)
    out += [(GDI_THIS - 0x6c, WORLD_BASE + GDI_TABLE, 4),
            (GDI_TABLE + 4, (GDI_ELEMENT - (GDI_THIS - 0x6c)) & 0xFFFFFFFF, 4),
            (GDI_ELEMENT + 0x1c, rng.choice([0, 1, 1, 1]), 1), (GDI_THIS - 0x29, rng.choice([0, 0, 1]), 1)]
    fields, length = dlgt_wide_text(rng, GDI_THIS - 0x24, GDI_TEXT)
    first = rng.choice([0, 0, rng.randint(0, length), length])
    cursor = rng.choice([first, first + 1, rng.randint(first, length + 2), rng.randint(0, length), length])
    return out + fields + [(GDI_THIS - 0x14, first, 4), (GDI_THIS - 0x10, cursor, 4)]


def dlgt_pen_globals(rng, pool, args):
    return dlgt_globals(rng, pool, args) + [(0x007a8240, rng.choice([0, rng.getrandbits(32) | 1,
                                                                     rng.getrandbits(32) | 1]), 4)]


SPECS += [
    Spec("CEditControl_Draw", 0x00419b80, "fastcall",
         [one_of(WORLD_BASE + GDI_THIS), anything, one_of(*[WORLD_BASE + s for s in DLGT_SURFACES]),
          one_of(*[WORLD_BASE + c for c in DLGT_CLIPS]), anything],
         presets=dlgt_edit_draw_state, globals=dlgt_pen_globals, case_scale=2,
         # After-throw blocks (a VERIFY's message destroyed after the throw).
         exempt_blocks=(0x00419de2, 0x00419eec, 0x00419fe4, 0x0041a17c, 0x0041a27e, 0x0041a372, 0x0041a482,
                        0x0041a511),
         virtuals=DLGT_VIRTUALS, virtual_effects=DLGT_VIRTUAL_EFFECTS,
         callees={**DLGT_CALLEES, **W2N_CALLEES, 0x4187d0: (3, "thiscall", "probe", None, gdi_rect_record(1))}, eax_mask=0),
]


# -- wip/dialog-r11: the text control constructors and ~CStaticSurface
# (ui_text_control_constructors.cpp). The object at DLG_THIS; the base and
# member constructors probed (returning this; rects recorded by their 16
# bytes), as LVC_CALLEES; the vbptr at +4 S3.EXE's vbtable of the class,
# the members' vbptrs (+0xbc, +0xc4, +0x14c, +0x1cc) to MEMBER_VBTABLE. The
# unwinding (a throwing callee) is compared in-process only.
def tcc_blt_record(machine, ecx, args):
    # DDBlt's DDBLTFX (argument 5, on the stack): only dwSize and
    # dwFillColor are written, the rest is the caller's stack.
    fx = args[4]
    return tuple(args[:4]) + (bytes(machine.guest_read(fx, 4)), bytes(machine.guest_read(fx + 0x50, 4)))


TCC_CALLEES = dict(LVC_CALLEES)
TCC_CALLEES.update({
    0x41c3c0: (1, "thiscall", "this", None, lv_stack_bytes), 0x415660: (1, "thiscall", "this", None, lv_stack_bytes),
    0x417fe0: (5, "thiscall", "this"), 0x4180a0: (0, "thiscall", "probe"),
    0x41eff0: (0, "thiscall", "probe"), 0x41e380: (3, "thiscall", "probe"), 0x420d90: (0, "thiscall", "probe"),
    0x4168d0: (1, "thiscall", lambda h: 1 + h % 40),  # a line height (never 0: the constructors divide by it)
    0x418820: (9, "thiscall", "this", None, lv_edit_record), 0x421f30: (0, "thiscall", "probe"),
    0x41ea20: (6, "thiscall", "this"), 0x421fa0: (0, "thiscall", "probe"), 0x41f550: (0, "thiscall", "probe"),
    0x428c10: (1, "thiscall", "this"), 0x409d50: (0, "thiscall", "probe"),
    0x60b840: (0, "thiscall", "probe"),  # NarrowToWideString (fastcall; EDX, the text's stack address, not recorded)
    0x5bfab0: (0, "thiscall", "this"), 0x5bfaf0: (2, "thiscall", "probe"), 0x5bf2b0: (1, "thiscall", "probe"),
    0x601270: (0, "thiscall", "probe"), 0x61f9f0: (5, "cdecl", "probe"), 0x5b7000: (1, "thiscall", "probe"),
    0x5b70c0: (1, "thiscall", "probe"), 0x5bf0c0: (5, "thiscall", "probe", None, tcc_blt_record),
    0x416870: (0, "cdecl", "probe"), 0x610960: (1, "thiscall", "throw"),
})


# CEditControl's bases (real C++ classes of ours) run as code on both sides.
TCC_EDIT_CALLEES = {address: entry for address, entry in TCC_CALLEES.items()
                    if address not in (0x418820, 0x415660, 0x4156b0, 0x417fe0, 0x4180a0)}
TCC_EDIT_CALLEES[0x4156e0] = UICTL_RECT_PROBE


# The controls with a CScreenGroup part, real C++ classes too (lvc_built_spec).
TCC_BUILT_CALLEES = {**LVC_BUILT_CALLEES, **{address: TCC_CALLEES[address] for address in
                                             (0x41e380, 0x420d90, 0x41f550, 0x4168d0, 0x60b840)}}
# With a list box, which measures its font itself (the GDI text specs' callees).
TCC_LISTBOX_CALLEES = {**{k: v for k, v in TCC_BUILT_CALLEES.items() if k != 0x4168d0}, **DLGT_CALLEES}
TCC_LISTBOX = {"globals": dlgt_globals, "callees": TCC_LISTBOX_CALLEES, "surface": dlgt_surface_fields,
               "virtuals": DLGT_VIRTUALS, "virtual_effects": DLGT_VIRTUAL_EFFECTS}
TCC_DROPDOWN_VTABLES = tuple(DLG_THIS + at + i for at in (0, 0x38, 0x668, 0x66c) for i in range(4))

def tcc_world(vbtable):
    def part(rng):
        out = [(DLG_THIS + 4, vbtable, 4), (MEMBER_VBTABLE + 4, 0x100, 4), (DLG_THIS + 0xb8, FAKE_VTABLE, 4)]
        out += [(DLG_THIS + at, WORLD_BASE + MEMBER_VBTABLE, 4) for at in (0xbc, 0xc4, 0x14c, 0x1cc)]
        out += [(DLG_THIS + at + 0x100, FAKE_VTABLE, 4) for at in (0xbc, 0xc4, 0x14c, 0x1cc)]
        out += [(DLG_OTHER + 4 * k, lvc_coordinate(rng, None), 4) for k in range(4)]
        return out
    return part


TCC_TEXT = DLG_LINKS + 0x40  # a text argument's buffer (count byte first)


def tcc_text_presets(rng, pool, args):
    """CEditControl's text argument (args 6..9: allocator, ptr, length,
    capacity): its count byte and characters when it has a buffer."""
    out = tcc_world(0x00655dc0)(rng)
    if args[7]:
        length = args[8]
        out.append((TCC_TEXT, rng.choice([0, 0, 1, 2, 0xff]), 1))
        out += [(TCC_TEXT + 1 + i, 0x61 + rng.randrange(26), 1) for i in range(length)]
        out.append((TCC_TEXT + 1 + length, 0, 1))
    return out


def tcc_text_length(rng, pool):
    return rng.choice([0, 1, 5, 11, rng.randrange(24)])


SPECS += [
    Spec("CStaticSurface_Construct", 0x0041dd60, "fastcall", [one_of(WORLD_BASE + DLG_THIS), anything, LVC_RECT],
         presets=dlg_presets(tcc_world(0)), callees={k: v for k, v in TCC_CALLEES.items() if k not in STATIC_BASES},
         new_fails=0.2),
    Spec("CStaticSurface_Destroy", 0x0041dea0, "fastcall", [one_of(WORLD_BASE + DLG_THIS), anything],
         presets=lambda rng, pool, args: [(DLG_THIS + 0x20, rng.choice([0, WORLD_BASE + DLG_OTHER]), 4),
                                          (DLG_THIS + 0x18, rng.choice([0, WORLD_BASE + DLG_OTHER]), 4),
                                          (DLG_OTHER, FAKE_VTABLE, 4)],
         callees={k: v for k, v in TCC_CALLEES.items() if k != 0x4156b0},  # ~CScreenElement runs as code
         virtuals={0x00: 1, **ELEMENT_CONTAINER}, eax_mask=0),
    Spec("CEditControl_Construct", 0x00418820, "fastcall",
         [one_of(WORLD_BASE + DLG_THIS), anything] + [lvc_coordinate] * 4 +
         [anything, one_of(0, WORLD_BASE + TCC_TEXT + 1), tcc_text_length, tcc_text_length, lvc_most],
         presets=tcc_text_presets, callees=TCC_EDIT_CALLEES,
         # Dead in the argument's inlined destructor: erase(0, npos) leaves
         # length 0, whose _Grow(0, false) never succeeds (0x4189bf), and
         # the split before it leaves no shared buffer to count down
         # (0x4189de).
         exempt_blocks=(0x004189bf, 0x004189de)),
    lvc_built_spec("CTextView_Construct", 0x00420510, [LVC_RECT, anything, lvc_most], 0x006565f4, 0x006565ec,
                   callees=TCC_BUILT_CALLEES),
    # Dead: the field's address (this + 0xb8) tested for null (0x421ed1).
    # ignore_when_thrown: its own vtable words and the displacement
    # correction before the element (+0x668). When the list box's constructor
    # throws (the emulator stops there, without unwinding), a C++ object has
    # them already, the original's still has its base's. Compared in-process,
    # built and unwound (UiTextControlConstructors).
    lvc_built_spec("CDropdown_Construct", 0x00421c90, [LVC_RECT, lvc_most], 0x006566ac, 0x006566a4,
                   exempt_blocks=(0x00421ed1,), ignore_when_thrown=TCC_DROPDOWN_VTABLES, **TCC_LISTBOX),
]


# CListBox's constructor: the dialog surface of the GDI text specs (dlgt_*:
# the line height computed through its DC, GetTextMetricsA probed).
SPECS += [
    lvc_built_spec("CListBox_Construct", 0x0041ea20, [lvc_coordinate] * 4 + [anything, lvc_most], 0x00656544, 0x0065653c,
                   # After-throw blocks (the VERIFY messages destroyed after the throw).
                   exempt_blocks=(0x0041ed5c, 0x0041ed80, 0x0041ed82, 0x0041ed86, 0x0041edb0, 0x0041edba, 0x0041eede),
                   **TCC_LISTBOX),
]


# -- wip/dialog-r11: CVScrollBar::Draw and CDialog::FillBackground
# (ui_surface_draws.cpp). `this` is the control's element (DLG_THIS; its
# fields before it); the surface GDI_SURFACE with the fake interface
# (Unlock, COM slot 0x80, returns HRESULTs); the group draws, Lock,
# CheckResult, GraphicsData, GuiImagePointer (a fixed image address; its
# out argument is a dead stack slot of the original: not recorded) and
# DrawGuiImage probed (stack arguments by their 16 bytes). The catch (...)
# funclets (unlock, rethrow) run only on an exception: exempt, compared
# in-process (UiSurfaceDraws).
SFD_IMAGE = DLG_LINKS + 0x80


def sfd_gui_record(machine, ecx, args):
    return (args[1],)


SFD_CALLEES = {
    0x417480: (3, "thiscall", "probe"), 0x417460: (2, "thiscall", "probe"),
    0x5bf050: (3, "thiscall", "probe", None, lv_stack_bytes), 0x5bf2e0: (2, "thiscall", dlg_check_result),
    0x4168c0: (0, "cdecl", "probe"),
    0x5fac70: (2, "thiscall", lambda h: WORLD_BASE + SFD_IMAGE, None, sfd_gui_record),
    0x5f64c0: (7, "thiscall", "probe", None, lv_stack_bytes), 0x5f6460: (0, "thiscall", "probe"),
}
SFD_VIRTUALS = {0x80: (2, {}, {"com": True, "returns": hresult_from})}


def sfd_surface(rng):
    return [(GDI_SURFACE + 8, WORLD_BASE + GDI_IFACE, 4), (GDI_IFACE, FAKE_VTABLE, 4)]


def sfd_scroll_presets(rng, pool, args):
    """The scroll bar's track, range, position and page (often range 4 and
    an odd track height: thumbs on .5), the vbptr at this-0x2f0."""
    out = sfd_surface(rng) + gdi_rect_fields(rng, DLG_THIS - 0x24) + dlg_vb(-0x2f0)
    pick = rng.randrange(8)
    if pick == 0:
        values = (0, rng.getrandbits(32), rng.getrandbits(32))
    elif pick < 4:
        top = rng.randrange(300)
        out += [(DLG_THIS - 0x20, top, 4), (DLG_THIS - 0x18, top + 2 * rng.randrange(60) + 1, 4)]
        values = (4, rng.randint(-1, 5) & 0xFFFFFFFF, rng.randint(0, 5))
    elif pick < 7:
        r = rng.randint(1, 200)
        values = (r, rng.randint(-5, r + 5) & 0xFFFFFFFF, rng.randint(-3, r + 5) & 0xFFFFFFFF)
    else:
        values = (rng.getrandbits(32) | 1, rng.getrandbits(32), rng.getrandbits(32))
    out += [(DLG_THIS - 0x14 + 4 * k, v, 4) for k, v in enumerate(values)]
    out += gdi_rect_fields(rng, DLG_OTHER) + gdi_rect_fields(rng, DLG_OTHER + 0x10)
    return out


def sfd_dialog_presets(rng, pool, args):
    return sfd_surface(rng) + dlg_vb(-0xc0) + gdi_rect_fields(rng, DLG_THIS - 0xc0 + 0x100 + 8) + \
        gdi_rect_fields(rng, DLG_OTHER)


SPECS += [
    Spec("CVScrollBar_Draw", 0x0041e580, "fastcall",
         [one_of(WORLD_BASE + DLG_THIS), anything, one_of(WORLD_BASE + GDI_SURFACE), one_of(WORLD_BASE + DLG_OTHER),
          one_of(WORLD_BASE + DLG_OTHER + 0x10)],
         presets=sfd_scroll_presets, callees=SFD_CALLEES, virtuals=SFD_VIRTUALS,
         exempt_blocks=(0x0041e8e2, 0x0041e90e, 0x0041e928)),  # the catch funclet
    Spec("CDialog_FillBackground", 0x00427b80, "fastcall",
         [one_of(WORLD_BASE + DLG_THIS), anything, one_of(WORLD_BASE + GDI_SURFACE), one_of(WORLD_BASE + DLG_OTHER)],
         presets=sfd_dialog_presets, callees=SFD_CALLEES, virtuals=SFD_VIRTUALS,
         exempt_blocks=(0x00427cab, 0x00427cd4, 0x00427cee)),  # the catch funclet
]


# -- wip/dialog-r11: Dialog::Init (ui_dialog_init.cpp). The surface
# GDI_SURFACE with the fake interface: GetSurfaceDesc (COM slot 0x58) writes
# a pixel format, GetDC 0x44 a DC, ReleaseDC 0x68; the GDI calls are API
# probes; CheckResult, GameConfig's getters (FontName writes a string whose
# buffer is in the world), insertAt (index and the font by value), resize
# and the error hook probed. The font vector g_dialogFontHandles (0x7a8048)
# set by globals, its block in the world; the VERIFY's throw ends the run.
DLGI_FONTS = DLG_LINKS + 0x100
DLGI_NAME = DLG_LINKS + 0x300
DLGI_NAMES = (b"Arial", b"", b"MS UI Gothic", b"Times New Roman Bold Italic")


def dlgi_pixel_format(machine, ecx, args, h):
    machine.guest_write(args[1] + 0x48, struct.pack("<8I", *[_mix_value(h, k) for k in range(8)]))


def _mix_value(h, k):
    return ((h * (2 * k + 1)) ^ (h >> (3 + k))) & 0xFFFFFFFF


def dlgi_font_name(machine, ecx, args, h):
    out = args[0]
    pick = h % 5
    if pick == 4:
        machine.guest_write(out, struct.pack("<IIII", h & 0xFF, 0, 0, 0))
    else:
        name = DLGI_NAMES[pick]
        machine.guest_write(WORLD_BASE + DLGI_NAME, b"\0" + name + b"\0")
        machine.guest_write(out, struct.pack("<IIII", h & 0xFF, WORLD_BASE + DLGI_NAME + 1, len(name), len(name)))
    return out


def dlgi_insert_record(machine, ecx, args):
    return (args[0], struct.unpack("<I", bytes(machine.guest_read(args[1], 4)))[0])


def dlgi_globals(rng, pool, args):
    data = 0 if rng.random() < 0.1 else WORLD_BASE + DLGI_FONTS
    capacity = 0 if data == 0 else rng.randrange(8)
    length = 0 if data == 0 else rng.choice([capacity, capacity, rng.randrange(capacity + 1), 0xFFFFFFFF])
    grow = rng.choice([0, 5, 5, 0xFFFFFFF0 | rng.randrange(16)])
    if data and rng.random() < 0.1:
        # length -1 == capacity: the index check makes the index 0, the
        # growth clamps the length to the new (wrapped, small) capacity, so
        # the tail moves up (0x416686..0x4166bc).
        capacity = length = 0xFFFFFFFF
        grow = rng.randint(2, 8)
    return [(0x007a8048 + 8, data, 4), (0x007a8048 + 0xc, capacity, 4), (0x007a8048 + 0x10, rng.randrange(8), 4),
            (0x007a8048 + 0x14, length, 4), (0x007a8048 + 0x18, grow, 4)]


DLGI_CALLEES = {
    **EXCEPTION_CTORS,
    0x5bf2e0: (2, "thiscall", dlg_check_result),
    0x413070: (1, "thiscall", "probe", dlgi_font_name, lambda machine, ecx, args: ()),  # out: a stack slot
    0x4131a0: (0, "thiscall", lambda h: h if h % 8 == 0 else 8 + h % 20),
    0x4120a0: (0, "thiscall", lambda h: 7 if h % 3 == 0 else h % 10),
    0x428d10: (2, "thiscall", "probe", None, dlgi_insert_record),
    0x429a00: (1, "thiscall", lambda h: h % 3 != 0),
    0x59f200: (0, "thiscall", "probe"),
}
DLGI_VIRTUALS = {**DLGT_VIRTUALS, 0x58: (2, {1: 0}, {"com": True, "returns": hresult_from})}

SPECS += [
    Spec("Dialog_Init", 0x00416190, "fastcall", [anything, anything, one_of(WORLD_BASE + GDI_SURFACE), anything],
         presets=lambda rng, pool, args: sfd_surface(rng), globals=dlgi_globals, callees=DLGI_CALLEES,
         # 0x4163c8: after the VERIFY's throw (its message erased); 0x4165fe:
         # the insert's index above the length (they are equal: dead).
         exempt_blocks=(0x004163c8, 0x004165fe),
         virtuals=DLGI_VIRTUALS, virtual_effects={**DLGT_VIRTUAL_EFFECTS, 0x58: dlgi_pixel_format}),
]


# -- wip/dialog-r11: the scroll callbacks (ui_scroll_callbacks.cpp; four
# function starts added to re/extra_functions.tsv). The element behind the
# vbptr at +4, the buttons' elements behind +0xbc / +0x13c (dlg_vb), the
# listener an object with the fake vtable (slot 0: 2 arguments) or none.
# The list box's and text view's EAX is unchanged for an unchanged value
# (unread by their only caller): not compared.
SCB_VIRTUALS = {0x00: 2, 0x1c: 0}
SCB_CALLEES = {0x41e290: (1, "thiscall", "probe"), 0x4252c0: (0, "thiscall", "probe"),
               0x4258f0: (0, "thiscall", "probe")}


def scb_listener_presets(listener_at, value_at=None):
    def presets(rng, pool, args):
        out = dlg_vb(4) + [(DLG_OTHER, FAKE_VTABLE, 4),
                           (DLG_THIS + listener_at, rng.choice([0, WORLD_BASE + DLG_OTHER]), 4)]
        if value_at is not None:
            out.append((DLG_THIS + value_at, rng.choice([args[3], args[3], rng.randrange(4)]), 4))
        return out
    return presets


def scb_value(rng, pool):
    return rng.choice([0, 1, 2, 3, rng.getrandbits(32)])


SPECS += [
    Spec("CVScrollBar_OnButtonClicked", 0x0041e410, "fastcall",
         [one_of(WORLD_BASE + DLG_THIS), anything,
          one_of(WORLD_BASE + DLG_THIS + 0x1bc, WORLD_BASE + DLG_THIS + 0x23c, 0, WORLD_BASE + DLG_OTHER)],
         presets=lambda rng, pool, args: dlg_vb(0xbc) + dlg_vb(0x13c), callees=SCB_CALLEES,
         eax_mask=0),
    Spec("CListBox_OnScrollBarMoved", 0x0041f6b0, "fastcall", [one_of(WORLD_BASE + DLG_THIS), anything, anything,
                                                                scb_value],
         presets=scb_listener_presets(0xb8, 0x410), virtuals=SCB_VIRTUALS, eax_mask=0,
         exempt_blocks=(0x0041f6d3,)),  # a null `this` (CFunctor2::Invoke passes its owner): dead
    Spec("CTextView_OnScrollBarMoved", 0x00421260, "fastcall", [one_of(WORLD_BASE + DLG_THIS), anything, anything,
                                                                 scb_value],
         presets=scb_listener_presets(0xb4, 0x400), virtuals=SCB_VIRTUALS, eax_mask=0,
         exempt_blocks=(0x00421283,)),  # a null `this`: dead
    Spec("CListView_OnScrollBarMoved", 0x004271e0, "fastcall", [one_of(WORLD_BASE + DLG_THIS), anything, anything,
                                                                 scb_value],
         presets=scb_listener_presets(0xbc), virtuals=SCB_VIRTUALS, callees=SCB_CALLEES,
         exempt_blocks=(0x00427207,)),  # a null `this`: dead
]


# -- wip/dialog-r11: CTextButton::SetText (ui_text_button_text.cpp): the
# button at DLG_THIS (element behind +4), its text (+0x5c) and the argument
# (DLG_OTHER, sometimes sharing the text's buffer, sometimes the text
# itself) as string_fields; operator new the bump allocator.
TBT_TEXT = SCRATCH + 10 * SCRATCH_SLOT_BYTES
TBT_OTHER = SCRATCH + 11 * SCRATCH_SLOT_BYTES


def tbt_presets(rng, pool, args):
    fields, ptr = string_fields(rng, DLG_THIS + 0x5c, TBT_TEXT)
    other, _ = string_fields(rng, DLG_OTHER, TBT_OTHER, shared_ptr=ptr)
    return dlg_vb(4) + fields + other


SPECS += [
    dlg_spec("CTextButton_SetText", 0x0041b810,
             [lambda rng, pool: WORLD_BASE + (DLG_THIS + 0x5c if rng.random() < 0.15 else DLG_OTHER)],
             presets=tbt_presets, virtuals={0x1c: 0},
             # Dead: a length above npos (0x41b82f) and, in the
             # self-assignment, erase(length)'s _Xran (0x41b83a).
             exempt_blocks=(0x0041b82f, 0x0041b83a)),
]
# -- libs-r11: the credits text layout (ui/credits_layout.cpp) --
#
# The layout (or scanner, scroller, view) at world +0 (ECX); text pieces at
# CTL_PIECES (0x40 apart), their texts at CTL_TEXTS (0x100 apart), file
# data at CTL_DATA. The CRT's free 0x621b7e is probed; TextStueck::Measure
# 0x5a1cc0 (GDI, not part of this batch) is probed with an effect that
# gives the piece a size and ascent. sscanf (<LEFT=n>) runs.

CTL_PIECES = 0x1000
CTL_TEXTS = 0x3000
CTL_DATA = 0x8000
CTL_TOKEN = 0x9000
CTL_FACES = (0x0069FFF0, 0x0069FFE8, 0x00733434)
CTL_FREE = {0x00621b7e: (1, "cdecl", "probe")}
CTL_WORDS = (b"Blue", b"Byte", b"Siedler", b"a", b"", b"Gr\xfc\xdfe", b"x" * 70, b"y" * 90)


def ctl_piece_address(k):
    return WORLD_BASE + CTL_PIECES + 0x40 * k


def ctl_style(rng, base, similar=None):
    """A TextStyle at world offset `base`: often like `similar` (a list of
    the face / flags / height values) so that comparisons find equal fonts."""
    if similar and rng.random() < 0.7:
        face, flags, height = similar
    else:
        face = rng.choice(CTL_FACES)
        flags = rng.choice((0, 1, 2, 4, 7))
        height = rng.choice((12, 24, 36, 48, 18))
    return [(base, face, 4), (base + 4, flags, 4), (base + 8, height, 4),
            (base + 0xc, rng.getrandbits(32), 4)], [face, flags, height]


def ctl_text(rng, k):
    word = rng.choice(CTL_WORDS)
    return [(CTL_TEXTS + 0x100 * k + i, v, 1) for i, v in enumerate(word + b"\0")]


def ctl_chain(rng, count, first_offset=0, same_style=None):
    """`count` pieces linked from piece `first_offset`, the last one's next
    null; returns (fields, the style values of the last)."""
    fields = []
    style = same_style
    for i in range(count):
        k = first_offset + i
        base = CTL_PIECES + 0x40 * k
        nxt = ctl_piece_address(k + 1) if i + 1 < count else 0
        fields += [(base, nxt, 4), (base + 4, WORLD_BASE + CTL_TEXTS + 0x100 * k, 4)]
        fields += [(base + 8 + 4 * j, rng.randint(-50, 700) & 0xFFFFFFFF, 4) for j in range(5)]
        style_fields, style = ctl_style(rng, base + 0x1c, style)
        fields += style_fields + ctl_text(rng, k)
    return fields, style


def ctl_layout(rng, pool, args):
    """A layout at world +0 with a chain head -> n pieces; line start
    somewhere in it, tail the last; pen, line and style fields near the
    values the game uses."""
    count = rng.randrange(6)
    fields, style = ctl_chain(rng, count + 1)
    tail = ctl_piece_address(count)
    fields += [(0, ctl_piece_address(0), 4), (4, tail, 4), (8, ctl_piece_address(rng.randrange(count + 1)), 4)]
    fields += [(0xc + 4 * j, rng.randint(-20, 640) & 0xFFFFFFFF, 4) for j in range(4)]
    current, _ = ctl_style(rng, 0x1c, style)
    defaults, _ = ctl_style(rng, 0x34)
    fields += current + defaults
    fields += [(0x4c, rng.randint(0, 40), 4), (0x50, rng.choice((0, 1, 1, 1)), 1), (0x54, rng.randrange(101), 4),
               (0x58, rng.randint(-10, 300) & 0xFFFFFFFF, 4), (0x5c, rng.choice((0, 0, 1)), 1),
               (0x5d, rng.choice((0, 0, 1)), 1)]
    return fields


def ctl_append_presets(rng, pool, args):
    """A layout and a new piece (owned through the pointer at CTL_TOKEN)
    often like the tail (same y and font: the merge), texts around the
    160-byte limit."""
    fields = ctl_layout(rng, pool, args)
    tail_values = {offset: value for offset, value, size in fields if size == 4}
    tail = tail_values[4] - WORLD_BASE
    k = 20
    base = CTL_PIECES + 0x40 * k
    fields += [(CTL_TOKEN, ctl_piece_address(k), 4), (base, 0, 4), (base + 4, WORLD_BASE + CTL_TEXTS + 0x100 * k, 4)]
    fields += [(base + 8 + 4 * j, rng.randint(0, 300), 4) for j in range(5)] + ctl_text(rng, k)
    same = rng.random() < 0.7
    for offset in (0xc, 0x1c, 0x20, 0x24):
        value = tail_values.get(tail + offset, 0) if same and rng.random() < 0.95 else rng.getrandbits(32)
        fields.append((base + offset, value, 4))
    fields.append((base + 0x28, rng.getrandbits(32), 4))
    return fields


CTL_TAGS = (b"<BODY>", b"<BR>", b"<P>", b"<B>", b"</B>", b"<I>", b"</I>", b"<U>", b"</U>", b"<SUB>", b"</SUB>",
            b"<H2>", b"</H2>", b"<H3>", b"</H3>", b"<H1>", b"</H1>", b"<RED>", b"<GREEN>", b"<BLUE>", b"<YELLOW>",
            b"<ORANGE>", b"<WHITE>", b"<BLACK>", b"<HANDSCHRIFT>", b"<DRUCKSCHRIFT>", b"</BODY>", b"<MITTE>",
            b"<LINKS-MITTE>", b"<CENTER>", b"</CENTER>", b"<MAX-10-FRAMES>", b"<MAX-15-FRAMES>", b"<MAX-20-FRAMES>",
            b"<MAX-30-FRAMES>", b"<MAX-40-FRAMES>", b"<MAX-60-FRAMES>", b"<MAX-80-FRAMES>", b"<MAX-IMAL-FRAMES>",
            b"<LEFT=40>", b"<LEFT=-5>", b"<LEFT=" + b"9" * 80 + b">", b"<LEFT=", b"<LEF", b"&uuml;", b"&lt;",
            b"&nbsp;", b"&x;", b"&Auml;", b"\n", b"\r", b"\r\n", b" ", b"  ", b"\t", b"Siedler", b"<BOD", b"<BODY",
            b"<BODYX>", b"<b>")


def ctl_token_length(rng, pool):
    """AddToken's length: one of a tag's (or a word's) lengths, sometimes
    one off."""
    length = len(rng.choice(CTL_TAGS + CTL_WORDS))
    return max(0, length + rng.choice((-1, 1))) if rng.random() < 0.1 else length


def ctl_token_presets(rng, pool, args):
    """A layout and at CTL_TOKEN a token of the length args[1]: mostly a tag
    or word of that length, else letters."""
    fields = ctl_layout(rng, pool, args)
    length = args[1]
    fitting = [t for t in CTL_TAGS + CTL_WORDS if len(t) == length]
    if fitting and rng.random() < 0.9:
        token = rng.choice(fitting)
    else:
        token = bytes(rng.choice(b"<>&;ab9 =") for _ in range(length))
    fields += [(CTL_TOKEN + i, v, 1) for i, v in enumerate(token + b"\0")]
    return fields


def ctl_measure_effect(machine, ecx, args, h):
    """TextStueck::Measure: the piece gets a width, height and ascent."""
    machine.guest_write(ecx + 0x10, struct.pack("<iii", h & 0x3ff, (h >> 10) & 0x3f, (h >> 16) & 0x3f))


CTL_MEASURE = {0x005a1cc0: (1, "thiscall", "probe", ctl_measure_effect), **CTL_FREE}
CTL_THROW = ((0, 0),)  # cmy::exceptions::Exception: one uninitialized byte, nothing compared


def ctl_scanner_presets(rng, pool, args):
    """A scanner at world +0 over a text at CTL_DATA: words, blanks, line
    breaks, tags and entities (some without their closing character)."""
    pieces = (b" ", b"  ", b"\t", b"\r\n", b"\n", b"<B>", b"<LEFT=4", b"&uuml;", b"&amp", b"Wort", b"a<b",
              b"x&y", b"\x80\xff", b"<", b"&", b";", b">")
    text = b"".join(rng.choice(pieces) for _ in range(rng.randrange(1, 12)))
    start = rng.randrange(min(4, len(text)) + 1)
    end = max(start, len(text) - (rng.randrange(3) if rng.random() < 0.3 else 0))
    fields = [(CTL_DATA + i, v, 1) for i, v in enumerate(text)]
    return fields + [(4, WORLD_BASE + CTL_DATA + start, 4), (8, WORLD_BASE + CTL_DATA + end, 4)]


def ctl_file_data_presets(rng, pool, args):
    """A FileData at CTL_DATA (bytes, size) and the owner / source pointers
    at CTL_TOKEN and world +0 (sometimes null)."""
    data = WORLD_BASE + CTL_DATA
    return [(CTL_TOKEN, data if rng.random() < 0.85 else 0, 4), (CTL_DATA, WORLD_BASE + CTL_TEXTS, 4),
            (CTL_DATA + 4, rng.randrange(1000), 4), (0, data if rng.random() < 0.85 else 0, 4)]


def ctl_font_cache_presets(rng, pool, args):
    """The cache head at world +0 and a chain of 0..5 entries; holders and
    fonts sometimes null."""
    count = rng.randrange(6)
    fields = [(0, ctl_piece_address(0) if count else 0, 4)]
    for k in range(count):
        base = CTL_PIECES + 0x40 * k
        holder = 0 if rng.random() < 0.2 else WORLD_BASE + CTL_TEXTS + 0x10 * k
        fields += [(base + 0x14, ctl_piece_address(k + 1) if k + 1 < count else 0, 4), (base + 0x10, holder, 4),
                   (CTL_TEXTS + 0x10 * k, 0 if rng.random() < 0.2 else rng.getrandbits(32), 4)]
    return fields


def ctl_style_pair(rng, pool, args):
    a, style = ctl_style(rng, CTL_PIECES)
    b, _ = ctl_style(rng, CTL_PIECES + 0x40, style)
    return a + b


def ctl_double(value):
    return struct.unpack("<Q", struct.pack("<d", value))[0]


def ctl_scroll_presets(rng, pool, args):
    """A scroller at world +0: its layout at CTL_DATA with a tail piece;
    offsets near the bottom of the text, sometimes NaN or infinite."""
    tail = ctl_piece_address(0)
    y, height = rng.randint(-100, 3000), rng.randint(0, 60)
    bottom = float(y + height)
    offset = rng.choice((-bottom, -bottom - 0.5, -bottom + 0.5, -bottom - 1.0, 0.0, -0.0, float("nan"),
                         float("-inf"), -1e9, rng.uniform(-4000, 100)))
    speed = rng.choice((-1.0, -0.5, 2.0, float("inf")))
    return [(4, WORLD_BASE + CTL_DATA, 4), (CTL_DATA + 4, tail, 4), (CTL_PIECES + 0xc, y & 0xFFFFFFFF, 4),
            (CTL_PIECES + 0x14, height, 4), (8, ctl_double(offset), 8), (0x10, ctl_double(speed), 8)]


CTL_ENTITIES = (b"&lt;", b"&uuml;", b"&auml;", b"&ouml;", b"&Uuml;", b"&Auml;", b"&Ouml;", b"&nbsp;", b"&amp;",
                b"&uuml", b"&lt;;", b"")


def ctl_entity_length(rng, pool):
    length = len(rng.choice(CTL_ENTITIES))
    return max(0, length + rng.choice((-1, 1))) if rng.random() < 0.1 else length


def ctl_entity_presets(rng, pool, args):
    fitting = [t for t in CTL_ENTITIES if len(t) == args[1]]
    if fitting and rng.random() < 0.9:
        token = rng.choice(fitting)
    else:
        token = bytes(rng.choice(b"&;lt") for _ in range(args[1]))
    return [(CTL_TOKEN + i, v, 1) for i, v in enumerate(token + b"\0")]


def ctl_width(rng, pool):
    return rng.choice((640, 800, 1024, 0, 7)) if rng.random() < 0.8 else rng.randint(-100, 2000) & 0xFFFFFFFF


def ctl_chain_presets(most):
    return lambda rng, pool, args: ctl_chain(rng, rng.randrange(1, most))[0]


CTL_TOKEN_POINTER = one_of(WORLD_BASE + CTL_TOKEN)
CTL_PIECE_0 = one_of(WORLD_BASE + CTL_PIECES)

SPECS += [
    Spec("Credits_Scanner_Construct", 0x0059fee0, "thiscall", [CTL_TOKEN_POINTER], presets=ctl_file_data_presets),
    Spec("Credits_Scanner_NextToken", 0x0059fe00, "thiscall", [], eax_mask=0xFF, presets=ctl_scanner_presets),
    Spec("Credits_DecodeEntity", 0x005a0b40, "stdcall", [CTL_TOKEN_POINTER, ctl_entity_length], eax_mask=0xFF,
         presets=ctl_entity_presets),
    Spec("Credits_TextStyle_SameFont", 0x005a1dc0, "fastcall",
         [CTL_PIECE_0, anything, one_of(WORLD_BASE + CTL_PIECES + 0x40)], presets=ctl_style_pair),
    Spec("Credits_TextLayout_AppendPiece", 0x005a0990, "thiscall", [CTL_TOKEN_POINTER], eax_mask=0,
         presets=ctl_append_presets, thrown_object=CTL_THROW),
    Spec("Credits_TextLayout_NewLine", 0x005a0ce0, "thiscall", [], eax_mask=0, presets=ctl_layout),
    Spec("Credits_TextLayout_AlignBaseline", 0x005a1f40, "thiscall", [], eax_mask=0, presets=ctl_layout),
    Spec("Credits_TextLayout_AddToken", 0x005a0d20, "thiscall",
         [CTL_TOKEN_POINTER, ctl_token_length, anything, ctl_width, anything], eax_mask=0,
         presets=ctl_token_presets, callees=CTL_MEASURE, thrown_object=CTL_THROW, new_fails=0.05,
         new_fails_size=0x34),
    Spec("Credits_TextLayout_Construct", 0x005a1e80, "thiscall", [], new_fails=0.2),
    # 0x5a19f8: the catch (...) around the deletion loop (only reachable by
    # an exception); 0x5a1a2e: dead, the loop leaves the next pointer null.
    Spec("Credits_TextStueck_Destroy", 0x005a19a0, "fastcall", [CTL_PIECE_0], eax_mask=0,
         presets=ctl_chain_presets(6), exempt_blocks=(0x005a19f8, 0x005a1a2e)),
    Spec("Credits_TextStueck_DeletingDestroy", 0x005a1910, "fastcall", [CTL_PIECE_0, anything, anything],
         presets=ctl_chain_presets(4)),
    Spec("Credits_CharOwner_Destroy", 0x005a1a50, "thiscall", [], eax_mask=0),
    Spec("Credits_FontCache_Destroy", 0x005a1a60, "thiscall", [], eax_mask=0, presets=ctl_font_cache_presets),
    Spec("Credits_FileData_Destroy", 0x005a2140, "fastcall", [one_of(WORLD_BASE + CTL_DATA)], eax_mask=0,
         presets=ctl_file_data_presets, callees=CTL_FREE),
    Spec("Credits_FileDataOwner_Destroy", 0x005a2120, "thiscall", [], eax_mask=0, presets=ctl_file_data_presets,
         callees=CTL_FREE),
    Spec("Credits_Scanner_Destroy", 0x005a2150, "thiscall", [], eax_mask=0, presets=ctl_file_data_presets,
         callees=CTL_FREE),
    Spec("Credits_Scroller_Construct", 0x005a1b70, "thiscall", [anything, anything]),
    Spec("Credits_Scroller_Tick", 0x005a1bb0, "thiscall", [anything], eax_mask=0, presets=ctl_scroll_presets),
    Spec("Credits_CreditsView_Construct", 0x005a3fa0, "thiscall", []),
    Spec("Credits_CreditsView_ClearSurface", 0x005a4220, "thiscall", [], eax_mask=0),
]

# -- libs-r11: the credits text's fonts and drawing (ui/credits_fonts.cpp) --
#
# Pieces and styles as for the layout above (ctl_*); the font cache head
# 0x7e8630 points at a chain of entries in the world (CTF_CACHE, 0x20
# apart), their HFONT holders at CTF_HOLDERS. GDI calls are API probes
# (GetCurrentObject and CreateFontA since libs-r11); failures throw a
# cmy::exceptions::Exception (thrown_object: nothing to compare).

CTF_CACHE = 0x5000
CTF_HOLDERS = 0x6000
CTF_CACHE_HEAD = 0x007e8630
CTF_SLOT = 0x7000


def ctf_cache(rng, piece_style):
    """0..4 cache entries, one often with the piece's font; returns fields
    and the head value."""
    count = rng.randrange(5)
    fields = []
    for k in range(count):
        base = CTF_CACHE + 0x20 * k
        style, _ = ctl_style(rng, base, piece_style if rng.random() < 0.4 else None)
        fields += style + [(base + 0x10, WORLD_BASE + CTF_HOLDERS + 4 * k, 4),
                           (base + 0x14, WORLD_BASE + CTF_CACHE + 0x20 * (k + 1) if k + 1 < count else 0, 4),
                           (CTF_HOLDERS + 4 * k, rng.getrandbits(32), 4)]
    return fields, (WORLD_BASE + CTF_CACHE if count else 0)


def ctf_style_presets(rng, pool, args):
    style, _ = ctl_style(rng, CTL_PIECES)
    return style + [(CTL_PIECES + 0x10, rng.getrandbits(32), 4), (CTL_PIECES + 0x14, rng.getrandbits(32), 4),
                    (0, WORLD_BASE + CTF_CACHE if rng.random() < 0.5 else 0, 4)]


def ctf_draw_presets(rng, pool, args):
    fields, _ = ctl_chain(rng, 1)
    font = rng.getrandbits(32)
    current = font if rng.random() < 0.4 else rng.getrandbits(32)
    return fields + [(CTL_PIECES + 0x2c, WORLD_BASE + CTF_HOLDERS, 4), (CTF_HOLDERS, font, 4), (CTF_SLOT, current, 4)]


def ctf_scroller_presets(rng, pool, args):
    """A scroller at world +0 whose layout (CTL_DATA) has a head piece and a
    chain of 0..5 pieces with fonts; offsets with fractions and signs; a
    rectangle at CTF_SLOT around the pieces."""
    count = rng.randrange(6)
    fields, _ = ctl_chain(rng, count + 1)
    for k in range(count + 1):
        base = CTL_PIECES + 0x40 * k
        fields += [(base + 0x2c, WORLD_BASE + CTF_HOLDERS + 4 * (k % 2), 4)]
    fields += [(CTF_HOLDERS, rng.getrandbits(32), 4), (CTF_HOLDERS + 4, rng.getrandbits(32), 4)]
    offset = rng.choice((0.0, -0.5, -1.0, -12.75, -300.25, 2.5, -1e10, 5e9)) if rng.random() < 0.7 \
        else rng.uniform(-800, 50)
    rect = [rng.randint(-50, 100), rng.randint(-50, 300), rng.randint(0, 700), rng.randint(0, 500)]
    fields += [(4, WORLD_BASE + CTL_DATA, 4), (CTL_DATA, ctl_piece_address(0), 4), (8, ctl_double(offset), 8)]
    fields += [(CTF_SLOT + 4 * k, v & 0xFFFFFFFF, 4) for k, v in enumerate(rect)]
    return fields


def _ctf_measure_spec():
    """Measure reads the cache head from S3.EXE's .data: a stub-free way is
    a `globals` entry with a fixed world address (CTF_CACHE) or null, drawn
    by itself; the presets then fill the entries."""
    def presets(rng, pool, args):
        fields, style = ctl_chain(rng, 1)
        cache, _ = ctf_cache(rng, style)
        return fields + cache

    def globals(rng, pool, args):
        return [(CTF_CACHE_HEAD, WORLD_BASE + CTF_CACHE if rng.random() < 0.8 else 0, 4)]

    return presets, globals


CTF_MEASURE_PRESETS, CTF_MEASURE_GLOBALS = _ctf_measure_spec()
CTF_SLOT_POINTER = one_of(WORLD_BASE + CTF_SLOT)

SPECS += [
    # 0x5a1acc: a holder that already holds a font (dead: it was just cleared).
    Spec("Credits_TextStyle_CreateFont", 0x005a1aa0, "stdcall", [CTL_PIECE_0], eax_mask=0,
         presets=ctf_style_presets, thrown_object=CTL_THROW, new_fails=0.1, exempt_blocks=(0x005a1acc,)),
    Spec("Credits_FontCache_Add", 0x005a1df0, "fastcall", [one_of(WORLD_BASE), anything, CTL_PIECE_0],
         presets=ctf_style_presets, thrown_object=CTL_THROW, new_fails=0.1, new_fails_size=0x18),
    Spec("Credits_TextStueck_Measure", 0x005a1cc0, "fastcall", [CTL_PIECE_0, anything, anything], eax_mask=0,
         presets=CTF_MEASURE_PRESETS, globals=CTF_MEASURE_GLOBALS, thrown_object=CTL_THROW),
    Spec("Credits_TextStueck_Draw", 0x005a1930, "fastcall", [CTL_PIECE_0, anything, anything, CTF_SLOT_POINTER],
         eax_mask=0, presets=ctf_draw_presets),
    Spec("Credits_Scroller_Draw", 0x005a1bf0, "thiscall", [anything, CTF_SLOT_POINTER], eax_mask=0,
         presets=ctf_scroller_presets),
]

SPECS += [
    Spec("Credits_TextLayout_Destroy", 0x00492600, "thiscall", [], eax_mask=0,
         presets=lambda rng, pool, args: ctl_chain(rng, rng.randrange(1, 5))[0]
         + [(0, ctl_piece_address(0) if rng.random() < 0.85 else 0, 4)]),
]

# -- libs-r11: the credits view's frame (ui/credits_view.cpp) --
# The view at world +0, its CSurface at CTV_SURFACE (interface SURFACE_IFACE
# with the fake vtable: GetDC 0x44 writes a DC, ReleaseDC 0x68), the
# scroller at CTV_SCROLLER. CheckResult, Timer::Update and Scroller::Draw
# are probed (their own specs cover them); Scroller::Draw's rectangle is a
# stack array, recorded by contents.

CTV_SURFACE = 0x400
CTV_SCROLLER = 0x500


def ctv_write_dc(machine, ecx, args, h):
    if args[1] != 0:
        machine.guest_write(args[1], struct.pack("<I", (h >> 8) & 0xFFFFFFFF))


def ctv_rect_record(machine, ecx, args):
    return (args[0], bytes(machine.guest_read(args[1], 16)))


def ctv_presets(rng, pool, args):
    return [(0, WORLD_BASE + CTV_SURFACE, 4), (CTV_SURFACE + 8, SURFACE_IFACE, 4),
            (SURFACE_IFACE - WORLD_BASE, FAKE_VTABLE, 4), (0x68, WORLD_BASE + CTV_SCROLLER, 4),
            (0x6c, rng.choice((640, 800, rng.getrandbits(32))), 4), (0x70, rng.choice((480, 600, rng.getrandbits(32))), 4)]


SPECS += [
    Spec("Credits_CreditsView_Draw", 0x005a4160, "thiscall", [], eax_mask=0, presets=ctv_presets,
         virtuals={0x44: (2, {1: 0}, {"com": True, "returns": hresult_from}),  # &dc: a stack local, not compared
                   0x68: (2, {}, {"com": True, "returns": hresult_from})},
         virtual_effects={0x44: ctv_write_dc},
         callees={0x5bf2e0: (2, "thiscall", dlg_check_result), 0x59f250: (1, "thiscall", "probe"),
                  0x5a1bf0: (2, "thiscall", "probe", None, ctv_rect_record)}),
]

# -- libs-r11: reading the credits file (ui/credits_view.cpp) --
# FileData::FileData: the CRT's stdio probed (fopen gives a FILE in the
# world whose error flag is lazily random, or null; malloc a world block or
# null). CreditsText::Load: the text at world +0 (notLoaded often 1, the
# layout from TextLayout's constructor run first by the presets? no: random
# fields near the game's), FileData's constructor probed with an effect
# that gives it a small credits text; the scanner, AddToken and the
# scroller run (Measure probed as for AddToken).

CTD_FILE = 0x2000
CTD_NAME = 0x2100
CTD_TEXT = 0x2200
CTD_CREDITS = (b"<BODY><H1>Die Siedler III</H1>\n<P>Blue Byte &uuml;ber alles<BR><LEFT=40>Wort  Wort</BODY>",
               b"x <BODY>a\r\n<CENTER>b</CENTER><RED>c", b"", b"<BODY>" + b"w " * 30)


def ctd_fopen(h):
    return 0 if h & 7 == 0 else WORLD_BASE + CTD_FILE


def ctd_malloc(h):
    return 0 if h & 15 == 0 else WORLD_BASE + CTD_TEXT


def ctd_name_record(machine, ecx, args):
    return (bytes(machine.guest_read(args[0], 16)), bytes(machine.guest_read(args[1], 2)))


CTD_STDIO = {
    0x00621543: (2, "cdecl", ctd_fopen, None, ctd_name_record),     # fopen
    0x00621993: (3, "cdecl", "probe"),                              # fseek
    0x00621810: (1, "cdecl", lambda h: (h >> 8) % 3000),            # ftell
    0x00621784: (1, "cdecl", ctd_malloc),                           # malloc
    0x0062166d: (4, "cdecl", lambda h: (h >> 8) % 3000),            # fread
    0x00621459: (1, "cdecl", "probe"),                              # fclose
}


def ctd_file_presets(rng, pool, args):
    name = b"data.dat\0"
    return [(CTD_NAME + i, v, 1) for i, v in enumerate(name)]


def ctd_file_data_effect(machine, ecx, args, h):
    """FileData::FileData probed: the data at CTD_TEXT, one of the texts."""
    if ecx == 0:
        return  # its owner's allocation failed: the original goes on with null
    text = CTD_CREDITS[(h >> 8) % len(CTD_CREDITS)]
    machine.guest_write(WORLD_BASE + CTD_TEXT, text)
    machine.guest_write(ecx, struct.pack("<II", WORLD_BASE + CTD_TEXT, len(text)))


def ctd_load_presets(rng, pool, args):
    """A CreditsText at world +0: notLoaded (mostly 1), then a layout as
    ctl_layout's shifted to +4 (its pieces stay where they are), the frame
    limit one of the tags' values."""
    fields = [(offset + 4 if offset < 0x60 else offset, value, size)
              for offset, value, size in ctl_layout(rng, pool, args)]
    return fields + [(0, 1 if rng.random() < 0.9 else 0, 1), (0x58, rng.choice((25, 12, 0, 100)), 4)]


CTD_LOAD_CALLEES = {0x0059fcd0: (1, "thiscall", "this", ctd_file_data_effect), **CTL_MEASURE}

SPECS += [
    Spec("Credits_FileData_Construct", 0x0059fcd0, "fastcall", [one_of(WORLD_BASE), anything,
                                                                 one_of(WORLD_BASE + CTD_NAME)],
         eax_mask=0, presets=ctd_file_presets, callees=CTD_STDIO, thrown_object=CTL_THROW),
    Spec("Credits_CreditsText_Load", 0x005a1f70, "thiscall",
         [one_of(WORLD_BASE + CTD_NAME), anything, ctl_width, anything], eax_mask=0,
         presets=ctd_load_presets, callees=CTD_LOAD_CALLEES, thrown_object=CTL_THROW,
         new_fails=0.1, new_fails_size=(8, 0x28),
         # the catch of cmy::exceptions::Exception 0x5a20d6 (and its funclet
         # tail 0x5a2100): only reachable through a C++ exception; 0x5a20b0:
         # the file owner still set at the end (dead: the scanner took it)
         exempt_blocks=(0x005a20b0, 0x005a20d6, 0x005a2100, 0x005a2107, 0x005a2111),
         quick_cases=400),
]

# -- libs-r11: CreditsView::Init (ui/credits_view.cpp) --
# The view at world +0, the surface argument at CTV_SURFACE (as for Draw);
# GetSurfaceDesc (slot 0x58) writes a width and height into the stack
# DDSURFACEDESC (recorded by its 0x6c bytes: zeroed with its size), GetDC
# writes a DC. CheckResult, CreditsText::Load (its file name by contents)
# and Timer::Restart are probed; the std::string code runs.

def ctv_write_desc(machine, ecx, args, h):
    if args[1] != 0:
        machine.guest_write(args[1] + 8, struct.pack("<II", (h >> 8) & 0x7ff, (h >> 20) & 0x7ff))


def ctv_load_record(machine, ecx, args):
    return (bytes(machine.guest_read(args[0], 24)), *args[1:])


def ctv_init_presets(rng, pool, args):
    return [(CTV_SURFACE + 8, SURFACE_IFACE, 4), (SURFACE_IFACE - WORLD_BASE, FAKE_VTABLE, 4),
            (0x68, WORLD_BASE + CTV_SCROLLER, 4)]


SPECS += [
    # 0x5a40a2: the path string without a buffer (Load gets ""): dead, the
    # concatenation always allocates one (it crashes if that fails).
    Spec("Credits_CreditsView_Init", 0x005a3fc0, "thiscall", [one_of(WORLD_BASE + CTV_SURFACE)], eax_mask=0,
         presets=ctv_init_presets, exempt_blocks=(0x005a40a2,),
         virtuals={0x58: (2, {1: 0x6c}, {"com": True, "returns": hresult_from}),
                   0x44: (2, {1: 0}, {"com": True, "returns": hresult_from}),  # &dc: a stack local
                   0x68: (2, {}, {"com": True, "returns": hresult_from})},
         virtual_effects={0x58: ctv_write_desc, 0x44: ctv_write_dc},
         callees={0x5bf2e0: (2, "thiscall", dlg_check_result), 0x5a1f70: (4, "thiscall", "probe", None,
                                                                          ctv_load_record),
                  0x59f2a0: (1, "thiscall", "probe")}),
]


# -- wip/dialog-r12: CEditControl::SetTextW / SetMaxLength (ui_edit_setters.cpp):
# the control at DLG_THIS (element behind +4: Invalidate 0x1c), its wide
# text (+0x4c, block in scratch slot 10) and the argument at DLG_OTHER
# (block in slot 11, sometimes sharing the text's; sometimes the text
# itself); maximum lengths around the length. ScrollToCursor is probed, the
# wide string members run, operator new/delete the bump allocator.
DES_TEXT = SCRATCH + 10 * SCRATCH_SLOT_BYTES
DES_OTHER = SCRATCH + 11 * SCRATCH_SLOT_BYTES
DES_CALLEES = {**DLG_CALLEES, 0x419630: (0, "thiscall", "probe")}


def des_presets(rng, pool, args):
    fields, ptr = wstring_fields(rng, DLG_THIS + 0x4c, DES_TEXT)
    other, _ = wstring_fields(rng, DLG_OTHER, DES_OTHER, shared_ptr=ptr)
    length = next(v for o, v, w in fields if o == DLG_THIS + 0x4c + 8)
    maximum = rng.choice([0, 1, 3, length, length + 1, max(length - 1, 0), rng.randrange(30), 0xFFFFFFFF])
    return dlg_vb(4) + fields + other + [(DLG_THIS + 0x68, maximum & 0xFFFFFFFF, 4)]


def des_max_argument(rng, pool):
    return rng.choice([0, 1, 2, 3, 5, 8, 12, rng.randrange(30), 0xFFFFFFFF])


SPECS += [
    # Dead: the release of the cut local (0x418e02): it was just shared with
    # the text, so its reference count is at least 1.
    dlg_spec("CEditControl_SetTextW", 0x00418d40,
             [lambda rng, pool: WORLD_BASE + (DLG_THIS + 0x4c if rng.random() < 0.1 else DLG_OTHER)],
             presets=des_presets, virtuals={0x1c: 0}, callees=DES_CALLEES, exempt_blocks=(0x00418e02,)),
    # Dead: the self-assignment branch of the inlined operator= (0x418ece;
    # the right side is a local) and its null-pointer default (0x418ef2: a
    # shared local is never empty); its count clamp (0x418ec4: npos is the
    # largest count); its copying branch (0x418f3c..0x418f49: the local is
    # fresh, reference count 0, so it is always shared) and so the local's
    # release (0x418f88: its count is at least 1 afterwards).
    dlg_spec("CEditControl_SetMaxLength", 0x00418e50, [des_max_argument], presets=des_presets, eax_mask=0,
             virtuals={}, callees=DES_CALLEES,
             exempt_blocks=(0x00418ec4, 0x00418ece, 0x00418ef2, 0x00418f0e, 0x00418f3c, 0x00418f44,
                            0x00418f49, 0x00418f88)),
]


# -- wip/dialog-r12: CGroupControl::SetEnabled / CDialog::OnKeyDown
# (ui_dialog_focus.cpp): a child vector (data at DGF_DATA, 0..4 children
# among the fake objects at DGF_OBJECTS, 0x10 apart, FAKE_VTABLE); the
# dynamic cast is probed and returns its argument for the objects at even
# slots, else 0; sometimes the cast (SetEnabled) or a child accepting the
# focus (OnKeyDown) empties the vector, so that the second index check
# resizes. OnKeyDown's vector has its own vtable (slot 1 -> probe 0x04,
# slot 3 find -> probe 0x100 with 3 arguments) since the children's slot 3
# takes one.
DGF_DATA = SCRATCH + 12 * SCRATCH_SLOT_BYTES
DGF_OBJECTS = DGF_DATA + 0x100
DGF_VTABLE = DGF_DATA + 0x400
DGF_VIRTUAL_CODE = FAKE_VTABLE + 0x1000   # emu.VIRTUAL_CODE
DGF_FIND_SLOT = 0x100


def dgf_vector(rng, at, vtable, huge=False):
    length = 0 if rng.random() < 0.15 else rng.randint(1, 4)
    if huge and rng.random() < 0.1:
        length = 0x80000000 + rng.randint(1, 4)   # signed negative indices (clamped to 0)
    out = [(at, vtable, 4), (at + 8, WORLD_BASE + DGF_DATA, 4),
           (at + 0x0c, 0 if length == 0 and rng.random() < 0.6 else 4, 4),
           (at + 0x10, rng.choice([0, 1, 2, 3, rng.getrandbits(32)]), 4), (at + 0x14, length, 4)]
    # Index 0 (after an emptied vector) is always a control: the original's
    # second cast is not null-checked.
    out += [(DGF_DATA, WORLD_BASE + DGF_OBJECTS + 0x20 * rng.randrange(4), 4)]
    out += [(DGF_DATA + 4 * k, WORLD_BASE + DGF_OBJECTS + 0x10 * rng.randrange(8), 4) for k in range(1, 4)]
    out += [(DGF_OBJECTS + 0x10 * k, FAKE_VTABLE, 4) for k in range(8)]
    return out


def dgf_cast(machine, ecx, args, h):
    offset = args[0] - WORLD_BASE - DGF_OBJECTS
    return args[0] if 0 <= offset < 0x80 and (offset // 0x10) % 2 == 0 else 0


def dgf_empty(machine, vector, h):
    """Shrinks the vector: to one child (the index past it is clamped) or
    to none (sometimes without capacity, so that the vector is resized)."""
    if (h >> 16) % 3 == 0:
        machine.guest_write(WORLD_BASE + vector + 0x14, struct.pack("<I", 1))
        return
    machine.guest_write(WORLD_BASE + vector + 0x14, struct.pack("<I", 0))
    if (h >> 12) % 2 == 0:
        machine.guest_write(WORLD_BASE + vector + 0x0c, struct.pack("<I", 0))


def dgf_cast_emptying(machine, ecx, args, h):
    result = dgf_cast(machine, ecx, args, h)
    if result and (h >> 8) % 3 == 0:
        dgf_empty(machine, DLG_THIS + 0x44, h)
    return result


def dgf_enable_presets(rng, pool, args):
    return dgf_vector(rng, DLG_THIS + 0x44, FAKE_VTABLE)


def dgf_key_presets(rng, pool, args):
    focus = rng.choice([0, WORLD_BASE + DGF_OBJECTS + 0x10 * rng.randrange(8)])
    out = dgf_vector(rng, DLG_THIS - 0x80, WORLD_BASE + DGF_VTABLE, huge=True)
    out += [(DGF_VTABLE + 4, DGF_VIRTUAL_CODE + 4, 4), (DGF_VTABLE + 0x0c, DGF_VIRTUAL_CODE + DGF_FIND_SLOT, 4),
            (DLG_THIS - 0x64, focus, 4),
            (DLG_THIS - 0x0c, rng.choice([0, rng.getrandbits(32)]), 4),
            (DLG_THIS - 0x08, rng.choice([0, rng.getrandbits(32)]), 4)]
    return out


def dgf_find_effect(machine, ecx, args, h):
    """find() writes an index in range (one past the length loops for ever)."""
    length = struct.unpack("<I", machine.guest_read(WORLD_BASE + DLG_THIS - 0x80 + 0x14, 4))[0]
    machine.guest_write(args[2], struct.pack("<I", (h >> 4) % max(min(length, 4), 1)))


def dgf_mix(value):
    """emu._mix (SplitMix64), to recompute a virtual probe's `returns` hash."""
    value = (value + 0x9E3779B97F4A7C15) & 0xFFFFFFFFFFFFFFFF
    value = ((value ^ (value >> 30)) * 0xBF58476D1CE4E5B9) & 0xFFFFFFFFFFFFFFFF
    value = ((value ^ (value >> 27)) * 0x94D049BB133111EB) & 0xFFFFFFFFFFFFFFFF
    return value ^ (value >> 31)


def dgf_accepts(h):
    return 1 if h % 3 == 0 else 0x100   # AL counts, not the upper bytes


def dgf_accept_effect(machine, ecx, args, h):
    """A child that accepts the focus sometimes empties the vector, so that
    the second index check resizes (one that refuses must not: the next step
    divides by the length). Its AL is recomputed from the probe's hash (emu
    _on_virtual: returns(_mix(seed << 32 ^ (0x2E7C0000 + calls))))."""
    accepted = dgf_accepts(dgf_mix((machine.seed << 32) ^ (0x2E7C0000 + len(machine.probe_calls)))) & 0xFF
    if accepted and (h >> 8) % 3 == 0:
        dgf_empty(machine, DLG_THIS - 0x80, h)


def dgf_key(rng, pool):
    return rng.choice([9, 9, 9, 9, 0x0d, 0x1b, 0x20, 0x89]) | (rng.getrandbits(24) << 8)


def dgf_key_flags(rng, pool):
    return rng.getrandbits(32)   # byte +1 bit 0: backwards


SPECS += [
    # Dead: the first operator[] check's out-of-range branches (0x41a6b5..
    # 0x41a701): the loop index (from 0) is always below the length; the
    # second check's negative index (0x41a7de) likewise; and its length
    # above 1 after the inline resize (0x41a7c3): the vector is empty there.
    # Operator new fails sometimes (0x41a77b: index 0 without slot call).
    dlg_spec("CGroupControl_SetEnabled", 0x0041a680, [anything], presets=dgf_enable_presets, eax_mask=0,
             new_fails=0.3, new_fails_size=4,
             exempt_blocks=(0x0041a6b5, 0x0041a6b9, 0x0041a6d3, 0x0041a6df, 0x0041a6e4, 0x0041a6e7,
                            0x0041a6f3, 0x0041a6f7, 0x0041a6fb, 0x0041a6ff, 0x0041a701, 0x0041a7c3,
                            0x0041a7de),
             virtuals={0x00: 1, 0x04: 1},
             callees={0x418810: (1, "thiscall", "probe"), 0x429a00: (1, "thiscall", "probe"),
                      0x61f9f0: (5, "cdecl", "probe", dgf_cast_emptying)}),
]


SPECS += [
    # Dead: the first operator[] check's empty-vector branches (0x427a20..
    # 0x427a5a: the index was just divided by the length) and its index past
    # the end (0x427a66: a remainder); the second check's length above 1
    # after the inline resize (0x427b2e: the vector is empty there). A
    # negative index needs a length of 2^31 or more (some cases have one).
    # Operator new fails sometimes (0x427aeb).
    dlg_spec("CDialog_OnKeyDown", 0x00427940, [dgf_key_flags, dgf_key, anything, anything, anything],
             presets=dgf_key_presets, eax_mask=0xFF, new_fails=0.3, new_fails_size=4,
             exempt_blocks=(0x00427a20, 0x00427a3a, 0x00427a46, 0x00427a4b, 0x00427a4e, 0x00427a5a,
                            0x00427a66, 0x00427b2e),
             virtuals={0x04: 1, DGF_FIND_SLOT: (3, {0: 4, 2: 4}), 0x0c: 1, 0x14: (0, {}, {"returns": dgf_accepts})},
             virtual_effects={DGF_FIND_SLOT: dgf_find_effect, 0x14: dgf_accept_effect},
             callees={0x41a9b0: (0, "thiscall", "probe"), 0x429a00: (1, "thiscall", "probe")}),
]


# -- wip/dialog-r12: list items (ui_list_items.cpp): CListBox::SetItems /
# AddItem at DLG_THIS (its item vector +0x420 with FAKE_VTABLE, data in
# scratch slot 13), CDropdown::SetSelection / SetItems (the string vector
# at LIT_VECTOR), CProgressBar::SetProgress. The vector members are probes;
# removeAt / insertAt shorten / lengthen the vector they get (a huge length
# drops at once), resize succeeds or fails by the hash. A length of 2^31 or
# more gives the inlined clamps' negative index.
LIT_VECTOR = SCRATCH + 13 * SCRATCH_SLOT_BYTES
LIT_DATA = LIT_VECTOR + 0x100


def lit_length(rng):
    if rng.random() < 0.08:
        return 0x80000000 + rng.randrange(3)
    return 0 if rng.random() < 0.25 else rng.randrange(7)


def lit_vector(rng, at):
    return [(at, FAKE_VTABLE, 4), (at + 8, rng.choice([WORLD_BASE + LIT_DATA] * 7 + [0]), 4),
            (at + 0x0c, rng.choice([0, 0, 1, 4]), 4), (at + 0x14, lit_length(rng), 4)]


def lit_list_box(rng, pool, args):
    small = [0, 1, 2, 3, 5, 0x7FFFFFFF, 0xFFFFFFFE]
    return (dlg_vb(4) + lit_vector(rng, DLG_THIS + 0x420) + lit_vector(rng, LIT_VECTOR) +
            [(DLG_THIS + 0x41c, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 1, 2, 4, rng.getrandbits(32)]), 4),
             (DLG_THIS + 0x3f0, rng.choice([0, 0, 1, rng.getrandbits(8)]), 1),
             (DLG_THIS + 0x410, rng.choice(small), 4), (DLG_THIS + 0x414, rng.choice(small), 4)])


def lit_dropdown(rng, pool, args):
    return dlg_vb(4) + lit_vector(rng, LIT_VECTOR)


def lit_remove(machine, ecx, args, h):
    at = ecx + 0x14
    length = struct.unpack("<I", machine.guest_read(at, 4))[0]
    if length >= 0x80000000:
        length = h % 4
    else:
        length = length - 2 if h % 4 == 0 and length > 3 else length - 1
    machine.guest_write(at, struct.pack("<I", length & 0xFFFFFFFF))


def lit_insert(machine, ecx, args, h):
    at = ecx + 0x14
    length = struct.unpack("<I", machine.guest_read(at, 4))[0]
    machine.guest_write(at, struct.pack("<I", (length + 1) & 0xFFFFFFFF))


def lit_resize(h):
    return 0 if h % 3 == 0 else 1


def lit_edit_text_record(m, ecx, args):
    """The string SetText gets: its allocator byte and fields (the padding
    after the byte is stack garbage in the original's local); a stack
    local by contents, not by address."""
    at = args[0]
    on_stack = 0x200000 <= at < 0x300000   # emu.STACK_BASE, STACK_SIZE
    if not on_stack and at < WORLD_BASE:
        return (ecx, at)
    raw = bytes(m.guest_read(at, 16))
    return (ecx, "stack" if on_stack else at, raw[0], raw[4:])


LIT_LIST_CALLEES = {
    0x40a580: (1, "thiscall", lit_resize), 0x40a380: (1, "thiscall", "probe"),
    0x429750: (1, "thiscall", "probe", lit_remove), 0x4148a0: (2, "thiscall", "probe", lit_insert),
    0x401d60: (3, "thiscall", "probe"), 0x401b60: (0, "thiscall", "probe"),
    0x41e380: (3, "thiscall", "probe"), 0x41f550: (0, "thiscall", "probe"), 0x420d60: (1, "thiscall", "probe"),
}
LIT_DROPDOWN_CALLEES = {
    0x41f3b0: (2, "thiscall", "probe"),
    0x41f3a0: (0, "thiscall", lambda h: [0, 1, 2, 5, 0xFFFFFFFF, 0x80000000][h % 6]),
    0x41f240: (0, "thiscall", lambda h: WORLD_BASE + LIT_VECTOR),
    0x40a580: (1, "thiscall", lit_resize), 0x41f0f0: (1, "thiscall", "probe"), 0x4168d0: (1, "thiscall", "probe"),
    0x418b40: (1, "thiscall", "probe", None, lit_edit_text_record),
}

SPECS += [
    # Dead: 0x41f166, an empty vector above the maximum.
    dlg_spec("CListBox_SetItems", 0x0041f0f0,
             [lambda rng, pool: WORLD_BASE + (DLG_THIS + 0x420 if rng.random() < 0.15 else LIT_VECTOR)],
             presets=lit_list_box, virtuals={}, callees=LIT_LIST_CALLEES, exempt_blocks=(0x0041f166,)),
    # Dead: 0x41f297, an empty vector above the maximum.
    dlg_spec("CListBox_AddItem", 0x0041f250, [one_of(WORLD_BASE + LIT_DATA + 0x80), dlg_flag_byte],
             presets=lit_list_box, virtuals={}, callees=LIT_LIST_CALLEES, exempt_blocks=(0x0041f297,)),
    # Dead: 0x422185 clamps the length after growing an empty vector.
    dlg_spec("CDropdown_SetSelection", 0x00422120, [anything], presets=lit_dropdown,
             virtuals={0x04: 1}, callees=LIT_DROPDOWN_CALLEES, exempt_blocks=(0x00422185,)),
    # Dead: 0x42224d..0x42228f, the index check's empty-vector branches
    # (the vector was just found non-empty); 0x4223a5..0x42240c, the empty
    # string's destructor with a buffer (string("") has none).
    dlg_spec("CDropdown_SetItems", 0x004221d0, [one_of(WORLD_BASE + LIT_VECTOR)], presets=lit_dropdown,
             virtuals={0x04: 1}, callees=LIT_DROPDOWN_CALLEES,
             exempt_blocks=(0x0042224d, 0x00422262, 0x00422273, 0x00422278, 0x0042227b, 0x0042228f,
                            0x004223a5, 0x004223ac, 0x004223b0, 0x004223e6, 0x0042240c)),
    # SetText probed, its argument recorded by contents. Dead: 0x42326c and
    # 0x42329d free the temporaries' buffer, which the argument still shares
    # (as in CUpDown::UpdateText).
    Spec("CProgressBar_SetProgress", 0x00423160, "fastcall",
         [one_of(WORLD_BASE + DLG_THIS), anything, anything,
          lambda rng, pool: rng.choice([0, 1, 99, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, rng.getrandbits(32)])],
         callees={0x0041c810: (4, "thiscall", "probe", None, ud_settext_record)},
         exempt_blocks=(0x0042326c, 0x0042329d), eax_mask=0),
]


# -- wip/dialog-r12: CTextView::SetText / AppendLine (ui_text_view_text.cpp):
# the view at DLG_THIS (text +0x410 in scratch slot 14, the argument at
# DLG_OTHER in slot 15, sometimes sharing the text's buffer, sometimes the
# text itself), line numbers around the edges; Reflow changes the line count
# by its hash. The string members run, operator new is the bump allocator.
TVT_TEXT = SCRATCH + 14 * SCRATCH_SLOT_BYTES
TVT_OTHER = SCRATCH + 15 * SCRATCH_SLOT_BYTES
TVT_EDGES = [0, 1, 2, 3, 4, 5, 7, 10, 0x7FFFFFFF, 0xFFFFFFFF, 0x80000000]


def tvt_presets(rng, pool, args):
    fields, ptr = string_fields(rng, DLG_THIS + 0x410, TVT_TEXT)
    other, _ = string_fields(rng, DLG_OTHER, TVT_OTHER, shared_ptr=ptr)
    lines = [(DLG_THIS + offset, rng.choice(TVT_EDGES + [rng.getrandbits(32)]), 4) for offset in (0x400, 0x404, 0x408)]
    return fields + other + lines


def tvt_reflow(machine, ecx, args, h):
    machine.guest_write(ecx + 0x408, struct.pack("<I", rng_edge(h)))


def rng_edge(h):
    return TVT_EDGES[h % len(TVT_EDGES)] if (h >> 8) % 5 else (h >> 16) & 0xFFFFFFFF


TVT_CALLEES = {0x420eb0: (0, "thiscall", "probe", tvt_reflow), 0x41e380: (3, "thiscall", "probe"),
               0x420d60: (1, "thiscall", "probe"), 0x420d90: (0, "thiscall", "probe")}


def tvt_argument(rng, pool):
    return WORLD_BASE + (DLG_THIS + 0x410 if rng.random() < 0.15 else DLG_OTHER)


SPECS += [
    # Dead: a length above npos (0x4208b3) and, in the self-assignment,
    # erase(length)'s _Xran (0x4208c2).
    dlg_spec("CTextView_SetText", 0x00420890, [tvt_argument], presets=tvt_presets, virtuals={},
             callees=TVT_CALLEES, globals=null_string_count, exempt_blocks=(0x004208b3, 0x004208c2)),
    # Dead, in the temporaries' inlined destructors: erase(0, npos)'s
    # _Grow(0) is false (0x420b3c, 0x420bd0), and after the split the
    # buffer is unshared or frozen, so the last release frees it (the
    # decrement 0x420bf6 / 0x420bfb is never taken).
    dlg_spec("CTextView_AppendLine", 0x00420a40, [tvt_argument, dlg_flag_byte], presets=tvt_presets, virtuals={},
             callees=TVT_CALLEES, globals=null_string_count,
             exempt_blocks=(0x00420b3c, 0x00420bd0, 0x00420bf6, 0x00420bfb)),
]


# -- wip/dialog-r12: list destructors (ui_list_destructors.cpp), real C++
# classes (presets cd_*, their bases and members destroyed as code). The list
# view's Clear and its dictionary's, columns' and lines' destructors probed.
# (The vectors' elements are not read: their destructors are probed.)
def cd_list_view_at(rng, view, k=0):
    """A list view (seven controls: k .. k + 6, the last its header, a group)."""
    out = cd_group(rng, 0x59c, k, view if k else None) + cd_scroll_bar_at(rng, view + 0x198, k + 1) + \
        gm_vbptr(view + 0x4f8, 2 * (k + 6), 0x7c) + gm_group_lists(rng, view + 0x4f4) + \
        [(view + 0x100 + 0x74, rng.choice([0, rng.getrandbits(32)]), 4), (view + 0x574 + 0x18, 0, 4)]
    for vector in (view + 0xc8, view + 0xe4):  # columns, lines
        out += [(vector + 8, rng.choice([0, WORLD_BASE + CD_ITEMS]), 4),
                (vector + 0x10, rng.choice([0, 1, 2, 4, 0x80000000 | rng.getrandbits(31)]), 4)]
    return out


def cd_list_view(rng, pool, args):
    return cd_list_view_at(rng, CD_THIS - 0x59c)


CD_LIST_VIEW_PROBES = {address: (0, "thiscall", "probe") for address in (0x00423a20, 0x0060bd80, 0x004275e0, 0x004277d0)}
SPECS += [
    # Dead in each: the base pointer's null check (an object at address
    # 0xb8): 0x4220de, 0x42b3f9, 0x4239d7.
    Spec("CListBox_Destroy", 0x00421fc0, "fastcall", [CD_OBJ, anything], presets=cd_list_box, virtuals={0: 1},
         callees=CD_BASES_RUN, exempt_blocks=(0x004220de,), eax_mask=0),
    Spec("CDropdown_Destroy", 0x0042b380, "fastcall", [CD_OBJ, anything], presets=cd_dropdown, virtuals={0: 1},
         callees=CD_BASES_RUN, exempt_blocks=(0x0042b3f9,), eax_mask=0),
    Spec("CListView_Destroy", 0x00423870, "fastcall", [CD_OBJ, anything], presets=cd_list_view, virtuals={0: 1},
         callees={**CD_BASES_RUN, **CD_LIST_VIEW_PROBES}, exempt_blocks=(0x004239d7,), eax_mask=0),
]


# -- wip/dialog-r12: Dirk::CTeam's slots (game_team_slots.cpp): the team at
# TEAMSLOT_THIS (scratch slot 17), its id vector (+0x08) and waiting-player
# vector (+0x24) with FAKE_VTABLE, data in the slot, small or empty lengths;
# PlayerSetup, the type getter (types 0..3 by the hash), the resizes and
# 0x49ff00 probed; operator new fails sometimes.
TEAMSLOT_THIS = SCRATCH + 17 * SCRATCH_SLOT_BYTES
TEAMSLOT_CALLEES = {
    0x4351e0: (1, "thiscall", "probe"), 0x49f350: (0, "thiscall", lambda h: [0, 0, 1, 2, 2, 3][h % 6]),
    0x429a00: (1, "thiscall", lit_resize), 0x437fe0: (1, "thiscall", lit_resize),
    0x438070: (1, "thiscall", lit_resize), 0x437820: (1, "thiscall", "probe"),
    0x4379e0: (2, "thiscall", "probe"), 0x49ff00: (1, "thiscall", "probe"),
}


def teamslot_vector(rng, at, data):
    return [(at, FAKE_VTABLE, 4), (at + 8, WORLD_BASE + data, 4), (at + 0x0c, rng.choice([0, 0, 1, 4]), 4),
            (at + 0x10, rng.choice([0, 1, 2, rng.getrandbits(32)]), 4),
            (at + 0x14, 0 if rng.random() < 0.2 else rng.randrange(6), 4)]


def teamslot_presets(rng, pool, args):
    return teamslot_vector(rng, TEAMSLOT_THIS + 8, TEAMSLOT_THIS + 0x100) + teamslot_vector(rng, TEAMSLOT_THIS + 0x24, TEAMSLOT_THIS + 0x200)


def teamslot_bound(rng, pool):
    return rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 1, 2, 3, 5])


TEAMSLOT_OBJ = one_of(WORLD_BASE + TEAMSLOT_THIS)

SPECS += [
    # Dead: the loops index from 0 while below the length (re-read), so the
    # index checks' out-of-range branches inside them never run
    # (MissingFreeSlots 0x4a08be..0x4a090a, FitsPlayerCounts 0x4a0990..
    # 0x4a0a33, PlaceWaitingPlayers' search 0x4a0b34..0x4a0b7c and its
    # player index 0x4a0bc2..0x4a0c0a: nothing between the loop test and the
    # check changes the vectors); in PlaceWaitingPlayers' final id check, a
    # negative index (0x4a0c65) and the clamp of a length above 1 after
    # growing an empty vector (0x4a0c4e).
    Spec("CTeam_MissingFreeSlots", 0x004a0890, "fastcall", [TEAMSLOT_OBJ, anything], presets=teamslot_presets,
         virtuals={0x04: 1}, callees=TEAMSLOT_CALLEES,
         exempt_blocks=(0x004a08be, 0x004a08c2, 0x004a08dc, 0x004a08e8, 0x004a08ed, 0x004a08f0, 0x004a08fc,
                        0x004a0900, 0x004a0904, 0x004a0908, 0x004a090a)),
    Spec("CTeam_FitsPlayerCounts", 0x004a0950, "fastcall",
         [TEAMSLOT_OBJ, anything, teamslot_bound, teamslot_bound, teamslot_bound, teamslot_bound],
         presets=teamslot_presets, virtuals={0x04: 1}, callees=TEAMSLOT_CALLEES,
         exempt_blocks=(0x004a0990, 0x004a0998, 0x004a09ad, 0x004a09b5, 0x004a09ba, 0x004a09ca, 0x004a09d5,
                        0x004a09db, 0x004a09dd, 0x004a09e1, 0x004a09e9, 0x004a09f1, 0x004a0a12, 0x004a0a15,
                        0x004a0a29, 0x004a0a2d, 0x004a0a31, 0x004a0a33)),
    Spec("CTeam_AddWaitingPlayer", 0x004a0ad0, "fastcall", [TEAMSLOT_OBJ, anything, anything], presets=teamslot_presets,
         callees=TEAMSLOT_CALLEES, eax_mask=0),
    Spec("CTeam_PlaceWaitingPlayers", 0x004a0af0, "fastcall", [TEAMSLOT_OBJ, anything], presets=teamslot_presets,
         virtuals={0x04: 1}, callees=TEAMSLOT_CALLEES,
         exempt_blocks=(0x004a0b34, 0x004a0b38, 0x004a0b4d, 0x004a0b5a, 0x004a0b5e, 0x004a0b72, 0x004a0b76,
                        0x004a0b7a, 0x004a0b7c, 0x004a0bc2, 0x004a0bc6, 0x004a0bdb, 0x004a0be8, 0x004a0bec,
                        0x004a0c00, 0x004a0c04, 0x004a0c08, 0x004a0c0a, 0x004a0c4e, 0x004a0c65), eax_mask=0),
]


# -- wip/netdialogs-r15: small GameSettings members of the network code and
# the team vector's resize (game_settings_net.cpp). The object at world 0;
# the base resize 0x437d00 is probed (fails in about a third of the cases).
def gsn_length(rng, pool, args):
    return [(0x14, rng.randrange(-2, 40) & 0xFFFFFFFF, 4)]


def gsn_size(rng, pool):
    return rng.randrange(-2, 40) & 0xFFFFFFFF


SPECS += [
    Spec("GameSettings_ClearSlotInfosRequested", 0x004373b0, "thiscall", [], eax_mask=0),
    Spec("GameSettings_LocalNetId", 0x004373f0, "thiscall", []),
    Spec("GameSettings_SavedTickAndSeed", 0x00437430, "thiscall",
         [one_of(WORLD_BASE + 0x200, WORLD_BASE + 0x201), one_of(WORLD_BASE + 0x206, WORLD_BASE + 0x20b)], eax_mask=0),
    Spec("TeamVector_ResizeClampLength", 0x004382a0, "thiscall", [gsn_size], presets=gsn_length,
         callees={0x00437d00: (1, "thiscall", lambda h: 0 if h % 3 == 0 else h | 1)}),
]


# -- wip/netdialogs-r15: Menus::CDrawThread / Menus::priv::CDrawer members
# (menu_thread_members.cpp). The thread at world 0: its vtable and the
# CScreen's (+0x54) are FAKE_VTABLE, the CScreen's vbptr (+0x58) leads to the
# element at +0x150 (FAKE_VTABLE). The current screen, the message box and
# what the probed dialog constructors return are the object at MT_DIALOG
# (vbptr at +4, its element FAKE_VTABLE); the drawer's primary surface is at
# MT_SURFACE (vbptr at +0). Every callee is probed (operator new is the
# emulator's, failing sometimes); the handlers return AL.
MT_VBTABLE = 0x3000
MT_DIALOG = 0x3100
MT_SURFACE = 0x3400
MT_ELEMENT = 0x150


def mt_world(rng, pool, args):
    out = [(0, FAKE_VTABLE, 4), (0x54, FAKE_VTABLE, 4), (0x58, WORLD_BASE + MT_VBTABLE, 4),
           (MT_VBTABLE + 4, MT_ELEMENT - 0x58, 4), (MT_ELEMENT, FAKE_VTABLE, 4),
           (MT_VBTABLE + 0x10 + 4, 0x80, 4), (MT_DIALOG + 4, WORLD_BASE + MT_VBTABLE + 0x10, 4),
           (MT_DIALOG + 0x84, FAKE_VTABLE, 4),
           (MT_SURFACE, WORLD_BASE + MT_VBTABLE + 0x20, 4), (MT_VBTABLE + 0x20 + 4, 0x40, 4),
           (MT_SURFACE + 0x40, FAKE_VTABLE, 4),
           (0x8c, WORLD_BASE + MT_SURFACE, 4),
           (0x100, rng.choice([0, WORLD_BASE + MT_DIALOG, WORLD_BASE + MT_DIALOG]), 4),
           (0x130, rng.choice([0, WORLD_BASE + MT_DIALOG]), 4),
           (0xf4, rng.choice([0, WORLD_BASE + 0x3200]), 4), (0xf8, rng.choice([0, WORLD_BASE + 0x3300]), 4),
           (0x3200, FAKE_VTABLE, 4), (0x3300, FAKE_VTABLE, 4),
           (0x104, rng.choice([0, 2, 3, 7, 9, 10, 10, 16, 17]), 4),
           (0x108, rng.choice([0, 2, 3, 7, 9, 10, 16, 17, 17]), 4),
           (0x10c, rng.choice([0, 2, 7, 1, rng.getrandbits(32)]), 4),
           (0x140, rng.choice([0, 0, 1, rng.randrange(256)]), 1),
           (0x144, rng.choice([0xFFFFFFFF, rng.randrange(70)]), 4)]
    return out


def mt_code(rng, pool):
    return rng.choice([0, 1, 1, 2, 2, 3, 9, 10, 11, 12, 22, 5, rng.randrange(14, 22), rng.randrange(14, 22),
                       rng.getrandbits(32)])


def mt_key(rng, pool):
    return rng.choice([0x12, (rng.getrandbits(24) << 8) | 0x12, rng.getrandbits(32)])


def mt_dialog_object(h):
    return WORLD_BASE + MT_DIALOG


MT_CALLEES = {
    0x00493140: net_probe(), 0x004156b0: net_probe(), 0x0060b560: net_probe(), 0x0060d3e0: net_probe(),
    0x00416760: net_probe(), 0x005b6670: net_probe(), 0x00497d50: net_probe(3, "thiscall", mt_dialog_object),
    0x00497c40: net_probe(), 0x00415c80: net_probe(5), 0x005b64f0: net_probe(1), 0x00494550: net_probe(2),
    0x00497020: net_probe(1, "thiscall", lambda h: h & 0xFFFF0101), 0x00496c90: net_probe(1),
    0x00433810: net_probe(), 0x004318d0: net_probe(0, "thiscall", lambda h: h & 0xFFFF0101),
    0x00474010: net_probe(3, "thiscall", mt_dialog_object), 0x0043e800: net_probe(4, "thiscall", mt_dialog_object),
    0x0047bf20: net_probe(4, "thiscall", mt_dialog_object), 0x00484410: net_probe(5, "thiscall", mt_dialog_object),
    0x0048b8d0: net_probe(5, "thiscall", mt_dialog_object), 0x00476f10: net_probe(4, "thiscall", mt_dialog_object),
    0x004927e0: net_probe(5, "thiscall", mt_dialog_object),
    0x00430980: net_probe(0, "thiscall", lambda h: WORLD_BASE + 0x3800 + (h & 0x1c)),
    0x0060f480: net_probe(3), 0x00417920: net_probe(1), 0x00417a30: net_probe(1),
    0x004131b0: net_probe(1, "thiscall", lambda h: h & 0xFFFF0101),
    0x0061f9f0: net_probe(5, "cdecl", lambda h: WORLD_BASE + 0x3a00), 0x00498d60: net_probe(),
    0x004986b0: net_probe(1), 0x00412360: net_probe(), 0x00412350: net_probe(), 0x00412370: net_probe(),
    0x00412290: net_probe(0, "thiscall", lambda h: h & 0xFFFF0101), 0x00417f30: net_probe(2),
    0x00415aa0: net_probe(2), 0x005bf130: net_probe(5), 0x005fa690: net_probe(),
    0x005b7170: net_probe(1), 0x005b72e0: net_probe(),
}
MT_VIRTUALS = {0x00: 1, 0x04: 1, 0x14: 0, 0x1c: 0}
MT_STACK = (0x00200000, 0x00300000)  # emu.STACK_BASE .. + STACK_SIZE


def mt_by_contents(machine, ecx, args):
    """Arguments that point at locals (a RECT, an empty string) by their
    16 bytes: their addresses differ between the two frames."""
    return tuple(("stack", machine.guest_read(a, 16)) if MT_STACK[0] <= a < MT_STACK[1] else a for a in args)


def mt_string_by_contents(machine, ecx, args):
    """CMessageBox's text argument: ShowMessageBox's empty local string, by
    its allocator byte and its pointer/length/capacity (bytes 1..3 are
    padding, stack leftovers)."""
    def shown(a):
        if not MT_STACK[0] <= a < MT_STACK[1]:
            return a
        data = machine.guest_read(a, 16)
        return ("stack", data[:1] + data[4:])
    return tuple(shown(a) for a in args)


# The callees whose arguments include a local's address.
for _address in (0x00415aa0, 0x005bf130):
    MT_CALLEES[_address] = (*MT_CALLEES[_address], None, mt_by_contents)
MT_CALLEES[0x004927e0] = (*MT_CALLEES[0x004927e0], None, mt_string_by_contents)


def mt_spec(name, address, args, this=0, **kwargs):
    # Never probe the function itself (it is one of the members' callees).
    kwargs.setdefault("callees", {a: c for a, c in MT_CALLEES.items() if a != address})
    kwargs.setdefault("presets", mt_world)
    kwargs.setdefault("virtuals", MT_VIRTUALS)
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + this), anything, *args], **kwargs)


def mt_handler(name, address, **kwargs):
    return mt_spec(name, address, [anything, anything, anything, mt_code, anything], eax_mask=0xFF, **kwargs)


SPECS += [
    mt_spec("MenuDrawThread_ScalarDeletingDestructor", 0x00493110, [string_bool], this=4),
    mt_spec("MenuDrawThread_OnExit", 0x00493750, []),
    mt_spec("MenuDrawThread_CreateDrawer", 0x00493800, [], new_fails=0.2),
    # The else branches are past the false starts 0x4941dc / 0x494235.
    mt_spec("MenuDrawThread_OnMessage10", 0x004941c0, [anything] * 5, this=MT_ELEMENT, cover_until=0x00494206),
    mt_spec("MenuDrawThread_OnKeyDown", 0x00494210, [anything, mt_key, anything, anything, anything],
            this=MT_ELEMENT, cover_until=0x0049425f),
    mt_handler("MenuDrawThread_OnMessageBoxResult", 0x00495ce0),
    mt_handler("MenuDrawThread_OnModalDialogResult", 0x00495d00),
    mt_handler("MenuDrawThread_OnCreditsResult", 0x00496170),
    mt_handler("MenuDrawThread_OnCampaignEndResult", 0x00496c30),
    mt_handler("MenuDrawThread_OnLoadGameResult", 0x004953d0),
    mt_handler("MenuDrawThread_OnCampaignSelectResult", 0x00495130),
    mt_handler("MenuDrawThread_OnCampaignResult", 0x00495230, new_fails=0.2),
    mt_handler("MenuDrawThread_OnBriefingResult", 0x00495300, new_fails=0.2),
    mt_handler("MenuDrawThread_OnConnectionResult", 0x00495450, new_fails=0.2),
    mt_handler("MenuDrawThread_OnLobbyResult", 0x00495e40, new_fails=0.2),
    mt_handler("MenuDrawThread_OnLogonResult", 0x00495d30, new_fails=0.2),
    mt_handler("MenuDrawThread_OnGameSetupResult", 0x00495fb0, new_fails=0.2),
    mt_spec("MenuDrawThread_PopEvent", 0x00496c50, [one_of(WORLD_BASE + 0x3900)]),
    mt_spec("MenuDrawThread_ExitMenus", 0x00496c90, [anything], eax_mask=0xFF),
    mt_spec("MenuDrawThread_RunModalDialog", 0x00496cd0, [one_of(0, WORLD_BASE + MT_DIALOG, WORLD_BASE + MT_DIALOG)]),
    mt_spec("MenuDrawThread_ShowMessageBox3", 0x00496f20, [anything] * 3, new_fails=0.2),
    # The local string stays empty (CMessageBox takes it by const reference):
    # its inlined destructor's erase and release blocks are unreachable.
    mt_spec("MenuDrawThread_ShowMessageBox", 0x00496d50, [anything] * 2, new_fails=0.2,
            exempt_blocks=(0x496e69, 0x496e70, 0x496e75, 0x496eaf, 0x496ed4, 0x496edf, 0x496ee8, 0x496eef,
                           0x496ef4, 0x496efb)),
    mt_spec("MenuDrawThread_IsCDPresent", 0x00497020, [anything]),
    mt_spec("MenuDrawThread_OnVideoFinished", 0x00497c40, [], new_fails=0.2),
    mt_spec("MenuDrawThread_SetCursor", 0x00497d20, [anything]),
    mt_spec("MenuDrawer_Construct", 0x00497d50, [one_of(0, WORLD_BASE + 0x3c00), anything, anything]),
    mt_spec("MenuDrawer_DrawAndFlip", 0x00497e50, [one_of(WORLD_BASE + 0x3c00)]),
    mt_spec("MenuDrawer_SetDisplayMode", 0x00497ed0, []),
    mt_spec("MenuDrawer_ReleaseSurfaces", 0x00498640, [anything]),
    mt_spec("MenuDrawer_RestoreSurfaces", 0x00498690, []),
]


# -- b3-part1: the menu thread's screen switching (menu_thread_screens.cpp;
# written in round b3, run and fixed in the testing round t2). The thread
# world of mt_world; the
# result handlers (thread slots 14..29) take the message by value (5
# dwords); PromptForCD's answer is a string at world 0x3a80 (empty, or the
# text "CDPATH" at 0x3a91, reference count 0, frozen or 2 (shared: the
# inlined _Split copies it)), copied by the probe into its output string (an
# uninitialized local in the original: recorded as "out", not by its
# bytes; GetCDVideoDirectory and ConcatChars2 likewise write an empty
# string), the briefing chunks 11 / 12 at 0x3b00 / 0x3b80 (text at +8).
MTS_VIRTUALS = {**MT_VIRTUALS, **{off: 5 for off in range(0x38, 0x78, 4)}}


def mts_world(rng, pool, args):
    out = mt_world(rng, pool, args)
    out += [(0x104, rng.choice([0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 14, 15, 16, 17, 18, 19, 21, 22, 23,
                                rng.getrandbits(32)]), 4),
            (0x134, rng.choice([0, 0, 0, rng.randrange(1, 256)]), 1),
            (0x13c, rng.choice([0, 0, 0, rng.getrandbits(32)]), 4),
            (0x3a80, 0, 4)]
    if rng.random() < 0.5:
        out += [(0x3a84, 0, 4), (0x3a88, 0, 4), (0x3a8c, 0, 4)]
    else:
        out += [(0x3a84, WORLD_BASE + 0x3a91, 4), (0x3a88, 6, 4), (0x3a8c, 6, 4),
                (0x3a90, rng.choice([0, 0xFF, 2]), 1)] + [(0x3a91 + i, b, 1) for i, b in enumerate(b"CDPATH\0")]
    out += [(0x3b08 + i, b, 1) for i, b in enumerate(b"Briefing\0")]
    out += [(0x3b88 + i, b, 1) for i, b in enumerate(b"Extra\0")]
    return out


def mts_out_first(machine, ecx, args):
    """A callee's output string (an uninitialized local of the caller):
    recorded as "out", its address differs between the frames."""
    return ("out", *args[1:])


def mts_string_record(machine, ecx, args):
    """A string argument in the caller's frame, by its length and text."""
    return (lobby_string_contents(machine, args[0]), *args[1:])


def mts_prompt(machine, ecx, args, h):
    """PromptForCD(out, cd, 1): the answer at world 0x3a80 into `out`."""
    machine.guest_write(args[0], machine.guest_read(WORLD_BASE + 0x3a80, 16))
    return args[0]


def mts_out_text(machine, address, text_at, h):
    """Writes a std::string at `address`: empty (null), or "Dir" at world
    text_at + 1 with reference count 0 or frozen (0xFF). (A shared buffer
    would be split by the erase that precedes the release.)"""
    variant = h & 3
    if variant == 0:
        machine.guest_write(address, bytes(16))
        return
    machine.guest_write(WORLD_BASE + text_at, bytes([0xFF if variant == 2 else 0]) + b"Dir\0")
    ptr = WORLD_BASE + text_at + 1
    machine.guest_write(address, bytes(4) + ptr.to_bytes(4, "little") + (3).to_bytes(4, "little")
                        + (3).to_bytes(4, "little"))


def mts_directory_out(machine, ecx, args, h):
    """GetCDVideoDirectory(out, which): a string in `out`."""
    mts_out_text(machine, args[0], 0x3c00, h)
    return args[0]


def mts_concat_out(machine, ecx, args, h):
    """ConcatChars2 (fastcall, ECX the result): a string in ECX."""
    mts_out_text(machine, ecx, 0x3c40, h)
    return ecx


def mts_chunk(h):
    """GetChunk: none, or one of the two texts (by the probe's hash)."""
    return (0, WORLD_BASE + 0x3b00, WORLD_BASE + 0x3b80)[h % 3]


def mts_string_args(machine, ecx, args):
    """CBriefingDialog's two strings (locals) by pointer/length/capacity and
    text: the allocator byte is a stack leftover in the original."""
    def shown(a):
        if not MT_STACK[0] <= a < MT_STACK[1]:
            return a
        data = machine.guest_read(a, 16)
        ptr = int.from_bytes(data[4:8], "little")
        length = int.from_bytes(data[8:12], "little")
        text = machine.guest_read(ptr, length) if ptr and length < 64 else b""
        return ("stack", data[8:], text)
    return tuple(shown(a) for a in args)


MTS_CALLEES = {
    **MT_CALLEES,
    0x00478b90: net_probe(4, "thiscall", mt_dialog_object), 0x0047a320: net_probe(3, "thiscall", mt_dialog_object),
    0x004923d0: net_probe(2, "thiscall", mt_dialog_object), 0x00476d60: net_probe(4, "thiscall", mt_dialog_object),
    0x00479de0: (*net_probe(5, "thiscall", mt_dialog_object), None, mts_string_args),
    # CampaignMissionCD (mission) ret 4; PromptForCD (out, cd, 1) ret 0xc.
    0x00413bf0: net_probe(1), 0x00497040: (3, "thiscall", "probe", mts_prompt, mts_out_first),
    0x00412340: net_probe(0, "thiscall", lambda h: WORLD_BASE + 0x3c80),
    0x004a60f0: net_probe(2, "thiscall", mts_chunk), 0x004a6310: net_probe(2),
}


def mts_spec(name, address, args, **kwargs):
    kwargs.setdefault("callees", {a: c for a, c in MTS_CALLEES.items() if a != address})
    kwargs.setdefault("presets", mts_world)
    kwargs.setdefault("virtuals", MTS_VIRTUALS)
    return mt_spec(name, address, args, **kwargs)


def mts_launch_code(rng, pool):
    return rng.choice([1, 1, 10, 10, 10, 13, 0, 2, rng.getrandbits(32)])


SPECS += [
    mts_spec("MenuDrawThread_OnResultMessage", 0x00494260, [anything] * 5, this=MT_ELEMENT),
    # Exempt: the inlined _Tidy(true) of the briefing's second string after
    # its out-of-line erase(0, npos) (0x4958bd frozen, 0x4958c1 decrement):
    # erase splits a shared buffer (reference count 0 afterwards), and
    # nothing freezes this local (CBriefingDialog takes it by reference).
    mts_spec("MenuDrawThread_OnGameLaunchResult", 0x004955b0,
             [anything, anything, anything, mts_launch_code, anything], eax_mask=0xFF, new_fails=0.2,
             exempt_blocks=(0x004958bd, 0x004958c1)),
    # Only states with a default screen (another state asserts), and
    # operator new succeeds (no screen: ThrowOutOfMemory).
    # The intro video: GetCDVideoDirectory / ConcatChars2 / PlayVideo
    # probed, the error text at 0x3b08 (TextAddress), sprintf real.
    mts_spec("MenuDrawThread_OnMainMenuResult", 0x00494990,
             [anything, anything, anything, lambda rng, pool: rng.choice(
                 [1, 3, 4, 5, 5, 6, 7, 8, 8, 10, 22, 23, 24, 2, 9, 25, rng.getrandbits(32)]), anything],
             eax_mask=0xFF, new_fails=0.2,
             # Exempt: the release's decrement of the video file / directory
             # strings (0x494b27, 0x494b88) right after erase(0, npos), which
             # splits a shared buffer (reference count 0 afterwards, or null).
             exempt_blocks=(0x00494b27, 0x00494b88),
             callees={**{a: c for a, c in MTS_CALLEES.items() if a != 0x00494990},
                      0x00476f10: net_probe(4, "thiscall", mt_dialog_object),
                      0x00484410: net_probe(5, "thiscall", mt_dialog_object),
                      0x00438d70: (*net_probe(9, "thiscall", mt_dialog_object), None, mts_string_args),
                      0x00416760: net_probe(), 0x00412c30: (2, "thiscall", "probe", mts_directory_out, mts_out_first),
                      0x00437480: (1, "thiscall", "probe", mts_concat_out),  # fastcall, 1 stack argument
                      0x004988d0: (1, "thiscall", "probe", None, mts_string_record),  # the path by contents
                      0x005faaa0: net_probe(2, "thiscall", lambda h: WORLD_BASE + 0x3b08),
                      0x00496d50: (*net_probe(2), None, mts_string_args), 0x00412800: net_probe()}),
    # SetActualScreen: every state (one without a default screen asserts,
    # a failed operator new or a null screen throws ThrowOutOfMemory: both
    # end the run, compared). Exempt: in the campaign's inlined compare of
    # PromptForCD's answer with "" (0x7a7868), the null test of the
    # constant (0x494638, 0x49464d, 0x49464f, 0x49465f) and, with zero
    # characters compared, a differing cmps (0x494636) or a length below 0
    # (0x49466c); in the temporary's inlined erase after the inlined _Split
    # (refcount 0 or null afterwards), _Grow(0) returning true (0x494700)
    # and the release's decrement (0x49472a); and a null screen after
    # ThrowOutOfMemory, which does not return (0x49492c).
    mts_spec("MenuDrawThread_SetActualScreen", 0x00494550,
             [one_of(0, 16, 16, 18, 19, 22, 1, 5, 23), one_of(0, 0, WORLD_BASE + MT_DIALOG)], new_fails=0.2,
             callees={**{a: c for a, c in MTS_CALLEES.items() if a != 0x00494550},
                      0x00610960: (1, "thiscall", "throw"), 0x006119b0: (1, "thiscall", "throw")},
             exempt_blocks=(0x00494636, 0x00494638, 0x0049464d, 0x0049464f, 0x0049465f, 0x0049466c,
                            0x00494700, 0x0049472a, 0x0049492c)),
]


# -- wip/netdialogs-r15: small members of the menu dialogs
# (menu_dialog_members.cpp). The credits dialog's slot-10 `this` at world
# 0x400 (its vbptr at 0x25c -> the element at 0x65c), the launch dialog at
# world 0 (vbptr +4 -> the element at 0x204, the shared data +0xc4 at world
# 0x800), the setup dialog's slot-26 `this` at world 0x3400 (the dialog at
# 0x11c, its vbptr at 0x120 -> the element at 0x220; or `this` 0x32e4, no
# dialog), the setup dialog for its team list at world 0 (+0x3250 the
# updating flag). Every callee is probed.
MD_VBTABLE = 0x3000


def md_world(rng, pool, args):
    return [(MD_VBTABLE + 4, 0x400, 4), (MD_VBTABLE + 0xc, 0x200, 4), (MD_VBTABLE + 0x14, 0x100, 4),
            (0x25c, WORLD_BASE + MD_VBTABLE, 4), (0x65c, FAKE_VTABLE, 4),
            (0x4, WORLD_BASE + MD_VBTABLE + 8, 4), (0x204, FAKE_VTABLE, 4),
            (0x120, WORLD_BASE + MD_VBTABLE + 0x10, 4), (0x220, FAKE_VTABLE, 4),
            (0xc4, WORLD_BASE + 0x800, 4), (0xcc, rng.choice([0, 0, 1, rng.randrange(256)]), 1),
            (0x3250, rng.choice([0, 0, 1, rng.randrange(256)]), 1)]


def md_flag(h):
    return (h & 0xFFFFFF00) | (h >> 8 & 1)


MD_CALLEES = {
    0x00413be0: net_probe(0, "thiscall", md_flag), 0x00615ea0: net_probe(2), 0x00417480: net_probe(3),
    0x005a4160: net_probe(), 0x004672e0: net_probe(), 0x00433810: net_probe(), 0x00416140: net_probe(2),
    0x00431900: net_probe(0, "thiscall", md_flag), 0x004672d0: net_probe(), 0x0060da00: net_probe(1),
    0x0060da20: net_probe(), 0x00436b90: net_probe(), 0x00455340: net_probe(1), 0x004878b0: net_probe(1),
    0x00488ac0: net_probe(), 0x004887d0: net_probe(), 0x00488dc0: net_probe(),
}


def md_spec(name, address, this, args, **kwargs):
    return Spec(name, address, "fastcall", [one_of(*this), anything, *args], presets=md_world,
                callees={a: c for a, c in MD_CALLEES.items() if a != address}, virtuals={0x1c: 0}, **kwargs)


def md_bool(rng, pool):
    return rng.choice([0, 1, rng.getrandbits(32), rng.getrandbits(24) << 8])


SPECS += [
    md_spec("CCreditsDialog_OnMessage20", 0x00492750, [WORLD_BASE + 0x400], [anything] * 5),
    md_spec("CCreditsDialog_Draw", 0x00492790, [WORLD_BASE + 0x400], [anything] * 3),
    md_spec("CGameLaunchDialog_OnCancel", 0x0048c550, [WORLD_BASE], [anything]),
    md_spec("CGameLaunchDialog_OnWarp", 0x0048c820, [WORLD_BASE], [anything]),
    md_spec("CGameSetupDialog_OnParentChanged", 0x00486e60, [WORLD_BASE + 0x3400, WORLD_BASE + 0x3400, 0x32e4],
            [md_bool], eax_mask=0xFF),
    # cover_until: padding up to the functor 0x4882e0 (not a known start).
    md_spec("CGameSetupDialog_OnTeamListChanged", 0x004882b0, [WORLD_BASE], [anything] * 3, eax_mask=0xFF,
            cover_until=0x004882d2),
    md_spec("CGameSetupDialog_TeamRow", 0x00488ab0, [WORLD_BASE], [anything]),
]


# -- the menu dialogs that are real C++ classes (menu_dialog_destructors*.cpp):
# whole dialogs as in the controls' destructors (cd_*), `this` at world
# DG_THIS; the members' controls number 1, 2, ..., their texts in scratch
# slots DG_TEXTS on.
DG_THIS = 0x4000
DG_TEXTS = 60


def dg_text_button(rng, button, k, slot):
    return cd_control(rng, button, 0x74, k) + cd_string(rng, button + 0x5c, slot) + \
        [(button + 0x49, rng.choice([0, 1, 0x80]), 1), (button + 0x40, rng.choice([0, uictl_fake(2 * k + 1)]), 4),
         (button + 0x74 + 0x18, 0, 4)]


def dg_text_view(rng, view, k, slot):
    """(six controls: k .. k + 5)"""
    return cd_group(rng, 0x434, k, view) + cd_scroll_bar_at(rng, view + 0xc0, k + 1) + cd_string(rng, view + 0x410, slot)


def dg_plain_button(rng, button, k):
    return cd_control(rng, button, 0x50, k) + \
        [(button + 0x49, rng.choice([0, 1, 0x80]), 1), (button + 0x40, rng.choice([0, uictl_fake(2 * k + 1)]), 4),
         (button + 0x50 + 0x18, 0, 4)]


def dg_dialog(element, members, this=DG_THIS):
    """Presets for a dialog with its element at `element`: its own parts, then members(rng, dialog)."""
    def presets(rng, pool, args):
        return cd_group(rng, element, 0, this - element) + members(rng, this - element)
    return presets


def dg_message_box(rng, box):
    """The label an object with a fake vtable; the buttons controls whose element has one."""
    out = [(0x5000, FAKE_VTABLE, 4), (box + 0xc4, rng.choice([0, WORLD_BASE + 0x5000]), 4)]
    for at, button in ((0xc8, 0x5100), (0xcc, 0x5200)):
        out += [(box + at, 0 if rng.random() < 0.25 else WORLD_BASE + button, 4), (button + 0x74, FAKE_VTABLE, 4),
                *gm_vbptr(button + 4, 2, 0x70)]
    return out


def dg_credits(rng, dialog):
    return dd_view(rng, dialog + 0xc0) + dg_plain_button(rng, dialog + 0x134, 1)


def dd_view(rng, view):
    """Credits::CreditsView: its first text piece and its scroller, each set or 0."""
    return [(view + offset, 0 if rng.random() < 0.25 else WORLD_BASE + target, 4)
            for offset, target in ((8, 0x2c00), (0x68, 0x2b00))]


def dg_image_button(rng, button, k):
    return cd_control(rng, button, 0x60, k) + \
        [(button + 0x49, rng.choice([0, 1, 0x80]), 1), (button + 0x40, rng.choice([0, uictl_fake(2 * k + 1)]), 4),
         (button + 0x60 + 0x18, 0, 4)]


def dg_campaign(rng, dialog):
    """The mission near both audio ranges' edges."""
    return dg_text_view(rng, dialog + 0xd0, 1, DG_TEXTS) + dg_text_view(rng, dialog + 0x528, 7, DG_TEXTS + 1) + \
        dg_text_button(rng, dialog + 0x9a4, 13, DG_TEXTS + 2) + dg_text_button(rng, dialog + 0xa38, 14, DG_TEXTS + 3) + \
        [(dialog + 0x97c + 0x18, 0, 4),
         (dialog + 0xc8, rng.choice([-1, 0, 5, 23, 24, 30, 47, 48, 60, 71, 72, 100]) & 0xFFFFFFFF, 4)]


def dg_main_menu(rng, menu):
    return [row for k in range(13) for row in dg_text_button(rng, menu + 0xc8 + 0x94 * k, 1 + k, DG_TEXTS + k)] + \
        cd_label(rng, menu + 0x84c, DG_TEXTS + 13)


def dg_nation_select(rng, dialog):
    out = []
    for k, at in enumerate((0xc4, 0x134, 0x1a4, 0x7e8, 0x858, 0x8c8, 0x9c0, 0xa30, 0xb6c)):
        out += dg_plain_button(rng, dialog + at, 1 + k)
    for k in range(3):
        out += dg_text_button(rng, dialog + 0x214 + 0x94 * k, 10 + k, DG_TEXTS + k)
    for k in range(5):
        out += dg_image_button(rng, dialog + 0x3d0 + 0x80 * k, 13 + k)
    for k, at in enumerate((0x650, 0x694, 0x6d8, 0x71c, 0x760, 0x7a4, 0x938, 0x97c, 0xaa0, 0xae4, 0xb28)):
        out += cd_label(rng, dialog + at, DG_TEXTS + 3 + k)
    return out


def dg_vector(rng, at, slot):
    """A Watcom vector with a block (or none) and no elements: the elements' destructors are not reached."""
    return [(at + 8, rng.choice([0, WORLD_BASE + 0xa000 + 0x40 * slot]), 4), (at + 0x10, 0, 4)]


def dg_game_stats(rng, dialog):
    return cd_label(rng, dialog + 0xc4, DG_TEXTS) + cd_list_view_at(rng, dialog + 0x108, 1) + \
        dg_plain_button(rng, dialog + 0x6c4, 8)


def dg_game_launch(rng, dialog):
    out = cd_list_view_at(rng, dialog + 0xd0, 1)
    for k in range(5):
        out += dg_image_button(rng, dialog + 0x68c + 0x80 * k, 8 + k)
    for k in range(3):
        out += dg_text_button(rng, dialog + 0x90c + 0x94 * k, 13 + k, DG_TEXTS + k)
    for k, at in enumerate((0xac8, 0xb0c, 0xb50, 0xb94)):
        out += cd_label(rng, dialog + at, DG_TEXTS + 3 + k)
    return out


# The connection dialog: its nine controls at 0x9400 + 0x40 k (vbptr +4 ->
# vbtable 0x9300, displacement 0x20, element FAKE_VTABLE) and six texts at
# 0x9800 + 0x10 k (FAKE_VTABLE), each set or 0; the shared data at 0x9a00
# (net state / request 0..6, the event at 0x9a40); the session list's block at
# 0x9c00 or none with -1..4 sessions, their names in scratch slots.
def dg_connection(rng, dialog):
    def maybe(at, target):
        return (dialog + at, 0 if rng.random() < 0.25 else WORLD_BASE + target, 4)
    out = [(0x9300, 0, 4), (0x9304, 0x20, 4), (dialog + 0xc0, WORLD_BASE + 0x9a00, 4), (0x9a00, WORLD_BASE + 0x9a40, 4),
           (0x9a08, rng.randrange(7), 4), (0x9a0c, rng.randrange(7), 4), (dialog + 0xcc + 0x18, 0, 4),
           maybe(0x200 + 8, 0x9c00), (dialog + 0x200 + 0x10, rng.randrange(-1, 5) & 0xFFFFFFFF, 4)]
    for k in range(9):  # search, new game, join, cancel; the lists; name, address
        control = 0x9400 + 0x40 * k
        out += [(control + 4, WORLD_BASE + 0x9300, 4), (control + 0x24, FAKE_VTABLE, 4), maybe(0x134 + 4 * k, control)]
    for k in range(6):  # the captions, the address label, the status
        out += [(0x9800 + 0x10 * k, FAKE_VTABLE, 4), maybe(0x158 + 4 * k, 0x9800 + 0x10 * k)]
    for k in range(4):
        out += cd_string(rng, 0x9c00 + 0x60 * k + 0x50, DG_TEXTS + 1 + k)
    return out + cd_label(rng, dialog + 0xf0, DG_TEXTS)


# A page: a CScreenGroup member whose vbtable is number `slot`.
def dg_page(rng, page, slot):
    return gm_vbptr(page + 4, slot, 0x7c) + gm_group_lists(rng, page) + [(page + 0x80 + 0x18, 0, 4)]


# An edit field; its wide text in a scratch slot, a count byte before it.
def dg_edit(rng, edit, k, slot):
    """A CEditControl; no parent."""
    text = cd_buffer(slot)  # its wide text, a count byte before it
    return cd_control(rng, edit, 0x70, k) + \
        [(text + 1, rng.choice([0, 0xff, 1, 2, 0xfe]), 1),
         (edit + 0x50, rng.choice([0, WORLD_BASE + text + 2]), 4), (edit + 0x70 + 0x18, 0, 4)]


# The map selection dialog: its two map files FAKE_VTABLE objects or 0. The
# drop-down lists' and lists' items share their slots.
def dg_map_select(rng, dialog):
    out = [(0x9200, FAKE_VTABLE, 4), (0x9240, FAKE_VTABLE, 4)] + \
        [(dialog + at, 0 if rng.random() < 0.25 else WORLD_BASE + target, 4) for at, target in ((0x2650, 0x9200), (0x2654, 0x9240))]
    for k in range(7):
        out += dg_text_button(rng, dialog + 0xc8 + 0x94 * k, 1 + k, DG_TEXTS + k)
    out += cd_list_box_at(rng, dialog + 0x4d8, 8) + cd_list_box_at(rng, dialog + 0x2118, 14)
    for k, at in enumerate((0xa20, 0x10f0, 0x17c0)):
        out += cd_dropdown_at(rng, dialog + at, 20 + 9 * k, DG_TEXTS + 7 + k)
    out += dg_edit(rng, dialog + 0x1e90, 47, DG_TEXTS + 10)
    out += dg_page(rng, dialog + 0x93c, 2 * 48) + dg_page(rng, dialog + 0x1f20, 2 * 48 + 1)
    for k, at in enumerate((0x9dc, 0x10ac, 0x177c, 0x1e4c, 0x1fc0, 0x2004, 0x2048, 0x208c, 0x20d0)):
        out += cd_label(rng, dialog + at, DG_TEXTS + 11 + k)
    for k, at in enumerate((0x261c, 0x262c, 0x2640)):
        out += cd_string(rng, dialog + at, DG_TEXTS + 20 + k)
    return out + dg_vector(rng, dialog + 0x257c, 0) + dg_vector(rng, dialog + 0x2598, 1)


# The game setup dialog: its map file a FAKE_VTABLE object or 0, its
# dictionary empty. (61 controls: the texts from scratch slot 70 on.)
def dg_game_setup(rng, dialog):
    slot = iter(range(70, 112))
    out = [(0x9200, FAKE_VTABLE, 4), (dialog + 0x31b0, 0 if rng.random() < 0.25 else WORLD_BASE + 0x9200, 4)]
    for at in (0xcc, 0x110, 0x1e4, 0x2a8, 0x2ec, 0x330, 0x374, 0x3b8, 0xa8c, 0x1440, 0x1484, 0x21e4, 0x2228, 0x24b4,
               0x273c, 0x29c4):
        out += cd_label(rng, dialog + at, next(slot))
    out += dg_edit(rng, dialog + 0x154, 1, next(slot)) + dg_image_button(rng, dialog + 0x228, 2)
    for k, at in enumerate((0x400, 0xad0, 0x14c8, 0x1b58)):
        out += cd_dropdown_at(rng, dialog + at, 3 + 9 * k, next(slot))
    for k, at in enumerate((0x115c, 0x11f0, 0x1284, 0x1318, 0x13ac, 0x2fc4, 0x3058)):
        out += dg_text_button(rng, dialog + at, 39 + k, next(slot))
    for k, at in enumerate((0x2270, 0x24f8, 0x2780)):
        out += cd_up_down_at(rng, dialog + at, 46 + 3 * k, next(slot))
    out += cd_list_view_at(rng, dialog + 0x2a08, 55)
    for at in (0x3220, 0x3230, 0x3240, 0x32d0):
        out += cd_string(rng, dialog + at, next(slot))
    setups = dialog + 0x3254
    out += [(setups + 8 + 4 * k, 0, 4) for k in range(20)] + \
        [(setups + 0x5c, 0, 4), (setups + 0x60, 0, 4), (setups + 0x64, 8, 4), (setups + 0x68, 3, 4),
         (setups + 0x6c, 0, 4), (setups + 0x70, WORLD_BASE + setups + 8, 4), (setups + 0x74, 0, 4)]
    return out + dg_vector(rng, dialog + 0x31e8, 0) + dg_vector(rng, dialog + 0x3204, 1)


def dg_load_game(rng, dialog):
    return [row for k, at in enumerate((0xc8, 0xe4, 0x100)) for row in dg_vector(rng, dialog + at, k)] + \
        cd_list_view_at(rng, dialog + 0x120, 1) + cd_label(rng, dialog + 0x770, DG_TEXTS) + \
        [row for k, at in enumerate((0x6dc, 0x7b4, 0x848))
         for row in dg_text_button(rng, dialog + at, 8 + k, DG_TEXTS + 1 + k)]


DG_CALLEES = {**CD_BASES_RUN, 0x004979e0: net_probe(), 0x00615f70: net_probe(), 0x005a19a0: net_probe(), 0x0059f200: net_probe(),
              **CD_LIST_VIEW_PROBES}


DG_CALLEES.update({0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
                   0x00610de0: WIN32_THROWERS[0x00610de0]})  # the connection dialog's


def dg_spec(name, address, element, members, this=DG_THIS, callees=(), **kwargs):
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + this), anything],
                presets=dg_dialog(element, members, this), virtuals={0: 1, **dict(kwargs.pop("virtuals", ()))},
                callees={**DG_CALLEES, **dict(callees)}, eax_mask=0, **kwargs)


SPECS += [
    # Dead in each: the base pointer's null check (an object at address 0xb8).
    dg_spec("CMessageBox_Destroy", 0x00492c50, 0xf4, dg_message_box, exempt_blocks=(0x492d10,)),
    dg_spec("CCreditsDialog_Destroy", 0x00492620, 0x1a8, dg_credits, exempt_blocks=(0x492715,)),
    dg_spec("CCampaignEndDialog_Destroy", 0x0049a1d0, 0x158,
            lambda rng, dialog: dg_plain_button(rng, dialog + 0xe4, 1) + [(dialog + 0xc0 + 0x18, 0, 4)],
            exempt_blocks=(0x49a238,)),
    dg_spec("CBriefingDialog_Destroy", 0x0049b1c0, 0xaa4,
            lambda rng, dialog: dg_text_view(rng, dialog + 0xc8, 1, DG_TEXTS) +
            dg_text_view(rng, dialog + 0x520, 7, DG_TEXTS + 1) +
            dg_text_button(rng, dialog + 0x974, 13, DG_TEXTS + 2) + dg_text_button(rng, dialog + 0xa08, 14, DG_TEXTS + 3)),
    dg_spec("CCampaignDialog_Destroy", 0x004797e0, 0xaec, dg_campaign, exempt_blocks=(0x4799fd,)),
    dg_spec("CMainMenu_Destroy", 0x0049a7e0, 0x96c, dg_main_menu),
    dg_spec("CNationSelectDialog_Destroy", 0x0049ad10, 0xbe0, dg_nation_select),
    # 0x492358: the _Eos of the title's erase(0, npos) (nothing is left, _Grow(0) is false).
    dg_spec("CGameStatsDialog_Destroy", 0x00492270, 0x73c, dg_game_stats, exempt_blocks=(0x492358, 0x492394)),
    dg_spec("CLoadGameDialog_Destroy", 0x0049b650, 0x914, dg_load_game),
    dg_spec("CGameSetupDialog_Destroy", 0x00486950, 0x32e4, dg_game_setup),
    dg_spec("CMapSelectDialog_Destroy", 0x004816f0, 0x269c, dg_map_select),
    dg_spec("CGameLaunchDialog_Destroy", 0x0049bcf0, 0xcfc, dg_game_launch),
    dg_spec("CConnectionDialog_Destroy", 0x0047d7a0, 0x224, dg_connection, globals=empty_text,
            exempt_blocks=(0x47da62, 0x47db55)),
]


# -- wip/netdialogs-r15: menu dialog destructors (menu_dialog_destructors.cpp).
# `this` at world 0x1000; the credits view's members are set or 0. Every
# callee is probed (operator delete is the emulator's).
DD_THIS = 0x1000


def dd_world(rng, pool, args):
    return dd_view(rng, DD_THIS)


DD_CALLEES = {
    0x00416da0: net_probe(), 0x004180a0: net_probe(), 0x0041a900: net_probe(), 0x004156b0: net_probe(),
    0x00423870: net_probe(), 0x0041f010: net_probe(), 0x0041e210: net_probe(), 0x00615f70: net_probe(),
    0x005a4220: net_probe(), 0x005a19a0: net_probe(), 0x0059f200: net_probe(),
    0x0061e860: net_probe(3, "cdecl"), 0x004020a0: net_probe(), 0x00401f80: net_probe(2), 0x00401f60: net_probe(1),
    0x00402170: net_probe(1), 0x00407b10: net_probe(2), 0x00401b60: net_probe(), 0x0047d7a0: net_probe(),
}


def dd_spec(name, address, extra=(), presets=dd_world, **kwargs):
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE + DD_THIS), anything, *extra], presets=presets,
                callees=DD_CALLEES, virtuals={0: 1}, **kwargs)


SPECS += [
    dd_spec("CreditsView_Destroy", 0x00492590, eax_mask=0),
    dd_spec("CConnectionDialog_ScalarDeletingDestructor", 0x0049b980, extra=[string_bool]),
]
# -- lobbydialogs-r15: the lobby manager's small members
# (lobby_manager_members.cpp). The manager at world 0: suspended flag +8,
# state +0xc, the game flags +0x820/+0x821, start mode +0xb78, the
# selection (+0xe00 index, +0xf28 key), the entry vector at +0xde4 and the
# group vector at +0x6c8 (vtable FAKE_VTABLE, small lengths, blocks at
# +0x3000); the callees probed.
def lm_presets(rng, pool, args):
    return [(8, rng.choice([0, 0, rng.getrandbits(32)]), 4), (0xc, rng.randrange(8), 4),
            (0x820, rng.randrange(2), 1), (0x821, rng.choice([0, 0, 1]), 1), (0xb78, rng.randrange(5), 4),
            (0xe00, rng.choice([0xFFFFFFFF, rng.randrange(6), (rng.randrange(6) - 1) & 0xFFFFFFFF]), 4),
            (0xf28, rng.choice([0xFFFFFFFF, rng.getrandbits(32)]), 4),
            (0xde4, FAKE_VTABLE, 4), (0xde4 + 0x14, rng.choice([0, 1, 3, rng.getrandbits(32)]), 4),
            (0x6c8, FAKE_VTABLE, 4), (0x6c8 + 8, rng.choice([0, WORLD_BASE + 0x3000]), 4),
            (0x6c8 + 0xc, rng.randrange(2), 4), (0x6c8 + 0x14, rng.randrange(4), 4)]


def lm_find_index(machine, ecx, args, h):
    machine.guest_write(args[2], ((h % 7) - 1 & 0xFFFFFFFF).to_bytes(4, "little"))


LM_GROUP = WORLD_BASE + 0x2000
SPECS += [
    Spec("CLobbyManager_ChangeState", 0x004520e0, "thiscall", [below(8), anything, anything], presets=lm_presets,
         callees={0x00451ee0: (1, "thiscall", "probe"), 0x00451160: (3, "thiscall", "probe")}),
    Spec("CLobbyManager_GetStateGroup", 0x00452390, "thiscall", [one_of(LM_GROUP), below(4)], presets=lm_presets,
         callees={0x005daa50: (1, "thiscall", "probe"), 0x005da750: (0, "thiscall", "probe")}),
    Spec("CLobbyManager_SetOptionMask", 0x00457030, "thiscall", [anything], presets=lm_presets,
         callees={0x004564a0: (2, "thiscall", "probe")}),
    Spec("CLobbyManager_SendGameStatus", 0x00454d80, "thiscall", [anything] * 5, presets=lm_presets,
         callees={0x005dd700: (6, "thiscall", "probe")}, eax_mask=0),
    # The loop's inline index check (0x451f9e..0x451fea) only fixes an index
    # when the length changes under the loop or exceeds 0x80000000 (2^31
    # iterations): covered by the in-process LobbyManagerMembers_* (and the
    # same code in LobbyGroupVector_FixIndex).
    Spec("CLobbyManager_LeaveState", 0x00451ee0, "thiscall", [below(8)], presets=lm_presets, virtuals={0x04: 1},
         callees={0x00451eb0: (1, "thiscall", "probe"), 0x005db590: (1, "thiscall", "probe"),
                  0x0044d4e0: (1, "thiscall", "probe"), 0x005dd730: (1, "thiscall", "probe")},
         exempt_blocks=(0x00451f9e, 0x00451fa2, 0x00451fbc, 0x00451fc8, 0x00451fcd, 0x00451fd0, 0x00451fdc,
                        0x00451fe0, 0x00451fe4, 0x00451fe8, 0x00451fea), eax_mask=0),
    Spec("CLobbyManager_GetSelectionPosition", 0x00457570, "thiscall", [], presets=lm_presets,
         virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: lm_find_index}),
    Spec("CLobbyManager_CanStartGame", 0x004552c0, "thiscall", [], presets=lm_presets, eax_mask=0xFF,
         callees={0x005da3a0: (0, "thiscall", "probe"), 0x0049d8f0: (0, "thiscall", "probe")}),
    Spec("CLobbyManager_CanToggleGameFlag", 0x00455280, "thiscall", [], presets=lm_presets,
         callees={0x005da3a0: (0, "thiscall", "probe"), 0x0049d8f0: (0, "thiscall", "probe")}),
    Spec("Lobby_SetFlagBits", 0x00444b00, "stdcall", [one_of(WORLD_BASE), anything, below(3)], eax_mask=0),
    Spec("Lobby_SetButtonPressed", 0x00447ec0, "stdcall", [below(3), below(3), one_of(WORLD_BASE)],
         callees={0x0041acc0: (4, "thiscall", "probe")}),
]


# -- lobbydialogs-r15: the lobby screens' destructors
# (lobby_dialog_destructors.cpp). The dialogs are real C++ classes: their
# members and bases run as code on both sides (dg_spec). The lobby manager
# (this = world 0): its name string's buffer (+0x14) is 0 or lies at +0x2000
# (the inlined _Tidy reads its count byte), what it calls probed.
def ld_vector(rng, vector, block, stride):
    """A Watcom vector at world `vector`: no block or one at `block`, filled -1..2 (the elements
    its destructor destroys, their vtable the fake one: slot 0 deletes them)."""
    filled, block = rng.randrange(-1, 3), rng.choice([0, block, block])
    return [(vector + 8, WORLD_BASE + block if block else 0, 4), (vector + 0x10, filled & 0xFFFFFFFF, 4)] + \
        [(block + stride * e, FAKE_VTABLE, 4) for e in range(filled) if block and stride > 0x10]


def ld_servers(rng, dialog):
    """CLogonStatusDialog's members, and its server names: up to two strings."""
    return ld_members((), (0x114,), (0x158,), (0xf4, 0x104))(rng, dialog) + ld_vector(rng, dialog + 0xd4, 0x6000, 0x10) + \
        [field for k in range(2) for field in cd_string(rng, 0x6000 + 0x10 * k, DG_TEXTS + 10 + k)]


def ld_members(edits, labels, buttons, strings=()):
    def members(rng, dialog):
        slot, out = DG_TEXTS, []
        for k, (at, build) in enumerate([(at, dg_edit) for at in edits] + [(at, dg_text_button) for at in buttons]):
            out += build(rng, dialog + at, 1 + k, slot)
            slot += 1
        for at, build in [(at, cd_label) for at in labels] + [(at, cd_string) for at in strings]:
            out += build(rng, dialog + at, slot)
            slot += 1
        return out
    return members


# The download thread's waitable and CThread part, the heap button and text:
# objects with fake vtables (the last two set or 0); the waitable's slot 0,
# Wait, has two arguments: a table of its own.
def ld_download(rng, dialog):
    thread, button, text = 0x5000, 0x5100, 0x5200
    return [(dialog + 0xcc, WORLD_BASE + thread, 4), *gm_vbptr(thread, 2, 0x20), (thread + 0x20, FAKE_VTABLE + 0x40, 4),
            (thread + 0x24, FAKE_VTABLE, 4), (dialog + 0xd4, rng.choice([0, WORLD_BASE + button]), 4),
            *gm_vbptr(button + 4, 3, 0x70), (button + 0x74, FAKE_VTABLE, 4),
            (dialog + 0xd0, rng.choice([0, WORLD_BASE + text]), 4), (text, FAKE_VTABLE, 4)]


SPECS += [
    dg_spec("CCreatePlayerDialog_Destroy", 0x0044ec50, 0x48c,
            ld_members((0xc8, 0x158, 0x1e8), (0x278, 0x2bc, 0x300), (0x344, 0x3d8))),
    dg_spec("CCreateGroupDialog_Destroy", 0x0044efc0, 0x534,
            ld_members((0xc8, 0x158, 0x1e8), (0x278, 0x2bc, 0x300), (0x344, 0x3d8, 0x46c))),
    dg_spec("CLogonDialog_Destroy", 0x0044f340, 0x594,
            ld_members((0x1bc, 0x24c), (0xf0, 0x134, 0x178), (0x2dc, 0x370, 0x404, 0x498), (0xd0, 0xe0)),
            exempt_blocks=(0x44f54e,)),
    dg_spec("CLogonStatusDialog_Destroy", 0x0044f780, 0x224, ld_servers,
            exempt_blocks=(0x44f86f, 0x44f8b5)),  # grown, split (see the constructors below)
    dg_spec("CDownloadDialog_Destroy", 0x0043d090, 0x10c, ld_download, virtuals={0x40: 2}, exempt_blocks=(0x43d165,)),
]
# The dialogs' constructors, their bases' and members' run as code on both
# sides (lvc_built_spec): the pictures and texts of the graphics data, the
# settings and the text layouts probed. ignore_bytes: the labels' allocator
# bytes, the low byte of a stack address (their rectangle's; ui_static_text.cpp).
# The unwinding is compared in-process only (built_dialog_test_kit.h).
# exempt_blocks, dead code of the inlined string and vector functions:
# "null": a member's address, tested for null; "grown": after erase(0, npos),
# whose _Grow(0, false) never succeeds; "split": the count of a shared buffer
# taken down after an erase, which gave the string its own copy; "shared":
# the free of a temporary's buffer, which the label's text shares; "empty":
# the text is the empty literal, without a buffer. Others: at the spec.
DC_STRINGS = 0x1000  # the callers' strings at world +0x1000, 0x10 bytes each


def dc_picture(machine, ecx, args, h):
    machine.guest_write(args[0], struct.pack("<I", h & 0xFFFFFFFF))
    return args[0]


def dc_string_bytes(machine, address):
    allocator_, pointer, length, _ = struct.unpack("<4I", machine.guest_read(address, 16))
    return (length, bytes(machine.guest_read(pointer, length)) if pointer and length < 0x1000 else pointer)


# NarrowToWideString: the edit control's text as a wide string by value: no
# buffer, or one with its count byte before it (shared or not).
def dc_wide_text(machine, ecx, args, h):
    buffer = WORLD_BASE + SCRATCH + 76 * SCRATCH_SLOT_BYTES
    length = 0 if h % 4 == 0 else h % 9
    machine.guest_write(buffer, bytes([0, h >> 8 & 1]) + b"a\0" * length + bytes(2))
    machine.guest_write(ecx, struct.pack("<4I", 0, buffer + 2 if h % 4 else 0, length, length))
    return ecx


DC_CALLEES = {
    **TCC_BUILT_CALLEES,
    0x60b840: (0, "thiscall", "probe", dc_wide_text, lambda m, ecx, a: ()),
    0x4168c0: (0, "stdcall", "probe"), 0x5faaa0: (2, "thiscall", uictl_text),
    0x5fac70: (2, "thiscall", "probe", dc_picture, lambda m, ecx, a: (a[1],)),
    0x420890: (1, "thiscall", "probe", None, lambda m, ecx, a: (dc_string_bytes(m, a[0]),)),  # CTextView::SetText
    0x420d60: (1, "thiscall", "probe"),                                                    # CTextView::ScrollTo
    0x417090: (2, "thiscall", "probe"),                                                    # CScreenGroup::ShowChild
}


def dc_string(k):
    return one_of(WORLD_BASE + DC_STRINGS + 0x10 * k)


def dc_spec(name, address, args, vbtable, group_vbtable, strings=0, labels=(), callees=(), world=None, this=DLG_THIS,
            **kwargs):
    def surface(rng):
        length = rng.choice([0, 1, rng.randrange(40)])
        out = [(UICTL_TEXT + i, rng.randint(1, 255), 1) for i in range(length)] + [(UICTL_TEXT + length, 0, 1)]
        for k in range(strings):
            out += cd_string(rng, DC_STRINGS + 0x10 * k, DG_TEXTS + k)
        return out + (world(rng) if world else [])
    return lvc_built_spec(name, address, [*args, lvc_most], vbtable, group_vbtable,
                          callees={**DC_CALLEES, **dict(callees)}, surface=surface, this=this,
                          ignore_bytes=tuple(this + at + 0x28 for at in labels), **kwargs)


# A label the constructor makes with operator new (the pointer at `offset`):
# its allocator byte (see above) is cleared when it is added to the dialog.
def dc_heap_label(offset):
    def added(machine, ecx, args, h):
        label = WORLD_BASE + DLG_THIS + offset
        if args[0] and args[0] == struct.unpack("<I", machine.guest_read(label, 4))[0]:
            machine.guest_write(args[0] + 0x28, bytes(1))
    return {0x416f10: (1, "thiscall", "probe", added)}


def dc_flag(rng, pool):
    return rng.choice([0, 1, 0x100, rng.getrandbits(32)])


# Win32::CLock on the constructor's stack (ECX not recorded), the shared data's lock.
DC_LOCK = {0x4672d0: (0, "thiscall", "probe"), 0x60da00: (1, "stdcall", "probe"), 0x60da20: (0, "stdcall", "probe")}
DC_SHARED = 0x2000
LD_APP = 0x7e9168  # g_app


# Lobby_AskSerial: no text, or one in a block of its own, sometimes shared.
def dc_serial(machine, ecx, args, h):
    text = SCRATCH + 75 * SCRATCH_SLOT_BYTES
    length = 0 if h % 4 == 0 else h % 11
    machine.guest_write(WORLD_BASE + text, bytes([h >> 8 & 1 if h & 0x200 else 0]) + b"1" * length + bytes(16))
    machine.guest_write(args[0], struct.pack("<4I", 0, WORLD_BASE + text + 1 if length else 0, length, length))
    return args[0]


# The patch servers and files: up to three strings, sometimes a length, a
# capacity or a block that doesn't go with them.
def dc_patches(rng):
    out = []
    for at, strings, slot in ((0x284, 0x3000, DG_TEXTS), (0x2a0, 0x3040, DG_TEXTS + 4)):
        n = rng.randrange(4)
        out += [(DC_SHARED + at, FAKE_VTABLE, 4), (DC_SHARED + at + 8, WORLD_BASE + strings, 4),
                (DC_SHARED + at + 0xc, rng.choice([0, n + rng.randrange(2)]), 4), (DC_SHARED + at + 0x10, n, 4),
                (DC_SHARED + at + 0x14, rng.choice([0, n, n, n]), 4)]
        for k in range(4):
            out += cd_string(rng, strings + 0x10 * k, slot + k)
    return out + gm_vbptr(0x3100 + 4, 20, 0x10)


SPECS += [
    dc_spec("CCreatePlayerDialog_Construct", 0x0043bf90, [anything, anything], 0x656dfc, 0x656df4,
            labels=(0x278, 0x2bc, 0x300),
            exempt_blocks=(0x43c33a, 0x43c35d, 0x43c3cf, 0x43c3f5)),  # null
    dc_spec("CCreateGroupDialog_Construct", 0x0043d9a0, [anything, anything], 0x656f5c, 0x656f54,
            labels=(0x278, 0x2bc, 0x300),
            exempt_blocks=(
                0x43e1cb, 0x43e1eb, 0x43e22d, 0x43e253,  # null
                0x43dcfd, 0x43de7f, 0x43dffc,  # grown
                0x43dc6b, 0x43dded, 0x43df6d,  # shared
            )),
    dc_spec("CLogonDialog_Construct", 0x00438d70,
            [anything, anything, anything, anything, dc_flag, dc_string(0), dc_string(1), dc_flag], 0x656c58, 0x656c50,
            strings=3, labels=(0xf0, 0x134, 0x178),
            callees={0x412120: (0, "thiscall", lambda h: WORLD_BASE + DC_STRINGS + 0x20),   # GameConfig::String14
                     0x412270: (0, "thiscall", "probe"),                                    # GameConfig::Byte24
                     0x418b40: (1, "thiscall", "probe"),                                    # CEditControl::SetText
                     0x439540: (1, "thiscall", "probe", dc_serial, lambda m, ecx, a: ()),   # Lobby_AskSerial
                     0x4399d0: (1, "thiscall", "probe")},
            exempt_blocks=(
                0x439306, 0x43934e,  # null
                0x439469, 0x4394b2, 0x4394b8, 0x4394c6,  # the serial's erase(0, npos): a new length other than 0
                0x43947f, 0x439484, 0x439488, 0x4394e3, 0x4394e8,  # split
            )),                                  # Lobby_ForgetLogin
    dc_spec("CLogonStatusDialog_Construct", 0x0043a5a0,
            [anything, anything, one_of(WORLD_BASE + DC_SHARED, WORLD_BASE + DLG_THIS + 0xf4 - 0x13c), dc_string(0),
             lambda rng, pool: WORLD_BASE + DC_STRINGS + rng.choice([0, 0x10, 0x10, 0x10]), dc_flag, dc_flag],
            0x656d20, 0x656d18, strings=2, labels=(0x114,), callees={**DC_LOCK, 0x4676e0: (0, "thiscall", "probe")},
            world=lambda rng: cd_string(rng, DC_SHARED + 0x13c, DG_TEXTS + 2),
            exempt_blocks=(
                0x43a861,  # a name longer than npos
                0x43a893, 0x43a8ae, 0x43a8e1,  # no buffer: the name is a copy, which has one when it has a length
            )),
    dc_spec("CDownloadDialog_Construct", 0x0043cad0, [anything, anything, one_of(WORLD_BASE + DC_SHARED)],
            0x656eac, 0x656ea4, world=dc_patches, virtuals={4: 1},
            callees={**DC_LOCK, **dc_heap_label(0xd0), 0x464a10: (5, "thiscall", "this"), 0x60f390: (1, "thiscall", "probe"),
                     0x428720: (2, "cdecl", "probe"), 0x59f200: net_probe()},
            globals=lambda rng, pool, args: [(LD_APP, rng.choice([0, WORLD_BASE + 0x3100]), 4)], new_fails=0.3, new_fails_size=(0x10, 0xd8),
            exempt_blocks=(
                0x43cc65, 0x43cc69, 0x43cc7e, 0x43cc8b, 0x43cc9f, 0x43cca3, 0x43cca7, 0x43cca9,  # the loops' indexes, below the length just read, out of range
                0x43cd13, 0x43cd17, 0x43cd31, 0x43cd3d, 0x43cd42, 0x43cd45, 0x43cd55, 0x43cd59, 0x43cd5d,  # the same
                0x43cd61, 0x43cd63,  # the same
                0x43cecb, 0x43cef3,  # servers[0] of an empty vector: a length above 1, or below 0
                0x43cfc7, 0x43d015,  # no memory for the button or the text: both write to address 0
            )),
]

# CLobbyDialog: seven pages and about 60 controls. The lists' columns, lines
# and cells, the Watcom lists' resizes and what lies outside the UI probed.
LD_SHARED = 0x3000
LD_LABELS = (0x1ec8, 0x1f0c, 0x1f50, 0x32b4, 0x5d48)
LD_TEXT_BUTTONS = (*(0xfb0 + 0x94 * k for k in range(5)), 0x1e34, 0x2574, 0x3340, 0x33d4, 0x3468, 0x4c94, 0x5b8c, 0x5c20, 0x5cb4)
LD_BUTTONS = (0x2aec, 0x312c, 0x31ac, *(0x43b4 + 0x80 * k for k in range(6)), *(0x4d28 + 0x80 * k for k in range(11)))
LD_TEXT_VIEWS = (0x578, 0x2608, 0x3500, 0x3958, 0x3db0, 0x5738)
LD_LIST_VIEWS = (0x9d0, 0x12b8, 0x1878, 0x1fb8, 0x2b70, 0x46d8)
LD_IMAGES = (0x52c, 0xf8c, 0x1294, 0x1f94, 0x32f8, 0x331c, 0x46b4, 0x52a8)
LD_PAGES = tuple(0xcc + 0xa0 * k for k in range(7))
LD_LISTS = ((0x5d8c, 0x11c), (0x5da8, 0x11c), (0x5dc4, 0x11c), (0x5de0, 0x11c), (0x5dfc, 0x54), (0x5e18, 0x17c), (0x5e80, 0xc))
LD_LIST_SIZES = (0xb18, 0x348, 0xed8, 0x78)  # room for ten groups, players, private chats and messages


def ld_lobby(rng, dialog):
    out, k, slot = [], 1, 200
    for at in LD_TEXT_VIEWS:
        out += dg_text_view(rng, dialog + at, k, slot)
        k, slot = k + 6, slot + 1
    for at in LD_LIST_VIEWS:
        out += cd_list_view_at(rng, dialog + at, k)
        k += 7
    out += cd_list_box_at(rng, dialog + 0x52d0, k)
    k += 6
    for at in LD_TEXT_BUTTONS:
        out += dg_text_button(rng, dialog + at, k, slot)
        k, slot = k + 1, slot + 1
    for at in LD_BUTTONS:
        out += dg_image_button(rng, dialog + at, k)
        k += 1
    animated = dialog + 0x322c
    out += cd_control(rng, animated, 0x68, k) + [
        (animated + 0x49, rng.choice([0, 1, 0x80]), 1), (animated + 0x40, rng.choice([0, uictl_fake(2 * k + 1)]), 4),
        (animated + 0x68 + 0x18, 0, 4)]
    k += 1
    for at in (0x2a5c, 0x4204, 0x4294, 0x4324):
        out += dg_edit(rng, dialog + at, k, slot)
        k, slot = k + 1, slot + 1
    for at in LD_LABELS:
        out += cd_label(rng, dialog + at, slot)
        slot += 1
    for at in (0x5e38, 0x5e5c):
        out += cd_string(rng, dialog + at, slot)
        slot += 1
    for page in LD_PAGES:
        out += gm_vbptr(dialog + page + 4, 2 * k, 0x7c) + gm_group_lists(rng, dialog + page) + \
            [(dialog + page + 0x80 + 0x18, 0, 4)]
        k += 1
    for n, (at, stride) in enumerate(LD_LISTS):
        out += ld_vector(rng, dialog + at, 0x18000 + 0x400 * n, stride)
    out += [(dialog + at + 0x18, 0, 4) for at in (*LD_IMAGES, 0x550)]
    thread = 0x5000
    return out + [
        (0x5100, FAKE_VTABLE, 4), (dialog + 0x570, rng.choice([0, WORLD_BASE + 0x5100]), 4),  # the banner's surface
        (dialog + 0xc8, WORLD_BASE + LD_SHARED, 4), (dialog + 0x5ea4, rng.choice([0, 1, 0x80]), 1),
        (dialog + 0x5e6c, rng.choice([0, WORLD_BASE + thread, WORLD_BASE + thread]), 4), *gm_vbptr(thread, 2 * k, 0x20),
        (thread + 0x20, FAKE_VTABLE + 0x40, 4), (thread + 0x24, FAKE_VTABLE, 4)]


def dc_text_record(count):
    """A probed callee's arguments with the last one, a string, by its text."""
    return lambda m, ecx, a: (*a[:count], dc_string_bytes(m, a[count]))


# (The list box's calls of GDI succeed: the emulator would stop at the
# throw, where the group's own vtable words still differ, ours the compiler's
# for the class, set before the members; LobbyDialogConstruct_MatchOriginal
# throws for real, from every callee, and compares what the unwinding leaves.)
LD_VIRTUALS = {**DLGT_VIRTUALS, **{slot: (*DLGT_VIRTUALS[slot][:2], {"com": True, "returns": lambda h: 0}) for slot in (0x44, 0x68)}}
# SelectObject and GetTextMetricsA: the import entries lead to the starts of
# two functions the constructor doesn't call, probed.
LD_SELECT_OBJECT, LD_TEXT_METRICS = 0x415cd0, 0x41ca70


def ld_globals(rng, pool, args):
    return dlgt_globals(rng, pool, args) + [(0x655030, LD_SELECT_OBJECT, 4), (0x655034, LD_TEXT_METRICS, 4)]


def ld_text_metrics(machine, ecx, args, h):
    """A TEXTMETRICA: a height, ascent, descent and leadings of a font, the rest any."""
    words = [1 + (h >> 5 * k) % 31 if k < 5 else (h * (k + 1)) & 0xFFFFFFFF for k in range(14)]
    machine.guest_write(args[1], struct.pack("<14I", *words))
    return 1


LD_GDI = {LD_SELECT_OBJECT: (2, "stdcall", lambda h: h | 1),
          LD_TEXT_METRICS: (2, "stdcall", "probe", ld_text_metrics, lambda m, ecx, a: a[:1])}
LD_SURFACE = {address: TCC_CALLEES[address] for address in
              (0x5bfab0, 0x5bfaf0, 0x5bf2b0, 0x601270, 0x61f9f0, 0x5b7000, 0x5b70c0, 0x5bf0c0, 0x610960)}

SPECS += [
    dc_spec("CLobbyDialog_Construct", 0x0043e800, [anything, anything, one_of(WORLD_BASE + LD_SHARED)], 0x6570a4, 0x65709c,
            labels=LD_LABELS, this=0x10000, world=dlgt_surface_fields, globals=ld_globals, virtuals=LD_VIRTUALS,
            virtual_effects=DLGT_VIRTUAL_EFFECTS,
            callees={**DLGT_CALLEES, **LD_SURFACE, **LD_GDI, **DC_LOCK, 0x423ab0: (4, "thiscall", "probe"), 0x423d30: (5, "thiscall", "probe"),
                     0x423fe0: (2, "thiscall", "probe"), 0x4240f0: (2, "thiscall", "probe"),
                     0x4245c0: (3, "thiscall", "probe", None, dc_text_record(2)), 0x424f10: (2, "thiscall", "probe"),
                     0x41ca50: (1, "thiscall", "probe"), 0x4181f0: (1, "thiscall", "probe", None, dc_text_record(0)),
                     0x5ebfb0: net_probe(), 0x413b60: net_probe(), 0x413b80: (2, "thiscall", "probe"),
                     0x457030: (1, "thiscall", "probe"), 0x4489d0: net_probe(), 0x5fad20: (1, "thiscall", "probe")},
            new_fails=0.3, new_fails_size=LD_LIST_SIZES, max_cases=600, quick_cases=240,
            exempt_blocks=(
                0x43f19f,  # null: a constant's address
                0x4409b4, 0x440ad2, 0x440af7, 0x440cc6, 0x44109b, 0x441541,  # null: members' addresses
                0x43f188, 0x43f319, 0x43f4a6, 0x4405ca, 0x4405fb, 0x4407c7,  # freed: a copy still shares the buffer
                0x43f191,  # empty: a constant text, and the free above
                0x43f236, 0x43f3c3, 0x43f550, 0x4406a6,  # characters left after erasing them all
                0x43fdd0, 0x43fdda, 0x43fdde, 0x43fde4, 0x43fe4f, 0x43fe7f,  # a buffer: these strings are made from ""
                0x43fe97, 0x43fea1, 0x43fea5, 0x43feab,  # the same
                0x44063f, 0x440644, 0x4406c7, 0x4406cc,  # shared: a buffer just made
            )),
    dg_spec("CLobbyDialog_Destroy", 0x00441850, 0x60bc, ld_lobby, this=0x10000, virtuals={0x40: 2}, max_cases=600, quick_cases=240,
            exempt_blocks=(0x44194c, 0x441974, 0x44199c, 0x4419c4, 0x4419ec, 0x441a14, 0x44246a),  # null: members' addresses
            callees={**DC_LOCK, **{address: net_probe() for address in (
                         0x423a20, 0x60bd80, 0x4275e0, 0x4277d0, 0x467890,
                         0x4653d0, 0x601270)},
                     **{address: (1, "thiscall", "probe") for address in (0x44d4e0, 0x44d0d0, 0x44d9e0, 0x5b70c0)},
                     0x417090: (2, "thiscall", "probe"), 0x416870: (0, "cdecl", "probe"), 0x61f9f0: (5, "cdecl", "probe"),
                     0x412380: (4, "thiscall", "probe", None, lambda m, ecx, a: (
                         a[0] & 0xff, dc_string_bytes(m, a[1]), dc_string_bytes(m, a[2]), a[3] & 0xff))}),
]

# The menus' dialogs (vb12a).
DC_CONFIG = {address: (count, "thiscall", "probe") for address, count in (
    (0x4120a0, 0), (0x413bc0, 0), (0x413bd0, 0), (0x413be0, 0), (0x413bf0, 1), (0x413f20, 2), (0x414020, 0),
    (0x414030, 0), (0x414050, 1))}


def dc_path(machine, ecx, args, h):
    """A path returned by value: empty, or with a buffer of its own, sometimes shared."""
    text = WORLD_BASE + SCRATCH + (77 + len(machine.probe_calls) % 3) * SCRATCH_SLOT_BYTES
    length = 0 if h % 4 == 0 else 1 + h % 30
    machine.guest_write(text, bytes([h >> 8 & 1]) + b"p" * length + bytes(1))
    machine.guest_write(args[0], struct.pack("<4I", 0, text + 1 if length else 0, length, length))
    return args[0]


SPECS += [
    dc_spec("CMessageBox_Construct", 0x004927e0,
            [anything, dc_string(0), dc_string(1), lambda rng, pool: rng.choice([rng.randrange(64), rng.getrandbits(32)])],
            0x6583cc, 0x6583c4, strings=2, new_fails=0.05, callees=dc_heap_label(0xc4),
            exempt_blocks=(
                0x49296d, 0x492a02, 0x492ad5,  # null: written to or thrown for before
            )),
    dc_spec("CCreditsDialog_Construct", 0x004923d0, [anything], 0x65831c, 0x658314,
            callees={**DC_CONFIG, 0x416870: (0, "stdcall", "probe"), 0x5a3fc0: (1, "thiscall", "probe"),
                     0x615ea0: (2, "thiscall", "probe"), 0x5a19a0: net_probe()},
            exempt_blocks=(0x49253a,)),
    dc_spec("CCampaignEndDialog_Construct", 0x00476d60,
            [anything, anything, lambda rng, pool: rng.randint(-7, 63) & 0xFFFFFFFF], 0x657bb8, 0x657bb0,
            exempt_blocks=(0x476eb1,)),
    dc_spec("CBriefingDialog_Construct", 0x00479de0, [anything, anything, dc_string(0), dc_string(1)],
            0x657db8, 0x657db0, strings=2,
            exempt_blocks=(0x47a011, 0x47a031, 0x47a057, 0x47a07d)),
    dc_spec("CMainMenu_Construct", 0x00474010, [anything, anything], 0x657b10, 0x657b08, labels=(0x84c,), callees=DC_CONFIG,
            exempt_blocks=(
                0x475038, 0x47507d,  # null
                0x47431e, 0x47466d, 0x4749ed, 0x474c11,  # grown
                0x474282, 0x47490b, 0x47493c, 0x474af4, 0x474b27, 0x47534d, 0x47537e,  # shared
                0x4745bb, 0x4745c5, 0x4745c9, 0x4745cf, 0x474643,  # empty
                0x474a1b, 0x474a23, 0x474c37, 0x474c3b, 0x474bd9,  # the version: a buffer of its own, not shared; never an empty text
            )),
    dc_spec("CNationSelectDialog_Construct", 0x00476f10, [anything, anything, below(4)], 0x657c60, 0x657c58,
            labels=(0x650, 0x694, 0x6d8, 0x71c, 0x760, 0x7a4, 0x938, 0x97c, 0xaa0, 0xae4, 0xb28), callees=DC_CONFIG,
            exempt_blocks=(
                0x478292, 0x4787b6,  # null
                0x4773c8, 0x4773f1, 0x477533, 0x47755c, 0x4776a4, 0x4776cd, 0x477821, 0x47784a, 0x47799d,  # empty
                0x4779c6, 0x477b19, 0x477b42, 0x477d4d, 0x477d77, 0x477ed2, 0x477efc,  # empty
                0x47843b, 0x47856d, 0x478695, 0x478a78,  # shared
            )),
    dc_spec("CCampaignDialog_Construct", 0x00478b90, [anything, anything, below(72)], 0x657d10, 0x657d08,
            callees={**DC_CONFIG, 0x497040: (3, "thiscall", "probe", dc_path, lambda m, ecx, a: a[1:]),
                     0x412b00: (2, "thiscall", "probe", dc_path, lambda m, ecx, a: a[1:]),
                     0x4977c0: (1, "stdcall", "probe", None, lambda m, ecx, a: (dc_string_bytes(m, a[0]),))},
            exempt_blocks=(
                0x479326, 0x479379, 0x47939f,  # null
                0x478ef4, 0x4796ff,  # grown
                0x479012, 0x479016, 0x479177, 0x47917f, 0x47928b, 0x47928f, 0x47950b, 0x47950f, 0x479556,  # split
                0x47955a, 0x479617, 0x47961b,  # split
                0x479437, 0x4795c7,  # the address of the empty literal
                0x479730, 0x479767,  # missions below 0
            )),
]
LD_DESTRUCTOR_CALLEES = {address: (count, "thiscall", "probe") for address, count in (
    (0x0060bd80, 0), (0x005dac50, 0))}


def ld_manager_presets(rng, pool, args):
    # The strings: the player's name, the password, the texts' last lookup and
    # two of the argument texts' last lookup.
    out = [field for k, at in enumerate((0x10, 0xdb4, 0xe80, 0x4000, 0x4010)) for field in cd_string(rng, at, DG_TEXTS + k)]
    # The group, message and entry vectors, and the argument texts' last lookup.
    for k, (vector, stride) in enumerate(((0x6c8, 0x11c), (0x804, 0x11c), (0xdc4, 0x20), (0xde4, 4), (0xf0c, 0x10))):
        out += ld_vector(rng, vector, 0x3000 + 0x400 * k, stride)
    return out + [(0xe04 + 0x74, rng.choice([0, 1]), 4), (0xe90 + 0x74, rng.choice([0, 1]), 4)]


SPECS += [Spec("CLobbyManager_Destroy", 0x00450c10, "thiscall", [], presets=ld_manager_presets, eax_mask=0, virtuals={0x00: 1},
               exempt_blocks=(0x450e27,),  # split: a shared name got its own copy in the erase just before
               callees=LD_DESTRUCTOR_CALLEES)]
SPECS += [Spec("Folded_GetMember8", 0x00451100, "thiscall", [])]


# -- lobbydialogs-r16: CLobbyManager::UnlinkGameGroups and the entry list's
# record constructor (lobby_manager_members.cpp). UnlinkGameGroups: the
# manager at world 0 (lm_presets), the group vector +0x804 with
# FAKE_VTABLE (slot 1 appends a default element), its block 0 or at
# +0x3000, small lengths; the client calls and the bare resize probed.
# LobbyKeyedText: the key at +0x100, the text at +0x200 (buffer 0 or at
# +0x301 with a random count byte, length up to 20), this at world 0.
def lm_unlink_presets(rng, pool, args):
    return lm_presets(rng, pool, args) + [
        (0x804, FAKE_VTABLE, 4), (0x804 + 8, rng.choice([0, WORLD_BASE + 0x3000, WORLD_BASE + 0x3000]), 4),
        (0x804 + 0xc, rng.randrange(2), 4), (0x804 + 0x14, rng.choice([0, 1, 2, 3, 5]), 4)]


def keyed_text_presets(rng, pool, args):
    length = rng.randrange(21)
    return [(0x204, rng.choice([0, WORLD_BASE + 0x301, WORLD_BASE + 0x301]), 4), (0x208, length, 4),
            (0x20c, length + rng.randrange(8), 4), (0x300, rng.choice([0, 1, 0x7f, 0xfd, 0xfe, 0xff]), 1)]


SPECS += [
    Spec("CLobbyManager_UnlinkGameGroups", 0x00454c20, "thiscall", [anything], presets=lm_unlink_presets,
         virtuals={0x04: 1},
         callees={0x005dd630: (2, "thiscall", "probe"), 0x005dd730: (1, "thiscall", "probe"),
                  0x0044d4e0: (1, "thiscall", "probe")}, eax_mask=0),
    Spec("LobbyKeyedText_Construct", 0x00458060, "thiscall",
         [one_of(WORLD_BASE + 0x100), one_of(WORLD_BASE + 0x200)], presets=keyed_text_presets),
]


# -- lobbydialogs-r16: CCreatePlayerDialog::GetTexts (lobby_dialog_members.cpp).
# this = world 0; the name and password at +0x100 / +0x110, each empty or
# sharing characters at +0x1001 / +0x1081 (count byte 1..0xfd; random
# lengths); CEditControl::GetText probed: it hands out one of three texts
# at +0x200 (characters at +0x3001 + 0x40 k, counts including 0 (unshared),
# 0xfe and 0xff (copied: allocations)) or an empty one, its argument (the
# caller's local) recorded as "local".
CP_SOURCES = WORLD_BASE + 0x200


def cp_text(rng, at, chars, counts):
    if rng.randrange(5) == 0:
        return [(at + 4, 0, 4), (at + 8, 0, 4), (at + 12, 0, 4)]
    length = 1 + rng.randrange(20)
    return [(at + 4, WORLD_BASE + chars, 4), (at + 8, length, 4), (at + 12, length + rng.randrange(8), 4),
            (chars - 1, rng.choice(counts), 1), (chars + length, 0, 1)]


def cp_presets(rng, pool, args):
    out = []
    for k in range(3):
        out += cp_text(rng, 0x200 + 16 * k, 0x3001 + 0x40 * k, (0, 1, 2, 0x7f, 0xfd, 0xfe, 0xff))
    out += cp_text(rng, 0x100, 0x1001, (1, 2, 0x7f, 0xfd))
    out += cp_text(rng, 0x110, 0x1081, (1, 2, 0x7f, 0xfd))
    return out


def cp_get_text(machine, ecx, args, h):
    k = h % 4
    fields = bytes(12) if k == 3 else machine.guest_read(CP_SOURCES + 16 * k + 4, 12)
    machine.guest_write(args[0] + 4, fields)
    return args[0]


SPECS += [
    Spec("CCreatePlayerDialog_GetTexts", 0x0043c460, "thiscall", [one_of(WORLD_BASE + 0x100), one_of(WORLD_BASE + 0x110)],
         presets=cp_presets, eax_mask=0,
         callees={0x00418a10: (1, "thiscall", "probe", cp_get_text, lambda machine, ecx, args: ("local",))}),
]
# Lobby_ClearSerial: SetSerial probed, recorded with the string's fields
# (its allocator byte is the original's uninitialized stack).
SPECS += [
    Spec("Lobby_ClearSerial", 0x0043abc0, "thiscall", [], eax_mask=0,
         callees={0x00411bc0: (1, "thiscall", "probe", None,
                               lambda machine, ecx, args: (machine.guest_read(args[0] + 4, 12),))}),
]
# CCreateGroupDialog::GetTexts: set up like CCreatePlayerDialog::GetTexts,
# the third output at +0x120 (characters at +0x1101).
def cg_presets(rng, pool, args):
    return cp_presets(rng, pool, args) + cp_text(rng, 0x120, 0x1101, (1, 2, 0x7f, 0xfd))


SPECS += [
    Spec("CCreateGroupDialog_GetTexts", 0x0043e2c0, "thiscall",
         [one_of(WORLD_BASE + 0x100), one_of(WORLD_BASE + 0x110), one_of(WORLD_BASE + 0x120)],
         presets=cg_presets, eax_mask=0,
         callees={0x00418a10: (1, "thiscall", "probe", cp_get_text, lambda machine, ecx, args: ("local",))}),
]
# CLogonStatusDialog::Close / RunDownloadDialog (lobby_dialog_members.cpp):
# this = world 0, its vbptr (+4) -> vbtable at +0x200 ([1] = 0x40), the
# element at +0x44. Close: TextAddress returns null or a text at +0x3000;
# CStaticText::SetText (a string by value) recorded by length, capacity and
# characters (its buffer address and allocator byte are the frames' own).
# RunDownloadDialog: operator new (sometimes failing) gives the block; the
# CDownloadDialog constructor probe returns it (or null) and gives it a
# vbptr to a vbtable at +0x300 ([1] = 0x40) with FAKE_VTABLE at block +
# 0x44 (slot 0: the deleting destructor); RunModalDialog returns 0..3.
def ls_presets(rng, pool, args):
    length = rng.choice([0, 1 + rng.randrange(30)])
    return [(4, WORLD_BASE + 0x200, 4), (0x204, 0x40, 4), (0x44, FAKE_VTABLE, 4), (0x304, 0x40, 4),
            (0x3000 + length, 0, 1)] + [(0x3000 + k, 0x41 + rng.randrange(26), 1) for k in range(length)]


def ls_set_text_record(machine, ecx, args):
    length = args[2]
    text = machine.guest_read(args[1], min(length, 40)) if args[1] else b""
    return (length, args[3], args[1] != 0, text)


def ls_construct(machine, ecx, args, h):
    if h % 7 == 0:
        return 0
    machine.guest_write(ecx + 4, (WORLD_BASE + 0x300).to_bytes(4, "little"))
    machine.guest_write(ecx + 0x44, FAKE_VTABLE.to_bytes(4, "little"))
    return ecx


SPECS += [
    Spec("CLogonStatusDialog_Close", 0x0043aa30, "thiscall", [anything], presets=ls_presets, eax_mask=0,
         callees={0x00467890: (0, "thiscall", "probe"), 0x00416140: (2, "thiscall", "probe"),
                  0x005faaa0: (2, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x3000),
                  0x0041c810: (4, "thiscall", "probe", None, ls_set_text_record)}),
    Spec("CLogonStatusDialog_RunDownloadDialog", 0x0043bed0, "thiscall", [], presets=ls_presets, eax_mask=0,
         new_fails=0.15, virtuals={0: 1},
         callees={0x0043cad0: (4, "thiscall", "probe", ls_construct), 0x00610960: (1, "thiscall", "throw"),
                  0x00496cd0: (1, "thiscall", lambda h: h % 4), 0x0043aa30: (1, "thiscall", "probe")}),
]
# CLobbyManager::GetSelectedText / JoinStateGroup (lobby_manager_members.cpp),
# the manager at world 0 (lm_presets). GetSelectedText: the entry block at
# +0x3000 (or none), the real index check 0x428ee0; base_find probed: null
# or +0x2010, the record's text at +0x2000 (empty, or characters at +0x2101
# with a random count byte); the result at +0x400. JoinStateGroup:
# SwitchGroup probed, its third argument recorded by value, or for the
# local name (stack) by its fields after the allocator byte; operator
# delete compared by the emulator.
def lm_text_presets(rng, pool, args):
    length = rng.randrange(20)
    text = [(0x2004, 0, 4), (0x2008, 0, 4), (0x200c, 0, 4)] if rng.randrange(5) == 0 else [
        (0x2004, WORLD_BASE + 0x2101, 4), (0x2008, length, 4), (0x200c, length + rng.randrange(8), 4),
        (0x2100, rng.choice([0, 1, 0x7f, 0xfd, 0xfe, 0xff]), 1), (0x2101 + length, 0, 1)]
    return lm_presets(rng, pool, args) + text + [
        (0xde4 + 8, rng.choice([0, WORLD_BASE + 0x3000, WORLD_BASE + 0x3000]), 4), (0xde4 + 0xc, rng.randrange(3), 4)]


LM_STACK = (0x00200000, 0x00300000)  # emu.STACK_BASE .. + STACK_SIZE


def lm_switch_record(machine, ecx, args):
    if LM_STACK[0] <= args[2] < LM_STACK[1]:
        return (args[0], args[1], "local", machine.guest_read(args[2] + 4, 12))
    return tuple(args)


SPECS += [
    Spec("CLobbyManager_GetSelectedText", 0x004575f0, "thiscall", [one_of(WORLD_BASE + 0x400)],
         presets=lm_text_presets, virtuals={0x04: 1},
         callees={0x0060bab0: (1, "thiscall", lambda h: 0 if h % 3 == 0 else WORLD_BASE + 0x2010)}),
    Spec("CLobbyManager_JoinStateGroup", 0x00452160, "thiscall", [anything, one_of(WORLD_BASE + 0x2000, 0), anything],
         presets=lm_presets, eax_mask=0,
         callees={0x00452120: (3, "thiscall", "probe", None, lm_switch_record),
                  0x006119b0: (1, "thiscall", "throw")},
         exempt_blocks=(0x44ac1f, 0x44ac6b, 0x44ac75, 0x44ac79, 0x44ac7f, 0x44ac8a, 0x44acab, 0x44ad61, 0x44ad82)),
]

# -- lobbydialogs-r16: blocks of the specs above that are never reached
# (exempt_blocks):
# * the inlined string code on temporaries: the _Eos after erase(0, npos)
#   (_Grow(0) returns false), the count decrement after the split (the
#   split leaves the local unshared), a null buffer with a nonzero length,
#   n clipped to npos, the self-assignment branch (the source is a local or
#   the caller's separate text): GetName, both GetTexts, GetSelectedText,
#   LobbyKeyedText (0x458096..0x4580f2: text == &this->text, and 0x458168);
# * strings that are always empty: Lobby_ClearSerial's serial and its
#   temporaries (built from the constant ""), JoinStateGroup's name;
# * CLogonStatusDialog::Close: the temporaries' delete paths (the argument
#   still shares their buffer, so the count is never 0 on release);
# * UnlinkGameGroups: the inline index fixes (the index is the loop
#   counter, below the length re-read just before; nothing in between
#   changes the length), as in CLobbyManager_LeaveState.
LOBBY_R16_DEAD = {
    "CLMGameDescription_GetName": (0x450678, 0x450695, 0x450699),
    "CCreatePlayerDialog_GetTexts": (0x43c4f8, 0x43c540, 0x43c54a, 0x43c572, 0x43c58d, 0x43c5c0, 0x43c632),
    "CCreateGroupDialog_GetTexts": (0x43e357, 0x43e3ee, 0x43e4b5, 0x43e4d9),
    "CLobbyManager_GetSelectedText": (0x45775e,),
    "LobbyKeyedText_Construct": (0x458096, 0x45809d, 0x4580a7, 0x4580ac, 0x4580bc, 0x4580be, 0x4580c2, 0x4580ea,
                                 0x4580f2, 0x458168),
    "Lobby_ClearSerial": (0x43ac8b, 0x43ac95, 0x43ac99, 0x43ac9f, 0x43ace1, 0x43ace8, 0x43aced, 0x43ad23, 0x43ad49,
                          0x43ad55, 0x43ad60, 0x43ad6a, 0x43ad6e, 0x43ad81, 0x43ad99),
    "CLobbyManager_JoinStateGroup": (0x4522bb, 0x4522e4),
    "CLogonStatusDialog_Close": (0x43ab4d, 0x43ab7e),
    "CLobbyManager_UnlinkGameGroups": (0x454c55, 0x454c59, 0x454c73, 0x454c7f, 0x454c84, 0x454c87, 0x454c97, 0x454c9b,
                                       0x454c9f, 0x454ca3, 0x454ca5, 0x454ce9, 0x454ced, 0x454d07, 0x454d13, 0x454d18,
                                       0x454d1b, 0x454d27, 0x454d2b, 0x454d2f, 0x454d33, 0x454d35),
}
for _spec in SPECS:
    if _spec.ours in LOBBY_R16_DEAD:
        _spec.exempt_blocks = tuple(_spec.exempt_blocks or ()) + LOBBY_R16_DEAD[_spec.ours]


# -- wip/netdialogs-r16: CListViewFunctor::Invoke (list_view_functor.cpp) and
# CLoadGameDialog::FillList (load_game_dialog_members.cpp). The functor at
# world 0: its dialog at +0x200 (vbptr +4 -> a vbtable at +0x300 of small
# entries), the member a probe address (0x41abd0, (a, b, c) probed), the
# adjustment and the entry offset small. FillList: the tab flag at +0x11c;
# both fill members probed.
def lvf_presets(rng, pool, args):
    out = [(4, WORLD_BASE + 0x200, 4), (8, 0x0041abd0, 4), (0xc, rng.randint(-0x40, 0x40) & 0xFFFFFFFF, 4),
           (0x10, 4 * rng.randrange(4), 4), (0x204, WORLD_BASE + 0x300, 4)]
    return out + [(0x300 + 4 * k, rng.randint(-0x100, 0x100) & 0xFFFFFFFF, 4) for k in range(4)]


SPECS += [
    Spec("CListViewFunctor_Invoke", 0x00499120, "fastcall", [one_of(WORLD_BASE), anything, anything, anything, anything],
         presets=lvf_presets, callees={0x0041abd0: (3, "thiscall", "probe")}),
    Spec("CLoadGameDialog_FillList", 0x0047a7b0, "fastcall", [one_of(WORLD_BASE), anything],
         presets=lambda rng, pool, args: [(0x11c, rng.choice([0, 1, rng.randrange(256)]), 1)],
         callees={0x0047ad90: (0, "thiscall", "probe"), 0x0047b1d0: (0, "thiscall", "probe")}, eax_mask=0),
]


# -- wip/netdialogs-r16: Menus::CDrawThread's constructor and destructor
# (menu_draw_thread_lifetime.cpp). The thread object at world MDT_OBJECT,
# its vbptr (+0x58) -> a vbtable with displacement 0xf8 (the most derived
# constructor stores the game's own). Constructor: random arguments, the
# allocator failing sometimes (ThrowOutOfMemory ends the run),
# g_campaignMission random; the base classes' constructors and destructors
# run (ours are the compiler's calls). Destructor (ECX = object + 4; a thread
# that never ran, a screen with children: cd_screen): the timer (+0xfc) 0 or a FAKE_VTABLE object at its +4; the bag's list
# handed out by the probed get(0) as for CLogicThread (lt_get_link); the
# CScreen part's message list with entries or none. Dead: the bag list
# base's "entries left" branch (0x49322a, the loop empties it).
MDT_OBJECT = 0x20000
MDT_OWNED = 0x21000


def mdt_parts(rng, pool, args):
    return [(MDT_OBJECT + 0x58, WORLD_BASE + 0x20f00, 4), (0x20f04, 0xf8, 4),
            (MDT_OBJECT + 0xfc, rng.choice([0, WORLD_BASE + MDT_OWNED]), 4), (MDT_OWNED + 4, FAKE_VTABLE, 4),
            (LT_OBJECTS + 0x404, FAKE_VTABLE, 4),
            (MDT_OBJECT + 0x118 + 8, rng.choice([0, 1, rng.getrandbits(32)]), 4),
            (MDT_OBJECT + 0x54 + 0x7c + 8, rng.choice([0, rng.getrandbits(32)]), 4)]


def mdt_mission(rng, pool, args):
    return [(0x007dfdb0, rng.randint(-1, 80) & 0xFFFFFFFF, 4)]


SPECS += [
    Spec("MenusDrawThread_Construct", 0x00492f50, "fastcall",
         [one_of(WORLD_BASE + MDT_OBJECT), anything, anything, anything, anything,
          lambda rng, pool: rng.choice([0, 1, rng.getrandbits(32)]), anything, one_of(0, 1)],
         presets=mdt_parts, globals=mdt_mission, new_fails=0.3,
         new_fails_size=(0x30, None),  # only the timer's memory, or all: then the thread's constructor throws
         callees={0x0060cc70: (1, "thiscall", "this"), 0x00610960: (1, "thiscall", "throw"),
                  0x0060c530: (4, "thiscall", "probe")}),  # CEvent::Create
    Spec("MenusDrawThread_Destroy", 0x00493140, "fastcall", [one_of(WORLD_BASE + MDT_OBJECT + 4), anything],
         presets=lambda rng, pool, args: (mdt_parts(rng, pool, args) + no_thread_parts(rng, pool, args, MDT_OBJECT)
                                          + gm_group_lists(rng, MDT_OBJECT + 0x54)),
         callees={0x0060b500: (1, "thiscall", "probe", lt_get_link), 0x005b7ff0: (1, "thiscall", "probe"),
                  0x0060b560: (0, "thiscall", "probe"), 0x0059f200: (0, "thiscall", "probe"),
                  0x0060b5a0: LIST_BASE_DESTROY,
                  0x00416fe0: (1, "thiscall", "probe", gm_remove_last_child), 0x0060bf20: net_probe()},
         virtuals={0: 1}, exempt_blocks=(0x0049322a,), eax_mask=0),
]


# -- lobbydialogs-r17: CLobbyManager::MoveSelection / GetSelectedStrings
# (lobby_manager_members.cpp), the manager at world 0 (lm_presets).
# MoveSelection: the entry vector's block at +0x3000 (random keys), its
# find (slot 3) recorded with the value and the index by contents (the
# value may be the function's local); the bare resize 0x437fe0 and base_find
# probed (null in a third of the calls), the assertion thrown. The
# emulator's stack starts zeroed, so the original's uninitialized key (an
# impossible move) is 0 as ours (known difference, see the function).
# GetSelectedStrings: the real string-vector code; base_find probed (null or
# the record +0x2800 + 0x1c), the record's string vector at +0x2800 (block
# of empty strings at +0x2a00 or none).
def lm_move_presets(rng, pool, args):
    keys = [(0x3000 + 4 * i, rng.choice([i, rng.getrandbits(32)]), 4) for i in range(4)]
    return lm_presets(rng, pool, args) + keys + [
        (0xde4 + 8, WORLD_BASE + 0x3000, 4), (0xde4 + 0xc, rng.randrange(3), 4),
        (0xde4 + 0x14, rng.choice([0, 1, 2, 3, 4, 0x80000000 + rng.randrange(1, 4)]), 4)]


def lm_strings_presets(rng, pool, args):
    filled = rng.randrange(4)
    return lm_move_presets(rng, pool, args) + [
        (0x2800, FAKE_VTABLE, 4), (0x2808, rng.choice([0, WORLD_BASE + 0x2a00]), 4), (0x280c, filled + rng.randrange(2), 4),
        (0x2810, filled, 4), (0x2814, rng.randrange(filled + 1), 4), (0x2818, rng.randrange(9), 4)] + [
        (0x2a00 + 4 * i, 0, 4) for i in range(16)]  # empty strings


def lm_strings_copy(machine, ecx, args, h):
    # The base copy: the local keeps its block with 0..3 (empty) strings,
    # or loses it.
    machine.guest_write(ecx + 8, (0 if h % 4 == 0 else WORLD_BASE + 0x2a00).to_bytes(4, "little"))
    machine.guest_write(ecx + 0x10, (h % 4).to_bytes(4, "little"))
    return h


def lm_strings_find(machine, ecx, args, h):
    # By the searched key: both finds of one call give the same answer.
    key = int.from_bytes(machine.guest_read(args[0], 4), "little")
    return 0 if (key * 2654435761 >> 7) % 3 == 0 else WORLD_BASE + 0x2800 + 0x1c


def lm_find_record(machine, ecx, args):
    return (args[0], args[1], machine.guest_read(args[2], 4))


def lm_stack_record(machine, ecx, args):
    return tuple(("stack", machine.guest_read(a, 0x1c)) if LM_STACK[0] <= a < LM_STACK[1] else a for a in args)


SPECS += [
    Spec("CLobbyManager_MoveSelection", 0x00457330, "thiscall", [one_of(1, 2, 4, 1, 2, 4, 0, 3)],
         presets=lm_move_presets, virtuals={0x04: 1, 0x0c: (3, {0: 4, 2: 4})}, virtual_effects={0x0c: lm_find_index},
         callees={0x00437fe0: (1, "thiscall", lambda h: h % 2), 0x00429a00: (1, "thiscall", lambda h: h % 2),
                  0x0060bab0: (1, "thiscall", lambda h: h % 3), 0x006119b0: (1, "thiscall", "throw")}, eax_mask=0),
    Spec("CLobbyManager_GetSelectedStrings", 0x00457790, "thiscall", [one_of(WORLD_BASE + 0x400)],
         presets=lm_strings_presets, virtuals={0x04: 1},
         # 0x457860 (the inline operator='s length reset after resize(0)):
         # the local was just constructed with length 0 (0x414510), so it
         # never holds; covered in-process (LobbySelectedStrings_*).
         # 0x45783b (the second find fails): both finds search the same key
         # in the same list, so it never fails after the first succeeded
         # (it would read a null vector's fields, original and ours alike).
         exempt_blocks=(0x00457860, 0x0045783b),
         callees={0x00429a00: (1, "thiscall", lambda h: h % 2),
                  0x0040a580: (1, "thiscall", lambda h: h % 2),
                  0x0040a380: (1, "thiscall", "probe", lm_strings_copy, lm_stack_record),
                  0x0044cf10: (1, "thiscall", "probe", None, lm_stack_record),
                  0x0060bab0: (1, "thiscall", "probe", lm_strings_find)}),
]


# CLobbyManager::MergeGroupLists 0x4570f0: the group vector +0x6c8 from
# lm_presets (real index check 0x44d600); CGroup::GetGroups probed: the
# vector at +0x2800 (FAKE_VTABLE, 1..3 elements at +0x2a00); the local's
# constructor and destructor run, its find (slot 3 of the real
# sorted-vector vtable, 0x44d730) probed writing the place, insertAt
# probed (a FAKE_VTABLE group more in the block), the bare resize and the
# copy part probed; the result's bare constructor real.
def lm_merge_presets(rng, pool, args):
    return lm_presets(rng, pool, args) + [
        (0x2800, FAKE_VTABLE, 4), (0x2808, WORLD_BASE + 0x2a00, 4), (0x280c, rng.randrange(2), 4),
        (0x2814, rng.randrange(4), 4),
        (0x2900, FAKE_VTABLE, 4), (0x2908, WORLD_BASE + 0x2a00, 4), (0x290c, rng.randrange(2), 4),
        (0x2914, rng.choice([0, 1, 0x80000001]), 4)]


def lm_merge_insert(machine, ecx, args, h):
    """insertAt: one more group (with the fake vtable) in the local's block."""
    data, capacity, filled, length = struct.unpack("<IIII", machine.guest_read(ecx + 8, 16))
    if data and filled < capacity:
        machine.guest_write(data + 0x11c * filled, struct.pack("<I", FAKE_VTABLE))
        machine.guest_write(ecx + 0x10, struct.pack("<II", filled + 1, length + 1))


def lm_merge_find(machine, ecx, args, h):
    machine.guest_write(args[2], (h % 5).to_bytes(4, "little"))
    return h & 1


SPECS += [
    Spec("CLobbyManager_MergeGroupLists", 0x004570f0, "thiscall", [one_of(WORLD_BASE + 0x400)],
         presets=lm_merge_presets, virtuals={0x00: 1, 0x04: 1},
         # 0x4571e4 (a negative element index): the index counts up from 0
         # below the sub-list's length, it never gets negative.
         exempt_blocks=(0x004571e4,),
         new_fails=0.15,
         callees={0x005db540: (0, "thiscall", lambda h: WORLD_BASE + (0x2800 if h % 3 else 0x2900)),
                  0x0044e400: (1, "thiscall", lambda h: h % 2),
                  0x0044d730: (3, "thiscall", "probe", lm_merge_find, lm_find_record),
                  0x004591f0: (2, "thiscall", "probe", lm_merge_insert),
                  0x0044e5b0: (1, "thiscall", "probe", None, lm_stack_record)}),
]


# Lobby_ToUpperCopy 0x444580: the source string at world 0 (no buffer, or
# characters at +0x101 with a random count byte, length up to 20), the result
# at +0x400; the real string code, _mbsupr probed (recorded by the text).
def lm_upper_presets(rng, pool, args):
    length = rng.randrange(21)
    if rng.randrange(5) == 0:
        return [(0, rng.getrandbits(8), 1), (4, 0, 4), (8, 0, 4), (0xc, 0, 4)]
    chars = [(0x101 + i, rng.choice([rng.randrange(1, 256), rng.randrange(0x61, 0x7b)]), 1) for i in range(length)]
    return [(0, rng.getrandbits(8), 1), (4, WORLD_BASE + 0x101, 4), (8, length, 4), (0xc, length + rng.randrange(8), 4),
            (0x100, rng.choice([0, 0, 1, 2, 0xfe, 0xff]), 1), (0x101 + length, 0, 1)] + chars


def lm_mbsupr(machine, ecx, args, h):
    # _mbsupr on the two-byte text (the CRT's code-page tables need its
    # start-up): ASCII upper case.
    c = machine.guest_read(args[0], 1)[0]
    if 0x61 <= c <= 0x7a:
        machine.guest_write(args[0], bytes([c - 0x20]))
    return args[0]


# Never reached: 0x4445fd / 0x444650 (a null buffer with a length: both
# would write the read-only static empty string), 0x444631 (_Grow in the
# write: the read's _Freeze just set the count to 0xff), 0x4446d9 (the _Eos
# after erase(0, npos): _Grow(0) returns false).
SPECS += [Spec("Lobby_ToUpperCopy", 0x00444580, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=lm_upper_presets,
               exempt_blocks=(0x004445fd, 0x00444631, 0x00444650, 0x004446d9),
               callees={0x0061febf: (1, "cdecl", "probe", lm_mbsupr, lambda machine, ecx, args: (
                   machine.guest_read(args[0], 2),))})]


# CLobbyDialog::FillGroupList 0x447c80: the list box at +0x100 (its
# members probed: GetSelection -1 or 0..4, GetItems the vector +0x2e40 of
# four strings at +0x2c00 (empty, or characters at +0x2c81 + 0x20 i with a
# random count byte), Clear, AddItem recorded with the name's fields,
# SetSelection); the group vector +0x2e00 (FAKE_VTABLE, block +0x3000);
# CGroup::GetName probed: the name empty or a text at +0x2d81 (count 0);
# the items' index check and the groups' bare resize probed; the items'
# find (slot 3) recorded with the text's fields.
def lm_fill_presets(rng, pool, args):
    out = [(0x2e00, FAKE_VTABLE, 4), (0x2e08, WORLD_BASE + 0x3000, 4), (0x2e0c, rng.randrange(2), 4),
           (0x2e14, rng.randrange(4), 4),
           (0x2e40, FAKE_VTABLE, 4), (0x2e48, WORLD_BASE + 0x2c00, 4), (0x2e54, rng.randrange(5), 4)]
    for i in range(4):
        s, chars = 0x2c00 + 16 * i, 0x2c80 + 0x20 * i
        if rng.randrange(4) == 0:
            out += [(s, rng.getrandbits(8), 1), (s + 4, 0, 4), (s + 8, 0, 4), (s + 12, 0, 4)]
            continue
        length = rng.randrange(12)
        out += [(s, rng.getrandbits(8), 1), (s + 4, WORLD_BASE + chars + 1, 4), (s + 8, length, 4),
                (s + 12, length + rng.randrange(4), 4), (chars, rng.choice([0, 1, 5, 0xfe, 0xff]), 1),
                (chars + 1 + length, 0, 1)]
        out += [(chars + 1 + k, rng.randrange(0x61, 0x7b), 1) for k in range(length)]
    return out


def lm_fill_name(machine, ecx, args, h):
    machine.guest_write(args[0], bytes(16))
    if h % 4:
        length = h % 7
        text = bytes([0]) + bytes(0x41 + (h >> (k + 3)) % 26 for k in range(length)) + b"\0"
        machine.guest_write(WORLD_BASE + 0x2d80, text)
        machine.guest_write(args[0] + 4, (WORLD_BASE + 0x2d81).to_bytes(4, "little") + length.to_bytes(4, "little")
                            + length.to_bytes(4, "little"))
    return args[0]


def lm_fill_add_record(machine, ecx, args):
    if LM_STACK[0] <= args[0] < LM_STACK[1]:
        return ("local", machine.guest_read(args[0] + 4, 12), args[1])
    return tuple(args)


# Never reached: the inline index check's fixes 0x447d1b..0x447d5f (the
# index is the loop counter, below the group vector's length, which nothing
# in the loop changes; the same code shape is covered in MergeGroupLists),
# and the _Eos after both erase(0, npos) (0x447ddb, 0x447e94: _Grow(0)
# returns false).
SPECS += [
    Spec("CLobbyDialog_FillGroupList", 0x00447c80, "thiscall", [one_of(WORLD_BASE + 0x100), one_of(WORLD_BASE + 0x2e00)],
         presets=lm_fill_presets, eax_mask=0,
         exempt_blocks=(0x00447d1b, 0x00447d1f, 0x00447d34, 0x00447d41, 0x00447d55, 0x00447d59, 0x00447d5d,
                        0x00447d5f, 0x00447ddb, 0x00447e94), virtuals={0x04: 1, 0x0c: (3, {0: ((4, 12),), 2: 4})},
         virtual_effects={0x0c: lm_find_index},
         callees={0x0041f3a0: (0, "thiscall", lambda h: 0xFFFFFFFF if h % 4 == 0 else h % 5),
                  0x0041f240: (0, "thiscall", lambda h: WORLD_BASE + 0x2e40),
                  0x0041f1e0: (0, "thiscall", "probe"),
                  0x0041f250: (2, "thiscall", "probe", None, lm_fill_add_record),
                  0x0041f3b0: (2, "thiscall", "probe"),
                  0x005db130: (1, "thiscall", "probe", lm_fill_name, lambda machine, ecx, args: ("stack",)),
                  0x00428c80: (1, "thiscall", lambda h: h % 4),
                  0x0044e400: (1, "thiscall", lambda h: h % 2)}),
]


# -- netdialogs-r17: CLoadGameDialog::OnTabButton (load_game_dialog_members.cpp):
# `this` at WORLD_BASE, the Campaigns button's vbptr (+0x84c) -> a vbtable
# at +0x900 whose entry [1] is 0x40 (its element at +0x88c); the sender
# that element or random. The cast, IsChecked and FillList probed;
# SetChecked recorded with its argument's low byte only (the original
# builds it with `sete dl`, the rest of EDX left over). Dead: the null
# check of the button member (0x47a805).
def ltab_presets(rng, pool, args):
    return [(0x84c, WORLD_BASE + 0x900, 4), (0x904, 0x40, 4), (0x11c, rng.randrange(256), 1)]


# WCValSkipListDictIter<int, String>::value (string_dict_iter_value.cpp):
# the iterator at WORLD_BASE, its link (+0xc) 0 or 0x10 bytes past a
# random String at STRING_OTHER; the result at STRING_RESULT. The string
# code runs for real. Dead: the inlined erase of the empty local's
# characters (0x499f16, 0x499f3f; the local is always empty).
def dict_value_presets(rng, pool, args):
    fields, _ = string_fields(rng, STRING_OTHER, STRING_OTHER_BUFFER)
    link = 0 if rng.random() < 0.3 else WORLD_BASE + STRING_OTHER + 0x10
    return fields + [(0xc, link, 4)]


SPECS += [
    Spec("CLoadGameDialog_OnTabButton", 0x0047a7d0, "fastcall",
         [one_of(WORLD_BASE), anything,
          lambda rng, pool: rng.choice([WORLD_BASE + 0x88c, WORLD_BASE + 0x88c, rng.getrandbits(32)])],
         presets=ltab_presets, exempt_blocks=(0x0047a805,),
         callees={0x0061f9f0: (5, "cdecl", "probe"), 0x0041a9a0: (0, "thiscall", "probe"),
                  0x0041aa20: (1, "thiscall", "probe", None, lambda m, ecx, a: (a[0] & 0xFF,)),
                  0x0047a7b0: (0, "thiscall", "probe")},
         eax_mask=0),  # a callback's unused result: IsChecked's upper bytes
    Spec("StringDictIter_Value", 0x00499e40, "fastcall", [one_of(WORLD_BASE), anything, one_of(STRING_RESULT_PTR)],
         presets=dict_value_presets, globals=null_string_count, exempt_blocks=(0x00499f16, 0x00499f3f)),
]


# -- r18-part1: the create-group / create-player confirm functors
# (create_group_confirm.cpp). this = world 0, its vbptr (+4) -> vbtable at
# +0x200 ([1] = 0x40). GetText probed: an empty string or one of three
# short texts over "ab" (fields at +0x600 + 16k, characters at +0x1001 +
# 0x40k with a random count byte), chosen by the call's hash, so the
# password and its repetition often match. TextAddress returns null or a
# text at +0x3000; ShowMessageBox recorded by the string's length and
# characters (the string is a local); PostCommand probed. Dead: the
# null checks of the constant "" (0x7a7868: 0x43e574..0x43e5b4, 0x43c6bb,
# 0x43c81d), the _Eos after erase(0, npos)'s _Grow(0) (0x43e608); past the
# end of 0x43e510: padding and the next function 0x43e770 (0x43e765..).
def confirm_presets(rng, pool, args):
    out = [(4, WORLD_BASE + 0x200, 4), (0x204, 0x40, 4)]
    for k in range(3):
        at, chars = 0x600 + 16 * k, 0x1001 + 0x40 * k
        length = rng.randrange(4)
        out += [(at + 4, WORLD_BASE + chars, 4), (at + 8, length, 4), (at + 12, length + rng.randrange(4), 4),
                (chars - 1, rng.choice((0, 1, 2, 0x7f, 0xfe, 0xff)), 1), (chars + length, 0, 1)]
        out += [(chars + i, 0x61 + rng.randrange(2), 1) for i in range(length)]
    length = rng.choice([0, 1 + rng.randrange(30)])
    return out + [(0x3000 + length, 0, 1)] + [(0x3000 + k, 0x41 + rng.randrange(26), 1) for k in range(length)]


def confirm_get_text(machine, ecx, args, h):
    k = h % 4
    fields = bytes(12) if k == 3 else machine.guest_read(WORLD_BASE + 0x600 + 16 * k + 4, 12)
    machine.guest_write(args[0] + 4, fields)
    return args[0]


def confirm_show_record(machine, ecx, args):
    ptr = int.from_bytes(machine.guest_read(args[0] + 4, 4), "little")
    length = int.from_bytes(machine.guest_read(args[0] + 8, 4), "little")
    text = machine.guest_read(ptr, min(length, 40)) if ptr else b""
    return (length, ptr != 0, text, args[1])


CONFIRM_CALLEES = {
    0x00418a10: (1, "thiscall", "probe", confirm_get_text, lambda machine, ecx, args: (ecx, "local")),
    0x005faaa0: (2, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x3000),
    0x00496d50: (2, "thiscall", "probe", None, confirm_show_record),
    0x00416140: (2, "thiscall", "probe"),
}

SPECS += [
    Spec("CCreateGroupDialog_OnConfirm", 0x0043e510, "thiscall", [anything], presets=confirm_presets,
         callees=CONFIRM_CALLEES,
         exempt_blocks=(0x43e574, 0x43e589, 0x43e58b, 0x43e59b, 0x43e5a0, 0x43e5a4, 0x43e5a8, 0x43e5ad, 0x43e5b4,
                        0x43e608, 0x43e765, 0x43e77f, 0x43e78f, 0x43e7b6, 0x43e7ba, 0x43e7ca), eax_mask=0),
    Spec("CCreatePlayerDialog_OnConfirm", 0x0043c670, "thiscall", [anything], presets=confirm_presets,
         callees=CONFIRM_CALLEES, exempt_blocks=(0x43c6bb, 0x43c81d), eax_mask=0),
]


# -- r18-part1: Lobby_AskSerial (lobby_serial_prompt.cpp). this = world 0,
# its vbptr (+4) -> vbtable at +0x200 ([1] = 0x40); the result at +0x400.
# The GameConfig members are probed: SerialNumber hands out an empty
# string or the stored text (fields +0x500, characters at +0x1201);
# IsValidSerial true in one call of three; SetSerial recorded by contents.
# ShowMessageBox3 recorded by the prompt's and the serial's contents; it
# may type the text at +0x510 (characters at +0x1281) into the serial and
# returns 1 in four calls of five. TextAddress, ShowMessageBox, PostCommand
# as for the confirm functors. ignore_bytes: the result's allocator byte
# is the low byte of the serial local's stack address (0x408cc0).
def serial_presets(rng, pool, args):
    out = [(4, WORLD_BASE + 0x200, 4), (0x204, 0x40, 4)]
    for at, chars in ((0x500, 0x1201), (0x510, 0x1281)):
        length = rng.choice([0, 1 + rng.randrange(24)])
        out += [(at + 4, WORLD_BASE + chars, 4), (at + 8, length, 4), (at + 12, length + rng.randrange(4), 4),
                (chars - 1, rng.choice((0, 1, 2, 0x7f, 0xfe, 0xff)), 1), (chars + length, 0, 1)]
        out += [(chars + i, 0x30 + rng.randrange(10), 1) for i in range(length)]
    length = rng.choice([0, 1 + rng.randrange(30)])
    return out + [(0x3000 + length, 0, 1)] + [(0x3000 + k, 0x41 + rng.randrange(26), 1) for k in range(length)]


def serial_string(machine, address):
    ptr = int.from_bytes(machine.guest_read(address + 4, 4), "little")
    length = int.from_bytes(machine.guest_read(address + 8, 4), "little")
    return (length, ptr != 0, machine.guest_read(ptr, min(length, 40)) if ptr else b"")


def serial_number(machine, ecx, args, h):
    fields = bytes(12) if h % 3 else machine.guest_read(WORLD_BASE + 0x500 + 4, 12)
    machine.guest_write(args[0] + 4, fields)
    return args[0]


def serial_input(machine, ecx, args, h):
    if h % 2 == 0:
        machine.guest_write(args[1] + 4, machine.guest_read(WORLD_BASE + 0x510 + 4, 12))
    return (h >> 3) % 4 if (h >> 1) % 5 == 0 else 1


SPECS += [
    Spec("Lobby_AskSerial", 0x00439540, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=serial_presets,
         ignore_bytes=(0x400,), exempt_blocks=(0x4395ef, 0x43995b),  # null checks of the constant ""
         callees={0x00411a90: (1, "thiscall", "probe", serial_number, lambda machine, ecx, args: (ecx, "local")),
                  0x00411d10: (1, "thiscall", lambda h: 1 if h % 3 == 0 else 0x100, None,
                               lambda machine, ecx, args: (ecx, serial_string(machine, args[0]))),
                  0x00411bc0: (1, "thiscall", "probe", None,
                               lambda machine, ecx, args: (ecx, serial_string(machine, args[0]))),
                  0x00496f20: (3, "thiscall", "probe", serial_input,
                               lambda machine, ecx, args: (serial_string(machine, args[0]),
                                                           serial_string(machine, args[1]), args[2])),
                  0x005faaa0: (2, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x3000),
                  0x00496d50: (2, "thiscall", "probe", None, confirm_show_record),
                  0x00416140: (2, "thiscall", "probe")}),
]


# -- r18-part1: Lobby_ForgetLogin (lobby_serial_prompt.cpp): this = world 0
# with the vbptr of serial_presets; SetLobbyLogin probed, its strings
# recorded by contents. EAX compared only when the flag's low byte is set
# (otherwise the original leaves the SEH chain pointer's upper bytes).
# Dead: the inlined release's branches for a buffer (the strings are
# copies of "" and stay without one: 0x439bb7..0x439bc9). Past the end
# (0x439c1c..): padding and the unlisted functions 0x439c20 / 0x439f30.
FORGET_LOGIN_OUTSIDE = (0x439c1c, 0x439c4c, 0x439c83, 0x439d13, 0x439d4e, 0x439d50, 0x439d54, 0x439d7e, 0x439d88,
                        0x439da0, 0x439daa, 0x439dae, 0x439dbe, 0x439dc6, 0x439dd4, 0x439de8, 0x439e42, 0x439e49,
                        0x439e4d, 0x439e75, 0x439e7d, 0x439e7f, 0x439e83, 0x439ea9, 0x439eb3, 0x439ee9, 0x439eed,
                        0x439ef1, 0x439efb, 0x439f03, 0x439f26)
SPECS += [
    Spec("Lobby_ForgetLogin", 0x004399d0, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, rng.getrandbits(32), rng.getrandbits(32) & ~0xFF])],
         presets=serial_presets, exempt_blocks=(0x439bb7, 0x439bbf, 0x439bc3, 0x439bc9) + FORGET_LOGIN_OUTSIDE,
         callees={0x00412380: (4, "thiscall", "probe", None,
                               lambda machine, ecx, args: (ecx, args[0], serial_string(machine, args[1]),
                                                           serial_string(machine, args[2]), args[3])),
                  0x00416140: (2, "thiscall", "probe")}, eax_mask=0),
]


# -- r18-part1: GameSettings::ApplySlotInfo (game_settings_slot_info.cpp).
# The settings at world 0: the player vector (+0x58) and the team vector
# (+0x3c) with FAKE_VTABLE (slot 1 notify, slot 3 find: the local team and
# &index recorded by contents, none of the team's bytes: its constructor
# is probed), blocks at +0x2000 / +0x2600, lengths 0..6 / 0..4. The slot
# info is the first six dwords (party 0..6 in the byte at +6). Probed:
# IndexCheck (index h % 6), the party getter (-1 or 0..3), the CTeam
# constructor / destructor, insertAt (recorded with "local"; grows the team
# vector's length by one so that the loop ends), the resizes (0 or 1),
# AddPlayerId, Set, AttachNetPlayer, LogSlot. Dead: the team lookup's
# out-of-range and growth paths (the loop leaves party < length:
# 0x437157..0x43719f), the negative-index branches (the slot is a byte:
# 0x437208, 0x4372c2, 0x43735a), the length clamp after resize (the length
# is 0 there: 0x437343).
def slot_info_presets(rng, pool, args):
    return [(0x58, FAKE_VTABLE, 4), (0x60, WORLD_BASE + 0x2000, 4), (0x64, rng.choice([0, 1 + rng.randrange(6)]), 4),
            (0x68, rng.randrange(7), 4), (0x6c, rng.choice([0, 1 + rng.randrange(6)]), 4),
            (0x3c, FAKE_VTABLE, 4), (0x44, WORLD_BASE + 0x2600, 4), (0x48, rng.choice([0, 1 + rng.randrange(6)]), 4),
            (0x4c, rng.randrange(7), 4), (0x50, rng.choice([0, rng.randrange(5)]), 4)]


def slot_info_insert(machine, ecx, args, h):
    length = int.from_bytes(machine.guest_read(WORLD_BASE + 0x50, 4), "little")
    machine.guest_write(WORLD_BASE + 0x50, (length + 1).to_bytes(4, "little"))
    return None


def slot_info_word1(rng, pool):
    slot = rng.choice([rng.randrange(8), rng.randrange(256)])
    return (rng.getrandbits(32) & 0xFF0000FF) | (slot << 8) | (rng.randrange(7) << 16)


SPECS += [
    Spec("GameSettings_ApplySlotInfo", 0x00437080, "thiscall",
         [anything, slot_info_word1, anything, anything, anything, anything, anything,
          lambda rng, pool: rng.choice([0, 1, rng.getrandbits(32), rng.getrandbits(32) & ~0xFF])],
         presets=slot_info_presets, virtuals={0x4: 1, 0xc: (3, {0: 0, 2: 4})},
         exempt_blocks=(0x437157, 0x43715b, 0x437170, 0x43717d, 0x437181, 0x437195, 0x437199, 0x43719d, 0x43719f,
                        0x437208, 0x4372c2, 0x437343, 0x43735a),
         callees={0x00437950: (1, "thiscall", lambda h: h % 6),
                  0x0049f590: (0, "thiscall", lambda h: 0xFFFFFFFF if h % 2 else (h >> 1) % 4),
                  0x004a02d0: (1, "thiscall", "probe"),
                  0x00438090: (2, "thiscall", "probe", slot_info_insert, lambda machine, ecx, args: (args[0], "local")),
                  0x004a04d0: (0, "thiscall", "probe"),
                  0x004382a0: (1, "thiscall", lambda h: h % 3 != 0),
                  0x00438070: (1, "thiscall", lambda h: h % 3 != 0),
                  0x00437820: (1, "thiscall", lambda h: h % 3 != 0),
                  0x004a06d0: (1, "thiscall", "probe"),
                  0x0049f120: (9, "thiscall", "probe"),
                  0x0049f190: (4, "thiscall", "probe"),
                  0x004a01c0: (0, "thiscall", "probe")}),
]


# -- r18-part1: CDownloadDialog::OnPoll (download_dialog_poll.cpp). this =
# world 0, vbptr (+4) -> vbtable at +0x200 ([1] = 0x40); the shared data
# at +0x1000 (its +0x2d8 random). The case's FTP state at +0x3800: the
# ended flag (Menu_FtpByte8C) and the error code (GetMemberDword90, one of
# the listed codes, 0 or another); FtpResponseText hands out the string at
# +0x600 (characters at +0x1301, possibly empty). TextAddress returns null
# or a text at +0x3000; SetText (a string by value) recorded by length and
# characters; sprintf, the string code and operator+ run for real.
DOWNLOAD_CODES = (0, 0x80072EFD, 0x80072EFF, 0x80072EE2, 0x80072EEF, 0x80072EEE, 0x80072EED, 0x80072EE3, 0x80072F4F,
                  0x8007007E, 0x80070005)


def download_presets(rng, pool, args):
    length = rng.choice([0, 1 + rng.randrange(20)])
    out = [(4, WORLD_BASE + 0x200, 4), (0x204, 0x40, 4), (0xc4, WORLD_BASE + 0x1000, 4),
           (0x3800, rng.choice([0, 0x100, 1, rng.getrandbits(32)]), 4), (0x3804, rng.choice(DOWNLOAD_CODES), 4),
           (0x604, WORLD_BASE + 0x1301 if length else 0, 4), (0x608, length, 4), (0x60c, length, 4),
           (0x1300, rng.choice((0, 1, 2, 0xff)), 1), (0x1301 + length, 0, 1)]
    out += [(0x1301 + i, 0x61 + rng.randrange(26), 1) for i in range(length)]
    text = rng.randrange(12)
    return out + [(0x3000 + text, 0, 1)] + [(0x3000 + k, 0x41 + rng.randrange(26), 1) for k in range(text)]


def download_word(offset):
    return lambda machine, ecx, args, h: int.from_bytes(machine.guest_read(WORLD_BASE + offset, 4), "little")


def download_response(machine, ecx, args, h):
    machine.guest_write(args[0] + 4, machine.guest_read(WORLD_BASE + 0x604, 12))
    return args[0]


def download_set_text(machine, ecx, args):
    text = machine.guest_read(args[1], min(args[2], 64)) if args[1] else b""
    return (args[2], args[3], args[1] != 0, text)


SPECS += [
    # EAX is what _Tidy leaves; the only caller (CControl::OnTimer 0x4183c0) sets AL itself.
    Spec("CDownloadDialog_OnPoll", 0x0043d1e0, "thiscall", [anything], presets=download_presets, eax_mask=0,
         callees={0x004672d0: (0, "thiscall", "probe"), 0x0060da00: (1, "thiscall", "this"),
                  0x0060da20: (0, "thiscall", "probe"),
                  0x005faaa0: (2, "thiscall", lambda h: 0 if h % 6 == 0 else WORLD_BASE + 0x3000),
                  0x004653a0: (0, "thiscall", lambda h: h % 100000),
                  0x004653c0: (0, "thiscall", "probe", download_word(0x3800)),
                  0x00412360: (0, "thiscall", "probe", download_word(0x3804)),
                  0x004653f0: (1, "thiscall", "probe", download_response, lambda machine, ecx, args: ("local",)),
                  0x0041c810: (4, "thiscall", "probe", None, download_set_text),
                  0x00496d50: (2, "thiscall", "probe", None, confirm_show_record),
                  0x00416140: (2, "thiscall", "probe")}),
]

# -- r18-part2: CLobbyManager::Start (lobby_manager_start.cpp). The manager
# at world 0 (its name string +0x10: buffer 0 or at +0x401 with a random
# count byte); the player name argument at +0x200 (buffer 0 or at +0x301)
# or the manager's own name (self-assignment). The group constructor and
# destructor and ChangeState are probed (ChangeState's local text recorded
# without its allocator byte, an uninitialized frame byte of the original).
# Exempt: the inlined erase(0, npos) of the local text after ChangeState
# (0x45108b..0x4510bd: the text is always empty, the probe never writes it);
# the name copy's n clipped to npos (0x450e9d) and a null buffer with a
# nonzero length (0x450ecb, 0x450ee6, 0x450f19), as in lobbydialogs-r16.
def p2_lm_start_presets(rng, pool, args):
    def string(at, chars):
        length = rng.randrange(21)
        if rng.randrange(5) == 0:
            return [(at + 4, 0, 4), (at + 8, 0, 4), (at + 12, 0, 4)]
        return [(at + 4, WORLD_BASE + chars + 1, 4), (at + 8, length, 4), (at + 12, length + rng.randrange(8), 4),
                (chars, rng.choice([0, 1, 0x7f, 0xfd, 0xfe, 0xff]), 1), (chars + 1 + length, 0, 1)]
    return string(0x10, 0x400) + string(0x200, 0x300)


SPECS += [
    Spec("CLobbyManager_Start", 0x00450e60, "thiscall",
         [one_of(WORLD_BASE + 0x200, WORLD_BASE + 0x200, WORLD_BASE + 0x10), anything,
          one_of(0, 0, 1, 0x100, 0xffffffff)],
         presets=p2_lm_start_presets, eax_mask=0,
         callees={0x005da750: (0, "thiscall", "probe"), 0x005dac50: (0, "thiscall", "probe"),
                  0x004520e0: (3, "thiscall", "probe", None, lm_switch_record)},
         exempt_blocks=(0x45108b, 0x4510b5, 0x450e9d, 0x450ecb, 0x450ee6, 0x450f19)),
]


# -- r18-part2: CLobbyManager::UpdateGameGroup (lobby_manager_game_update.cpp).
# The manager at world 0 (client +4 random); the description's constructor,
# GetData, Size, GetMember4, ~CLMGeneric and UpdateGroup probed; the real
# CGroupInfo constructor runs (with the net part's address globals and
# field callees). UpdateGroup's stack arguments (the three
# local texts, the CGroupInfo) are recorded as their contents without the
# texts' allocator bytes (uninitialized frame bytes of the original) and
# without the CGroupInfo's bytes its constructor leaves (+8..+0x18, +0x38..).
def p2_lm_update_game_record(machine, ecx, args):
    out = []
    for k, value in enumerate(args):
        if LM_STACK[0] <= value < LM_STACK[1]:
            if k == 7:  # the CGroupInfo: the fields its constructor sets
                info = machine.guest_read(value, 0x38)
                out.append(("info", info[0:8], info[0x18:0x38]))
            else:
                out.append(("local", machine.guest_read(value + 4, 12)))
        else:
            out.append(value)
    return tuple(out)


SPECS += [
    Spec("CLobbyManager_UpdateGameGroup", 0x00454db0, "thiscall", [anything, anything, anything, anything, anything],
         eax_mask=0, globals=lobby_address_globals,
         callees={**LOBBY_FIELD_CALLEES,
                  0x004504e0: (4, "thiscall", "probe"), 0x00602580: (0, "thiscall", "probe"),
                  0x00601270: (0, "thiscall", "probe"), 0x00618250: (0, "thiscall", "probe"),
                  0x00602190: (0, "thiscall", "probe"),
                  0x005dd5d0: (10, "thiscall", "probe", None, p2_lm_update_game_record)}),
]


# -- r18-part2: CLobbyDialog_ShowLobbyMessage (lobby_dialog_message_box.cpp).
# The dialog at world 0: vbptr +4 -> vbtable at +0x900 (displacement 0x40,
# FAKE_VTABLE at the element), the shared data +0xc8 -> +0x2000 (online
# byte +0x14 random); TextAddress gives 0 or a text at +0x2800 (up to 40
# letters). The lock, GetState (3 in half the calls), GetStateGroup (its
# local result recorded as "local"), the group check, ~CGroup, PostCommand
# probed; ShowMessageBox records the text (pointer, length, capacity and
# characters, not the allocator byte) and makes its buffer shared now and
# then (count 0, 1, 5 or 0xff: the split path). Exempt (unreachable): the
# first temporary's delete (0x4434cc: the text still shares its buffer),
# the _Eos after erase(0, npos) (0x44357c: _Grow(0) returns false) and the
# final count decrement (0x44359f: the split leaves the text unshared).
def p2_mb_presets(rng, pool, args):
    length = rng.choice([0, rng.randrange(41)])
    text = bytes(rng.randrange(97, 123) for _ in range(length)) + b"\0"
    return [(4, WORLD_BASE + 0x900, 4), (0x904, 0x40 - 4, 4), (0x44, FAKE_VTABLE, 4),
            (0xc8, WORLD_BASE + 0x2000, 4), (0x2014, rng.choice([0, 1, 0x80]), 1)] + [
        (0x2800 + k, text[k], 1) for k in range(len(text))]


def p2_mb_message_record(machine, ecx, args):
    ptr, length, res = struct.unpack("<III", bytes(machine.guest_read(args[0] + 4, 12)))
    chars = bytes(machine.guest_read(ptr, length)) if ptr else b""
    return ("text", ptr, length, res, chars, args[1])


def p2_mb_message_effect(machine, ecx, args, h):
    ptr = struct.unpack("<I", bytes(machine.guest_read(args[0] + 4, 4)))[0]
    if ptr:
        machine.guest_write(ptr - 1, bytes([(0, 1, 5, 0xff)[h % 4]]))


def p2_mb_group_record(machine, ecx, args):
    return ("local" if LM_STACK[0] <= args[0] < LM_STACK[1] else args[0], args[1])


SPECS += [
    Spec("CLobbyDialog_ShowLobbyMessage", 0x00443340, "thiscall", [anything], presets=p2_mb_presets,
         callees={0x004672d0: (0, "thiscall", "probe"), 0x0060da00: (1, "thiscall", "probe"),
                  0x0060da20: (0, "thiscall", "probe"),
                  0x00601270: (0, "thiscall", lambda h: 3 if h % 2 else h & 0xFFFFFFFF),
                  0x00452390: (2, "thiscall", "probe", None, p2_mb_group_record),
                  0x004373c0: (0, "thiscall", lambda h: h & 0x1FF),
                  0x005dac50: (0, "thiscall", "probe"), 0x00416140: (2, "thiscall", "probe"),
                  0x005faaa0: (2, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x2800),
                  0x00496d50: (2, "thiscall", "probe", p2_mb_message_effect, p2_mb_message_record)},
         exempt_blocks=(0x4434cc, 0x44357c, 0x44359f), eax_mask=0),
]


# -- r18-part2: CLobbyDialog_JoinGroupAt (lobby_dialog_join_group.cpp). The
# dialog at world 0: shared data +0xc8 -> +0x2000, the group vector's block
# (+0x5da8 + 8) at +0x3000; TextAddress gives 0 or a text at +0x2800 (as
# p2_mb_presets). Callees probed: the index check (0..3), GetFlag80,
# GetDword2C (bit 0x1000 half the time), the lock, ChangeState (its local
# password recorded without the allocator padding), ShowMessageBox (as for
# ShowLobbyMessage) and ShowMessageBox3 (both strings recorded field by
# field; 1 half the time). Exempt (unreachable): the final count decrement
# of the message text (0x442f5c: the out-of-line erase splits a shared
# buffer first, so the count is 0 or 0xff on release).
def p2_jg_presets(rng, pool, args):
    length = rng.choice([0, rng.randrange(41)])
    text = bytes(rng.randrange(97, 123) for _ in range(length)) + b"\0"
    return [(0xc8, WORLD_BASE + 0x2000, 4), (0x5da8 + 8, WORLD_BASE + 0x3000, 4)] + [
        (0x2800 + k, text[k], 1) for k in range(len(text))]


def p2_jg_string(machine, address):
    allocator = bytes(machine.guest_read(address, 1))
    ptr, length, res = struct.unpack("<III", bytes(machine.guest_read(address + 4, 12)))
    return (allocator, ptr, length, res, bytes(machine.guest_read(ptr, length)) if ptr else b"")


def p2_jg_box3_record(machine, ecx, args):
    return (p2_jg_string(machine, args[0]), p2_jg_string(machine, args[1]), args[2])


SPECS += [
    Spec("CLobbyDialog_JoinGroupAt", 0x00442c90, "thiscall",
         [anything, one_of(0xFFFFFFFF, 0, 1, 2, 0x1234567, 0xFFFFFF00)], presets=p2_jg_presets, eax_mask=0,
         callees={0x0044d600: (1, "thiscall", lambda h: h % 4), 0x005db520: (0, "thiscall", "probe"),
                  0x0049d8f0: (0, "thiscall", lambda h: (h & 0xFFFFEFFF) | (0x1000 if h % 2 else 0)),
                  0x005faaa0: (2, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x2800),
                  0x00496d50: (2, "thiscall", "probe", p2_mb_message_effect, p2_mb_message_record),
                  0x00496f20: (3, "thiscall", lambda h: 1 if h % 2 else h % 3, None, p2_jg_box3_record),
                  0x004672d0: (0, "thiscall", "probe"), 0x0060da00: (1, "thiscall", "probe"),
                  0x0060da20: (0, "thiscall", "probe"),
                  0x004520e0: (3, "thiscall", "probe", None, lm_switch_record)},
         exempt_blocks=(0x442f5c,)),
]


# -- r18-part2: CLobbyDialog_CreateGroup (lobby_dialog_create_group.cpp).
# The dialog at world 0: shared data +0xc8 -> +0x2000; TextAddress gives 0
# or a text at +0x2800; the group's validity random; operator new
# sometimes fails, the CCreateGroupDialog constructor probe returns the
# block (or null) with a vbptr to the vbtable at +0x300 (ls_construct;
# FAKE_VTABLE at block + 0x44, slot 0 the deleting destructor);
# RunModalDialog returns 0..3. GetStateGroup's local result recorded as
# "local"; the string arguments (ShowMessageBox, GetTexts, the manager's
# 0x4542c0) recorded by pointer, length, capacity and characters, not the
# allocator bytes (uninitialized frame bytes of the original). Exempt
# (unreachable): the password's count decrement after its erase (0x4432de:
# the out-of-line erase splits a shared buffer first).
def p2_lcg_presets(rng, pool, args):
    length = rng.choice([0, rng.randrange(41)])
    text = bytes(rng.randrange(97, 123) for _ in range(length)) + b"\0"
    return [(0xc8, WORLD_BASE + 0x2000, 4), (0x304, 0x40, 4)] + [
        (0x2800 + k, text[k], 1) for k in range(len(text))]


def p2_lcg_three_record(machine, ecx, args):
    return tuple(p2_jg_string(machine, a)[1:] for a in args)


def p2_lcg_get_texts(machine, ecx, args, h):
    # The password (second string) gets a buffer at +0x2a01 (count byte
    # 0, 1 or 0xff): the release paths after the erase.
    if h % 3:
        length = 1 + h % 9
        machine.guest_write(WORLD_BASE + 0x2a00, bytes([(0, 1, 0xff)[h % 3]]) + b"x" * length + b"\0")
        machine.guest_write(args[1] + 4, struct.pack("<III", WORLD_BASE + 0x2a01, length, length))


SPECS += [
    Spec("CLobbyDialog_CreateGroup", 0x00442fb0, "thiscall", [anything], presets=p2_lcg_presets, eax_mask=0,
         new_fails=0.15, virtuals={0: 1},
         callees={0x005da750: (0, "thiscall", "probe"), 0x005dac50: (0, "thiscall", "probe"),
                  0x005db590: (1, "thiscall", "probe"), 0x005da3a0: (0, "thiscall", lambda h: h % 2),
                  0x004672d0: (0, "thiscall", "probe"), 0x0060da00: (1, "thiscall", "probe"),
                  0x0060da20: (0, "thiscall", "probe"),
                  0x00452390: (2, "thiscall", "probe", None, p2_mb_group_record),
                  0x005faaa0: (2, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x2800),
                  0x00496d50: (2, "thiscall", "probe", None, p2_mb_message_record),
                  0x00496cd0: (1, "thiscall", lambda h: h % 4),
                  0x0043d9a0: (3, "thiscall", "probe", ls_construct),
                  0x0043e2c0: (3, "thiscall", "probe", p2_lcg_get_texts, p2_lcg_three_record),
                  0x004542c0: (3, "thiscall", "probe", None, p2_lcg_three_record),
                  0x00610960: (1, "thiscall", "throw")},
         exempt_blocks=(0x4432de,)),
]


# -- r18-part2: CLobbyDialog_OnZoneButton (lobby_dialog_zone_button.cpp).
# The dialog at world 0: shared data +0xc8 -> +0x2000, option mask
# +0x5e9c random; the four buttons' vbptrs (+0xfb4, +0x1048, +0x10dc,
# +0x1170) lead to vbtables at +0x6000 + 8k ([1] = 0x10 + 8k); the argument
# is one of their elements or anything. The CLock constructor probe stores
# a value in the lock's first dword (4 or random: the state for an unknown
# button); ChangeState's local text recorded without its allocator byte
# and given a buffer at +0x3001 now and then (count 0, 1 or 0xff: the
# inlined split, erase and release). Exempt (unreachable): the _Eos after
# erase(0, npos) (0x442723: _Grow(0) returns false) and the final count
# decrement (0x442753: the split leaves the text unshared); the third
# button's null check (0x44253e: this + 0x10d8 is never 0); the release of
# the temporary built from "" (0x442636..0x44264a: always empty); the
# padding after the ret (0x4427ba).
P2_ZONE_BUTTONS = (0xfb0, 0x1044, 0x10d8, 0x116c)


def p2_zone_presets(rng, pool, args):
    out = [(0xc8, WORLD_BASE + 0x2000, 4)]
    for k, offset in enumerate(P2_ZONE_BUTTONS):
        out += [(offset + 4, WORLD_BASE + 0x6000 + 8 * k, 4), (0x6004 + 8 * k, 0x10 + 8 * k, 4)]
    return out


def p2_zone_lock(machine, ecx, args, h):
    machine.guest_write(ecx, struct.pack("<I", 4 if h % 3 == 0 else h & 0xFFFFFFFF))


def p2_zone_change_state(machine, ecx, args, h):
    if h % 3:
        length = 1 + h % 9
        machine.guest_write(WORLD_BASE + 0x3000, bytes([(0, 1, 0xff)[(h >> 4) % 3]]) + b"y" * length + bytes(1))
        machine.guest_write(args[2] + 4, struct.pack("<III", WORLD_BASE + 0x3001, length, length))


SPECS += [
    Spec("CLobbyDialog_OnZoneButton", 0x004424a0, "thiscall",
         [one_of(*[WORLD_BASE + offset + 4 + 0x10 + 8 * k for k, offset in enumerate(P2_ZONE_BUTTONS)],
                 WORLD_BASE + 0x1234)],
         presets=p2_zone_presets,
         callees={0x004672d0: (0, "thiscall", "probe"), 0x0060da00: (1, "thiscall", "probe", p2_zone_lock),
                  0x0060da20: (0, "thiscall", "probe"), 0x005da750: (0, "thiscall", "probe"),
                  0x005dac50: (0, "thiscall", "probe"), 0x00457030: (1, "thiscall", "probe"),
                  0x004520e0: (3, "thiscall", "probe", p2_zone_change_state, lm_switch_record)},
         exempt_blocks=(0x442723, 0x442753, 0x44253e, 0x442636, 0x442640, 0x442644, 0x44264a, 0x4427ba), eax_mask=0),
]


# -- r18-part2: CLobbyDialog_OpenPrivateChat (lobby_dialog_private_chat.cpp).
# The dialog at world 0; the three slots (+0x5e70..) free (-1) or taken;
# `waiting` with a low byte 0 or 1 (the callers'; another index would read
# past the local array). CTextView::SetText probed, its string recorded by
# allocator byte, length, capacity and characters (not the padding after
# the allocator byte, nor the frame-own buffer address); the assertion ends
# the run. The real eh_vector iterators and string code run. Exempt
# (unreachable): the copy into the "" temporary and its release
# (0x44ac1f, 0x44ac6b..0x44ac7f: "" never gets a buffer) and the branches
# for a null text constant (0x44ac8a, 0x44acab, 0x44ad61, 0x44ad82).
def p2_chat_presets(rng, pool, args):
    return [(0x5e70 + 4 * k, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, rng.getrandbits(32)]), 4) for k in range(3)]


def p2_chat_set_text(machine, ecx, args):
    allocator = bytes(machine.guest_read(args[0], 1))
    ptr, length, res = struct.unpack("<III", bytes(machine.guest_read(args[0] + 4, 12)))
    return (allocator, length, res, bytes(machine.guest_read(ptr, length)) if ptr else b"")


SPECS += [
    Spec("CLobbyDialog_OpenPrivateChat", 0x0044aba0, "thiscall", [anything, one_of(0, 1, 0x100, 0xFFFFFF01)],
         presets=p2_chat_presets,
         callees={0x00420890: (1, "thiscall", "probe", None, p2_chat_set_text),
                  0x006119b0: (1, "thiscall", "throw")},
         exempt_blocks=(0x44ac1f, 0x44ac6b, 0x44ac75, 0x44ac79, 0x44ac7f, 0x44ac8a, 0x44acab, 0x44ad61, 0x44ad82), eax_mask=0),
]


# -- r18-part2: CLobbyDialog_SetZone (lobby_dialog_set_zone.cpp). The dialog
# at world 0: the element container +0x44 has FAKE_VTABLE (slot 3: find,
# its element and result by contents), its count +0x58 zero or not; the
# parts' vbptrs (+0x2b0, +0x170, +0xd0, +0x210, +0x350, +0x3f0, +0x2a60)
# lead to vbtables at +0x3000 + 8k (displacement 0x10); the chat edit's
# element (+0x2a70) has FAKE_VTABLE + 0x100 (its slot 3, one argument).
# ShowChild, Clear, SetText (the string by allocator byte and fields) and
# SetButtonPressed are probed; SetText gives the text a buffer at +0x3101
# now and then (count 0, 1 or 0xff: the split and the inlined erase).
# Exempt (unreachable): the parts' null checks (0x447f29, 0x447fd6,
# 0x447fff, 0x44802e, 0x44825b: this + offset is never 0), the release of
# the temporary built from "" (0x44813e..0x448152) and the _Eos after
# erase(0, npos) (0x4481ce: _Grow(0) returns false).
P2_ZONE_PARTS = (0x2ac, 0x16c, 0xcc, 0x20c, 0x34c, 0x3ec, 0x2a5c)


def p2_set_zone_presets(rng, pool, args):
    out = [(0x44, FAKE_VTABLE, 4), (0x58, rng.choice([0, 1, rng.getrandbits(32)]), 4),
           (0x2a70, FAKE_VTABLE + 0x100, 4)]
    for k, offset in enumerate(P2_ZONE_PARTS):
        out += [(offset + 4, WORLD_BASE + 0x3000 + 8 * k, 4), (0x3004 + 8 * k, 0x10, 4)]
    return out


def p2_set_zone_text(machine, ecx, args, h):
    if h % 3:
        length = 1 + h % 9
        machine.guest_write(WORLD_BASE + 0x3100, bytes([(0, 1, 0xff)[(h >> 4) % 3]]) + b"z" * length + bytes(1))
        machine.guest_write(args[0] + 4, struct.pack("<III", WORLD_BASE + 0x3101, length, length))


SPECS += [
    Spec("CLobbyDialog_SetZone", 0x00447f00, "thiscall", [one_of(0, 1, 2, 3, 4, 5, 6, 7, 0x103, 0xFFFFFFFF)],
         presets=p2_set_zone_presets, eax_mask=0,
         virtuals={0x0c: (3, {0: 4, 2: 4}), 0x10c: (1, {})},
         callees={0x00417090: (2, "thiscall", "probe"), 0x00420730: (0, "thiscall", "probe"),
                  0x00418b40: (1, "thiscall", "probe", p2_set_zone_text, p2_chat_set_text),
                  0x00447ec0: (3, "stdcall", "probe")},
         exempt_blocks=(0x447f29, 0x447fd6, 0x447fff, 0x44802e, 0x44825b, 0x44813e, 0x448148, 0x44814c, 0x448152,
                        0x4481ce)),
]


# -- r18-part2: CLobbyDialog_OnOptionBox (lobby_dialog_option_box.cpp). The
# dialog at world 0: shared data +0xc8 -> +0x2000, mask +0x5e9c random; the
# nine check boxes (+0x4d28 + 0x80 k) and the none/all buttons (+0x51a8,
# +0x5228) have vbptrs to vbtables at +0x6000 + 8k (displacement 0x10); the
# argument is one of their elements or anything. Every callee is probed
# (__RTDynamicCast cdecl, Lobby_SetFlagBits stdcall). Exempt
# (unreachable): the parts' null checks (0x444b8e, 0x444d03, 0x444d44,
# 0x444d89: this + offset is never 0).
P2_OPTION_PARTS = tuple(0x4d28 + 0x80 * k for k in range(9)) + (0x51a8, 0x5228)


def p2_option_presets(rng, pool, args):
    out = [(0xc8, WORLD_BASE + 0x2000, 4), (0x5e9c, rng.getrandbits(10), 4)]
    for k, offset in enumerate(P2_OPTION_PARTS):
        out += [(offset + 4, WORLD_BASE + 0x6000 + 8 * k, 4), (0x6004 + 8 * k, 0x10, 4)]
    return out


SPECS += [
    Spec("CLobbyDialog_OnOptionBox", 0x00444b40, "thiscall",
         [one_of(*[WORLD_BASE + offset + 4 + 0x10 for offset in P2_OPTION_PARTS], WORLD_BASE + 0x1234)],
         presets=p2_option_presets,
         callees={0x0061f9f0: (5, "cdecl", "probe"), 0x0041a9a0: (0, "thiscall", "probe"),
                  0x0041aa20: (1, "thiscall", "probe"), 0x00444b00: (3, "stdcall", "probe"),
                  0x004672d0: (0, "thiscall", "probe"), 0x0060da00: (1, "thiscall", "probe"),
                  0x0060da20: (0, "thiscall", "probe"), 0x00457030: (1, "thiscall", "probe"),
                  0x00413b70: (1, "thiscall", "probe")},
         exempt_blocks=(0x444b8e, 0x444d03, 0x444d44, 0x444d89), eax_mask=0),
]


# r19-part3: CheckMapChecksum 0x45dff0 (ui/map_checksum_check.cpp): the map
# name string at +0x100 (characters at +0x201, count byte random): a known
# entry's name from S3.EXE's table 0x69aba8 (a folder pattern with a file
# name, changed case, cut short or with a suffix) or random; checksum the
# entry's (mostly) or random; kind mostly the entry's. The real string code
# runs; _mbsupr probed (ASCII upper case, as for Lobby_ToUpperCopy).
_KNOWN_MAPS: list = []


def known_maps():
    if not _KNOWN_MAPS:
        import pefile
        pe = pefile.PE(S3_EXE_PATH, fast_load=True)
        table = pe.get_data(0x69aba8 - 0x400000, 0x69af50 - 0x69aba8)
        for i in range(0, len(table), 12):
            name, checksum, kind = struct.unpack_from("<III", table, i)
            text = pe.get_data(name - 0x400000, 64)
            _KNOWN_MAPS.append((text[:text.index(b"\0")], checksum, kind))
    return _KNOWN_MAPS


def mc_presets(rng, pool, args):
    name, checksum, kind = rng.choice(known_maps())
    if rng.randrange(6) == 0:
        text = bytes(rng.randrange(0x20, 0x7f) for _ in range(rng.randrange(30)))
    else:
        text = bytearray(name)
        if b"*" in text:
            text = text[:text.index(b"*")] + bytes(rng.randrange(0x61, 0x7b) for _ in range(rng.randrange(12)))
        if rng.randrange(3) == 0:
            text = bytearray(c ^ 0x20 if 0x61 <= (c | 0x20) <= 0x7a and rng.randrange(2) else c for c in text)
        if rng.randrange(8) == 0 and text:
            text = text[:rng.randrange(len(text))]
        elif rng.randrange(8) == 0:
            text = text + b"x"
        text = bytes(text)
    args[1] = checksum if rng.randrange(3) else rng.getrandbits(32)
    args[2] = rng.randrange(3) if rng.randrange(8) == 0 else kind
    if rng.randrange(8) == 0:
        return [(0x100, rng.getrandbits(8), 1), (0x104, 0, 4), (0x108, 0, 4), (0x10c, 0, 4)]
    out = [(0x100, rng.getrandbits(8), 1), (0x104, WORLD_BASE + 0x201, 4), (0x108, len(text), 4),
           (0x10c, len(text) | 31, 4), (0x200, rng.choice([0, 0, 0, 1, 0xff]), 1), (0x201 + len(text), 0, 1)]
    out += [(0x201 + i, c, 1) for i, c in enumerate(text)]
    return out


SPECS += [
    Spec("CheckMapChecksum", 0x0045dff0, "thiscall", [one_of(WORLD_BASE + 0x100), anything, anything],
         eax_mask=0xff, presets=mc_presets,
         # 0x45e0fe: dead code (the inlined find(const char*) tests the
         # constant "*" 0x69b760 for null).
         exempt_blocks=(0x0045e0fe,),
         callees={0x0061febf: (1, "cdecl", "probe", lm_mbsupr, lambda machine, ecx, args: (
             machine.guest_read(args[0], 2),))}),
]



# -- r20-part2: CLobbyManager::TakeStatusMessage (ui/lobby_manager_status.cpp).
# The manager at the world (state 0..6, mostly 3 / 5; the chat and game
# groups' ids +0x494 / +0x6ec random or 0), the message at +0x2000.
# CLobbyClient::TakeStatusMessage probed with an effect that writes the
# message (kind 1, 2, 6 or other; value 0 or not; id sometimes the chat
# group's) and returns AL. The group code is probed (its own specs in
# net.py): CGroupEntry writes an empty host string, CGroup_full is recorded
# with its strings by contents (the entry and the group live in the frame);
# LeaveGroup, ChangeState (state, the text), operator= and Clear probed.
# The strings run.
def lobby_string_contents(machine, address):
    data = machine.guest_read(address + 4, 8)
    ptr, length = int.from_bytes(data[:4], "little"), int.from_bytes(data[4:], "little")
    return (length, machine.guest_read(ptr, length) if ptr else None)


def _ltm_message(machine, ecx, args, h):
    kind = (1, 1, 2, 2, 6, 6, 0, 3)[h & 7]
    value = 0 if (h >> 3) & 1 else (h >> 8) & 0xFFFFFFFF
    chat_id = int.from_bytes(machine.guest_read(WORLD_BASE + 0x494, 4), "little")
    ident = chat_id if (h >> 4) & 1 else (h >> 40) & 0xFFFFFF
    machine.guest_write(args[0], kind.to_bytes(4, "little") + value.to_bytes(4, "little")
                        + ident.to_bytes(4, "little"))
    return 0x1200 if (h >> 5) & 7 == 0 else 0x3401


def _ltm_entry(machine, ecx, args, h):
    machine.guest_write(ecx + 0x14, bytes(16))  # an empty host string
    return ecx


def ltm_world(rng, pool, args):
    return [(0xc, rng.choice([3, 3, 5, 5, 0, 1, 2, 4, 6]), 4),
            (0x494, rng.choice([0, rng.getrandbits(32)]), 4), (0x6ec, rng.choice([0, rng.getrandbits(32)]), 4)]


LTM_CALLEES = {
    0x005dd530: (1, "thiscall", "probe", _ltm_message),
    0x005e3aa0: (0, "thiscall", "this", _ltm_entry),
    0x005da8a0: (8, "thiscall", "this", None, lambda m, ecx, a: (
        a[0], a[1], lobby_string_contents(m, a[2]), lobby_string_contents(m, a[3]), a[4], a[6], a[7])),
    0x005da750: (0, "thiscall", "this"),
    0x005dac50: (0, "thiscall", "probe"),
    0x005dd520: (1, "thiscall", "probe", None, lambda m, ecx, a: ()),
    0x005db590: (1, "thiscall", "this", None, lambda m, ecx, a: ()),
    0x00606ac0: (1, "thiscall", "probe", None, lambda m, ecx, a: ()),
    0x005da3a0: (0, "thiscall", "probe"),
    0x004520e0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], lobby_string_contents(m, a[2]))),
    0x005dadf0: (0, "thiscall", "probe"),
}

SPECS += [
    Spec("CLobbyManager_TakeStatusMessage", 0x00452510, "thiscall", [one_of(WORLD_BASE + 0x2000)], eax_mask=0xff,
         presets=ltm_world, globals=null_string_count, callees=LTM_CALLEES),
]

# -- r20-part2: CLobbyDialog_OnLeaveButton (lobby_dialog_zone_button.cpp): as
# OnZoneButton with state -1 (the argument unused). Exempt (unreachable, as
# for OnZoneButton): the release of the temporary built from ""
# (0x4428d1..0x4428e5: always empty), the _Eos after erase(0, npos)
# (0x4429bd) and the final count decrement (0x4429e0).
SPECS += [
    Spec("CLobbyDialog_OnLeaveButton", 0x004427e0, "thiscall", [anything], presets=p2_zone_presets,
         cover_until=0x00442a29, exempt_blocks=(0x4428d1, 0x4428db, 0x4428df, 0x4428e5, 0x4429bd, 0x4429e0),
         callees={0x004672d0: (0, "thiscall", "probe"), 0x0060da00: (1, "thiscall", "probe", p2_zone_lock),
                  0x0060da20: (0, "thiscall", "probe"), 0x005da750: (0, "thiscall", "probe"),
                  0x005dac50: (0, "thiscall", "probe"),
                  0x004520e0: (3, "thiscall", "probe", p2_zone_change_state, lm_switch_record)}, eax_mask=0),
]

# -- r20-part2: CLobbyDialog::UpdatePrivateChatSlots (lobby_dialog_private_chats.cpp).
# The dialog at world 0: the private chat vector +0x5e18 (FAKE_VTABLE, slot 3
# find: index written by gv_find_effect, also out of range; its data at
# +0x8000, element bytes +0x174 lazily random; length 0..4), the three ids
# (+0x5e70.., -1 now and then) and flags (+0x5e7c..). CPrivateChat(id) is
# probed (it writes its vtable, recorded by find), ~CPrivateChat probed;
# FixIndex and IsFlag174 run. GetText (both kinds) writes an empty string
# to its result; SetText records the text by contents.
def upc_world(rng, pool, args):
    length = rng.choice([0, 1, 2, 4])
    out = [(0x5e18, FAKE_VTABLE, 4), (0x5e20, WORLD_BASE + 0x8000, 4), (0x5e24, length, 4), (0x5e2c, length, 4)]
    for k in range(3):
        out += [(0x5e70 + 4 * k, rng.choice([0xFFFFFFFF, rng.getrandbits(32)]), 4),
                (0x5e7c + k, rng.choice([0, 1]), 1)]
    for c in range(4):
        out.append((0x8000 + 0x17c * c + 0x174, rng.choice([0, 1]), 1))
    return out


def _upc_chat(machine, ecx, args, h):
    machine.guest_write(ecx, struct.pack("<I", 0x65d27c))
    return ecx


def _upc_get_text(machine, ecx, args, h):
    machine.guest_write(args[0], bytes(16))
    return args[0]


UPC_CALLEES = {
    0x005dc5f0: (1, "thiscall", "this", _upc_chat),
    0x005dc6f0: (0, "thiscall", "probe"),
    0x00420760: (1, "thiscall", "probe", _upc_get_text, lambda m, ecx, a: ()),
    0x00418a10: (1, "thiscall", "probe", _upc_get_text, lambda m, ecx, a: ()),
    0x00420890: (1, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]),)),
    0x00418b40: (1, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]),)),
}

SPECS += [
    Spec("CLobbyDialog_UpdatePrivateChatSlots", 0x0044a590, "thiscall", [], eax_mask=0, presets=upc_world,
         globals=null_string_count, callees=UPC_CALLEES, virtuals={0x0c: (3, {0: 4, 2: 4})},
         virtual_effects={0x0c: gv_find_effect}),
]

# -- r20-part2: CLobbyDialog::ProcessStatusMessages (lobby_dialog_status.cpp).
# The dialog at world 0: shared data +0xc8 -> +0x2000, its vbptr (+4) ->
# a vbtable at +0x6000 ([1] = 0x40), slot ids +0x5e70.. random. Probed:
# the lock, TakeStatusMessage (writes kind 1..7, value 0/3/6/random, id one
# of the slots' or random; false now and then, which ends the loop),
# ShowMessageBox (the text by contents), TextAddress (a game text or 0),
# insertAt (index and the message's words) and PostCommand.
def psm_world(rng, pool, args):
    return [(0xc8, WORLD_BASE + 0x2000, 4), (4, WORLD_BASE + 0x6000, 4), (0x6004, 0x40, 4)] + \
        [(0x5e70 + 4 * k, rng.getrandbits(32), 4) for k in range(3)]


def _psm_take(machine, ecx, args, h):
    if h % 4 == 0:
        return 0x100
    kind = 1 + (h >> 4) % 7
    value = (0, 0, 3, 6, (h >> 20) & 0xFFFFFFFF)[(h >> 8) % 5]
    slot = (h >> 12) % 4
    ident = int.from_bytes(machine.guest_read(WORLD_BASE + 0x5e70 + 4 * slot, 4), "little") if slot < 3 \
        else (h >> 40) & 0xFFFFFF
    machine.guest_write(args[0], struct.pack("<III", kind, value, ident))
    return 0x101


PSM_CALLEES = {
    0x004672d0: (0, "thiscall", "probe"),
    0x0060da00: (1, "thiscall", "probe"),
    0x0060da20: (0, "thiscall", "probe"),
    0x00452510: (1, "thiscall", "probe", _psm_take, lambda m, ecx, a: ()),
    0x00496d50: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x005faaa0: (2, "thiscall", lambda h: (0, 0x0069a490)[h % 2]),
    0x0044e080: (2, "thiscall", "probe", None, lambda m, ecx, a: (a[0], m.guest_read(a[1], 12))),
    0x00416140: (2, "thiscall", "probe"),
}

SPECS += [
    Spec("CLobbyDialog_ProcessStatusMessages", 0x004482d0, "thiscall", [], eax_mask=0xff, presets=psm_world,
         globals=null_string_count, callees=PSM_CALLEES),
]

# -- r20-part2: CLobbyDialog::OnJoinGame (lobby_dialog_join_game.cpp). The
# dialog at world 0 (vbptr +4 -> vbtable at +0x6000, [1] = 0x40), the game
# list's data at +0x8000 (0..3 groups; +0x68 / +0x6c the build's
# (g_buildInfo set to 0x11 / 0x22) or not, +0x70, +0x74, +0x80 small), the
# shared data at +0x2000 (busy byte +0x14). g_config's Amazons byte random.
# CGroup() and ~CGroup probed (the group code has its own specs); operator= probed, copying
# +0x68..+0x83 from the source; GetOwnPlayer writes the id (+8) read by
# Folded_GetMember8, ~CPlayer probed; PromptForCD answers "" or "x" (a
# buffer at +0x3001); the message box and RequestJoinLobbyGame texts by
# contents.
JG_LIST = 0x8000


def jg_world(rng, pool, args):
    out = [(4, WORLD_BASE + 0x6000, 4), (0x6004, 0x40, 4), (0xc8, WORLD_BASE + 0x2000, 4),
           (0x2014, rng.choice([0, 0, 1]), 1), (0x5dcc, WORLD_BASE + JG_LIST, 4)]
    length = rng.choice([0, 1, 2, 3])
    out += [(0x5dd0, length, 4), (0x5dd8, length, 4)]
    for g in range(3):
        at = JG_LIST + 0x11c * g
        good = rng.random() < 0.8
        out += [(at + 0x68, 0x11 if good else rng.getrandbits(32), 4), (at + 0x6c, 0x22 if good else 7, 4),
                (at + 0x70, rng.choice([0, 1, 2, 3]), 4), (at + 0x74, rng.choice([2, 2, 0, 1]), 4),
                (at + 0x80, rng.choice([0, 0, 1, 2]), 4)]
    return out


def jg_globals(rng, pool, args):
    return [(0x007a8000, 0x11, 4), (0x007a8004, 0x22, 4), (0x007a7af0 + 0x158, rng.choice([0, 1]), 1)] + \
        null_string_count(rng, pool, args)


def _jg_assign(machine, ecx, args, h):
    machine.guest_write(ecx + 0x68, machine.guest_read(args[0] + 0x68, 0x1c))
    return ecx


def _jg_own_player(machine, ecx, args, h):
    machine.guest_write(args[0] + 8, struct.pack("<I", (0, 5)[h % 2]))
    return args[0]


def _jg_prompt(machine, ecx, args, h):
    if h % 3:
        machine.guest_write(WORLD_BASE + 0x3000, b"\0x\0")
        machine.guest_write(args[0], struct.pack("<IIII", 0, WORLD_BASE + 0x3001, 1, 1))
    else:
        machine.guest_write(args[0], bytes(16))
    return args[0]


JG_CALLEES = {
    0x005da750: (0, "thiscall", "this"),
    0x005dac50: (0, "thiscall", "probe"),
    0x004672d0: (0, "thiscall", "probe"),
    0x0060da00: (1, "thiscall", "probe"),
    0x0060da20: (0, "thiscall", "probe"),
    0x005db590: (1, "thiscall", "this", _jg_assign, lambda m, ecx, a: (a[0],)),
    0x005dd3b0: (1, "thiscall", "probe", _jg_own_player, lambda m, ecx, a: ()),
    0x005da200: (0, "thiscall", "probe"),
    0x005faaa0: (2, "thiscall", lambda h: (0, 0x0069a490)[h % 2]),
    0x00496d50: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x00497040: (3, "thiscall", "probe", _jg_prompt, lambda m, ecx, a: (a[1], a[2])),
    0x00467e00: (2, "thiscall", "probe", None,
                 lambda m, ecx, a: (m.guest_read(a[0] + 0x68, 0x1c), lobby_string_contents(m, a[1]))),
    0x00416140: (2, "thiscall", "probe"),
}

SPECS += [
    Spec("CLobbyDialog_OnJoinGame", 0x004435f0, "thiscall", [anything, one_of(0, 1, 2, 3, 0xFFFFFFFF)],
         presets=jg_world, globals=jg_globals, callees=JG_CALLEES, cover_until=0x00443d0d,
         exempt_blocks=(0x00443ae3,), eax_mask=0),  # the null branch of the inlined compare with ""
]

# -- r20-part2: CLobbyDialog::OnSendChat (lobby_dialog_send_chat.cpp). The
# dialog at world 0 (shared data +0xc8 -> +0x2000). Probed: the lock,
# GetStateGroup (writes the result's byte +0x28: 0 or 1), ~CGroup, the edit
# control's GetText (an empty text or "hi" in a buffer at +0x3001 with
# reference count 0, 1 or 0xff), SetText and SendGroupChat (texts by contents). EAX is not
# compared (what the last _Tidy left; a handler slot).
def _osc_state_group(machine, ecx, args, h):
    machine.guest_write(args[0] + 0x28, bytes([h % 3 != 0]))
    return args[0]


def _osc_get_text(machine, ecx, args, h):
    if h % 3:
        machine.guest_write(WORLD_BASE + 0x3000, b"\0hi\0")
        machine.guest_write(args[0], struct.pack("<IIII", 0, WORLD_BASE + 0x3001, 2, 2))
    else:
        machine.guest_write(args[0], bytes(16))
    return args[0]


OSC_CALLEES = {
    0x004672d0: (0, "thiscall", "probe"),
    0x0060da00: (1, "thiscall", "probe"),
    0x0060da20: (0, "thiscall", "probe"),
    0x00452390: (2, "thiscall", "probe", _osc_state_group, lambda m, ecx, a: (a[1],)),
    0x005dac50: (0, "thiscall", "probe"),
    0x00418a10: (1, "thiscall", "probe", _osc_get_text, lambda m, ecx, a: ()),
    0x00418b40: (1, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]),)),
    0x00454140: (1, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]),)),
}

SPECS += [
    Spec("CLobbyDialog_OnSendChat", 0x00443de0, "thiscall", [anything], eax_mask=0,
         presets=lambda rng, pool, args: [(0xc8, WORLD_BASE + 0x2000, 4)], globals=null_string_count,
         callees=OSC_CALLEES, cover_until=0x004440c5,
         # Exempt: the null branch of "", the _Eos after erase(0, npos), and the
         # temporary's count decrement (erase 0x407b10 split it before).
         exempt_blocks=(0x00443f13, 0x00444096, 0x00443ede, 0x00443ee2)),
]

# -- r20-part2: CLobbyDialog::OnPrivateChatButton (lobby_dialog_invite_chat.cpp).
# The dialog at world 0 (shared data +0xc8 -> +0x2000; selected player
# +0x5e48: -1, the own id 7, a slot's id or another; slots 100..103 or -1).
# The CPlayer members are probed with effects that keep the id (+4):
# CPlayer() writes 0, CPlayer(id) the id, GetOwnPlayer 7, operator= copies
# it; EqualField4 runs. ShowMessageBox records the text; GetStateGroup,
# ~CGroup, OpenPrivateChat (the player's id) and the slot opener 0x44aba0
# probed.
def _opc_world(rng, pool, args):
    slots = [rng.choice([0xFFFFFFFF, 100, 101, 102, 103]) for _ in range(3)]
    selected = rng.choice([0xFFFFFFFF, 7, rng.choice(slots), 100 + rng.randrange(6)])
    return [(0xc8, WORLD_BASE + 0x2000, 4), (0x5e48, selected, 4)] + \
        [(0x5e70 + 4 * k, slots[k], 4) for k in range(3)]


def _opc_set_id(value):
    def effect(machine, ecx, args, h):
        machine.guest_write(ecx + 4, struct.pack("<I", value(args)))
        return ecx
    return effect


def _opc_own(machine, ecx, args, h):
    machine.guest_write(args[0] + 4, struct.pack("<I", 7))
    return args[0]


def _opc_assign(machine, ecx, args, h):
    machine.guest_write(ecx + 4, machine.guest_read(args[0] + 4, 4))
    return ecx


OPC_CALLEES = {
    0x005d9e20: (0, "thiscall", "this", _opc_set_id(lambda a: 0), lambda m, ecx, a: ()),
    0x005d9ec0: (1, "thiscall", "this", _opc_set_id(lambda a: a[0])),
    0x005da500: (1, "thiscall", "this", _opc_assign, lambda m, ecx, a: ()),
    0x005da200: (0, "thiscall", "probe"),
    0x005dd3b0: (1, "thiscall", "probe", _opc_own, lambda m, ecx, a: ()),
    0x004672d0: (0, "thiscall", "probe"),
    0x0060da00: (1, "thiscall", "probe"),
    0x0060da20: (0, "thiscall", "probe"),
    0x00496d50: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x00452390: (2, "thiscall", lambda h: 0, lambda m, ecx, a, h: a[0], lambda m, ecx, a: (a[1],)),
    0x005dac50: (0, "thiscall", "probe"),
    0x005dd650: (3, "thiscall", "probe", None, lambda m, ecx, a: (m.guest_read(a[1] + 4, 4), a[2])),
    0x0044aba0: (2, "thiscall", "probe"),
}

SPECS += [
    Spec("CLobbyDialog_OnPrivateChatButton", 0x00444f50, "thiscall", [anything], presets=_opc_world,
         globals=null_string_count, callees=OPC_CALLEES, cover_until=0x004453c7,
         exempt_blocks=(0x00445124, 0x0044528e), eax_mask=0),  # the _Eos after erase(0, npos) (never taken)
]

# -- r20-part2: CLobbyDialog::OnPrivateChatSend (lobby_dialog_chat_send.cpp).
# The dialog at world 0: the send buttons' vbptrs (+0x43b8, +0x4438,
# +0x44b8) lead to vbtables at +0x5e90 + 8k (offset 0x10 + 8k); the sender
# one of their elements or another address (the assert throws: the probe
# for 0x6119b0 ends the case as a throw). Probed: the lock, GetText (an empty text or
# "hi" with reference count 0, 1 or 0xff), SetText and
# SendPrivateChatMessage (texts by contents), CPrivateChat(id) / ~ (probes).
def _ocs_world(rng, pool, args):
    out = [(0xc8, WORLD_BASE + 0x2000, 4)] + [(0x5e70 + 4 * k, rng.getrandbits(32), 4) for k in range(3)]
    for k, button in enumerate((0x43b4, 0x4434, 0x44b4)):
        out += [(button + 4, WORLD_BASE + 0x5e90 + 8 * k, 4), (0x5e94 + 8 * k, 0x10 + 8 * k, 4)]
    return out


def _ocs_sender(rng, pool):
    k = rng.randrange(4)
    if k == 3:
        return WORLD_BASE + 0x30
    return WORLD_BASE + (0x43b4, 0x4434, 0x44b4)[k] + 4 + 0x10 + 8 * k


OCS_CALLEES = {
    0x004672d0: (0, "thiscall", "probe"),
    0x0060da00: (1, "thiscall", "probe"),
    0x0060da20: (0, "thiscall", "probe"),
    0x00418a10: (1, "thiscall", "probe", _osc_get_text, lambda m, ecx, a: ()),
    0x00418b40: (1, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]),)),
    0x005dc5f0: (1, "thiscall", "probe"),
    0x005dc6f0: (0, "thiscall", "probe"),
    0x005dd6b0: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[1]),)),
    0x006119b0: (1, "thiscall", "throw"),  # fastcall: ECX recorded, the line on the stack
}

SPECS += [
    Spec("CLobbyDialog_OnPrivateChatSend", 0x00445700, "thiscall", [_ocs_sender], eax_mask=0,
         presets=_ocs_world, globals=null_string_count, callees=OCS_CALLEES, cover_until=0x00445be9,
         exempt_blocks=(0x00445748, 0x00445891, 0x004459d4)),  # the buttons' null checks (dead)
]

# -- r20-part2: CLobbyDialog::ShowServerInfo (lobby_dialog_server_info.cpp).
# 22 stack dwords: received, showMotd, &title (a world string at +0x3000:
# "" or "ab"), the lines vector by value (data +0x3100: five one-letter
# strings; count 0..3), six numbers (the first 0 half the time), the
# banner by value (id 0..2, second 0..1, the name null or "xy"). The dialog
# at world 0 (shown banner +0x5e54: id 0..2, second 0..1, name empty; the
# download +0x5e6c 0 or set). Probed: sprintf (writes the text "%i" or "-"
# asks for), the list/text view calls and the vector members (insertAt
# counts up, IndexCheck returns the index), ~string 0x401b60 (contents),
# DebugLog, CFTPThread (null 1 in 8), Start, the banner assignment,
# ThrowOutOfMemory (a throw). EAX not compared.
def _ssi_world(rng, pool, args):
    out = [(0x3000, 0, 4), (0x3004, WORLD_BASE + 0x3011 if rng.random() < 0.5 else 0, 4), (0x3008, 2, 4),
           (0x300c, 2, 4), (0x3010, int.from_bytes(b"\0ab\0", "little"), 4),
           (0x3300, int.from_bytes(b"\0xy\0", "little"), 4),
           (0x5e54, rng.randrange(3), 4), (0x5e58, rng.randrange(2), 4), (0x5e60, 0, 4), (0x5e64, 0, 4),
           (0x5e68, 0, 4), (0x5e6c, rng.choice([0, 0, 0x1234]), 4),
           (0x3404, WORLD_BASE + 0x3410, 4), (0x3414, 0x20, 4)]
    if out[1][1] == 0:
        out[2] = (0x3008, 0, 4)
    for k in range(5):
        out += [(0x3100 + 16 * k + 4, WORLD_BASE + 0x3200 + 4 * k + 1, 4), (0x3100 + 16 * k + 8, 1, 4),
                (0x3200 + 4 * k, int.from_bytes(bytes([0, 0x61 + k, 0, 0]), "little"), 4)]
    return out


def _ssi_globals(rng, pool, args):
    # g_app: null or a world object whose vbptr (+4 -> +0x3410) gives 0x20.
    return null_string_count(rng, pool, args) + [(0x007e9168, rng.choice([0, WORLD_BASE + 0x3400]), 4)]


def _ssi_args():
    word = lambda rng, pool: rng.getrandbits(32)
    small = lambda rng, pool: rng.randrange(5) - 1 & 0xFFFFFFFF
    out = [lambda rng, pool: rng.choice([0, 1, 0x100, 0x37]), lambda rng, pool: rng.choice([0, 1, 0x200]),
           lambda rng, pool: WORLD_BASE + 0x3000,
           word, word, lambda rng, pool: WORLD_BASE + 0x3100, word, word, lambda rng, pool: rng.randrange(4), word,
           lambda rng, pool: rng.choice([0, 0, 1, 7])] + [small] * 5
    def banner_ptr(rng, pool):
        return rng.choice([0, WORLD_BASE + 0x3301])
    out += [lambda rng, pool: rng.choice([0, 1, 2, 2]), lambda rng, pool: rng.randrange(2), word, banner_ptr,
            lambda rng, pool: 2, lambda rng, pool: 2]
    return out


def _ssi_sprintf(machine, ecx, args, h):
    if args[1] == 0x00696c40:
        text = str(args[2] - (1 << 32) if args[2] >> 31 else args[2]).encode()
    else:
        text = machine.guest_read(args[1], 1)
    machine.guest_write(args[0], text + b"\0")
    return len(text)


def _ssi_insert(machine, ecx, args, h):
    count = int.from_bytes(machine.guest_read(ecx + 0x14, 4), "little")
    machine.guest_write(ecx + 0x14, struct.pack("<I", count + 1))
    return 1


SSI_CALLEES = {
    0x0061f27e: (3, "cdecl", "probe", _ssi_sprintf, lambda m, ecx, a: (a[1], a[2] if a[1] == 0x00696c40 else 0)),
    0x004245c0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], a[1], lobby_string_contents(m, a[2]))),
    0x00420730: (0, "thiscall", "probe"),
    0x00420a40: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x00420d60: (1, "thiscall", "probe"),
    0x004148a0: (2, "thiscall", "probe", _ssi_insert, lambda m, ecx, a: (a[0], lobby_string_contents(m, a[1]))),
    0x00428c80: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0]),
    0x00409d50: (0, "thiscall", "probe"),
    0x00401b60: (0, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, ecx),)),
    0x00428720: (7, "cdecl", "probe"),
    0x00464df0: (4, "thiscall", "probe", lambda m, ecx, a, h: 0 if h % 8 == 0 else ecx,
                 lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1], a[2], a[3])),
    0x00610960: (1, "thiscall", "throw"),
    0x0060f390: (1, "thiscall", "probe"),
    0x004499e0: (1, "thiscall", "probe", None, lambda m, ecx, a: ()),
}

SPECS += [
    Spec("CLobbyDialog_ShowServerInfo", 0x00448d20, "thiscall", _ssi_args(), eax_mask=0, presets=_ssi_world,
         globals=_ssi_globals, callees=SSI_CALLEES, cover_until=0x004499d9,
         exempt_blocks=(0x0044993f,)),  # operator new returning null
]

# -- r20-part2: CLobbyDialog::FillGameList (lobby_dialog_game_list.cpp). The
# dialog at world 0 (shared data +0xc8 -> +0x2000; games vector data
# +0x5dcc -> +0x6000, 0x11c bytes a game; count +0x5dd8 0..3), the list a
# world address. The CGroup getters run on the games (fields set to small
# values; +0x68 / +0x6c sometimes the build info). Probed: the list view
# calls, TextAddress (a world text), GetStateGroup (byte +0x28), ~CGroup,
# the vector's index check (the index), the group data thunks, the
# description members (names: world strings with reference count 1, so
# never freed), CGroup::GetName (likewise), sprintf (formatted here).
def _fgl_world(rng, pool, args):
    out = [(0xc8, WORLD_BASE + 0x2000, 4), (0x5dcc, WORLD_BASE + 0x6000, 4),
           (0x5dd8, rng.choice([0, 1, 2, 3]), 4), (0x3000, int.from_bytes(b"full", "little"), 4), (0x3004, 0, 4),
           (0x3010, int.from_bytes(b"\x01Hof", "little"), 4), (0x3014, 0, 4)]
    for k in range(3):
        base = 0x6000 + 0x11c * k
        same = rng.random() < 0.5
        out += [(base + 0x68, 0 if same else 7, 4), (base + 0x6c, 0 if same or rng.random() < 0.3 else 9, 4),
                (base + 0x70, rng.randrange(4), 4), (base + 0x64, rng.randrange(2000) - 300 & 0xFFFFFFFF, 4),
                (base + 0x7c, rng.randrange(9), 4), (base + 0x78, rng.randrange(9), 4),
                (base + 0xb0, rng.choice([0, 0, 5]), 4), (base + 0x74, rng.randrange(4), 4),
                (base + 0x80, rng.randrange(4), 4)]
    return out


def _fgl_globals(rng, pool, args):
    return null_string_count(rng, pool, args) + [(0x007a8000, 0, 4), (0x007a8004, 0, 4)]


def _fgl_name(machine, ecx, args, h):
    machine.guest_write(WORLD_BASE + 0x3010, b"\x01")  # reference count 1: never freed
    ptr = 0 if h % 5 == 0 else WORLD_BASE + 0x3011  # sometimes no buffer
    machine.guest_write(args[0], struct.pack("<IIII", 0, ptr, h % 4 if ptr else 0, 3 if ptr else 0))
    return args[0]


def _fgl_cstring(machine, address):
    out = b""
    while len(out) < 64:
        c = machine.guest_read(address + len(out), 1)
        if c == b"\0":
            break
        out += c
    return out


def _fgl_sprintf(machine, ecx, args, h):
    fmt = _fgl_cstring(machine, args[1]).decode("latin-1")
    values, k = [], 2
    for conv in __import__("re").findall(r"%2?[si]", fmt):
        v = args[k]
        k += 1
        values.append(_fgl_cstring(machine, v).decode("latin-1") if conv == "%s" else (v - (1 << 32) if v >> 31 else v))
    text = (fmt.replace("%i", "%d").replace("%2i", "%2d") % tuple(values)).encode("latin-1")
    machine.guest_write(args[0], text + b"\0")
    return len(text)


FGL_CALLEES = {
    0x00425140: (0, "thiscall", lambda h: (h % 6) - 1 & 0xFFFFFFFF),
    0x00423a70: (0, "thiscall", "probe"),
    0x004240f0: (2, "thiscall", "probe"),
    0x004245c0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], a[1], lobby_string_contents(m, a[2]))),
    0x00424780: (3, "thiscall", "probe"),
    0x00424570: (0, "thiscall", lambda h: h % 4),
    0x00424580: (0, "thiscall", lambda h: h % 6),
    0x00425110: (1, "thiscall", "probe"),
    0x005faaa0: (2, "thiscall", lambda h: WORLD_BASE + 0x3000),
    0x00452390: (2, "thiscall", "probe", lambda m, ecx, a, h: (m.guest_write(a[0] + 0x28, bytes([h & 1])), a[0])[1],
                 lambda m, ecx, a: (a[1],)),
    0x005dac50: (0, "thiscall", "probe"),
    0x0044d600: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0]),
    0x005dc1a0: (0, "thiscall", "probe"),
    0x005dc1b0: (0, "thiscall", "probe"),
    0x00450560: (2, "thiscall", "this"),
    0x00450590: (1, "thiscall", "probe", _fgl_name, lambda m, ecx, a: ()),
    0x005e9b60: (0, "thiscall", lambda h: h % 20),
    0x00602190: (0, "thiscall", "probe"),
    0x005db130: (1, "thiscall", "probe", _fgl_name, lambda m, ecx, a: ()),
    0x0061f27e: (5, "cdecl", "probe", _fgl_sprintf, lambda m, ecx, a: (a[1],)),  # 5: room for the values
}

SPECS += [
    Spec("CLobbyDialog_FillGameList", 0x0044aeb0, "thiscall", [lambda rng, pool: WORLD_BASE + 0x7000],
         presets=_fgl_world, globals=_fgl_globals, callees=FGL_CALLEES, cover_until=0x0044bb49, eax_mask=0),
]

# -- r20-part2: CLobbyDialog::Refresh (lobby_dialog_refresh.cpp). The dialog
# at world 0: 0..4 players (vector +0x5dfc with the fake vtable, data +0x6000;
# find, slot 3, modelled: ids 100 + line), selected / firstShown ids,
# shownOffset, +0x5e94; the group name empty. The messages vector at +0x7000
# (data +0x7100, 0..4 messages: sender 0, a player's id or another; flags
# +0x1c). CPlayer(id) keeps the id (+4); the list/text view calls, the
# index checks (the index), the name / string getters (a world string with
# reference count 1: "BB", "x" or no buffer), FillGameList,
# UpdatePrivateChatSlots, SetChecked, LayoutChatZone, TextAddress and the
# static text's SetText (the by-value string's contents; not freed) probed.
def _rf_world(rng, pool, args):
    players = rng.randrange(5)

    def pick_id():
        return rng.getrandbits(32) if rng.random() < 0.25 else 100 + rng.randrange(players + 2)
    out = [(0x5dfc, FAKE_VTABLE, 4), (0x5e04, WORLD_BASE + 0x6000, 4), (0x5e10, players, 4),
           (0x5e48, pick_id(), 4), (0x5e4c, pick_id(), 4), (0x5e50, rng.randrange(4) - 1 & 0xFFFFFFFF, 4),
           (0x5e94, rng.choice([0, rng.getrandbits(32)]), 4), (0x5e3c, 0, 4), (0x5e40, 0, 4), (0x5e44, 0, 4),
           (0x7008, WORLD_BASE + 0x7100, 4), (0x7014, rng.randrange(5), 4),
           (0x3000, int.from_bytes(b"Raum", "little"), 4), (0x3004, 0, 4)]
    for k in range(4):
        sender = rng.choice([0, rng.getrandbits(32), 100 + rng.randrange(players + 1), 100])
        out += [(0x7100 + 0x20 * k + 8, sender, 4), (0x7100 + 0x20 * k + 0x1c, rng.randrange(4), 4)]
    for k in range(4):
        out += [(0x6000 + 0x54 * k + 0x50, rng.randrange(4), 4)]
    return out


def _rf_string(machine, ecx, args, h):
    kind = h % 3
    machine.guest_write(WORLD_BASE + 0x3010, b"\x01BB\0\x01x\0")
    if kind == 0:
        value = struct.pack("<IIII", 0, 0, 0, 0)
    elif kind == 1:
        value = struct.pack("<IIII", 0, WORLD_BASE + 0x3011, 2, 2)
    else:
        value = struct.pack("<IIII", 0, WORLD_BASE + 0x3015, 1, 1)
    machine.guest_write(args[0], value)
    return args[0]


def _rf_find(machine, ecx, args, h):
    ident = int.from_bytes(machine.guest_read(args[0] + 4, 4), "little")
    count = int.from_bytes(machine.guest_read(ecx + 0x14, 4), "little")
    if 100 <= ident < 100 + count:
        machine.guest_write(args[2], struct.pack("<I", ident - 100))
        return 1
    return 0


RF_CALLEES = {
    0x0044bb50: (0, "thiscall", "probe"),
    0x005faaa0: (2, "thiscall", lambda h: WORLD_BASE + 0x3000),
    # SetText(string by value): the four words on the stack; its contents recorded.
    0x0041c810: (4, "thiscall", "probe", None, lambda m, ecx, a: (a[2], m.guest_read(a[1], a[2]) if a[1] else None)),
    0x00423a70: (0, "thiscall", "probe"),
    0x004240f0: (2, "thiscall", "probe"),
    0x004245c0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], a[1], lobby_string_contents(m, a[2]))),
    0x00424780: (3, "thiscall", "probe"),
    0x00424570: (0, "thiscall", lambda h: h % 5),
    0x00425110: (1, "thiscall", "probe"),
    0x00425090: (2, "thiscall", "probe"),
    0x0044d200: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0]),
    0x0044ddb0: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0]),
    0x005da3b0: (1, "thiscall", "probe", _rf_string, lambda m, ecx, a: ()),
    0x00613910: (1, "thiscall", "probe", _rf_string, lambda m, ecx, a: ()),
    0x005d9ec0: (1, "thiscall", "this", lambda m, ecx, a, h: (m.guest_write(ecx + 4, struct.pack("<I", a[0])), ecx)[1],
                 lambda m, ecx, a: (a[0],)),
    0x005da200: (0, "thiscall", "probe", None, lambda m, ecx, a: ()),
    0x0044aeb0: (1, "thiscall", "probe"),
    0x0044a590: (0, "thiscall", "probe"),
    0x0041aa20: (1, "thiscall", "probe"),
    0x00420a40: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
}

SPECS += [
    Spec("CLobbyDialog_Refresh", 0x00449b40, "thiscall", [lambda rng, pool: WORLD_BASE + 0x7000],
         presets=_rf_world, globals=null_string_count, callees=RF_CALLEES,
         virtuals={0xc: (3, {}, {"masks": {0: 0, 2: 0}, "effect_eax": True})}, virtual_effects={0xc: _rf_find},
         cover_until=0x0044a582,
         # Dead: the null branch of the literal "BB"; the inlined _Tidy(true)'s
         # count decrement after erase(0, npos) (the erase leaves the buffer
         # unshared); the inlined erase's _Eos (its _Grow(0) is false).
         exempt_blocks=(0x00449e35, 0x0044a32f, 0x0044a333, 0x0044a379, 0x0044a37d, 0x0044a3fa, 0x0044a3fe,
                        0x0044a4be, 0x0044a535), eax_mask=0),
]

# -- r20-part2: CLobbyDialog::OnChatCommandButton (lobby_dialog_chat_command.cpp).
# The dialog at world 0: the vbptrs of the three buttons (+0x3344,
# +0x33d8, +0x346c), the edit (+0x2a60) and the dialog (+4) lead to
# vbtables at +0x3480 + 8k (offsets 0x10 + 4k); the edit's base has the
# fake vtable (slot 3 probed). The sender one of the buttons' elements or
# another address. Probed: SetText (contents), SelectLine, OnSendChat.
_CC_VBPTRS = (0x3344, 0x33d8, 0x346c, 0x2a60, 0x0004)


def _cc_world(rng, pool, args):
    out = []
    for k, vbptr in enumerate(_CC_VBPTRS):
        out += [(vbptr, WORLD_BASE + 0x3480 + 8 * k, 4), (0x3484 + 8 * k, 0x10 + 4 * k, 4)]
    out += [(0x2a60 + 0x10 + 12, FAKE_VTABLE, 4)]
    return out


def _cc_sender(rng, pool):
    k = rng.randrange(4)
    return WORLD_BASE + 0x30 if k == 3 else WORLD_BASE + _CC_VBPTRS[k] + 0x10 + 4 * k


SPECS += [
    Spec("CLobbyDialog_OnChatCommandButton", 0x00446270, "thiscall", [_cc_sender], eax_mask=0, presets=_cc_world,
         globals=null_string_count, virtuals={0xc: 1},
         callees={0x00418b40: (1, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]),)),
                  0x00425090: (2, "thiscall", "probe"), 0x00443de0: (1, "thiscall", "probe")},
         cover_until=0x004465df,
         # null checks of constant literals and of members (this + offset),
         # and this == 0 for the dialog's base: never taken
         exempt_blocks=(0x004462b5, 0x00446347, 0x00446368, 0x0044638d, 0x004463a1, 0x00446428, 0x0044644d,
                        0x00446481, 0x00446505, 0x00446526, 0x00446593)),
]

# -- r20-part2: CLobbyManager::EnterState (lobby_manager_enter_state.cpp).
# The manager at world 0 (state +0xc 0..7, saved state +0xb78 0..7, the
# last chat name +0xdb4 empty); the arguments: state -1 or 0..7, the group
# +0x3000 (validity probed), the name +0x3100 ("ab" with reference count 1
# or no buffer). Probed: SetGroup (slot, group, the name's contents),
# CGroupEntry (empties the host string), CGroup(...) (its arguments),
# ~CGroup, Clear, SetOptionMask, IsValid, the assert (a throw).
def _es_world(rng, pool, args):
    has = rng.random() < 0.5
    return [(0xc, rng.randrange(8), 4), (0xb78, rng.randrange(8), 4), (0xdb8, 0, 4), (0xdbc, 0, 4),
            (0xdc0, 0, 4), (0x3100, 0, 4), (0x3104, WORLD_BASE + 0x3201 if has else 0, 4),
            (0x3108, 2 if has else 0, 4), (0x310c, 2 if has else 0, 4),
            (0x3200, int.from_bytes(b"\x01ab\0", "little"), 4)]


ES_CALLEES = {
    0x00451120: (3, "thiscall", "probe", None, lambda m, ecx, a: (
        a[0], a[1] if a[1] >= WORLD_BASE else "stack", lobby_string_contents(m, a[2]))),
    0x005e3aa0: (0, "thiscall", "this", _ltm_entry),
    0x005da8a0: (8, "thiscall", "this", None, lambda m, ecx, a: (
        a[0], a[1], lobby_string_contents(m, a[2]), lobby_string_contents(m, a[3]), a[4], a[6], a[7])),
    0x005dac50: (0, "thiscall", "probe"),
    0x005dadf0: (0, "thiscall", "probe"),
    0x00457030: (1, "thiscall", "probe"),
    0x005da3a0: (0, "thiscall", "probe"),
    0x006119b0: (1, "thiscall", "throw"),
}

SPECS += [
    Spec("CLobbyManager_EnterState", 0x00451160, "thiscall",
         [lambda rng, pool: rng.choice([0xFFFFFFFF, 0xFFFFFFFF, rng.randrange(8)]),
          lambda rng, pool: WORLD_BASE + 0x3000, lambda rng, pool: WORLD_BASE + 0x3100],
         eax_mask=0, presets=_es_world, globals=null_string_count, callees=ES_CALLEES, cover_until=0x00451e7a),
]

# -- r20-part2: CLobbyManager::StartGame (lobby_manager_start_game.cpp).
# The manager at world 0 (client +4 = world +0x100); the mask: no option
# bit or a lowest bit 0..8 with random higher bits. Probed: CGroup(),
# CGroup(...) (its arguments), operator=, ~CGroup, CGroupEntry and
# CGroupInfo (empty their host strings), CreateGroup, the flags getter,
# UpdateGroup (its arguments, the strings by contents), insert.
def _lsg_mask(rng, pool):
    low = rng.randrange(10)
    if low == 9:
        return rng.getrandbits(32) & ~0x1FF
    return ((rng.getrandbits(32) << (low + 1)) | (1 << low)) & 0xFFFFFFFF


LSG_CALLEES = {
    0x005da750: (0, "thiscall", "this"),
    0x005e3aa0: (0, "thiscall", "this", _ltm_entry),
    0x005e2d20: (0, "thiscall", "this", _ltm_entry),
    0x005da8a0: (8, "thiscall", "this", None, lambda m, ecx, a: (
        a[0], a[1], lobby_string_contents(m, a[2]), lobby_string_contents(m, a[3]), a[4], a[6], a[7])),
    0x005db590: (1, "thiscall", "this", None, lambda m, ecx, a: ()),
    0x005dac50: (0, "thiscall", "probe"),
    0x005dd610: (2, "thiscall", "probe", None, lambda m, ecx, a: (ecx, a[1])),
    0x0049d8f0: (0, "thiscall", "probe"),
    0x005dd5d0: (10, "thiscall", "probe", None, lambda m, ecx, a: (
        ecx, a[0], a[1], lobby_string_contents(m, a[2]), lobby_string_contents(m, a[3]),
        lobby_string_contents(m, a[4]), a[5], a[6], a[8], a[9])),
    0x00458a20: (1, "thiscall", "probe", None, lambda m, ecx, a: (ecx,)),
}

SPECS += [
    Spec("CLobbyManager_StartGame", 0x00455340, "thiscall", [_lsg_mask], eax_mask=0,
         presets=lambda rng, pool, args: [(4, WORLD_BASE + 0x100, 4)], globals=null_string_count,
         callees=LSG_CALLEES, cover_until=0x00456497),
]

# -- r20-part2: CLobbyManager::SetOption (lobby_manager_set_option.cpp).
# The manager at world 0: the option vector +0x6c8 with the fake vtable
# (slot 3 find(group, mode, &position) probed, writes a position 0..3),
# data +0x6d0, count +0x6dc 0..3; on 0 or not, the type 30..38. Probed:
# CGroupEntry, CGroup(...) (its arguments), ~CGroup, contains, index, the
# slot mapping, ReleaseGroup, removeAt, insertAt, SetGroup (the name by
# contents).
def _lso_find_effect(machine, ecx, args, h):
    machine.guest_write(args[2], struct.pack("<I", (h >> 4) & 3))


LSO_CALLEES = {
    0x005e3aa0: (0, "thiscall", "this", _ltm_entry),
    0x005da8a0: (8, "thiscall", "this", None, lambda m, ecx, a: (
        a[0], a[1], lobby_string_contents(m, a[2]), lobby_string_contents(m, a[3]), a[4], a[6], a[7])),
    0x005dac50: (0, "thiscall", "probe"),
    0x005dfba0: (1, "thiscall", lambda h: h & 1, None, lambda m, ecx, a: (ecx,)),
    0x005dfca0: (1, "thiscall", lambda h: h & 7, None, lambda m, ecx, a: (ecx,)),
    0x0044d600: (1, "thiscall", lambda h: h & 3),
    0x00451eb0: (1, "thiscall", "probe"),
    0x004588d0: (1, "thiscall", "probe"),
    0x004591f0: (2, "thiscall", "probe", None, lambda m, ecx, a: (ecx, a[0])),
    0x00451120: (3, "thiscall", "probe", None, lambda m, ecx, a: (ecx, a[0], lobby_string_contents(m, a[2]))),
}

SPECS += [
    Spec("CLobbyManager_SetOption", 0x004564a0, "thiscall",
         [lambda rng, pool: rng.choice([0, 0, 1, rng.randrange(1, 1 << 9)]), lambda rng, pool: 30 + rng.randrange(9)],
         eax_mask=0,
         presets=lambda rng, pool, args: [(0x6c8, FAKE_VTABLE, 4), (0x6d0, WORLD_BASE + 0x2000, 4),
                                          (0x6dc, rng.randrange(4), 4)],
         globals=null_string_count, callees=LSO_CALLEES, virtuals={0xc: (3, {}, {"masks": {0: 0, 2: 0}})},
         virtual_effects={0xc: _lso_find_effect}, cover_until=0x0045702c,
         exempt_blocks=(0x00456564,)),  # the null check of the "" literal
]

# -- r20-part2: CLobbyManager::Update (lobby_manager_update.cpp).
# The manager at world 0: state +0xc 0..7, language +0xde0 -1..7, the id
# vector +0xde4 (fake vtable: find probed, writes a position; data
# +0xdec in world, count +0xdf8 0..3), selection +0xe00 -1 or 0..3, the
# pending id +0xf28, the option groups +0x6d0/+0x6dc. Every callee is
# probed, except the string vectors' constructor and destructors (they
# run); the other local containers' constructors zero them, the vector
# assignments give them 0..2 elements in world memory, the string makers
# write empty strings.
def _lu_zero(size):
    def effect(machine, ecx, args, h):
        machine.guest_write(ecx, bytes(size))
        return ecx
    return effect


def _lu_fill(size):
    def effect(machine, ecx, args, h):
        """An assignment: 0..2 elements of `size` bytes with the fake vtable."""
        data = struct.unpack("<I", machine.guest_read(ecx + 8, 4))[0]
        count = h % 3 if data else 0
        for i in range(count):
            machine.guest_write(data + size * i, struct.pack("<I", FAKE_VTABLE))
        machine.guest_write(ecx + 0x10, struct.pack("<II", count, count))
    return effect


def _lu_empty(machine, ecx, args, h):
    """A getter's result: an empty vector in the caller's temporary, its grow
    (+0x18) a mark by which the assignment records its source."""
    machine.guest_write(args[0], bytes(0x18) + struct.pack("<I", h & 0xffffffff))
    return args[0]


def _lu_source_mark(machine, ecx, args):
    return (machine.guest_read(args[0] + 0x18, 4),)


def _lu_string_at(index, offset=0):
    def effect(machine, ecx, args, h):
        target = (ecx if index is None else args[index]) + offset
        machine.guest_write(target, bytes(16))
        return ecx
    return effect


def _lu_keyed(size):
    """The keyed pairs' constructors: the key from *args[0], then zeros."""
    def effect(machine, ecx, args, h):
        machine.guest_write(ecx, machine.guest_read(args[0], 4) + bytes(size))
        return ecx
    return effect


def _lu_ids_assign(machine, ecx, args, h):
    machine.guest_write(ecx + 0x14, struct.pack("<I", h % 4))


def _lu_find_effect(machine, ecx, args, h):
    machine.guest_write(args[2], struct.pack("<I", (h >> 4) & 3))


def _lu_norm(value):
    return value if value >= WORLD_BASE else "stack"


LU_CALLEES = {
    0x005dc810: (0, "thiscall", "this", _lu_zero(12)),
    0x005da750: (0, "thiscall", "this", _lu_zero(0x11c)),
    0x005dd3d0: (1, "thiscall", "probe", _lu_empty, lambda m, ecx, a: (ecx,)),
    0x005dd4c0: (1, "thiscall", "probe", _lu_empty, lambda m, ecx, a: (ecx,)),
    0x0044e400: (1, "thiscall", "probe"),
    0x0044e3c0: (1, "thiscall", "probe", _lu_fill(0x11c), _lu_source_mark),
    0x0044e4c0: (1, "thiscall", "probe"),
    0x0044e480: (1, "thiscall", "probe", _lu_fill(0x20), _lu_source_mark),
    0x00409d50: (0, "thiscall", "probe"),
    0x004524c0: (2, "thiscall", "probe", None, lambda m, ecx, a: (ecx, a[1])),
    0x004373c0: (0, "thiscall", "probe"),
    0x005db550: (0, "thiscall", lambda h: WORLD_BASE + 0x5000 if h & 1 else WORLD_BASE + 0xde4),
    0x005db540: (0, "thiscall", lambda h: WORLD_BASE + 0x5100),
    0x00437fe0: (1, "thiscall", "probe"),
    0x00463ab0: (1, "thiscall", "probe", _lu_ids_assign),
    0x00428ee0: (1, "thiscall", lambda h: h & 3),
    0x0060bab0: (1, "thiscall", "probe"),
    0x0060bbe0: (1, "thiscall", "probe", None, lambda m, ecx, a: (ecx, m.guest_read(a[0], 4))),
    0x005dd6e0: (3, "thiscall", "probe", None, lambda m, ecx, a: (ecx, a[0])),
    0x00458060: (2, "thiscall", "this", _lu_keyed(16),
                 lambda m, ecx, a: (m.guest_read(a[0], 4),)),
    0x004582b0: (2, "thiscall", "this", _lu_keyed(0x1c), lambda m, ecx, a: (m.guest_read(a[0], 4),)),
    0x00408cc0: (3, "thiscall", "this", _lu_string_at(None), lambda m, ecx, a: (a[1], a[2])),
    0x00409c40: (1, "thiscall", "this", None, lambda m, ecx, a: ()),
    0x0044d600: (1, "thiscall", lambda h: h & 3),
    0x0044ddb0: (1, "thiscall", lambda h: h & 3),
    0x005db130: (1, "thiscall", "probe", _lu_string_at(0), lambda m, ecx, a: (ecx,)),
    0x0040a0e0: (1, "thiscall", "probe", None, lambda m, ecx, a: (a[0],)),
    0x00452120: (3, "thiscall", "probe", None, lambda m, ecx, a: (
        _lu_norm(a[0]), a[1], lobby_string_contents(m, a[2]))),
    0x005db590: (1, "thiscall", "this", None, lambda m, ecx, a: (a[0],)),
    0x005da3a0: (0, "thiscall", "probe"),
    0x005e3aa0: (0, "thiscall", "this", _ltm_entry),
    0x005da8a0: (8, "thiscall", "this", None, lambda m, ecx, a: (
        a[0], a[1], lobby_string_contents(m, a[2]), lobby_string_contents(m, a[3]), a[4], a[6], a[7])),
    0x00618250: (0, "thiscall", "probe"),
    0x00606ac0: (1, "thiscall", "probe", None, lambda m, ecx, a: (ecx,)),
    0x00451100: (0, "thiscall", "probe"),
    0x005dac50: (0, "thiscall", "probe"),
    0x00458ad0: (2, "thiscall", "probe"),
}


def _lu_world(rng, pool, args):
    return [(0x4, WORLD_BASE + 0x100, 4), (0xc, rng.choice([1, 1, 6, 6, 6, 2, 3, 4, 5, 0, 7]), 4),
            (0xde0, rng.choice([0, 1, 2, 6, 7, 3]), 4), (0xde4, FAKE_VTABLE, 4),
            (0xdec, WORLD_BASE + 0x6000, 4), (0xdf8, rng.randrange(4), 4),
            (0xe00, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, rng.randrange(4)]), 4),
            (0xf28, rng.choice([0xFFFFFFFF, rng.randrange(1 << 32)]), 4),
            (0x6d0, WORLD_BASE + 0x7000, 4), (0x6dc, rng.randrange(3), 4), (0xdd8, rng.randrange(3), 4)]


SPECS += [
    Spec("CLobbyManager_Update", 0x004532f0, "thiscall", [lambda rng, pool: rng.randrange(2)], eax_mask=0,
         presets=_lu_world, globals=null_string_count, callees=LU_CALLEES,
         virtuals={0x00: 1, 0xc: (3, {}, {"masks": {0: 0, 2: 0}})}, virtual_effects={0xc: _lu_find_effect},
         cover_until=0x0045411c,
         # the null checks of a theme name (only a negative language reaches
         # one: the original then reads its own frame) and of a literal
         exempt_blocks=(0x0045384e, 0x004539f0)),
]


# -- wip/b1-part3: small dialog functors whose starts Ghidra missed
# (dialog_small_functors.cpp). `this` at the world base; the vbptrs at +4
# and of the members (create-group +0x1ec / +0x470, the lobby's edits
# +0x2a60 / +0x4208 / +0x4298 / +0x4328) lead to vbtables at 0x7000 whose
# displacements put the elements at 0x8000 + 0x40 k (each with the fake
# vtable); the edit functor's sender is one of them or random. The map
# choice's tab, map name (a world text) and length are set; the launch
# dialog's shared data (+0xc4) at 0x800 with its state +8. Every callee is
# probed: GetSelection returns -1 in a quarter of the cases, PlayerIdForRow
# -1 in an eighth, the player-id getters 0 or 1 (equal half the time),
# GuiImagePointer a world pointer (its output argument, a stack local, and
# the CLocks' `this` are recorded as "stack"); SetFlag54's argument is
# compared by its low byte (the original's `sete dl` leaves the rest of
# EDX). The map OK's second copy of the string compare (behind the `je`
# on the constant "" pointer 0x7a7868, never null) is dead: exempt; the
# constant is sometimes made non-empty (sf_empty_text) to reach the
# compare's other branches.
SF_VBTABLE = 0x7000
SF_VBPTRS = (0x4, 0x1ec, 0x470, 0x2a60, 0x4208, 0x4298, 0x4328)


def sf_element(k):
    return 0x8000 + 0x40 * k


def sf_world(rng, pool, args):
    length = rng.choice([0, 0, rng.randrange(4)])
    name = 0 if length == 0 and rng.random() < 0.3 else WORLD_BASE + 0x9000  # null only when empty
    out = [(0xc4, WORLD_BASE + 0x800, 4), (0x808, rng.choice([4, 5, 4, 5, rng.randrange(8)]), 4),
           (0x2618, rng.choice([0, 0, rng.randrange(5)]), 4), (0x2630, name, 4), (0x2634, length, 4),
           (0x9000, sf_text(rng), 4)]
    for k, vb in enumerate(SF_VBPTRS):
        out += [(vb, WORLD_BASE + SF_VBTABLE + 8 * k, 4), (SF_VBTABLE + 8 * k + 4, sf_element(k) - vb, 4),
                (sf_element(k), FAKE_VTABLE, 4)]
    return out


def sf_text(rng):
    # Up to three characters of "AB" (little-endian dword).
    return sum(rng.choice((0x41, 0x42)) << (8 * i) for i in range(rng.randrange(4)))


def sf_empty_text(rng, pool, args):
    # The constant "" (0x7a7868) sometimes made non-empty, so that the map
    # OK's inlined compare reaches its byte and length branches (both
    # sides read it). Always written: globals keep what a case wrote.
    return [(0x7a7868, sf_text(rng) if rng.random() < 0.5 else 0, 4)]


def sf_sender(rng, pool):
    return rng.choice([WORLD_BASE + sf_element(k) for k in range(3, 7)] + [rng.getrandbits(32)])




SF_CALLEES = {
    0x004399d0: net_probe(1), 0x0043aa30: net_probe(1), 0x00417090: net_probe(2),
    0x005fac70: (2, "thiscall", lambda h: WORLD_BASE + 0xa000 + (h & 0xfc), None, lambda m, ecx, a: ("stack", a[1])),
    0x00416140: net_probe(2), 0x00427920: net_probe(1),
    0x0041f3a0: (0, "thiscall", lambda h: 0xFFFFFFFF if h & 3 == 0 else h & 0xff),
    0x00431900: net_probe(0, "thiscall", md_flag), 0x004672d0: net_probe(), 0x0060da00: net_probe(1),
    0x0060da20: net_probe(), 0x004916d0: (1, "thiscall", lambda h: 0xFFFFFFFF if h & 7 == 0 else h & 0xf),
    0x004351e0: net_probe(1), 0x0049f4d0: (0, "thiscall", lambda h: h & 1),
    0x00434cb0: (0, "thiscall", lambda h: h >> 8 & 1), 0x0049f600: net_probe(0, "thiscall", md_flag),
    0x0049f610: (1, "thiscall", "probe", None, lambda m, ecx, a: (a[0] & 0xFF,)),
}


def sf_spec(name, address, args, **kwargs):
    return Spec(name, address, "fastcall", [one_of(WORLD_BASE), anything, *args], presets=sf_world,
                callees=SF_CALLEES, **kwargs)


SPECS += [
    sf_spec("CLogonDialog_OnCancel", 0x00439f30, [anything]),
    sf_spec("CLogonStatusDialog_OnCancel", 0x0043ada0, [anything]),
    # The null check of the member +0x46c (`this` + 0x46c == 0) is never taken: its xor eax, eax is exempt.
    sf_spec("CCreateGroupDialog_OnThirdButton", 0x0043e770, [anything], exempt_blocks=(0x0043e7b6,)),
    sf_spec("CLobbyDialog_OnExitButton", 0x004427c0, [anything]),
    sf_spec("CLobbyDialog_OnEditActivated", 0x00443d10, [sf_sender]),
    sf_spec("CMapSelectDialog_OnCancel", 0x00482c10, [anything]),
    sf_spec("CMapSelectDialog_OnOk", 0x00482c30, [anything], globals=sf_empty_text,
            exempt_blocks=(0x00482c82, 0x00482c9a, 0x00482c9c)),
    sf_spec("CGameSetupDialog_OnCancel", 0x004882e0, [anything]),
    sf_spec("CGameLaunchDialog_OnHoverOn", 0x0048c530, [anything], eax_mask=0),
    sf_spec("CGameLaunchDialog_OnHoverOff", 0x0048c540, [anything], eax_mask=0),
    sf_spec("CGameLaunchDialog_OnReadyCell", 0x0048d930, [anything] * 3),
]


# -- wip/b1-part3: the main menu's LAN and Internet buttons
# (main_menu_network_buttons.cpp). The menu at world 0 (vbptr +4 ->
# vbtable at +0x6000, [1] = 0x40). Probed: HasDirectPlay, Byte39 and
# CheckSerialNumber (AL from the hash), TextAddress (null, a game text or
# ""), PostCommand and ShowMessageBox (the string by contents; it sometimes
# marks the buffer shared (count 1..3) or frozen, so that the inlined
# erase splits it). The string code, operator new / delete and memmove run
# as they are. Dead blocks, exempt: s1's inline release can't delete (the
# message and the copy share its buffer, count >= 1), the erase's _Grow
# (length - n, false) gets length 0 and never returns true, and the final
# release never sees a shared buffer (the erase split it or it is frozen).
def mn_world(rng, pool, args):
    return [(4, WORLD_BASE + 0x6000, 4), (0x6004, 0x40, 4)]


def _mn_show(machine, ecx, args, h):
    ptr = int.from_bytes(machine.guest_read(args[0] + 4, 4), "little")
    if ptr and h % 3 == 0:
        machine.guest_write(ptr - 1, bytes([0xff if (h >> 4) % 4 == 0 else 1 + (h >> 8) % 3]))


MN_CALLEES = {
    0x004120e0: (0, "thiscall", lambda h: h & 0x101),
    0x00412100: (0, "thiscall", lambda h: (h >> 1) & 0x101),
    0x00476920: (0, "thiscall", lambda h: (h >> 2) & 0x101 | 0x700),
    0x005faaa0: (2, "thiscall", lambda h: (0, 0x0069a490, 0x007a7868)[h % 3]),
    0x00496d50: (2, "thiscall", "probe", _mn_show, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x00416140: (2, "thiscall", "probe"),
}

SPECS += [
    Spec("CMainMenu_OnLanButton", 0x00475e70, "thiscall", [anything], presets=mn_world,
         globals=null_string_count, callees=MN_CALLEES, exempt_blocks=(0x00475fa0, 0x0047604d, 0x00476071)),
    Spec("CMainMenu_OnInternetButton", 0x004760b0, "thiscall", [anything], presets=mn_world,
         globals=null_string_count, callees=MN_CALLEES, exempt_blocks=(0x00476252, 0x00476389), eax_mask=0),
]


# -- wip/b1-part3: CGameLaunchDialog::OnTeamCell (game_launch_team_cell.cpp).
# The dialog at world 0, its shared data (+0xc4) at +0x800 with the state
# +8 4, 5 or random. Probed: the settings flags (FirstSetupHasParty mostly
# set, IsHost / IsSavegame / Option2A set a quarter of the time), the lock,
# TextAddress (null, a game text or ""), ShowMessageBox (the string by
# contents), PlayerIdForRow (-1 an eighth of the time), the setups (world
# pointers), the teams (0 or 1), SetFlag54 and RequestParty. The string
# code, operator new / delete run as they are.
def tc_world(rng, pool, args):
    return [(0xc4, WORLD_BASE + 0x800, 4), (0x808, rng.choice([4, 5, 4, 5, rng.randrange(8)]), 4)]


def _tc_rare(h):
    return (h & 0xFFFFFF00) | (1 if (h >> 8) & 3 == 0 else 0)


TC_CALLEES = {
    0x00431900: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (0 if (h >> 8) % 6 == 0 else 1)),
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x004318a0: (0, "thiscall", _tc_rare), 0x004373c0: (0, "thiscall", _tc_rare),
    0x00435aa0: (0, "thiscall", _tc_rare),
    0x005faaa0: (2, "thiscall", lambda h: (0, 0x0069a490, 0x007a7868)[h % 3]),
    0x00496d50: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x004916d0: (1, "thiscall", lambda h: 0xFFFFFFFF if h & 7 == 0 else h & 0xf),
    0x00434cb0: net_probe(),
    0x004351e0: (1, "thiscall", lambda h: WORLD_BASE + 0xa000 + (h & 0xfc)),
    0x00435390: (1, "thiscall", lambda h: WORLD_BASE + 0xa000 + (h & 0xfc)),
    0x0049f590: (0, "thiscall", lambda h: h & 1),
    0x0049f610: net_probe(1), 0x0049f5a0: net_probe(1),
}

SPECS += [
    Spec("CGameLaunchDialog_OnTeamCell", 0x0048d9e0, "thiscall", [anything] * 3, presets=tc_world,
         globals=null_string_count, callees=TC_CALLEES, eax_mask=0),
]


# -- wip/b1-part3: CLobbyDialog::OnClosePrivateChat (dialog_small_functors.cpp).
# As the small functors above, plus the vbptrs of the three chat buttons
# (+0x43b8 / +0x4438 / +0x44b8) leading to elements at 0x8000 + 0x40 k
# (k = 7..9), the partner ids +0x5e70.. (-1 a quarter of the time) and the
# shared data (+0xc8) at 0x800 (its client +0x160 random). The sender is
# one of the three buttons; another sender reaches the assert, which
# throws: its block is exempt, as is the third member's null check
# (`this` + 0x44b4 == 0: xor eax, eax). CPrivateChat(id), ~CPrivateChat and
# ClosePrivateChat are probed (the local chat recorded as "stack").
CC_VBPTRS = (0x43b8, 0x4438, 0x44b8)


def cc_world(rng, pool, args):
    out = sf_world(rng, pool, args) + [(0xc8, WORLD_BASE + 0x800, 4), (0x960, rng.getrandbits(32), 4)]
    for k, vb in enumerate(CC_VBPTRS, start=7):
        out += [(vb, WORLD_BASE + SF_VBTABLE + 8 * k, 4), (SF_VBTABLE + 8 * k + 4, sf_element(k) - vb, 4),
                (sf_element(k), FAKE_VTABLE, 4)]
    out += [(0x5e70 + 4 * i, 0xFFFFFFFF if rng.random() < 0.25 else rng.randrange(100), 4) for i in range(3)]
    return out


def cc_sender(rng, pool):
    return WORLD_BASE + sf_element(rng.choice((7, 8, 9)))


CC_CALLEES = dict(SF_CALLEES)
CC_CALLEES.update({
    0x005dc5f0: (1, "thiscall", "probe", None, lambda m, ecx, a: ("stack", a[0])),
    0x005dc6f0: (0, "thiscall", "probe", None, lambda m, ecx, a: ("stack",)),
    0x005dd6d0: (1, "thiscall", "probe", None, lambda m, ecx, a: ("stack",)),
})

SPECS += [
    Spec("CLobbyDialog_OnClosePrivateChat", 0x00445bf0, "fastcall", [one_of(WORLD_BASE), anything, cc_sender],
         presets=cc_world, callees=CC_CALLEES, exempt_blocks=(0x00445c8c, 0x00445c6c), eax_mask=0),
]


# -- b2-part1: CMapSelectDialog::OnTabButton (map_select_tab_button.cpp).
# The dialog at world 0: the tabs' vbptrs (+0x160, +0x1f4, +0x288, +0xcc,
# +0x320) lead to vbtables at 0x7000 + 8k whose displacements put the
# elements at 0x8000 + 0x40 k; the sender one of them or random. The guard
# byte +0x263c set an eighth of the time; the directory string +0x261c
# empty or a world string ("ab", reference count random). The four
# directory globals (g_mapDir*, unconstructed in the image) are set to
# world strings ("Single" ... ) with reference counts 0, 1, 0xfd or 0xfe,
# so that the inlined assign's sharing, frozen and copying branches run.
# UpdateMapTypeTabs, FillMapList and OpenSelectedMap are probed. Exempt:
# the controls' null checks (`this` + offset == 0: xor eax, eax) and the
# inlined assigns' self-assignment branches (the dialog's string is never
# a global), all dead; in each inlined assign also the npos-below-length
# clamp and the three null-buffer substitutions (a global with characters
# has a buffer; an empty one takes the _Grow(0) branch first).
P1T_TABS = (0x15c, 0x1f0, 0x284, 0xc8, 0x318)
P1T_DIRS = ((0x007a9688, b"Single"), (0x007a9678, b"Multi"), (0x007a9668, b"User"), (0x007a9658, b"Save/Multi"))


def p1t_world(rng, pool, args):
    out = [(0x263c, rng.getrandbits(8) | 1 if rng.random() < 0.125 else 0, 1)]
    for k, tab in enumerate(P1T_TABS):
        vb = tab + 4
        out += [(vb, WORLD_BASE + SF_VBTABLE + 8 * k, 4), (SF_VBTABLE + 8 * k + 4, sf_element(k) - vb, 4)]
    if rng.random() < 0.3:
        out += [(0x261c + 4 * i, 0, 4) for i in range(4)]
    else:
        out += [(0x9000, 0x00626100 | rng.choice([0, 1, 0xfe, 0xff]), 4),
                (0x261c, 0, 4), (0x2620, WORLD_BASE + 0x9001, 4), (0x2624, 2, 4), (0x2628, 2, 4)]
    return out


def p1t_globals(rng, pool, args):
    out = []
    for k, (address, text) in enumerate(P1T_DIRS):
        buffer = 0x9100 + 0x20 * k
        if rng.random() < 0.15:
            out += [(address + 4 * i, 0, 4) for i in range(4)]
            continue
        out += [(address, 0, 4), (address + 4, WORLD_BASE + buffer + 1, 4), (address + 8, len(text), 4),
                (address + 12, len(text), 4)]
    return out


def p1t_buffers(rng, pool, args):
    out = []
    for k, (address, text) in enumerate(P1T_DIRS):
        data = bytes([rng.choice([0, 1, 0xfd, 0xfe])]) + text + b"\0"
        out += [(0x9100 + 0x20 * k + i, data[i], 1) for i in range(len(data))]
    return out


def p1t_sender(rng, pool):
    return rng.choice([WORLD_BASE + sf_element(k) for k in range(5)] + [rng.getrandbits(32)])


P1T_CALLEES = {0x00482d00: net_probe(), 0x004821a0: net_probe(), 0x00483760: net_probe()}

SPECS += [
    Spec("CMapSelectDialog_OnTabButton", 0x00482fb0, "thiscall", [p1t_sender],
         presets=lambda rng, pool, args: p1t_world(rng, pool, args) + p1t_buffers(rng, pool, args),
         globals=p1t_globals, callees=P1T_CALLEES, eax_mask=0xFF,
         exempt_blocks=(0x00483023, 0x00483137, 0x0048324b, 0x00483060, 0x00483174, 0x004832c5,
                        0x00483056, 0x00483094, 0x004830b1, 0x004830fa, 0x0048316a, 0x004831a8, 0x004831c5,
                        0x0048320e, 0x004832bb, 0x004832ef, 0x0048330c, 0x00483348)),
]


# -- b2-part1: CMapSelectDialog::OnMapSelected (map_select_map_selected.cpp).
# The dialog at world 0: the map name vector (+0x257c) with its buffer
# (+0x2584) at 0x2800, four 16-byte strings each empty or "ab" (a world
# buffer with reference count 0, 1 or 0xfe); the map name +0x262c empty or
# "cd". The index -1 a third of the time, else 0..3 or random; IndexCheck
# probed (returns the index modulo 4). OpenSelectedMap returns 0..3;
# TextAddress null, a game text or ""; ShowMessageBox records the text.
# Exempt: the second branch of each `je` on the constant "" (0x7a7868,
# never null): its direct assign_cstr_n blocks.
def p1m_world(rng, pool, args):
    out = [(0x2584, WORLD_BASE + 0x2800, 4)]
    for k in range(4):
        if rng.random() < 0.25:
            out += [(0x2800 + 16 * k + 4 * i, 0, 4) for i in range(4)]
        else:
            buffer = 0x2900 + 0x10 * k
            out += [(buffer, 0x00626100 | rng.choice([0, 1, 0xfe]), 4), (0x2800 + 16 * k, 0, 4),
                    (0x2804 + 16 * k, WORLD_BASE + buffer + 1, 4), (0x2808 + 16 * k, 2, 4),
                    (0x280c + 16 * k, 2, 4)]
    if rng.random() < 0.3:
        out += [(0x262c + 4 * i, 0, 4) for i in range(4)]
    else:
        out += [(0x2a00, 0x00646300 | rng.choice([0, 1, 0xfe]), 4), (0x262c, 0, 4),
                (0x2630, WORLD_BASE + 0x2a01, 4), (0x2634, 2, 4), (0x2638, 2, 4)]
    return out


def p1m_index(rng, pool):
    return rng.choice([0xFFFFFFFF, 0xFFFFFFFF, rng.randrange(4), rng.getrandbits(32)])


def p1_share(index):
    # The probe keeps a reference now and then: the string's buffer gets the
    # reference count 1 or 2 (or frozen), so that the inlined releases take
    # their decrementing branches.
    def effect(machine, ecx, args, h):
        ptr = struct.unpack("<I", machine.guest_read(args[index] + 4, 4))[0]
        if ptr and h % 3 == 0:
            machine.guest_write(ptr - 1, bytes([(1, 2, 0xff)[(h >> 2) % 3]]))
    return effect


P1_TEXT_ADDRESS = (2, "thiscall", lambda h: (0, 0x0069a490, 0x007a7868)[h % 3])
P1_MESSAGE_BOX = (2, "thiscall", "probe", p1_share(0), lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1]))

P1M_CALLEES = {
    0x00428c80: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0] % 4),
    0x00483760: (0, "thiscall", lambda h: h % 4),
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00496d50: P1_MESSAGE_BOX,
}

SPECS += [
    Spec("CMapSelectDialog_OnMapSelected", 0x004833a0, "thiscall", [anything, p1m_index], presets=p1m_world,
         globals=null_string_count, callees=P1M_CALLEES,
         exempt_blocks=(0x0048343a, 0x004835e6, 0x00483728, 0x0048372f), eax_mask=0),
]


# -- b2-part1: CConnectionDialog::OnSearchGames / OnNewGame
# (connection_search_new_game.cpp). The dialog at world 0, its shared data
# (+0xc0) at 0x800 (busy byte +0x14 set a fifth of the time, net state +0xc
# 1 or 0..3, the game name string +0x13c empty); the dialog's vbptr +4
# leads to a vbtable at 0x7000 putting its element at 0x8000. Probed:
# GetSelection (-1 a quarter of the time), GetText (p1_get_text: an empty
# text or "hi" / "x" in a world buffer, reference count 0, 1 or 0xff;
# a different buffer per call), RequestOpenConnection, the player name
# setter 0x412130 (texts by contents), TextAddress, ShowMessageBox, the
# lock and PostCommand. compare_cstr and the string code run. Exempt: the
# second branch of the `je` on the constant "" (never null).
def p1_get_text(machine, ecx, args, h):
    if h % 4 == 0:
        machine.guest_write(args[0], bytes(16))
        return args[0]
    buffer = WORLD_BASE + 0x3000 + 0x10 * ((h >> 4) & 7)
    text = (b"hi", b"x")[(h >> 8) & 1]
    machine.guest_write(buffer, bytes([(0, 1, 0xff)[(h >> 9) % 3]]) + text + b"\0")
    machine.guest_write(args[0], struct.pack("<IIII", 0, buffer + 1, len(text), len(text)))
    return args[0]


def p1c_world(rng, pool, args):
    return [(0xc0, WORLD_BASE + 0x800, 4), (0x814, 1 if rng.random() < 0.2 else 0, 1),
            (0x80c, rng.choice([1, 1, rng.randrange(4)]), 4)] + [(0x93c + 4 * i, 0, 4) for i in range(4)] + \
           [(4, WORLD_BASE + SF_VBTABLE, 4), (SF_VBTABLE + 4, sf_element(0) - 4, 4)]


P1_STRING_ARG = lambda index: (lambda m, ecx, a: (lobby_string_contents(m, a[index]),))  # noqa: E731

P1C_CALLEES = {
    0x0041f3a0: (0, "thiscall", lambda h: 0xFFFFFFFF if h & 3 == 0 else h & 0xff),
    0x00418a10: (1, "thiscall", "probe", p1_get_text, lambda m, ecx, a: ()),
    0x00467390: (2, "thiscall", "probe", p1_share(1), lambda m, ecx, a: (a[0], lobby_string_contents(m, a[1]))),
    0x00412130: (1, "thiscall", "probe", None, P1_STRING_ARG(0)),
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00496d50: P1_MESSAGE_BOX,
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x00416140: net_probe(2),
}

SPECS += [
    # Exempt also: the inlined releases' count decrements (erase(0, npos)
    # split a shared buffer before: the count is 0 or frozen there).
    Spec("CConnectionDialog_OnSearchGames", 0x0047df70, "thiscall", [anything], presets=p1c_world,
         globals=null_string_count, callees=P1C_CALLEES, exempt_blocks=(0x0047e0b1, 0x0047e235), eax_mask=0),
    Spec("CConnectionDialog_OnNewGame", 0x0047efd0, "thiscall", [anything], presets=p1c_world,
         globals=null_string_count, callees=P1C_CALLEES, exempt_blocks=(0x0047f1f4,), eax_mask=0),
]


# -- b2-part1: CLogonDialog::OnPoll (lobby_logon_poll.cpp). The dialog at
# world 0: the request flags +0xcc / +0xcd (0, 1 or random each), the
# shared data (+0xc0) at 0x800 (its flag +0x15c 0 or 1, its name string
# +0x13c empty), the vbptrs of the log-on button (+0x2e0) and of the
# dialog (+4) leading to elements at 0x8000 / 0x8040. Probed:
# TextAddress, ShowMessageBox (answers 0..2; keeps a reference now and
# then), LogOn, the lock, GetText (p1_get_text) and PostCommand. EAX by its
# low byte: without +0xcd the original leaves the rest of EAX from its
# last call. Exempt: the null checks of the button's and the dialog's
# addresses (dead), the inlined erases' npos-below-length clamps and their
# _Eos after _Grow (erase(0, npos) leaves length 0: _Grow(0) is false).
def p1p_world(rng, pool, args):
    flag = lambda: rng.choice([0, 1, rng.getrandbits(8)])  # noqa: E731
    return [(0xcc, flag(), 1), (0xcd, flag(), 1), (0xc0, WORLD_BASE + 0x800, 4),
            (0x95c, rng.choice([0, 1]), 1)] + [(0x93c + 4 * i, 0, 4) for i in range(4)] + \
           [(0x2e0, WORLD_BASE + SF_VBTABLE, 4), (SF_VBTABLE + 4, sf_element(0) - 0x2e0, 4),
            (4, WORLD_BASE + SF_VBTABLE + 8, 4), (SF_VBTABLE + 12, sf_element(1) - 4, 4)]


P1P_CALLEES = {
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00496d50: (2, "thiscall", lambda h: h % 3, p1_share(0),
                 lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x0043a130: net_probe(1),
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x00418a10: (1, "thiscall", "probe", p1_get_text, lambda m, ecx, a: ()),
    0x00416140: net_probe(2),
}

SPECS += [
    Spec("CLogonDialog_OnPoll", 0x00439c20, "thiscall", [anything], presets=p1p_world, globals=null_string_count,
         callees=P1P_CALLEES, eax_mask=0, exempt_blocks=(0x00439daa, 0x00439eed, 0x00439d4e, 0x00439e7d,
                                                               0x00439d7e, 0x00439ea9)),
]


# -- b2-part1: CGameLaunchDialog::OnRaceButton (game_launch_race_button.cpp).
# The dialog at world 0: +0xcc (no state check) zero two thirds of the
# time, its shared data (+0xc4) at 0x800 with the state +8 4, 5 or random;
# the race buttons' vbptrs (+0x690, +0x710, +0x790, +0x810, +0x890) lead
# to elements at 0x8000 + 0x40 k; the sender one of them or random.
# Probed: FirstSetupHasParty (false a sixth of the time), the lock,
# LocalPlayerId, PlayerSetupById (world pointers), the setup's byte +0x68
# getter (AL 0 or 1), SetRequestedRace, GetMemberDword64, TextAddress and
# ShowMessageBox (keeps a reference now and then). EAX in full but where
# FirstSetupHasParty's AL decides (its own EAX returned: probed in full).
# Exempt: the buttons' null checks (dead); the text temporary's inlined
# release by delete (the message shares its buffer: the count is 1 there,
# or the text is empty and has none); the _Eos after _Grow and the count
# decrement of the message's inlined release (erase(0, npos) leaves
# length 0 and an unshared buffer).
P1R_BUTTONS = (0x68c, 0x70c, 0x78c, 0x80c, 0x88c)


def p1r_world(rng, pool, args):
    out = [(0xcc, 0 if rng.random() < 0.67 else rng.getrandbits(8) | 1, 1), (0xc4, WORLD_BASE + 0x800, 4),
           (0x808, rng.choice([4, 5, 4, 5, rng.randrange(8)]), 4)]
    for k, control in enumerate(P1R_BUTTONS):
        vb = control + 4
        out += [(vb, WORLD_BASE + SF_VBTABLE + 8 * k, 4), (SF_VBTABLE + 8 * k + 4, sf_element(k) - vb, 4)]
    return out


def p1r_sender(rng, pool):
    return rng.choice([WORLD_BASE + sf_element(k) for k in range(5)] * 2 + [rng.getrandbits(32)])


P1R_CALLEES = {
    0x00431900: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (0 if (h >> 8) % 6 == 0 else 1)),
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x00434cb0: net_probe(),
    0x00435390: (1, "thiscall", lambda h: WORLD_BASE + 0xa000 + (h & 0xfc)),
    0x0049f580: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | ((h >> 8) & 1)),
    0x0049f550: net_probe(1), 0x0049f510: net_probe(),
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00496d50: P1_MESSAGE_BOX,
}

SPECS += [
    Spec("CGameLaunchDialog_OnRaceButton", 0x0048ddf0, "thiscall", [p1r_sender], presets=p1r_world,
         globals=null_string_count, callees=P1R_CALLEES,
         exempt_blocks=(0x0048de78, 0x0048dea8, 0x0048def3, 0x0048e05e, 0x0048e10e, 0x0048e139), eax_mask=0),
]


# -- b2-part1: CLobbyDialog::OnMoveSelectionButton
# (lobby_dialog_move_selection.cpp). The dialog at world 0: the three move
# buttons' vbptrs (+0x5c24, +0x5b90, +0x5cb8) lead to elements at 0x8000 +
# 0x40 k; the sender one of them, or another address (the assert 0x6119b0
# is probed as a throw); the allowed moves +0x5e34 random 0..7; the shared
# data (+0xc8) at 0x800. Probed: the lock, MoveSelection, TextAddress,
# ShowMessageBox. Exempt: the buttons' null checks, and as in OnRaceButton
# the text temporary's release by delete, the _Eos after _Grow and the
# message release's count decrement.
P1S_BUTTONS = (0x5c20, 0x5b8c, 0x5cb4)


def p1s_world(rng, pool, args):
    out = [(0x5e34, rng.randrange(8), 4), (0xc8, WORLD_BASE + 0x800, 4)]
    for k, control in enumerate(P1S_BUTTONS):
        vb = control + 4
        out += [(vb, WORLD_BASE + SF_VBTABLE + 8 * k, 4), (SF_VBTABLE + 8 * k + 4, sf_element(k) - vb, 4)]
    return out


def p1s_sender(rng, pool):
    return rng.choice([WORLD_BASE + sf_element(k) for k in range(3)] * 3 + [WORLD_BASE + 0x30])


P1S_CALLEES = {
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x00457330: net_probe(1),
    0x006119b0: (1, "thiscall", "throw"),
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00496d50: P1_MESSAGE_BOX,
}

SPECS += [
    Spec("CLobbyDialog_OnMoveSelectionButton", 0x00445f90, "thiscall", [p1s_sender], presets=p1s_world,
         globals=null_string_count, callees=P1S_CALLEES,
         exempt_blocks=(0x00446007, 0x00446160, 0x0044620d, 0x0044622e), eax_mask=0),
]


# -- b2-part1: CLobbyDialog::OnChatPlayerSelected
# (lobby_dialog_chat_selected.cpp). The dialog at world 0: the player
# vector's buffer (+0x5e04) at 0x2800; the chat edit's vbptr (+0x2a60)
# leads to an element at 0x8000 with the fake vtable (slot 0xc recorded).
# The index -1 a quarter of the time. Probed: the index check (returns
# the index modulo 4), GetName (p1_get_text), SetText (by contents),
# SelectLine. The concatenations and the string code run.
def p1cs_world(rng, pool, args):
    return [(0x5e04, WORLD_BASE + 0x2800, 4), (0x2a60, WORLD_BASE + SF_VBTABLE, 4),
            (SF_VBTABLE + 4, sf_element(0) - 0x2a60, 4), (sf_element(0), FAKE_VTABLE, 4)]


def p1_index(rng, pool):
    return rng.choice([0xFFFFFFFF, rng.randrange(4), rng.randrange(4), rng.getrandbits(32)])


P1CS_CALLEES = {
    0x0044d200: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0] % 4),
    0x005da3b0: (1, "thiscall", "probe", p1_get_text, lambda m, ecx, a: ()),
    0x00418b40: (1, "thiscall", "probe", p1_share(0), P1_STRING_ARG(0)),
    0x00425090: net_probe(2),
}

SPECS += [
    Spec("CLobbyDialog_OnChatPlayerSelected", 0x004447a0, "thiscall", [anything, p1_index], presets=p1cs_world,
         globals=null_string_count, callees=P1CS_CALLEES, virtuals={0xc: 1},
         # the inlined erases' _Eos after _Grow (length 0 there: _Grow(0) is false)
         exempt_blocks=(0x0044487d, 0x004448de, 0x00444942)),
]


# -- b2-part1: CLobbyDialog::OnChatPlayerSelection
# (lobby_dialog_chat_selection.cpp). The dialog at world 0: the player
# vector (+0x5dfc) with the fake vtable (slot 0xc, the find, recorded
# without its stack pointers; its effect writes an index 0..3), its
# buffer (+0x5e04) at 0x2800 (entries' ids lazily random), length (+0x5e10)
# 0..4; the selected id +0x5e48 -1 or random. The index -1, 0..5 or random.
# Probed: CPlayer(id) (returns `this`), ~CPlayer, the error hook. Exempt:
# the inlined index check's empty-vector branch (dead: an empty vector
# returns before it).
def p1sel_world(rng, pool, args):
    return [(0x5dfc, FAKE_VTABLE, 4), (0x5e04, WORLD_BASE + 0x2800, 4), (0x5e10, rng.choice([0, 1, 2, 4]), 4),
            (0x5e48, rng.choice([0xFFFFFFFF, rng.getrandbits(32)]), 4)]


def p1sel_find(machine, ecx, args, h):
    machine.guest_write(args[2], struct.pack("<I", (h >> 4) & 3))


SPECS += [
    Spec("CLobbyDialog_OnChatPlayerSelection", 0x004449a0, "thiscall",
         [anything, lambda rng, pool: rng.choice([0xFFFFFFFF, rng.randrange(6), rng.getrandbits(32)])],
         presets=p1sel_world, virtuals={0xc: (3, {}, {"masks": {0: 0, 2: 0}})},
         virtual_effects={0xc: p1sel_find},
         callees={0x005d9ec0: (1, "thiscall", "this"), 0x005da200: net_probe(), 0x0059f200: net_probe()},
         exempt_blocks=(0x004449ed, 0x00444a07, 0x00444a13, 0x00444a18, 0x00444a1b, 0x00444a27), eax_mask=0),
]


# -- b2-part1: CLobbyDialog::OnPrivateChatInvite
# (lobby_dialog_chat_invite.cpp). The dialog at world 0: the request
# vector (+0x5e80; buffer +0x5e88 at 0x2c00, 12-byte records lazily
# random; filled = length 0..4), the player vector (+0x5dfc: the fake
# vtable, find slot 0xc as in OnChatPlayerSelection; buffer at 0x2800,
# length 0..4), the shared data (+0xc8) at 0x800. Probed: both index
# checks (the request's returns its argument, the player's the index
# modulo 4), CPlayer(id) / ~CPlayer, GetName (p1_get_text), ShowMessageBox
# (answers 0..2, keeps a reference now and then), the lock,
# CPrivateChat(id) / ~CPrivateChat (a frame object: "stack"),
# AnswerPrivateChat (the answer by its low byte: the original's `sete dl`
# leaves the rest of EDX) and OpenPrivateChat; the error hook. The
# concatenation and the string code run. EAX not compared: the final
# _Tidy(true) leaves the message's frame address when it has no buffer.
def p1inv_world(rng, pool, args):
    requests = rng.choice([0, 1, 2, 4])
    return [(0x5e88, WORLD_BASE + 0x2c00, 4), (0x5e8c, requests, 4), (0x5e90, requests, 4), (0x5e94, requests, 4),
            (0x5dfc, FAKE_VTABLE, 4), (0x5e04, WORLD_BASE + 0x2800, 4), (0x5e10, rng.choice([0, 1, 2, 4]), 4),
            (0xc8, WORLD_BASE + 0x800, 4)]


def _p1_stack(value):
    return "stack" if 0x00200000 <= value < 0x00300000 else value  # emu.STACK_BASE, STACK_SIZE


P1INV_CALLEES = {
    0x0044df60: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0]),
    0x0044d200: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0] % 4),
    0x005d9ec0: (1, "thiscall", "this"), 0x005da200: net_probe(),
    0x005da3b0: (1, "thiscall", "probe", p1_get_text, lambda m, ecx, a: ()),
    0x00496d50: (2, "thiscall", lambda h: h % 3, p1_share(0),
                 lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x005dc5f0: (1, "thiscall", "this"), 0x005dc6f0: net_probe(),
    0x005dd670: (2, "thiscall", "probe", None, lambda m, ecx, a: (_p1_stack(a[0]), a[1] & 0xFF)),
    0x0044aba0: net_probe(2),
    0x0059f200: net_probe(),
}

SPECS += [
    Spec("CLobbyDialog_OnPrivateChatInvite", 0x004453d0, "thiscall", [anything], presets=p1inv_world,
         globals=null_string_count, callees=P1INV_CALLEES, eax_mask=0,
         # Exempt: the inline removal's empty-vector branch (an empty vector
         # returned at the start), the temporary's release after erase
         # (unshared there: count 0) and the _Eos after _Grow(0).
         exempt_blocks=(0x00445456, 0x0044558a, 0x0044558e, 0x004456ce),
         virtuals={0xc: (3, {}, {"masks": {0: 0, 2: 0}})}, virtual_effects={0xc: p1sel_find}),
]


# -- b2-part1: CLobbyDialog::OnRoomListCell / OnGroupListCell
# (lobby_dialog_list_cells.cpp). The dialog at world 0: the group vector
# (+0x5d8c rooms / +0x5de0 groups) with the fake vtable (slot 4, the
# "length changed" notification, recorded), its buffer at 0x2800, capacity
# 0..4, filled and length 0..capacity, step 0..3; the shared data (+0xc8)
# at 0x800. The index -1, 0..5 or random. Probed: the lock, bare_resize
# (AL 0 or 1), JoinStateGroup (kind, group, the string by contents), the
# error hook. EAX not compared: for the index -1 the original returns the
# SEH chain head its prologue loaded (ours -1); otherwise ~CLock's. The
# constant "" (0x7a7868) is made non-empty now and then (sf_empty_text) so
# that the string has a buffer to release; JoinStateGroup keeps a
# reference now and then. Exempt: the empty vector's length clamp (the
# length is 0 there) and the _Eos after _Grow(0) (erase(0, npos) leaves
# length 0).
def p1lc_world(vector):
    def presets(rng, pool, args):
        capacity = rng.choice([0, 0, 1, 2, 4])
        length = rng.randrange(capacity + 1)
        return [(vector, FAKE_VTABLE, 4), (vector + 8, WORLD_BASE + 0x2800, 4), (vector + 0xc, capacity, 4),
                (vector + 0x10, rng.randrange(capacity + 1), 4), (vector + 0x14, length, 4),
                (vector + 0x18, rng.randrange(4), 4), (0xc8, WORLD_BASE + 0x800, 4)]
    return presets


P1LC_CALLEES = {
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x0044d4e0: (1, "thiscall", lambda h: (h >> 8) & 1),
    0x00452160: (3, "thiscall", "probe", p1_share(2), lambda m, ecx, a: (a[0], a[1], lobby_string_contents(m, a[2]))),
    0x0059f200: net_probe(),
}


def p1lc_spec(name, address, vector, exempt):
    return Spec(name, address, "thiscall",
                [anything, lambda rng, pool: rng.choice([0xFFFFFFFF, rng.randrange(6), rng.getrandbits(32)])],
                presets=p1lc_world(vector),
                globals=lambda rng, pool, args: null_string_count(rng, pool, args) + sf_empty_text(rng, pool, args),
                callees=P1LC_CALLEES, eax_mask=0, virtuals={0x4: 1}, exempt_blocks=exempt)


SPECS += [
    p1lc_spec("CLobbyDialog_OnRoomListCell", 0x00442a30, 0x5d8c, (0x00442b77, 0x00442c46)),
    p1lc_spec("CLobbyDialog_OnGroupListCell", 0x00445d30, 0x5de0, (0x00445e77, 0x00445f46)),
]


# -- b2-part1: CLobbyDialog::OnChatPlayerCell
# (lobby_dialog_chat_player_cell.cpp). As OnChatPlayerSelected (the player
# vector's buffer at 0x2800, the edit's vbptr to an element with the fake
# vtable); GetText returns one of the chat commands the handler looks for
# ("/whisper ", "/W ", "/msg ", in either case, also too short) or a plain
# text, in a world buffer (reference count 0, 1 or 0xff). Probed: the
# index check, GetName (p1_get_text), GetText, SetText (by contents; keeps
# a reference now and then), SelectLine, Lobby_ToUpperCopy (modelled: the
# CRT's toupper reaches HeapReAlloc). The concatenations, comparisons and
# the string code run.
P1CELL_TEXTS = (b"", b"hi", b"/whisper x", b"/WHISPER ab", b"/W ab", b"/w", b"/msg yo", b"/MSG ", b"/whispe")


def p1cell_get_text(machine, ecx, args, h):
    text = P1CELL_TEXTS[h % len(P1CELL_TEXTS)]
    if not text:
        machine.guest_write(args[0], bytes(16))
        return args[0]
    buffer = WORLD_BASE + 0x3200 + 0x20 * ((h >> 8) & 7)
    machine.guest_write(buffer, bytes([(0, 1, 0xff)[(h >> 12) % 3]]) + text + b"\0")
    machine.guest_write(args[0], struct.pack("<IIII", 0, buffer + 1, len(text), len(text)))
    return args[0]


def p1cell_upper(machine, ecx, args, h):
    # Lobby_ToUpperCopy (ECX: the source; result): the CRT's upper-casing
    # reaches HeapReAlloc, so it is modelled: an upper-cased copy in a world
    # buffer (reference count 0).
    length, data = lobby_string_contents(machine, ecx)
    if not data:
        machine.guest_write(args[0], bytes(16))
        return args[0]
    buffer = WORLD_BASE + 0x3400 + 0x20 * ((h >> 8) & 7)
    machine.guest_write(buffer, b"\0" + bytes(data).upper() + b"\0")
    machine.guest_write(args[0], struct.pack("<IIII", 0, buffer + 1, length, length))
    return args[0]


P1CELL_CALLEES = dict(P1CS_CALLEES)
P1CELL_CALLEES[0x00418a10] = (1, "thiscall", "probe", p1cell_get_text, lambda m, ecx, a: ())
P1CELL_CALLEES[0x00444580] = (1, "thiscall", "probe", p1cell_upper, lambda m, ecx, a: (lobby_string_contents(m, ecx),))

SPECS += [
    Spec("CLobbyDialog_OnChatPlayerCell", 0x004440d0, "thiscall", [anything, p1_index], presets=p1cs_world,
         globals=null_string_count, callees=P1CELL_CALLEES, virtuals={0xc: 1},
         exempt_blocks=(0x0044426a,)),  # the null check of the literal "/WHISPER " (dead)
]


# -- b2-part1: CGameSetupDialog::OnTeamCountChanged (game_setup_team_count.cpp).
# The dialog at world 0: the updating flag +0x3250 (set a sixth of the
# time), the team count +0x31c8 0..5, the first new team +0x31cc -3..5,
# the default values +0x31d0 / +0x31d4 random; the per-team vectors A
# (+0x31e8) and B (+0x3204) with the fake vtable (slot 4, "length
# changed", recorded), buffers at 0x9000 / 0x9100, capacity 0..5, filled
# and length up to it (filled sometimes huge), step 0..3; B now and then
# with a "negative" length equal to its capacity and no step. PtrVector's
# resize and insertAt run (operator new fails a tenth of the time).
# Probed: ReadControls, UpdateGameTypeOptions, UpdateControls, the error
# hook. EAX by its low byte: with the flag set the original returns AL =
# the flag and leaves the rest.
def p1_ptr_vector(rng, at, block, odd=False):
    capacity = rng.randrange(6)
    filled = rng.getrandbits(32) if rng.random() < 0.125 else rng.randrange(capacity + 1)
    length = capacity if rng.random() < 0.33 else rng.randrange(capacity + 1)
    step = 0 if rng.random() < 0.25 else rng.randrange(4)
    if odd and rng.random() < 0.08:
        capacity = length = 0x80000000 + rng.randrange(2)
        step = 0
    elif odd and rng.random() < 0.08:
        length = 0xFFFFFFFF  # the append's negative-length branch: it shifts data[-2] into data[-1]
    return [(at, FAKE_VTABLE, 4), (at + 8, WORLD_BASE + block, 4), (at + 0xc, capacity, 4), (at + 0x10, filled, 4),
            (at + 0x14, length, 4), (at + 0x18, step, 4)]


def p1tc_world(rng, pool, args):
    return [(0x3250, rng.getrandbits(8) | 1 if rng.random() < 0.17 else 0, 1),
            (0x31c8, 0 if rng.random() < 0.1 else rng.randrange(6), 4),
            (0x31cc, (rng.randrange(9) - 3) & 0xFFFFFFFF, 4)] + \
        p1_ptr_vector(rng, 0x31e8, 0x9000) + p1_ptr_vector(rng, 0x3204, 0x9100, odd=True)


P1TC_CALLEES = {0x00488ac0: net_probe(), 0x004887d0: net_probe(), 0x00488dc0: net_probe(), 0x0059f200: net_probe()}

SPECS += [
    Spec("CGameSetupDialog_OnTeamCountChanged", 0x00487030, "thiscall", [anything], presets=p1tc_world,
         callees=P1TC_CALLEES, virtuals={0x4: 1}, new_fails=0.1, eax_mask=0xFF,
         # Exempt: the inline append's length clamp after its resize (the
         # length equals the old capacity there, the resize grows) and its
         # shifting loop (only for an insert position below length - 1:
         # the position is the length or 0 for a negative length; lengths
         # 0x80000000 / 0x80000001 would run it 2^31 times).
         exempt_blocks=(0x0048715d, 0x00487191)),
]


# -- b2-part1: CGameSetupDialog::OnPlayersPerTeamChanged
# (game_setup_players_per_team.cpp). As OnTeamCountChanged (vectors A / B
# by p1_ptr_vector, the updating flag), plus: the up-downs' vbptrs
# (+0x24fc, +0x2784) leading to elements at 0x8000 / 0x8040, the sender one
# of them or random; the flag +0x31b7 0 or 1; the sizes +0x31d0 / +0x31d4
# -2..5; B's length -1 now and then. GetLineCount probed (0..4, per
# call). The index checks and both resizes run; operator new fails often
# (0.35) so that a vector the out-of-line check could not grow reaches the
# inline checks' empty-vector branches (4x the cases for them).
def p1ppt_world(rng, pool, args):
    out = [(0x3250, rng.getrandbits(8) | 1 if rng.random() < 0.17 else 0, 1), (0x31b7, rng.randrange(2), 1),
           (0x31d0, (rng.randrange(8) - 2) & 0xFFFFFFFF, 4), (0x31d4, (rng.randrange(8) - 2) & 0xFFFFFFFF, 4)]
    for k, control in enumerate((0x24f8, 0x2780)):
        vb = control + 4
        out += [(vb, WORLD_BASE + SF_VBTABLE + 8 * k, 4), (SF_VBTABLE + 8 * k + 4, sf_element(k) - vb, 4)]
    vectors = p1_ptr_vector(rng, 0x31e8, 0x9000) + p1_ptr_vector(rng, 0x3204, 0x9100)
    if rng.random() < 0.1:  # B with the length -1: the inline check's negative-length branch
        vectors.append((0x3204 + 0x14, 0xFFFFFFFF, 4))
    return out + vectors


P1PPT_CALLEES = dict(P1TC_CALLEES)
P1PPT_CALLEES[0x00424580] = (0, "thiscall", lambda h: h % 5)

SPECS += [
    Spec("CGameSetupDialog_OnPlayersPerTeamChanged", 0x00487d50, "thiscall",
         [lambda rng, pool: rng.choice([WORLD_BASE + sf_element(0), WORLD_BASE + sf_element(1), rng.getrandbits(32)])],
         presets=p1ppt_world, callees=P1PPT_CALLEES, virtuals={0x4: 1}, new_fails=0.35, eax_mask=0xFF,
         case_scale=4,
         # Exempt: the inline checks' negative-index branches (the row
         # counts up from 0), the second control's null check, and the
         # length clamp after B's resize (B is empty there: length 0); and
         # the inline checks' grow-succeeded branches: a vector is empty
         # there only when an earlier allocation failed, and the emulator's
         # new_fails fails every allocation of a case (the in-process test,
         # failing a single allocation, can reach them).
         exempt_blocks=(0x00487f8f, 0x0048801d, 0x00488086, 0x004880f0, 0x0048825b, 0x0048812e, 0x00488244,
                        0x00487f77, 0x00487ff8, 0x0048806e, 0x004880d8, 0x0048823f, 0x00488247)),
]


# -- b2-part1: CGameSetupDialog::OnGameTypeButton (game_setup_type_button.cpp).
# As OnTeamCountChanged (the updating flag, vectors A / B, team count
# 0..5), plus the four buttons' vbptrs (+0x1160, +0x13b0, +0x11f4, +0x1288)
# leading to elements at 0x8000 + 0x40 k, the sender one of them or
# random, the minutes +0x31e4 random. sprintf and atoi are modelled
# (cdecl probes: "%i" and the number parsed); ShowMessageBox3 records the
# question and the value by contents and replaces the value with one of
# "30", "200", "7", "x" or nothing (a world buffer, count 0). Probed also:
# ReadControls, ApplyTeamSetup, UpdateControls, TextAddress,
# ShowMessageBox, the error hook. EAX by its low byte (the updating flag).
# The invalid cases (both fault) are failed allocations: the MSVC 6 string
# code writes through the null block.
P1L_BUTTONS = (0x115c, 0x13ac, 0x11f0, 0x1284)
P1L_VALUES = (b"30", b"200", b"7", b"x", b"")


def p1l_world(rng, pool, args):
    out = [(0x3250, rng.getrandbits(8) | 1 if rng.random() < 0.17 else 0, 1),
           (0x31c8, rng.choice([2, 2, rng.randrange(6)]), 4), (0x31e4, rng.choice([0, 15, 60, 121, 1234567]), 4)]
    for k, control in enumerate(P1L_BUTTONS):
        vb = control + 4
        out += [(vb, WORLD_BASE + SF_VBTABLE + 8 * k, 4), (SF_VBTABLE + 8 * k + 4, sf_element(k) - vb, 4)]
    out += p1_ptr_vector(rng, 0x31e8, 0x9000) + p1_ptr_vector(rng, 0x3204, 0x9100)
    out += [(0x9000, rng.choice([1, 2, 3]), 4), (0x9004, rng.choice([1, 2, 3]), 4)]  # A[0], A[1]: equal at times
    for vector in (0x31e8, 0x3204):
        if rng.random() < 0.1:  # the length -1: the inline checks' negative-length branches
            out.append((vector + 0x14, 0xFFFFFFFF, 4))
    return out


def p1l_sprintf(machine, ecx, args, h):
    value = struct.unpack("<i", struct.pack("<I", args[2]))[0]
    text = str(value).encode()
    machine.guest_write(args[0], text + b"\0")
    return len(text)


def p1l_atoi(machine, ecx, args, h):
    data = b""
    while len(data) < 16:
        c = machine.guest_read(args[0] + len(data), 1)
        if c == b"\0":
            break
        data += c
    digits = b""
    for c in data:
        if 48 <= c <= 57 or (c == 45 and not digits):
            digits += bytes([c])
        else:
            break
    try:
        return int(digits) & 0xFFFFFFFF
    except ValueError:
        return 0


def p1l_ask(machine, ecx, args, h):
    text = P1L_VALUES[h % len(P1L_VALUES)]
    if h & 0x100:
        return
    if not text:
        machine.guest_write(args[1] + 4, bytes(12))
        return
    buffer = WORLD_BASE + 0x3600 + 0x10 * ((h >> 12) & 3)
    machine.guest_write(buffer, b"\0" + text + b"\0")
    machine.guest_write(args[1] + 4, struct.pack("<III", buffer + 1, len(text), len(text)))


P1L_CALLEES = {
    0x00488ac0: net_probe(), 0x0048a150: net_probe(), 0x00488dc0: net_probe(), 0x0059f200: net_probe(),
    0x0061f27e: (3, "cdecl", "probe", p1l_sprintf, lambda m, ecx, a: (m.guest_read(a[1], 3), a[2])),
    0x0061f39d: (1, "cdecl", "probe", p1l_atoi, lambda m, ecx, a: ()),
    0x00496f20: (3, "thiscall", "probe", p1l_ask,
                 lambda m, ecx, a: (lobby_string_contents(m, a[0]), lobby_string_contents(m, a[1]), a[2])),
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00496d50: P1_MESSAGE_BOX,
}

SPECS += [
    Spec("CGameSetupDialog_OnGameTypeButton", 0x004871f0, "thiscall",
         [lambda rng, pool: rng.choice([WORLD_BASE + sf_element(k) for k in range(4)] * 2 + [rng.getrandbits(32)])],
         presets=p1l_world, globals=null_string_count, callees=P1L_CALLEES, virtuals={0x4: 1}, new_fails=0.25,
         eax_mask=0xFF, case_scale=3,
         # Exempt: the buttons' null checks; the value's release count
         # decrement (erase(0, npos) unshared it); the inline checks'
         # grow-succeeded branches after the out-of-line check or the first
         # inline check could not grow the vector (only when one allocation
         # fails and a later one succeeds; the emulator fails all of a case).
         exempt_blocks=(0x0048722e, 0x00487639, 0x0048767e, 0x00487609, 0x0048760d, 0x004876ff, 0x0048775c,
                        0x00487820)),
]


# -- b3-part4: CGameSetupDialog::ReadControls 0x488ac0
# (game_setup_read_controls.cpp): the dialog at world 0, its vectors A
# (+0x31e8) and B (+0x3204) as for OnTeamCountChanged (p1_ptr_vector, no
# odd B), the row count +0x31cc small (sometimes negative), the game name
# +0x3240 empty. The control getters, TeamRow and GetCellUpDown are probes
# (they need real controls); GetText hands out an empty string or a text at
# world +0x3001 with a reference count 1..3 (a count 0 or frozen would free
# a block that is not the heap's). PtrVector's resize/insertAt and the
# string functions run.
def rc_world(rng, pool, args):
    length = rng.randrange(1, 12)
    text = [(0x3001 + k, 0x61 + rng.randrange(26), 1) for k in range(length)] + [(0x3001 + length, 0, 1)]
    return [(0x31cc, (rng.randrange(6) if rng.random() < 0.9 else rng.randrange(3) - 2) & 0xFFFFFFFF, 4),
            (0x3240, 0, 4), (0x3244, 0, 4), (0x3248, 0, 4), (0x324c, 0, 4),
            (0x3000, rng.randrange(1, 4), 1), (0x3020, length, 4)] + text +         p1_ptr_vector(rng, 0x31e8, 0x9000) + p1_ptr_vector(rng, 0x3204, 0x9100)


def rc_get_text(machine, ecx, args, h):
    if h % 3 == 0:
        fields = bytes(12)
    else:
        length = int.from_bytes(machine.guest_read(WORLD_BASE + 0x3020, 4), "little")
        fields = (WORLD_BASE + 0x3001).to_bytes(4, "little") + length.to_bytes(4, "little") +             (length + h % 3).to_bytes(4, "little")
    machine.guest_write(args[0] + 4, fields)
    return args[0]


GSRC_CALLEES = {
    0x00422110: net_probe(), 0x0041a9a0: net_probe(), 0x00422b80: net_probe(),
    0x00418a10: (1, "thiscall", "probe", rc_get_text, lambda machine, ecx, args: (ecx, "local")),
    0x00488ab0: net_probe(1), 0x00425030: net_probe(2), 0x0059f200: net_probe(),
}

# Dead blocks: the inline erase of the name's local always erases all of it,
# so _Grow(0) is false and its _Eos (0x488bef) never runs; vector B is
# emptied (length, capacity 0) right before the loop, so its append never
# sees a negative length (0x488cbb), never shrinks it after the resize
# (0x488cf2) and always appends at the end (the move-up path 0x488d0e..
# 0x488d34).
RC_DEAD_BLOCKS = (0x00488bef, 0x00488cbb, 0x00488cf2, 0x00488d0e, 0x00488d15, 0x00488d1a, 0x00488d24, 0x00488d34)

SPECS += [
    Spec("CGameSetupDialog_ReadControls", 0x00488ac0, "thiscall", [], presets=rc_world, callees=GSRC_CALLEES, eax_mask=0,
         exempt_blocks=RC_DEAD_BLOCKS),
]


# -- b3-part2: the map preview Draws (map_preview_draw.cpp; tests written,
# not run yet). `this` at DLG_THIS (the Draw subobject; the map select
# dialog's tab at this - 0x84 and map file at this - 0x4c). The CSurface
# at DLG_OTHER with its IDirectDrawSurface (+8) at DLG_LINKS (fake vtable:
# Unlock 0x80 a COM probe). Lock is probed and writes a whole description
# (pitch small, odd or negative sometimes; red mask 0xf800 or 0x7c00;
# lpSurface PREVIEW_PIXELS, in the middle of 1.5 MB of world); GetChunk
# returns null or the chunk at PREVIEW_CHUNK (width +8 mostly 0x100, the
# pixels lazily random). ScaleBy4 and the GameSettings getter 0x412340 run
# as code (the getter's field pinned in globals).
PREVIEW_CHUNK = 0x1000000
PREVIEW_PIXELS = 0x1800000
PREVIEW_PITCHES = [0, 1, 2, 3, 7, 16, 64, 255, 320, 0xFFFFFFFE, 0xFFFFFFFB, 0xFFFFFFC0]


def preview_lock_effect(machine, ecx, args, h):
    desc = bytearray(0x6c)
    struct.pack_into("<I", desc, 0, 0x6c)
    pitch = PREVIEW_PITCHES[h % len(PREVIEW_PITCHES)] if (h >> 8) % 2 else (h >> 9) % 330
    struct.pack_into("<I", desc, 0x10, pitch)
    struct.pack_into("<I", desc, 0x24, WORLD_BASE + PREVIEW_PIXELS)
    struct.pack_into("<I", desc, 0x58, 0xF800 if (h >> 20) % 2 else 0x7C00)
    machine.guest_write(args[1], bytes(desc))


def preview_chunk(h):
    return 0 if h % 6 == 0 else WORLD_BASE + PREVIEW_CHUNK


PREVIEW_CALLEES = dict(DLG_CALLEES)
PREVIEW_CALLEES.update({
    0x417480: (3, "thiscall", "probe"),                                                     # CScreenGroup::Draw
    0x4a60f0: (2, "thiscall", preview_chunk),                                               # CMapFile::GetChunk
    0x4a6310: (2, "thiscall", "probe"),                                                     # CMapFile::ReleaseChunk
    0x5bf050: (3, "thiscall", "probe", preview_lock_effect,
               lambda m, ecx, a: (bytes(m.guest_read(a[0], 16)), a[2])),                    # CSurface::Lock
})
PREVIEW_VIRTUALS = {0x80: (2, {}, {"com": True, "returns": ms_com_result})}


def preview_world(rng):
    out = [(DLG_OTHER + 8, WORLD_BASE + DLG_LINKS, 4), (DLG_LINKS, FAKE_VTABLE, 4),
           (PREVIEW_CHUNK + 8, 0x100 if rng.random() < 0.85 else rng.getrandbits(32), 4),
           (DLG_THIS - 0x84, rng.choice([0, 4, 1, 2, 3, 5, rng.getrandbits(32)]), 4),
           (DLG_THIS - 0x4c, WORLD_BASE + DLG_LINKS + 0x40, 4)]
    return out


def preview_globals(rng, pool, args):
    return [(0x007a7a18 + 0x84, WORLD_BASE + DLG_LINKS + 0x40, 4)]


SPECS += [
    dlg_spec(name, address, [one_of(WORLD_BASE + DLG_OTHER), anything, anything], callees=PREVIEW_CALLEES,
             virtuals=PREVIEW_VIRTUALS, presets=dlg_presets(preview_world), globals=preview_globals, max_cases=60)
    for name, address in (("CMapSelectDialog_Draw", 0x00484260), ("CBriefingDialog_Draw", 0x0047a0c0))
]


# -- b3-part2: CGameLaunchDialog::OnStartGame (game_launch_start_game.cpp;
# written, not run yet). The dialog at world 0: the shared data (+0xc4) at
# 0x800, the lobby byte +0xcc 0 or 1, its vbptr +4 leading to the element
# at sf_element(0). Probed: CanStartGame (false a fifth of the time),
# IsMultiplayer, the player count (-1..5), PlayerSetup, the race getter
# (3, 0xff, 0, 1), HasAmazons, PromptForCD (p1_get_text: an empty answer
# or "hi" / "x" in a world buffer, reference count 0, 1 or 0xff), the lock
# and PostCommand. The string code runs. Exempt (to confirm on the first
# run): the dead branch of the `je` on the constant "" (never null), the
# byte compare against "" (length 0: never runs), the inlined release's
# count decrement (erase split a shared buffer: 0 or frozen there);
# confirmed and revised in t5 (at the spec).
P3S_CALLEES = {
    0x004912d0: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (0 if h % 5 == 0 else 1)),
    0x004318d0: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | ((h >> 3) & 1)),
    0x0049f540: (0, "thiscall", lambda h: (h % 7 - 1) & 0xFFFFFFFF),
    0x004351e0: (1, "thiscall", "probe"),
    0x0049f510: (0, "thiscall", lambda h: (3, 0xFF, 0, 1)[h % 4]),
    0x00413bd0: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | ((h >> 5) & 1)),
    0x00497040: (3, "thiscall", "probe", p1_get_text, lambda m, ecx, a: (a[1], a[2])),
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x00416140: net_probe(2),
}


def p3s_world(rng, pool, args):
    return [(0xc4, WORLD_BASE + 0x800, 4), (0xcc, rng.choice([0, 1]), 1),
            (4, WORLD_BASE + SF_VBTABLE, 4), (SF_VBTABLE + 4, sf_element(0) - 4, 4)]


SPECS += [
    # t5: the constant "" is made non-empty now and then (sf_empty_text), so
    # that the inlined compare's byte and length branches run (0x48c69a,
    # 0x48c6c3, 0x48c6d0). Exempt: the dead `je` branch on that constant's
    # address (0x48c69c..0x48c6c1), the inlined erase's _Grow success
    # (0x48c75f: erase(0, npos) always leaves length 0, so _Grow(0) is
    # false) and the release's count decrement (0x48c78a: the erase split a
    # shared buffer, the count is 0 or frozen there).
    Spec("CGameLaunchDialog_OnStartGame", 0x0048c590, "thiscall", [anything], presets=p3s_world,
         globals=lambda rng, pool, args: null_string_count(rng, pool, args) + sf_empty_text(rng, pool, args),
         callees=P3S_CALLEES,
         exempt_blocks=(0x0048c69c, 0x0048c6b1, 0x0048c6b3, 0x0048c6c1, 0x0048c75f, 0x0048c78a), eax_mask=0),
]


# -- b3-part2: CLoadGameDialog::FillCampaignList (load_game_campaign_list.cpp;
# written, not run yet). The dialog at world 0 (the mission vector's data
# +0x108 null or a world block; operator delete probed). Probed: the list
# view calls (SetCellText's string by contents), HasMissionCD /
# HasAmazons / HasCampaignId (AL 0 or 1), the vector insert (its value
# read), TextAddress (the constant "" or a text in S3.EXE). sprintf and the
# string code run. Exempt (t1; the b3 guesses 0x47affd and 0x47b0bb are
# covered), all dead: the label's buffer is shared by the text temporary,
# its copy and the label (assign of a whole string shares while the count
# is below 0xfe), so the text's inlined release always decrements (never
# deletes, 0x47b0c1) and leaves the label's count 0, so the label's
# inlined erase never splits a shared buffer (0x47b113, 0x47b117); its
# _Eos after _Grow(0, false) (0x47b174) is unreachable as _Grow(0) returns
# false.
P3C_CALLEES = {
    0x00423a20: (0, "thiscall", "probe"), 0x00423d30: (5, "thiscall", "probe"),
    0x004240f0: (2, "thiscall", "probe"),
    0x004245c0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], a[1], lobby_string_contents(m, a[2]))),
    0x00413bc0: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (h >> 3) & 1),
    0x00413bd0: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (h >> 4) & 1),
    0x00413ee0: (1, "thiscall", lambda h: (h & 0xFFFFFF00) | (h >> 5) & 1),
    0x00428d10: (2, "thiscall", "probe", None, lambda m, ecx, a: (a[0], bytes(m.guest_read(a[1], 4)))),
    0x005faaa0: (2, "thiscall", lambda h: (0x0069a490, 0x007a7868)[h % 2]),
    # Not operator delete 0x61e4ef: the emulator intercepts it already (its
    # heap calls are compared); a probe on the same address returned twice
    # (t1: every case faulted).
}


def p3c_world(rng, pool, args):
    return [(0x108, rng.choice([0, WORLD_BASE + 0x3000]), 4)]


SPECS += [
    Spec("CLoadGameDialog_FillCampaignList", 0x0047ad90, "thiscall", [], presets=p3c_world,
         globals=null_string_count, callees=P3C_CALLEES, eax_mask=0,
         exempt_blocks=(0x0047b0c1, 0x0047b113, 0x0047b117, 0x0047b174)),
]

# -- b3-part5: CLobbyDialog::OnIdle (lobby_dialog_on_idle.cpp). Written, not
# run yet (b3). The dialog at world 0: vbptr +4 -> vbtable +0x6000 ([1] =
# 0x40), the element +0x44 with FAKE_VTABLE (slot 7 recorded); shared data
# +0xc8 -> +0x2000 (client +0x160, manager +0x164 -> +0x2400); the zone and
# channel vectors (+0x5d8c / +0x5da8, FAKE_VTABLE, 0..3 groups; their find,
# slot 3, answers yes/no); the group name +0x5e38 empty. The manager's state
# 0..7 and error code (0 or 7) are probes; the strings vector (0x414510),
# the vectors' destructors and operator delete run, their other members,
# the CGroup members and every page helper are probed (the vectors handed
# back by value have 0..2 elements with the fake vtable, the strings none). GetSelectedText,
# GetName / GetText and `last` hand back strings sharing a counted world
# buffer.
def _loi_world(rng, pool, args):
    out = [(4, WORLD_BASE + 0x6000, 4), (0x6004, 0x40, 4), (0x44, FAKE_VTABLE, 4),
           (0xc0, rng.getrandbits(32), 4), (0xc4, rng.getrandbits(32), 4), (0xc8, WORLD_BASE + 0x2000, 4),
           (0x2160, rng.getrandbits(32), 4), (0x2164, WORLD_BASE + 0x2400, 4),
           (0x5e38, 0, 4), (0x5e3c, 0, 4), (0x5e40, 0, 4), (0x5e44, 0, 4),
           (0x3000, int.from_bytes(b"Raum", "little"), 4), (0x3004, 0, 4)]
    for vector in (0x5d8c, 0x5da8):
        out += [(vector, FAKE_VTABLE, 4), (vector + 8, WORLD_BASE + 0x8000, 4), (vector + 0x14, rng.randrange(4), 4)]
    out.append((_LOI_ASSIGNED, 0, 0x40))  # the assigned strings: four empty strings
    return out


# (t7) The strings' assign 0x44cf10 hands the local vector up to four
# empty strings (data, capacity, count), so the inlined destructor's loop
# and the page's lines run.
_LOI_ASSIGNED = 0x9000


def _loi_assign_strings(machine, ecx, args, h):
    if h % 3:
        capacity = 1 + (h >> 4) % 4
        machine.guest_write(ecx + 8, struct.pack("<I", WORLD_BASE + _LOI_ASSIGNED))
        machine.guest_write(ecx + 0x10, struct.pack("<II", capacity, (h >> 8) % (capacity + 1)))


def _loi_string(machine, ecx, args, h):
    machine.guest_write(WORLD_BASE + 0x3010, b"\x01BB\0\x01x\0")
    value = (struct.pack("<IIII", 0, 0, 0, 0), struct.pack("<IIII", 0, WORLD_BASE + 0x3011, 2, 2),
             struct.pack("<IIII", 0, WORLD_BASE + 0x3015, 1, 1))[h % 3]
    machine.guest_write(args[0], value)
    return args[0]


def _loi_record(machine, ecx, args, h):
    machine.guest_write(WORLD_BASE + 0x3010, b"\x01BB\0\x01x\0")
    name = (struct.pack("<IIII", 0, 0, 0, 0), struct.pack("<IIII", 0, WORLD_BASE + 0x3011, 2, 2))[h % 2]
    machine.guest_write(args[0], struct.pack("<II", (h >> 8) & 0xFFFF, (h >> 24) & 0xFF) + name)
    return args[0]


def _loi_vector(vtable, stride=0):
    """A vector returned by value: empty, or 1..2 elements of `stride` bytes for the caller's destructor."""
    def effect(machine, ecx, args, h):
        filled = h % 3 if stride else 0
        for e in range(filled):
            machine.guest_write(WORLD_BASE + 0x9100 + stride * e, struct.pack("<I", FAKE_VTABLE))
        machine.guest_write(args[0], struct.pack("<7I", vtable, 0, WORLD_BASE + 0x9100 if filled else 0, filled, filled, filled, 0))
        return args[0]
    return effect


def _loi_block(machine, ecx, args, h):
    machine.guest_write(args[0], struct.pack("<6I", *[(h >> (4 * k)) & 0xFF for k in range(6)]))
    return args[0]


def _loi_selection(machine, ecx, args, h):
    machine.guest_write(args[0], struct.pack("<I", h % 7))
    machine.guest_write(args[1], struct.pack("<I", (h >> 8) % 9))


def _loi_sprintf(machine, ecx, args, h):
    if args[1] == 0x00696c40:
        text = str(args[2]).encode()
    elif args[1] == 0x0069a3f0:
        text = b"Lobbyfehler #" + str(args[2]).encode()
    else:
        text = b"%d of %d" % (args[3], args[5])
    machine.guest_write(args[0], text + b"\0")
    return len(text)


def _loi_find(machine, ecx, args, h):
    if h % 2:
        machine.guest_write(args[2], struct.pack("<I", (h >> 4) % 3))
        return 1
    return 0


_LOI_GROUP_VECTORS = (WORLD_BASE + 0x5d8c, WORLD_BASE + 0x5da8, WORLD_BASE + 0x5dc4, WORLD_BASE + 0x5de0,
                      0x00123450)
_LOI_NONE = lambda m, ecx, a: ()  # noqa: E731 (stack addresses only)

LOI_CALLEES = {
    0x005da750: (0, "thiscall", "this", None, _LOI_NONE),
    0x005dac50: (0, "thiscall", "probe", None, _LOI_NONE),
    0x004672d0: (0, "thiscall", "probe"),
    0x0060da00: (1, "thiscall", "probe", None, lambda m, ecx, a: (a[0],)),
    0x0060da20: (0, "thiscall", "probe"),
    0x004532f0: (1, "thiscall", "probe"),
    0x00451100: (0, "thiscall", lambda h: (0, 0, 0, 7)[h % 4]),
    0x00601270: (0, "thiscall", lambda h: h % 8),
    0x00457930: (0, "thiscall", lambda h: h % 2),
    0x00457940: (0, "thiscall", lambda h: (h >> 3) % 2),
    0x004575f0: (1, "thiscall", "probe", _loi_string, _LOI_NONE),
    0x00457790: (1, "thiscall", "probe", _loi_vector(0x00657144), _LOI_NONE),
    0x00457570: (0, "thiscall", "probe"),
    0x004579f0: (2, "thiscall", "probe", _loi_selection, _LOI_NONE),
    0x00452390: (2, "thiscall", "probe", lambda m, ecx, a, h: a[0], lambda m, ecx, a: (a[1],)),
    0x00454170: (1, "thiscall", "probe", _loi_vector(0x00657144, 0x20), _LOI_NONE),
    0x004570f0: (1, "thiscall", "probe", _loi_vector(0x006570b0, 0x11c), _LOI_NONE),
    0x00451110: (0, "thiscall", "probe"),
    0x005dd690: (1, "thiscall", "probe", _loi_vector(0x006570e0, 0x17c), _LOI_NONE),
    0x005db500: (1, "thiscall", "probe", _loi_block, _LOI_NONE),
    0x005db560: (0, "thiscall", "probe"),
    0x0044c620: (1, "thiscall", "probe", _loi_record, _LOI_NONE),
    0x005db590: (1, "thiscall", "probe", None, _LOI_NONE),
    0x005db540: (0, "thiscall", lambda h: _LOI_GROUP_VECTORS[h % 5]),
    0x005db530: (0, "thiscall", lambda h: (WORLD_BASE + 0x5dfc, 0x00123460)[h % 2]),
    0x005da3a0: (0, "thiscall", lambda h: h % 2),
    0x005db130: (1, "thiscall", "probe", _loi_string, _LOI_NONE),
    0x005db260: (1, "thiscall", "probe", _loi_string, _LOI_NONE),
    0x005db4f0: (0, "thiscall", lambda h: h % 50),
    0x005db520: (0, "thiscall", lambda h: h % 2),
    0x0044d600: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0]),
    0x0044e340: (1, "thiscall", "probe"),
    0x0044cf10: (1, "thiscall", "probe", _loi_assign_strings, _LOI_NONE),
    0x0044e400: (1, "thiscall", "probe"),
    0x0044e3c0: (1, "thiscall", "probe"),
    0x0044e3a0: (1, "thiscall", "probe"),
    0x0044e360: (1, "thiscall", "probe"),
    0x0044e460: (1, "thiscall", "probe"),
    0x0044e420: (1, "thiscall", "probe", None, _LOI_NONE),
    0x0044e4c0: (1, "thiscall", "probe"),
    0x0044e480: (1, "thiscall", "probe", None, _LOI_NONE),
    0x00409c40: (1, "thiscall", "this", None, _LOI_NONE),
    0x004148a0: (2, "thiscall", "probe", _ssi_insert, lambda m, ecx, a: (a[0], lobby_string_contents(m, a[1]))),
    0x00428c80: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0]),
    0x0061f27e: (7, "cdecl", "probe", _loi_sprintf, lambda m, ecx, a: (a[1], a[2] if a[1] != 0x00699b58 else a[3],
                                                                       a[5] if a[1] == 0x00699b58 else 0)),
    0x00496d50: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x00447f00: (1, "thiscall", "probe"),
    0x004482d0: (0, "thiscall", lambda h: (0, 1, 1, 1)[h % 4]),
    0x00448960: (0, "thiscall", "probe"),
    # ShowServerInfo: (received, showMotd, &title, lines (7), stats (6), banner {id, second, string}).
    0x00448d20: (22, "thiscall", "probe", None,
                 lambda m, ecx, a: (a[0] & 0xFF, a[1] & 0xFF, *a[10:18], a[20], m.guest_read(a[19], a[20]) if a[19] else None)),
    0x00449b40: (1, "thiscall", "probe", None, _LOI_NONE),
    0x0044aeb0: (1, "thiscall", "probe"),
    0x00447c80: (2, "thiscall", "probe"),
    0x00423a70: (0, "thiscall", "probe"),
    0x004240f0: (2, "thiscall", "probe"),
    0x004245c0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], a[1], lobby_string_contents(m, a[2]))),
    0x00424780: (3, "thiscall", "probe"),
    0x00425090: (2, "thiscall", "probe"),
    0x00420730: (0, "thiscall", "probe"),
    # (t7) AppendLine's line by address: the strings vector's elements are
    # never constructed here (InsertAt is probed), so their contents are
    # random and a length can be huge.
    0x00420a40: (2, "thiscall", "probe"),
    0x00420d60: (1, "thiscall", "probe"),
    0x005faaa0: (2, "thiscall", lambda h: (0, WORLD_BASE + 0x3000, WORLD_BASE + 0x3000)[h % 3]),
    0x0041c810: (4, "thiscall", "probe", None, lambda m, ecx, a: (a[2], m.guest_read(a[1], a[2]) if a[1] else None)),
}
# (t7) Arguments that are the address of a local (the vectors assigned
# from, the strings' sources) differ between the two frames: recorded as
# "stack".
for _address, _entry in list(LOI_CALLEES.items()):
    if len(_entry) == 3 and _entry[0] > 0 and _entry[2] == "probe":
        LOI_CALLEES[_address] = (*_entry, None, nsg_stack_args)

SPECS += [
    # Dead: 0x44772b (the empty text's address 0x7a7868 tested for null),
    # 0x447b0b and 0x447bd0 (the inlined erase(0, npos): _Grow(0) is false).
    Spec("CLobbyDialog_OnIdle", 0x004465e0, "thiscall", [lambda rng, pool: rng.getrandbits(32)], eax_mask=0,
         exempt_blocks=(0x0044772b, 0x00447b0b, 0x00447bd0),
         presets=_loi_world, globals=null_string_count, callees=LOI_CALLEES,
         virtuals={0: 1, 0xc: (3, {}, {"masks": {0: 0, 2: 0}, "effect_eax": True}), 0x1c: (0, {}, {})},
         virtual_effects={0xc: _loi_find}),
]


# -- b3-part4: CGameSetupDialog::OnOk 0x488300 (game_setup_ok.cpp): the
# dialog at world 0, its shared data at +0x3500 (online random), the map
# folder +0x3220 "Save\Multi", "Map\User" or empty (texts at world +0x3a00
# with a reference count 1), the map name and game name likewise, the
# element through the vbptr +4 (vbtable at +0x3700). Probed: Validate (AL
# random), ReadControls, GetLock, CLock, PromptForCD (an empty or "CD"
# answer), LoadSaveGame, NewGame (its byte arguments recorded by their low
# byte: the upper bytes are register leftovers), IsSavegame, both
# RequestCreateSession, PostCommand. g_gameFolder and g_mapDirSavedMulti
# as the image has them (static constructors don't run: both empty, so
# the folder compare is against "").
def ok_text(at, buffer, text):
    data = text.encode() + b"\0"
    out = [(buffer, 1, 1)] + [(buffer + 1 + k, data[k], 1) for k in range(len(data))]
    return out + [(at + 4, WORLD_BASE + buffer + 1, 4), (at + 8, len(text), 4), (at + 0xc, len(text), 4)]


def ok_world(rng, pool, args):
    folder = rng.choice([r"Save\Multi", r"Map\User", ""])
    out = [(0xc4, WORLD_BASE + 0x3500, 4), (0x3500 + 0x15c, rng.choice([0, 1]), 1),
           (0x31b7, rng.choice([0, 0, 0, 1]), 1), (0x31b8, rng.choice([0, rng.getrandbits(32)]), 4),
           (0x32c8, rng.choice([0, rng.getrandbits(32)]), 4),
           (4, WORLD_BASE + 0x3700, 4), (0x3704, 0x3800 - 4, 4)]
    if folder:
        out += ok_text(0x3220, 0x3a00, folder)
    else:
        out += [(0x3224, 0, 4), (0x3228, 0, 4), (0x322c, 0, 4)]
    return out + ok_text(0x3230, 0x3a40, "map.map") + ok_text(0x3240, 0x3a80, "game")


def ok_prompt(machine, ecx, args, h):
    if h % 4 == 0:
        fields = bytes(12)
    else:
        machine.guest_write(WORLD_BASE + 0x3b00, bytes([1]) + b"CD\0")
        fields = (WORLD_BASE + 0x3b01).to_bytes(4, "little") + (2).to_bytes(4, "little") + (2).to_bytes(4, "little")
    machine.guest_write(args[0] + 4, fields)
    return args[0]


def ok_new_game_record(machine, ecx, args):
    return tuple(a & 0xFF if i in (0, 1, 2, 10, 11) else ("stack" if 0x00200000 <= a < 0x00300000 else a)
                 for i, a in enumerate(args))


OK_CALLEES = {
    0x0048abd0: net_probe(0, "thiscall", lambda h: 0x1200 | (h % 6 != 0)), 0x00488ac0: net_probe(),
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x00497040: (3, "thiscall", "probe", ok_prompt, lambda machine, ecx, args: (ecx, "local", args[1], args[2])),
    0x00432b00: (2, "thiscall", lambda h: h & 1, None, lambda machine, ecx, args: (ecx, "local", args[1])),
    0x00431ab0: (13, "thiscall", "probe", None, ok_new_game_record),
    0x004373c0: net_probe(0, "thiscall", lambda h: 0x3300 | (h & 1)),
    # The session password is a local string: recorded by contents.
    0x00467c80: (2, "thiscall", "probe", None, lambda m, ecx, a: (ecx, a[0], lobby_string_contents(m, a[1]))),
    0x00467900: (2, "thiscall", "probe", None, lambda m, ecx, a: (ecx, a[0], lobby_string_contents(m, a[1]))),
    0x00416140: net_probe(2),
}

SPECS += [
    # Dead: 0x48839c, the strlen path for a null "" (the constant 0x7a7868 is
    # tested for null before the compare). The unwinding is checked by the
    # in-process test (GameSetupOk_MatchOriginal throws from the stubs).
    Spec("CGameSetupDialog_OnOk", 0x00488300, "thiscall", [anything], presets=ok_world, callees=OK_CALLEES,
         exempt_blocks=(0x0048839c,), eax_mask=0),
]

# -- b3-part9: CGameSetupDialog::OnChooseMap 0x4878b0
# (game_setup_choose_map.cpp; spec t4). The dialog at world 0, its element
# through the vbptr +4 (vbtable +0x3400, element +0x3480), the graphics
# object +0xc4 at +0x3600 (byte +0x15c random), the map folder +0x3220
# "Save\Multi" (as g_mapDirSavedMulti, set to a world text by the globals),
# a prefix of it, another text or empty, the map name +0x3230 a text. The
# map select dialog: operator new (fails now and then: ThrowOutOfMemory),
# its constructor probed (it gives the block a vbptr to an element +0x34c0
# whose vtable is emu.FAKE_VTABLE: slot 0, the deleting destructor);
# RunModalDialog OK mostly; GetChunk hands out the map info (+0x3780,
# 0..8 players), the players (+0x37c0, races 0..4, or none) and 0..4 team
# setups (+0x3a00 + 0x40 k, their names at +8; the count at +0x37bc).
# Probed: ReadControls, OnOk, UpdateControls, ApplyTeamSetup, the map
# select dialog's members, the chunk calls, the dictionary's clear and
# base_insert (the pair by contents), PostCommand, CStaticText::SetText
# (its by-value string by contents: its allocator byte is the low byte of
# a stack address in the original). The string code runs.
CM_SAVED = 0x3b00          # g_mapDirSavedMulti's text
CM_FOLDER_TEXT = 0x3b40
CM_NAME_TEXT = 0x3b80
CM_SETUPS = 0x3a00
CM_SETUP_COUNT = 0x37bc


def cm_text(at, buffer, data, count=0):
    out = [(buffer, count, 1)] + [(buffer + 1 + k, b, 1) for k, b in enumerate(data + b"\0")]
    return out + [(at, 0, 1), (at + 4, WORLD_BASE + buffer + 1, 4), (at + 8, len(data), 4),
                  (at + 0xc, len(data) | 31, 4)]


def cm_world(rng, pool, args):
    saved = rb"Save\Multi"
    out = [(4, WORLD_BASE + 0x3400, 4), (0x3400, 0xFFFFFFFC, 4), (0x3404, 0x3480 - 4, 4),
           (0x3480, FAKE_VTABLE, 4), (0x34c0, FAKE_VTABLE, 4),
           (0xc4, WORLD_BASE + 0x3600, 4), (0x3600 + 0x15c, rng.choice([0, 0, 1, rng.randrange(256)]), 1),
           (0x3780 + 0xc, rng.randrange(9), 4), (CM_SETUP_COUNT, rng.randrange(5), 4)]
    out += [(CM_SAVED + k, b, 1) for k, b in enumerate(saved + b"\0")]
    for k in range(8):
        out.append((0x37c0 + 8 + 0x2d * k, rng.randrange(5), 4))
    for k in range(4):
        name = bytes(0x61 + rng.randrange(26) for _ in range(rng.randrange(12)))
        out += [(CM_SETUPS + 0x40 * k + 8 + i, b, 1) for i, b in enumerate(name + b"\0")]
    folder = rng.choice([saved, saved, saved[:4], rb"Map\User", rb"Save\Multx", b""])
    if folder:
        out += cm_text(0x3220, CM_FOLDER_TEXT, folder, rng.choice([0, 0, 1]))
    else:
        out += [(0x3220, 0, 1), (0x3224, 0, 4), (0x3228, 0, 4), (0x322c, 0, 4)]
    name = bytes(0x41 + rng.randrange(26) for _ in range(rng.randrange(1, 20)))
    return out + cm_text(0x3230, CM_NAME_TEXT, name, rng.choice([0, 0, 1, 0xFF]))


def cm_globals(rng, pool, args):
    # g_mapDirSavedMulti 0x7a9658 = "Save\Multi" (in the game the static
    # constructors build it), or empty in one case in five (the compare's
    # null-buffer path).
    if rng.random() < 0.2:
        return [(0x007a965c, 0, 4), (0x007a9660, 0, 4), (0x007a9664, 0, 4)]
    return [(0x007a965c, WORLD_BASE + CM_SAVED, 4), (0x007a9660, 10, 4), (0x007a9664, 31, 4)]


def cm_construct(machine, ecx, args, h):
    vbtable = WORLD_BASE + 0x3410
    machine.guest_write(ecx + 4, vbtable.to_bytes(4, "little"))
    machine.guest_write(vbtable, (0xFFFFFFFC).to_bytes(4, "little") +
                        ((WORLD_BASE + 0x34c0 - (ecx + 4)) & 0xFFFFFFFF).to_bytes(4, "little"))
    return ecx


def cm_get_chunk(machine, ecx, args, h):
    kind, index = args[0], args[1]
    if kind == 1:
        return WORLD_BASE + 0x3780
    if kind == 2:
        return 0 if h % 5 == 0 else WORLD_BASE + 0x37c0
    count = int.from_bytes(machine.guest_read(WORLD_BASE + CM_SETUP_COUNT, 4), "little")
    return WORLD_BASE + CM_SETUPS + 0x40 * index if index < count else 0


def cm_pair_record(machine, ecx, args):
    index = int.from_bytes(machine.guest_read(args[0], 4), "little")
    return (ecx, index, lobby_string_contents(machine, args[0] + 4))


def cm_set_text_record(machine, ecx, args):
    return (ecx, args[2], bytes(machine.guest_read(args[1], args[2])) if args[1] else None)


CM_CALLEES = {
    0x00488ac0: net_probe(), 0x00488300: net_probe(1), 0x00488dc0: net_probe(), 0x0048a150: net_probe(),
    # Its bool argument by the low byte: the original pushes the whole ECX,
    # whose upper bytes are ReadControls' leftovers (the callee reads AL).
    0x0047fea0: (4, "thiscall", "probe", cm_construct, lambda m, ecx, a: (ecx, a[0], a[1], a[2] & 0xFF, a[3])),
    0x00481ae0: (3, "thiscall", "probe", None,
                 lambda m, ecx, a: (ecx, lobby_string_contents(m, a[0]), lobby_string_contents(m, a[1]), a[2])),
    0x00496cd0: net_probe(1, "thiscall", lambda h: 2 if h % 4 else h % 3),
    0x00481e90: net_probe(4),
    0x004a60f0: (2, "thiscall", "probe", cm_get_chunk), 0x004a6310: net_probe(2),
    0x0060bd80: net_probe(), 0x0060bbe0: (1, "thiscall", "probe", None, cm_pair_record),
    0x00416140: net_probe(2),
    0x0041c810: (4, "thiscall", "probe", None, cm_set_text_record),
}

# Dead blocks: 0x4879d5 and 0x487cc2, the null checks of `this` before its
# element is taken (this was dereferenced long before); 0x487be2, the _Eos
# after _Grow in the inline erase of the setup name, which erases all of it
# (_Grow(0) is false). The unwinding (states 0..7) is checked in-process
# (GameSetupOnChooseMap_MatchOriginal throws from the stubs).
SPECS += [
    Spec("CGameSetupDialog_OnChooseMap", 0x004878b0, "thiscall", [one_of(WORLD_BASE + 0x3480, 0x12345678)],
         presets=cm_world, globals=cm_globals, callees=CM_CALLEES, virtuals={0: 1}, new_fails=0.1,
         new_fails_size=0x26bc, exempt_blocks=(0x004879d5, 0x00487be2, 0x00487cc2)),
]

# -- b3-part7: CGameSetupDialog::Validate 0x48abd0 (game_setup_validate.cpp;
# spec t4). The dialog at world 0: its flag bytes (+0x31b7, +0x31c4,
# +0x31c5, +0x31e0, +0x31e1, +0x31e2), the team setup dwords +0x31b8 /
# +0x32c8, the player limit +0x31c0, the int vectors A (+0x31e8) and B
# (+0x3204: data +8 at world +0x3800 / +0x3840, lengths 0..3, values 0..3),
# the strings folder +0x3220, map name +0x3230 and game name +0x3240 from
# a few texts ("", "Random", "Save\Multi", ...; g_mapDirSavedMulti set to
# "Save\Multi" by the globals, empty in some cases). Probed: ReadControls,
# TextAddress (a world text, sometimes the default name's text, or null),
# ShowMessageBox (its string by contents), CMapFile::GetChecksum and
# CheckMapChecksum (the path by contents, AL random; its `this` is an
# unused stack word). The strings, the index checks and the assert
# (_CxxThrowException ends the run) run. EAX: only AL (the caller tests AL;
# the upper bytes are the last callee's leftovers in the original).
GV_TEXTS = (b"", b"Random", b"Save" + bytes([0x5c]) + b"Multi", b"Map01", b"abc", b"Multi")
GV_TEXT = 0x3c00


def gv_string(at, buffer, data):
    if not data:
        return [(at, 0, 1), (at + 4, 0, 4), (at + 8, 0, 4), (at + 0xc, 0, 4)]
    out = [(buffer, 0, 1)] + [(buffer + 1 + k, b, 1) for k, b in enumerate(data + b"\0")]
    return out + [(at, 0, 1), (at + 4, WORLD_BASE + buffer + 1, 4), (at + 8, len(data), 4), (at + 0xc, len(data), 4)]


def gv_validate_world(rng, pool, args):
    out = []
    for flag in (0x31b7, 0x31c4, 0x31c5, 0x31e0, 0x31e1, 0x31e2):
        out.append((flag, rng.choice([0, 0, 1, rng.randrange(1, 256)]), 1))
    out += [(0x31b8, rng.choice([0, rng.getrandbits(32)]), 4), (0x32c8, rng.choice([0, 0, rng.getrandbits(32)]), 4),
            (0x31c0, rng.randrange(10), 4)]
    for vector, block in ((0x31e8, 0x3800), (0x3204, 0x3840)):
        out += [(vector + 8, WORLD_BASE + block, 4), (vector + 0x14, rng.choice([2, 2, 0, 1, 3]), 4)]
        out += [(block + 4 * k, rng.choice([0, 0, 1, 2, 3]), 4) for k in range(4)]
    out += gv_string(0x3220, 0x3a00, rng.choice(GV_TEXTS + (b"Save" + bytes([0x5c]) + b"Multi",) * 2))
    out += gv_string(0x3230, 0x3a40, rng.choice(GV_TEXTS))
    out += gv_string(0x3240, 0x3a80, rng.choice(GV_TEXTS))
    text = bytes(0x61 + rng.randrange(3) for _ in range(rng.randrange(8)))
    out += [(GV_TEXT + k, b, 1) for k, b in enumerate(text + b"\0")]
    out += [(0x3b00 + k, b, 1) for k, b in enumerate(b"Save" + bytes([0x5c]) + b"Multi" + b"\0")]
    if rng.random() < 0.35:
        # A ladder game that passes the first checks (the ladder rules and
        # the Economic War rule are reached).
        same = rng.choice([1, 2, 3])
        out += [(0x31b7, 0, 1), (0x31c4, 1, 1), (0x31e1, 0, 1), (0x31b8, 1, 4), (0x31c0, 9, 4),
                (0x31e8 + 0x14, 2, 4), (0x3800, same, 4), (0x3804, same, 4),
                (0x3204 + 0x14, 2, 4), (0x3840, 0, 4), (0x3844, rng.choice([0, 0, 0, 1]), 4)]
        out += gv_string(0x3240, 0x3a80, b"abc")
    return out


def gv_validate_globals(rng, pool, args):
    if rng.random() < 0.2:
        return [(0x007a965c, 0, 4), (0x007a9660, 0, 4), (0x007a9664, 0, 4)]
    return [(0x007a965c, WORLD_BASE + 0x3b01, 4), (0x007a9660, 10, 4), (0x007a9664, 10, 4)]


def gv_text_address(h):
    # A world text, the game name's text (the default name), or null.
    return (WORLD_BASE + GV_TEXT, WORLD_BASE + 0x3a81, 0, WORLD_BASE + GV_TEXT)[h % 4]


GV_VALIDATE_CALLEES = {
    0x00488ac0: net_probe(),
    0x005faaa0: (2, "thiscall", gv_text_address),
    0x00496d50: (2, "thiscall", "probe", None, lambda m, ecx, a: (ecx, lobby_string_contents(m, a[0]), a[1])),
    0x004a6a30: net_probe(),
    0x0045dff0: (3, "thiscall", lambda h: (h & 0xFFFFFF00) | (h >> 8) % 2, None,
                 lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1], a[2])),
}

# Dead: 0x48adec and 0x48b142, the strlen paths for a null "" (the constant
# 0x7a7868 is tested for null before each compare).
SPECS += [
    Spec("CGameSetupDialog_Validate", 0x0048abd0, "thiscall", [], eax_mask=0xFF, presets=gv_validate_world,
         globals=gv_validate_globals, callees=GV_VALIDATE_CALLEES, exempt_blocks=(0x0048adec, 0x0048b142)),
]

# -- b3-part7: CGameLaunchDialog::CanStartGame (game_launch_can_start.cpp;
# written, not run yet). The dialog at world 0 (the lobby byte +0xcc set
# or clear). Probed: the locals' constructors and destructors, the
# settings' getters (the player count 0..4, a setup in the world), the
# setups' checks (each failing now and then), TextAddress (a text in
# S3.EXE, the constant "" or null), ShowMessageBox (its string by
# contents). The string code runs. Exempt blocks: none known yet.
# CLoadGameDialog::FillSaveGameList has in-process tests only (its spec:
# backlog, docs/todo/ui.md); CGameSetupDialog::Validate's spec is above.
B3P7_CAN_START_CALLEES = {
    0x0049e8f0: (0, "thiscall", "probe"),
    0x0049ec80: (0, "thiscall", "probe"), 0x0049edf0: (1, "thiscall", "probe"),
    0x00431900: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (1 if h % 5 else 0)),
    0x0049f540: (0, "thiscall", lambda h: h % 5),
    0x004351e0: (1, "thiscall", lambda h: WORLD_BASE + 0x2000),
    0x0049f4e0: (0, "thiscall", lambda h: h if h % 6 == 0 else 0),
    0x0049f600: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (1 if h % 5 else 0)),
    0x0049f350: (0, "thiscall", lambda h: 0 if h % 6 == 0 else h | 1),
    0x005faaa0: (2, "thiscall", lambda h: (0x0069a490, 0x007a7868, 0)[h % 3]),
    0x00496d50: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
}


def b3p7_can_start_world(rng, pool, args):
    return [(0xcc, rng.choice([0, 0, 0, 1]), 1)]


SPECS += [
    Spec("CGameLaunchDialog_CanStartGame", 0x004912d0, "thiscall", [], presets=b3p7_can_start_world, eax_mask=0xFF,
         globals=null_string_count, callees=B3P7_CAN_START_CALLEES),
]


# Menus::CDrawThread::Update 0x493880 (round c4, ui/menu_thread_update.cpp;
# run and fixed in the testing round t2). The thread at world 0 (mt_world)
# with: the menu
# state from {0x14 (the -map start), 13 (the intro video), 0x13, 4, 5, 10,
# others}, a message box flag now and then, the event queue at 0x3800 (its
# count +0x24: 0..2), the shared data at 0x3900 (its event +4 = 0x3950,
# net state +8 = 6 mostly, online +0x15c), the timer 0x3960, the drawer
# 0x3a80. Probed: the map file (constructor, Open, ReadPartySetup filling
# the players vector and both lengths, GetChunk / ReleaseChunk), StartMap
# / PromptForCD / GetCDVideoDirectory (writing a string: empty, or text at
# world 0x3c00 / 0x3c10 with reference count 2, so freeing only
# decrements), NewGame and the other GameConfig / thread members,
# PlayVideo (the path by contents), TextAddress (a text at 0x3d00),
# ShowMessageBox (its string by contents), the waits, the CScreen queue,
# PopEvent (decrements the count), the lock, NeedsRedraw, DrawAndFlip.
# The string, vector and sprintf code runs. WaitFor returns the timer or
# the shared data's event only when an event will be popped: the tick
# message (code 0x30) otherwise carries stale frame bytes in the original
# (known difference, see the .cpp). Exempt: 0x493b44 / 0x493cce (the
# constant "" 0x7a7868 tested for null) and 0x494184 (`this` null).
# The output arguments of StartMap, PromptForCD, GetCDVideoDirectory and
# PopEvent are uninitialized locals (or stale message bytes) in the
# original: recorded as "out" (mts_out_first), not by their bytes.
C4_UPDATE_QUEUE = 0x3800
C4_UPDATE_SHARED = 0x3900
C4_UPDATE_TIMER = 0x3960
C4_UPDATE_TEXTS = 0x3c00


def c4_update_world(rng, pool, args):
    out = mt_world(rng, pool, args)
    text = b"Err\0"
    out += [(0x104, rng.choice([0x14, 0x14, 0x14, 13, 13, 13, 0x13, 4, 5, 10, 0, 1, 7]), 4),
            (0x134, rng.choice([0, 0, 0, 0, 1]), 1),
            (0xe8, WORLD_BASE + C4_UPDATE_QUEUE, 4), (C4_UPDATE_QUEUE + 0x24, rng.choice([0, 0, 1, 2]), 4),
            (0xf0, WORLD_BASE + C4_UPDATE_SHARED, 4), (C4_UPDATE_SHARED + 4, WORLD_BASE + C4_UPDATE_SHARED + 0x50, 4),
            (C4_UPDATE_SHARED + 8, rng.choice([6, 6, 0, 1]), 4),
            (C4_UPDATE_SHARED + 0x15c, rng.choice([0, 1, rng.randrange(256)]), 1),
            (0xfc, WORLD_BASE + C4_UPDATE_TIMER, 4), (0x44, WORLD_BASE + 0x3a80, 4),
            (0xf4, WORLD_BASE + 0x3200, 4)]
    out += [(0x3d00 + i, b, 1) for i, b in enumerate(text)]
    for base, chars in ((C4_UPDATE_TEXTS, b"CD\0"), (C4_UPDATE_TEXTS + 0x10, b"Dir\\0"),
                        (C4_UPDATE_TEXTS + 0x20, b"map\0")):
        out += [(base, 2, 1)] + [(base + 1 + i, b, 1) for i, b in enumerate(chars)]
    return out


def c4_update_string(machine, address, text_at, length, h=0):
    """Writes a std::string at `address`: empty, or the text at world
    text_at + 1 with the reference count at text_at chosen by h: 0 or
    frozen (released by deleting it) or 2 (shared: the erase before the
    release splits it). The preset's count is 2."""
    ptr = WORLD_BASE + text_at + 1 if length else 0
    if length:
        machine.guest_write(WORLD_BASE + text_at, bytes([(2, 0, 0xFF, 2)[(h >> 8) & 3]]))
    machine.guest_write(address, bytes(4) + ptr.to_bytes(4, "little") + length.to_bytes(4, "little")
                        + length.to_bytes(4, "little"))


def c4_update_start_map(machine, ecx, args, h):
    c4_update_string(machine, args[0], C4_UPDATE_TEXTS + 0x20, 3 if h & 1 else 0, h)
    return args[0]


def c4_update_prompt(machine, ecx, args, h):
    c4_update_string(machine, args[0], C4_UPDATE_TEXTS, 2 if h & 3 else 0, h)
    return args[0]


def c4_update_directory(machine, ecx, args, h):
    c4_update_string(machine, args[0], C4_UPDATE_TEXTS + 0x10, 4, h)
    return args[0]


def c4_update_party_setup(machine, ecx, args, h):
    count = 1 + h % 6
    for vector in (args[1], args[2]):
        machine.guest_write(vector + 0x14, count.to_bytes(4, "little"))
    data = int.from_bytes(machine.guest_read(args[1] + 8, 4), "little")
    if data:
        machine.guest_write(data, b"".join((((h >> (4 + 3 * i)) & 7) + 1).to_bytes(4, "little")
                                           for i in range(count)))
    return h & 0xFFFFFF01


def c4_update_pop_event(machine, ecx, args, h):
    count_at = WORLD_BASE + C4_UPDATE_QUEUE + 0x24
    count = int.from_bytes(machine.guest_read(count_at, 4), "little")
    machine.guest_write(count_at, ((count - 1) & 0xFFFFFFFF).to_bytes(4, "little"))
    code = (0x10, 0x10, 3, (h >> 8) & 0xFF)[h & 3]
    words = [code | (h & 0xFFFFFF00)] + [(h >> (8 * i)) & 0xFFFFFFFF for i in range(1, 5)]
    machine.guest_write(args[0], b"".join(w.to_bytes(4, "little") for w in words))
    return args[0]


def c4_update_wait(machine, ecx, args, h):
    count = int.from_bytes(machine.guest_read(WORLD_BASE + C4_UPDATE_QUEUE + 0x24, 4), "little")
    if count == 0:
        return 0
    return (0, WORLD_BASE + C4_UPDATE_TIMER, WORLD_BASE + C4_UPDATE_SHARED + 0x50, h & 0xFFFFFFF0)[h & 3]


def c4_update_party_record(machine, ecx, args):
    """ReadPartySetup(0, players, computers, &flag): the vectors by their
    bytes, the flag (an output byte; its neighbours are other locals) as
    "out"."""
    return (*mt_by_contents(machine, ecx, args[:3]), "out")


def c4_update_stack_string(machine, ecx, args):
    return (lobby_string_contents(machine, args[0]), *args[1:])


C4_UPDATE_CALLEES = {
    **{a: c for a, c in MT_CALLEES.items() if a != 0x00493880},
    0x004a5a70: (1, "thiscall", "this"),                      # Dirk::CMapFile::CMapFile
    0x004a5c80: (2, "thiscall", "probe", None, c4_update_stack_string),  # Open (the name by contents)
    0x004a67c0: (4, "thiscall", "probe", c4_update_party_setup, c4_update_party_record),
    0x004a60f0: (2, "thiscall", "probe"), 0x004a6310: (2, "thiscall", "probe"),
    0x00413c20: (1, "thiscall", "probe", c4_update_start_map, mts_out_first),
    0x00413bd0: (0, "thiscall", "probe"), 0x00413d50: (0, "thiscall", "probe"),
    0x00431ab0: (13, "thiscall", "probe", None, mt_by_contents),  # GameSettings::NewGame
    0x00497040: (3, "thiscall", "probe", c4_update_prompt, mts_out_first),
    0x00412c30: (2, "thiscall", "probe", c4_update_directory, mts_out_first),
    0x004988d0: (1, "thiscall", lambda h: (h & 0xFFFF0000) if h & 1 else h, None, c4_update_stack_string),
    0x005faaa0: (2, "thiscall", lambda h: WORLD_BASE + 0x3d00),
    0x00496d50: (2, "thiscall", "probe", None, c4_update_stack_string),
    0x0040d0e0: (0, "thiscall", "probe"),                     # App::WaitTime (fastcall, ECX = 6)
    0x00463100: (2, "thiscall", "probe", c4_update_wait),
    0x00417f50: (0, "thiscall", lambda h: h & 1), 0x00417df0: (0, "thiscall", "probe"),
    0x00496c50: (1, "thiscall", "probe", c4_update_pop_event, mts_out_first),
    0x004672d0: (0, "thiscall", lambda h: WORLD_BASE + 0x3990),
    0x0060da00: (1, "thiscall", "this"), 0x0060da20: (0, "thiscall", "probe"),
    0x004681d0: (0, "thiscall", "probe"),
    0x00415830: (0, "thiscall", "probe"), 0x00497e50: (1, "thiscall", "probe"),
    0x00610960: (1, "thiscall", "throw"),                     # Win32::ThrowOutOfMemory (fastcall)
}

SPECS += [
    Spec("MenuDrawThread_Update", 0x00493880, "fastcall", [one_of(WORLD_BASE), anything, one_of(0, 0, 1, 0x100)],
         presets=c4_update_world, callees=C4_UPDATE_CALLEES, virtuals={**MT_VIRTUALS, 0x08: 5},
         new_fails=0.1, new_fails_size=0x134,
         # (and, after the out-of-line or inlined erase(0, npos) that splits a
         # shared buffer, the temporaries' release decrements 0x493a8e,
         # 0x493b9e, 0x493d2f, 0x493e5f and _Grow(0) returning true 0x493e0c)
         exempt_blocks=(0x00493b44, 0x00493cce, 0x00494184,
                        0x00493a8e, 0x00493b9e, 0x00493d2f, 0x00493e5f, 0x00493e0c)),
]
# Menus::CDrawThread::OnStart 0x4932e0 (b3-part6, ui/menu_thread_start.cpp;
# spec written in the testing round t2). The thread at world 0 (mt_world)
# in the states 0, 13 (the startup map check), 14 / 15 (a game ended), 18
# (load game) or others; +0xf0's object at world 0x3700 (its +4 goes into
# the waitable list); the waitable list (+0x118) without or with a link
# allocator (+0x128: a probe at the int3 padding 0x63fe2c, fastcall with
# the size in ECX, sometimes null). Probed: time / srand, the graphics and
# sound data constructors, CGameDrawThread::OnStart, the drawer's getter,
# InitDialogs, the three screen constructors (the dialog object of
# mt_world, vbptr at +4), StartMap (a string: empty or "map", recorded as
# "out"), the compare with "" (a probe), the config byte getter, the
# timer, the link constructor (its argument, a pointer to a stack dword,
# by that dword), the list's insert and error hook, dynamic_cast,
# SetCursor, DebugLog (keeps EAX: a bare ret) and ThrowOutOfMemory (a
# throw). Operator new fails now and then (the ThrowOutOfMemory paths).
MDS_ALLOCATOR = 0x0063FE2C


def mds_world(rng, pool, args):
    out = mt_world(rng, pool, args)
    out += [(0x104, rng.choice([0, 13, 13, 13, 14, 15, 18, rng.randrange(30)]), 4),
            (0xf0, WORLD_BASE + 0x3700, 4), (0x3704, rng.getrandbits(32), 4),
            (0xfc, rng.getrandbits(32), 4), (0xe8, rng.getrandbits(32), 4),
            (0x118 + 0x10, rng.choice([0, MDS_ALLOCATOR]), 4)]
    out += [(C4_UPDATE_TEXTS + 0x20, 2, 1)] + [(C4_UPDATE_TEXTS + 0x21 + i, b, 1) for i, b in enumerate(b"map\0")]
    return out


def mds_link_record(machine, ecx, args):
    """The link constructor's argument: a stack dword (the timer)."""
    return (int.from_bytes(machine.guest_read(args[0], 4), "little"),)


MDS_CALLEES = {
    **{a: c for a, c in MT_CALLEES.items() if a != 0x004932e0},
    0x0061f6a7: (1, "cdecl", "probe"), 0x0061f7f5: (1, "cdecl", "probe"),        # time, srand
    0x005f67c0: (0, "thiscall", "this"), 0x005fdb60: (0, "thiscall", "this"),     # CGraphicsData, CSoundData
    0x00610960: (1, "thiscall", "throw"),                                         # Win32::ThrowOutOfMemory
    0x005b65d0: (0, "thiscall", "probe"),                                         # CGameDrawThread::OnStart
    0x00491820: net_probe(2, "thiscall", mt_dialog_object), 0x0047a320: net_probe(3, "thiscall", mt_dialog_object),
    0x00474010: net_probe(3, "thiscall", mt_dialog_object),
    0x00413c20: (1, "thiscall", "probe", c4_update_start_map, mts_out_first),     # GameConfig::StartMap
    0x0040a140: (4, "thiscall", lambda h: 0 if h & 1 else h),                     # compare(0, size, "", 0)
    0x0049f4c0: (0, "thiscall", lambda h: h & 0xFFFF0101),                        # GameConfig byte +0x60
    0x0060d040: (3, "thiscall", "probe"), 0x0060d3a0: (1, "thiscall", "probe"),   # CTimer Create, StartPeriodic
    0x00473270: (1, "thiscall", "probe", None, mds_link_record),                  # the timer's link
    0x0060b430: (1, "thiscall", "probe"), 0x0059f200: (0, "thiscall", "probe"),   # WCIsvList insert, error hook
    0x00428720: (1, "cdecl", "probe", _os_keep_eax),                              # DebugLog (a bare ret)
    MDS_ALLOCATOR: (0, "thiscall", lambda h: 0 if h % 5 == 0 else WORLD_BASE + 0x3780 + 8 * (h & 7)),
}

SPECS += [
    # One allocation size fails per case (the two data objects, the three
    # screens, a link). Exempt: the null test of the constant "" 0x7a7868
    # in the inlined compare (0x493463 .. 0x4934a0) and, in the temporary's
    # inlined erase(0, npos), _Grow(0) returning true (0x4934f4).
    Spec("MenuDrawThread_OnStart", 0x004932e0, "fastcall", [one_of(WORLD_BASE), anything],
         presets=mds_world, callees=MDS_CALLEES, virtuals=MT_VIRTUALS, new_fails=0.3,
         new_fails_size=(0xc44, 0x14c, 0x98c, 0x75c, 0x934, 8),
         exempt_blocks=(0x00493463, 0x00493475, 0x00493477, 0x00493487, 0x0049348c, 0x00493490, 0x00493494,
                        0x00493499, 0x004934a0, 0x004934f4)),
]
# -- c6: Menus::priv::CDrawer::SetCursor 0x4986b0 (menu_drawer_cursor.cpp;
# run and passing since t3). Modelled on CDrawer_SetMouseCursor (graphics.py).
# The drawer at world 0: the current cursor +0xa0 -1 or 0..12 or random,
# the mouse surface +0x94 null (PostMessageA, an API probe, with the table
# 0x6577ac) or a scratch object whose +8 is a COM interface (Unlock slot
# 0x80 returns DD_OK / DDERR_SURFACELOST / another error); Hide, Show,
# SetHotspot, Clear, AnimationPointer (writes the list), Lock (writes
# lpSurface), DrawSprite and CheckResult probed; Point16::Negate runs.
# Exempt: the catch (...) handler (only an exception thrown by Negate or
# DrawSprite reaches it; covered by the in-process test).
# PlayVideo 0x4988d0: see its spec below (t3 added the API probes).
C6_CURSOR_LIST = SCRATCH
C6_CURSOR_MOUSE = SCRATCH + 2 * SCRATCH_SLOT_BYTES
C6_CURSOR_IFACE = SCRATCH + 3 * SCRATCH_SLOT_BYTES
C6_CURSOR_PIXELS = SCRATCH + 4 * SCRATCH_SLOT_BYTES


def c6_cursor_value(rng):
    return rng.choice([rng.randrange(-2, 13), rng.randrange(-2, 13), rng.getrandbits(32)]) & 0xFFFFFFFF


def c6_cursor_drawer(rng, pool, args):
    current = 0xFFFFFFFF if rng.random() < 0.3 else c6_cursor_value(rng)
    mouse = 0 if rng.random() < 0.3 else WORLD_BASE + C6_CURSOR_MOUSE
    fields = [(0xa0, current, 4), (0x94, mouse, 4), (0x98, 0x10000000 + rng.getrandbits(20) * 4, 4),
              (0x0c, rng.getrandbits(32), 4),
              (C6_CURSOR_MOUSE + 8, WORLD_BASE + C6_CURSOR_IFACE, 4), (C6_CURSOR_IFACE, FAKE_VTABLE, 4),
              (C6_CURSOR_LIST + 7, rng.choice([rng.randrange(13), rng.randrange(13), rng.getrandbits(8)]), 1)]
    for frame in range(13):
        fields.append((C6_CURSOR_LIST + 8 + 4 * frame, 0x100 + 4 * rng.randrange(0x300), 4))
    return fields


def c6_cursor_animation_effect(machine, ecx, args, h):
    machine.guest_write(args[0], struct.pack("<I", WORLD_BASE + C6_CURSOR_LIST))
    return args[0]


def c6_cursor_lock_effect(machine, ecx, args, h):
    machine.guest_write(args[1] + 0x24, struct.pack("<I", WORLD_BASE + C6_CURSOR_PIXELS + 2 * (h % 16)))
    return 0


def c6_cursor_draw_record(machine, ecx, args):
    # (probed as stdcall: ECX, a stack local's address, is read for the image it holds)
    from unicorn.x86_const import UC_X86_REG_ECX
    image = struct.unpack("<I", bytes(machine.guest_read(machine.uc.reg_read(UC_X86_REG_ECX), 4)))[0]
    return (image, bytes(machine.guest_read(args[0] + 0x24, 4)), bytes(machine.guest_read(args[1], 4)),
            bytes(machine.guest_read(args[2], 16)), args[3], args[4])


def c6_cursor_com_result(h):
    return (0, 0, 0x887601C2, 0x887601C2, 0x88760005)[h % 5]


C6_CURSOR_CALLEES = {
    0x005faaf0: (2, "thiscall", "probe", c6_cursor_animation_effect, lambda m, ecx, a: (a[1],)),  # AnimationPointer
    0x00469190: (0, "thiscall", "probe"),   # CMouseSurface::Hide
    0x00469160: (0, "thiscall", "probe"),   # CMouseSurface::Show
    0x00469130: (2, "thiscall", "probe"),   # CMouseSurface::SetHotspot(x, y)
    0x00469310: (0, "thiscall", "probe"),   # CMouseSurface::Clear
    0x005bf050: (3, "thiscall", "probe", c6_cursor_lock_effect, lambda m, ecx, a: (a[0], a[2])),  # CSurface::Lock
    0x005fadb0: (5, "stdcall", "probe", None, c6_cursor_draw_record),  # GfxDword::DrawSprite (thiscall, ret 14h)
    0x005bf2e0: (2, "thiscall", "probe", lambda m, ecx, args, h: args[0]),  # CSurface::CheckResult
}


def c6_cursor_argument(rng, pool):
    return c6_cursor_value(rng)


SPECS += [
    Spec("MenuDrawer_SetCursor", 0x004986b0, "thiscall", [c6_cursor_argument], presets=c6_cursor_drawer,
         callees=C6_CURSOR_CALLEES, virtuals={0x80: (2, {}, {"com": True, "returns": c6_cursor_com_result})},
         # Exempt: the catch (...) handler 0x498819..0x498866 (unlock, once
         # more when lost, rethrow): only an exception thrown by Negate or
         # DrawSprite reaches it; the in-process test throws there.
         exempt_blocks=(0x00498819, 0x00498848, 0x00498862)),
]

# -- t3: Menus::priv::CDrawer::InitSurfaces 0x497ef0 with its tail 0x49859c
# (menu_drawer_surfaces.cpp). Built on the in-game CDrawer_InitSurfaces
# spec (graphics.py: IS_CALLEES, is_world, is_globals: the surfaces'
# constructors, Lock, CheckResult, the lock objects, the config bytes).
# The drawer at world 0: graphics +0x98 and sound +0x9c world objects
# (GetSetNumber 0x5ff4e0 runs: the sound's +0x148 is -1, 0..11 or any), the
# window +0xc. The config getters / setters run. Probed besides: DDBlt (its
# DDBLTFX by the two fields the original sets: dwSize, dwFillColor; the
# rest are frame leftovers), AnimationPointer (gives the list at 0x6000),
# DrawSprite (as for SetCursor), CSoundData::Close, the mouse surface's
# Hide / Clear / SetPosition, SetCursor and ThrowWin32Error (the location
# by contents). API probes: PostMessageA, GetCursorPos, GetLastError.
MIS_GRAPHICS = 0x5400
MIS_SOUND = 0x5000
MIS_LIST = 0x6000


def mis_world(rng, pool, args):
    out = is_world(rng, pool, args)
    out += [(0x98, WORLD_BASE + MIS_GRAPHICS, 4), (0x9c, WORLD_BASE + MIS_SOUND, 4), (0x0c, rng.getrandbits(32), 4),
            (MIS_SOUND + 0x148, rng.choice([0xFFFFFFFF, rng.randrange(12), rng.randrange(12), rng.getrandbits(32)]), 4),
            (MIS_LIST + 8, 0x40 + 4 * rng.randrange(0x40), 4)]
    return out


def mis_animation_effect(machine, ecx, args, h):
    machine.guest_write(args[0], struct.pack("<I", WORLD_BASE + MIS_LIST))
    return args[0]


def mis_blt_record(machine, ecx, args):
    return (*args[:4], bytes(machine.guest_read(args[4], 4)), bytes(machine.guest_read(args[4] + 0x50, 4)))


MIS_CALLEES = {
    **IS_CALLEES,
    0x005bf0c0: (5, "thiscall", "probe", None, mis_blt_record),                   # CSurface::DDBlt
    0x005faaf0: (2, "thiscall", "probe", mis_animation_effect, lambda m, ecx, a: (a[1],)),  # AnimationPointer
    0x005fadb0: (5, "stdcall", "probe", None, c6_cursor_draw_record),            # GfxDword::DrawSprite
    0x005ff1c0: (0, "thiscall", "probe"),                                         # CSoundData::Close
    0x00469190: (0, "thiscall", "probe"),                                         # CMouseSurface::Hide
    0x00469310: (0, "thiscall", "probe"),                                         # CMouseSurface::Clear
    0x004691e0: (2, "thiscall", "probe"),                                         # CMouseSurface::SetPosition
    0x004986b0: (1, "thiscall", "probe"),                                         # SetCursor
    0x00610de0: (3, "thiscall", "throw", None, lambda m, ecx, a: pv_thrower_record(m, ecx, a)),  # ThrowWin32Error
}

SPECS += [
    Spec("MenuDrawer_InitSurfaces", 0x00497ef0, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, 0x100, rng.getrandbits(32)])],
         presets=mis_world, globals=is_globals, callees=MIS_CALLEES, virtuals=IS_VIRTUALS, new_fails=0.1,
         new_fails_size=(0x50, 0xc4),
         # Exempt: the back surface's out-of-memory check (0x49806e /
         # 0x498080: its size 0x50 is the primary's, which fails first); in
         # the VERIFY location's inlined frees the temporaries' buffers
         # freed while the location still shares them (0x49838b, 0x4983b6);
         # 0x498404..0x4984d6, the location destroyed after ThrowWin32Error
         # as if it returned; the catch (...) around the cursor image
         # (0x498502..0x49854e) and the catch (CDirectDrawException*) around
         # the mouse surface (0x49855e..0x498582): only through exceptions.
         # The in-process test covers the back surface's failure and both
         # handlers (stubs throw, Create throws a CDirectDrawException*).
         exempt_blocks=(0x0049806e, 0x00498080, 0x0049838b, 0x004983b6, 0x00498404, 0x00498418, 0x0049841f,
                        0x00498424, 0x0049844f, 0x00498479, 0x0049847c, 0x00498483, 0x00498485, 0x00498489,
                        0x004984ad, 0x004984b7, 0x004984ba, 0x004984c2, 0x004984cc, 0x004984d0, 0x004984d6,
                        0x00498502, 0x00498534, 0x0049854e, 0x0049855e, 0x00498564, 0x0049857c, 0x00498582)),
]

# -- t3: Menus::priv::CDrawer::PlayVideo 0x4988d0 (menu_drawer_video.cpp).
# The drawer at world 0 (vtable FAKE_VTABLE, slot 5 (+0x14) recorded, the
# window +0xc), the file a std::string at world 0x200 (text at 0x240 or a
# null pointer). Probed: SetCursor 0x4986b0, ThrowWin32Error (the VERIFY:
# the location string by contents, not its allocator byte, an
# uninitialized frame byte in the original). API probes: SendMessageA,
# wsprintfA, mciSendStringA (results and answers by the hash),
# GetClientRect, ClientToScreen (fails one call in four), MoveWindow,
# GetLastError; DebugLog recorded by the emulator. atoi and the string code
# run.
PV_FILE = 0x200
PV_TEXT = 0x240


def pv_world(rng, pool, args):
    text = rng.choice([b"", b"Intro.avi", b"Video/Mission01.avi", bytes(rng.randint(0x21, 0x7e) for _ in range(40))])
    pointer = 0 if not text and rng.random() < 0.5 else WORLD_BASE + PV_TEXT
    out = [(0, FAKE_VTABLE, 4), (0x0c, rng.getrandbits(32), 4),
           (PV_FILE + 4, pointer, 4), (PV_FILE + 8, len(text), 4), (PV_FILE + 12, len(text), 4)]
    out += [(PV_TEXT + i, b, 1) for i, b in enumerate(text + b"\0")]
    return out


def pv_thrower_record(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_EDX
    return (ecx, machine.uc.reg_read(UC_X86_REG_EDX), args[0], args[1], lobby_string_contents(machine, args[2]))


SPECS += [
    Spec("MenuDrawer_PlayVideo", 0x004988d0, "thiscall", [one_of(WORLD_BASE + PV_FILE)], presets=pv_world,
         globals=empty_text, virtuals={0x14: 1},
         callees={0x004986b0: (1, "thiscall", "probe"),                                   # SetCursor
                  0x00610de0: (3, "thiscall", "throw", None, pv_thrower_record)},       # ThrowWin32Error
         # Exempt: the alias's c_str() null checks before the wsprintfA calls
         # (0x4989ec, 0x498a10, 0x498a30: the alias is "test", never empty);
         # 0x498bdd, the location destroyed after ThrowWin32Error as if it
         # returned; in the alias's inlined erase / free the branches a
         # buffer no other string shares never takes (0x498cb1 / 0x498cb6
         # shared or frozen, 0x498d13 a non-zero size after erase(0, npos),
         # 0x498d2e / 0x498d33 a shared count).
         exempt_blocks=(0x004989ec, 0x00498a10, 0x00498a30, 0x00498bdd, 0x00498cb1, 0x00498cb6, 0x00498d13,
                        0x00498d2e, 0x00498d33)),
]

# -- c6: CLoadGameDialog::FillSaveGameList 0x47b1d0 (load_game_save_list.cpp;
# written, not run yet). The dialog at world 0: the header vector +0xe4's
# data a world block (0x3000), its length counted by the probed insert
# 0x499980 (which copies the chunk there, up to 8); the index check
# 0x499840 returns its index. Probed: the name vector (insert by string
# contents), the map file (GetChunk: null or one of four world chunks with
# versions around 150 / random and missions -1, 98, 0..79), _findfirst /
# _findnext (names "sN.sav" written into the find data; -1 now and then),
# _findclose, localtime (a world address), strftime (writes a fixed text),
# the list view (SetCellText by contents), TextAddress (as for
# FillCampaignList). sprintf and the string code run. Exempt blocks (t1),
# all dead: 0x47b2f0 the pattern's null-buffer substitution (the pattern
# "...Save\*.sav" always has a buffer); 0x47bc33..0x47bc7b the inlined
# element check's out-of-range path for the last campaign (the row index
# is below the length by the loop condition); 0x47bde9, 0x47be87,
# 0x47beee the inlined erase's _Eos after _Grow(0, false), which returns
# false for length 0.
C6_SAVE_HEADERS = 0x3000
C6_SAVE_CHUNKS = 0x2000


def c6_cstring(machine, address, limit=64):
    data = bytes(machine.guest_read(address, limit))
    return data.split(b"\0", 1)[0]


def c6_save_insert_effect(machine, ecx, args, h):
    length = struct.unpack("<I", bytes(machine.guest_read(ecx + 0x14, 4)))[0]
    if length < 8:
        record = bytes(machine.guest_read(args[1], 0x120))
        machine.guest_write(WORLD_BASE + C6_SAVE_HEADERS + 0x120 * length, record)
        machine.guest_write(ecx + 0x14, struct.pack("<I", length + 1))
    return h


def c6_save_find_name(machine, find_data, h):
    machine.guest_write(find_data + 0x14, b"s%d.sav\0" % (h % 1000))


def c6_save_find_first(machine, ecx, args, h):
    if h % 6 == 0:
        return 0xFFFFFFFF
    c6_save_find_name(machine, args[1], h)
    return 0x77


def c6_save_find_next(machine, ecx, args, h):
    if h % 3 == 0:
        return 0xFFFFFFFF
    c6_save_find_name(machine, args[1], h)
    return 0


def c6_save_strftime(machine, ecx, args, h):
    machine.guest_write(args[0], b"08.12.26 10:00\0")
    return 14


C6_SAVE_CALLEES = {
    0x0040a580: (1, "thiscall", "probe"),   # names resize
    0x004148a0: (2, "thiscall", "probe", None, lambda m, ecx, a: (a[0], lobby_string_contents(m, a[1]))),
    0x00499790: (1, "thiscall", "probe"),   # headers resize
    0x00499980: (2, "thiscall", "probe", c6_save_insert_effect,
                 lambda m, ecx, a: (a[0], bytes(m.guest_read(a[1], 0x40)))),
    0x00499840: (1, "thiscall", "probe", lambda m, ecx, args, h: args[0]),
    0x004a5a70: (1, "thiscall", "probe"), 0x004a5b50: (0, "thiscall", "probe"),
    0x004a5c80: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x004a5f40: (0, "thiscall", "probe"),
    0x004a60f0: (2, "thiscall", lambda h: (0, WORLD_BASE + C6_SAVE_CHUNKS, WORLD_BASE + C6_SAVE_CHUNKS + 0x120,
                                           WORLD_BASE + C6_SAVE_CHUNKS + 0x240,
                                           WORLD_BASE + C6_SAVE_CHUNKS + 0x360)[h % 5]),
    0x006210de: (2, "cdecl", "probe", c6_save_find_first, lambda m, ecx, a: (c6_cstring(m, a[0]),)),
    0x006211ab: (2, "cdecl", "probe", c6_save_find_next, lambda m, ecx, a: (a[0],)),
    0x00621273: (1, "cdecl", "probe"),
    0x0061f547: (1, "cdecl", lambda h: WORLD_BASE + 0x3a00, None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),
    0x0062082c: (4, "cdecl", "probe", c6_save_strftime, lambda m, ecx, a: (a[1], c6_cstring(m, a[2]), a[3])),
    0x00423a20: (0, "thiscall", "probe"), 0x00423d30: (5, "thiscall", "probe"),
    0x004240f0: (2, "thiscall", "probe"), 0x00425110: (1, "thiscall", "probe"),
    0x004245c0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], a[1], lobby_string_contents(m, a[2]))),
    0x005faaa0: (2, "thiscall", lambda h: (0x0069a490, 0x007a7868)[h % 2]),
}


def c6_save_world(rng, pool, args):
    fields = [(0xe4 + 8, WORLD_BASE + C6_SAVE_HEADERS, 4)]
    for chunk in range(4):
        at = C6_SAVE_CHUNKS + 0x120 * chunk
        fields.append((at + 8, rng.choice([149, 150, 150, 200, rng.getrandbits(32)]), 4))
        fields.append((at + 0x14, rng.choice([0xFFFFFFFF, 98, rng.randrange(80)]), 4))
        fields.append((at + 0x20, rng.choice([0, 0x41, 0x61]), 1))
    return fields


SPECS += [
    Spec("CLoadGameDialog_FillSaveGameList", 0x0047b1d0, "thiscall", [], presets=c6_save_world,
         globals=null_string_count, callees=C6_SAVE_CALLEES,
         exempt_blocks=(0x0047b2f0, 0x0047bc33, 0x0047bc37, 0x0047bc4c, 0x0047bc59, 0x0047bc5d, 0x0047bc71,
                        0x0047bc75, 0x0047bc79, 0x0047bc7b, 0x0047bde9, 0x0047be87, 0x0047beee), eax_mask=0),
]

# -- t1: CMapSelectDialog::FillMapList 0x4821a0 (map_select_fill_list.cpp).
# The dialog at world 0: the two name vectors (+0x257c, +0x2598) empty
# WCValOrderedVector<String>s (vtable 0x655440, growth 5), the map type
# +0x2618 0 (random), 4 (saved games) or a map folder, the folder +0x261c
# and the selected name +0x262c world strings (or empty). The local sorted
# and long vectors, the string code and the vectors' members run. Probed:
# SetCursor, the map file (GetChunk: null or the name chunk 0x2800 / the
# GUID chunk 0x2a00; the name chunk's version around 150 and
# g_versionNumber), _findfirst / _findnext (names written into the find
# data: for saved games "<one of two GUIDs>.mps" or a name that matches
# none; else "gN.map"), _findclose, localtime, strftime (a fixed text),
# the list box (AddItem by contents). UuidToStringA / RpcStringFreeA are
# API probes (the GUID text of the chunk's 16 bytes). Exempt blocks, all
# dead: 0x48243d the null check of the literal "" (a constant address);
# 0x482466 the pattern's null-buffer substitution (the pattern always ends
# in "\*.map" / "\*.mps", so it has a buffer); 0x482525 the find call for
# the first file (the local sorted vector is still empty then; the later
# files' copy of it is covered).
T1_MAP_NAME_CHUNK = 0x2800
T1_MAP_GUID_CHUNK = 0x2a00
T1_MAP_GUIDS = (bytes(range(16)), bytes(range(0xf0, 0x100)))


def t1_map_guid_text(guid):
    d1, d2, d3 = struct.unpack("<IHH", guid[:8])
    return ("%08x-%04x-%04x-%s-%s" % (d1, d2, d3, guid[8:10].hex(), guid[10:].hex())).encode()


def t1_map_find_name(machine, find_data, h):
    map_type = struct.unpack("<I", bytes(machine.guest_read(WORLD_BASE + 0x2618, 4)))[0]
    if map_type == 4:
        name = (t1_map_guid_text(T1_MAP_GUIDS[0]), t1_map_guid_text(T1_MAP_GUIDS[1]), b"g%d" % (h % 4))[h % 3] + b".mps"
    else:
        name = b"g%d.map" % (h % 4)
    machine.guest_write(find_data + 0x14, name + b"\0")


def t1_map_find_first(machine, ecx, args, h):
    if h % 6 == 0:
        return 0xFFFFFFFF
    t1_map_find_name(machine, args[1], h >> 3)
    return 0x55


def t1_map_find_next(machine, ecx, args, h):
    if h % 3 == 0:
        return 0xFFFFFFFF
    t1_map_find_name(machine, args[1], h >> 3)
    return 0


def t1_map_get_chunk(machine, ecx, args, h):
    if h % 6 == 0:
        return 0
    return WORLD_BASE + (T1_MAP_GUID_CHUNK if args[0] == 0x1a else T1_MAP_NAME_CHUNK)


T1_MAP_CALLEES = {
    0x00497d20: (1, "thiscall", "probe"),   # SetCursor
    0x004a5a70: (1, "thiscall", "probe"), 0x004a5b50: (0, "thiscall", "probe"),
    0x004a5c80: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x004a60f0: (2, "thiscall", "probe", t1_map_get_chunk),
    0x004a6310: (2, "thiscall", "probe"), 0x004a5f40: (0, "thiscall", "probe"),
    0x006210de: (2, "cdecl", "probe", t1_map_find_first, lambda m, ecx, a: (c6_cstring(m, a[0]),)),
    0x006211ab: (2, "cdecl", "probe", t1_map_find_next, lambda m, ecx, a: (a[0],)),
    0x00621273: (1, "cdecl", "probe"),
    0x0061f547: (1, "cdecl", lambda h: WORLD_BASE + 0x2b00, None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),
    0x0062082c: (4, "cdecl", "probe", c6_save_strftime, lambda m, ecx, a: (a[1], c6_cstring(m, a[2]), a[3])),
    0x0041f1e0: (0, "thiscall", "probe"),
    0x0041f250: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x00420d60: (1, "thiscall", "probe"),
}


def t1_map_string(rng, offset, buffer):
    """A world string at `offset` (empty a quarter of the time) whose text
    lies at `buffer` (count byte before it)."""
    if rng.random() < 0.25:
        return [(offset + 4 * i, 0, 4) for i in range(4)]
    text = bytes(rng.choice(b"abcxyz") for _ in range(rng.randrange(1, 6)))
    return [(buffer, rng.choice([0, 1, 0xfe, 0xff]), 1), (buffer + 1, int.from_bytes(text + b"\0", "little"), len(text) + 1),
            (offset, 0, 4), (offset + 4, WORLD_BASE + buffer + 1, 4), (offset + 8, len(text), 4),
            (offset + 12, len(text), 4)]


def t1_map_world(rng, pool, args):
    out = []
    for vector in (0x257c, 0x2598):
        out += [(vector, 0x00655440, 4)] + [(vector + k, 0, 4) for k in range(4, 0x18, 4)] + [(vector + 0x18, 5, 4)]
    out.append((0x2618, rng.choice([0, 4, 4, 1, 2]), 4))
    out += t1_map_string(rng, 0x261c, 0x2c00)
    out += t1_map_string(rng, 0x262c, 0x2c80)
    out.append((T1_MAP_NAME_CHUNK + 8, rng.choice([149, 150, 150, 200, rng.getrandbits(32)]), 4))
    out.append((T1_MAP_GUID_CHUNK + 0xc, int.from_bytes(rng.choice(T1_MAP_GUIDS), "little"), 16))
    return out


SPECS += [
    Spec("CMapSelectDialog_FillMapList", 0x004821a0, "thiscall", [], presets=t1_map_world,
         globals=null_string_count, callees=T1_MAP_CALLEES,
         exempt_blocks=(0x0048243d, 0x00482466, 0x00482525), eax_mask=0),
]


# -- t5 (testing round): CConnectionDialog::OnProviderSelected 0x47db90
# (connection_provider_selected.cpp). The dialog at world 0: the shared
# data (+0xc0) at 0x800 (busy byte +0x14 a fifth of the time; lpNetToEvent
# +0 -> 0x900 whose handle +8 is random; the shortcut list +0x18 with
# FAKE_VTABLE (slot 1: the grow notification), data at 0x1000, capacity 0
# or 4, length 0..4), the address edit +0x154 null or at 0x3000 (vbptr +4
# -> vbtable 0x3100, element at 0x3200). Probed: IndexCheck (h % 4),
# SameConnection (AL 1 a quarter of the time), the error hook, resize
# (failing a third of the time), GetServiceProvider (DPSPGUID_TCPIP or a
# world GUID), ShowChild, the shortcut's constructor / operator= /
# destructor, the lock, TextAddress, ShowMessageBox; PulseEvent is an API
# probe. ThrowWin32Error never returns: probed as a thrower, its location
# string by contents (its allocator byte is the original's uninitialized
# frame byte [esp+0x13], docs/reimplementation_notes.md). Exempt: the
# location's erase after ThrowWin32Error returned (0x47df1d, unreachable).
def t5ps_world(rng, pool, args):
    length = rng.choice([0, 1, 2, 3, 4])
    out = [(0xc0, WORLD_BASE + 0x800, 4), (0x814, 1 if rng.random() < 0.2 else 0, 1),
           (0x800, WORLD_BASE + 0x900, 4),
           (0x818, FAKE_VTABLE, 4), (0x820, WORLD_BASE + 0x1000, 4),
           (0x824, rng.choice([0, 4, 4]) if length == 0 else 4, 4), (0x82c, length, 4)]
    if rng.random() < 0.25:
        out.append((0x154, 0, 4))
    else:
        out += [(0x154, WORLD_BASE + 0x3000, 4), (0x3004, WORLD_BASE + 0x3100, 4), (0x3104, 0x1fc, 4)]
    return out


def t5_thrower_record(machine, ecx, args):
    """ThrowWin32Error: ECX, EDX, line, code, the location by contents."""
    from unicorn.x86_const import UC_X86_REG_EDX
    return (ecx, machine.uc.reg_read(UC_X86_REG_EDX), args[0], args[1], lobby_string_contents(machine, args[2]))


T5_THROW_WIN32 = (3, "thiscall", "throw", None, t5_thrower_record)

T5PS_CALLEES = {
    0x004684c0: (1, "thiscall", lambda h: h % 4),
    0x005ba970: (1, "thiscall", lambda h: (h & 0xFFFFFF00) | (1 if h % 4 == 0 else 0)),
    0x0059f200: net_probe(),
    0x004685b0: (1, "thiscall", lambda h: 0 if h % 3 == 0 else 1),
    0x005bac80: (0, "thiscall", lambda h: 0x0065b4f8 if h % 2 else WORLD_BASE + 0x1800),
    0x00417090: net_probe(2),
    0x005ba300: (0, "thiscall", "this"),
    0x005ba9c0: (1, "thiscall", "this", None, lambda m, ecx, a: (_t5_stack(a[0]),)), 0x005ba7b0: net_probe(),
    0x00610de0: T5_THROW_WIN32,
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00496d50: P1_MESSAGE_BOX,
}

SPECS += [
    Spec("CConnectionDialog_OnProviderSelected", 0x0047db90, "thiscall",
         [anything, lambda rng, pool: rng.choice([rng.randrange(-2, 6) & 0xFFFFFFFF, rng.getrandbits(32)])],
         presets=t5ps_world, globals=null_string_count, callees=T5PS_CALLEES, virtuals={4: 1},
         exempt_blocks=(0x0047df1d,), eax_mask=0),
]


# -- t5 (testing round): CConnectionDialog::OnJoinGame 0x47f480
# (connection_join_game.cpp). The dialog at world 0: the shared data
# (+0xc0) at 0x800 (busy byte +0x14 a fifth of the time; lpNetToEvent +0
# a world address given to the probed CEvent::Pulse; the session
# description +0xcc: its name pointer +0x30 null or "game" at 0x2800, the
# build values +0x40 / +0x44 g_buildInfo's (0x11 / 0x22) mostly, the
# flags +0x4c with the Amazons bit at random; the session's name string
# +0x11c empty or "s" at 0x2840; the game name +0x12c and the player name
# +0x13c empty), the dialog's vbptr +4 leading to sf_element(0).
# g_debugSwitch 0 mostly. Probed: GetText (p1_get_text), the player name
# setter, GetSelection (-1 a quarter of the time), HasAmazons, PromptForCD
# (p1_get_text's answers), TextAddress, ShowMessageBox, the lock, Pulse
# and PostCommand. The session's constructor / destructor and the string
# code run. Exempt: the `je` on the constant "" (never null) of the
# player name's inlined compare (0x47f9af).
def t5jg_world(rng, pool, args):
    good = rng.random() < 0.8
    out = [(0xc0, WORLD_BASE + 0x800, 4), (0x814, 1 if rng.random() < 0.2 else 0, 1),
           (0x800, WORLD_BASE + 0x2000, 4),
           (0x8cc + 0x30, rng.choice([0, WORLD_BASE + 0x2800]), 4), (0x2800, 0x656d6167, 4), (0x2804, 0, 1),
           (0x8cc + 0x40, 0x11 if good else rng.getrandbits(32), 4), (0x8cc + 0x44, 0x22 if good else 7, 4),
           (0x8cc + 0x4c, rng.getrandbits(32), 4),
           (4, WORLD_BASE + SF_VBTABLE, 4), (SF_VBTABLE + 4, sf_element(0) - 4, 4)]
    out += [(0x92c + 4 * i, 0, 4) for i in range(4)] + [(0x93c + 4 * i, 0, 4) for i in range(4)]
    if rng.random() < 0.5:
        out += [(0x91c + 4 * i, 0, 4) for i in range(4)]
    else:
        out += [(0x2840, 0x00007300 | rng.choice([0, 1, 0xff]), 4), (0x91c, 0, 4),
                (0x920, WORLD_BASE + 0x2841, 4), (0x924, 1, 4), (0x928, 1, 4)]
    return out


def t5jg_globals(rng, pool, args):
    return [(0x007a8000, 0x11, 4), (0x007a8004, 0x22, 4), (0x007e916c, rng.choice([0, 0, 0, 1]), 4)] + \
        null_string_count(rng, pool, args)


T5JG_CALLEES = {
    0x00418a10: (1, "thiscall", "probe", p1_get_text, lambda m, ecx, a: ()),
    0x00412130: (1, "thiscall", "probe", None, P1_STRING_ARG(0)),
    0x0041f3a0: (0, "thiscall", lambda h: 0xFFFFFFFF if h & 3 == 0 else h & 0xff),
    0x00413bd0: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | ((h >> 5) & 1)),
    0x00497040: (3, "thiscall", "probe", p1_get_text, lambda m, ecx, a: (a[1], a[2])),
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00496d50: P1_MESSAGE_BOX,
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x0047fc80: net_probe(), 0x00416140: net_probe(2),
}

SPECS += [
    Spec("CConnectionDialog_OnJoinGame", 0x0047f480, "thiscall", [anything], presets=t5jg_world,
         globals=t5jg_globals, callees=T5JG_CALLEES, exempt_blocks=(0x0047f9af,), eax_mask=0),
]


# -- t5 (testing round): CGameLaunchDialog::OnIdle 0x48e180
# (game_launch_on_idle.cpp). The dialog at world 0 (its local-game byte
# +0xcc set a quarter of the time; the vbptrs of the element (+4), the
# Amazons (+0x890), start (+0x9a4) and toggle (+0xa38) controls leading to
# sf_element(0..3)); the shared data (+0xc4) at 0x2000: the event object
# +0 at 0x2200 (its handle +8 random), the requested state +8 (-1..6), the
# error code +0x6c (every case of the message switch or random), the error
# flag +0x70, a text id +0x78, the lobby byte +0x15c. Probed: CheckLobby-
# Connection, UpdatePlayerList, OnCancel, ShowChild, the settings' getters
# (MapName writes "\Random", "map" or an empty string; the symmetry 0..3;
# the start goods 0..4, 4 reaching the assertion), the lobby manager's
# checks, TextAddress, ShowMessageBox and CStaticText::SetText (strings by
# contents), ErrorCodeToString (fastcall: writes an empty or a world
# string into ECX's string), the locks. ThrowWin32Error and
# ThrowAssertmentFailed never return: throwers (ThrowWin32Error's location
# by contents). PulseEvent / GetLastError are API probes, DebugLog is
# recorded by the emulator, sprintf and the string code run. Exempt (dead):
# the null checks of member addresses (the Amazons control 0x48e1d7, the
# toggle 0x48e258, `this` for OnCancel 0x48ec84), the location's
# destruction after ThrowWin32Error returned (0x48ed03), the `je` on the
# constant "\Random" (0x48ed65), the inlined erases' _Grow success
# (0x48f999, 0x48f9fc, 0x48fa5f, 0x48fae2: erase(0, npos) leaves length 0).
T5OI_CODES = (0x88770136, 3, 5, 6, 4, 8, 0x887700f0, 0x8877014a, 0x8877003c, 0x88770118, 0x88770001, 0, 7)


def t5oi_world(rng, pool, args):
    out = [(0xcc, rng.choice([0, 0, 0, 1]), 1), (0xc4, WORLD_BASE + 0x2000, 4),
           (0x2000, WORLD_BASE + 0x2200, 4),
           (0x2008, rng.randrange(-1, 7) & 0xFFFFFFFF, 4),
           (0x206c, rng.getrandbits(32) if rng.random() < 0.1 else rng.choice(T5OI_CODES), 4),
           (0x2070, rng.choice([0, 0, 1, rng.randrange(256)]), 1),
           (0x215c, rng.choice([0, 1]), 1)]
    for k, vbptr in enumerate((4, 0x890, 0x9a4, 0xa38)):
        out += [(vbptr, WORLD_BASE + SF_VBTABLE + 0x10 * k, 4),
                (SF_VBTABLE + 0x10 * k + 4, sf_element(k) - vbptr, 4)]
    return out


def _t5oi_map_name(machine, ecx, args, h):
    pick = h % 6
    if pick == 0:
        machine.guest_write(args[0], bytes(16))
        return args[0]
    text = b"\\Random" if pick < 4 else b"map"
    buffer = WORLD_BASE + 0x3000 + 0x20 * ((h >> 4) & 3)
    machine.guest_write(buffer, bytes([(0, 1, 2, 0xff)[(h >> 8) & 3]]) + text + b"\0")
    machine.guest_write(args[0], struct.pack("<IIII", 0, buffer + 1, len(text), len(text)))
    return args[0]


def _t5oi_error_text(machine, ecx, args, h):
    if h % 3 == 0:
        machine.guest_write(ecx, bytes(16))
    else:
        buffer = WORLD_BASE + 0x3100 + 0x10 * ((h >> 4) & 3)
        machine.guest_write(buffer, bytes([(0, 2, 0xff)[(h >> 8) % 3]]) + b"DPERR\0")
        machine.guest_write(ecx, struct.pack("<IIII", 0, buffer + 1, 5, 5))
    return ecx


def _t5_edx_record(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_EDX
    return (machine.uc.reg_read(UC_X86_REG_EDX),)


def _t5_assert_record(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_EDX
    return (ecx, machine.uc.reg_read(UC_X86_REG_EDX), args[0])


T5_AL = lambda bit: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | ((h >> bit) & 1))  # noqa: E731

T5OI_CALLEES = {
    0x00490f30: net_probe(), 0x0048fb30: net_probe(), 0x0048c550: net_probe(1), 0x00417090: net_probe(2),
    0x0041c810: (4, "thiscall", "probe", None, lambda m, ecx, a: (a[2], m.guest_read(a[1], a[2]) if a[1] else None)),
    0x00496d50: P1_MESSAGE_BOX,
    0x005faaa0: P1_TEXT_ADDRESS,
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x00455280: T5_AL(3), 0x004552c0: T5_AL(4), 0x004318a0: T5_AL(5), 0x00437450: T5_AL(6),
    0x00435ab0: T5_AL(7), 0x00435aa0: T5_AL(8), 0x00437460: T5_AL(9),
    0x00436a60: (1, "thiscall", "probe", _t5oi_map_name, lambda m, ecx, a: ()),
    0x00436ff0: (0, "thiscall", lambda h: h % 1000), 0x00437470: (0, "thiscall", lambda h: h % 1000),
    0x00437020: (0, "thiscall", lambda h: h % 4),
    0x00412300: (0, "thiscall", lambda h: h % 5),
    0x005c0430: (0, "thiscall", "this", _t5oi_error_text, _t5_edx_record),
    0x00610de0: T5_THROW_WIN32,
    0x006119b0: (1, "thiscall", "throw", None, _t5_assert_record),
}

SPECS += [
    Spec("CGameLaunchDialog_OnIdle", 0x0048e180, "thiscall", [anything], presets=t5oi_world,
         globals=null_string_count, callees=T5OI_CALLEES,
         exempt_blocks=(0x0048e1d7, 0x0048e258, 0x0048ec84, 0x0048ed03, 0x0048ed65,
                        0x0048f999, 0x0048f9fc, 0x0048fa5f, 0x0048fae2), eax_mask=0),
]


# -- t5 (testing round): CGameLaunchDialog::UpdatePlayerList 0x48fb30
# (game_launch_player_list.cpp). The dialog at world 0 (its flags +0xcc,
# +0xcd, +0xce random; its vbptr +4 leading to sf_element(0)). Probed: the
# locals' constructors / destructors and CPlayer::operator=, the lock, the
# settings' getters (HasParty mostly true, the team count 1..4, the setup
# count 0..4 per call, the local player id 0..3, IsHost, IsSavegame), the
# player getters (team -1..2, kind 0..5, race 0..5, colour -1 or 0..19, id
# 0..3, value 0x58 zero or not, ping 0..5, flag 0x54), CGroup::GetText (an
# empty string or "Name" in a world buffer), ChatLine (an empty or a world
# wide string, reference count 0, 1 or 0xff), WideToNarrow (fastcall,
# writes an empty string; recorded by the wide string's contents), the list
# view calls (SetCellText's string by contents; the cells: a button / frame
# at 0x3400, an edit at 0x3500 with FAKE_VTABLE, vbptr +4 to its element
# at 0x3600, FAKE_VTABLE: slots 0, 0xc and 0x18 with one argument), the
# image and frame setters. The string code runs. SetCellText keeps a
# reference now and then (p1_share), WideToNarrow writes "hi" half of the
# time. Exempt (dead): the `je` on the constant "" (0x48fe9c); the count
# decrement of the "free" text's inlined release (0x4902bf: after erase the
# buffer is unshared, count 0 or frozen); the inlined erase's _Grow success
# (0x490c58: erase(0, npos) leaves length 0); the release of the local
# empty string (0x490eaf..0x490ec3: nothing ever assigns it).
def t5pl_world(rng, pool, args):
    return [(0xcc, rng.choice([0, 0, 1]), 1), (0xcd, rng.choice([0, 1]), 1), (0xce, rng.choice([0, 1]), 1),
            (4, WORLD_BASE + SF_VBTABLE, 4), (SF_VBTABLE + 4, sf_element(0) - 4, 4),
            (0x3500, FAKE_VTABLE, 4), (0x3504, WORLD_BASE + 0x3580, 4), (0x3584, 0x3600 - 0x3504, 4),
            (0x3600, FAKE_VTABLE, 4), (sf_element(0), FAKE_VTABLE, 4)]


def _t5pl_get_text(machine, ecx, args, h):
    if h % 3 == 0:
        machine.guest_write(args[0], bytes(16))
    else:
        machine.guest_write(WORLD_BASE + 0x3800, b"\0Name\0")
        machine.guest_write(args[0], struct.pack("<IIII", 0, WORLD_BASE + 0x3801, 4, 4))
    return args[0]


def _t5pl_chat_line(machine, ecx, args, h):
    if h % 2 == 0:
        machine.guest_write(args[0], bytes(16))
    else:
        buffer = WORLD_BASE + 0x3840 + 0x10 * ((h >> 4) & 3)
        machine.guest_write(buffer, bytes([0, (0, 1, 0xff)[(h >> 8) % 3]]) + "hi".encode("utf-16-le") + bytes(2))
        machine.guest_write(args[0], struct.pack("<IIII", 0, buffer + 2, 2, 2))
    return args[0]


def _t5pl_narrow(machine, ecx, args, h):
    if h % 2 == 0:
        machine.guest_write(ecx, bytes(16))
    else:
        buffer = WORLD_BASE + 0x3900 + 0x10 * ((h >> 4) & 3)
        machine.guest_write(buffer, bytes([(0, 1, 0xff)[(h >> 8) % 3]]) + b"hi\0")
        machine.guest_write(ecx, struct.pack("<IIII", 0, buffer + 1, 2, 2))
    return ecx


def _t5pl_narrow_record(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_EDX
    return (lobby_string_contents(machine, machine.uc.reg_read(UC_X86_REG_EDX)),)


T5PL_CALLEES = {
    0x0049e8f0: (0, "thiscall", "this"), 0x0049ec80: net_probe(), 0x0049edf0: (1, "thiscall", "this"),
    0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
    0x00431900: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (0 if h % 6 == 0 else 1)),
    0x00435660: (0, "thiscall", lambda h: 1 + h % 4),
    0x0049f540: (0, "thiscall", lambda h: h % 5),
    0x004351e0: net_probe(1),
    0x00434cb0: (0, "thiscall", lambda h: h % 4),
    0x004318a0: T5_AL(3), 0x004373c0: T5_AL(4), 0x0049f600: T5_AL(5),
    0x0049f590: (0, "thiscall", lambda h: (0xFFFFFFFF, 0, 1, 2)[h % 4]),
    0x0049f350: (0, "thiscall", lambda h: h % 6),
    0x0049f510: (0, "thiscall", lambda h: h % 6),
    0x0049dec0: (0, "thiscall", lambda h: 0xFFFFFFFF if h % 4 == 0 else h % 20),
    0x0049f4d0: (0, "thiscall", lambda h: h % 4),
    0x0049f4e0: (0, "thiscall", lambda h: 0 if h % 2 == 0 else h & 0xFFFFFFFF),
    0x0049fb20: (0, "thiscall", lambda h: h % 6),
    0x005db260: (1, "thiscall", "probe", _t5pl_get_text, lambda m, ecx, a: ()),
    0x0049f620: (1, "thiscall", "probe", _t5pl_chat_line, lambda m, ecx, a: ()),
    0x0060b6a0: (0, "thiscall", "this", _t5pl_narrow, _t5pl_narrow_record),
    0x005faaa0: P1_TEXT_ADDRESS,
    0x00424580: (0, "thiscall", lambda h: h % 12), 0x00423a70: net_probe(), 0x004240f0: net_probe(2),
    0x004168d0: (1, "thiscall", lambda h: 10 + h % 12),
    0x004245c0: (3, "thiscall", "probe", p1_share(2), lambda m, ecx, a: (a[0], a[1], lobby_string_contents(m, a[2]))),
    0x004248e0: net_probe(3),
    0x00424f70: (2, "thiscall", lambda h: WORLD_BASE + 0x3400),
    0x00424fd0: (2, "thiscall", lambda h: WORLD_BASE + 0x3400),
    0x00424eb0: (2, "thiscall", lambda h: WORLD_BASE + 0x3500),
    0x00424e60: (2, "thiscall", lambda h: WORLD_BASE + 0x3500),
    0x0041acc0: net_probe(4), 0x0041d9c0: net_probe(2),
}

SPECS += [
    Spec("CGameLaunchDialog_UpdatePlayerList", 0x0048fb30, "thiscall", [], presets=t5pl_world,
         globals=null_string_count, callees=T5PL_CALLEES, virtuals={0: 1, 0xc: 1, 0x18: 1},
         exempt_blocks=(0x0048fe9c, 0x004902bf, 0x00490c58, 0x00490eaf, 0x00490eb9, 0x00490ebd, 0x00490ec3), eax_mask=0),
]


# -- t5 (testing round): CCampaignDialog::OnStartMission 0x479a30
# (campaign_start_mission.cpp). The dialog at world 0 (its vbptr +4 leading
# to sf_element(0); the mission +0xc8 0..71). Probed: the local lists'
# constructor and destructors, FirstSetupHasParty (true a sixth of the
# time), CampaignMissionCD, PromptForCD (p1_get_text), CMapFile's
# constructor, PathIndexForFileKind, PathString (writes an empty string or
# "Map\" in a world buffer), Open (the path by contents), ReadPartySetup
# (writes its flag byte), HasAmazons, NewGame (the lists as "stack", the
# map name by contents), the settings' NoOp, PostCommand. operator new of
# the CMapFile fails a tenth of the time: ThrowOutOfMemory is a thrower.
# The string code and the concatenation run.
def t5sm_world(rng, pool, args):
    return [(4, WORLD_BASE + SF_VBTABLE, 4), (SF_VBTABLE + 4, sf_element(0) - 4, 4),
            (0xc8, rng.randrange(72), 4)]


def _t5sm_path(machine, ecx, args, h):
    if h % 4 == 0:
        machine.guest_write(args[0], bytes(16))
    else:
        buffer = WORLD_BASE + 0x3000 + 0x10 * ((h >> 4) & 3)
        machine.guest_write(buffer, bytes([(0, 1, 0xff)[(h >> 8) % 3]]) + b"Map\\0")
        machine.guest_write(args[0], struct.pack("<IIII", 0, buffer + 1, 4, 4))
    return args[0]


def _t5sm_party(machine, ecx, args, h):
    machine.guest_write(args[3], bytes([h & 0xff]))
    return h & 0xFFFFFFFF


def _t5_stack(value):
    return "stack" if 0x00200000 <= value < 0x00300000 else value


def _t5sm_new_game(machine, ecx, args):
    return tuple(lobby_string_contents(machine, a) if i == 6 else _t5_stack(a) for i, a in enumerate(args))


T5SM_CALLEES = {
    0x00431900: (0, "thiscall", lambda h: (h & 0xFFFFFF00) | (1 if h % 6 == 0 else 0)),
    0x00413bf0: (1, "thiscall", lambda h: h % 3),
    0x00497040: (3, "thiscall", "probe", p1_get_text, lambda m, ecx, a: (a[1], a[2])),
    0x004a5a70: (1, "thiscall", "this"),
    0x00610960: (1, "thiscall", "throw"),
    0x00414050: (1, "thiscall", lambda h: h % 4),
    0x00412b00: (2, "thiscall", "probe", _t5sm_path, lambda m, ecx, a: (a[1],)),
    0x004a5c80: (2, "thiscall", "probe", None, lambda m, ecx, a: (lobby_string_contents(m, a[0]), a[1])),
    0x004a67c0: (4, "thiscall", "probe", _t5sm_party, lambda m, ecx, a: (a[0],)),
    0x00413bd0: T5_AL(5),
    0x00431ab0: (13, "thiscall", "probe", None, _t5sm_new_game),
    0x0059f200: net_probe(), 0x00416140: net_probe(2),
}

SPECS += [
    Spec("CCampaignDialog_OnStartMission", 0x00479a30, "thiscall", [anything], presets=t5sm_world, eax_mask=0,
         globals=null_string_count, callees=T5SM_CALLEES, new_fails=0.1, new_fails_size=0x134,
         exempt_blocks=(0x00479adb,)),  # the dead `je` on the constant "" (never null)
]

