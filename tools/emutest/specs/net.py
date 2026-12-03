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
    ("vf05", 0x005eef60), ("OnMessage04", 0x005ef190), ("OnMessage05", 0x005ef3c0), ("OnMessage06", 0x005ef5f0),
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
    Spec("Lobby_CSocketAddress_SetPort", 0x005ecec0, "thiscall", [anything], globals=lobby_address_globals,
         callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_CSocketAddress_GetSockAddr", 0x005ed200, "thiscall", [], callees=LOBBY_FIELD_CALLEES),
    Spec("Lobby_CSocketAddress_vf00", 0x005ed210, "thiscall", [anything], callees=LOBBY_FIELD_CALLEES),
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
         callees=LOBBY_FIELD_CALLEES),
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
    Spec("Lobby_CLMMessageBlock_Destroy", 0x006014b0, "thiscall", [], presets=protocol_world),
    Spec("Lobby_CLMMessageBlock_ScalarDeletingDestructor", 0x006013e0, "thiscall", [string_bool],
         presets=protocol_world),
    Spec("Lobby_CLMMessageBlock_Assign", 0x00601510, "thiscall", [one_of(WORLD_BASE, WORLD_BASE + BLOCK_OTHER)],
         presets=protocol_world, new_fails=0.05),
    Spec("Lobby_CLMMessageBlock_GetResendAt", 0x006017a0, "thiscall", [PROTOCOL_OUT], presets=protocol_world),
    Spec("Lobby_CLMMessageBlock_SetSent", 0x006017b0, "thiscall", [anything]),
    Spec("Lobby_CLMMessageBlock_ScheduleResend", 0x006017c0, "thiscall", [anything], presets=protocol_world),
    Spec("Lobby_CLMMessageBlock_AppendMessage", 0x006017f0, "thiscall", [PROTOCOL_OTHER], presets=protocol_world,
         new_fails=0.05),
    Spec("Lobby_CLMMessageBlock_AppendMessageId", 0x00601d10, "thiscall", [anything], presets=protocol_world,
         new_fails=0.05),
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
    Spec("Lobby_CPlayerProtocol_SetTimer_6062f0", 0x006062f0, "thiscall", [anything]),
    Spec("Lobby_CPlayerProtocol_IsIdle_606550", 0x00606550, "thiscall", [], presets=player_protocol_world),
    Spec("Lobby_CPlayerProtocol_GetState", 0x00606570, "thiscall", [], presets=player_protocol_world),
    Spec("Lobby_CPlayerProtocol_AdjustConnectionTimeout", 0x00606580, "thiscall", [anything],
         presets=player_protocol_world, callees=ADJUST_TIMEOUT_CALLEES, new_fails=0.05),
    # EAX of the destructor: the virtual's, or the caller's leftover (no
    # caller reads it).
    Spec("Lobby_CPlayerIndex_Destroy", 0x00606950, "thiscall", [], presets=player_index_world, virtuals={0x00: 1},
         eax_mask=0),
    Spec("Lobby_CPlayerIndex_ScalarDeletingDestructor", 0x00606610, "thiscall", [string_bool],
         presets=player_index_world, virtuals={0x00: 1}),
    Spec("Lobby_CLobbyProtocol_Update_608ea0", 0x00608ea0, "thiscall", [anything], callees=PLAYER_CALLEES),
    Spec("Lobby_CLobbyProtocol_Update_608ec0", 0x00608ec0, "thiscall", [anything], callees=PLAYER_CALLEES),
    Spec("Lobby_CLobbyProtocol_Update_6095e0", 0x006095e0, "thiscall", [anything, anything], callees=PLAYER_CALLEES),
    Spec("Lobby_CLobbyProtocol_Receive_6095b0", 0x006095b0, "thiscall", [anything, PROTOCOL_OTHER],
         presets=protocol_world, callees=PLAYER_CALLEES),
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
    Spec("LobbyClient_CGroup_GetBlock54", 0x005db4c0, "thiscall", [one_of(LC_OTHER)]),
    Spec("LobbyClient_CGroup_GetCountOr78", 0x005db4f0, "thiscall", [], presets=lc_group_count),
    Spec("LobbyClient_CGroup_GetBlock84", 0x005db500, "thiscall", [one_of(LC_OTHER)]),
    Spec("LobbyClient_CGroup_GetFlag80", 0x005db520, "thiscall", []),
    Spec("LobbyClient_CGroup_GetVector9c", 0x005db530, "thiscall", []),
    Spec("LobbyClient_CGroup_GetVectorB8", 0x005db540, "thiscall", []),
    Spec("LobbyClient_CGroup_GetVectorD4", 0x005db550, "thiscall", []),
    Spec("LobbyClient_CGroup_GetVector100", 0x005db560, "thiscall", []),
    Spec("LobbyClient_CGroup_Less", 0x005db570, "thiscall", [one_of(LC_OTHER)], presets=lc_equal_status),
    Spec("LobbyClient_CGroup_SetSettings78", 0x005dbf60, "thiscall", [anything, anything, anything]),
    # void: EAX is the caller's.
    Spec("LobbyClient_CGroup_SetBlock84", 0x005dc1c0, "thiscall", [one_of(LC_OTHER)], eax_mask=0),
    Spec("LobbyClient_CChatMessage_Construct", 0x005dc1e0, "thiscall", []),
    Spec("LobbyClient_CChatMessage_GetUnk1c", 0x005dc4d0, "thiscall", []),
    # AL only: the upper bytes are the caller's.
    Spec("LobbyClient_CPrivateChat_IsFlag174", 0x005dc750, "thiscall", [], eax_mask=0xFF),
    Spec("LobbyClient_CPrivateChat_GetPartner", 0x005dc760, "thiscall", []),
    Spec("LobbyClient_CPrivateChat_GetUnk178Address", 0x005dc770, "thiscall", []),
    Spec("LobbyClient_CPrivateChat_SetFlag174", 0x005dc800, "thiscall", [], eax_mask=0),
    # Lobby::EqualField4 0x606ac0 runs (S3.EXE's code).
    Spec("LobbyClient_CPrivateChat_Equal", 0x005dc780, "thiscall", [one_of(LC_OTHER, WORLD_BASE)]),
    Spec("LobbyClient_CStatusMessage_Construct", 0x005dc820, "thiscall", [anything, anything, anything]),
    Spec("LobbyClient_CStatusMessage_Equal", 0x005dc840, "thiscall", [one_of(LC_OTHER)], presets=lc_equal_status),
    Spec("LobbyClient_CLobbySession_GetMember11c", 0x005c6150, "thiscall", []),
    Spec("LobbyClient_CLobbySession_IsConnectionLost", 0x005cb7d0, "thiscall", [], eax_mask=0xFF),
    Spec("Lobby_GetVirtualBaseMember4_5c9e10", 0x005c9e10, "thiscall", [], presets=lc_vbtable),
]


# -- lobbyclient-r14: CLobbyClient's forwarders (lobby_client.cpp): the
# session pointer (+4) at world + 0x400, the session member probed.
def lc_client(rng, pool, args):
    return [(4, WORLD_BASE + 0x400, 4)]


LC_FORWARDERS = (
    ("LobbyClient_CLobbyClient_Login", 0x005dcc70, 7, 0x005c50a0),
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
    Spec("LobbyClient_CPrivateChat_Destroy", 0x005dc6f0, "thiscall", [], callees=LC_CHAT_CALLEES),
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
         presets=lc_session, new_fails=0.2, callees={0x0060b430: (1, "thiscall", "probe")}),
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


def lc_send_locked(rng, pool, args):
    return [(0x7c, rng.choice([0, 1]), 1)]


SPECS += [
    Spec("Lobby_CLMGetLobbyServerList_Construct", 0x005e16f0, "thiscall", [],
         callees={0x00601e80: (1, "thiscall", "this")}),
    Spec("LobbyClient_CHelperThread_DeletingDestructor", 0x005e1690, "thiscall", [anything],
         callees={0x005c44a0: (0, "thiscall", "probe"), 0x005befd0: (0, "thiscall", "probe"),
                  0x0060dff0: (0, "thiscall", "probe")}),
    # IsConnectionLost 0x5cb7d0 runs (S3.EXE's code, byte +0x7c).
    Spec("LobbyClient_CLobbySession_SendLocked", 0x005cba60, "thiscall", [anything], presets=lc_send_locked,
         callees={0x0060da00: (1, "thiscall", "probe"), 0x0060da20: (0, "thiscall", "probe"),
                  0x006091c0: (2, "thiscall", "probe")}),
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
                  0x005c5040: (1, "thiscall", "probe")}),
]


# -- lobbyclient-r15: CHelperThread's constructor, destructor and OnIdle
# (lobby_helper_thread_lifetime.cpp). The object at the world; without
# mostDerived (and for the destructor, ECX = world + 0x1c) its vbtable at
# world + 0x100 with random base offsets. The Win32 base constructors and
# destructors are probed (verified elsewhere; they would build real threads
# and queues). OnIdle: ECX = world + 0x44, the session (+0xc) at world +
# 0x200 with vtable = emu.FAKE_VTABLE (slot 0: the wait), the protocol
# handler (+8) at world + 0x300; the Lobby.cpp / protocol.cpp callees are
# probed (not reimplemented yet), the receive writes the frame id through
# its third argument; the frame buffer and the id's address (stack) are
# recorded as "local". Not reachable here: the catch blocks (0x5c4595,
# 0x5c467e: only a thrown Lobby::CSocketError* gets there; the in-process
# test LobbyHelperThreadLifetime throws one at every call).
def helper_thread_vbtable(rng, pool, args):
    return [(0, WORLD_BASE + 0x100, 4)] + [(0x100 + 4 * k, 8 + rng.randrange(0x30) * 4, 4) for k in range(3)]


def helper_thread_idle_world(rng, pool, args):
    return [(0xc, WORLD_BASE + 0x200, 4), (8, WORLD_BASE + 0x300, 4), (0x200, FAKE_VTABLE, 4)]


def _frame_id_effect(machine, ecx, args, h):
    machine.guest_write(args[2], struct.pack("<I", h & 0xFFFFFFFF))


HELPER_THREAD_LIFETIME_CALLEES = {
    0x0060df70: (2, "thiscall", "probe"),   # Win32::CThread::CThread
    0x0060d690: (1, "thiscall", "probe"),   # Win32::CMessageQueue::CMessageQueue
    0x0060f290: (3, "thiscall", "probe"),   # Win32::CMessagedThread::CMessagedThread
    0x0060f340: (0, "thiscall", "probe"),   # Win32::CMessagedThread::~CMessagedThread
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
         presets=helper_thread_vbtable, callees=HELPER_THREAD_LIFETIME_CALLEES),
    Spec("LobbyClient_CHelperThread_OnIdle", 0x005c4520, "fastcall", [one_of(WORLD_BASE + 0x44), anything],
         presets=helper_thread_idle_world, virtuals={0: 2}, callees=HELPER_THREAD_LIFETIME_CALLEES, max_cases=400,
         cover_until=0x005c46ad, exempt_blocks=(0x005c4595, 0x005c45b8, 0x005c45c0, 0x005c45e0,
                                                0x005c467e, 0x005c4691, 0x005c4699)),
]


# -- lobbyclient-r15: CLobbySession::StopHelperThread and ~CLobbySession
# (lobby_session_lifetime.cpp). The helper thread (+0x50) at world + 0x200
# or none, its vbtable at world + 0x300 (CThread base at a random offset),
# the vtable at that base = emu.FAKE_VTABLE (slot 0: the wait, 2 arguments)
# and the one 4 bytes after it = FAKE_VTABLE + 0x10 (slot 0x10: the
# deleting destructor). The destructor's member destructors are probed
# (verified elsewhere; on random vectors they would free garbage), the
# connection (+0x54) has vtable FAKE_VTABLE + 0x10 too, the lock (+0x4c) is
# a random pointer (the free is the emulator's operator delete). Not
# reachable here: StopHelperThread's catch block 0x5c4f86 (a thrown
# Win32::CHResult*; the in-process test LobbySessionLifetime throws at
# every call).
def stop_helper_world(rng, pool, args):
    offset = 8 + rng.randrange(0x30) * 4
    fields = [(0x200, WORLD_BASE + 0x300, 4), (0x304, offset, 4), (0x200 + offset, FAKE_VTABLE, 4),
              (0x204 + offset, FAKE_VTABLE + 0x10, 4), (0x400, FAKE_VTABLE + 0x10, 4)]
    fields.append((0x50, WORLD_BASE + 0x200 if rng.random() < 0.8 else 0, 4))
    fields.append((0x54, WORLD_BASE + 0x400 if rng.random() < 0.8 else 0, 4))
    if rng.random() < 0.3:
        fields.append((0x4c, 0, 4))
    return fields


SESSION_DESTROY_CALLEES = {address: (0, "thiscall", "probe") for address in (
    0x0060d660, 0x005ee520, 0x005ee0e0, 0x0061cd79, 0x0061cb9e, 0x0044de40, 0x0044cf50, 0x005dfe80,
    0x005de270, 0x0044db90, 0x00458980, 0x005df1a0, 0x005df7a0, 0x00466190, 0x0040a280, 0x005df310)}
SESSION_DESTROY_CALLEES.update({
    0x0060f480: (3, "thiscall", "probe"),   # Win32::CMessagedThread::PostThreadMessage
    0x0044d4e0: (1, "thiscall", "probe"),   # the group vector's clear
    0x00407b10: (2, "thiscall", "probe"),   # std::string::erase
    0x00402170: (1, "thiscall", "probe"),   # std::string::_Tidy
})

SPECS += [
    Spec("LobbyClient_CLobbySession_StopHelperThread", 0x005c4f30, "thiscall", [], presets=stop_helper_world,
         virtuals={0: 2, 0x10: 1}, callees=SESSION_DESTROY_CALLEES, cover_until=0x005c4fd1,
         exempt_blocks=(0x005c4f86, 0x005c4f8d, 0x005c4f93, 0x005c4f99)),
    Spec("LobbyClient_CLobbySession_Destroy", 0x005c4d30, "thiscall", [], presets=stop_helper_world,
         virtuals={0: 2, 0x10: 1}, callees=SESSION_DESTROY_CALLEES),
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
         callees=SESSION_SEND_CALLEES),
    Spec("LobbyClient_CLobbySession_RemoveGroup", 0x005caf60, "thiscall", [_send_object, _send_object],
         callees=SESSION_SEND_CALLEES),
    Spec("LobbyClient_CLobbySession_SendGameStatus", 0x005cb000, "thiscall", [_send_object] + [anything] * 5,
         callees=SESSION_SEND_CALLEES),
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
         callees=PLAYER_RECORD_CALLEES, exempt_blocks=(0x005da27c, 0x005da2e1, 0x005da372)),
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
    Spec("LobbyClient_CLobbyClientError_Construct", 0x005d9a30, "thiscall", [anything, anything, one_of(0, 1)],
         presets=player_full_world, callees=PLAYER_RECORD_CALLEES, exempt_blocks=(0x005d9b37, 0x005d9b5c)),
    # Dead: as in the constructor (0x5d9c5d, 0x5d9c7f).
    Spec("LobbyClient_CLobbyClientError_Destroy", 0x005d9bc0, "thiscall", [], presets=ERROR_STRINGS,
         callees=PLAYER_RECORD_CALLEES, exempt_blocks=(0x005d9c5d, 0x005d9c7f)),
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
         virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: _chat_find_index}, callees=CLOSE_CHAT_CALLEES),
]
