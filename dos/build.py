"""Build DIAOLT.DLL (DialSoft Oltima 2000, DOS) from SRC/, headless.

    python3 build.py            Borland C++ 4.52 BCC + TLINK 7.00 under dosbox-staging
    python3 compare.py          compare with the released DLL; exit 0 only if identical

Everything is compiled and linked in work/, which is deleted first; the DLL is exactly what
TLINK wrote.  Exit 0 only if every tool succeeded.
"""
import os, shutil, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC, WORK = HERE.parent / 'src', HERE / 'work'
KIT = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/wg200-patches'
MOUNTS = {
    'b': KIT / 'toolchain/BC45',        # Borland C++ 4.52: BCC, TLINK 7.00, MATHH.LIB
    'p': KIT / 'toolchain/PHAR312',     # Phar Lap 286|DOS-Extender SDK 3.12
    's': KIT / 'work/base200/src',      # Worldgroup SDK headers, MAKDLL.CFG
    'l': KIT / 'toolchain/WG20DLIB',    # Worldgroup SDK import libraries
    'w': WORK,
}
UNITS = ['OLTMAIN', 'OLTMAGIC', 'OLTMON1', 'OLTMON2', 'OLTMON3', 'OLTMAP1', 'OLTMAP2', 'OLTMAP3']
JUMPS = ('OLTMON1', 'OLTMON2', 'OLTMON3')  # compiled with -O as well


def put(name, lines):
    (WORK / name).write_text('\r\n'.join(lines) + '\r\n', newline='')


def main():
    if WORK.exists(): shutil.rmtree(WORK)
    WORK.mkdir()
    for n in ('DIAOLT.DLL', 'DIAOLT.MAP'): (HERE / n).unlink(missing_ok=True)
    for p in SRC.iterdir(): shutil.copyfile(p, WORK / p.name)
    # The SDK's own options; only its -n directory and its -g1 limit on warnings are replaced.
    cfg = (MOUNTS['s'] / 'makdll.cfg').read_text('latin1').replace('\x1a', ' ').split()
    put('COMPILE.CFG', [t for t in cfg if not t.startswith(('-n', '-I'))]
        + [r'-IW:\;S:\;B:\INCLUDE;P:\INC', '-g0'])
    put('TURBOC.CFG', []); put('TLINK.CFG', [])
    put('BUILD.LNK', [r'P:\BC4\LIB\C0PHDLL P:\BC4\LIB\FPDMY +'] + [u + ' +' for u in UNITS[:-1]]
        + [UNITS[-1], 'DIAOLT', 'DIAOLT /m',
           r'P:\BC4\LIB\PHAPI B:\LIB\MATHH L:\GALIMP L:\GSBLIMP /Twd /s /n', 'DIAOLT'])
    bat = ['@echo off', r'set PATH=B:\BIN']
    bat += [f'BCC @COMPILE.CFG {"-O " if u in JUMPS else ""}{u}.C > {u}.LOG' for u in UNITS]
    bat += ['TLINK @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto end', 'echo ok > LINK.OK', ':end']
    put('RUN.BAT', bat)

    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    args = ['timeout', '900', 'dosbox-staging', '--noprimaryconf', '--nolocalconf']
    for s in ('output=surface', 'nosound=true', 'cpu_cycles=max', 'memsize=32'): args += ['-set', s]
    for d, p in MOUNTS.items(): args += ['-c', f'mount {d} {p}' + (' -ro' if d != 'w' else '')]
    args += ['-c', 'w:', '-c', 'call RUN.BAT', '-c', 'exit']
    with (WORK / 'dosbox.log').open('w') as f:
        rc = subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode

    linked = (WORK / 'LINK.OK').exists()
    ok = rc == 0 and linked
    for n in UNITS + ['LINK']:
        p = WORK / (n + '.LOG')
        if not p.exists(): print(f'{n}: not run'); ok = False; continue
        t = p.read_text('cp437').splitlines()
        bad = [l for l in t if l.startswith(('Error', 'Fatal', 'Undefined'))]
        print(f'{n}: {len(bad)} errors, {sum(l.startswith("Warning") for l in t)} warnings')
        if n == 'LINK' or bad: print('\n'.join('    ' + l for l in (bad or t)[:30] if l.strip()))
        ok = ok and not bad
    print(f'dosbox exit {rc}; TLINK {"ok" if linked else "FAILED"}')
    if ok:
        for n in ('DIAOLT.DLL', 'DIAOLT.MAP'): shutil.copyfile(WORK / n, HERE / n)
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
