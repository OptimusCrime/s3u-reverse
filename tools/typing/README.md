# Scripts for typing conversions (stage 4)

One-off rewriters that were used on the whole tree and can be used again;
not part of the build, and not polished. They parse our sources with
clang (`pip install --target build/typing/py clang==20.1.5`; the DLL comes from Visual Studio) and
edit the files in place with `--write`; without it they only count.
Intermediate files go to `build/typing/`.

Start with `python tools/code_diff.py save` on a clean tree, and afterwards
build all three presets and run `python tools/code_diff.py`: a typing
change should leave the machine code alone (`docs/standalone_plan.md`,
"Checking a typing-only change").

| Script | What it does |
|---|---|
| `chains.py` | removes casts that do nothing, upcasts, and chains of casts; run until it makes 0 edits |
| `infer1.py`, `infer2.py`, `loop.py` | finds the class a `void*`/number declaration always holds, by following values through the whole program. `infer1.py` collects (4 min; again after every source change), `loop.py N` applies, builds and drops what doesn't compile. **It starts with `git checkout src`: commit first** |
| `why.py` | what keeps the remaining casts from being resolved |
| `inherit.py` | turns a first member that is the base class into a real base (list in the script) |
| `typecall.py`, `adddecl.py` | calls through a hand-written function type or a `Call0` helper -> `S3RE_CALL` with the real signature; `adddecl.py` adds missing declarations |
| `tomethod.py` | `S3RE_CALL(k, F)(object, nullptr, args)` -> `object->Method(args)` where the generated class methods have F |
| `bufobj.py` | a byte array used as one class of exactly its size -> an object of that class (`--why` lists the others) |
| `retype.py SPEC` | changes parameter and result types in every declaration of a function at once (`Function  3=type  ret=type`; self is 0, EDX 1) |
| `cleanups.py` | the lobby code's unwind stack (`lobby_frames::Cleanups`, 2026-12-18): code constants pushed as destructors and the ASSERT throwers -> `S3RE_CALL(k, F)`, so each destructor is checked against its object; 229 edits the first time, then the undeclared destructors added by hand from `declare_callees.py` |
| `deleting_destructors.py` | gives the compiler-generated deleting destructors of `msvc6/deleting_destructors.cpp` a typed `self` (the class of the destructor each one calls, an `ElementThis<X>*` for the virtual-base kind, the `CWin32Handle` at +4 for the "sub" kind) and rewrites their bodies; writes a spec for `retype.py`, which then changes every declaration. `--write` to apply; the classes of destructors that take a `void*` are listed in the script |
| `cobject_root.py` | `Win32::CObject` becomes a real C++ virtual class (docs/virtual_classes_plan.md, "The CObject batch"): the subtree's `vtable` accesses -> `msvc6::StoreVtableWord` / `VtableWord`, its by-value objects -> `msvc6::ObjectBytes`; `--write` (4 min), `--audit` compiles everything with CObject's constructors deleted, which lists every place where C++ would create an object of the subtree |
| `element_root.py` | the same for the UI classes with a virtual base (docs/virtual_bases_plan.md, vb8), on top of `cobject_root.py`: `element` for `CScreenElement` and the static controls, `group` for `CScreenGroup` / `CScreen` / `CControl` and everything below them: view calls (`GroupVirtual().AddChild(c)`) -> virtual calls, direct calls of a function that becomes virtual -> `x->CTextButton::Draw(...)`, `delete`, the vtable words and by-value objects; `--write` (4 min). Run it before the headers change |
| `wraptests.py` | puts code only tests use under `#if S3RE_WITH_TESTS` |
| `unused_helpers.py` | file-level helpers with a `reinterpret_cast` that game code no longer calls: deletes the dead ones (with their comment) and puts the test-only ones under `#if S3RE_WITH_TESTS` where they are; text-based (a `.cpp` file's local helper counts uses in that file, a header's in the files that include it, anything else in the whole tree), repeats until nothing changes, `--write` to apply; the build is the check. 2026-12-18: 45 deleted, 77 put under tests (139 casts off the measure; not a typing change) |
| `cast_patterns.py` | read-only: every remaining item of `idiomatic.py` by family (forwarding helpers, pointer-to-number helpers, allocator bytes, vbtables, views, ...), functions that only have one family, root declarations and callee arguments; `--show FAMILY` lists places. Results: `docs/todo/stage4_cast_patterns.md` |
| `forwarders.py` | calls through a local forwarding helper (`Ask(world, CallAddress(S3RE_CALL(k, F)), a)`, the address anywhere among the arguments; the helper's body is read for the argument order) -> `S3RE_CALL(k, F)(world, nullptr, a)` when the values reaching F stay the same (typecall.py's argument rules, narrow helper parameters, result width); then `unused_helpers.py`. 2026-12-19: 52 calls. It matches callee names by spelling: check the build for names not visible at the call (the `host_crt_*` files were taken out for that) |
| `vector_data.py ERRORS` | after `watcom::PtrVector::data` became a `void*`: rewrites the uses the compiler rejected (list from a build log) into pointer form (`static_cast<T*>(v.data)`, `v.Bytes() + n`, `v.data = p`); `--escape`, a second pass, writes the conversion out where code still does arithmetic on the address as a number (`reinterpret_cast<std::uintptr_t>(v.data)`), so `idiomatic.py` counts it until it is typed |

Fields whose class is known from elsewhere go into `build/typing/hints.txt`
(`Struct::field full::Class`); `infer2.py --fields` lists candidates, and
without `--write` it prints what each hint gains. Casts in test code count
a quarter.

An earlier third round (2026-12-17) found 51
declarations for 16 casts, some of them wrong (a `CSimpleSurface`'s owner, a
`CDirectDraw`, typed as a surface) and was dropped. Run it again after
other work has typed more objects, and read what it picks.

`loop.py` bans a group of declarations when the build fails near it. It
still bans too much in its first round (2026-12-17: 172 groups for 124
errors), mostly where a type's name isn't declared in a file yet: adding
the name to `game/class_types.h` first keeps more of them. Declarations it
must not touch go into `GENERIC` in `infer2.py` or, as a pick known to be
wrong, into `build/typing/bans.pkl`.
