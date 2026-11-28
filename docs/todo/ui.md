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
