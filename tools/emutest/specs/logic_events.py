"""Emulator specs, part `logic_events`: CLogicThread::ProcessEvents 0x524fa0
(src/s3re/game/logic/events/).

Not a standalone module: specs/__init__.py executes every part, in
PARTS order, into one shared namespace (common first), so a part uses
the names of common.py and of its own earlier lines without imports.

Bounded specs of the 65 KB function (policy for large functions; the
in-process tests and the whole-game checks carry the rest). The fake
CLogicThread (LOGIC_THREAD) gets its input queue (+0x3c0, holding the
case's events, 5 dwords each) and the logic -> network queue (+0x3c4,
collecting the pushed commands); the game's own MessageQueue::Pop and
Push run on them (critical sections probed, Push's SetEvent stubbed, as
for ExecuteCommands). The geometry globals (cell size, draw origin,
sidebar, minimap) are drawn per case; the mouse position (+0x44/+0x48)
is in the panel, the minimap or the map.

One spec per part of the function (PE_FOCUS): "general" draws every kind
of event; "menuN" puts the click or the hover event into the panel with
menu N open, so the menu's handler is reached often. Each part adds its
world fields with PE_MENU_PRESETS[N] (rng, fields) and its probed
callees to PE_CALLEES.
"""

PE_EVENTS = LOGIC_THREAD + 0x1000      # the input queue (MessageQueue)
PE_TO_NET = LOGIC_THREAD + 0x1040      # the logic -> network queue
PE_EVENT_HANDLE = LOGIC_THREAD + 0x1080
PE_EVENT_RING = LOGIC_THREAD + 0x2000
PE_NET_RING = LOGIC_THREAD + 0x3000
PE_RING_DWORDS = 1024
PE_SET_EVENT_CALL = 0x00430b5e
PE_SET_EVENT_STUB = int.from_bytes(b"\x59\xb8\x01\x00\x00\x00", "little")  # pop ecx; mov eax, 1

# Event types (UiEventType) with weights for the general spec.
PE_EVENT_TYPES = [(0x10, 30), (0x11, 4), (0x16, 14), (0x01, 18), (0x12, 8), (0x13, 4), (0x15, 8), (0x17, 6),
                  (0x03, 3), (0x20, 3), (0x00, 2)]

# The thread's fields (offsets in CLogicThread).
PE_MOUSE_X = 0x44
PE_MOUSE_Y = 0x48
PE_IDLE = 0x74
PE_PAUSED = 0x220
PE_CHAT_OPEN = 0x408

# Callees probed (address -> as Spec.callees). The verified UI helpers
# that only touch the thread and the world run; these are probed because
# they draw, load, or reach code the emulator can't run (sound, files,
# the network): recorded with their arguments.
PE_CALLEES = {
    0x0060d670: (0, "thiscall", "probe"), 0x0060d680: (0, "thiscall", "probe"),  # Enter/LeaveCriticalSection
    0x004fb650: (0, "thiscall", "probe"),   # CGameData::BuildMinimap (verified; slow)
    0x004fee90: (1, "thiscall", "probe"),   # CGameData::GoToNotification (verified; spawns an effect)
    0x0053e720: (0, "thiscall", "probe"),   # CLogicThread::FinishGame (verified; posts a message)
    0x0053f5f0: (0, "thiscall", "probe"),   # CLogicThread::PlayNextMusicTrack (verified; sound)
    0x0051e2e0: (1, "thiscall", "probe"),   # CLogicThread::ChatInputChar (logic-r8)
    0x0051e160: (1, "thiscall", lambda h: h & 1),  # CLogicThread::ChatInputKey (verified) -> AL
    0x0060f480: (3, "thiscall", "probe"),   # Win32::CMessagedThread::PostThreadMessage (verified)
    0x004318d0: (0, "thiscall", lambda h: h & 1),  # GameSettings::IsMultiplayer (verified) -> AL
    0x004ff0a0: (2, "thiscall", "probe"),   # CGameData::PickHitArea (verified)
    0x004ff170: (2, "thiscall", "probe"),   # CGameData::TileAtScreenPoint (verified)
    0x0051b560: (2, "thiscall", "probe"),   # CGameData::CenterCameraOnTile (verified)
    0x0051b4d0: (0, "thiscall", "probe"),   # CGameData::ClampCamera (verified)
    0x00542630: (0, "thiscall", "probe"),   # CLogicThread::ClearSelection (verified)
    0x004d99e0: (5, "thiscall", lambda h: 0 if h % 3 == 0 else 1 + h % 9),  # CGameData::CheckBuildingSite (verified; slow)
    0x00510470: (1, "thiscall", lambda h: h % 3),  # CGameData::SettlerStartHealth (verified): equal to the health byte often
}

def pe_widen_effect(machine, ecx, args, h):
    """NarrowToWideString 0x60b840 (ECX = the out wstring on the caller's
    stack, EDX = the text): probed, since its CRT conversion reaches
    HeapReAlloc; the result is an empty wstring (allocator byte 0)."""
    from unicorn.x86_const import UC_X86_REG_ECX
    out = machine.uc.reg_read(UC_X86_REG_ECX)
    machine.guest_write(out, bytes(16))
    return out


PE_CALLEES[0x0060b840] = (0, "stdcall", "probe", pe_widen_effect)

# Per focus: more world/thread fields; filled by each part below.
PE_MENU_PRESETS: dict = {}
# Per focus: more globals (rng) -> [(address, value, size)].
PE_MENU_GLOBALS: dict = {}


def pe_event(type_: int, rng) -> list:
    """The 5 dwords of an event of `type_` with random contents."""
    data = bytearray(rng.getrandbits(8) for _ in range(20))
    data[0] = type_
    if type_ == 0x01:  # a key: mostly the ones the switch knows
        data[4] = rng.choice([9, 13, 0x1b, 0x1b, 0x1b, 0x20, 0x24, 0x25, 0x26, 0x27, 0x28, 0x31, 0x35, 0x39, 0x41, 0x42, 0x43,
                              0x44, 0x45, 0x46, 0x47, 0x49, 0x4a, 0x4b, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55,
                              0x56, 0x57, 0x58, 0x59, 0x5a, 0x6b, 0x6d, 0x70, 0x71, 0x72, 0x74, 0x75, 0x76, 0x77,
                              0x7b, rng.getrandbits(8)])
        data[1] = rng.choice([0, 0, 1, 2, 4, rng.getrandbits(8)])
        import os as _os
        if _os.environ.get("PE_MENUS") and data[4] in b"QWERASDFYZXCVGP 123456789":
            data[4] = 0x75  # development: no key that opens another menu
    elif type_ == 0x20:
        data[2] = rng.choice([1, 1, 0])
    elif type_ in (0x16, 0x17):
        if rng.random() < 0.7:
            data[8:10] = rng.randrange(1024).to_bytes(2, "little")
            data[10:12] = rng.randrange(768).to_bytes(2, "little")
    return [int.from_bytes(bytes(data[i:i + 4]), "little") for i in range(0, 20, 4)]


def pe_queue(offset: int, ring: int, count: int) -> list:
    return [(offset, FAKE_VTABLE, 4), (offset + 0x14, WORLD_BASE + ring, 4),
            (offset + 0x18, PE_RING_DWORDS, 4), (offset + 0x1c, 0, 4), (offset + 0x20, count, 4),
            (offset + 0x24, count, 4), (offset + 0x28, WORLD_BASE + PE_EVENT_HANDLE, 4),
            (offset + 0x2c, WORLD_BASE + PE_EVENT_HANDLE + 0x20, 4), (offset + 0x30, 0, 4)]


# The geometry of a case: display mode 1..3 as Render::SetScreenLayout sets
# it (cell size, draw origin, sidebar, minimap), with some noise.
PE_LAYOUTS = [  # (display w, h, sidebar, minimap width, 2c, 30, 34, cell)
    (640, 480, 136, 128, 5, 10, 142, 3), (800, 600, 176, 128, 8, 5, 170, 4), (1024, 768, 216, 128, 6, 8, 224, 5)]


def pe_layout(rng):
    mode = rng.randrange(3)
    width, height, sidebar, minimap, l2c, l30, l34, cell = PE_LAYOUTS[mode]
    origin_x, origin_y = rng.randrange(4), l34 + rng.randrange(8)
    return mode, (width, height, sidebar, minimap, l2c, l30, l34, cell, origin_x, origin_y)


def pe_layout_globals(layout, mode) -> list:
    width, height, sidebar, minimap, l2c, l30, l34, cell, origin_x, origin_y = layout
    return [(0x00730F08, mode + 1, 4), (0x00730F0C, width, 4), (0x00730F10, height, 4),
            (0x00730F24, sidebar, 4), (0x00730F28, minimap, 4), (0x00730F2C, l2c, 4), (0x00730F30, l30, 4),
            (0x00730F34, l34, 4), (0x00730F38, cell, 4), (0x00730F3C, origin_x, 4), (0x00730F40, origin_y, 4)]


def pe_mouse(rng, layout, where: str) -> tuple:
    width, height, sidebar, minimap, l2c, l30, l34, cell, origin_x, origin_y = layout
    if where == "panel":
        return origin_x + rng.randrange(40 * cell + 2), origin_y + rng.randrange(106 * cell + 2)
    if where == "minimap":  # sometimes far left / down (the clamps of the tile)
        return rng.choice([rng.randrange(sidebar + 20), rng.randrange(l2c, l2c + 30)]), rng.randrange(l34)
    if where == "map":
        return sidebar + rng.randrange(width - sidebar), rng.randrange(height)
    return rng.choice([0, width - 1, rng.randrange(width)]), rng.choice([0, height - 1, rng.randrange(height)])


# The case's geometry, drawn by the presets (which run first) and set as
# globals by pe_globals_for.
_pe_case: dict = {}


def _pe_debug(focus, menu, mouse, idle, events, dwords) -> None:
    """With PE_DEBUG set (development only): prints each case's input, in
    case order (run with --jobs 1)."""
    import os as _os
    if not _os.environ.get("PE_DEBUG"):
        return
    _pe_case["n"] = _pe_case.get("n", -1) + 1
    print(f"  pe case {_pe_case['n']}: focus {focus} menu {menu} mouse {mouse} idle {idle} events "
          + " ".join(f"{t[0] & 0xff:#x}" if isinstance(t, list) else f"{t:#x}" for t in events) + " dwords " + " ".join(f"{d:08x}" for d in dwords))


def pe_presets_for(focus: str):
    def presets(rng, pool, args):
        mode, layout = pe_layout(rng)
        _pe_case["layout"] = (mode, layout)
        fields = []
        if focus == "general":
            where = rng.choice(["panel", "panel", "minimap", "map", "edge"])
            menu = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 11, rng.randrange(14)])
            import os as _os
            if _os.environ.get("PE_MENUS"):  # development only: the menus to draw from
                menu = rng.choice([int(m) for m in _os.environ["PE_MENUS"].split(",")])
            count = rng.randrange(5)
            types = [t for t, w in PE_EVENT_TYPES for _ in range(w)]
            events = [rng.choice(types) for _ in range(count)]
        elif focus in ("keys", "map"):
            menu = rng.choice([0, 1, 4, 5])
            where = "map" if focus == "map" else rng.choice(["map", "minimap"])
            events = pe_keys_events(rng) if focus == "keys" else pe_map_focus_events(rng)
        else:
            menu = int(focus[4:])
            where = "panel" if rng.random() < 0.9 else rng.choice(["minimap", "map"])
            events = [rng.choice([0x10, 0x10, 0x10, 0x11])] if rng.random() < 0.8 else []
            if rng.random() < 0.2:
                events.append(rng.choice([0x10, 0x11]))
        x, y = pe_mouse(rng, layout, where)
        idle = rng.choice([0, 3, 9, 9, 10, 11, rng.getrandbits(32)]) if not events else rng.choice([0, 9, 10, 20])
        import os as _os
        if (_os.environ.get("PE_MENUS") or focus in ("map", "keys")) and events and idle == 9:  # no hover after other events
            idle = 0
        dwords = []
        for t in events:
            dwords += t if isinstance(t, list) else pe_event(t, rng)
        t = LOGIC_THREAD
        fields += [(t + PE_MOUSE_X, x, 4), (t + PE_MOUSE_Y, y, 4), (t + PE_IDLE, idle, 4),
                   (t + PE_PAUSED, 0 if rng.random() < 0.9 else 1, 4),
                   (t + PE_CHAT_OPEN, 0 if rng.random() < 0.8 else 1, 1),
                   (t + 0x3c0, WORLD_BASE + PE_EVENTS, 4), (t + 0x3c4, WORLD_BASE + PE_TO_NET, 4)]
        fields += [(PE_EVENT_RING + 4 * i, d, 4) for i, d in enumerate(dwords)]
        fields += pe_queue(PE_EVENTS, PE_EVENT_RING, len(dwords)) + pe_queue(PE_TO_NET, PE_NET_RING, 0)
        fields += [(0x2d284, menu, 4), (MAP_SIZE, rng.choice([64, 128, 256, 384]), 4),
                   (LOCAL_PLAYER, rng.randrange(4), 4), (0x2d27c, 0, 4),
                   (0x15394ac, rng.randrange(10), 4),  # the UI feedback count (the original faults when out of range)
                   (0x1195dcc, 0 if rng.random() < 0.6 else 1, 1)]  # objectives_enabled
        extra = PE_MENU_PRESETS.get(focus)
        if extra:
            extra(rng, fields)
        _pe_debug(focus, menu, (x, y), idle, events, dwords)
        return fields
    return presets


def pe_globals_for(focus: str):
    def globals_(rng, pool, args):
        mode, layout = _pe_case["layout"]
        fields = pe_layout_globals(layout, mode)
        fields += [(0x007DEB55, 0 if rng.random() < 0.85 else 1, 1),        # g_worldUpdateDisabled
                   (0x007A800A, 0 if rng.random() < 0.9 else 1, 1),         # g_optionRecord
                   (0x007A800B, 0 if rng.random() < 0.95 else 1, 1),        # g_optionPlay
                   (0x007DFDB0, rng.choice([0, 0, 0, 3, 0x44, 0x45, 99]), 4),  # g_campaignMission
                   (0x007DFD80, rng.randrange(2), 4),                       # g_scrollMode
                   (0x007ACF84, rng.choice([4, 8, 16, 40]), 4),             # g_scrollSpeed
                   (0x007DFDA8, 0 if rng.random() < 0.85 else 9, 4),        # g_cheatMode
                   (0x007DFDAC, rng.randrange(6), 4),                       # g_cheatKeys
                   (0x00730F64, rng.choice([0xFFFFFFFF, 0, 1, 2]), 4),      # g_gameOutcome
                   (PE_SET_EVENT_CALL, PE_SET_EVENT_STUB, 6)]
        extra = PE_MENU_GLOBALS.get(focus)
        if extra:
            fields += extra(rng)
        return fields
    return globals_


# ---------------------------------------------------------------- parts
# Each part of the function adds its presets/globals/callees here.
# --- part A (build menu, settler menus) ---
PE_A_PLAYERS = 0x11943dc   # CGameData::players, 0x148 bytes each
PE_A_PLAYER_SIZE = 0x148
PE_A_AREAS = 0xe145e8      # CGameData::areas, 0x2e0 bytes each


def pe_a_players(rng, fields) -> None:
    """Race, mana and promotion state of players 0..3 (the local player is one of them)."""
    for p in range(4):
        base = PE_A_PLAYERS + p * PE_A_PLAYER_SIZE
        cost = rng.choice([0, 10, 100, rng.getrandbits(32)])
        fields += [(base + 0x04, rng.choice([0, 1, 2, 3, 3, rng.randrange(6)]), 4),
                   (base + 0x90, rng.choice([0, cost, cost + 1, max(cost - 1, 0), rng.getrandbits(32)]), 4),
                   (base + 0xb4, cost, 4)]
        fields += [(base + 0xb8 + 4 * k, rng.choice([0, 1, 2, 2, rng.getrandbits(32)]), 4) for k in range(3)]


def pe_a_hover(rng, fields) -> None:
    """Often the hover event instead of the clicks (no events, the 10th idle call)."""
    if rng.random() < 0.4:
        fields += [(LOGIC_THREAD + PE_IDLE, 9, 4), (PE_EVENTS + 0x20, 0, 4), (PE_EVENTS + 0x24, 0, 4)]


def pe_a_menu1(rng, fields) -> None:
    fields += [(0x15394ac, rng.randrange(10), 4),                           # the UI feedback list's count (0..10)
               (0x2d288, rng.choice([1, 2, 3, 4, 1, 2, 3, 4, 0, 5]), 4),  # ui_selection_param1: the page
               (0x2d300, rng.randrange(1, 200), 1)]                       # search_generation (no wrap)
    pe_a_players(rng, fields)
    pe_a_hover(rng, fields)


def pe_a_menu1_globals(rng) -> list:
    return [(0x007DFDB0, rng.choice([0, 55, 55, 3]), 4)]  # g_campaignMission (55: no forester)


def pe_a_menu3(rng, fields) -> None:
    t = LOGIC_THREAD
    hi, lo = rng.randrange(16), rng.randrange(256)
    fields += [(0x15394ac, rng.randrange(10), 4),                         # the UI feedback list's count (0..10)
               (0x2d2a0, rng.choice([1, 2, 3, 4, 2, 3, 4, 0, 5]), 4),  # ui_2d2a0: the page
               (t + 0x88, rng.choice([1, 1, 1, 0, rng.getrandbits(32)]), 4),  # ui_088: an area is held
               (t + 0x8c, hi, 4), (t + 0x90, lo, 4),                   # the area number (hi, lo)
               (PE_A_AREAS + ((hi << 8) + lo) * 0x2e0 + 0x241, rng.choice([0, 1, rng.getrandbits(8)]), 1),
               (0x2d25c, rng.choice([0, 300, rng.randrange(-5000, 50000), rng.getrandbits(32)]) & 0xffffffff, 4),
               (0x2d260, rng.choice([0, 300, rng.randrange(-5000, 50000), rng.getrandbits(32)]) & 0xffffffff, 4)]
    pe_a_players(rng, fields)
    pe_a_hover(rng, fields)


def pe_a_menu3_globals(rng) -> list:
    return [(0x00730F18, rng.choice([640, 800, 1024, rng.getrandbits(32)]), 4),  # g_screenWidth
            (0x00730F1C, rng.choice([480, 600, 768, rng.getrandbits(32)]), 4)]   # g_screenHeight


PE_MENU_PRESETS["menu1"] = pe_a_menu1
PE_MENU_GLOBALS["menu1"] = pe_a_menu1_globals
PE_MENU_PRESETS["menu3"] = pe_a_menu3
PE_MENU_GLOBALS["menu3"] = pe_a_menu3_globals
PE_CALLEES.update({
    # CLogicThread::SelectSettlersOfType (verified): walks up to 19,995 ring
    # offsets over the map; recorded with its arguments.
    0x00542b60: (2, "thiscall", "probe"),
})
# (end of the part)
#
# --- part B (statistics) ---
def _pe_menu2(rng, fields) -> None:
    """Menu 2 (events_statistics.cpp): the page, the area in view (thread
    +0x88/+0x8c/+0x90), the local player's race, the page 3 kinds and the
    page 4 choice (world ui_2d2a4[])."""
    t = LOGIC_THREAD
    fields += [(0x2d290, rng.choice([1, 2, 2, 3, 3, 4, 4, rng.randrange(6)]), 4),
               (0x2d294, rng.getrandbits(32), 4),
               (t + 0x88, 0 if rng.random() < 0.15 else rng.choice([1, 1, rng.getrandbits(32)]), 4),
               (t + 0x8c, rng.choice([0, 0, 1, 2, 15, 16]), 4),
               (t + 0x90, rng.randrange(256), 4)]
    for player in range(4):  # Player::race
        fields.append((0x11943dc + 0x148 * player + 4, rng.choice([0, 1, 2, 3, 3, rng.randrange(8)]), 4))
    for i in range(9):
        fields.append((0x2d2a4 + 4 * i, rng.choice([0, 0, rng.randrange(1, 51), rng.getrandbits(32)]), 4))
    if rng.random() < 0.3:
        # More hover events (the tooltips): no events, idle 9 -> the
        # synthesized hover event.
        fields += [(PE_EVENTS + 0x20, 0, 4), (PE_EVENTS + 0x24, 0, 4), (t + PE_IDLE, 9, 4)]


PE_MENU_PRESETS["menu2"] = _pe_menu2
# (end of the part)
#
# --- part C (building info) ---
# Menu 4: the selected building (g_selectedBuilding) with its record, the
# page (ui_special_menu), the local player's race, its trade record, the
# offsets and tile areas of the storehouse's area search, the four input
# goods; the mouse always in the panel (the map and minimap are covered by
# the other foci), mostly on one of the buttons.
PE_BI_SELECTED = 0x007DFD6C
PE_BI_PLAYERS = 0x11943dc
PE_BI_TRADES = 0x10f45e8
PE_BI_OFFSETS = 0x110a588
# Per page: building types and button rectangles (columns, rows).
PE_BI_COMMON_RECTS = [(1, 6, 23, 28), (8, 13, 23, 28), (17, 22, 23, 28), (34, 39, 23, 28)]
PE_BI_PAGE_SETUP = {
    0: ([0x0f, 0x10, 0x12, 0x01, 0x13, 0x0c, 0x0d, 0x1a, 0x1b, 0x1c, 0x02, 0x05, 0x1e, 0x33, 0x18, 0x07, 0x38,
         0x06, 0x22],
        PE_BI_COMMON_RECTS + [(2, 7, 74, 79), (12, 17, 74, 79), (22, 27, 74, 79), (32, 37, 74, 79),
                              (2, 7, 86, 91), (12, 17, 86, 91), (22, 27, 86, 91), (32, 37, 86, 91),
                              (0, 39, 82, 87), (0, 39, 82, 87), (0, 39, 82, 87), (8, 13, 23, 28),
                              (8, 13, 23, 28)]),
    1: ([0x22, 0x01, 0x02, 0x0f], [(3, 16, 87, 91), (23, 36, 87, 91)]),
    4: ([0x21, 0x22], [(0, 5, 22, 27), (34, 39, 23, 28), (0, 39, 29, 32), (0, 39, 29, 32), (2, 37, 34, 84),
                       (2, 37, 34, 84), (1, 38, 88, 93), (1, 38, 88, 93)]),
    14: ([0x1f, 0x2f, 0x30, 0x32], [(1, 6, 23, 28), (34, 39, 23, 28), (1, 12, 42, 53), (1, 12, 56, 67)]),
    15: ([0x20], [(1, 6, 23, 28), (34, 39, 23, 28), (1, 12, 35, 42), (1, 12, 45, 53), (33, 38, 35, 40)]),
    18: ([0x01], [(34, 39, 23, 28), (1, 6, 23, 28), (2, 38, 58, 94), (2, 38, 58, 94)]),
}
PE_BI_PAGE_SETUP[3] = PE_BI_PAGE_SETUP[0]
PE_BI_PAGE_SETUP[5] = PE_BI_PAGE_SETUP[4]
PE_BI_PAGES = [0, 0, 0, 3, 1, 1, 4, 5, 4, 14, 15, 18, 18]
PE_BI_INPUT_GOODS = [0, 5, 11, 1, 2, 3, 27, 35, 9, 26, 4, 24, 8, 7]
PE_BI_OFFSET_COUNT = 24
_pe_bi: dict = {}


def pe_bi_presets(rng, fields):
    local = next(v for off, v, size in fields if off == LOCAL_PLAYER)
    size = next(v for off, v, s in fields if off == MAP_SIZE)
    number = rng.choice([0, 1, rng.randrange(1, 4000), rng.randrange(1, 4000), rng.randrange(1, 4000)])
    _pe_bi["selected"] = number
    record = BUILDINGS + 58 * number
    x, y = rng.randrange(size), rng.randrange(size)
    if rng.random() < 0.2:
        x, y = rng.choice([0, size - 1]), rng.choice([0, size - 1])
    trade = rng.randrange(1000)
    page = rng.choice(PE_BI_PAGES) if rng.random() < 0.95 else rng.randrange(20)
    types, rects = PE_BI_PAGE_SETUP.get(page, PE_BI_PAGE_SETUP[0])
    fields += [(0x2d298, page, 4),
               (record + 0x00, local if rng.random() < 0.8 else rng.choice([rng.randrange(20), 0xff]), 1),
               (record + 0x02, x, 2), (record + 0x04, y, 2),
               (record + 0x06, rng.choice(types) if rng.random() < 0.9 else rng.randrange(60), 1),
               (record + 0x18, rng.getrandbits(8) if rng.random() < 0.5 else rng.choice([0, 1, 1, 2, 3]), 1),
               (record + 0x1f, rng.choice([0, 0, rng.getrandbits(8)]), 1),
               (record + 0x21, rng.choice([0, 0, 1, rng.getrandbits(8)]), 1),
               (record + 0x22, rng.choice([0xffff, rng.randrange(6)]), 2),
               (record + 0x34, trade, 2),
               (PE_BI_TRADES + 0x5a * trade + 1, rng.choice([0, 1, 2, rng.getrandbits(8)]), 1),
               (0x2d2a4, rng.getrandbits(32), 4), (0x2d2a8, rng.randrange(36), 4),
               (PE_BI_PLAYERS + 0x148 * local + 0x04, rng.choice([0, 1, 2, 3, 3, rng.randrange(8)]), 4),
               (PE_BI_PLAYERS + 0x148 * local + 0x24, rng.choice([0, 5, 9, 10, 11]), 2),
               (LOGIC_THREAD + 0x8c, rng.getrandbits(32), 4), (LOGIC_THREAD + 0x90, rng.getrandbits(32), 4),
               # CountMilitaryBuildings (the last military building): the
               # records up to the selected one, the local player active.
               (BUILDINGS - 4, min(number, 3999) if rng.random() < 0.7 else rng.randrange(4000), 4),
               (PE_BI_PLAYERS + 0x148 * local, rng.choice([1, 1, 0]), 4)]
    # The area search: offsets with distances 0..5 (and one beyond), the
    # tiles' areas around the building.
    distances = sorted(rng.randrange(6) for _ in range(PE_BI_OFFSET_COUNT - 2))
    offsets = [(0, 0, 0)] + [(rng.randrange(-5, 6), rng.randrange(-5, 6), d) for d in distances]
    offsets.append((0, 0, 6 if rng.random() < 0.9 else rng.randrange(7, 100)))
    for i, (dx, dy, d) in enumerate(offsets):
        base = PE_BI_OFFSETS + 16 * i
        fields += [(base, dx & 0xffffffff, 4), (base + 4, dy & 0xffffffff, 4), (base + 8, d, 4)]
        tx, ty = x + dx, y + dy
        if 0 <= tx < size and 0 <= ty < size:
            area = rng.choice([0, 0, 0, rng.randrange(1, 0x10000)])
            fields.append((TILES + 0x4800 * tx + 0x18 * ty + 0x14, area, 2))
    # At most one event (a second one would run in the menu the first
    # opened, another part's code), or the hover event (idle mouse, no
    # events) in 40 % of the cases.
    count = next(v for off, v, s in fields if off == PE_EVENTS + 0x20)
    if count > 5:
        fields += [(PE_EVENTS + 0x20, 5, 4), (PE_EVENTS + 0x24, 5, 4)]
    if rng.random() < 0.4:
        fields += [(PE_EVENTS + 0x20, 0, 4), (PE_EVENTS + 0x24, 0, 4), (LOGIC_THREAD + PE_IDLE, 9, 4)]
    # The mouse in the panel, on a button (70 %).
    _mode, layout = _pe_case["layout"]
    cell, origin_x, origin_y = layout[7], layout[8], layout[9]
    if rng.random() < 0.7:
        c0, c1, r0, r1 = rng.choice(rects)
        column, row = rng.randint(c0, c1), rng.randint(r0, r1)
    else:
        column, row = rng.randrange(40), rng.randrange(106)
    _pe_bi["column"] = column
    fields += [(LOGIC_THREAD + PE_MOUSE_X, origin_x + column * cell + rng.randrange(cell), 4),
               (LOGIC_THREAD + PE_MOUSE_Y, origin_y + row * cell + rng.randrange(cell), 4)]


def pe_bi_globals(rng):
    goods = [rng.choice(PE_BI_INPUT_GOODS) for _ in range(4)]
    columns = [rng.choice([5, 10, 15, 20, 25, 30, 35, 2, 1, rng.randrange(40)]) for _ in range(4)]
    if rng.random() < 0.7:  # one of them under the mouse
        columns[rng.randrange(4)] = _pe_bi.get("column", 0) + rng.randrange(-2, 4)
    # _lock / _unlock (0x624a2b / 0x624a8c, cdecl; reached by the text of
    # the last military building, NarrowToWideString) return at once: the
    # first _lock of a lock number would allocate its critical section with
    # HeapReAlloc (as in specs/logic.py).
    return ([(PE_BI_SELECTED, _pe_bi.get("selected", 0), 4), (0x00624a2b, 0xc3, 1), (0x00624a8c, 0xc3, 1)]
            + [(0x007DFD88 + 4 * i, g, 4) for i, g in enumerate(goods)]
            + [(0x007DFD98 + 4 * i, c, 4) for i, c in enumerate(columns)])


PE_MENU_PRESETS["menu4"] = pe_bi_presets
PE_MENU_GLOBALS["menu4"] = pe_bi_globals
PE_CALLEES.update({
    # CGraphicsData::TextAddress: no graphics data in the emulator; a text
    # of S3.EXE without format specifiers ("Desync!").
    0x005faaa0: (2, "thiscall", lambda h: 0x0073021c),
    # CLogicThread::DrawWorkAreaOverlay (verified): marks the tiles of the
    # work area (heavy; the overlay is not part of this function).
    0x00523840: (1, "thiscall", "probe"),
    # CLogicThread::ShowMessage (verified; the wide string by value and the
    # colour): its message list reallocates (HeapReAlloc, not in the
    # emulator). The string's first dword (allocator byte and padding:
    # stack leftovers of the original's frame) is not compared.
    0x0051e440: (5, "thiscall", "probe", None, lambda m, ecx, args: (0, *args[1:])),
})
# Dead / not reproducible in part C:
# - 0x530a0d: offsets[0].distance > 5 (offsets[0] is the centre, distance
#   0, in every game): the original reads the tile of an earlier search
#   from its frame, uninitialized for the first one of a call.
# (end of the part)
#
# --- part D (message menus, players, soldiers) ---
# Menus 8 and 7 (events_message_menus.cpp), 6 (events_players.cpp) and 5
# (events_soldiers.cpp). Probed: SaveGameToSlot and ReadSaveSlotInfo (they
# write and read savegame files), the latter recorded without its three
# out-string addresses (stack locals that differ between the frames) and
# filling them with a plausible text (a frozen buffer in the thread's
# spare memory) when it returns "valid"; the graphics text lookup returns
# the narrow "Desync!" 0x73021c (no conversions).
PE_D_PLAYERS = 0x11943dc
PE_D_PLAYER = 0x148
PE_D_SETTLERS = 0x12a5e60
PE_D_TILES = 0x67444
PE_D_GROUP_CHANGED = 0x007ad5f8
PE_D_GROUP_COUNTS = 0x007ad620
PE_D_GROUP_LISTS = 0x007ad634
PE_D_TEXTS = LOGIC_THREAD + 0x6000   # the probe's slot texts (thread memory nothing else uses)


def pe_d_field(fields, offset, default=0):
    for o, v, _ in reversed(fields):
        if o == offset:
            return v
    return default


def pe_d_slot_info(machine, ecx, args, h):
    valid = h & 1 if (h >> 1) & 3 else (h & 0xFF)
    if valid & 0xFF:
        for k, out in enumerate(args[2:5]):
            n = (h >> (8 + 4 * k)) & 7
            if n == 0:
                continue  # stays empty
            buffer = WORLD_BASE + PE_D_TEXTS + 0x100 * ((h >> 20) & 7) + 0x20 * k
            text = bytes(0x41 + ((h >> (12 + k)) + i) % 26 for i in range(n))
            machine.guest_write(buffer, b"\xff" + text + b"\0")
            machine.guest_write(out + 4, (buffer + 1).to_bytes(4, "little") + n.to_bytes(4, "little")
                                + n.to_bytes(4, "little"))
    return valid


PE_CALLEES.update({
    0x0050ac40: (2, "thiscall", lambda h: h & 3),   # CLogicThread::SaveGameToSlot (verified; files) -> AL
    0x0050b670: (5, "thiscall", "probe", pe_d_slot_info,  # CLogicThread::ReadSaveSlotInfo (files) -> AL
                 lambda m, ecx, args: (args[0], args[1])),
    0x005faaa0: (2, "thiscall", lambda h: 0x0073021c),  # CGraphicsData::TextAddress -> "Desync!"
})


def pe_d_menu8(rng, fields):
    fields += [(0x2d314, rng.randrange(400), 4), (0x2d318, rng.randrange(400), 4)]


def pe_d_menu7(rng, fields):
    fields += [(0x2d298, rng.choice([0, 0, 0, 1, 1, 2, 2, 2, 3, 4, 5, 6, rng.getrandbits(32)]), 4),
               (0x1195dcc, rng.choice([0, 1, rng.getrandbits(8)]), 1),
               (LOGIC_THREAD + 0x224, rng.choice([0, 0, 1000, 1500, 2000, 2937, 2938, 3000, rng.getrandbits(32)]), 4)]
    fields += msg_state(rng, None, None)  # the message lines ShowMessage writes (specs/logic.py)
    for k in range(16):  # the slot captions: empty strings
        fields += [(LOGIC_THREAD + 0x250 + 0x10 * k + 4, 0, 4), (LOGIC_THREAD + 0x258 + 0x10 * k, 0, 8)]


def pe_d_menu6(rng, fields):
    local = pe_d_field(fields, LOCAL_PLAYER)
    for p in range(20):
        base = PE_D_PLAYERS + PE_D_PLAYER * p
        active = 1 if p == local else rng.choice([0, 0, 1, 1, rng.getrandbits(32)])
        fields += [(base, active, 4), (base + 0xc, rng.choice([0, 1, 2, rng.getrandbits(32)]), 4),
                   (base + 0x88, rng.choice([0, 1, 1, rng.getrandbits(32)]), 4)]


def pe_d_menu5(rng, fields):
    local = pe_d_field(fields, LOCAL_PLAYER)
    page = rng.choice([0, 1, 1, 1, 2, 3, 4, 5, 6, 7, 8, rng.getrandbits(32)])
    _pe_case["d_page"] = page
    fields += [(0x2d298, page, 4), (0x2d29c, rng.choice([0, 0, 0, 0, 1, 5]), 4)]
    p = PE_D_PLAYERS + PE_D_PLAYER * local
    fields += [(p + 4, rng.choice([0, 1, 2, 3, 3, 4, rng.getrandbits(32)]), 4), (p + 0x8c, rng.randrange(60), 4)]
    fields += [(p + 0x94 + 4 * k, rng.choice([0, 10, 20, 30, 50, 0xFFFFFFFF]), 4) for k in range(8)]
    fields += [(PE_D_PLAYERS + 0x134, rng.choice([0, 0x1000, rng.getrandbits(32)]), 4)]
    # The settlers the groups name (pe_d_globals5 picks them from 1..40).
    types = [0x24, 0x2c, 0x2b, 0x29, 0x28, 0x16, 0x17]
    kind = rng.choice(types)
    for n in range(1, 41):
        x, y = rng.randrange(300), rng.randrange(300)
        art = kind if rng.random() < 0.7 else rng.choice(types + [rng.getrandbits(8)])
        owner = local if rng.random() < 0.8 else rng.getrandbits(8)
        fields += [(PE_D_SETTLERS + 64 * n, owner, 1), (PE_D_SETTLERS + 64 * n + 1, art, 1),
                   (PE_D_SETTLERS + 64 * n + 4, x, 2), (PE_D_SETTLERS + 64 * n + 6, y, 2),
                   (PE_D_TILES + (x * 0x300 + y) * 24 + 6, rng.choice([5, 6, 5, 2, rng.getrandbits(8)]), 1)]
    if page == 1 and rng.random() < 0.8:  # settler 1: the local player's mage (pe_d_globals5 makes it the group)
        fields += [(PE_D_SETTLERS + 64, local, 1), (PE_D_SETTLERS + 65, 0x24, 1)]
        if rng.random() < 0.5:  # on a spell button, often the hover event, no spell chosen, races 0..3
            cell, origin_x, origin_y = _pe_case["layout"][1][7], _pe_case["layout"][1][8], _pe_case["layout"][1][9]
            fields += [(LOGIC_THREAD + PE_MOUSE_X, origin_x + cell * rng.randint(4, 15) + rng.randrange(cell), 4),
                       (LOGIC_THREAD + PE_MOUSE_Y, origin_y + cell * rng.randint(28, 91) + rng.randrange(cell), 4),
                       (LOGIC_THREAD + PE_IDLE, rng.choice([0, 9, 9]), 4), (0x2d29c, 0, 4),
                       (p + 4, rng.randrange(4), 4)]


def pe_d_globals5(rng):
    fields = [(0x007DFD68, rng.choice([0, 1, 2, 3, 9, 0xFFFFFFFF]), 4),   # g_currentSettlerGroup
              (0x007DFDB0, rng.choice([0, 0, 67]), 4)]                   # g_campaignMission
    mage = _pe_case.get("d_page") == 1 and rng.random() < 0.8
    for g in range(10):
        count = 1 if mage else rng.choice([0, 1, 1, 2, 3, 5, 9])
        fields += [(PE_D_GROUP_CHANGED + 4 * g, rng.choice([0, 0, 1]), 4), (PE_D_GROUP_COUNTS + 2 * g, count, 2)]
        fields += [(PE_D_GROUP_LISTS + 200 * g + 2 * i, 1 if mage else rng.randrange(1, 41), 2)
                   for i in range(count)]
    return fields


def pe_d_globals7(rng):
    return [(0x007DFD48, rng.choice([0, 2000, 3000, rng.getrandbits(32)]), 4),  # g_gameTick
            (0x007A7A42, rng.choice([0, 0, 1]), 1)                               # g_gameSettings option2a
            ] + ec_interlocked_stubs(rng, None, None)  # the texts' CRT locks (specs/logic.py)


PE_MENU_PRESETS.update({"menu5": pe_d_menu5, "menu6": pe_d_menu6, "menu7": pe_d_menu7, "menu8": pe_d_menu8})
PE_MENU_GLOBALS.update({
    "menu5": pe_d_globals5,
    "menu6": lambda rng: [(0x007ACFA4, rng.choice([2, 8, 12, 13, 15, 16, 20]), 4)],  # g_strengthDivisor
    "menu7": pe_d_globals7,
})
# (end of the part)
#
# --- frame, keys, map ---
# Focus "keys": several key presses (the switch's keys, the cheat keys,
# Enter with the chat input); focus "map": clicks on the map, the drag
# selection and the right click with groups, hit areas, buildings,
# settlers and tiles set up.
PE_MAP_SETTLERS = 60
PE_MAP_BUILDINGS = 12
PE_PLAYERS = 0x11943dc
PE_PLAYER_BYTES = 0x148


def pe_with_byte(e: list, changes: dict) -> list:
    data = bytearray(b"".join(d.to_bytes(4, "little") for d in e))
    for k, v in changes.items():
        data[k] = v
    return [int.from_bytes(bytes(data[i:i + 4]), "little") for i in range(0, 20, 4)]


def pe_keys_events(rng) -> list:
    keys = [9, 13, 0x20, 0x24, 0x25, 0x26, 0x27, 0x28, *range(0x31, 0x3a), 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
            0x49, 0x4a, 0x4b, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x6b, 0x6d,
            0x70, 0x71, 0x72, 0x74, 0x75, 0x76, 0x77, 0x77, 0x77, 0x7b]
    return [pe_with_byte(pe_event(0x01, rng), {4: rng.choice(keys), 1: rng.choice([0, 1, 2, 4, 6])})
            for _ in range(1 + rng.randrange(4))]


def pe_players(rng, fields) -> None:
    for p in range(20):
        base = PE_PLAYERS + p * PE_PLAYER_BYTES
        fields += [(base + 0x00, rng.choice([0, 1, 1]), 4), (base + 0x04, rng.randrange(4), 4),
                   (base + 0x0c, rng.randrange(3), 4), (base + 0x1c, rng.randrange(40), 4),
                   (base + 0x88, rng.randrange(2), 4), (base + 0x8c, rng.randrange(80), 4)]
        fields += [(base + 0x94 + 4 * k, rng.randrange(40), 4) for k in range(8)]


def pe_settlers(rng, fields, local: int) -> None:
    for n in range(1, PE_MAP_SETTLERS + 1):
        s = SETTLERS + n * SETTLER_BYTES
        fields += [(s + 0, local if rng.random() < 0.8 else rng.randrange(4), 1),
                   (s + 1, rng.choice([0x24, 0x24, 0x17, 1, 2, 5, 10, 11, 20, 21, 30, rng.randrange(0x30)]), 1),
                   (s + 3, rng.randrange(3), 1), (s + 4, rng.randrange(20, 100), 2), (s + 6, rng.randrange(20, 100), 2)]


def pe_buildings(rng, fields, local: int) -> None:
    for n in range(PE_MAP_BUILDINGS + 1):
        b = BUILDINGS + n * BUILDING_BYTES
        fields += [(b + 0x00, local if rng.random() < 0.8 else rng.randrange(4), 1),
                   (b + 0x02, rng.randrange(20, 100), 2), (b + 0x04, rng.randrange(20, 100), 2),
                   (b + 0x06, rng.choice([1, 2, 3, 5, 0x0e, 0x18, 0x19, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x24, 0x2f,
                                          0x30, 0x32, 0x33, 0x34, rng.randrange(60)]), 1),
                   (b + 0x0a, rng.randrange(20, 100), 2), (b + 0x0c, rng.randrange(20, 100), 2),
                   (b + 0x21, 0 if rng.random() < 0.8 else 1, 1)]


def pe_map_tiles(rng, fields, local: int) -> None:
    # Areas 0/1, owners and settlers on tiles of the play area 20..100; the
    # MapOffset table with growing distances.
    for _ in range(300):
        x, y = rng.randrange(20, 100), rng.randrange(20, 100)
        t = tile(x, y)
        fields += [(t + 0x14, rng.randrange(2), 2), (t + 0x08, rng.choice([local, 0xff, rng.randrange(4)]), 1),
                   (t + 0x00, rng.randrange(PE_MAP_SETTLERS + 1) if rng.random() < 0.5 else 0, 2)]
    for k in range(64):
        o = NEIGHBOUR_OFFSETS + 16 * k
        distance = (k // 8 if rng.random() < 0.9 else 7) if k else rng.choice([0, 0, 0, 6])
        fields += [(o, rng.randrange(-3, 4) & 0xFFFFFFFF, 4), (o + 4, rng.randrange(-3, 4) & 0xFFFFFFFF, 4),
                   (o + 8, distance, 4)]


def pe_map_presets(rng, fields) -> None:
    local = rng.randrange(4)
    fields += [(LOCAL_PLAYER, local, 4), (MAP_SIZE, 128, 4)]
    pe_players(rng, fields)
    pe_settlers(rng, fields, local)
    pe_buildings(rng, fields, local)
    pe_map_tiles(rng, fields, local)
    menu = rng.choice([0, 1, 1, 4, 4, 4, 5, 5, 2])
    fields += [(0x2d284, menu, 4), (0x2d288, rng.randrange(2), 4), (0x2d28c, rng.randrange(2), 4),
               (0x2d298, rng.choice([0, 1, 2, 2, 6, 9, 13, 14, 16, 17, 3]), 4), (0x2d29c, rng.randrange(4), 4),
               (0x2d2f0, rng.randrange(60), 4), (0x2d2e4, rng.randrange(20, 100), 4),
               (0x2d2e8, rng.randrange(20, 100), 4), (0x2d2d8, rng.randrange(100), 4)]


def pe_map_globals(rng) -> list:
    # The drag: a click (start and end within a few pixels) or a box.
    start_x, start_y = rng.randrange(1024), rng.choice([rng.randrange(768), rng.randrange(8)])
    if rng.random() < 0.5:
        end_x, end_y = start_x + rng.randrange(-4, 5), start_y + rng.randrange(-4, 5)
    else:
        end_x, end_y = rng.randrange(1024), rng.randrange(768)
    fields = [(0x007DFD34, 1 if rng.random() < 0.7 else 0, 4), (0x007DFB9C, start_x & 0xFFFFFFFF, 4),
              (0x007DFB98, start_y & 0xFFFFFFFF, 4), (0x007DFD38, end_x & 0xFFFFFFFF, 4),
              (0x007DFD3C, end_y & 0xFFFFFFFF, 4), (0x007DFD70, rng.randrange(100), 4),
              (0x007DFD6C, rng.randrange(PE_MAP_BUILDINGS + 1), 4), (0x00730F54, rng.randrange(2), 4),
              (0x007DFD68, rng.choice([-1, 0, 1, 2, 9]) & 0xFFFFFFFF, 4)]
    # The settler groups: counts and lists (settler numbers 1..PE_MAP_SETTLERS).
    for g in range(10):
        count = rng.choice([0, 1, 1, 2, 5, 6, 21, 100, rng.randrange(8)])
        fields.append((0x007AD620 + 2 * g, count, 2))
        fields += [(0x007AD634 + 200 * g + 2 * i, rng.randrange(1, PE_MAP_SETTLERS + 1), 2)
                   for i in range(min(count, 24))]
        fields.append((0x007AD5F8 + 4 * g, rng.randrange(2), 4))
    # counts[-1] (group -1) is the high half of the last flag, which is only ever 0 or 1: always 0 in the game,
    # and ours takes it for granted (SettlersInGroup, settler_groups.h). (The draw keeps the other inputs as they were.)
    rng.randrange(3)
    fields.append((0x007AD61E, 0, 2))
    # The hit areas (read half 0 or 1): kinds of settlers, 100 = a building.
    half = rng.randrange(2)
    count = rng.choice([0, 1, 3, 8, 20])
    fields += [(0x007DFD64, half, 4), (0x007DFD5C, count, 4)]
    for k in range(count):
        a = 0x007ADE08 + 10 * (half + 2 * k)
        kind = rng.choice([1, 5, 9, 0x0a, 0x0b, 0x14, 0x15, 0x1d, 0x28, 0x32, 0x33, 100, 100, rng.randrange(0x40)])
        number = rng.randrange(1, PE_MAP_BUILDINGS + 1) if kind == 100 else rng.randrange(1, PE_MAP_SETTLERS + 1)
        near = rng.random() < 0.7  # most hit areas near the drag start, so the box finds them
        x = start_x + rng.randrange(-12, 13) if near else rng.randrange(1024)
        y = start_y + rng.randrange(-6, 34) if near else rng.randrange(768)
        fields += [(a, kind, 2), (a + 2, x & 0xFFFF, 2), (a + 4, y & 0xFFFF, 2), (a + 6, number, 2)]
    # A priest alone in the group sometimes (the spell).
    if rng.random() < 0.3:
        fields += [(0x007AD620 + 2 * g, 1, 2) for g in range(10)]
    return fields


def pe_map_focus_events(rng) -> list:
    out = []
    for _ in range(1 + rng.randrange(3)):
        t = rng.choice([0x10, 0x10, 0x12, 0x12, 0x13, 0x15, 0x15, 0x16])
        e = pe_event(t, rng)
        if t == 0x15 and rng.random() < 0.8:
            e = pe_with_byte(e, {1: rng.choice([0, 1, 2, 4])})
        if t == 0x12 and rng.random() < 0.8:
            e = pe_with_byte(e, {1: rng.choice([0, 1, 2, 4, 6])})
        if t == 0x16:  # stay on the map (the panel menus are other parts' foci)
            x, y = 220 + rng.randrange(800), rng.randrange(768)
            e = pe_with_byte(e, {8: x & 0xFF, 9: x >> 8, 10: y & 0xFF, 11: y >> 8})
        out.append(e)
    return out


# The map name for the campaign cheat (F8): GameSettings +0x2c (an MSVC 6
# string, copied by GameSettings::MapName) points at a text in the scratch
# area of the world: "Single" + a letter + two digits, or something else.
PE_MAP_NAME = LOGIC_THREAD + 0x5000


def pe_map_name_text(rng) -> bytes:
    if rng.random() < 0.2:
        return bytes(rng.choice(b"SingleXZ0123") for _ in range(rng.randrange(16)))
    letter = rng.choice(b"jerZGx")
    digits = bytes([rng.choice(b"0011123456789"), rng.choice(b"0123456789/:")])
    return b"Single_" + bytes([letter]) + digits + b"_map" + bytes(rng.randrange(3))


def pe_keys_presets(rng, fields) -> None:
    pe_map_presets(rng, fields)
    text = pe_map_name_text(rng)
    _pe_case["map_name"] = len(text)
    fields += [(PE_MAP_NAME, 0, 1)] + [(PE_MAP_NAME + 1 + i, c, 1) for i, c in enumerate(text + bytes(1))]
    # The chat input (+0x3f8, a wstring) with a short text after the prompt,
    # or none; the notification lists, often only the last one filled.
    t = LOGIC_THREAD
    length = rng.randrange(12)
    fields += [(t + 0x3fc, 0 if rng.random() < 0.2 else WORLD_BASE + PE_MAP_NAME + 0x102, 4), (t + 0x400, length, 4),
               (t + 0x404, 31, 4), (t + 0x40c, rng.randrange(8), 4), (PE_MAP_NAME + 0x100, 0, 2)]
    fields += [(PE_MAP_NAME + 0x102 + 2 * i, rng.randrange(0x20, 0x7f), 2) for i in range(length)]
    fields += [(PE_MAP_NAME + 0x102 + 2 * length, 0, 2)]
    if rng.random() < 0.5:
        fields += [(0x2d320 + 0x4b0 * k, 0, 4) for k in range(rng.randrange(1, 4))]


def pe_keys_globals(rng) -> list:
    length = _pe_case.get("map_name", 0)
    return pe_map_globals(rng) + [(0x007DFDA8, 9 if rng.random() < 0.4 else 0, 4),  # g_cheatMode
                                  (0x007A7A18 + 0x2c + 4, WORLD_BASE + PE_MAP_NAME + 1, 4),
                                  (0x007A7A18 + 0x2c + 8, length, 4), (0x007A7A18 + 0x2c + 12, length | 31, 4)]


PE_MENU_PRESETS["map"] = pe_map_presets
PE_MENU_GLOBALS["map"] = pe_map_globals
PE_MENU_PRESETS["keys"] = pe_keys_presets
PE_MENU_GLOBALS["keys"] = pe_keys_globals
# (end of the part)
#

# The foci of the cases: 30 % general, the rest spread over the menus. For
# work on one part, the environment variable PE_FOCUS (e.g. "menu4") makes
# every case use that focus (development only; recorded passes need the
# default mixture).
PE_FOCI = ["menu1", "menu2", "menu3", "menu4", "menu5", "menu6", "menu7", "menu8", "keys", "map", "map"]


def pe_focus(rng) -> str:
    import os as _os
    forced = _os.environ.get("PE_FOCUS")
    if forced:
        return forced
    return "general" if rng.random() < 0.3 else rng.choice(PE_FOCI)


def pe_presets(rng, pool, args):
    focus = pe_focus(rng)
    _pe_case["focus"] = focus
    return pe_presets_for(focus)(rng, pool, args)


def pe_globals(rng, pool, args):
    return pe_globals_for(_pe_case["focus"])(rng, pool, args)


SPECS += [
    Spec("CLogicThread_ProcessEvents", 0x00524fa0, "logicthread", [], presets=pe_presets, globals=pe_globals,
         callees=PE_CALLEES, eax_mask=0, virtuals={0xc: 2},
         # The jump table 0x534c00 and its index 0x534cbc follow the last ret.
         cover_until=0x00534c00,
         # Bounded spec (policy for large functions): the default mixture
         # (2000 x 8 cases, 2026-11-28) covers 2759 of 3445 blocks with 0
         # mismatches; the focused runs (PE_FOCUS) of each part covered all
         # of its blocks (re/process_events.md); quick runs do 900 cases.
         case_scale=8, quick_cases=900),
]
