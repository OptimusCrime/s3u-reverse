# Backlog: UI controls (Dirk\dialog.cpp)

- **The rest of dialog.cpp (wip/dialog-r8 left 83 rows; wip/dialog-r9
  did 27 more).** Round 8 verified 64 small and medium members with the
  in-process kit `src/s3re/game/ui/member_test_kit.h`; round 9 the Watcom
  vector copies (ui_list_vectors.cpp), AddChild / RemoveChild / PushModal
  / PostCommand (ui_group_children.cpp), the five image Draws
  (ui_image_draws.cpp), CColumn / CLine constructors (ui_list_parts.cpp),
  SetCellTextColor, Dialog::Shutdown and wstring assign(n, ch) /
  operator+. Still open, roughly by effort:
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
