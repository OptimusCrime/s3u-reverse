# Reimplementation notes

Decided special cases for writing replacements. Moved out of `CLAUDE.md`
on 2026-11-24.

- **Allocator bytes of MSVC 6.0 strings** (decided 2026-11-09, batch
  27). Byte +0 of a `std::string` holds its empty allocator object; it is
  never read. The compiler fills it from wherever the allocator argument
  happens to live. (a) A stack slot it shares with an argument (the low
  byte of `mostDerived`, of a pointer argument, of a count `n`): that is
  reproducible, so replicate it exactly (0x40a580, 0x408cc0, 0x41c3e0,
  0x611a20). (b) An uninitialized local of the original's own frame: not
  reproducible. If that string is freed before the function returns, use 0.
  If it survives (e.g. a returned string, 0x612e80), the byte is a known,
  behaviour-irrelevant difference: say so at the function and in its
  inventory row, leave the byte out of the in-process comparison, and
  exclude exactly that byte with `Spec.ignore_bytes` plus a self-test
  pairing.
- **Documented exceptions: casts the original's memory forces** (user
  decision 2026-12-19, standalone stage 4, sweep 8). Some casts are not
  unfinished typing: the original's memory holds a value that only exists
  as a byte of a pointer (or a stack slot, or a Win32 API idiom), and our
  code must store the same bytes. Each such idiom gets exactly **one**
  named helper that does that one thing and nothing else, is described
  here (what the original does, why the cast is forced, where it is used),
  and is listed in `EXCEPTION_HELPERS` of `tools/idiomatic.py`.
  idiomatic.py counts a call of one as "exception", not as a cast; a
  function whose only findings are such calls is a **documented
  exception** (its own column on `docs/progress.html`): neither ordinary
  C++ nor unfinished work. A helper may only be defined in its home file
  (idiomatic.py fails otherwise), and no other idiom may be routed through
  it. The idioms:
  - `msvc6::AllocatorByteFrom(leftover, byte)` (`msvc6/allocator_byte.h`,
    first pass 2026-12-21): **the allocator byte of an MSVC 6.0 container
    taken from a leftover pointer.** The empty allocator object at +0 of a
    `std::string` (and of a `std::list`: the AI area list, 0x553e70) is filled
    by the compiler from the register or stack slot where the allocator
    argument happens to live (rule (a) of the allocator-byte item above);
    that slot still holds a pointer: the low byte of an argument's slot
    (`LeftoverByte::Low`, the default), or the top byte of `this` that a
    `push ecx` left at [slot+3] (`LeftoverByte::High`), or the low byte of
    a local of the original's frame at a fixed distance below the return
    address (`static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT()) - k`,
    lobby_read_text_list, lobby_server_names, lobby_udp_receive). Taking
    one byte of a pointer's value needs a pointer-to-integer cast; that is
    the whole helper (`reinterpret_cast<std::uintptr_t>` and a shift).
    Machine code: `__forceinline`d, the same as the cast it replaced (a
    plain `inline` was left out of line in two cold paths). Used 77 times
    in 56 files (57 functions have no other finding) (msvc6/string.cpp, wstring.cpp, the watcom
    string vectors and skip lists, the framework's DirectX/registry/config
    strings, the lobby and menu-net messages, UI texts;
    `grep -rn AllocatorByteFrom src/s3re` lists them). In a 64-bit build
    `High` is still byte 3, which is what the 32-bit original stored.
    Second pass (2026-12-21): the allocator bytes taken from the
    address of a local of the original's frame (directx_devices,
    game_config_cd, win32_registry, lobby_client_construct,
    lobby_message_fields, lobby_message_readers) now use the same form,
    `AllocatorByteFrom(static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT()) - k)`,
    the return slot passed on as a `const char*`, never as a number.
  - `msvc6::ByteOverLeftover(leftover, low)` (`msvc6/leftover_register.h`,
    2026-12-21): **a byte result in the low byte of a register that still
    holds a pointer.** MSVC 6.0 returns a bool or byte in AL (or builds a
    byte argument with `sete cl`, `mov al, [x]`) without clearing the
    rest of the register, so the upper three bytes are those of the
    pointer the code had there last (`this`, an argument, a string's
    text). Callers that read all of EAX, and our tests and emulator specs
    that compare it, see those bytes, so ours builds the same word:
    `(pointer & 0xffffff00) | low`, a pointer-to-integer cast. Used 13
    times in 12 files (main_menu_campaign_buttons,
    main_menu_network_buttons, ui_gdi_members, lobby_session,
    lobby_session_logout, draw_thread_steps, msvc6/string, ai_state,
    win32_registry, console_thread_small, drawer_surface_setup,
    lobby_memory_block). Not for numbers left in a register (an index, a
    result): those need no cast and stay `(n & 0xffffff00u) | al`.
  - Win32 API idioms (`game/framework/win32_api_idioms.h`, 2026-12-21),
    one helper each, used only where the API's own declaration forces
    the cast: `framework::ProcedureAs<Fn>(p)` (GetProcAddress's untyped
    result as the function's type: directx_com_start, directx_draw,
    directx_input, directx_sound, win32_timer, win32_internet: the
    WinINet functions win32_wininet_loader keeps untyped),
    `framework::AllocatedBufferArgument(char**)` (FormatMessageA with
    FORMAT_MESSAGE_ALLOCATE_BUFFER takes a `char**` through its `char*`
    parameter: win32_throwers), `framework::WindowLongOf(object)` and
    `framework::WindowLongObject<T>(value)` (the window's C++ object kept
    in its 32-bit window long, Set/GetWindowLongA: win32_windows).
    Third pass (2026-12-21): `framework::UntypedOutArgument(&typed)` (a
    typed pointer variable given to an API out parameter declared `void**`
    for every type it can return, the cast the SDK's IID_PPV_ARGS makes:
    CoCreateInstance in directx_draw, CreateDIBSection's bits in
    text_surface) and `framework::MessagePointer<T>(lParam)` (a pointer
    carried in a window message's WPARAM/LPARAM: main_window's message
    0x803 with the CMouseSurface, win32_cdaudio_proc's WM_CREATE
    CREATESTRUCT) with its other half `framework::MessageParameterOf(p)`
    (2026-12-23: drawer_surface_setup posts the CMouseSurface in message
    0x803, win32_unhandled the exception it caught to the application's
    thread, CThread::HandleUnhandledException 0x60e5e0), and
    `framework::TimerUserValueOf(object)` /
    `framework::TimerUserObject<T>(value)` (timeSetEvent declares the user
    value its callback gets back as a number: CTimer::Start 0x60d0a0 passes
    the timer, CTimer::TimeProc 0x60d640 reads it), and
    `framework::WindowOfMciAnswer(number)` (MCI answers `status <alias>
    window handle` with the handle as a decimal text, which the menus'
    PlayVideo 0x4988d0 reads with atoi). protect_cd's export
    (the loaded module plus a stored offset, instead of GetProcAddress)
    goes through `ProcedureAs`. Where a real type removes the cast, no helper: our
    DirectDraw wrappers take typed out parameters
    (`CDirectDraw::DDCreateSurface(desc, ddraw::Surface**)`,
    `IDirectDrawSurface::GetDC(ddraw::DeviceContext*)` and
    `CSurface::DDGetDC(ddraw::DeviceContext*)`, DeviceContext being the
    SDK's `HDC__*`), the CEvent/CSemaphore/CMutex/CTimer Creates take a
    `_SECURITY_ATTRIBUTES*`, and resource ids go through the SDK's own
    `MAKEINTRESOURCEA`. Left: GDI handles kept as numbers in the game's
    fields and tables (fonts `Dialog_Font`, pens, bitmaps, cursors:
    retyping the fields and their hooked accessors is ordinary typing work,
    not an idiom), win32_cdaudio_proc's window procedure with number
    parameters.
  - Exception records (`msvc6/exception_record.h`, 2026-12-23):
    `msvc6::ExceptionPointer<T>(parameter)` and
    `msvc6::ExceptionParameterOf(pointer)`. EXCEPTION_RECORD's
    ExceptionInformation is an array of numbers in which a C++ throw passes
    two pointers, the thrown object and its throw info (catch_match,
    crt_support's _CxxThrowException).
  - Places that only the run-time type information gives (`msvc6/rtti.h`,
    2026-12-23), as byte displacements in an object whose class is not
    known: `rtti::CompleteObjectLocatorOf(object)` (the record in the slot
    before the vtable), `rtti::VirtualBaseOffset(object, where)` (through
    the vbtable at `where.pdisp`) and
    `rtti::ConstructionDisplacement(object, cdOffset)` (the vtordisp).
    Used by crt_rtti (dynamic_cast, typeid) and catch_match.
  - `msvc6::WordOverLeftover(leftover, low)` (`msvc6/leftover_register.h`,
    2026-12-23): ByteOverLeftover for a 16-bit result in AX: printf's
    fetch of a wide character argument (0x6254ac), whose EAX still holds
    the advanced argument pointer; AI_TerritoryRadius's distance over the
    world pointer; the agent kinds AI_CreateAgent takes, over `this`.
  - `msvc6::PointerLeftover(leftover)` and `msvc6::LeftoverAs<T>(leftover)`
    (`msvc6/leftover_register.h`, 2026-12-24): a whole register or stack
    slot that still holds a pointer (or, the other way round, a pointer
    variable that starts in a slot holding something else). Two cases:
    functions that return without setting EAX where a caller may read it
    (SetParent, the controls' OnShow, CWin32Handle::Close, the list
    insert 0x60b430, ...), and out arguments whose local shares the slot
    of `this` or of an argument, so that an API that fails without
    writing it leaves that value (DDCreateSurface, DPLConnectApplication,
    GetMessageCount, DSGetStatus, CRegistryKey's GetDword, ...). Also the
    originals' own mix-ups: an unknown race grades the agent's address,
    an unknown column kind stores the column as the cell, a string's
    failed block becomes its capacity.
  - `msvc6::AddressNumber(address)` (`msvc6/leftover_register.h`,
    2026-12-24): the original calculates with an address: is it aligned
    to 4 or 16 bytes (the shading and surface copy loops), is a module's
    address positive as an int (ChecksumModuleCode, DetachModule).
  - Win32 handles that the C runtime hands on as numbers
    (`msvc6/crt_api_idioms.h`, 2026-12-23): `msvc6::CrtHandleNumber(handle)`
    and `msvc6::HandleOfCrtNumber(number)`, for _findfirst / _findnext /
    _findclose, _spawnv's process and _beginthreadex's thread
    (host_crt_files, host_crt_threads).
  - The place of an old iostream's virtual base (`msvc6/host_crt_iostream.h`):
    `old_ios::IosPlace(stream)`, `old_ios::StreamAt(place)` and
    `old_ios::IosOfWhole(stream)`. MSVC passes a stream's destructors the
    address of the `ios` virtual base instead of the object's, and finds
    the base of a complete object at its fixed place.
  - `msvc6::ContextPointer(registerValue)` (`msvc6/exception_record.h`,
    2026-12-23): the memory a register of a CONTEXT (Eip, Esp: numbers)
    points at, for the crash report's code bytes and stack dump
    (thirdparty/exception_report).
  - The place of the CScreenElement virtual base (`game/ui/screen_element_layout.h`,
    2026-12-24), four helpers. MSVC gives the destructor of a class with a
    virtual base, and every function that overrides one of the base's, not
    the object but the place where the base lies in a complete object of
    exactly that class (its end). In an object of a derived class there is no
    element at that place, so it has a type of its own that can't be
    dereferenced, `ElementThis<Object>`. `ui::ElementPlace(object)` gives the
    place, `ui::ObjectFromElement<Object>(self)` the object from it (the first
    line of these functions), `ui::CompleteElement(object)` the element of an
    object known to be complete, where the compiler too takes the place and
    not the vbtable (members destroyed or built one by one), and
    `ui::Vbtable(object)` the vbtable pointer, which the original's functions
    leave in EAX after they looked up the element. C++ has no expression for
    these conversions: a `static_cast` to the virtual base goes through the
    vbtable, one from it doesn't exist.
  - `ExchangeDrawData(slot, next)` (`game/graphics/draw_data_slot.h`,
    2026-12-23): **InterlockedExchange on a slot that holds a pointer.**
    The API declares the slot and both values as LONG. The logic thread
    (PublishDrawData 0x51f0e0) and the draw thread (FetchDrawData
    0x42c780) swap their draw data through one shared pointer with it; the
    helper calls it on the typed slot. Used in those two functions.
  - **`this` at the place of a virtual base** (`game/framework/thread_layout.h`,
    2026-12-23): `framework::ThreadOverridePlace(object)`,
    `QueueOverridePlace(object)`, `ObjectFromThread(self)` and
    `ObjectFromQueue(self)`. MSVC passes an override of a virtual base's
    function not the object but the address where that base lies in a
    complete object of exactly the overriding class. In an object of a
    derived class the base lies elsewhere, so no `static_cast` gives this
    address: it is the object plus a constant. The place has a pointer type
    of its own (`ThreadOverrideThis<Object>`, `QueueOverrideThis<Object>`),
    and these four are the only conversions. `FromSurfacePart<Surface>(part)`
    (`directx_draw.cpp`) is the same for the surface classes, whose deleting
    destructors get their virtual CSurface base. (The ui's ElementPlace /
    ObjectFromElement are the same idiom for CScreenElement.)
  - Ten small ones (2026-12-25), each a single conversion:
    `msvc6::MultibyteText` (`msvc6/crt_api_idioms.h`: the C runtime's
    multibyte functions take `unsigned char*`);
    `MessageAs<Message>` (`game/net/message_bytes.h`: a received network
    packet or DirectPlay system message is a buffer whose first number says
    which struct it is); `ui::MemberCode` / `ui::MemberFunction`
    (`game/ui/functors.h`: a dialog's functor keeps its member function as
    a code address, the original's 12-byte layout); `ui::VtordispOf`
    (`game/ui/screen_element_layout.h`: the displacement in front of a
    virtual base, injected build only); `UnboundedEnd`
    (`msvc6/host_crt_streambuf.cpp`: `(char*)-1`, the old iostream
    library's end of a buffer of unknown size); `PageAddress`
    (`thirdparty/exception_report.cpp`: the exception report walks the
    address space by page number); `DestructorOf`
    (`framework/virtuals.h`), `ReturnThis` (0x5b6c20, which the linker
    folded for several classes), `ThrowObject` / `ThrowPointer` /
    `Crt_CxxThrowException` and `DynamicCast` take an object of any class,
    as `delete`, `throw` and `dynamic_cast` do. `RawAt` (`game/raw.h`) is
    counted here too, as are `AddressBits` and `IsPositiveAddress`
    (`msvc6/leftover_register.h`). `MessageParameterOf` also gives a control's
    address where a handler gets its sender as a number (the race
    buttons, `game_launch_race_button.cpp`).
  - Four for the last casts (2026-12-25):
    - `watcom::SameContainer<As>(container)` (`watcom/same_container.h`):
      a Watcom container as the plain struct of its fields or as the
      library's class. The original's linker folded the functions of equal
      template instances, so a hooked function gets containers of any
      element type and can only take the plain struct; its callers have the
      class. Same bytes (static_asserts beside the classes). Used by the
      `Plain()`, `Virtual()`, `VectorOf`, `DictionaryOf`... of `watcom/`,
      nowhere else.
    - `framework::NumberInPlaceOf<T>(number)`
      (`game/framework/win32_api_idioms.h`): a small number an API takes
      in place of a pointer: DirectInput's DIPROP_BUFFERSIZE ("GUID" 1),
      a window class's background as a system colour + 1.
    - `msvc6::SystemTranslator(translator)` (`msvc6/crt_api_idioms.h`):
      the game's SE translator as `_set_se_translator` takes it (the same
      type, with Windows' name for the record): crt_misc, host_crt_eh.
    - `rtti::TypeInfoOf(descriptor)` (`msvc6/rtti.h`, 64-bit only): a
      class record as `std::type_info`; there the records are the
      compiler's own: catch_match.
  - The mechanism itself (`MECHANISM` in `tools/idiomatic.py`): what
    `S3RE_CALL`, `S3RE_GLOBAL` and `S3RE_VTABLE` expand to
    (`game/call.h`, `global_access.h`, `vtables.h`, `debug_log.h`), storage
    for an object that is built later (`msvc6/virtual_class.h`,
    `virtual_base.h`), the compiler's exception tables
    (`msvc6/exception_data.h`) and the functions the generated
    static-initializer tables run (`msvc6/static_stub*.cpp`: the entries
    are addresses). It goes away with the injected build, or is not game
    code.
- **Uninitialized stack data in general** (user decision 2026-12-04,
  extends the allocator rule above to every case). When the original
  copies, stores, sends or branches on bytes of its own frame it never
  initialized (string allocator bytes, record padding, message bytes,
  a local read on an "impossible" path such as
  CLobbyManager::MoveSelection 0x457330), ours may use a fixed value
  (0 unless a reproducible source as in (a) above exists) and the
  function can still be `verified`, provided: (1) the difference is
  written at the function (comment), in its inventory row's notes and
  in `docs/todo/known-differences.md`; (2) the in-process test and the
  emulator spec mask exactly those bytes (`Spec.ignore_bytes`) or skip
  exactly the cases whose outcome depends on them, and every other
  path is compared; (3) where the value can steer control flow, the
  note says what the original would do with it and why it is
  harmless or unreachable. A difference that can change the simulation
  (world state, commands) is not covered by this rule: reproduce it.
- **Mirrored frames** (r20-part5): where copies take allocator bytes from
  the addresses of the original's locals (Watcom vector insertAt/copies of
  lobby records), a replacement can keep those locals at the original's
  places: `S3RE_FRAME_THUNK` (`game/net/lobby_frames.h`) is a naked entry
  that reserves the original's frame below the return address and passes
  its base to the body; install it with `S3RE_HOOK_NAKED` (a counting
  thunk would add a frame). The uninitialized bytes the original reads
  there are then read from the same places; in-process tests zero the
  stack below first (`test/stack_fill.h`), so both runs see the same bytes.
- **In-process tests in a Release build (2026-12-25):** the optimizer calls
  the original and ours from different stack depths (it pops several calls'
  arguments at once, inlines a test's helper twice), so anything that
  comes from an address of a local differs. `test::RunBothOnSameStack`
  (`test/same_stack.h`) runs both at one stack pointer, over different
  stack contents. Three other traps found then: a stub that records more
  arguments than the call has (`kit::Stubs::DebugLog()` reads as many as
  the format names), comparing EAX of a function without a result, and a
  record argument that overlaps an element of the vector partly. A fourth:
  a helper called between `ZeroStackBelow` and the function leaves its
  frame in the zeroed stack; `test::CallOnZeroedStack` works the arguments
  out first.
- **`call` inside an `__asm` block (2026-12-25).** The compiler sees which
  registers the block's instructions name, not what the called function
  changes: in a Release build it kept constants in xmm1..xmm3 across
  `call pow` in png_gamma.cpp, and our pow (C++ code) changed them, so the
  gamma tables were wrong (32-bit builds only; the game asks for no
  gamma). Shipped code calls from assembly only in `__declspec(naked)`
  functions, which are called like any other function. The emulator can't
  see this: there the original's x87 pow runs, which leaves xmm alone.
- **Test heap for code that allocates** (2026-12-04): use the scene kit
  (`test/scene.h`): it patches operator new / delete (0x61efb9 /
  0x61e4ef) with a bump allocator over a per-run arena, so both runs
  get identical blocks (also for Watcom vectors built in locals).
- **Padding of map effect records** (2026-11-25). The `MapEffect::Make_*`
  functions build a record in an uninitialized 0x4c-byte stack temporary
  and copy all of it, so the five bytes the constructor never writes
  (`pad2a`, `pad3b`, `pad3e`) are stack leftovers, in the original and in
  ours alike. They differ between the original and ours, and also between
  our Debug and Release builds (other frame sizes and inlining leave other
  bytes on the stack): a test can pass in Debug by luck and fail in
  Release. Any in-process test whose cases can add map effects (directly
  or through a callee such as `SpawnArrow`) compares the world with
  `WorldPair::CheckpointIgnoringEffectPadding` (or calls
  `ClearEffectPadding` first); emulator specs list the bytes in
  `ignore_bytes` (`EFFECT_PADDING`). Found by the UpdateSoldier test
  (tower arrows), which failed only in Release.
- **Detours and tiny functions:** a 4-byte body such as `mov eax,[ecx+0Ch];
  ret` can be hooked when nop/int 3 padding follows it (Detours uses the
  padding; 0x601270). A bare `ret` with padding is hookable too (DebugLog
  0x428720, StaticInit_at_589830), and so is a lone 5-byte `jmp rel32`
  (Detours copies it, relocated, into the trampoline: the 1,368 `jmp init`
  entries of the initializer table, stubs-s1, msvc6/static_stub_jumps.cpp),
  so "too short to hook" in a trivial note only means "not hooked yet".
- **Import thunks `jmp dword ptr [slot]` (FF 25):** DetourAttach follows
  such a jump when the slot is in an import table and would hook the DLL's
  function (ole32's CoUninitialize for 0x5b8fb0) instead of S3.EXE's code.
  hooks.cpp patches every hook whose first instruction is `FF 25` itself
  (stubs-s1, "indirect-jump hooks"): the original pointer becomes a copy of
  the 6-byte instruction in executable memory, and a `jmp replacement` goes
  over the first five bytes; UninstallAll restores them.
- **This-adjusting thunks (compiler stubs round s2, 2026-12-09):** the 675
  vtordisp / adjustor / bare-jump thunks (`sub ecx,[ecx-4]; [add|sub
  ecx,IMM;] jmp T`, `add|sub ecx,IMM; jmp T`, `jmp T`; rows
  `Class::vfNN_subXX_thunk`, `VtordispThunk_`, `AdjustorThunk_`,
  `JmpThunk_`) are hooked after all: each body is at least 5 bytes, and
  Detours copies a relative `jmp` into the trampoline with its target
  fixed (it only follows a leading `jmp short` / `jmp [import]`, not
  `E9`). Each replacement is a naked function generated by
  `tools/thunks.py gen` (msvc6/thunks_vtordisp.cpp, thunks_adjustor.cpp;
  macros in msvc6/thunks.h) with the same instructions, ending in `jmp
  dword ptr [pointer to T]`, so a hook on T applies and ECX/EDX, flags,
  the stack and the return address reach T as from the original. The
  in-process test patches T to a recorder for the duration of each
  thunk's cases (the target's own 5 bytes are restored); the emulator
  specs probe T as a callee.
- **Typed catches through the game's own C++ runtime (u1, 2026-12-09):**
  where a replacement must catch the game's MSVC 6.0 exceptions exactly
  as the original (type matching, rethrows, the SE translator, catch
  (...) of Windows exceptions, unwinding order, thrown-object lifetimes),
  it can keep the original's mechanism instead of imitating it with SEH
  filters: a naked function with the original's EBP frame and EH
  registration, our own funcinfo (msvc6 layout, magic 0x19930520; game
  type descriptors, our catch blocks, which run with EBP = the frame and
  return the continuation address) and a frame handler `mov eax,
  funcinfo; jmp __CxxFrameHandler 0x61ec26`. s3re.dll has a SafeSEH
  table, and Windows ignores handlers it doesn't list, so the handler is
  listed with MASM's `.SAFESEH` (an `.asm` file assembled with
  `/safeseh`). Example: Win32::CThread::Execute
  (framework/win32_thread_execute.cpp).
- **Tiny functions that leave registers (fix wip/l3, 2026-12-09):** a
  body that sets only AL or AX (`xor al, al; ret`, `xor ax, ax; ret 4`),
  an empty `ret N`, a `mov`-only constant or a forwarding `jmp` leaves the
  rest of EAX, ECX, EDX and the flags as they were, and original callers
  do pass those bits on (CGroupControl::Tick returns slot 5's EAX, whose
  upper bytes are a vbtable address; the Watcom copy-part functions return
  0 through the empty error hook NoOp 0x59f200). A C++ body behind the
  counting thunk of `S3RE_HOOK` changes them (round s3 did: 9 caller tests
  failed). So such a function is written as a naked copy of the
  original's instructions and registered with `S3RE_HOOK_NAKED`;
  forwarders use the thunk macros of `msvc6/thunks.h`, import thunks a
  naked `jmp dword ptr ds:[slot]`. Their tests (test/raw_call.h
  `CompareTinyFunction`, random EAX/ECX/EDX/flags) and emulator specs
  (`out_registers=("ecx", "edx", "eflags")`, no `eax_mask`) compare all of
  EAX, ECX, EDX and the arithmetic flags. Examples:
  ui/ui_constant_slots.cpp, ai/ai_constant_slots.cpp,
  framework/forwarding_thunks.cpp.

## Floating point: x87 code as `double` (decided 2026-11-24)

The original was compiled for the x87 FPU; our build uses SSE2. Their
results are identical when (a) x87 runs at 53-bit precision, round to
nearest, (b) the operations happen in the same order with the same operand
widths, and (c) float-to-int conversion truncates like the CRT's `_ftol`
0x61fe98. Windows starts threads with x87 at 53 bits / round to nearest
(control word 0x27F); the game never executes `fldcw` itself (every
`fldcw` is in the CRT: `_ftol` switches to truncation and back, and the
math library), and plain DirectDraw doesn't change it (only Direct3D
device creation does).

Rules for a replacement:
- Compute in `double` (`/fp:precise`, no FMA contraction), in the
  original's order of operations; where the original stores a `float`
  (`fstp dword`), round through a `float` variable at the same point.
- Convert to integers by truncation toward zero, as `_ftol` does (a
  `static_cast<int>` of the double, or a helper named after `_ftol`).
- CRT transcendental functions (sin, atan, pow, ...) would need the
  original CRT's results; none are known in the simulation so far: stop
  and ask if one shows up.
- The emulator spec includes inputs near rounding edges (values whose
  product or quotient lands on .5 or on an integer boundary).
- Say in the function's comment that it is x87 code done in `double`.

Confirmed at runtime (b1-part5, 2026-12-06): `CLogicThread::Step` logs
the logic thread's control word (`fnstcw`) at its first step and whenever
it changes ("x87 control word of the logic thread" in s3re.log, also in
`--original` mode). A 300-tick random-map game (`--fast --seed 1234
--random-map 384`) showed 0x027f (53 bits, round to nearest, all
exceptions masked) from tick 0 on, unchanged, both with our hooks and
with `--original`. If a whole-game check ever diverges in x87 code, look
at that log line first; such a function gets inline x87 assembly.

Done this way so far: AI WantedForPopulation, Army::GroupFightingShareAbove.
