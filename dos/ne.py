"""Minimal reader for 16-bit NE DLLs: header fields, names, segments, relocations."""
import struct
from pathlib import Path

WIDTH = {0: 1, 2: 2, 3: 4, 5: 2, 11: 6, 13: 4}   # relocation source type -> field bytes


class NE:
    def __init__(self, path):
        b = self.b = Path(path).read_bytes()
        u = lambda p: struct.unpack_from('<H', b, p)[0]
        h = struct.unpack_from('<I', b, 60)[0]
        assert b[h:h + 2] == b'NE'
        w = lambda p: u(h + p)
        pas = lambda p: b[p + 1:p + 1 + b[p]].decode('latin1')
        self.linker = (b[h + 2], b[h + 3])
        self.mods = [pas(h + w(0x2a) + u(h + w(0x28) + i * 2)) for i in range(w(0x1e))]
        self.entries = {}
        p, ordinal = h + w(4), 1
        while b[p]:
            count, seg = b[p], b[p + 1]
            p += 2
            for _ in range(count):
                if seg == 255:
                    self.entries[ordinal] = (b[p + 3], u(p + 4)); p += 6
                elif seg:
                    self.entries[ordinal] = (seg, u(p + 1)); p += 3
                ordinal += 1
        self.names = []
        for p in (h + w(0x26), struct.unpack_from('<I', b, h + 0x2c)[0]):
            while b[p]:
                s = pas(p); p += 1 + b[p]
                self.names.append((s, u(p))); p += 2
        self.segs = []
        for i in range(w(0x1c)):
            sector, length, flags, alloc = struct.unpack_from('<4H', b, h + w(0x22) + 8 * i)
            start = sector << w(0x32)
            size = (length or 65536) if sector else 0
            rel = []
            if flags & 0x100 and sector:
                p = start + size
                rel = [struct.unpack_from('<BBHHH', b, p + 2 + 8 * k) for k in range(u(p))]
            self.segs.append(dict(n=i + 1, start=start, size=size, flags=flags, alloc=alloc,
                                  data=b[start:start + size], rel=rel))
