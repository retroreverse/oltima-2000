"""Diagnostic: annotated disassembly of a range of a DLL (default: the reference)."""
import os
import re
import subprocess
import sys
sys.path.insert(0, os.path.join(os.environ.get('RETRO_WORKSPACE', '.'), 'reconstructions/lord-nt-decomp/vendor'))
import pefile

IMAGE = 0x400000


class Dll:
    def __init__(self, path, names=None):
        self.path = str(path)
        self.pe = pefile.PE(self.path)
        self.image = self.pe.get_memory_mapped_image()
        self.names = dict(names or {})
        self.imports = {}
        for d in self.pe.DIRECTORY_ENTRY_IMPORT:
            for i in d.imports:
                self.imports[i.address] = (i.name or b'?').decode()
        for e in self.pe.DIRECTORY_ENTRY_EXPORT.symbols:
            self.names.setdefault(IMAGE + e.address, e.name.decode())
        code = self.pe.sections[0]
        self.code_end = IMAGE + code.VirtualAddress + code.SizeOfRawData
        for va in range(IMAGE + 0x1000, self.code_end - 6):          # import thunks
            if self.image[va - IMAGE:va - IMAGE + 2] == b'\xff\x25':
                cell = int.from_bytes(self.image[va - IMAGE + 2:va - IMAGE + 6], 'little')
                if cell in self.imports:
                    self.names.setdefault(va, self.imports[cell])
        self.relocs = {IMAGE + e.rva for b in self.pe.DIRECTORY_ENTRY_BASERELOC
                       for e in b.entries if e.type == 3}

    def text(self, va):
        raw = bytes(self.image[va - IMAGE:va - IMAGE + 60]).split(b'\0')[0]
        if raw and all(32 <= c < 127 or c in (10, 13, 27) for c in raw):
            return repr(raw.decode('latin-1'))

    def describe(self, va):
        if va in self.names:
            return self.names[va]
        if va in self.imports:
            return '&' + self.imports[va]
        if 0x41d000 <= va < 0x47d000:
            t = self.text(va)
            return 'D%x%s' % (va, ' ' + t if t else '')
        return None

    def dis(self, a, b, plain=False):
        t = subprocess.run(['objdump', '-d', '-Mintel', '--no-show-raw-insn',
                            '--start-address=%d' % a, '--stop-address=%d' % b, self.path],
                           capture_output=True, text=True).stdout
        out = []
        for line in t.splitlines():
            m = re.match(r'\s*([0-9a-f]+):\s+(.*)', line)
            if not m:
                continue
            va, op = int(m.group(1), 16), re.sub(r'\s+', ' ', m.group(2).split('<')[0].strip())

            def name(k):
                v = int(k.group(0), 16)
                if a <= v < b and not (op.startswith('call')):
                    return ('L%x' % (v - a)) if op[0] == 'j' else k.group(0)
                d = self.describe(v) if 0x401000 <= v < 0x480000 else None
                return d if d else k.group(0)
            op = re.sub(r'0x[0-9a-f]+', name, op).replace('DWORD PTR ', 'D:').replace(
                'WORD PTR ', 'W:').replace('BYTE PTR ', 'B:').replace('ds:', '')
            out.append((va - a, op))
        return out


if __name__ == '__main__':
    d = Dll('ref/DIAOLT.DLL')
    a = int(sys.argv[1], 16)
    b = int(sys.argv[2], 16)
    for at, op in d.dis(a, b):
        print('%4x %s' % (at, op))
