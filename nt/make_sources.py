"""Write the eight C translation units of the byte-exact ELWOLT.DLL link.

One unit per original source file: OLTMAIN, OLTMAGIC, OLTMAP1-3, OLTMON1-3.
Each unit holds, in the address order of the archived image,

  * its initialised tables, with the types src/port.h declares, text as
    string literals and routines by name;
  * its uninitialised storage;
  * its function sources, copied from src/functions/.

BCC32 -d pools the string literals of a unit behind its tables in order of
first use and merges repeats, so the literals stay inside the tables and
functions that use them.  The compiler places uninitialised storage in order
of first declaration; port.h declares it in another order, so a unit reads
port.h with the names of its own storage out of the way.

host.h and port.h are written here too: the headers of src/ with the types
of HEADER_TYPES, which the SDK or the NT image shows, in place of byte arrays.

The function sources that name pool text by address get the text back as a
literal.  This tool prints none of the image's text.
"""
from pathlib import Path
import json
import re
import sys

from config import HERE, ROOT, TARGET
sys.path.insert(0, '/home/retroreverse/agent/dedos/reconstructions/lord-nt-decomp/vendor')
import pefile

import typed_data
from typed_data import Misfit, c_float, c_int, c_string, declare, layout, size_of

typed_data.SKIP_WORDS.add('__import')     # Borland's dllimport keyword

IMAGE = 0x400000
PACK = 4
UNITS = ['OLTMAIN', 'OLTMAGIC', 'OLTMAP1', 'OLTMAP2', 'OLTMAP3',
         'OLTMON1', 'OLTMON2', 'OLTMON3']
UNIT_START = [0x40115c, 0x411030, 0x418edc, 0x419554, 0x419be4,
              0x41a274, 0x41a528, 0x41a814, 0x41ab00]
TABLES = {'OLTMAIN': (0x41c0c8, 0x41f2fb), 'OLTMAGIC': (0x420a10, 0x423da0)}
BSS_START = 0x425438
BSS = [BSS_START, 0x426efc, 0x426efc, 0x435f20, 0x444f44,
       0x453f68, 0x461a28, 0x46f4e8, 0x47cfa8]
POOLS = {'nt_main_literals': 0x41f2fb, 'nt_magic_literals': 0x423da0}

# Types the SDK or the NT image shows and the headers of src/ do not state.
# host.h: struct usracc is the Worldgroup SDK's (USTRUCTS.H), up to birthd.
USRACC = """struct usracc {                  /* Worldgroup SDK, USTRUCTS.H */
    char userid[30], psword[10], usrnam[30];
    char usrad1[30], usrad2[30], usrad3[30], usrad4[30], usrpho[16];
    char systyp, usrprf, ansifl, scnwid, scnbrk, scnfse, age, sex;
    unsigned short credat, usedat;
    short csicnt, flags, access[7];
    long emllim;
    char prmcls[16], curcls[16];
    long timtdy;
    unsigned short daystt, fgvdys;
    long creds, totcreds, totpaid;
    char birthd[9];
};"""
# The table nt_activation_prepare reads: for each of the eight letters, places
# in the registration number (digit_*) and the numbers it multiplies or adds.
RECIPE = """struct license_recipe {
  struct { char digit_a, digit_b, factor, digit_c; } letter0;
  struct { char digit_a, factor_a, digit_b, factor_b, digit_c, factor_c; } letter1;
  struct { char digit_a, factor_a, digit_b, digit_c, addend; } letter2;
  struct { char digit_a, digit_b, digit_c, digit_d, factor_d; } letter3;
  struct { char digit_a, digit_b, factor_b, digit_c; } letter4;
  struct { char digit_a, factor_a, digit_b, addend; } letter5;
  struct { char digit_a, digit_b; } letter6;
  struct { char digit_a, digit_b, digit_c; } letter7;
  struct { char first, second; } unread;      /* no function reads these two */
};"""
# No function refers to oltmain_v3902, so its members are inferred from space:
# 20 bytes in the 16-bit DLL and 24 here.  Of int and long (or pointer) cells
# only two ints and four longs give both sizes; char[20] does not reach log_user.
UNREFERENCED = 'struct unreferenced_cells { long longs[4]; int ints[2]; };'
HEADER_TYPES = {
    'host.h': [('struct usracc { char userid[30]; char unused[49]; char sex; };', USRACC)],
    'port.h': [
        # two bytes in the 16-bit DLL, four here, between ints: an int
        ('  char unk_0x5AA[4];        \n', '  int unk_0x5AA;            \n'),
        # magic_drink has 24-byte records: the NT record has no unk_0x0D
        ('  int unk_0x0D;  \n', ''),
        ('extern char oltmain_v3902[20];',
         UNREFERENCED + '\nextern struct unreferenced_cells oltmain_v3902;'),
        ('extern char nt_license_recipe[], nt_registration_code[], nt_main_literals[];',
         RECIPE + '\nextern struct license_recipe nt_license_recipe;\n'
         'extern char nt_registration_code[9];       /* eight letters and the NUL */\n'
         'extern char nt_main_literals[];'),
    ],
}
EXTRA_ADDRESS = {'oltmain_v3902': 0x425dbc}
# The function sources spell the same objects with casts and byte offsets.
FOOD_RECORD = 'struct nt_food_record { char name[13]; int price; int amount; };\n'
FOOD_CAST = '((struct nt_food_record *)magic_drink)'
SEX_RECORD = 'struct nt_usracc { char reserved[213]; char sex; };\n'
SEX_CAST = '((struct nt_usracc *)othuap)'
# Functions whose own source file hides a header declaration of these names.
HIDDEN = {'OLTMAIN': ['olt_input', 'olt_injoth', 'btuibw', 'btuoba', 'hdlinp']}
FORWARD = {'OLTMAIN': ['short olt_input(void);', 'short olt_injoth(void);']}
# Second names of one object in the function sources.  A unit has one symbol
# for the object; ADJUSTED gives the compiler the same register choice by
# other means: never evaluated references that raise the register priority of
# a variable (as src/ itself does), or an equivalent statement form.
VIEWS = {'player_fields_0': 'player_rec', 'wall_vdaptr': 'vdaptr'}
for _n in '123':
    for _v in ('row', 'col', 'state'):
        VIEWS['oltmap%s_port_%s_view' % (_n, _v)] = 'oltmap%s_world' % _n

PORT_HINT = ('  int i;\n', '  int i;\n\n  /* BC5 register-priority hints; this block is never evaluated. */\n'
             '  if (0) {\n    (void)row;\n    (void)row;\n    (void)col;\n    (void)col;\n  }\n')
ADJUSTED = {
    'oltprncha': ('  if (0) {\n    (void)j;\n    (void)j;\n',
                  '  if (0) {\n    (void)i;\n    (void)j;\n    (void)j;\n'),
    'cast_break_wall': ('    } else {\n', '    }\n    {\n'),      # the first branch returns
    'port_at_world_0_6': PORT_HINT,
    'port_at_world_7_13': PORT_HINT,
    'port_at_world_14_20': PORT_HINT,
}

pe = pefile.PE(str(TARGET))
image = pe.get_memory_mapped_image()
relocated = {IMAGE + e.rva for block in pe.DIRECTORY_ENTRY_BASERELOC
             for e in block.entries if e.type == 3}


def header(name):
    """A header of src/ with the types of HEADER_TYPES."""
    text = (ROOT / 'src' / name).read_text()
    for before, after in HEADER_TYPES[name]:
        assert text.count(before) == 1, before
        text = text.replace(before, after)
    return text


HEADER = header('port.h')


def get(a, b):
    return image[a - IMAGE:b - IMAGE]


def text_at(va):
    return get(va, image.index(b'\0', va - IMAGE) + IMAGE)


def load_functions():
    rows = []
    for line in (ROOT / 'analysis/functions.tsv').read_text().splitlines()[1:]:
        va, _, _, category, symbol, source, _ = (line.split('\t') + [''] * 7)[:7]
        if category == 'module':
            rows.append((int(va, 16), symbol[1:], ROOT / source.replace('\\', '/')))
    return sorted(rows)


FUNCTIONS = load_functions()
ROUTINE = {va: name for va, name, _ in FUNCTIONS}
db = typed_data.TypeDB(int_size=4, default_pack=PACK)
db.read(header('host.h'))
db.read(HEADER)
ADDRESS = {n[1:]: va for n, va in
           json.loads((ROOT / 'analysis/port-symbols.json').read_text()).items()}
ADDRESS.update(EXTRA_ADDRESS)


def objects(first, last):
    """The named objects of an address range, with their types; checks that they fill it."""
    rows = sorted((va, name, db.decls[name][0]) for name, va in ADDRESS.items()
                  if first <= va < last and name not in VIEWS and name not in POOLS)
    at = first
    for va, name, kind in rows:
        size = size_of(kind, PACK)
        gap = va - at
        assert 0 <= gap < 4, (name, hex(va), hex(at))
        assert not any(get(at, va)) or first >= BSS_START, name
        at = va + size
    assert 0 <= last - at < 4, (hex(at), hex(last))
    return rows


# ------------------------------------------------------------ initialisers

def value(kind, va):
    """One C initialiser that gives exactly the bytes of the image at va."""
    size = size_of(kind, PACK)
    blob = get(va, va + size)
    if kind[0] == 'ptr':
        word = int.from_bytes(blob, 'little')
        if va not in relocated:
            if word:
                raise Misfit('pointer without a relocation at %x' % va)
            return '0'
        if word in ROUTINE:
            return ROUTINE[word]
        return c_string(text_at(word))
    if any(cell in relocated for cell in range(va, va + size)) and kind[0] in ('int', 'flt'):
        raise Misfit('relocated scalar at %x' % va)
    if kind[0] == 'flt':
        return c_float(blob)
    if kind[0] == 'int':
        return c_int(int.from_bytes(blob, 'little'), kind[2], kind[3])
    if kind[0] == 'arr':
        if kind[1][0] == 'int' and kind[1][2] == 1:
            body = blob.rstrip(b'\0')
            if b'\0' in body:
                raise Misfit('text after the end of a string at %x' % va)
            return c_string(body, '      ').strip('\n ')
        one = size_of(kind[1], PACK)
        items = [value(kind[1], va + i * one) for i in range(kind[2])]
        return '{ ' + ', '.join(items) + ' }'
    out, at = [], va
    for name, member, offset in members(kind):
        if any(get(at, va + offset)):
            raise Misfit('padding is not zero at %x' % at)
        out.append(value(member, va + offset))
        at = va + offset + size_of(member, PACK)
    if any(get(at, va + size)):
        raise Misfit('padding is not zero at %x' % at)
    return '{ ' + ', '.join(out) + ' }'


def members(kind):
    offset = 0
    for name, member in kind[1].members:
        align = typed_data.align_of(member, PACK)
        offset = (offset + align - 1) & -align
        yield name, member, offset
        offset += size_of(member, PACK)


def wrapped(text, indent='    ', width=96):
    """Break a one-line initialiser at commas outside string literals."""
    out, line = [], ''
    for piece in re.findall(r'(?:"(?:[^"\\]|\\.)*"|[^",])+,?\s*', text):
        if line and len(line) + len(piece.rstrip()) > width:
            out.append(line.rstrip())
            line = indent + '  '
        line += piece
    return '\n'.join(out + [line.rstrip()])


def declaration(name, kind):
    """The declaration the shared header gives a name, else one from its type."""
    match = re.search(r'^extern\s+([^;,()]*\b%s\b[^;,()]*);' % re.escape(name), HEADER, re.M)
    return ' '.join(match.group(1).split()) if match else declare(kind, name)


def definition(va, name, kind):
    head = declaration(name, kind) + ' = '
    if kind[0] == 'arr' and kind[1][0] in ('struct', 'ptr'):
        one = size_of(kind[1], PACK)
        rows = [wrapped('    ' + value(kind[1], va + i * one)) for i in range(kind[2])]
        return head + '{\n' + ',\n'.join(rows) + '\n};'
    return head + wrapped(value(kind, va)) + ';'


# --------------------------------------------------------------- functions

RECIPE_MEMBERS = ['%s.%s' % (letter, member) for letter, kind in
                  db.decls['nt_license_recipe'][0][1].members for member, _ in kind[1].members]


def typed(text):
    """Name members where the source casts an object or counts bytes in it."""
    text = text.replace(FOOD_RECORD, '').replace(FOOD_CAST, 'magic_drink')
    text = text.replace(SEX_RECORD, '').replace(SEX_CAST, 'othuap')
    return re.sub(r'\bnt_license_recipe\[(\d+)\]',
                  lambda m: 'nt_license_recipe.' + RECIPE_MEMBERS[int(m.group(1))], text)


def literals(body, name):
    """Pool text the source names by address, as the literal it is."""
    def quoted(base, offset):
        return c_string(text_at(POOLS[base] + int(offset, 16)), '        ')
    body = re.sub(r'\((nt_(?:main|magic)_literals)\+(0x[0-9a-f]+)\)',
                  lambda m: quoted(m.group(1), m.group(2)), body)
    if name == 'init__oltini':
        body, n = re.subn(r'^ *char \*text=nt_main_literals;\n', '', body, flags=re.M)
        body, k = re.subn(r'^ *\(void\)text;\n', '', body, flags=re.M)
        assert n == k == 1
        body = re.sub(r'\btext\+(0x[0-9a-f]+)', lambda m: quoted('nt_main_literals', m.group(1)), body)
    body = re.sub(r'\bnt_demo_\w+', lambda m: c_string(text_at(ADDRESS[m.group(0)]), '            '), body)
    assert not re.search(r'nt_(?:main|magic)_literals|nt_demo_', body), name
    return body


def unit_text(index):
    unit = UNITS[index]
    functions = [f for f in FUNCTIONS if UNIT_START[index] <= f[0] < UNIT_START[index + 1]]
    tables = objects(*TABLES[unit]) if unit in TABLES else []
    storage = objects(BSS[index], BSS[index + 1]) if BSS[index] < BSS[index + 1] else []
    names = [row[1] for row in tables + storage]
    hidden = HIDDEN.get(unit, []) + [n for n in names if re.search(r'\b%s\b' % n, HEADER)]
    out = ['/* %s.C: generated by make_sources.py from src/ and the archived image. */' % unit]
    out += ['#define %s %s__port' % (n, n) for n in hidden]
    out += ['#include "port.h"']
    out += ['#undef ' + n for n in hidden]
    out += ['#include "messages.h"', '']
    out += FORWARD.get(unit, [])
    if tables:
        out += ['/* Initialised tables. */']
        out += [definition(*row) + '\n' for row in tables]
    if storage:
        out += ['/* Uninitialised storage. */']
        out += [declaration(name, kind) + ';' for _, name, kind in storage]
    own = [f[2].read_text() for f in functions]
    used = [v for v in VIEWS if any(re.search(r'\b%s\b' % v, t) for t in own)]
    out += ['#define %s %s' % (v, VIEWS[v]) for v in used]
    for (va, name, path), text in zip(functions, own):
        text = typed(literals(text.lstrip('\ufeff'), name))
        if name in ADJUSTED:
            before, after = ADJUSTED[name]
            assert text.count(before) == 1, name
            text = text.replace(before, after)
        for view in used:                   # its object is defined above
            text = re.sub(r'^extern (?:struct \w+|char \* __import) %s(?:\[\d+\])?;\n' % view, '', text, flags=re.M)
        out += ['', '/* %08X */' % va, text.rstrip('\n')]
    return '\n'.join(out) + '\n', len(functions)


def main():
    total = 0
    for name in HEADER_TYPES:
        (HERE / name).write_text('/* Generated by make_sources.py from src/%s. */\n' % name + header(name))
    for index, unit in enumerate(UNITS):
        text, count = unit_text(index)
        (HERE / (unit + '.C')).write_text(text, encoding='latin1')
        total += count
    assert total == len(FUNCTIONS) == 271
    print('units', len(UNITS), 'functions', total)


if __name__ == '__main__':
    main()
