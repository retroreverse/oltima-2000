"""Show where the linked DLL first departs from the target, by section and by export."""
import verify_exact as v, config
def main(limit=12):
    a = v.pefile.PE(str(config.TARGET)); b = v.pefile.PE(str(config.HERE / config.OUTPUT))
    for s, t in zip(a.sections, b.sections):
        x, y = s.get_data(), t.get_data()
        name = s.Name.rstrip(b'\0').decode()
        print(name, hex(s.VirtualAddress), hex(t.VirtualAddress), hex(s.Misc_VirtualSize), hex(t.Misc_VirtualSize))
        n = 0
        i = 0
        while i < min(len(x), len(y)) and n < limit:
            if x[i] != y[i]:
                print('  %06x' % (0x400000 + s.VirtualAddress + i), x[i:i + 24].hex(' '), '|', y[i:i + 24].hex(' '))
                n += 1
                i += 24
            i += 1
    base = 0x400000
    ea = {e.name: e.address for e in a.DIRECTORY_ENTRY_EXPORT.symbols}
    eb = {e.name: e.address for e in b.DIRECTORY_ENTRY_EXPORT.symbols}
    d = None
    for n in sorted(ea, key=ea.get):
        if ea[n] - eb[n] != d:
            d = ea[n] - eb[n]
            print('export shift', n.decode(), hex(base + ea[n]), hex(base + eb[n]), d)
if __name__ == '__main__':
    main()
