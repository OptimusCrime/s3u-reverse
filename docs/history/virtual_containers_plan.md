# The Watcom containers as real C++ virtual classes (stage 4)

How the class templates of Watcom's container library (`src/s3re/watcom/`,
203 classes with vtables) become C++ class templates. It adds to
`docs/history/virtual_classes_plan.md`, which holds for everything not said here.
The lists were first (2026-12-22, branch s4/wclists); for the skip lists
(about 50 classes) and the vectors (about 180) the templates exist and the
places are converted family by family (last section).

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
  (`docs/history/virtual_classes_plan.md`, "Abstract classes").

## Tools

- `CPP_CLASSES` in `tools/class_data.py` needs each instance that becomes
  real: RTTI name, C++ type, and a header after which `typeid(type)`
  compiles (the element type complete).
- After signatures of hooked functions changed, the `*_callees.h` headers
  in `msvc6/` are regenerated with the command in their second line.
- A constant with a name that isn't the class's (`kWaitablePtrSListBase`)
  is renamed to it (`kWCPtrSList_CWin32Waitable`), also in
  `re/globals.csv`.

## The vectors and skip lists

The templates, all vtable constants, all specializations of
`StoreOriginalVtable` and all `CPP_CLASSES` entries exist (2026-12-22,
branch s5/containers); the pilots are `CDisplayMode` and `CDirectDrawDevice`
(`CGameDrawer`'s two vectors) and the `int, HFONT` dictionary
(`CTextSurface`). What remains is converting the places, family by family.

| File (`src/s3re/watcom/`) | Contents |
|---|---|
| `value_vector.h` | `WCBareVectorBase<T>` ... `WCValOrderedVector<T>`, `WCValSortedVector<T>`, `WCPtrOrderedVector<T>`, `WCPtrSortedVector<T>` (diagram and slots at its top); `VectorOf<Vector>(plain)` and `Plain()`: from and to the plain struct |
| `value_skip_list.h` | `WCSkipNonTempBase`, `WCSkipListBase<K, V>`, `WCValSkipListDict<K, V>`, `WCValSkipListDictIter<K, V>` |
| `value_vector_vtables.h`, `value_skip_list_vtables.h` | the specializations of all instances |
| `element_classes.h` | the declarations of the element classes |
| `vector_elements.h`, `.cpp` | `VectorElement<T>`: how a vector constructs, destroys, copies and compares a T |
| `dictionary_values.h` | `DictionaryValue<V>`: the same for a dictionary's values. Five class values are declared only; the agent that converts the dictionary defines them |
| `vectors_<family>.cpp` | the hooked constructors and destructors, one file per family; `vector_lifetime.h` has what they share |

The plain structs (`PtrVector`, `VectorBase`, `ValueVector<T>`,
`SkipNonTempBase`, `SkipListDict<V>`) stay beside the templates until the
last file is converted.

### How to convert a place

- **A member** of a class that is still built by hand becomes
  `msvc6::ObjectBytes<watcom::WCValOrderedVector<T>> items;`, used as
  `items->length`; constructor `::new (self->items.get()) Vector();` (the
  default arguments are the game's usual capacity 10 and grow 5),
  destructor `watcom::DestroyInPlace(self->items.get());`.
- **The header that declares the member must include the element's
  definition**: MSVC compiles all virtual functions of the template as soon
  as the class is complete, so a forward declaration of T gives "unknown
  size". The same happens with `sizeof` or a member access of an instance
  the original doesn't have (say `WCValOrderedVector<CTeam>`, which is only
  sorted): "attempting to reference a deleted function". For code that works
  on any vector use `VectorOf<WCBareVectorBase<T>>`.
- **A local** is an ordinary C++ object.
- **A hooked constructor or destructor** in `vectors_<family>.cpp` is
  `ConstructVectorOf<Vector>(self, capacity, grow)` or
  `DestroyVectorOf<Vector>(self)`. An out-of-line constructor of a *base*
  (`WCVectorBase<T>(capacity, grow)`) stores its own vtable with the marker
  afterwards (`vectors_framework.cpp`, 0x5b7ec0).
- **Functions the linker folded** for several element types (`removeAt`,
  `insertAt`, resize) and the skip lists' shared functions keep their plain
  `this`: call them with `->Plain()`.
- **Elements:** if a hooked slot function or element destructor has a test
  or spec that watches its calls, `vector_elements.cpp` must call the same
  function; look there first.
- **Destructors:** the vectors' base classes have a pure one (`= 0`,
  `_purecall` in slot 0), the skip lists' have their own.
- **Tests and specs:** where the original calls an out-of-line base
  constructor and ours is inlined, the spec can't stub it: take it out of
  `callees` so that both run it for real (`DirectX_CGameDrawer_Construct`,
  `CTextSurface_Construct`), and compare the new blocks by presence.
- `skiplist_dicts.cpp` keeps `DestroySkipList<K, V>` instead of
  `DestroyInPlace`: its tests compare EAX, which is `Clear`'s.
- `tools/vtable_order.py` compares template instances too; its "undecided"
  goes away with the original address in the member's comment.

### The split

One agent per row, by *files*: an agent converts every container in its
files, whatever the element type, so no file has two owners. The shared
files above are finished; an agent only touches them for its own
specialization (`dictionary_values.h`'s five classes) and says so.

| Agent | Element types | Files |
|---|---|---|
| lobby | CGroup, CChatMessage, CPrivateChat, CStatusMessage, LobbyClient::CPlayer, CLobbyServer, CServerData, CSocketAddress, CImageDescription, CGamePlayerStatus | `watcom/vectors_lobby.cpp`, `watcom/lobby_*`, `watcom/server_data_vector.cpp`, `net/lobby_*`, `ui/lobby_*`, `logic/logic_lobby.cpp` |
| protocol | CLMGeneric, CLMMessageBlock, priv::CPlayerIndex; dictionaries of message blocks and `unsigned, int` | `watcom/vectors_protocol.cpp`, `watcom/protocol_vectors.cpp`, `net/protocol_*` |
| sessions | CRunningSession, CConnectionShortcut, DirectX::CPlayer, CPlayerIndex, `void*`, `unsigned short` | `watcom/vectors_sessions.cpp`, `watcom/running_session_vector.cpp`, `watcom/ushort_vector.cpp`, `framework/directx_netsession*`, `framework/netsession_layout.h`, `framework/framework_helpers.cpp`, `net/menu_*`, `net/net_player_*`, `net/session_lists.h`, `ui/connection_dialog_*`, `ui/menu_dialog_*` |
| net thread | CRequestType, CAnnounceType, CAcknowledgeType, CExecuteType, `unsigned long`; dictionaries of CExecuteType, CSyncInfo | `watcom/vectors_net_thread.cpp`, `watcom/record8_vector.cpp`, `net/net_thread_*`, `net/net_session_*`, `net/net_small.cpp` |
| framework, sound, files | dictionaries of the sound effects, CD audio, HICON and `void*`; the file mapping's `void*` vector | `watcom/vectors_framework.cpp`, `watcom/skiplist_*`, `watcom/list_iterators.cpp`, the rest of `framework/`, `sound/`, `graphics/`, `fileformats/`, `net/ftp_*` |
| UI lists | CColumn, CLine, CScreenElement, GameChunkDescription, `long`; the dictionary of CScreenElement | `watcom/vectors_ui.cpp`, everything in `ui/` that no other row names |
| settings | Dirk::CPlayer, CTeam | `watcom/vectors_settings.cpp`, `ui/game_settings_*`, `ui/game_teams.cpp`, `ui/game_setup_*`, `ui/game_launch_*` |

`String`, `int` and `unsigned int` run through all rows: each agent converts
the uses in its own files. **Afterwards one agent, alone:**
the rest of `watcom/` (`vectors_values.cpp`, `string_vector.cpp`,
`ptr_vector.*`, `value_vectors.h`, `vector_copies.cpp`, `vector_index.cpp`,
`vector_insert.cpp`, `vector_init.cpp`, `sorted_find.cpp`), the members in
`game/globals.h`, `ai/ai_census*`, `tooling/`, and taking out the plain
structs. Files of each row that name a plain container struct (2026-12-22):
lobby 80, framework 46, UI 40, settings 36, net thread 31, sessions 24,
protocol 17; the lobby row can be halved at `net/` and `ui/`. A class with a vector used by two rows (`MenuSharedData`, the lobby
session's layout) belongs to the row its layout header is in; the other row
leaves its uses of that member and reports them.

### State after parallel round 3 (2026-12-23)

Every row above is converted for its class elements. Still plain:

- **Plain element types:** the `int` and `String` vectors, among them
  `net_ids`, `player_ids` and the locals in `ui/game_settings_*`,
  `game_launch_*`, `game_setup_*`, `map_select_*`, `CListBox::items`, and the
  `int` id lists in `net/net_thread_*` (on_start, min_step,
  broadcast_execute, overdue, send_steps, send_mask, timeouts);
  CNetHelpRecord's `unsigned short` vector.
- **Dictionaries:** CSoundEffect, CD audio, HICON.
- **Lobby:** `watcom/lobby_session_vectors.cpp`, `net/lobby_text_reply.cpp`,
  constants in `ui/lobby_*` and `logic_lobby`.
- **Protocol and net thread:** `protocol_player_update.cpp` (iterator, resend
  vector), `net_thread_correct_execute.cpp` (iterator, steps, copied types;
  the function returns EAX).
- **Bare `(capacity)` constructors** in `vectors_ui.cpp` and
  `vectors_settings.cpp`: move them to `watcom/bare_vector.h`.

Rules found on the way:

- A delegating template constructor (the copying ones) must call
  `StoreOriginalVtable(this)` again in its body: the constructor it delegates
  to leaves the compiler's vtable.
- A stub of 0x60b9f0 (WCSkipNonTempBase) in a test or spec clears +4: ours has
  the WCExcept part inlined.
- An element type that is complete only in its own layout header needs that
  header in `tools/class_data.py`. Only the direct build shows the error.
- A test that saves a vector with memcpy uses `ObjectBytes<Vector>`; otherwise
  the copy's destructor frees the live elements.
- Constructors and destructors that are now inlined disappear as callees: drop
  their stubs from the specs, then check that later stubs still return a block.
