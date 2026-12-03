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
