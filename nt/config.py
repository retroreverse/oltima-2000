"""Paths shared by the build and its verifier."""
import os
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / 'src'
# Borland C++ 5.0, first release: compiler, startup object, runtime libraries and linker.
BC = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/nt-gsbl/toolchain/BC50'
LINK_BC = BC
# The copy of that release lacks INCLUDE/sys; its files come from the BC5 tree.
BC_SYS = BC.parent / 'BC5/INCLUDE'
# Worldgroup 3 NT developer headers, and the import libraries IMPLIB made from its DEF files.
SDK_INCLUDE = Path.home().joinpath('agent/wgmod/wg312-recovery/older-cd/unpacked/source/SRC__INCWNT.Z/inc')
SDK = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/elwynor-rebuilds/ezeglobs/build/nt-sdk'
TARGET = HERE / 'ref/DIAOLT.DLL'
TARGET_SHA256 = '13aa4e569af3bf7312cbdb02d733a7fda4fe5e18b09e245358802b4f6e18b50e'
FAKETIME_LIB = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/elwynor-rebuilds/ezedmpst/classic/EZEDMPST/libfaketime.so.1'
OUTPUT = 'diaolt.DLL'
UNITS = ['OLTMAIN', 'OLTMAGIC', 'OLTMAP1', 'OLTMAP2', 'OLTMAP3', 'OLTMON1', 'OLTMON2', 'OLTMON3']
CFLAGS = ['-c', '-3', '-k-', '-a4', '-K', '-d', '-w-', '-DGCWINNT']
