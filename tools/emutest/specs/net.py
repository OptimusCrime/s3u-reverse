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
    Spec("Lobby_MemoryBlock_Destroy", 0x00600e70, "thiscall", [], presets=block_world(0), cover_until=0x00600e7b, eax_mask=0),
    Spec("Lobby_CLMGeneric_SetHeader", 0x00603270, "thiscall", [anything], eax_mask=0, presets=block_world(4),
         new_fails=0.1),
    Spec("Lobby_CLMGeneric_Construct", 0x00601e80, "thiscall", [anything], presets=block_world(4), new_fails=0.1),
    Spec("Lobby_CLMGeneric_Equal", 0x006027d0, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER, WORLD_BASE)],
         presets=block_world(4)),
    Spec("Lobby_CLMGeneric_Destroy", 0x00602190, "thiscall", [], presets=block_world(4), cover_until=0x0060219e, eax_mask=0),
]

# -- final round s3: Lobby::CLMMessageHandler slots 1 and 2, mov al, 1; ret
# 4 / ret 8 (lobby_handler_constant_slots.cpp, naked copies since wip/l3;
# all of EAX compared, and ECX, EDX and the flags). --
SPECS += [
    Spec("CLMMessageHandler_vf01", 0x005eec30, "thiscall", [anything], out_registers=("ecx", "edx", "eflags")),
    Spec("CLMMessageHandler_vf02", 0x005eec40, "thiscall", [anything, anything], out_registers=("ecx", "edx", "eflags")),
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
    Spec("CMenuSharedData_BeginNetOperation", 0x00468270, "thiscall", [msd_keep], presets=msd_state, eax_mask=0),
    Spec("CMenuSharedData_EndNetOperation", 0x004682a0, "thiscall", [msd_keep], presets=msd_state),
    Spec("CMenuSharedData_SetNetError", 0x00468200, "thiscall", [anything], presets=msd_state, eax_mask=0),
    # EAX: ~CLock's (LeaveCriticalSection's) in the original; no caller reads it.
    Spec("CMenuSharedData_RequestLeaveSession", 0x004672e0, "thiscall", [], presets=msd_state, eax_mask=0),
    Spec("CMenuSharedData_DisconnectFromLobby", 0x00467890, "thiscall", [], presets=msd_state, eax_mask=0,
         callees={0x005dd380: (0, "thiscall", "probe"), 0x005dadf0: (0, "thiscall", "probe")}),
    Spec("CMenuSharedData_UnlinkFromLobbyGame", 0x004681d0, "thiscall", [], presets=msd_state,
         callees={0x00436b90: (0, "thiscall", "probe"), 0x00454c20: (1, "thiscall", "probe")}, eax_mask=0),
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
    0x0060bf20: (0, "thiscall", "probe"),  # CWin32Handle::Close (~CGameThread and its bases run)
    0x00610960: (1, "thiscall", "throw"),  # Win32::ThrowOutOfMemory (CGameThread's constructor runs)
    0x005b6160: (0, "thiscall", "probe"),  # DirectX::CGameThread::OnStart
    0x0060e9d0: (1, "thiscall", "probe"),  # Win32::CThread::SetPriority
    0x0060f480: (3, "thiscall", "probe"),  # Win32::CMessagedThread::PostThreadMessage
}

SPECS += [
    Spec("CNetThreadBase_Construct", 0x0046a000, "thiscall", [], callees=NTB_CALLEES,
         new_fails=0.3, new_fails_size=(0x14, 0x18)),
    Spec("CNetThreadBase_Destroy", 0x0046a050, "fastcall", [one_of(WORLD_BASE + 4), anything], callees=NTB_CALLEES, eax_mask=0,
         presets=no_thread_parts),
    Spec("CNetThreadBase_ScalarDeletingDestructor", 0x0046a020, "fastcall",
         [one_of(WORLD_BASE + 4), anything, string_bool], callees=NTB_CALLEES,
         presets=no_thread_parts),
    Spec("CNetThreadBase_SetConnections", 0x0046a070, "thiscall", [anything, anything, anything, anything],
         eax_mask=0),  # void: EAX is a leftover argument (the caller ignores it)
    Spec("CNetThreadBase_OnStart", 0x0046a090, "thiscall", [], callees=NTB_CALLEES,
         globals=lambda rng, pool, args: [(0x007e9168, WORLD_BASE + SCRATCH, 4)]),
]


# -- wip/lobby-r14: Lobby::CWinsockLoader (lobby_winsock.cpp). The loader's
# two flags (0x7e8c28 tried, 0x7e8c29 failed) mostly clear; LoadLibraryA and
# GetProcAddress are API probes (each fails now and then). The wrappers'
# entry point (g_winsockEntryPoints[k], 0x7e8c2c + 4k) is null or the
# address WINSOCK_ENTRY, a stdcall callee probe with the entry point's
# argument count (an otherwise unused S3.EXE address: the first static
# initializer entry).
def winsock_loader_flags(rng, pool, args):
    return [(0x007e8c28, rng.choice([0, 0, 0, 0, 1, 0x80]), 1), (0x007e8c29, rng.choice([0, 0, 0, 0, 1, 0x80]), 1)]


WINSOCK_ENTRY = 0x00401000


def winsock_entry(index):
    return lambda rng, pool, args: [(0x007e8c2c + 4 * index, rng.choice([0, WINSOCK_ENTRY, WINSOCK_ENTRY]), 4)]


# (name, address, entry index, convention, wrapper argument count, entry point argument count)
WINSOCK_WRAPPERS = (
    ("socket", 0x005ec7b0, 0, "fastcall", 3, 3),
    ("bind", 0x005ec7d0, 1, "fastcall", 3, 3),
    ("getsockname", 0x005ec7f0, 2, "fastcall", 3, 3),
    ("htonl", 0x005ec810, 3, "fastcall", 1, 1),
    ("htons", 0x005ec830, 4, "fastcall", 1, 1),
    ("inet_addr", 0x005ec850, 5, "fastcall", 1, 1),
    ("ntohs", 0x005ec870, 6, "fastcall", 1, 1),
    ("inet_ntoa", 0x005ec890, 7, "stdcall", 1, 1),
    ("WSAGetLastError", 0x005ec8c0, 8, "stdcall", 0, 0),
    ("gethostbyname", 0x005ec8b0, 9, "fastcall", 1, 1),
    ("WSAStartup", 0x005ec8e0, 10, "fastcall", 2, 2),
    ("WSACleanup", 0x005ec900, 11, "stdcall", 0, 0),
    ("closesocket", 0x005ec920, 12, "fastcall", 1, 1),
    ("shutdown", 0x005ec940, 13, "fastcall", 2, 2),
    ("sendto", 0x005ec960, 14, "fastcall", 6, 6),
    ("recvfrom", 0x005ec990, 15, "fastcall", 6, 6),
    ("select", 0x005ec9c0, 16, "fastcall", 5, 5),
)

SPECS += [
    Spec("Lobby_CWinsockLoader_Construct", 0x005ec550, "thiscall", [], globals=winsock_loader_flags, case_scale=4),
]
SPECS += [
    Spec(f"Lobby_Winsock_{_name}", _address, _convention, [anything] * _wrapper_args, globals=winsock_entry(_index),
         callees={WINSOCK_ENTRY: (_api_args, "stdcall", "probe")})
    for _name, _address, _index, _convention, _wrapper_args, _api_args in WINSOCK_WRAPPERS
]


# -- wip/lobby-r14: Lobby::CLMMessageHandler (lobby_message_handler.cpp).
# The handlers (thiscall, two unused arguments) build two strings and end in
# Lobby::ThrowDataError (the original's code against ours, both ending in
# _CxxThrowException, compared). cover_until: the code after the call to
# ThrowDataError (start + 0x1a6) is the frame's never-reached clean-up.
LOBBY_UNHANDLED = (
    ("OnConnectionClosed", 0x005eef60), ("OnMessage04", 0x005ef190), ("OnMessage05", 0x005ef3c0), ("OnMessage06", 0x005ef5f0),
    ("OnMessage07", 0x005ef820), ("OnMessage08", 0x005efa50), ("OnMessage09", 0x005efc80),
    ("OnMessage10", 0x005efeb0), ("OnMessage11", 0x005f00e0), ("OnMessage30", 0x005f0310),
    ("OnMessage34", 0x005f0540), ("OnMessage35", 0x005f0770), ("OnMessage12", 0x005f09a0),
    ("OnMessage37", 0x005f0bd0), ("OnMessage38", 0x005f0e00), ("OnMessage13", 0x005f1030),
    ("OnMessage14", 0x005f1260), ("OnMessage36", 0x005f1490), ("OnMessage15", 0x005f16c0),
    ("OnMessage32", 0x005f18f0), ("OnMessage16", 0x005f1b20), ("OnMessage17", 0x005f1d50),
    ("OnMessage18", 0x005f1f80), ("OnMessage20", 0x005f21b0), ("OnMessage21", 0x005f23e0),
    ("OnMessage22", 0x005f2610), ("OnMessage23", 0x005f2840), ("OnMessage24", 0x005f2a70),
    ("OnMessage25", 0x005f2ca0), ("OnMessage33", 0x005f2ed0), ("OnMessage26", 0x005f3100),
    ("OnMessage27", 0x005f3330), ("OnMessage29", 0x005f3560), ("OnMessage28", 0x005f3790),
    ("OnMessage31", 0x005f39c0),
)

SPECS += [
    Spec(f"Lobby_CLMMessageHandler_{_name}", _address, "thiscall", [anything, anything], cover_until=_address + 0x1a6)
    for _name, _address in LOBBY_UNHANDLED
]


# The dispatcher: the object at world 0 with FAKE_VTABLE (slots 7..40 probed,
# two arguments), the sender at world + 0x100 (GetMemberDword14 runs), the
# message id function 0x6021a0 probed (AL mostly 0..40, sometimes any byte),
# the base dispatcher 0x603c20 probed.
def lobby_message_id(h):
    low = (h >> 8) % 41 if h % 8 else (h >> 8) & 0xFF
    return (h & 0xFFFFFF00) | low


SPECS += [
    Spec("Lobby_CLMMessageHandler_Dispatch", 0x005eec50, "thiscall", [one_of(WORLD_BASE + 0x100), anything],
         presets=lambda rng, pool, args: [(0, FAKE_VTABLE, 4)], virtuals={4 * _slot: 2 for _slot in range(7, 41)},
         callees={0x006021a0: (0, "thiscall", lobby_message_id), 0x00603c20: (2, "thiscall", "probe")}),
]


# -- wip/lobby-r14: the CLM* request constructors (lobby_messages.cpp). The
# object at world 0; the string arguments are the three strings at
# STRING_OTHER + 0 / 0x10 / 0x20 (member_strings: buffers or none); the
# protocol appenders 0x6027f0 / 0x6038e0 / 0x602830 run as S3.EXE code;
# operator new fails now and then (ThrowOutOfMemory ends the run).
LOBBY_STRING_ARGS = member_strings((), (0x0, 0x10, 0x20))
LOBBY_TEXT_A = one_of(STRING_OTHER_PTR)
LOBBY_TEXT_B = one_of(STRING_OTHER_PTR + 0x10)
LOBBY_TEXT_C = one_of(STRING_OTHER_PTR + 0x20)

SPECS += [
    Spec("Lobby_CLMLogon_Construct", 0x005e1d50, "thiscall", [LOBBY_TEXT_A, LOBBY_TEXT_B, anything, LOBBY_TEXT_C],
         presets=LOBBY_STRING_ARGS, new_fails=0.1),
    Spec("Lobby_CLMResult_Construct", 0x005e1dd0, "thiscall", [anything, anything], new_fails=0.1),
    Spec("Lobby_CLMLogout_Construct", 0x005e22d0, "thiscall", [], new_fails=0.1),
    Spec("Lobby_CLMChatMessage2_Construct", 0x005e2ad0, "thiscall", [anything, anything, LOBBY_TEXT_A, anything],
         presets=LOBBY_STRING_ARGS, new_fails=0.1),
    Spec("Lobby_CLMChatCommand_Construct", 0x005e2c80, "thiscall", [anything, LOBBY_TEXT_A, anything],
         presets=LOBBY_STRING_ARGS, new_fails=0.1),
    Spec("Lobby_CLMRemoveGroupFromGroup_Construct", 0x005e4900, "thiscall", [anything, anything], new_fails=0.1),
    Spec("Lobby_CLMRemovePlayerFromGroup_Construct", 0x005e7af0, "thiscall", [anything, anything], new_fails=0.1),
    Spec("Lobby_CLMCheckFileVersion_Construct", 0x005e8380, "thiscall", [anything, anything, anything],
         new_fails=0.1),
    Spec("Lobby_CLMGetTextMessage_Construct", 0x005ea2c0, "thiscall", [anything], new_fails=0.1),
    Spec("Lobby_CLMGetImageList_Construct", 0x005ebf50, "thiscall", [anything], new_fails=0.1),
]


# -- wip/lobby-r14: CSocketAddress, the group records and the message-field
# helpers (lobby_socket_address.cpp). The WinSock loader's "tried" flag set
# (it returns at once) and htonl/htons (entries 3 and 4) the stdcall probe
# WINSOCK_ENTRY, or htons null now and then (WSAEFAULT). The other object
# (copies) at STRING_OTHER with its host name at +0x14 (member_strings), or
# the object itself (the inlined copy's self-assignment path). Callees of
# other groups and not yet reimplemented ones are probed: Resolve 0x5ed710,
# 0x5ed220, the protocol readers 0x602e20 / 0x602850 and appenders 0x6027f0 /
# 0x6038e0; a stack address among their arguments is recorded as ("stack",
# the dword there) (the readers' cursors, the status record).
LOBBY_STACK = (0x00200000, 0x00300000)  # emu.STACK_BASE, + STACK_SIZE


def lobby_stack_record(machine, ecx, args):
    return tuple(("stack", int.from_bytes(machine.guest_read(a, 4), "little"))
                 if LOBBY_STACK[0] <= a < LOBBY_STACK[1] else a for a in args)


LOBBY_FIELD_CALLEES = {
    0x005ed710: (0, "thiscall", "probe"),                            # CSocketAddress: resolve
    0x005ed220: (1, "thiscall", "probe"),                            # CSocketAddress 0x5ed220
    0x00602e20: (1, "thiscall", "probe", None, lobby_stack_record),  # ReadDword(cursor*)
    0x00602850: (3, "thiscall", "probe", None, lobby_stack_record),  # ReadField(p, n, cursor*)
    0x006027f0: (2, "thiscall", "probe", None, lobby_stack_record),  # AppendField(p, n)
    0x006038e0: (1, "thiscall", "probe"),                            # AppendDword(value)
    WINSOCK_ENTRY: (1, "stdcall", "probe"),                          # htonl / htons
}


def lobby_address_globals(rng, pool, args):
    return [(0x007e8c28, rng.choice([1, 0x80]), 1), (0x007e8c2c + 4 * 3, WINSOCK_ENTRY, 4),
            (0x007e8c2c + 4 * 4, rng.choice([WINSOCK_ENTRY, WINSOCK_ENTRY, 0]), 4)]


def lobby_address_copy_globals(rng, pool, args):
    return lobby_address_globals(rng, pool, args) + null_string_count(rng, pool, args)


# CImageDescription ==: the other's two dwords equal to the object's or not.
def image_pair(rng, pool, args):
    a, b = rng.getrandbits(32), rng.getrandbits(32)
    return [(0, a, 4), (4, b, 4), (0x40, a if rng.random() < 0.6 else rng.getrandbits(32), 4),
            (0x44, b if rng.random() < 0.6 else rng.getrandbits(32), 4)]


SPECS += [
    Spec("Lobby_CSocketAddress_Construct", 0x005ec9f0, "thiscall", [anything, anything],
         globals=lobby_address_globals, callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_CSocketAddress_ConstructFromSockAddr", 0x005ecd00, "thiscall", [one_of(WORLD_BASE + 0x100)],
         globals=lobby_address_globals, callees=LOBBY_FIELD_CALLEES),
    # Dead: 0x5ecdab caps a length above 0xFFFFFFFF; 0x5ecdbc, 0x5ecdd7 and
    # 0x5ecdff are the _Xran, erase-memmove and _Eos of the inlined
    # self-assignment, whose length the constructor has just set to 0 (as
    # in Win32_CException_Construct).
    Spec("Lobby_CSocketAddress_Copy", 0x005ecd50, "thiscall", [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)],
         presets=member_strings((), (0x14,)), globals=lobby_address_copy_globals, callees=LOBBY_FIELD_CALLEES,
         exempt_blocks=(0x005ecdab, 0x005ecdbc, 0x005ecdd7, 0x005ecdff)),
    Spec("Lobby_CSocketAddress_SetPortNumber", 0x005ecec0, "thiscall", [anything], globals=lobby_address_globals,
         callees=LOBBY_FIELD_CALLEES, eax_mask=0),
    Spec("Lobby_CSocketAddress_GetSockAddr", 0x005ed200, "thiscall", [], callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_CSocketAddress_IsEqual", 0x005ed210, "thiscall", [anything], callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_CGroupInfo_Construct", 0x005e2d20, "thiscall", [], globals=lobby_address_globals,
         callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_CGroupEntry_Construct", 0x005e3aa0, "thiscall", [], globals=lobby_address_globals,
         callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_CGroupEntry_Copy", 0x005e3af0, "thiscall", [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)],
         presets=member_strings((), (0x14,)), globals=lobby_address_copy_globals, callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_ReadMessageDword", 0x005e9b60, "thiscall", [], callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_ReadMessageDword4", 0x005eb160, "thiscall", [], callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_ReadMessageDword8", 0x005eb180, "thiscall", [], callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_ReadMessageDword12", 0x005eb1a0, "thiscall", [], callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_AppendSizedBlock", 0x005e3c90, "thiscall", [one_of(WORLD_BASE + 0x100), anything],
         callees=LOBBY_FIELD_CALLEES, eax_mask=0),
    Spec("Lobby_ReadGamePlayerStatus", 0x005ebf10, "thiscall", [one_of(WORLD_BASE + 0x100)],
         callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_CImageDescription_Equal", 0x005ebfd0, "thiscall", [one_of(WORLD_BASE + 0x40, WORLD_BASE)],
         presets=image_pair),
]


# CGamePlayerStatus == / <: the other record (world + 0x40) partly equal to
# the object's six dwords.
def status_pair(rng, pool, args):
    values = [rng.choice([rng.getrandbits(32), rng.randrange(-3, 3) & 0xFFFFFFFF]) for _ in range(6)]
    out = [(4 * k, v, 4) for k, v in enumerate(values)]
    equal_all = rng.random() < 0.3
    for k, v in enumerate(values):
        same = equal_all or rng.random() < 0.5
        out.append((0x40 + 4 * k, v if same else rng.choice([rng.getrandbits(32), (v + 1) & 0xFFFFFFFF]), 4))
    return out


SPECS += [
    Spec("Lobby_CGamePlayerStatus_Equal", 0x005ec200, "thiscall", [one_of(WORLD_BASE + 0x40)], presets=status_pair),
    Spec("Lobby_CGamePlayerStatus_Less", 0x005ec250, "thiscall", [one_of(WORLD_BASE + 0x40)], presets=status_pair),
]

SPECS += [
    Spec("Lobby_CSocketAddress_CopySockAddr", 0x005ed1d0, "thiscall", [one_of(WORLD_BASE + 0x100)],
         callees=LOBBY_FIELD_CALLEES),
]



# -- wip/protocol-r14: the lobby protocol messages (protocol_messages.cpp).
# A message (CLMGeneric, or the CMemoryBlock part of a CLMMessageBlock) at
# world 0 with its bytes in scratch slot 1, another one at scratch slot 0
# (BLOCK_OTHER) with its bytes in slot 2: used sizes around the header's 4
# bytes, a header with a message id and a size word near the used size, a
# few zero bytes in the payload (texts for ReadString). The block's resend
# fields at +0x14..+0x20 (resends around 0..4). Out pointers in slot 3
# (BLOCK_SOURCE, also the received bytes of ConstructFromData), a read
# offset in slot 4, a std::string in slot 5 with its text in slot 6, a
# result string in slot 7. The checks that fail run ThrowDataError
# (Formatted) as code up to the compared _CxxThrowException.
PROTOCOL_OFFSET = SCRATCH + 4 * SCRATCH_SLOT_BYTES
PROTOCOL_STRING = SCRATCH + 5 * SCRATCH_SLOT_BYTES
PROTOCOL_STRING_TEXT = SCRATCH + 6 * SCRATCH_SLOT_BYTES
PROTOCOL_RESULT = SCRATCH + 7 * SCRATCH_SLOT_BYTES


def protocol_message_fields(rng, at: int, data: int):
    used = rng.choice([0, 1, 3, 4, 4, 5, 8, 8, 12, 16, rng.randrange(0x40)])
    has_data = used != 0 or rng.random() < 0.5
    reserved = rng.choice([used, (used + 15) & ~15, rng.randrange(0x50)])
    fields = [(at + 4, WORLD_BASE + data if has_data else 0, 4), (at + 8, reserved, 4),
              (at + 0xc, used if has_data else 0, 4)]
    if has_data:
        size = rng.choice([used, used, 8, 4, 3, 0, rng.randrange(0x50)])
        fields += [(data, rng.choice([0, 1, 2, 2, 3, 254, 255, rng.randrange(256)]), 1),
                   (data + 1, rng.choice([0, rng.randrange(256)]), 1), (data + 2, size, 2)]
        for _ in range(rng.randrange(4)):
            fields.append((data + 4 + rng.randrange(max(1, used)), 0, 1))
    return fields


def memory_block_world(rng, pool, args):
    """A CMemoryBlock at world offset 0 (CheckedAt)."""
    return protocol_message_fields(rng, 0, BLOCK_DATA)


def protocol_world(rng, pool, args):
    # The messages' CMemoryBlock lies at +4 (after the vtable).
    fields = protocol_message_fields(rng, 4, BLOCK_DATA)
    fields += protocol_message_fields(rng, BLOCK_OTHER + 4, BLOCK_OTHER_DATA)
    fields += [(0x14, rng.getrandbits(32), 4), (0x18, rng.getrandbits(32), 4), (0x1c, rng.getrandbits(32), 4),
               (0x20, rng.choice([0, 1, 2, 3, 4, 4, rng.randrange(-1, 7) & 0xFFFFFFFF]), 4),
               (PROTOCOL_OFFSET, rng.choice([0, 0, 1, 4, rng.randrange(0x40), rng.getrandbits(32)]), 4)]
    # The received bytes of ConstructFromData: their header's size word.
    fields += [(BLOCK_SOURCE + 2, rng.choice([0, 4, 8, rng.randrange(0x40), rng.getrandbits(16)]), 2)]
    # A std::string (WriteString): no buffer, or a text of some length.
    length = rng.choice([0, 1, 5, rng.randrange(0x30)])
    has_text = rng.random() < 0.8
    fields += [(PROTOCOL_STRING + 4, WORLD_BASE + PROTOCOL_STRING_TEXT if has_text else 0, 4),
               (PROTOCOL_STRING + 8, length if has_text else 0, 4), (PROTOCOL_STRING + 0xc, length | 31, 4)]
    fields += [(PROTOCOL_STRING_TEXT + i, rng.randint(1, 255), 1) for i in range(length)]
    fields.append((PROTOCOL_STRING_TEXT + length, 0, 1))
    return fields


PROTOCOL_OUT = one_of(WORLD_BASE + BLOCK_SOURCE)
PROTOCOL_READ_OFFSET = one_of(0, WORLD_BASE + PROTOCOL_OFFSET, WORLD_BASE + PROTOCOL_OFFSET)
PROTOCOL_OTHER = one_of(WORLD_BASE + BLOCK_OTHER)


def protocol_value(rng, pool) -> int:
    return rng.choice([0, 1, rng.getrandbits(32)])


def protocol_count(rng, pool) -> int:
    return rng.choice([0, 1, 4, rng.randrange(0x20), rng.randrange(0x60)])


def protocol_index(rng, pool) -> int:
    return rng.choice([0, 1, 3, 4, rng.randrange(0x44), rng.getrandbits(32)])


def protocol_max_size(rng, pool) -> int:
    return rng.choice([0, 4, 8, rng.randrange(0x40), rng.getrandbits(32)])


SPECS += [
    Spec("Lobby_MemoryBlock_CheckedAt", 0x00600f10, "thiscall", [protocol_index], presets=memory_block_world,
         exempt_blocks=(0x6010f8, 0x601100, 0x601104, 0x60110a, 0x601113)),  # dead: the string cleanup after the noreturn ThrowDataError(Formatted)
    Spec("Lobby_CLMGeneric_GetHeader", 0x00602ff0, "thiscall", [PROTOCOL_OUT], presets=protocol_world,
         exempt_blocks=(0x6031dc, 0x6031e6, 0x6031ea, 0x6031f0, 0x6031f9)),  # dead: the string cleanup after the noreturn ThrowDataError(Formatted)
    Spec("Lobby_CLMGeneric_GetSize", 0x006021b0, "thiscall", [], presets=protocol_world),
    # AL: the upper bytes of EAX are those of the original's stack temporary.
    Spec("Lobby_CLMGeneric_GetId", 0x006021a0, "thiscall", [], presets=protocol_world, eax_mask=0xFF),
    Spec("Lobby_CLMGeneric_GetData", 0x00602580, "thiscall", [], presets=protocol_world,
         exempt_blocks=(0x602758, 0x602760, 0x602764, 0x60276a, 0x602773)),  # dead: the string cleanup after the noreturn ThrowDataError(Formatted)
    Spec("Lobby_CLMGeneric_Write", 0x006027f0, "thiscall", [PROTOCOL_OUT, protocol_count], presets=protocol_world,
         new_fails=0.05),
    Spec("Lobby_CLMGeneric_WriteString", 0x00602830, "thiscall", [one_of(WORLD_BASE + PROTOCOL_STRING)],
         presets=protocol_world, new_fails=0.05),
    Spec("Lobby_CLMGeneric_Read", 0x00602850, "thiscall", [PROTOCOL_OUT, below(12), PROTOCOL_READ_OFFSET],
         presets=protocol_world,
         exempt_blocks=(0x602a54, 0x602a5e, 0x602a62, 0x602a68, 0x602a71)),  # dead: the string cleanup after the noreturn ThrowDataError(Formatted)
    Spec("Lobby_CLMGeneric_ReadDword", 0x00602e20, "thiscall", [PROTOCOL_READ_OFFSET], presets=protocol_world),
    Spec("Lobby_CLMGeneric_ReadString", 0x00602af0, "thiscall",
         [one_of(WORLD_BASE + PROTOCOL_RESULT), PROTOCOL_READ_OFFSET], presets=protocol_world, new_fails=0.05,
         exempt_blocks=(0x602bbc,)),  # dead: CheckedAt returned null (data at address 0; the header read before faults)
    Spec("Lobby_CLMGeneric_ConstructFromData", 0x00601ef0, "thiscall",
         [one_of(0, WORLD_BASE + BLOCK_SOURCE, WORLD_BASE + BLOCK_SOURCE), protocol_count, protocol_max_size],
         presets=protocol_world, new_fails=0.05,
         exempt_blocks=(0x60210e, 0x602118, 0x60211c, 0x602122, 0x60212b)),  # dead: the string cleanup after the noreturn ThrowDataError(Formatted)
    Spec("Lobby_CLMGeneric_ConstructEmpty", 0x00601e40, "thiscall", [], presets=protocol_world),
    Spec("Lobby_CLMGeneric_ScalarDeletingDestructor", 0x00601e60, "thiscall", [string_bool], presets=protocol_world),
    Spec("Lobby_CLMMessageId_Construct", 0x006032b0, "thiscall", [anything], new_fails=0.05),
    Spec("Lobby_CLMMessageId_GetMessageId", 0x00603310, "thiscall", [], presets=protocol_world,
         exempt_blocks=(0x6034e8, 0x6034f0, 0x6034f4, 0x6034fa, 0x603503)),  # dead: the string cleanup after the noreturn ThrowDataError(Formatted)
    Spec("Lobby_CLMAcknowledgeMessages_Construct", 0x00603560, "thiscall", [], new_fails=0.05),
    Spec("Lobby_CLMMinMissingAcknowledge_Construct", 0x00603880, "thiscall", [protocol_value], new_fails=0.05),
    Spec("Lobby_CLMGeneric_WriteDword", 0x006038e0, "thiscall", [anything], presets=protocol_world, new_fails=0.05),
    Spec("Lobby_CLMGeneric_GetDwordPayload", 0x006038f0, "thiscall", [], presets=protocol_world,
         exempt_blocks=(0x603ac5, 0x603acf, 0x603ad3, 0x603ad9, 0x603ae2)),  # dead: the string cleanup after the noreturn ThrowDataError(Formatted)
    Spec("Lobby_CLMCloseConnection_Construct", 0x00603b40, "thiscall", [], new_fails=0.05),
    Spec("Lobby_CLMOpenConnection_Construct", 0x00603b60, "thiscall", [anything], new_fails=0.05),
    Spec("Lobby_CLMAdjustConnectionTimeout_Construct", 0x00603bc0, "thiscall", [anything], new_fails=0.05),
    Spec("Lobby_CLMMessageBlock_Construct", 0x00601370, "thiscall", [anything, protocol_value], new_fails=0.05),
    Spec("Lobby_CLMMessageBlock_ConstructFromBytes", 0x00601400, "thiscall",
         [anything, one_of(WORLD_BASE + BLOCK_SOURCE), protocol_count], new_fails=0.05),
    Spec("Lobby_CLMMessageBlock_Destroy", 0x006014b0, "thiscall", [], presets=protocol_world, eax_mask=0),
    Spec("Lobby_CLMMessageBlock_ScalarDeletingDestructor", 0x006013e0, "thiscall", [string_bool],
         presets=protocol_world),
    Spec("Lobby_CLMMessageBlock_Assign", 0x00601510, "thiscall", [one_of(WORLD_BASE, WORLD_BASE + BLOCK_OTHER)],
         presets=protocol_world, new_fails=0.05),
    Spec("Lobby_CLMMessageBlock_GetResendAt", 0x006017a0, "thiscall", [PROTOCOL_OUT], presets=protocol_world),
    Spec("Lobby_CLMMessageBlock_SetSent", 0x006017b0, "thiscall", [anything], eax_mask=0),
    Spec("Lobby_CLMMessageBlock_ScheduleResend", 0x006017c0, "thiscall", [anything], presets=protocol_world, eax_mask=0),
    Spec("Lobby_CLMMessageBlock_AppendMessage", 0x006017f0, "thiscall", [PROTOCOL_OTHER], presets=protocol_world,
         new_fails=0.05, eax_mask=0),
    Spec("Lobby_CLMMessageBlock_AppendMessageId", 0x00601d10, "thiscall", [anything], presets=protocol_world,
         new_fails=0.05, eax_mask=0),
    Spec("Lobby_CLMMessageBlock_FirstMessageId", 0x00601d70, "thiscall", [], presets=protocol_world, new_fails=0.05),
    Spec("Lobby_CLMMessageBlock_Clear", 0x00601e20, "thiscall", [], presets=protocol_world),
    Spec("Lobby_ResetRecord_603ef0", 0x00603ef0, "thiscall", []),
]


# -- wip/protocol-r14: CPlayerProtocol / CLobbyProtocol members and container
# wrappers (protocol_players.cpp). The object at world 0 (a CPlayerProtocol:
# state +0x278 small, +0x170 / +0x244 sometimes 0; or a CPlayerIndex whose
# owned object at world 0x100 has FAKE_VTABLE), a real CLMGeneric at
# BLOCK_OTHER (protocol_world) for the copy constructor and the received
# message; the callees that are not ours are probed.
def player_protocol_world(rng, pool, args):
    fields = protocol_world(rng, pool, args)
    fields += [(0x278, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, rng.getrandbits(32)]), 4),
               (0x170, rng.choice([0, rng.getrandbits(32)]), 4), (0x244, rng.choice([0, rng.getrandbits(32)]), 4),
               (0x100, FAKE_VTABLE, 4)]
    return fields


def player_index_world(rng, pool, args):
    return [(8, rng.choice([0, WORLD_BASE + 0x100]), 4), (0x100, FAKE_VTABLE, 4)]


PLAYER_CALLEES = {
    0x0060a420: (2, "thiscall", "probe"),   # the send queue's Send
    0x00609010: (1, "thiscall", "probe"),   # CLobbyProtocol::GetPlayer
    0x00604790: (0, "thiscall", "probe"),
    0x00606310: (0, "thiscall", "probe"),
    0x00606050: (0, "thiscall", "probe"),
    0x00605d90: (1, "thiscall", "probe"),
    0x00608ee0: (1, "thiscall", "probe"),   # CLobbyProtocol::HasPlayer (AL)
    0x0060be20: (1, "thiscall", "probe"),   # WCSkipNonTempBase::base_remove
    0x0060a1d0: (1, "thiscall", "probe"),
    0x0060a820: (1, "thiscall", "probe"),
    # WCIsvSListBase::base_bfind: null or a node in the world.
    0x0060b4b0: (1, "thiscall", lambda h: 0 if h % 3 == 0 else WORLD_BASE + 0x200 + (h % 16) * 4),
}

# AdjustConnectionTimeout sends a message on its stack: its address differs
# between the two frames, so the call records the message's bytes instead.
ADJUST_TIMEOUT_CALLEES = dict(PLAYER_CALLEES)
ADJUST_TIMEOUT_CALLEES[0x0060a420] = (2, "thiscall", "probe", None,
                                      lambda m, ecx, args: (args[0], ("message", m.guest_read(args[1], 20))))

SPECS += [
    Spec("Lobby_CTimeStamp_Now", 0x00604410, "thiscall", []),
    Spec("Lobby_CTimeStamp_Since", 0x00609910, "thiscall", [anything]),
    Spec("Lobby_CTimeStamp_Set", 0x00609c30, "thiscall", [anything]),
    Spec("Lobby_CLMGeneric_CopyConstruct", 0x006045a0, "thiscall", [PROTOCOL_OTHER], presets=protocol_world,
         new_fails=0.05),
    # EAX: not set by the original (no caller reads it).
    Spec("Lobby_CPlayerProtocol_SetClosed", 0x00604780, "thiscall", [], eax_mask=0),
    Spec("Lobby_CPlayerProtocol_IsClosedOrIdle", 0x00604980, "thiscall", [], presets=player_protocol_world),
    Spec("Lobby_CPlayerProtocol_CloseKind", 0x006049a0, "thiscall", [], presets=player_protocol_world),
    Spec("Lobby_CPlayerProtocol_Send", 0x006051a0, "thiscall", [PROTOCOL_OTHER], presets=player_protocol_world,
         callees=PLAYER_CALLEES),
    Spec("Lobby_CPlayerProtocol_SetTimer_6062f0", 0x006062f0, "thiscall", [anything], eax_mask=0),
    Spec("Lobby_CPlayerProtocol_IsIdle_606550", 0x00606550, "thiscall", [], presets=player_protocol_world),
    Spec("Lobby_CPlayerProtocol_GetState", 0x00606570, "thiscall", [], presets=player_protocol_world),
    Spec("Lobby_CPlayerProtocol_AdjustConnectionTimeout", 0x00606580, "thiscall", [anything],
         presets=player_protocol_world, callees=ADJUST_TIMEOUT_CALLEES, new_fails=0.05, eax_mask=0),
    # EAX of the destructor: the virtual's, or the caller's leftover (no
    # caller reads it).
    Spec("Lobby_CPlayerIndex_Destroy", 0x00606950, "thiscall", [], presets=player_index_world, virtuals={0x00: 1},
         eax_mask=0),
    Spec("Lobby_CPlayerIndex_ScalarDeletingDestructor", 0x00606610, "thiscall", [string_bool],
         presets=player_index_world, virtuals={0x00: 1}),
    Spec("Lobby_CLobbyProtocol_Update_608ea0", 0x00608ea0, "thiscall", [anything], callees=PLAYER_CALLEES, eax_mask=0),
    Spec("Lobby_CLobbyProtocol_Update_608ec0", 0x00608ec0, "thiscall", [anything], callees=PLAYER_CALLEES, eax_mask=0),
    Spec("Lobby_CLobbyProtocol_OnCloseConnection", 0x006095e0, "thiscall", [anything, anything], callees=PLAYER_CALLEES, eax_mask=0),
    Spec("Lobby_CLobbyProtocol_OnMinMissingAcknowledge", 0x006095b0, "thiscall", [anything, PROTOCOL_OTHER],
         presets=protocol_world, callees=PLAYER_CALLEES, eax_mask=0),
    Spec("Lobby_CLobbyProtocol_GetPlayerCount", 0x00608f70, "thiscall", []),
    Spec("Lobby_RemoveKey_609c10", 0x00609c10, "thiscall", [one_of(WORLD_BASE + BLOCK_SOURCE)],
         callees=PLAYER_CALLEES),
    Spec("Lobby_MessageBlockNode_Construct", 0x00609f00, "thiscall", [], new_fails=0.05),
    Spec("Lobby_MessageVector_Resize_60b1c0", 0x0060b1c0, "thiscall", [protocol_value], callees=PLAYER_CALLEES),
    Spec("Lobby_PlayerIndexVector_Resize_60b280", 0x0060b280, "thiscall", [protocol_value], callees=PLAYER_CALLEES),
    Spec("WCIsvSListBase_Find", 0x0060b4e0, "thiscall", [anything], callees=PLAYER_CALLEES),
]


# -- wip/protocol-r14: protocol dictionaries and vectors (protocol_lists.cpp).
# The object at world 0, the other dictionary at BLOCK_OTHER (scratch slot
# 0); the dictionary members and CPlayerIndex's assignment probed; vector
# data in scratch slot 1 (CPlayerIndex elements with FAKE_VTABLE, their
# destructor slot 0 a recorded virtual).
LIST_CALLEES = {
    0x0060a1d0: (1, "thiscall", "probe"),
    0x0060b0c0: (1, "thiscall", "probe"),
    0x0060bab0: (1, "thiscall", "probe"),   # base_find
    0x0060bbe0: (1, "thiscall", "probe"),   # base_insert
    0x00606ae0: (1, "thiscall", "probe"),   # CPlayerIndex::operator=
}


def protocol_dict_world(rng, pool, args):
    return [(8, rng.choice([0, rng.getrandbits(32)]), 4), (0x14, rng.choice([0, rng.getrandbits(32)]), 4),
            (BLOCK_OTHER + 0x14, rng.getrandbits(32), 4), (BLOCK_OTHER + 0x18, rng.getrandbits(32), 4)]


def removal_vector_world(element_bytes: int, max_count: int):
    def preset(rng, pool, args):
        count = rng.choice([1, 2, 3, rng.randrange(1, max_count)])
        fields = [(8, WORLD_BASE + BLOCK_DATA, 4), (0x14, count, 4), (0x10, rng.getrandbits(32), 4)]
        if element_bytes == 12:
            fields += [(BLOCK_DATA + 12 * i, FAKE_VTABLE, 4) for i in range(count)]
        return fields
    return preset


def removal_index(rng, pool) -> int:
    return rng.choice([0, 1, 2, rng.randrange(40)])


SPECS += [
    Spec("Lobby_MessageVector_Assign_60a2f0", 0x0060a2f0, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER, WORLD_BASE + BLOCK_OTHER,
                                                                     WORLD_BASE)],
         presets=protocol_dict_world, callees=LIST_CALLEES,
         eax_mask=0),  # EAX: +8, or the caller's leftover for the same object (no caller reads it)
    Spec("Lobby_MessageVector_CopyContents_60a350", 0x0060a350, "thiscall", [one_of(WORLD_BASE + BLOCK_OTHER)],
         presets=protocol_dict_world, callees=LIST_CALLEES),
    Spec("Lobby_DictFindOrInsert_60a7a0", 0x0060a7a0, "thiscall", [one_of(WORLD_BASE + BLOCK_SOURCE)],
         callees=LIST_CALLEES),
    Spec("Lobby_DwordVector_RemoveAt_60b1e0", 0x0060b1e0, "thiscall", [removal_index],
         presets=removal_vector_world(4, 40)),
    Spec("Lobby_PlayerIndexVector_RemoveAt_60b220", 0x0060b220, "thiscall", [removal_index],
         presets=removal_vector_world(12, 40), callees=LIST_CALLEES, virtuals={0x00: 1}),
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
         callees={0x0046e290: net_probe()}, eax_mask=0),
    Spec("CNetThread_PassToLogic", 0x0046c8b0, "thiscall", [one_of(WORLD_BASE + 0x2000), anything],
         callees={0x004309c0: net_probe(3)}, eax_mask=0),
    Spec("CNetThread_InitCrcTable", 0x0046dc20, "thiscall", [], eax_mask=0),
    Spec("CNetThread_Crc32", 0x0046dbd0, "thiscall", [one_of(WORLD_BASE + 0x2000), between(-3, 0x80)]),
    Spec("CNetSession_RemotePlayer", 0x00470df0, "thiscall", []),
    # AL: the first path leaves the rest of EAX as the caller's.
    Spec("CNetSession_vf11", 0x00470b10, "thiscall", [anything], eax_mask=0xFF, presets=net_byte_flags(0x100)),
    Spec("CNetSession_RememberRemotePlayer", 0x004714d0, "thiscall", [anything],
         presets=net_zero_sometimes(0xfc, 0.5), callees={0x0061f9f0: net_probe(5, "cdecl")}, eax_mask=0),
    # The message's bytes 3 and 5..7 are uninitialized stack in the original.
    Spec("CNetSession_SendKillPlayer", 0x00471800, "thiscall", [anything, anything, anything],
         presets=lambda rng, pool, args: [(0xf8, WORLD_BASE + 0x200, 4), (0x200, FAKE_VTABLE, 4)],
         virtuals={0x10: (4, {2: ((0, 3), (4, 1))})}),
    Spec("CNetSession_KillPlayer", 0x004717e0, "thiscall", [anything, anything],
         callees={0x00471590: net_probe(1, "stdcall"), 0x00471800: net_probe(3)}, eax_mask=0),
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
         callees={0x00468270: net_probe(1), 0x004682a0: net_probe(1), 0x00471510: net_probe()}, eax_mask=0),
    Spec("Menu_RemoveWaitable", 0x00462ff0, "thiscall", [anything],
         presets=lambda rng, pool, args: [(0, FAKE_VTABLE, 4)], virtuals={0x04: 1},
         callees={0x0060b500: net_probe(1, "thiscall", lambda h: 0 if h % 3 == 0 else WORLD_BASE + 0x300)}),
    Spec("Menu_SameWaitable", 0x004628d0, "stdcall", [one_of(WORLD_BASE + 0x100), one_of(WORLD_BASE + 0x200)]),
    Spec("Menu_FtpPosition", 0x004653a0, "thiscall", []),
    # AL: all four callers test AL.
    Spec("Menu_FtpByte8C", 0x004653c0, "thiscall", [], eax_mask=0xFF),
    Spec("Menu_FtpCloseHandle", 0x004653d0, "thiscall", [], presets=net_zero_sometimes(0x0c),
         callees={0x00618580: net_probe()}, eax_mask=0),
]


# -- wip/netdialogs-r15: the network helper types (net_help_types.cpp). The
# object at world 0: a real CLMGeneric (protocol_world) for CLMPlayerdata;
# the queue keys at world 0 and ND_OTHER (fields often equal), the records
# they point at (CAnnounceType, CAcknowledgeType) at ND_RECORD_A / _B; a
# pending packet's "present" bytes at ND_OTHER. MSVCIRT's fstream calls and
# Win32::CObject are probed.
ND_OTHER = 0x200
ND_RECORD_A = 0x300
ND_RECORD_B = 0x340


def nd_key_world(rng, pool, args):
    out = [(0, WORLD_BASE + ND_RECORD_A, 4), (ND_OTHER, WORLD_BASE + ND_RECORD_B, 4)]
    for off, size in ((4, 1), (5, 1), (6, 4)):
        value = rng.getrandbits(8 * size)
        out += [(ND_RECORD_A + off, value, size),
                (ND_RECORD_B + off, value if rng.random() < 0.6 else rng.getrandbits(8 * size), size)]
    for off in (4, 8, 0xc):
        value = rng.choice([0, 1, 0x80000000, rng.getrandbits(32)])
        out += [(off, value, 4), (ND_OTHER + off, value if rng.random() < 0.6 else rng.getrandbits(32), 4)]
    return out


def nd_pending_world(rng, pool, args):
    out = []
    for i in range(20):
        out.append((4 + i, 1 if rng.random() < 0.85 else rng.randrange(3), 1))
        out.append((ND_OTHER + i, rng.choice([0, 0, 1, rng.randrange(256)]), 1))
    return out


def nd_player_index(rng, pool):
    """A player number where the original indexes with the whole dword."""
    return rng.randrange(20)


ND_OTHER_ARG = one_of(WORLD_BASE + ND_OTHER)

SPECS += [
    Spec("CLMPlayerdata_Construct", 0x0049ca80, "thiscall",
         [anything] * 7 + [one_of(WORLD_BASE + PROTOCOL_STRING)], presets=protocol_world, new_fails=0.05),
    Spec("CLMPlayerdata_ConstructFromData", 0x0049cb70, "thiscall",
         [one_of(0, WORLD_BASE + BLOCK_SOURCE, WORLD_BASE + BLOCK_SOURCE), protocol_count],
         presets=protocol_world, new_fails=0.05),
    Spec("CLMPlayerdata_IsFlagSet", 0x0049cba0, "thiscall", [], presets=protocol_world),
    Spec("CLMPlayerdata_Value4", 0x0049cbc0, "thiscall", [], presets=protocol_world),
    Spec("CLMPlayerdata_Value5", 0x0049cbe0, "thiscall", [], presets=protocol_world),
    Spec("CLMPlayerdata_ClanPack", 0x0049cc00, "thiscall", [], presets=protocol_world),
    # The local string ReadString makes is never shared, so the inlined
    # erase's _Grow(0) never succeeds (0x49cd08) and its release never
    # decrements a count (0x49cd25 frozen / 0x49cd29 shared).
    Spec("CLMPlayerdata_Text", 0x0049cc20, "thiscall", [one_of(WORLD_BASE + PROTOCOL_RESULT)],
         presets=protocol_world, new_fails=0.05, exempt_blocks=(0x49cd08, 0x49cd25, 0x49cd29)),
    Spec("CRequestType_Construct", 0x0049d760, "thiscall", [ND_OTHER_ARG, anything]),
    Spec("CRequestType_ConstructKey", 0x0049d7b0, "thiscall", [anything, anything]),
    Spec("CRequestType_Destroy", 0x0049d7d0, "thiscall", [], eax_mask=0),
    Spec("CRequestType_ScalarDeletingDestructor", 0x0049d790, "thiscall", [string_bool],
         callees={0x0049d7d0: net_probe()}),
    Spec("CRequestType_Equal", 0x0049d7f0, "thiscall", [ND_OTHER_ARG], presets=nd_key_world),
    Spec("CAnnounceType_Less", 0x0049d900, "thiscall", [ND_OTHER_ARG], presets=nd_key_world),
    Spec("CAnnounceType_Equal", 0x0049d940, "thiscall", [ND_OTHER_ARG], presets=nd_key_world),
    Spec("CExecuteType_Equal", 0x0049d990, "thiscall", [ND_OTHER_ARG], presets=nd_key_world),
    Spec("CExecuteType_Less", 0x0049d9c0, "thiscall", [ND_OTHER_ARG], presets=nd_key_world),
    Spec("CAcknowledgeType_Equal", 0x0049d9f0, "thiscall", [ND_OTHER_ARG], presets=nd_key_world),
    Spec("CAnnounceType_Construct", 0x0049d820, "thiscall", [anything, anything, ND_OTHER_ARG],
         presets=nd_pending_world),
    Spec("CAnnounceType_FreeData", 0x0049d870, "thiscall", [], eax_mask=0),
    # ~CExecuteType / ~CAcknowledgeType (folded): the owned block, or null.
    Spec("CExecuteType_Destroy", 0x0049d980, "thiscall", [], eax_mask=0,
         presets=lambda rng, pool, args: [(0, rng.choice([0, WORLD_BASE + SCRATCH]), 4)]),
    # AL: the upper bytes of EAX are the caller's.
    Spec("CAnnounceType_Acknowledge", 0x0049d890, "thiscall", [nd_player_index], eax_mask=0xFF,
         presets=nd_pending_world),
    Spec("CAnnounceType_IsAcknowledged", 0x0049d8c0, "thiscall", [nd_player_index], presets=nd_pending_world),
    Spec("CAnnounceType_CountResend", 0x0049d8d0, "thiscall", [nd_player_index], eax_mask=0),
    Spec("CAnnounceType_Resends", 0x0049d8e0, "thiscall", [nd_player_index]),
    Spec("GetMemberDword2C", 0x0049d8f0, "thiscall", []),
    Spec("CEventFile_Construct", 0x0049da20, "thiscall", [],
         callees={0x0061d1cb: net_probe(1)}),
    Spec("CEventFile_Destroy", 0x0049dab0, "thiscall", [],
         callees={0x0061d28c: net_probe(), 0x0061cb9e: net_probe()}, eax_mask=0),
]


# -- wip/net-r14: CEventFile and DirkPlayer's network members
# (net_player_setup.cpp). The object at world 0. The MSVCIRT stream calls
# and the network / game-settings members (SendSetup 0x49fdf0, the
# predicates' AL random) are probed; timeGetTime is the emulator's probe.
NET_SETUP_CALLEES = {
    0x0049fdf0: net_probe(),                                       # Dirk::CPlayer::SendSetup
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
    Spec("DirkPlayer_NetPlayer", 0x0049fbb0, "thiscall", []),
    # AL: both callers test AL.
    Spec("DirkPlayer_Byte60", 0x0049f4c0, "thiscall", [], eax_mask=0xFF),
    Spec("DirkPlayer_Value58", 0x0049f4e0, "thiscall", []),
    Spec("DirkPlayer_RequestedRace", 0x0049f540, "thiscall", []),
    Spec("DirkPlayer_Flag54", 0x0049f600, "thiscall", [], presets=net_setup_fields),
    Spec("DirkPlayer_SetFlag54", 0x0049f610, "thiscall", [anything], callees=NET_SETUP_CALLEES, eax_mask=0),
    Spec("DirkPlayer_SetValue58", 0x0049f4f0, "thiscall", [net_small_value], presets=net_setup_fields,
         callees=NET_SETUP_CALLEES, eax_mask=0),
    Spec("DirkPlayer_SetRace", 0x0049f520, "thiscall", [net_small_value], presets=net_setup_fields,
         callees=NET_SETUP_CALLEES, eax_mask=0),
    Spec("DirkPlayer_RefreshSlots", 0x0049fea0, "thiscall", [], callees=NET_SETUP_CALLEES, eax_mask=0),
    Spec("DirkPlayer_SetRequestedRace", 0x0049f550, "thiscall", [net_small_value], presets=net_setup_fields,
         callees=NET_SETUP_CALLEES, eax_mask=0),
    # EAX: the caller's when the party is the current one (`this` at the one
    # call 0x48ddd2; compared in-process only for the other path).
    Spec("DirkPlayer_RequestParty", 0x0049f5a0, "thiscall", [net_small_value], eax_mask=0,
         presets=net_setup_fields, callees=NET_SETUP_CALLEES),
    Spec("DirkPlayer_AddPing", 0x0049fae0, "thiscall", [anything], presets=net_pings, eax_mask=0),
    Spec("DirkPlayer_PingBars", 0x0049fb20, "thiscall", [], presets=net_pings),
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


# -- lobbyclient-r14: the lobby client's records (lobby_client_records.cpp).
# The record at the world, the other record / source / result at world
# + 0x400 (lazily random); for the comparisons the other's values copied
# from the record's, sometimes with one bit changed.
LC_OTHER = WORLD_BASE + 0x400


def lc_equal_status(rng, pool, args):
    values = [rng.getrandbits(32) for _ in range(3)]
    other = list(values)
    if rng.random() < 0.5:
        other[rng.randrange(3)] ^= 1 << rng.randrange(32)
    return [(4 * i, v, 4) for i, v in enumerate(values)] + [(0x400 + 4 * i, v, 4) for i, v in enumerate(other)]


def lc_group_count(rng, pool, args):
    return [(0xb0, rng.choice([0, rng.getrandbits(32)]), 4)]


def lc_vbtable(rng, pool, args):
    return [(0, WORLD_BASE + 0x100, 4), (0x104, rng.randrange(2, 0x40) * 4, 4)]


SPECS += [
    Spec("LobbyClient_CPlayer_GetAddress", 0x005da4e0, "thiscall", []),
    Spec("LobbyClient_CPlayer_GetUnk50", 0x005da4f0, "thiscall", []),
    Spec("LobbyClient_CGroup_GetGuid", 0x005db4c0, "thiscall", [one_of(LC_OTHER)]),
    Spec("LobbyClient_CGroup_GetPlayerCount", 0x005db4f0, "thiscall", [], presets=lc_group_count),
    Spec("LobbyClient_CGroup_GetServerNumbers", 0x005db500, "thiscall", [one_of(LC_OTHER)]),
    Spec("LobbyClient_CGroup_GetFlag80", 0x005db520, "thiscall", []),
    Spec("LobbyClient_CGroup_GetPlayers", 0x005db530, "thiscall", []),
    Spec("LobbyClient_CGroup_GetGroups", 0x005db540, "thiscall", []),
    Spec("LobbyClient_CGroup_GetTextIds", 0x005db550, "thiscall", []),
    Spec("LobbyClient_CGroup_GetImages", 0x005db560, "thiscall", []),
    Spec("LobbyClient_CGroup_Less", 0x005db570, "thiscall", [one_of(LC_OTHER)], presets=lc_equal_status),
    Spec("LobbyClient_CGroup_SetPlayerCounts", 0x005dbf60, "thiscall", [anything, anything, anything], eax_mask=0),
    # void: EAX is the caller's.
    Spec("LobbyClient_CGroup_SetBlock84", 0x005dc1c0, "thiscall", [one_of(LC_OTHER)], eax_mask=0),
    Spec("LobbyClient_CChatMessage_Construct", 0x005dc1e0, "thiscall", []),
    Spec("LobbyClient_CChatMessage_GetUnk1c", 0x005dc4d0, "thiscall", []),
    # AL only: the upper bytes are the caller's.
    Spec("LobbyClient_CPrivateChat_IsFlag174", 0x005dc750, "thiscall", [], eax_mask=0xFF),
    Spec("LobbyClient_CPrivateChat_GetPartner", 0x005dc760, "thiscall", []),
    Spec("LobbyClient_CPrivateChat_GetAddress", 0x005dc770, "thiscall", []),
    Spec("LobbyClient_CPrivateChat_SetFlag174", 0x005dc800, "thiscall", [], eax_mask=0),
    # Lobby::EqualField4 0x606ac0 runs (S3.EXE's code).
    Spec("LobbyClient_CPrivateChat_Equal", 0x005dc780, "thiscall", [one_of(LC_OTHER, WORLD_BASE)]),
    Spec("LobbyClient_CStatusMessage_Construct", 0x005dc820, "thiscall", [anything, anything, anything]),
    Spec("LobbyClient_CStatusMessage_Equal", 0x005dc840, "thiscall", [one_of(LC_OTHER)], presets=lc_equal_status),
    Spec("LobbyClient_CLobbySession_GetMember11c", 0x005c6150, "thiscall", []),
    Spec("LobbyClient_CLobbySession_IsConnectionLost", 0x005cb7d0, "thiscall", [], eax_mask=0xFF),
    Spec("Ofstream_Rdbuf", 0x005c9e10, "thiscall", [], presets=lc_vbtable),
]


# -- lobbyclient-r14: CLobbyClient's forwarders (lobby_client.cpp): the
# session pointer (+4) at world + 0x400, the session member probed.
def lc_client(rng, pool, args):
    return [(4, WORLD_BASE + 0x400, 4)]


LC_FORWARDERS = (
    ("LobbyClient_CLobbyClient_GetPatchInfos", 0x005dcc70, 7, 0x005c50a0),
    ("LobbyClient_CLobbyClient_Logout", 0x005dd380, 0, 0x005c5e80),
    ("LobbyClient_CLobbyClient_GetOwnPlayer", 0x005dd3b0, 1, 0x005c6110),
    ("LobbyClient_CLobbyClient_TakeChatMessages", 0x005dd4c0, 1, 0x005c6160),
    ("LobbyClient_CLobbyClient_SendChatMessage", 0x005dd4e0, 2, 0x005c62b0),
    ("LobbyClient_CLobbyClient_JoinGroup", 0x005dd500, 2, 0x005ca430),
    ("LobbyClient_CLobbyClient_LeaveGroup", 0x005dd520, 1, 0x005ca5e0),
    ("LobbyClient_CLobbyClient_CreateGameGroup", 0x005dd570, 14, 0x005ca7d0),
    ("LobbyClient_CLobbyClient_UpdateGroup", 0x005dd5d0, 10, 0x005caa90),
    ("LobbyClient_CLobbyClient_CreateGroup", 0x005dd610, 2, 0x005cab50),
    ("LobbyClient_CLobbyClient_RemoveGroup", 0x005dd630, 2, 0x005caf60),
    ("LobbyClient_CLobbyClient_OpenPrivateChat", 0x005dd650, 3, 0x005cb0b0),
    ("LobbyClient_CLobbyClient_AnswerPrivateChat", 0x005dd670, 2, 0x005ca210),
    ("LobbyClient_CLobbyClient_GetPrivateChats", 0x005dd690, 1, 0x005c9e20),
    ("LobbyClient_CLobbyClient_SendPrivateChatMessage", 0x005dd6b0, 2, 0x005c9f60),
    ("LobbyClient_CLobbyClient_ClosePrivateChat", 0x005dd6d0, 1, 0x005ca100),
    ("LobbyClient_CLobbyClient_GetTextMessage", 0x005dd6e0, 3, 0x005cb4d0),
    ("LobbyClient_CLobbyClient_SendGameStatus", 0x005dd700, 6, 0x005cb000),
    ("LobbyClient_CLobbyClient_Forward_5cba60", 0x005dd730, 1, 0x005cba60),
)

SPECS += [
    Spec(_name, _address, "thiscall", [anything] * _count, presets=lc_client,
         callees={_member: (_count, "thiscall", "probe")})
    for _name, _address, _count, _member in LC_FORWARDERS
]


# TakeStatusMessage: the session's 0x5cbc70 returns AL 0 in about a third
# of the cases; the kind 0x49fbb0 is 6 in half; Folded_GetMember4 (0x618250)
# and Logout (0x5dd380) run (S3.EXE's code), Logout's session member probed.
def lc_status_taken(h):
    return h & 0xFFFFFF00 if h % 3 == 0 else (h | 1) & 0xFFFFFFFF


SPECS += [
    Spec("LobbyClient_CLobbyClient_IsLoggedIn", 0x005dd3a0, "thiscall", [], eax_mask=0xFF),
    # AL compared: the upper bytes are the last call's.
    Spec("LobbyClient_CLobbyClient_TakeStatusMessage", 0x005dd530, "thiscall", [one_of(LC_OTHER)],
         presets=lc_client, eax_mask=0xFF,
         callees={0x005cbc70: (1, "thiscall", lc_status_taken),
                  0x0049fbb0: (0, "thiscall", lambda h: 6 if h % 2 else h % 10),
                  0x005c5e80: (0, "thiscall", "probe")}),
    Spec("Lobby_CallCompare_5ddb60", 0x005ddb60, "stdcall", [anything, anything],
         callees={0x005e1cb0: (1, "thiscall", "probe")}),
]

# -- lobbyclient-r14: CPrivateChat's constructors, destructor, assignment
# (lobby_private_chat.cpp): the members' functions probed; the other chat
# at world + 0x400 or the chat itself.
LC_CHAT_CALLEES = {
    0x005da750: (0, "thiscall", "probe"),  # CGroup::CGroup()
    0x005daa50: (1, "thiscall", "probe"),  # CGroup::CGroup(const CGroup&)
    0x005dac50: (0, "thiscall", "probe"),  # CGroup::~CGroup
    0x005db590: (1, "thiscall", "probe"),  # CGroup::operator=
    0x005d9e20: (0, "thiscall", "probe"),  # CPlayer::CPlayer()
    0x005d9ec0: (1, "thiscall", "probe"),  # CPlayer::CPlayer(id)
    0x005da0a0: (1, "thiscall", "probe"),  # CPlayer::CPlayer(const CPlayer&)
    0x005da200: (0, "thiscall", "probe"),  # CPlayer::~CPlayer
    0x005da500: (1, "thiscall", "probe"),  # CPlayer::operator=
}

SPECS += [
    Spec("LobbyClient_CPrivateChat_Construct", 0x005dc4e0, "thiscall", [], callees=LC_CHAT_CALLEES),
    Spec("LobbyClient_CPrivateChat_ConstructFrom", 0x005dc570, "thiscall",
         [one_of(LC_OTHER), one_of(LC_OTHER + 0x120), anything, anything], callees=LC_CHAT_CALLEES),
    Spec("LobbyClient_CPrivateChat_ConstructWithId", 0x005dc5f0, "thiscall", [anything], callees=LC_CHAT_CALLEES),
    Spec("LobbyClient_CPrivateChat_Copy", 0x005dc660, "thiscall", [one_of(LC_OTHER)], callees=LC_CHAT_CALLEES),
    Spec("LobbyClient_CPrivateChat_Destroy", 0x005dc6f0, "thiscall", [], callees=LC_CHAT_CALLEES, eax_mask=0),
    Spec("LobbyClient_CPrivateChat_Assign", 0x005dc7a0, "thiscall", [one_of(LC_OTHER, WORLD_BASE)],
         callees=LC_CHAT_CALLEES),
]


# -- lobbyclient-r14: CLobbySession's small members (lobby_session.cpp). The
# session at the world, its status list at +0x18c (vtable FAKE_VTABLE, the
# count +0x198 zero or not, no allocator: operator new, which fails now and
# then); WCIsvList::insert and get are probed (the list's links are random).
def lc_session(rng, pool, args):
    return [(0x18c, FAKE_VTABLE, 4), (0x198, rng.choice([0, 1, rng.getrandbits(32)]), 4), (0x19c, 0, 4),
            (0x5c, rng.choice([0, LC_OTHER]), 4)]


SPECS += [
    Spec("LobbyClient_CLobbySession_ReportConnectionError", 0x005c4fe0, "thiscall", [one_of(LC_OTHER)],
         presets=lc_session, new_fails=0.2, callees={0x0060b430: (1, "thiscall", "probe")}, eax_mask=0),
    Spec("LobbyClient_CLobbySession_GetOwnPlayer", 0x005c6110, "thiscall", [one_of(WORLD_BASE + 0x600)],
         presets=lc_session,
         callees={0x005da0a0: (1, "thiscall", "probe"), 0x005d9e20: (0, "thiscall", "probe")}),
    Spec("LobbyClient_CLobbySession_TakeStatusMessage", 0x005cbc70, "thiscall", [one_of(WORLD_BASE + 0x600)],
         presets=lc_session, virtuals={0x04: 1},
         callees={0x0060b500: (1, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x500)}),
]


# -- lobbyclient-r14: the lobby client's objects (lobby_client_objects.cpp).
def lc_insert9c(rng, pool, args):
    return [(0x9c, FAKE_VTABLE, 4), (0xb0, rng.choice([0, 1, rng.getrandbits(32)]), 4)]


def lc_write_index(machine, ecx, args, h):
    machine.guest_write(args[2], (h & 0xFFFFFFFF).to_bytes(4, "little"))


def lc_chat_texts(rng, pool, args):
    # this (world 0) and other (+0x400): +4/+8 equal half the time; texts at
    # +0x600 / +0x680 (other's null now and then), lengths 0..7, the same
    # bytes half the time.
    words = [rng.getrandbits(32), rng.getrandbits(32)]
    other_words = list(words) if rng.random() < 0.5 else [rng.getrandbits(32), rng.getrandbits(32)]
    text = rng.getrandbits(64)
    other_text = text if rng.random() < 0.5 else text ^ (1 << rng.randrange(64))
    length = rng.randrange(8)
    other_length = length if rng.random() < 0.5 else rng.randrange(8)
    other_ptr = 0 if rng.random() < 0.2 else WORLD_BASE + 0x680
    return [(4, words[0], 4), (8, words[1], 4), (0x10, WORLD_BASE + 0x600, 4), (0x14, length, 4),
            (0x404, other_words[0], 4), (0x408, other_words[1], 4), (0x410, other_ptr, 4),
            (0x414, other_length if other_ptr else rng.choice([0, length]), 4),
            (0x600, text, 8), (0x680, other_text, 8)]


def lc_new_session(rng, pool, args):
    return [(4, rng.choice([0, WORLD_BASE + 0x400]), 4), (0x400, FAKE_VTABLE, 4)]


def lc_adjust_timeout(rng, pool, args):
    return [(0x7c, rng.choice([0, 1]), 1)]


SPECS += [
    # CLMGeneric(id) 0x601e80 runs (a real C++ base constructor in ours).
    Spec("Lobby_CLMGetLobbyServerList_Construct", 0x005e16f0, "thiscall", [], new_fails=0.05),
    Spec("LobbyClient_CHelperThread_DeletingDestructor", 0x005e1690, "thiscall", [anything],
         callees={0x005c44a0: (0, "thiscall", "probe"), 0x005befd0: (0, "thiscall", "probe"),
                  0x0060dff0: (0, "thiscall", "probe")}),
    # IsConnectionLost 0x5cb7d0 runs (S3.EXE's code, byte +0x7c).
    Spec("LobbyClient_CLobbySession_AdjustConnectionTimeout", 0x005cba60, "thiscall", [anything], presets=lc_adjust_timeout,
         callees={0x0060da00: (1, "thiscall", "probe"), 0x0060da20: (0, "thiscall", "probe"),
                  0x006091c0: (2, "thiscall", "probe")}, eax_mask=0),
    # ignore_bytes: the two strings' allocator bytes come from an
    # uninitialized local of the original's frame (ours: 0).
    Spec("LobbyClient_CPlayer_Construct", 0x005d9e20, "thiscall", [],
         callees={0x005ec9f0: (2, "thiscall", "probe")}, ignore_bytes=(0x0c, 0x1c)),
    Spec("LobbyClient_CPlayer_ConstructWithId", 0x005d9ec0, "thiscall", [anything],
         callees={0x005ec9f0: (2, "thiscall", "probe")}),
    Spec("LobbyClient_CGroup_InsertVector9c", 0x005db790, "thiscall", [anything], presets=lc_insert9c,
         virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: lc_write_index},
         callees={0x005e04e0: (2, "thiscall", "probe")}),
    Spec("LobbyClient_CChatMessage_Equal", 0x005dc460, "thiscall", [one_of(WORLD_BASE + 0x400)],
         presets=lc_chat_texts),
    Spec("LobbyClient_CLobbyClient_NewSession", 0x005dcbd0, "thiscall", [], presets=lc_new_session,
         virtuals={0x04: 1}, new_fails=0.2,
         callees={0x005c4930: (0, "thiscall", "this"), 0x00610960: (1, "thiscall", "throw"),
                  0x005c5040: (1, "thiscall", "probe")}, eax_mask=0),
]


# -- net-r15: CNetThread's step parts (net/net_thread_step.cpp). The thread
# at the world; the logic -> net queue at world + 0x400 (+0x24 its count),
# the messages it pops in the lazily random world at + 0x3000.
NS_QUEUE = WORLD_BASE + 0x400


def ns_logic_presets(rng, pool, args):
    return [(0x48, NS_QUEUE, 4), (0x424, rng.randrange(12), 4)]


def ns_pop(machine, ecx, args, h):
    """MessageQueue::Pop: one dword of the lazily random world; the count
    stops at 0 (the rest of a message the queue doesn't have)."""
    count = struct.unpack("<I", machine.guest_read(ecx + 0x24, 4))[0]
    if count:
        machine.guest_write(ecx + 0x24, struct.pack("<I", count - 1))
    return WORLD_BASE + 0x3000 + 4 * (h % 64)


def ns_message(machine, ecx, args):
    """A logic message by its defined dwords (it is in a stack buffer)."""
    head = machine.guest_read(args[0], 4)
    dwords = max(1, head[2] >> 2)
    return (bytes(machine.guest_read(args[0], 4 * dwords)),)


def ns_bad_packet_presets(rng, pool, args):
    now = rng.getrandbits(32)
    out = [(0x378, now, 4)]
    for i in range(20):
        delta = 30000 + rng.randint(-3, 3) * rng.choice([1, 1, 1000, 0x40000000])
        out.append((0xe20 + 4 * i, (now - delta) & 0xFFFFFFFF, 4))
    return out


def ns_ping_presets(rng, pool, args):
    return [(0xa4, rng.choice([0, 0, 1, rng.randrange(256)]), 1), (0x88, rng.choice([0, 1]), 1),
            (0x9c, rng.choice([rng.randrange(20), rng.randrange(20), rng.getrandbits(32)]), 4),
            (0xa8, rng.randrange(20), 4)]


NS_MESSAGE_HANDLER = (1, "thiscall", "probe", None, ns_message)

SPECS += [
    # EAX: Step ignores it.
    Spec("CNetThread_ProcessLogicMessages", 0x0046ac80, "thiscall", [], eax_mask=0, presets=ns_logic_presets,
         callees={0x00430980: (0, "thiscall", "probe", ns_pop),
                  0x0046c6c0: NS_MESSAGE_HANDLER, 0x0046c6e0: NS_MESSAGE_HANDLER,
                  0x0046c170: NS_MESSAGE_HANDLER, 0x0046c3d0: NS_MESSAGE_HANDLER,
                  0x006119b0: (1, "thiscall", "throw")}),
    Spec("CNetThread_ReportBadPacket", 0x0046b010, "thiscall", [lambda rng, pool: rng.randrange(20)],
         presets=ns_bad_packet_presets,
         callees={0x004309c0: (3, "thiscall", "probe", None,
                               lambda m, ecx, args: (bytes(m.uc.mem_read(args[0], 8)), args[1], args[2]))}, eax_mask=0),
    # EAX: the callers ignore it.
    Spec("CNetThread_FillPingInfo", 0x0046bfe0, "thiscall", [one_of(WORLD_BASE + 0x2000)], eax_mask=0,
         presets=ns_ping_presets, new_fails=0.2),
]


# -- net-r15: Menus::CNetThread members (net/menu_net_thread.cpp). The thread
# at the world; its CMenuSharedData at world + 0x2000.
MNT_SHARED = WORLD_BASE + 0x2000


def mnt_poll_presets(rng, pool, args):
    state = rng.choice([4, 5, 4, 5, rng.randrange(8)])
    return [(0x44, MNT_SHARED, 4), (0x2008, state, 4),
            (0xf4, rng.choice([-2, -1, 0, 1, 2, rng.getrandbits(32)]) & 0xFFFFFFFF, 4)]


SPECS += [
    # EAX: the caller ignores it.
    Spec("MenuCNetThread_PollSession", 0x004625e0, "thiscall", [], eax_mask=0, presets=mnt_poll_presets,
         callees={0x00467290: (0, "thiscall", "probe"), 0x004672b0: (0, "thiscall", "probe"),
                  0x004715b0: (0, "thiscall", "probe")}),
    Spec("DirectX_CRunningSession_CopyConstruct", 0x0045ffd0, "thiscall", [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)],
         presets=member_strings((0x50,), (0x50,)), globals=null_string_count,
         # a length above 0xFFFFFFFF; the self-assignment's _Xran and erase
         # need a length, but the copy has just emptied that string
         exempt_blocks=(0x0046000c, 0x0046001d, 0x00460038, 0x0046005f)),
]


# -- net-r15: CNetThread / CNetSession small members (net/net_session_small.cpp).
def nss_max_execute_presets(rng, pool, args):
    return [(0x88, rng.choice([0, 1]), 1)]


def nss_player_data_presets(rng, pool, args):
    local_id = rng.getrandbits(32)
    player_id = local_id if rng.random() < 0.25 else rng.getrandbits(32)
    return [(0x100, rng.choice([0, 0, 0, 1, rng.randrange(256)]), 1), (0xf8, WORLD_BASE + 0x2000, 4),
            (0x2008, local_id, 4), (0x2048, player_id, 4)]


SPECS += [
    Spec("CNetThread_OnMaxExecuteTo", 0x0046d7c0, "thiscall",
         [one_of(WORLD_BASE + 0x2000), lambda rng, pool: rng.randrange(20)], presets=nss_max_execute_presets,
         callees={0x0046f250: (0, "thiscall", "probe")}, eax_mask=0),
    # EAX: what the path leaves (CGameLocalPlayer::vf07 replaces AL).
    Spec("CNetSession_SetPlayerData", 0x00470aa0, "thiscall", [one_of(WORLD_BASE + 0x2040)], eax_mask=0,
         presets=nss_player_data_presets,
         callees={0x00431900: (0, "thiscall", "probe"),
                  0x00434ec0: (1, "thiscall", "probe", lambda m, ecx, args, h: 0xFFFFFFFF if h & 1 else h & 0xff),
                  0x00435820: (1, "thiscall", "probe")}),
]
# -- wip/lobby-r15: the lobby messages' field getters (lobby_message_fields.cpp).
# A message at world 0 (its CMemoryBlock at +4, bytes in BLOCK_DATA) with a
# used size around the getters' size checks (8, 12, 16, 0x1c), its header's
# size word mostly the used size, and a payload of non-zero bytes with zero
# bytes at a random density (texts that end inside the message, or not); the
# result (string or CSocketAddress) at PROTOCOL_RESULT. CheckedAt, GetSize,
# ReadString, the CSocketAddress constructor (WinSock loader flag set) and
# the failed checks' ThrowDataError run as S3.EXE code up to the compared
# _CxxThrowException.
def lobby_field_world(rng, pool, args):
    used = rng.choice([4, 8, 12, 13, 16, 17, 0x1c, 0x1d, 0x20, 0x24, rng.randrange(4, 0x60)])
    size = rng.choice([used, used, used, used - 1, used + 1, rng.randrange(4, 0x60)])
    fields = [(8, WORLD_BASE + BLOCK_DATA, 4), (0xc, (used + 15) & ~15, 4), (0x10, used, 4),
              (BLOCK_DATA, rng.randrange(256), 1), (BLOCK_DATA + 1, 0, 1), (BLOCK_DATA + 2, size, 2)]
    zero_odds = rng.choice([3, 5, 8, 16])
    fields += [(BLOCK_DATA + k, 0 if rng.randrange(zero_odds) == 0 else rng.randint(1, 255), 1)
               for k in range(4, used + 8)]
    return fields


LOBBY_FIELD_RESULT = one_of(WORLD_BASE + PROTOCOL_RESULT)

LOBBY_DWORD_FIELDS = (
    ("Lobby_CLMResult_GetDword4", 0x005e1e30), ("Lobby_CLMResult_GetDword8", 0x005e2080),
    ("Lobby_CLMMessage11_GetDword4", 0x005e22f0), ("Lobby_CLMMessage11_GetDword8", 0x005e2540),
    ("Lobby_CLMRemoveGroupFromGroup_GetDword4", 0x005e4970), ("Lobby_CLMRemoveGroupFromGroup_GetDword8", 0x005e4bc0),
    ("Lobby_CLMAddPlayerToGroup_GetDword4", 0x005e4ed0), ("Lobby_CLMAddPlayerToGroup_GetDword8", 0x005e5120),
    ("Lobby_CLMMessage37_GetDword4", 0x005e5940), ("Lobby_CLMMessage37_GetDword8", 0x005e5b90),
    ("Lobby_CLMMessage38_GetDword4", 0x005e6920), ("Lobby_CLMMessage38_GetDword8", 0x005e6b70),
    ("Lobby_CLMRemovePlayerFromGroup_GetDword4", 0x005e7b60),
    ("Lobby_CLMRemovePlayerFromGroup_GetDword8", 0x005e7db0),
    ("Lobby_CLMMessage14_GetDword4", 0x005e8000), ("Lobby_CLMMessage18_GetDword4", 0x005e83f0),
)
LOBBY_TEXT_FIELDS = (
    ("Lobby_CLMMessage11_GetTextC", 0x005e2790), ("Lobby_CLMChatMessage2_GetText", 0x005e2b50),
    ("Lobby_CLMAddGroupToGroup_GetText1", 0x005e2e90), ("Lobby_CLMAddGroupToGroup_GetText2", 0x005e2fc0),
    ("Lobby_CLMAddGroupToGroup_GetText3", 0x005e3160), ("Lobby_CLMAddGroupToGroup2_GetText1", 0x005e3cb0),
    ("Lobby_CLMAddGroupToGroup2_GetText2", 0x005e3de0), ("Lobby_CLMAddGroupToGroup2_GetText3", 0x005e3f80),
    ("Lobby_CLMAddPlayerToGroup_GetText", 0x005e55f0), ("Lobby_CLMMessage37_GetText1", 0x005e6060),
    ("Lobby_CLMMessage37_GetText2", 0x005e63b0), ("Lobby_CLMMessage37_GetText3", 0x005e6740),
    ("Lobby_CLMMessage38_GetText1", 0x005e7040), ("Lobby_CLMMessage38_GetText2", 0x005e7390),
    ("Lobby_CLMMessage38_GetText3", 0x005e7720), ("Lobby_CLMMessage36_GetText", 0x005e8250),
    ("Lobby_CLMMessage21_GetText", 0x005e9fc0), ("Lobby_CLMUpdateGroup_GetText1", 0x005ea450),
    ("Lobby_CLMUpdateGroup_GetText2", 0x005ea580), ("Lobby_CLMUpdateGroup_GetText3", 0x005ea720),
    ("Lobby_CLMMessage33_GetText1", 0x005eb1c0), ("Lobby_CLMMessage33_GetText2", 0x005eb2f0),
    ("Lobby_CLMMessage33_GetText3", 0x005eb490),
)
LOBBY_ADDRESS_FIELDS = (
    ("Lobby_CLMAddPlayerToGroup_GetAddress", 0x005e5370), ("Lobby_CLMMessage37_GetAddress", 0x005e5de0),
    ("Lobby_CLMMessage38_GetAddress", 0x005e6dc0),
)

SPECS += [Spec(_name, _address, "thiscall", [], presets=lobby_field_world) for _name, _address in LOBBY_DWORD_FIELDS]
SPECS += [Spec(_name, _address, "thiscall", [LOBBY_FIELD_RESULT], presets=lobby_field_world, new_fails=0.05)
          for _name, _address in LOBBY_TEXT_FIELDS]
SPECS += [Spec(_name, _address, "thiscall", [LOBBY_FIELD_RESULT], presets=lobby_field_world,
               globals=lobby_address_globals) for _name, _address in LOBBY_ADDRESS_FIELDS]

# The fields behind the texts. Group records: the sockaddr's padding
# (+0xc..+0x13) and +0x38 / +0x3c of the result are the original's stack
# leftovers when the AddGroupToGroup messages' flags say the record holds no
# address (the CGroupInfo constructor leaves them; see
# lobby_message_fields.cpp), so they are not compared for those two.
LOBBY_GROUP_LEFTOVERS = tuple(PROTOCOL_RESULT + _o + _k for _o in (0xc, 0x38) for _k in range(8))
SPECS += [
    Spec("Lobby_CLMAddGroupToGroup_GetGroup", 0x005e3340, "thiscall", [LOBBY_FIELD_RESULT], presets=lobby_field_world,
         globals=lobby_address_globals, new_fails=0.05, ignore_bytes=LOBBY_GROUP_LEFTOVERS),
    Spec("Lobby_CLMAddGroupToGroup2_GetGroup", 0x005e4160, "thiscall", [LOBBY_FIELD_RESULT],
         presets=lobby_field_world, globals=lobby_address_globals, new_fails=0.05, ignore_bytes=LOBBY_GROUP_LEFTOVERS),
    Spec("Lobby_CLMUpdateGroup_GetGroup", 0x005ea900, "thiscall", [LOBBY_FIELD_RESULT], presets=lobby_field_world,
         globals=lobby_address_globals, new_fails=0.05),
    Spec("Lobby_CLMMessage33_GetGroup", 0x005eb670, "thiscall", [LOBBY_FIELD_RESULT], presets=lobby_field_world,
         globals=lobby_address_globals, new_fails=0.05),
]
SPECS += [Spec(_name, _address, "thiscall", [], presets=lobby_field_world, new_fails=0.05) for _name, _address in (
    ("Lobby_CLMAddGroupToGroup_GetValue", 0x005e3660), ("Lobby_CLMAddGroupToGroup2_GetValue", 0x005e44c0),
    ("Lobby_CLMAddGroupToGroup_GetData", 0x005e3880), ("Lobby_CLMAddGroupToGroup2_GetData", 0x005e46e0),
    ("Lobby_CLMMessage37_GetCount", 0x005e6550), ("Lobby_CLMMessage38_GetCount", 0x005e7530),
    ("Lobby_CLMMessage38_GetCount2", 0x005e7900), ("Lobby_CLMUpdateGroup_GetCount", 0x005eac10),
    ("Lobby_CLMMessage33_GetCount", 0x005eb9c0))]

# The group requests (lobby_messages.cpp): texts as for the other
# constructors, the group record (or CSocketAddress) at world + 0x100 with an
# empty host name (CopySockAddr's Resolve 0x5ed710 probed anyway), the data
# block of CLMUpdateGroup at world + 0x200; flags with bit 0x400 or not.
def lobby_group_args(rng, pool, args):
    return LOBBY_STRING_ARGS(rng, pool, args) + [(0x114 + _k, 0, 4) for _k in range(0, 16, 4)]


def lobby_group_flags(rng, pool) -> int:
    return rng.getrandbits(32) ^ rng.choice([0, 0x400])


LOBBY_GROUP = one_of(WORLD_BASE + 0x100)
LOBBY_RESOLVE_PROBE = {0x005ed710: (0, "thiscall", "probe")}
SPECS += [
    Spec("Lobby_CLMAddGroupToGroup_Construct", 0x005e2d60, "thiscall",
         [anything, anything, LOBBY_TEXT_A, LOBBY_TEXT_B, LOBBY_TEXT_C, lobby_group_flags, anything, LOBBY_GROUP],
         presets=lobby_group_args, callees=LOBBY_RESOLVE_PROBE, new_fails=0.1),
    Spec("Lobby_CLMAddGroupToGroup2_Construct", 0x005e3b40, "thiscall",
         [anything, anything, LOBBY_TEXT_A, LOBBY_TEXT_B, LOBBY_TEXT_C, lobby_group_flags, anything, LOBBY_GROUP],
         presets=lobby_group_args, callees=LOBBY_RESOLVE_PROBE, new_fails=0.1),
    Spec("Lobby_CLMAddPlayerToGroup_Construct", 0x005e4e10, "thiscall",
         [anything, anything, LOBBY_TEXT_A, LOBBY_GROUP, LOBBY_TEXT_B],
         presets=lobby_group_args, callees=LOBBY_RESOLVE_PROBE, new_fails=0.1),
    Spec("Lobby_CLMUpdateGroup_Construct", 0x005ea320, "thiscall",
         [anything, anything, LOBBY_TEXT_A, LOBBY_TEXT_B, LOBBY_TEXT_C, anything, anything, LOBBY_GROUP,
          one_of(WORLD_BASE + 0x200), below(0x20)],
         presets=lobby_group_args, callees=LOBBY_RESOLVE_PROBE, new_fails=0.1),
]


# -- wip/lobby-r15: Lobby::CSocketError, CSocketAddress::Resolve
# (lobby_socket_error.cpp). The error object at world 0 (its message at +8
# in a scratch slot, the code at +0x18); messages from string_world's second
# string (message_ptr). Resolve: the address at world 0 with its host name
# at +0x14; gethostbyname (the loader's wrapper 0x5ec8b0) probed, returning
# null or a fake hostent at world 0x200 (h_length at +0xa: 4 or another
# small count, h_addr_list at +0xc -> world 0x210 -> the bytes at world
# 0x220); WSAGetLastError (0x5ec8c0) probed; the empty text 0x7a7868 varied
# (empty_text). The throwers run as code and end in _CxxThrowException.
SOCKET_ERROR_STRINGS = member_strings((0x08,))


def socket_error_world(rng, pool, args):
    code = rng.choice([0, 10060, 11001, rng.getrandbits(32)])
    return SOCKET_ERROR_STRINGS(rng, pool, args) + [(0x18, code, 4)]


SOCKET_HOSTENT = WORLD_BASE + 0x200


def socket_hostent(rng, pool, args):
    fields = [(0x200 + 0xa, rng.choice([4, 4, 0, 1, 7, 12]), 2), (0x200 + 0xc, WORLD_BASE + 0x210, 4),
              (0x210, WORLD_BASE + 0x220, 4)]
    fields += [(0x220 + i, rng.getrandbits(8), 1) for i in range(12)]
    return member_strings((0x14,))(rng, pool, args) + fields


SOCKET_RESOLVE_CALLEES = {
    0x005ec8b0: (0, "thiscall", lambda h: 0 if h % 4 == 0 else SOCKET_HOSTENT),  # gethostbyname(ECX = name)
    0x005ec8c0: (0, "stdcall", "probe"),                                        # WSAGetLastError
}

SPECS += [
    Spec("Lobby_CSocketError_Construct", 0x005ed800, "thiscall", [message_ptr, anything, mostly_derived],
         presets=string_world),
    Spec("Lobby_CSocketError_Describe", 0x005eda90, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=socket_error_world, ignore_bytes=(STRING_RESULT,)),
    Spec("Lobby_CSocketError_Destroy", 0x005ed990, "thiscall", [], presets=SOCKET_ERROR_STRINGS, eax_mask=0),
    Spec("Lobby_ThrowSocketError", 0x005edd80, "fastcall",
         [text_or_null, one_of(0x007a2358, STRING_TEXT_PTR), anything, anything], presets=string_world,
         new_fails=0.2, new_fails_size=0x1c),
    Spec("Lobby_CSocketAddress_Resolve", 0x005ed710, "thiscall", [], presets=socket_hostent, globals=empty_text,
         callees=SOCKET_RESOLVE_CALLEES, new_fails=0.1, new_fails_size=0x1c),
]


# -- wip/lobby-r15: the comparisons (lobby_address_compare.cpp). The object
# at world 0, the other at STRING_OTHER (or the object itself); their
# strings (CServerData: +0 and +0x10; CSocketAddress: the host name at
# +0x14) from member_strings, sometimes sharing buffers (equal); the
# address fields from a few values; the empty text 0x7a7868 varied.
def socket_address_pair(rng, pool, args):
    fields = member_strings((0x14,), (0x14,))(rng, pool, args)
    for base in (0, STRING_OTHER):
        fields += [(base + 4, rng.choice([2, 2, 0, rng.getrandbits(16)]), 2),
                   (base + 6, rng.choice([0x1234, 0x3412, 0, rng.getrandbits(16)]), 2),
                   (base + 8, rng.choice([0x0100007f, 0x0200007f, 0x7f000001, rng.getrandbits(32)]), 4)]
    return fields


SPECS += [
    Spec("Lobby_CServerData_Equal", 0x005e1cb0, "thiscall", [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)],
         presets=member_strings((0x00, 0x10), (0x00, 0x10))),
    Spec("Lobby_CSocketAddress_Equal", 0x005ed220, "thiscall",
         [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)], presets=socket_address_pair, globals=empty_text),
    Spec("Lobby_CSocketAddress_Less", 0x005ed3e0, "thiscall",
         [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)], presets=socket_address_pair, globals=empty_text),
    # CLMMessage35::GetTexts (lobby_message_fields.cpp): the text-list
    # reader probed (the cursor recorded by value).
    Spec("Lobby_CLMMessage35_GetTexts", 0x005e2cf0, "thiscall", [one_of(STRING_RESULT_PTR)],
         callees={0x00602e40: (2, "thiscall", "probe", None, lobby_stack_record)}),
]


# -- wip/lobby-r15: Lobby::CUDPSession (lobby_udp_session.cpp): the small
# members. The WinSock loader's wrappers are probed as thiscall (ECX and
# the stack arguments recorded; EDX, their second argument, is checked by
# the in-process LobbyUDPSession_* tests), returning SOCKET_ERROR, 0, 1 or
# other values; GetSockAddr (0x5ed200) and WSAGetLastError probed;
# ThrowSocketError runs as code (it ends in _CxxThrowException),
# Win32::ThrowTimeout (0x610ba0) is a "throw" probe. The session at world 0
# with its socket at +0x28.
def udp_result(h):
    return (0xFFFFFFFF, 0, 1, 2, 0x12345601, 0x100)[h % 6]


UDP_CALLEES = {
    0x005ec940: (0, "thiscall", udp_result),                           # shutdown(ECX = socket, EDX = how)
    0x005ec920: (0, "thiscall", udp_result),                           # closesocket
    0x005ec960: (4, "thiscall", udp_result),                           # sendto(socket, data; size, 0, to, 16)
    0x005ec9c0: (3, "thiscall", udp_result, None, lobby_stack_record),  # select(0, fds; 0, 0, timeout)
    0x005ec8c0: (0, "stdcall", "probe"),                               # WSAGetLastError
    0x005ed200: (0, "thiscall", "probe"),                              # CSocketAddress::GetSockAddr
    0x00610ba0: (1, "thiscall", "throw"),                              # Win32::ThrowTimeout
}


def udp_session(rng, pool, args):
    return [(0x28, rng.choice([0xFFFFFFFF, 0x64, rng.getrandbits(32)]), 4)]


def udp_milliseconds(rng, pool) -> int:
    return rng.choice([0, 1, 999, 1000, 1001, 123456, 0xFFFFFFFF, rng.getrandbits(32)])


SPECS += [
    Spec("Lobby_CUDPSession_Close", 0x005ee520, "thiscall", [], presets=udp_session, callees=UDP_CALLEES),
    Spec("Lobby_CUDPSession_SendTo", 0x005ee580, "thiscall", [one_of(WORLD_BASE + 0x100), anything, anything],
         presets=udp_session, callees=UDP_CALLEES),
    Spec("Lobby_CUDPSession_IsReadable", 0x005eeaf0, "thiscall", [], presets=udp_session, callees=UDP_CALLEES),
    Spec("Lobby_CUDPSession_Wait", 0x005eeb60, "thiscall", [udp_milliseconds, one_of(0, 1, 0x100, 0x101)],
         presets=udp_session, callees=UDP_CALLEES),
]


# -- wip/lobby-r15: blocks of the field getters and helpers above that are
# never reached (exempt_blocks, set below):
# * after ThrowDataError (it never returns): the assertion strings' clean-up
#   (the dword and address getters);
# * the inlined destruction of the temporaries (the texts the text getters
#   return, the read text's local copy, CSocketError's description): erase
#   splits a shared buffer first, so the count decrement after it is never
#   taken; the temporaries are unshared (count byte 0), so the split itself
#   isn't either; and the _Eos after erase(0, npos) is skipped because
#   _Grow(0) returns false;
# * CSocketAddress ==, < and Resolve: the compiler's inlined variant of the
#   comparison with a null C string (the text 0x7a7868 is a constant, never
#   null).
LOBBY_R15_DEAD = {
    "Lobby_CLMResult_GetDword4": (0x5e2005, 0x5e200d, 0x5e2011, 0x5e2017, 0x5e2020,),
    "Lobby_CLMResult_GetDword8": (0x5e2255, 0x5e225f, 0x5e2263, 0x5e2269, 0x5e2272,),
    "Lobby_CLMMessage11_GetDword4": (0x5e24c5, 0x5e24cd, 0x5e24d1, 0x5e24d7, 0x5e24e0,),
    "Lobby_CLMMessage11_GetDword8": (0x5e2715, 0x5e271f, 0x5e2723, 0x5e2729, 0x5e2732,),
    "Lobby_CLMRemoveGroupFromGroup_GetDword4": (0x5e4b45, 0x5e4b4d, 0x5e4b51, 0x5e4b57, 0x5e4b60,),
    "Lobby_CLMRemoveGroupFromGroup_GetDword8": (0x5e4d95, 0x5e4d9f, 0x5e4da3, 0x5e4da9, 0x5e4db2,),
    "Lobby_CLMAddPlayerToGroup_GetDword4": (0x5e50a5, 0x5e50ad, 0x5e50b1, 0x5e50b7, 0x5e50c0,),
    "Lobby_CLMAddPlayerToGroup_GetDword8": (0x5e52f5, 0x5e52ff, 0x5e5303, 0x5e5309, 0x5e5312,),
    "Lobby_CLMMessage37_GetDword4": (0x5e5b15, 0x5e5b1d, 0x5e5b21, 0x5e5b27, 0x5e5b30,),
    "Lobby_CLMMessage37_GetDword8": (0x5e5d65, 0x5e5d6f, 0x5e5d73, 0x5e5d79, 0x5e5d82,),
    "Lobby_CLMMessage38_GetDword4": (0x5e6af5, 0x5e6afd, 0x5e6b01, 0x5e6b07, 0x5e6b10,),
    "Lobby_CLMMessage38_GetDword8": (0x5e6d45, 0x5e6d4f, 0x5e6d53, 0x5e6d59, 0x5e6d62,),
    "Lobby_CLMRemovePlayerFromGroup_GetDword4": (0x5e7d35, 0x5e7d3d, 0x5e7d41, 0x5e7d47, 0x5e7d50,),
    "Lobby_CLMRemovePlayerFromGroup_GetDword8": (0x5e7f85, 0x5e7f8f, 0x5e7f93, 0x5e7f99, 0x5e7fa2,),
    "Lobby_CLMMessage14_GetDword4": (0x5e81d5, 0x5e81df, 0x5e81e3, 0x5e81e9, 0x5e81f2,),
    "Lobby_CLMMessage18_GetDword4": (0x5e85c5, 0x5e85cd, 0x5e85d1, 0x5e85d7, 0x5e85e0,),
    "Lobby_CLMAddPlayerToGroup_GetAddress": (0x5e554a, 0x5e5552, 0x5e5556, 0x5e555c, 0x5e5565,),
    "Lobby_CLMMessage37_GetAddress": (0x5e5fba, 0x5e5fc2, 0x5e5fc6, 0x5e5fcc, 0x5e5fd5,),
    "Lobby_CLMMessage38_GetAddress": (0x5e6f9a, 0x5e6fa2, 0x5e6fa6, 0x5e6fac, 0x5e6fb5,),
    "Lobby_CLMChatMessage2_GetText": (0x5e2c38, 0x5e2c55, 0x5e2c59,),
    "Lobby_CLMAddGroupToGroup_GetText1": (0x5e2f78, 0x5e2f95, 0x5e2f99,),
    "Lobby_CLMAddGroupToGroup_GetText2": (0x5e3046, 0x5e3122,),
    "Lobby_CLMAddGroupToGroup_GetText3": (0x5e31fb, 0x5e3263, 0x5e3309,),
    "Lobby_CLMAddGroupToGroup2_GetText1": (0x5e3d98, 0x5e3db5, 0x5e3db9,),
    "Lobby_CLMAddGroupToGroup2_GetText2": (0x5e3e66, 0x5e3f42,),
    "Lobby_CLMAddGroupToGroup2_GetText3": (0x5e401b, 0x5e4083, 0x5e4129,),
    "Lobby_CLMMessage37_GetText2": (0x5e6436, 0x5e6512,),
    "Lobby_CLMMessage37_GetText3": (0x5e67db, 0x5e6843, 0x5e68e9,),
    "Lobby_CLMMessage38_GetText2": (0x5e7416, 0x5e74f2,),
    "Lobby_CLMMessage38_GetText3": (0x5e77bb, 0x5e7823, 0x5e78c9,),
    "Lobby_CLMMessage36_GetText": (0x5e8338, 0x5e8355, 0x5e8359,),
    "Lobby_CLMMessage21_GetText": (0x5ea0a8, 0x5ea0c5, 0x5ea0c9,),
    "Lobby_CLMUpdateGroup_GetText1": (0x5ea538, 0x5ea555, 0x5ea559,),
    "Lobby_CLMUpdateGroup_GetText2": (0x5ea606, 0x5ea6e2,),
    "Lobby_CLMUpdateGroup_GetText3": (0x5ea7bb, 0x5ea823, 0x5ea8c9,),
    "Lobby_CLMMessage33_GetText1": (0x5eb2a8, 0x5eb2c5, 0x5eb2c9,),
    "Lobby_CLMMessage33_GetText2": (0x5eb376, 0x5eb452,),
    "Lobby_CLMMessage33_GetText3": (0x5eb52b, 0x5eb593, 0x5eb639,),
    "Lobby_CLMAddGroupToGroup_GetValue": (0x5e370b, 0x5e3773, 0x5e37ad, 0x5e37b1, 0x5e380d,),
    "Lobby_CLMAddGroupToGroup2_GetValue": (0x5e456b, 0x5e45d3, 0x5e460d, 0x5e4611, 0x5e466d,),
    "Lobby_CLMAddGroupToGroup_GetData": (0x5e392b, 0x5e3993, 0x5e39cd, 0x5e39d1, 0x5e3a2d,),
    "Lobby_CLMAddGroupToGroup2_GetData": (0x5e478b, 0x5e47f3, 0x5e482d, 0x5e4831, 0x5e488d,),
    "Lobby_CLMMessage37_GetCount": (0x5e65b2, 0x5e65b7, 0x5e6614, 0x5e6632, 0x5e6636, 0x5e666e, 0x5e6673, 0x5e66d0, 0x5e66f4, 0x5e66f8,),
    "Lobby_CLMMessage38_GetCount": (0x5e7592, 0x5e7597, 0x5e75f4, 0x5e7612, 0x5e7616, 0x5e764e, 0x5e7653, 0x5e76b0, 0x5e76d4, 0x5e76d8,),
    "Lobby_CLMMessage38_GetCount2": (0x5e79ac, 0x5e7a14, 0x5e7a4d, 0x5e7a51, 0x5e7aad,),
    "Lobby_CLMUpdateGroup_GetCount": (0x5eacbc, 0x5ead24, 0x5ead5d, 0x5ead61, 0x5eadbd,),
    "Lobby_CLMMessage33_GetCount": (0x5eba6c, 0x5ebad4, 0x5ebb0d, 0x5ebb11, 0x5ebb6d,),
    "Lobby_CSocketError_Construct": (0x5ed87b, 0x5ed880, 0x5ed8af, 0x5ed8cf, 0x5ed907, 0x5ed928, 0x5ed92c,),
    "Lobby_CSocketError_Destroy": (0x5eda2d, 0x5eda4b, 0x5eda4f,),
    "Lobby_CSocketAddress_Resolve": (0x5ed74e, 0x5ed763, 0x5ed765,),
    "Lobby_CSocketAddress_Equal": (0x5ed262, 0x5ed277, 0x5ed279, 0x5ed287, 0x5ed28c, 0x5ed290, 0x5ed294, 0x5ed299, 0x5ed2a0, 0x5ed2a2, 0x5ed2ea, 0x5ed2ff, 0x5ed301, 0x5ed311, 0x5ed316, 0x5ed31a, 0x5ed31e, 0x5ed323, 0x5ed32a, 0x5ed32c,),
    "Lobby_CSocketAddress_Less": (0x5ed422, 0x5ed437, 0x5ed439, 0x5ed447, 0x5ed44c, 0x5ed450, 0x5ed454, 0x5ed459, 0x5ed460, 0x5ed462, 0x5ed4aa, 0x5ed4bf, 0x5ed4c1, 0x5ed4d1, 0x5ed4d6, 0x5ed4da, 0x5ed4de, 0x5ed4e3, 0x5ed4ea, 0x5ed4ec,),
}
for _spec in SPECS:
    if _spec.ours in LOBBY_R15_DEAD:
        _spec.exempt_blocks = tuple(_spec.exempt_blocks or ()) + tuple(LOBBY_R15_DEAD[_spec.ours])
    if _spec.ours in ('Lobby_CLMAddGroupToGroup_GetGroup', 'Lobby_CLMAddGroupToGroup2_GetGroup',
                      'Lobby_CLMUpdateGroup_GetGroup', 'Lobby_CLMMessage33_GetGroup'):
        _spec.callees = LOBBY_FIELD_CALLEES  # the address constructors' htonl/htons
    if _spec.ours == 'Lobby_CSocketError_Destroy':
        _spec.eax_mask = 0  # ~CObject's EAX (callers ignore it)

# The group getters: besides the patterns above (the count decrement after
# the out-of-line erase, the _Eos after erase(0, npos)), the erase of the
# local record's host name with a nonzero length: the record's address is
# built from a sockaddr (CSocketAddress(const sockaddr*)), so its host name
# is always empty.
LOBBY_R15_GROUP_DEAD = {
    "Lobby_CLMAddGroupToGroup_GetGroup": (0x5e33ed, 0x5e33f1, 0x5e3489, 0x5e35f7, 0x5e3620),
    "Lobby_CLMAddGroupToGroup2_GetGroup": (0x5e4210, 0x5e4214, 0x5e42af, 0x5e4451, 0x5e447a),
    "Lobby_CLMUpdateGroup_GetGroup": (0x5ea9ad, 0x5ea9b1, 0x5eaa49, 0x5eaba7, 0x5eabd0),
    "Lobby_CLMMessage33_GetGroup": (0x5eb720, 0x5eb724, 0x5eb7bf, 0x5eb952, 0x5eb97b),
}
for _spec in SPECS:
    if _spec.ours in LOBBY_R15_GROUP_DEAD:
        _spec.exempt_blocks = tuple(_spec.exempt_blocks or ()) + LOBBY_R15_GROUP_DEAD[_spec.ours]
# -- lobbydialogs-r15: Menus::priv::CLMGameDescription's constructors
# (lobby_game_description.cpp), set up like the CLM* constructors above.
SPECS += [
    Spec("CLMGameDescription_Construct", 0x004504e0, "thiscall", [LOBBY_TEXT_A, anything, anything, anything],
         presets=LOBBY_STRING_ARGS, new_fails=0.1),
    Spec("CLMGameDescription_ConstructFromData", 0x00450560, "thiscall",
         [one_of(0, WORLD_BASE + BLOCK_SOURCE, WORLD_BASE + BLOCK_SOURCE), protocol_count],
         presets=protocol_world, new_fails=0.05),
]


# -- lobbyclient-r15: CHelperThread's constructor, destructor and OnIdle
# (lobby_helper_thread_lifetime.cpp). The object at the world; without
# mostDerived (and for the destructor, ECX = world + 0x1c) its vbtable at
# world + 0x200 with random base offsets. The Win32 base constructors and
# destructors run (ours are the compiler's calls); the started event (+4) is
# null or an object at world + 0x300 with the fake vtable. OnIdle: ECX = world + 0x44, the session (+0xc) at world +
# 0x200 with vtable = emu.FAKE_VTABLE (slot 0: the wait), the protocol
# handler (+8) at world + 0x300; the Lobby.cpp / protocol.cpp callees are
# probed (not reimplemented yet), the receive writes the frame id through
# its third argument; the frame buffer and the id's address (stack) are
# recorded as "local". Not reachable here: the catch blocks (0x5c4595,
# 0x5c467e: only a thrown Lobby::CSocketError* gets there; the in-process
# test LobbyHelperThreadLifetime throws one at every call).
def helper_thread_vbtable(rng, pool, args):
    thread = 0x18 + 4 * rng.randrange(0x10)  # behind the object's own part (0x14 bytes) and the vtordisp
    queue = thread + 0x2C + 4 * rng.randrange(0x10)
    return [(0, WORLD_BASE + 0x200, 4), (0x200, 0, 4), (0x204, thread, 4), (0x208, queue, 4),
            (4, 0 if rng.random() < 0.3 else WORLD_BASE + 0x300, 4), (0x304, FAKE_VTABLE, 4)]


def helper_thread_idle_world(rng, pool, args):
    return [(0xc, WORLD_BASE + 0x200, 4), (8, WORLD_BASE + 0x300, 4), (0x200, FAKE_VTABLE, 4)]


def _frame_id_effect(machine, ecx, args, h):
    machine.guest_write(args[2], struct.pack("<I", h & 0xFFFFFFFF))


HELPER_THREAD_LIFETIME_CALLEES = {
    0x0060f480: (3, "thiscall", "probe"),   # Win32::CMessagedThread::PostThreadMessage
    0x0060da00: (1, "thiscall", "probe"),   # Win32::CLock::CLock (a stack local)
    0x0060da20: (0, "thiscall", "probe"),   # Win32::CLock::~CLock
    0x005c4fe0: (1, "thiscall", "probe"),   # CLobbySession::ReportConnectionError
    0x005eeaf0: (0, "thiscall", "probe"),   # the session's data test
    0x005ee5d0: (3, "thiscall", "probe", _frame_id_effect, lambda m, ecx, a: ("local", a[1], "local")),
    0x006075b0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], "local", a[2])),
    0x00608ee0: (1, "thiscall", "probe"),
    0x005eea60: (1, "thiscall", "probe"),
    0x00607390: (0, "thiscall", "probe"),
}

SPECS += [
    Spec("LobbyClient_CHelperThread_Construct", 0x005c43c0, "thiscall",
         [anything, anything, anything, one_of(0, 1, 0x100)], presets=helper_thread_vbtable,
         callees=HELPER_THREAD_LIFETIME_CALLEES),
    Spec("LobbyClient_CHelperThread_Destroy", 0x005c44a0, "fastcall", [one_of(WORLD_BASE + 0x1c), anything],
         presets=helper_thread_vbtable, virtuals={0: 1}, callees=HELPER_THREAD_LIFETIME_CALLEES, eax_mask=0),
    Spec("LobbyClient_CHelperThread_OnIdle", 0x005c4520, "fastcall", [one_of(WORLD_BASE + 0x44), anything],
         presets=helper_thread_idle_world, virtuals={0: 2}, callees=HELPER_THREAD_LIFETIME_CALLEES, max_cases=400,
         cover_until=0x005c46ad, exempt_blocks=(0x005c4595, 0x005c45b8, 0x005c45c0, 0x005c45e0,
                                                0x005c467e, 0x005c4691, 0x005c4699), eax_mask=0),
]


# -- lobbyclient-r15: CLobbySession::StopHelperThread and ~CLobbySession
# (lobby_session_lifetime.cpp). The helper thread (+0x50) at world + 0x500
# or none, its vbtable at world + 0x300 (CThread base at a random offset),
# the vtable at that base = emu.FAKE_VTABLE (slot 0: the wait, 2 arguments)
# and the one 4 bytes after it = FAKE_VTABLE + 0x10 (slot 0x10: the
# deleting destructor). The destructor's lists are destroyed for real
# (inlined in ours) but empty (filled 0; a random block or none), the
# UDP socket base's destructor runs as code (WSACleanup probed), and so does
# the string code on `text` (+0x1a8) and the base's host name (+0x18), the
# connection (+0x54) has vtable FAKE_VTABLE + 0x10 too, the lock (+0x4c) is
# a random pointer (the free is the emulator's operator delete). Not
# reachable here: StopHelperThread's catch block 0x5c4f86 (a thrown
# Win32::CHResult*; the in-process test LobbySessionLifetime throws at
# every call).
SESSION_VECTORS = (0x60, 0x84, 0xa0, 0xbc, 0xdc, 0xf8, 0x11c, 0x138, 0x154, 0x170, 0x1b8, 0x230)


def stop_helper_world(rng, pool, args):
    offset = 8 + rng.randrange(0x30) * 4
    fields = [(0x500, WORLD_BASE + 0x300, 4), (0x304, offset, 4), (0x500 + offset, FAKE_VTABLE, 4),
              (0x504 + offset, FAKE_VTABLE + 0x10, 4), (0x400, FAKE_VTABLE + 0x10, 4)]
    fields.append((0x50, WORLD_BASE + 0x500 if rng.random() < 0.8 else 0, 4))
    fields.append((0x54, WORLD_BASE + 0x400 if rng.random() < 0.8 else 0, 4))
    if rng.random() < 0.3:
        fields.append((0x4c, 0, 4))
    fields.append((0x18c + 8, 0, 4))  # no status messages
    # the UDP base (~CUDPSession has its own spec): no socket, no senders
    fields += [(0x28, 0xFFFFFFFF, 4), (0x2c, FAKE_VTABLE, 4)]
    fields += [(at, 0, 4) for at in (0x34, 0x38, 0x3c, 0x40)]
    fields += member_strings((0x18, 0x1a8))(rng, pool, args)  # the base's host name, `text`
    for vector in SESSION_VECTORS:
        fields.append((vector + 0x10, 0, 4))
        if rng.random() < 0.3:
            fields.append((vector + 8, 0, 4))
    return fields


SESSION_DESTROY_CALLEES = {address: (0, "thiscall", "probe") for address in (
    0x0060d660, 0x005ee520, 0x0061cd79, 0x0061cb9e)}
SESSION_DESTROY_CALLEES.update({
    0x005ec900: (0, "stdcall", lambda h: 0),  # WSACleanup, in ~CUDPSession, which runs as code
    0x0060f480: (3, "thiscall", "probe"),   # Win32::CMessagedThread::PostThreadMessage
    0x0044d4e0: (1, "thiscall", "probe"),   # the group vector's clear
})

SPECS += [
    Spec("LobbyClient_CLobbySession_StopHelperThread", 0x005c4f30, "thiscall", [], presets=stop_helper_world,
         virtuals={0: 2, 0x10: 1}, callees=SESSION_DESTROY_CALLEES, cover_until=0x005c4fd1,
         exempt_blocks=(0x005c4f86, 0x005c4f8d, 0x005c4f93, 0x005c4f99), eax_mask=0),
    Spec("LobbyClient_CLobbySession_Destroy", 0x005c4d30, "thiscall", [], presets=stop_helper_world,
         virtuals={0: 2, 0x10: 1}, callees=SESSION_DESTROY_CALLEES,
         globals=null_string_count, eax_mask=0),
]


# -- lobbyclient-r15: the CLobbySession members that send one message under
# the lock (lobby_session_send.cpp). The id objects in the world; the lock,
# connection test, message constructors (returning this: the local, or
# random), send and ~CLMGeneric probed (the constructors / send are other
# groups' code or not reimplemented; the local message is recorded as
# "local"). Folded_GetMember4 runs as code.
def _stack_or(value):
    return "local" if 0x00200000 <= value < 0x00300000 else value  # emu.STACK_BASE / STACK_SIZE


SESSION_SEND_CALLEES = {
    0x0060da00: (1, "thiscall", "probe"),   # Win32::CLock::CLock
    0x0060da20: (0, "thiscall", "probe"),   # Win32::CLock::~CLock
    0x005cb7d0: (0, "thiscall", "probe"),   # CLobbySession::IsConnectionLost
    0x00606ff0: (3, "thiscall", "probe", None, lambda m, ecx, a: (a[0], _stack_or(a[1]), a[2])),
    0x00602190: (0, "thiscall", "probe"),   # Lobby::CLMGeneric::~CLMGeneric
    0x005ea320: (10, "thiscall", "this"),   # Lobby::CLMUpdateGroup::CLMUpdateGroup
    0x005e4900: (2, "thiscall", "this"),    # Lobby::CLMRemoveGroupFromGroup::CLMRemoveGroupFromGroup
    0x005ec280: (6, "thiscall", "this"),    # Lobby::CLMGameStatus::CLMGameStatus
}
_send_object = one_of(WORLD_BASE + 0x100, WORLD_BASE + 0x140)

SPECS += [
    Spec("LobbyClient_CLobbySession_UpdateGroup", 0x005caa90, "thiscall", [_send_object] + [anything] * 9,
         callees=SESSION_SEND_CALLEES, eax_mask=0),
    Spec("LobbyClient_CLobbySession_RemoveGroup", 0x005caf60, "thiscall", [_send_object, _send_object],
         callees=SESSION_SEND_CALLEES, eax_mask=0),
    Spec("LobbyClient_CLobbySession_SendGameStatus", 0x005cb000, "thiscall", [_send_object] + [anything] * 5,
         callees=SESSION_SEND_CALLEES, eax_mask=0),
]

# lobbyclient-r15: LobbyClient::CPlayer's constructors, destructor, GetName
# and operator=, and CLobbyClientError (lobby_player_records.cpp). The
# player at the world base (name +0xc, text +0x1c, the address's host name
# +0x40), another at STRING_OTHER (sometimes sharing buffers); the full
# constructor's by-value address on the stack, its host name's buffer in
# scratch slot 12. The error's text at +8.
PLAYER_STRINGS = member_strings((0x0c, 0x1c, 0x40), (0x0c, 0x1c, 0x40))
PLAYER_HOST_BUFFER = SCRATCH + 12 * SCRATCH_SLOT_BYTES


def player_full_world(rng, pool, args):
    fields = PLAYER_STRINGS(rng, pool, args)
    fields.append((PLAYER_HOST_BUFFER, rng.choice([0, 0, 1, 2, 0xfd, 0xfe, 0xff]), 1))
    for i in range(0x40):
        fields.append((PLAYER_HOST_BUFFER + 1 + i, rng.randint(1, 255) if rng.random() < 0.9 else 0, 1))
    fields.append((PLAYER_HOST_BUFFER + 0x41, 0, 1))
    return fields


def small_length(rng, pool) -> int:
    return rng.choice([0, 0, 1, 2, 3, rng.randrange(0x30)])


def _describe_effect(machine, ecx, args, h):
    """Describe: a string written into the constructor's local (no buffer,
    or the text buffer of scratch slot 12, which the preset fills)."""
    ptr = 0 if h & 1 else WORLD_BASE + PLAYER_HOST_BUFFER + 1
    length = 0 if ptr == 0 else (h >> 8) % 0x30
    machine.guest_write(args[0], struct.pack("<IIII", (h >> 40) & 0xFF, ptr, length, length + ((h >> 48) & 7)))


PLAYER_RECORD_CALLEES = {
    0x005ecd50: (1, "thiscall", "this"),    # Lobby::CSocketAddress(const CSocketAddress&)
    0x005ed590: (1, "thiscall", "this"),    # the address record's operator=
    0x00614c60: (2, "thiscall", "this"),    # Win32::CRunTimeError::CRunTimeError
    0x005b93c0: (0, "thiscall", "probe"),   # Win32::CRunTimeError::~CRunTimeError (unwinding)
    0x00610330: (0, "thiscall", "probe"),   # Win32::CObject::~CObject
    0x005d9cc0: (1, "thiscall", "probe", _describe_effect, lambda m, ecx, a: ("local",)),  # Describe
}
ERROR_STRINGS = member_strings((0x08,))
# _Grow(0) after the by-value address's erase never returns true.
GROW_AFTER_ERASE_FULL = (0x005da061,)
# The error's base classes are C++ classes whose constructor and destructor
# ours calls directly: they run for real, only Describe is probed.
CLIENT_ERROR_CALLEES = {0x005d9cc0: PLAYER_RECORD_CALLEES[0x005d9cc0]}
DESCRIBE_CALLEES = {a: c for a, c in PLAYER_RECORD_CALLEES.items() if a != 0x005d9cc0}

SPECS += [
    Spec("LobbyClient_CPlayer_ConstructFull", 0x005d9f40, "thiscall",
         [anything, anything, one_of(STRING_OTHER_PTR + 0x0c, STRING_OTHER_PTR + 0x1c),
          one_of(STRING_OTHER_PTR + 0x1c, STRING_OTHER_PTR + 0x0c, WORLD_BASE + 0x0c),
          anything, anything, anything, anything, anything,                 # the address: vtable, sockaddr
          anything, one_of(0, WORLD_BASE + PLAYER_HOST_BUFFER + 1), small_length, small_length,  # its host name
          anything],
         presets=player_full_world, callees=PLAYER_RECORD_CALLEES, exempt_blocks=GROW_AFTER_ERASE_FULL),
    # Dead: 0x5da114 (the npos clamp).
    Spec("LobbyClient_CPlayer_Copy", 0x005da0a0, "thiscall", [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)],
         presets=PLAYER_STRINGS, globals=null_string_count, callees=PLAYER_RECORD_CALLEES,
         exempt_blocks=(0x005da114,)),
    Spec("LobbyClient_CPlayer_Destroy", 0x005da200, "thiscall", [], presets=PLAYER_STRINGS,
         callees=PLAYER_RECORD_CALLEES, exempt_blocks=(0x005da27c, 0x005da2e1, 0x005da372), eax_mask=0),
    # The result may be the player's own name. Dead: the npos clamp
    # (0x5da3dc); on the self path the result was just emptied, so no
    # out-of-range throw (0x5da3ed) and nothing to erase (0x5da408..0x5da432).
    Spec("LobbyClient_CPlayer_GetName", 0x005da3b0, "thiscall",
         [one_of(STRING_RESULT_PTR, STRING_RESULT_PTR, WORLD_BASE + 0x0c)],
         presets=PLAYER_STRINGS, globals=null_string_count, callees=PLAYER_RECORD_CALLEES,
         exempt_blocks=(0x005da3dc, 0x005da3ed, 0x005da402, 0x005da408, 0x005da42f)),
    # Dead: the npos clamps (0x5da538, 0x5da63d) and the inlined assigns'
    # self-assignment paths (the function returns at once for other == this).
    Spec("LobbyClient_CPlayer_Assign", 0x005da500, "thiscall", [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)],
         presets=PLAYER_STRINGS, globals=null_string_count, callees=PLAYER_RECORD_CALLEES,
         exempt_blocks=(0x005da538, 0x005da53e, 0x005da547, 0x005da54c, 0x005da55c, 0x005da55e, 0x005da562,
                        0x005da58b, 0x005da593, 0x005da63d, 0x005da643, 0x005da64c, 0x005da651, 0x005da661,
                        0x005da663, 0x005da667, 0x005da68f, 0x005da697)),
    # Dead: _Grow(0) after the local's erase never returns true (0x5d9b37),
    # and the erase's _Split leaves the local unshared (0x5d9b5c).
    Spec("LobbyClient_CLobbyClientError_Construct", 0x005d9a30, "thiscall", [message_ptr, anything, mostly_derived],
         presets=string_world, callees=CLIENT_ERROR_CALLEES, exempt_blocks=(0x005d9b37, 0x005d9b5c)),
    # Dead: as in the constructor (0x5d9c5d, 0x5d9c7f).
    Spec("LobbyClient_CLobbyClientError_Destroy", 0x005d9bc0, "thiscall", [], presets=ERROR_STRINGS,
         callees=CLIENT_ERROR_CALLEES, exempt_blocks=(0x005d9c5d, 0x005d9c7f), eax_mask=0),
    # The result's allocator byte: an uninitialized byte of the original's
    # frame (docs/reimplementation_notes.md). Dead: freeing the locals'
    # buffers (0x5d9dc4, 0x5d9df5): the result still shares them.
    Spec("LobbyClient_CLobbyClientError_Describe", 0x005d9cc0, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=ERROR_STRINGS, callees=DESCRIBE_CALLEES, ignore_bytes=(STRING_RESULT,),
         exempt_blocks=(0x005d9dc4, 0x005d9df5)),
]

# lobbyclient-r15: CLobbySession::ClosePrivateChat (lobby_session_chats.cpp):
# the session at world 0, its chats' vector at +0x138 (FAKE_VTABLE; slot 3
# base_find_with_index probed, the index written; non-empty or empty);
# the chat members, the protocol call and the critical section probed
# (locals recorded as "local"; the id address returns a world pointer).
def _chat_find_index(machine, ecx, args, h):
    machine.guest_write(args[2], (h & 0xFFFFFFFF).to_bytes(4, "little"))


def _chat_local_args(machine, ecx, args):
    return tuple("local" if 0x00200000 <= a < 0x00300000 else a for a in args)


CLOSE_CHAT_CALLEES = {
    0x005dc4e0: (0, "thiscall", "this"),                          # CPrivateChat()
    0x005dc7a0: (1, "thiscall", "this", None, _chat_local_args),  # operator=
    0x005dc6f0: (0, "thiscall", "probe"),                         # ~CPrivateChat
    0x005dc770: (0, "thiscall", lambda h: WORLD_BASE + 0x800 + 4 * (h % 64)),  # the id's address
    0x00608ea0: (1, "thiscall", "probe"),                         # the protocol's close
    0x0060d670: (0, "thiscall", "probe"),                         # CCriticalSection::Enter
    0x0060d680: (0, "thiscall", "probe"),                         # CCriticalSection::Leave
}

SPECS += [
    Spec("LobbyClient_CLobbySession_ClosePrivateChat", 0x005ca100, "thiscall", [anything],
         presets=lambda rng, pool, args: [(0x138, FAKE_VTABLE, 4), (0x140, WORLD_BASE + SCRATCH, 4),
                                          (0x14c, rng.choice([0, 1, 3, rng.getrandbits(32)]), 4)],
         virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: _chat_find_index}, callees=CLOSE_CHAT_CALLEES, eax_mask=0),
]


# -- lobbydialogs-r16: CLMGameDescription::GetName (lobby_game_description.cpp),
# the same code as the protocol text getters above (cursor 12).
SPECS += [Spec("CLMGameDescription_GetName", 0x00450590, "thiscall", [LOBBY_FIELD_RESULT],
               presets=lobby_field_world, new_fails=0.05)]
# lobbyclient-r16: CChatMessage (lobby_chat_message.cpp): the message at
# world 0 (its text at +0xc), another at STRING_OTHER (sometimes sharing the
# buffer); the constructor's source is the other's text or the message's
# own (emptied first). Dead in the constructor: the npos clamp (0x5dc24c);
# on the self path the text was just emptied, so no out-of-range throw
# (0x5dc25d) and nothing to erase (0x5dc278, 0x5dc2a0). Dead in the
# destructor: _Grow(0) after erase(0, npos) never returns true (0x5dc412),
# and after the _Split the buffer is unshared or frozen, so the release
# never just decrements a count (0x5dc433). The same holds for ~CGroup
# (0x5dad6b, 0x5dadb6) and CGroup::GetName / GetText (as CPlayer::GetName).
CHAT_STRINGS = member_strings((0x0c,), (0x0c,))

SPECS += [
    Spec("LobbyClient_CChatMessage_ConstructFull", 0x005dc210, "thiscall",
         [anything, anything, one_of(STRING_OTHER_PTR + 0x0c, STRING_OTHER_PTR + 0x0c, WORLD_BASE + 0x0c), anything],
         presets=CHAT_STRINGS, globals=null_string_count,
         exempt_blocks=(0x005dc24c, 0x005dc25d, 0x005dc278, 0x005dc2a0)),
    Spec("LobbyClient_CChatMessage_Destroy", 0x005dc350, "thiscall", [], presets=CHAT_STRINGS,
         exempt_blocks=(0x005dc412, 0x005dc433), eax_mask=0),
]

# lobbyclient-r16: CGroup and CLobbyClient::GetGroups (lobby_group.cpp): the
# group (or the client) at world 0. The members that are no vectors are
# built and destroyed by probes. ~CGroup's strings (+0x8, +0x18, the entry's host name +0x44)
# are real. RemovePlayer: the +0x9c vector with FAKE_VTABLE (slot 3 find
# probed, the index written by the effect), 0..4 elements in scratch slot
# 1, each with FAKE_VTABLE (slot 0, the destructor, probed).
# AssignVectorD4: the +0xd4 vector's block in scratch slot 2 (or none), the
# source at +0x300 (block in slot 3) or the member itself; operator new
# fails sometimes. GetGroups: the session at +4 (or none), its vector
# (0x5c6150) at +0x300, the result at +0x200.
GROUP_ELEMENTS = SCRATCH + 1 * SCRATCH_SLOT_BYTES
GROUP_IDS = SCRATCH + 2 * SCRATCH_SLOT_BYTES
GROUP_SOURCE_IDS = SCRATCH + 3 * SCRATCH_SLOT_BYTES

GROUP_CALLEES = {
    0x005e3aa0: (0, "thiscall", "this"),    # Lobby::CGroupEntry::CGroupEntry
    0x005ec1e0: (0, "thiscall", "this"),    # the +0x84 record's constructor
    0x00600e00: (0, "thiscall", "this"),    # Lobby::CMemoryBlock::CMemoryBlock
    0x005dadf0: (0, "thiscall", "probe"),   # Lobby_sub_5dadf0
    0x0044d4e0: (1, "thiscall", "probe"),   # WCValVector<CGroup>::bare_resize
    0x00600e70: (0, "thiscall", "probe"),   # ~CMemoryBlock
    0x005da500: (1, "thiscall", "this"),    # CPlayer::operator=
    0x0044e5b0: (1, "thiscall", "this"),    # WCValVector<CGroup>::base_construct
    0x005c6150: (0, "thiscall", lambda h: WORLD_BASE + 0x300),  # CLobbySession::GetMember11c
}
GROUP_STRINGS = member_strings((0x08, 0x18, 0x44))


# ~CGroup's lists (+0x9c, +0xb8, +0xd4, +0x100): empty, with a (random) block
# or none; built and destroyed for real, inlined in ours.
def group_destroy_world(rng, pool, args):
    fields = GROUP_STRINGS(rng, pool, args)
    for vector in (0x9c, 0xb8, 0xd4, 0x100):
        fields.append((vector + 0x10, 0, 4))
        if rng.random() < 0.3:
            fields.append((vector + 8, 0, 4))
    return fields


# GetGroups: the copy (base_construct) leaves the result a block or none.
def _groups_copied(machine, ecx, args, h):
    machine.guest_write(ecx + 8, ((WORLD_BASE + GROUP_ELEMENTS) if h & 1 else 0).to_bytes(4, "little"))
    return ecx


GET_GROUPS_CALLEES = {**GROUP_CALLEES, 0x0044e5b0: (1, "thiscall", "probe", _groups_copied)}


def group_players_world(rng, pool, args):
    fields = [(0x9c, FAKE_VTABLE, 4), (0xa4, WORLD_BASE + GROUP_ELEMENTS, 4),
              (0xb0, rng.choice([0, 1, 2, 3, 4, rng.getrandbits(32) % 5]), 4)]
    fields += [(GROUP_ELEMENTS + 0x54 * i, FAKE_VTABLE, 4) for i in range(4)]
    return fields


def _group_find_index(machine, ecx, args, h):
    machine.guest_write(args[2], ((h >> 8) % 5).to_bytes(4, "little"))


def _ids_vector(rng, at, block):
    capacity = rng.choice([0, 1, 2, 3, 6, rng.getrandbits(32)]) if at != 0xd4 else rng.choice([0, 1, 4])
    filled = rng.choice([0, 1, 2, -1, -2]) if capacity == 0 or capacity > 6 else rng.randint(-1, capacity)
    data = 0 if rng.random() < 0.2 else WORLD_BASE + block
    if capacity > 6:
        filled = rng.choice([0, -1])
    return [(at + 8, data, 4), (at + 0xc, capacity & 0xFFFFFFFF, 4), (at + 0x10, filled & 0xFFFFFFFF, 4),
            (at + 0x14, rng.choice([0, 1, 5, rng.getrandbits(32)]), 4)]


def group_ids_world(rng, pool, args):
    return _ids_vector(rng, 0xd4, GROUP_IDS) + _ids_vector(rng, 0x300, GROUP_SOURCE_IDS)


SPECS += [
    # The strings' allocator bytes (+0x08, +0x18) are an uninitialized byte
    # of the original's frame (docs/reimplementation_notes.md (b)).
    Spec("LobbyClient_CGroup_Construct", 0x005da750, "thiscall", [], callees=GROUP_CALLEES,
         ignore_bytes=(0x08, 0x18)),
    Spec("LobbyClient_CGroup_Destroy", 0x005dac50, "thiscall", [], presets=group_destroy_world, callees=GROUP_CALLEES,
         exempt_blocks=(0x005dad6b, 0x005dadb6), eax_mask=0),
    Spec("LobbyClient_CGroup_RemovePlayer", 0x005db7e0, "thiscall", [anything], eax_mask=0,
         presets=group_players_world, virtuals={0x0c: (3, {2: 4}), 0x00: (1, {})},
         virtual_effects={0x0c: _group_find_index}, callees=GROUP_CALLEES),
    Spec("LobbyClient_CGroup_AssignTextIds", 0x005dbe30, "thiscall",
         [one_of(WORLD_BASE + 0x300, WORLD_BASE + 0x300, WORLD_BASE + 0x300, WORLD_BASE + 0xd4)], eax_mask=0,
         presets=group_ids_world, new_fails=0.15),
    Spec("LobbyClient_CLobbyClient_GetGroups", 0x005dd3d0, "thiscall", [one_of(WORLD_BASE + 0x200)],
         presets=lambda rng, pool, args: [(0x04, rng.choice([0, WORLD_BASE + 0x100]), 4)],
         callees=GET_GROUPS_CALLEES, new_fails=0.15),
]

# lobbyclient-r16: CGroup::GetName / GetText (lobby_group.cpp): the group at
# world 0 (name +0x8, text +0x18), the result at STRING_RESULT or the
# string itself.
SPECS += [
    Spec("LobbyClient_CGroup_GetName", 0x005db130, "thiscall",
         [one_of(STRING_RESULT_PTR, STRING_RESULT_PTR, WORLD_BASE + 0x08)],
         presets=GROUP_STRINGS, globals=null_string_count,
         exempt_blocks=(0x005db15c, 0x005db16d, 0x005db188, 0x005db1af)),
    Spec("LobbyClient_CGroup_GetText", 0x005db260, "thiscall",
         [one_of(STRING_RESULT_PTR, STRING_RESULT_PTR, WORLD_BASE + 0x18)],
         presets=GROUP_STRINGS, globals=null_string_count,
         exempt_blocks=(0x005db28c, 0x005db29d, 0x005db2b8, 0x005db2df)),
]

# lobbyclient-r16: CGroup's full and copy constructors (lobby_group.cpp):
# the group at world 0, the source group (or the name / text arguments) at
# STRING_OTHER (strings +0x8, +0x18; the name sometimes the group's own),
# the entry at +0x200; the member constructors / assigns probed.
GROUP_COPY_CALLEES = dict(GROUP_CALLEES)
GROUP_COPY_CALLEES.update({
    0x005ecd50: (1, "thiscall", "this"),    # Lobby::CSocketAddress(const CSocketAddress&)
    0x0044e360: (1, "thiscall", "probe"),   # WCValVector<CPlayer>::assign
    0x0044e3c0: (1, "thiscall", "probe"),   # WCValVector<CGroup>::assign
    0x00463ab0: (1, "thiscall", "probe"),   # the dword vector's assign
    0x00600e40: (1, "thiscall", "this"),    # CMemoryBlock(const CMemoryBlock&)
    0x006011c0: (2, "thiscall", "probe"),   # CMemoryBlock::AppendBytes
    0x005de930: (1, "thiscall", "probe"),   # WCValVector<CImageDescription>::operator=
})
GROUP_SOURCE_STRINGS = member_strings((0x08,), (0x08, 0x18))


def group_flags(rng, pool) -> int:
    return rng.getrandbits(32) ^ (0x40000 if rng.random() < 0.5 else 0)


SPECS += [
    Spec("LobbyClient_CGroup_ConstructFull", 0x005da8a0, "thiscall",
         [anything, anything, one_of(STRING_OTHER_PTR + 0x08, STRING_OTHER_PTR + 0x08, WORLD_BASE + 0x08),
          one_of(STRING_OTHER_PTR + 0x18), group_flags, one_of(WORLD_BASE + 0x200), anything, anything],
         presets=GROUP_SOURCE_STRINGS, globals=null_string_count, callees=GROUP_COPY_CALLEES),
    Spec("LobbyClient_CGroup_Copy", 0x005daa50, "thiscall", [one_of(STRING_OTHER_PTR)],
         presets=GROUP_SOURCE_STRINGS, globals=null_string_count, callees=GROUP_COPY_CALLEES),
]

# lobbyclient-r16: CGroup::operator= and Clear (lobby_group.cpp): the group
# at world 0 (its strings +0x8, +0x18, the entry's host name +0x44); for
# operator= the other at STRING_OTHER (or the group itself), its member
# calls probed; for Clear the default entry built for real (CGroupInfo
# 0x5e2d20, CGroupEntry copy 0x5e3af0, the address assign 0x5ed590, the
# six-dword record 0x5ec1e0) and the +0x100 vector's block in scratch slot
# 4 with 0..3 elements (0x18 bytes, a string at +8, buffers in slots 13..15).
# Clear's entry sin_zero (+0x3c..+0x43) is left uninitialized by the
# original's local CGroupInfo (ignore_bytes; self-test WrongGroupClear).
GROUP_ASSIGN_CALLEES = dict(GROUP_COPY_CALLEES)
GROUP_ASSIGN_CALLEES.update({
    0x0044d0d0: (1, "thiscall", "probe"),   # WCValVector<CPlayer>::bare_resize
    0x00429a00: (1, "thiscall", "probe"),   # the dword vector's resize
    0x004732f0: (1, "thiscall", "this"),    # its base copy
    0x005ed590: (1, "thiscall", "this"),    # the address record's operator=
    0x00600e80: (1, "thiscall", "this"),    # CMemoryBlock::Assign
    0x005de720: (1, "thiscall", "probe"),   # the +0x100 vector's bare_resize
    0x005e07b0: (1, "thiscall", "this"),    # its base copy
})
GROUP_CLEAR_CALLEES = {a: c for a, c in GROUP_ASSIGN_CALLEES.items()
                       if a not in (0x005ec1e0, 0x005ed590, 0x005ecd50, 0x005dadf0)}
GROUP_CLEAR_CALLEES[0x00601250] = (0, "thiscall", "probe")  # the memory block freed
GROUP_CLEAR_CALLEES[WINSOCK_ENTRY] = (1, "stdcall", "probe")  # htonl / htons (the default address)


def group_clear_globals(rng, pool, args):
    return null_string_count(rng, pool, args) + lobby_address_globals(rng, pool, args)
GROUP_IMAGES = SCRATCH + 4 * SCRATCH_SLOT_BYTES
GROUP_ASSIGN_STRINGS = member_strings((0x08, 0x18, 0x44), (0x08, 0x18))


def group_clear_world(rng, pool, args):
    fields = GROUP_ASSIGN_STRINGS(rng, pool, args)
    filled = rng.choice([0, 1, 2, 3, -1, -2])
    fields += [(0x108, 0 if rng.random() < 0.1 else WORLD_BASE + GROUP_IMAGES, 4), (0x110, filled & 0xFFFFFFFF, 4)]
    for i in range(max(filled, 0)):
        f, _ = string_fields(rng, GROUP_IMAGES + 0x18 * i + 8, SCRATCH + (13 + i) * SCRATCH_SLOT_BYTES)
        fields += f
    return fields


GROUP_SIN_ZERO = tuple(range(0x3c, 0x44))

SPECS += [
    Spec("LobbyClient_CGroup_Assign", 0x005db590, "thiscall", [one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE)],
         presets=GROUP_ASSIGN_STRINGS, globals=null_string_count, callees=GROUP_ASSIGN_CALLEES),
    Spec("LobbyClient_CGroup_Clear", 0x005dadf0, "thiscall", [], presets=group_clear_world,
         globals=group_clear_globals, callees=GROUP_CLEAR_CALLEES,
         # +0x68..+0x77: the local CGroupInfo's bytes its constructor never writes (ours 0)
         ignore_bytes=GROUP_SIN_ZERO + tuple(range(0x68, 0x78)),
         exempt_blocks=(0x005dae85, 0x005daf13)),  # dead: the inlined string(text)'s null-text paths
]


# -- session-r16: lobby protocol members around the player index
# (protocol_index.cpp). CLobbyProtocol at world 0: the index vector at +0x20
# (fake vtable: slot 3 the find (the local CPlayerIndex and the position
# compared by contents; an effect writes a position), slot 1 "length
# changed", slot 0 an entry's deleting destructor), entries in scratch 0 (the
# fake vtable, a key, +8 null). Lengths 0..6 or above 0x80000000 (a negative
# last index, whose entry offset wraps into the block). The objects' copy
# constructors / destructors, base_insert and the CPlayerProtocol /
# CLobbyProtocol destructors (not reimplemented) are probes; a stack address
# among their arguments is recorded with the dword there.
def _protocol_index_state(rng, pool, args):
    capacity = rng.choice([0, rng.randint(0, 6), rng.getrandbits(32)])
    length = rng.choice([0, rng.randint(0, 6), rng.randint(0, 6), 0x80000001 + rng.randrange(2)])
    out = [(0x20, FAKE_VTABLE, 4), (0x28, WORLD_BASE + SCRATCH, 4), (0x2c, capacity, 4),
           (0x30, rng.randint(-1, 6) & 0xFFFFFFFF, 4), (0x34, length, 4)]
    for k in range(8):
        out += [(SCRATCH + 12 * k, FAKE_VTABLE, 4), (SCRATCH + 12 * k + 8, 0, 4)]
    return out


def _write_position(machine, ecx, args, h):
    value = (h >> 8) & 7 if h & 3 else (h >> 16) & 0xFFFFFFFF
    machine.guest_write(args[2], struct.pack("<I", (value - 2) & 0xFFFFFFFF))


PROTOCOL_INDEX_VIRTUALS = {0x0c: (3, {0: 12, 2: 4}), 0x04: 1, 0x00: 1}
PROTOCOL_INDEX_CALLEES = {
    0x00606630: (1, "thiscall", "this"),                                     # CPlayerIndex copy constructor
    0x00600e70: (0, "thiscall", "probe"),                                    # CMemoryBlock destructor
    0x00604120: (0, "thiscall", "probe"),                                    # CPlayerProtocol destructor
    0x00606ef0: (0, "thiscall", "probe"),                                    # CLobbyProtocol destructor
    0x00601370: (2, "thiscall", "this"),                                     # CLMMessageBlock(0, 0)
    0x00601470: (1, "thiscall", "this", None, lobby_stack_record),          # CLMMessageBlock copy
    0x006014b0: (0, "thiscall", "probe"),                                    # ~CLMMessageBlock
    0x00601510: (1, "thiscall", "probe", None, lobby_stack_record),         # CLMMessageBlock::operator=
    0x00600e40: (1, "thiscall", "this", None, lobby_stack_record),          # CMemoryBlock copy
    0x00600e80: (1, "thiscall", "probe", None, lobby_stack_record),         # CMemoryBlock::Assign
    0x00602190: (0, "thiscall", "probe"),                                    # ~CLMGeneric
    0x0060bbe0: (1, "thiscall", "probe", None, lobby_stack_record),         # the skip list's base_insert
}


def _ack_state(rng, pool, args):
    capacity = rng.choice([0, rng.randint(0, 6), rng.getrandbits(32)])
    out = [(0x178, FAKE_VTABLE, 4), (0x180, WORLD_BASE + SCRATCH, 4), (0x184, capacity, 4),
           (0x188, rng.randint(-1, 6) & 0xFFFFFFFF, 4), (0x18c, rng.choice([0, rng.randint(0, 6)]), 4),
           (0x19c, rng.choice([rng.randrange(16), rng.getrandbits(32)]), 4)]
    value = rng.randrange(4)
    for k in range(8):
        out.append((SCRATCH + 4 * k, value, 4))
        value += rng.randrange(3)
    return out


SPECS += [
    Spec("Lobby_CMemoryBlock_ScalarDeletingDestructor", 0x00600e20, "thiscall", [small_or_anything(0, 3)],
         callees=PROTOCOL_INDEX_CALLEES),
    Spec("Lobby_CPlayerProtocol_ScalarDeletingDestructor", 0x00603f00, "thiscall", [small_or_anything(0, 3)],
         callees=PROTOCOL_INDEX_CALLEES),
    Spec("Lobby_CLobbyProtocol_ScalarDeletingDestructor", 0x00606ed0, "thiscall", [small_or_anything(0, 3)],
         callees=PROTOCOL_INDEX_CALLEES),
    Spec("Lobby_CLobbyProtocol_HasPlayer", 0x00608ee0, "thiscall", [anything], presets=_protocol_index_state,
         virtuals=PROTOCOL_INDEX_VIRTUALS, virtual_effects={0x0c: _write_position}, callees=PROTOCOL_INDEX_CALLEES),
    Spec("Lobby_CLobbyProtocol_GetPlayerKeyAt", 0x00608f80, "thiscall", [small_or_anything(-3, 8)],
         presets=_protocol_index_state, virtuals=PROTOCOL_INDEX_VIRTUALS, callees=PROTOCOL_INDEX_CALLEES,
         new_fails=0.2, exempt_blocks=(0x00608fc6,)),  # the length clamp after resize(1): the length was 0
    Spec("Lobby_CLobbyProtocol_GetPlayer", 0x00609010, "thiscall", [anything], presets=_protocol_index_state,
         virtuals=PROTOCOL_INDEX_VIRTUALS, virtual_effects={0x0c: _write_position}, callees=PROTOCOL_INDEX_CALLEES,
         new_fails=0.2, exempt_blocks=(0x00609177,)),  # the inlined resize's length clamp: the length was 0
    # Dead (exempt): the inlined index check's paths for an empty vector or a
    # length above 0x7fffffff (the loop only runs while the length is not 0,
    # and such a length would make the removal shift 2^31 entries), the same
    # for the removal (0x605e26 empty, 0x605e36 negative last index).
    Spec("Lobby_CPlayerProtocol_AcknowledgeUpTo", 0x00605d90, "thiscall", [small_or_anything(0, 20)],
         presets=_ack_state, virtuals={0x04: 1},
         exempt_blocks=(0x00605dcb, 0x00605dcf, 0x00605de4, 0x00605df0, 0x00605df5, 0x00605df8, 0x00605e04,
                        0x00605e08, 0x00605e26, 0x00605e36)),
    Spec("Lobby_MessageBlockDict_Insert", 0x00609b10, "thiscall", [one_of(WORLD_BASE + 0x40), one_of(WORLD_BASE + 0x80)],
         callees=PROTOCOL_INDEX_CALLEES),
    Spec("Lobby_MessageBlockIterator_Value", 0x0060acf0, "thiscall", [one_of(WORLD_BASE + 0x100)],
         presets=lambda rng, pool, args: [(0xc, rng.choice([0, WORLD_BASE + 0x224]), 4)],
         callees=PROTOCOL_INDEX_CALLEES),
]
SPECS += [  # session-r16: by-value temporaries assigned to themselves (protocol_index.cpp)
    Spec("Lobby_AssignTemporaryMessageBlock", 0x0060abf0, "thiscall", [anything] * 9, callees=PROTOCOL_INDEX_CALLEES, eax_mask=0),
    Spec("Lobby_AssignTemporaryGeneric", 0x0060ac70, "thiscall", [anything] * 5, callees=PROTOCOL_INDEX_CALLEES, eax_mask=0),
]


# -- session-r16: CPlayerProtocol's state members (protocol_player_state.cpp).
# The player at world 0 (state 0..8, +0x244 / +0x194 small; the block
# dictionary's head pointer at +0x214 points at world 0x500, whose first dword
# is the first node (world 0x428, key at 0x400) or null). The callees are
# probes (protocol state machine code not reimplemented yet, containers
# verified elsewhere); ids small; the CRT's rand probed (its thread data is
# not set up in the emulator); the stamps run as code (timeGetTime probed).
def _small_id(h):
    return h >> 32 if h & 7 == 0 else (h >> 8) % 9


def _player_state(rng, pool, args):
    return [(0x278, rng.randrange(9), 4), (0x244, rng.choice([0, rng.randrange(8)]), 4),
            (0x194, rng.randrange(8), 4), (0x218, rng.choice([0, 0, rng.getrandbits(32)]), 4),
            (0x214, WORLD_BASE + 0x500, 4), (0x500, rng.choice([0, WORLD_BASE + 0x428, WORLD_BASE + 0x428]), 4),
            (0x400, rng.choice([rng.randrange(10), rng.getrandbits(32)]), 4)]


def _ids_list_state(rng, pool, args):
    capacity = rng.choice([0, rng.randrange(6)])
    out = [(0x400, FAKE_VTABLE, 4), (0x408, WORLD_BASE + SCRATCH, 4), (0x40c, capacity, 4),
           (0x410, rng.randint(0, capacity), 4), (0x414, rng.choice([0, rng.randrange(6)]), 4)]
    out += [(SCRATCH + 0x14 * k, FAKE_VTABLE, 4) for k in range(8)]
    return out


PLAYER_STATE_CALLEES = {
    0x0060a1d0: (1, "thiscall", "probe"),                                    # the message vector's resize
    0x0060bd80: (0, "thiscall", "probe"),                                    # WCSkipNonTempBase::clear
    0x00429a00: (1, "thiscall", "probe"),                                    # a dword vector's resize
    0x0061f802: (0, "cdecl", "probe"),                                       # rand
    0x00601d70: (0, "thiscall", _small_id),                                  # CLMMessageBlock::FirstMessageId
    0x006062f0: (1, "thiscall", "probe"),                                    # CPlayerProtocol::SetTimer_6062f0
    0x00604980: (0, "thiscall", "probe"),                                    # CPlayerProtocol::IsClosedOrIdle
    0x00605a40: (1, "thiscall", "probe"),                                    # take the id in sequence
    0x00609b10: (2, "thiscall", "probe", None, lobby_stack_record),          # the dictionary's insert
    0x0060acf0: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0],         # the iterator's value
                 lambda m, ecx, a: (bytes(m.guest_read(ecx, 20)), _stack_or(a[0]))),
    0x00601510: (1, "thiscall", "this", None, lambda m, ecx, a: (_stack_or(a[0]),)),  # CLMMessageBlock::operator=
    0x006014b0: (0, "thiscall", "probe"),                                    # ~CLMMessageBlock
    0x0060be20: (1, "thiscall", "probe"),                                    # the skip list's base_remove
    0x006021a0: (0, "thiscall", _small_id),                                  # CLMGeneric::GetId
}
SPECS += [
    Spec("Lobby_CPlayerProtocol_Reset", 0x006042e0, "thiscall", [], callees=PLAYER_STATE_CALLEES),
    Spec("Lobby_CPlayerProtocol_ReceiveBlock", 0x00605970, "thiscall",
         [one_of(WORLD_BASE + 0x300), small_or_anything(0, 1)], eax_mask=0xFF, presets=_player_state,
         callees=PLAYER_STATE_CALLEES),
    # Dead (exempt): the iterator over a null dictionary (it is this + 0x1a4).
    Spec("Lobby_CPlayerProtocol_TakeNextBlock", 0x00605840, "thiscall", [one_of(WORLD_BASE + 0x300)], eax_mask=0xFF,
         presets=_player_state, callees=PLAYER_STATE_CALLEES, exempt_blocks=(0x006058b4, 0x006058de)),
    # Dead (exempt): the two inlined index checks' out-of-range paths (the
    # index runs below the length, which is re-read and never changes).
    Spec("Lobby_MessagesHaveOnlyIds0And1", 0x00608080, "thiscall", [one_of(WORLD_BASE + 0x400)], eax_mask=0xFF,
         presets=_ids_list_state, callees=PLAYER_STATE_CALLEES, virtuals={0x04: 1},
         exempt_blocks=(0x006080ae, 0x006080b2, 0x006080c7, 0x006080d3, 0x006080d8, 0x006080db, 0x006080e7,
                        0x006080eb, 0x006080ef, 0x006080f3, 0x006080f5, 0x0060811e, 0x00608122, 0x00608137,
                        0x00608143, 0x00608148, 0x0060814b, 0x00608157, 0x0060815b, 0x0060815f, 0x00608163,
                        0x00608165)),
]


# CPlayerProtocol::Open: the message vector at +4 (block in scratch 0, length
# <= capacity <= 5, step 0..3); Reset and the message code probed (the local
# message's address recorded as "local").
def _open_state(rng, pool, args):
    capacity = rng.randrange(6)
    length = capacity if rng.random() < 0.3 else rng.randint(0, capacity)
    return [(0x2a0, rng.getrandbits(32), 4), (0xc, WORLD_BASE + SCRATCH, 4), (0x10, capacity, 4),
            (0x14, rng.randint(0, capacity), 4), (0x18, length, 4),
            (0x1c, rng.choice([0, rng.randrange(4), 0xFFFFFFFF]), 4)]


OPEN_CALLEES = dict(PLAYER_STATE_CALLEES)
OPEN_CALLEES.update({
    0x006042e0: (0, "thiscall", "probe"),                                    # CPlayerProtocol::Reset
    0x00603b60: (1, "thiscall", "this"),                                     # CLMOpenConnection(id)
    0x006045a0: (1, "thiscall", "this", None, lambda m, ecx, a: (_stack_or(a[0]),)),  # CLMGeneric copy
    0x00600e80: (1, "thiscall", "this", None, lambda m, ecx, a: (_stack_or(a[0]),)),  # CMemoryBlock::Assign
    0x00602190: (0, "thiscall", "probe"),                                    # ~CLMGeneric
})
SPECS += [
    # Dead (exempt): a negative index (the length above 0x7fffffff) and the
    # shift loop (it needs an index below length - 1, but the index is the
    # length; a step of -1 makes the clamped length one below it).
    Spec("Lobby_CPlayerProtocol_Open", 0x00604420, "thiscall", [], presets=_open_state, callees=OPEN_CALLEES,
         exempt_blocks=(0x0060447c, 0x0060451c, 0x00604527, 0x0060453e), eax_mask=0),
]
SPECS += [  # CPlayerProtocol::Answer (state 0 mostly)
    Spec("Lobby_CPlayerProtocol_Answer", 0x006045c0, "thiscall", [small_or_anything(0, 1), anything],
         presets=lambda rng, pool, args: _open_state(rng, pool, args) + [(0x278, rng.choice([0, 0, rng.randrange(9)]), 4)],
         callees=OPEN_CALLEES, exempt_blocks=(0x0060463f, 0x006046df, 0x006046ea, 0x00604701), eax_mask=0),  # as Open's
]
# CPlayerProtocol::SendAcknowledgements: the id vector at +0x178 (fake vtable,
# ids in scratch 0, lengths 0..6), the connection at +0x284 the fake vtable's
# slot 0 (the block by contents' first dword: "local"); the message code probed.
def ack_block_init(machine, ecx, args, h):
    """The probed CLMMessageBlock constructor sets the block's first dword
    (what the connection's slot 0 records), so the compared contents do
    not depend on the stack's earlier bytes (0xcc in a Debug build)."""
    machine.guest_write(ecx, struct.pack("<I", h & 0xFFFFFFFF))
    return None


ACK_CALLEES = dict(OPEN_CALLEES)
ACK_CALLEES.update({
    0x00601370: (2, "thiscall", "this", ack_block_init),                     # CLMMessageBlock(a, b)
    0x00603560: (0, "thiscall", "this"),                                     # CLMAcknowledgeMessages()
    0x00603880: (1, "thiscall", "this"),                                     # CLMMinMissingAcknowledge(v)
    0x00601d10: (1, "thiscall", "probe"),                                    # CLMMessageBlock::AppendMessageId
    0x006038e0: (1, "thiscall", "probe"),                                    # CLMGeneric::WriteDword
    0x006017f0: (1, "thiscall", "probe", None, lambda m, ecx, a: (_stack_or(a[0]),)),  # AppendMessage
})
SPECS += [
    Spec("Lobby_CPlayerProtocol_SendAcknowledgements", 0x00604e70, "thiscall", [],
         presets=lambda rng, pool, args: [
             (0x178, FAKE_VTABLE, 4), (0x180, WORLD_BASE + SCRATCH, 4), (0x184, rng.choice([0, rng.randrange(6)]), 4),
             (0x18c, rng.choice([0, rng.randrange(7)]), 4), (0x284, WORLD_BASE + 0x600, 4), (0x600, FAKE_VTABLE, 4)],
         virtuals={0x00: (1, {0: 4}), 0x04: 1}, callees=ACK_CALLEES,
         # Dead (exempt): the inlined index check's out-of-range paths (the
         # index runs below the re-read length).
         exempt_blocks=(0x00604efc, 0x00604f00, 0x00604f1a, 0x00604f26, 0x00604f2b, 0x00604f2e, 0x00604f3a,
                        0x00604f3e, 0x00604f42, 0x00604f46, 0x00604f48), eax_mask=0),
]
# CPlayerProtocol::SendQueuedMessages: the queue at +4 (fake vtable, block in
# scratch 0, length 0..6); its IndexCheck 0x60a390 runs as code (ours), the
# message and skip-list code probed. Dead (exempt): the inlined index check's
# out-of-range paths (the index runs below the re-read length).
SEND_CALLEES = dict(ACK_CALLEES)
SEND_CALLEES.update({
    0x006017b0: (1, "thiscall", "probe"),                                    # CLMMessageBlock::SetSent
    0x0060b1c0: (1, "thiscall", "probe"),                                    # the queue's resize
    0x0060bbe0: (1, "thiscall", "probe", None, lobby_stack_record),          # base_insert
    0x00601550: (0, "thiscall", "probe"),                                    # Lobby_sub_601550
    0x00601470: (1, "thiscall", "this", None, lambda m, ecx, a: (_stack_or(a[0]),)),  # CLMMessageBlock copy
})
SPECS += [
    Spec("Lobby_CPlayerProtocol_SendQueuedMessages", 0x00604ff0, "thiscall", [anything],
         presets=lambda rng, pool, args: [
             (0x4, FAKE_VTABLE, 4), (0xc, WORLD_BASE + SCRATCH, 4), (0x10, rng.choice([0, rng.randrange(6)]), 4),
             (0x18, rng.choice([0, rng.randrange(7)]), 4)] + [(SCRATCH + 0x14 * k, FAKE_VTABLE, 4) for k in range(8)],
         virtuals={0x00: 1, 0x04: 1}, callees=SEND_CALLEES,
         exempt_blocks=(0x00605080, 0x00605084, 0x00605099, 0x006050a6, 0x006050aa, 0x006050be, 0x006050c2,
                        0x006050c6, 0x006050c8), eax_mask=0),
]
SPECS += [  # CLobbyProtocol::OpenPlayer: HasPlayer runs (ours), the insertAt and CPlayerIndex's open probed
    Spec("Lobby_CLobbyProtocol_OpenPlayer", 0x00608a80, "thiscall", [anything], presets=_protocol_index_state,
         virtuals=PROTOCOL_INDEX_VIRTUALS, virtual_effects={0x0c: _write_position}, new_fails=0.2,
         callees={**PROTOCOL_INDEX_CALLEES, **{
             0x0060a9d0: (2, "thiscall", "probe", None, lobby_stack_record),
             0x00606970: (3, "thiscall", "probe")}},
         exempt_blocks=(0x00608c2a,), eax_mask=0),  # the inlined resize's length clamp: the length was 0
]
SPECS += [  # CLobbyProtocol::AnswerPlayer: as OpenPlayer, CPlayerIndex's answer 0x606a10 probed
    Spec("Lobby_CLobbyProtocol_AnswerPlayer", 0x00608c90, "thiscall", [anything], presets=_protocol_index_state,
         virtuals=PROTOCOL_INDEX_VIRTUALS, virtual_effects={0x0c: _write_position}, new_fails=0.2,
         callees={**PROTOCOL_INDEX_CALLEES, 0x0060a9d0: (2, "thiscall", "probe", None, lobby_stack_record),
                  0x00606a10: (5, "thiscall", "probe")},
         exempt_blocks=(0x00608e3a,), eax_mask=0),  # the inlined resize's length clamp: the length was 0
]


# -- lobby-r16: the CLMGameStatus constructor (lobby_messages.cpp). The
# object at world 0, the text at STRING_OTHER (member_strings), the players
# vector at world 0x400 with 0..5 elements in scratch slot 6 (its index
# check 0x5f4610 and resizes run as S3.EXE code). Dead (exempt): the index
# checks' out-of-range paths (the loop index is always below the length;
# only a length of 2^31 or more would reach them, after 2^31 rounds).
def lobby_game_status_args(rng, pool, args):
    length = rng.choice([0, 1, 2, 3, 5])
    return LOBBY_STRING_ARGS(rng, pool, args) + [
        (0x400, FAKE_VTABLE, 4), (0x408, WORLD_BASE + SCRATCH + 6 * SCRATCH_SLOT_BYTES, 4),
        (0x40c, length + rng.randrange(3), 4), (0x410, length, 4), (0x414, length, 4)]


LOBBY_GAME_STATUS_DEAD = (
    0x5ec352, 0x5ec356, 0x5ec36b, 0x5ec378, 0x5ec37c, 0x5ec390, 0x5ec394, 0x5ec398,
    0x5ec3c3, 0x5ec3c7, 0x5ec3dc, 0x5ec3e9, 0x5ec3fd, 0x5ec401, 0x5ec405,
    0x5ec432, 0x5ec436, 0x5ec450, 0x5ec45c, 0x5ec461, 0x5ec464, 0x5ec474, 0x5ec478, 0x5ec47c, 0x5ec480,
    0x5ec4ac, 0x5ec4b0, 0x5ec4ca, 0x5ec4d6, 0x5ec4db, 0x5ec4de, 0x5ec4ea, 0x5ec4ee, 0x5ec4f2, 0x5ec4f6,
    0x5ec39a, 0x5ec407, 0x5ec482, 0x5ec4f8,
)

SPECS += [
    Spec("Lobby_CLMGameStatus_Construct", 0x005ec280, "thiscall",
         [anything, LOBBY_TEXT_A, one_of(WORLD_BASE + 0x400), anything, anything, anything],
         presets=lobby_game_status_args, new_fails=0.1, exempt_blocks=LOBBY_GAME_STATUS_DEAD),
]


# -- lobby-r16: CUDPSession::AddSender (lobby_udp_senders.cpp). The session
# at world 0, its sender list at +0x2c (FAKE_VTABLE; slot 3, the find,
# probed: the key and index recorded by contents, the effect writes the
# index (a found exact lookup: a valid one) and returns found or not); its
# block in scratch slot 1; the address at world 0x400 (host name by
# string_fields). The copy constructor 0x5ecd50, the resize 0x437fe0 and
# ThrowOutOfMemory run as S3.EXE code.
def lobby_senders_state(rng, pool, args):
    capacity = rng.randrange(7)
    length = rng.randint(0, capacity)
    data = WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES if capacity or rng.random() < 0.5 else 0
    fields = [(0x2c, FAKE_VTABLE, 4), (0x34, data, 4), (0x38, capacity, 4), (0x3c, length, 4),
              (0x40, length, 4), (0x44, rng.choice([0, 1, 2, 3]), 4)]
    host, _ = string_fields(rng, 0x400 + 0x14, SCRATCH + 2 * SCRATCH_SLOT_BYTES)
    return fields + host


def lobby_senders_find(machine, ecx, args, h):
    found = 1 if h % 3 == 0 else 0
    index = ((h >> 8) % 11 - 2) if h % 5 else (h >> 3)
    if found and args[1] == 0:
        length = int.from_bytes(machine.guest_read(ecx + 0x14, 4), "little")
        index = (h >> 8) % length
    machine.guest_write(args[2], (index & 0xFFFFFFFF).to_bytes(4, "little"))
    return found


SPECS += [
    Spec("Lobby_CUDPSession_AddSender", 0x005ee8a0, "thiscall", [one_of(WORLD_BASE + 0x400)],
         presets=lobby_senders_state, globals=null_string_count, new_fails=0.1,
         virtuals={0x0c: (3, {0: 4, 2: 4}, {"effect_eax": True})}, virtual_effects={0x0c: lobby_senders_find}),
]


# -- lobby-r16: the list readers GetImageList 0x5ec000 / GetTextList 0x5ea0f0
# (lobby_message_readers.cpp). The message at world 0 (its block as
# lobby_field_world's): the header (size = used, sometimes one less), for
# the text list a first text, then n (-1..4, sometimes huge) and n records
# (image: two dwords and a text; texts 0..9 bytes), sometimes cut short
# (the readers' checks throw); the result at PROTOCOL_RESULT. All callees
# run as S3.EXE code. Dead (exempt): the inlined _Tidy(true)'s "decrement
# a shared count" paths after erase(0, npos) (the erase leaves an unshared
# buffer: 0x5ec0e0/0x5ec0e4, 0x5ec190/0x5ec194, 0x5ea181/0x5ea185) and the
# inlined erase's _Grow(0) returning true (0x5ea21e; it never does for 0).
def lobby_list_message(images):
    def preset(rng, pool, args):
        body = list(rng.getrandbits(32).to_bytes(4, "little"))  # a first field the readers skip
        if not images:
            body += [rng.randint(1, 255) for _ in range(rng.randrange(10))] + [0]
        count = rng.choice([-1, 0, 1, 2, 3, 4, rng.getrandbits(32)])
        body += list((count & 0xFFFFFFFF).to_bytes(4, "little"))
        for _ in range(max(0, min(count if count < 0x80000000 else 0, 4))):
            if images:
                body += list(rng.getrandbits(64).to_bytes(8, "little"))
            body += [rng.randint(1, 255) for _ in range(rng.randrange(10))] + [0]
        if rng.random() < 0.1 and body:
            body = body[:rng.randrange(len(body))]
        used = 4 + len(body)
        size = used if rng.random() < 0.9 else used - 1
        fields = [(8, WORLD_BASE + BLOCK_DATA, 4), (0xc, (used + 15) & ~15, 4), (0x10, used, 4),
                  (BLOCK_DATA, rng.randrange(256), 1), (BLOCK_DATA + 1, 0, 1), (BLOCK_DATA + 2, size, 2)]
        fields += [(BLOCK_DATA + 4 + k, b, 1) for k, b in enumerate(body)]
        return fields
    return preset


SPECS += [
    Spec("Lobby_CLMImageList_GetImageList", 0x005ec000, "thiscall", [LOBBY_FIELD_RESULT],
         presets=lobby_list_message(True), globals=null_string_count, new_fails=0.05,
         exempt_blocks=(0x5ec0e0, 0x5ec0e4, 0x5ec190, 0x5ec194)),
    Spec("Lobby_CLMTextList_GetTextList", 0x005ea0f0, "thiscall", [LOBBY_FIELD_RESULT],
         presets=lobby_list_message(False), globals=null_string_count, new_fails=0.05,
         exempt_blocks=(0x5ea181, 0x5ea185, 0x5ea21e)),
]


# -- wip/net-r16: DirkPlayer's chat line, typed keys and SendSetup
# (net_player_setup_chat.cpp). The setup at world 0: its 16-bit chat line
# at +0x28 (block at world 0x1000, sometimes 100 characters or more), the
# key vector at +0x38 (fake vtable, block at world 0x2000), attached byte
# +0xc (read by the folded getter 0x5ff4d0, run as code); results at world
# 0x400. The 16-bit string and vector members run as code.
def nps_line(rng, pool, args):
    fields, _ = wstring_fields(rng, 0x28, 0x1000, overlong=True)
    if rng.random() < 0.25:  # a line at the 100-character limit
        length = rng.choice([99, 100, 101, 102])
        fields = [f for f in fields if not (0x1000 <= f[0] < 0x1400) and f[0] not in (0x2c, 0x30, 0x34)]
        fields += [(0x1001, rng.choice([0, 0, 1, 0xff]), 1)]
        fields += [(0x1002 + 2 * i, rng.randint(1, 0xffff), 2) for i in range(length)]
        fields += [(0x1002 + 2 * length, 0, 2), (0x2c, WORLD_BASE + 0x1002, 4), (0x30, length, 4),
                   (0x34, length + rng.randrange(4), 4)]
    return fields


def nps_keys(rng, pool, args):
    capacity = rng.choice([0, 0, 1, 4, rng.randrange(1, 17)])
    filled = rng.randrange(capacity + 1) if capacity else 0
    return [(0x38, FAKE_VTABLE, 4), (0x40, WORLD_BASE + 0x2000 if capacity else 0, 4), (0x44, capacity, 4),
            (0x48, filled, 4), (0x4c, filled if rng.random() < 0.85 else rng.randrange(20), 4),
            (0x50, rng.randrange(8), 4)] + [(0x2000 + 2 * i, rng.getrandbits(16), 2) for i in range(capacity)]


def nps_world(rng, pool, args):
    return nps_line(rng, pool, args) + nps_keys(rng, pool, args) + [(0xc, rng.choice([0, 0, 1, rng.randrange(256)]), 1)]


def nps_key(rng, pool):
    high = 0 if rng.random() < 0.5 else rng.getrandbits(32) & 0xFFFF0000
    return high | rng.choice([0, 8, 8, rng.randrange(0x20, 0x80), rng.getrandbits(16)])


NPS_SEND_CALLEES = {
    0x005c0f70: (0, "thiscall", "probe"),   # DirectX::CPlayer::GetDirectPlayVersion
    0x0049ca80: (8, "thiscall", "this"),    # CLMPlayerdata(8 values)
    0x006021b0: (0, "thiscall", "probe"),   # CLMGeneric::GetSize
    0x00602580: (0, "thiscall", "probe"),   # CLMGeneric::GetData
    0x00618250: (0, "thiscall", "probe"),   # Folded_GetMember4
    0x005c0f50: (3, "thiscall", "probe"),   # DirectX::CPlayer::SetPlayerData
    0x00602190: (0, "thiscall", "probe"),   # ~CLMGeneric
}

SPECS += [
    # Dead (exempt): npos (0xffffffff) below the length 0x49f64f, and the
    # inlined assign's self-assignment branch 0x49f655..0x49f6a4 (the result
    # is never the line itself).
    Spec("DirkPlayer_ChatLine", 0x0049f620, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=nps_line,
         globals=wstring_null_count,
         exempt_blocks=(0x0049f64f, 0x0049f655, 0x0049f65b, 0x0049f660, 0x0049f670, 0x0049f672, 0x0049f676,
                        0x0049f69c, 0x0049f6a4)),
    Spec("WString_PlusChar", 0x004a1240, "cdecl",
         [one_of(WORLD_BASE + 0x400), one_of(WORLD_BASE + 0x28), nps_key], presets=nps_line,
         globals=wstring_null_count,
         # Dead (exempt): _Xlen 0x4a129a (a length of 0xfffffffe or more) and
         # the EH unwind funclets 0x4a1324 / 0x4a1330 (nothing throws).
         exempt_blocks=(0x004a129a, 0x004a1324, 0x004a1330)),
    # EAX: left over, no caller reads it (0x47130d, 0x48d829 jump to code that sets it).
    # Dead (exempt), in the inlined assign of the last 100 characters: the
    # temporary substring is a fresh non-empty buffer (share count 0), so
    # npos below its length 0x49f8e4, self-assignment 0x49f8ee, the static
    # empty buffer 0x49f912 / 0x49f92e, the copying branch 0x49f95c..0x49f969
    # and freeing the temporary 0x49f9a6 (it is shared) never run.
    Spec("DirkPlayer_TypeChatKey", 0x0049f750, "thiscall", [nps_key], presets=nps_world,
         globals=wstring_null_count, virtuals={0x04: 1}, eax_mask=0,
         exempt_blocks=(0x0049f8e4, 0x0049f8ee, 0x0049f912, 0x0049f92e, 0x0049f95c, 0x0049f964, 0x0049f969,
                        0x0049f9a6)),
    Spec("DirkPlayer_TakeTypedKeys", 0x0049f9d0, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=nps_keys,
         virtuals={0x00: 1, 0x04: 1}, new_fails=0.2),
    Spec("DirkPlayer_SendSetup", 0x0049fdf0, "thiscall", [],
         presets=lambda rng, pool, args: [(0, rng.choice([0, WORLD_BASE + 0x3000, WORLD_BASE + 0x3000]), 4),
                                          (0xc, rng.choice([0, 1, 1, rng.randrange(256)]), 1)],
         callees=NPS_SEND_CALLEES, eax_mask=0),
]


# -- wip/net-r16: CNetBounceThread (net_bounce_thread.cpp). The thread at
# world 0: the logic -> net queue at world 0x2000 (fake vtable: slot 0 the
# wait, 2 arguments), the net -> logic queue at 0x2040, the event file at
# 0x3000. MessageQueue::Pop is probed: its effect hands out the dwords at
# world 0x2100 (cursor at 0x2f00) and lowers the queue's count; ReadEvent
# hands out the replay events at world 0x2600 (0x40 bytes each, counter at
# 0x2f04, the mask at 0x2f08 marks missing ones); Push, WaitTime, WriteEvent
# and the constructor's callees are probed. DebugLog (a bare ret) runs.
def _nbt_pop(machine, ecx, args, h):
    count = int.from_bytes(machine.guest_read(WORLD_BASE + 0x2024, 4), "little")
    if count:
        machine.guest_write(WORLD_BASE + 0x2024, (count - 1).to_bytes(4, "little"))
    cursor = int.from_bytes(machine.guest_read(WORLD_BASE + 0x2f00, 4), "little")
    machine.guest_write(WORLD_BASE + 0x2f00, ((cursor + 4) & 0xFFFFFFFF).to_bytes(4, "little"))
    return WORLD_BASE + 0x2100 + (cursor & 0x1fc)


def _nbt_read_event(machine, ecx, args, h):
    nxt = int.from_bytes(machine.guest_read(WORLD_BASE + 0x2f04, 4), "little")
    missing = int.from_bytes(machine.guest_read(WORLD_BASE + 0x2f08, 4), "little")
    if nxt >= 12 or (missing >> nxt) & 1:
        return 0
    machine.guest_write(WORLD_BASE + 0x2f04, (nxt + 1).to_bytes(4, "little"))
    return WORLD_BASE + 0x2600 + 0x40 * nxt


NBT_CALLEES = {
    0x0040d0e0: (0, "thiscall", "probe"),                       # App::WaitTime
    0x00430980: (0, "thiscall", "probe", _nbt_pop),             # MessageQueue::Pop
    0x004309c0: (3, "thiscall", "probe"),                       # MessageQueue::Push
    0x00610960: (1, "thiscall", "throw"),                       # Win32::ThrowOutOfMemory
    0x0049ddf0: (1, "thiscall", "probe"),                       # CEventFile::WriteEvent
    0x0049de10: (0, "thiscall", "probe", _nbt_read_event),      # CEventFile::ReadEvent
    0x0049da20: (0, "thiscall", "this"),                        # CEventFile::CEventFile
    0x00431880: (0, "thiscall", "probe"),                       # GameSettings::String18
    0x0049db10: (2, "thiscall", "probe"),                       # CEventFile::Open
    0x0049dec0: (0, "thiscall", "probe"),                       # GetMemberDword70
}


def nbt_step_world(rng, pool, args):
    out = [(0x48, WORLD_BASE + 0x2000, 4), (0x4c, WORLD_BASE + 0x2040, 4), (0x54, WORLD_BASE + 0x3000, 4),
           (0x2000, FAKE_VTABLE, 4), (0x58, rng.choice([0, 1]), 1), (0x59, rng.choice([0, 0, 1, rng.randrange(256)]), 1),
           (0x5a, rng.choice([0, 1]), 1), (0x70, rng.randrange(12), 4), (0x2f00, 0, 4), (0x2f04, 0, 4),
           (0x2f08, rng.getrandbits(32) & rng.getrandbits(32), 4)]
    step = rng.getrandbits(32) if rng.random() < 0.12 else rng.randrange(1000)
    out += [(0x6c, step, 4), (0x60, (step + 2 + rng.randrange(4)) if rng.random() < 0.35 else rng.getrandbits(32), 4)]
    at = 0
    for _ in range(rng.randrange(10)):
        if at >= 0x60:
            break
        kind = rng.randrange(8)
        mtype = 0x21 if kind < 3 else 0x20 if kind < 5 else 6 if kind < 7 else rng.randrange(256)
        size = 4 + rng.randrange(37) if mtype == 0x21 else 8
        out += [(0x2100 + 4 * at, mtype, 1), (0x2101 + 4 * at, rng.randrange(256), 1), (0x2102 + 4 * at, size, 1),
                (0x2103 + 4 * at, rng.randrange(256), 1)]
        if mtype == 0x20:
            out.append((0x2104 + 4 * at, (step + rng.randrange(3)) if rng.random() < 0.5 else rng.randrange(2000), 4))
            at += 2
        elif mtype == 0x21:
            at += max(size >> 2, 1)
        else:
            at += 1
    out.append((0x2024, rng.randrange(at + 1) if rng.random() < 0.15 else at, 4))
    event_step = (step - 2 + rng.randrange(3)) & 0xFFFFFFFF
    for e in range(13):
        event_step = (event_step + rng.randrange(2)) & 0xFFFFFFFF
        out += [(0x2602 + 0x40 * e, 12 + rng.randrange(45), 1),
                (0x2606 + 0x40 * e, rng.getrandbits(32) if rng.random() < 0.1 else event_step, 4)]
    out.append((0x5c, 0 if rng.random() < 0.25 else WORLD_BASE + 0x2600 + 0x40 * 12, 4))
    return out


def nbt_construct_globals(rng, pool, args):
    return [(0x007a8009, rng.choice([0, 1]), 1), (0x007a800a, rng.choice([0, 0, 1]), 1),
            (0x007a800b, rng.choice([0, 1, rng.randrange(256)]), 1)]


SPECS += [
    # EAX: left over; CGameThread::Main ignores it.
    Spec("CNetBounceThread_Step", 0x0046f6f0, "thiscall", [], presets=nbt_step_world, virtuals={0x00: 2},
         callees=NBT_CALLEES, new_fails=0.05, eax_mask=0),
    Spec("CNetBounceThread_Construct", 0x0046f4e0, "thiscall", [], globals=nbt_construct_globals,
         callees=NBT_CALLEES, new_fails=0.2, new_fails_size=(0x14, 0x18, 0x80)),
]


# -- wip/net-r16: CNetThread::SetTimesFromPing (net_thread_timing.cpp): the
# thread at world 0, the ping +0x37c near the clamps' and the steps'
# rounding edges. EAX: left over (no caller reads it).
def ntt_ping(rng, pool, args):
    edges = [0, 1, 99, 100, 101, 200, 208, 209, 214, 215, 1428, 1429, 2708, 2709, 2800, 2801, 0xFFFFFFFF, 0x80000000]
    roll = rng.randrange(4)
    if roll == 0:
        ping = rng.choice(edges)
    elif roll == 1:
        ping = rng.getrandbits(32)
    elif roll == 2:
        ping = max(0, (68 * rng.randrange(8, 104)) * 10 // rng.choice([25, 24]) + rng.randrange(-1, 2))
    else:
        ping = rng.randrange(3000)
    return [(0x37c, ping, 4)]


SPECS += [
    Spec("CNetThread_SetTimesFromPing", 0x0046f100, "thiscall", [], presets=ntt_ping, eax_mask=0),
]


# -- wip/net-r16: CNetSession::OpenGame (net_session_open.cpp). The session
# at world 0 (+0xc the interface version), the name and password strings at
# world 0x2000 / 0x2010 (buffers at 0x2100 / 0x2140 or none), a running
# session at 0x2200 or none. The callees are probed: DPGetCaps writes random
# capability flags, GetInstance returns a GUID at world 0x2300, Open's
# session description (on the stack) is recorded by its contents.
def _nso_caps(machine, ecx, args, h):
    machine.guest_write(args[0] + 4, (0x40 if h & 1 else (h >> 8) & 0xFFFFFFFF).to_bytes(4, "little"))


def _nso_desc(machine, ecx, args):
    return (machine.guest_read(args[0], 0x50), args[1])


NSO_CALLEES = {
    0x005c0a20: (2, "thiscall", "probe", _nso_caps, lambda m, ecx, a: (_stack_or(a[0]), a[1])),  # DPGetCaps
    0x00435ac0: (0, "thiscall", "probe"),                                    # GameSettings::HumanPlayerCount
    0x00437450: (0, "thiscall", "probe"),                                    # GameSettings::RandomRaceAmazons
    0x005bb200: (0, "thiscall", lambda h: WORLD_BASE + 0x2300),              # CRunningSession::GetInstance
    0x005bb840: (2, "thiscall", "probe", None, _nso_desc),                   # CGameNetSession::Open
}


def nso_world(rng, pool, args):
    out = [(0xc, rng.randrange(2, 7), 4)]
    for at, buffer in ((0x2000, 0x2100), (0x2010, 0x2140)):
        out.append((at + 4, 0 if rng.random() < 0.3 else WORLD_BASE + buffer, 4))
    return out


SPECS += [
    Spec("CNetSession_OpenGame", 0x0046ff80, "thiscall",
         [one_of(0, WORLD_BASE + 0x2200), one_of(WORLD_BASE + 0x2000), one_of(WORLD_BASE + 0x2010),
          lambda rng, pool: rng.choice([0, 1, rng.getrandbits(32)])],
         presets=nso_world, callees=NSO_CALLEES),
]


# -- wip/net-r16: Menus::CNetThread::OpenConnection / SelectSession
# (menu_net_thread_requests.cpp). The thread at world 0 (+0x44 the shared
# data at world 0x2000, +0x48 a session), the shared data's session list
# (+0x34) with its block at world 0x2400, the pointer vector (+0x50) with
# its block at 0x2700 pointing at fake-vtable objects at 0x2800. The
# argument by value: 16 / 24 random dwords. Every callee is probed (a stack
# argument recorded by its 0x40 bytes).
def _mnr_stack_bytes(machine, ecx, args):
    return tuple(("stack", machine.guest_read(a, 0x40)) if 0x00200000 <= a < 0x00300000 else a for a in args)


MNR_CALLEES = {
    0x00468270: (1, "thiscall", "probe"),                         # CMenuSharedData::BeginNetOperation
    0x004682a0: (1, "thiscall", "probe"),                         # CMenuSharedData::EndNetOperation
    0x004672d0: (0, "thiscall", "probe"),                         # CMenuSharedData::GetLock
    0x0060da00: (1, "thiscall", "probe"),                         # Win32::CLock::CLock
    0x0060da20: (0, "thiscall", "probe"),                         # Win32::CLock::~CLock
    0x005bb810: (1, "thiscall", "probe", None, _mnr_stack_bytes),  # CGameNetSession::Connect
    0x005ba7b0: (0, "thiscall", "probe"),                         # ~CConnectionShortcut
    0x004639c0: (1, "thiscall", "probe"),                         # CRunningSession destructor
    0x00401b60: (0, "thiscall", "probe"),                         # std::string::~string
    0x00401d60: (3, "thiscall", "probe", None, lambda m, ecx, a: (_stack_or(a[0]), a[1], a[2])),  # assign
    0x004020a0: (0, "thiscall", "probe"),                         # std::string::_Split
    0x00401f80: (2, "thiscall", "probe"),                         # std::string::_Grow
    0x00401f60: (1, "thiscall", "probe"),                         # std::string::_Eos
    0x00402170: (1, "thiscall", "probe"),                         # std::string::_Tidy
    0x0061e860: (3, "cdecl", "probe"),                            # memmove
}


def mnr_world(rng, pool, args):
    out = [(0x44, WORLD_BASE + 0x2000, 4), (0x48, rng.getrandbits(32), 4),
           (0x2034 + 8, WORLD_BASE + 0x2400, 4),
           (0x2034 + 0x10, (rng.randrange(-3, 0) if rng.random() < 0.12 else rng.randrange(7)) & 0xFFFFFFFF, 4),
           (0x2050 + 8, WORLD_BASE + 0x2700, 4),
           (0x2050 + 0x10, (rng.randrange(-3, 0) if rng.random() < 0.12 else rng.randrange(9)) & 0xFFFFFFFF, 4),
           (0x2050 + 0x14, rng.randrange(9), 4)]
    for i in range(8):
        if rng.random() < 0.25:
            out.append((0x2700 + 4 * i, 0, 4))
        else:
            out += [(0x2700 + 4 * i, WORLD_BASE + 0x2800 + 8 * i, 4), (0x2800 + 8 * i, FAKE_VTABLE, 4)]
    return out


SPECS += [
    Spec("MenuCNetThread_OpenConnection", 0x004602d0, "thiscall", [anything] * 16, presets=mnr_world,
         virtuals={0x00: 1}, callees=MNR_CALLEES, eax_mask=0),
    Spec("MenuCNetThread_SelectSession", 0x00460420, "thiscall", [anything] * 24, presets=mnr_world,
         virtuals={0x00: 1}, callees=MNR_CALLEES, eax_mask=0),
]

# neta-r17: Menu_FtpResponseText (menu_net_thread_lists.cpp): the FTP
# transfer object at world 0, its string at +0x94; the result at
# STRING_RESULT or the string itself (as CGroup::GetName). Dead: the npos
# clamp (0x46541f); on the self path the string was just emptied, so no
# out-of-range throw (0x465430) and nothing to erase (0x46544b, 0x465472).
SPECS += [
    Spec("Menu_FtpResponseText", 0x004653f0, "thiscall",
         [one_of(STRING_RESULT_PTR, STRING_RESULT_PTR, WORLD_BASE + 0x94)],
         presets=member_strings((0x94,)), globals=null_string_count,
         exempt_blocks=(0x0046541f, 0x00465430, 0x0046544b, 0x00465472)),
]

# -- session-r17: the lobby protocol's constructors, CLobbyProtocol's
# destructor, CPlayerIndex open / answer (net/protocol_lifetime.cpp). The
# object at world 0 (CObject's constructor and destructor, the base class's,
# run); member constructors, the CPlayerProtocol
# constructor (returns this, or null in one case in four), Open / Answer and
# ThrowOutOfMemory (returns as a probe) probed (the vectors' and the
# dictionaries' own constructors and destructors run); timeGetTime is an API probe.
LIFETIME_CALLEES = {
    0x00601370: (2, "thiscall", "probe"),   # CLMMessageBlock(a, b)
    0x00603ef0: (0, "thiscall", "probe"),   # Lobby_ResetRecord_603ef0
    0x00604420: (0, "thiscall", "probe"),   # CPlayerProtocol::Open
    0x006045c0: (2, "thiscall", "probe"),   # CPlayerProtocol::Answer
    0x00610960: (1, "thiscall", "probe"),   # Win32::ThrowOutOfMemory (fastcall text, file; line)
    0x00603f20: (4, "thiscall", "probe", lambda m, ecx, a, h: 0 if h & 3 == 0 else ecx),  # CPlayerProtocol(..)
    0x0060a1d0: (1, "thiscall", "probe"),   # WCValOrderedVector<CLMGeneric>::bare_resize
    0x0060bd80: (0, "thiscall", "probe"),   # WCSkipNonTempBase::clear
    0x00429a00: (1, "thiscall", "probe"),   # watcom::PtrVector::resize
    0x00458590: (0, "thiscall", "probe"),   # ~WCBareVectorBase<unsigned int>
    0x006014b0: (0, "thiscall", "probe"),   # ~CLMMessageBlock
}


def _player_protocol_state(rng, pool, args):
    """~CPlayerProtocol: the dictionaries' counts, the queue's 0..4 filled
    messages (fake vtables) or no block, the id lists' blocks or none."""
    out = [(off, rng.choice([0, rng.getrandbits(32)]), 4) for off in (0x94, 0x134, 0x218)]
    data = rng.choice([0, WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH])
    out += [(0xc, data, 4), (0x14, rng.randrange(5), 4)]
    out += [(SCRATCH + 0x14 * k, FAKE_VTABLE, 4) for k in range(5)]
    return out + [(off + 8, rng.choice([0, WORLD_BASE + SCRATCH + 0x100]), 4) for off in (0x140, 0x15c, 0x178)]


def _index_entry_state(rng, pool, args):
    return [(0x8, rng.choice([0, 0, WORLD_BASE + 0x400]), 4)]


def _lobby_dtor_state(rng, pool, args):
    data = 0 if rng.random() < 0.15 else WORLD_BASE + SCRATCH
    filled = rng.choice([0, rng.randrange(7), rng.randrange(7), 0x80000000 | rng.getrandbits(31)])
    if data == 0:
        filled = rng.choice([0, 0xFFFFFFFF, 0xFFFFFFFE])
    return [(0x28, data, 4), (0x30, filled, 4)] + [(SCRATCH + 12 * k, FAKE_VTABLE, 4) for k in range(8)]


SPECS += [
    Spec("Lobby_CPlayerProtocol_Construct", 0x00603f20, "thiscall", [anything] * 4,
         callees={k: v for k, v in LIFETIME_CALLEES.items() if k != 0x00603f20}),
    # The skip lists' counts random: the empty error hook 0x59f200 runs as code.
    Spec("Lobby_CPlayerProtocol_Destroy", 0x00604120, "thiscall", [],
         callees={k: v for k, v in LIFETIME_CALLEES.items() if k != 0x00458590},  # (the id lists' destructor runs)
         presets=_player_protocol_state, virtuals={0x00: 1}, eax_mask=0),
    Spec("Lobby_CPlayerIndex_Open", 0x00606970, "thiscall", [anything] * 3, presets=_index_entry_state,
         new_fails=0.2, callees=LIFETIME_CALLEES, eax_mask=0),
    Spec("Lobby_CPlayerIndex_Answer", 0x00606a10, "thiscall", [anything] * 5, presets=_index_entry_state,
         new_fails=0.2, callees=LIFETIME_CALLEES, eax_mask=0),
    Spec("Lobby_CLobbyProtocol_Construct", 0x00606e00, "thiscall", [anything] * 3, new_fails=0.2,
         callees=LIFETIME_CALLEES),
    # Dead (exempt): the bare base's destructor with a block (the inlined
    # clear has just set it to null).
    Spec("Lobby_CLobbyProtocol_Destroy", 0x00606ef0, "thiscall", [], presets=_lobby_dtor_state,
         virtuals={0x00: 1}, callees=LIFETIME_CALLEES,
         exempt_blocks=(0x00606f8f, 0x00606f9f, 0x00606fa1, 0x00606fb9), eax_mask=0),
]
SPECS += [
    # CLMMessageBlock::GetSize: the CMemoryBlock at +4 (its used size at +0x10).
    Spec("Lobby_CLMMessageBlock_GetSize", 0x00601550, "thiscall", [],
         presets=lambda rng, pool, args: [(0x10, rng.choice([rng.randrange(0x10010), 0xFFFF, 0x10000,
                                                             rng.getrandbits(32)]), 4)],
         exempt_blocks=(0x60172a, 0x601732, 0x601736, 0x60173c, 0x601745)),  # dead: the string cleanup after the noreturn ThrowDataError
]
# CPlayerProtocol::Close (session-r17, protocol_player_state.cpp): Open's
# message vector; state 3 or 4 mostly; CLMCloseConnection probed.
CLOSE_CALLEES = dict(OPEN_CALLEES)
CLOSE_CALLEES.update({0x00603b40: (0, "thiscall", "this")})               # CLMCloseConnection()
SPECS += [
    Spec("Lobby_CPlayerProtocol_Close", 0x00604790, "thiscall", [],
         presets=lambda rng, pool, args: _open_state(rng, pool, args) + [(0x278, rng.choice([3, 4, 3, 4, rng.randrange(9)]), 4)],
         callees=CLOSE_CALLEES,
         # Dead (exempt): as Open's (a negative index; the shift loop), and
         # the assertion (the state is 3 or 4 there).
         exempt_blocks=(0x006047ef, 0x006048a4, 0x006048af, 0x006048c6, 0x00604957)),
]
SPECS += [
    # CLobbyProtocol::AdjustPlayerTimeout (session-r17): HasPlayer (AL 0 in
    # one case in four), GetPlayer and AdjustConnectionTimeout probed.
    Spec("Lobby_CLobbyProtocol_AdjustPlayerTimeout", 0x006091c0, "thiscall", [anything, anything],
         callees={0x00608ee0: (1, "thiscall", "probe", lambda m, ecx, a, h: (h & ~0xFF) if h & 3 == 0 else h | 1),
                  0x00609010: (1, "thiscall", "probe"),
                  0x00606580: (1, "thiscall", "probe")},
         exempt_blocks=(0x60939a, 0x6093a2, 0x6093a6, 0x6093ac, 0x6093b5), eax_mask=0),  # dead: the string cleanup after the noreturn ThrowDataError
]


# CLobbyProtocol::AcknowledgeMessageIds (session-r17): the message's ids
# (0x603580) probed: it writes a uint vector into its result (ids in
# scratch, lengths up to the capacity 0..6) and returns it; the vector code
# runs; GetPlayer and the protocol's 0x6051d0 probed.
def _ack_ids_vector(m, ecx, a, h):
    capacity = h % 7
    data = 0 if (h >> 8) % 8 == 0 else WORLD_BASE + SCRATCH
    filled = (h >> 12) % (capacity + 1)
    length = (h >> 16) % (capacity + 1)
    grow = (h >> 20) % 6
    if data == 0:  # a vector without block holds nothing
        capacity = filled = length = 0
    m.guest_write(a[0], b"".join(v.to_bytes(4, "little") for v in
                                 (FAKE_VTABLE, 0, data, capacity, filled, length, grow)))
    return a[0]


SPECS += [
    Spec("Lobby_CLobbyProtocol_AcknowledgeMessageIds", 0x00609420, "thiscall", [anything, anything],
         virtuals={0x04: 1}, new_fails=0.05,
         callees={0x00603580: (1, "thiscall", "probe", _ack_ids_vector, lambda m, ecx, a: (ecx, _stack_or(a[0]))),
                  0x00609010: (1, "thiscall", "probe"),
                  0x006051d0: (1, "thiscall", "probe")},
         # Dead (exempt): 0x609494, a nonzero length after resize(0) (the
         # local was just constructed, length 0); the inlined checked
         # index's out-of-range paths (the index runs below the re-read
         # length).
         exempt_blocks=(0x609494, 0x6094d8, 0x6094dc, 0x6094fb, 0x609509, 0x60950f, 0x609513, 0x609523, 0x609527,
                        0x60952b, 0x60952f, 0x609531), eax_mask=0),
]
SPECS += [
    # CPlayerProtocol::CheckIdle (session-r17): IsIdle probed (AL 0 in one
    # case in four); ThrowSyncError runs (the run ends at its throw).
    Spec("Lobby_CPlayerProtocol_CheckIdle", 0x00606310, "thiscall", [],
         callees={0x00606550: (0, "thiscall", "probe", lambda m, ecx, a, h: (h & ~0xFF) if h & 3 == 0 else h | 1)},
         exempt_blocks=(0x6064e1, 0x6064e9, 0x6064ed, 0x6064f3, 0x6064fc)),  # dead: the string cleanup after the noreturn ThrowSyncError
]
SPECS += [
    # CPlayerProtocol::ReceivedCloseConnection (session-r17): state 3 or 5
    # mostly (else the check throws), the connection at world 0x600 (fake
    # vtable, slot 5), CheckIdle probed.
    Spec("Lobby_CPlayerProtocol_ReceivedCloseConnection", 0x00606050, "thiscall", [],
         presets=lambda rng, pool, args: [(0x278, rng.choice([3, 5, 3, 5, rng.randrange(9)]), 4),
                                          (0x284, WORLD_BASE + 0x600, 4), (0x600, FAKE_VTABLE, 4)],
         virtuals={0x14: 3}, callees={0x00606310: (0, "thiscall", "probe")},
         exempt_blocks=(0x606230, 0x60623a, 0x60623e, 0x606244, 0x60624d)),  # dead: the string cleanup after the noreturn ThrowDataError
]

# netb-r17: CNetSession's constructor and CloseSession (net/net_session_lifetime.cpp).
SPECS += [
    # ignore_bytes: the two strings' allocator bytes come from an
    # uninitialized byte of the original's frame (ours: 0).
    # The dictionary's base constructor clears +4 as the real one does (ours
    # has its base class's part inlined).
    Spec("CNetSession_Construct", 0x0046f9c0, "thiscall", [],
         callees={0x0060b9f0: (3, "thiscall", "probe", lambda m, ecx, a, h: m.guest_write(ecx + 4, bytes(4)))},
         ignore_bytes=(0x108, 0x118)),
    Spec("CNetSession_CloseSession", 0x00470170, "thiscall", [],
         callees={0x005b6c20: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
                  0x00433810: net_probe(), 0x0060bd80: net_probe(), 0x005bb950: net_probe()},
         # the catch (CDirectPlayException* e) block (delete e): the emulator throws no C++ exceptions; the
         # in-process test NetSessionLifetime_MatchOriginal throws in DPClose (a game CDirectPlayException*
         # and another exception). (Read as an unwind funclet until 2026-12-10, so ours had no catch.)
         exempt_blocks=(0x00470234, 0x0047023b, 0x00470241), eax_mask=0),
]


def nsp_world(rng, pool, args):
    # +0xfc: the record GetPlayer returns in some cases (0x5a5a0000);
    # +0x100 (closed) zero half of the time.
    out = [(0xfc, 0x5a5a0000 if rng.random() < 0.7 else rng.getrandbits(32), 4)]
    if rng.random() < 0.5:
        out.append((0x100, 0, 1))
    return out


# netb-r17: CNetSession::OnDeletePlayer (net/net_session_players.cpp).
SPECS += [
    Spec("CNetSession_OnDeletePlayer", 0x00470980, "thiscall", [one_of(WORLD_BASE + 0x2000)], presets=nsp_world,
         callees={0x00434ec0: (1, "thiscall", "probe", lambda m, ecx, args, h: 0xFFFFFFFF if h & 1 else h % 20),
                  0x005bd080: (1, "thiscall", "probe", lambda m, ecx, args, h: 0x5a5a0000 if h & 1 else h),
                  0x00435590: (1, "thiscall", "probe"),
                  0x00434a00: (2, "thiscall", "probe"),
                  0x005bcad0: (1, "thiscall", "probe"),
                  0x0060bab0: (1, "thiscall", "probe", lambda m, ecx, args, h: 0 if h & 1 else h),
                  0x0060be20: (1, "thiscall", "probe")}),
]


def nslp_world(rng, pool, args):
    # The three strings (+0x108, +0x118 and the name at +0x3000): a short
    # text at +0x3100 + 0x40 * i or a null buffer; +0x4d: the lobby flag.
    out = [(0x4d, rng.choice([0, 0, 1, rng.randrange(256)]), 1)]
    for i, at in enumerate((0x108, 0x118, 0x3000)):
        if rng.random() < 0.2:
            out.append((at + 4, 0, 4))
        else:
            text = bytes(rng.randrange(0x20, 0x7f) for _ in range(rng.randrange(0x30)))
            out.append((at + 4, WORLD_BASE + 0x3100 + 0x40 * i, 4))
            out += [(0x3100 + 0x40 * i + k, c, 1) for k, c in enumerate(text + b"\0")]
    return out


# netb-r17: CNetSession::CreateLocalPlayer (net/net_session_local_player.cpp).
SPECS += [
    Spec("CNetSession_CreateLocalPlayer", 0x00470250, "thiscall", [one_of(WORLD_BASE + 0x3000), anything, anything],
         presets=nslp_world, new_fails=0.1,
         callees={0x0049ca80: net_probe(8), 0x00602190: net_probe(), 0x006021b0: net_probe(),
                  0x00602580: net_probe(), 0x00618250: net_probe(), 0x005bd270: (0, "thiscall", "this"),
                  0x00610960: (1, "thiscall", "throw"), 0x005c0ee0: net_probe(1), 0x005c12b0: (3, "thiscall", "probe", None,  # the DPNAME (on the stack) by contents
                               lambda m, ecx, args: (bytes(m.uc.mem_read(args[0], 16)).hex(), args[1], args[2])),
                  0x004318a0: net_probe(), 0x00433e50: net_probe(2)}),
]

# netb-r17: ~CNetSession (net/net_session_lifetime.cpp). Dead, as in
# DirectX_CDirectDrawDevice_Destroy: _Grow(0) false and the count decrement
# of the free after erase has split a shared buffer.
SPECS += [
    # ~CGameNetSession (the base class) runs, with empty lists; its callees
    # are probed.
    Spec("CNetSession_Destroy", 0x0046fad0, "thiscall", [],
         presets=lambda rng, pool, args: member_strings((0x108, 0x118))(rng, pool, args) + [(0x18, 0, 4), (0x34, 0, 4)],
         callees={0x0059f200: net_probe(), 0x0060bd80: net_probe(), 0x005bb790: net_probe(),
                  0x005ba7b0: net_probe(), 0x005c2030: net_probe(), 0x005c0870: net_probe()},
         exempt_blocks=(0x0046fba8, 0x0046fc3a, 0x0046fc5b), eax_mask=0),
]


def ntc_globals(rng, pool, args):
    # The -record / -play options (0x7a800a / 0x7a800b).
    return [(0x007a800a, rng.choice([0, 0, 1, 2]), 1), (0x007a800b, rng.choice([0, 0, 1, 2]), 1)]


# netb-r17: CNetThread::CNetThread (net/net_thread_construct.cpp).
SPECS += [
    Spec("CNetThread_Construct", 0x0046a0d0, "thiscall", [], globals=ntc_globals, new_fails=0.2, new_fails_size=(0x14, 0x18, 0x28, 0x80),
         # (CObject's constructor 0x610320 runs: the original calls it for the bases too)
         # The vectors' own constructors run.
         callees={0x0060b9f0: net_probe(3), 0x0049da20: (0, "thiscall", "this"),
                  0x00610960: (1, "thiscall", "throw"), 0x0046f100: net_probe()}),
]


def ntd_world(rng, pool, args):
    # ECX = the handle part (WORLD_BASE + 4; the object at WORLD_BASE). The request / announce /
    # acknowledge vectors: arrays at +0x2800 of 0..7 elements (some null)
    # with the fake vtable; the event file at +0x3b00 or null.
    out = no_thread_parts(rng, pool, args)
    for v, member in enumerate((0x160, 0x198, 0x1b4)):
        array = 0x2800 + 0x40 * v
        out += [(member + 8, WORLD_BASE + array, 4), (member + 0x14, rng.randrange(8), 4)]
        for k in range(8):
            obj = 0x3000 + 0x100 * v + 0x10 * k
            out.append((array + 4 * k, 0 if rng.random() < 0.25 else WORLD_BASE + obj, 4))
            out.append((obj, FAKE_VTABLE, 4))
    out.append((0x94, 0 if rng.random() < 0.3 else WORLD_BASE + 0x3b00, 4))
    out.append((0x3b00, FAKE_VTABLE, 4))
    return out


def ntd_value(machine, ecx, args, h):
    # The dictionary entry's vector copy: an array at +0x2a00 + 0x40 * (h % 4)
    # with 0..5 entries (pointers into the world or null).
    array = WORLD_BASE + 0x2a00 + 0x40 * (h % 4)
    entries = [0 if (h >> (8 + k)) & 3 == 0 else WORLD_BASE + 0x3800 + 0x10 * k for k in range(6)]
    machine.guest_write(array, struct.pack("<6I", *entries))
    machine.guest_write(args[0] + 8, struct.pack("<I", array))
    machine.guest_write(args[0] + 0x14, struct.pack("<I", (h >> 20) % 6))
    return args[0]


# netb-r17: CNetThread::~CNetThread (net/net_thread_destroy.cpp).
SPECS += [
    Spec("CNetThread_Destroy", 0x0046a3c0, "fastcall", [one_of(WORLD_BASE + 4), anything], presets=ntd_world, virtuals={0x00: 1},
         callees={0x00499df0: (0, "thiscall", lambda h: 0 if h % 3 == 0 else 1),
                  0x00472ef0: (1, "thiscall", "probe", ntd_value,
                               lambda m, ecx, args: ("stack",)),
                  0x0049d980: net_probe(), 0x00429a00: net_probe(1),
                  0x0060bd80: net_probe(), 0x0049d870: net_probe(),
                  0x0046db20: net_probe(1), 0x0060b560: net_probe(),
                  0x00463020: net_probe(), 0x0060bf20: net_probe()}, eax_mask=0),
]

# -- lobby-r17: CSocketAddress(const string& "host:port") (lobby_address_parse.cpp).
# The text a string at STRING_OTHER (random contents, sometimes shared with
# no buffer or over-long); the WinSock entries for htons / inet_addr set or
# missing (the wrappers' fallbacks; the entry returns INADDR_NONE in half
# the cases), the loader marked as tried (no LoadLibraryA). Dead: the
# separator string(1, ':') always has a buffer (0x5ecb0f), and _Grow(0)
# after erasing the whole host text never returns true (0x5eccc5).
def lobby_address_text_globals(rng, pool, args):
    return ([(0x007e8c28, 1, 1)] + null_string_count(rng, pool, args)
            + [(0x007e8c2c + 4 * 4, rng.choice([WINSOCK_ENTRY, WINSOCK_ENTRY, 0]), 4),
               (0x007e8c2c + 4 * 5, rng.choice([WINSOCK_ENTRY, WINSOCK_ENTRY, 0]), 4)])


SPECS += [
    Spec("Lobby_CSocketAddress_ConstructFromText", 0x005eca70, "thiscall", [one_of(STRING_OTHER_PTR)],
         presets=member_strings((), (0,)), globals=lobby_address_text_globals,
         callees={WINSOCK_ENTRY: (1, "stdcall", lambda h: 0xFFFFFFFF if h & 1 else (h >> 8) & 0xFFFFFFFF)},
         exempt_blocks=(0x005ecb0f, 0x005eccc5)),
]


# -- lobby-r17: CSocketAddress::GetText (lobby_address_text.cpp). The address
# at world 0 with a random host name (+0x14; empty ones take the inet_ntoa
# path); Resolve (0x5ed710) a probe; the WinSock entry inet_ntoa a callee
# that returns the text at STRING_TEXT or null, ntohs one recorded by the
# low 16 bits of its argument (the original passes the port in CX, the upper
# half of ECX is a leftover of earlier calls, which ntohs ignores); the result at
# STRING_RESULT, whose allocator byte comes from an uninitialized byte of
# the original's frame (ignored). Dead: 0x5ecf40, the inlined compare's
# path for a null text (the text is a constant).
NTOHS_ENTRY = WINSOCK_ENTRY + 0x10


def lobby_address_gettext_globals(rng, pool, args):
    return ([(0x007e8c2c + 4 * 6, rng.choice([NTOHS_ENTRY, NTOHS_ENTRY, 0]), 4),
             (0x007e8c2c + 4 * 7, rng.choice([WINSOCK_ENTRY, WINSOCK_ENTRY, 0]), 4)]
            + null_string_count(rng, pool, args))


SPECS += [
    Spec("Lobby_CSocketAddress_GetText", 0x005ecee0, "thiscall", [one_of(STRING_RESULT_PTR), between(0, 3)],
         presets=member_strings((0x14,)), globals=lobby_address_gettext_globals,
         callees={0x005ed710: (0, "thiscall", "probe"),
                  WINSOCK_ENTRY: (1, "stdcall", lambda h: WORLD_BASE + STRING_TEXT if h & 3 else 0),
                  NTOHS_ENTRY: (1, "stdcall", "probe", None, lambda machine, ecx, args: (args[0] & 0xFFFF,))},
         ignore_bytes=(STRING_RESULT,), exempt_blocks=(0x005ecf40,)),
]


# -- lobby-r17: ~CLobbyClient (lobby_client_destroy.cpp). The object at world
# 0: random strings at +0x6c / +0x80 / +0x90 / +0xa0, the three vectors
# empty (filled 0), the session (+4) null or an object with the fake vtable
# (slot 1, the deleting destructor, recorded); Logout a probe. Dead: the
# inlined releases of +0x80 / +0x6c after erase(0, npos) (its _Split leaves
# the buffer unshared or frozen) never just decrement a count.
def lobby_client_destroy_world(rng, pool, args):
    fields = member_strings((0x6c, 0x80, 0x90, 0xa0))(rng, pool, args)
    fields += [(0x18, 0, 4), (0x34, 0, 4), (0x50, 0, 4), (0x200, FAKE_VTABLE, 4),
               (4, rng.choice([0, WORLD_BASE + 0x200, WORLD_BASE + 0x200]), 4)]
    return fields


SPECS += [
    Spec("LobbyClient_CLobbyClient_Destroy", 0x005dca40, "thiscall", [], presets=lobby_client_destroy_world,
         globals=null_string_count, virtuals={0x04: 1}, callees={0x005dd380: (0, "thiscall", "probe")},
         exempt_blocks=(0x005dcb11, 0x005dcb15, 0x005dcb59, 0x005dcb5d), eax_mask=0),
]


# -- lobby-r17: CLobbyClient::SetTexts (lobby_client_texts.cpp): random
# strings at +0x6c / +0x80 / +0x90 and the source string at STRING_OTHER;
# each argument that string or one of the targets (self-assignment). EAX
# not compared (the caller ignores it). Dead: the inlined assigns' npos
# clamps (0x5dce70, 0x5dcf28, 0x5dcfe0).
LOBBY_CLIENT_TEXT_ARG = one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE + 0x6c,
                               WORLD_BASE + 0x80, WORLD_BASE + 0x90)

SPECS += [
    Spec("LobbyClient_CLobbyClient_SetTexts", 0x005dce50, "thiscall", [LOBBY_CLIENT_TEXT_ARG] * 3,
         presets=member_strings((0x6c, 0x80, 0x90), (0,)), globals=null_string_count, eax_mask=0,
         exempt_blocks=(0x005dce70, 0x005dcf28, 0x005dcfe0)),
]


# -- r20-part3: CNetSession::GetUsableConnections (net_session_connections.cpp).
# The session at world 0 (+4 the IDirectPlay4A or null, +0xc the interface
# version), its connection list (GetConnections' result, a probe) at world
# 0x100 with up to 8 shortcuts at 0x200 (the fake vtable; the provider GUID
# at +4: modem, serial, nearly one of them or random); the result at 0x140.
# The local list's members that copy elements are probes whose effects copy
# the vector header (Assign, CopyPart) or the GUID (operator=); DPGetCaps
# writes random flags. The local's constructor runs.
# (Dead blocks: see exempt_blocks.)
R20P3_GUID_MODEM = bytes.fromhex("60a7ea4468cbcf119c4e00a0c905425e")
R20P3_GUID_SERIAL = bytes.fromhex("60681d0fd988cf119c4e00a0c905425e")


def r20p3_connections_world(rng, pool, args):
    out = [(4, rng.choice([0, 0, rng.getrandbits(32)]), 4),
           (0xc, rng.choice([0, 2, 3, 3, 4, 5, 0xFFFFFFFF]), 4)]
    count = 0 if rng.random() < 0.1 else rng.randrange(9)
    out += [(0x108, 0 if rng.random() < 0.08 else WORLD_BASE + 0x200, 4), (0x10c, 8, 4), (0x110, count, 4),
            (0x114, count, 4)]
    for i in range(8):
        element = 0x200 + 0x40 * i
        out.append((element, FAKE_VTABLE, 4))
        roll = rng.randrange(4)
        if roll < 2:
            guid = bytearray(R20P3_GUID_MODEM if roll == 0 else R20P3_GUID_SERIAL)
            if rng.random() < 0.15:
                guid[rng.randrange(16)] ^= 1
            out += [(element + 4 + k, b, 1) for k, b in enumerate(guid)]
    return out


def _r20p3_copy_header(machine, ecx, args, h):
    source = machine.guest_read(args[0] + 8, 0x14)
    data, capacity, filled, length, grow = struct.unpack("<5I", source)
    machine.guest_write(ecx + 8, struct.pack("<5I", data, capacity, filled, length if data else 0, grow))
    return ecx


def _r20p3_assign_guid(machine, ecx, args, h):
    machine.guest_write(ecx + 4, machine.guest_read(args[0] + 4, 20))
    return ecx


def _r20p3_caps(machine, ecx, args, h):
    machine.guest_write(args[0] + 4, struct.pack("<I", 0x40 if h & 1 else (h >> 8) & 0xFFFFFFBF))


R20P3_CONNECTIONS_CALLEES = {
    0x005bbb00: (0, "thiscall", lambda h: WORLD_BASE + 0x100),                      # GetConnections
    0x004685b0: (1, "thiscall", "probe"),                                           # resize
    0x00472ad0: (1, "thiscall", "probe", _r20p3_copy_header),                       # Assign
    0x00473120: (1, "thiscall", "probe", _r20p3_copy_header,
                 lambda m, ecx, a: (_stack_or(a[0]),)),                              # CopyPart
    0x005ba9c0: (1, "thiscall", "probe", _r20p3_assign_guid),                       # operator=
    0x005c07f0: (0, "thiscall", "probe"),                                           # DPConnect
    0x005c2030: (0, "thiscall", "probe"),                                           # release
    0x005bb810: (1, "thiscall", "probe"),                                           # Connect
    0x005c0a20: (2, "thiscall", "probe", _r20p3_caps,
                 lambda m, ecx, a: (_stack_or(a[0]), a[1])),                         # DPGetCaps
}

SPECS += [
    Spec("CNetSession_GetUsableConnections", 0x0046fca0, "thiscall", [one_of(WORLD_BASE + 0x140)],
         presets=r20p3_connections_world, virtuals={0x00: 1}, callees=R20P3_CONNECTIONS_CALLEES,
         # Dead: the inlined removeAt's empty-vector branch (an element is
         # removed only at an index below the length).
         exempt_blocks=(0x0046fd7c, 0x0046fe72)),
]


# -- r20-part3: CNetThread::ReportSilentPlayers (net_thread_timeouts.cpp). The
# thread at world 0: +0xa4 / +0x30c flags, +0x9c the local index, now
# (+0x378) and the timeout (+0x308) with the per-player times (+0x268) and
# reports (+0x2b8) near the thresholds, 0..5 pending packets (+0x198, block
# at 0x1000). The id list (SortedPlayerIdsOfType1, a probe) gets 0..6 ids
# at 0x1100 (its destructor a probe); the local's constructor, resize,
# assign and the checked operator[] run. IsAcknowledged / the send time /
# Push are probes (Push recorded with the message's 8 bytes).
def r20p3_silent_world(rng, pool, args):
    now = rng.randrange(30000) if rng.random() < 0.25 else rng.getrandbits(32)
    timeout = rng.getrandbits(32) if rng.random() < 0.12 else 1000 + rng.randrange(8000)
    local = rng.randrange(20)
    out = [(0xa4, 0 if rng.random() < 0.15 else rng.randrange(1, 256), 1),
           (0x30c, 0 if rng.random() < 0.85 else 1, 1), (0x9c, local, 4), (0x378, now, 4), (0x308, timeout, 4)]
    for p in range(20):
        out.append((0x23d + p, 0 if rng.random() < 0.2 else rng.randrange(1, 4), 1))
        edge = (timeout + rng.randrange(3) - 1) & 0xFFFFFFFF
        out.append((0x268 + 4 * p, (now - edge if rng.random() < 0.33 else now - rng.randrange(2 * timeout + 2))
                    & 0xFFFFFFFF, 4))
        report = (0 if rng.random() < 0.33 else
                  (now - (timeout + rng.randrange(3) - 1)) if rng.random() < 0.5 else rng.getrandbits(32))
        out.append((0x2b8 + 4 * p, report & 0xFFFFFFFF, 4))
    out += [(0x198 + 8, WORLD_BASE + 0x1000, 4), (0x198 + 0x14, rng.randrange(6), 4)]
    out += [(0x1000 + 4 * k, WORLD_BASE + 0x1200 + 0x20 * k, 4) for k in range(8)]
    count = 0 if rng.random() < 0.1 else rng.randrange(1, 7)
    ids = [local if rng.random() < 0.17 else rng.randrange(20) for _ in range(8)]
    out += [(0x1100 + 4 * k, ids[k], 4) for k in range(8)]
    out += [(0x1180, count, 4), (0x1184, now, 4), (0x1188, timeout, 4)]
    return out


def _r20p3_player_ids(machine, ecx, args, h):
    count = struct.unpack("<I", machine.guest_read(WORLD_BASE + 0x1180, 4))[0]
    machine.guest_write(args[0] + 4, struct.pack("<6I", 0, WORLD_BASE + 0x1100 if count else 0, count, count,
                                                 count, 5))
    return args[0]


def _r20p3_push_record(machine, ecx, args):
    return (machine.guest_read(args[0], 8), args[1], args[2])


R20P3_SILENT_CALLEES = {
    0x00434cd0: (1, "thiscall", "probe", _r20p3_player_ids, lambda m, ecx, a: (_stack_or(a[0]),)),
    0x0049d8c0: (1, "thiscall", "probe"),                    # IsAcknowledged (AL)
    0x0049d8f0: (0, "thiscall", "probe",
                 lambda m, ecx, a, h: ((struct.unpack("<I", m.guest_read(WORLD_BASE + 0x1184, 4))[0]
                                        - struct.unpack("<I", m.guest_read(WORLD_BASE + 0x1188, 4))[0]
                                        - 10000 - (h % 3) + 1) if h & 1 else (h >> 16)) & 0xFFFFFFFF),
    0x004309c0: (3, "thiscall", "probe", None, _r20p3_push_record),  # MessageQueue::Push
}

SPECS += [
    Spec("CNetThread_ReportSilentPlayers", 0x0046de70, "thiscall", [], presets=r20p3_silent_world,
         callees=R20P3_SILENT_CALLEES, eax_mask=0,
         # Dead: the out-of-range paths of the three inlined operator[] copies
         # in the message part (the index is below the local's length, which
         # nothing in the loop changes).
         exempt_blocks=(0x0046e0be, 0x0046e0c2, 0x0046e0dc, 0x0046e0eb, 0x0046e0ef, 0x0046e108, 0x0046e10c,
                        0x0046e110, 0x0046e112, 0x0046e137, 0x0046e13b, 0x0046e155, 0x0046e164, 0x0046e168,
                        0x0046e181, 0x0046e185, 0x0046e189, 0x0046e18b, 0x0046e1cc, 0x0046e1d0, 0x0046e1ef,
                        0x0046e1fd, 0x0046e203, 0x0046e207, 0x0046e218, 0x0046e21c, 0x0046e220, 0x0046e224,
                        0x0046e226)),
]


# -- r20-part3: CNetThread::CorrectExecuteTo (net_thread_correct_execute.cpp).
# The thread at world 0, the message at world 0x80 (step near the keys).
# The dictionary iterator's members are probes that walk 0..8 planned
# entries (world 0x300: count, node bits; keys at 0x100, some entries
# without a node); the iterator keeps its position in its own +4. Each
# entry's value: a vector of 0..5 execute types (some null) at 0x1000.
# The vectors (+0x160, +0x17c with requests at 0x1500, +0x198, +0x1b4)
# have blocks at 0x1400.. / 0x1800..; their code (resize, insertAt, the
# steps' find, operator[], the destructors) runs.
def r20p3_correct_world(rng, pool, args):
    step = rng.getrandbits(32) if rng.random() < 0.12 else 100 + rng.randrange(100)
    out = [(0x88, rng.choice([0, 1]), 1), (0xa4, rng.choice([0, 0, 1, rng.randrange(256)]), 1),
           (0x9c, rng.randrange(20), 4), (0x84, step, 4)]
    for e in range(8):
        key = rng.getrandbits(32) if rng.random() < 0.12 else (step + rng.randrange(7) - 3) & 0xFFFFFFFF
        out += [(0x100 + 4 * e, key, 4), (0x140 + 4 * e, WORLD_BASE + 0x100 + 4 * e, 4),
                (0x380 + 4 * e, rng.randrange(6), 4)]
        for k in range(8):
            out.append((0x1000 + 0x20 * e + 4 * k, 0 if rng.random() < 0.25 else WORLD_BASE + 0x1200 + 0x10 * k, 4))
    out += [(0x300, rng.randrange(9), 4), (0x304, 0xFF if rng.random() < 0.5 else rng.getrandbits(32), 4)]
    for at, block, length, capacity in ((0x160, 0x1800, rng.randrange(4), rng.choice([16, 3])),
                                        (0x17c, 0x1400, rng.randrange(6), 8),
                                        (0x198, 0x1900, rng.randrange(5), 8), (0x1b4, 0x1a00, rng.randrange(5), 8)):
        out += [(at + 8, WORLD_BASE + block, 4), (at + 0xc, capacity, 4), (at + 0x10, length, 4),
                (at + 0x14, length, 4), (at + 0x18, rng.randrange(6), 4)]
    out += [(0x1400 + 4 * k, WORLD_BASE + 0x1500 + 0x10 * k, 4) for k in range(8)]
    return out


def _r20p3_u32(machine, address):
    return struct.unpack("<I", machine.guest_read(address, 4))[0]


def _r20p3_iter_increment(machine, ecx, args, h):
    position = _r20p3_u32(machine, ecx + 4)
    if position >= _r20p3_u32(machine, WORLD_BASE + 0x300):
        machine.guest_write(ecx + 0xc, struct.pack("<I", 0))
        return 0
    node = WORLD_BASE + 0x140 + 4 * position if (_r20p3_u32(machine, WORLD_BASE + 0x304) >> position) & 1 else 0
    machine.guest_write(ecx + 4, struct.pack("<I", position + 1))
    machine.guest_write(ecx + 0xc, struct.pack("<I", node))
    return position + 1


def _r20p3_iter_key(machine, ecx, args, h):
    return WORLD_BASE + 0x100 + 4 * (_r20p3_u32(machine, ecx + 4) - 1)


def _r20p3_iter_value(machine, ecx, args, h):
    entry = _r20p3_u32(machine, ecx + 4) - 1
    length = _r20p3_u32(machine, WORLD_BASE + 0x380 + 4 * entry)
    machine.guest_write(args[0] + 4, struct.pack("<6I", 0, WORLD_BASE + 0x1000 + 0x20 * entry, 8, length, length, 5))
    return args[0]


R20P3_CORRECT_CALLEES = {
    0x00499df0: (0, "thiscall", "probe", _r20p3_iter_increment),
    0x00473100: (0, "thiscall", "probe", _r20p3_iter_key),
    0x00472ef0: (1, "thiscall", "probe", _r20p3_iter_value, lambda m, ecx, a: (_stack_or(a[0]),)),
    0x0046db20: (1, "thiscall", "probe"),                                    # the execute type's deletion
    0x0046d370: (1, "thiscall", "probe", None, lambda m, ecx, a: (m.guest_read(a[0], 8),)),  # OnNetExecuteTo
    0x0060be20: (1, "thiscall", "probe", None, lambda m, ecx, a: (a[0], m.guest_read(a[0], 4))),  # base_remove
    0x0046c8d0: (2, "thiscall", "probe"),                                    # OnNetRequest
}

SPECS += [
    Spec("CNetThread_CorrectExecuteTo", 0x0046d820, "thiscall", [one_of(WORLD_BASE + 0x80)],
         presets=r20p3_correct_world, eax_mask=0, callees=R20P3_CORRECT_CALLEES,
         # Dead: the second key read without a node (the first read of the
         # same entry had one; value() doesn't move the iterator).
         exempt_blocks=(0x0046d999,)),
]


# -- r20-part3: CNetThread::UpdatePlayerPresence (net_thread_left_players.cpp).
# Dead: the inlined operator[] copies' out-of-range paths in the NoAck dump
# (the index is below the length).
R20P3_PRESENCE_DEAD_INDEX = (0x46e4b0, 0x46e4b4, 0x46e4ce, 0x46e4da, 0x46e4de, 0x46e4ee, 0x46e4f2, 0x46e4f6, 0x46e4f8, 0x46e51e, 0x46e522, 0x46e537, 0x46e543, 0x46e547, 0x46e557, 0x46e55b, 0x46e55f, 0x46e561, 0x46e582, 0x46e586, 0x46e59b, 0x46e5a7, 0x46e5ab, 0x46e5bb, 0x46e5bf, 0x46e5c3, 0x46e5c5, 0x46e5e6, 0x46e5ea, 0x46e5ff, 0x46e60b, 0x46e60f, 0x46e61f, 0x46e623, 0x46e627, 0x46e629, 0x46e64a, 0x46e64e, 0x46e663, 0x46e66f, 0x46e673, 0x46e683, 0x46e687, 0x46e68b, 0x46e68d, 0x46e6ae, 0x46e6b2, 0x46e6c7, 0x46e6d3, 0x46e6d7, 0x46e6e7, 0x46e6eb, 0x46e6ef, 0x46e6f1, 0x46e712, 0x46e716, 0x46e72b, 0x46e737, 0x46e73b, 0x46e74b, 0x46e74f, 0x46e753, 0x46e755, 0x46e776, 0x46e77a, 0x46e78f, 0x46e79b, 0x46e79f, 0x46e7af, 0x46e7b3, 0x46e7b7, 0x46e7b9, 0x46e7da, 0x46e7de, 0x46e7f3, 0x46e7ff, 0x46e803, 0x46e813, 0x46e817, 0x46e81b, 0x46e81d, 0x46e83e, 0x46e842, 0x46e857, 0x46e863, 0x46e867, 0x46e877, 0x46e87b, 0x46e87f, 0x46e881, 0x46e8a2, 0x46e8a6, 0x46e8bb, 0x46e8c7, 0x46e8cb, 0x46e8db, 0x46e8df, 0x46e8e3, 0x46e8e5, 0x46e902, 0x46e906, 0x46e91b, 0x46e928, 0x46e93c, 0x46e940, 0x46e944, 0x46e946)
# The thread at world 0; 0..6 pending packets (vector +0x198: block 0x1000,
# packets 0x1100 + 0x10 k, their data 0x1200 + 0x10 k); the local player
# (+0x98) and the player records are FAKE_VTABLE objects at 0x800 / 0x900.
def r20p3_presence_world(rng, pool, args):
    count = rng.randrange(7)
    debug = rng.choice([0, 1])
    out = [(0x88, debug, 1), (0x8a, rng.choice([0, 1, rng.randrange(256)]), 1),
           (0xa4, rng.choice([0, 1]), 1), (0x30c, rng.choice([0, 1]), 1),
           (0xa0, rng.choice([0, rng.getrandbits(32)]), 4), (0x9c, rng.randrange(20), 4),
           (0xa8, 0xFFFFFFFF if rng.random() < 0.2 else rng.randrange(20), 4),
           (0x98, WORLD_BASE + 0x800, 4), (0x800, FAKE_VTABLE, 4), (0x900, FAKE_VTABLE, 4),
           (0x198 + 8, WORLD_BASE + 0x1000, 4), (0x198 + 0xc, 8, 4), (0x198 + 0x10, count, 4),
           (0x198 + 0x14, count, 4), (0x380, rng.randrange(2), 1), (0x904, FAKE_VTABLE, 4)]
    for p in range(20):
        out += [(0x23d + p, 0 if rng.random() < 0.5 else 1 + rng.randrange(3), 1),
                (0x251 + p, 0 if rng.random() < 0.67 else 1, 1)]
    for k in range(8):
        null = not debug and rng.random() < 0.1
        out += [(0x1000 + 4 * k, 0 if null else WORLD_BASE + 0x1100 + 0x10 * k, 4),
                (0x1100 + 0x10 * k, WORLD_BASE + 0x1200 + 0x10 * k, 4)]
    return out


def _r20p3_presence_cast(machine, ecx, args, h):
    # The same answer for both casts of one case (world 0x380: remote or not).
    return args[0] + 4 if machine.guest_read(WORLD_BASE + 0x380, 1)[0] & 1 else 0


def _r20p3_message_record(machine, ecx, args):
    return (machine.guest_read(args[0], 4 * args[1]), args[1], args[2])


R20P3_PRESENCE_CALLEES = {
    0x00470440: (1, "thiscall", "probe"),                                   # Net_IsLocalPlayerId (AL)
    0x0049d890: (1, "thiscall", "probe"),                                   # Acknowledge (AL)
    0x0049d8c0: (1, "thiscall", "probe"),                                   # IsAcknowledged (AL)
    0x0049d870: (0, "thiscall", "probe"),                                   # FreeData
    0x004309c0: (3, "thiscall", "probe", None, _r20p3_message_record),     # MessageQueue::Push
    0x00435590: (1, "thiscall", "probe"),                                   # GameSettings::HasPlayerId (AL)
    0x00471590: (1, "thiscall", lambda h: WORLD_BASE + 0x900),              # NetPlayerOfId
    0x0061f9f0: (5, "cdecl", "probe", _r20p3_presence_cast),               # __RTDynamicCast
    0x0046f250: (0, "thiscall", "probe"),                                   # BroadcastCorrectExecuteTo
    0x00470e00: (0, "thiscall", "probe"),                                   # may become the host (AL)
    0x0046dbd0: (2, "thiscall", "probe", None, lambda m, ecx, a: (m.guest_read(a[0], 8), a[1])),  # Crc32
    0x0046d6a0: (2, "thiscall", "probe", None, lambda m, ecx, a: (m.guest_read(a[0], 8), a[1])),  # OnNetNewHost
    0x006119b0: (1, "thiscall", "throw"),                                   # ThrowAssertmentFailed
}

SPECS += [
    Spec("CNetThread_UpdatePlayerPresence", 0x0046e290, "thiscall", [], presets=r20p3_presence_world,
         callees=R20P3_PRESENCE_CALLEES, eax_mask=0,
         virtuals={0x04: 0, 0x0c: 0, 0x10: (4, {2: 12})},
         # Dead besides the index paths: removeAt's empty-vector hook (inside
         # i < length) and the assertion (alive needs the active flag).
         exempt_blocks=(0x46e3b4, 0x46eb7d) + R20P3_PRESENCE_DEAD_INDEX),
]


# -- r20-part3: CNetSession::OnCreatePlayer (net_session_add_player.cpp).
# The session at world 0 (+0xf8: the DirectPlay wrapper, FAKE_VTABLE at
# 0x1000), the joining player at 0x200; the map name a string whose text
# lies at 0x2001 (reference count byte 0x2000: 0, shared or frozen). The
# setup packet is recorded by the Send slot's effect without the original's
# uninitialized bytes (1, 3, the name's tail). The catch (...) handlers only
# log and rethrow: the emulator ends a run at a throw, so they're exempt
# (in-process: the SEH filters pass every exception on).
R20P3_ADD_HANDLERS = (0x00470517, 0x004705bb, 0x004708eb, 0x0047094e, 0x00470964)
# Dead in the inlined string destructor (erase(0, npos), then _Tidy(true)):
# after the split the buffer is unshared and the new length is 0, so the
# length-error call, the shared-buffer and non-empty paths of the erase and
# the final reference-count decrement can't run.
R20P3_ADD_STRING_DEAD = (0x00470769, 0x00470781, 0x00470785, 0x004707a5, 0x004707aa, 0x004707b6, 0x004707d8)


def r20p3_add_world(rng, pool, args):
    name = bytes(rng.randrange(0x20, 0x7f) for _ in range(rng.choice([0, 1, 7, rng.randrange(255)])))
    out = [(0x100, rng.choice([0, 0, 0, 1, rng.randrange(256)]), 1), (0xf8, WORLD_BASE + 0x1000, 4),
           (0x1000, FAKE_VTABLE, 4), (0x208, rng.getrandbits(32), 4),
           (0x2000, rng.choice([0, 0, 1, 2, 0xFF]), 1), (0x2001 + len(name), 0, 1), (0x1ff0, len(name), 4),
           (0x1ff4, rng.choice([0, 1]) if name else 1, 4)]
    out += [(0x2001 + k, b, 1) for k, b in enumerate(name)]
    return out


def _r20p3_map_name(machine, ecx, args, h):
    length = _r20p3_u32(machine, WORLD_BASE + 0x1ff0)
    ptr = WORLD_BASE + 0x2001 if _r20p3_u32(machine, WORLD_BASE + 0x1ff4) else 0
    machine.guest_write(args[0] + 4, struct.pack("<III", ptr, length if ptr else 0, (length + 8) if ptr else 0))
    return args[0]


def _r20p3_random_map(machine, ecx, args, h):
    for k in range(5):
        machine.guest_write(args[k], struct.pack("<I", (h >> k) * 2654435761 & 0xFFFFFFFF))


def _r20p3_guid(machine, ecx, args, h):
    machine.guest_write(args[0], struct.pack("<QQ", h, h * 3 & (1 << 64) - 1))
    return args[0]


def _r20p3_tick_seed(machine, ecx, args, h):
    machine.guest_write(args[0], struct.pack("<I", h & 0xFFFFFFFF))
    machine.guest_write(args[1], struct.pack("<H", h >> 40 & 0xFFFF))


def _r20p3_send_setup(machine, ecx, args, h):
    packet = bytearray(machine.guest_read(args[2], 0x13b))
    packet[1] = packet[3] = 0
    end = packet.index(0, 6) if 0 in packet[6:0x106] else 0x106
    packet[end:0x106] = bytes(0x106 - end)
    machine.probe_calls.append(("setup packet", bytes(packet)))


R20P3_ADD_CALLEES = {
    0x004318a0: (0, "thiscall", "probe"),                        # GameSettings::IsHost (AL)
    0x005bc950: (1, "thiscall", "probe"),                        # CGameNetSession::OnCreatePlayer
    0x005bd080: (1, "thiscall", "probe"),                        # GetPlayer
    0x00471800: (3, "thiscall", "probe"),                        # SendKillPlayer
    0x0060bab0: (1, "thiscall", lambda h: h & 1, None, lambda m, ecx, a: (a[0], m.guest_read(a[0], 4))),  # base_find
    0x0060be20: (1, "thiscall", "probe", None, lambda m, ecx, a: (a[0], m.guest_read(a[0], 4))),  # base_remove
    0x00434690: (1, "thiscall", "probe"),                        # AttachNetPlayerToSlot
    0x004373c0: (0, "thiscall", "probe"),                        # IsSavegame (AL)
    0x004342a0: (2, "thiscall", "probe"),                        # AddNetPlayer (AL)
    0x00436f80: (5, "thiscall", "probe", _r20p3_random_map, lambda m, ecx, a: ()),  # RandomMapParams
    0x00435aa0: (0, "thiscall", "probe"), 0x00435ab0: (0, "thiscall", "probe"),
    0x00435660: (0, "thiscall", "probe"), 0x00412300: (0, "thiscall", "probe"),
    0x0049f540: (0, "thiscall", "probe"),
    0x00436a60: (1, "thiscall", "probe", _r20p3_map_name, lambda m, ecx, a: ()),  # MapName(out)
    0x00412340: (0, "thiscall", "probe"), 0x004a6a30: (0, "thiscall", "probe"),
    0x00437400: (1, "thiscall", "probe", _r20p3_guid, lambda m, ecx, a: ()),       # GameGuid(out)
    0x00437430: (2, "thiscall", "probe", _r20p3_tick_seed, lambda m, ecx, a: ()),  # SavedTickAndSeed
    0x00436f70: (0, "thiscall", "probe"), 0x00437450: (0, "thiscall", "probe"),
    0x00437460: (0, "thiscall", "probe"), 0x00437470: (0, "thiscall", "probe"),
}

SPECS += [
    Spec("CNetSession_OnCreatePlayer", 0x00470490, "thiscall", [one_of(WORLD_BASE + 0x200)], eax_mask=0,
         presets=r20p3_add_world, callees=R20P3_ADD_CALLEES, virtuals={0x10: (4, {2: ((0, 1),)})},
         virtual_effects={0x10: _r20p3_send_setup},
         exempt_blocks=R20P3_ADD_HANDLERS + R20P3_ADD_STRING_DEAD),
]


# -- r20-part3: CNetSession::ReceiveSetupMessage (net_session_receive_setup.cpp).
# The session at world 0 (+0xf8: FAKE_VTABLE object at 0x1000, +0xfc the
# host); the Receive slot's effect copies the case's message (world 0x3000,
# its type one of the handled ones mostly) and size into the buffer and the
# sender (0x200, id +8) into `from`. The string code runs.
R20P3_SETUP_TYPES = (5, 0x10, 0x14, 0x19, 0x1a, 0x1b, 0x1c)
# Dead in the map-name strings (all allocator bytes are copied from one
# byte, so the copies share the text's buffer): the temporary's delete
# (still shared when released), and in the inlined destructor of the
# name, now the only owner: the split, the _Grow-succeeded _Eos and the
# final reference-count decrement.
R20P3_SETUP_STRING_DEAD = (0x00470fe9, 0x004710e1, 0x004710e6, 0x00471143, 0x00471168, 0x0047116d)


def r20p3_setup_world(rng, pool, args):
    kind = rng.choice(R20P3_SETUP_TYPES + (rng.randrange(256),))
    size = rng.choice([0x13b, 8, 4, 5, 6, 4 + rng.randrange(0x3c), 4 + rng.randrange(0x3fc)])  # below 4: runs off
    out = [(0xf8, WORLD_BASE + 0x1000, 4), (0x1000, FAKE_VTABLE, 4), (0xfc, rng.getrandbits(32), 4),
           (0x208, rng.getrandbits(32), 4), (0x2ff0, size, 4), (0x3000, kind, 1)]
    for at in range(0x100, 0x108):
        out.append((at, 1 if rng.random() < 0.08 else 0, 1))
    out[-8] = (0x100, rng.choice([0, 0, 1]), 1)
    out += [(0x3001, rng.choice([0, 1, 2, rng.randrange(256)]), 1), (0x3004, rng.choice([0, 1, 2, 3]), 1),
            (0x3005, rng.choice([0, 2, rng.randrange(256)]), 1), (0x3139, rng.randrange(256), 1)]
    name = bytes(rng.randrange(0x20, 0x7f) for _ in range(rng.choice([0, 3, rng.randrange(255)])))
    out += [(0x3006 + k, b, 1) for k, b in enumerate(name)] + [(0x3006 + len(name), 0, 1)]
    return out


def _r20p3_receive(machine, ecx, args, h):
    size = _r20p3_u32(machine, WORLD_BASE + 0x2ff0)
    machine.guest_write(args[0], machine.guest_read(WORLD_BASE + 0x3000, 0x400))
    machine.guest_write(args[1], struct.pack("<I", size))
    machine.guest_write(args[2], struct.pack("<I", WORLD_BASE + 0x200))


def _r20p3_setup_send(machine, ecx, args, h):
    data = bytearray(machine.guest_read(args[2], min(args[3], 0x400)))
    if len(data) >= 8 and data[0] == 0x1c and args[3] == 8:
        data[1] = data[3] = 0
    machine.probe_calls.append(("send data", bytes(data)))


def _r20p3_remote_setup_record(machine, ecx, args):
    ptr, length = struct.unpack("<II", machine.guest_read(args[3] + 4, 8))
    text = machine.guest_read(ptr, length) if ptr else b""
    shown = list(args)
    shown[3] = ("name", text)
    shown[12] = machine.guest_read(args[12], 16)
    shown[16] &= 0xFF
    shown[17] &= 0xFF
    return tuple(shown)


R20P3_SETUP_CALLEES = {
    0x004714d0: (1, "thiscall", "probe"),            # RememberRemotePlayer
    0x00471a60: (1, "thiscall", "probe", None, lambda m, ecx, a: (_stack_or(a[0]),)),  # SyncPlayerList
    0x00471df0: (0, "thiscall", "probe"),            # CombinedSyncFlags
    0x0059f200: (0, "thiscall", "probe"),            # the empty hook
    0x004322e0: (19, "thiscall", "probe", None, _r20p3_remote_setup_record),  # RemoteSetup (AL)
    0x004373c0: (0, "thiscall", "probe"), 0x004373f0: (0, "thiscall", "probe"),
    0x00434ec0: (1, "thiscall", lambda h: 0xFFFFFFFF if h % 4 == 0 else h % 20),  # NetIdOfPlayer
    0x00434cb0: (0, "thiscall", lambda h: 0xFFFFFFFF if h % 5 == 0 else h % 4),   # LocalPlayerId
    0x00435390: (1, "thiscall", "probe"),            # PlayerSetupById
    0x0049fae0: (1, "thiscall", "probe"),            # AddPing
    0x005ff4d0: (0, "thiscall", "probe"),            # (AL)
    0x0049f750: (1, "thiscall", "probe", None, lambda m, ecx, a: (ecx, a[0] & 0xFFFF)),  # TypeChatKey
    0x004342a0: (2, "thiscall", "probe"),            # AddNetPlayer (AL)
    0x00471800: (3, "thiscall", "probe"),            # SendKillPlayer
    0x004318a0: (0, "thiscall", "probe"), 0x004653c0: (0, "thiscall", "probe"),
    0x004718b0: (1, "thiscall", "probe"),            # SendPlayerSetups
    0x0049f4f0: (1, "thiscall", "probe"),            # SetValue58
}

SPECS += [
    Spec("CNetSession_ReceiveSetupMessage", 0x00470e10, "thiscall", [], presets=r20p3_setup_world,
         callees=R20P3_SETUP_CALLEES, virtuals={0x1c: (3, {1: 4}, {"masks": {0: 0, 2: 0}}), 0x10: (4, {2: ((0, 1),)})},
         virtual_effects={0x1c: _r20p3_receive, 0x10: _r20p3_setup_send}, exempt_blocks=R20P3_SETUP_STRING_DEAD),
]


# -- r20-part3: the CFTPThread constructors (ftp_thread_construct.cpp). The
# object at world 0 (its vbptr preset for the not-most-derived case), the
# URL a string at 0x200 (text at 0x301, "ftp://host/dir.../file"), the file
# list a WCValOrderedVector<String> at 0x400 (strings 0x420.., texts
# 0x500..), the sizes a vector at 0x480 (block 0x4a0). The internet
# handles' constructors are probes; the thread's base classes' (ours are the
# compiler's calls), the string and the vector code run.
R20P3_FTP_BASES = {
    0x006182c0: (0, "thiscall", "probe"),  # CWininetLoader (the internet handles' library loader)
}
# Dead in the inlined string destructors: the unused local string (files)
# is empty, so its erase moves nothing and _Grow(0) fails; the file name
# (file) was just erased, which unshares it, so its reference count is 0.
# The null-text fallbacks ("" for the logs) of the URL and the path: both
# always have text (the path at least "/"). The C-string constant "/" is
# never null, so the branches to the empty string 0x7a7868 can't run.
R20P3_FTP_FILES_DEAD = (0x00464d7a, 0x00464da4, 0x00464c21, 0x00464cb4)
R20P3_FTP_FILE_DEAD = (0x004652a2, 0x004652ed, 0x00465336, 0x0046533a, 0x00465028, 0x004650c5, 0x0046516d,
                       0x004651b3)


def _r20p3_name(rng, longest):
    return bytes(rng.randrange(0x61, 0x7b) for _ in range(1 + rng.randrange(longest)))


def r20p3_ftp_world(rng, pool, args):
    url = b"ftp://" + (b"" if rng.random() < 0.1 else _r20p3_name(rng, 12))
    depth = rng.randrange(4)
    for k in range(depth + 1):
        url += b"/"
        if k < depth or rng.random() > 0.15:
            url += _r20p3_name(rng, 10)
    out = [(0, 0x006574ac, 4),  # vbtables::kCFTPThread
           (0x200, rng.randrange(256), 1), (0x204, WORLD_BASE + 0x301, 4), (0x208, len(url), 4),
           (0x20c, len(url) + rng.randrange(4), 4), (0x300, rng.choice([0, 0xFF]), 1)]
    out += [(0x301 + k, b, 1) for k, b in enumerate(url)] + [(0x301 + len(url), 0, 1)]
    count = rng.randrange(7)
    out += [(0x408, WORLD_BASE + 0x420, 4), (0x40c, 6, 4), (0x410, count, 4), (0x414, count, 4)]
    for k in range(6):
        name = _r20p3_name(rng, 12)
        text = 0x500 + 0x40 * k
        out += [(0x420 + 16 * k + 4, WORLD_BASE + text + 1, 4), (0x420 + 16 * k + 8, len(name), 4),
                (0x420 + 16 * k + 12, len(name), 4), (text, rng.randrange(3), 1)]
        out += [(text + 1 + j, b, 1) for j, b in enumerate(name)] + [(text + 1 + len(name), 0, 1)]
    sizes = rng.randrange(7)
    out += [(0x488, WORLD_BASE + 0x4a0, 4), (0x48c, 8, 4), (0x490, sizes, 4), (0x494, sizes, 4)]
    return out


SPECS += [
    Spec("CFTPThread_ConstructFiles", 0x00464a10, "thiscall",
         [one_of(WORLD_BASE + 0x200), one_of(WORLD_BASE + 0x400), one_of(WORLD_BASE + 0x480), anything,
          one_of(0, 1, 2)],
         presets=r20p3_ftp_world, callees=R20P3_FTP_BASES, exempt_blocks=R20P3_FTP_FILES_DEAD),
    Spec("CFTPThread_ConstructFile", 0x00464df0, "thiscall",
         [one_of(WORLD_BASE + 0x200), anything, anything, one_of(0, 1, 2)],
         presets=r20p3_ftp_world, callees=R20P3_FTP_BASES, exempt_blocks=R20P3_FTP_FILE_DEAD),
]


# -- r20-part3: Menus::CNetThread::RefreshSessionLists 0x461f60
# (menu_net_thread_sessions.cpp). The thread at world 0 (+0x44 the shared
# data at 0x400, +0xe0 the password string, its text at 0x300), the shared
# session list's vtable FAKE_VTABLE-like at 0x200 (slot 3 the find), the
# player pointers at 0x800. The
# vector operations, the DirectPlay calls (their stack vectors filled by the
# effects) and the lock are probes; the vectors' constructors and
# destructors, the strings and Init_5bb040 run as code. The calls do not throw, so the catch
# blocks are exempt (the in-process tests throw CDirectPlayExceptions).
# The local session list stays empty here (its destruction lies in the
# row 0x46241f; the in-process tests give it elements).
# ignore_bytes: the reset copies a fresh description whose words 1..19 are
# the original's stack leftovers into the selected session (+0xcc).
def _r20p3_vector(machine, address, capacity, grow, data=0, filled=0):
    machine.guest_write(address, struct.pack("<7I", 0, 0, data, capacity, filled, filled, grow))


def _r20p3_result(machine, ecx, args, h):
    _r20p3_vector(machine, args[0], 3, 4)
    return args[0]


def _r20p3_find(machine, ecx, args, h):
    return 0 if h % 3 == 0 else 1 + h % 7


def r20p3_sessions_world(rng, pool, args):
    out = [(0x44, WORLD_BASE + 0x400, 4), (0x48, rng.getrandbits(32), 4), (0xe4, 0, 4),
           (0x408, rng.choice([0, 1, 2, 2, 3, 3, 3, 3, 4, 5, 6]), 4),
           (0x470, 0 if rng.random() < 0.8 else 1 + rng.randrange(255), 1),
           (0x434, FAKE_VTABLE, 4), (0x448, 0 if rng.random() < 0.25 else 1 + rng.randrange(5), 4),
           (0x478, 0x90000, 4), (0x520, 0, 4), (0x524, 0, 4), (0x528, 0, 4),
           (0x458, WORLD_BASE + 0x800, 4), (0x464, rng.randrange(9), 4)]
    if rng.random() < 0.5:
        n = rng.randrange(12)
        out += [(0xe4, WORLD_BASE + 0x301, 4)] + [(0x301 + k, 0x61 + rng.randrange(26), 1) for k in range(n)]
        out += [(0x301 + n, 0, 1)]
    for i in range(8):
        if rng.random() >= 0.25:
            out += [(0x800 + 4 * i, WORLD_BASE + 0xa00 + 8 * i, 4), (0xa00 + 8 * i, FAKE_VTABLE, 4)]
        else:
            out += [(0x800 + 4 * i, 0, 4)]
    return out


_R20P3_STACK1 = lambda m, ecx, a: (_stack_or(a[0]),)
R20P3_SESSIONS_CALLEES = {
    0x004672d0: (0, "thiscall", "probe"),                                  # CMenuSharedData::GetLock
    0x0060da00: (1, "thiscall", "probe"),                                  # Win32::CLock::CLock
    0x0060da20: (0, "thiscall", "probe"),
    0x005bbd60: (22, "thiscall", "probe", _r20p3_result,
                 lambda m, ecx, a: (_stack_or(a[0]), *a[1:])),             # CDirectPlay::EnumSessions
    0x005bbfe0: (2, "thiscall", "probe", _r20p3_result,
                 lambda m, ecx, a: (_stack_or(a[0]), _stack_or(a[1]),
                                    m.guest_read(a[1], 4) + m.guest_read(a[1] + 16, 8) if a[1] else b"")),
    0x00463bc0: (1, "thiscall", "probe"), 0x00463b80: (1, "thiscall", "probe", None, _R20P3_STACK1),
    0x00461c00: (2, "thiscall", "probe"),
    0x00468200: (1, "thiscall", "probe"), 0x00437fe0: (1, "thiscall", "probe"),
    0x00463ab0: (1, "thiscall", "probe", None, _R20P3_STACK1), 0x00429a00: (1, "thiscall", "probe"),
}
# The first catch block (0x4620a2..0x462123; 0x462127.. and 0x46241f.. are
# rows of their own, re/false_starts.tsv).
R20P3_SESSIONS_CATCH = (0x004620a2, 0x00462116, 0x0046211e)

SPECS += [
    Spec("MenuCNetThread_RefreshSessionLists", 0x00461f60, "thiscall", [],
         presets=r20p3_sessions_world, callees=R20P3_SESSIONS_CALLEES,
         virtuals={0x0: 1, 0xc: (3, {}, {"masks": {2: 0}})}, virtual_effects={0xc: _r20p3_find},
         exempt_blocks=R20P3_SESSIONS_CATCH, ignore_bytes=tuple(range(0x4d0, 0x51c)), eax_mask=0),
]


# -- r20-part2: CMenuSharedData::RequestOpenConnection / RequestCreateSession
# / RequestJoinLobbyGame (net/menu_shared_requests.cpp). The shared data at
# the world: its event at +0x3000 (handle random), the shortcut list (+0x18)
# with the fake vtable (slot 4: the grow call of an empty list), its block
# at +0x4000 (four shortcuts, each TCP/IP or not; capacity and length 0..4),
# the current shortcut's provider TCP/IP or not, the strings +0xbc, +0x11c,
# +0x12c, +0x14c random; the argument strings at STRING_OTHER (+0x10), or
# the shared data's own (self-assignment); the lobby game at +0x6000 (its
# GUID +0x54 random). Lock / Unlock, IndexCheck (an index 0..3), resize,
# the CTCPConnectionShortcut constructor (its by-value string recorded
# without the allocator dword: an uninitialized frame byte and padding in
# the original, see the known difference), the shortcut's operator= (the
# local recorded as "local") and destructor, CGroup::Clear and operator=
# probed (other groups' code, or their effects on stack locals);
# GetAddressText probed with an effect that builds its string (a frozen
# buffer at +0x6400). The string members, GetServiceProvider, the
# CRunningSession constructors and GetBlock54 run as code. ThrowWin32Error
# ends the run (recorded with its message). Ignored: RequestOpenConnection's
# description bytes +0xd0..+0x11b, copied from the frame (the original's
# leftovers; ours zeros; self-test WrongRequestOpenConnectionSize).
MSR_TCPIP = bytes.fromhex("e05ee9367785cf11960c0080c7534e82")  # DPSPGUID_TCPIP (0x65b4f8)


def _msr_provider(rng, at):
    if rng.random() < 0.5:
        return [(at + i, b, 1) for i, b in enumerate(MSR_TCPIP)]
    if rng.random() < 0.5:
        k = rng.randrange(16)
        return [(at + i, b ^ (rng.randint(1, 255) if i == k else 0), 1) for i, b in enumerate(MSR_TCPIP)]
    return []


def msr_world(rng, pool, args):
    fields = member_strings((0xbc, 0x11c, 0x12c, 0x14c), (0, 0x10))(rng, pool, args)
    fields += [(0, WORLD_BASE + 0x3000, 4), (0x08, rng.choice([0, 1, 0, 1, rng.randrange(7)]), 4),
               (0x18, FAKE_VTABLE, 4), (0x20, WORLD_BASE + 0x4000, 4),
               (0x24, rng.choice([0, 0, rng.randrange(5)]), 4), (0x2c, rng.choice([0, 0, rng.randrange(5)]), 4)]
    for k in range(4):
        fields += _msr_provider(rng, 0x4000 + 0x40 * k + 4)
    fields += _msr_provider(rng, 0x80)
    fields += [(0x6400, 0xff, 1)] + [(0x6401 + i, rng.randint(1, 255), 1) for i in range(12)] + [(0x640d, 0, 1)]
    return fields


def _msr_address_text(machine, ecx, args, h):
    """CGroup::GetAddressText(result): a string on the frozen buffer +0x6400."""
    length = h % 13
    machine.guest_write(args[0], bytes(4) + (WORLD_BASE + 0x6401).to_bytes(4, "little")
                        + length.to_bytes(4, "little") + (12).to_bytes(4, "little"))
    return args[0]


def _msr_thrower_record(machine, ecx, args):
    """ThrowWin32Error: ECX, EDX, line, code and the location's pointer,
    length and capacity (its first dword is an uninitialized allocator byte
    and padding in the original)."""
    from unicorn.x86_const import UC_X86_REG_EDX
    return (ecx, machine.uc.reg_read(UC_X86_REG_EDX), *args[:-1], machine.guest_read(args[-1] + 4, 12))


def _msr_local(value):
    return "local" if 0x00200000 <= value < 0x00300000 else value  # emu.STACK_BASE / STACK_SIZE


MSR_CALLEES = {
    0x00467290: (0, "thiscall", "probe"), 0x004672b0: (0, "thiscall", "probe"),
    0x004684c0: (1, "thiscall", lambda h: h % 4), 0x004685b0: (1, "thiscall", "probe"),
    0x005bacb0: (4, "thiscall", "this", None, lambda machine, ecx, args: tuple(args[1:])),
    0x005ba9c0: (1, "thiscall", "this", None, lambda machine, ecx, args: (_msr_local(args[0]),)),
    0x005ba7b0: (0, "thiscall", "probe"), 0x005dadf0: (0, "thiscall", "probe"),
    0x005db590: (1, "thiscall", "this"),
    0x005db390: (1, "thiscall", "probe", _msr_address_text, lambda machine, ecx, args: ("local",)),
    0x00610de0: (3, "thiscall", "throw", None, _msr_thrower_record),
}
MSR_STRING_ARG = one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, STRING_OTHER_PTR + 0x10, WORLD_BASE + 0xbc,
                        WORLD_BASE + 0x12c, WORLD_BASE + 0x14c)

SPECS += [
    Spec("CMenuSharedData_RequestOpenConnection", 0x00467390, "thiscall",
         [one_of(-2 & 0xFFFFFFFF, 0xFFFFFFFF, 0, 1, 2, 3, 4, 5), MSR_STRING_ARG],
         presets=msr_world, globals=null_string_count, callees=MSR_CALLEES, virtuals={0x04: 1},
         ignore_bytes=tuple(range(0xd0, 0x11c)),
         # dead: the erase of the default session's name (always empty);
         # the location's erase after ThrowWin32Error (never returns)
         exempt_blocks=(0x46754e, 0x467581, 0x46768c)),
    Spec("CMenuSharedData_RequestCreateSession", 0x00467900, "thiscall", [MSR_STRING_ARG, MSR_STRING_ARG],
         presets=msr_world, globals=null_string_count, callees=MSR_CALLEES,
         # dead: the inlined operator='s npos clamp; after ThrowWin32Error
         exempt_blocks=(0x467a9a, 0x467c2c), eax_mask=0),
    Spec("CMenuSharedData_RequestJoinLobbyGame", 0x00467e00, "thiscall",
         [one_of(WORLD_BASE + 0x6000), MSR_STRING_ARG],
         presets=msr_world, globals=null_string_count, callees=MSR_CALLEES,
         # dead: the null check of the static "" (0x7a7868); after ThrowWin32Error
         exempt_blocks=(0x467fea, 0x46800d, 0x468175), eax_mask=0),
]


# The lobby protocol's receive side (r21-part4, protocol_receive.cpp). The
# protocol is the world: its listener (+0x3c) at world 0x600 with the fake
# vtable (slots 1..3 FilterMessage*, 4 Dispatch, 6 the timeout; AL 0 in one
# call in eight); vMsgs at scratch slot 1, its 0..4 elements of 20 bytes at
# slot 2 (the real IndexCheck reads them by address only), the message block
# at slot 0. GetId is probed (ids 0, 1, 2, 3, 254, 255 or any byte), so are
# the other protocol members; the vector members that copy CLMGeneric
# elements are probed too (their own specs cover them).
def _rcv_al(h):
    return (h & ~0xFF) if h % 8 == 0 else h | 1


def _rcv_id(h):
    return (h & ~0xFF) | (0, 1, 2, 3, 254, 255, h & 0xFF)[(h >> 8) % 7]


def _rcv_world(rng, pool, args):
    count = rng.choice([0, 1, 2, 3, 4, rng.randrange(5)])
    elements = WORLD_BASE + SCRATCH + 2 * SCRATCH_SLOT_BYTES
    vector = SCRATCH + SCRATCH_SLOT_BYTES
    return [(0x3c, WORLD_BASE + 0x600, 4), (0x600, FAKE_VTABLE, 4),
            (vector, FAKE_VTABLE, 4), (vector + 4, 0, 4), (vector + 8, elements, 4), (vector + 0xc, 8, 4),
            (vector + 0x10, count, 4), (vector + 0x14, count, 4), (vector + 0x18, 5, 4)]


def _rcv_local(machine, ecx, args):
    return tuple(_stack_or(a) for a in args)


RECEIVE_CALLEES = {
    0x00608ee0: (1, "thiscall", _rcv_al),                                   # HasPlayer
    0x00609010: (1, "thiscall", "probe"),                                   # GetPlayer
    0x00604980: (0, "thiscall", _rcv_al),                                   # IsClosedOrIdle
    0x006021a0: (0, "thiscall", _rcv_id),                                   # CLMGeneric::GetId
    0x00601810: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0], _rcv_local),  # GetMessages
    0x0060a2f0: (1, "thiscall", "probe", None, _rcv_local),                 # vector operator=
    0x0060a630: (0, "thiscall", "probe"),                                   # ~WCBareVectorBase (temporary)
    0x0060b1c0: (1, "thiscall", "probe"),                                   # vector resize
    0x0060a350: (1, "thiscall", "probe", None, _rcv_local),                 # vector copy
    0x0060a590: (0, "thiscall", "probe"),                                   # ~WCBareVectorBase (temporary)
    0x00601d70: (0, "thiscall", lambda h: (0, 1, 1, h & 0xFFFFFFFF)[h % 4]),  # FirstMessageId
    0x006095b0: (2, "thiscall", "probe"),                                   # OnMinMissingAcknowledge
    0x006038f0: (0, "thiscall", "probe"),                                   # GetDwordPayload
    0x00609420: (2, "thiscall", "probe"),                                   # AcknowledgeMessageIds
    0x006095e0: (2, "thiscall", "probe"),                                   # OnCloseConnection
    0x005e9b60: (0, "thiscall", "probe"),                                   # ReadMessageDword
    0x00609600: (3, "thiscall", "probe"),                                   # OnOpenConnection
    0x00605a40: (1, "thiscall", "probe"),                                   # TakeInSequence
    0x00605d90: (1, "thiscall", "probe"),                                   # AcknowledgeUpTo
    # ReadDwordList writes a uint vector into its result (as for
    # AcknowledgeMessageIds); the uint vector code runs.
    0x00603580: (1, "thiscall", "probe", _ack_ids_vector, _rcv_local),
}
RECEIVE_VIRTUALS = {0x04: (1, {}, {"returns": _rcv_al}), 0x08: (2, {}, {"returns": _rcv_al}),
                    0x0c: (1, {}, {"returns": _rcv_al}), 0x10: 2, 0x18: 2}


# ReceiveData: every protocol member probed; FilterReceivedBlock's probe
# puts 0..2 messages (fake vtables) into vMsgs, so the end's element
# destructors run; TakeNextBlock answers AL 1 in one call in three.
def _rcv_fill_messages(machine, ecx, args, h):
    vector = args[2]
    data = struct.unpack("<I", machine.guest_read(vector + 8, 4))[0]
    capacity = struct.unpack("<I", machine.guest_read(vector + 0xc, 4))[0]
    count = min(h % 3, capacity)
    if data == 0:
        return None
    for i in range(count):
        machine.guest_write(data + 20 * i, FAKE_VTABLE.to_bytes(4, "little"))
    machine.guest_write(vector + 0x10, count.to_bytes(4, "little"))
    return None


def _rcv_flags(*low_byte):
    """Records stack addresses as "local" and the arguments in `low_byte`
    by their low byte (the original passes its byte flags as dwords whose
    upper bytes are leftovers of its frame)."""
    def record(machine, ecx, args):
        return tuple(a & 0xFF if i in low_byte else _stack_or(a) for i, a in enumerate(args))
    return record


DATA_CALLEES = {
    0x006081b0: (3, "thiscall", "probe", _rcv_fill_messages, _rcv_local),  # FilterReceivedBlock
    0x00608080: (1, "thiscall", lambda h: h & ~0xFF if h % 2 else h | 1, None, _rcv_local),  # only ids 0 and 1
    0x00608ee0: (1, "thiscall", _rcv_al),                                   # HasPlayer
    0x00609010: (1, "thiscall", "probe"),                                   # GetPlayer
    0x00605970: (2, "thiscall", "probe", None, _rcv_flags(1)),              # ReceiveBlock
    0x00605840: (1, "thiscall", lambda h: h | 1 if h % 3 == 0 else h & ~0xFF, None, _rcv_local),  # TakeNextBlock
    0x006079d0: (7, "thiscall", "probe", None, _rcv_flags(4, 6)),           # HandleBlockMessages
    0x00601400: (3, "thiscall", "this"),                                    # CLMMessageBlock(key, data, size)
    0x00601370: (2, "thiscall", "this"),                                    # CLMMessageBlock(key, id)
    0x006014b0: (0, "thiscall", "probe"),                                   # ~CLMMessageBlock
}

SPECS += [
    Spec("Lobby_CLobbyProtocol_FilterReceivedBlock", 0x006081b0, "thiscall",
         [anything, scratch(0), scratch(1)], presets=_rcv_world, callees=RECEIVE_CALLEES,
         virtuals=RECEIVE_VIRTUALS,
         exempt_blocks=(0x608291,), eax_mask=0),  # dead: the inlined string constructor's null check of the constant file name
    Spec("Lobby_CLobbyProtocol_HandleBlockMessages", 0x006079d0, "thiscall",
         [anything, scratch(0), scratch(1), anything, anything, scratch(3), anything], eax_mask=0,
         presets=_rcv_world, callees=RECEIVE_CALLEES, virtuals=RECEIVE_VIRTUALS,
         # dead: the dispatch's inlined checked index out of range (the index
         # runs below the re-read length)
         exempt_blocks=(0x607b99, 0x607b9d, 0x607bb7, 0x607bc3, 0x607bc8, 0x607bcb, 0x607bd7, 0x607bdb, 0x607bdf,
                        0x607be3, 0x607be5)),
    Spec("Lobby_CLobbyProtocol_ReceiveData", 0x006075b0, "thiscall", [anything, anything, anything], eax_mask=0,
         new_fails=0.1, callees=DATA_CALLEES, virtuals={0x00: 1},
         # only reachable by a C++ exception: the three catch handlers and
         # their continuation (the in-process test LobbyReceiveData covers them)
         exempt_blocks=(0x60773a, 0x60776c, 0x607771, 0x607794, 0x60779b, 0x60779f, 0x6077c7, 0x6077ce, 0x6077d0,
                        0x6077d4, 0x6077f8, 0x607802, 0x607808, 0x607812, 0x60781a, 0x60781e, 0x607824, 0x60782d,
                        0x607845, 0x607862, 0x60786e, 0x607882, 0x607891, 0x607898, 0x60789e, 0x6078a4, 0x6078b6,
                        0x6078bd, 0x6078d0, 0x6078e9, 0x6078fd, 0x60790c, 0x607913, 0x607919, 0x60791f, 0x60792a,
                        0x607930, 0x607936)),
]


# -- b1-part1: Menus::CNetThread::CreateSession 0x4611e0
# (menu_net_thread_create.cpp). The thread at world 0 (its strings +0xc0,
# +0xd0, +0xe0), the arguments playerName / sessionName / password at
# STRING_OTHER (+0, +0x10, +0x20), the CMenuSharedData at world 0x1000
# (online 0 or 1; its pointer vector +0x50 with entries at world 0x1800 or
# null, FAKE_VTABLE slot 0 the scalar deleting destructor). The string code,
# Init_5bb040, GetInstance and the shared lock run as code; the network,
# lobby and game-settings callees are probed. Callees that fill a result
# (GetOwnPlayer, GetMemberString1c, MapName, GetSessionDesc,
# ErrorCodeToString) write an empty string (and a session description) to
# it; stack addresses are recorded as "stack".
NCS_SHARED = 0x1000
NCS_ENTRIES = 0x1800


def ncs_stack(machine, value):
    import emu
    return "stack" if emu.STACK_BASE <= value < emu.STACK_BASE + emu.STACK_SIZE else value


def ncs_args(machine, ecx, args):
    return tuple(ncs_stack(machine, a) for a in args)


def ncs_string_at(machine, at, h):
    """A result string: empty, or a short text in its own buffer (world
    0x3800 + 0x40 per probe call, a count byte before it)."""
    if h % 3 == 0:
        machine.guest_write(at, bytes([h & 0xFF]) + bytes(15))
        return
    n = (h >> 8) % 12 + 1
    buffer = WORLD_BASE + 0x3800 + 0x40 * (len(machine.probe_calls) % 64)
    machine.guest_write(buffer, bytes([(0, 0, 1, 2)[(h >> 4) % 4]]) +
                        bytes(0x41 + (h >> (12 + i)) % 26 for i in range(n)) + b"\0")
    machine.guest_write(at, bytes([h & 0xFF, 0, 0, 0]) + struct.pack("<III", buffer + 1, n, n))


def ncs_empty_result(machine, ecx, args, h):
    ncs_string_at(machine, args[0], h)
    return args[0]


def ncs_empty_ecx(machine, ecx, args, h):
    ncs_string_at(machine, ecx, h)
    return ecx


def ncs_session_desc(machine, ecx, args, h):
    rng = random.Random(h)
    desc = bytes(rng.getrandbits(8) for _ in range(0x50))
    if rng.random() < 0.3:
        desc = bytes(4) + desc[4:]
    machine.guest_write(args[0], desc)
    ncs_string_at(machine, args[0] + 0x50, h >> 1)
    return args[0]


def ncs_world(rng, pool, args):
    fields = member_strings((0xc0, 0xd0, 0xe0), (0x0, 0x10, 0x20))(rng, pool, args)
    vector = NCS_SHARED + 0x50
    length = rng.choice([0, 1, 2, rng.randrange(6)])
    fields += [(0x44, WORLD_BASE + NCS_SHARED, 4), (0x48, rng.getrandbits(32), 4), (0xf0, rng.getrandbits(8), 1),
               (NCS_SHARED + 0x15c, rng.choice([0, 1]), 1),
               (vector + 8, WORLD_BASE + NCS_ENTRIES, 4), (vector + 0x14, length, 4)]
    for i in range(8):
        entry = rng.choice([0, WORLD_BASE + NCS_ENTRIES + 0x40 + 8 * i])
        fields += [(NCS_ENTRIES + 4 * i, entry, 4), (NCS_ENTRIES + 0x40 + 8 * i, FAKE_VTABLE, 4)]
    return fields


def ncs_settings(count=0):
    return (count, "thiscall", lambda h: (0, 1, 2, 3, h & 0xFFFFFFFF)[h % 5])


NCS_CALLEES = {
    0x00468270: (1, "thiscall", "probe"),  # BeginNetOperation
    0x004682a0: (1, "thiscall", "probe"),  # EndNetOperation
    # OpenGame(0, &name, &password, flag): the flag's upper bytes are register
    # leftovers in the original (known difference): its low byte recorded.
    0x0046ff80: (4, "thiscall", "probe", None, lambda m, ecx, a: (a[0], a[1], a[2], a[3] & 0xFF)),
    0x005dd3b0: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0], ncs_args),  # GetOwnPlayer(result*)
    0x00451100: (0, "thiscall", lambda h: h & 0xFFFFFFFF),                    # the player's id
    0x005da200: (0, "thiscall", "probe"),                                     # ~CPlayer
    0x00613910: (1, "thiscall", "probe", ncs_empty_result, ncs_args),         # its name (result*)
    0x00470250: (3, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x3000, None, ncs_args),
    0x00463b50: (1, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x3100, None,
                 lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),          # base_new_link(&value)
    0x0060b430: (1, "thiscall", "probe"),                                     # WCIsvList::insert
    0x005bbd10: (1, "thiscall", "probe", ncs_session_desc, ncs_args),         # GetSessionDesc(out*)
    0x00463510: (1, "thiscall", "probe"), 0x00429a00: (1, "thiscall", "probe"),
    0x00461c00: (2, "thiscall", "probe"), 0x00468200: (1, "thiscall", "probe"),
    0x00601270: (0, "thiscall", lambda h: (3, 4, 0, 5)[h % 4]),               # the lobby manager's state
    0x004373c0: ncs_settings(), 0x00435aa0: ncs_settings(), 0x00435ab0: ncs_settings(),
    0x00437450: ncs_settings(), 0x00435660: ncs_settings(), 0x00435ca0: ncs_settings(),
    0x00435ac0: ncs_settings(), 0x00436b90: ncs_settings(),
    0x00436a60: (1, "thiscall", "probe", ncs_empty_result, ncs_args),         # MapName(result*)
    # CLobbyManager::HostGame: only the last argument's low byte counts (the original passes all
    # of RandomRaceAmazons' EAX).
    0x00454780: (9, "thiscall", "probe", None, lambda m, ecx, a: ncs_args(m, ecx, a[:8]) + (a[8] & 0xff,)),
    0x005c0430: (0, "thiscall", "probe", ncs_empty_ecx),                      # ErrorCodeToString (fastcall)
}

SPECS += [
    # ignore_bytes: the description's words 1..19 (+0x74..+0xbf) are the
    # original's stack leftovers (Init_5bb040 sets only dwSize; known
    # difference, ours zeros). Exempt: the catch block (0x46138c, 0x4613ff,
    # 0x461407, 0x46140d) and the hr < 0 path (0x46162f: LeaveSession,
    # SetNetError): hr comes only from a caught CDirectPlayException
    # (in-process test MenuNetThreadCreate_*). Dead: the null-text branch of
    # an inlined string(const char*) (0x461339: a constant text) and the
    # shared-count decrements after erase (0x4617ea, 0x4617ee, 0x461996,
    # 0x46199a: _Split has made the buffer the string's own) and the _Eos
    # after erase (0x4618fc, 0x461959: the new length is always 0).
    Spec("MenuCNetThread_CreateSession", 0x004611e0, "thiscall",
         [one_of(STRING_OTHER_PTR), one_of(STRING_OTHER_PTR + 0x10), one_of(STRING_OTHER_PTR + 0x20)],
         presets=ncs_world, globals=null_string_count, new_fails=0.05, callees=NCS_CALLEES,
         virtuals={0: 1}, ignore_bytes=tuple(range(0x74, 0xc0)), eax_mask=0,  # EAX not used (Step 0x45f874)
         cover_until=0x004619cf,  # through the continuation 0x461410 (re/false_starts.tsv) to the ret 0Ch
         exempt_blocks=(0x0046138c, 0x004613ff, 0x00461407, 0x0046140d, 0x0046162f, 0x00461339, 0x004617ea,
                        0x004617ee, 0x00461996, 0x0046199a, 0x004618fc, 0x00461959)),
]


# -- b1-part1: Menus::CNetThread::OpenSession 0x4605f0
# (menu_net_thread_open.cpp): the CRunningSession by value (24 dwords: its
# DPSESSIONDESC2 and its name string, the name's text at world 0x3700 with
# a count byte before it, or none), then playerName, password (STRING_OTHER
# +0, +0x20) and `lobby` (0/1, its top byte the strings' allocator).
# FindSession records the DPSESSIONDESC2 by contents and fills flags and
# player counts; the rest as for CreateSession.
NOS_NAME = 0x3700


_NOS_CURRENT: dict = {}


def nos_arg(index):
    """Generator of argument `index`: argument 0 draws the whole list (the
    generators run in order, run.py), the others take their part of it."""
    def generate(rng, pool):
        if index == 0:
            desc = [rng.getrandbits(32) for _ in range(20)]
            if rng.random() < 0.5:
                desc[1] = 0
            n = rng.choice([0, 1, 5])
            ptr = 0 if rng.random() < 0.2 else WORLD_BASE + NOS_NAME + 1
            name = [rng.getrandbits(8) << 24 | rng.getrandbits(8), ptr, n if ptr else 0, n if ptr else 0]
            lobby = rng.choice([0, 1]) | (rng.getrandbits(8) << 24)
            _NOS_CURRENT["args"] = desc + name + [STRING_OTHER_PTR, STRING_OTHER_PTR + 0x20, lobby]
        return _NOS_CURRENT["args"][index]
    return generate


def nos_world(rng, pool, args):
    fields = ncs_world(rng, pool, args)
    n = args[22]
    fields += [(NOS_NAME, rng.choice([0, 0, 1, 0xff]), 1)]
    fields += [(NOS_NAME + 1 + i, rng.randint(0x41, 0x5a), 1) for i in range(n)] + [(NOS_NAME + 1 + n, 0, 1)]
    return fields


def nos_find_effect(machine, ecx, args, h):
    flags = rng_flags = (h & 0x20) | ((h >> 8) & 0x10)
    maximum = (h >> 16) % 4
    current = maximum if h & 0x40 else (h >> 20) % 4
    machine.guest_write(args[0] + 4, struct.pack("<I", rng_flags))
    machine.guest_write(args[0] + 0x28, struct.pack("<II", maximum, current))
    return h & 1


NOS_CALLEES = {**NCS_CALLEES,
               0x004682d0: (0, "thiscall", lambda h: h % 5 == 0),  # IsRequestSuperseded
               0x0046ff80: (4, "thiscall", "probe", None, ncs_args),  # OpenGame(&desc, &name (local), &password, 0)
               0x005bbed0: (2, "thiscall", "probe", nos_find_effect,
                            lambda m, ecx, a: (bytes(m.guest_read(a[0], 0x50)), a[1])),
               0x004520e0: (3, "thiscall", "probe", None, ncs_args)}  # CLobbyManager::ChangeState

SPECS += [
    Spec("MenuCNetThread_OpenSession", 0x004605f0, "thiscall", [nos_arg(i) for i in range(27)],
         presets=nos_world, globals=null_string_count, new_fails=0.05, callees=NOS_CALLEES,
         virtuals={0: 1}, eax_mask=0,  # EAX not used (Step 0x45f82f)
         cover_until=0x00460e74,  # through the continuations 0x4609a9 and 0x460b2a to the ret 6Ch
         # Exempt: the two catch blocks (0x460987..0x4609a6, 0x460b08..0x460b27;
         # C++ exceptions only, in-process test MenuNetThreadOpen_*). Dead: the
         # null-text branches of inlined string(const char*) on constant texts
         # (0x4606e7, 0x4608b4) and the _Eos after erase in inlined
         # destructors (0x460d6b, 0x460dc8, 0x460e47: the new length is 0).
         exempt_blocks=(0x00460987, 0x00460998, 0x004609a0, 0x004609a6, 0x00460b08, 0x00460b19, 0x00460b21,
                        0x00460b27, 0x004606e7, 0x004608b4, 0x00460d6b, 0x00460dc8, 0x00460e47)),
]


# -- b1-part1: CSocketError's and CUDPSession's scalar deleting destructors
# (the destructor runs as code for CSocketError, is probed for CUDPSession:
# its own exception frame unwinds Watcom members), and
# CUDPSession::RemoveSender(address by value): the senders' sorted vector
# at +0x2c (FAKE_VTABLE; its find, slot 0xc (&key, 1, &index), probed: it
# writes an index below the length), the data at world 0x400 (+0x34),
# length +0x40 and +0x3c; the removed entry's ~CSocketAddress 0x411980
# probed, the entry freed.
def udp_senders(rng, pool, args):
    length = rng.choice([0, 1, 2, 5])
    fields = [(0x2c, FAKE_VTABLE, 4), (0x34, WORLD_BASE + 0x400, 4), (0x40, length, 4),
              (0x3c, length + rng.choice([0, 0, 3]), 4)]
    fields += [(0x400 + 4 * i, rng.choice([0, WORLD_BASE + 0x500 + 0x20 * i]), 4) for i in range(8)]
    return fields


def udp_find_effect(machine, ecx, args, h):
    length = struct.unpack("<I", bytes(machine.guest_read(ecx + 0x14, 4)))[0]
    if length:
        machine.guest_write(args[2], struct.pack("<I", h % length))
    return 0 if h % 4 == 0 else 1


SPECS += [
    Spec("Lobby_CSocketError_ScalarDeletingDestructor", 0x005ed970, "thiscall", [one_of(0, 1, 2, 3)],
         presets=SOCKET_ERROR_STRINGS),
    Spec("Lobby_CUDPSession_ScalarDeletingDestructor", 0x005ee0c0, "thiscall", [one_of(0, 1, 2, 3)],
         callees={0x005ee0e0: (0, "thiscall", "probe")}),
    Spec("Lobby_CUDPSession_RemoveSender", 0x005eea60, "thiscall", [anything], presets=udp_senders,
         callees={0x00411980: (0, "thiscall", "probe")}, eax_mask=0,  # EAX not used (0x5c464f)
         virtuals={0x0c: (3, {0: 4, 2: 4}, {"effect_eax": True})}, virtual_effects={0x0c: udp_find_effect}),
]


# -- b2-part3: small CNetSession / CNetBounceThread members and the skip
# list node destructor (net/net_session_small.cpp). The DirectPlay wrappers
# are probed: the session description read (0x5c0900(desc*, size*)) fills
# all 0x190 bytes from the probe value (dwMaxPlayers +0x28 0..4 mostly),
# the connection settings read (0x5c0a90(0, settings*, size*)) the
# DPLCONNECTION with its session description at world 0x3000 and its
# DPNAME at 0x3200 (names at 0x3300 / 0x3340 or null); the writes back are
# recorded with the structures by contents.
def b2s_desc_effect(machine, ecx, args, h):
    rng = random.Random(h)
    desc = bytearray(rng.getrandbits(8) for _ in range(0x190))
    desc[0x28:0x2c] = struct.pack("<I", rng.choice([0, 1, 2, 3, 4, rng.getrandbits(32)]))
    machine.guest_write(args[0], bytes(desc))
    return None


def b2s_desc_record(machine, ecx, args):
    return (bytes(machine.guest_read(args[0], 0x190)), *args[1:])


def b2s_connection_effect(machine, ecx, args, h):
    rng = random.Random(h)
    settings = bytearray(rng.getrandbits(8) for _ in range(0x400))
    names = [0 if rng.random() < 0.2 else WORLD_BASE + at for at in (0x3300, 0x3340)]
    settings[8:16] = struct.pack("<II", WORLD_BASE + 0x3000, WORLD_BASE + 0x3200)
    machine.guest_write(args[1], bytes(settings))
    machine.guest_write(WORLD_BASE + 0x3200, struct.pack("<IIII", 16, 0, *names))
    for at in (0x3300, 0x3340):
        text = bytes(rng.randrange(0x20, 0x7f) for _ in range(rng.randrange(20))) + b"\0"
        machine.guest_write(WORLD_BASE + at, text)
    return None


def b2s_text_record(machine, ecx, args):
    if args[0] == 0:
        return (0,)
    return (bytes(machine.guest_read(args[0], 24)).split(b"\0")[0],)


def b2s_sync_list(rng, pool, args):
    # The skip list dictionary at +0x928: its header (+0x928 + 0x70) at
    # world 0x1f00, whose level-0 link starts a chain of 0..5 nodes at
    # 0x2010 + 0x20 * i (key -0xc, flags -8, value -4).
    count = rng.choice([0, 1, 2, 3, 5])
    out = [(0x928 + 0x70, WORLD_BASE + 0x1f00, 4), (0x1f00, WORLD_BASE + 0x2010 if count else 0, 4)]
    for i in range(count):
        node = 0x2010 + 0x20 * i
        out += [(node, WORLD_BASE + node + 0x20 if i + 1 < count else 0, 4), (node - 0xc, rng.getrandbits(32), 4),
                (node - 8, rng.choice([0, 1, 2, 4, rng.getrandbits(32)]), 4), (node - 4, rng.getrandbits(32), 4)]
    return out


def b2s_dealloc_record(machine, ecx, args):
    from unicorn.x86_const import UC_X86_REG_EDX
    return (machine.uc.reg_read(UC_X86_REG_EDX),)


B2S_DESC_CALLEES = {
    0x005c0900: (2, "thiscall", "probe", b2s_desc_effect, lambda m, ecx, a: tuple(_stack_or(x) for x in a)),
    0x005c0930: (2, "thiscall", "probe", None, b2s_desc_record),
}
# The deallocator of the destroy-node spec: a dummy S3.EXE address (an
# int3 padding byte after a function) probed as a __fastcall(block, size).
B2S_DEALLOCATOR = 0x004a8f4f

SPECS += [
    Spec("CNetSession_SetMaxPlayers", 0x00471850, "thiscall", [one_of(0, 1, 2, 3, 4, 0xFFFFFFFF)],
         eax_mask=0,  # its caller clobbers EAX (ours is void)
         presets=lambda rng, pool, args: [(0x24, rng.choice([0, 1, 2, 3, 4, rng.getrandbits(32)]), 4)],
         callees=B2S_DESC_CALLEES),
    Spec("CNetSession_ReadConnectionSettings", 0x004700e0, "thiscall", [], eax_mask=0,  # EAX ignored
         callees={0x005c0a90: (3, "thiscall", "probe", b2s_connection_effect,
                               lambda m, ecx, a: tuple(_stack_or(x) for x in a)),
                  0x00413d70: (1, "thiscall", "probe", None, b2s_text_record),
                  0x005c0ac0: (3, "thiscall", "probe", None,
                               lambda m, ecx, a: (a[0], a[1], bytes(m.guest_read(a[2], 0x400)),
                                                  bytes(m.guest_read(WORLD_BASE + 0x3000, 0x30))))}),
    Spec("CNetSession_CloseJoining", 0x00471510, "thiscall", [], eax_mask=0,  # EAX ignored
         callees={**B2S_DESC_CALLEES, 0x004718b0: net_probe(1)}),
    Spec("CNetSession_CreateRemotePlayer", 0x00470d50, "thiscall", [anything, anything], new_fails=0.2,
         callees={0x005bd960: (2, "thiscall", "this"), 0x00610960: (1, "thiscall", "throw"),
                  0x005c0ee0: net_probe(1)}),
    Spec("CNetSession_CombinedSyncFlags", 0x00471df0, "thiscall", [], presets=b2s_sync_list,
         # dead: the iterator's error hook paths (the list is never null and
         # the iterator never at its end before the walk; see the source)
         exempt_blocks=(0x00471e74, 0x00471ea3)),
    Spec("SkipListUInt_DestroyNode", 0x004a8f10, "thiscall", [one_of(0, WORLD_BASE + 0x2008), between(0, 12)],
         presets=lambda rng, pool, args: [(0x60, rng.choice([0, B2S_DEALLOCATOR]), 4)], debug_log_bare=True,
         callees={B2S_DEALLOCATOR: (0, "thiscall", "probe", None, b2s_dealloc_record)}),
    Spec("CNetBounceThread_Destroy", 0x0046f640, "fastcall", [one_of(WORLD_BASE + 4), anything],
         presets=lambda rng, pool, args: no_thread_parts(rng, pool, args) + [
             (0x54, rng.choice([0, WORLD_BASE + 0x600]), 4), (0x600, FAKE_VTABLE, 4)],
         virtuals={0x00: 1}, callees={0x0060bf20: net_probe()}, eax_mask=0),
]


# -- b2-part3: CNetThread::OnNetNewHost (net/net_session_small.cpp) and
# CNetThread::Step (net/net_thread_step.cpp). The thread is the world: the
# local index +0x9c (0..19, its player step +0x1d4 + 4 * index), the host
# flag +0xa4, the session +0x44 (Net_sub_471590 probed: a record at world
# 0x800), the local player +0x98 at world 0x600 (fake vtable; slot 4 the
# send, its 16-byte packet by contents); OnMaxExecuteTo and the CRC probed
# with the message by contents. Step: the session state +0x48 at world
# 0x700 (+0x24), the time fields +0x230..+0x23c small or random; every
# member it calls probed (their own specs cover them).
def b2n_thread_fields(rng, pool, args):
    return [(0x9c, rng.choice([0, 1, 19, rng.randrange(20)]), 4), (0xa4, rng.choice([0, 1, 0, rng.randrange(256)]), 1),
            (0x98, WORLD_BASE + 0x600, 4), (0x600, FAKE_VTABLE, 4), (0x44, WORLD_BASE + 0x700, 4),
            (0x48, WORLD_BASE + 0x700, 4), (0x724, rng.choice([0, 0, 1]), 4),
            (0x230, rng.choice([0, 100, rng.getrandbits(32)]), 4), (0x238, rng.choice([0, 50, rng.getrandbits(32)]), 4),
            (0x23c, rng.choice([0, 1]), 1), (0x88, rng.choice([0, 1]), 1),
            (0xa0, rng.choice([0, 0, rng.getrandbits(32)]), 4)]


def b2n_contents(size):
    return lambda m, ecx, a: (bytes(m.guest_read(a[0], size)), *a[1:])


SPECS += [
    Spec("CNetThread_OnNetNewHost", 0x0046d6a0, "thiscall", [anything, anything], presets=b2n_thread_fields,
         virtuals={0x10: (4, {2: 16})},
         callees={0x0046d7c0: (2, "thiscall", "probe", None, b2n_contents(12)),
                  0x00471590: (1, "thiscall", lambda h: WORLD_BASE + 0x800),
                  0x00434ec0: net_probe(1),
                  0x0046dbd0: (2, "thiscall", "probe", None, b2n_contents(12))}, eax_mask=0),
    Spec("CNetThread_Step", 0x0046ab50, "thiscall", [], presets=b2n_thread_fields, eax_mask=0,
         callees={0x005c1440: (0, "thiscall", lambda h: (h & ~0xFF) | (1 if h % 3 else h & 0xFF)),
                  0x0040d0e0: net_probe(), 0x00463100: net_probe(2),
                  0x0046ada0: net_probe(), 0x0046ac80: net_probe(), 0x0046b080: net_probe(),
                  0x0046de70: net_probe(), 0x0046e290: net_probe(), 0x0046b270: net_probe()},
         exempt_blocks=(0x0046ac61, 0x0046ac68, 0x0046ac6e)),  # the catch block (C++ exceptions only)
]


# -- b2-part3: stub targets for calls through vtables or pointers whose
# arguments have to be recorded with a size from another argument (a
# packet sent through the local player's slot 4): int3 padding bytes of
# S3.EXE between functions, probed as callees; an object at world `at`
# gets its vtable at `at` + 0x40 with the slot pointing at the stub.
B2_STUB_SEND = 0x0040a798
B2_STUB_OTHER = 0x0040a799


def b2_stub_object(at, slot, stub=B2_STUB_SEND):
    return [(at, WORLD_BASE + at + 0x40, 4), (at + 0x40 + slot, stub, 4)]


def b2_packet_record(skip=()):
    """The send's (to, flags, packet, size) with the packet by contents,
    without the byte offsets in skip(size) (bytes the original never
    writes: its own stack leftovers)."""
    def record(machine, ecx, args):
        size = args[3]
        data = bytes(machine.guest_read(args[2], min(size, 0x1000)))
        dropped = set(skip(size))
        return (args[0], args[1], bytes(b for i, b in enumerate(data) if i not in dropped), size)
    return record


# CNetSession::SendTypedKeys (net/net_session_send_keys.cpp): the keys'
# vector at world 0x400 (data at 0x480, length 0..12, capacity at least
# the length), the local player +0xf8 at world 0x600 (stub send). The
# packet's bytes 1 and 3 are never written by the original (known
# difference): left out. Its message object's constructor 0x437730 runs as
# code, the error hook is probed.
def b2k_world(rng, pool, args):
    length = rng.choice([0, 1, 2, 5, 12, rng.randrange(13)])
    return [(0x400, FAKE_VTABLE, 4), (0x408, WORLD_BASE + 0x480, 4), (0x40c, length + rng.randrange(3), 4),
            (0x414, length, 4), (0xf8, WORLD_BASE + 0x600, 4)] + b2_stub_object(0x600, 0x10)


SPECS += [
    Spec("CNetSession_SendTypedKeys", 0x00471ed0, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=b2k_world,
         callees={B2_STUB_SEND: (4, "thiscall", "probe", None, b2_packet_record(lambda n: (1, 3)))},
         # dead: the inlined operator[]'s out-of-range paths (the loop index
         # runs below the re-read length; see the source)
         exempt_blocks=(0x00471f4a, 0x00471f4e, 0x00471f63, 0x00471f70, 0x00471f74, 0x00471f88, 0x00471f8c,
                        0x00471f90, 0x00471f92), eax_mask=0),
]


# CNetSession::SendPlayerSetups (net/net_session_setups.cpp): the game
# settings' player count (+0x6c, read by the folded getter 0x49f540 as
# code) 0..5 per case; the setup object's members probed (SavedValues
# writes its three outputs), the lock probed; the packet by contents
# without the bytes the original never writes (header byte 3, each entry's
# +0xb, the byte past the last entry: known difference).
def b2ps_saved_values(machine, ecx, args, h):
    for i, at in enumerate(args):
        machine.guest_write(at, struct.pack("<I", (h >> (8 * i)) & 0xFFFFFFFF))
    return None


SPECS += [
    Spec("CNetSession_SendPlayerSetups", 0x004718b0, "thiscall", [anything],
         presets=lambda rng, pool, args: [(0xf8, WORLD_BASE + 0x600, 4)] + b2_stub_object(0x600, 0x10),
         globals=lambda rng, pool, args: [(0x007a7a84, rng.choice([0, 1, 2, 5, rng.randrange(6)]), 4)],
         callees={0x0049e8f0: (0, "thiscall", "this"), 0x0049ec80: net_probe(),
                  0x005b6c20: (0, "thiscall", "this"), 0x0060da00: (1, "thiscall", "probe"),
                  0x0060da20: net_probe(), 0x004351e0: net_probe(1), 0x0049edf0: net_probe(1),
                  0x00618250: net_probe(), 0x0049f4d0: net_probe(), 0x0049f590: net_probe(),
                  0x0049f350: net_probe(), 0x0049f510: net_probe(), 0x0049f580: net_probe(),
                  0x0049fec0: net_probe(),
                  0x0049fed0: (3, "thiscall", "probe", b2ps_saved_values, lambda m, ecx, a: tuple(_stack_or(x) for x in a)),
                  0x004373b0: net_probe(),
                  B2_STUB_SEND: (4, "thiscall", "probe", None,
                                 b2_packet_record(lambda n: [3, n - 1] + [4 + 24 * k + 0xb for k in range(n // 24)]))},
         exempt_blocks=(), eax_mask=0),
]


# -- b2-part3: CUDPSession's constructor and destructor
# (net/lobby_udp_session.cpp). The WinSock wrappers probed as in
# UDP_CALLEES (WSAStartup fastcall: ECX the version, EDX the local WSADATA;
# WSACleanup stdcall); ThrowSocketError runs as code (it ends in
# _CxxThrowException, compared). Construct: the loader's constructor and
# CSocketAddress(0, 0) probed (their own specs), operator new failing in
# some cases. Destroy: the socket +0x28 open or -1, the
# senders (+0x34 data at world 0x400, length +0x40 0..4; entries null or at
# 0x500 + 0x40 * i with host name strings at +0x14), the local address's
# host name (+0x18) from member_strings; the string code runs; Close runs
# as code (its wrappers probed).
def b2u_destroy_world(rng, pool, args):
    fields = member_strings((0x18,))(rng, pool, args)
    length = rng.choice([0, 1, 2, 4, rng.randrange(5)])
    fields += [(0x28, rng.choice([0xFFFFFFFF, 0x64, rng.getrandbits(32)]), 4), (0x2c, FAKE_VTABLE, 4),
               (0x34, WORLD_BASE + 0x400, 4), (0x40, length, 4), (0x3c, length, 4)]
    for i in range(4):
        entry = 0x500 + 0x40 * i
        fields.append((0x400 + 4 * i, 0 if rng.random() < 0.25 else WORLD_BASE + entry, 4))
        f, _ = string_fields(rng, entry + 0x14, 0x1800 + 0x80 * i)
        fields += f
    return fields


B2U_CALLEES = {
    0x005ec550: (0, "thiscall", "this"),                       # CWinsockLoader::CWinsockLoader
    0x005ec9f0: (2, "thiscall", "this"),                       # CSocketAddress(address, port)
    0x005ec8e0: (0, "thiscall", lambda h: 0 if h % 3 else (h >> 8) & 0xFFFF,
                 None, lambda m, ecx, a: ()),                  # WSAStartup (ECX = 0x101 recorded)
    0x005ec900: (0, "stdcall", lambda h: 0 if h % 3 else (h >> 8) & 0xFFFF),  # WSACleanup
    0x005ec8c0: (0, "stdcall", "probe"),                       # WSAGetLastError
    # Close 0x5ee520 runs as code (ours calls its own copy): its shutdown /
    # closesocket wrappers probed as in UDP_CALLEES
    0x005ec940: (0, "thiscall", udp_result), 0x005ec920: (0, "thiscall", udp_result),
}

SPECS += [
    Spec("Lobby_CUDPSession_Construct", 0x005edfd0, "thiscall", [], new_fails=0.2, callees=B2U_CALLEES),
    Spec("Lobby_CUDPSession_Destroy", 0x005ee0e0, "thiscall", [], eax_mask=0,  # EAX not used
         presets=b2u_destroy_world, globals=null_string_count, callees=B2U_CALLEES, cover_until=0x005ee280,
         # dead: resize(0) 0x429a00 frees the senders' block (data null after
         # it, 0x5ee1bc); the inlined erase(0, npos) leaves length 0, so
         # _Grow(0, false) is false (0x5ee24e)
         exempt_blocks=(0x005ee1bc, 0x005ee24e)),
]


# -- b2-part3: CGroup::GetAddressText(result) (net/lobby_group_address.cpp):
# the group's CSocketAddress (+0x30) text (0x5ecee0(result*, 0)) probed,
# filling a string (empty, or a short text in its own buffer); the string
# code (assign, erase of the prefix, ~string) runs.
SPECS += [
    Spec("LobbyClient_CGroup_GetAddressText", 0x005db390, "thiscall", [one_of(STRING_RESULT_PTR)],
         globals=null_string_count,
         callees={0x005ecee0: (2, "thiscall", "probe", ncs_empty_result, lambda m, ecx, a: (_stack_or(a[0]), a[1]))},
         # dead: the local's erase(0, npos) leaves length 0, so _Grow(0, false)
         # is false (0x5db46f); the local was split from any shared buffer
         # before (0x5db40d), so its free never only decrements a count
         # (0x5db48c, 0x5db490)
         exempt_blocks=(0x005db46f, 0x005db48c, 0x005db490)),
]


# -- b2-part3: CLobbySession::TakeChatMessages / GetPrivateChats
# (net/lobby_session_vectors.cpp; result at STRING_RESULT). The local
# vector's constructor runs as code (a block from operator new); its
# filling (assign 0x44e480 / InsertAt 0x5df950) is probed with an effect
# that puts 0..3 elements with the fake vtable into the local's block (the
# inline destruction calls their slot 0), base_construct 0x44e750 /
# 0x44e680 probed with an effect that gives the result a block or none;
# bare_resize, the index check, the error hook and the critical section
# probed (the catch(...) rethrow is C++ exceptions only: exempt).
def b2v_local_fill(element):
    def effect(machine, ecx, args, h):
        block, capacity, filled = struct.unpack("<III", bytes(machine.guest_read(ecx + 8, 12)))
        if block == 0:
            return None
        count = min(filled + (h % 3), capacity, 3)
        for i in range(filled, count):
            machine.guest_write(block + element * i, struct.pack("<I", FAKE_VTABLE))
        machine.guest_write(ecx + 0x10, struct.pack("<II", count, count))
        return None
    return effect


def b2v_result_block(machine, ecx, args, h):
    machine.guest_write(ecx + 8, struct.pack("<I", 0 if h % 4 == 0 else WORLD_BASE + 0x3c00))
    return None


def b2v_world(rng, pool, args):
    return [(0x4c, WORLD_BASE + 0x700, 4), (0x14c, rng.choice([0, 1, 2, 3, 5]), 4)]


SPECS += [
    Spec("LobbyClient_CLobbySession_TakeChatMessages", 0x005c6160, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=b2v_world, virtuals={0x00: 1},
         callees={0x0060d670: net_probe(), 0x0060d680: net_probe(), 0x0044e980: (1, "thiscall", lambda h: h & 1),
                  0x0044e480: (1, "thiscall", "probe", b2v_local_fill(0x20), lambda m, ecx, a: (_stack_or(a[0]),)),
                  0x0044e750: (1, "thiscall", "probe", b2v_result_block, lambda m, ecx, a: (_stack_or(a[0]),))},
         # dead: the local vector is new (length 0) when the inlined
         # operator= resizes it to 0, so "length above 0" never holds
         exempt_blocks=(0x005c61d8,)),
    Spec("LobbyClient_CLobbySession_GetPrivateChats", 0x005c9e20, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=b2v_world, virtuals={0x00: 1},
         callees={0x0044db00: (1, "thiscall", lambda h: h % 4),
                  0x005df950: (2, "thiscall", "probe", b2v_local_fill(0x17c), lambda m, ecx, a: a),
                  0x0044e680: (1, "thiscall", "probe", b2v_result_block, lambda m, ecx, a: (_stack_or(a[0]),))}),
]


# -- b2-part3: Menus::CNetThread::OnStart / SendTypedKeys
# (net/menu_net_thread.cpp, menu_net_thread_lists.cpp). The thread is the
# world: the shared data +0x44 at world 0x1000 (state +8; its first dword
# the event put into the list), the timer +0x6c, the session +0x48, the
# event list at +0x54 (its allocator +0x64 null or a stub returning a
# block or null; operator new failing in some cases). Every member called
# is probed (their own specs); the local key vector's constructor runs as
# code, its Assign probed with an effect that sets its length.
def b2m_world(rng, pool, args):
    return [(0x44, WORLD_BASE + 0x1000, 4), (0x1008, rng.choice([4, 5, 4, 5, 3, rng.getrandbits(32)]), 4),
            (0x6c, WORLD_BASE + 0x1100, 4), (0x48, WORLD_BASE + 0x1200, 4),
            (0x64, rng.choice([0, 0, B2_STUB_OTHER]), 4), (0xf0, rng.choice([0, 1, rng.randrange(256)]), 1)]


def b2m_setup_copy(machine, ecx, args, h):
    """A vector result (its block +8 null or a world block)."""
    machine.guest_write(args[0] + 8, struct.pack("<I", 0 if h % 3 == 0 else WORLD_BASE + 0x3c00))
    return args[0]


def b2m_assign_length(machine, ecx, args, h):
    machine.guest_write(ecx + 0x14, struct.pack("<I", (0, 0, 1, 3)[h % 4]))
    return None


SPECS += [
    Spec("MenuCNetThread_OnStart", 0x0045f380, "thiscall", [], presets=b2m_world, new_fails=0.15, eax_mask=0,
         callees={0x005b6160: net_probe(), 0x0060d040: net_probe(3), 0x0060d3a0: net_probe(1),
                  0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
                  0x0060b430: net_probe(1), 0x00460e80: net_probe(),
                  B2_STUB_OTHER: (0, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x3d00 + 0x10 * (h % 8))}),
    Spec("MenuCNetThread_SendTypedKeys", 0x00462650, "thiscall", [], presets=b2m_world, eax_mask=0,
         callees={0x00467290: net_probe(), 0x004672b0: net_probe(),
                  0x00434cb0: (0, "thiscall", lambda h: 0xFFFFFFFF if h % 4 == 0 else h % 8),
                  # PlayerSetupById(id) ret 4; TakeTypedKeys(result*) on it (the
                  # result's argument pushed before the first call)
                  0x00435390: (1, "thiscall", lambda h: WORLD_BASE + 0x3e00),
                  0x0049f9d0: (1, "thiscall", "probe", b2m_setup_copy, lambda m, ecx, a: (_stack_or(a[0]),)),
                  0x00463d30: (1, "thiscall", lambda h: h & 1),
                  0x00463a10: (1, "thiscall", "probe", b2m_assign_length, lambda m, ecx, a: (_stack_or(a[0]),)),
                  0x00471ed0: (1, "thiscall", "probe", None, lambda m, ecx, a: (_stack_or(a[0]),))},
         # dead: the local key vector is new (length 0) when the inlined
         # operator= resizes it to 0, so "length above 0" never holds
         exempt_blocks=(0x0046270e,)),
]


# -- b2-part3: Menus::CNetThread::ResetSessions (net/menu_net_thread_lists.cpp):
# the shared data at world 0x1000 (lock probed): its session list +0x34
# (resize probed), its pointer vector +0x50 (data +0x58 at world 0x1800,
# length +0x64 0..5, filled +0x60; entries null or fake-vtable objects
# deleted through slot 0), the default session description: Init_5bb040
# probed as it behaves (the local CRunningSession's +0 and an empty name
# string); the description copied to +0xcc and the name assigned to
# +0x11c (string code runs).
def b2r_world(rng, pool, args):
    length = rng.choice([0, 1, 2, 5, rng.randrange(6)])
    fields = [(0x44, WORLD_BASE + 0x1000, 4), (0x1058, WORLD_BASE + 0x1800, 4), (0x1064, length, 4),
              (0x1060, rng.choice([length, length, rng.getrandbits(32)]), 4)]
    for i in range(5):
        fields += [(0x1800 + 4 * i, 0 if rng.random() < 0.25 else WORLD_BASE + 0x1840 + 8 * i, 4),
                   (0x1840 + 8 * i, FAKE_VTABLE, 4)]
    f, _ = string_fields(rng, 0x111c, 0x2800)
    return fields + f


def b2r_init(machine, ecx, args, h):
    # as Init_5bb040: +0 = 0 and an empty string (+0x54..+0x5c 0, its
    # allocator byte +0x50); the rest of the local stays as it was
    machine.guest_write(ecx, struct.pack("<I", 0))
    machine.guest_write(ecx + 0x50, struct.pack("<BxxxIII", h & 0xFF, 0, 0, 0))
    return ecx


SPECS += [
    Spec("MenuCNetThread_ResetSessions", 0x00461a20, "thiscall", [anything], presets=b2r_world,
         globals=null_string_count, virtuals={0x00: 1}, eax_mask=0,
         callees={0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
                  0x00463510: net_probe(1), 0x005bb040: (0, "thiscall", "probe", b2r_init)},
         # dead: the local's string is empty after Init_5bb040 (null
         # buffer), so its inlined erase and free do nothing
         exempt_blocks=(0x00461b30, 0x00461b37, 0x00461b3c, 0x00461b72, 0x00461b97, 0x00461ba2, 0x00461baa,
                        0x00461bb4, 0x00461bb8, 0x00461bbe)),
]


# -- b2-part3: Menus::priv::CFTPThread::~CFTPThread (net/menu_net_thread.cpp):
# ECX is the object's part at world 0x100 (fields below it); its three
# strings (part -0x18, -0x6c, -0x7c) from member_strings (the string code
# runs), its vectors and internet handles destroyed for real, the handles'
# Close (0x618580) probed; ~CMessagedThread runs (ours is the compiler's call) with the
# class's own vbtable and a started event with the fake vtable, or none.
def ftp_destroy_world(rng, pool, args):
    ftp = 0x100 - 0xAC
    fields = member_strings((0xe8, 0x94, 0x84))(rng, pool, args) + [
        (ftp, 0x006574AC, 4), (ftp + 4, 0 if rng.random() < 0.3 else WORLD_BASE + 0x800, 4), (0x804, FAKE_VTABLE, 4)]
    # The internet handles (none or one).
    fields += [(ftp + at + 4, rng.choice([0, rng.getrandbits(32)]), 4) for at in (0x08, 0x18)]
    # The two vectors: 0..2 file names, versions (or no block).
    names = SCRATCH + 9 * SCRATCH_SLOT_BYTES
    count = rng.randrange(3)
    fields += [(ftp + 0x50 + 8, rng.choice([0, WORLD_BASE + names, WORLD_BASE + names]), 4), (ftp + 0x50 + 0x10, count, 4),
               (ftp + 0x6c + 8, rng.choice([0, WORLD_BASE + names + 0x80]), 4), (ftp + 0x6c + 0x10, rng.randrange(3), 4)]
    for k in range(count):
        more, _ = string_fields(rng, names + 0x10 * k, SCRATCH + (10 + k) * SCRATCH_SLOT_BYTES)
        fields += more
    return fields


SPECS += [
    Spec("CFTPThread_Destroy", 0x00466280, "fastcall", [one_of(WORLD_BASE + 0x100), anything],
         presets=ftp_destroy_world, globals=null_string_count,
         callees={0x00618580: net_probe()},
         virtuals={0: 1},
         # dead: erase(0, npos) 0x407b10 splits a shared buffer first, so the
         # inlined _Tidy(true) after it never only decrements a count
         exempt_blocks=(0x00466324,), eax_mask=0),
]


# -- b2-part3: Menus::CNetThread's constructor and destructor
# (net/menu_net_thread.cpp). Construct: the base constructors,
# Init_5bb040 and CTimer's constructor probed, timeGetTime an
# API probe, operator new failing in some cases (ThrowOutOfMemory: a throw
# probe). Destroy: ECX = the handle part (world + 4); the timer +0x6c null
# or at world 0x700 (its +4 part with the fake vtable), the strings +0xc0,
# +0xd0, +0xe0 (member_strings; the string code runs), the bag's list
# (+0x54, last link +0x5c): Menu_RemoveWaitable 0x462ff0 probed, clearing
# the last link in about half of the calls and returning null or a
# waitable at world 0x600 + 0x10 * k (its +4 part deleted through slot 0).
def b2d_world(rng, pool, args):
    fields = no_thread_parts(rng, pool, args) + member_strings((0xc0, 0xd0, 0xe0))(rng, pool, args)
    fields += [(0x6c, rng.choice([0, WORLD_BASE + 0x700]), 4), (0x704, FAKE_VTABLE, 4),
               (0x5c, rng.choice([0, 0, rng.getrandbits(32)]), 4)]
    fields += [(0x604 + 0x10 * k, FAKE_VTABLE, 4) for k in range(4)]
    return fields


def b2d_remove(machine, ecx, args, h):
    if h % 2:
        machine.guest_write(ecx + 8, bytes(4))
    return 0 if (h >> 4) % 4 == 0 else WORLD_BASE + 0x600 + 0x10 * ((h >> 8) % 4)


SPECS += [
    Spec("MenuCNetThread_Construct", 0x0045eee0, "thiscall", [anything, anything, one_of(0, 1, 0x100, 0xff)],
         new_fails=0.2, new_fails_size=(0x14, 0x18, 0x30),
         callees={  # (CObject's constructor 0x610320 runs: the original calls it for the bases too)
                  0x005bb040: (0, "thiscall", "this"),
                  0x0060cc70: (1, "thiscall", "this"), 0x00610960: (1, "thiscall", "throw")}),
    Spec("MenuCNetThread_Destroy", 0x0045f170, "fastcall", [one_of(WORLD_BASE + 4), anything], presets=b2d_world,
         globals=null_string_count, virtuals={0x00: 1},
         callees={0x00462ff0: (1, "thiscall", "probe", b2d_remove), 0x0060b560: net_probe(),
                  0x0060bf20: net_probe()},  # (~CObject 0x610330 runs, for the bases too)
         # dead: the inlined erase(0, npos) leaves length 0, so _Grow(0,
         # false) 0x401f80 returns false and _Eos is never called
         exempt_blocks=(0x0045f207, 0x0045f26c, 0x0045f2d1), eax_mask=0),
]


# -- b2-part3: CNetSession::SendAliveToPlayers / BecomeHost
# (net/net_session_send_alive.cpp, net_session_become_host.cpp). The local
# id vector's constructor 0x4376b0 runs as code; the game settings' id list
# (0x434cd0(result*)) is probed, its assignment 0x463ab0 probed with an
# effect that gives the local 0..4 ids (0..2) in its block; the local
# index 0x434cb0 is 0..2 or -1 (its AL 0xff); the session's record lookup
# Net_sub_471590 and the settings' members probed; the alive packet (12
# bytes) sent through the local player (+0xf8, stub slot 4) by contents
# without bytes 1, 3, 5..7 (never written by the original: known
# difference). Dead (exempt): the inlined operator[]'s out-of-range paths
# (the index runs below the re-read length).
def b2a_assign_ids(machine, ecx, args, h):
    block = struct.unpack("<I", bytes(machine.guest_read(ecx + 8, 4)))[0]
    count = h % 5 if block else 0
    for i in range(count):
        machine.guest_write(block + 4 * i, struct.pack("<I", (h >> (4 + 2 * i)) % 3))
    machine.guest_write(ecx + 0x14, struct.pack("<I", count))
    return None


# SortedPlayerIdsOfType1's result: only its block (or none) matters, which the
# caller's temporary frees (its destructor 0x414590 runs as code).
def b2ms_temporary(machine, ecx, args, h):
    machine.guest_write(args[0] + 8, struct.pack("<I", 0 if h % 3 == 0 else WORLD_BASE + 0x3a00))
    return args[0]


B2A_CALLEES = {
    0x00434cb0: (0, "thiscall", lambda h: 0xFFFFFFFF if h % 5 == 0 else h % 3),
    0x00434cd0: (1, "thiscall", "probe", b2ms_temporary, lambda m, ecx, a: (_stack_or(a[0]),)),
    0x00429a00: (1, "thiscall", lambda h: h & 1),
    0x00463ab0: (1, "thiscall", "probe", b2a_assign_ids, lambda m, ecx, a: (_stack_or(a[0]),)),
    0x00437fe0: net_probe(1),
    0x00471590: (1, "thiscall", lambda h: WORLD_BASE + 0x800 + 0x10 * (h % 4)),
    0x005b7160: net_probe(1), 0x00434a00: net_probe(2),
    B2_STUB_SEND: (4, "thiscall", "probe", None, b2_packet_record(lambda n: (1, 3, 5, 6, 7))),
}

SPECS += [
    Spec("CNetSession_SendAliveToPlayers", 0x004715b0, "thiscall", [],
         presets=lambda rng, pool, args: [(0xf8, WORLD_BASE + 0x600, 4)] + b2_stub_object(0x600, 0x10),
         callees=B2A_CALLEES,
         # 0x47163e dead: the local id vector is new (length 0) when the
         # inlined operator= resizes it to 0
         exempt_blocks=(0x0047163e, 0x00471682, 0x00471686, 0x004716a0, 0x004716af, 0x004716b3, 0x004716cc, 0x004716d0,
                        0x004716d4, 0x004716d6, 0x00471711, 0x00471715, 0x0047172f, 0x0047173e, 0x00471742,
                        0x0047175b, 0x0047175f, 0x00471763, 0x00471765), eax_mask=0),
    Spec("CNetSession_BecomeHost", 0x00470b40, "thiscall", [anything],
         presets=lambda rng, pool, args: [(0x100, rng.choice([0, 1, 1, rng.randrange(256)]), 1),
                                          (0x101, rng.choice([0, 0, 1]), 1)],
         callees=B2A_CALLEES,
         # 0x470bdf dead: the local id vector is new (length 0) when the
         # inlined operator= resizes it to 0
         exempt_blocks=(0x00470bdf, 0x00470c1d, 0x00470c21, 0x00470c39, 0x00470c47, 0x00470c4b, 0x00470c5f, 0x00470c63,
                        0x00470c67, 0x00470c69, 0x00470c96, 0x00470c9a, 0x00470cb2, 0x00470cc0, 0x00470cc4,
                        0x00470cd8, 0x00470cdc, 0x00470ce0, 0x00470ce2), eax_mask=0),
]


# -- b2-part3: CLobbyProtocol::UpdatePlayers (net/protocol_lobby_tick.cpp).
# The protocol is the world: its player index (+0x20; data +0x28 at world
# 0x400, 12-byte entries {vtable, key, protocol at 0x800 + 0x300 * i},
# length +0x34 0..4), the listener +0x3c at world 0x600 (fake vtable, slot
# 5, whose effect shrinks the index in one call of four). IndexCheck 0x60a940 runs as code; the player protocol's Update,
# IsClosedOrIdle (AL) and CloseKind are probed, so is RemoveAt 0x60b220
# (its effect takes one off the length and the filled count, as the real
# one does); timeGetTime is an API probe.
def b2t_world(rng, pool, args):
    length = rng.choice([0, 1, 2, 4, rng.randrange(5)])
    fields = [(0x28, WORLD_BASE + 0x400, 4), (0x2c, length + rng.randrange(3), 4), (0x30, length, 4),
              (0x34, length, 4), (0x3c, WORLD_BASE + 0x600, 4), (0x600, FAKE_VTABLE, 4)]
    for i in range(4):
        fields += [(0x400 + 12 * i + 4, rng.getrandbits(32), 4), (0x400 + 12 * i + 8, WORLD_BASE + 0x800 + 0x300 * i, 4)]
    return fields


def b2t_remove(machine, ecx, args, h):
    filled, length = struct.unpack("<II", bytes(machine.guest_read(ecx + 0x10, 8)))
    machine.guest_write(ecx + 0x10, struct.pack("<II", max(filled - 1, 0), max(length - 1, 0)))
    return None


def b2t_listener(machine, ecx, args, h):
    """The listener's callback shrinks the player index now and then (to
    0 or 1 entries), which reaches the removal's range checks."""
    if h % 4 == 0:
        n = (h >> 2) % 2
        machine.guest_write(WORLD_BASE + 0x30, struct.pack("<II", n, n))
    return None


SPECS += [
    Spec("Lobby_CLobbyProtocol_UpdatePlayers", 0x00607390, "thiscall", [], presets=b2t_world, eax_mask=0,
         virtuals={0x14: 3}, virtual_effects={0x14: b2t_listener},
         callees={0x006049c0: net_probe(1), 0x00604980: (0, "thiscall", _rcv_al), 0x006049a0: net_probe(),
                  0x0060b220: (1, "thiscall", "probe", b2t_remove)},
         # dead: the inlined range checks before the listener's call (the index stays below the length then)
         # and the negative-index branch of the removal's (0x60756f: the index counts up from 0)
         exempt_blocks=(0x006073e5, 0x006073e9, 0x006073fe, 0x0060740b, 0x0060740f, 0x00607423, 0x00607427, 0x0060742b,
                        0x0060742d, 0x0060745b, 0x0060745f, 0x00607474, 0x00607481, 0x00607485, 0x00607499, 0x0060749d,
                        0x006074a1, 0x006074a3, 0x006074bc, 0x006074c0, 0x006074da, 0x006074e6, 0x006074eb, 0x006074ee,
                        0x006074fe, 0x00607502, 0x00607506, 0x0060750a, 0x0060750c, 0x0060756f)),
]


# -- b2-part3: CNetThread::MinActivePlayerStep / SendToPlayerMask
# (net/net_thread_min_step.cpp, net_thread_send_mask.cpp): the id vector
# pattern of SendAliveToPlayers (B2A_CALLEES; ids 0..2), the thread's
# player_active bytes +0x23d and player_steps +0x1d4 random; the index
# check 0x428ee0 and the local's find (slot 3 of its real vtable) run as
# code. SendToPlayerMask: the message at world 0x400 (size byte +2 a
# multiple of 4 up to 0x40, the player mask +8), the CRC probed with the
# copy by contents, the temporary from SortedPlayerIdsOfType1 with a block
# or none (destroyed inline), PlayerSetupById / NetPlayer probed, the
# checksummed packet sent through +0x98 (stub slot 4) by contents.
def b2ms_world(rng, pool, args):
    fields = [(0x23d + i, rng.choice([0, 1, 1]), 1) for i in range(20)]
    fields += [(0x1d4 + 4 * i, rng.choice([0, 5, 0xFFFFFFFF, rng.getrandbits(32)]), 4) for i in range(20)]
    fields += [(0x402, 4 * rng.randrange(17), 1), (0x408, rng.getrandbits(20), 4),
               (0x98, WORLD_BASE + 0x600, 4)] + b2_stub_object(0x600, 0x10)
    return fields


B2MS_CALLEES = {**B2A_CALLEES,
                0x0046dbd0: (2, "thiscall", "probe", None,
                             lambda m, ecx, a: (bytes(m.guest_read(a[0], 4 * min(a[1], 64))), a[1])),
                0x00435390: (1, "thiscall", lambda h: WORLD_BASE + 0x3e00), 0x0049fbb0: net_probe()}

SPECS += [
    Spec("CNetThread_MinActivePlayerStep", 0x0046dc60, "thiscall", [], presets=b2ms_world, callees=B2A_CALLEES,
         # dead: the local id vector is new (length 0) when the inlined operator= resizes it to 0 (0x46dcd4);
         # the inlined operator[] range checks (the loop index stays below the length)
         exempt_blocks=(0x0046dcd4, 0x0046dd41, 0x0046dd45, 0x0046dd5f, 0x0046dd6e, 0x0046dd72, 0x0046dd8b, 0x0046dd8f, 0x0046dd93, 0x0046dd95, 0x0046ddc7, 0x0046ddcb, 0x0046dde5, 0x0046ddf4, 0x0046ddf8, 0x0046de11, 0x0046de15, 0x0046de19, 0x0046de1b, )),
    Spec("CNetThread_SendToPlayerMask", 0x0046c6e0, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=b2ms_world,
         eax_mask=0,  # unused by the caller
         callees={**B2MS_CALLEES,
                  B2_STUB_SEND: (4, "thiscall", "probe", None, b2_packet_record(lambda n: ()))},
         # dead: the local id vector is new (length 0) when the inlined operator= resizes it to 0
         exempt_blocks=(0x0046c795,)),
]


# -- b2-part3: CNetThread::ReceivePackets (net/net_thread_step.cpp). The
# local player +0x98 at world 0x600 (fake vtable): slot 5 (has packets) AL
# 1 for the first 0..4 calls (b2rp_has_packets); slot 7 (buffer, &size,
# &sender) AL 1 mostly,
# its effect writing a packet into the stack buffer: a dword (the CRC)
# and 0..5 messages of the handled types (and now and then another type),
# each 4..16 bytes (size byte +2), the size and the sender (a record at
# world 0x800 + 0x10 * k). The buffer's address is recorded masked, the
# size by contents. The sender's index (0x434ec0) -1 or 0..19, the
# thread's per-player bytes random. The CRC probe answers the packet's
# first dword in two calls of three (a good packet). Every message
# handler is probed with the message by contents.
B2RP_TYPES = (6, 0x10, 0x11, 0x12, 0x13, 0x16, 0x17, 0x18, 0x20, 0x21, 0x22)


def b2rp_packet(machine, ecx, args, h):
    rng = random.Random(h)
    body = bytearray()
    for _ in range(rng.choice([0, 1, 2, 3, 5])):
        size = 4 * rng.randint(1, 4)
        kind = rng.choice(B2RP_TYPES) if rng.random() < 0.9 else rng.getrandbits(8)
        body += bytes([kind, rng.getrandbits(8), size, rng.getrandbits(8)]) + bytes(rng.getrandbits(8) for _ in range(size - 4))
    packet = struct.pack("<I", rng.getrandbits(32)) + bytes(body)
    machine.guest_write(args[0], packet)
    machine.guest_write(WORLD_BASE + 0x1f08, struct.pack("<I", len(packet)))  # for the CRC probe's record
    machine.guest_write(args[1], struct.pack("<I", len(packet) if rng.random() < 0.9 else rng.randrange(len(packet) + 1)))
    machine.guest_write(args[2], struct.pack("<I", WORLD_BASE + 0x800 + 0x10 * rng.randrange(4)))
    return None


def b2rp_crc(machine, ecx, args, h):
    first = struct.unpack("<I", bytes(machine.guest_read(args[0] - 4, 4)))[0]
    return first if h % 3 else (first ^ 1)


def b2rp_message(count):
    return (count, "thiscall", "probe", None,
            lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)), *a[1:]))


def b2rp_has_packets(machine, ecx, args, h):
    """Slot 5 (has packets, a BOOL: the caller tests all of EAX): non-zero
    (1, 0x100 or a random value) for the first 0..4 calls of a case (a
    count at world 0x1f00), then 0."""
    count = struct.unpack("<I", bytes(machine.guest_read(WORLD_BASE + 0x1f00, 4)))[0]
    machine.guest_write(WORLD_BASE + 0x1f00, struct.pack("<I", count + 1))
    limit = machine.guest_read(WORLD_BASE + 0x1f04, 1)[0] % 5
    return (1, 0x100, (h & 0xFFFFFFFF) | 0x80)[h % 3] if count < limit else 0


def b2rp_world(rng, pool, args):
    fields = [(0x98, WORLD_BASE + 0x600, 4), (0x600, FAKE_VTABLE, 4), (0x88, rng.choice([0, 1]), 1),
              (0x9c, rng.randrange(20), 4), (0x1f00, 0, 4), (0x1f04, rng.randrange(5), 1)]
    fields += [(0x23d + i, rng.choice([0, 1, 1]), 1) for i in range(20)]
    fields += [(0x251 + i, rng.choice([0, 0, 1]), 1) for i in range(20)]
    return fields


SPECS += [
    Spec("CNetThread_ReceivePackets", 0x0046ada0, "thiscall", [], presets=b2rp_world, eax_mask=0,
         virtuals={0x14: (0, {}, {"effect_eax": True}),
                   0x1c: (3, {1: 4}, {"masks": {0: 0, 2: 0}, "returns": lambda h: (h & ~0xFF) | (1 if h % 6 else 0)})},
         virtual_effects={0x14: b2rp_has_packets, 0x1c: b2rp_packet},
         callees={0x00434ec0: (1, "thiscall", lambda h: 0xFFFFFFFF if h % 5 == 0 else h % 20),
                  # the CRC: the packet's bytes it covers (only what the receive
                  # wrote; a short size makes the count wrap: the stack beyond)
                  0x0046dbd0: (2, "thiscall", "probe", b2rp_crc,
                               lambda m, ecx, a: (bytes(m.guest_read(a[0], min(4 * a[1], struct.unpack(
                                   "<I", bytes(m.guest_read(WORLD_BASE + 0x1f08, 4)))[0] - 4))), a[1])),
                  0x0046cbd0: b2rp_message(1), 0x0046d370: b2rp_message(1), 0x0046d6a0: b2rp_message(2),
                  0x0046d820: b2rp_message(1), 0x0046db40: b2rp_message(1), 0x0045c380: b2rp_message(2),
                  0x0046c8b0: b2rp_message(2), 0x0046d610: b2rp_message(2), 0x0046c8d0: b2rp_message(2),
                  0x0046d190: b2rp_message(2), 0x0046d7c0: b2rp_message(2), 0x0046b010: net_probe(1),
                  0x0046e290: net_probe()}),
]


# -- b2-part3: CLobbySession::vf00_sub48 (net/lobby_session_logout.cpp):
# the CRT's rand probed: below 32768 in three cases of four, as in the
# game, else 40000 or more, which only a probe can return (the drop path
# the game never reaches: its log and the address text's string, filled
# by the 0x5ecee0 probe, destroyed inline; the string code runs). The
# message's getters and CUDPSession::SendTo probed.
SPECS += [
    Spec("LobbyClient_CLobbySession_vf00_sub48", 0x005cbad0, "thiscall", [one_of(WORLD_BASE + 0x600)],
         globals=null_string_count,
         callees={0x0061f802: (0, "cdecl", lambda h: h % 32768 if h % 4 else 40000 + (h >> 8) % 30000),
                  0x00601550: net_probe(), 0x00601500: net_probe(),
                  0x0049f590: (0, "thiscall", lambda h: WORLD_BASE + 0x700),
                  0x005ee580: net_probe(3),
                  0x005ecee0: (2, "thiscall", "probe", ncs_empty_result, lambda m, ecx, a: (_stack_or(a[0]), a[1]))},
         # dead: the address text's inlined erase(0, npos) leaves length 0, so _Grow(0, false) is false
         # (0x5cbc17), and erase has split any shared buffer, so its free never only decrements a count
         # (0x5cbc37, 0x5cbc3b)
         exempt_blocks=(0x005cbc17, 0x005cbc37, 0x005cbc3b)),
]


# -- b2-part3: the CLobbySession members under the session's critical
# section with catch(...) rethrow (net/lobby_session_logout.cpp): JoinGroup,
# Logout, GetTextMessage. The session is the world: its section +0x4c,
# the protocol +0x54 / server id +0x58, the own player +0x5c at world 0x700
# (fake vtable at its +0 for Logout's delete; Folded_GetMember4 runs as
# code on it and on the group), the name +0x1a8 (member_strings; the
# string code runs), the String vector +0x1b8 (resize probed), the vectors
# +0xdc / +0xf8 (their resizes probed), the groups +0x11c (block +0x124,
# 0x11c-byte elements) and chat messages +0x154 (block +0x15c, 0x20-byte
# elements) with 0..3 fake-vtable elements or no block. IsConnectionLost,
# the section, the message constructors, the send and ~CLMGeneric probed
# (SESSION_SEND_CALLEES). The catch blocks are separate function starts
# (C++ exceptions only).
def b2l_world(rng, pool, args):
    fields = member_strings((0x1a8,))(rng, pool, args)
    fields += string_fields(rng, STRING_RESULT, SCRATCH + 14 * SCRATCH_SLOT_BYTES)[0]
    fields += [(0x4c, WORLD_BASE + 0x680, 4), (0x5c, rng.choice([0, WORLD_BASE + 0x700, WORLD_BASE + 0x700]), 4),
               (0x700, FAKE_VTABLE, 4), (0x1a4, rng.choice([0xFFFFFFFF, 5, rng.getrandbits(32)]), 4)]
    for vector, element, area in ((0x11c, 0x11c, 0x2000), (0x154, 0x20, 0x2800)):
        filled = rng.choice([0, 1, 3, rng.randrange(4)])
        block = 0 if rng.random() < 0.2 else WORLD_BASE + area
        fields += [(vector + 8, block, 4), (vector + 0xc, filled + rng.randrange(3), 4), (vector + 0x10, filled, 4),
                   (vector + 0x14, filled, 4)]
        fields += [(area + element * i, FAKE_VTABLE, 4) for i in range(4)]
    return fields


def b2l_copy_block(machine, ecx, args, h):
    machine.guest_write(ecx + 8, struct.pack("<I", 0 if h % 3 == 0 else WORLD_BASE + 0x3c00))
    return None


B2L_CALLEES = {**SESSION_SEND_CALLEES,
               0x0060d670: net_probe(), 0x0060d680: net_probe(),
               0x005da3b0: (1, "thiscall", "probe", ncs_empty_result, lambda m, ecx, a: (_stack_or(a[0]),)),  # GetName
               0x005da4e0: net_probe(),                                                     # GetAddress
               0x005e4e10: (5, "thiscall", "this", None, lambda m, ecx, a: (*a[:4], _stack_or(a[4]))),
               0x005e22d0: (0, "thiscall", "this"),                                         # CLMLogout
               0x005ea2c0: (1, "thiscall", "this"),                                         # CLMGetTextMessage
               0x00608ea0: net_probe(1),
               0x0040a580: (1, "thiscall", lambda h: h & 1),                                # String vector resize
               0x0040a380: (1, "thiscall", "probe", b2l_copy_block),                        # base_copy
               0x005df470: net_probe(1), 0x005deca0: net_probe(1)}

SPECS += [
    Spec("LobbyClient_CLobbySession_JoinGroup", 0x005ca430, "thiscall", [one_of(WORLD_BASE + 0x100), anything],
         presets=b2l_world, globals=null_string_count, callees=B2L_CALLEES,
         # dead: the inlined erase(0, npos) leaves length 0, so _Grow(0, false) is false (0x5ca56d), and erase
         # has split any shared buffer, so the free never only decrements a count (0x5ca586, 0x5ca58a)
         exempt_blocks=(0x005ca56d, 0x005ca586, 0x005ca58a)),
    Spec("LobbyClient_CLobbySession_Logout", 0x005c5e80, "thiscall", [], presets=b2l_world,
         globals=null_string_count, callees=B2L_CALLEES, virtuals={0x00: 1},
         # dead: the compiler's null test of the constant text 0x7a7868 (the assignment's null-pointer branch)
         exempt_blocks=(0x005c5f7a, 0x005c5f9c)),
    Spec("LobbyClient_CLobbySession_GetTextMessage", 0x005cb4d0, "thiscall",
         [one_of(5, 0xFFFFFFFF, 7), one_of(STRING_RESULT_PTR), one_of(WORLD_BASE + 0x400)],
         presets=b2l_world, globals=null_string_count, callees=B2L_CALLEES, eax_mask=0xFF,
         # dead: the compiler's null tests of the constant text 0x7a7868 (the assignments' null-pointer
         # branches)
         exempt_blocks=(0x005cb59b, 0x005cb625, 0x005cb716, 0x005cb738)),
]


# -- b2-part3: CLobbySession::SendPrivateChatMessage / AnswerPrivateChat /
# LeaveGroup (net/lobby_session_chats.cpp). The session at world 0 as for
# ClosePrivateChat: the private chats' vector +0x138 (fake vtable: slot 3
# find writes an index, slot 1 the empty vector's grow; block +0x140 at
# world 0x2000 with 0x17c-byte fake-vtable chats, filled +0x148, length
# +0x14c 0..3), the own player +0x5c and the group at world 0x700 / 0x100
# (Folded_GetMember4 runs as code); the chat members, the message
# constructors, the send, AddChatMessage, the checked index and the
# section probed (CLOSE_CHAT_CALLEES and SESSION_SEND_CALLEES).
def b2c_world(rng, pool, args):
    length = rng.choice([0, 1, 3, rng.randrange(4)])
    fields = [(0x138, FAKE_VTABLE, 4), (0x140, WORLD_BASE + 0x2000, 4), (0x144, length + rng.randrange(2), 4),
              (0x148, length, 4), (0x14c, length, 4), (0x5c, WORLD_BASE + 0x700, 4), (0x4c, WORLD_BASE + 0x680, 4)]
    fields += [(0x2000 + 0x17c * i, FAKE_VTABLE, 4) for i in range(4)]
    return fields


def b2c_find(machine, ecx, args, h):
    length = struct.unpack("<I", bytes(machine.guest_read(ecx + 0x14, 4)))[0]
    machine.guest_write(args[2], struct.pack("<I", h % length if length and h % 5 else (h >> 8) & 0xFFFFFFFF))
    return 0 if h % 4 == 0 else 1


B2C_CALLEES = {**SESSION_SEND_CALLEES, **CLOSE_CHAT_CALLEES,
               0x005e2ad0: (4, "thiscall", "this", None, _chat_local_args),   # CLMChatMessage2
               0x005dc760: (0, "thiscall", lambda h: WORLD_BASE + 0x900 + 4 * (h % 64)),  # the partner's id
               0x005dc210: (4, "thiscall", "this", None, _chat_local_args),   # CChatMessage
               0x005cbd00: (1, "thiscall", "probe", None, _chat_local_args),  # AddChatMessage
               0x005dc350: net_probe(),                                       # ~CChatMessage
               0x005e1dd0: (2, "thiscall", "this"),                           # CLMResult
               0x0044db00: (1, "thiscall", lambda h: h % 4),                  # base_index_check
               0x0044d9e0: (1, "thiscall", lambda h: h & 1),                  # bare_resize
               0x005dc800: net_probe(),                                       # SetFlag174
               0x005e7af0: (2, "thiscall", "this"),                           # CLMRemovePlayerFromGroup
               0x005bac80: net_probe(), 0x00606ac0: (1, "thiscall", _rcv_al)}  # the chat's field, EqualField4

SPECS += [
    Spec("LobbyClient_CLobbySession_SendPrivateChatMessage", 0x005c9f60, "thiscall", [anything, anything],
         presets=b2c_world, callees=B2C_CALLEES, virtuals={0x0c: (3, {2: 4}, {"effect_eax": True})},
         virtual_effects={0x0c: b2c_find}, eax_mask=0),
    Spec("LobbyClient_CLobbySession_AnswerPrivateChat", 0x005ca210, "thiscall", [anything, one_of(0, 1, 0x100, 0xff)],
         presets=b2c_world, callees=B2C_CALLEES,
         virtuals={0x0c: (3, {2: 4}, {"effect_eax": True}), 0x04: 1}, virtual_effects={0x0c: b2c_find},
         # dead: the clamp after the inlined resize of an empty vector (length 0, never above 1)
         exempt_blocks=(0x005ca318, 0x005ca3a5)),
    Spec("LobbyClient_CLobbySession_LeaveGroup", 0x005ca5e0, "thiscall", [one_of(WORLD_BASE + 0x100)],
         presets=b2c_world, callees=B2C_CALLEES, virtuals={0x00: 1, 0x04: 1},
         # dead: the inlined operator[] and RemoveAt range checks on the private chats (the index stays below
         # the re-read length +0x14c)
         exempt_blocks=(0x005ca67e, 0x005ca682, 0x005ca69c, 0x005ca6a8, 0x005ca6ad, 0x005ca6b0, 0x005ca6bc, 0x005ca6c0,
                        0x005ca6c4, 0x005ca6c8, 0x005ca6ca, 0x005ca6fe, 0x005ca718, 0x005ca71c, 0x005ca720, 0x005ca722)),
]


# -- b2-part3: CLobbySession::CreateGroup (net/lobby_create_group.cpp):
# the group and parent at world 0x100 / 0x140 (Folded_GetMember4 runs as
# code), the lock / connection test / send / ~CLMGeneric probed
# (SESSION_SEND_CALLEES); CGroupInfo's constructor probed with an effect
# that gives its host string (+0x14) an empty or short text, the
# CLMAddGroupToGroup constructor probed with its string and info
# arguments recorded as "local"; the string code runs (with
# null_string_count varied).
def b2g_info(machine, ecx, args, h):
    ncs_string_at(machine, ecx + 0x14, h)
    return ecx


SPECS += [
    Spec("LobbyClient_CLobbySession_CreateGroup", 0x005cab50, "thiscall",
         [one_of(WORLD_BASE + 0x100), one_of(WORLD_BASE + 0x140)], globals=null_string_count,
         callees={**SESSION_SEND_CALLEES,
                  0x005e2d20: (0, "thiscall", "probe", b2g_info),
                  0x005e2d60: (8, "thiscall", "this", None, _chat_local_args)},
         # dead: the local string is only ever assigned the empty text 0x7a7868, so its inlined erase finds no
         # characters
         exempt_blocks=(0x005caee2, 0x005caf0c), eax_mask=0),
]


# -- b2-part3: CMenuSharedData::RequestCreateSessionTCP / ConnectToLobby
# (net/menu_shared_create_tcp.cpp, menu_shared_lobby_connect.cpp): the
# shared data as for the request specs above (msr_world, MSR_CALLEES; the
# string code runs), RequestCreateSession probed. ConnectToLobby: operator
# new failing in some cases; the configuration's server list (Object3C)
# a world vector at 0x400; the local copy's base_copy probed with an
# effect that fills 0..3 strings (empty or short texts) into the local's
# block, so the inline destruction runs the string code on them; the lock,
# NewSession, the lobby manager call, Dword28 and CGroup::Clear probed.
def b2cl_copy(machine, ecx, args, h):
    block = struct.unpack("<I", bytes(machine.guest_read(ecx + 8, 4)))[0]
    count = h % 4 if block else 0
    for i in range(count):
        ncs_string_at(machine, block + 16 * i, h >> (3 + i))
    machine.guest_write(ecx + 0x10, struct.pack("<I", count))
    return None


SPECS += [
    Spec("CMenuSharedData_RequestCreateSessionTCP", 0x00467c80, "thiscall", [MSR_STRING_ARG, MSR_STRING_ARG],
         presets=msr_world, globals=null_string_count, callees={**MSR_CALLEES, 0x00467900: net_probe(2)},
         # dead: the local string is assigned the empty text 0x7a7868 (no buffer), so its inline destruction
         # finds nothing to free
         exempt_blocks=(0x00467d74, 0x00467d7e, 0x00467d82, 0x00467d88)),
    Spec("CMenuSharedData_ConnectToLobby", 0x004676e0, "thiscall", [], new_fails=0.1, globals=null_string_count,
         callees={0x004672d0: net_probe(), 0x0060da00: net_probe(1), 0x0060da20: net_probe(),
                  0x00412110: (0, "thiscall", lambda h: WORLD_BASE + 0x400),
                  0x0040a580: (1, "thiscall", lambda h: h & 1),
                  0x0040a380: (1, "thiscall", "probe", b2cl_copy),
                  0x005dcbd0: net_probe(), 0x004120a0: net_probe(), 0x00450e60: net_probe(3),
                  0x005dadf0: net_probe()},
         # dead: the local vector is new (length 0) when the inlined operator= resizes it to 0
         exempt_blocks=(0x0046778e,), eax_mask=0),
]


# -- b2-part3: CNetThread::CheckPlayersOverdue / BroadcastCorrectExecuteTo
# (net/net_thread_overdue.cpp, net_thread_broadcast_execute.cpp): the id
# vector pattern (B2A_CALLEES, ids 0..2; the index check 0x428ee0 runs),
# the thread's time fields near "now" (+0x378) so that both sides of the
# 5,000 / 30,000 ms limits occur; per-player bytes +0x23d / +0x364 and
# dwords +0x268 / +0x314. BroadcastCorrectExecuteTo: CorrectExecuteTo and
# the CRC probed with the message by contents, the packet (12 bytes)
# through the local player (+0x98, stub slot 4) by contents.
def b2o_world(rng, pool, args):
    now = rng.choice([100000, 5000, rng.getrandbits(32)])
    def near():
        return (now - rng.choice([0, 4999, 5000, 5001, 29999, 30000, 30001, 40000, rng.getrandbits(32)])) & 0xFFFFFFFF
    fields = [(0x378, now, 4), (0xa4, rng.choice([0, 1]), 1), (0x9c, rng.randrange(3), 4),
              (0xa8, rng.randrange(20), 4), (0x30c, rng.choice([0, 1]), 1), (0x310, near(), 4), (0xe70, near(), 4),
              (0x98, WORLD_BASE + 0x600, 4)] + b2_stub_object(0x600, 0x10)
    fields += [(0x23d + i, rng.choice([0, 1, 1]), 1) for i in range(20)]
    fields += [(0x364 + i, rng.choice([0, 1, 1, 1]), 1) for i in range(20)]
    fields += [(0x268 + 4 * i, near(), 4) for i in range(20)]
    fields += [(0x314 + 4 * i, rng.choice([0, 7, rng.getrandbits(32)]), 4) for i in range(20)]
    return fields


SPECS += [
    Spec("CNetThread_CheckPlayersOverdue", 0x0046bd40, "thiscall", [], presets=b2o_world, eax_mask=0xFF,
         callees=B2A_CALLEES,
         # dead: the local id vector is new (length 0) when the inlined operator= resizes it to 0 (0x46bdbc);
         # the inlined operator[] range checks (the loop index stays below the length)
         exempt_blocks=(0x0046bdbc, 0x0046be1f, 0x0046be23, 0x0046be3b, 0x0046be4a, 0x0046be4e, 0x0046be66, 0x0046be6a,
                        0x0046be6e, 0x0046be70, 0x0046be9f, 0x0046bea3, 0x0046bebb, 0x0046beca, 0x0046bece, 0x0046bee6,
                        0x0046beea, 0x0046beee, 0x0046bef0)),
    Spec("CNetThread_BroadcastCorrectExecuteTo", 0x0046f250, "thiscall", [], presets=b2o_world,
         callees={**B2A_CALLEES,
                  0x0046d820: (1, "thiscall", "probe", None, b2n_contents(8)),
                  0x0046dbd0: (2, "thiscall", "probe", None, b2n_contents(8)),
                  B2_STUB_SEND: (4, "thiscall", "probe", None, b2_packet_record(lambda n: ()))},
         # dead: the local id vector is new (length 0) when the inlined operator= resizes it to 0 (0x46f2e0);
         # the inlined operator[] range checks (the loop index stays below the length)
         exempt_blocks=(0x0046f2e0, 0x0046f358, 0x0046f35c, 0x0046f374, 0x0046f383, 0x0046f387, 0x0046f39f, 0x0046f3a3,
                        0x0046f3a7, 0x0046f3a9, 0x0046f3d7, 0x0046f3db, 0x0046f3f3, 0x0046f402, 0x0046f406, 0x0046f41e,
                        0x0046f422, 0x0046f426, 0x0046f428), eax_mask=0),
]


# -- b2-part3: CNetThread::OnNetAcknowledge (net/net_thread_acknowledge.cpp).
# The message at world 0x400 (bytes +4, +5 from a small set), ttp_refused
# +0x30c mostly clear; the pending packets (+0x198: fake vtable, slot 3 the
# find writing an index; data +0x1a0 at world 0x1000, 0..4 packets at
# 0x1100 + 0x40 * i whose data (+0) at 0x1400 + 0x20 * i carries bytes +4,
# +5 from the same set, so that some match), the packet members
# (IsAcknowledged / Acknowledge AL, the send time, the data's free) and the
# ping handler probed.
def b2ack_world(rng, pool, args):
    pick = lambda: rng.choice([0, 1, 2])
    length = rng.choice([0, 1, 2, 4, rng.randrange(5)])
    fields = [(0x30c, rng.choice([0, 0, 0, 1]), 1), (0x404, pick(), 1), (0x405, pick(), 1),
              (0x198, FAKE_VTABLE, 4), (0x1a0, WORLD_BASE + 0x1000, 4), (0x1a4, length + rng.randrange(2), 4),
              (0x1a8, length, 4), (0x1ac, length, 4)]
    for i in range(4):
        fields += [(0x1000 + 4 * i, WORLD_BASE + 0x1100 + 0x40 * i, 4), (0x1100 + 0x40 * i, WORLD_BASE + 0x1400 + 0x20 * i, 4),
                   (0x1404 + 0x20 * i, pick(), 1), (0x1405 + 0x20 * i, pick(), 1)]
    return fields


SPECS += [
    Spec("CNetThread_OnNetAcknowledge", 0x0046d190, "thiscall", [one_of(WORLD_BASE + 0x400), between(0, 20)],
         presets=b2ack_world, eax_mask=0,  # Step ignores it
         virtuals={0x0c: (3, {0: 4, 2: 4}, {"effect_eax": True}), 0x04: 1}, virtual_effects={0x0c: udp_find_effect},
         callees={0x0049d8c0: (1, "thiscall", _rcv_al), 0x0049d8f0: net_probe(), 0x0046ec90: net_probe(2),
                  0x0049d890: (1, "thiscall", _rcv_al), 0x0049d870: net_probe(), 0x00429a00: net_probe(1)},
         # dead: the inlined operator[] range checks on the pending packets (the loop index stays below the
         # length it checks against)
         exempt_blocks=(0x0046d20a, 0x0046d20e, 0x0046d228, 0x0046d234, 0x0046d239, 0x0046d23c, 0x0046d248, 0x0046d24c,
                        0x0046d250, 0x0046d254, 0x0046d256)),
]


# -- b2-part3: CNetThread::OnLogicCurrentStep (net/net_thread_tick_message.cpp).
# The message at world 0x400 (tick +4 near last_step +0x224), the skip map
# +0xc8 probed: base_find 0x60bab0 answers the node at world 0x201c (its
# vector at 0x2000) when the case's flag byte 0x1f00 is set (null in one
# call of four), else null; base_insert 0x60bbe0 that node (null, a failed
# allocation, in one call of eight). The vector: data at 0x2100,
# 0..3 pointers to element blocks at 0x2200 + 0x10 * i, each pointing at a
# message (0x2300 + 0x20 * i) with its size byte; the index check 0x428ee0
# runs as code; MessageQueue::Push, the element free 0x49d980, the resize
# and base_remove probed.
def b2lc_world(rng, pool, args):
    last = rng.choice([5, 100, rng.getrandbits(32)])
    tick = (last + rng.choice([-2, -1, 0, 1, 5])) & 0xFFFFFFFF
    length = rng.choice([0, 1, 3, rng.randrange(4)])
    fields = [(0x404, tick, 4), (0x224, last, 4), (0x9c, rng.randrange(20), 4), (0x88, rng.choice([0, 1]), 1),
              (0x8a, rng.choice([0, 1]), 1), (0x8c, rng.choice([(tick + 1) & 0xFFFFFFFF, 7]), 4),
              (0x1f00, rng.choice([0, 1, 1]), 1), (0x2008, WORLD_BASE + 0x2100, 4), (0x200c, 4, 4),
              (0x2010, length, 4), (0x2014, length, 4)]
    for i in range(4):
        fields += [(0x2100 + 4 * i, WORLD_BASE + 0x2200 + 0x10 * i, 4), (0x2200 + 0x10 * i, WORLD_BASE + 0x2300 + 0x20 * i, 4),
                   (0x2302 + 0x20 * i, rng.choice([4, 8, 12, 0x20]), 1)]
    return fields


def b2lc_find(machine, ecx, args, h):
    if not machine.guest_read(WORLD_BASE + 0x1f00, 1)[0] or h % 4 == 0:
        return 0
    return WORLD_BASE + 0x201c


SPECS += [
    Spec("CNetThread_OnLogicCurrentStep", 0x0046c170, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=b2lc_world,
         callees={0x0060bab0: (1, "thiscall", "probe", b2lc_find, lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),
                  0x0060bbe0: (1, "thiscall", lambda h: 0 if h % 8 == 0 else WORLD_BASE + 0x201c, None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),
                  0x004309c0: (3, "thiscall", "probe", None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 4 * min(a[1], 8))), *a[1:])),
                  0x0049d980: net_probe(), 0x00429a00: net_probe(1), 0x0060be20: (1, "thiscall", "probe", None,
                                                                                   lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),))}, eax_mask=0),
]


# -- b2-part3: CNetThread::OnNetRequest (net/net_thread_request.cpp): the
# message at world 0x400 (size byte +2 a multiple of 4, bytes +4 / +5 from
# the small set) and the pending packets as for OnNetAcknowledge; operator
# new failing in some cases (ThrowOutOfMemory a throw probe);
# MinActivePlayerStep, the CAnnounceType constructor, insertAt
# 0x428d10 and OnNetAnnounce probed (the announce by contents).
def b2req_world(rng, pool, args):
    return b2ack_world(rng, pool, args) + [(0x402, 4 * rng.randint(3, 8), 1), (0x224, rng.getrandbits(32), 4),
                                           (0x22c, rng.choice([0, 3, rng.getrandbits(32)]), 4)]


SPECS += [
    Spec("CNetThread_OnNetRequest", 0x0046c8d0, "thiscall", [one_of(WORLD_BASE + 0x400), between(0, 20)],
         presets=b2req_world, eax_mask=0, new_fails=0.2, new_fails_size=(0x30, None),  # Step ignores EAX
         # dead: the inlined operator[]'s out-of-range code (the loop index
         # stays below the length it checks against)
         exempt_blocks=(0x0046c952, 0x0046c956, 0x0046c96b, 0x0046c978, 0x0046c97c, 0x0046c990, 0x0046c994,
                        0x0046c998, 0x0046c99a, 0x0046c9c7, 0x0046c9cb, 0x0046c9e0, 0x0046c9ed, 0x0046c9f1,
                        0x0046ca05, 0x0046ca09, 0x0046ca0d, 0x0046ca0f),
         virtuals={0x0c: (3, {0: 4, 2: 4}, {"effect_eax": True}), 0x04: 1}, virtual_effects={0x0c: udp_find_effect},
         callees={0x0046dc60: (0, "thiscall", lambda h: (5, 0xFFFFFFFF, h & 0xFFFFFFFF, 1000)[h % 4]),
                  0x0049d820: (3, "thiscall", "this"),
                  0x00428d10: (2, "thiscall", "probe", None, lambda m, ecx, a: (a[0], bytes(m.guest_read(a[1], 4)))),
                  0x0046cbd0: (1, "thiscall", "probe", None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 0x24)),)),
                  0x00610960: (1, "thiscall", "throw"), 0x00437fe0: net_probe(1)}),
]


# -- b2-part3: CNetThread::OnNetExecuteTo (net/net_thread_execute_to.cpp):
# the message at world 0x400 (+4 near last_step +0x224), ttp_refused
# mostly clear; the execute list +0x1b4 (data +0x1bc at world 0x1000,
# length +0x1c8 0..4: entries at 0x1100 + 0x10 * i {data at 0x1400 +
# 0x20 * i (byte +4 the local index or not), step near last_step}); the
# request list +0x17c (fake vtable, slot 3 the find; data +0x184 at world
# 0x1800, length +0x190; requests null or fake-vtable objects); operator
# new failing in some cases; the CRequestType constructor probed (its
# effect gives the key the fake vtable), the entry removal 0x4730c0
# probed with an effect that shortens the list, the data free probed.
def b2ex_world(rng, pool, args):
    last = rng.choice([10, 1000, rng.getrandbits(32)])
    near = lambda: (last + rng.choice([-1, 0, 1, 3])) & 0xFFFFFFFF
    length = rng.choice([0, 1, 2, 4, rng.randrange(5)])
    requests = rng.choice([0, 1, 3])
    fields = [(0x30c, rng.choice([0, 0, 0, 1]), 1), (0x404, near(), 4), (0x224, last, 4), (0x9c, 1, 4),
              (0x1bc, WORLD_BASE + 0x1000, 4), (0x1c0, length + 1, 4), (0x1c4, length, 4), (0x1c8, length, 4),
              (0x17c, FAKE_VTABLE, 4), (0x184, WORLD_BASE + 0x1800, 4), (0x188, requests + 1, 4),
              (0x18c, requests, 4), (0x190, requests, 4)]
    for i in range(4):
        fields += [(0x1000 + 4 * i, 0 if rng.random() < 0.1 else WORLD_BASE + 0x1100 + 0x10 * i, 4),
                   (0x1100 + 0x10 * i, WORLD_BASE + 0x1400 + 0x20 * i, 4), (0x1104 + 0x10 * i, near(), 4),
                   (0x1404 + 0x20 * i, rng.choice([1, 1, 0, 2]), 1),
                   (0x1800 + 4 * i, 0 if rng.random() < 0.2 else WORLD_BASE + 0x1900 + 0x10 * i, 4),
                   (0x1900 + 0x10 * i, FAKE_VTABLE, 4)]
    return fields


def b2ex_key(machine, ecx, args, h):
    machine.guest_write(ecx, struct.pack("<I", FAKE_VTABLE))
    return ecx


def b2ex_remove(machine, ecx, args, h):
    filled, length = struct.unpack("<II", bytes(machine.guest_read(ecx + 0x10, 8)))
    if length:
        machine.guest_write(ecx + 0x10, struct.pack("<II", max(filled - 1, 0), length - 1))
    return None


SPECS += [
    Spec("CNetThread_OnNetExecuteTo", 0x0046d370, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=b2ex_world,
         eax_mask=0, new_fails=0.1,  # Step ignores EAX
         virtuals={0x0c: (3, {0: 4, 2: 4}, {"effect_eax": True}), 0x00: 1, 0x04: 1}, virtual_effects={0x0c: udp_find_effect},
         callees={0x0049d7b0: (2, "thiscall", "probe", b2ex_key), 0x00610960: (1, "thiscall", "throw"),
                  0x004730c0: (1, "thiscall", "probe", b2ex_remove), 0x0049d980: net_probe(),
                  0x00437fe0: net_probe(1)},
         # dead: the inlined operator[] / RemoveAt range checks of the execute list (the walk's index stays
         # below its length +0x1c8, which only the removal at the end of a round changes)
         exempt_blocks=(0x0046d3fe, 0x0046d402, 0x0046d417, 0x0046d424, 0x0046d428, 0x0046d43c, 0x0046d440, 0x0046d444,
                        0x0046d446, 0x0046d577, 0x0046d58b, 0x0046d58f, 0x0046d593, 0x0046d595)),
]


# -- b2-part3: CNetThread::OnLogicRequest / SendStepMessages
# (net/net_thread_command_message.cpp, net_thread_send_steps.cpp).
# OnLogicRequest: the message at world 0x400 (size byte +2 4..0x20), the
# flags +0x88 / +0xa4 / +0x30c, the pointer vectors +0x160 and +0x17c
# (data at world 0x1000 / 0x1200, length 0..4, capacity length or more,
# grow 0 or 5; resize 0x429a00 probed AL 0/1); operator new failing in
# some cases (ThrowOutOfMemory a throw probe), the packet constructor
# 0x49d760 and OnNetRequest probed (the copy by contents).
# SendStepMessages: the host byte +0xa4, the id vector pattern
# (B2A_CALLEES; the index check runs), the pending vector +0x198 (data at
# world 0x1000 -> 0x1100 -> 0x1200, whose dword +6 is the first step), and
# every member probed: CheckPlayersOverdue (AL), FillPingInfo, PostStatus,
# OnNetExecuteTo and the bundlers with the step message by contents (its
# flag dword by its low byte: the upper bytes are the original's frame
# leftovers, known difference).
def b2lr_world(rng, pool, args):
    fields = [(0x402, 4 * rng.randint(1, 8), 1), (0x88, rng.choice([0, 1]), 1), (0xa4, rng.choice([0, 1]), 1),
              (0x30c, rng.choice([0, 1]), 1), (0x9c, rng.randrange(20), 4), (0x1d0, rng.getrandbits(8), 1)]
    for vector, data in ((0x160, 0x1000), (0x17c, 0x1200)):
        length = rng.choice([0, 1, 4, rng.randrange(5), 0xFFFFFFFF])  # -1: the append's signed clamp
        fields += [(vector, FAKE_VTABLE, 4), (vector + 8, rng.choice([WORLD_BASE + data, WORLD_BASE + data, 0]), 4),
                   (vector + 0xc, (length + rng.choice([0, 0, 1, 3])) & 0xFFFFFFFF, 4), (vector + 0x10, length, 4),
                   (vector + 0x14, length, 4), (vector + 0x18, rng.choice([0, 5, 5]), 4)]
    return fields


def b2ss_world(rng, pool, args):
    length = rng.choice([0, 1, 2])
    fields = b2o_world(rng, pool, args) + [
        (0x224, rng.choice([10, 1000, rng.getrandbits(32)]), 4), (0x228, rng.choice([0, 3, rng.getrandbits(32)]), 4),
        (0x198, FAKE_VTABLE, 4), (0x1a0, WORLD_BASE + 0x1000, 4), (0x1a4, 4, 4), (0x1a8, length, 4), (0x1ac, length, 4),
        (0x1000, WORLD_BASE + 0x1100, 4), (0x1100, WORLD_BASE + 0x1200, 4),
        (0x1206, rng.choice([0, 1, 11, 1001, rng.getrandbits(32)]), 4)]
    fields += [(0x251 + i, rng.choice([0, 0, 1]), 1) for i in range(20)]
    return fields


SPECS += [
    Spec("CNetThread_OnLogicRequest", 0x0046c3d0, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=b2lr_world,
         eax_mask=0, new_fails=0.2, new_fails_size=(0x14, None), virtuals={0x04: 1},
         callees={0x00610960: (1, "thiscall", "throw"), 0x0049d760: (2, "thiscall", "this"),
                  0x00429a00: (1, "thiscall", lambda h: h & 1),
                  0x0046c8d0: (2, "thiscall", "probe", None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 0x24)), a[1]))}),
    Spec("CNetThread_SendStepMessages", 0x0046b270, "thiscall", [], presets=b2ss_world, eax_mask=0,
         callees={**B2A_CALLEES,
                  0x0046dc60: (0, "thiscall", lambda h: (5, 0xFFFFFFFF, h & 0xFFFFFFFF, 1000)[h % 4]),
                  0x0046bd40: (0, "thiscall", _rcv_al), 0x0046bfe0: (1, "thiscall", "probe", None, _rcv_local),
                  0x0046db40: (1, "thiscall", "probe", None, _rcv_local),
                  0x0046d370: (1, "thiscall", "probe", None, b2n_contents(8)),
                  0x0046b5d0: (4, "thiscall", "probe", None,
                               lambda m, ecx, a: (a[0], bytes(m.guest_read(a[1], 8)), a[2] & 0xFF, _stack_or(a[3]))),
                  0x0046b940: (2, "thiscall", "probe", None, _rcv_local)},
         # dead: the inlined operator[] range checks on the local id vector (the loop index stays below its
         # length)
         exempt_blocks=(0x0046b447, 0x0046b44b, 0x0046b465, 0x0046b474, 0x0046b478, 0x0046b491, 0x0046b495, 0x0046b499,
                        0x0046b49b, 0x0046b4ca, 0x0046b4ce, 0x0046b4ed, 0x0046b4fb, 0x0046b501, 0x0046b505, 0x0046b516,
                        0x0046b51a, 0x0046b51e, 0x0046b522, 0x0046b524)),
]


# -- b2-part3: CNetThread::BundleNetDataServer / BundleNetDataClient
# (net/net_thread_bundle_server.cpp, net_thread_bundle_client.cpp). The
# packet vectors hold objects whose record (size byte +2 a multiple of 4,
# up to 0xfc, so that the 125-dword limit is reached) lies in its own
# 0x100-byte slot; the server's pending vector +0x198 (data at world
# 0x1000, objects at 0x1100 + 0x40 * i, records +0 at 0x2000 + 0x100 * i),
# the client's outgoing vector +0x160 (data 0x1000, objects 0x1100 +
# 0x40 * i, records +4 at 0x2000 + 0x100 * i) and execute list +0x1b4
# (data 0x1800, objects 0x1900 + 0x40 * i, records +0 at 0x2800 + 0x100 *
# i); the index check runs; the packet members, the CRC (its dwords by
# contents) and the player lookup probed; the packet sent twice through
# +0x98 (stub slot 4) by contents.
def b2b_world(rng, pool, args):
    fields = [(0x30c, rng.choice([0, 0, 1]), 1), (0x88, rng.choice([0, 1]), 1), (0x9c, rng.randrange(20), 4),
              (0xa0, WORLD_BASE + 0x880, 4), (0x402, 4 * rng.randint(1, 6), 1), (0x98, WORLD_BASE + 0x600, 4)]
    fields += b2_stub_object(0x600, 0x10)
    for vector, data, objects, link, records in ((0x198, 0x1000, 0x1100, 0, 0x2000), (0x160, 0x1000, 0x1100, 4, 0x2000),
                                                 (0x1b4, 0x1800, 0x1900, 0, 0x2800)):
        length = rng.choice([0, 1, 3, 6, rng.randrange(7)])
        fields += [(vector + 8, WORLD_BASE + data, 4), (vector + 0xc, 8, 4), (vector + 0x10, length, 4),
                   (vector + 0x14, length, 4)]
        for i in range(6):
            fields += [(data + 4 * i, WORLD_BASE + objects + 0x40 * i, 4),
                       (objects + 0x40 * i + link, WORLD_BASE + records + 0x100 * i, 4),
                       (records + 0x100 * i + 2, rng.choice([4, 8, 0x40, 0xfc, 4 * rng.randint(1, 63)]), 1)]
    return fields


B2B_CALLEES = {
    0x0049d8c0: (1, "thiscall", _rcv_al), 0x0049d8d0: net_probe(1), 0x0049d8e0: net_probe(1),
    0x0046dbd0: (2, "thiscall", "probe", None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 4 * min(a[1], 1000))), a[1])),
    0x00471590: (1, "thiscall", lambda h: WORLD_BASE + 0x880),
    B2_STUB_SEND: (4, "thiscall", "probe", None, b2_packet_record(lambda n: ())),
}

SPECS += [
    Spec("CNetThread_BundleNetDataServer", 0x0046b5d0, "thiscall",
         [between(0, 20), one_of(WORLD_BASE + 0x400), one_of(0, 1, 0x100, 0xcccccc01), one_of(WORLD_BASE + 0x500)],
         presets=b2b_world, eax_mask=0, callees=B2B_CALLEES,
         # dead: the inlined operator[] range checks on the pending packets (the index stays below the length
         # +0x1ac it checks against)
         exempt_blocks=(0x0046b717, 0x0046b71b, 0x0046b730, 0x0046b73d, 0x0046b741, 0x0046b755, 0x0046b759, 0x0046b75d,
                        0x0046b75f, 0x0046b776, 0x0046b77a, 0x0046b78f, 0x0046b79c, 0x0046b7a0, 0x0046b7b4, 0x0046b7b8,
                        0x0046b7bc, 0x0046b7be, 0x0046b800, 0x0046b804, 0x0046b819, 0x0046b826, 0x0046b82a, 0x0046b83e,
                        0x0046b842, 0x0046b846, 0x0046b848)),
    Spec("CNetThread_BundleNetDataClient", 0x0046b940, "thiscall", [anything, anything], presets=b2b_world,
         eax_mask=0, callees=B2B_CALLEES,
         # dead: the inlined operator[] range checks on the outgoing packets and the execute list (each index
         # stays below the length it checks against)
         exempt_blocks=(0x0046bad5, 0x0046bad9, 0x0046baf3, 0x0046baff, 0x0046bb04, 0x0046bb07, 0x0046bb14, 0x0046bb18,
                        0x0046bb1c, 0x0046bb20, 0x0046bb22, 0x0046bb4e, 0x0046bb52, 0x0046bb67, 0x0046bb73, 0x0046bb78,
                        0x0046bb7b, 0x0046bb8c, 0x0046bb90, 0x0046bb94, 0x0046bb98, 0x0046bb9a, 0x0046bbb3, 0x0046bbb7,
                        0x0046bbd1, 0x0046bbdd, 0x0046bbe2, 0x0046bbe5, 0x0046bbf2, 0x0046bbf6, 0x0046bbfa, 0x0046bbfe,
                        0x0046bc00, 0x0046bc3f, 0x0046bc43, 0x0046bc5d, 0x0046bc69, 0x0046bc6e, 0x0046bc71, 0x0046bc7e,
                        0x0046bc82, 0x0046bc86, 0x0046bc8a, 0x0046bc8c)),
]


# -- b2-part3: CPlayerProtocol::TakeInSequence (net/protocol_take_in_sequence.cpp):
# the out-of-order vector +0x15c and the acknowledgement vector +0x178
# (fake vtables: slot 3 find / insert position writes an index; data at
# world 0x1000 / 0x1100 with ids near +0x194, lengths 0..4); the index
# check runs, RemoveAt 0x60b1e0 probed (its effect shortens the vector),
# insertAt 0x428d10 probed with the id by contents; msgid UINT_MAX now and
# then (the failed check: ThrowDataError runs as code and ends the run).
def b2tis_world(rng, pool, args):
    last = rng.choice([0, 5, rng.getrandbits(32)])
    fields = [(0x194, last, 4), (0x270, rng.choice([0, 2, 9]), 4)]
    for vector, data in ((0x15c, 0x1000), (0x178, 0x1100)):
        length = rng.choice([0, 1, 2, 4, rng.randrange(5)])
        fields += [(vector, FAKE_VTABLE, 4), (vector + 8, WORLD_BASE + data, 4), (vector + 0xc, 8, 4),
                   (vector + 0x10, length, 4), (vector + 0x14, length, 4)]
        fields += [(data + 4 * i, (last + rng.choice([1, 1, 2, 3])) & 0xFFFFFFFF, 4) for i in range(4)]
    return fields


def b2tis_find(machine, ecx, args, h):
    length = struct.unpack("<I", bytes(machine.guest_read(ecx + 0x14, 4)))[0]
    machine.guest_write(args[2], struct.pack("<I", h % (length + 1)))
    return 0 if h % 3 == 0 else 1


SPECS += [
    Spec("Lobby_CPlayerProtocol_TakeInSequence", 0x00605a40, "thiscall",
         [lambda rng, pool: rng.choice([0xFFFFFFFF, 0, 1, 2, 3, 4, 5, 6, 7, rng.getrandbits(32)])],
         presets=b2tis_world, eax_mask=0xFF,
         virtuals={0x0c: (3, {0: 4, 2: 4}, {"effect_eax": True})}, virtual_effects={0x0c: b2tis_find},
         callees={0x0060b1e0: (1, "thiscall", "probe", b2ex_remove),
                  0x00428d10: (2, "thiscall", "probe", None, lambda m, ecx, a: (a[0], bytes(m.guest_read(a[1], 4))))},
         # dead: the empty-vector branch of the inlined RemoveAt (the loop runs only while the out-of-order
         # vector's length is above 0)
         exempt_blocks=(0x00605c73,)),
]


# -- b2-part3: CLobbyProtocol::SendProtocolMessage (net/protocol_send_message.cpp):
# the protocol is the world: the player index +0x20 (fake vtable: slot 3
# the find writing an index, slot 1 the empty vector's grow; data +0x28
# at world 0x400 with 12-byte entries whose protocol (+8) is at 0x800 +
# 0x300 * i, length +0x34 0..4), the listener +0x3c at 0x600 (fake
# vtable, slot 0 with the local block, masked); the block's members,
# GetId (0..7) / GetSize, the probe index's constructor / destructor,
# bare_resize and CPlayerProtocol::Send probed.
def b2sm_world(rng, pool, args):
    length = rng.choice([0, 1, 2, 4, rng.randrange(5)])
    fields = [(0x20, FAKE_VTABLE, 4), (0x28, WORLD_BASE + 0x400, 4), (0x2c, length + rng.randrange(2), 4),
              (0x30, length, 4), (0x34, length, 4), (0x3c, WORLD_BASE + 0x600, 4), (0x600, FAKE_VTABLE, 4)]
    for i in range(4):
        fields += [(0x404 + 12 * i, rng.getrandbits(32), 4), (0x408 + 12 * i, WORLD_BASE + 0x800 + 0x300 * i, 4)]
    return fields


def b2sm_find(machine, ecx, args, h):
    length = struct.unpack("<I", bytes(machine.guest_read(ecx + 0x14, 4)))[0]
    machine.guest_write(args[2], struct.pack("<I", h % length if length and h % 4 else 0xFFFFFFFF))
    return 0 if h % 4 == 0 else 1


SPECS += [
    Spec("Lobby_CLobbyProtocol_SendProtocolMessage", 0x00606ff0, "thiscall",
         [one_of(0, 0, 5, 0x1234), one_of(WORLD_BASE + 0x700), one_of(0, 1, 0x100, 0xff)],
         presets=b2sm_world, eax_mask=0,  # callers ignore it
         virtuals={0x0c: (3, {2: 4}, {"masks": {0: 0}, "effect_eax": True}), 0x00: (1, {}, {"masks": {0: 0}}), 0x04: 1},
         virtual_effects={0x0c: b2sm_find},
         callees={0x00601370: (2, "thiscall", "this"), 0x006021a0: (0, "thiscall", lambda h: h % 8),
                  0x006021b0: (0, "thiscall", lambda h: h % 100), 0x006065f0: (1, "thiscall", "this"),
                  0x00606950: net_probe(), 0x0060a820: (1, "thiscall", lambda h: h & 1), 0x006051a0: net_probe(1),
                  0x006017f0: (1, "thiscall", "probe", None, lambda m, ecx, a: a), 0x00601550: (0, "thiscall", lambda h: h % 200),
                  0x006014b0: net_probe(), 0x00606630: (1, "thiscall", "this")},
         # dead: in the keyed path the inlined resize's clamp runs only on an empty vector (length 0,
         # 0x607114), and the find never answers an index at or past the length (0x60712f); in the broadcast
         # loop the inlined range check and its resize (the index stays below the length +0x34)
         exempt_blocks=(0x00607114, 0x0060712f, 0x00607216, 0x0060721e, 0x00607237, 0x00607243, 0x0060724b, 0x00607263,
                        0x00607271, 0x0060727f, 0x00607296, 0x006072a5, 0x006072b7, 0x006072c0, 0x006072c2, 0x006072da,
                        0x006072de, 0x00607307, 0x0060731a, 0x0060731f, 0x0060732f, 0x00607333, 0x00607337, 0x00607339)),
]


# -- b2-part3: CLMGeneric::ReadDwordList (net/lobby_read_dword_list.cpp,
# result at STRING_RESULT): GetSize probed with the case's size (world
# dword 0x1f00: 4 + 4 * n for n = 0..6, now and then not a multiple of 4:
# the failed check, ThrowDataError run as code), GetData probed, CheckedAt
# answering the payload at world 0x400 + pos (random dwords); the vector
# code (constructor, the sorted find through the local's real vtable,
# insertAt, the assignment, the destructor) runs as code.
def b2dl_world(rng, pool, args):
    size = 4 + 4 * rng.randrange(7) if rng.random() < 0.9 else rng.randrange(1, 30)
    return [(0x1f00, size, 4)] + [(0x404 + 4 * i, rng.choice([1, 2, 3, rng.getrandbits(32)]), 4) for i in range(8)]


def b2dl_size(machine, ecx, args, h):
    return struct.unpack("<I", bytes(machine.guest_read(WORLD_BASE + 0x1f00, 4)))[0]


SPECS += [
    Spec("Lobby_CLMGeneric_ReadDwordList", 0x00603580, "thiscall", [one_of(STRING_RESULT_PTR)], presets=b2dl_world,
         callees={0x006021b0: (0, "thiscall", "probe", b2dl_size), 0x00602580: net_probe(),
                  0x00600f10: (1, "thiscall", "probe", lambda m, ecx, a, h: WORLD_BASE + 0x400 + a[0])}),
]


# -- b2-part3: CLMIdList::GetIds (net/lobby_read_id_list.cpp; result at
# STRING_RESULT): the count n (0..5, sometimes huge or negative) at
# payload +8, the size from the case (12 + 4 * n mostly, else below 12 or
# off: the failed checks, ThrowDataError run as code); GetSize / GetData /
# CheckedAt probed as for ReadDwordList; the vector code runs.
def b2ids_world(rng, pool, args):
    n = rng.choice([0, 1, 2, 5, rng.randrange(6)])
    size = 12 + 4 * n if rng.random() < 0.85 else rng.choice([0, 8, 11, 12 + 4 * n + 4, 13])
    stored = n if rng.random() < 0.95 else rng.choice([0xFFFFFFFF, 0x80000000])
    return ([(0x1f00, size, 4), (0x408, stored, 4)]
            + [(0x40c + 4 * i, rng.choice([1, 2, 3, rng.getrandbits(32)]), 4) for i in range(6)])


SPECS += [
    Spec("Lobby_CLMIdList_GetIds", 0x005e9b70, "thiscall", [one_of(STRING_RESULT_PTR)], presets=b2ids_world,
         callees={0x006021b0: (0, "thiscall", "probe", b2dl_size), 0x00602580: net_probe(),
                  0x00600f10: (1, "thiscall", "probe", lambda m, ecx, a, h: WORLD_BASE + 0x400 + a[0])}),
]


# -- b2-part3: CLMGeneric::ReadTextList (net/lobby_read_text_list.cpp;
# result at STRING_RESULT, the cursor at world 0x300): ReadDword probed
# (the count 0..4, sometimes negative), ReadString probed with an effect
# that fills the temporary (empty or a short text in its own buffer); the
# String vector code (constructors, insertAt, base copy, the elements'
# deleting destructor) and the string code run.
SPECS += [
    Spec("Lobby_CLMGeneric_ReadTextList", 0x00602e40, "thiscall", [one_of(STRING_RESULT_PTR), one_of(WORLD_BASE + 0x300)],
         globals=null_string_count,
         callees={0x00602e20: (1, "thiscall", lambda h: (0, 1, 2, 4, 0xFFFFFFFF, 3)[h % 6], None,
                               lambda m, ecx, a: (a[0],)),
                  0x00602af0: (2, "thiscall", "probe", ncs_empty_result, lambda m, ecx, a: (_stack_or(a[0]), a[1]))},
         # dead: the temporary's inlined erase(0, npos) leaves length 0, so _Grow(0, false) 0x401f80 is false
         # and _Eos never runs
         exempt_blocks=(0x00602f10,)),
]


# -- b2-part3: Lobby_SetSessionFields (net/lobby_session_set_fields.cpp):
# the record at world 0 (strings +8, +0x18), the source strings at
# STRING_OTHER (+0, +0x10; sometimes sharing buffers) or the record's own
# (self-assignment); the flags any of 0..0x7f; the address record's
# operator=, the memory block's free and AppendBytes probed; the string
# code runs.
SPECS += [
    Spec("Lobby_SetSessionFields", 0x005dbf80, "thiscall",
         [lambda rng, pool: rng.randrange(0x80), one_of(STRING_OTHER_PTR, STRING_OTHER_PTR, WORLD_BASE + 8),
          one_of(STRING_OTHER_PTR + 0x10, STRING_OTHER_PTR + 0x10, WORLD_BASE + 0x18), anything, anything, anything,
          one_of(WORLD_BASE + 0x2000), one_of(WORLD_BASE + 0x2100), between(0, 64)],
         presets=member_strings((0x08, 0x18), (0x00, 0x10)), globals=null_string_count, eax_mask=0,  # callers ignore it
         callees={0x005ed590: net_probe(1), 0x00601250: net_probe(), 0x006011c0: net_probe(2)},
         # dead: the inlined assign's min(length, npos) (npos 0xffffffff is never below a length)
         exempt_blocks=(0x005dbfac, 0x005dc06c)),
]


# -- b2-part3: CLobbySession::GetPrivateChatPartner (net/lobby_chat_partner.cpp;
# result at STRING_RESULT): the private chats as in b2c_world (0x17c-byte
# chats at world 0x2000 whose id at +0x178 is 0..3), GetAddress
# probed answering the chat's +0x178; the local CPlayer's constructor,
# operator=, the partner getter, the result's copy and ~CPlayer probed.
# Dead (exempt): the inlined operator[]'s out-of-range paths (the index
# runs below the re-read length).
def b2cp_world(rng, pool, args):
    return b2c_world(rng, pool, args) + [(0x2000 + 0x17c * i + 0x178, rng.randrange(4), 4) for i in range(4)]


SPECS += [
    Spec("LobbyClient_CLobbySession_GetPrivateChatPartner", 0x005cb7e0, "thiscall",
         [one_of(STRING_RESULT_PTR), between(0, 4)], presets=b2cp_world,
         callees={0x005d9e20: (0, "thiscall", "this"), 0x005dc770: (0, "thiscall", "probe", lambda m, ecx, a, h: ecx + 0x178),
                  0x005dc760: (0, "thiscall", lambda h: WORLD_BASE + 0x900),
                  0x005da500: (1, "thiscall", "this", None, lambda m, ecx, a: a),
                  0x005da0a0: (1, "thiscall", "this", None, _chat_local_args), 0x005da200: net_probe()},
         # dead: the inlined operator[] range checks and their resize (the index stays below the re-read
         # length)
         exempt_blocks=(0x005cb839, 0x005cb83d, 0x005cb857, 0x005cb863, 0x005cb868, 0x005cb86b, 0x005cb877, 0x005cb87b,
                        0x005cb87f, 0x005cb883, 0x005cb885, 0x005cb8e3, 0x005cb8eb, 0x005cb904, 0x005cb90c, 0x005cb917,
                        0x005cb929, 0x005cb940, 0x005cb94e, 0x005cb958, 0x005cb973, 0x005cb97e, 0x005cb98c, 0x005cb995,
                        0x005cb997, 0x005cb9b2, 0x005cb9b9, 0x005cb9da, 0x005cb9dd, 0x005cb9f1, 0x005cb9f5, 0x005cb9f9,
                        0x005cb9fb)),
]


# -- b2-part3: Lobby_HideGroup (net/lobby_hide_group.cpp): the visible
# groups +0xb8 (fake vtable, slot 3 the find: AL 0 in one call of four,
# the index written; length +0xcc 0..3); the failed check's strings built
# by the string code and Lobby::ThrowSyncError run as code (it ends the
# run as a throw, compared); RemoveAt probed.
def b2hg_find(machine, ecx, args, h):
    machine.guest_write(args[2], struct.pack("<I", h % 4))
    return 0 if h % 4 == 0 else 1


SPECS += [
    Spec("Lobby_HideGroup", 0x005dbb60, "thiscall", [anything], eax_mask=0,  # callers ignore it
         presets=lambda rng, pool, args: [(0xb8, FAKE_VTABLE, 4), (0xcc, rng.choice([0, 1, 3]), 4)],
         globals=null_string_count,
         virtuals={0x0c: (3, {2: 4}, {"effect_eax": True})}, virtual_effects={0x0c: b2hg_find},
         callees={0x005e0730: net_probe(1)},
         # dead: the strings' inline destruction after Lobby::ThrowSyncError 0x600170, which does not return
         exempt_blocks=(0x005dbd96, 0x005dbd98, 0x005dbd9c, 0x005dbdc6, 0x005dbdd0)),
]


# -- b2-part3: CPlayerIndex's copy constructor and operator=
# (net/protocol_player_index_copy.cpp): the other index at world 0x400
# (+8 null or the protocol at 0x800, its members random but for the list
# of 0..8 ids at +0x178, copied for real), the library's assignments in
# the inlined CPlayerProtocol copy probed (their own specs), operator new failing now and then (the "lpProtocol"
# check: ThrowOutOfMemory runs as code and ends the run as a throw).
# operator=: the old +8 null or at 0xa00 (fake vtable, slot 0 the
# deleting destructor).
B2PI_CALLEES = {
    0x0060a350: (1, "thiscall", "this"), 0x0060ba60: (1, "thiscall", "this"), 0x00463ab0: (1, "thiscall", "this"),
}


def b2pi_world(rng, pool, args):
    count = rng.randrange(9)
    return [(0x404, rng.getrandbits(32), 4), (0x408, rng.choice([0, WORLD_BASE + 0x800, WORLD_BASE + 0x800]), 4),
            (0x8, rng.choice([0, WORLD_BASE + 0xa00]), 4), (0xa00, FAKE_VTABLE, 4),
            (0x980, WORLD_BASE + 0xb00, 4), (0x984, count, 4), (0x988, rng.randrange(count + 1), 4)]


SPECS += [
    Spec("Lobby_CPlayerIndex_Copy", 0x00606630, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=b2pi_world,
         new_fails=0.15, callees=B2PI_CALLEES),
    Spec("Lobby_CPlayerIndex_Assign", 0x00606ae0, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=b2pi_world,
         new_fails=0.15, virtuals={0x00: 1}, callees=B2PI_CALLEES),
]


# -- b2-part3: CNetThread::OnPingTimeReceived (net/net_thread_ping.cpp):
# the player 0..19, the ping small or large; for players 0..2 (the ids)
# and the argument's (the others random): the ring's next index +0x420
# (0..29), count +0xdd0 (0..30), sum +0x3d0, average +0x380; the
# argument's ring of 30 pings +0x470 + 120 * p (-1 empty or small); the
# sorted local vector code (constructor, find through its real vtable,
# insertAt, the index check) runs as code; the settings' ids by the
# SendAliveToPlayers pattern (B2A_CALLEES, ids 0..2); SetTimesFromPing
# probed.
def b2pg_world(rng, pool, args):
    fields = [(0x88, rng.choice([0, 1]), 1)]
    for p in sorted({0, 1, 2, args[0]}):  # the ids' players and the argument's
        count = rng.choice([0, 1, 2, 9, 10, 12, 30, rng.randrange(31)])
        fields += [(0x420 + 4 * p, rng.randrange(30), 4), (0xdd0 + 4 * p, count, 4),
                   (0x3d0 + 4 * p, rng.getrandbits(16), 4), (0x380 + 4 * p, rng.getrandbits(12), 4)]
        if p == args[0]:
            fields += [(0x470 + 120 * p + 4 * i, 0xFFFFFFFF if rng.random() < 0.3 else
                        rng.choice([0, 50, rng.getrandbits(10)]), 4) for i in range(30)]
    return fields


SPECS += [
    Spec("CNetThread_OnPingTimeReceived", 0x0046ec90, "thiscall",
         [between(0, 20), lambda rng, pool: rng.choice([0, 1, 40, 300, rng.getrandbits(12), rng.getrandbits(32)])],
         presets=b2pg_world, callees={**B2A_CALLEES, 0x0046f100: net_probe()},
         # dead: the local id vector is new (length 0) when the inlined operator= resizes it to 0 (0x46eeb7);
         # the inlined operator[] range checks on the ids (the loop index stays below the length)
         exempt_blocks=(0x0046eeb7, 0x0046ef48, 0x0046ef4c, 0x0046ef66, 0x0046ef75, 0x0046ef79, 0x0046ef92, 0x0046ef96,
                        0x0046ef9a, 0x0046ef9c, 0x0046efbd, 0x0046efc1, 0x0046efdb, 0x0046efea, 0x0046efee, 0x0046f007,
                        0x0046f00b, 0x0046f00f, 0x0046f011), eax_mask=0),
]


# -- b2-part3: WCValOrderedVector<CChatMessage>::insertAt
# (net/lobby_chat_vector_insert.cpp): the vector is the world (data +8 at
# world 0x400 with room for 8 elements of 0x20 bytes, each with a string
# at +0xc from string_fields, buffers at 0x1000 + 0x80 * i; capacity
# +0xc 1..6, length +0x14 up to it, step +0x18 0 or 3), the value at
# world 0x800 (its string at +0xc, buffer 0x1800) or one of the first
# three elements (aliasing the vector); bare_resize 0x44e980
# probed (AL 1 in two calls of three, its effect raising the capacity as
# the real one does, the block kept); the string code runs.
def b2ci_world(rng, pool, args):
    capacity = rng.randint(1, 6)
    length = rng.choice([capacity, capacity, rng.randrange(capacity + 1)])
    fields = [(0x8, WORLD_BASE + 0x400, 4), (0xc, capacity, 4), (0x10, length, 4), (0x14, length, 4),
              (0x18, rng.choice([0, 3, 3]), 4)]
    for i in range(8):
        element = 0x400 + 0x20 * i
        fields += [(element, 0x657184, 4), (element + 4, rng.getrandbits(32), 4), (element + 8, rng.getrandbits(32), 4),
                   (element + 0x1c, rng.getrandbits(32), 4)]
        f, _ = string_fields(rng, element + 0xc, 0x1000 + 0x80 * i)
        fields += f
    f, _ = string_fields(rng, 0x80c, 0x1800)
    return fields + f + [(0x800, 0x657184, 4), (0x804, rng.getrandbits(32), 4), (0x808, rng.getrandbits(32), 4),
                         (0x81c, rng.getrandbits(32), 4)]


def b2ci_resize(machine, ecx, args, h):
    if h % 3 == 0:
        return 0
    machine.guest_write(ecx + 0xc, struct.pack("<I", args[0]))
    return 1


SPECS += [
    Spec("ChatMessageVector_InsertAt", 0x00458ad0, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, 2, 3, 6, 0xFFFFFFFF, rng.randrange(8)]),
          one_of(WORLD_BASE + 0x800, WORLD_BASE + 0x800, WORLD_BASE + 0x400, WORLD_BASE + 0x420, WORLD_BASE + 0x440)],
         presets=b2ci_world, globals=null_string_count,
         callees={0x0044e980: (1, "thiscall", "probe", b2ci_resize)},
         # dead: a full vector's length (its capacity) above the grown
         # capacity (0x458b45); the inlined assign's min(length, npos)
         # (0x458ca3)
         exempt_blocks=(0x00458b45, 0x00458ca3)),
]


# -- b2-part3: CPlayerProtocol::ReceivedAcknowledge (net/protocol_received_ack.cpp):
# the out-of-order acknowledgement vector +0x140 (fake vtable: slot 3 the
# find, AL 0 in one call of three, the index written; data at world
# 0x1200 with ids near +0x198, length +0x154 0..4); the index check runs,
# RemoveAt probed (its effect shortens the vector), insertAt probed with
# the id by contents; the dictionaries probed: base_find answers the
# block dictionary's (+0x20) node at world 0x1040 or the counters' (+0xc0)
# node at 0x1140 (null now and then: the failed check, which runs as code
# and ends as a throw, or the insert), base_insert the same nodes (null in
# one call of eight); GetSize, the value lookup 0x60a7a0 (a dword in the
# world) and the removals probed.
def b2ra_world(rng, pool, args):
    last = rng.choice([0, 5, rng.getrandbits(32)])
    length = rng.choice([0, 1, 2, 4, rng.randrange(5)])
    fields = [(0x198, last, 4), (0x278, rng.choice([0, 2, 2, 3]), 4), (0x140, FAKE_VTABLE, 4),
              (0x148, WORLD_BASE + 0x1200, 4), (0x14c, 8, 4), (0x150, length, 4), (0x154, length, 4),
              (0x103c, rng.choice([0, 1, 2, rng.getrandbits(32)]), 4), (0x113c, rng.choice([0, 1, 3]), 4),
              (0x1300, rng.choice([0, 7, rng.getrandbits(32)]), 4)]
    fields += [(0x1200 + 4 * i, (last + rng.choice([1, 1, 2, 3])) & 0xFFFFFFFF, 4) for i in range(4)]
    return fields


def b2ra_node(machine, ecx, args, h):
    if h % 5 == 0:
        return 0
    return WORLD_BASE + (0x1040 if ecx == WORLD_BASE + 0x20 else 0x1140)


SPECS += [
    Spec("Lobby_CPlayerProtocol_ReceivedAcknowledge", 0x006051d0, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, 2, 3, 4, 5, 6, 7, rng.getrandbits(32)])],
         presets=b2ra_world, eax_mask=0, globals=null_string_count,  # callers ignore EAX
         virtuals={0x0c: (3, {0: 4, 2: 4}, {"effect_eax": True})}, virtual_effects={0x0c: b2tis_find},
         callees={0x0060b1e0: (1, "thiscall", "probe", b2ex_remove),
                  0x00428d10: (2, "thiscall", "probe", None, lambda m, ecx, a: (a[0], bytes(m.guest_read(a[1], 4)))),
                  0x0060bab0: (1, "thiscall", "probe", b2ra_node, lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),
                  0x0060bbe0: (1, "thiscall", "probe",
                               lambda m, ecx, a, h: 0 if h % 8 == 0 else b2ra_node(m, ecx, a, 1),
                               lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),
                  0x00601550: (0, "thiscall", lambda h: h % 300),
                  0x0060a7a0: (1, "thiscall", lambda h: WORLD_BASE + 0x1300, None,
                               lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),
                  0x00609c10: (1, "thiscall", "probe", None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),))},
         # dead: the empty-vector branch of the inlined RemoveAt (the loop runs only while the vector is not
         # empty)
         exempt_blocks=(0x0060523e,)),
]


# -- b2-part3: CLobbyProtocol::OnOpenConnection (net/protocol_open_connection.cpp):
# the player index as for SendMessage (b2sm_world: fake vtable, slot 3
# the find, data at world 0x400, length 0..4) with the capacity +0x2c 0
# now and then (the inlined resize of an empty vector: operator new
# failing in some cases, the entries' copy constructor 0x606630 probed,
# the old entries destroyed through slot 0); HasPlayer (AL), the probe's
# constructor / destructor, insertAt, ReadMessageDword, Answer and
# ReceivedOpenConnection probed.
def b2oc_world(rng, pool, args):
    fields = b2sm_world(rng, pool, args)
    if rng.random() < 0.3:
        fields += [(0x2c, 0, 4), (0x30, rng.randrange(4), 4)]  # no capacity; `filled` entries to copy
        fields += [(0x400 + 12 * i, FAKE_VTABLE, 4) for i in range(4)]  # destroyed through slot 0
    return fields + [(0x3c, rng.getrandbits(32), 4), (0x40, rng.getrandbits(32), 4), (0x44, rng.getrandbits(32), 4)]


SPECS += [
    Spec("Lobby_CLobbyProtocol_OnOpenConnection", 0x00609600, "thiscall",
         [one_of(0, 5, 0x1234), one_of(WORLD_BASE + 0x700), one_of(0, 1, 0x100, 0xff)],
         presets=b2oc_world, eax_mask=0, new_fails=0.15,
         virtuals={0x0c: (3, {2: 4}, {"masks": {0: 0}, "effect_eax": True}), 0x00: 1, 0x04: 1},
         virtual_effects={0x0c: b2sm_find},
         callees={0x00608ee0: (1, "thiscall", _rcv_al), 0x006065f0: (1, "thiscall", "this"),
                  0x0060a9d0: (2, "thiscall", "probe", None, lambda m, ecx, a: (a[0],)),
                  0x00606950: net_probe(), 0x0060a820: (1, "thiscall", lambda h: h & 1),
                  0x005e9b60: (0, "thiscall", lambda h: h & 0xFFFFFFFF), 0x00606a10: net_probe(5),
                  0x00606630: (1, "thiscall", "this"), 0x00605e90: net_probe(2)},
         # dead: the clamps after the inlined resizes of an empty vector
         # (length 0, never above 1: 0x6096f5, 0x609897); an index at or
         # past the length (the find answers a valid index or none:
         # 0x609714, 0x6098b6); a null copy target (the new block is not
         # null there: 0x60983e)
         exempt_blocks=(0x006096f5, 0x00609897, 0x00609714, 0x006098b6, 0x0060983e)),
]


# -- b2-part3: CGroup::AddVisibleGroup (net/lobby_text_reply.cpp): the
# visible groups +0xb8 as for Lobby_HideGroup (fake vtable, slot 3 the
# find: AL 0 in one call of four, the index written); found: the failed
# check's strings by the string code and Lobby::ThrowSyncError run as code
# (the run ends as a throw); the sorted insertAt 0x4591f0 probed.
SPECS += [
    Spec("LobbyClient_CGroup_AddVisibleGroup", 0x005db880, "thiscall", [anything],
         presets=lambda rng, pool, args: [(0xb8, FAKE_VTABLE, 4), (0xcc, rng.choice([0, 1, 3]), 4)],
         globals=null_string_count,
         virtuals={0x0c: (3, {2: 4}, {"effect_eax": True})}, virtual_effects={0x0c: b2hg_find},
         callees={0x004591f0: net_probe(2)},
         # dead: the strings' inline destruction after Lobby::ThrowSyncError 0x600170, which does not return
         exempt_blocks=(0x005dbaba, 0x005dbabc, 0x005dbac0, 0x005dbaea, 0x005dbaf4), eax_mask=0),
]


# -- b2-part3: CLobbyClient::GetLobbyServerNames (net/lobby_server_names.cpp;
# result at STRING_RESULT): the servers +0x24 (length +0x38 0..5); the
# session's GetLobbyServer probed (it leaves an empty vector in its
# temporary result, with a block or without; the temporary is destroyed for
# real, inlined in ours), the member's resize / assignment probed;
# the checked index 0x5e00e0 answers i (the block +0x2c at world 0x1000,
# 32-byte entries); CLobbyServer::GetSecond probed, answering a name by
# the entry's name index (world byte entry + 4: one of three strings at
# 0x2000 + 0x20 * k, empty or short texts of "a" / "b", so names repeat);
# the local sorted String vector's code (constructor, its find through the
# real vtable, insertAt, base copy, destructor) and the string code run.
def b2sn_world(rng, pool, args):
    fields = [(0x4, WORLD_BASE + 0x600, 4), (0x2c, WORLD_BASE + 0x1000, 4),
              (0x38, rng.choice([0, 1, 2, 5, rng.randrange(6)]), 4)]
    fields += [(0x1004 + 0x20 * i, rng.randrange(3), 1) for i in range(5)]
    for k in range(3):  # empty, or a short text in its own buffer (count byte 0..2)
        n = rng.choice([0, 1, 3, 8])
        at, buffer = 0x2000 + 0x20 * k, 0x2100 + 0x80 * k
        fields += [(at, rng.getrandbits(8), 1), (at + 4, WORLD_BASE + buffer + 1 if n else 0, 4), (at + 8, n, 4),
                   (at + 12, n, 4), (buffer, rng.randrange(3), 1), (buffer + 1 + n, 0, 1)]
        fields += [(buffer + 1 + i, rng.choice(b"ab"), 1) for i in range(n)]
    return fields


def b2sn_servers(machine, ecx, args, h):
    block = WORLD_BASE + 0x3000 if h & 1 else 0
    fields = (0, 0, block, 10 if block else 0, 0, 0, 5)  # vtable, exceptions, data, capacity, filled, length, grow
    machine.guest_write(args[0], b"".join(field.to_bytes(4, "little") for field in fields))
    return args[0]


def b2sn_name(machine, ecx, args, h):
    return WORLD_BASE + 0x2000 + 0x20 * machine.guest_read(ecx + 4, 1)[0]


SPECS += [
    Spec("LobbyClient_GetLobbyServerNames", 0x005dccb0, "thiscall", [one_of(STRING_RESULT_PTR), anything],
         presets=b2sn_world, globals=null_string_count,
         callees={0x005c5730: (1, "thiscall", "probe", b2sn_servers, lambda m, ecx, a: (_stack_or(a[0]),)),
                  0x005e1140: (1, "thiscall", lambda h: h & 1), 0x005e00a0: (1, "thiscall", "probe", None,
                                                                            lambda m, ecx, a: (_stack_or(a[0]),)),
                  0x005e00e0: (1, "thiscall", "probe", lambda m, ecx, a, h: a[0]),
                  0x005c4820: (0, "thiscall", "probe", b2sn_name)}),
]


# -- b2-part3: CLMLobbyServerList::GetServers (net/lobby_get_servers.cpp;
# result at STRING_RESULT): the payload at world 0x400 + offset: 0..3
# pairs of zero-terminated texts (0..5 letters each), the size (world
# dword 0x1f00) its end, now and then cut inside a pair (the failed
# check: ThrowDataError runs as code and ends as a throw) or 0..4 (no
# pairs); GetSize / GetData / CheckedAt probed as for ReadDwordList; the
# CServerData vector code and the string code run.
def b2gs_world(rng, pool, args):
    payload = bytearray()
    for _ in range(rng.choice([0, 1, 2, 3])):
        for _ in range(2):
            payload += bytes(rng.choice(b"abcde") for _ in range(rng.randrange(6))) + b"\0"
    size = 4 + len(payload)
    roll = rng.random()
    if roll < 0.1:
        size = rng.randrange(5)
    elif roll < 0.25 and payload:
        size = 4 + rng.randrange(len(payload))
    fields = [(0x1f00, size, 4)] + [(0x404 + i, b, 1) for i, b in enumerate(payload)]
    return fields + [(0x404 + len(payload) + i, 0, 1) for i in range(4)]


SPECS += [
    Spec("Lobby_CLMLobbyServerList_GetServers", 0x005e1710, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=b2gs_world, globals=null_string_count,
         callees={0x006021b0: (0, "thiscall", "probe", b2dl_size), 0x00602580: net_probe(),
                  0x00600f10: (1, "thiscall", "probe", lambda m, ecx, a, h: WORLD_BASE + 0x400 + a[0])},
         # dead: the texts' null branches (CheckedAt answers data + offset,
         # null only for a block at address -offset; offset >= 4 here).
         # When a probe answers null anyway, the second string's allocator
         # byte in the result differs (0 in ours): unreachable in the game.
         exempt_blocks=(0x005e17fc, 0x005e1a31)),
]


# -- b2-part3: the CLMMessage18 list readers (net/lobby_message18_lists.cpp;
# result at STRING_RESULT): the message at world 0x400: a 12-byte header
# (the first list's count n at +8, 0..3), n zero-terminated texts (0..4
# letters, repeats likely), a dword m (0..3) and m entries (a text and a
# dword); the size (world dword 0x1f00) its end, now and then cut short or
# 0..16 (the failed checks: ThrowDataError runs as code and ends as a
# throw); GetSize / GetData / CheckedAt probed as for ReadDwordList; the
# vector code (constructors, the sorted find through the real vtable,
# insertAt, copies, destructors) and the string code run.
def b2m18_world(rng, pool, args):
    n, m = rng.randrange(4), rng.randrange(4)
    text = lambda: bytes(rng.choice(b"ab") for _ in range(rng.randrange(5))) + b"\0"
    body = bytearray(bytes(rng.getrandbits(8) for _ in range(8)) + struct.pack("<I", n))
    for _ in range(n):
        body += text()
    body += struct.pack("<I", m)
    for _ in range(m):
        body += text() + struct.pack("<I", rng.getrandbits(32))
    size = len(body)
    roll = rng.random()
    if roll < 0.08:
        size = rng.randrange(17)
    elif roll < 0.2:
        size = rng.randrange(12, len(body) + 1)
    return [(0x1f00, size, 4)] + [(0x400 + i, b, 1) for i, b in enumerate(body)] + [(0x400 + len(body), 0, 4)]


B2M18_CALLEES = {0x006021b0: (0, "thiscall", "probe", b2dl_size), 0x00602580: net_probe(),
                 0x00600f10: (1, "thiscall", "probe", lambda m, ecx, a, h: WORLD_BASE + 0x400 + a[0])}

SPECS += [
    Spec("Lobby_CLMMessage18_GetSortedTexts", 0x005e8640, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=b2m18_world, globals=null_string_count, callees=B2M18_CALLEES),
    Spec("Lobby_CLMMessage18_GetEntryTexts", 0x005e8a40, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=b2m18_world, globals=null_string_count, callees=B2M18_CALLEES),
    Spec("Lobby_CLMMessage18_GetEntryIds", 0x005e9220, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=b2m18_world, globals=null_string_count, callees=B2M18_CALLEES),
]


# -- b2-part3: the GetUserDescriptionData getters (net/lobby_user_description_data.cpp):
# the three text getters probed (the temporary filled: empty or a short
# text, ncs_empty_result), the description size getter 0..40 (0 now and
# then: null), GetSize the size or something smaller (the failed check:
# its strings by the string code, ThrowDataError runs as code and ends as
# a throw), GetData / CheckedAt probed; the string code runs.
def b2ud_callees(texts, count):
    return {**{t: (1, "thiscall", "probe", ncs_empty_result, lambda m, ecx, a: (_stack_or(a[0]),)) for t in texts},
            count: (0, "thiscall", lambda h: (0, 1, 7, 40)[h % 4]),
            0x006021b0: (0, "thiscall", lambda h: (0, 0x40, 0x60, 0x100, 0x1000)[h % 5]),
            0x00602580: net_probe(), 0x00600f10: (1, "thiscall", "probe", lambda m, ecx, a, h: WORLD_BASE + 0x400 + a[0])}


SPECS += [
    Spec("Lobby_CLMUpdateGroup_GetUserDescriptionData", 0x005eae00, "thiscall", [], globals=null_string_count,
         callees=b2ud_callees((0x005ea450, 0x005ea580, 0x005ea720), 0x005eac10),
         # dead: erase(0, npos) 0x407b10 has split any shared buffer, so the first text's inlined release never
         # only decrements a count
         exempt_blocks=(0x005eaef7, 0x005eaefb)),
    Spec("Lobby_CLMMessage33_GetUserDescriptionData", 0x005ebbb0, "thiscall", [], globals=null_string_count,
         callees=b2ud_callees((0x005eb1c0, 0x005eb2f0, 0x005eb490), 0x005eb9c0),
         # dead: erase(0, npos) 0x407b10 has split any shared buffer, so the first text's inlined release never
         # only decrements a count
         exempt_blocks=(0x005ebca7, 0x005ebcab)),
]


# -- b2-part3: CLMMessageHandler::OnInvalidMessage (net/lobby_invalid_message.cpp):
# GetId probed; the failed check's strings by the string code and
# ThrowDataError run as code (the run ends as a throw, compared). The
# code after the throw (the argument copies handed to 0x60abf0 /
# 0x60ac70) is unreachable (exempt).
SPECS += [
    Spec("Lobby_CLMMessageHandler_OnInvalidMessage", 0x00603c20, "thiscall",
         [anything, lambda rng, pool: WORLD_BASE + 0x400 + rng.randrange(256)], globals=null_string_count,
         callees={0x006021a0: (0, "thiscall", lambda h: h & 0xFFFFFFFF)},
         # dead: the code after Lobby::ThrowDataError 0x5ffcc0, which does not return
         exempt_blocks=(0x00603e42, 0x00603e44, 0x00603e48, 0x00603e72, 0x00603e7c)),
]


# -- b2-part3: CNetSession::SyncPlayerList (net/net_session_sync_players.cpp):
# the session at world 0: its player list +0x10 (FAKE_VTABLE, slot 3 the
# find probed as for TakeInSequence; 8-byte entries at world 0x1a00,
# length +0x24 0..4), the local player +0xf8; the settings' records at
# world 0x1c00 (24 bytes, ids from a small pool so they meet the list's),
# their count (the settings 0x7a7a18 + 0x6c) 0..4. The sync dictionary
# +0x928: its iterator's ++ (a count at world 0x1f00 up to the
# limit byte 0x1f04 % 4; the current node +0xc set or null), the element
# getter (entries at world 0x1e00), clear, find (by the key's bytes) and
# insert (by the inserted triple) probed; GetPlayer and ApplySlotInfo
# probed; the two sorted vectors' code runs. The catch handler (0x471c7f)
# is unreachable: nothing probed throws.
B2SP_IDS = (0, 1, 2, 3, 0x1234)


def b2sp_world(rng, pool, args):
    length = rng.randrange(5)
    fields = [(0x10, FAKE_VTABLE, 4), (0x18, WORLD_BASE + 0x1a00, 4), (0x24, length, 4), (0x14, length, 4),
              (0xf8, rng.choice([0, WORLD_BASE + 0x40, WORLD_BASE + 0x80]), 4),
              (0x1f00, 0, 4), (0x1f04, rng.randrange(256), 1)]
    fields += [(0x1a00 + 8 * i, rng.choice(B2SP_IDS), 4) for i in range(4)]
    fields += [(0x1a04 + 8 * i, rng.getrandbits(32), 4) for i in range(4)]
    for i in range(4):
        fields += [(0x1c00 + 24 * i + 4 * k, rng.getrandbits(32), 4) for k in range(6)]
        fields += [(0x1c04 + 24 * i, rng.choice(B2SP_IDS), 4)]
    fields += [(0x1e00 + 4 * i, rng.getrandbits(32), 4) for i in range(16)]
    return fields


def b2sp_next(machine, ecx, args, h):
    count = struct.unpack("<I", bytes(machine.guest_read(WORLD_BASE + 0x1f00, 4)))[0]
    machine.guest_write(WORLD_BASE + 0x1f00, struct.pack("<I", count + 1))
    if count >= machine.guest_read(WORLD_BASE + 0x1f04, 1)[0] % 4:
        return 0
    machine.guest_write(ecx + 0xc, struct.pack("<I", 0 if h % 3 == 0 else WORLD_BASE + 0x1e40))
    return 1


SPECS += [
    Spec("CNetSession_SyncPlayerList", 0x00471a60, "thiscall", [lambda rng, pool: WORLD_BASE + 0x1c00],
         presets=b2sp_world, eax_mask=0,  # the caller ignores EAX
         globals=lambda rng, pool, args: [(0x7a7a18 + 0x6c, rng.randrange(5), 4)],
         virtuals={0x0c: (3, {0: 8, 2: 4}, {"effect_eax": True})}, virtual_effects={0x0c: b2tis_find},
         callees={0x00499df0: (0, "thiscall", "probe", b2sp_next, lambda m, ecx, a: ()),
                  0x00473110: (0, "thiscall", lambda h: WORLD_BASE + 0x1e00 + 0x10 * (h % 4), None,
                               lambda m, ecx, a: ()),
                  0x0060bd80: (0, "thiscall", "probe"),
                  0x0060bab0: (1, "thiscall", lambda h: 0 if h % 3 else WORLD_BASE + 0x1e20, None,
                               lambda m, ecx, a: (bytes(m.guest_read(a[0], 4)),)),
                  0x0060bbe0: (1, "thiscall", "probe", None, lambda m, ecx, a: (bytes(m.guest_read(a[0], 12)),)),
                  0x005bd080: (1, "thiscall", lambda h: (0, WORLD_BASE + 0x40, WORLD_BASE + 0x80)[h % 3]),
                  # isLocal is a bool: the original sets only DL (sete) and pushes EDX
                  0x00437080: (8, "thiscall", "probe", None, lambda m, ecx, a: (ecx, *a[:7], a[7] & 0xFF))},
         cover_until=0x00471dec,  # the second half sits past the false start 0x471b8e
         exempt_blocks=(0x00471c7f,)),  # dead: the catch handler; nothing probed throws
]


# -- b2-part3: Menus::CNetThread::LeaveSession (net/menu_net_thread_leave.cpp):
# the thread at world 0, its shared data +0x44 at world 0x200 (online byte
# +0x15c, the lobby manager +0x164 at world 0x600 with its state +0xc,
# 5 often), the session +0x48, the local link +0x4c (null or world 0x700).
# The connection list +0x54 (FAKE_VTABLE): base_next walks a chain of
# 0..3 nodes at world 0x1000 + 0x10 * i (count: byte 0x1f04 % 4), slot 2
# (the compare) matches node (byte 0x1f05 % 5) (5: none), get(i) answers
# node i or null, slot 1 (delete) probed. Begin/EndNetOperation, GetLock,
# CLock, the pointer vector's resize, CGroup's constructor / destructor,
# ChangeState and CloseSession probed; the string("") code runs.
# setRequest is 0 or 1 (the callers push constants; the original passes
# the whole dword on to BeginNetOperation).
def b2ls_world(rng, pool, args):
    return [(0x44, WORLD_BASE + 0x200, 4), (0x48, WORLD_BASE + 0x500, 4),
            (0x4c, rng.choice([0, WORLD_BASE + 0x700]), 4), (0x54, FAKE_VTABLE, 4),
            (0x200 + 0x15c, rng.choice([0, 1, rng.randrange(256)]), 1), (0x200 + 0x164, WORLD_BASE + 0x600, 4),
            (0x60c, rng.choice([5, 5, 0, 4, rng.getrandbits(32)]), 4),
            (0x1f04, rng.randrange(256), 1), (0x1f05, rng.randrange(256), 1)]


def b2ls_count(machine):
    return machine.guest_read(WORLD_BASE + 0x1f04, 1)[0] % 4


def b2ls_next(machine, ecx, args, h):
    count = b2ls_count(machine)
    index = 0 if args[0] == 0 else (args[0] - WORLD_BASE - 0x1000) // 0x10 + 1
    return WORLD_BASE + 0x1000 + 0x10 * index if index < count else 0


def b2ls_compare(machine, ecx, args, h):
    target = machine.guest_read(WORLD_BASE + 0x1f05, 1)[0] % 5
    return 1 if args[0] == WORLD_BASE + 0x1004 + 0x10 * target else 0


SPECS += [
    Spec("MenuCNetThread_LeaveSession", 0x00461c00, "thiscall",
         [lambda rng, pool: rng.choice([0, 1, 2, 3, rng.getrandbits(32)]), lambda rng, pool: rng.choice([0, 1])],
         presets=b2ls_world, globals=null_string_count,
         virtuals={0x04: 1, 0x08: (2, {1: 4}, {"effect_eax": True})}, virtual_effects={0x08: b2ls_compare},
         callees={0x00468270: (1, "thiscall", "probe"), 0x004682a0: (1, "thiscall", lambda h: h & 0xFFFFFFFF),
                  0x004672d0: (0, "thiscall", lambda h: WORLD_BASE + 0x900),
                  0x0060da00: (1, "thiscall", "probe"), 0x0060da20: (0, "thiscall", "probe"),
                  0x00429a00: (1, "thiscall", "probe"),
                  0x0060b400: (2, "thiscall", "probe", b2ls_next),
                  0x0060b500: (1, "thiscall", "probe",
                               lambda m, ecx, a, h: WORLD_BASE + 0x1000 + 0x10 * a[0] if a[0] < b2ls_count(m) else 0),
                  0x005da750: (0, "thiscall", "this"), 0x005dac50: (0, "thiscall", "probe"),
                  # ChangeState(-1, &group, &text): the locals by kind, the text's length
                  0x004520e0: (3, "thiscall", "probe", None,
                               lambda m, ecx, a: (ecx, a[0], _stack_or(a[1]), _stack_or(a[2]),
                                                  bytes(m.guest_read(a[2] + 8, 4)))),
                  0x00470170: (0, "thiscall", "probe")},
         # dead: the repeated search finds the node the first search found (the list is unchanged in between),
         # so its not-found end never runs
         # dead: the inlined destructor's erase(0, npos) of the empty text (length 0: nothing to move or
         # shrink)
         exempt_blocks=(0x00461ec7, 0x00461ef0, 0x00461ccc,), eax_mask=0),
]


# -- b2-part3: Menus::CNetThread::RefreshConnectionShortcuts (net/menu_net_thread_lists.cpp):
# the thread at world 0, the shared data +0x44 at world 0x200 (its list
# +0x18), the session +0x48. GetLock / CLock probed; the session's list
# getter 0x46fca0 probed: it fills the hidden local (+4, a block at world
# 0x1000 of 0..3 elements with FAKE_VTABLE (slot 0 probed) or none,
# capacity, filled, length, grow) and answers it, or now and then the
# shared list itself (no copy); the bare resize answers 0 or 1, the copy
# constructor 0x5ba5f0 probed, operator new fails now and then.
def b2rc_world(rng, pool, args):
    fields = [(0x44, WORLD_BASE + 0x200, 4), (0x48, WORLD_BASE + 0x500, 4),
              (0x218 + 0x14, rng.choice([0, 1, 3]), 4), (0x1f04, rng.randrange(256), 1),
              (0x1f05, rng.randrange(256), 1)]
    fields += [(0x1000 + 0x40 * i, FAKE_VTABLE, 4) for i in range(4)]
    return fields


def b2rc_fetch(machine, ecx, args, h):
    pick = machine.guest_read(WORLD_BASE + 0x1f04, 1)[0]
    filled = pick % 4
    block = 0 if pick & 0x80 and filled == 0 else WORLD_BASE + 0x1000
    capacity = filled + (pick >> 2) % 3 if block else 0
    if pick & 0x40 and not block:
        capacity = 0
    machine.guest_write(args[0] + 4, struct.pack("<6I", (h * 7) & 0xFF, block, capacity,
                                                 filled if block else 0, filled if block else 0, 5))
    return WORLD_BASE + 0x218 if machine.guest_read(WORLD_BASE + 0x1f05, 1)[0] % 6 == 0 else args[0]


SPECS += [
    Spec("MenuCNetThread_RefreshConnectionShortcuts", 0x00460120, "thiscall", [],
         presets=b2rc_world, new_fails=0.1,
         virtuals={0x00: 1},
         callees={0x004672d0: (0, "thiscall", lambda h: WORLD_BASE + 0x900),
                  0x0060da00: (1, "thiscall", "probe"), 0x0060da20: (0, "thiscall", lambda h: h & 0xFFFFFFFF),
                  0x0046fca0: (1, "thiscall", "probe", b2rc_fetch, lambda m, ecx, a: (ecx, _stack_or(a[0]))),
                  0x00463c10: (1, "thiscall", lambda h: h & 1),
                  0x005ba5f0: (1, "thiscall", "probe")}, eax_mask=0),
]


# -- b2-part3: Menus::CNetThread::EnterSession (net/menu_net_thread_enter.cpp):
# the thread at world 0, the shared data +0x44 at world 0x200 (its pointer
# vector +0x50: a block at world 0x1100 of 0..4 pointers, null or objects
# at world 0x1200 + 0x10 * i with FAKE_VTABLE (slot 0 probed), filled
# possibly negative), the session +0x48. BeginNetOperation,
# RefreshConnectionShortcuts, 0x470160, CreateLocalPlayer (its strings by
# kind and length; null now and then), base_new_link (null now and then),
# insert, GetLock / CLock, IsHost (answers in AL), the session list's
# resize and EndNetOperation probed; the string("") code runs.
def b2es_world(rng, pool, args):
    length = rng.randrange(5)
    fields = [(0x44, WORLD_BASE + 0x200, 4), (0x48, WORLD_BASE + 0x500, 4),
              (0x258, WORLD_BASE + 0x1100, 4), (0x260, rng.choice([0, length, 0xFFFFFFFF, rng.getrandbits(32)]), 4),
              (0x264, length, 4)]
    fields += [(0x1100 + 4 * i, rng.choice([0, WORLD_BASE + 0x1200 + 0x10 * i]), 4) for i in range(4)]
    fields += [(0x1200 + 0x10 * i, FAKE_VTABLE, 4) for i in range(4)]
    return fields


SPECS += [
    Spec("MenuCNetThread_EnterSession", 0x00460e80, "thiscall", [],
         presets=b2es_world, globals=null_string_count,
         virtuals={0x00: (1, {}, {"masks": {0: 0xFF}})},
         callees={0x00468270: (1, "thiscall", "probe"), 0x004682a0: (1, "thiscall", lambda h: h & 0xFFFFFFFF),
                  0x00460120: (0, "thiscall", "probe"), 0x00470160: (0, "thiscall", "probe"),
                  0x00470250: (3, "thiscall", lambda h: 0 if h % 4 == 0 else WORLD_BASE + 0x700, None,
                               lambda m, ecx, a: (ecx, _stack_or(a[0]), a[1], _stack_or(a[2]),
                                                  bytes(m.guest_read(a[0] + 8, 4)), bytes(m.guest_read(a[2] + 8, 4)))),
                  0x00463b50: (1, "thiscall", lambda h: 0 if h % 4 == 1 else WORLD_BASE + 0x800, None,
                               lambda m, ecx, a: (ecx, bytes(m.guest_read(a[0], 4)))),
                  0x0060b430: (1, "thiscall", "probe"),
                  0x004672d0: (0, "thiscall", lambda h: WORLD_BASE + 0x900),
                  0x0060da00: (1, "thiscall", "probe"), 0x0060da20: (0, "thiscall", "probe"),
                  0x004318a0: (0, "thiscall", lambda h: (0, 1, 0x100, 0x101)[h % 4]),
                  0x00463510: (1, "thiscall", "probe")}, eax_mask=0),
]


# -- b2-part3: CUDPSession::Open (net/lobby_udp_session.cpp): the session at
# world 0 (its address +4 a CSocketAddress whose host name is empty or a
# short shared or unshared text); the WinSock loader already done (the
# flag 0x7e8c28 set), so the CSocketAddress constructors, operator= and
# the string code run; htons / htonl and socket / bind / getsockname
# probed (getsockname fills the 16-byte sockaddr EDX points to);
# WSAGetLastError probed, ThrowSocketError runs as code (a throw).
def b2uo_world(rng, pool, args):
    name = rng.choice([0, WORLD_BASE + 0x801])
    fields = [(0x4, 2, 2), (0x6, rng.getrandbits(16), 2), (0x8, rng.getrandbits(32), 4),
              (0x18, rng.randrange(256), 1),  # the host name (CSocketAddress +0x14): allocator, text, length, reserve
              (0x1c, name, 4), (0x20, 0 if name == 0 else 3, 4), (0x24, 0 if name == 0 else 3, 4),
              (0x800, rng.choice([0, 1, 2, 0xFF]), 1), (0x801, 0x00636261, 4)]
    return fields


def b2uo_getsockname(machine, ecx, args, h):
    from unicorn.x86_const import UC_X86_REG_EDX
    machine.guest_write(machine.uc.reg_read(UC_X86_REG_EDX), struct.pack("<HHI8s", 2, h & 0xFFFF, h * 77 & 0xFFFFFFFF, b"\0" * 8))
    return udp_result(h // 3)


SPECS += [
    Spec("Lobby_CUDPSession_Open", 0x005ee280, "thiscall", [lambda rng, pool: rng.getrandbits(16)],
         presets=b2uo_world, globals=lambda rng, pool, args: [(0x7e8c28, 1, 1)] + null_string_count(rng, pool, args),
         callees={**UDP_CALLEES,
                  0x005ec830: (0, "thiscall", lambda h: h & 0xFFFF), 0x005ec810: (0, "thiscall", lambda h: h & 0xFFFFFFFF),
                  0x005ec7b0: (1, "thiscall", udp_result), 0x005ec7d0: (1, "thiscall", udp_result),
                  0x005ec7f0: (1, "thiscall", "probe", b2uo_getsockname, lambda m, ecx, a: (ecx, _stack_or(a[0])))},
         # dead: the two temporary CSocketAddress (from (0, port) 0x5ec9f0 and from the sockaddr 0x5ecd00) are
         # built with a null host name, which operator= 0x5ed590 only reads, so their inlined host-name
         # destruction never finds a text
         exempt_blocks=(0x005ee2dd, 0x005ee2e4, 0x005ee2e9, 0x005ee31f, 0x005ee345, 0x005ee34f, 0x005ee35f, 0x005ee367,
                        0x005ee36c, 0x005ee372, 0x005ee459, 0x005ee460, 0x005ee465, 0x005ee49b, 0x005ee4c1, 0x005ee4cd,
                        0x005ee4d9, 0x005ee4e3, 0x005ee4e7, 0x005ee4fc)),
]


# -- b2-part2: ~CLobbyServer 0x5c5a70 (a start Ghidra missed; lobby_server.cpp)
# on the record's two strings (shared, frozen, own or no buffers). Dead:
# the _Eos after each erase (0x5c5b15, 0x5c5bc0: erase(0, npos) leaves
# length 0, so _Grow(0, 0) returns false) and the count decrement of each
# final _Tidy (0x5c5b35, 0x5c5bdd: erase split a shared buffer first, so
# the count is 0 or frozen there).
SPECS += [
    Spec("LobbyClient_CLobbyServer_Destroy", 0x005c5a70, "thiscall", [], presets=LOBBY_SERVER_STRINGS,
         globals=null_string_count, new_fails=0.1,
         exempt_blocks=(0x005c5b15, 0x005c5b35, 0x005c5bc0, 0x005c5bdd), eax_mask=0),
]


# CNetThread_PlayEventsFromFile (net_thread_play_events.cpp, b2-part2): the
# thread at the world's start (playing set 7 times in 8, debug log, +0x90 0
# or a step 0..900); its pending vector (+0x198, the fake vtable: slot 3,
# find, writes an index -1..length+1) with its block at PLAY_BLOCK (room for
# 16; capacity 2..8, length up to it, grow 0 or not); MinActivePlayerStep
# returns 0..599, ReadEvent one of eight packets (steps 0..900 at +6) or
# null 1 time in 4; CAnnounceType returns its block; OnNetAnnounce
# probed; resize sets the capacity (keeps the block) or fails.
PLAY_BLOCK = 0x2000
PLAY_PACKETS = 0x2100


def play_thread(rng, pool, args):
    capacity = rng.randint(2, 8)
    length = rng.randint(0, capacity)
    fields = [(0x88, rng.choice([0, 1]), 1),
              (0x8a, 0 if rng.random() < 0.125 else rng.randint(1, 255), 1),
              (0x90, 0 if rng.random() < 0.3 else rng.randrange(900), 4),
              (0x198, FAKE_VTABLE, 4), (0x198 + 8, WORLD_BASE + PLAY_BLOCK, 4), (0x198 + 0xc, capacity, 4),
              (0x198 + 0x10, length, 4), (0x198 + 0x14, length, 4),
              (0x198 + 0x18, 0 if rng.random() < 0.25 else rng.randint(1, 4), 4)]
    fields += [(PLAY_PACKETS + 0x20 * p + 6, rng.randrange(900), 4) for p in range(8)]
    return fields


def play_find(machine, ecx, args, h):
    length = struct.unpack("<I", machine.guest_read(ecx + 0x14, 4))[0]
    machine.guest_write(args[2], struct.pack("<i", (h % (length + 3)) - 1))


def play_resize(machine, ecx, args, h):
    if h % 4 == 0 or args[0] > 16:
        return 0
    machine.guest_write(ecx + 0xc, struct.pack("<I", args[0]))
    return 1


SPECS += [
    # 0x46b1c2 (the length clamped after a resize) needs capacity + grow
    # to wrap below the length: not reachable with the vector's real sizes.
    Spec("CNetThread_PlayEventsFromFile", 0x0046b080, "thiscall", [], eax_mask=0, presets=play_thread,
         exempt_blocks=[0x0046b1c2],
         new_fails=0.1, virtuals={0x0c: (3, {0: 4}, {"masks": {2: 0}})}, virtual_effects={0x0c: play_find},
         callees={0x0046dc60: (0, "thiscall", lambda h: h % 600),                       # MinActivePlayerStep
                  0x0049de10: (0, "thiscall",                                            # ReadEvent
                               lambda h: 0 if h % 4 == 0 else WORLD_BASE + PLAY_PACKETS + 0x20 * ((h >> 4) % 8)),
                  0x0049d820: (3, "thiscall", "this"),                                   # CAnnounceType
                  0x0046cbd0: (1, "thiscall", "probe"),                                  # OnNetAnnounce
                  0x00429a00: (1, "thiscall", "probe", play_resize)}),                   # resize
]


# -- b3-part3 (written, not run yet): CEventFile::Open and CNetThread::OnStart
# (net/event_file_open.cpp, net/net_thread_on_start.cpp).
# Open: the event file at world 0, its istream vbtable (+4) at world 0x400
# with the ios at +0x84 (LockFlg random sign); the path string at world
# 0x200 (string_fields). The fstream calls are probed; open's effect sets
# the ios state (failing in one call of three, so both tries can fail and
# the CFileNotFound throw is reached: its constructor probed, the
# _CxxThrowException compared); tellg gives 8 + 0..63; operator new fails
# sometimes (ThrowOutOfMemory probed, returns); ThrowAssertmentFailed probed
# (other modes). The concatenation with g_gameFolder, the erase and _Tidy
# run as code; DebugLog is a bare ret.
def b3_event_open_world(rng, pool, args):
    fields, _ = string_fields(rng, 0x200, SCRATCH + 5 * SCRATCH_SLOT_BYTES)
    return fields + [(0x4, WORLD_BASE + 0x400, 4), (0x404, 0x80, 4),
                     (0x84 + 0x34, rng.choice([0xFFFFFFFF, 0, 1]), 4)]


def b3_open_state(machine, ecx, args, h):
    machine.guest_write(WORLD_BASE + 0x84 + 8, struct.pack("<I", 2 if h % 3 == 0 else 0))
    return ecx


B3_EVENT_OPEN_CALLEES = {
    0x0061d29f: (3, "thiscall", "probe", b3_open_state),   # fstream::open
    0x0061d500: net_probe(2),                               # istream::read
    0x0061d496: (0, "thiscall", lambda h: 8 + h % 0x40),    # istream::tellg
    0x0061d42a: net_probe(2), 0x0061d3c2: net_probe(1),     # istream::seekg
    0x0061d2f2: net_probe(), 0x0061d34a: net_probe(2),      # fstream::close, ostream::write
    0x0061d1b5: net_probe(1, "cdecl"), 0x0061d1c0: net_probe(1, "cdecl"),  # _mtlock / _mtunlock
    0x00611db0: (2, "thiscall", "this"),                    # Win32::CFileNotFound(name, kind)
    0x00610960: (1, "thiscall", "probe"),                   # Win32::ThrowOutOfMemory (fastcall text, file; line)
    0x006119b0: (1, "thiscall", "probe"),                   # Win32::ThrowAssertmentFailed (the same)
}

# OnStart: the thread at world 0; the session's local / remote player
# (0x424580 / 0x470df0) at world 0x800 / 0x840; the time server bit, the
# ids (B2A's 0x434cd0 / 0x463ab0: 0..4 ids of 0..2), ValueC8 0..3 and the
# other members probed; the vector's constructor 0x4376b0, the index check
# 0x428ee0 and the empty hook 0x59f200 run as code; the bag's allocator
# (+0xc0) 0 or a probed code address (t6) that returns a block or null;
# timeGetTime is an API probe. Net_LinkInit(&value) is recorded with the
# dword it reads (the argument is a stack address, different in ours).
# Dead (exempt): the inlined operator[]'s out-of-range paths
# 0x46a8b4..0x46a908 (the index runs from 0 to length - 1), and 0x46a940
# (no local player: +0x98 was dereferenced at 0x46a75c right after it was
# stored, so a null one would already have faulted there).
B3_ONSTART_ALLOC_FN = 0x00401000   # a code address the allocator preset points at (probed)
B3_ONSTART_DEAD_BLOCKS = (0x0046a8b4, 0x0046a8b8, 0x0046a8d2, 0x0046a8e1, 0x0046a8e5, 0x0046a8fe, 0x0046a902,
                          0x0046a906, 0x0046a908, 0x0046a940)
B3_ONSTART_CALLEES = {
    0x0046dc20: net_probe(),                                         # CNetThread::InitCrcTable
    0x00424580: (0, "thiscall", lambda h: WORLD_BASE + 0x800),       # the session's local player
    0x00470df0: (0, "thiscall", lambda h: WORLD_BASE + 0x840),       # CNetSession::RemotePlayer
    0x00470e00: (0, "thiscall", lambda h: h & 1),                    # IsHost (folded)
    0x00434ec0: net_probe(1),                                        # GameSettings::NetIdOfPlayer
    0x00434cd0: B2A_CALLEES[0x00434cd0], 0x00463ab0: B2A_CALLEES[0x00463ab0],
    0x00437fe0: net_probe(1),
    0x00473270: (1, "thiscall", "probe", None,                       # Net_LinkInit(&value)
                 lambda m, ecx, a: (_stack_or(a[0]), struct.unpack("<I", m.guest_read(a[0], 4))[0])),
    0x0060b430: net_probe(1),                                        # WCIsvList::insert
    0x00431880: net_probe(), 0x0049db10: net_probe(2), 0x0049dec0: net_probe(),
    0x00436f70: (0, "thiscall", lambda h: h % 4),                    # GameSettings::ValueC8
    B3_ONSTART_ALLOC_FN: (0, "thiscall", lambda h: 0 if h % 5 == 0 else WORLD_BASE + 0x900),  # the bag's allocator
    0x0046a090: net_probe(),                                         # CNetThreadBase::OnStart
}


def b3_onstart_world(rng, pool, args):
    return [(0x44, WORLD_BASE + 0xa00, 4), (0x48, rng.getrandbits(32), 4),
            (0x88, rng.choice([0, 1]), 1), (0x89, rng.choice([0, 0, 1]), 1), (0x8a, rng.choice([0, 1]), 1),
            (0xc0, rng.choice([0, 0, B3_ONSTART_ALLOC_FN]), 4)]


SPECS += [
    # EAX: the last callee's leftover, not read by the callers (0x46aa27,
    # 0x46aa4b, 0x46f5af, 0x46f5db; t6). Dead (exempt): 0x49dc28, the
    # inlined erase(0, npos) of the joined path keeps 0 characters, and
    # _Grow(0, false) 0x401f80 returns false for 0.
    Spec("CEventFile_Open", 0x0049db10, "thiscall", [one_of(WORLD_BASE + 0x200), one_of(0, 0, 0, 1, 1, 2, 7)],
         eax_mask=0, exempt_blocks=(0x0049dc28,), presets=b3_event_open_world, globals=null_string_count, new_fails=0.1, callees=B3_EVENT_OPEN_CALLEES),
    Spec("CNetThread_OnStart", 0x0046a710, "thiscall", [], eax_mask=0, presets=b3_onstart_world,
         new_fails=0.1, callees=B3_ONSTART_CALLEES,
         exempt_blocks=B3_ONSTART_DEAD_BLOCKS),
]


# -- b3-part4: CMenuSharedData::~CMenuSharedData 0x467070
# (menu_shared_destroy.cpp): the shared data at world 0, online / unlinked
# random, the two events null or objects at world +0x1000 / +0x1100 whose
# base at +4 has FAKE_VTABLE (slot 0 probed). The six vectors have no block
# or one of 0..3 elements (shortcuts with FAKE_VTABLE, players, versions; the
# sessions and strings none, because the string's _Tidy 0x402170 is probed
# here and inlined in our elements' destructors: with elements they are in
# the in-process test and in the vector destructors' own specs); their
# destructors run as code. The other callees are probed (the members'
# destructors have their own specs; CLock as a probe keeps the settings lock
# out of it).
# (offset, whether it has elements)
MSD_VECTORS = ((0x18, True), (0x34, False), (0x50, True), (0x284, False), (0x2a0, False), (0x2bc, True))


def msd_destroy_world(rng, pool, args):
    out = [(0x15c, rng.choice([0, 1, rng.randrange(256)]), 1), (0x15d, rng.choice([0, 1, rng.randrange(256)]), 1),
           (0x1004, FAKE_VTABLE, 4), (0x1104, FAKE_VTABLE, 4)]
    out.append((0, 0 if rng.random() < 0.25 else WORLD_BASE + 0x1000, 4))
    out.append((4, 0 if rng.random() < 0.25 else WORLD_BASE + 0x1100, 4))
    for k, (at, elements) in enumerate(MSD_VECTORS):
        out += [(at + 8, 0 if rng.random() < 0.25 else WORLD_BASE + 0x1400 + 0x100 * k, 4),
                (at + 0x10, rng.randrange(4) if elements else 0, 4)]
    out += [(0x1400 + 0x40 * i, FAKE_VTABLE, 4) for i in range(3)]
    return out


MSD_DESTROY_CALLEES = {
    0x005b6c20: (0, "thiscall", "probe"), 0x0060da00: (1, "thiscall", "probe"), 0x0060da20: (0, "thiscall", "probe"),
    0x00467890: (0, "thiscall", "probe"),
    0x005dac50: (0, "thiscall", "probe"), 0x00407b10: (2, "thiscall", "probe"), 0x00402170: (1, "thiscall", "probe"),
    0x005ba7b0: (0, "thiscall", "probe"),
}

SPECS += [
    Spec("CMenuSharedData_Destroy", 0x00467070, "thiscall", [], presets=msd_destroy_world, virtuals={0x00: 1},
         callees=MSD_DESTROY_CALLEES, eax_mask=0),
]


# -- b3-part4: CMenuSharedData::CMenuSharedData 0x466dd0
# (menu_shared_construct.cpp): the object at world 0, (lobbyClient,
# lobbyManager) random (the client null a third of the time). The vectors'
# constructors run as code; the other members' constructors, CEvent
# (returns this), Create, IsConnected and the lobby calls are probes;
# operator new runs (fails now and then). ThrowOutOfMemory
# is a probe that returns (t6; as in the in-process test): with every
# allocation failing, the run goes on to the second event's failed
# allocation and its check (0x466fe2, 0x466ff0), which a throwing probe
# never reached.
MSD_CONSTRUCT_CALLEES = {
    0x005ba300: (0, "thiscall", "probe"), 0x00402170: (1, "thiscall", "probe"), 0x005bb040: (0, "thiscall", "probe"),
    0x005da750: (0, "thiscall", "probe"),
    0x0060c510: (0, "thiscall", "this"), 0x0060c530: (4, "thiscall", "probe"), 0x00610960: (1, "fastcall", "probe"),
    0x005dd3a0: (0, "thiscall", "probe"), 0x004120a0: (0, "thiscall", "probe"), 0x00450e60: (3, "thiscall", "probe"),
    0x005dadf0: (0, "thiscall", "probe"),
}

SPECS += [
    Spec("CMenuSharedData_Construct", 0x00466dd0, "thiscall",
         [lambda rng, pool: 0 if rng.random() < 0.33 else rng.getrandbits(32), anything],
         callees=MSD_CONSTRUCT_CALLEES, new_fails=0.15),
]
