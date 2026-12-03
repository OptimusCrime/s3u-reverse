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

# ddraw-r13: LobbyClient::priv::CLobbyServer (lobby_server.cpp): a record of
# two strings at the world (+0, +0x10), the other record's strings at
# STRING_OTHER (sometimes sharing buffers, sometimes over-long).
LOBBY_SERVER_STRINGS = member_strings((0x0, 0x10), (0x0, 0x10))

SPECS += [
    Spec("LobbyClient_CLobbyServer_Construct", 0x005c46b0, "thiscall", [], presets=LOBBY_SERVER_STRINGS),
    # The second source may be the target's own +0x10 (the inlined assign's
    # self-assignment path). Dead: 0x5c4749, the clamp of the length to
    # npos (an unsigned length is never above 0xffffffff).
    Spec("LobbyClient_CLobbyServer_ConstructFrom", 0x005c46e0, "thiscall",
         [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR + 0x10),
          one_of(STRING_OTHER_PTR + 0x10, STRING_OTHER_PTR, WORLD_BASE + 0x10)],
         presets=LOBBY_SERVER_STRINGS, globals=null_string_count, exempt_blocks=(0x005c4749,)),
    Spec("LobbyClient_CLobbyServer_GetSecond", 0x005c4820, "thiscall", []),
    # AL compared: the upper bytes of EAX are leftovers of the comparisons.
    Spec("LobbyClient_CLobbyServer_Less", 0x005c4830, "thiscall", [one_of(STRING_OTHER_PTR, WORLD_BASE)],
         eax_mask=0xFF, presets=LOBBY_SERVER_STRINGS),
]

# ddraw-r13: LobbyClient::priv::CHelperThread's OnStart and Main
# (lobby_helper_thread.cpp): ECX = the object + 0x18 (the vtordisp thunks'
# adjusted pointer), the vbtable at world 0x100 with random base offsets;
# the three Win32 callees probed.
HELPER_THREAD_CALLEES = {0x0060f430: (0, "thiscall", "probe"),   # CMessagedThread::OnStart
                         0x0060e9d0: (1, "thiscall", "probe"),   # CThread::SetPriority
                         0x0060d6d0: (0, "thiscall", "probe")}   # CMessageQueue::RunWithIdle


def helper_thread_world(rng, pool, args):
    return [(0, WORLD_BASE + 0x100, 4)] + [(0x100 + 4 * k, rng.randrange(0x40) * 4, 4) for k in range(3)]


SPECS += [
    Spec(name, address, "fastcall", [one_of(WORLD_BASE + 0x18), anything], presets=helper_thread_world,
         callees=HELPER_THREAD_CALLEES)
    for name, address in (("LobbyClient_CHelperThread_OnStart", 0x005c44f0),
                          ("LobbyClient_CHelperThread_Main", 0x005c4510))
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


# -- wip/net-r14: small members of Dirk/Net.cpp / MenuNetThread.cpp
# (net_small.cpp). The object at world 0 (the thread deleting destructors
# get the handle part, world + 4; CFTPThread's its thread part + 0xac);
# callees that cannot run on a random world (destructors, the big
# Net_sub_46e290, the CRT's dynamic_cast, the network code of other
# groups) are probed.
def net_probe(count=0, convention="thiscall", returns="probe"):
    return (count, convention, returns)


def net_byte_flags(*offsets):
    def presets(rng, pool, args):
        return [(o, rng.choice([0, 0, 1, rng.randrange(256)]), 1) for o in offsets]
    return presets


def net_zero_sometimes(offset, chance=0.4):
    def presets(rng, pool, args):
        return [(offset, 0, 4)] if rng.random() < chance else []
    return presets


def net_vector(rng, pool, args):
    """A Watcom vector at world 0 with its data at world 0x1000 (or none), and
    one at world 0x400 (an assignment's source)."""
    out = []
    for at in (0, 0x400):
        out += [(at + 8, 0 if rng.random() < 0.2 else WORLD_BASE + 0x1000, 4),
                (at + 0x10, rng.randrange(-2, 30) & 0xFFFFFFFF, 4),
                (at + 0x14, rng.randrange(-2, 30) & 0xFFFFFFFF, 4)]
    return out


def net_data_vector(rng, pool, args):
    return [(8, WORLD_BASE + 0x1000, 4), (0x10, rng.randrange(-3, 40) & 0xFFFFFFFF, 4),
            (0x14, rng.randrange(-3, 40) & 0xFFFFFFFF, 4)]


def net_small_keys(rng, pool, args):
    return [(0x100 + 4 * i, rng.randrange(3), 4) for i in range(48)]


def net_key_pointer(rng, pool):
    return WORLD_BASE + 0x120 + 4 * rng.randrange(32)


def net_sometimes_null(h):
    return 0 if h % 3 == 0 else h | 1


SPECS += [
    Spec("CNetThread_ScalarDeletingDestructor", 0x0046a390, "fastcall",
         [one_of(WORLD_BASE + 4), anything, string_bool], callees={0x0046a3c0: net_probe()}),
    Spec("CNetBounceThread_ScalarDeletingDestructor", 0x0046f610, "fastcall",
         [one_of(WORLD_BASE + 4), anything, string_bool], callees={0x0046f640: net_probe()}),
    Spec("MenuCNetThread_ScalarDeletingDestructor", 0x0045f030, "fastcall",
         [one_of(WORLD_BASE + 4), anything, string_bool], callees={0x0045f170: net_probe()}),
    Spec("CNetSession_ScalarDeletingDestructor", 0x0046fab0, "thiscall", [string_bool],
         callees={0x0046fad0: net_probe()}),
    Spec("CFTPThread_ScalarDeletingDestructor", 0x00466240, "fastcall",
         [one_of(WORLD_BASE + 0xac), anything, string_bool],
         callees={0x00466280: net_probe(), 0x005befd0: net_probe(), 0x0060dff0: net_probe()}),
    # EAX: Win32::CThread::Execute ignores OnExit's.
    Spec("CNetThread_OnExit", 0x0046ab00, "thiscall", [], eax_mask=0, presets=net_byte_flags(0x89, 0x8a),
         callees={0x005b6470: net_probe(), 0x0049ded0: net_probe(1), 0x0049dda0: net_probe()}),
    Spec("CNetBounceThread_OnExit", 0x0046f6b0, "thiscall", [], eax_mask=0, presets=net_byte_flags(0x59, 0x5a),
         callees={0x005b6470: net_probe(), 0x0049ded0: net_probe(1), 0x0049dda0: net_probe()}),
    Spec("CNetThread_MarkPlayerAndUpdate", 0x0046c6c0, "thiscall", [one_of(WORLD_BASE + 0x2000)],
         callees={0x0046e290: net_probe()}),
    Spec("CNetThread_PassToLogic", 0x0046c8b0, "thiscall", [one_of(WORLD_BASE + 0x2000), anything],
         callees={0x004309c0: net_probe(3)}),
    Spec("CNetThread_InitCrcTable", 0x0046dc20, "thiscall", []),
    Spec("CNetThread_Crc32", 0x0046dbd0, "thiscall", [one_of(WORLD_BASE + 0x2000), between(-3, 0x80)]),
    Spec("CNetSession_RemotePlayer", 0x00470df0, "thiscall", []),
    # AL: the first path leaves the rest of EAX as the caller's.
    Spec("CNetSession_vf11", 0x00470b10, "thiscall", [anything], eax_mask=0xFF, presets=net_byte_flags(0x100)),
    Spec("CNetSession_RememberRemotePlayer", 0x004714d0, "thiscall", [anything],
         presets=net_zero_sometimes(0xfc, 0.5), callees={0x0061f9f0: net_probe(5, "cdecl")}),
    # The message's bytes 3 and 5..7 are uninitialized stack in the original.
    Spec("CNetSession_SendKillPlayer", 0x00471800, "thiscall", [anything, anything, anything],
         presets=lambda rng, pool, args: [(0xf8, WORLD_BASE + 0x200, 4), (0x200, FAKE_VTABLE, 4)],
         virtuals={0x10: (4, {2: ((0, 3), (4, 1))})}),
    Spec("CNetSession_KillPlayer", 0x004717e0, "thiscall", [anything, anything],
         callees={0x00471590: net_probe(1, "stdcall"), 0x00471800: net_probe(3)}),
    Spec("NetPlayerOfId", 0x00471590, "stdcall", [anything],
         callees={0x00435390: net_probe(1, "thiscall", lambda h: WORLD_BASE + (h & 0xff0))}),
    # AL: the one caller stores AL.
    Spec("Net_IsLocalPlayerId", 0x00470440, "stdcall", [anything], eax_mask=0xFF,
         callees={0x00435590: net_probe(1, "thiscall", lambda h: h & 0x101),
                  0x00435390: net_probe(1, "thiscall", lambda h: WORLD_BASE + (h & 0xff0)),
                  0x0049f350: net_probe(0, "thiscall", lambda h: h % 3)}),
    Spec("Net_CallSession5bb910", 0x00470160, "thiscall", [], callees={0x005bb910: net_probe(1)}),
    Spec("Net_IsvListFirst20", 0x00473100, "thiscall", [], presets=net_zero_sometimes(0x0c)),
    Spec("Net_IsvListFirst0c", 0x00473110, "thiscall", [], presets=net_zero_sometimes(0x0c)),
    Spec("Net_LinkInit", 0x00473270, "thiscall", [one_of(WORLD_BASE + 0x100)]),
    Spec("Net_EqualsKey20", 0x00472020, "stdcall", [net_key_pointer, net_key_pointer], presets=net_small_keys),
    Spec("Net_LessKey20", 0x00472040, "stdcall", [net_key_pointer, net_key_pointer], presets=net_small_keys),
    Spec("Net_LessKey", 0x00472420, "stdcall", [net_key_pointer, net_key_pointer], presets=net_small_keys),
    Spec("Net_InsertRecord20", 0x00472100, "thiscall", [one_of(WORLD_BASE + 0x200)],
         callees={0x0060bbe0: net_probe(1, "thiscall", net_sometimes_null)}),
    Spec("ConnectionShortcutVector_Assign", 0x00472ad0, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=net_vector,
         callees={0x00473120: net_probe(1)}),
    Spec("RunningSessionVector_Assign", 0x00463b80, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=net_vector,
         callees={0x00463dd0: net_probe(1)}),
    Spec("Net_PtrVectorRemoveAt", 0x004730c0, "thiscall", [between(0, 40)], presets=net_data_vector),
    # EAX: the caller's when nothing grows (no caller reads it).
    Spec("Menu_VectorGrowZeroed", 0x00463960, "thiscall", [between(-3, 60)], eax_mask=0, presets=net_data_vector),
    Spec("RunningSessionVector_Resize", 0x00463bc0, "thiscall",
         [lambda rng, pool: rng.choice([rng.randrange(32), rng.getrandbits(32)])], presets=net_vector,
         callees={0x00463510: net_probe(1, "thiscall", net_sometimes_null)}),
    Spec("MenuCNetThread_OnExit", 0x0045f4a0, "thiscall", [],
         callees={0x0060b560: net_probe(), 0x0060d3e0: net_probe(), 0x005b6470: net_probe()}),
    Spec("Menu_LeaveSessionState", 0x004619d0, "thiscall", [],
         presets=lambda rng, pool, args: [(0x44, WORLD_BASE + 0x400, 4)],
         callees={0x00468270: net_probe(1), 0x004682a0: net_probe(1), 0x00471510: net_probe()}),
    Spec("Menu_RemoveWaitable", 0x00462ff0, "thiscall", [anything],
         presets=lambda rng, pool, args: [(0, FAKE_VTABLE, 4)], virtuals={0x04: 1},
         callees={0x0060b500: net_probe(1, "thiscall", lambda h: 0 if h % 3 == 0 else WORLD_BASE + 0x300)}),
    Spec("Menu_SameWaitable", 0x004628d0, "stdcall", [one_of(WORLD_BASE + 0x100), one_of(WORLD_BASE + 0x200)]),
    Spec("Menu_FtpPosition", 0x004653a0, "thiscall", []),
    # AL: all four callers test AL.
    Spec("Menu_FtpByte8C", 0x004653c0, "thiscall", [], eax_mask=0xFF),
    Spec("Menu_FtpCloseHandle", 0x004653d0, "thiscall", [], presets=net_zero_sometimes(0x0c),
         callees={0x00618580: net_probe()}),
]


# -- wip/net-r14: CEventFile and GamePlayerSetup's network members
# (net_player_setup.cpp). The object at world 0. The MSVCIRT stream calls
# and the network / game-settings members (SendSetup 0x49fdf0, the
# predicates' AL random) are probed; timeGetTime is the emulator's probe.
NET_SETUP_CALLEES = {
    0x0049fdf0: net_probe(),                                       # GamePlayerSetup::SendSetup
    0x004318d0: net_probe(0, "thiscall", lambda h: h & 0x0101),    # GameSettings::IsMultiplayer
    0x004318a0: net_probe(0, "thiscall", lambda h: h & 0x0101),    # GameSettings::IsHost
    0x00437060: net_probe(),                                       # GameSettings::RequestSlotInfos
    0x00435e90: net_probe(),                                       # GameSetup_sub_435e90
    0x004360e0: net_probe(),                                       # GameSettings::ResolveTeamRequests
}
EVENT_FILE_CALLEES = {0x0061d548: net_probe(1), 0x0061d34a: net_probe(2), 0x0061d2f2: net_probe()}


def net_setup_fields(rng, pool, args):
    return [(0x5c, rng.choice([1, 1, 0, 2, 3]), 4), (0x58, rng.randrange(4), 4), (0x64, rng.randrange(4), 4),
            (0x6c, rng.choice([0xFFFFFFFF, rng.randrange(4), rng.randrange(4)]), 4), (0x14, rng.randrange(4), 4)]


def net_small_value(rng, pool):
    return rng.choice([rng.randrange(4), rng.getrandbits(32)])


def net_event_read(rng, pool, args):
    """The read buffer at world 0x1000 (size 0..0x100), the position a
    packet start, sometimes outside; packet sizes 4..60."""
    size = rng.randrange(0x101)
    position = rng.randrange(-2, size // 4 + 3) if rng.random() < 0.15 else rng.randrange(size // 4 + 1)
    out = [(0x74, WORLD_BASE + 0x1000, 4), (0x78, size, 4), (0x7c, (position * 4) & 0xFFFFFFFF, 4)]
    out += [(0x1000 + at, rng.randrange(4, 61), 1) for at in range(-16 + 2, 0x120, 4)]
    return out


def net_pings(rng, pool, args):
    out = [(0x78, rng.choice([rng.randrange(1, 11), rng.randrange(1, 11), rng.randrange(-2, 1) & 0xFFFFFFFF]), 4),
           (0xa4, rng.randrange(10), 4)]
    out += [(0x7c + 4 * i, (rng.randrange(200, 1800) if rng.random() < 0.5 else rng.randrange(-50, 3000))
             & 0xFFFFFFFF, 4) for i in range(10)]
    return out


SPECS += [
    Spec("CEventFile_SetHeaderValue", 0x0049ded0, "thiscall", [anything]),
    Spec("CEventFile_Close", 0x0049dda0, "thiscall", [],
         presets=lambda rng, pool, args: [(0x68, rng.choice([1, 1, 0, 2]), 4)], callees=EVENT_FILE_CALLEES),
    Spec("CEventFile_WriteEvent", 0x0049ddf0, "thiscall", [one_of(WORLD_BASE + 0x2000)],
         callees=EVENT_FILE_CALLEES),
    # 0x49de56: Win32::ThrowOutOfMemory when operator new fails (never returns).
    Spec("CEventFile_ReadEvent", 0x0049de10, "thiscall", [], presets=net_event_read,
         exempt_blocks=(0x0049de56,)),
    Spec("GamePlayerSetup_NetPlayer", 0x0049fbb0, "thiscall", []),
    # AL: both callers test AL.
    Spec("GamePlayerSetup_Byte60", 0x0049f4c0, "thiscall", [], eax_mask=0xFF),
    Spec("GamePlayerSetup_Value58", 0x0049f4e0, "thiscall", []),
    Spec("GamePlayerSetup_RequestedRace", 0x0049f540, "thiscall", []),
    Spec("GamePlayerSetup_Flag54", 0x0049f600, "thiscall", [], presets=net_setup_fields),
    Spec("GamePlayerSetup_SetFlag54", 0x0049f610, "thiscall", [anything], callees=NET_SETUP_CALLEES),
    Spec("GamePlayerSetup_SetValue58", 0x0049f4f0, "thiscall", [net_small_value], presets=net_setup_fields,
         callees=NET_SETUP_CALLEES),
    Spec("GamePlayerSetup_SetRace", 0x0049f520, "thiscall", [net_small_value], presets=net_setup_fields,
         callees=NET_SETUP_CALLEES),
    Spec("GamePlayerSetup_RefreshSlots", 0x0049fea0, "thiscall", [], callees=NET_SETUP_CALLEES),
    Spec("GamePlayerSetup_SetRequestedRace", 0x0049f550, "thiscall", [net_small_value], presets=net_setup_fields,
         callees=NET_SETUP_CALLEES),
    # EAX: the caller's when the party is the current one (`this` at the one
    # call 0x48ddd2; compared in-process only for the other path).
    Spec("GamePlayerSetup_RequestParty", 0x0049f5a0, "thiscall", [net_small_value], eax_mask=0,
         presets=net_setup_fields, callees=NET_SETUP_CALLEES),
    Spec("GamePlayerSetup_AddPing", 0x0049fae0, "thiscall", [anything], presets=net_pings),
    Spec("GamePlayerSetup_PingBars", 0x0049fb20, "thiscall", [], presets=net_pings),
]


# -- wip/net-r14: CNetThread's current-step and status messages (net_small.cpp).
# The thread at world 0, the message at world 0x2000; the combined step
# 0x46dc60 and MessageQueue::Push probed (the pushed copy is on the stack).
def net_current_step(rng, pool, args):
    out = [(0x30c, rng.choice([0, 0, 1, rng.randrange(256)]), 1), (0x88, rng.choice([0, 1]), 1),
           (0x2004, rng.choice([rng.randrange(40), rng.getrandbits(32)]), 4)]
    out += [(0x1d4 + 4 * i, rng.choice([rng.randrange(40), rng.getrandbits(32)]), 4) for i in range(8)]
    return out


def net_status(rng, pool, args):
    now = rng.getrandbits(32)
    delta = 2500 + rng.randint(-300, 300) * rng.choice([1, 1, 1, 0x100000])
    return [(0x378, now, 4), (0xe74, (now - delta) & 0xFFFFFFFF, 4), (0xa4, rng.choice([0, 0, 1, 7]), 1),
            (0xa8, rng.randrange(16), 4)]


SPECS += [
    Spec("CNetThread_OnNetCurrentStep", 0x0046d610, "thiscall",
         [one_of(WORLD_BASE + 0x2000), lambda rng, pool: rng.randrange(8)], eax_mask=0, presets=net_current_step,
         callees={0x0046dc60: net_probe()}),
    Spec("CNetThread_PostStatus", 0x0046db40, "thiscall", [one_of(WORLD_BASE + 0x2000)], eax_mask=0,
         presets=net_status,
         callees={0x004309c0: (3, "thiscall", "probe", None,
                               lambda m, ecx, args: (bytes(m.uc.mem_read(args[0], 0x58)), args[1], args[2]))}),
]
