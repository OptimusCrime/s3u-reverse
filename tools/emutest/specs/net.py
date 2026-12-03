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
