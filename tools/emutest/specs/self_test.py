"""Emulator specs, part `self_test`: SELF_TEST: deliberately wrong pairings the harness must catch.

Not a standalone module: specs/__init__.py executes every part, in
PARTS order, into one shared namespace (common first), so a part uses
the names of common.py and of its own earlier lines without imports.
"""

# Deliberately wrong pairings for `run.py --self-test`: each must be reported
# as a mismatch, which shows that the harness notices wrong return values,
# wrong memory writes and wrong conditions.
SELF_TEST += [
    Spec("NeighbourX", 0x00503730, "stdcall", [anything, below(8)]),
    Spec("CGameData_CountBuildingsWithFlag21Clear", 0x00515850, "thiscall", [below(5), below(5)],
         presets=record_counts),
    Spec("CGameData_SetBuildingFlag04", 0x004df690, "thiscall", [between(1, 2000)], eax_mask=0,
         presets=building_request_state),
    Spec("CGameData_IsOnMap", 0x00519510, "thiscall", [anything, anything],
         presets=map_size(between(0, 400))),
    Spec("CGameData_ClearBuildingFlag08", 0x004df490, "thiscall", [between(1, 2000)],
         eax_mask=0, presets=building_request_state),
    Spec("CGameData_SetAreaBuildingSlotA", 0x004de040, "thiscall",
         [between(0, 2000), below(64)], presets=building_on_map, eax_mask=0),
    Spec("CGameData_ScreenCenterTileX", 0x00515980, "thiscall", [], globals=screen_size),
    Spec("CGameData_FindFreeId4096", 0x0051d5b0, "thiscall", [],
         presets=id_table(0xe114d8, 0xe114dc, 0x100)),
    Spec("CGameData_ClearDiagonalTileByteB", 0x00518d10, "thiscall", [anything], eax_mask=0,
         presets=diagonal_map_size, max_cases=100),
    Spec("CLogicThread_CountTilesOwnedBy", 0x00514ae0, "logicthread",
         [below(4, 0.1), below(4, 0.1), scratch(0), between(-2, 20)], presets=owned_points),
    Spec("CGameData_FloodFillTileByte10", 0x0051c6c0, "thiscall",
         [below(12), below(12), anything], presets=flood_replace(0x16, 2), max_cases=100, eax_mask=0),
    # ~string erases first, so even on an unshared buffer it writes before freeing.
    Spec("String_TidyFree", 0x00401b60, "thiscall", [], eax_mask=0, presets=string_world),
    # The same destructor shape on a member at another offset (+0x8, not +0x14).
    Spec("DestroyStringMember14_411980", 0x00441740, "thiscall", [], eax_mask=0,
         presets=member_strings((0x08, 0x14))),
    # Virtual-call probes: the same parent call, but slot 0x1c instead of 0x78.
    ui_spec("CScreenElement_Invalidate", 0x004160d0, [], eax_mask=0),
    # API probes: the clip is intersected with the element (PtInRect is not called).
    ui_spec("CScreenElement_DrawClipped", 0x00415af0, [anything, one_of(UI_RECTS + 16)], eax_mask=0),
    # ignore_bytes: 0x5439a0 and 0x543e80 differ only in bytes +0x38 / +0x39,
    # next to the ignored padding byte +0x3b.
    make_effect("543e80", 7, original=0x005439a0),
    # COM probes: Blt (slot 0x14) against BltFast (slot 0x1c).
    surface_spec("DirectX_CSimpleSurface_DDBlt", 0x005bf130,
                 [anything, one_of(SOURCE_SURFACE), one_of(SOURCE_SURFACE), anything, anything]),
    # Callee probes and _CxxThrowException: the DirectPlay check throws for
    # success codes too, with another constructor and throw info.
    Spec("DirectX_ThrowIfDDFailed", 0x005bb890, "stdcall", [hresult, anything], callees=EXCEPTION_CTORS),
]

SELF_TEST += [
    # API probe CloseHandle against operator delete of +4 (and +0xc cleared).
    Spec("Lobby_FreeBlock_601250", 0x0060bf20, "thiscall", [], presets=handle_world),
    # ignore_bytes on the effect table: the two spawn functions differ only
    # in the stationary record's kind (dword +0x34: 0x63 against 0x5d), a few
    # bytes from the ignored padding bytes +0x3b / +0x3e.
    spawn_spec("MapEffects_Spawn_545070", 0x00544f20, [anything] + [coordinate] * 4),
]

SELF_TEST += [
    # ignore_bytes on the result's allocator byte: the wrong text function
    # drops the newline, so the length dword (+8) and the text differ.
    Spec("WrongDescribe", 0x00612e80, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=assertment_object, ignore_bytes=(STRING_RESULT,)),
]

SELF_TEST += [
    # Thrower callees ("throw"): Write against Read, which throws with
    # another line (0x3c against 0x44) when the call fails.
    Spec("Win32_CFile_Write", 0x006198d0, "thiscall", [anything, anything, out_or_null, anything],
         callees=WIN32_THROWERS),
]

SELF_TEST += [
    # ignore_bytes on CGraphicsData's name allocator byte (+0x24): the wrong
    # constructor sets the name's length (+0x28) to 1.
    Spec("WrongGfxConstruct", 0x005f67c0, "thiscall", [], ignore_bytes=(0x24,)),
    # ignore_bytes on FindDirectoryContainingFile's result allocator byte:
    # the wrong search drops the trailing backslash (length at +8 differs).
    Spec("WrongFindDirectory", 0x005f6a10, "thiscall",
         [one_of(WORLD_BASE + GFX_RESULT), one_of(WORLD_BASE + GFX_FOLDERS), one_of(WORLD_BASE + GFX_FILE)],
         presets=gfx_folders, callees=GFX_THROWERS, ignore_bytes=(GFX_RESULT,), cover_until=0x005f6fc5),
    # ignore_bytes on CSoundData's folder allocator byte (+0x10): the wrong
    # constructor sets the folder's length (+0x18) to 1 (session 56).
    Spec("WrongSoundConstruct", 0x005fdb60, "thiscall", [], ignore_bytes=(0x10,)),
    # ignore_when_thrown: the same wrong constructor, its only wrong bytes
    # (+0x18) left out in cases that throw. It doesn't throw, so they count.
    Spec("WrongSoundConstruct", 0x005fdb60, "thiscall", [], ignore_bytes=(0x10,),
         ignore_when_thrown=(0x18, 0x19, 0x1a, 0x1b)),
    # The same for CSoundData::FindDirectoryContainingFile's result.
    Spec("WrongSoundFindDirectory", 0x005fdfc0, "thiscall",
         [one_of(WORLD_BASE + GFX_RESULT), one_of(WORLD_BASE + GFX_FOLDERS), one_of(WORLD_BASE + GFX_FILE)],
         presets=gfx_folders, callees=GFX_THROWERS, ignore_bytes=(GFX_RESULT,), cover_until=0x005fe752),
    # ignore_bytes on bytes 5..7 of SiteTree::insert's result pair: the wrong
    # insert reports "not inserted" (byte 4) for the first node of a tree.
    Spec("WrongSiteTreeInsertFlag", 0x00559270, "thiscall", [scratch(11), scratch(12)],
         presets=site_tree_insert_world, globals=site_tree_globals, callees=LOCKIT_PROBES,
         ignore_bytes=(SITE_TREE_OUT + 5, SITE_TREE_OUT + 6, SITE_TREE_OUT + 7)),
]

SELF_TEST += [
    # ignore_bytes on byte +0xd of the finders' freed tree nodes: the wrong
    # farm finder stores every key one higher (node byte +0xc).
    finder_spec("WrongFarmKeys", 0x0059ac50),
]

SELF_TEST += [
    # ignore_bytes on byte +0xd of every fake-heap block (the site lists'
    # new nodes): the wrong FillAreaSiteLists rates a Roman player's coal
    # mine places twice (more nodes, other keys).
    Spec("WrongFillSiteLists", 0x00556630, "thiscall", [one_of(WORLD_BASE + AREA_SOURCE), one_of(0, 1, 2)],
         eax_mask=0, presets=fill_site_lists_world, globals=site_list_globals, callees=LOCKIT_PROBES,
         ignore_bytes=SITE_LIST_NODE_PADDING),
]

SELF_TEST += [
    # ignore_bytes on AddArea's new node (tree comparator / allocator bytes,
    # four type -> tree pointers): the wrong AddArea leaves the iron mine's
    # countdown at 0 without the basic economy.
    Spec("WrongAddArea", 0x00555260, "thiscall", [add_area_area, add_area_player], eax_mask=0,
         presets=add_area_world, globals=add_area_globals,
         callees={**FORCE_CALLEES, **LOCKIT_PROBES, 0x00556630: (2, "thiscall", "probe", None, add_area_record_fill)},
         ignore_bytes=ADD_AREA_IGNORED, max_cases=100),
]

SELF_TEST += [
    # ignore_bytes on CMemorySoundFile's name allocator byte (+4) and on the
    # DirectSound error text's result allocator byte: the wrong versions flip
    # the padding byte right after it (session 57).
    Spec("WrongMemorySoundFileName", 0x005c24e0, "thiscall",
         [one_of(WORLD_BASE + SFX_FORMAT), anything, anything, sfx_mode], presets=sfx_format,
         ignore_bytes=(0x04,)),
    Spec("WrongDSExceptionDescribe", 0x005c1930, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=sfx_exception, ignore_bytes=(STRING_RESULT,)),
    # wip/drawer-r9: the DirectInput error texts' result allocator bytes.
    Spec("WrongDIErrorCodeToStringByte", 0x005b98e0, "fastcall", [one_of(STRING_RESULT_PTR), di_code_arg],
         ignore_bytes=(STRING_RESULT,)),
    Spec("WrongDIGetDescriptionByte", 0x005b95c0, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=di_exception, ignore_bytes=(STRING_RESULT,)),
]

# stubs-r5: each static-initializer stub class paired with its neighbour's
# replacement (other callee arguments, another destination, other sources).
SELF_TEST += [
    Spec(STATIC_STUB_ENTRIES[1][1], STATIC_STUB_ENTRIES[0][0], "stdcall", [], max_cases=3,
         callees={STATIC_STUB_ENTRIES[0][2]: (0, "cdecl", "probe"), STATIC_STUB_ENTRIES[0][3]: (0, "cdecl", "probe"),
                  STATIC_STUB_ENTRIES[1][2]: (0, "cdecl", "probe"), STATIC_STUB_ENTRIES[1][3]: (0, "cdecl", "probe")}),
    Spec(STATIC_STUB_ATEXIT[1][1], STATIC_STUB_ATEXIT[0][0], "stdcall", [], max_cases=3,
         callees={0x0061e812: (1, "cdecl", "probe")}),
    Spec(STATIC_STUB_DTORS[1][1], STATIC_STUB_DTORS[0][0], "stdcall", [], max_cases=3,
         callees={0x00401b60: (0, "thiscall", "probe")}),
    Spec(STATIC_STUB_STRINGS[1][1], STATIC_STUB_STRINGS[0][0], "stdcall", [], max_cases=3,
         callees={0x00401a10: (2, "thiscall", "this")}),
    Spec(STATIC_STUB_FLOATS[1][1], STATIC_STUB_FLOATS[0][0], "stdcall", [], eax_mask=0, max_cases=20,
         globals=static_stub_ratio_sources(STATIC_STUB_FLOATS[0][3:7])),
    # stubs-s1: a `jmp init` entry with its neighbour's (another init).
    Spec(STATIC_STUB_JUMPS[1][1], STATIC_STUB_JUMPS[0][0], "stdcall", [], max_cases=3,
         callees={STATIC_STUB_JUMPS[0][2]: (0, "cdecl", "probe"), STATIC_STUB_JUMPS[1][2]: (0, "cdecl", "probe")}),
]

SELF_TEST += [
    # ignore_bytes on png_read_finish_row's zstream.next_out: the wrong row
    # step leaves avail_out (the next dword) at 1.
    Spec("WrongFinishRow", 0x005afe20, "stdcall", zi_args(prf_rows, "png"), presets=zi_presets,
         callees=PRF_CALLEES, eax_mask=0, ignore_bytes=PRF_NEXT_OUT, max_cases=400),
]

SELF_TEST += [
    # Spec.thrown_object (libs-r10): the same throw info and vtable (the
    # first dword, all the old record compared), but another message.
    Spec("OutOfRange_Doraise", 0x00559550, "thiscall", [], presets=error_objects,
         globals=null_string_count, thrown_object=XRAN_THROWN, max_cases=50),
]

SELF_TEST += [
    # Spec.out_registers (libs-r11): signed against unsigned 64-bit division
    # with EAX left out, so only the EDX comparison can catch it.
    Spec("Crt_alldiv", 0x00627fa0, "stdcall", [cra_dword] * 4, eax_mask=0, out_registers=("edx",)),
]

SELF_TEST += [
    # ignore_bytes on Describe's strstreambuf pointers (+0x10..+0x2f of the
    # first heap block, framework-r12): the wrong variants flip the byte just
    # below (+0x0f, x_lastc) or just above (+0x30) them.
    Spec("WrongStructuredDescribeStreambufLow", 0x00614870, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=se_object_world, ignore_bytes=(STRING_RESULT,) + SE_STREAMBUF_POINTERS, max_cases=20),
    Spec("WrongStructuredDescribeStreambufHigh", 0x00614870, "thiscall", [one_of(STRING_RESULT_PTR)],
         presets=se_object_world, ignore_bytes=(STRING_RESULT,) + SE_STREAMBUF_POINTERS, max_cases=20),
    # Spec.not_intercepted (libs-r12): malloc against operator new run as
    # code, so only the _nh_malloc probe's mode argument (1 against
    # _newmode, set to 0 here) differs.
    Spec("Crt_Malloc", 0x0061efb9, "cdecl", [heap_size], callees=HEAP_PROBES, not_intercepted=(0x0061efb9,),
         globals=lambda rng, pool, args: [(0x007e95cc, 0, 4)], max_cases=50),
]

SELF_TEST += [
    # Stack leftovers (round 13): the wrong SendPrioritizeSite starts its
    # message from zeros instead of the bytes below its entry ESP, so byte 6
    # (the player the handler checks) and bytes 3 / 7 differ.
    Spec("WrongSendPrioritizeSite", 0x0058e510, "fastcall", [scratch(0), scratch(1)],
         presets=prioritize_site_world, globals=prioritize_site_globals, callees=command_callees(()), eax_mask=0),
]

SELF_TEST += [
    # ignore_bytes on CPlayer()'s allocator bytes (+0xc, +0x1c): CPlayer(id)
    # against CPlayer() differs in the id (+4) and the stack bytes popped.
    Spec("LobbyClient_CPlayer_ConstructWithId", 0x005d9e20, "thiscall", [],
         callees={0x005ec9f0: (2, "thiscall", "probe")}, ignore_bytes=(0x0c, 0x1c)),
]

SELF_TEST += [
    # ignore_bytes on CGroup's name allocator byte (+0x08): the wrong
    # constructor sets the name's length (+0x10) to 1.
    Spec("WrongGroupConstruct", 0x005da750, "thiscall", [], callees=GROUP_CALLEES, ignore_bytes=(0x08, 0x18)),
]

SELF_TEST += [
    # ignore_bytes on CGroup::Clear's uninitialized entry sin_zero (+0x3c..
    # +0x43): the wrong reset flips the address byte +0x38.
    Spec("WrongGroupClear", 0x005dadf0, "thiscall", [], presets=group_clear_world,
         globals=group_clear_globals, callees=GROUP_CLEAR_CALLEES, ignore_bytes=GROUP_SIN_ZERO),
]

SELF_TEST += [
    # ignore_bytes on RequestOpenConnection's copied description bytes
    # +0xd0..+0x11b: the wrong request leaves dwSize (+0xcc) at 1.
    Spec("WrongRequestOpenConnectionSize", 0x00467390, "thiscall",
         [one_of(0, 1, 2, 3), MSR_STRING_ARG], presets=msr_world, globals=null_string_count,
         callees=MSR_CALLEES, virtuals={0x04: 1}, ignore_bytes=tuple(range(0xd0, 0x11c))),
]

# Compiler stubs round s2: a thunk against another with the same target but
# other register arithmetic (the probed target records ECX): another
# constant (0x54 against 0xc), no constant, no vtordisp, a bare jump.
SELF_TEST += [
    Spec(_ours, _original, "fastcall", [thunk_this, thunk_word, thunk_word, thunk_word, thunk_word],
         max_cases=8, out_registers=("ecx", "edx"), callees={_target: (3, "thiscall", "probe")})
    for _ours, _original, _target in (
        ("VtordispThunk_429d60", 0x0042a110, 0x00429d70),
        ("CGroupControl_vf03_subb8_thunk", 0x0042a110, 0x00429d70),
        ("AdjustorThunk_40a7d0", 0x00610170, 0x0060f000),
        ("JmpThunk_429d90", 0x0042a670, 0x00417680),
    )
]
