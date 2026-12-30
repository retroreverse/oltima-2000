# Oltima 2000 1.01 (DOS): whole-DLL build

Status: **TTIOLT.DLL byte-identical. DIAOLT.DLL not attempted (see below).**

    python3 build/whole-dll/build.py       # stage, compile, link, compare (about 15 s)
    python3 build/whole-dll/compare.py     # compare only; optional argument: another reference DLL

| | bytes | SHA-256 |
|---|---|---|
| Built `build/whole-dll/TTIOLT.DLL` | 581,792 | `0094f53d7d9a395ec87024d14c2484b6aa393ccd64e1bcd10f61dd17ceead641` |
| Reference `BUILT/TTIOLT.DLL` | 581,792 | same |
| Distribution copy `research/nextgen-bbs/linux-live/byo-all/oltima/TTIOLT.DLL` | 581,792 | same |

`cmp -s` returns 0 against both. `BUILT/` holds an earlier rebuild, according to README.md, so the
distribution copy is the independent check.

## NE comparison

Header and tables: 0 of 3,072 bytes differ. Names (160), entries (158) and modules are equal.
All 20 segments have 0 differing bytes, and all 8,541 relocation records are equal and in order.

| Segments | Contents | Bytes | Relocations |
|---|---|---|---|
| 1 | Phar Lap start-up and MATHH code | 3,156 | 155 |
| 2 | OLTMAIN code | 64,068 | 4,756 |
| 3 | OLTMAGIC code | 37,502 | 3,164 |
| 4 | OLTMON1-3, OLTMAP1-3 code | 6,090 | 210 |
| 5 | OLTMAIN data | 22,468 | 129 |
| 6 | OLTMAGIC data | 15,636 | 121 |
| 7-9 | monster caches | 56,000 each | 0 |
| 10-12 | map caches | 61,306 each | 0 |
| 13-18 | library data | 282 total | 6 |
| 19 | data group | 160 | 0 |
| 20 | stack | 0 in file | 0 |

## How it works

- `prepare.py` copies `SRC/` unchanged into `work/` and writes `RUN.BAT` and `BUILD.LNK`. It does not
  read the reference DLL. The link file has the objects, libraries and switches of `SRC/BUILD.LNK`
  with this pipeline's drive paths.
- `dos.py` runs the batch in headless DOSBox Staging.
- `build.py` runs both, stops on a tool error, copies out the DLL and MAP, then runs `compare.py`.
- `ne.py` is the NE reader used by `compare.py`.

Toolchain, under `research/mbbs-62-td/toolchain/`: BCC 3.1 (`87c6dfba...`), TLINK 5.1
(`ab8b8b96...`), IMPLIB 1.0 (`ef489c6a...`), MATHH.LIB (`fae02b7e...`) and the RUN286 BC3
`C0PHDLL`, `FPDMY` and `PHAPI`. SDK headers: `research/wg200-patches/work/base200/src`.
The templates' BC++ 3.0 is the wrong compiler here: RECOVERY.md reports that it changes segments 2 and 3.

The compiler gives 11 warnings, all in OLTMAIN.C and all listed in RECOVERY.md. TLINK gives none.

## Data

No separate data files were generated. `SRC` already holds the data as readable typed C, and each
object's strings and variables must be compiled with its code to keep the original layout.

- `SRC/OLTIMA.H` (from line 930): typed game tables (names, spells, items, drinks), the module
  block, string literals and named function pointers. OLTMAIN and OLTMAGIC each compile a copy.
- `SRC/OLTMAIN.C`: its own variables.
- `SRC/OLTMON*.C`, `SRC/OLTMAP*.C`: typed cache arrays.
- Zero-filled variables are plain uninitialised definitions, not `= {0}`. BC++ 3.1 places
  initialised data elsewhere, so adding `= {0}` would risk moving them.

The module has no assembler and nothing edits the DLL after TLINK. The start-up object, FPDMY, PHAPI
and MATHH are the vendors' own binaries.

## Open points

- **DIAOLT.DLL** is a different DOS build (newer linker), not another name for this file:
  584,174 bytes, SHA-256 `86687c63f81514af20efb28ea37839334555d3d3ce6f110e4bd917005795f96d`, linker
  version 6.1 (TTIOLT: 5.10), 14 segments (20) and 116,214 code bytes (110,816). It exports the same
  names. The copy is in `research/wg2-dos-harness/modules/DIAOLT/`. This tree has no source for it, so
  matching it needs its own function-by-function reconstruction with a different toolchain.
- `SHA256.TXT` does not match 10 files in `SRC` (the 8 `.C` files, `OLTIMA.H`, `TTIOLT.H`). They were
  already like this before this work; HEAD's commit message says the C sources were reformatted.
  The current files are the ones that build the exact DLL. `SHA256.TXT` was not changed.
- The built DLL was not run in a BBS.

`SRC/`, `BUILT/` and the toolchain were not modified. Nothing was committed.
