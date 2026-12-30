"""Compile the units (names on the command line, default all)."""
import sys
from borland import bcc32
from config import BC, BC_SYS, CFLAGS, HERE, SDK_INCLUDE, SRC, UNITS
if __name__ == '__main__':
    units = sys.argv[1:] or UNITS
    bcc32(SRC, [u + '.C' for u in units], HERE / 'OBJ', CFLAGS, ['.', SDK_INCLUDE, BC / 'INCLUDE', BC_SYS], 'UNITS.LOG')
