"""Diagnostic: compare each compiled function with the reference, relocated fields masked.

  match.py                 table of all functions that differ
  match.py NAME [context]  instruction diff of one function
"""
import difflib
import re
import subprocess
import sys
import tempfile
from functools import lru_cache

from config import HERE, TARGET, UNITS
from disasm import Dll, IMAGE
from omf import OMF

CODE_START, CODE_STOP = 0x401120, None


def raw_dis(blob):
    with tempfile.NamedTemporaryFile(dir=HERE / 'OBJ') as f:
        f.write(blob)
        f.flush()
        t = subprocess.run(['objdump', '-D', '-b', 'binary', '-mi386', '-Mintel', '--no-show-raw-insn', '-z',
                            f.name], capture_output=True, text=True).stdout
    out = []
    for line in t.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+(.*)', line)
        if m:
            out.append((int(m.group(1), 16), re.sub(r'\s+', ' ', m.group(2).split('<')[0].strip())))
    return out


class Side:
    """One function: masked bytes, notes[offset] = symbol text of a relocated field."""
    def __init__(self, name, blob, notes):
        self.name, self.notes = name, notes
        b = bytearray(blob)
        for o in notes:
            b[o:o + 4] = b'\0' * 4
        self.masked = bytes(b)

    @lru_cache(None)
    def lines(self):
        ins = raw_dis(self.masked)
        out = []
        for (a, op), nxt in zip(ins, [i[0] for i in ins[1:]] + [len(self.masked)]):
            note = [self.notes[o] for o in self.notes if a <= o < nxt]
            op = op.replace('DWORD PTR ', 'D:').replace('WORD PTR ', 'W:').replace('BYTE PTR ', 'B:').replace('ds:', '')
            if op[0] == 'j':
                op = op.split()[0] + ' L'
            if op.startswith('call') and note:
                op = 'call'
            out.append((a, op, ' '.join(note)))
        return out


def target_functions():
    d = Dll(TARGET)
    starts = set()
    lo, hi = 0x401120, None
    thunks = min(v for v in d.names if v > 0x41a678 and v < d.code_end and
                 d.image[v - IMAGE:v - IMAGE + 2] == b'\xff\x25')
    code = d.image
    text = subprocess.run(['objdump', '-d', '-Mintel', '--start-address=%d' % lo, str(TARGET)],
                          capture_output=True, text=True).stdout
    for m in re.finditer(r'call\s+0x([0-9a-f]+)', text):
        v = int(m.group(1), 16)
        if lo <= v < thunks:
            starts.add(v)
    for e in d.pe.DIRECTORY_ENTRY_EXPORT.symbols:
        if lo <= IMAGE + e.address < thunks:
            starts.add(IMAGE + e.address)
    for r in d.relocs:
        v = int.from_bytes(code[r - IMAGE:r - IMAGE + 4], 'little')
        if lo <= v < thunks and (r >= 0x41d000 or code[r - IMAGE - 1] == 0x68):
            starts.add(v)
    starts |= {0x4014ad, 0x4014b0}                                   # found by reading: nothing refers to them directly
    starts = sorted(s for s in starts)
    return d, starts, thunks


def target_side(d, a, b):
    blob = bytes(d.image[a - IMAGE:b - IMAGE])
    notes = {}
    for r in range(a, b - 3):
        if r in d.relocs:
            v = int.from_bytes(blob[r - a:r - a + 4], 'little')
            notes[r - a] = 'L+%x' % (v - a) if a <= v < b else (d.describe(v) or hex(v))
    zeroed = bytearray(blob)
    for o in notes:
        zeroed[o:o + 4] = b'\0' * 4
    for at, op in raw_dis(bytes(zeroed)):
        if op.startswith('call') and blob[at] == 0xe8 and at + 5 <= len(blob):
            v = a + at + 5 + int.from_bytes(blob[at + 1:at + 5], 'little', signed=True)
            notes[at + 1] = d.names.get(v, hex(v))
    return Side(d.names.get(a, hex(a)), blob, notes)


def object_sides(unit):
    o = OMF(HERE / 'OBJ' / (unit + '.obj'))
    seg = next(i for i, s in enumerate(o.segs) if s and s['class'] == 'CODE' and s['size'])
    code = o.segs[seg]['data']
    pubs = sorted((off, n) for n, (s, off) in o.pubs.items() if s == seg)
    local = {off: n for off, n in pubs}
    data = {(s, off): n for n, (s, off) in o.pubs.items()}
    fix = {}
    for f in o.fix:
        if f.seg != seg:
            continue
        add = int.from_bytes(code[f.off:f.off + 4], 'little') + f.disp
        if f.target_method == 2:
            fix[f.off] = o.ext[f.target] + ('+%x' % add if add and not f.relative else '')
        elif f.target == seg:
            fix[f.off] = local.get(add, 'C+%x' % add)
        else:
            s = o.segs[f.target]
            t = ''
            if add < s['size'] and s['class'] != 'BSS':
                raw = bytes(s['data'][add:add + 60]).split(b'\0')[0]
                if raw and all(32 <= c < 127 or c in (10, 13, 27) for c in raw):
                    t = ' ' + repr(raw.decode('latin-1'))
            fix[f.off] = data.get((f.target, add), '%s+%x' % (s['name'], add)) + t
    # static functions have no public name: their starts are fixup targets or follow in order
    starts = {off for off, _ in pubs}
    for f in o.fix:
        if f.target_method != 2 and f.target == seg and f.relative:
            starts.add(int.from_bytes(code[f.off:f.off + 4], 'little') + f.disp)
        if f.target_method != 2 and f.target == seg and not f.relative and (f.seg != seg or code[f.off - 1] == 0x68):
            starts.add(int.from_bytes(o.segs[f.seg]['data'][f.off:f.off + 4], 'little') + f.disp)
    masked = bytearray(code)
    for o_ in fix:
        masked[o_:o_ + 4] = b'\0' * 4
    for at, op in raw_dis(bytes(masked)):
        if re.fullmatch(r'call 0x[0-9a-f]+', op) and at + 1 not in fix:
            v = int(op.split()[1], 16)
            starts.add(v)
            fix[at + 1] = local.get(v, 'C+%x' % v)
    starts = sorted(starts)
    out = []
    for a, b in zip(starts, starts[1:] + [len(code)]):
        out.append(Side(unit + ':' + local.get(a, 'static+%x' % a), code[a:b],
                        {k - a: v for k, v in fix.items() if a <= k < b}))
    return out


def shape(side):
    return re.sub(rb'[\x40-\x5f]', b'', side.masked)


def similarity(a, b):
    if a.masked == b.masked:
        return 3.0
    la, lb = len(a.masked), len(b.masked)
    r = min(la, lb) / max(la, lb)
    if r < 0.5:
        return 0.05 * r
    na = a.name.split('_', 1)[-1]
    same = 1.5 if a.name.split(':')[-1] == b.name.split(':')[-1] else 0
    m = difflib.SequenceMatcher(None, [l[1] for l in a.lines()][:80], [l[1] for l in b.lines()][:80], autojunk=False)
    return same + r * m.quick_ratio()


def pair(T, O):
    n, m = len(T), len(O)
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    step = {}
    for i in range(1, n + 1):
        for j in range(1, m + 1):
            c = [(best[i - 1][j], 'T'), (best[i][j - 1], 'O')]
            if abs(i - j) < 24:
                s = similarity(O[j - 1], T[i - 1])
                if s > 0.3:
                    c.append((best[i - 1][j - 1] + s, 'B'))
            best[i][j], step[i, j] = max(c)
    out, i, j = [], n, m
    while i or j:
        k = step.get((i, j)) or ('T' if i else 'O')
        out.append((T[i - 1] if k != 'O' else None, O[j - 1] if k != 'T' else None))
        i -= k != 'O'
        j -= k != 'T'
    return out[::-1]


def symbols_differ(t, o):
    """Imported names and literal texts that differ behind equal instructions."""
    out = []
    for at, a in t.notes.items():
        b = o.notes.get(at, '')
        if a.startswith('&'):
            a = a[1:]
        text = [re.search(r"['\"].*", x) for x in (a, b)]
        if all(text) and text[0].group(0) != text[1].group(0):
            out.append((hex(at), a, b))
        elif a.startswith(('_', '&')) and a.split(' ')[0] != b.split(' ')[0]:
            out.append((hex(at), a, b))
    return out


def show(t, o, n):
    a, b = t.lines(), o.lines()
    sm = difflib.SequenceMatcher(None, [x[1] for x in a], [x[1] for x in b], autojunk=False)
    for group in sm.get_grouped_opcodes(n):
        print('@@ target +%x  built +%x' % (a[group[0][1]][0] if group[0][1] < len(a) else 0,
                                            b[group[0][3]][0] if group[0][3] < len(b) else 0))
        for tag, i1, i2, j1, j2 in group:
            if tag == 'equal':
                for x, y in zip(a[i1:i2], b[j1:j2]):
                    print('   %4x %-34s %s%s' % (x[0], x[1], x[2], ' | ' + y[2] if y[2] != x[2] else ''))
            else:
                for x in a[i1:i2]:
                    print(' - %4x %-34s %s' % x)
                for y in b[j1:j2]:
                    print(' + %4x %-34s %s' % y)


def all_pairs(units=UNITS):
    d, starts, stop = target_functions()
    T = [target_side(d, a, b) for a, b in zip(starts, starts[1:] + [stop])]
    for t, a in zip(T, starts):
        t.va = a
    O = [s for u in units for s in object_sides(u)]
    return pair(T, O)


if __name__ == '__main__':
    pairs = all_pairs()
    if len(sys.argv) > 1:
        for t, o in pairs:
            if any(x and x.name.split(':')[-1].lstrip('_') == sys.argv[1].lstrip('_') for x in (t, o)):
                print(t and (t.name, hex(t.va), len(t.masked)), o and (o.name, len(o.masked)))
                if t and o:
                    show(t, o, int(sys.argv[2]) if len(sys.argv) > 2 else 3)
                elif t:
                    for l in t.lines():
                        print('%4x %-34s %s' % l)
    else:
        good = 0
        for t, o in pairs:
            if t and o and t.masked == o.masked:
                good += 1
                s = symbols_differ(t, o)
                if s:
                    print('  symbols', o.name, len(s), s[:6])
                continue
            print('%-32s %-10s %6s | %-34s %6s' % (t.name if t else '-', hex(t.va) if t else '', len(t.masked) if t else '',
                                            o.name if o else '-', len(o.masked) if o else ''))
        print('same', good, 'of', sum(1 for t, _ in pairs if t))
