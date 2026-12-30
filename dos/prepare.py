"""Stage the build: verbatim copies of ../../SRC plus the batch and link files, into work/.

Nothing is generated from the reference DLL.  SRC and BUILT are only read.
"""
import shutil
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
SRC = ROOT / 'SRC'
WORK = HERE / 'work'
DLL = ROOT / 'BUILT' / 'TTIOLT.DLL'      # reference; opened by compare.py only
OBJECTS = ['OLTMAIN', 'OLTMAGIC', 'OLTMON1', 'OLTMON2', 'OLTMON3',
           'OLTMAP1', 'OLTMAP2', 'OLTMAP3']   # original segment order
IMPORTS = [('GALIMP', 'MAJORBBS'), ('MSGIMP', 'GALMSG'), ('GSBLIMP', 'GALGSBL')]


def crlf(name, lines):
    (WORK / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def main():
    if WORK.exists():
        shutil.rmtree(WORK)
    WORK.mkdir()
    for f in [o + '.C' for o in OBJECTS] + ['OLTIMA.H', 'TTIOLT.H', 'TTIOLT.DEF', 'MAKDLL.CFG'] \
            + [d + '.DEF' for _, d in IMPORTS]:
        shutil.copyfile(SRC / f, WORK / f)
    bat = ['@echo off']
    for o in OBJECTS:
        bat += [rf'b:\bin\bcc @MAKDLL.CFG -I.;p:\inc;s:\;b:\include {o}.C > {o}.LOG',
                'if errorlevel 1 goto failed']
    for lib, d in IMPORTS:
        bat += [rf'b:\bin\implib {lib}.LIB {d}.DEF > {lib}.LOG', 'if errorlevel 1 goto failed']
    bat += [r'b:\bin\tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto failed',
            'echo 0 > BUILD.RC', 'goto done', ':failed', 'echo 1 > BUILD.RC', ':done', 'exit']
    crlf('RUN.BAT', bat)
    crlf('BUILD.LNK', [r'p:\bc3\lib\c0phdll p:\bc3\lib\fpdmy +']
         + [o + ' +' for o in OBJECTS[:-1]] + [OBJECTS[-1], 'TTIOLT', 'TTIOLT /m',
         r'p:\bc3\lib\phapi b:\lib\mathh GALIMP MSGIMP GSBLIMP /Twd /s /n', 'TTIOLT'])


if __name__ == '__main__':
    main()
