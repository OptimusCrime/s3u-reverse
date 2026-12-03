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
