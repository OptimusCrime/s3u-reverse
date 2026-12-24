# Real C++ classes with virtual bases (stage 4, sweep 10)

The design for the last part of `docs/virtual_classes_plan.md` (its section 2
"Virtual bases", section 7 item 4): the 78 classes with a virtual base.
Everything of that plan holds here too (placement new, `S3RE_ORIGINAL_VTABLE`,
`noexcept(false)`, `ObjectBytes`, tests); this file adds what virtual bases
need. Written 2026-12-22 (batch vb1), from `build/s3.asm`, the RTTI, compile
experiments with the project's compiler (14.50; 14.16 for comparison) and a
pilot compared with S3.EXE's own functions.

## In short

- The compiler lays these classes out as MSVC 6 did, passes the same hidden
  "most derived" flag and uses the same vtordisp fields. Nothing has to be
  emulated.
- The open problem, a hooked constructor called with flag 0, is solved by a
  second linker name for the compiler's own constructor
  (`S3RE_PART_FUNCTION`, `src/s3re/msvc6/virtual_base.h`). The hooked function
  passes its arguments on, the flag too.
- S3.EXE's vbtables are stored in the injected build from the virtual base's
  initializer (`S3RE_ORIGINAL_VBTABLE`): the only place in C++ that runs
  exactly when the original stores them.
- One real difference: in the thread family MSVC 6 enters a destructor with
  another `this` (4 more); the hooked destructor corrects it.

```cpp
struct COstream : virtual CIos {
    explicit COstream(CStreamBuffer* buffer);   // 0x61c78e
    virtual ~COstream() noexcept(false);        // 0x61c7f3
    std::int32_t floatUsed;                     // 0x04
};

COstream::COstream(CStreamBuffer* buffer)
    : CIos(S3RE_ORIGINAL_VBTABLE(this, 0, kOldOstream)) {      // only as most derived class
    S3RE_PART_FUNCTION(COstream_ConstructPart, 16);          // the second name
    S3RE_ORIGINAL_VTABLE(static_cast<CIos*>(this), kOldOstream);
    Init(buffer);
    floatUsed = 0;
}
COstream::~COstream() noexcept(false) {
    S3RE_PART_FUNCTION(COstream_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(static_cast<CIos*>(this), kOldOstream);
}

extern "C" COstream* __fastcall COstream_ConstructPart(COstream* self, void* edx, CStreamBuffer* buffer,
                                                       std::uint32_t mostDerived) noexcept(false);
extern "C" void __fastcall COstream_DestroyPart(ElementThis<COstream>* self) noexcept(false);

// The hooked functions stay thin functions with the original's signature.
COstream* __fastcall COstream_Construct(COstream* self, void* edx, CStreamBuffer* buffer, std::uint32_t mostDerived) {
    return COstream_ConstructPart(self, edx, buffer, mostDerived);
}
```

## 1. Facts

472 classes have a vtable; 78 of them have a virtual base. The numbers below
are read from the RTTI and the constructors' stores. "vtordisp thunks" are the
slots of the virtual base's vtable that start with `sub ecx, [ecx-4]`; "none"
means there is no vtordisp field either. The vtordisp field, where there is
one, is the dword right before the virtual base.

- A vbtable is `{-(offset of the vbptr in its class part), displacement of
  virtual base 1 from the vbptr, of base 2, ...}`: first entry -4 where a vtable
  pointer comes first, 0 where the vbptr is at the start.
- **The hidden flag** is the last stack argument of every constructor listed
  (also of the copy constructors 0x6103c0, 0x610510 and 0x610690). Not 0: store the
  vbptrs, construct the virtual bases, then the rest. 0: only the rest; the
  vtable and vtordisp stores then go through the vbtable the derived class set.
- **Destructors** have no flag. The class's destructor destroys its own part; the
  deleting destructor calls it, then the virtual bases' destructors.
- **CScreenElement itself, the static controls** (CStaticControl, CStaticText,
  CStaticImage, CStaticFrame, CStaticColorIndexedFrame, CStaticSurface) derive
  non-virtually or are the root: no flag, plain sweep 9 classes.
- **Lobby sessions**: no session class has a virtual base. The lobby's
  share is CHelperThread and the error classes.
- **Members with a virtual base**: a dialog's controls are whole objects inside
  it (`WithElement<X>` today). As C++ members they are constructed with flag 1 by
  the compiler, and `WithElement<X>` becomes plain `X`.
- 319 functions of S3.EXE read a vbtable (a heuristic scan of the asm: 90
  constructors and destructors, 229 others, nearly all UI methods that go from their own part to the
  element). In our code 191 files of `src/s3re` mention a vbptr or vbtable,
  124 of them in `game/ui`; the central helpers are `CScreenGroup::Element()` and
  its like (`screen_element_layout.h`), `StartMostDerived` (`dialog_builder.h`),
  `VirtualBase` / `Vtordisp` / `ThreadPlace` / `QueuePartAt` (`thread_layout.h`)
  and `IosOf` (`host_crt_iostream.h`). All of them become `static_cast`s, mostly
  implicit.

### CScreenElement (37 classes)

| Class | Direct bases | vbptr: vbtable | Virtual base at (vtordisp thunks) | Constructors |
|---|---|---|---|---|
| CControl | virtual CScreenElement | +0x4: 0x655d2c | +0x3c (9) | 0x417fe0 |
| CButton | CControl | +0x4: 0x655f04 | +0x50 (11) | 0x41a830 |
| CImageButton | CButton | +0x4: 0x655f98 | +0x60 (11) | 0x41abe0 |
| CAnimatedButton | CButton | +0x4: 0x656038 | +0x68 (11) | 0x41b0a0 |
| CEditControl | CControl | +0x4: 0x655dc0 | +0x70 (12) | 0x418820 |
| CTextButton | CImageButton | +0x4: 0x6560cc | +0x74 (11) | 0x41b470, 0x41b640 |
| CScreenGroup | virtual CScreenElement | +0x4: 0x655bac | +0x80 (11) | 0x416c70 |
| CScreen | CScreenGroup | +0x4: 0x655c98 | +0x98 (14) | 0x417d10 |
| CGroupControl | CControl, CScreenGroup | +0x4: 0x655e70; +0x3c: 0x655e68 | +0xb8 (17) | 0x41a5a0 |
| CDialog | CGroupControl | +0x4: 0x6569f4; +0x3c: 0x6569ec | +0xc4 (19) | 0x427850 |
| Menus::priv::CMessageBox | CDialog | +0x4: 0x6583cc; +0x3c: 0x6583c4 | +0xf4 (19) | 0x4927e0 |
| CProgressBar | CGroupControl | +0x4: 0x656804; +0x3c: 0x6567fc | +0x10c (17) | 0x422ef0 |
| Menus::priv::CDownloadDialog | CDialog | +0x4: 0x656eac; +0x3c: 0x656ea4 | +0x10c (19) | 0x43cad0 |
| Menus::CDrawThread | DirectX::CGameDrawThread, CScreen | +0x58: 0x6584ec | +0x150 (18) | 0x492f50 |
| Menus::priv::CCampaignEndDialog | CDialog | +0x4: 0x657bb8; +0x3c: 0x657bb0 | +0x158 (19) | 0x476d60 |
| Menus::priv::CCreditsDialog | CDialog | +0x4: 0x65831c; +0x3c: 0x658314 | +0x1a8 (20) | 0x4923d0 |
| CUpDown | CGroupControl | +0x4: 0x65675c; +0x3c: 0x656754 | +0x224 (18) | 0x422830 |
| Menus::priv::CConnectionDialog | CDialog | +0x4: 0x657f48; +0x3c: 0x657f40 | +0x224 (19) | 0x47bf20 |
| Menus::priv::CLogonStatusDialog | CDialog | +0x4: 0x656d20; +0x3c: 0x656d18 | +0x224 (19) | 0x43a5a0 |
| CVScrollBar | CGroupControl | +0x4: 0x656494; +0x3c: 0x65648c | +0x2f4 (18) | 0x41df70 |
| CTextView | CGroupControl | +0x4: 0x6565f4; +0x3c: 0x6565ec | +0x434 (18) | 0x420510 |
| CListBox | CGroupControl | +0x4: 0x656544; +0x3c: 0x65653c | +0x444 (18) | 0x41ea20 |
| Menus::priv::CCreatePlayerDialog | CDialog | +0x4: 0x656dfc; +0x3c: 0x656df4 | +0x48c (19) | 0x43bf90 |
| Menus::priv::CCreateGroupDialog | CDialog | +0x4: 0x656f5c; +0x3c: 0x656f54 | +0x534 (19) | 0x43d9a0 |
| Menus::priv::CLogonDialog | CDialog | +0x4: 0x656c58; +0x3c: 0x656c50 | +0x594 (19) | 0x438d70 |
| CListView | CGroupControl | +0x4: 0x656900; +0x3c: 0x6568f8 | +0x59c (19) | 0x423540 |
| CDropdown | CGroupControl | +0x4: 0x6566ac; +0x3c: 0x6566a4 | +0x66c (19) | 0x421c90 |
| Menus::priv::CGameStatsDialog | CDialog | +0x4: 0x658274; +0x3c: 0x65826c | +0x73c (19) | 0x491820 |
| Menus::priv::CLoadGameDialog | CDialog | +0x4: 0x657e90; +0x3c: 0x657e88 | +0x914 (19) | 0x47a320 |
| Menus::priv::CMainMenu | CDialog | +0x4: 0x657b10; +0x3c: 0x657b08 | +0x96c (19) | 0x474010 |
| Menus::priv::CBriefingDialog | CDialog | +0x4: 0x657db8; +0x3c: 0x657db0 | +0xaa4 (19) | 0x479de0 |
| Menus::priv::CCampaignDialog | CDialog | +0x4: 0x657d10; +0x3c: 0x657d08 | +0xaec (19) | 0x478b90 |
| Menus::priv::CNationSelectDialog | CDialog | +0x4: 0x657c60; +0x3c: 0x657c58 | +0xbe0 (19) | 0x476f10 |
| Menus::priv::CGameLaunchDialog | CDialog | +0x4: 0x6581cc; +0x3c: 0x6581c4 | +0xcfc (19) | 0x48b8d0 |
| Menus::priv::CGameSetupDialog | CDialog | +0x4: 0x65810c; +0x3c: 0x658104 | +0x32e4 (19) | 0x484410 |
| Menus::priv::CLobbyDialog | CDialog | +0x4: 0x6570a4; +0x3c: 0x65709c | +0x60bc (19) | 0x43e800 |
| Menus::priv::CMapSelectDialog | CDialog | +0x4: 0x658000; +0x3c: 0x657ff8 | +0x269c (19) | 0x47fea0 |

### Win32::CThread, and CMessageQueue as entry 2 (9 classes)

| Class | Direct bases | vbptr: vbtable | Virtual base at (vtordisp thunks) | Constructors |
|---|---|---|---|---|
| Win32::CMessagedThread | virtual Win32::CThread, virtual Win32::CMessageQueue | +0x0: 0x65d7dc | +0xc (3), +0x34 (none) | 0x60f290 |
| Win32::CApplication | virtual Win32::CThread | +0x4: 0x65d790 | +0x10 (4) | 0x60ec50 |
| LobbyClient::priv::CHelperThread | Win32::CMessagedThread | +0x0: 0x65d00c | +0x18 (4), +0x44 (2) | 0x5c43c0 |
| Win32::CWindowedApp | Win32::CApplication, Win32::CMessagedThread | +0x4: 0x65d844; +0xc: 0x65d838 | +0x20 (6), +0x4c (2) | 0x60f6b0 |
| DirectX::CApplication | Win32::CWindowedApp | +0x4: 0x65cc20; +0xc: 0x65cc14 | +0x24 (6), +0x50 (2) | 0x5b8c50 |
| DirectX::CGameApp | DirectX::CApplication | +0x4: 0x65c90c; +0xc: 0x65c900 | +0x40 (6), +0x6c (2) | 0x5b52a0 |
| DirectX::CGameAppDraw | DirectX::CGameApp | +0x4: 0x65c9b8; +0xc: 0x65c9ac | +0x48 (6), +0x74 (2) | 0x5b58d0 |
| Menus::priv::CFTPThread | Win32::CMessagedThread | +0x0: 0x6574ac | +0xa8 (3), +0xd0 (none) | 0x464a10, 0x464df0 |
| CConsoleThread | DirectX::CGameAppDraw | +0x4: 0x655428; +0xc: 0x65541c | +0xd8 (6), +0x104 (2) | 0x4043d0 |

### CTrace, no vtable of its own (22 classes)

| Class | Direct bases | vbptr: vbtable | Virtual base at (vtordisp thunks) | Constructors |
|---|---|---|---|---|
| CEventQueueOverflow | Win32::CRunTimeError | +0x4: 0x656b2c | +0x18 (none) | 0x430410 |
| DirectX::CAppNotActiveException | Win32::CRunTimeError | +0x4: 0x65cbb8 | +0x18 (none) | 0x5b8890 |
| Lobby::priv::CDataError | Win32::CRunTimeError | +0x4: 0x65d4c0 | +0x18 (none) | 0x6003b0 |
| Lobby::priv::CReparseError | Win32::CRunTimeError | +0x4: 0x65d4e8 | +0x18 (none) | 0x600a90 |
| Lobby::priv::CSyncError | Win32::CRunTimeError | +0x4: 0x65d4d4 | +0x18 (none) | 0x600720 |
| Win32::CException | Win32::CObject, virtual CTrace | +0x4: 0x65d898 | +0x18 (none) | 0x610690, 0x611a20 |
| Win32::COutOfMemory | Win32::CRunTimeError | +0x4: 0x65d8c0 | +0x18 (none) | 0x6124a0 |
| Win32::CProgrammingError | Win32::CException | +0x4: 0x65d924 | +0x18 (none) | 0x614eb0 |
| Win32::CRunTimeError | Win32::CException | +0x4: 0x65d884 | +0x18 (none) | 0x610510, 0x614c60 |
| Win32::CTimeout | Win32::CRunTimeError | +0x4: 0x65d938 | +0x18 (none) | 0x615120 |
| Lobby::CSocketError | Win32::CRunTimeError | +0x4: 0x65d398 | +0x1c (none) | 0x5ed800 |
| LobbyClient::CLobbyClientError | Win32::CRunTimeError | +0x4: 0x65d224 | +0x1c (none) | 0x5d9a30 |
| Win32::CMCIException | Win32::CRunTimeError | +0x4: 0x65d910 | +0x1c (none) | 0x613fc0 |
| Win32::CMMException | Win32::CRunTimeError | +0x4: 0x65d8fc | +0x1c (none) | 0x613a40 |
| DirectX::CDirectDrawException | Win32::CRunTimeError | +0x4: 0x65cd74 | +0x20 (none) | 0x5be180 |
| DirectX::CDirectInputException | Win32::CRunTimeError | +0x4: 0x65cc54 | +0x20 (none) | 0x5b9160 |
| DirectX::CDirectPlayException | Win32::CRunTimeError | +0x4: 0x65ce30 | +0x20 (none) | 0x5bfdb0 |
| DirectX::CDirectSoundException | Win32::CRunTimeError | +0x4: 0x65ceac | +0x20 (none) | 0x5c15d0 |
| Win32::CAssertmentFailed | Win32::CProgrammingError | +0x4: 0x65d8d4 | +0x24 (none) | 0x612a20 |
| Win32::CFileNotFound | Win32::CRunTimeError | +0x4: 0x65d8ac | +0x28 (none) | 0x611db0 |
| Win32::CHResult | Win32::CRunTimeError | +0x4: 0x65d8e8 | +0x2c (none) | 0x613220 |
| Win32::CStructuredException | Win32::CRunTimeError | +0x4: 0x65d74c | +0x338 (none) | 0x6103c0, 0x614610 |

### DirectX::CSurface (3 classes)

| Class | Direct bases | vbptr: vbtable | Virtual base at (vtordisp thunks) | Constructors |
|---|---|---|---|---|
| DirectX::CPrimarySurface | virtual DirectX::CSurface | +0x0: 0x65cddc | +0x4 (none) | 0x5bf790 |
| DirectX::CFlipSurface | virtual DirectX::CSurface | +0x0: 0x65cdc4 | +0x10 (none) | 0x5bf5c0 |
| DirectX::CPrimaryFlipSurface | DirectX::CPrimarySurface, DirectX::CFlipSurface | +0x0: 0x65cdfc; +0x4: 0x65cdf4 | +0x14 (none) | 0x5bf890 |

### ios (7 classes)

| Class | Direct bases | vbptr: vbtable | Virtual base at (vtordisp thunks) | Constructors |
|---|---|---|---|---|
| ofstream | ostream | +0x0: 0x65da44 | +0x8 (none) | 0x61ccc8 |
| ostream | virtual ios | +0x0: 0x65da0c | +0x8 (none) | 0x61c78e |
| ostream_withassign | ostream | +0x0: 0x65da1c | +0x8 (none) | 0x61c82d |
| ostrstream | ostream | +0x0: 0x65dae4 | +0x8 (none) | 0x61daae |
| istream | virtual ios | +0x0: 0x65db48 | +0xc (none) | 0x61e310 |
| fstream | iostream | +0x0: 0x65daa4; +0xc: 0x65da9c | +0x14 (none) | 0x61d1cb |
| iostream | istream, ostream | +0x0: 0x65db38; +0xc: 0x65db30 | +0x14 (none) | 0x61e1b2 |

`re/classes.json` doesn't hold the virtual base displacements (pdisp, vdisp):
`tools/rtti.py` reads them but doesn't write them out.

## 2. Layout: the compiler agrees with MSVC 6

Experiment: simplified copies of the real hierarchies (iostreams, exceptions,
UI, threads and applications, surfaces, Menus::CDrawThread) with
`/d1reportAllClassLayout`, under `pack(1)` and the default packing.

| Question | Result |
|---|---|
| vbptr position | same: after the class's own vptr, or at +0 without one |
| virtual base offsets | all equal to the tables above |
| vbtable contents | same |
| vtordisp (`/vd1`, default) | same: exactly where the class or a non-virtual base of it overrides a virtual function of that virtual base other than the destructor |
| several vtables, two vbptrs (CGroupControl, CWindowedApp, iostream) | same |
| vtordisp thunks | same: `sub ecx, [ecx-4]`, optional `sub ecx, N`, `jmp`; `[ecx-8]` for the handle part of a thread |
| hidden flag | same place (last stack argument), same meaning |
| `this` of an overriding function | same: where the virtual base lies in the class on its own, a constant distance from the object |
| `this` of a destructor | same for UI, iostreams, surfaces and exceptions; **4 less for the thread family** (section 4) |

Rules:

- Keep `#pragma pack(push, 1)` and write tail padding out, so that every class
  is a multiple of 4 bytes: the compiler doesn't align the virtual base for
  us under pack(1).
- `static_assert` the size, and test each base's offset with a `static_cast`
  (a fake pointer doesn't work: that cast reads the vbtable).
- Never change `/vd1` or use `#pragma vtordisp`.
- Declare every override the original has, before anything else: a missing one
  can remove the vtordisp field and move the virtual base.

## 3. The constructor called with flag 0

When a derived class that is not converted yet, or S3.EXE's own bytes (a test's
original, `--skip-hooks`), calls the hooked constructor with flag 0, the object
belongs to a larger class: the vbptrs are set, the virtual bases are built and
lie somewhere else. Placement new always passes 1.

| Alternative | Verdict |
|---|---|
| **Second linker name for the compiler's constructor** (`/alternatename`) | recommended: one body for both flags, plain C++, one line per function, a wrong name or argument size is a link error |
| Inline assembly that pushes the flag and calls the constructor | works on x86 only, one stub per signature, and the constructor's address can't be written in C++ either |
| Constructor bodies in `Init` functions, called for flag 0 | the bases' and members' construction has to be repeated by hand: two versions of each constructor, the one the direct build runs is not the one tested |
| A helper class deriving from X, built in place | it sets its own vbptr and vtables over the larger object's; its virtual base offset is the wrong one |
| Keep the emulated structs for these classes | no real classes; 78 classes and the UI stay as they are |
| The compiler's vbtables in the injected build | not needed for flag 0, and the objects' bytes would differ from the original's in every test |

`S3RE_PART_FUNCTION(X_ConstructPart, N)` stands in the constructor's body and
writes a linker directive: the name `@X_ConstructPart@N` (an `extern "C"
__fastcall` function) means this function if nothing else defines it. `N` is 8
(ECX, EDX) plus 4 per stack argument, the flag included. `__thiscall` and
`__fastcall` with an unused EDX are the same call here. In 64 bits there is no
such unused register: the declaration and the calls write it as
`S3RE_PART_EDX(...)`, which is empty there (`msvc6/virtual_base.h`).

**The declaration needs `noexcept(false)`** (found in vb2). We build with
`/EHsc`, where the compiler takes every `extern "C"` function to throw nothing.
Experiment (14.50, `/O2 /EHsc`): a constructor that throws, called through its
second name inside a `try`. Declared plainly, the caller's cleanup and catch
block are dropped and the program dies (exit code 127); with `noexcept(false)`
the cleanup runs and the exception is caught. At `/Od` both work, so the Debug
tests don't show it. `tools/typed_access_lint.py` (in `inventory.py check`)
reports a `*_ConstructPart` / `*_DestroyPart` declaration without it.

It is safe with our flags: no `/GL` (link-time code generation could change a
constructor's calling convention), and the directive is written whenever the
body is compiled. `/alternatename` is not documented by Microsoft, but the CRT
uses it itself. In the direct build, once all derived classes are converted,
nobody uses the second name, and the line goes away with the injected build.

**The destructor** has the same problem: `self->X::~X()` in C++ also destroys
the virtual bases. The hooked `X_Destroy` (own part only) calls the second name
of the destructor; the hooked deleting destructor stays hand-written: that
function, the virtual bases' destructors in reverse order, then operator delete.

## 4. Rules per class

**vbtables.** Each class passes `S3RE_ORIGINAL_VBTABLE(this, offset, kX)` as the
first argument to its (first) virtual base, whose constructors take a
`msvc6::FromMostDerived` first (an empty type; no code in the direct build).
C++ evaluates it only in the most derived class, after the compiler's own vbptr
stores and before the base's constructor. Several vbptrs: comma operator. Stored
in the constructor's body instead, it would also run with flag 0 and replace the
derived class's table; the pilot's third test checks that this is caught.
CTrace has no vtable, but needs a constructor with that parameter as well.

**vtables** are stored in the body as in sweep 9, one line per vtable:
`static_cast<VirtualBase*>(this)` finds the right place for both flags.

**Going back from the virtual base.** Hooked functions of overridden slots get
the virtual base's address (`ElementThis<X>*`). `static_cast` can't go from a
virtual base to a derived class. The distance is a constant, `sizeof(X) -
sizeof(VirtualBases)` (`GroupOf` / `ControlOf` / `ObjectFromThread` today), and
stays right for a part of a larger object, because the vtordisp thunk corrects
`this` to exactly that place. So:

```cpp
void __fastcall CControl_OnTimer(ElementThis<CControl>* self, void*, std::uint32_t id) {
    ControlOf(self)->CControl::OnTimer(id);
}
```

Measured: this compiles to a single jump; the compiler adds the same constant
again. In the methods themselves `this` is a normal `CControl*`. **Exception:** a
qualified call of a function the class does *not* override goes through the
vbtable to the real base, so it needs a real object pointer, not a shifted one.

**Thread family destructors.** CWin32Handle at CThread+4 brings the virtual
destructor in. MSVC 6 enters ~CMessagedThread, ~CApplication, ~CWindowedApp and
their derived classes with `this` = that part (object + 0x10, 0x14, 0x24), ours
expects the CThread's start (0xc, 0x10, 0x20). Toolset 14.16 does as 14.50, so no
switch helps. The hooked destructor subtracts 4 before it calls the second name.
Only the direct calls differ; calls through a vtable go through each side's own
thunk.

**Exceptions thrown out of a constructor.** MSVC 6 constructs the members before
it stores the vptrs, today's compiler after. Memory differs only while a
member's constructor runs, or when it throws; then see
`ConstructKeepingVtableWordOnThrow` in `msvc6/virtual_class.h`.

**Copy constructors.** A thrown class (CTrace family) needs its copy constructor
declared; it gets the flag as well. The original's throw data (`ThrowObject`)
stays in the injected build.

**Warning C4250** (dominance) appears for CWindowedApp's shape at `/W4`; the
original had the same inheritance. Disable it around the class, with a comment.

**Overloads** (CTextButton, CFTPThread) need one second name each.

**64-bit.** The layout rules are the same but the numbers aren't, `__fastcall`
names aren't decorated (`@N` goes away), and there is no injected build: the
second names and both macros are gone by then.

## 5. Tests

- As in sweep 9, tests of a derived class's constructor or destructor stop
  stubbing the base's: C++ calls it directly. This is most of the work:
  `win32_app_constructors.cpp` and the UI constructor tests stub "every base
  constructor other than the one under test". The bases then run for real on both sides.
- Each constructor test covers flag 1 and flag 0. For flag 0: a vbtable of the
  test's own that puts the virtual base further away than the class alone has it
  (that is what finds a constant offset used by mistake).
- The specs need no change in principle: the hooked function's signature stays.
  A spec that probes the base constructor as a callee drops the probe.
- By-value uses of a class with a virtual base change size, because C++'s
  `sizeof` includes it: CEventFile holds an fstream's parts
  (`event_file_layout.h`), every `WithElement<X>` its element. grep them first.
- Random-filled locals of these classes become `ObjectBytes<X>`; a random vbptr
  crashes at the first cast.

## 6. Pilot

No real hierarchy was free: the iostream structs of `msvc6/host_crt_iostream.*`
are being edited by the framework agent, CEventFile (which holds them by value)
belongs to CObject's subtree, and the exceptions, threads, surfaces and UI to other
agents. So the pilot was a self-contained test,
`src/s3re/test/virtual_base_pilot.cpp` (deleted with vb6 and vb7, when the last classes it
prototyped had converted; it is in the history before that): small real classes compared with S3.EXE's
functions on random memory, every byte of a 0x200-byte arena, the return value
and the lock calls.

- `VirtualBasePilot_StreamsMatchOriginal`: ostream, ostream_withassign, istream,
  iostream against S3.EXE's own bytes (not hooked): constructor with flag 1 and 0,
  destructor of the part, whole destruction against the deleting destructor.
- `VirtualBasePilot_ApplicationsMatchOriginal`: CMessagedThread, CApplication and
  CWindowedApp (two virtual bases, vtordisp, two vbptrs) against the original
  constructors and destructors at their trampolines; flags 1 and 0, part
  destructors with the 4-byte correction.
- `VirtualBasePilot_ComparisonDetectsWrongImplementation`: a vbtable stored in
  the constructor's body is caught.

All three pass in the Debug and the Release (`/O2`) DLL, 20000 random cases for each
of the two comparisons. The files are not in the direct build's program (0 changed
functions there).

Not covered by the pilot: deleting destructors of the application classes, the
CTrace family, a thrown object, and the direct build (there the same technique was run
in the separate experiment only; the test file is compiled into the injected
build).

## 7. Migration order and batches

Done: vb2 (section 9), vb3 and vb4 (section 10; 2026-12-22), vb5 (section 11), vb6 and
vb7 (section 12; 2026-12-23), vb13 (section 13; 2026-12-23).

Top-down in each family. The state in between works: a derived class that is
not converted keeps calling the hooked constructor with flag 0.

| Batch | Classes | Files (owner's area) | Needs |
|---|---|---|---|
| vb2 | the 7 iostreams (and ios) | `msvc6/host_crt_iostream.*`, `event_file_layout.h`, `net/event_file_open.cpp` | framework and cobject branches merged |
| vb3 | CTrace, the 11 Win32 errors (CException, CRunTimeError, ...) and the 3 `Lobby::priv` ones, whose constructors are in `win32_exceptions.cpp` | `framework/win32_exceptions`, `_errors`, `_throwers`, `_describe`, `_exception_copies`, `_structured_exception` | CObject polymorphic |
| vb4 | the 8 remaining errors: 5 DirectX, CSocketError, CLobbyClientError, CEventQueueOverflow | `directx_input`, `directx_sound_files`, `lobby_socket_error`, `lobby_player_records`, `logic/event_queue_overflow` | vb3 |
| vb5 | CPrimarySurface, CFlipSurface, CPrimaryFlipSurface | `framework/directx_draw*`, `graphics/drawer_flip`, `drawer_surface_setup` | CSurface converted |
| vb6 | CMessagedThread, CApplication, CWindowedApp, CHelperThread, CFTPThread | `win32_app_*`, `win32_thread_members`, `net/ftp_thread_*`, `net/lobby_helper_thread*` | CThread, CMessageQueue converted |
| vb7 | DirectX::CApplication, CGameApp, CGameAppDraw, CConsoleThread | `win32_app_*`, `console_*`, `app_thread.h` | vb6 |
| vb8 | CScreenElement and the static controls (no virtual base yet), then CScreenGroup, CScreen, CControl | `screen_element*`, `controls.cpp`, `ui_group_members.cpp` | ui branch merged |
| vb9 | CButton, CImageButton, CAnimatedButton, CTextButton, CEditControl | `controls.cpp`, `ui_text_control_constructors.cpp`, `ui_image_draws.cpp` | vb8 |
| vb10 | CGroupControl, CVScrollBar, CUpDown, CProgressBar | `controls.cpp`, `ui_control_constructors.cpp` | vb9 |
| vb11 | CListBox, CTextView, CDropdown, CListView, CDialog | `ui_text_control_constructors.cpp`, `ui_control_constructors.cpp`, `ui_list_*` | vb10 |
| vb12a | dialogs without the lobby, small: CMessageBox, CCredits, CCampaignEnd, CCampaign, CBriefing, CNationSelect, CConnection, CMainMenu | one `*_dialog*.cpp` group each | vb11 |
| vb12b | large: CLoadGame, CMapSelect, CGameSetup, CGameLaunch, CGameStats | the same | vb11 |
| vb12c | lobby: CLogon, CLogonStatus, CCreatePlayer, CDownload, CCreateGroup, CLobbyDialog | `lobby_*dialog*` | vb11 |
| vb13 | Menus::CDrawThread | `menu_draw_thread_*`, `menu_thread_*` | vb8 and the draw threads of CObject's subtree |

In parallel: {vb2}, {vb3 then vb4}, {vb5}, {vb6 then vb7} and {vb8 ... vb11} don't share
source files (check `thread_layout.h`, `vtables.h`: only additions there); vb12a, b
and c can run side by side after vb11. vb8 to vb11 are one chain because
`controls.cpp` holds the constructors of most of them; splitting that file first
(own commit, no code change) would let vb9 run beside vb10.

`controls_layout.h` needs one owner: a control's layout changes from "own part"
to "whole object" there, which touches every dialog layout with a
`WithElement<X>` member. Make `WithElement<X>` an alias of `X` for a converted
class, and replace the uses in the dialogs' own batches.

**Counting.** `tools/idiomatic.py --virtual` needed a change in vb2: its patterns
didn't recognise a store through `static_cast<Base*>(this)` and took the constant in
`S3RE_ORIGINAL_VBTABLE` for a vtable's. Now a converted class's
vtables are named only in `S3RE_ORIGINAL_VTABLE`. The vbtable constants
(`vbtables::`) could be a second figure: uses outside `S3RE_ORIGINAL_VBTABLE`.

## 8. Pitfalls, collected

- A part function declared without `noexcept(false)`: exceptions through it kill
  the optimized program (section 3).
- Hand-written declarations of the hooked destructors in other files
  (`static_stub_callees.h`, the "Our replacements called here" blocks) with the
  old `void*`: the injected builds link, only the direct build fails.
- Where the original uses the constant distance to the virtual base of a whole
  object (a local, a member), do the same (`IosOfWhole`); a `static_cast` reads
  the vbtable, which a test's or a not yet built object may not have.
- vbtable stored in the body (flag 0 breaks): use the initializer.
- `self->X::~X()` in a hooked destructor destroys the virtual base too.
- Thread family: `this` of the destructor differs by 4.
- `static_cast` to a virtual base reads the vbtable: never on a null pointer
  written as an offset, on random bytes, or before the vbptr is stored. (A null
  pointer itself is checked by the compiler, as the original does.)
- The part function's name in `S3RE_PART_FUNCTION` needs the right byte count.
- Define these constructors and destructors out of the class, in the `.cpp`: an
  inline one that nobody calls in C++ isn't compiled, so its second name doesn't
  exist (link error LNK2019; it happened in the pilot).
- A class with a virtual base can't be `offsetof`-asserted beyond its own fields;
  assert `sizeof` and test the bases' offsets.
- Constructors of virtual bases run in the most derived class only: arguments that
  an intermediate class passes (`CThread(0, 0)` in CMessagedThread) are ignored
  for CWindowedApp, in the original too.

## 9. The first real classes: iostreams (vb2)

`Ios`, `Ostream`, `OstreamWithassign`, `Ofstream`, `Ostrstream`, `Istream`,
`Iostream` and `Fstream` of `msvc6/host_crt_iostream.*` are real C++ classes. The
technique holds without a change to the design; new are only `noexcept(false)`
on the part functions (section 3) and the points added to section 8.

**The direct build.** `python tools/direct_objects.py` loads the built
`s3re.exe` (direct-release) with its map into the Unicorn emulator and runs the
program's own code on memory filled with 0xA5. For each of the 7 classes:

| Call | Checked |
|---|---|
| constructor, flag 1 | `Ios::Ios` entered once; its lock made once, at the class's own place; every vbptr is the compiler's table and leads to the `Ios`; the class's own vtable; nothing written around the object |
| deleting destructor, through vtable slot 0 | `Ios::~Ios` entered once; its lock ended once; the object freed once, last; its own buffer freed once |
| constructor, flag 0, in a larger object whose `Ios` lies 0x40 further away | `Ios::Ios` not entered; the larger object's vbptrs kept; the vtable stored in the far `Ios`; nothing written where the `Ios` would lie alone |
| destructor of the part | `Ios::~Ios` not entered; nothing written but the vtable word |

All pass. With every flag 0 replaced by 1 the script reports failures in each of
the 7 classes, so it can fail. `--asm Ostream` prints the compiler's code: the
constructor compares the flag with 0, stores the vbptr and calls `Ios::Ios` only
if it is set, then reaches the `Ios` through the vbtable in both cases;
`~Ostream` stores the vtable word and returns; the deleting destructor adds
`~Ios` and operator delete. The hooked functions are single jumps to them.

Not real there: operator new and delete, the locks (Windows' critical section
functions) are recording stand-ins. Not shown for the direct build: an exception
that leaves a constructor (the emulator doesn't unwind). That rests on the
`/EHsc` experiment of section 3 and on the in-process test
`HostIosParts_MatchOriginal`.

**Rule for the next batches:** add the converted classes to `STREAMS` or `EXCEPTIONS` (or a table
like it) in `direct_objects.py`; it takes the class's own offset of the virtual
base, its vbptrs and the constructor's arguments.

## 10. The exceptions (vb3 and vb4, done together)

`CTrace` and the 22 exceptions are real classes: `game/framework/exceptions.h`
(the Win32 ones and CAppNotActiveException), `structured_exception.h`,
`directx_input_layout.h`, `directx_sound_layout.h`, `net/lobby_errors_layout.h`,
`logic/event_queue_overflow.h`. One batch, because the 8 classes of vb4 derive
from CRunTimeError.

- **Destructors need no part function here.** CTrace has no destructor, so
  `self->X::~X()` in the hooked destructor destroys only the own part.
- **CTrace is not copied**: its copy constructor is deleted, and each copy
  constructor starts it with `S3RE_ORIGINAL_VBTABLE` like any other.
- **Messages built from a text** (`CRunTimeError("")`) use the temporary
  `framework::TextMessage` in the initializer; it is destroyed when the
  initializer ends, also when the base's constructor throws.
- **The allocator byte** of a string member is the flag's low byte in the
  original (an uninitialized-argument artefact). C++ can't see the flag: the
  hooked constructor stores it after the part function returns.
- **C++ `dynamic_cast` on these objects gives null in the injected build**: they
  carry S3.EXE's vtables, whose RTTI names S3.EXE's classes. Keep using
  `msvc6::DynamicCast`. `catch (Base&)` in our own C++ does work, for objects
  thrown by our own `throw`: that uses the static types.
- **Throwing stays `msvc6::ThrowObject`** with S3.EXE's throw info in the injected
  build. In the direct build `tools/class_data.py` writes `&typeid(X*)` into the
  throw infos and the catch constants alike, so both sides agree by address.

Shown for throwing and catching:

- `ExceptionsThrownAndCaught_MatchOriginal` (in process): 7 throwers and the
  structured exception translator, each with everything it calls as original
  code or as ours, caught by the original's `CThread::Execute` (S3.EXE's own catch
  tables) or by ours: four ways, the same catchable types, adjusted pointers (CTrace through
  the vbtable), RTTI casts, `Describe` text, members, static copy. (Destructions are counted there for the original's functions
  only; for ours in the direct build, below.)
- `tools/direct_objects.py` (direct build): the 22 classes built with flag 1 and 0,
  deleted through the vtable (the object freed once, nothing twice), the three copy constructors; for the 19 with a throw info
  (thrown by pointer) the program's own `MatchPointerCatch` finds every base class
  at the right place, and doesn't find CStructuredException. `Describe` is a stand-in
  there.

## 11. The surfaces (vb5) and the waitable bags (2026-12-23)

CPrimarySurface, CFlipSurface and CPrimaryFlipSurface are real, and so are
both waitable bags (`CWin32WaitableBag<T>`). A bag that is a member of a class
still written as plain data is an `ObjectBytes` member, built with placement
new and destroyed in place, until its owner converts; the net thread wraps
its bag in `ThreadWaits`, so the bag is built and destroyed in the original's
order.

## 12. The thread and application classes (vb6 and vb7, 2026-12-23)

CMessagedThread, Win32's CApplication and CWindowedApp, DirectX's CApplication
(`CDirectXApplication`), CGameApp, CGameAppDraw (all in `thread_layout.h`, with
CMessageQueue moved there), CConsoleThread (`ConsoleThreadFields`),
CHelperThread and CFTPThread. One batch: they share the header, and the places
below depend on each class being whole.

- **sizeof is now the whole object** (0x10c for CConsoleThread, was 0xd4). The
  own part's end is not named any more; nobody used it but the places.
- **Places.** The hooked destructors and overrides get a place in the object, as
  the original's (`ThreadThis`, `ThreadOverrideThis`, `QueueOverrideThis`).
  `kThreadPlace<X>` and `kQueuePlace<X>` compute it from the class (a vtordisp
  before the queue only if the class overrides one of the queue's functions) and
  are asserted per class. The conversions are constant distances, because in a
  derived object something else lies there; a `static_cast` goes through the vbtable.
- **Overrides are thin**: `X::OnStart()` calls the hooked function with
  `ThreadOverridePlace(this)`. The body stays in the hooked function, which can
  be called with S3.EXE's `this`. Forwards that are only thunks in the original
  (`CWindowedApp::Main`, `CApplication::Execute`...) are inline base calls.
- **The destructor part** gets the CThread, the original's its CWin32Handle:
  `ObjectOfHandle<CThread>(self)`.
- **Tests and specs**: base constructors and destructors run instead of being
  stubbed, so the memory needs what they read: both vbptrs leading to the same
  bases, a started event or none, a valid thread list.
- **`FromMostDerived` as CThread's last, defaulted argument**, not in a second
  constructor that delegates to the first: inlined, that one refers to the
  compiler's vtable, which the injected Release build leaves out (LNK2001; Debug
  and the direct build link).
- **An abstract class's constructor ignores the flag** (today's MSVC leaves the
  virtual bases' initializers out, warning C4589; MSVC 6 didn't). The hooked
  constructor of CGameAppDraw builds a small concrete class
  (`CGameAppDrawAlone`) when the flag is set. The game never does that.
- `tools/direct_objects.py --group threads` builds, calls, deletes and builds as
  a part each class in the direct build.

## 13. Menus::CDrawThread (vb13, 2026-12-23)

`struct CDrawThread : CGameDrawThread, CScreen` (`ui/menus_layout.h`), with the
screen's element as the compiler's virtual base at +0x150.

- `element` and `screen` were members; now `self->Element()` and the inherited
  functions. Its functions that override the element's get their place from the
  general `ElementPlace` / `ObjectFromElement`.
- **Two functions named `Draw`**: slot 13 of the thread (one argument) and slot
  10 of the element (three). The class overrides the first; the second is
  CScreenGroup's. `vtable_order.py` reads only the nearest comment for that name.
- **One original function in two slots** (0x4941c0 in the element's 12 and 20):
  two overrides that call `OnMessage10`.
- The bag `waits` is a real member, so its constructor and destructor run in
  their order.
- `tools/direct_objects.py --group threads` builds it and deletes it through the
  handle part and through the element.
- **No delegating constructors** in these classes: `CScreenElement(FromMostDerived)`
  delegated to `CScreenElement()`, which stored the compiler's vtable again after
  the original's (seen when a base's constructor threw before the derived class
  stored its own). Now one constructor each, as in CThread (section 12).

## 14. The controls (vb9 to vb11, 2026-12-23)

All controls and CDialog are real. Two findings about specs:

- **A new spec can say "ok" with almost no valid case.** The presets gave the
  member controls a random parent, both sides faulted, and the cases counted as
  invalid (CDropdown_Destroy: 4 of 2,000 valid). Read the "invalid" column of
  every new spec; give member controls no parent.
- **A throwing member constructor:** our object already has its own vtable words
  then, the original's still its base's. The emulator stops at the throw and
  sees the difference; after unwinding both are equal (in-process tests compare
  that). `CDropdown_Construct` ignores those 16 bytes in every case for now;
  see docs/todo/evidence.md.

The dialogs (vb12) still build by hand and are recognized by vtable word in
`tooling/menu_script.cpp`, `lobby_script.cpp`, `lobby_start.cpp` and
`lan_start.cpp`: that recognition changes first, in a commit of its own.
