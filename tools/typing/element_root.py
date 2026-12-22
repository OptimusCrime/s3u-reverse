#!/usr/bin/env python3
"""The UI's root classes become real C++ virtual classes while the classes
below them are still plain structs (docs/virtual_bases_plan.md, batch vb8):
the edits that clang can find, on top of cobject_root.py.

`element` (vb8a, CScreenElement and the static controls):
  p->vtable = v;                     -> msvc6::StoreVtableWord(p, v);
  CStaticText label{};               -> msvc6::ObjectBytes<CStaticText> label{};
  p->Virtual().Invalidate()          -> p->Invalidate()                  (virtual)
  p->Invalidate()                    -> p->CScreenElement::Invalidate()  (direct, as before)
  p->Virtual().DeletingDestructor(1) -> delete p

`group` (vb8b, CScreenGroup, CScreen and CControl, the first with a virtual
base; every control and dialog derives from them):
  the first two as above;
  g->GroupVirtual().AddChild(c)      -> g->AddChild(c)                   (virtual)
  button->Draw(s, a, b)              -> button->CTextButton::Draw(s, a, b)  (direct, as before)

Run it before the classes' headers change. It leaves those headers alone, and
templates, where clang doesn't know the class; the compiler finds those.

Usage: python tools/typing/element_root.py element|group [--write]
"""
import collections
import glob
import os
import re
import sys
from multiprocessing import Pool

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cobject_root as base  # noqa: E402
from tu import K  # noqa: E402

R = base.R
WORKERS = 3
UI = 's3re::game::ui::'
SLOTS = ('SetParent OnMessage SetFocus KillFocus AcceptsFocus SetFlag1F Invalidate WantsMessage DispatchMessage Draw '
         'FillBackground OnLButtonDown OnLButtonUp OnMessage13 OnMessage15 OnMouseMove OnKeyDown OnKeyUp OnChar '
         'OnMessage20 OnTimer OnCommand OnMouseEnter OnMouseLeave OnFocusChanged OnParentChanged OnShow OnMoved '
         'OnResized GetScreen PostMessage')
# The direct calls that get their class's name, by class (None: every class
# of the family), and the views of the vtables.
MODES = {
    'element': ({UI + 'CScreenElement'}, ('Virtual',),
                {'CScreenElement': SLOTS + ' DrawRect PostMessageA PostMessageW', 'CStaticText': 'Draw',
                 'CStaticSurface': 'Draw'}),
    'group': ({UI + 'CScreenGroup', UI + 'CControl'}, ('GroupVirtual', 'ControlVirtual'),
              {None: SLOTS + ' AddChild RemoveChild SetEnabled'}),
}
RENAMED = {'DrawRect': 'Draw'}
SKIP = ('_methods.h', 'ui/screen_element_layout.h', 'element_virtuals.h')
MODE = next((a for a in sys.argv[1:] if a in MODES), None)
if MODE is None:
    sys.exit(__doc__)
base.ROOTS, VIEWS, DIRECT = MODES[MODE]
NAMES = {n for names in DIRECT.values() for n in names.split()}
RELEVANT = re.compile(rb'(?:->|\.)vtable\b|(?:' + '|'.join(VIEWS).encode() + rb')\(\)|(?:->|\.)(?:'
                      + '|'.join(NAMES).encode() + rb')\(')


class Unit(base.Unit):
    def worth_reading(self, child):
        path = base.relative(base.file_offset(child.location)[0])
        if not path or path.endswith(SKIP):
            return False
        if path not in self.read:
            self.read[path] = (path == self.path or '_test' in path or path in self.built_in
                               or RELEVANT.search(self.text(path)) is not None)
        return self.read[path]

    def expression(self, cursor, parents):
        super().expression(cursor, parents)
        if cursor.kind != K.MEMBER_REF_EXPR or cursor.referenced is None:
            return
        owner = cursor.referenced.semantic_parent
        if owner is None or owner.kind not in (K.STRUCT_DECL, K.CLASS_DECL):
            return
        names = DIRECT.get(owner.spelling) if None not in DIRECT else DIRECT[None]
        if names is None or not self.in_family(owner):
            return
        path = self.span(cursor)[0]
        if path is None:
            return
        text = self.text(path)
        at = base.file_offset(cursor.location)[1]
        name = re.match(rb'\w+', text[at:])
        if name is None:
            self.note(cursor, 'member not understood')
            return
        name = name[0].decode()
        if name in VIEWS:
            self.virtual_call(cursor, path, text, at, name.encode())
        elif name in names.split():
            qualified = text[:at].rstrip().endswith(b'::')
            new = RENAMED.get(name, name)
            if qualified:
                if new != name:
                    self.edit(path, at, at + len(name), new)
            else:
                self.edit(path, at, at + len(name), f'{owner.spelling}::{new}')

    def in_family(self, owner):
        return self.holds(owner.type) == 'is'

    def virtual_call(self, cursor, path, text, at, view):
        call = re.match(view + rb'\(\)\s*\.\s*(\w+)', text[at:])
        if not call:
            self.note(cursor, view.decode() + '() kept in a variable')
            return
        called = call[1].decode()
        if called != 'DeletingDestructor':
            self.edit(path, at, at + call.end(), called)
            return
        call = re.match(view + rb'\(\)\s*\.\s*DeletingDestructor\((?:1u?|true)\)', text[at:])
        if not call:
            self.note(cursor, 'DeletingDestructor with other flags')
            return
        before = text[:at].rstrip()
        arrow = before.endswith(b'->')
        start = self.span(cursor)[1]
        self.edit(path, start, start, 'delete ' if arrow else 'delete &')
        self.edit(path, len(before) - (2 if arrow else 1), at + call.end(), '')


def analyse(job):
    return job, Unit(*job).run()


def main():
    jobs = []
    for f in glob.glob(f'{R}/src/**/*.cpp', recursive=True):
        path = f.replace('\\', '/')[len(R) + 1:]
        with open(f, 'rb') as file:
            text = file.read()
        if not re.search(rb'game/ui/|menus_layout|screen_element|ui::', text):
            continue
        jobs.append((path, True))
        if b'DIRECT_CALLS' in text or b'!S3RE_WITH_TESTS' in text:
            jobs.append((path, False))
    edits, notes, broken = collections.defaultdict(set), set(), []
    with Pool(WORKERS) as pool:
        for (path, _), (found, remarks, errors) in pool.imap_unordered(analyse, jobs, chunksize=4):
            for file, start, end, new in found:
                edits[file].add((start, end, new))
            notes |= set(remarks)
            if errors:
                broken.append((path, errors[0]))
    for note in sorted(notes):
        print('LOOK %s:%d: %s' % note)
    for path, error in sorted(broken):
        print(f'NOT PARSED {path}: {error[:160]}')
    print(len(jobs), 'units,', sum(map(len, edits.values())), 'edits in', len(edits), 'files')
    if '--write' in sys.argv:
        for path in edits:
            base.apply_edits(path, edits[path])


if __name__ == '__main__':
    main()
