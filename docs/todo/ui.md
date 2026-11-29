# Backlog: UI controls (Dirk\dialog.cpp)

- **The rest of dialog.cpp (wip/dialog-r8 left 83 rows; wip/dialog-r9
  did 27 more).** Round 8 verified 64 small and medium members with the
  in-process kit `src/s3re/game/ui/member_test_kit.h`; round 9 the Watcom
  vector copies (ui_list_vectors.cpp), AddChild / RemoveChild / PushModal
  / PostCommand (ui_group_children.cpp), the five image Draws
  (ui_image_draws.cpp), CColumn / CLine constructors (ui_list_parts.cpp),
  SetCellTextColor, Dialog::Shutdown and wstring assign(n, ch) /
  operator+. Still open, roughly by effort:
  - The GDI text Draw functions (CStaticText 0x41ca70, CListBox 0x41f700,
    CTextButton 0x41b980, CEditControl 0x419b80, CTextView 0x4212b0,
    CVScrollBar 0x41e580), CScreenElement::GetClippedDC 0x415cd0 (GetDC,
    CreateRectRgn, SelectClipRgn, DeleteObject, each with a VERIFY that
    builds std::string temporaries and throws a CWin32Error),
    Dialog::Init 0x416190 / GetLineHeight 0x4168d0, CTextView::Reflow
    0x420eb0, CEditControl::ScrollToCursor 0x419630 / OnChar 0x419280 /
    OnKeyDown 0x418fe0: use the fake GDI (test/fake_gdi.h, emu.py's GDI
    probes; DeleteObject is probed since wip/dialog-r9).
  - The constructors still open (wip/listview-r10 did CDialog,
    CProgressBar, CUpDown, CListView and CVScrollBar in
    ui_control_constructors.cpp, CListView's other members in
    ui_list_view_*.cpp): CEditControl 0x418820, CStaticSurface 0x41dd60 (and
    ~CStaticSurface 0x41dea0), CListBox 0x41ea20, CTextView 0x420510,
    CDropdown 0x421c90. Their unwind actions destroy the parts built so far
    when a later constructor throws; reproduce them as
    ui_control_constructors.cpp does (a volatile state and one __finally,
    unwound in the original's order; the frame handler's `mov eax,
    FuncInfo` leads to the unwind map with the states and their actions),
    and compare them in-process with a stub that throws a game exception
    (its Effect calls Win32::ThrowOutOfMemory). The older constructors in
    controls.cpp (CControl, CButton, ... CScreen) still have no unwinding
    (known-differences.md).
  - CListView::OnScrollBarMoved 0x4271e0 is a function start missing from
    the lists (re/ui_classes.md); adding it to re/extra_functions.tsv
    changes every spec fingerprint, so do it together with another
    harness change.
  - wip/dialog-r10 did the GDI text code (ui_text_draws.cpp,
    ui_dialog_fonts.cpp, ui_text_reflow.cpp, ui_edit_text.cpp). Still open
    there: CVScrollBar::Draw 0x41e580 (x87 thumb position, CSurface::Lock and a
    catch(...) that unlocks and rethrows: needs a decision how to rethrow a
    game exception from our code), Dialog::Init 0x416190 (GameConfig font
    face and heights, the HFONT vector insert 0x428d10, DebugLog).
  - Rename CStaticText's fields `font` (+0x3c, the DrawTextA format) and
    `style` (+0x40, the Dialog font/colour index), see re/structs.md;
    postponed in round 10 (controls.cpp is shared with listview-r10).
  - 0x421260 is a function start missing from re/functions.csv (after
    DirectX::CSurface::ReleaseDC 0x421210: sets +0x400 of a text view,
    calls the functor +0xb4 and Invalidate; probably CTextView::SetFirstLine).
  - CListView: CreateCell 0x425ca0, LayoutLines 0x4252c0, LayoutCells
    0x4258f0, SetSelection 0x426f60, OnLButtonDown 0x4268d0, OnMessage13
    0x426bb0, AddColumn(WithTextId) 0x423ab0/0x423d30, AddLine, RemoveLine,
    RemoveColumn, OnCellClicked, SetCellText/Image/Frame (each has its own
    variant of the inlined Watcom operator[] check: some call IndexCheck
    0x429180, some resize through 0x429940 instead of 0x429a80; copy each
    variant exactly, see ColumnIndex in ui_list_view_cells.cpp).
  - The constructors (CEditControl, CStaticSurface, CVScrollBar, CListBox,
    CTextView, CDropdown, CUpDown, CProgressBar, CListView, CDialog): their
    unwind actions destroy the constructed bases when a later constructor
    throws (CDialog 0x427850: the CScreenElement virtual base); a
    __try/__finally per step reproduces it (as NewObject in
    ui_list_parts.cpp does for operator new + constructor).
- **Credits screen, what is left (libs-r11).** Done: the scanner, layout,
  fonts, scroller, FileData, CreditsText::Load and CreditsView::Draw
  (ui/credits_*.cpp). Left: CreditsView::Init 0x5a3fc0 (GetSurfaceDesc /
  GetDC loops, the path g_gameFolder + "data.dat" through
  std::string::string_concat_cstr, Load, the string's erase / _Tidy,
  ReleaseDC, the timer's flags and Restart); cmy::impuls::Now 0x59f2b0 is
  a `jmp [GetTickCount]` forwarder (Detours can't hook it, nothing to
  reimplement). Renames postponed (framework_helpers.cpp is shared):
  `Credits::TextStyle_5a0960` -> `Credits::TextStyle::TextStyle` and the
  global `g_creditsDefaultStyle` (0x69fff0 is the text "Times New Roman",
  texts::kTimesNewRoman). The ProtectCD_RunEmbeddedCheck rows in
  cpp_exo_text__diverses.h are junk-code obfuscated copy protection, left
  as they are (CLAUDE.md: reimplementing exactly is allowed, not done).

