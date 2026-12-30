"""Build the byte-exact diaolt.DLL from C with the original Borland tools.

BCC32 5.0 compiles the eight units of SRC/; TLINK32 links them with the genuine
startup object, runtime import library and Worldgroup SDK import libraries on a
private Wine session clock, so the linker stamps the archived PE time.
Nothing is patched after the link.
"""
from pathlib import Path
import hashlib
import re
import sys

from config import (BC, BC_SYS, CFLAGS, HERE, LINK_BC, OUTPUT, SDK, SDK_INCLUDE, SRC,
                    TARGET, TARGET_SHA256, UNITS)
import borland
import verify_exact
from verify_exact import pefile

LIBRARIES = [LINK_BC / 'LIB/cw32mti.lib', LINK_BC / 'LIB/import32.lib',
             SDK / 'wgserver.lib', HERE / 'GALGSBL.LIB']


def export_definitions():
    """The archived export table: every name with its ordinal."""
    lines = ['LIBRARY DIAOLT', 'EXPORTS']
    for row in sorted(pefile.PE(str(TARGET)).DIRECTORY_ENTRY_EXPORT.symbols,
                      key=lambda e: e.ordinal):
        lines.append('    %s @%d' % (row.name.decode(), row.ordinal))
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


def check_sources(files):
    """Reject inline assembly and data written as byte dumps."""
    for path in files:
        text = re.sub(r'/\*.*?\*/', ' ', path.read_text(encoding='latin-1'), flags=re.S)
        assert not re.search(r'\b(?:asm|__asm|_asm|__emit__)\b', text), path
        assert not re.search(r'(?:\b0[xX][0-9a-fA-F]{1,2}\s*,\s*){2}0[xX][0-9a-fA-F]{1,2}\b', text), path
        assert not re.search(r'(?:\\x[0-9a-fA-F]{1,2}){3}|(?:\\[0-7]{3}){3}', text), path
        assert not re.search(r'\bunsigned char\s+\w+\s*\[', text), path
    print('ZERO_ASM, TYPED: no assembly token and no byte dump in', len(files), 'files')


def main(clock=True, patched=False):
    if not patched:
        assert hashlib.sha256(TARGET.read_bytes()).hexdigest() == TARGET_SHA256
    check_sources(sorted(SRC.iterdir()))
    borland.bcc32(SRC, [u + '.C' for u in UNITS], HERE / 'OBJ', CFLAGS,
                  ['.', SDK_INCLUDE, BC / 'INCLUDE', BC_SYS], 'UNITS.LOG')
    galgsbl_library()
    if not patched:
        (HERE / 'DIAOLT.DEF').write_text(export_definitions())
    objects = [LINK_BC / 'LIB/c0d32.obj'] + [HERE / 'OBJ' / (u + '.obj') for u in UNITS]
    stem = Path(OUTPUT).stem
    (HERE / 'EXACT.RSP').write_text(
        '-V3.10 -Tpd -ap -m -s -L' + borland.win(LINK_BC / 'LIB') + ' ' +
        '+'.join(map(borland.win, objects)) + ',' + borland.win(HERE / OUTPUT) + ',' +
        borland.win(HERE / (stem + '.MAP')) + ',' +
        '+'.join(map(borland.win, LIBRARIES)) + ',' +
        borland.win(HERE / 'DIAOLT.DEF') + '\n')
    borland.tlink32(HERE / 'EXACT.RSP', HERE / OUTPUT, 'EXACT.LOG', clock)
    if patched:
        print('PATCHED_BUILD_OK:', HERE / OUTPUT)
        return 0
    result = verify_exact.main()
    if result == 0:
        import audit_polish
        audit_polish.main()
    return result


if __name__ == '__main__':
    raise SystemExit(main('--no-clock' not in sys.argv, '--patched' in sys.argv))
