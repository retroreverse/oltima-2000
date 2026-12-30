"""Paths shared by the whole-DLL build and its verifier."""
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = Path.home().joinpath('agent/dedos')
BC = Path.home().joinpath('agent/dedos/research/nt-gsbl/toolchain/BC5')
# Startup object, runtime libraries and linker of the link step.
LINK_BC = Path.home().joinpath('agent/dedos/research/nt-gsbl/toolchain/BC5')
SDK = Path.home().joinpath('agent/dedos/research/elwynor-rebuilds/ezeglobs/build/nt-sdk')
TARGET = Path.home().joinpath('agent/wgmod/wg312-recovery/registration-reconciliation/elwynor/elwolt/ELWOLT.DLL')
TARGET_SHA256 = '49e7524943049a5c84710d37c5e21ab5bbf32e09344fe5ce03fa0afaaf966e4a'
FAKETIME_LIB = Path.home().joinpath('agent/dedos/research/elwynor-rebuilds/ezedmpst/classic/EZEDMPST/libfaketime.so.1')
OUTPUT = 'elwolt.DLL'
