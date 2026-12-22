# The Watcom containers as real C++ virtual classes (stage 4)

How the class templates of Watcom's container library (`src/s3re/watcom/`,
203 classes with vtables) become C++ class templates. It adds to
`docs/virtual_classes_plan.md`, which holds for everything not said here.
The lists were first (2026-12-22, branch s4/wclists); the skip lists (about
50 classes) and the vectors (about 180) follow with the same pattern.

## The pattern

- **One C++ template per Watcom template**, with Watcom's name and the bases
  of `re/classes.json`, parametrized by the *element type* only (Watcom's
  other parameters, the link and base classes, follow from it):
  `WCValSList<T>`, `WCPtrSList<T>`, `WCStack<T>`, ... The virtual functions
  are declared in the original's slot order; `_purecall` slots are `= 0`.
- **Code the linker folded** for all instances (`clearAndDestroy`,
  `insert`, `get`) stays where it is: hooked free functions with generated
  methods in a non-template level between the bases (`IsvSList`, which has
  no vtable of its own in the original).
- **The root is `WCExcept`** (`watcom/except.h`): the vtable, `exceptions`
  (+4), copying deleted (containers are copied by functions of the library).
- **`StoreOriginalVtable(this)`** is `S3RE_ORIGINAL_VTABLE` for templates:
  first in every destructor, last in every constructor. Its primary
  template is deleted and each instance has a specialization in
  `watcom/value_slist_vtables.h`, written out with the macro:

  ```cpp
  template <>
  inline void StoreOriginalVtable(WCValListBase<bool>* self) {
      S3RE_ORIGINAL_VTABLE(self, kWCValListBase_bool);
  }
  ```

  Written out because `tools/idiomatic.py --virtual` finds a real class by
  its constant inside `S3RE_ORIGINAL_VTABLE(x, kX)`; a trait would hide it.
  An instance whose vtable S3.EXE doesn't have (every store was dropped by
  the original's compiler) gets an empty specialization. An instance that
  has none doesn't compile.
- **What differs per element type** and isn't in the type itself (which
  `==` two listed objects have) is a small trait beside the template
  (`ListedObject<T>::Same`), with the special case declared next to the
  vtable specializations, so that no file can miss it.
- **`DestroyInPlace(container)`** is the qualified destructor call
  (`c->X::~X()`) for a container whose memory belongs to something else.

## Iterators

`WCIterExcept` (`watcom/except.h`) <- `IsvSListIter` (Watcom's
WCListIterBase, `watcom/isv_slist.h`) <- `WCValListIterBase<T>` <-
`WCPtrSListIter<T>` <- `WCPtrConstSListIter<T>`
(`watcom/value_slist_iter.h`, with their vtable specializations). They live
on the stack only, so the code constructs them as ordinary C++ objects:

```cpp
watcom::WCPtrConstSListIter<CSurface> iterator(list);
while (iterator.Advance(1) != nullptr) { iterator.Current()->...; }
```

- The original's derived iterator destructors are `~WCIterExcept` (0x499620)
  itself, without vtable stores of their own, so ours have empty bodies.
- A function with a `__try` can't hold one (C2712). Where the `__finally`
  only ran the iterator's destructor, the C++ object replaces the whole
  block (`CollectHandles`); otherwise the `__try` goes into a helper that
  gets a pointer (`WaitForThreadGuarded`).
- The skip lists' iterators have the same root and the same destructor; its
  hook still takes a `uint32_t*` because their users pass `&iter.vtable`.

## Members of classes that are still plain data

A container member would make the class around it non-trivial: the compiler
would then run constructors and destructors where the original's order is
still written out by hand, and tests that copy or fill the object would run
them too. Such a member is `msvc6::ObjectBytes<WCPtrSList<CSurface>>`
until its class is converted:

```cpp
msvc6::ObjectBytes<watcom::WCPtrSList<CSurface>> surfaces;     // in the class
::new (drawer->surfaces.get()) watcom::WCPtrSList<CSurface>(); // its constructor
drawer->surfaces->last                                         // use
watcom::DestroyInPlace(drawer->surfaces.get());                // its destructor
```

Compile experiment (VS 2026, `/O2 /GR /EHsc /std:c++20`, both builds): a
packed struct with such a member is trivially constructible, destructible
and copyable (`static_assert`), sizes and offsets are the original's, and a
local one runs nothing. The placement new is six stores (the intermediate
vtables are dropped); the inlined destructor is the value-list vtable, the
"not empty" test with `clearAndDestroy`, `~WCIsvListBase` and the last
vtable, without an EH frame of its own.

When the class around it is converted, the member loses `ObjectBytes` and
the `new` / `DestroyInPlace` lines go.

Some classes store another vtable over the member's afterwards, because
their own second vtable lies there (`CWin32WaitableBag<T>` at +4): that is
`msvc6::StoreVtableWord(list, vtables::kWaitablePtrSList)` until that class
is converted.

## Out-of-line base destructors

`~WCIsvListBase` (0x60b5a0) is a function of its own in the original, and
about ten specs and tests probe it. Our destructor still calls it, through
the generated `Destroy()`, but in `~WCIsvSListBase<T>` and not in
`~IsvListBase`: by then the compiler has already stored its own vtable of
that base, and a probe would see it. `~IsvListBase` only has the marker.
After that call `~IsvListBase` and `~WCExcept` still run and store WCExcept's
vtable, as the real 0x60b5a0 has done already. A stub that does nothing
leaves the caller's vtable in the original's run, so stubs and probes of
such a function leave what the real one leaves: `LeaveDestroyedListBase`
(`watcom/slist_test_stubs.h`) and `LIST_BASE_DESTROY` (`specs/common.py`).
Both mix the vtable they found into the object's +4, so that a wrong
instance still shows. (The first test round had 7 failures from this.)
The same rule for `~WCBareVectorBase` or `~WCSkipNonTempBase` wherever they
are probed: call the shared function from the last level that has an
original vtable.

EAX: a C++ destructor returns nothing. A hooked destructor whose original
passes on the callee's EAX returns the value the callee really leaves there
(`slist_destructors.cpp`), and its test's stub or probe must then do what
the callee does (empty the list, return its last link) instead of returning
a random number. EAX stays compared.

## Calls of the comparison slot

`Equivalent(const T* a, const T* b)` gets the address of the value *in the
link*: `list->Equivalent(&list->ValueOf(link), &wanted)`, never that of a
local copy, which a test with a recording slot shows as another call.

## Tests and specs

- Constructors and destructors that C++ now inlines are no longer stubbed
  or probed in the tests and specs of their *callers* (plan section 3): the
  original's run reaches them for real. Search the constructor's address in
  `src/s3re` and `tools/emutest/specs/` before converting. A test that let
  such a stub throw loses that case (these constructors only store).
- Buffers of random bytes are `msvc6::ObjectBytes<X>`; a planted vtable is
  `msvc6::StoreVtableWord`.
- Abstract classes: the hooked constructor writes the fields itself
  (`docs/virtual_classes_plan.md`, "Abstract classes").

## Tools

- `CPP_CLASSES` in `tools/class_data.py` needs each instance that becomes
  real: RTTI name, C++ type, and a header after which `typeid(type)`
  compiles (the element type complete).
- After signatures of hooked functions changed, the `*_callees.h` headers
  in `msvc6/` are regenerated with the command in their second line.
- A constant with a name that isn't the class's (`kWaitablePtrSListBase`)
  is renamed to it (`kWCPtrSList_CWin32Waitable`), also in
  `re/globals.csv`.

## The vectors and skip lists: how to split them

Classes: vectors `WCExcept <- WCVectorBase / WCBareVectorBase <- ...`, 37
element types with four to six classes each (`WCBareVectorBase`,
`WCVectorBase`, `WCOrderedVectorBase` or `WCSortedVectorBase`,
`WCValOrderedVector` or `WCValSortedVector`; five element types through
`WCPtrVectorBase`); skip lists `WCSkipNonTempBase <- WCSkipListBase <-
WCValSkipListDict` for 15 pairs, 9 of them with iterators.

**First one agent, alone:** the templates (`watcom/value_vector.h`,
`watcom/value_skip_list.h`), the constants' names, the specializations of
*all* instances, all `CPP_CLASSES` entries, and one element type each as
the pilot (`CDisplayMode` and `CDirectDrawDevice` in the drawer; `HFONT` in
`text_surface.cpp`). Existing plain structs (`PtrVector`, `VectorBase`,
`ValueVector<T>`, `SkipNonTempBase`) stay beside the templates, as
`framework::PtrSList` did, so that the others can convert file by file.
Splitting `watcom/bare_vectors.cpp` and `element_vectors.cpp` (all
instances in one file) by element family belongs to this step: they are
the files every family would otherwise edit.

**Then in parallel, by element type**, since an element type's classes are
used together and mostly in one area. The files that name their vtables
(2026-12-22):

| Group | Element types | Where |
|---|---|---|
| lobby | CGroup, CChatMessage, CPrivateChat, CStatusMessage, LobbyClient::CPlayer, CLobbyServer, CServerData, CSocketAddress, CImageDescription, CGamePlayerStatus | `net/lobby_*`, `ui/lobby_*`, `logic/logic_lobby.cpp` |
| protocol | CLMGeneric, CLMMessageBlock, priv::CPlayerIndex; skip lists of message blocks and `unsigned, int` | `net/protocol_*` |
| sessions | CRunningSession, CConnectionShortcut, DirectX::CPlayer, CPlayerIndex, `void*`, `unsigned short` | `net/directx_netsession*`, `net/menu_*` |
| net thread | CRequestType, CAnnounceType, CAcknowledgeType, CExecuteType, `unsigned long`; skip lists of CExecuteType, CSyncInfo | `net/net_thread_*`, `net/net_session_*` |
| framework, sound, files | the sound effect, CD audio, HICON, HFONT and `void*` skip lists | `framework/`, `sound/`, `graphics/`, `fileformats/` |
| UI lists | CColumn, CLine, CScreenElement, GameChunkDescription, `long`; the skip list of CScreenElement | `ui/ui_*`, `ui/controls.cpp` |
| settings | Dirk::CPlayer, CTeam | `game_settings_*` |

`String` (38 files), `int` (37) and `unsigned int` (20) run through all
groups: one agent does them last, alone, or each group does the uses in its
own files. A class with vectors of several groups (the lobby session, the
menu's shared data) belongs to the group its file is in.
Run at most one agent per group; the shared files (`vtables.h`,
`class_data.py`, the templates) are finished in the first step.
