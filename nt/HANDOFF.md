# DialSoft Oltima 2000 2.00 NT (DIAOLT.DLL) whole-DLL build — handoff

Status: **complete, byte-identical** (checked 2026-12-22).

## Build

```
cd reconstructions/oltima-nt-decomp/build/whole-dll-diaolt-nt
python3 -B extract_ref.py     # unpacks DIAOLT.DLL/.H/.MSG from the distribution zip into ref/
python3 -B build_exact.py     # compile, link, compare; exit 0 = identical
cmp -s diaolt.DLL ref/DIAOLT.DLL
```

`build_exact.py --no-clock` links without the faked clock (the PE time then differs).

## Result

- Reference: `DIAOLT.DLL` inside `DIAOLT.Z` of `Oltima 2000 - DIAOLT 2.00 NT.zip`
- Built: `diaolt.DLL`, 163,840 bytes
- SHA-256 (both): `13aa4e569af3bf7312cbdb02d733a7fda4fe5e18b09e245358802b4f6e18b50e`
- `cmp -s`: exit 0. PE header, CODE, DATA, .idata, .edata, .reloc: 0 differences each
  (`exact-result.json`).
- The last full check started with `ref/`, `OBJ/`, the Wine prefix and all outputs deleted.
- PE time 0x5A462758 (packed DOS time, 1999-10-24 11:18:12) comes from the linker under libfaketime.
- No inline assembly, no post-link patching, no run of three or more hex bytes in `SRC/`
  (`build_exact.py` checks the sources before it compiles).

## Toolchain

| Step | Tool | Notes |
|---|---|---|
| Compile | BCC32 5.0, `toolchain/BC50` | `-c -3 -k- -a4 -K -d -w- -DGCWINNT`; optimiser on (elwolt used `-Od`) |
| Headers | Worldgroup NT SDK (3.12 CD, `SRC__INCWNT.Z`), BC50 `INCLUDE` | BC50's copy has no `INCLUDE/sys`; those files come from the BC5 tree |
| Link | TLINK32 1.6.71, BC50 `c0d32.obj`, `cw32mti.lib`, `import32.lib`, SDK `wgserver.lib` | `-V3.10 -Tpd -ap -m -s` |
| galgsbl | BC50 IMPLIB from the SDK `galgsbl.def` | module name in lower case, as in the archived import table |

**elwolt's BC5 tree does not work here.** It holds a later release (TLINK32 1.6.72) whose `C0D32.OBJ`
is 60 bytes longer. BC50 is the earlier one.

The build reads three things from the reference: the export names and ordinals (for `DIAOLT.DEF`), the
link time, and the bytes it compares with. No code or data is copied from it.

`EXACT.LOG` has a Wine "division by zero" line; elwolt's log has the same one. The link exits 0 with
no errors or warnings.

## How DialSoft's NT module differs from the DOS module

- **Name and types:** TTIOLT becomes DIAOLT; `int` becomes `SHORT`; many `%d` become `%hd`.
- **Database:** the Btrieve calls are the SDK's `dfa` calls.
- **Registration:** `reggam()` calls `check_activation()`, which knows products 12 and 13. This module
  passes 13. It returns 256 when registered, otherwise the days left of the trial.
- **Trial:** `trial_days_left()` keeps a 15-day trial record in `wgsgen2.dat`. Its key is made with
  `sprintf("%h")` (sic).
- **Start-up:** a banner says registered, expired, or days left.
- **Input modes:** `line_input_on()` and `key_input_on()` replace the scattered `btuech()` calls.
- **Logging:** the 16 `log_line_to_file()` calls in OLTMAIN are gone. The function and its one call in
  OLTMAGIC remain.
- **Tables:** races are only in OLTMAIN. Bar worlds, drinks, ingredients, dark places and outdoor worlds
  are only in OLTMAGIC.
- **Bugs kept:** OLTMAP2 swaps two `setmem` arguments in four places, so nothing is cleared. One spell
  menu state in `oltsubstt` stores the choice but never casts the spell.

## oltcycle: why one private name matters

`oltcycle` has a `char one[2]`. For an array under four bytes, this BCC32 aligns the local with a byte
of the type record that it never initialises. That byte is whatever the recycled heap block held. Here
it held a field name, and the third letter of the name decided the frame size:

| Field name | Third letter | `one` at |
|---|---|---|
| `typed_ahead` (name in the DOS source) | `p` 0x70 | ebp-0x72 |
| `onHoldText` (used here) | `H` 0x48 | ebp-0x4A, as in the reference |

So the original's recycled text very likely had `H` or `I` in that place. DialSoft's real field name is
unknown; **`onHoldText` was chosen because it gives the right byte.**

The length of the source path shifts the same heap. `borland.bcc32()` therefore runs in `SRC/` and passes
bare file names. With that, the frame was right in three directories of different length, alone and with
all eight units in one run. Renaming `onHoldText`, `trial` or `key`, or adding initialised arrays to
OLTMAIN, can move it again.

## What is inferred

- Exported names are the original's. Private names, comments and the split into statements are not.
- Register and stack choices are steered by a few constructs with no effect at run time:
  `if (0) { (void)x; }` in OLTMAGIC, OLTMAIN and OLTMAP1-3, a bare `(void)world;`, and `volatile` on
  `slot`, `exp` and `seen`.
- 13 record members keep an `unk_` name because no code reads them. `oltmain_v3902[20]` is storage no
  code uses.
- Function blocks now cite NT VAs, and field annotations now give compiler-measured NT offsets.
  Historical segmented addresses and byte counts in old prose refer to the DOS module.
- The module was not run on a Worldgroup server. The evidence is the byte comparison.

`SRC/OLTMAIN.C` contains DialSoft's activation-code calculation, because the DLL does. Consider that
before publishing the folder.

## Files

| File | Purpose |
|---|---|
| `SRC/` | the eight C units, `OLTIMA.H`, and `DIAOLT.H` (DialSoft's own message header, from the archive) |
| `build_exact.py`, `borland.py`, `config.py`, `verify_exact.py` | build and comparison |
| `extract_ref.py` | unpacks the reference |
| `cc.py`, `match.py`, `disasm.py`, `pools.py`, `cmpdll.py`, `omf.py` | diagnostics |

`match.py` reports 268 of 281 rows the same. Five of the others differ only in alignment padding between
objects and eight are Borland runtime code that has no C unit here.

Nothing outside this folder was changed and nothing was committed.

## Tier-3 Paladine polish (2026-12-22)

The pass changes comments and build/audit tooling. A token-preservation manifest,
`polish-baseline.json`, proves that every C statement and declaration across the eight units,
and every header declaration/initializer, is unchanged. In particular, `onHoldText`, its
150-byte array and its original declaration/comment block, `trial`, `key`, and all initialized
arrays remain intact. An adjacent `(sic)` comment documents the heap dependence. This pass
never displays the protected activation calculation.

There were and remain zero executable `goto`s and zero accidental placeholder identifiers.
The 13 intentionally unread `unk_0xNN` members retain their historical DOS-offset names and
now carry `(sic) unread in DIAOLT.DLL` explanations. One appears in a write-only assignment
in OLTMAIN; it is not read. Code-generation hints (`if (0)`, `volatile`) and the historical
format quirk are marked `(sic)`. The four swapped `setmem` calls in OLTMAP2 each have an
adjacent `(sic)` note explaining that the original clears zero bytes.

All 274 source functions have ending address annotations. The 273 emitted functions have
numeric `Original address: 0xXXXXXXXX.` annotations. 266 are named directly in `diaolt.MAP`;
seven private statics have exact VAs established by their OMF function positions inside the
map's OLTMAIN code contribution, checked against every surrounding public symbol. These are
recorded in `function-addresses-nt.json`, and the audit re-derives them from fresh objects and
the fresh map. One exception is explicit: `empty_unused_routine` is an unused static omitted
by BCC32, so its annotation says `Original address: none (unused static; omitted by BCC32 in NT).`
It has no NT VA; assigning its historical DOS address an NT interpretation would be false.
Thus numeric VA coverage is 273/273 emitted functions (273/274 source definitions).

`layout-nt.json` records all 23 record sizes and 232 field offsets, measured by compiling an
independent `sizeof`/`offsetof` probe with the production BCC32 flags and SDK includes. All
232 fields now have checked NT offsets. The historical comment on `onHoldText` is untouched;
a separate annotation supplies its NT offset `+0x5B0` (DOS `+0x5AC`). Every record also has
an explicit measured NT size annotation. No ABI declarations were changed.

The previous verification gap was that binary identity did not enforce documentation coverage,
correct NT offsets or preservation of the compiler-sensitive source tokens. `audit_polish.py`
now checks these classes, numeric VAs against map/object evidence, absence of raw byte runs,
inline assembly and unexplained jumps, and complete DLL identity. `build_exact.py` invokes it
after a successful exact comparison. `--self-test` exercises six in-memory rejection classes;
`--compiler` repeats the independent measurement of every record and field. `polish_csplit.py`
and `polish_support.py` provide the bounded parser and address helpers. Diagnostics contain
aggregate results, never protected source bodies.

Final verification starts with `OBJ/`, the DLL/map and generated link inputs/results deleted;
it retains the reference and private `faketime-prefix/`. Wine remains scoped to that prefix
with `WINEDLLOVERRIDES=winemenubuilder.exe=d;winedbg.exe=d`.

| Check | Result |
|---|---|
| `python3 -B build_exact.py` | exit 0, integrated source/identity audit PASS |
| `cmp -s diaolt.DLL ref/DIAOLT.DLL` | exit 0 |
| `python3 -B audit_polish.py --self-test --compiler` | PASS, six rejection classes, 23 sizes and 232 offsets |
| Size | 163,840 bytes |
| SHA-256 | `13aa4e569af3bf7312cbdb02d733a7fda4fe5e18b09e245358802b4f6e18b50e` |

Logs: `polish-clean-build.log`, `polish-verification.log`. No files or directories from the
active NT build were pruned; one-time polish helpers and probe inputs were removed. Only this
whole-DLL directory was edited for this module. No commits or pushes were made.
