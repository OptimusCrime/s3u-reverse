"""Emulator specs, part `watcom`: specs of the replacements in src/s3re/watcom/.

Not a standalone module: specs/__init__.py executes every part, in
PARTS order, into one shared namespace (common first), so a part uses
the names of common.py and of its own earlier lines without imports.
"""


# -- batch 24: Watcom pointer vector (watcom/ptr_vector.cpp) ----------------
#
# The vector at world offset 0 (ECX = the world): vtable = emu.FAKE_VTABLE
# (slot 0x04 is the "length changed" call), data in scratch 0.

VECTOR_VIRTUALS = {0x04: 1}


def vector_state(rng, pool, args):
    capacity = rng.choice([0, 0, 1, 2, rng.randrange(8), rng.getrandbits(32)])
    length = rng.choice([0, 0, 1, 2, 3, rng.randrange(8), 0x80000000, 0x80000001, rng.getrandbits(32)])
    return [(0, FAKE_VTABLE, 4), (8, WORLD_BASE + SCRATCH, 4), (0xc, capacity, 4),
            (0x10, rng.randint(-2, 6) & 0xFFFFFFFF, 4), (0x14, length, 4)]

SPECS += [
    # n * 4 wraps for large n; the fake heap refuses blocks it can't hold.
    Spec("PtrVector_Resize", 0x00429a00, "thiscall", [small_or_anything(0, 6)], presets=vector_state),
    Spec("PtrVector_ResizeClampLength", 0x00437fe0, "thiscall", [small_or_anything(0, 6)], presets=vector_state),
    # 0x428f7f (clamp the length to 1 after growing) is dead: this path is
    # only taken when the length was 0.
    Spec("PtrVector_Index", 0x00428ee0, "thiscall", [small_or_anything(-3, 8)], presets=vector_state,
         virtuals=VECTOR_VIRTUALS, new_fails=0.2, exempt_blocks=(0x428f7f,)),
]


# -- batch 27: Watcom vector of strings, resize (watcom/string_vector.cpp) ---
#
# The vector at world offset 0; its entries (16-byte strings) in scratch
# slot 0, their buffers in slots 1.. (one 0x100-byte area per entry, some
# shared). The new strings' allocator byte is the low byte of n.


def string_vector_state(rng, pool, args):
    capacity = rng.choice([0, 1, 2, 3, 4, 5, 6])
    filled = rng.randint(0, capacity) if rng.random() < 0.9 else rng.randint(-2, 0) & 0xFFFFFFFF
    fields = [(0, FAKE_VTABLE, 4), (8, WORLD_BASE + SCRATCH if capacity else rng.choice([0, WORLD_BASE + SCRATCH]), 4),
              (0xc, capacity, 4), (0x10, filled, 4), (0x14, rng.randrange(8), 4)]
    ptrs = []
    for i in range(capacity):
        shared = rng.choice(ptrs) if ptrs and rng.random() < 0.3 else None
        entry, ptr = string_fields(rng, SCRATCH + 16 * i, SCRATCH + SCRATCH_SLOT_BYTES + 0x100 * i,
                                   shared_ptr=shared)
        fields += entry
        if ptr:
            ptrs.append(ptr)
    return fields

SPECS += [
    # Dead, in the inlined destructor of the old entries: 0x40a6d0 is the
    # _Eos after erase(0, npos) (new length 0: _Grow returns false); 0x40a6fc
    # decrements the count byte, but the split before the erase left the
    # buffer unshared (count 0) or frozen.
    Spec("StringVector_Resize", 0x0040a580, "thiscall", [small_or_anything(0, 8)], presets=string_vector_state,
         new_fails=0.1, exempt_blocks=(0x0040a6d0, 0x0040a6fc)),
]


# -- WCBareVectorBase<unsigned short> constructor (ushort_vector.cpp, session 55) --
# n small, 0, or any (n * 2 wraps); operator new fails in some cases.
SPECS += [
    Spec("WCBareVectorBase_UShort_Construct", 0x00462df0, "thiscall",
         [lambda rng, pool: rng.choice([0, 0, 1, 10, rng.randrange(64), rng.getrandbits(32), 0x80000000])],
         new_fails=0.15),
]


# -- Watcom vector constructors and destructors (vectors_*.cpp, session 56) --
#
# The vector at world offset 0. Destructors: data 0 or a block in scratch
# slot 0, filled -2..6 (the player-vector destructors call
# ~DirkPlayer 0x49ec80 per element: probed). Constructors: capacity
# small, 0 or any (the product wraps), operator new fails in some cases.

WATCOM_TRIVIAL_VECTOR_DESTRUCTORS = (
    0x4143b0, 0x427de0, 0x427e40, 0x437570, 0x44caa0, 0x44cca0, 0x457a10, 0x462870, 0x462b00,
    0x4721c0, 0x472240, 0x4722e0, 0x472360, 0x472440, 0x4990c0, 0x4992f0, 0x44e240, 0x462eb0,
    0x462f10, 0x466190, 0x472660, 0x472bb0, 0x472c10, 0x472e00, 0x473000, 0x473060, 0x4a1140)
WATCOM_PLAYER_VECTOR_DESTRUCTORS = (0x4141a0, 0x4a11a0)
WATCOM_VECTOR_CONSTRUCTORS = (
    0x437630, 0x44ce10, 0x462c70, 0x466110, 0x472700, 0x4727a0, 0x4728a0, 0x472920, 0x44ce90,
    0x457fb0, 0x457f20, 0x458500, 0x457ea0, 0x472820, 0x462cf0)
WATCOM_BARE_VECTOR_CONSTRUCTORS = (0x437c90, 0x458a60, 0x4586f0, 0x4377a0, 0x428c10, 0x428e70, 0x429080, 0x429410)


def watcom_vector_to_destroy(rng, pool, args):
    return [(8, rng.choice([0, WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH]), 4),
            (0x10, rng.randint(-2, 6) & 0xFFFFFFFF, 4)]


def watcom_capacity(rng, pool):
    return rng.choice([0, 0, 1, 2, rng.randrange(65), rng.randrange(65), rng.getrandbits(32),
                       0x40000000 + rng.randrange(4), 0x80000000])


SPECS += [Spec(f"VectorDestructor_{a:x}", a, "thiscall", [], presets=watcom_vector_to_destroy)
          for a in WATCOM_TRIVIAL_VECTOR_DESTRUCTORS]
SPECS += [Spec(f"VectorDestructor_{a:x}", a, "thiscall", [], presets=watcom_vector_to_destroy,
               callees={0x0049ec80: (0, "thiscall", "probe")})
          for a in WATCOM_PLAYER_VECTOR_DESTRUCTORS]
SPECS += [Spec(f"VectorConstructor_{a:x}", a, "thiscall", [watcom_capacity, anything], new_fails=0.2)
          for a in WATCOM_VECTOR_CONSTRUCTORS]
SPECS += [Spec(f"BareVectorConstructor_{a:x}", a, "thiscall", [watcom_capacity], new_fails=0.2)
          for a in WATCOM_BARE_VECTOR_CONSTRUCTORS]

# The string-vector destructors (string_vector.cpp, session 56) on the same
# vectors as StringVector_Resize. Dead in the inlined ~string: the _Eos
# after erase(0, npos) (new length 0: _Grow returns false), as 0x40a6d0 in
# StringVector_Resize.
SPECS += [Spec(f"StringVectorDestructor_{a:x}", a, "thiscall", [], presets=string_vector_state,
               exempt_blocks=(dead,))
          for a, dead in ((0x409d50, 0x409df3), (0x44c980, 0x44ca23), (0x40a280, 0x40a323),
                          (0x44cf50, 0x44cff3))]
SPECS += [Spec("VectorDestructor_414240", 0x00414240, "thiscall", [], presets=watcom_vector_to_destroy,
               callees={0x004a04d0: (0, "thiscall", "probe")})]


# -- list bases, skip-list iterators, vector callbacks (session 56) ---------
SPECS += [Spec(f"IsvListConstructor_{a:x}", a, "thiscall", []) for a in (0x41b080, 0x428bd0, 0x428bf0)]
SPECS += [Spec(f"SkipListIterConstructor_{a:x}", a, "thiscall", [anything]) for a in (0x4726e0, 0x472780, 0x499600,
                                                                                       0x5c34f0, 0x5ffc60)]
SPECS += [Spec(name, address, "stdcall", [anything, anything], callees={member: (1, "thiscall", "probe")})
          for name, address, member in (("PlayerVectorEquivalent", 0x437530, 0x49f100),
                                        ("TeamVectorLessThan", 0x437550, 0x4a05a0),
                                        ("LobbyVectorEquivalent", 0x44c4a0, 0x606ac0))]


# -- inline comparison callbacks (vector_callbacks.cpp, session 56) ---------
# a and b point into scratch slots 0 and 1 (offset 0x20, so the skip-list
# keys before them are inside); slot 1 often repeats slot 0's bytes. The
# string callback gets strings there (buffers in slots 2 and 3).


def callback_buffers(rng, pool, args):
    a = [rng.getrandbits(8) for _ in range(0x160)]
    b = list(a) if rng.random() < 0.7 else [rng.getrandbits(8) for _ in range(0x160)]
    for _ in range(rng.randrange(3)):
        b[rng.randrange(0x160)] = rng.getrandbits(8)
    if rng.random() < 0.3:
        b[0x20 - 0x14 + rng.randrange(0x18)] ^= 1
    return ([(SCRATCH + i, v, 1) for i, v in enumerate(a)] +
            [(SCRATCH + SCRATCH_SLOT_BYTES + i, v, 1) for i, v in enumerate(b)])


def string_callback_buffers(rng, pool, args):
    fields = callback_buffers(rng, pool, args)
    letters = [0x61, 0x62, 0x80, 0xff]
    first = None
    for slot in (0, 1):
        length = rng.randrange(13)
        text = [first[k] if first and k < len(first) and rng.random() < 0.75 else rng.choice(letters)
                for k in range(length)]
        first = first or text
        buffer = SCRATCH + (2 + slot) * SCRATCH_SLOT_BYTES
        none = length == 0 and rng.random() < 0.5
        base = SCRATCH + slot * SCRATCH_SLOT_BYTES + 0x20
        fields += [(buffer + k, v, 1) for k, v in enumerate(text + [0])]
        fields += [(base + 4, 0 if none else WORLD_BASE + buffer, 4), (base + 8, length, 4)]
    return fields


CALLBACK_ARGS = [lambda rng, pool: WORLD_BASE + SCRATCH + 0x20,
                 lambda rng, pool: WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES + 0x20]
SPECS += [Spec(name, address, "stdcall", CALLBACK_ARGS, presets=callback_buffers)
          for name, address in (("UShortVectorEquivalent", 0x462850), ("ChunkDescriptionEquivalent", 0x499050),
                                ("SkipDictKeyLess_457a70", 0x457a70), ("SkipDictKeyLess_4a6b20", 0x4a6b20),
                                ("SkipDictKeyLess_428100", 0x428100), ("SkipDictKeyEqual_4a6b00", 0x4a6b00),
                                ("SkipDictKeyEqual_5c33a0", 0x5c33a0), ("SkipDictKeyLess_5c33c0", 0x5c33c0))]
SPECS += [Spec("StringVectorLessThan", 0x0044c910, "stdcall", CALLBACK_ARGS, presets=string_callback_buffers)]


# -- base_init_upto (vector_init.cpp, session 56) ---------------------------
# The vector at world offset 0, its block 2 elements into scratch slot 0
# (filled may be -2); the element constructors probed (the CTeam one is
# ours, with its own spec). The library declares the function void; EAX is
# left over (callers don't read it).


def init_upto_state(size):
    def presets(rng, pool, args):
        n = args[0] - (1 << 32) if args[0] & 0x80000000 else args[0]
        # A null block only with filled 0 and n <= 0 (other elements would
        # be wild addresses in both versions).
        data = rng.choice([WORLD_BASE + SCRATCH + 2 * size] * 3 + ([0] if n <= 0 else []))
        filled = rng.randint(-2, 8) if data else 0
        return [(8, data, 4), (0x10, filled & 0xFFFFFFFF, 4)]
    return presets


def init_upto_n(rng, pool):
    return rng.randint(-2, 8) & 0xFFFFFFFF


INIT_UPTO_CONSTRUCTORS = {0x4274a0: (0, "thiscall", "probe"), 0x4276b0: (0, "thiscall", "probe"),
                          0x49e8f0: (0, "thiscall", "probe"), 0x4a0200: (0, "thiscall", "probe"),
                          0x5bb040: (0, "thiscall", "probe")}
SPECS += [Spec(f"InitUpTo_{address:x}", address, "thiscall", [init_upto_n],
               presets=init_upto_state(size), eax_mask=0, callees=INIT_UPTO_CONSTRUCTORS)
          for address, size in ((0x428e50, 4), (0x40a1d0, 16), (0x429040, 0x20), (0x4293d0, 0x14),
                                (0x414650, 0xcc), (0x414b10, 0x40), (0x463350, 0x60))]


# -- WCSkipListIterBase::operator++ (list_iterators.cpp, session 56) --------
# The iterator at world offset 0; the dictionary in scratch slot 0 (header
# pointer at +0x70 -> a header node at +0xb0), a chain of up to 4 nodes at
# +0x80 + 0x10 k.


def skip_iter_state(rng, pool, args):
    base = WORLD_BASE + SCRATCH
    nodes = rng.randrange(5)
    fields = [(SCRATCH + 0x70, base + 0xb0, 4)]
    for k in range(nodes + 1):
        at = 0xb0 if k == 0 else 0x80 + 0x10 * (k - 1)
        fields.append((SCRATCH + at, base + 0x80 + 0x10 * k if k < nodes else 0, 4))
    current = 0 if nodes == 0 or rng.random() < 0.4 else base + 0x80 + 0x10 * rng.randrange(nodes)
    fields += [(8, rng.choice([0, base, base, base]), 4), (0xc, current, 4),
               (0x10, rng.choice([0, 0, 0, 1, 2]), 4)]
    return fields


SPECS += [Spec("SkipListIter_Increment", 0x00499df0, "thiscall", [], presets=skip_iter_state)]


# -- resize / insertAt of plain-element vectors (vector_insert.cpp, session 56) --
# The vector at world offset 0 with its block in scratch slot 0 (or none),
# capacity 0..6, filled -1..capacity, length 0..capacity, grow 0..3 or odd
# (2^30: the block size wraps; -1: the vector shrinks by one, which reaches
# the keep = new capacity, no-block and length clamp branches); the inserted value in scratch slot 3. Operator new fails in
# some cases.


def plain_vector_state(rng, pool, args):
    capacity = rng.randrange(7)
    data = WORLD_BASE + SCRATCH if capacity or rng.random() < 0.5 else 0
    return [(8, data, 4), (0xc, capacity, 4), (0x10, rng.randint(-1, capacity) & 0xFFFFFFFF, 4),
            (0x14, rng.randint(0, capacity), 4), (0x18, rng.choice([0, 1, 2, 3, 0x40000000, 0xFFFFFFFF]), 4)]


INSERT_INDEX = lambda rng, pool: rng.choice([rng.randint(-2, 8), rng.getrandbits(32)]) & 0xFFFFFFFF  # noqa: E731
SPECS += [
    Spec("ChunkDescriptionBareResize", 0x00499790, "thiscall", [small_or_anything(0, 8)],
         presets=plain_vector_state, new_fails=0.15),
    Spec("ChunkDescriptionResize", 0x00499fb0, "thiscall", [small_or_anything(0, 8)],
         presets=plain_vector_state, new_fails=0.15),
    Spec("WordVectorInsertAt", 0x00428d10, "thiscall", [INSERT_INDEX, scratch(3)],
         presets=plain_vector_state, new_fails=0.15),
    Spec("ChunkDescriptionInsertAt", 0x00499980, "thiscall", [INSERT_INDEX, scratch(3)],
         presets=plain_vector_state, new_fails=0.15),
]
SPECS += [  # round 13: WCValOrderedVector<LobbyClient::CChatMessage>::operator[] (vector_index.cpp)
    # The real resize 0x44e980 runs (the fake heap). Dead (exempt): 0x5415f5
    # (clamp the length to 1 after growing; only reached with length 0).
    Spec("ChatMessageVector_Index", 0x005415b0, "thiscall", [small_or_anything(-3, 8)], presets=vector_state,
         virtuals=VECTOR_VIRTUALS, new_fails=0.2, exempt_blocks=(0x5415f5,)),
]
SPECS += [  # small-r9: the WCValSortedVector<Lobby::CGamePlayerStatus> copy (0x18-byte elements)
    Spec("GamePlayerStatusInsertAt", 0x005419f0, "thiscall", [INSERT_INDEX, scratch(3)],
         presets=plain_vector_state, new_fails=0.15),
]
SPECS += [  # wip/net-r14: the WCValOrderedVector<unsigned short> copies of MenuNetThread.cpp / Net.cpp / nethelp.cpp
    Spec("UShortVectorBareResize", 0x00463d30, "thiscall", [small_or_anything(0, 8)],
         presets=plain_vector_state, new_fails=0.15),
    Spec("UShortVectorResize", 0x004731e0, "thiscall", [small_or_anything(0, 8)],
         presets=plain_vector_state, new_fails=0.15),
    Spec("UShortVectorInsertAt", 0x004a1000, "thiscall", [INSERT_INDEX, scratch(3)],
         presets=plain_vector_state, new_fails=0.15),
]


# -- string vector insertAt / removeAt (string_vector.cpp, session 56) ------
# A consistent vector at world offset 0: count strings (entries in scratch
# slot 0, buffers in slots 1..), filled = length = count, capacity count or
# up to 2 more, grow 0..2 or -1 (the vector shrinks by one: the length
# clamp after the resize); the value string at scratch slot 7 (its buffer in
# slot 8; sometimes sharing an element's buffer), or an element itself.
STRING_VALUE = SCRATCH + 7 * SCRATCH_SLOT_BYTES


def string_vector_room(rng, pool, args):
    count = rng.randrange(6)
    if len(args) > 1 and args[1] != WORLD_BASE + STRING_VALUE:
        count = rng.randint(3, 5)  # the value is one of the first three elements
    capacity = count + rng.randrange(3)
    fields = [(0, FAKE_VTABLE, 4), (8, WORLD_BASE + SCRATCH if capacity else rng.choice([0, WORLD_BASE + SCRATCH]), 4),
              (0xc, capacity, 4), (0x10, count, 4), (0x14, count, 4), (0x18, rng.choice([0, 1, 2, 0xFFFFFFFF]), 4)]
    ptrs = []
    for i in range(count):
        shared = rng.choice(ptrs) if ptrs and rng.random() < 0.3 else None
        entry, ptr = string_fields(rng, SCRATCH + 16 * i, SCRATCH + SCRATCH_SLOT_BYTES + 0x100 * i,
                                   shared_ptr=shared)
        fields += entry
        if ptr:
            ptrs.append(ptr)
    value, _ = string_fields(rng, STRING_VALUE, STRING_VALUE + SCRATCH_SLOT_BYTES,
                             shared_ptr=rng.choice(ptrs) if ptrs else None)
    return fields + value


def string_value(rng, pool):
    if rng.random() < 0.15:
        return WORLD_BASE + SCRATCH + 16 * rng.randrange(3)  # an element (if there is one)
    return WORLD_BASE + STRING_VALUE


# globals: name_null_string_count (ui.py's:
# the static empty string's count byte 0, 1, 0xfe or 0xff, so a source
# without buffer sometimes takes the copy path).
# Dead, in the inlined operator= (assign(x, 0, npos)): the count clamp to
# npos (lengths are at most npos) and the self-assignment path (insertAt:
# its _Xran, as the count is the string's own length; removeAt: never an
# element from itself).
SPECS += [
    Spec("StringVector_InsertAt", 0x004148a0, "thiscall", [lambda rng, pool: rng.randint(-2, 7) & 0xFFFFFFFF, string_value],
         presets=string_vector_room, globals=name_null_string_count, new_fails=0.1,
         exempt_blocks=(0x004149f8, 0x00414a0b)),
    Spec("StringVector_RemoveAt", 0x00429750, "thiscall", [lambda rng, pool: rng.randrange(5)],
         presets=string_vector_room, globals=name_null_string_count,
         exempt_blocks=(0x00429793, 0x00429799, 0x004297a2, 0x004297a7, 0x004297b7, 0x004297b9, 0x004297bd,
                        0x004297e5, 0x004297ed)),
]


# The string-vector copy constructor (session 56): the source is the vector
# StringVector_Resize gets (world offset 0); the new vector in scratch slot 9.
SPECS += [Spec("StringVector_CopyConstruct", 0x00409c40, "fastcall",
               [one_of(WORLD_BASE + SCRATCH + 9 * SCRATCH_SLOT_BYTES), anything, one_of(WORLD_BASE)],
               presets=string_vector_state, new_fails=0.1)]


# -- the sound code's skip-list destructors (skiplist_dicts.cpp, session 57) --
# A random dictionary at world 0 (count sometimes 0); clear and the pair's
# ~CDirectSoundBuffer probed (the library and verified code, own specs);
# the empty error hook 0x59f200 runs.
SKIP_DESTROY_CALLEES = {0x0060bd80: (0, "thiscall", "probe"), 0x005c1fe0: (0, "thiscall", "probe")}


def skip_dict_count(rng, pool, args):
    return [(0x74, rng.choice([0, 0, 1, rng.getrandbits(32)]), 4)]


def skip_iter_node(rng, pool, args):
    return [(0x0C, rng.choice([0, rng.getrandbits(32)]), 4)]


SPECS += [Spec(f"SkipListDestructor_{a:x}", a, "thiscall", [], presets=skip_dict_count, callees=SKIP_DESTROY_CALLEES)
          for a in (0x5c3450, 0x5ffa60, 0x5ffb60, 0x5ffac0, 0x5ffc00, 0x5c33e0)]
# cover_until: Ghidra's function also takes in the static initializer that
# follows it (0x5ffc90).
SPECS += [Spec("SoundEffectDictIter_KeyValue", 0x005ffc80, "thiscall", [], presets=skip_iter_node,
               cover_until=0x005ffc8e)]


# -- the intrusive singly linked list (isv_slist.cpp, wip/ddraw-render) ------
# The list at world 0 (+8 the last link, +0xc the count, +0x10 the
# allocator), a circle of up to 12 links at ISV_LINKS in random order; an
# iterator at ISV_ITER (+8 the list, +0xc the current link, +0x10 state).
# The list's vtable is FAKE_VTABLE (slot 1: destroy a link); the allocator
# is a probe (fastcall size in ECX: recorded with ECX) that hands out
# ISV_BLOCK or null.
ISV_LINKS = 0x100
ISV_ITER = 0x80
ISV_VALUE = 0x60
ISV_BLOCK = SCRATCH + 70 * SCRATCH_SLOT_BYTES
ISV_ALLOC_SLOT = 0x3B0
ISV_VIRTUAL_CODE = FAKE_VTABLE + 0x1000   # emu.VIRTUAL_CODE


def isv_link(k):
    return WORLD_BASE + ISV_LINKS + 8 * k


def isv_world(rng, pool, args):
    links = 0 if rng.random() < 0.15 else rng.randint(1, 12)
    order = list(range(links))
    rng.shuffle(order)
    fields = [(0, FAKE_VTABLE, 4)]
    for i, k in enumerate(order):
        fields.append((ISV_LINKS + 8 * k, isv_link(order[(i + 1) % links]), 4))
    count = links if links == 0 or rng.random() < 0.75 else rng.choice([0, 1, 5, 20])
    fields += [(8, isv_link(order[-1]) if links else 0, 4), (0xC, count, 4),
               (0x10, rng.choice([0, ISV_VIRTUAL_CODE + ISV_ALLOC_SLOT]), 4),
               (ISV_ITER + 8, rng.choice([0, WORLD_BASE, WORLD_BASE, WORLD_BASE]), 4),
               (ISV_ITER + 0xC, rng.choice([0, isv_link(rng.choice(order))]) if links else 0, 4),
               (ISV_ITER + 0x10, rng.choice([0, 0, 2, rng.getrandbits(32)]), 4)]
    return fields


def isv_link_arg(rng, pool):
    return isv_link(rng.randrange(12)) if rng.random() < 0.9 else 0


def isv_index(rng, pool):
    return rng.choice([rng.randrange(14), -rng.randrange(3) & 0xFFFFFFFF, rng.randrange(40), rng.getrandbits(32)])


def isv_allocate(h):
    return 0 if h % 4 == 0 else WORLD_BASE + ISV_BLOCK


ISV_VIRTUALS = {0x04: 1, ISV_ALLOC_SLOT: (0, {}, {"returns": isv_allocate})}


def isv_spec(name, address, args, **kwargs):
    return Spec(name, address, "thiscall", args, presets=isv_world, virtuals=ISV_VIRTUALS, **kwargs)


SPECS += [
    # base_next(link, reset): the link is one of the list's when it is not reset.
    isv_spec("WCIsvSListBase_Next", 0x0060b400, [isv_link_arg, one_of(0, 0, 1, 0x100)]),
    isv_spec("WCIsvSListBase_IndexCheck", 0x0060b460, [isv_index]),
    isv_spec("WCIsvSListBase_BeforeFind", 0x0060b4b0, [isv_index]),
    isv_spec("WCIsvSListBase_Get", 0x0060b500, [isv_index]),
    isv_spec("WCIsvSListBase_Clear", 0x0060b550, []),
    isv_spec("WCIsvSListBase_ClearAndDestroy", 0x0060b560, []),
    Spec("WCIsvSListIter_Advance", 0x0060b5f0, "fastcall",
         [one_of(WORLD_BASE + ISV_ITER), anything, isv_index], presets=isv_world, virtuals=ISV_VIRTUALS),
    isv_spec("WCPtrListBase_NewLink", 0x00463b50, [one_of(WORLD_BASE + ISV_VALUE)], new_fails=0.2),
]


# -- wip/watcom-r6: more instantiations of the vector constructors and
# destructors (vectors_*.cpp), on the presets above.
WATCOM_R6_TRIVIAL_VECTOR_DESTRUCTORS = (0x4145f0, 0x42f8c0, 0x499630, 0x49b7f0, 0x541690, 0x5b7c10, 0x5de270,
                                        0x5de2d0, 0x5f3de0, 0x61aab0)
WATCOM_R6_VECTOR_CONSTRUCTORS = (0x414410, 0x427d60, 0x468330, 0x499580, 0x609f50, 0x414510, 0x4993f0, 0x5fda00,
                                 0x5dde00, 0x5de010, 0x5de090, 0x5f3f40)
WATCOM_R6_BARE_VECTOR_CONSTRUCTORS = (0x5de130, 0x4683b0)
SPECS += [Spec(f"VectorDestructor_{a:x}", a, "thiscall", [], presets=watcom_vector_to_destroy)
          for a in WATCOM_R6_TRIVIAL_VECTOR_DESTRUCTORS]
SPECS += [Spec("VectorDestructor_4146d0", 0x004146d0, "thiscall", [], presets=watcom_vector_to_destroy,
               callees={0x0049ec80: (0, "thiscall", "probe")})]
SPECS += [Spec(f"VectorConstructor_{a:x}", a, "thiscall", [watcom_capacity, anything], new_fails=0.2)
          for a in WATCOM_R6_VECTOR_CONSTRUCTORS]
SPECS += [Spec(f"BareVectorConstructor_{a:x}", a, "thiscall", [watcom_capacity], new_fails=0.2)
          for a in WATCOM_R6_BARE_VECTOR_CONSTRUCTORS]
# wip/cursor-r7: CGameDrawer's two vectors (devices 0x30, display modes 0x6c bytes).
CURSOR_R7_VECTOR_CONSTRUCTORS = (0x5b7ec0, 0x5b7f40)
SPECS += [Spec(f"VectorConstructor_{a:x}", a, "thiscall", [watcom_capacity, anything], new_fails=0.2)
          for a in CURSOR_R7_VECTOR_CONSTRUCTORS]
# libs-r7: two more instantiations of the same code.
SPECS += [Spec("VectorDestructor_5bdf70", 0x005bdf70, "thiscall", [], presets=watcom_vector_to_destroy),
          Spec("BareVectorConstructor_499690", 0x00499690, "thiscall", [watcom_capacity], new_fails=0.2)]


# -- destructors of vectors whose elements have a destructor (vectors_*.cpp) --
# The vector at world offset 0, its block (or none) in scratch slot 0 with
# room for 6 elements; filled -2..6. Virtual elements: each element's
# vtable is FAKE_VTABLE (slot 0, the scalar deleting destructor, probed with
# its flags). ~CColumn / ~CLine probed.
def element_vector_to_destroy(size):
    def presets(rng, pool, args):
        data = rng.choice([0, WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH])
        fields = [(8, data, 4), (0x10, rng.randint(-2, 6) & 0xFFFFFFFF, 4)]
        return fields + [(SCRATCH + k * size, FAKE_VTABLE, 4) for k in range(6)]
    return presets


VIRTUAL_ELEMENT_VECTOR_DESTRUCTORS = (
    (0x44c4e0, 0x54), (0x44d290, 0x54), (0x5de3b0, 0x54), (0x5de450, 0x54),
    (0x44c580, 0x11c), (0x44d690, 0x11c), (0x458770, 0x11c), (0x458980, 0x11c),
    (0x44cbe0, 0x20), (0x44dd10, 0x20), (0x44de40, 0x20), (0x458d80, 0x20),
    (0x609940, 0x14), (0x60a130, 0x14), (0x60a590, 0x14), (0x60a630, 0x14),
    (0x44cb20, 0x17c), (0x44db90, 0x17c), (0x5dfd90, 0x17c),
    (0x4627b0, 0x40), (0x468420, 0x40), (0x472b10, 0x40))
SPECS += [Spec(f"ElementVectorDestructor_{a:x}", a, "thiscall", [], presets=element_vector_to_destroy(size),
               virtuals={0x00: 1})
          for a, size in VIRTUAL_ELEMENT_VECTOR_DESTRUCTORS]
SPECS += [Spec(f"ElementVectorDestructor_{a:x}", a, "thiscall", [], presets=element_vector_to_destroy(size),
               callees={destroy: (0, "thiscall", "probe")})
          for a, size, destroy in ((0x427fe0, 0x20, 0x4275e0), (0x4290f0, 0x20, 0x4275e0),
                                   (0x428070, 0x14, 0x4277d0), (0x429480, 0x14, 0x4277d0))]


# -- the other skip-list destructors (skiplist_dicts.cpp, wip/watcom-r6) ----
SPECS += [Spec(f"SkipListDestructor_{a:x}", a, "thiscall", [], presets=skip_dict_count, callees=SKIP_DESTROY_CALLEES)
          for a in (0x428120, 0x4283a0, 0x457bb0, 0x457cb0, 0x45d500, 0x472120, 0x472580, 0x472600, 0x499290,
                    0x4a6a40, 0x4a6b40, 0x4a6c40, 0x4a6ce0, 0x4a8e10, 0x4a8eb0, 0x609bb0, 0x616050)]
SPECS += [Spec("SkipListDestructor_616150", 0x00616150, "thiscall", [], presets=skip_dict_count,
               callees=SKIP_DESTROY_CALLEES)]  # (libs-r7)
SPECS += [Spec("SkipListDestructor_609aa0", 0x00609aa0, "thiscall", [], presets=skip_dict_count,
               callees={0x0060bd80: (0, "thiscall", "probe"), 0x006014b0: (0, "thiscall", "probe")})]


# -- list destructors (slist_destructors.cpp, wip/watcom-r6) ----------------
# clearAndDestroy and ~WCIsvListBase (ours, own specs) probed, with what they
# leave: an empty list; WCExcept's vtable and EAX = the last link. The
# list's last link 0 or not.
def slist_last(rng, pool, args):
    return [(8, rng.choice([0, 0, rng.getrandbits(32)]), 4)]


def slist_clear(machine, ecx, args, h):
    machine.guest_write(ecx + 8, bytes(8))
    return 0


SLIST_CALLEES = {0x0060b560: (0, "thiscall", "probe", slist_clear),
                 0x0060b5a0: LIST_BASE_DESTROY}
SPECS += [Spec(f"SListDestructor_{a:x}", a, "thiscall", [], presets=slist_last, callees=SLIST_CALLEES)
          for a in (0x427ea0, 0x427f10, 0x428290, 0x4628f0, 0x462bc0, 0x462f80, 0x5b7950, 0x5b79c0, 0x5b7a30,
                    0x5b7d90, 0x5b7e50, 0x5ddaf0, 0x5ddd70, 0x5dfe80)]
# cover_until: the 11 bytes before the int 3 padding (a tail jump, so
# no ret marks the end).
SPECS += [Spec(f"IsvSListDestructor_{a:x}", a, "thiscall", [], callees=SLIST_CALLEES, cover_until=a + 11)
          for a in (0x428fd0, 0x428fe0, 0x428ff0, 0x462f70, 0x5b7fd0, 0x5b7fe0, 0x5b8030, 0x5dfe30)]


# -- more list and iterator constructors, the base destructors (list_iterators.cpp) --
# The base destructors leave EAX as the caller had it (void).
SPECS += [
    Spec("IsvListConstructor_5de110", 0x005de110, "thiscall", []),
    Spec("SkipListIterConstructor_609fd0", 0x00609fd0, "thiscall", [anything]),
    Spec("ListIterConstructor_463be0", 0x00463be0, "thiscall", [anything]),
    Spec("ListIterConstructor_5b7d10", 0x005b7d10, "thiscall", [anything]),
    Spec("WCIterExcept_Destroy", 0x00499620, "thiscall", [], eax_mask=0),
    Spec("WCSkipNonTempBase_Destroy", 0x00423a10, "thiscall", [], eax_mask=0),
]


# -- member callbacks of the value and pointer vectors (vector_callbacks.cpp) --
# a and b point into scratch (random words); the member probed.
MEMBER_CALLBACKS = (
    (0x44cb00, 0x5dc780), (0x44cbc0, 0x5dc460), (0x462960, 0x5bb340), (0x462980, 0x5bb3a0), (0x4682f0, 0x5ba970),
    (0x541650, 0x5ec200), (0x541670, 0x5ec250), (0x5b7aa0, 0x5b69c0), (0x5b7bf0, 0x5b6c60), (0x5bdbb0, 0x5bd260),
    (0x5dd740, 0x5ebfd0), (0x5dd880, 0x5ed220), (0x5ddb80, 0x5c4830), (0x609920, 0x6027d0),
    (0x472180, 0x49d990), (0x4721a0, 0x49d9c0), (0x472220, 0x49d7f0), (0x4722a0, 0x49d940), (0x4722c0, 0x49d900),
    (0x472340, 0x49d9f0), (0x5b7930, 0x60ec00),
    (0x462ac0, 0x5c0f80), (0x462ae0, 0x5c0fa0), (0x5f3da0, 0x5ed220), (0x5f3dc0, 0x5ed3e0))
SPECS += [Spec(f"VectorCallback_{a:x}", a, "stdcall", CALLBACK_ARGS, callees={member: (1, "thiscall", "probe")})
          for a, member in MEMBER_CALLBACKS]


# The string-vector destructors of wip/watcom-r6, on the same vectors:
# 0x5df310 is 0x409d50's bytes; 0x414770 has the buffer split inlined too.
SPECS += [Spec("StringVectorDestructor_5df310", 0x005df310, "thiscall", [], presets=string_vector_state,
               exempt_blocks=(0x005df3b3,)),
          # Dead: 0x414840, the _Eos after erase(0, npos) (as 0x409df3).
          Spec("StringVectorDestructor_414770", 0x00414770, "thiscall", [], presets=string_vector_state,
               exempt_blocks=(0x00414840,))]


# -- vectors of elements with string members (vectors_*.cpp, wip/watcom-r6) --
# The vector at world 0, its block in scratch slot 0 (6 elements) or none,
# filled -2..6; every element's strings built by string_fields (buffers in
# slots 1.., 0x40 bytes each, some shared).
def string_element_vector(size, offsets):
    def presets(rng, pool, args):
        data = rng.choice([0, WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH])
        fields = [(8, data, 4), (0x10, rng.randint(-2, 6) & 0xFFFFFFFF, 4)]
        ptrs = []
        slot = 0
        for k in range(6):
            for offset in offsets:
                shared = rng.choice(ptrs) if ptrs and rng.random() < 0.3 else None
                entry, ptr = string_fields(rng, SCRATCH + k * size + offset,
                                           SCRATCH + SCRATCH_SLOT_BYTES + 0x40 * slot, shared_ptr=shared)
                slot += 1
                fields += entry
                if ptr:
                    ptrs.append(ptr)
        return fields
    return presets


# Dead in each inlined ~string: the _Eos after erase(0, npos) (new length
# 0: _Grow returns false), as in the string-vector destructors.
STRING_ELEMENT_VECTORS = (
    (0x4629a0, 0x60, (0x50,)), (0x463730, 0x60, (0x50,)), (0x5bde60, 0x60, (0x50,)), (0x4633d0, 0x60, (0x50,)),
    (0x5dd760, 0x18, (0x8,)), (0x5de5e0, 0x18, (0x8,)), (0x5dd8a0, 0x24, (0x14,)), (0x5deb60, 0x24, (0x14,)),
    (0x5dd9c0, 0x20, (0x10, 0)), (0x5df7a0, 0x20, (0x10, 0)), (0x5ddba0, 0x20, (0x10, 0)), (0x5e0390, 0x20, (0x10, 0)),
    (0x5dff70, 0x20, (0x10, 0)), (0x5b7ac0, 0x30, (0x20, 0x10)))
STRING_ELEMENT_DEAD = {0x4629a0: (0x462a46,), 0x463730: (0x4637d6,), 0x5bde60: (0x5bdf06,), 0x4633d0: (0x4634a3,),
                       0x5dd760: (0x5dd806,), 0x5de5e0: (0x5de6b3,), 0x5dd8a0: (0x5dd946,), 0x5deb60: (0x5dec33,),
                       0x5dd9c0: (0x5dda8c,), 0x5df7a0: (0x5df867,), 0x5ddba0: (0x5ddc6c,), 0x5e0390: (0x5e0457,),
                       0x5dff70: (0x5e001a,), 0x5b7ac0: (0x5b7b93,)}
SPECS += [Spec(f"ElementVectorDestructor_{a:x}", a, "thiscall", [], presets=string_element_vector(size, offsets),
               exempt_blocks=STRING_ELEMENT_DEAD.get(a, ()))
          for a, size, offsets in STRING_ELEMENT_VECTORS]
# libs-r7: three more, with ~string's erase (or _Split) called out of line.
# Dead: 0x5dea76 / 0x5df246 the _Eos after erase(0, npos) (as above);
# 0x5e01fe the count decrement of the inlined _Tidy(true) after erase(0,
# npos), which has made the string unshared (count 0) or frozen.
SPECS += [Spec(f"ElementVectorDestructor_{a:x}", a, "thiscall", [], presets=string_element_vector(size, offsets),
               exempt_blocks=dead)
          for a, size, offsets, dead in ((0x5de9d0, 0x18, (0x8,), (0x5dea76,)), (0x5df1a0, 0x24, (0x14,), (0x5df246,)),
                                         (0x5e0170, 0x20, (0x10, 0), (0x5e01fe,)))]


# -- skip lists with a string / vector value (skiplist_dicts.cpp, wip/watcom-r6) --
def skip_string_value(rng, pool, args):
    entry, _ = string_fields(rng, 0x7c, SCRATCH + SCRATCH_SLOT_BYTES)
    return skip_dict_count(rng, pool, args) + entry


def skip_vector_value(strings):
    def presets(rng, pool, args):
        count = rng.randrange(5)
        data = WORLD_BASE + SCRATCH if count or rng.random() < 0.5 else 0
        fields = skip_dict_count(rng, pool, args) + [(0x84, data, 4), (0x88, count, 4),
                                                     (0x8c, rng.randint(-1, count) & 0xFFFFFFFF, 4)]
        if strings and data:
            for i in range(count):
                entry, _ = string_fields(rng, SCRATCH + 16 * i, SCRATCH + SCRATCH_SLOT_BYTES + 0x100 * i)
                fields += entry
        return fields
    return presets


# Dead in the inlined ~string: the _Eos after erase(0, npos), and the count
# decrement of the release (the split before left the buffer unshared or
# frozen), as 0x40a6d0 / 0x40a6fc in StringVector_Resize.
SPECS += [
    Spec("SkipListDestructor_457a90", 0x00457a90, "thiscall", [], presets=skip_string_value,
         callees=SKIP_DESTROY_CALLEES, exempt_blocks=(0x00457b39, 0x00457b5a)),
    Spec("SkipListDestructor_499150", 0x00499150, "thiscall", [], presets=skip_string_value,
         callees=SKIP_DESTROY_CALLEES, exempt_blocks=(0x004991f9, 0x0049921a)),
    Spec("SkipListDestructor_457d90", 0x00457d90, "thiscall", [], presets=skip_vector_value(True),
         callees=SKIP_DESTROY_CALLEES),
    Spec("SkipListDestructor_472060", 0x00472060, "thiscall", [], presets=skip_vector_value(False),
         callees=SKIP_DESTROY_CALLEES),
    # cover_until: a static initializer follows inside Ghidra's function.
    Spec("SkipListDestructor_45d580", 0x0045d580, "thiscall", [], presets=skip_dict_count,
         callees=SKIP_DESTROY_CALLEES, cover_until=0x0045d5d4),
]
# 0x4583d0 destroys the vector at +4 of its object: ECX = world - 4.
SPECS += [Spec("StringVectorDestructor_4583d0", 0x004583d0, "fastcall", [one_of(WORLD_BASE - 4), anything],
               presets=string_vector_state, exempt_blocks=(0x00458476,))]  # the _Eos after erase


# -- the string dictionaries' base_new_node (skiplist_nodes.cpp) ----------
# The dictionary at world 0 (+0x5c: 0 or the allocator probe, which hands
# out ISV_BLOCK or null); the pair in scratch slot 2 (its string's buffer in
# slot 3); level 0..12.
def skip_node_world(rng, pool, args):
    entry, _ = string_fields(rng, SCRATCH + 2 * SCRATCH_SLOT_BYTES + 4, SCRATCH + 3 * SCRATCH_SLOT_BYTES)
    return [(0x5c, rng.choice([0, 0, ISV_VIRTUAL_CODE + ISV_ALLOC_SLOT]), 4)] + entry


SKIP_NODE_ARGS = [lambda rng, pool: WORLD_BASE + SCRATCH + 2 * SCRATCH_SLOT_BYTES, lambda rng, pool: rng.randrange(13)]
# Dead in the inlined assign(x, 0, npos): the count clamp to npos (a length
# is at most npos) and the self-assignment path (the node is new). The empty
# string's count byte (0x65539f) is varied so that a source without buffer
# also takes the copy path.
SKIP_NODE_DEAD = {0x458e20: (0x458ea1, 0x458ea8, 0x458eb2, 0x458eb7, 0x458ec7, 0x458ec9, 0x458ecd, 0x458ef5, 0x458efd),
                  0x499b90: (0x499c11, 0x499c18, 0x499c22, 0x499c27, 0x499c37, 0x499c39, 0x499c3d, 0x499c65, 0x499c6d)}
SPECS += [Spec(f"SkipNewNode_{a:x}", a, "thiscall", SKIP_NODE_ARGS, presets=skip_node_world,
               virtuals=ISV_VIRTUALS, new_fails=0.2, globals=name_null_string_count, exempt_blocks=SKIP_NODE_DEAD[a])
          for a in (0x458e20, 0x499b90)]


# -- the sorted vectors' base_find_with_index (sorted_find.cpp) -----------
# The vector at world 0 with vtable FAKE_VTABLE (slots 2 and 4 probed with
# their 2 arguments; the probes' random results steer the search), its
# block in scratch slot 0, length 0..9 or odd; the element in slot 2; the
# index in slot 3 (random); mode 0..4.
def sorted_find_state(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (8, WORLD_BASE + SCRATCH, 4),
            (0x14, rng.choice([0, 1, 2, 3, 5, 8, 9, rng.randrange(40), 0x80000000]), 4),
            (SCRATCH + 3 * SCRATCH_SLOT_BYTES, rng.choice([rng.randint(-2, 10), rng.getrandbits(32)]) & 0xFFFFFFFF, 4)]


SORTED_FIND_ARGS = [lambda rng, pool: WORLD_BASE + SCRATCH + 2 * SCRATCH_SLOT_BYTES,
                    lambda rng, pool: rng.choice([0, 1, 2, 2, 3, 3, 4, rng.getrandbits(32)]),
                    lambda rng, pool: WORLD_BASE + SCRATCH + 3 * SCRATCH_SLOT_BYTES]
SPECS += [Spec(f"SortedFind_{a:x}", a, "thiscall", SORTED_FIND_ARGS, presets=sorted_find_state,
               virtuals={0x08: 2, 0x10: 2})
          for a in (0x437eb0, 0x44d330, 0x44d730, 0x44d850, 0x4585f0, 0x463840, 0x541790, 0x5bdd60, 0x5e0280)]


# -- more base_init_upto instantiations (vector_init.cpp, wip/watcom-r6) ----
# As InitUpTo_* above; the element constructors probed (with their 0
# argument(s) where they take them).
INIT_UPTO_R6 = ((0x462d70, 0x40, 0x5ba300, 0), (0x44dee0, 0x0c, 0x5dc810, 0), (0x44dc90, 0x20, 0x5dc1e0, 0),
                (0x44d960, 0x17c, 0x5dc4e0, 0), (0x44d460, 0x11c, 0x5da750, 0), (0x44d050, 0x54, 0x5d9e20, 0),
                (0x5deae0, 0x24, 0x5ec9f0, 2), (0x5de4f0, 0x18, 0x5ebfb0, 0), (0x60ad90, 0x24, 0x601370, 2),
                (0x541710, 0x18, 0x5ec1e0, 0), (0x60a0f0, 0x14, 0x601e40, 0), (0x5dff30, 0x20, 0x5c46b0, 0),
                (0x5bdc70, 0x08, 0x5bd200, 2), (0x5b82f0, 0x6c, 0x5b6c30, 1), (0x5b8040, 0x30, 0x5b6740, 0),
                (0x60a7e0, 0x0c, 0x6065f0, 1))
SPECS += [Spec(f"InitUpTo_{address:x}", address, "thiscall", [init_upto_n], presets=init_upto_state(size), eax_mask=0,
               callees={constructor: (args, "thiscall", "probe")})
          for address, size, constructor, args in INIT_UPTO_R6]
SPECS += [Spec("InitUpTo_5df410", 0x005df410, "thiscall", [init_upto_n], presets=init_upto_state(0x20), eax_mask=0)]


# -- the dictionaries' base_destroy_node (skiplist_nodes.cpp) -------------
# The dictionary at world 0 (+0x60: 0 or the allocator probe as the
# deallocator), the node in scratch slot 1 or null, level 0..12; the pair
# destructors probed.
def skip_destroy_node_world(rng, pool, args):
    return [(0x60, rng.choice([0, ISV_VIRTUAL_CODE + ISV_ALLOC_SLOT]), 4)]


SKIP_DESTROY_NODES = ((0x499d60, 0x49a070), (0x458ff0, 0x459440), (0x4591b0, 0x459550), (0x472dc0, 0x473290),
                      (0x60a760, 0x60b2d0))
SPECS += [Spec(f"SkipDestroyNode_{a:x}", a, "thiscall",
               [lambda rng, pool: rng.choice([0, WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES + 0x40]),
                lambda rng, pool: rng.randrange(13)],
               presets=skip_destroy_node_world, virtuals=ISV_VIRTUALS, callees={d: (0, "thiscall", "probe")})
          for a, d in SKIP_DESTROY_NODES]
SPECS += [Spec(f"OrderedFind_{a:x}", a, "thiscall", SORTED_FIND_ARGS, presets=sorted_find_state, virtuals={0x08: 2})
          for a in (0x5b83e0, 0x5b8290, 0x499b30, 0x468550, 0x40a220, 0x437c30, 0x44dc30, 0x462e60, 0x5de970,
                    0x499da0)]


# -- wip/watcom-r6 batch 3 --------------------------------------------------
# More inline callbacks (vector_callbacks.cpp): a and b 0x30 into scratch
# slots 0 and 1 (keys up to 0x28 before them), on callback_buffers.
CALLBACK_ARGS_30 = [lambda rng, pool: WORLD_BASE + SCRATCH + 0x30,
                    lambda rng, pool: WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES + 0x30]
SPECS += [Spec(name, address, "stdcall", CALLBACK_ARGS_30, presets=callback_buffers)
          for name, address in (("SkipDictKeyEqual_6099e0", 0x6099e0), ("SkipDictKeyLess_609a00", 0x609a00),
                                ("SkipDictKeyEqual_4723c0", 0x4723c0), ("SkipDictKeyLess_4723e0", 0x4723e0),
                                ("BoolListEquivalent", 0x427f80), ("MessageListEquivalent", 0x427fa0),
                                ("IntVectorLessThan", 0x414180))]
SPECS += [Spec("MessageBlockVectorEquivalent", 0x00609ce0, "stdcall", CALLBACK_ARGS_30,
               callees={0x00601500: (0, "thiscall", "probe")})]

# The skip-list base and its derived constructors (skiplist_base.cpp):
# base_init and the base constructor (ours, own spec) probed.
SKIP_BASE_CALLEES = {0x0060bb80: (2, "thiscall", "probe"), 0x0060b9f0: (3, "thiscall", "probe")}
SPECS += [Spec("WCSkipNonTempBase_Construct", 0x0060b9f0, "thiscall", [anything, anything, anything],
               callees={0x0060bb80: (2, "thiscall", "probe")})]
SPECS += [Spec(f"SkipListConstructor_{a:x}", a, "thiscall", [anything, anything, anything], callees=SKIP_BASE_CALLEES)
          for a in (0x609f20, 0x609ed0, 0x458030)]
SPECS += [Spec("SkipDictConstructor_616020", 0x00616020, "thiscall", [anything, anything],
               callees={0x0060bb80: (2, "thiscall", "probe")})]
SPECS += [Spec(f"SkipInsert_{a:x}", a, "thiscall", [anything], callees={0x0060bbe0: (1, "thiscall", "probe")})
          for a in (0x609b90, 0x472400, 0x499270)]
# drawer-r11: insert(key, value) of the map file's dictionaries: the pair is
# a stack temporary of each function, so base_insert's probe records its
# contents (and EDX, which base_new_node hands on to an allocator).
SKIP_PAIR_INSERT_CALLEES = {0x0060bbe0: (1, "thiscall", "probe", None,
                                         lambda m, ecx, args: (m.guest_read(args[0], 8), probe_reg(m, "EDX")))}
SPECS += [Spec(f"SkipInsertPair_{a:x}", a, "thiscall",
               [lambda rng, pool: WORLD_BASE + 4 * rng.randrange(16), lambda rng, pool: WORLD_BASE + 4 * rng.randrange(16)],
               callees=SKIP_PAIR_INSERT_CALLEES)
          for a in (0x4a6aa0, 0x4a6ba0)]

# List constructors (list_iterators.cpp). cover_until: a static initializer
# follows 0x53ea60 inside Ghidra's function.
SPECS += [Spec("IsvListConstructor_53ea60", 0x0053ea60, "thiscall", [], cover_until=0x0053ea74)]
SPECS += [Spec(f"SListConstructor_{a:x}", a, "thiscall", [anything, anything]) for a in (0x4639e0, 0x5b7d40, 0x5b7e00)]


# -- copy constructors (vectors_*.cpp, string_vector.cpp; wip/watcom-r6) --
# The source is the vector at world 0 (plain_vector_state; its block in
# scratch slot 0), the copy in scratch slot 9.
SPECS += [Spec(f"VectorCopy_{a:x}", a, "fastcall",
               [one_of(WORLD_BASE + SCRATCH + 9 * SCRATCH_SLOT_BYTES), anything, one_of(WORLD_BASE)],
               presets=plain_vector_state, new_fails=0.1)
          for a in (0x5f3cc0, 0x5f3e40)]
# 0x4582b0 (key, vector): the key word in scratch slot 10, the vector as
# StringVector_CopyConstruct's source; the pair in scratch slot 9.
SPECS += [Spec("KeyedStringVector_Construct", 0x004582b0, "fastcall",
               [one_of(WORLD_BASE + SCRATCH + 9 * SCRATCH_SLOT_BYTES), anything,
                one_of(WORLD_BASE + SCRATCH + 10 * SCRATCH_SLOT_BYTES), one_of(WORLD_BASE)],
               presets=string_vector_state, new_fails=0.1)]


# -- wip/watcom-r6 batch 5: more vector constructors / destructors ---------
SPECS += [Spec("VectorDestructor_5bdbd0", 0x005bdbd0, "thiscall", [], presets=watcom_vector_to_destroy)]
SPECS += [Spec(f"VectorConstructor_{a:x}", a, "thiscall", [watcom_capacity, anything], new_fails=0.2)
          for a in (0x5dde80, 0x609ff0, 0x609e50, 0x60a070, 0x5ddf90, 0x5ddf10)]
SPECS += [Spec(f"BareVectorConstructor_{a:x}", a, "thiscall", [watcom_capacity], new_fails=0.2)
          for a in (0x5de330, 0x5df8d0, 0x5de570)]
SPECS += [Spec(f"ElementVectorDestructor_{a:x}", a, "thiscall", [], presets=element_vector_to_destroy(size),
               virtuals={0x00: 1})
          for a, size in ((0x609c40, 0x0c), (0x609d10, 0x24))]
# The pairs' destructors of a value at +4 (ECX = world - 4): 0x459550 as
# 0x4583d0 (dead: the _Eos after erase), 0x473290 a pointer vector.
SPECS += [Spec("StringVectorDestructor_459550", 0x00459550, "fastcall", [one_of(WORLD_BASE - 4), anything],
               presets=string_vector_state, exempt_blocks=(0x004595f6,)),
          Spec("VectorDestructor_473290", 0x00473290, "fastcall", [one_of(WORLD_BASE - 4), anything],
               presets=watcom_vector_to_destroy)]


# -- more base_new_node instantiations and 0x457c10 (skiplist_nodes2.cpp, libs-r7) --
# The dictionary at world 0 (+0x5c: no allocator or the allocator probe),
# the pair in scratch slot 2: the key, then (for the vector pairs) a vector
# whose block of 0..6 dwords or strings is in scratch slot 3 (capacity
# -1..8, filled -1..6, sometimes no block); level 0..12. CLMMessageBlock's
# copy constructor 0x601470 (ours, own spec) is probed; operator new fails
# in some cases.
NODES2_PAIR = SCRATCH + 2 * SCRATCH_SLOT_BYTES
NODES2_BLOCK = SCRATCH + 3 * SCRATCH_SLOT_BYTES
NODES2_TEXTS = SCRATCH + 4 * SCRATCH_SLOT_BYTES


def nodes2_world(strings):
    def presets(rng, pool, args):
        fields = [(0x5c, rng.choice([0, 0, ISV_VIRTUAL_CODE + ISV_ALLOC_SLOT]), 4)]
        filled = rng.randrange(7)
        capacity = rng.choice([filled, filled + 1, filled + 2, 0, 0xFFFFFFFF])
        fields += [(NODES2_PAIR + 4 + 0x0c, capacity, 4),
                   (NODES2_PAIR + 4 + 0x10, rng.choice([filled, filled, filled, 0xFFFFFFFF, rng.randrange(4)]), 4),
                   (NODES2_PAIR + 4 + 0x08, 0 if rng.random() < 0.1 else WORLD_BASE + NODES2_BLOCK, 4)]
        if strings:
            for k in range(7):
                entry, _ = string_fields(rng, NODES2_BLOCK + 16 * k, NODES2_TEXTS + 0x80 * k)
                fields += entry
        return fields
    return presets


NODES2_ARGS = [lambda rng, pool: WORLD_BASE + NODES2_PAIR, lambda rng, pool: rng.randrange(13)]
SPECS += [Spec(f"SkipNewNode_{a:x}", a, "thiscall", NODES2_ARGS, presets=nodes2_world(False), virtuals=ISV_VIRTUALS,
               new_fails=0.2)
          for a in (0x472e60, 0x472c70)]
SPECS += [Spec("SkipNewNode_60a6d0", 0x0060a6d0, "thiscall", NODES2_ARGS, presets=nodes2_world(False),
               virtuals=ISV_VIRTUALS, new_fails=0.2, callees={0x00601470: (1, "thiscall", "probe")})]
SPECS += [Spec("SkipNewNode_459030", 0x00459030, "thiscall", NODES2_ARGS, presets=nodes2_world(True),
               virtuals=ISV_VIRTUALS, new_fails=0.2, globals=name_null_string_count)]
# drawer-r11: the folded base_new_node of the dictionaries with 8-byte pairs.
SPECS += [Spec("SkipNewNode_4a6d40", 0x004a6d40, "thiscall", NODES2_ARGS, presets=nodes2_world(False),
               virtuals=ISV_VIRTUALS, new_fails=0.2)]
SPECS += [Spec("SkipDictConstructor_457c10", 0x00457c10, "thiscall", [anything, anything],
               callees={0x0060bb80: (2, "thiscall", "probe")},
               new_fails=0.2)]


# -- base_copy 0x4732f0, the request-table iterator value() 0x472ef0 and the
# message-block dictionary copy 0x609a20 (skiplist_nodes2.cpp, libs-r7) ----
# The source vector in scratch slot 1 (+4 after a key), its block of up to 9
# pointers in slot 2 (capacity -1..9, filled <= capacity, sometimes no
# block); value() runs on an iterator at world 0 whose +0xc is null or the
# source's node, into a result in slot 3; its callees (ours) run.
COPY_PAIR = SCRATCH + SCRATCH_SLOT_BYTES
COPY_BLOCK = SCRATCH + 2 * SCRATCH_SLOT_BYTES


def copy_source(rng):
    capacity = rng.choice([0, 0xFFFFFFFF, rng.randint(1, 9), rng.randint(1, 9), rng.randint(1, 9)])
    filled = rng.randint(-1, capacity) if capacity <= 9 else rng.randint(-1, 2)
    data = 0 if capacity > 9 or capacity == 0 and rng.random() < 0.5 else WORLD_BASE + COPY_BLOCK
    return [(COPY_PAIR + 4 + 0x0c, capacity, 4), (COPY_PAIR + 4 + 0x10, filled & 0xFFFFFFFF, 4),
            (COPY_PAIR + 4 + 0x08, data, 4)]


def copy_presets(rng, pool, args):
    return copy_source(rng)


def iter_value_presets(rng, pool, args):
    return copy_source(rng) + [(0x0c, rng.choice([0, WORLD_BASE + COPY_PAIR + 0x20, WORLD_BASE + COPY_PAIR + 0x20]), 4)]


def skip_base_construct(machine, ecx, args, h):
    machine.guest_write(ecx + 4, bytes(4))
    return ecx


SPECS += [
    Spec("VectorBaseCopy_4732f0", 0x004732f0, "thiscall", [one_of(WORLD_BASE + COPY_PAIR + 4)], presets=copy_presets,
         eax_mask=0, new_fails=0.2),
    Spec("SkipIterValue_472ef0", 0x00472ef0, "thiscall", [one_of(WORLD_BASE + SCRATCH + 3 * SCRATCH_SLOT_BYTES)],
         presets=iter_value_presets, new_fails=0.2),
    Spec("SkipDictCopy_609a20", 0x00609a20, "thiscall", [one_of(WORLD_BASE + COPY_PAIR)],
         # The base's constructor clears +4 as the real one does (ours has
         # its base class's part inlined).
         callees={0x0060b9f0: (3, "thiscall", "probe", skip_base_construct), 0x00601370: (2, "thiscall", "this"),
                  0x0060ba60: (1, "thiscall", "probe")}),
]


# -- WCBareVectorBase<String>::base_copy 0x40a380 (string_vector.cpp,
# wip/console-r8): as StringVector_CopyConstruct (the source at world 0,
# the destination in scratch slot 9). EAX is not meaningful (no caller uses
# it); globals: name_null_string_count (a source without buffer sometimes
# takes the copy path). Dead, in the inlined assign(x, 0, npos): the count
# clamp to npos 0x40a425 and the self-assignment path 0x40a42c..0x40a481
# (the destination is a new block).
SPECS += [Spec("StringVector_BaseCopy", 0x0040a380, "fastcall",
               [one_of(WORLD_BASE + SCRATCH + 9 * SCRATCH_SLOT_BYTES), anything, one_of(WORLD_BASE)],
               eax_mask=0, presets=string_vector_state, globals=name_null_string_count, new_fails=0.1,
               exempt_blocks=(0x0040a425, 0x0040a42c, 0x0040a436, 0x0040a43b, 0x0040a44b, 0x0040a44d, 0x0040a451,
                              0x0040a479, 0x0040a481))]

# WCValSkipListDict<K, V>::insert(&key, &value) (skiplist_base.cpp,
# console-r11): key and value in the world; base_insert probed, recorded
# with the pair's two dwords (the pair is a stack local).
SKIP_PAIR_CALLEES = {0x0060bbe0: (1, "thiscall", "probe", None,
                                  lambda m, ecx, args: (bytes(m.guest_read(args[0], 8)),))}
SPECS += [Spec(f"SkipDictInsert_{a:x}", a, "thiscall",
               [lambda rng, pool: WORLD_BASE + 0x200, lambda rng, pool: WORLD_BASE + 0x300],
               callees=SKIP_PAIR_CALLEES)
          for a in (0x6160b0,)]


# -- libs-r13: base_destroy_node 0x472eb0 (skiplist_nodes.cpp) and the value
# lists' WCListDelete 0x429000 / 0x5dfe40 (list_deleters.cpp) --
# Their element destructor is empty and folded into DebugLog's `ret`
# 0x428720, called with the caller's saved EDI where a format would be:
# recorded without arguments (debug_log_bare). The dictionary / list at
# world 0 (+0x60 / +0x14: 0 or the allocator probe as the deallocator; EDX,
# the size, is compared in-process).
def val_list_delete_world(rng, pool, args):
    return [(0x14, rng.choice([0, ISV_VIRTUAL_CODE + ISV_ALLOC_SLOT]), 4)]


SPECS += [
    Spec("SkipDestroyNode_472eb0", 0x472eb0, "thiscall",
         [lambda rng, pool: rng.choice([0, WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES + 0x40]),
          lambda rng, pool: rng.randrange(13)],
         presets=skip_destroy_node_world, virtuals=ISV_VIRTUALS, debug_log_bare=True),
]
SPECS += [Spec(f"ValListDelete_{a:x}", a, "thiscall",
               [lambda rng, pool: rng.choice([0, WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES + 0x40])],
               presets=val_list_delete_world, virtuals=ISV_VIRTUALS, debug_log_bare=True, eax_mask=0)
          for a in (0x429000, 0x5dfe40)]


# -- wip/protocol-r14: the skip list's members (watcom/skiplist_ops.cpp) ------
#
# The list at world offset 0 (vtable emu.FAKE_VTABLE: slot 0x04 equivalent,
# 0x08 less_than, 0x0c new_node, 0x10 delete_node, 0x14 insert), its header
# inline at +8, nodes (0x60 bytes each: key, then 20 next pointers) in
# scratch 1 linked on random levels; a second list (for base_assign) at
# scratch 0 with its nodes in scratch 2. The comparisons are probed, so the
# descent takes random turns over valid nodes; new_node returns 0 or one of
# four fresh nodes in scratch 3. The random-bit globals are set per case.
SKIP_RANDOM_BITS = 0x007E8E24
SKIP_RANDOM_LEFT = 0x007A4030
SKIP_KEY = 0x40           # a key in the world, past the list object's head
SKIP_UPDATE = 0x100       # find_with_update's array (20 dwords)
SKIP_LEVEL_OUT = 0x160
SKIP_FRESH = SCRATCH + 3 * SCRATCH_SLOT_BYTES
SKIP_NODE_BYTES = 0x60
SKIP_VIRTUALS = {
    0x04: 2, 0x08: 2,
    0x0c: (2, {}, {"returns": lambda h: 0 if h % 6 == 0 else WORLD_BASE + SKIP_FRESH + (h >> 8) % 4 * SKIP_NODE_BYTES + 4}),
    0x10: 2, 0x14: 1,
}


def skip_list_fields(rng, at: int, nodes_at: int, max_nodes: int):
    max_levels = rng.choice([1, 2, 3, 4, 5, 20, rng.randrange(22), rng.getrandbits(32)])
    cap = max(1, min(20, max_levels))
    count = rng.choice([0, 1, 2, rng.randrange(max_nodes + 1)])
    levels = []
    for _ in range(count):
        level = 0
        while level + 1 < cap and rng.random() < 0.4:
            level += 1
        levels.append(level)
    top = max(levels, default=0)
    if rng.random() < 0.1:
        top = rng.randrange(cap)
    if rng.random() < 0.03:
        top = -1
    fields = [(at, FAKE_VTABLE, 4), (at + 4, rng.getrandbits(32), 4),
              (at + 0x58, rng.choice([0, 1]), 4), (at + 0x5c, rng.choice([0, rng.getrandbits(32)]), 4),
              (at + 0x60, rng.choice([0, rng.getrandbits(32)]), 4), (at + 0x64, max_levels, 4),
              (at + 0x68, rng.choice([1, 3, 1, 3, 2, 4, 5, 7]), 4), (at + 0x6c, top & 0xFFFFFFFF, 4),
              (at + 0x70, WORLD_BASE + at + 8, 4), (at + 0x74, count, 4)]
    last = [at + 8 + 4 * level for level in range(20)]
    for i, node_level in enumerate(levels):
        node = nodes_at + i * SKIP_NODE_BYTES + 4
        for level in range(node_level + 1):
            fields.append((last[level], WORLD_BASE + node, 4))
            last[level] = node + 4 * level
    fields += [(offset, 0, 4) for offset in last]
    return fields


def skip_list_world(rng, pool, args):
    return (skip_list_fields(rng, 0, SCRATCH + SCRATCH_SLOT_BYTES, 40)
            + skip_list_fields(rng, SCRATCH, SCRATCH + 2 * SCRATCH_SLOT_BYTES, 40))


def skip_random_globals(rng, pool, args):
    return [(SKIP_RANDOM_BITS, rng.choice([rng.getrandbits(32), rng.getrandbits(32), 0, rng.randrange(16)]), 4),
            (SKIP_RANDOM_LEFT, rng.choice([1, 1, 2, 7, rng.randrange(1, 9)]), 4)]  # not 0: 2^32 steps


SKIP_KEY_ARG = one_of(WORLD_BASE + SKIP_KEY)
SKIP_CALLEES = {0x0061f802: (0, "cdecl", lambda h: h & 0x7FFF)}  # rand

SPECS += [
    Spec("WCSkipNonTempBase_BaseFind", 0x0060bab0, "thiscall", [SKIP_KEY_ARG], presets=skip_list_world,
         virtuals=SKIP_VIRTUALS),
    Spec("WCSkipNonTempBase_BaseFindWithUpdate", 0x0060bb10, "thiscall",
         [SKIP_KEY_ARG, one_of(WORLD_BASE + SKIP_UPDATE)], presets=skip_list_world, virtuals=SKIP_VIRTUALS),
    Spec("WCSkipNonTempBase_BaseInit", 0x0060bb80, "thiscall",
         [one_of(0, 1, 2, 3, 4, 0xFFFFFFFF), small_or_anything(0, 25)]),
    Spec("WCSkipNonTempBase_BaseInsert", 0x0060bbe0, "thiscall", [SKIP_KEY_ARG], presets=skip_list_world,
         virtuals=SKIP_VIRTUALS, globals=skip_random_globals, callees=SKIP_CALLEES),
    Spec("WCSkipNonTempBase_BaseRandomLevel", 0x0060bca0, "thiscall", [], presets=skip_list_world,
         globals=skip_random_globals, callees=SKIP_CALLEES),
    Spec("WCSkipNonTempBase_BaseRemoveWithUpdate", 0x0060bd00, "thiscall",
         [SKIP_KEY_ARG, one_of(WORLD_BASE + SKIP_LEVEL_OUT)], presets=skip_list_world, virtuals=SKIP_VIRTUALS),
    Spec("WCSkipNonTempBase_BaseRemove", 0x0060be20, "thiscall", [SKIP_KEY_ARG], presets=skip_list_world,
         virtuals=SKIP_VIRTUALS),
    Spec("WCSkipNonTempBase_Clear", 0x0060bd80, "thiscall", [], presets=skip_list_world, virtuals=SKIP_VIRTUALS),
    Spec("WCSkipNonTempBase_BaseAssign", 0x0060ba60, "thiscall", [one_of(WORLD_BASE + SCRATCH)],
         presets=skip_list_world, virtuals=SKIP_VIRTUALS),
]


# -- wip/net-r14: vector copies of the network / menu code (vector_copies.cpp).
# The target at world 0, the source at world 0x400 with its block in scratch
# slot 1 (capacity -2..6 or odd); CConnectionShortcut's copy constructor
# 0x5ba5f0 is probed (strings); the shortcut resize's old elements have the
# fake vtable (slot 0, the deleting destructor, recorded).
def net_copy_state(rng, pool, args):
    out = plain_vector_state(rng, pool, args)
    capacity = rng.choice([rng.randint(-2, 6), rng.randint(0, 6), rng.getrandbits(32)])
    out += [(0x408, WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES, 4), (0x40c, capacity & 0xFFFFFFFF, 4),
            (0x410, rng.randint(-1, 6) & 0xFFFFFFFF, 4), (0x414, rng.randint(0, 6), 4),
            (0x418, rng.getrandbits(32), 4)]
    return out


def net_shortcut_state(rng, pool, args):
    out = net_copy_state(rng, pool, args)
    out += [(SCRATCH + 0x40 * k, FAKE_VTABLE, 4) for k in range(8)]
    return out


NET_SHORTCUT_COPY = {0x005ba5f0: (1, "thiscall", "this")}

SPECS += [
    Spec("UShortVector_CopyPart", 0x004a1350, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=net_copy_state,
         new_fails=0.15),
    Spec("ConnectionShortcutVector_CopyPart", 0x00473120, "thiscall", [one_of(WORLD_BASE + 0x400)],
         presets=net_copy_state, new_fails=0.15, callees=NET_SHORTCUT_COPY),
    Spec("UShortVector_Assign", 0x00463a10, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=net_copy_state,
         new_fails=0.15),
    Spec("DwordVector_Assign", 0x00463ab0, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=net_copy_state,
         new_fails=0.15),
    Spec("ConnectionShortcutVector_BareResize", 0x00463c10, "thiscall", [small_or_anything(0, 8)],
         presets=net_shortcut_state, new_fails=0.15, callees=NET_SHORTCUT_COPY, virtuals={0x00: 1}),
]


# -- lobbyclient-r14: the lobby client's container members
# (lobby_containers.cpp). The status message list at world 0 (+0x10 no
# allocator or the allocator probe; operator new fails now and then), the
# message at +0x100; WCIsvList::insert probed. The sorted vectors: vtable
# FAKE_VTABLE, slot 3 (base_find_with_index) probed with its index output
# recorded and written. The vectors' base copy / resize probed.
def lc_status_list(rng, pool, args):
    return [(0x10, rng.choice([0, ISV_VIRTUAL_CODE + ISV_ALLOC_SLOT]), 4)]


def lc_sorted_vector(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (0x14, rng.choice([0, 1, rng.getrandbits(32)]), 4)]


def lc_vector(rng, pool, args):
    return [(8, rng.choice([0, rng.getrandbits(32)]), 4)]


def lc_find_index(machine, ecx, args, h):
    machine.guest_write(args[2], (h & 0xFFFFFFFF).to_bytes(4, "little"))


LC_LIST_VIRTUALS = {ISV_ALLOC_SLOT: (0, {}, {"returns": isv_allocate})}
LC_VALUE = WORLD_BASE + 0x100

SPECS += [
    Spec("StatusList_NewLink", 0x005e0c80, "thiscall", [one_of(LC_VALUE)], presets=lc_status_list,
         virtuals=LC_LIST_VIRTUALS, new_fails=0.2),
    Spec("StatusLink_Construct", 0x005e1190, "thiscall", [one_of(LC_VALUE)]),
    Spec("StatusList_Append", 0x005dfef0, "thiscall", [one_of(LC_VALUE)], presets=lc_status_list,
         virtuals=LC_LIST_VIRTUALS, new_fails=0.2, callees={0x0060b430: (1, "thiscall", "probe")}),
    Spec("SortedVector_Contains_5dfba0", 0x005dfba0, "thiscall", [one_of(LC_VALUE)], presets=lc_sorted_vector,
         virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: lc_find_index}),
    Spec("SortedVector_Index_5dfca0", 0x005dfca0, "thiscall", [one_of(LC_VALUE)], presets=lc_sorted_vector,
         virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: lc_find_index}),
]
SPECS += [Spec(_name, _address, "thiscall", [one_of(LC_VALUE)], presets=lc_vector,
               callees={_base: (1, "thiscall", "probe")})
          for _name, _address, _base in (("VectorAssign_5de930", 0x005de930, 0x005e07b0),
                                         ("VectorAssign_5e00a0", 0x005e00a0, 0x005e0cc0),
                                         ("VectorAssign_5e09d0", 0x005e09d0, 0x005e11c0))]
SPECS += [Spec(_name, _address, "thiscall", [lambda rng, pool: rng.choice([rng.randrange(20), rng.getrandbits(32)])],
               callees={_base: (1, "thiscall", "probe")})
          for _name, _address, _base in (("VectorResize_5e0a10", 0x005e0a10, 0x005deca0),
                                         ("VectorResize_5e1140", 0x005e1140, 0x005e1460))]


# operator= with the self check (the vector at world 0, CGroup's at +0x100,
# the session's at +0x60; the other vector at +0x200 or the vector itself);
# the bare resize(0) and base copy probed; the session's IsConnectionLost
# runs (S3.EXE's code, byte +0x7c).
def lc_assign_full(offset):
    def presets(rng, pool, args):
        return [(offset + 8, rng.choice([0, rng.getrandbits(32)]), 4),
                (offset + 0x14, rng.choice([0, rng.getrandbits(32)]), 4),
                (0x7c, rng.choice([0, 1]), 1)]
    return presets


LC_ASSIGN_FULL = (
    ("VectorAssignFull_5df2b0", 0x005df2b0, 0, 0x0040a580, 0x0040a380),
    ("VectorAssignFull_5df650", 0x005df650, 0, 0x005df470, 0x005e1280),
    ("LobbyClient_CGroup_SetVector100", 0x005dbf00, 0x100, 0x005de720, 0x005e07b0),
    ("LobbyClient_CLobbySession_SetVector60", 0x005c5040, 0x60, 0x005deca0, 0x005e11c0),
)
SPECS += [Spec(_name, _address, "thiscall", [one_of(WORLD_BASE + 0x200, WORLD_BASE + _offset)],
               presets=lc_assign_full(_offset), eax_mask=0,
               callees={_resize: (1, "thiscall", "probe"), _copy: (1, "thiscall", "probe")})
          for _name, _address, _offset, _resize, _copy in LC_ASSIGN_FULL]


# base_find: the block at +0x200, a small length, the start index at +0x1f0
# (small, sometimes negative); slot 2 (equivalent) probed.
def lc_find(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (8, WORLD_BASE + 0x200, 4), (0x14, rng.randrange(10), 4),
            (0x1f0, (rng.randrange(12) - 2) & 0xFFFFFFFF, 4)]


SPECS += [Spec(_name, _address, "thiscall", [one_of(LC_VALUE), anything, one_of(WORLD_BASE + 0x1f0)],
               presets=lc_find, virtuals={0x08: 2})
          for _name, _address in (("VectorFind_5df140", 0x005df140), ("VectorFind_5df740", 0x005df740))]


# -- lobbydialogs-r15: the lobby screens' record vectors
# (lobby_record_vectors.cpp). The vector at world 0 (vtable FAKE_VTABLE),
# the other vector / value at +0x200; the bare resizes, copy parts and the
# element functions probed. The index fixes: length 0, small or random,
# capacity 0 or not; slot 1 probed.
def ld_fix_index(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (0x0c, rng.choice([0, 2]), 4),
            (0x14, rng.choice([0, 1, 3, rng.getrandbits(32)]), 4)]


LD_INDEX = small_or_anything(-3, 6)
SPECS += [Spec(_name, _address, "thiscall", [lambda rng, pool: rng.choice([rng.randrange(20), rng.getrandbits(32)])],
               callees={_base: (1, "thiscall", "probe")})
          for _name, _address, _base in (("LobbyStringVector_Resize_44e340", 0x0044e340, 0x0040a580),
                                         ("LobbyPlayerVector_Resize", 0x0044e3a0, 0x0044d0d0),
                                         ("LobbyGroupVector_Resize", 0x0044e400, 0x0044d4e0),
                                         ("LobbyPrivateChatVector_Resize", 0x0044e460, 0x0044d9e0),
                                         ("LobbyChatMessageVector_Resize", 0x0044e4c0, 0x0044e980))]
SPECS += [Spec(_name, _address, "thiscall", [one_of(WORLD_BASE + 0x200)], presets=lc_vector,
               callees={_base: (1, "thiscall", "probe")})
          for _name, _address, _base in (("LobbyStringVector_Assign_44cf10", 0x0044cf10, 0x0040a380),
                                         ("LobbyPlayerVector_Assign", 0x0044e360, 0x0044e4e0),
                                         ("LobbyGroupVector_Assign", 0x0044e3c0, 0x0044e5b0),
                                         ("LobbyPrivateChatVector_Assign", 0x0044e420, 0x0044e680),
                                         ("LobbyChatMessageVector_Assign", 0x0044e480, 0x0044e750))]
# The clamp of a length above 1 after growing an empty vector (+0x45) needs
# the probed bare resize to change the length: covered in-process.
SPECS += [Spec(_name, _address, "thiscall", [LD_INDEX], presets=ld_fix_index, virtuals={0x04: 1},
               callees={_base: (1, "thiscall", "probe")}, exempt_blocks=(_address + 0x45,))
          for _name, _address, _base in (("LobbyPlayerVector_FixIndex", 0x0044d200, 0x0044d0d0),
                                         ("LobbyGroupVector_FixIndex", 0x0044d600, 0x0044d4e0),
                                         ("LobbyPrivateChatVector_FixIndex", 0x0044db00, 0x0044d9e0),
                                         ("LobbyChatMessageVector_FixIndex", 0x0044ddb0, 0x0044e980))]
SPECS += [
    Spec("LobbyStatusMessageVector_Find", 0x0044e2a0, "thiscall", [one_of(LC_VALUE), anything, one_of(WORLD_BASE + 0x1f0)],
         presets=lc_find, virtuals={0x08: 2}),
    Spec("LobbyDwordEquivalent", 0x0044ca80, "stdcall", [one_of(WORLD_BASE, WORLD_BASE + 4), one_of(WORLD_BASE + 4)]),
    Spec("LobbyGroupLess", 0x0044c4c0, "stdcall", [one_of(WORLD_BASE), one_of(WORLD_BASE + 0x200)],
         callees={0x005db570: (1, "thiscall", "probe")}),
    Spec("LobbyStatusMessageEquivalent", 0x0044cc80, "stdcall", [one_of(WORLD_BASE), one_of(WORLD_BASE + 0x200)],
         callees={0x005dc840: (1, "thiscall", "probe")}),
]


# The group vector's removeAt / sorted insert: the block at +0x400 with six
# groups whose vtables are FAKE_VTABLE (slot 0 probed), a length 0..6;
# operator= / insertAt / slot 3 (its index output written) probed.
def ld_group_vector(rng, pool, args):
    presets = [(0, FAKE_VTABLE, 4), (8, WORLD_BASE + 0x400, 4), (0x14, rng.randrange(7), 4),
               (0x10, rng.randrange(7), 4)]
    return presets + [(0x400 + 0x11c * k, FAKE_VTABLE, 4) for k in range(6)]


def ld_stack_argument(machine, ecx, args):
    # The default CGroup temporary lies in each implementation's own frame.
    return tuple("stack" if 0x00200000 <= a < 0x00300000 else a for a in args)  # emu.STACK_BASE, + STACK_SIZE


def ld_find_index(machine, ecx, args, h):
    machine.guest_write(args[2], (h % 6).to_bytes(4, "little"))


SPECS += [
    Spec("LobbyGroupVector_RemoveAt", 0x004588d0, "thiscall", [LD_INDEX], presets=ld_group_vector,
         virtuals={0x00: 1}, callees={0x005db590: (1, "thiscall", "probe")}),
    Spec("LobbyGroupVector_Insert", 0x00458a20, "thiscall", [one_of(WORLD_BASE + 0x200)], presets=ld_group_vector,
         virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: ld_find_index},
         callees={0x004591f0: (2, "thiscall", "probe")}),
    Spec("LobbyGroupVector_Find", 0x00458810, "thiscall", [one_of(WORLD_BASE + 0x200), one_of(WORLD_BASE + 0x300)],
         presets=ld_group_vector, virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: ld_find_index},
         callees={0x005db590: (1, "thiscall", "probe", None, ld_stack_argument), 0x005da750: (0, "thiscall", "probe"),
                  0x005dac50: (0, "thiscall", "probe")}),
]


# -- lobbyclient-r15: lobby vector members (lobby_vector_members.cpp). The
# vector at world 0 (plain_vector_state; its vtable FAKE_VTABLE for the
# index checks' slot 1); the removals' block in scratch with FAKE_VTABLE at
# each element (slot 0, the deleting destructor, recorded), the elements'
# operator= probed; the index checks' bare resize probed; the copies' source
# at world 0x400 (net_copy_state) or the vector itself.
def lc_remove_state(size):
    def presets(rng, pool, args):
        length = rng.randint(1, 6)
        out = [(8, WORLD_BASE + SCRATCH, 4), (0xc, rng.randrange(8), 4),
               (0x10, rng.randint(-1, 7) & 0xFFFFFFFF, 4), (0x14, length, 4)]
        if rng.random() < 0.2:
            out[3] = (0x14, rng.choice([0, 7, 0xFFFFFFFF]) if size is None else length, 4)
        out += [(SCRATCH + size_ * k, FAKE_VTABLE, 4) for size_ in [size or 0x17c] for k in range(8)]
        return out
    return presets


def lc_check_state(rng, pool, args):
    return plain_vector_state(rng, pool, args) + [(0, FAKE_VTABLE, 4)]


LC_INDEX = lambda rng, pool: rng.choice([rng.randint(-2, 8), rng.randint(0, 5), rng.getrandbits(32)]) & 0xFFFFFFFF  # noqa: E731
SPECS += [
    Spec("GroupVector_RemoveAt", 0x005e0730, "thiscall", [lambda rng, pool: rng.randrange(6)],
         presets=lc_remove_state(0x11c), virtuals={0x00: 1}, callees={0x005db590: (1, "thiscall", "probe")}),
    Spec("PrivateChatVector_RemoveAt", 0x005e0a30, "thiscall", [lambda rng, pool: rng.randrange(6)],
         presets=lc_remove_state(0x17c), virtuals={0x00: 1}, callees={0x005dc7a0: (1, "thiscall", "probe")}),
    Spec("PrivateChatVector_RemoveAtChecked", 0x005dfce0, "thiscall", [LC_INDEX],
         presets=lc_remove_state(None), virtuals={0x00: 1}, callees={0x005dc7a0: (1, "thiscall", "probe")}),
]
# Dead: cutting a length above 1 after the resize (the vector is empty there).
SPECS += [Spec(_name, _address, "thiscall", [LC_INDEX], presets=lc_check_state, virtuals={0x04: 1},
               callees={_resize: (1, "thiscall", "probe")}, exempt_blocks=(_dead,))
          for _name, _address, _resize, _dead in (
              ("SocketAddressVector_CheckIndex", 0x005dee90, 0x005deca0, 0x005deed5),
              ("LobbyVector_CheckIndex_5df6b0", 0x005df6b0, 0x005df470, 0x005df6f5),
              ("LobbyVector_CheckIndex_5e00e0", 0x005e00e0, 0x005e1460, 0x005e0125))]
SPECS += [
    # other == this: EAX is the caller's (not compared).
    Spec("DwordVector_AssignFull_5de1a0", 0x005de1a0, "thiscall", [one_of(WORLD_BASE + 0x400, WORLD_BASE + 0x400, WORLD_BASE)],
         presets=net_copy_state, new_fails=0.15, eax_mask=0),
    Spec("SocketAddressVector_CopyPart", 0x005e11c0, "thiscall", [one_of(WORLD_BASE + 0x400, WORLD_BASE + 0x400, WORLD_BASE)],
         presets=net_copy_state, new_fails=0.15, callees={0x005ecd50: (1, "thiscall", "this")}),
]


# The insertions (0x5e04e0 CPlayer, 0x5df950 CPrivateChat, 0x5def20
# CSocketAddress): the vector at world 0 with its block in scratch (elements
# with FAKE_VTABLE: slot 0 recorded), length often equal to the capacity
# (growth by grow 0..3; operator new fails now and then), the value at
# world 0x400; the copy constructors, operator= and the address's
# deleting destructor probed.
def lc_insert_state(size):
    def presets(rng, pool, args):
        capacity = rng.randrange(6)
        length = capacity if rng.random() < 0.5 else rng.randint(0, capacity)
        filled = rng.choice([length, rng.randint(-1, capacity), rng.randint(capacity, 7)])
        # grow: sometimes wrapping (a smaller or zero new capacity).
        grow = rng.choice([0, 0, 1, 2, 3, 0xFFFFFFFF, (-capacity) & 0xFFFFFFFF])
        out = [(8, WORLD_BASE + SCRATCH, 4), (0xc, capacity, 4), (0x10, filled & 0xFFFFFFFF, 4),
               (0x14, length, 4), (0x18, grow, 4)]
        out += [(SCRATCH + size * k, FAKE_VTABLE, 4) for k in range(7)]
        return out
    return presets


LC_INSERT_INDEX = lambda rng, pool: rng.choice([rng.randint(-2, 7), rng.randint(0, 6), rng.getrandbits(32)]) & 0xFFFFFFFF  # noqa: E731
SPECS += [Spec(_name, _address, "thiscall", [LC_INSERT_INDEX, one_of(WORLD_BASE + 0x400)],
               presets=lc_insert_state(_size), new_fails=0.15, virtuals={0x00: 1},
               callees={_copy: (1, "thiscall", "this"), _assign: (1, "thiscall", "this"),
                        0x005e04c0: (1, "thiscall", "this")})
          for _name, _address, _size, _copy, _assign in (
              ("LobbyPlayerVector_InsertAt", 0x005e04e0, 0x54, 0x005da0a0, 0x005da500),
              ("PrivateChatVector_InsertAt", 0x005df950, 0x17c, 0x005dc660, 0x005dc7a0),
              ("SocketAddressVector_InsertAt", 0x005def20, 0x24, 0x005ecd50, 0x005ed590))]


# WCValSortedVector<CPrivateChat>::find (0x5dfbe0): the vector at world 0
# (FAKE_VTABLE; slot 3 base_find_with_index probed, the index written),
# the value at world 0x400, the result at 0x500; CPrivateChat's
# constructor / destructor probed, operator= probed with a stack argument
# (the default chat, a local) recorded as "local".
def _local_or(machine, ecx, args):
    return tuple("local" if 0x00200000 <= a < 0x00300000 else a for a in args)


SPECS += [
    Spec("PrivateChatVector_Find", 0x005dfbe0, "thiscall", [one_of(WORLD_BASE + 0x400), one_of(WORLD_BASE + 0x500)],
         presets=lambda rng, pool, args: [(0, FAKE_VTABLE, 4), (8, WORLD_BASE + SCRATCH, 4),
                                          (0x14, rng.choice([0, 1, 2, 5, rng.getrandbits(32)]), 4)],
         virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: lc_find_index},
         callees={0x005dc4e0: (0, "thiscall", "this"), 0x005dc6f0: (0, "thiscall", "probe"),
                  0x005dc7a0: (1, "thiscall", "this", None, _local_or)}),
]

# lobbyclient-r16: WCValOrderedVector<Lobby::CImageDescription>'s bare_resize
# and base copy (watcom/lobby_image_vectors.cpp): the vector at world 0
# (bare_resize) or the source at +0x100 (base copy), its block in scratch
# slot 1 with up to 4 elements of 0x18 bytes (two dwords, a string at +8
# with its buffer in scratch slots 5..8); filled sometimes negative;
# operator new fails sometimes. Dead in bare_resize: _Grow(0) after
# erase(0, npos) never returns true (0x5de884), and after the _Split the old
# buffer is unshared or frozen, so the release never just decrements a
# count (0x5de8b0). Dead in the base copy: the inlined assign's npos clamp
# (0x5e086b) and its self-assignment path (0x5e0872..0x5e08c9; the new
# element is never the source's).
IMAGE_BLOCK = SCRATCH + 1 * SCRATCH_SLOT_BYTES


def _image_vector(rng, at, max_capacity_extra=2):
    filled = rng.choice([0, 1, 2, 3, 4, -1, -2])
    capacity = max(filled, 0) + rng.randrange(max_capacity_extra + 1)
    if rng.random() < 0.1:
        capacity = rng.choice([0, 0xFFFFFFFF, 0xFFFFFFFE])
    data = 0 if (filled <= 0 and rng.random() < 0.2) else WORLD_BASE + IMAGE_BLOCK
    fields = [(at + 8, data, 4), (at + 0xc, capacity, 4), (at + 0x10, filled & 0xFFFFFFFF, 4)]
    for i in range(4):
        f, _ = string_fields(rng, IMAGE_BLOCK + 0x18 * i + 8, SCRATCH + (5 + i) * SCRATCH_SLOT_BYTES)
        fields += f
    return fields


SPECS += [
    Spec("LobbyImageVector_BareResize", 0x005de720, "thiscall", [between(0, 6)],
         presets=lambda rng, pool, args: _image_vector(rng, 0), globals=null_string_count, new_fails=0.1,
         exempt_blocks=(0x005de884, 0x005de8b0)),
    Spec("LobbyImageVector_CopyPart", 0x005e07b0, "thiscall", [one_of(WORLD_BASE + 0x100)],
         presets=lambda rng, pool, args: _image_vector(rng, 0x100), globals=null_string_count, new_fails=0.1,
         exempt_blocks=(0x005e086b, 0x005e0872, 0x005e087c, 0x005e0881, 0x005e0891, 0x005e0893, 0x005e0897,
                        0x005e08bf, 0x005e08c7, 0x005e08c9)),
]


# -- wip/netdialogs-r16: the netdialogs vectors' index fixes
# (lobby_record_vectors.cpp). As the lobby ones; the chunk vector inlines
# its resize(1) (0x120-byte elements copied from the block at +0x400,
# operator new failing sometimes). Reaching the resize needs length 0, so
# the clamp of a length above 1 after it is dead (exempt).
def nd_chunk_fix_index(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (8, rng.choice([0, WORLD_BASE + 0x400]), 4), (0x0c, rng.choice([0, 0, 2]), 4),
            (0x10, rng.choice([-1, 0, 1, 3]) & 0xFFFFFFFF, 4), (0x14, rng.choice([0, 0, 1, 3, rng.getrandbits(32)]), 4)]


SPECS += [
    Spec("NetDialogsVector_FixIndex", 0x00499700, "thiscall", [LD_INDEX], presets=ld_fix_index, virtuals={0x04: 1},
         callees={0x00463510: (1, "thiscall", "probe")}, exempt_blocks=(0x00499745,)),
    Spec("GameChunkVector_FixIndex", 0x00499840, "thiscall", [LD_INDEX], presets=nd_chunk_fix_index,
         virtuals={0x04: 1}, new_fails=0.2, exempt_blocks=(0x00499911,)),
]


# -- session-r16: the lobby protocol's vectors (protocol_vectors.cpp). The
# vector at world 0 (plain_vector_state, the old block in scratch 0 with the
# fake vtable on each element: slot 0, the deleting destructor, recorded);
# the element copy constructors are probes (they copy CMemoryBlocks and
# whole CPlayerProtocols, verified elsewhere). The checked indexes run the
# real resizes (ours) with the "length changed" slot 1; their block after a
# successful resize(1) that clamps the length to 1 is dead (the length was 0).
def protocol_vector_state(size, base=plain_vector_state):
    def preset(rng, pool, args):
        out = base(rng, pool, args)
        out += [(SCRATCH + size * k, FAKE_VTABLE, 4) for k in range(8)]
        return out
    return preset


PROTOCOL_ELEMENT_COPIES = {0x00600e40: (1, "thiscall", "this"), 0x00606630: (1, "thiscall", "this"),
                           0x00601470: (1, "thiscall", "this")}
SPECS += [
    Spec("LobbyMessageVector_BareResize", 0x0060a1d0, "thiscall", [small_or_anything(0, 8)],
         presets=protocol_vector_state(0x14), new_fails=0.15, callees=PROTOCOL_ELEMENT_COPIES, virtuals={0x00: 1}),
    Spec("LobbyPlayerIndexVector_BareResize", 0x0060a820, "thiscall", [small_or_anything(0, 8)],
         presets=protocol_vector_state(0xc), new_fails=0.15, callees=PROTOCOL_ELEMENT_COPIES, virtuals={0x00: 1}),
    Spec("LobbyMessageBlockVector_BareResize", 0x0060b2e0, "thiscall", [small_or_anything(0, 8)],
         presets=protocol_vector_state(0x24), new_fails=0.15, callees=PROTOCOL_ELEMENT_COPIES, virtuals={0x00: 1}),
    Spec("LobbyMessageVector_IndexCheck", 0x0060a390, "thiscall", [small_or_anything(-3, 8)],
         presets=protocol_vector_state(0x14, vector_state), new_fails=0.2, callees=PROTOCOL_ELEMENT_COPIES,
         virtuals={0x00: 1, 0x04: 1}, exempt_blocks=(0x0060a3d5,)),
    Spec("LobbyPlayerIndexVector_IndexCheck", 0x0060a940, "thiscall", [small_or_anything(-3, 8)],
         presets=protocol_vector_state(0xc, vector_state), new_fails=0.2, callees=PROTOCOL_ELEMENT_COPIES,
         virtuals={0x00: 1, 0x04: 1}, exempt_blocks=(0x0060a985,)),
    Spec("LobbyMessageBlockVector_IndexCheck", 0x0060ae10, "thiscall", [small_or_anything(-3, 8)],
         presets=protocol_vector_state(0x24, vector_state), new_fails=0.2, callees=PROTOCOL_ELEMENT_COPIES,
         virtuals={0x00: 1, 0x04: 1}, exempt_blocks=(0x0060ae55,)),
    Spec("LobbyMessageVector_CopyPart", 0x0060b0c0, "thiscall", [one_of(WORLD_BASE + 0x400)],
         presets=net_copy_state, new_fails=0.15, callees=PROTOCOL_ELEMENT_COPIES),
]
SPECS += [  # session-r16: WCValOrderedVector<CLMGeneric>::insertAt (the resize 0x60a1d0 runs; CMemoryBlock copy / Assign probed)
    Spec("LobbyMessageVector_InsertAt", 0x0060a420, "thiscall", [INSERT_INDEX, one_of(WORLD_BASE + 0x400)],
         presets=protocol_vector_state(0x14), new_fails=0.15, virtuals={0x00: 1},
         callees={**PROTOCOL_ELEMENT_COPIES, 0x00600e80: (1, "thiscall", "this")}),
]
PROTOCOL_INSERT_CALLEES = {**PROTOCOL_ELEMENT_COPIES, 0x00600e80: (1, "thiscall", "this"),
                           0x00606ae0: (1, "thiscall", "this"), 0x00601510: (1, "thiscall", "this")}
SPECS += [  # session-r16: insertAt of the CPlayerIndex / CLMMessageBlock vectors (the bare resize inlined)
    Spec("LobbyPlayerIndexVector_InsertAt", 0x0060a9d0, "thiscall", [INSERT_INDEX, one_of(WORLD_BASE + 0x400)],
         presets=protocol_vector_state(0xc), new_fails=0.15, virtuals={0x00: 1}, callees=PROTOCOL_INSERT_CALLEES),
    Spec("LobbyMessageBlockVector_InsertAt", 0x0060aea0, "thiscall", [INSERT_INDEX, one_of(WORLD_BASE + 0x400)],
         presets=protocol_vector_state(0x24), new_fails=0.15, virtuals={0x00: 1}, callees=PROTOCOL_INSERT_CALLEES),
]


# -- lobby-r16: the vector of Lobby::CGamePlayerStatus (0x18 bytes) that
# CLMGameStatus reads, and WCValSortedVector<unsigned int>::insert
# (vector_insert.cpp). Dead (exempt): 0x5f46d9 in the index check (the
# length clamp to 1 after growing; only reached with length 0).
def lobby_sorted_dword_state(rng, pool, args):
    return plain_vector_state(rng, pool, args) + [(0, FAKE_VTABLE, 4)]


def lobby_sorted_find_index(machine, ecx, args, h):
    index = ((h >> 8) % 11 - 2) if h % 4 else h
    machine.guest_write(args[2], (index & 0xFFFFFFFF).to_bytes(4, "little"))


SPECS += [
    Spec("GamePlayerStatusBareResize", 0x005f4830, "thiscall", [small_or_anything(0, 8)],
         presets=plain_vector_state, new_fails=0.15),
    Spec("GamePlayerStatusResize", 0x005f4740, "thiscall", [small_or_anything(0, 8)],
         presets=plain_vector_state, new_fails=0.15),
    Spec("GamePlayerStatusIndex", 0x005f4610, "thiscall", [small_or_anything(-3, 8)], presets=vector_state,
         virtuals=VECTOR_VIRTUALS, new_fails=0.2, exempt_blocks=(0x5f46d9,)),
    Spec("DwordSortedVectorInsert", 0x005f3fc0, "thiscall", [scratch(3)], presets=lobby_sorted_dword_state,
         new_fails=0.15, virtuals={0x0c: (3, {2: 4})}, virtual_effects={0x0c: lobby_sorted_find_index}),
    # The base copy 0x5e1280 probed (data at +8 as the preset left it: none or a block).
    Spec("ServerDataVector_Assign", 0x005f40b0, "thiscall", [one_of(WORLD_BASE + 0x400)], presets=net_copy_state,
         callees={0x005e1280: (1, "thiscall", "probe")}),
]


# lobby-r16: insertAt of the CImageDescription vector (0x5f4390; the bare
# resize 0x5de720 runs) and of the CServerData vector (0x5f40f0, two
# strings; its bare resize 0x5df470 runs as S3.EXE code). The vector at
# world 0 (block in scratch slot 1: up to 4 elements, filled = length,
# capacity up to 2 more, grow 0..2), string buffers 0x100 apart in scratch
# slot 2; the value at scratch slot 7 (buffers in slot 8; sometimes sharing
# an element's buffer), or an element itself. Dead (exempt): the length
# clamp after growing (0x5f4407 / 0x5f4167: the length equals the old
# capacity, below the new one) and the inlined operator='s npos clamp
# (0x5f453d / 0x5f42c3: lengths are below npos).
LOBBY_INSERT_VALUE = SCRATCH + 7 * SCRATCH_SLOT_BYTES


def _lobby_insert_vector(rng, args, element, texts):
    count = rng.randrange(5)
    capacity = count + rng.randrange(3)
    data = WORLD_BASE + IMAGE_BLOCK if capacity or rng.random() < 0.5 else 0
    fields = [(8, data, 4), (0xc, capacity, 4), (0x10, count, 4), (0x14, count, 4),
              (0x18, rng.choice([0, 1, 2]), 4)]
    ptrs = []
    buffer = SCRATCH + 2 * SCRATCH_SLOT_BYTES
    for i in range(count):
        for t in texts:
            entry, ptr = string_fields(rng, IMAGE_BLOCK + element * i + t, buffer,
                                       shared_ptr=rng.choice(ptrs) if ptrs and rng.random() < 0.3 else None)
            buffer += 0x100
            fields += entry
            if ptr:
                ptrs.append(ptr)
    buffer = LOBBY_INSERT_VALUE + SCRATCH_SLOT_BYTES
    for t in texts:
        entry, _ = string_fields(rng, LOBBY_INSERT_VALUE + t, buffer,
                                 shared_ptr=rng.choice(ptrs) if ptrs and rng.random() < 0.3 else None)
        buffer += 0x100
        fields += entry
    return fields


def lobby_insert_value(element):
    def value(rng, pool):
        if rng.random() < 0.15:
            return WORLD_BASE + IMAGE_BLOCK + element * rng.randrange(3)  # an element (if there is one)
        return WORLD_BASE + LOBBY_INSERT_VALUE
    return value


SPECS += [
    Spec("LobbyImageVector_InsertAt", 0x005f4390, "thiscall", [between(-2, 6), lobby_insert_value(0x18)],
         presets=lambda rng, pool, args: _lobby_insert_vector(rng, args, 0x18, (8,)), globals=null_string_count,
         new_fails=0.1, exempt_blocks=(0x5f4407, 0x5f453d)),
    Spec("ServerDataVector_InsertAt", 0x005f40f0, "thiscall", [between(-2, 6), lobby_insert_value(0x20)],
         presets=lambda rng, pool, args: _lobby_insert_vector(rng, args, 0x20, (0, 0x10)),
         globals=null_string_count, new_fails=0.1, exempt_blocks=(0x5f4167, 0x5f42c3)),
]


# -- wip/net-r16: Record8Vector_FixIndex (record8_vector.cpp): the vector at
# world 0 (fake vtable, slot 1 recorded), its old block at world 0x400; the
# inlined resize(1) copies 8-byte records, operator new failing sometimes.
# Reaching the resize needs length 0, so its clamp of a length above 1 is
# dead (exempt).
def r8_fix_index(rng, pool, args):
    return [(0, FAKE_VTABLE, 4), (8, rng.choice([0, WORLD_BASE + 0x400]), 4), (0x0c, rng.choice([0, 0, 2]), 4),
            (0x10, rng.choice([-1, 0, 1, 3]) & 0xFFFFFFFF, 4), (0x14, rng.choice([0, 0, 1, 3, rng.getrandbits(32)]), 4)]


SPECS += [
    Spec("Record8Vector_FixIndex", 0x004729a0, "thiscall", [LD_INDEX], presets=r8_fix_index,
         virtuals={0x04: 1}, new_fails=0.2, exempt_blocks=(0x00472a6a,)),
]


# -- lobby-r17: the lobby client's string-pair vectors, the CSocketAddress
# vector's bare resize and the record vector's removeAt
# (lobby_pair_vectors.cpp; the pair insertAt 0x5e0ea0 in
# server_data_vector.cpp). As _image_vector: the vector at world 0 (bare
# resize) or the source at +0x100 (base copy), its block in scratch slot 1
# with up to 4 elements whose strings have their buffers in scratch slots
# 5..; filled sometimes negative; operator new fails sometimes. Dead: in the
# bare resizes, after the _Split of erase(0, npos) the old buffer is
# unshared or frozen, so the inlined release never just decrements a count;
# in the address resize also _Grow(0) after the erase never returns true; in the base
# copies the inlined assign's npos clamp and its self-assignment path (the
# new element is never the source's); in the pair insertAt as in
# ServerDataVector_InsertAt (the length clamp after the resize, the inlined
# assign's npos clamp). In removeAt: the inlined assign's npos
# clamp and self-assignment path (0x5e0b06..0x5e0b60; neighbours differ).
def _lobby_elements_vector(rng, at, element, texts):
    filled = rng.choice([0, 1, 2, 3, 4, -1, -2])
    capacity = max(filled, 0) + rng.randrange(3)
    if rng.random() < 0.1:
        capacity = rng.choice([0, 0xFFFFFFFF, 0xFFFFFFFE])
    data = 0 if (filled <= 0 and rng.random() < 0.2) else WORLD_BASE + IMAGE_BLOCK
    fields = [(at + 8, data, 4), (at + 0xc, capacity, 4), (at + 0x10, filled & 0xFFFFFFFF, 4)]
    slot = 5
    for i in range(4):
        for t in texts:
            f, _ = string_fields(rng, IMAGE_BLOCK + element * i + t, SCRATCH + slot * SCRATCH_SLOT_BYTES)
            slot += 1
            fields += f
    return fields


def _lobby_record_vector(rng, pool, args):
    length = rng.randrange(args[0] + 1, 6)
    fields = [(8, WORLD_BASE + IMAGE_BLOCK, 4), (0xc, length + rng.randrange(2), 4),
              (0x10, rng.choice([length, length, 0, 9]), 4), (0x14, length, 4)]
    ptrs = []
    for i in range(5):
        fields.append((IMAGE_BLOCK + 0x20 * i, FAKE_VTABLE, 4))
        entry, ptr = string_fields(rng, IMAGE_BLOCK + 0x20 * i + 0xc, SCRATCH + (5 + i) * SCRATCH_SLOT_BYTES,
                                   shared_ptr=rng.choice(ptrs) if ptrs and rng.random() < 0.3 else None)
        fields += entry
        if ptr:
            ptrs.append(ptr)
    return fields


SPECS += [
    Spec("LobbyPairVector_BareResize", 0x005df470, "thiscall", [between(0, 6)],
         presets=lambda rng, pool, args: _lobby_elements_vector(rng, 0, 0x20, (0, 0x10)), globals=null_string_count,
         new_fails=0.1, exempt_blocks=(0x005df5b6,)),
    Spec("LobbyPairVector_BareResize", 0x005e1460, "thiscall", [between(0, 6)],
         presets=lambda rng, pool, args: _lobby_elements_vector(rng, 0, 0x20, (0, 0x10)), globals=null_string_count,
         new_fails=0.1, exempt_blocks=(0x005e15a6,)),
    Spec("LobbyPairVector_CopyPart", 0x005e0cc0, "thiscall", [one_of(WORLD_BASE + 0x100)],
         presets=lambda rng, pool, args: _lobby_elements_vector(rng, 0x100, 0x20, (0, 0x10)),
         globals=null_string_count, new_fails=0.1, exempt_blocks=(0x5e0d8a, 0x5e0d91)),
    Spec("LobbyPairVector_CopyPart", 0x005e1280, "thiscall", [one_of(WORLD_BASE + 0x100)],
         presets=lambda rng, pool, args: _lobby_elements_vector(rng, 0x100, 0x20, (0, 0x10)),
         globals=null_string_count, new_fails=0.1, exempt_blocks=(0x5e134a, 0x5e1351)),
    Spec("SocketAddressVector_BareResize", 0x005deca0, "thiscall", [between(0, 6)],
         presets=lambda rng, pool, args: _lobby_elements_vector(rng, 0, 0x24, (0x14,)), globals=null_string_count,
         new_fails=0.1, exempt_blocks=(0x005dede8, 0x005dee14)),
    Spec("LobbyPairVector_InsertAt2", 0x005e0ea0, "thiscall", [between(-2, 6), lobby_insert_value(0x20)],
         presets=lambda rng, pool, args: _lobby_insert_vector(rng, args, 0x20, (0, 0x10)),
         globals=null_string_count, new_fails=0.1, exempt_blocks=(0x5e0f17, 0x5e1073)),
    Spec("LobbyRecordVector_RemoveAt", 0x005e0ab0, "thiscall", [between(0, 4)], presets=_lobby_record_vector,
         globals=null_string_count, virtuals={0x00: 1},
         exempt_blocks=(0x5e0b06, 0x5e0b0c, 0x5e0b15, 0x5e0b1a, 0x5e0b2a, 0x5e0b2c, 0x5e0b30, 0x5e0b58, 0x5e0b60)),
]
