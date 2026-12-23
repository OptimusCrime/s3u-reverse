#!/usr/bin/env python3
"""Win32::CObject becomes a real C++ virtual class while its subtree is still
plain structs (docs/virtual_classes_plan.md, section 7, item 2, and "The
CObject batch").

The root gets a constructor, a copy constructor and `virtual ~CObject()`, and
loses its `std::uint32_t vtable` field. Everything the subtree did with that
field, and every place that uses one of its classes as plain data, changes:

  p->vtable = v;          -> msvc6::StoreVtableWord(p, v);
  x.handle.vtable         -> msvc6::VtableWord(&x.handle)
  CDrawThread thread{};   -> msvc6::ObjectBytes<CDrawThread> thread{};
  thread.active, &thread  -> thread->active, thread.get()
  CX a = *p;              -> msvc6::ObjectBytes<CX> a = msvc6::BytesOf(*p);

Which expression has which type comes from clang (tools/typing/README.md: `pip
install --target build/typing/py clang==20.1.5`), so the script can be run on
any later state of the tree; on a converted tree it finds nothing. The files
that hold CObject itself are changed by exact replacements (ROOT_EDITS), which
stop with a message when their text has changed meanwhile.

By-value uses that need ObjectBytes: variables and members of a class of the
subtree, or of a layout class that holds one (CWin32Waitable with its CWin32Handle),
in code that creates the object: a C++ constructor and destructor would run
there, which neither the original nor the hand-written code around it does. A
member of a layout class stays what it is, except below a class that already
has constructors (CMapFile's stream): C++ would build it there.

Usage: python tools/typing/cobject_root.py            count and list
       python tools/typing/cobject_root.py --write    change the files
       python tools/typing/cobject_root.py --audit    after --write: compile every
           file with CObject's constructors deleted; each error is a place where
           C++ itself creates an object of the subtree (0 expected besides the
           files listed in AUDIT_EXPECTED; about 15 minutes)
       python tools/typing/cobject_root.py --deletes  `delete` of a class with a CObject
           inside but no virtual destructor (would run a non-virtual one)
"""
import argparse
import collections
import ctypes
import glob
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from multiprocessing import Pool

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tu  # noqa: E402
from tu import K, T, cindex  # noqa: E402

R = tu.R
WORKERS = 5
ROOT = 's3re::game::framework::CObject'
ROOTS = {ROOT}   # (element_root.py has others)
OBJECT_H = 'src/s3re/game/framework/object.h'
TRANSPARENT = {K.UNEXPOSED_EXPR, K.PAREN_EXPR}

# ---------------------------------------------------------------- the files of CObject itself,
# and its copy constructor where the original inlined it into a derived class's
ROOT_EDITS = [
    ('src/s3re/game/framework/win32_exception_copies.cpp',
     '    exception->vtable = vtables::kCObject;\n',
     '    ::new (static_cast<framework::CObject*>(exception)) framework::CObject(*other);\n'),
    ('src/s3re/game/framework/win32_structured_exception.cpp',
     '    exception->vtable = vtables::kCObject;\n',
     '    ::new (static_cast<framework::CObject*>(exception)) framework::CObject(*source);\n'),
    ('src/s3re/game/framework/win32_thread_execute.cpp',
     '    copy.vtable = vtables::kCObject;\n',
     '    ::new (static_cast<framework::CObject*>(&copy)) framework::CObject(source);\n'),
    (OBJECT_H,
     '#include <cstdint>\n',
     '#include "msvc6/virtual_class.h"\n\n#include <cstdint>\n'),
    (OBJECT_H,
     '// Win32::CObject: the root class (vtable only).\n'
     'struct CObject {\n'
     '    std::uint32_t vtable;  // +0x00\n',
     '// Win32::CObject: the root class (vtable only), a real C++ virtual class\n'
     '// (docs/virtual_classes_plan.md). The classes below it are converted one by\n'
     '// one: until then they are created in raw memory through their hooked\n'
     '// constructors, which store the vtable word themselves\n'
     '// (msvc6::StoreVtableWord), and are held by value only as\n'
     '// msvc6::ObjectBytes<X>. No copy assignment: C++ would leave the vtable word\n'
     '// out where a struct copy took it along.\n'
     'struct CObject {\n'
     '    S3RE_GAME_HEAP_OPERATORS\n'
     '    CObject();                              // 0x610320\n'
     '    CObject(const CObject& other);          // 0x610800\n'
     '    CObject& operator=(const CObject&) = delete;\n'
     '    virtual ~CObject() noexcept(false);     // 0x610330; slot 0: 0x60bfc0\n'),
    ('src/s3re/game/framework/win32_classes.cpp',
     'S3RE_HOOK(0x00610320, Win32_CObject_Construct,',
     'framework::CObject::CObject() {\n'
     '    S3RE_ORIGINAL_VTABLE(this, kCObject);\n'
     '}\n\n'
     'framework::CObject::CObject(const CObject& /*other*/) {\n'
     '    S3RE_ORIGINAL_VTABLE(this, kCObject);\n'
     '}\n\n'
     'framework::CObject::~CObject() noexcept(false) {\n'
     '    S3RE_ORIGINAL_VTABLE(this, kCObject);\n'
     '}\n\n'
     'S3RE_HOOK(0x00610320, Win32_CObject_Construct,'),
    ('src/s3re/game/framework/win32_classes.cpp',
     '    self->vtable = vtables::kCObject;\n    return self;\n',
     '    return ::new (self) CObject();\n'),
    ('src/s3re/game/framework/win32_classes.cpp',
     '    self->vtable = vtables::kCObject;\n',
     '    self->CObject::~CObject();\n'),
    ('src/s3re/game/framework/win32_structured_exception.cpp',
     'Win32_CObject_CopyConstruct(s3re::game::framework::CObject* self, void* /*edx*/, const void* /*other*/) {\n'
     '    self->vtable = vtables::kCObject;\n    return self;\n',
     'Win32_CObject_CopyConstruct(s3re::game::framework::CObject* self, void* /*edx*/, const void* other) {\n'
     '    return ::new (self) framework::CObject(*static_cast<const framework::CObject*>(other));\n'),
    ('src/s3re/game/framework/directx_input.cpp',   # templates: clang doesn't know the class
     '    exception->vtable = vtable;\n',
     '    msvc6::StoreVtableWord(exception, vtable);\n'),
    ('src/s3re/game/framework/win32_throwers.cpp',
     '    error->vtable = vtable;\n',
     '    msvc6::StoreVtableWord(error, vtable);\n'),
    ('src/s3re/game/graphics/drawer_surface_setup_tests.cpp',   # a drawer of random bytes on the heap
     'std::unique_ptr<CDrawer> drawer(new CDrawer);',
     'auto drawer = std::make_unique<msvc6::ObjectBytes<CDrawer>>();'),
    ('src/s3re/game/graphics/drawer_surface_setup_tests.cpp',
     'Run(Original_CDrawer_InitSurfaces, c, drawer.get(), start)',
     'Run(Original_CDrawer_InitSurfaces, c, drawer->get(), start)'),
    ('src/s3re/game/graphics/drawer_surface_setup_tests.cpp',
     'Run(candidate, c, drawer.get(), start)',
     'Run(candidate, c, drawer->get(), start)'),
    ('src/s3re/msvc6/virtual_class.h',
     '// A hooked constructor whose original stores the vtable after its last call\n',
     '// The bytes of an existing object, its vtable word included (a C++ copy would\n'
     '// make a new object with the vtable of its static type).\n'
     'template <typename T>\n'
     'ObjectBytes<T> BytesOf(const T& object) {\n'
     '    ObjectBytes<T> copy;\n'
     '    std::memcpy(copy.bytes, &object, sizeof(T));\n'
     '    return copy;\n'
     '}\n\n'
     '// A hooked constructor whose original stores the vtable after its last call\n'),
    ('tools/class_data.py',
     'CPP_CLASSES = {\n',
     'CPP_CLASSES = {\n'
     '    "Win32::CObject": ("::s3re::game::framework::CObject", "game/framework/object.h"),\n'),
]
# the only places that may create a CObject in C++ (--audit)
AUDIT_EXPECTED = {'src/s3re/game/framework/win32_classes.cpp',
                  'src/s3re/game/framework/win32_exception_copies.cpp',
                  'src/s3re/game/framework/win32_thread_execute.cpp',
                  'src/s3re/game/framework/win32_structured_exception.cpp'}


# ---------------------------------------------------------------- clang helpers
def file_offset(location):
    """(path, offset) where the text is written, also inside a macro's arguments."""
    f, line, column, offset = cindex.c_object_p(), ctypes.c_uint(), ctypes.c_uint(), ctypes.c_uint()
    cindex.conf.lib.clang_getFileLocation(location, ctypes.byref(f), ctypes.byref(line), ctypes.byref(column),
                                          ctypes.byref(offset))
    return (cindex.File(f).name.replace('\\', '/') if f else None), offset.value


def relative(path):
    return path[len(R) + 1:] if path and path.lower().startswith(R.lower() + '/src/') else None


def full_name(cursor):
    parts = []
    while cursor is not None and cursor.kind != K.TRANSLATION_UNIT:
        if cursor.spelling:
            parts.append(cursor.spelling)
        cursor = cursor.semantic_parent
    return '::'.join(reversed(parts))


def record_of(type_):
    type_ = type_.get_canonical()
    while type_.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY):
        type_ = type_.element_type.get_canonical()
    if type_.kind != T.RECORD:
        return None
    declaration = type_.get_declaration()
    return declaration.get_definition() or declaration


class Unit:
    """One translation unit: finds the places and the edits for them."""

    def __init__(self, path, tests):
        self.path, self.tests = path, tests
        self.unit = cindex.Index.create().parse(f'{R}/{path}', args=tu.F + [f'/I{R}/build/x86/_deps/detours-src/src'] + (
            ['/DS3RE_WITH_TESTS=1'] if tests else ['/DS3RE_WITH_TESTS=0', '/DS3RE_DIRECT_CALLS=1']))
        self.memo, self.built_fields, self.bytes_of = {}, set(), set()
        self.edits, self.notes, self.texts = set(), [], {}
        self.read, self.built_in = {}, set()  # headers to read; headers of built_fields

    def holds(self, type_):
        """'is' (derives from CObject), 'has' (holds one), else None."""
        record = record_of(type_)
        if record is None:
            return None
        key = record.get_usr()
        if key not in self.memo:
            self.memo[key] = None
            result = 'is' if full_name(record) in ROOTS else None
            for child in record.get_children():
                if result == 'is':
                    break
                if child.kind == K.CXX_BASE_SPECIFIER:
                    result = self.holds(child.type) or result
                elif child.kind == K.FIELD_DECL and child.get_usr() not in self.built_fields and self.holds(child.type):
                    result = result or 'has'
            self.memo[key] = result
        return self.memo[key]

    def is_object(self, type_):
        """A class of the original (not a test's struct around one)."""
        if not self.holds(type_):
            return False
        record = record_of(type_)
        if self.holds(type_) == 'is' or any(c.kind == K.CXX_BASE_SPECIFIER and self.is_object(c.type)
                                            for c in record.get_children()):
            return True
        return self.in_layout_header(record)

    def builds(self, type_):
        """What C++ does when it creates a type_: the first constructor or
        member initializer found (msvc6::ObjectBytes would drop it), or None."""
        record = record_of(type_)
        if record is None or full_name(record) in ROOTS:
            return None
        for child in record.get_children():
            if child.kind == K.CONSTRUCTOR:
                return f'{full_name(record)} has a constructor'
            if child.kind == K.FIELD_DECL and any(c.kind.is_expression() for c in child.get_children()) \
                    and not child.is_bitfield() and '=' in ''.join(t.spelling for t in child.get_tokens()):
                return f'{full_name(record)}::{child.spelling} has an initializer'
            if child.kind in (K.FIELD_DECL, K.CXX_BASE_SPECIFIER):
                found = self.builds(child.type)
                if found:
                    return found
        return None

    @staticmethod
    def in_layout_header(cursor):
        place = relative(file_offset(cursor.location)[0]) or ''
        return place.endswith('.h') and '_test' not in place

    def find_built_fields(self, cursor):
        """Members (deep) of classes that have constructors: C++ would build them."""
        for child in cursor.get_children():
            if child.kind in (K.NAMESPACE, K.UNEXPOSED_DECL, K.LINKAGE_SPEC):
                self.find_built_fields(child)
            elif child.kind in (K.STRUCT_DECL, K.CLASS_DECL) and child.is_definition() \
                    and self.in_layout_header(child):
                if full_name(child) not in ROOTS and any(c.kind == K.CONSTRUCTOR for c in child.get_children()):
                    self.mark_fields(child)

    def mark_fields(self, record):
        for field in record.get_children():
            if field.kind == K.FIELD_DECL and self.holds(field.type):
                if self.holds(field.type) == 'is':
                    self.built_fields.add(field.get_usr())
                    self.built_in.add(relative(file_offset(field.location)[0]))
                else:
                    self.mark_fields(record_of(field.type))
        # what was computed with these members still in place
        self.memo.clear()

    def text(self, path):
        if path not in self.texts:
            with open(f'{R}/{path}', 'rb') as f:
                self.texts[path] = f.read()
        return self.texts[path]

    def edit(self, path, start, end, new):
        self.edits.add((path, start, end, new))

    def note(self, cursor, what):
        path, offset = file_offset(cursor.extent.start)
        path = relative(path)
        if path:
            line = self.text(path)[:offset].count(b'\n') + 1
            self.notes.append((path, line, what))

    def span(self, cursor):
        path, start = file_offset(cursor.extent.start)
        _, end = file_offset(cursor.extent.end)
        return relative(path), start, end

    # ------------------------------------------------ declarations
    def declares_bytes(self, cursor, parents):
        if cursor.kind == K.VAR_DECL:
            return self.is_object(cursor.type)
        if cursor.kind != K.FIELD_DECL or not self.is_object(cursor.type):
            return False
        if cursor.get_usr() in self.built_fields:
            return True
        # a member of a test's (or a function's) struct that is created somewhere
        if self.in_layout_header(cursor):
            return False
        return cursor.semantic_parent.get_usr() in self.created

    def find_created(self, cursor):
        """Records that a variable, member or `new` creates by value."""
        for child in cursor.get_children():
            if cursor.kind == K.TRANSLATION_UNIT and not self.worth_reading(child):
                continue
            if child.kind in (K.VAR_DECL, K.CXX_NEW_EXPR):
                type_ = child.type.get_pointee() if child.kind == K.CXX_NEW_EXPR else child.type
                self.add_created(type_)
            elif child.kind == K.CALL_EXPR and 'make_unique' in child.spelling:
                for k in range(max(child.type.get_num_template_arguments(), 0)):
                    self.add_created(child.type.get_template_argument_type(k))
            self.find_created(child)

    def add_created(self, type_):
        record = record_of(type_)
        if record is None or record.get_usr() in self.created or not self.holds(type_):
            return
        self.created.add(record.get_usr())
        for field in record.get_children():
            if field.kind == K.FIELD_DECL or field.kind == K.CXX_BASE_SPECIFIER:
                self.add_created(field.type)

    def change_declaration(self, cursor):
        path, start, _ = self.span(cursor)
        name = file_offset(cursor.location)[1]
        if path is None:
            return
        self.bytes_of.add(cursor.get_usr())
        dropped = self.builds(cursor.type)
        if dropped:
            self.note(cursor, f'ObjectBytes no longer runs C++ construction: {dropped}')
        text = self.text(path)[start:name].decode('utf-8')
        if not text:
            return   # `CX a{}, b{};`: the type was changed with the first
        m = re.match(r'(?:(?:static|const|constexpr|inline|alignas\(\d+\))\s+)*', text)
        type_text = text[m.end():]
        if ',' in type_text:   # a second declarator: the type was changed with the first
            type_text = type_text.split(',')[0]
            type_text = re.match(r'[\w:]+', type_text)[0]
        type_text = type_text.rstrip()
        if not re.fullmatch(r'[\w:<>]+', type_text):
            self.note(cursor, f'declaration not understood: {text!r}')
            return
        at = start + len(text[:m.end()].encode())
        aligned = re.search(rb'alignas\(4\) $', self.text(path)[:at])   # ObjectBytes is aligned itself
        if aligned:
            self.edit(path, aligned.start(), at, '')
        self.edit(path, at, at + len(type_text), f'msvc6::ObjectBytes<{type_text}>')

    # ------------------------------------------------ uses
    @staticmethod
    def through(cursor):
        """The expression inside parentheses and implicit conversions."""
        while cursor.kind in TRANSPARENT:
            children = list(cursor.get_children())
            if len(children) != 1:
                break
            cursor = children[0]
        return cursor

    def is_bytes(self, cursor):
        """Whether this expression names an object that is an ObjectBytes now."""
        cursor = self.through(cursor)
        if cursor.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR):
            referenced = cursor.referenced
            return (referenced is not None and referenced.get_usr() in self.bytes_of
                    and record_of(cursor.type) is not None and cursor.type.get_canonical().kind == T.RECORD)
        if cursor.kind == K.ARRAY_SUBSCRIPT_EXPR:
            base = self.through(next(cursor.get_children()))
            referenced = base.referenced if base.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) else None
            return referenced is not None and referenced.get_usr() in self.bytes_of
        return False

    def is_root_vtable(self, cursor):
        if cursor.kind != K.MEMBER_REF_EXPR or cursor.spelling != 'vtable' or cursor.referenced is None:
            return False
        return full_name(cursor.referenced.semantic_parent) in ROOTS

    def pointer_to_base(self, member):
        """Edits that turn `B.m` / `B->m` up to and including `m` into a pointer
        to B; returns (path, start, end of the member)."""
        path, start, end = self.span(member)
        children = list(member.get_children())
        if path is None or not children:
            self.note(member, 'vtable of an implicit this')
            return None
        base = children[0]
        base_end = self.span(base)[2]
        arrow = self.text(path)[base_end:end].decode().strip().startswith('->')
        if arrow:
            self.edit(path, base_end, end, '')
        elif self.is_bytes(base):
            self.edit(path, base_end, end, '.get()')
        else:
            self.edit(path, start, start, '&')
            self.edit(path, base_end, end, '')
        return path, start, end

    def worth_reading(self, child):
        """A declaration at file level of the file itself, or of a header where
        something can change."""
        path = relative(file_offset(child.location)[0])
        if not path:
            return False
        if path not in self.read:
            text = self.text(path)
            self.read[path] = (path == self.path or '_test' in path or re.search(rb'(?:->|\.)vtable\b', text) is not None
                               or path in self.built_in)
        return self.read[path]

    def visit(self, cursor, parents):
        for child in cursor.get_children():
            if cursor.kind == K.TRANSLATION_UNIT and not self.worth_reading(child):
                continue
            self.expression(child, parents + [cursor])
            self.visit(child, parents + [cursor])

    def expression(self, cursor, parents):
        if cursor.kind == K.BINARY_OPERATOR:
            left, right = (list(cursor.get_children()) + [None, None])[:2]
            if left is not None and self.is_root_vtable(left):
                path, start, end = self.span(cursor)
                left_end, right_start = self.span(left)[2], self.span(right)[1]
                self.stores.add(left.hash)
                self.pointer_to_base(left)
                self.edit(path, start, start, 'msvc6::StoreVtableWord(')
                self.edit(path, left_end, right_start, ', ')
                self.edit(path, end, end, ')')
            return
        if self.is_root_vtable(cursor):
            if cursor.hash not in self.stores:
                place = self.pointer_to_base(cursor)
                if place:
                    self.edit(place[0], place[1], place[1], 'msvc6::VtableWord(')
                    self.edit(place[0], place[2], place[2], ')')
            return
        if cursor.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR, K.ARRAY_SUBSCRIPT_EXPR) and self.is_bytes(cursor):
            self.object_use(cursor, parents)
        elif cursor.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) and cursor.referenced is not None \
                and cursor.referenced.get_usr() in self.bytes_of:
            outer = [p for p in parents if p.kind not in TRANSPARENT]
            if not outer or outer[-1].kind not in (K.ARRAY_SUBSCRIPT_EXPR, K.CXX_UNARY_EXPR):
                self.note(cursor, 'an array of objects used as a whole')

    def object_use(self, cursor, parents):
        path, start, end = self.span(cursor)
        if path is None:
            return
        outer = [p for p in parents if p.kind not in TRANSPARENT]
        parent = outer[-1]
        if parent.kind == K.MEMBER_REF_EXPR:
            if self.is_root_vtable(parent):
                return   # pointer_to_base did it
            member = self.text(path)[end:end + 8].decode('utf-8', 'replace')
            if member.startswith('.'):
                self.edit(path, end, end + 1, '->')
            else:
                self.note(cursor, 'member access not understood')
            return
        if parent.kind == K.UNARY_OPERATOR:
            at = self.span(parent)[1]
            if self.text(path)[at:at + 1] == b'&':
                self.edit(path, at, at + 1, '')
                self.edit(path, end, end, '.get()')
                return
        if parent.kind == K.CXX_UNARY_EXPR:   # sizeof
            return
        if parent.kind == K.CALL_EXPR and parent.spelling == 'operator=':
            sides = [c for c in parent.get_children() if self.through(c).kind != K.DECL_REF_EXPR
                     or self.through(c).spelling != 'operator=']
            other = [c for c in sides if self.through(c).hash != cursor.hash]
            if any(self.is_bytes(c) for c in other):
                return
            if self.span(parent)[1] == start and len(other) == 1:   # x = *p
                _, a, b = self.span(other[0])
                self.edit(path, a, a, 'msvc6::BytesOf(')
                self.edit(path, b, b, ')')
                return
        if parent.kind == K.CALL_EXPR and len(outer) > 1 and outer[-2].kind in (K.VAR_DECL, K.FIELD_DECL) \
                and outer[-2].get_usr() in self.bytes_of:
            return   # X a = b;
        self.edit(path, start, start, '*')
        self.edit(path, end, end, '.get()')

    def initializers(self, cursor):
        """`CX a = *p;` (a copy of an object that is not an ObjectBytes)."""
        for child in cursor.get_children():
            inner = self.through(child)
            if inner.kind == K.CALL_EXPR and record_of(inner.type) is not None:
                arguments = list(inner.get_arguments())
                if len(arguments) == 1 and not self.is_bytes(arguments[0]) and self.holds(arguments[0].type) \
                        and self.through(arguments[0]).kind != K.CALL_EXPR:
                    path, a, b = self.span(arguments[0])
                    self.edit(path, a, a, 'msvc6::BytesOf(')
                    self.edit(path, b, b, ')')

    def declarations(self, cursor, parents):
        for child in cursor.get_children():
            if cursor.kind == K.TRANSLATION_UNIT and not self.worth_reading(child):
                continue
            if child.kind in (K.VAR_DECL, K.FIELD_DECL) and self.declares_bytes(child, parents):
                self.change_declaration(child)
                self.byte_declarations.append(child)
            if child.kind == K.CXX_NEW_EXPR and self.is_object(child.type.get_pointee()):
                self.note(child, f'new {child.type.get_pointee().spelling}')
            if child.kind == K.CXX_DELETE_EXPR:
                type_ = next(child.get_children()).type.get_canonical()
                if type_.kind == T.POINTER and self.holds(type_.get_pointee()) == 'has':
                    self.note(child, f'delete of {type_.spelling}: no virtual destructor')
            self.declarations(child, parents + [cursor])

    def run(self):
        self.created, self.stores, self.byte_declarations = set(), set(), []
        self.find_built_fields(self.unit.cursor)
        self.find_created(self.unit.cursor)
        self.declarations(self.unit.cursor, [])
        for declaration in self.byte_declarations:
            self.initializers(declaration)
        self.visit(self.unit.cursor, [])
        errors = [str(d).replace('\\', '/').replace(R + '/', '') for d in self.unit.diagnostics if d.severity >= 4]
        return self.edits, self.notes, errors


def subtree_names():
    """By name only (to choose the files worth parsing): the classes below
    CObject and the structs that have one as a member."""
    names, bodies = {'CObject'}, []
    for path in glob.glob(f'{R}/src/**/*.*', recursive=True):
        if path.endswith(('.h', '.cpp')) and not path.endswith('_methods.h'):
            with open(path, encoding='utf-8') as f:
                text = f.read()
            bodies += re.findall(r'^ *(?:struct|class) (\w+)([^;{]*)\{(.*?)^ *\};', text, re.M | re.S)
    while True:
        known = re.compile(r'\b(?:' + '|'.join(names) + r')\b(?!\s*[*&(>])')
        more = {name for name, bases, body in bodies if name not in names
                and (known.search(bases) or re.search(r'^\s*(?:alignas\(\d+\) )?(?:\w+::)*(?:' + '|'.join(names) + r')\s+\w+[;\[{ ]',
                                                      body, re.M))}
        if not more:
            return names
        names |= more


def analyse(job):
    return job, Unit(*job).run()


# ---------------------------------------------------------------- applying
def apply_edits(path, edits):
    with open(f'{R}/{path}', 'rb') as f:
        text = f.read()
    # at one place: closing insertions of inner expressions, then deletions
    # and replacements; openings keep `StoreVtableWord(` before `&`
    order = {'msvc6::StoreVtableWord(': 0, 'msvc6::VtableWord(': 0, '&': 1, '*': 1}
    result, position = [], 0
    for start, end, new in sorted(edits, key=lambda e: (e[0], e[1], order.get(e[2], 2 if e[2] != ')' else 3))):
        if start < position:
            raise SystemExit(f'{path}: overlapping edits at offset {start}: {text[start - 40:end + 40]!r}')
        result += [text[position:start], new.encode()]
        position = end
    text = b''.join(result + [text[position:]])
    include = b'#include "msvc6/virtual_class.h"\n'
    if include not in text and path != OBJECT_H and b'msvc6::' in b''.join(e[2].encode() for e in edits):
        text = add_include(text, include)
    with open(f'{R}/{path}', 'wb') as f:
        f.write(text)


def add_include(text, include):
    """After the last project include that sorts before it, in the block of the
    \"game/...\" / \"msvc6/...\" includes."""
    lines = text.split(b'\n')
    project = [k for k, line in enumerate(lines) if re.match(rb'#include "(game|msvc6)/', line)]
    before = [k for k in project if lines[k] < include.strip()]
    if not project:
        return text
    at = before[-1] + 1 if before else project[0]
    # stay in the first block: test sections have their own includes
    first = [k for k in project if k == project[0] or all(l.startswith(b'#include') for l in lines[project[0]:k])]
    if at > first[-1] + 1:
        at = first[-1] + 1
    return b'\n'.join(lines[:at] + [include.strip()] + lines[at:])


def root_edits(write):
    texts, before = {}, {}
    for path, old, new in ROOT_EDITS:   # in this order: the shorter texts come after the longer ones
        if path not in texts:
            with open(f'{R}/{path}', encoding='utf-8', newline='') as f:
                texts[path] = before[path] = f.read()
        if texts[path].count(old) == 1:
            texts[path] = texts[path].replace(old, new)
        else:
            print(f'BY HAND {path}: {texts[path].count(old)} times: {old.splitlines()[0]!r} ...')
    if write:
        for path, text in texts.items():
            with open(f'{R}/{path}', 'w', encoding='utf-8', newline='') as f:
                f.write(text)


def convert(write, only_deletes):
    files = [f.replace('\\', '/') for f in glob.glob(f'{R}/src/**/*.cpp', recursive=True)]
    files = [f[len(R) + 1:] for f in files if 'virtual ~CObject' not in f]
    jobs = []
    relevant = re.compile(r'\bvtable\b|\b(?:' + '|'.join(subtree_names()) + r')\b(?!\s*[*&(:])')
    for path in files:
        with open(f'{R}/{path}', encoding='utf-8') as f:
            text = f.read()
        if not relevant.search(text):
            continue
        jobs.append((path, True))
        if 'DIRECT_CALLS' in text or '!S3RE_WITH_TESTS' in text:
            jobs.append((path, False))
    edits, notes, broken = collections.defaultdict(set), set(), []
    with Pool(WORKERS) as pool:
        for (path, tests), (found, remarks, errors) in pool.imap_unordered(analyse, jobs, chunksize=6):
            for file, start, end, new in found:
                edits[file].add((start, end, new))
            notes |= set(remarks)
            if errors:
                broken.append((path, errors[0]))
    if only_deletes:
        for note in sorted(n for n in notes if n[2].startswith('delete')):
            print('%s:%d: %s' % note)
        return 0
    with open(f'{R}/{OBJECT_H}', encoding='utf-8') as f:
        converted = 'virtual ~CObject' in f.read()
    handled = {path for path, _, _ in ROOT_EDITS}
    count = collections.Counter()
    for path in sorted(edits):
        for start, end, new in edits[path]:
            count[re.sub(r'<.*', '', new) or 'removed'] += 1
    for path, line, what in sorted(notes):
        print(f'LOOK {path}:{line}: {what}')
    for path, error in sorted(broken):
        print(f'NOT PARSED {path}: {error[:160]}')
    print(f'{sum(map(len, edits.values()))} edits in {len(edits)} files:', dict(count.most_common()))
    if write and not converted:
        # clang's edits are offsets in the unchanged text, so they come first;
        # what ROOT_EDITS replaces is left to it
        for path in edits:
            if path not in handled:
                apply_edits(path, edits[path])
        for path in handled & set(edits):
            keep = root_places(path)
            apply_edits(path, {e for e in edits[path] if not any(a <= e[0] < b or a < e[1] <= b for a, b in keep)})
        root_edits(True)
    elif not converted:
        root_edits(False)
    return 0


def root_places(path):
    """Byte ranges that ROOT_EDITS replaces in the file."""
    with open(f'{R}/{path}', 'rb') as f:
        text = f.read()
    places = []
    for file, old, _ in ROOT_EDITS:
        if file == path and 'vtable = ' in old:
            at = -1
            while (at := text.find(old.encode(), at + 1)) >= 0:
                places.append((at, at + len(old.encode())))
    return places


# ---------------------------------------------------------------- the audit
def audit():
    """Compile everything in a copy of the sources whose CObject can't be
    created in C++. (A copy: an include directory in front of src/s3re doesn't
    work, MSVC looks next to the including files first.)"""
    copy = f'{R}/build/typing/audit'
    shutil.rmtree(copy, ignore_errors=True)
    shutil.copytree(f'{R}/src', f'{copy}/src', ignore=lambda folder, names: [
        n for n in names if os.path.isfile(f'{folder}/{n}') and not n.endswith(('.h', '.cpp', '.inc', '.hpp'))])
    with open(f'{R}/{OBJECT_H}', encoding='utf-8') as f:
        text = f.read()
    changed = re.sub(r'CObject\(\);[^\n]*', 'CObject() = delete;', text, count=1)
    changed = re.sub(r'CObject\(const CObject& other\);[^\n]*', 'CObject(const CObject& other) = delete;', changed, count=1)
    if changed.count('= delete;') != 3:
        raise SystemExit('audit: object.h is not as expected (run --write first)')
    with open(f'{copy}/{OBJECT_H}', 'w', encoding='utf-8') as f:
        f.write(changed)
    tools = sorted(glob.glob('C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.50*'))[-1]
    kit = sorted(glob.glob('C:/Program Files (x86)/Windows Kits/10/Include/10.*'))[-1]
    environment = dict(os.environ, INCLUDE=';'.join([f'{tools}/include', *(f'{kit}/{d}' for d in ('ucrt', 'um', 'shared', 'winrt'))]))
    detours = f'{R}/build/x86/_deps/detours-src/src'
    files = [f.replace('\\', '/') for f in glob.glob(f'{copy}/src/s3re/**/*.cpp', recursive=True)]

    def compile_one(job):
        path, direct = job
        flags = ['/DS3RE_WITH_TESTS=0', '/DS3RE_DIRECT_CALLS=1'] if direct else ['/DS3RE_WITH_TESTS=1']
        command = [f'{tools}/bin/Hostx64/x86/cl.exe', '/nologo', '/Zs', '/TP', '/std:c++20', '/EHsc', '/utf-8', '/W0',
                   '/D_WINDLL', '/D_MBCS', '/DWIN32', '/D_WINDOWS', '/DWIN32_LEAN_AND_MEAN', '/DNOMINMAX', '/Ds3re_EXPORTS',
                   *flags, f'/I{copy}/src/s3re', f'/I{copy}/src', f'/I{detours}', path]
        run = subprocess.run(command, capture_output=True, text=True, errors='replace', env=environment, check=False)
        return path[len(copy) + 1:], sorted({line.replace('\\', '/').replace(copy + '/', '') for line in run.stdout.splitlines()
                                          if ' error ' in line})
    unexpected, expected = 0, 0
    with ThreadPoolExecutor(WORKERS) as pool:
        for path, errors in pool.map(compile_one, [(f, d) for f in files for d in (False, True) if not (d and f.endswith('_tests.cpp'))]):
            if path in AUDIT_EXPECTED:
                expected += len(errors)
                continue
            for error in errors:
                unexpected += 1
                print(error[:230])
    print(f'audit: {len(files)} files, {expected} expected errors in {len(AUDIT_EXPECTED)} files, {unexpected} unexpected')
    return 1 if unexpected else 0


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--write', action='store_true')
    parser.add_argument('--audit', action='store_true')
    parser.add_argument('--deletes', action='store_true')
    options = parser.parse_args()
    sys.exit(audit() if options.audit else convert(options.write, options.deletes))
