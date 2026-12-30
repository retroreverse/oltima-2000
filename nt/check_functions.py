"""Diagnostic: where each function landed in the linked DLL, and whether its
bytes equal the archived image there."""
import re
import sys

from config import HERE, OUTPUT, TARGET
from make_sources import FUNCTIONS, UNIT_START, UNITS
from pathlib import Path

publics = {}
for line in (HERE / (Path(OUTPUT).stem + '.MAP')).read_text(errors='replace').splitlines():
    m = re.match(r'\s*0001:([0-9A-F]{8})\s+(?:Idle\s+)?(\S+)', line)
    if m:
        publics[m.group(2)] = 0x401000 + int(m.group(1), 16)
a, b = TARGET.read_bytes(), (HERE / OUTPUT).read_bytes()
moved = wrong = 0
limit = int(sys.argv[1]) if len(sys.argv) > 1 else 12
ends = [f[0] for f in FUNCTIONS[1:]] + [UNIT_START[-1]]
prev = None
for (va, name, _), end in zip(FUNCTIONS, ends):
    got = publics.get('_' + name)
    if got != va:
        moved += 1
        if got is None or got - va != prev:
            print('moved', name, hex(va), hex(got or 0), (got or 0) - va)
        prev = (got or 0) - va
    if got is None:
        continue
    n = end - va
    x, y = a[va - 0x401000 + 0x600:][:n], b[got - 0x401000 + 0x600:][:n]
    if x != y:
        wrong += 1
        if wrong <= limit:
            first = next(i for i in range(n) if x[i] != y[i])
            count = sum(p != q for p, q in zip(x, y))
            print('differs', name, hex(va), 'at +%#x' % first, count, 'of', n,
                  x[first:first + 8].hex(), y[first:first + 8].hex())
print('functions', len(FUNCTIONS), 'moved', moved, 'different', wrong)
