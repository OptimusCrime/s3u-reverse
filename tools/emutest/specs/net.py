"""Emulator specs, part `net`: specs of the replacements in src/s3re/game/net/.

Not a standalone module: specs/__init__.py executes every part, in
PARTS order, into one shared namespace (common first), so a part uses
the names of common.py and of its own earlier lines without imports.
"""
BLOCK_SOURCE = SCRATCH + 3 * SCRATCH_SLOT_BYTES


def block_size(rng, pool) -> int:
    return rng.choice([0, 1, 4, 15, 16, 17, 32, 48, rng.randrange(0x60)])

SPECS += [
    Spec("Lobby_MemoryBlock_Size", 0x00601270, "thiscall", [], presets=block_world(0)),
    # 0x60134b: the catch(...) handler (only reachable by an exception).
    Spec("Lobby_MemoryBlock_Reserve", 0x00601280, "thiscall", [block_size], eax_mask=0, presets=block_world(0),
         new_fails=0.15, exempt_blocks=(0x0060134b,)),
    Spec("Lobby_MemoryBlock_Append", 0x00601170, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER)], eax_mask=0,
         presets=block_world(0), new_fails=0.1),
    # 0x60122d: the catch(...) handler.
    Spec("Lobby_MemoryBlock_AppendBytes", 0x006011c0, "thiscall", [one_of(WORLD_BASE + BLOCK_SOURCE), block_size],
         eax_mask=0, presets=block_world(0), new_fails=0.1, exempt_blocks=(0x0060122d,)),
    Spec("Lobby_MemoryBlock_At", 0x00600ee0, "thiscall", [below(0x42)], presets=block_world(0), new_fails=0.1),
    Spec("Lobby_MemoryBlock_Equal", 0x00600ea0, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER, WORLD_BASE)],
         presets=block_world(0)),
    Spec("Lobby_MemoryBlock_Copy", 0x00600e40, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER)],
         presets=block_world(0), new_fails=0.1),
    # cover_until: nop padding follows the tail jump.
    Spec("Lobby_MemoryBlock_Destroy", 0x00600e70, "thiscall", [], presets=block_world(0), cover_until=0x00600e7b),
    Spec("Lobby_CLMGeneric_SetHeader", 0x00603270, "thiscall", [anything], eax_mask=0, presets=block_world(4),
         new_fails=0.1),
    Spec("Lobby_CLMGeneric_Construct", 0x00601e80, "thiscall", [anything], presets=block_world(4), new_fails=0.1),
    Spec("Lobby_CLMGeneric_Equal", 0x006027d0, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER, WORLD_BASE)],
         presets=block_world(4)),
    Spec("Lobby_CLMGeneric_Destroy", 0x00602190, "thiscall", [], presets=block_world(4), cover_until=0x0060219e),
]


# -- wip/console-r13: CMenuSharedData's small members (menu_shared_data.cpp).
# The shared data at world 0: the requested state small, the processed
# request -1, the requested one or another, online 0 or set, the session
# description's +0 (0 or not) and its GUID at +8 zero or with one byte set.
# The network callees are probed; ReturnThis, the critical-section members,
# Win32::CLock, IsRequestSuperseded and Net_sub_5bb200 run (S3.EXE's code;
# Enter/LeaveCriticalSection are API probes).
def msd_state(rng, pool, args):
    requested = rng.randrange(7)
    out = [(0x0c, requested, 4),
           (0x10, rng.choice([0xFFFFFFFF, requested, rng.randrange(7)]), 4),
           (0x15c, rng.choice([0, 0, 1, 0x80]), 1),
           (0xcc, rng.choice([0, 0, 1, rng.getrandbits(32)]), 4)]
    out += [(0xcc + 8 + i, 0, 1) for i in range(16)]
    if rng.random() < 0.5:
        out.append((0xcc + 8 + rng.randrange(16), rng.randrange(1, 256), 1))
    return out


def msd_keep(rng, pool) -> int:
    return rng.choice([0, 1, 0x100, rng.getrandbits(32)])


# The connection-shortcut vector at world 0 (FAKE_VTABLE, slot 1 probed):
# capacity and length small or 0; its bare resize 0x463c10 probed (fails
# about one call in three).
def msd_vector(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (0x0c, rng.choice([0, 0, rng.randrange(8)]), 4),
            (0x14, rng.choice([0, 0, rng.randrange(8), rng.getrandbits(32)]), 4)]


MSD_RESIZE = {0x00463c10: (1, "thiscall", lambda h: 0 if h % 3 == 0 else (1 if h % 3 == 1 else h | 1))}

SPECS += [
    Spec("CMenuSharedData_GetLock", 0x004672d0, "thiscall", []),
    Spec("CMenuSharedData_Lock", 0x00467290, "thiscall", []),
    Spec("CMenuSharedData_Unlock", 0x004672b0, "thiscall", []),
    Spec("CMenuSharedData_IsRequestSuperseded", 0x004682d0, "thiscall", [], presets=msd_state),
    Spec("CMenuSharedData_BeginNetOperation", 0x00468270, "thiscall", [msd_keep], presets=msd_state),
    Spec("CMenuSharedData_EndNetOperation", 0x004682a0, "thiscall", [msd_keep], presets=msd_state),
    Spec("CMenuSharedData_SetNetError", 0x00468200, "thiscall", [anything], presets=msd_state),
    # EAX: ~CLock's (LeaveCriticalSection's) in the original; no caller reads it.
    Spec("CMenuSharedData_RequestLeaveSession", 0x004672e0, "thiscall", [], presets=msd_state, eax_mask=0),
    Spec("CMenuSharedData_DisconnectFromLobby", 0x00467890, "thiscall", [], presets=msd_state, eax_mask=0,
         callees={0x005dd380: (0, "thiscall", "probe"), 0x005dadf0: (0, "thiscall", "probe")}),
    Spec("CMenuSharedData_UnlinkFromLobbyGame", 0x004681d0, "thiscall", [], presets=msd_state,
         callees={0x00436b90: (0, "thiscall", "probe"), 0x00454c20: (1, "thiscall", "probe")}),
    # 0x468505: the length clamp after growing an empty vector (its length is 0 there).
    Spec("WCValOrderedVector_CConnectionShortcut_IndexCheck", 0x004684c0, "thiscall",
         [lambda rng, pool: rng.choice([rng.randrange(-2, 10) & 0xFFFFFFFF, rng.getrandbits(32)])],
         presets=msd_vector, virtuals={0x04: 1}, callees=MSD_RESIZE, exempt_blocks=(0x00468505,)),
    Spec("WCValOrderedVector_CConnectionShortcut_resize", 0x004685b0, "thiscall",
         [lambda rng, pool: rng.choice([rng.randrange(10), rng.getrandbits(32)])], presets=msd_vector,
         callees=MSD_RESIZE),
]


# -- wip/console-r13: CNetThreadBase (net_thread_base.cpp). The thread at
# world 0 (the destructors get its handle part, world + 4); CGameThread's
# members, SetPriority and PostThreadMessage probed; g_app (0x7e9168) a world
# address.
NTB_CALLEES = {
    0x005b5f60: (0, "thiscall", "this"),   # DirectX::CGameThread::CGameThread
    0x005b60a0: (0, "thiscall", "probe"),  # DirectX::CGameThread::~CGameThread
    0x005b6160: (0, "thiscall", "probe"),  # DirectX::CGameThread::OnStart
    0x0060e9d0: (1, "thiscall", "probe"),  # Win32::CThread::SetPriority
    0x0060f480: (3, "thiscall", "probe"),  # Win32::CMessagedThread::PostThreadMessage
}

SPECS += [
    Spec("CNetThreadBase_Construct", 0x0046a000, "thiscall", [], callees=NTB_CALLEES),
    Spec("CNetThreadBase_Destroy", 0x0046a050, "fastcall", [one_of(WORLD_BASE + 4), anything], callees=NTB_CALLEES),
    Spec("CNetThreadBase_ScalarDeletingDestructor", 0x0046a020, "fastcall",
         [one_of(WORLD_BASE + 4), anything, string_bool], callees=NTB_CALLEES),
    Spec("CNetThreadBase_SetConnections", 0x0046a070, "thiscall", [anything, anything, anything, anything],
         eax_mask=0),  # void: EAX is a leftover argument (the caller ignores it)
    Spec("CNetThreadBase_OnStart", 0x0046a090, "thiscall", [], callees=NTB_CALLEES,
         globals=lambda rng, pool, args: [(0x007e9168, WORLD_BASE + SCRATCH, 4)]),
]
