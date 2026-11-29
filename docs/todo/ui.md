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
