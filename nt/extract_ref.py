"""Extract the reference DIAOLT.DLL from the archived DialSoft zip.

The zip holds an InstallShield 3 archive (DIAOLT.Z); each member is one PKWARE
DCL "implode" stream.  Reading only: the archive is not changed.
"""
from pathlib import Path
import hashlib
import struct
import zipfile

HERE = Path(__file__).resolve().parent
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/'
               'Oltima 2000/Oltima 2000 - DIAOLT 2.00 NT.zip')

# Code lengths of the DCL format, run-length coded: (repeat - 1) << 4 | length.
LITERAL = [11, 124, 8, 7, 28, 7, 188, 13, 76, 4, 10, 8, 12, 10, 12, 10, 8, 23, 8, 9, 7, 6, 7, 8,
           7, 6, 55, 8, 23, 24, 12, 11, 7, 9, 11, 12, 6, 7, 22, 5, 7, 24, 6, 11, 9, 6, 7, 22, 7,
           11, 38, 7, 9, 8, 25, 11, 8, 11, 9, 12, 8, 12, 5, 38, 5, 38, 5, 11, 7, 5, 6, 21, 6, 10,
           53, 8, 7, 24, 10, 27, 44, 253, 253, 253, 252, 252, 252, 13, 12, 45, 12, 45, 12, 61,
           12, 45, 44, 173]
LENGTH = [2, 35, 36, 53, 38, 23]
DISTANCE = [2, 20, 53, 230, 247, 151, 248]
BASE = [3, 2, 4, 5, 6, 7, 8, 9, 10, 12, 16, 24, 40, 72, 136, 264]
EXTRA = [0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8]


def table(packed):
    """Canonical code: (length, code) -> symbol."""
    lengths = [v & 15 for v in packed for _ in range((v >> 4) + 1)]
    out, code = {}, 0
    for n in range(1, 14):
        for symbol, length in enumerate(lengths):
            if length == n:
                out[n, code] = symbol
                code += 1
        code <<= 1
    return out


LITERAL, LENGTH, DISTANCE = map(table, (LITERAL, LENGTH, DISTANCE))


def explode(data):
    at = 0

    def bits(n):
        nonlocal at
        value = 0
        for i in range(n):
            value |= (data[at >> 3] >> (at & 7) & 1) << i
            at += 1
        return value

    def symbol(codes):
        code = 0
        for n in range(1, 14):
            code = code << 1 | (bits(1) ^ 1)      # codes are stored inverted
            if (n, code) in codes:
                return codes[n, code]
        raise ValueError('bad code')

    coded, window = bits(8), bits(8)
    assert coded < 2 and 4 <= window <= 6
    out = bytearray()
    while True:
        if not bits(1):
            out.append(symbol(LITERAL) if coded else bits(8))
            continue
        s = symbol(LENGTH)
        length = BASE[s] + bits(EXTRA[s])
        if length == 519:
            return bytes(out)
        low = 2 if length == 2 else window
        distance = (symbol(DISTANCE) << low) + bits(low) + 1
        for _ in range(length):
            out.append(out[-distance])


def members(blob):
    assert blob[:4] == bytes.fromhex('135d658c')
    toc, = struct.unpack_from('<I', blob, 0x29)
    dirs, = struct.unpack_from('<H', blob, 0x31)
    counts, at = [], toc
    for _ in range(dirs):
        count, size = struct.unpack_from('<HH', blob, at)
        counts.append(count)
        at += size
    for _ in range(sum(counts)):
        full, packed, offset = struct.unpack_from('<III', blob, at + 3)
        size, = struct.unpack_from('<H', blob, at + 23)
        name = blob[at + 30:at + 30 + blob[at + 29]].decode('latin-1')
        yield name, full, blob[offset:offset + packed]
        at += size


def main():
    blob = zipfile.ZipFile(ARCHIVE).read('DIAOLT.Z')
    ref = HERE / 'ref'
    ref.mkdir(exist_ok=True)
    for name, full, packed in members(blob):
        print(name, full)
        if name.upper() in ('DIAOLT.DLL', 'DIAOLT.MSG', 'DIAOLT.H'):
            data = explode(packed)
            assert len(data) == full, name
            (ref / name.upper()).write_bytes(data)
            print('  ', hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    main()
