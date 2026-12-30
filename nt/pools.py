"""Diagnostic: diff the string literals of the reference and the compiled OLTMAIN and OLTMAGIC units."""
import difflib
import sys
from config import HERE, TARGET
from disasm import Dll, IMAGE
from omf import OMF


def split(b):
    return [x.decode('latin-1') for x in bytes(b).split(b'\0')]


def target():
    d = Dll(TARGET)
    b = d.image[0x41d000 - IMAGE:0x424a50 - IMAGE]
    a = b.index(b'Acid Slug\0')
    c = b.index(b'Acid Slug\0', a + 1)
    return a, split(b[a:0x41000]), c, split(b[c:])


if __name__ == '__main__':
    a, _, c, magic = target()
    d = Dll(TARGET)
    base = 0x41d000 - IMAGE
    main = split(d.image[base + a:base + c])
    for unit, want in (('OLTMAIN', main), ('OLTMAGIC', magic)):
        o = OMF(HERE / 'OBJ' / (unit + '.obj'))
        data = next(s for s in o.segs if s and s['class'] == 'DATA' and s['size'])['data']
        have = split(data[data.index(b'Acid Slug\0'):])
        print(unit, len(want), len(have))
        for l in difflib.unified_diff(want, have, 'reference', 'built', lineterm='', n=1):
            print(repr(l)[:200])
