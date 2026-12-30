"""Compare the built DIAOLT.DLL with the released one, NE segment by segment.

    python3 compare.py [reference.dll]

Without an argument the reference is read from the release archive (DIAOLT.ZIP inside it).
Exit 0 only when the two files are byte-identical and the reference has the expected SHA-256.
"""
import sys, zipfile
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from tempfile import TemporaryDirectory
from ne import NE

HERE = Path(__file__).resolve().parent
RELEASE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/'
               'Oltima 2000/Oltima 2000 - DIAOLT 1.0 DOS.zip')
SHA256 = '86687c63f81514af20efb28ea37839334555d3d3ce6f110e4bd917005795f96d'


def main(ref=None):
    if ref: a = Path(ref).read_bytes()
    else:
        with zipfile.ZipFile(RELEASE) as z:
            with zipfile.ZipFile(BytesIO(z.read('DIAOLT.ZIP'))) as y: a = y.read('DIAOLT.DLL')
    b = (HERE / 'DIAOLT.DLL').read_bytes()
    for label, d in (('reference', a), ('built', b)):
        print(f'{label:9} {len(d)} bytes  sha256 {sha256(d).hexdigest()}')
    known = sha256(a).hexdigest() == SHA256
    if not known: print('the reference is not the expected release')
    with TemporaryDirectory() as t:
        p = Path(t) / 'REF.DLL'; p.write_bytes(a); A = NE(p)
    B = NE(HERE / 'DIAOLT.DLL')
    diff = lambda x, y: sum(p != q for p, q in zip(x, y)) + abs(len(x) - len(y))
    hdr = min(s['start'] for s in A.segs + B.segs if s['size'])
    print(f'header and tables ({hdr} bytes): {diff(a[:hdr], b[:hdr])} differing; '
          f'names {A.names == B.names} ({len(A.names)}), entries {A.entries == B.entries} '
          f'({len(A.entries)}), modules {A.mods == B.mods}, segments {len(A.segs)}/{len(B.segs)}')
    print('seg kind  size ref/built  byte-diff  reloc records ref/built  records equal, in order')
    for s, t in zip(A.segs, B.segs):
        print(f'{s["n"]:3} {"data" if s["flags"] & 1 else "code"} {s["size"]:6}/{t["size"]:<6} '
              f'{diff(s["data"], t["data"]):8}   {len(s["rel"]):8}/{len(t["rel"]):<8}   {s["rel"] == t["rel"]}')
    print(f'relocation records {sum(len(s["rel"]) for s in A.segs)}/{sum(len(s["rel"]) for s in B.segs)}')
    print(f'whole file: {diff(a, b)} differing bytes; identical: {a == b}')
    return int(a != b or not known)


if __name__ == '__main__':
    sys.exit(main(*sys.argv[1:2]))
