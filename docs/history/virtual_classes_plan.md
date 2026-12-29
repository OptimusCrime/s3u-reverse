# Real C++ virtual classes (stage 4, sweeps 9 and 10)

User decision 2026-12-21 (`docs/history/standalone_plan.md`, "virtual classes"):
option (a), our constructors become real C++ constructors and the
compiler makes the vtables, in the original's slot order. The
`self->vtable = vtables::kX` stores and the `Virtual()` views go away
class by class. This file is the design (2026-12-21, design batch vc1),
backed by compile experiments with the project's compiler (VS 2026, x86,
`/O2 /GR /EHsc /std:c++20`), our code and `build/s3.asm`, plus a pilot
(PaintLib's `CDataSource` / `CFileSource`, section "Pilot").

## The pattern, in short

```cpp
// layout header: the class itself, slots in the order of re/classes.json
struct CDataSource {
    S3RE_GAME_HEAP_OPERATORS                       // game's operator new/delete
    CDataSource();                                 // 0x5b03f0
    virtual ~CDataSource() noexcept(false);        // 0x5b0460; slot 0: 0x5b0410
    virtual std::uint8_t* Attach(const char* name, std::uint8_t* data, std::uint32_t size);  // slot 1
    virtual std::uint32_t Close();                 // slot 2
    std::uint8_t* data;                            // 0x04 (packed, offsets asserted)
    ...
};

// .cpp: the bodies are the members; the hooked functions call them
CDataSource::CDataSource() {
    S3RE_ORIGINAL_VTABLE(this, kCDataSource);      // injected build only
    name = nullptr; ...
}
CDataSource* __fastcall CDataSource_Construct(CDataSource* self, void*) { return ::new (self) CDataSource(); }
void __fastcall CDataSource_Destroy(CDataSource* self, void*) { self->CDataSource::~CDataSource(); }
CDataSource* __fastcall CDataSource_DeletingDestructor(CDataSource* self, void*, std::uint32_t flags) {
    self->CDataSource::~CDataSource();
    if ((flags & kDeleteSelf) != 0) GameOperatorDelete(self);
    return self;
}
std::uint32_t __fastcall CDataSource_Close(CDataSource* self, void*) { return self->CDataSource::Close(); }
```

The helpers are in `src/s3re/msvc6/virtual_class.h`. Callers use the
class as C++: `source->Open(name)`, `delete source`, `new X(...)` (see
"Tests and devirtualization" for when a caller keeps the hooked
constructor).

## 1. Construction and destruction

**Placement new in the hooked constructor.** `X_Construct(self, ...)` gets
memory the original or our code allocated and is `return ::new (self)
X(args);`. Measured: MSVC emits no null check for placement new (C++17
makes a null result undefined), no zeroing, no `/GS` cookie for a body
without arrays, nothing else; the `::` is needed because the class's own
`operator new` (below) hides the placement form (error C2660 otherwise).

**Machine-visible stores.** MSVC 6 stores each level's vtable (base
constructor, then the derived one). MSVC 2026 removes the base level's
store when it inlines the base constructor (a dead store: the derived one
overwrites it before anything can read it); in destructors it keeps one
store per level. The only difference is an overwritten intermediate value
that no code can observe (no virtual call happens between the two
stores; a virtual call inside a constructor or destructor is a direct
call to that level's function in both compilers, by the language rule).
In the injected build `S3RE_ORIGINAL_VTABLE` makes the stores the
original's own values (below) and the compiler then drops its own vptr
store entirely (seen in the experiment: only `mov [esi], 0x65c1a4` is
left).

**Exception frames.** A constructor body that calls something that may
throw gets an EH frame that destroys the already-built bases on unwind;
MSVC 6 did the same (C++ semantics), so behaviour follows the original
instead of our current free functions, which skip it. **Destructors are
`noexcept(false)`**: measured, a (default) `noexcept` destructor that
calls a possibly-throwing function gets a terminate frame (an `fs:0`
registration and a `__security_check_cookie` in its handler), which
MSVC 6's destructors don't have and which would turn an exception the
original lets through into `std::terminate`. With `noexcept(false)` a
derived destructor whose body may throw gets the frame that destroys the
base on unwind, and so does MSVC 6's: the original ~CFileSource
(0x5a9bd0, build/s3.asm) registers an `fs:0` frame, sets state 0 around
Close's inlined body and calls ~CDataSource with state -1, exactly the
structure of our pilot's `??1CFileSource` (our free function before had
no frame). Declaring it on the root is
enough (a derived destructor inherits "potentially throwing"), but we
write it on every level for clarity.

**Deleting destructors (slot 0).** `S3RE_GAME_HEAP_OPERATORS` declares a
class-level `operator new` (noexcept, so `new X` keeps MSVC 6's null
check) and `operator delete`, both calling the game's 0x61efb9 / 0x61e4ef
through `msvc6::GameOperatorNew/Delete`. Measured in the pilot's direct
build: slot 0 names the *vector* deleting destructor `??_E`, but with a
class-level `operator delete` and no `operator delete[]` the linker map
gives `??_E` and the scalar `??_G` the same address: the scalar deleting
destructor, as the original: `~X()`, then the class's `operator
delete(this)` (the game's) when bit 0 of the flags is set, EAX = `this`,
`ret 4`. Without the class operator it would call the CRT's sized global
delete: never leave it out. Two differences from MSVC 6's (0x5a9bb0
for CFileSource): `??_G` also tests bit 2 (value 4) and then calls the
CRT's `__global_delete` instead; and it has an EH frame that still frees
the memory when the destructor throws (C++17), where MSVC 6's leaks it.
Both only matter for flags with bit 2 set or a throwing destructor
during `delete`, neither of which the game does. The game passes 0 or 1 (the
`DeleteOwned` / `delete` sites; tests pass random flags only to the hooked
function, which keeps the original's exact logic). The hooked
`X_DeletingDestructor` stays a hand-written function with the original's
flag logic (the injected build's hooks and tests call it), while the
direct build's vtable holds the compiler's `??_G`.

**Abstract classes (added 2026-12-21, batch vc2).** A class with pure
virtual slots (`_purecall` 0x61f061 in the original's vtable, e.g. CBmp's
slots 2-6) is declared with `= 0` there, so the compiler's vtable has
`_purecall` in the same slots. C++ can't build such a class on its own,
so its hooked constructor can't be placement new: it does what the
constructor does to memory in the injected build
(`S3RE_ORIGINAL_VTABLE(self, kX)` and the fields, if any) and returns
`self`. No code of ours calls it (the derived constructors run the base
constructor directly; the original's only caller is a derived
constructor, which is hooked), so in the direct build it is unreachable;
its tests and spec keep checking the injected build's bytes.

**Qualified calls in the hooked functions.** `self->X::~X()` and
`self->X::Method()` call the member directly. A virtual call there would
recurse in the injected build: the object holds the original's vtable,
whose slot is the hooked address of this same function.

## 2. Layout

Measured: with `#pragma pack(push, 1)` a polymorphic class has its vptr
at +0 and the fields follow at +4; `sizeof` and every `offsetof`
`static_assert` hold unchanged (MSVC accepts `offsetof` on these
non-standard-layout classes without a warning at `/W4`). The explicit
`std::uint32_t vtable;` field goes away; what read it becomes C++
(`typeid`, `dynamic_cast`, a virtual) or, in tests and the injected
build only, `msvc6::VtableWord(object)` / `StoreVtableWord`.

The kinds of classes (re/classes.json: 472 classes with vtables; 250
game, 203 Watcom, 16 CRT, 3 STL; 29 game roots):

- **Single-inheritance roots outside CObject** (PaintLib's CBmp /
  CPicDecoder / CDataSource / CTextException, Dirk::CMapFile, the AI's
  BLACK_BOARD_AGENT, Lobby::CLMGeneric (24 message classes), Lobby /
  LobbyClient records, CRequestType, ...): each hierarchy converts on its
  own, top-down (a derived class can only override slots its base
  declares virtual). These go first.
- **Win32::CObject's subtree** (85 classes): see "Migration order".
- **Several vtables, non-virtual multiple inheritance** (68 classes; e.g.
  CWin32Waitable with its CWin32Handle part at +4, the `_sub4` constants
  in vtables.h): MSVC's layout rules for non-virtual bases (declaration
  order, the first polymorphic base shares the vptr) are the same in
  MSVC 6 and MSVC 2026, so declaring the bases in the original's order
  gives the same offsets (assert them: `static_assert(offsetof-of-base)`
  through a `static_cast` of a fake pointer, or a test). Each subobject
  gets its own `S3RE_ORIGINAL_VTABLE(static_cast<Base*>(this), kX_sub4)`.
  The compiler makes the adjustor thunks the original has
  (msvc6/thunks_adjustor.cpp then serves only not-yet-converted classes).
- **Virtual bases** (sweep 10; 78 of 472 classes: 40 under CScreenElement,
  22 exceptions with CTrace, 9 threads/applications, 3 surfaces, 7
  iostreams): design, pilot and batches vb1-vb13 are in
  `docs/history/virtual_bases_plan.md`. Until its batch comes, such a class's
  constructors stay free functions with `StoreVtableWord`.
- **Watcom containers** (203 classes, mostly template instances): the
  lists and their iterators are real C++ class templates since
  2026-12-22; vectors and skip lists are next, split and rules in
  `docs/history/virtual_containers_plan.md`.
- **CRT/STL classes** (exception, type_info, ios/streambuf): leave them as
  they are (they are the runtime's; `platform` or already modelled in
  msvc6/).

## 3. The injected build: option (i), the original's vtable afterwards

Decision: **(i)**. The class code is the same in both builds; in the
injected build (`S3RE_DIRECT_CALLS` off) every constructor and destructor
level begins with `S3RE_ORIGINAL_VTABLE(this, kX)`, which stores S3.EXE's
vtable address (`vtables::kX`, as today) with `msvc6::StoreVtableWord`; in
the direct build the macro is empty and the object keeps the compiler's
vptr.

Why, against the alternatives:

- With the compiler's vtables in the injected build, the original code
  would see our RTTI at vtable[-1]: same x86 format as MSVC 6 (checked
  in the experiment's listing: complete object locator signature 0, base
  class descriptors with attribute 0x40 and an extra trailing hierarchy
  pointer, which moves nothing because the base class array holds
  pointers to the descriptors), but other type descriptor names
  (`.?AUCFileSource@thirdparty@s3re@@` against the original's
  `.?AVCFileSource@@`: our namespaces and `struct`), so the original's
  `dynamic_cast` (it compares descriptors by address, then by name)
  would fail on our objects: a behaviour change. Every in-process test
  and emulator spec that compares the object's bytes would also see
  another vtable word (masking it is loosening a test: not allowed).
- (ii) real classes only in the direct build means two versions of every
  constructor, destructor and member: the injected build, where all our
  evidence comes from, would not test the code the direct build runs.
- With (i), the injected build behaves exactly as today: virtual calls
  from our code go through the original's vtable to the original's slot
  addresses, which are hooked to our functions (the same calls hooks,
  callee stubs and the emulator see now), the original's `dynamic_cast`
  reads the original's RTTI, and the vtable word in memory is the
  original's. The macro is injected-build machinery like `S3RE_CALL`:
  it disappears with the injected build and is not counted by
  `tools/idiomatic.py`.

What it costs:

- **In-process tests** of a derived class's constructor or destructor:
  C++ calls the base class's constructor/destructor directly, not through
  its original address, so a callee stub there sees no call. Such tests
  stop stubbing the base's constructor and destructor and let them run
  for real (the original's run reaches them through their hooks, ours
  directly); where the base destructor frees memory, the test gives it
  valid memory (the pilot: a per-run block as the name). This compares
  more, not less. Other callees (non-virtual members called through
  `S3RE_CALL`) keep their stubs.
- **Emulator specs:** none needed a change in the pilot. A spec runs the
  original's bytes for callees in S3.EXE; our inlined base constructor
  writes the same bytes. A spec that probes a base constructor or
  destructor as a callee (`Spec.callees`) must drop that probe.
- **Tests that plant a fake vtable** (`bmp->vtable = kFakeVtable`) use
  `msvc6::StoreVtableWord(object, ...)`.
- **Unverified hooks:** C++ calls the base constructor and destructor
  directly, even where the base's hook is unverified (not installed by
  default). Rule: a class converts only when its constructors,
  destructors and slot functions are all verified (true for nearly all
  of them today).

## 4. The direct build

- **Vtables:** the compiler's, for converted classes. The generated copies
  (`msvc6/vtable_tables.cpp`, `g_vtable_0x...`) of converted classes are
  then unused there; `tools/vtable_tables.py` should skip them once the
  injected build's `S3RE_VTABLE` constants are their only users (they
  are still needed in the injected build).
- **RTTI and dynamic_cast:** our classes get the compiler's type
  descriptors (their names are ours). To keep `msvc6::DynamicCast`
  (the reimplemented `__RTDynamicCast`, msvc6/crt_rtti.cpp) correct while
  a hierarchy is half converted, each class must have **one** type
  descriptor: when a class converts, `tools/class_data.py` emits
  `&typeid(OurClass)` instead of the copy of its original descriptor, so
  `type_descriptor::kX`, the copied hierarchy descriptors of classes not
  yet converted and the catchable types of thrown objects all point at
  the compiler's. Then the 13 `msvc6::DynamicCast` sites keep working in
  mixed hierarchies, and a site whose classes are all converted becomes
  `dynamic_cast<T*>(p)` (in the injected build it stays
  `msvc6::DynamicCast` with the original's descriptors as long as
  objects carry the original's vtables; a small `S3RE_DYNAMIC_CAST`
  helper can pick per build). The format is compatible (x86 RTTI has not
  changed since MSVC 6), so the reimplemented runtime reads the
  compiler's data.
  **Built 2026-12-21 (batch vc3):** `tools/class_data.py` takes the real
  classes from `tools/idiomatic.py`'s rule and their C++ names from its
  `CPP_CLASSES` table (a real class missing there is an error); a
  descriptor of such a class (`.?AVX@@`, and `.PAVX@@` / `.PBVX@@` as
  `typeid(X*)` / `typeid(const X*)`) is written as
  `reinterpret_cast<std::uintptr_t>(&typeid(X))` in the class data, and a
  `type_descriptor::kX` root's `g_class_0x...` becomes `extern const
  std::type_info* const` (so `S3RE_CLASS_DATA`'s `&g_class_0x...[0]` is
  the type_info's address; constant-initialized, checked in the
  compiler's listing). Checked in the direct build's s3re.exe: throw info
  0x680e88's catchable type, `g_class_0x69a4b0` and the compiler's
  CTextException locator all hold `??_R0?AUCTextException@thirdparty@s3re@@@8`.
  In-process tests: `CrtRtti_CompilerDescriptorsInMixedHierarchy` (the
  original's `__RTDynamicCast` and ours, between a compiler-made base and
  MSVC 6 data of a derived class, both ways, plus a second descriptor of
  the base that matches nothing) and
  `TextException_ThrowWithCompilerDescriptor` (a throw with such data is
  matched by the compiler's descriptor, not by the original's).
- **Type checks by vtable address:** a few game sites
  (lobby_udp_session.cpp compares a vector's vtable) and the tooling
  (lan_start.cpp, lobby_script.cpp, lobby_start.cpp: which dialog is
  open) compare vtable words. When the class converts they use
  `typeid(*p) == typeid(X)` or `dynamic_cast` (in the injected build the
  original's `vtables::kX` comparison stays valid, because objects carry
  the original's vtables).
- **Data relocation and savegames:** the host's data relocation
  (host/data_relocation.cpp) maps S3.EXE data, not objects' vptrs: all
  objects are built at run time by constructors (MSVC 6 never
  constant-initializes an object with a vtable). Savegames: the writer
  (re/file_formats.md, "Verified savegame writer") builds each chunk in a
  buffer field by field or writes record tables as tails; the world's own
  vptr (+0) is not among them. Not checked one by one: objects embedded in
  the world (e.g. the one at +0x14D2BC8 with its own vtable) and any
  record table that might contain one; check that when such a class
  converts (a vptr in a file would differ between the builds).

## 5. Slot order and calling conventions

- Virtual functions are declared in the original's slot order (from
  re/classes.json; the comment on each declaration names its slot and
  address). Both compilers group **overloads** of one name at the first
  overload's position, in reverse declaration order (measured: `F(int)`,
  `F(char*)`, `G()`, `F(double)` give slots `F(double)`, `F(char*)`,
  `F(int)`, `G`); declare overloads accordingly, or better give them
  distinct names unless the original's source had overloads.
- The virtual destructor is slot 0 (the deleting destructor) wherever the
  original has one there.
- **Slots whose original returns nothing but passes EAX on** (added
  2026-12-21, batch vc2): PaintLib's `CBmp::Create` is void and ends with
  a call of slot 4 (`InternalCreate`), so its EAX is the slot's; the
  hooked `CBmp_Create` and its tests (fake vtables) compare that value.
  Such a slot is declared returning `std::uint32_t`, `Create` returns its
  result, and an override whose original leaves an unused value in EAX
  returns 0 (CAnyBmp::InternalCreate; its spec masks EAX). Its hooked
  free function stays `void`.
- **Shared slot functions** (added 2026-12-21): where the original's
  vtable holds a function shared by several classes (CPicDecoder's slot 3
  is the shared `NoOp` 0x59f200; CTextException's slots 1-2 are
  `Folded_GetMember4/8`), the class gets its own member (an empty
  `CPicDecoder::DoDecode`); the injected build keeps the shared original.
- **Hooked functions take the class they belong to** (CAnyBmp_*,
  CPNGDecoder_* take `CAnyBmp*`, `CPNGDecoder*`): their duplicate
  declarations change with them, and the generated callee headers are
  regenerated with the command in their first lines
  (`msvc6/vtable_callees.h`, `msvc6/class_callees.h`; `steps.sh` doesn't).
- Calling convention: virtual members are `__thiscall`, as the original's
  slots; a slot that is not thiscall in the original (none known) would
  need a non-virtual helper.
- **Automatic check: `python tools/vtable_order.py check --strict`** (run it
  after the direct build of every batch that converts a class; `self-test`
  after a change to the tool). For each real class it reads the compiler's
  vtables out of `s3re.exe` / `s3re.map` and compares number and order of the
  slots with re/classes.json, mapped through re/functions.csv: the same
  function ("same"), the inventory's name of the slot's address ("name"), or a
  slot comment naming that address at the declaration ("comment"). Slot 0 is
  `??_E` / `??_G`; `_purecall` must match `_purecall`; classes with several
  vtables are matched by the complete object locator's offset; a slot it
  can't decide is reported as undecided (an error with `--strict`), never as
  right. The self-test gives it wrong tables (a slot more or less, another
  subobject, another class's destructor, exchanged neighbours): all must fail.

## 6. 64-bit

Helps: real classes remove the 32-bit `std::uint32_t vtable` words, the
generated vtable and RTTI copies (msvc6/vtable_tables.cpp,
class_data.cpp, 32-bit data by construction) and the slot views. Neutral:
the packed layouts' `static_assert` offsets are 32-bit facts with or
without virtual classes (pointers grow); they become conditional on a
32-bit build when 64-bit starts. `S3RE_ORIGINAL_VTABLE`,
`VtableWord`/`StoreVtableWord` are injected-build/test helpers and go
with the injected build, which is 32-bit only. Nothing here blocks
64-bit.

## 7. Migration order, batches, counting

Order:

1. **Small roots outside CObject**, one hierarchy per batch or several
   small ones together: PaintLib (pilot done: CDataSource/CFileSource;
   batch vc2 done: CBmp/CAnyBmp, CPicDecoder/CPNGDecoder; batch vc3
   done: the type descriptor rule of section 4 and CTextException), Dirk::CMapFile (batch vc4 done), CRequestType (batch vc5 done), the Lobby /
   LobbyClient records (batch vc6: CPlayer done; CGroup next, Lobby::CMemoryBlock
   with Lobby::CLMGeneric, CPrivateChat after its members, see vc6), the AI's BLACK_BOARD_AGENT (11 subclasses), then
   Lobby::CLMGeneric (24 message classes). About 8-10 batches.
2. **CObject's subtree (85 classes), via an intermediate step** (one
   batch, mechanical): CObject becomes polymorphic, its subtree's vtable
   accesses become `StoreVtableWord` / `VtableWord`, the explicit "not yet
   converted" markers. Done by a script, `tools/typing/cobject_root.py`; see "The CObject batch" below, which also has the split of the subtree for
   parallel agents.
3. **Watcom container templates** (by template base), about 5 batches.
4. **Virtual bases** (sweep 10), batches vb1-vb13 of
   `docs/history/virtual_bases_plan.md`. vb2 (iostreams) must prove the technique
   in the real direct build before the UI batches start.

**Counting: decided 2026-12-21 (user): a separate figure, a sub-goal of stage 4, which doesn't change the "ordinary C++" percentage; rule in `tools/idiomatic.py` (`--virtual`), shown on the "Ordinary C++" tab of `docs/progress.html`.** The proposal was: Recommended: a
separate measure in `tools/idiomatic.py` / `docs/progress.html`, "virtual
classes": classes of re/classes.json whose vtable our code makes
(compiler) against those whose vtable word our code stores
(`self->vtable = vtables::kX`, `StoreVtableWord` outside tests) or reads
through a `Virtual()` view; per function, the vtable store and the view
cast stay uncounted as today. Alternative: count each vtable store and
each `Virtual()` view as an unclean finding in the existing measure:
honest, but the "clean" percentage drops by several points at once
(706 stores in our code today), without any code change.

## Tests and devirtualization

- The compiler may call a virtual function directly when it knows the
  object's dynamic type (a local object, `new X` followed by a call in the
  same function, a `final` class; measured: `CFileSource s; s.Open()` is
  a direct call). Behaviour is the same, but in the injected build such a
  call skips the hook and a test's fake vtable. So: no `final` on these
  classes while the injected build exists, and a caller whose test plants
  a fake vtable keeps constructing through the hooked constructor
  (`S3RE_CALL(kXConstruct, X_Construct)(block)`, as paintlib_decode.cpp's
  `NewFileSource` does) instead of `new X`.
- Local objects whose original constructs and destroys them explicitly
  (our code calls `X_Construct` / `X_Destroy`) become C++ locals only
  where the original's order matches C++'s scope rules (it does for
  MSVC 6-compiled C++, but our functions using `__try` can't hold C++
  objects with destructors: C2712).

- **Tests that use the class as plain data** (a local or member of the
  class type filled with `rng.Fill`, copied by assignment, compared with
  `memcmp`) now run the real constructor and destructor on random bytes:
  in the pilot Paintlib2Callbacks_MatchOriginal's `CFileSource` locals
  ran ~CFileSource over random handles and names and the test process
  died of a stack overflow (0xC00000FD). Such tests hold the object's
  bytes instead: `msvc6::ObjectBytes<X>` (msvc6/virtual_class.h, since
  batch vc2; it was `SourceBytes` in paintlib2.cpp), an aligned byte
  array of `sizeof(X)` with `get()` / `->`; a fake vtable goes in with
  `msvc6::StoreVtableWord(object.get(), ...)`, a copy with `memcpy`. Find
  them with `grep` for `X name{}` / `X name;` / `X name = ` and for
  struct members of type `X` in the class's tests before a batch's first
  test run. An abstract class can't be such a member at all (compile
  error), which finds the rest.
- **Game code that builds and destroys an object explicitly** with
  hand-mirrored unwinding (the lobby banner's `Frame`: the original's
  CAnyBmp / CPNGDecoder locals, constructed and destroyed through their
  hooked functions in `__try` / `__finally`) holds `msvc6::ObjectBytes<X>`
  too, until that function's frame can be written with C++ locals.
- **A base destructor with side effects outside the object** now runs for
  real in a derived destructor's test (~CPicDecoder frees PaintLib's
  trace file name, a global): the test gives each run its own block there
  and compares whether it was cleared (paintlib2.cpp), instead of freeing
  whatever the global held.

## Pilot: PaintLib's CDataSource and CFileSource

See the commit of batch vc1 for the evidence. What changed:
`paintlib_layout.h` declares both as real classes (slots checked against
re/classes.json: CDataSource 0x65c608 = deleting destructor 0x5b0410,
Attach 0x5b04a0, Close 0x5b0500; CFileSource 0x65c1a4 = 0x5a9bb0,
0x5b04a0, Close 0x5a9de0, Open 0x5a9c60); their bodies are members in
paintlib.cpp / paintlib2.cpp, the hooked functions call them; `FileSourceVirtuals`
and the `Virtual()` view are gone; paintlib_decode.cpp calls
`created->Open(...)`, `created->Close()` and `delete source`.
`CDataSource::Release` was renamed `CDataSource::Close` (it is slot 2,
which CFileSource::Close overrides; PaintLib's name). The CFileSource
tests no longer stub CDataSource's constructor and destructor (section
3). Results: see "Pilot evidence" below.

## Pilot evidence (batch vc1, 2026-12-21)

- Builds: debug and direct-release rc=0, no new warnings; `inventory.py
  check` 0 errors.
- `code_diff.py --list 500` against the clean tree: 8 hooked functions
  with other machine code, all of the two classes (CDataSource_Construct
  / _Destroy / _DeletingDestructor, CFileSource_Construct / _Destroy /
  _DeletingDestructor / _Close / _Open: now calls of the members, or the
  members inlined), new: the members, `??_E`/`??_G` (one address), the
  rename CDataSource_Release -> CDataSource_Close. Nothing outside
  paintlib.cpp / paintlib2.cpp. `select_checks.py`: lobbygame (2 checks
  call something changed).
- In the direct build CFileSource_Construct is `call ??0CDataSource`
  (which stores CDataSource's vptr), then the CFileSource vptr store and
  the two fields: the original's sequence. `??1CFileSource` has the
  original's EH frame (section 1).
- In-process (`ctp.sh`): first run, Paintlib2Callbacks_MatchOriginal died
  with a stack overflow (a test using CFileSource as plain data, see
  "Tests and devirtualization"); after the fix 17 tests run, 17 passed
  (wanted 16: Paintlib, Paintlib2, Paintlib2Callbacks, PaintlibDoDecode,
  PaintlibMakeBmpFromFile, PaintLibMakeBmp, LobbyLoadBanner,
  VtableTables; each MatchOriginal and its wrong-implementation check).
- Emulator: `--changed` 6 specs (CDataSource_Close, CTextException_Construct,
  CFileSource_Construct / _Destroy / _DeletingDestructor / _Open), 0
  mismatches, all blocks covered; by name, full 2000 cases:
  CDataSource_Construct / _Destroy / _DeletingDestructor / _Attach /
  _Close, CFileSource_Close, CPNGDecoder_ReadData and
  CPicDecoder_MakeBmpFromFile (1803 valid cases; its `delete source` and
  `created->Open()` calls), 0 mismatches, all blocks covered. No
  spec needed a change (only CDataSource_Release's name).
- Measure (`idiomatic.py`, hand-written): 83.76 % -> 83.79 % (10124 ->
  10134 functions: the members; 8480 -> 8491 clean, casts 2024 -> 2022,
  called 142 -> 141); thirdparty 256/281 -> 265/289.

## Batch vc2 evidence (2026-12-21): CBmp / CAnyBmp, CPicDecoder / CPNGDecoder

- Builds rc=0, no warnings; `inventory.py check` 0 errors. Slots from
  re/classes.json (CBmp 0x65c124: 0x5a4cf0, Create 0x5a4d20, 5 x
  `_purecall`; CAnyBmp 0x65c0dc: 0x5a43c0, Create, 0x5a4460, 0x5a44a0,
  0x5a44b0, 0x5a4570, 0x5a4520; CPicDecoder 0x65c110: 0x5a4990, 0x5a4a00,
  0x5a4ba0, NoOp 0x59f200; CPNGDecoder 0x65c0fc: 0x5a45e0, 0x5a4a00,
  0x5a4ba0, 0x5a4680).
- `select_checks.py`: 12 functions really changed (the hooked
  constructors/destructors of CAnyBmp, CBmp, CPNGDecoder, DoDecode,
  MakeBmpFromFile, MakeBmp: now calls of the members; the lobby banner's
  frame), 23 only moved, 17 new (the members, `??_E`); checks lobby,
  lobbygame. CAnyBmp_Construct in the direct build now has an EH frame
  that runs ~CBmp when initLocals throws, as the original's SEH frame.
- In-process (`ctp.sh`): 15 run, 15 passed (wanted 14); VtableTables 2/2.
- Emulator: `--changed` 9 specs, 0 mismatches, all covered; by name with
  `--full`, 14 specs of the touched hooks (CBmp_*, CPicDecoder_*,
  CAnyBmp_*), 0 mismatches, all covered. No spec needed a change.

## Batch vc3 (2026-12-21): the type descriptor rule, CTextException

- The rule of section 4 is built (see there).
- **Thrown classes (added 2026-12-21).** The original throws CTextException
  by value: `throw CTextException(code, text)` builds the object in the
  throwing frame and `_CxxThrowException` (0x61f027) throws it with throw
  info 0x680e88; the runtime destroys it through the throw info after the
  catch block. Our throw sites keep `msvc6::ThrowObject` with the
  original's throw info and hold the object as
  `msvc6::ObjectBytes<CTextException>`, built by the hooked constructor: a
  C++ local would also be destroyed by the unwinding (a double free), and
  our compiler's `throw` would use its own throw info, whose descriptor
  (`.?AUCTextException@thirdparty@s3re@@`) S3.EXE's catch clauses (by
  address, then by name) don't match in the injected build. The lobby
  banner's catch object (`CaughtText::copy`) is ObjectBytes too.
- **Shared slot functions as members:** CTextException's slots 1-2
  (Folded_GetMember4 0x618250 and 0x451100) are `GetCode` / `GetText`; the
  copy constructor calls them virtually, as the original.
- **Counting fix:** `tools/idiomatic.py --virtual` counted a
  `throw_info::kX` or `type_descriptor::kX` constant as a site of the vtable
  constant `vtables::kX` of the same name (CTextException had 5 such
  "sites" and could never become real). These are now ignored: the sites
  dropped from 1601 to 1434 without a code change in them.
- Direct build: CPNGDecoder_ReadData now has a /GS cookie (the ObjectBytes
  byte array; no behaviour change) and the compiler's CTextException
  vtable in the inlined constructor; NoteTextException / the banner's
  CopyTextException read `type_descriptor::kCTextException` from its
  (constant-initialized) pointer instead of an immediate.
- Evidence: builds rc=0, no new warnings; `inventory.py check` 0 errors;
  `code_diff.py`: 10 changed (2 really: CPNGDecoder_ReadData,
  NoteTextException; the rest moved), 4 new (`??_E`, GetCode, GetText, the
  dynamic initializer of `type_descriptor::kCTextException`);
  `select_checks.py`: lobby, lobbygame. In-process (`ctp.sh`): 20 run, 20
  passed (wanted 19); by name PaintlibRaiseError, VtableTables,
  FoldedGetters: 5/5. Emulator `--changed`: CTextException_CopyConstruct,
  CPNGDecoder_ReadData, 0 mismatches, all covered; by name with `--full`:
  CTextException_Construct / _Destroy / _DeletingDestructor,
  CPicDecoder_raiseError, CPNGDecoder_DoDecode, CPicDecoder_MakeBmpFromFile
  (1803 valid cases), 0 mismatches, all covered. No spec needed a change.
- Measure: virtual classes 6 -> 7 of 470; ordinary C++ 83.82 % -> 83.83 % (unrounded 83.819 -> 83.826)
  (8511 -> 8515 of 10154 -> 10158).

## Batch vc4 (2026-12-21): Dirk::CMapFile

- CMapFile (vtable 0x658770, one slot: the deleting destructor 0x4a5b20)
  has `explicit CMapFile(std::uint32_t rethrow)` (0x4a5a70) and `virtual
  ~CMapFile() noexcept(false)` (0x4a5b50) as members (map_file_io.cpp);
  `CMapFile_Construct` is placement new, `CMapFile_Destruct` the qualified
  destructor; its `Virtual()` view (`DestructorVirtuals`) is gone. The
  hooked deleting destructor stays the generic one in
  msvc6/deleting_destructors.cpp (it calls the hooked destructor through
  `S3RE_CALL`, the original's flag logic), as section 1 says.
- **Members with their own vtables stay plain data (added 2026-12-21).**
  The two Watcom dictionaries (`SkipListDict`, vtable words for
  WCValSkipListDict / WCSkipListBase / WCExcept) and the stream's
  `Win32::CFile` (`CWin32Handle`, CObject's subtree) are members without
  constructors or destructors: the CMapFile constructor and destructor
  bodies keep storing those members' vtable words, which count as sites of
  *their* classes, not of CMapFile. A member that is itself a real class
  would be constructed and destroyed by C++ around the body, so such
  members convert only together with (or after) their own class.
- **Known difference, unchanged (added 2026-12-21).** The original's
  constructor and destructor have EH frames (fs:0, states 3/4/...) that
  destroy the already-built members (stream, path, dictionaries) when
  something throws in between (e.g. Close in the destructor). Ours had no
  such frame before and has none now, because the members are plain data;
  the frames come by themselves once the members are real classes with
  destructors. Only matters for a throwing Close / dictionary constructor.
- **The constructor argument in a member's allocator byte** (the path's
  `allocator` = the low byte of `rethrow`, the argument's stack slot,
  docs/reimplementation_notes.md) is an ordinary assignment in the
  constructor body: nothing special for real classes.
- **Deleting through slot 0 (added 2026-12-21).** `DeleteOwned`
  (ui/dialog_destruction.h) is `delete object` for a polymorphic class
  (`if constexpr (std::is_polymorphic_v<Object>)`) and the view's slot 0
  otherwise, so it follows each class's conversion without edits; the
  `framework::DestructorOf(p).DeletingDestructor(1)` sites of a converted
  class become `delete p;` (the null check included). Both compile to the
  same machine code as before (code_diff: unchanged), and tests that plant
  a fake vtable keep working (a virtual call through the object's word).
- **Callers keep the hooked constructor and destructor** (`file->Construct(0)`,
  `file->Destruct()`, `S3RE_CALL` members): the stack objects of
  CLogicThread_SaveGame, ReadSaveSlotInfo, the save list and the map list
  are built and destroyed explicitly inside hand-mirrored `__try` frames
  and are now `msvc6::ObjectBytes<CMapFile>`; the heap ones are allocated
  with the game's or the CRT's operator new through `S3RE_CALL` (test
  stubs). Turning them into `new CMapFile(0)` / C++ locals is left for
  stage 4's later sweeps (each needs its frame checked against the
  original's EH states).
- Evidence: builds rc=0, no new warnings (no C4717); `inventory.py check`
  0 errors. `code_diff.py`: 2 changed (CMapFile_Construct / _Destruct, now
  the members inlined), 2 new (`??1CMapFile`, `??_E`); nothing else
  changed (DeleteOwned, GameSettings_DeleteMapFile / _Reset, the
  ObjectBytes locals compile as before). `select_checks.py`: save.
  In-process (`ctp.sh`): 154 run, 154 passed (wanted 153); by name
  DeletingDestructors, CrtRtti, VtableTables: 7/7. Emulator `--changed`:
  CMapFile_Construct, CMapFile_Destruct, 0 mismatches, all covered; by name
  with `--full`: the same two, ScalarDeletingDestructor_4a5b20,
  GameSettings_DeleteMapFile, 0 mismatches, all covered. No spec needed a
  change.
- Measure: virtual classes 7 -> 8 of 470; ordinary C++ 83.826 % -> 83.829 %
  (8515/10158 -> 8517/10160); views 520 -> 518 calls of 40 -> 39 functions.

## Batch vc5 (2026-12-21): CRequestType

- CRequestType (Dirk\nethelp.cpp; vtable 0x658570, one slot: the deleting
  destructor 0x49d790) has its two constructors (0x49d760 with a packet,
  0x49d7b0 a key without one) and `virtual ~CRequestType() noexcept(false)`
  (0x49d7d0) as members (net_help_types.cpp); the hooked constructors are
  placement new, the hooked destructor the qualified one. The three
  `framework::DestructorOf(request).DeletingDestructor(1)` sites of the
  network thread (announce, destroy, execute-to) are `delete request` (same
  machine code: code_diff shows no change there).
- **A hooked deleting destructor whose tests watch the destructor call
  (added 2026-12-21).** First try: `CRequestType_ScalarDeletingDestructor`
  with the qualified `self->CRequestType::~CRequestType()`, as the plan's
  pattern says. The compiler inlines it, so the destructor is no longer a
  call: the emulator spec (`callees={0x49d7d0: net_probe()}`) saw the
  packet's operator delete that the original makes inside the probed
  callee, and the in-process test NetHelpTypes_MatchOriginal failed
  (`a.calls == b.calls`, "CRequestType deleting"). Both are right: the
  original's deleting destructor *calls* ~CRequestType. Fix: the hooked
  deleting destructor calls the destructor through its S3.EXE address
  (`self->Destroy()`, the generated `S3RE_CALL` member, hooked to
  CRequestType_Destroy), as msvc6/deleting_destructors.cpp does for
  CMapFile; no recursion (the destructor hook is the qualified destructor).
  Rule: where a spec or test probes the class's own destructor as a callee
  of the deleting destructor, keep that call (dropping the probe would
  compare less); section 1's qualified call is for the other cases.
- Evidence: builds rc=0, no new warnings (no C4717); `inventory.py check` 0
  errors. `code_diff.py` (against the reference before vc4): CRequestType_
  Construct / _ConstructKey really changed (the vtable word is now stored
  first, then the fields; same final bytes), _Destroy / _ScalarDeleting
  Destructor only moved, new `??_E`. `select_checks.py`: lan (and save
  from vc4). In-process (`ctp.sh` since vc4): 42 run, 42 passed (wanted
  41; the first run had the failure above); by name DeletingDestructors,
  CrtRtti, VtableTables, NetThreadDestroy 9/9. Emulator: `--changed`
  first run CRequestType_Construct / _ConstructKey ok and the
  ScalarDeletingDestructor mismatch above; after the fix by name with
  `--full`: CRequestType_Construct, _ConstructKey, _Destroy,
  _ScalarDeletingDestructor, 0 mismatches, all covered. No spec changed.
- Measure: virtual classes 8 -> 9 of 470; ordinary C++ 83.829 % -> 83.834 %
  (8517/10160 -> 8520/10163); views 518 -> 514 calls.

## Batch vc6 (2026-12-21): LobbyClient::CPlayer

- CPlayer (vtable 0x65d230, one slot: the deleting destructor 0x5d9ea0) has
  its four constructors (0x5d9e20, 0x5d9ec0 with an id, 0x5d9f40 from its
  fields, 0x5da0a0 the copy) and `virtual ~CPlayer() noexcept(false)`
  (0x5da200) as members (lobby_client_objects.cpp,
  lobby_player_records.cpp). The hooked deleting destructor stays the
  generic one (msvc6/deleting_destructors.cpp: the destructor through its
  S3.EXE address, as CMapFile's).
- **Where the original stores the vtable matters when a constructor throws
  (added 2026-12-21).** A C++ constructor stores the vptr before its body;
  MSVC 6's CPlayer and CGroup constructors store it late (CPlayer: last;
  CGroup(): before its final Clear, CGroup(full): before the data block,
  CGroup(copy): last). The in-process tests throw from callees in the
  middle (LobbyPlayerRecords: "CPlayer_ConstructFull case 11 (throw at 1)",
  LobbyGroup: "CGroup_Construct case 4 (throw at 2)"): the original leaves
  the old word at +0, ours had the vtable there (+0x40 in the test's
  buffer: 0x30 / 0x38, the low bytes of 0x65d230 / 0x65d238). vc5's
  CRequestType has the same order change, but nothing between its stores
  can throw. Fix for constructors whose original stores the vtable after
  its last call that can throw: the hooked constructor runs the placement
  new through `msvc6::ConstructKeepingVtableWordOnThrow` (msvc6/
  virtual_class.h; injected build only), which puts the old word back when
  the constructor throws. A constructor whose original stores it earlier
  (CGroup() and CGroup(full)) needs the word kept only for throws before
  that point: not built yet (see CGroup below).
- **The by-value argument of a hooked constructor (added 2026-12-21).**
  CPlayer(id, clan, name, text, CSocketAddress address, unk50) copies from
  its by-value address and destroys it afterwards in the argument's own
  stack slot. The hooked function keeps the original's signature, finds the
  slot (`_AddressOfReturnAddress`) and passes the member constructor a
  pointer to it; it destroys the parameter after the placement new, as the
  original after its body. The member constructor's signature is ours.
- **A class that is a member of a class not yet converted (added
  2026-12-21).** Such a member would give its container an implicit
  constructor and destructor (C++ would build and destroy it), so it is
  `msvc6::ObjectBytes<X>` until the container converts: CPrivateChat's
  partner (+0x120). Its accesses become `->` and `.get()`; the bytes and the
  container's layout are unchanged, and the container stays trivially
  constructible (the `lobby::PrivateChat` locals of lobby_add_group.cpp and
  lobby_chat_received.cpp are untouched). The original's CPlayer locals
  built and destroyed through the hooked functions (20 locals and 3 frame
  struct members) are ObjectBytes too, with the same `{}` (zeroed) or no
  initializer as before. A small script did the renaming; every slip is a
  compile error (ObjectBytes has no fields and doesn't convert to `X*`;
  a `const X&` parameter needs `*object.get()`).
- **Copy assignment is deleted (added 2026-12-21)** on classes whose
  original operator= is a hooked function (CPlayer's 0x5da500): the
  implicit one of a polymorphic class doesn't copy the vptr, so a struct
  assignment that used to copy the vtable word would change silently; with
  `= delete` the compiler lists such sites (there were none).
- Evidence: builds rc=0, no new warnings (no C4717); `inventory.py check` 0
  errors. `code_diff.py`: 13 changed, 8 really (CPlayer_Construct /
  _ConstructWithId / _ConstructFull / _Copy / _Destroy and BuildPlayer: the
  members; OnGroupMessage (lobby_chat_received.cpp) and AddPlayer
  (lobby_group_players.cpp), whose CPlayer locals are ObjectBytes: other
  inlining and frame layout, an EH frame in OnGroupMessage, a 16-byte
  aligned frame in AddPlayer), 5 only moved, 5 new (the members, `??_E`).
  `select_checks.py`: lobby, lobbypatch, lobbygame. In-process (`ctp.sh`):
  229 run, 229 passed (wanted 226). Emulator: `--changed` CPlayer_Construct /
  _ConstructWithId / _ConstructFull / _Copy, 0 mismatches, all covered; by
  name with `--full`: those four, CPlayer_Destroy and
  ScalarDeletingDestructor_5d9ea0, 0 mismatches, all covered. No spec
  changed. OnGroupMessage and AddPlayer have no spec of their own (inner
  helpers); their in-process tests passed.
- Measure: virtual classes 9 -> 10 of 470; ordinary C++ 83.834 % -> 83.846 %
  (8520/10163 -> 8528/10171).
- **CGroup left out (2026-12-21), for the next batch.** Converted the same
  way (41 locals and frame members, CLobbyManager's twelve groups,
  MenuSharedData's lobby_group, CPrivateChat's group as ObjectBytes; a
  pointer to member `&CLobbyManager::group13c` gets the ObjectBytes type;
  `(local.Elements() + b)->Virtual().DeletingDestructor(0)` in
  lobby_manager_members.cpp becomes `->~Group()`), it built and its
  emulator specs passed (15 specs, `--changed`), but two in-process tests
  failed: LobbyGroup_MatchOriginal (the vtable word after a throw in
  CGroup(), above) and LobbyChatReceived_MatchOriginal ("chat handler case
  10": the original throws, ours doesn't; the logs part after a CGroup()
  that allocates 0x348/0xb18/0x28/0xf0, i.e. our run builds a group where
  the original allocates 0x21 bytes and throws). The second is not
  explained yet, so CGroup was taken out. Next: the conditional
  keep-the-word for CGroup() / CGroup(full) (keep it only for throws before
  the original's store: e.g. the constructor's own unwind state, which
  already tells whether the throw came from BuildGroup or from Clear), then
  rerun LobbyChatReceived and read case 10.
- **Lobby::CMemoryBlock left out (2026-12-21).** It is a member of
  Lobby::CLMGeneric (+4), CLMMessageBlock (+4) and CGroup (+0xf0): 133
  value uses of those containers and about 150 accesses `x.block.field`
  would become ObjectBytes accesses, only to be undone when CLMGeneric
  converts. Convert it together with Lobby::CLMGeneric (the 24 message
  classes), where its containers become real classes too.
- **CPrivateChat not yet (2026-12-21).** Its constructors build CGroup and
  CPlayer explicitly at +4 / +0x120 through their S3.EXE addresses, with
  the original's EH states, and specs probe those constructors as callees;
  as a real class C++ would construct the members itself (direct calls, the
  probes see nothing). It needs CGroup first and its own batch.

## The CObject batch (2026-12-22)

`tools/typing/cobject_root.py --write` makes `Win32::CObject` a real C++
virtual class while the classes below it still store their vtables
themselves. What MSVC 14.50 does with such half-converted classes (measured
with small programs, x86, /O2, packed to 1):

| Case | Result | Rule |
|---|---|---|
| `sizeof`, `offsetof`, nested `offsetof`, a CObject part at +4, CGameData (0x153A128 bytes) | unchanged; the vptr takes the place of the `vtable` word | the `static_assert`s stay |
| `T t;` / `T t{}` for a T of the subtree | **runs CObject's constructor and destructor**, with an unwind frame; compiles silently | `msvc6::ObjectBytes<T>` |
| a struct that holds a T (CWaitable, or a test's struct) | the same, implicitly | ObjectBytes for the member of a struct our code creates; members in the layout headers stay as they are |
| `T{x, y}` (value list) | error C2440: no longer an aggregate | the compiler finds it |
| `*a = *b` | would compile and **leave out the vtable word** | CObject's copy assignment is deleted: compile error; `msvc6::BytesOf(*b)` copies the bytes |
| a union with a T | error C2280 | none exist |
| `delete p` | calls slot 0 through the object's word, as the `Virtual()` views did | nothing to do |

So the only silent danger is an object that C++ creates by value. The proof
that none is left is `cobject_root.py --audit`: it compiles every file (with
and without tests) in a copy of the sources where CObject's constructors are
deleted; only the four files that construct a CObject on purpose may fail.

- **ObjectBytes is wrong for a type with construction of its own.** A test's
  struct derived from another test struct with a constructor became
  ObjectBytes in the first run; four SurfaceCopy tests crashed on the fake
  vtable that was no longer set. The script now leaves such structs alone
  (only their game members become ObjectBytes) and prints `LOOK ... no longer
  runs C++ construction` if a declaration it changes drops a constructor or a
  member initializer.
- **CObject must not be named by our code any more** (`vtables::kCObject`):
  the exceptions' inlined copies of its copy constructor are placement copies
  (`::new (static_cast<CObject*>(x)) CObject(source)`). Otherwise the direct
  build has two CObject type descriptors and `idiomatic.py --virtual` doesn't
  count it as real.
- `CMapFileStream::file` is ObjectBytes until CFile is real: CMapFile already
  has C++ constructors, which would build the member themselves.
- Converting a class X of the subtree: declare its constructor, destructor
  and slots, remove the `StoreVtableWord(..., kX)` calls, and change
  `ObjectBytes<X>` back to `X` only where C++'s construction is what the
  original does there. The classes below X are then in the same half-converted
  state as X was; `--audit` still works for them.

### Splitting the subtree among agents

First CWaitable (a root of its own, with its own `vtable` field and a
CWin32Handle at +4) -> CWin32Handle -> CWin32Waitable, CException ->
CRunTimeError, CSimpleSurface -> CSurface and CDirectDraw: everything else
derives from these, and three of them are in win32_classes.cpp. One agent
converts CWin32Handle, CWaitable, CWin32Waitable and CThread as the first
batch of A before the threads in logic/, net/ and ui/ start, and before D's
CDirectInputDevice (a CWin32Waitable at +4) and local players (at +0x2c). The areas then
don't share a `.cpp` file, except as noted:

| | Classes | Files (`game/`) |
|---|---|---|
| A handles, waitables, threads | CWin32Handle, CFile, CFileMapping, CWaitable, CWin32Waitable, CEvent, CMutex, CSemaphore, CTimer, the waitable bags, CEventQueue, CThread, CGameThread, CGameDrawThread; then CLogicThread, CNetThreadBase, CNetThread, CNetBounceThread, Menus::CNetThread, CDrawThread | framework/win32_classes.cpp, win32_thread_*.cpp, framework_helpers.cpp, framework_small.cpp, win32_timer.cpp, win32_mapping.cpp, waitable_bag.h, directx_draw_thread.cpp, logic/message_queue_lifetime.cpp, logic_thread_ctor/dtor.cpp, net/net_thread_*.cpp, net_bounce_thread.cpp, net_session_small.cpp, menu_net_thread.cpp, graphics/draw_thread_steps.cpp |
| B exceptions | CException, CRunTimeError, CProgrammingError and the classes below them | framework/win32_exceptions.cpp, win32_errors.cpp, win32_describe.cpp, win32_throwers.cpp, win32_exception_copies.cpp, win32_structured_exception.cpp, win32_thread_execute.cpp, directx_sound_files.cpp, logic/event_queue_overflow.cpp, net/lobby_socket_error.cpp, lobby_player_records.cpp |
| C surfaces, drawers | CSimpleSurface, CSurface, COffscreenSurface, COverlaySurface, CLandscapeSurface, CMouseSurface, CDirectDraw, CGameDrawer, CDrawer, Menus::priv::CDrawer | framework/directx_draw.cpp, directx_drawer_*.cpp, graphics/directx_surface.cpp, drawer_lifetime.cpp, mouse_surface.cpp, ui/menu_thread_members.cpp |
| D windows, input, players | CMessageQueue, CWindowBase ... CSiedlerMainWindow, CDirectInputErrorHandler, CDirectInputDevice, CDIMouse, CLocalPlayer, CGameLocalPlayer | framework/win32_windows.cpp, win32_app_members.cpp, main_window*.cpp, directx_input.cpp, directx_play_players.cpp, directx_netsession_game.cpp |
| E classes directly below CObject | CGameData, CComputerPlayer, CGraphicsData, CTextSurface, CEventFile, Lobby::CLobbyProtocol, LobbyClient::CLobbyClient | world/game_data_ctor.cpp, world_object.cpp, ai/ai_computer_player*.cpp, graphics/gfx_loader.cpp, text_surface.cpp, net/net_help_types.cpp, protocol_lifetime.cpp, lobby_client_construct.cpp, lobby_client_destroy.cpp |

- Shared `.cpp` files: win32_classes.cpp (A; the surfaces' two functions and
  the window's and message queue's belong to C and D), win32_app_members.cpp
  (D; CMutex and CSemaphore belong to A), directx_input.cpp (D; three
  exception classes belong to B). Cheapest: move those functions to their
  area's files first, in one commit on main. Shared headers: object.h (nobody
  edits it), thread_layout.h (A), framework_layout.h (B and C, different
  structs), vtables.h (nobody).
- Virtual bases, not in this round (sweep 10): the exceptions have a virtual
  base too (`vbase` at +4), so **B starts only after the virtual-base
  experiment**. The same holds for CPrimarySurface, CFlipSurface and
  CPrimaryFlipSurface (leave them out of C), and for CMessagedThread,
  CHelperThread, CFTPThread, CApplication ... CConsoleThread and
  Menus::CDrawThread. Until then four areas can run in parallel; E is the
  smallest and can start at once.

## Findings of the parallel round (2026-12-22)

- **Hidden constructors after a merge.** A class that gets a constructor
  on one branch makes every plain local or member of it on another branch
  run C++ construction, without a text conflict or a warning
  (`lobby::Group` in CLogicThread::OnStart; only the emulator saw it).
  After each merge run `python tools/ctor_refs.py`: only files that build
  or destroy the class may be listed. It knows templates since 2026-12-22.
- **Numbers that became pointers.** `iterator->current - 0x10` scales once
  `current` is a pointer, again without a conflict. After a merge, search
  for arithmetic on the fields the other branch typed.
- **Base classes move to offset 0.** MSVC puts the first base class that
  has a vtable in front of the bases without one, whatever the declaration
  order. `struct Complete : Plain, Vtordisp, CMessageQueue` changed its
  layout without a warning when CObject became virtual; its size stayed the
  same, and the compiler and `cobject_root.py --audit` accepted it (4
  in-process tests and 14 specs didn't). Before converting a class, search
  for structs that list it after another base; hold it there as
  `msvc6::ObjectBytes<X>` and assert its **offset**, not only the size.
  `CompleteThreadObject` (thread_layout.h) needs this when CThread is
  converted; its asserts will say so.
- **Vtable words in templates**: `cobject_root.py` can't see `bag->vtable`
  on a template parameter; the audit reports it (win32_app_destructors.cpp).
- **Shared base destructors** that stay out of line (`~WCIsvListBase`
  0x60b5a0) are called from the last level that has an original vtable.
  Test stubs of them must leave what the real function leaves (WCExcept's
  vtable) and keep the caller's vtable visible
  (`watcom/slist_test_stubs.h`, `LIST_BASE_DESTROY` in specs/common.py).
- **`ObjectBytes<T>` members** keep a plain struct trivially
  constructible, destructible and copyable, and run nothing.
- **Pointers to members** (`ui/functors.h`, measured with MSVC 2026 x86):
  12 bytes {code, this delta, vbtable offset} for a class with a virtual
  base, called as 0x44cd00 does; 4 bytes for a class without one, where
  `__virtual_inheritance` is error C2292; the `pointers_to_members` pragma
  gives another layout (16 bytes) and can't be switched back in a file. So
  `ui::MemberPointer` spells out the 12 bytes until the dialogs have real
  virtual bases.
- **`tools/declare_callees.py`** can't resolve a `using` alias of a
  template: write the type out in a hooked function's signature.
- **`dialog->Element()` after Destroy** re-reads the vbtable pointer and
  crashes: keep the element pointer that came in.
- **Windows exceptions**: our frames skip the base's destructor on an access
  violation, MSVC 6's don't: `docs/known_differences.md`.
- **Abstract classes** (round 2): the hooked constructor does `::new (self)
  XPart`, a `__declspec(novtable)` class overriding the pure slots; X's own
  vtable stays.
- **A derived class's first member starts at the base's unpadded size** (with
  an ObjectBytes member CGameNetSession is 0xf8 bytes, but CNetSession's
  members start at 0xf5): assert offsets, not only sizes.
- **Throwing stubs below a destructor**: a second exception while one unwinds
  ends the process, in the original too. Let such a stub throw only when the
  run hasn't thrown yet (`MayThrowFirst`, directx_netsession_game.cpp),
  don't switch its throws off.
- **No pointers to data members** of a class with a virtual base (the compiler
  reads the vbtable), and no `return` inside `__try` where the `__finally`
  asks AbnormalTermination().

- **Tooling that knows an object by its vtable word** (2026-12-23): once a
  class is real, the direct build's objects carry the compiler's vtable, which
  `vtables::kX` and `OriginalVtableOf` don't match. The determinism trace
  hashed the world's first word this way, so every trace check failed after
  CGameData was converted while the game itself was identical; in-process tests
  and specs (injected build) can't show it. Before converting X, search
  `src/s3re/tooling` for `kX`: still to change when their classes convert are
  the dialog checks in lan_start.cpp, lobby_script.cpp, lobby_start.cpp and
  menu_script.cpp (`typeid(*p) == typeid(X)` in the direct build).

- **An override left out** (2026-12-23): CStaticImage, CStaticFrame and
  CStaticColorIndexedFrame became real without declaring `Draw`, so in the
  direct build they drew only the background: no mission map in the campaign
  dialog, no icons in the statistics, setup and launch dialogs. Only the menu
  check's screen hashes showed it: the injected build stores the original's
  vtables, so in-process tests and specs run the right function, and
  `vtable_order.py` compared only the method's name. It now also asks whose
  function is in the slot (FAIL "no override?") and its self-test leaves
  overrides out. A function that only forwards to the base (CNetBounceThread::
  OnStart) is named in the comment of the base's declaration instead. **Run the
  menu check after every batch that converts UI classes.**

### Round 3 (2026-12-23)

- A spec must not probe operator delete 0x61e4ef: it returns twice, and the
  run can then print "ok" with 0 cases. Look at the case count.
- Overloaded virtuals spread over a base and a derived class need names of
  their own, or `vtable_order.py` can't tell them apart.
- Removing `S3RE_CODE` constants from shared headers rebuilds everything: do
  them together.
- `code_diff.py --show` keeps `s3re.exe` open; a build at that moment fails
  with LNK1104.
- Run `class_data.py gen` before the first build of a batch.
- Two agents wrote the same helper (`BareVectorPart`): a helper that several
  areas need goes into a shared header before the round starts.
- Agents share the scratchpad: each uses a folder of its own.

### Rounds 4 and 5 (2026-12-23)

- **No delegating constructors** in classes with `S3RE_ORIGINAL_VTABLE`: the
  constructor delegated to leaves the compiler's vtable, stored again after the
  original's. One constructor with a defaulted argument instead.
- `ctor_refs.py` needs the full C++ name (`::s3re::game::framework::CX`) and a
  finished build; "no object" is no pass.
- `type_info` works as a real class: catch matching uses the descriptor's address
  and its name, never its vtable. Descriptors stay plain data.
- `S3RE_GAME_HEAP_OPERATORS`' operator new is noexcept. Where an exception from
  the game's operator new must unwind the caller: `GameOperatorNew` and
  `::new (memory)`.
- A dictionary value that is a real class is `ObjectBytes<X>` in its KeyValue.
- C++ unwinding skips Windows exceptions: a constructor that destroyed its base
  on any fault needs `DestroyingBaseOnFault`. A `static_cast` from a second base
  checks a pointer for null; cast a reference where the original doesn't.
  (2026-12-24: MSVC was seen to emit the test for a reference cast to a base at a
  non-zero offset too, e.g. CGroupInfo's constructor; harmless, only an extra test.)
- When a real base destructor starts running in a spec, probes on string
  functions may have to become running code.
- `new_fails` fails every allocation of a case; `new_fails_size=(size, None)`
  also reaches the branches where only one fails.
- An abstract class's constructor ignores the "most derived" flag (C4589).
- Setup builds read the sources too: no edits before "saved the build". Stopping
  a build can leave its compilers; check by worktree and start time.

### Round 6, the last classes (2026-12-23)

- `StringMember` is for a string that the original destroys between other
  members; otherwise a string is an ordinary member.
- A test stub for a function that returns a vector by value must leave a valid
  zeroed vector: the destructor runs on it.
- Dialogs larger than about 0x1800 bytes need a `this` of their own in
  `dc_spec` / `dg_spec`, and a larger arena in `direct_objects.py`.
- `S3RE_CODE_CONSTANT` is 0 in `direct_objects.py` (direct build).
- A stand-in in `direct_objects.py` named after a hook stops working when the
  class becomes a real member: its constructor runs. Stand in for the lowest
  call that can't run, and let the constructors run.
- Read the last line of the `direct_objects.py` output ("N classes, 0 failed
  check(s)"): a crash prints no summary.
- A specification's shared callee table is for all its specs: a callee that one
  destructor needs goes into that spec.

## Open questions for the user

1. Counting: decided 2026-12-21, a separate "virtual classes" figure (see section 7).
2. Tests of a derived constructor/destructor let the base's run for real
   instead of stubbing it (section 3). This is forced by C++ (a base
   constructor call can't be redirected) and compares more, not less;
   listed here because it changes how those tests isolate a function.
