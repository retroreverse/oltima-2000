# Oltima 2000 2.00 (DialSoft, DOS): whole-DLL build

Status: **DIAOLT.DLL byte-identical.**

    python3 build.py       # deletes work/, compiles and links from SRC/ (about 10 s)
    python3 compare.py     # compares with the released DLL; optional argument: another reference

| | bytes | SHA-256 |
|---|---|---|
| Built `DIAOLT.DLL` | 584,174 | `86687c63f81514af20efb28ea37839334555d3d3ce6f110e4bd917005795f96d` |
| Released `DIAOLT.DLL` | 584,174 | same |

The reference is in `Oltima 2000 - DIAOLT 1.0 DOS.zip`, inside its `DIAOLT.ZIP`. The archive is
labelled 1.0; the DLL calls itself 2.00. `cmp -s` returns 0.

## NE comparison

Header and tables: 0 of 3,072 bytes differ. Names (160), entries (158) and modules are equal. All 14
segments have 0 differing bytes; all 8,583 relocation records are equal and in order.

| Segments | Contents | Bytes | Relocations |
|---|---|---|---|
| 1 | Phar Lap start-up and MATHH code | 3,199 | 156 |
| 2 | OLTMAIN code | 64,270 | 4,564 |
| 3 | OLTMAGIC code | 42,220 | 3,397 |
| 4 | OLTMON1-3, OLTMAP1-3 code | 6,525 | 210 |
| 5 | OLTMAIN data | 21,969 | 129 |
| 6 | OLTMAGIC data | 15,626 | 121 |
| 7-9 | monster caches | 56,000 each | 0 |
| 10-12 | map caches | 61,306 each | 0 |
| 13 | library data | 444 | 6 |
| 14 | stack | 0 in file | 0 |

## Toolchain

All under `research/wg200-patches/`, mounted read-only in headless DOSBox Staging. The TTIOLT 1.01
build uses a different one (BCC 3.1, TLINK 5.1).

| Part | File | SHA-256 |
|---|---|---|
| Borland C++ 4.52 compiler | `toolchain/BC45/BIN/BCC.EXE` | `d9ac724e30c1...` |
| TLINK 7.00 | `toolchain/BC45/BIN/TLINK.EXE` | `9e6a56c81c8f...` |
| BC 4.5 maths library | `toolchain/BC45/LIB/MATHH.LIB` | `f7479f7b6d01...` |
| Phar Lap 286 SDK 3.12 | `toolchain/PHAR312/BC4/LIB/C0PHDLL.OBJ` | `dcfbc031cab0...` |
| | `.../FPDMY.OBJ` | `a06d4598b309...` |
| | `.../PHAPI.LIB` | `9a3858381611...` |
| Worldgroup 2.0 import libraries | `toolchain/WG20DLIB/GALIMP.LIB` | `ca6ef38bf659...` |
| | `.../GSBLIMP.LIB` | `dfaffac657aa...` |
| Worldgroup SDK headers and options | `work/base200/src` | |

- Compiler options are the SDK's `MAKDLL.CFG`; `build.py` replaces only its include paths and its
  warning limit.
- OLTMON1-3 also need `-O` (jump optimisation). OLTMAIN and OLTMAGIC do not match with
  it, and it makes no difference to OLTMAP1-3. Why the author's build differed there is unknown.
- OLTMAIN gives 6 "Conversion may lose significant digits" warnings. The other units and TLINK give none.
- The DLL is exactly what TLINK wrote. There is no assembler in `SRC/` and no step after the link.
  The start-up object and libraries are the vendors' own binaries.

## What changed from TTIOLT 1.01

`SRC/` started as a copy of the repository's `SRC/`.

**Names.** The message, data and module files are `DIAOLT*`. `DIAOLT.H` is
byte-identical to the header shipped in the release.

**Behaviour**

- *Registration.* DialSoft's shared check replaces the old one: `check_code`, `trial_days_left` and a
  short `reggam`. The product has a 15-day trial, recorded in `BBSGEN.DAT`, and start-up posts
  whether it is registered, on trial or expired. This code is reproduced as it is in the release.
- *Terminal modes.* New `text_input_on` and `key_input_on` (end of OLTMAIN) replace the direct
  `btuech`, `btuxnf` and `btupbc` calls.
- *Keys.* `oltchkkey` drops a leading ESC and hands RETURN to the normal line parser.

**Layout**

- Seven functions moved from OLTMAIN to the end of OLTMAGIC: `oltprnhih`, `oltupdhih`, `oltarnhih`,
  `oltprngiv`, `oltgetexp`, `oltnotcha`, `oltclrhlp`. The high-score file and buffer are now shared.
- Tables used by one object are defined there: `race` in OLTMAIN; `bar_world`, `ingredient`,
  `dark_place` and `outdoor_world` in OLTMAGIC. The 18-entry drink table is now `drink[5]`,
  `food[6]` and `healing[7]`.
- `monster_slot` is `char [2000][2]`, indexed with `SLOT_WORLD` and `SLOT_INDEX`.
- Btrieve calls use the Worldgroup macros (`gcrbtv`, `geqbtv`, `acqbtv`).

**Source shape.** Many functions have different local variables, declaration order, `return`s or
`if`/`break` structure so that BC++ 4.52 gives the released code; `olt_input`, `oltstatus`,
`oltsubstt` and `cast_resurrect` changed most visibly. These shapes are inferred from the binary.
They were not checked one by one for differences in behaviour.

## Comments

Each `Original address:` line gives the function's address in this DLL, not in TTIOLT.
Names of functions, variables and fields that the DLL does not export are descriptive, as in the
base source. `(sic)` marks an oddity of the original that is kept.

## Open points

- The built DLL was not run in a BBS.
- The repository's `SRC/`, `BUILT/`, the files of `build/whole-dll/` and the archives were not edited.
  Reading the base's `ne.py` left a Python cache in `build/whole-dll/__pycache__/` (git-ignored; safe
  to delete).
- Nothing was committed.
