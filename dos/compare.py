"""Compare the built TTIOLT.DLL with the reference, NE segment by segment.

    python3 build/whole-dll/compare.py [reference.dll]

Exit 0 only when the two files are byte-identical.
"""
import sys
from hashlib import sha256
from pathlib import Path
from ne import NE
import prepare


def main(ref=prepare.DLL):
    A, B = NE(ref), NE(prepare.HERE / 'TTIOLT.DLL')
    a, b = A.b, B.b
    diff = lambda x, y: sum(p != q for p, q in zip(x, y)) + abs(len(x) - len(y))
    for label, d in (('reference', a), ('built', b)):
        print(f'{label:9} {len(d)} bytes  sha256 {sha256(d).hexdigest()}')
    hdr = min(s['start'] for s in A.segs + B.segs if s['size'])
    print(f'header and tables ({hdr} bytes): {diff(a[:hdr], b[:hdr])} differing; '
          f'names {A.names == B.names} ({len(A.names)}), entries {A.entries == B.entries} '
          f'({len(A.entries)}), modules {A.mods == B.mods}, segment count {len(A.segs)}/{len(B.segs)}')
    print('seg kind  size ref/built  byte-diff  reloc records ref/built  records equal, in order')
    for s, t in zip(A.segs, B.segs):
        print(f'{s["n"]:3} {"data" if s["flags"] & 1 else "code"} {s["size"]:6}/{t["size"]:<6} '
              f'{diff(s["data"], t["data"]):8}   {len(s["rel"]):8}/{len(t["rel"]):<8}   {s["rel"] == t["rel"]}')
    print(f'relocation records {sum(len(s["rel"]) for s in A.segs)}/{sum(len(s["rel"]) for s in B.segs)}')
    print(f'whole file: {diff(a, b)} differing bytes; identical: {a == b}')
    return int(a != b)


if __name__ == '__main__':
    sys.exit(main(*map(Path, sys.argv[1:2])))
