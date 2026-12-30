"""Build TTIOLT.DLL from SRC with genuine BCC 3.1 / IMPLIB / TLINK 5.1, then compare it.

    python3 build/whole-dll/build.py

Exit 0 only if every tool succeeded and the DLL is byte-identical to the reference.
"""
import shutil, sys
import compare, dos, prepare

prepare.main()
W = prepare.WORK
rc = dos.run(W, 'RUN.BAT', 1500)
code = (W / 'BUILD.RC').read_text().strip() if (W / 'BUILD.RC').exists() else 'missing'
print(f'dosbox exit {rc}; build status {code}')
for log in [W / (o + '.LOG') for o in prepare.OBJECTS] + [W / 'LINK.LOG']:
    lines = log.read_text('cp437').splitlines() if log.exists() else ['Error: no log']
    errors = [l for l in lines if l.startswith(('Error', 'Fatal'))]
    print(f'{log.stem}: {len(errors)} errors, {sum(l.startswith("Warning") for l in lines)} warnings')
    print(*('    ' + l for l in errors[:12]), sep='\n', end='\n' if errors else '')
if rc or code != '0' or not (W / 'TTIOLT.DLL').exists():
    sys.exit(1)
for f in ('TTIOLT.DLL', 'TTIOLT.MAP'):
    shutil.copyfile(W / f, prepare.HERE / f)
sys.exit(compare.main())
