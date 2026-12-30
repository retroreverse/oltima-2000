"""Build the byte-exact elwolt.DLL from C with the original Borland tools.

make_sources.py writes one unit per original source file: typed tables,
storage and the function sources of src/ in target order.  BCC32 5.0 compiles
them with the flags of the function verifier plus -d (merge strings); TLINK32
links them with the genuine startup object, runtime import library and
Worldgroup SDK import libraries on a private Wine session clock, so the
linker stamps the archived PE time.
Nothing is patched after the link.
"""
from pathlib import Path
import hashlib
import re
import sys

from config import BC, HERE, LINK_BC, OUTPUT, ROOT, SDK, TARGET, TARGET_SHA256
import borland
import make_sources
from make_sources import pefile
import verify_exact

CFLAGS = ['-c', '-3', '-Od', '-k-', '-a4', '-K', '-d', '-w-']
LIBRARIES = [LINK_BC / 'LIB/CW32MTI.LIB', LINK_BC / 'LIB/IMPORT32.LIB',
             SDK / 'wgserver.lib', HERE / 'GALGSBL.LIB']
# Bytes at the end of fixed-length file records and their entries.  No function
# reads or writes one by name, so only their sizes are known.
UNREAD_TAILS = {'unk_0xA8', 'unk_0x0C', 'unk_0x0A', 'unk_0x11D', 'unk_0x12E',
                'unk_0x33', 'unk_0x179', 'unk_0x192'}
RENAMED = {'_init__elwolt': '_init__oltini'}


def export_definitions():
    """The archived export table: every name with its ordinal."""
    lines = ['LIBRARY ELWOLT', 'EXPORTS']
    for row in sorted(pefile.PE(str(TARGET)).DIRECTORY_ENTRY_EXPORT.symbols,
                      key=lambda e: e.ordinal):
        name = row.name.decode()
        internal = '=' + RENAMED[name] if name in RENAMED else ''
        lines.append('    %s%s @%d' % (name, internal, row.ordinal))
    return '\n'.join(lines) + '\n'


def galgsbl_library():
    """IMPLIB the SDK's GALGSBL definitions under the lower-case module name
    the archived import table carries; the SDK library spells it GALGSBL.dll."""
    text, n = re.subn(r'^LIBRARY GALGSBL\.dll', 'LIBRARY galgsbl.dll',
                      (SDK / 'galgsbl.def').read_text(), flags=re.M)
    assert n == 1
    (HERE / 'GALGSBL.DEF').write_text(text)
    library = HERE / 'GALGSBL.LIB'
    library.unlink(missing_ok=True)
    borland.prefix()
    result = borland.run(['wine', str(BC / 'BIN/IMPLIB.EXE'), borland.win(library),
                          borland.win(HERE / 'GALGSBL.DEF')])
    (HERE / 'IMPLIB.LOG').write_text(result.stdout)
    if result.returncode or not library.exists():
        raise RuntimeError(result.stdout[-1200:])


def check_types(files):
    """Reject data written as byte dumps and storage without a type of its own."""
    for path in files:
        text = re.sub(r'/\*.*?\*/', ' ', path.read_text(encoding='latin-1'), flags=re.S)
        assert not re.search(r'(?:\b0[xX][0-9a-fA-F]{1,2}\s*,\s*){2}0[xX][0-9a-fA-F]{1,2}\b', text), path
        assert not re.search(r'(?:\\x[0-9a-fA-F]{1,2}){3}|(?:\\[0-7]{3}){3}', text), path
        assert not re.search(r'\bunsigned char\s+\w+\s*\[', text), path
        opaque = re.findall(r'\bchar\s+((?:unk|bss|pad|reserved|unused)\w*)\[', text)
        assert set(opaque) <= UNREAD_TAILS, (path, opaque)
        # nothing may read a tail: then it needs a type
        assert all(len(re.findall(r'\b%s\b' % n, text)) == (path.name == 'port.h')
                   for n in UNREAD_TAILS), path
    print('TYPED: no byte dumps;', len(UNREAD_TAILS), 'unread record tails in', len(files), 'files')


def main(clock=True):
    assert hashlib.sha256(TARGET.read_bytes()).hexdigest() == TARGET_SHA256
    make_sources.main()
    order = make_sources.UNITS
    for unit in order:
        text = (HERE / (unit + '.C')).read_text()
        assert not re.search(r'\b(?:asm|__asm|_asm|__emit__)\b', text), unit
    check_types([HERE / (u + '.C') for u in order] + [HERE / h for h in make_sources.HEADER_TYPES])
    print('ZERO_ASM: no inline assembly token in', len(order), 'units')
    borland.bcc32([HERE / (u + '.C') for u in order], HERE / 'OBJ', CFLAGS,
                  [ROOT / 'src', BC / 'INCLUDE'], 'UNITS.LOG')
    galgsbl_library()
    (HERE / 'ELWOLT.DEF').write_text(export_definitions())
    objects = [LINK_BC / 'LIB/C0D32.OBJ'] + [HERE / 'OBJ' / (u + '.obj') for u in order]
    stem = Path(OUTPUT).stem
    (HERE / 'EXACT.RSP').write_text(
        '-V3.10 -Tpd -ap -m -s -L' + borland.win(LINK_BC / 'LIB') + ' ' +
        '+'.join(map(borland.win, objects)) + ',' + borland.win(HERE / OUTPUT) + ',' +
        borland.win(HERE / (stem + '.MAP')) + ',' +
        '+'.join(map(borland.win, LIBRARIES)) + ',' +
        borland.win(HERE / 'ELWOLT.DEF') + '\n')
    borland.tlink32(HERE / 'EXACT.RSP', HERE / OUTPUT, 'EXACT.LOG', clock)
    return verify_exact.main()


if __name__ == '__main__':
    raise SystemExit(main('--no-clock' not in sys.argv))
