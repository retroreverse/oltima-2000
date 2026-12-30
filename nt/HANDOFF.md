# Oltima (ELWOLT.DLL) whole-DLL link — handoff

Status: **complete, byte-identical** (checked 2026-12-22).

## Build

```
cd reconstructions/oltima-nt-decomp/build/whole-dll
python3 -B build_exact.py               # full build with the faketime clock; exit 0 = identical
python3 -B build_exact.py --no-clock    # fast iteration, timestamps differ
python3 -B check_functions.py           # per-function placement/bytes from the MAP
python3 -B diff_function.py oltprncha   # disassembly diff of one function
```

## Result

- Reference: `/home/retroreverse/agent/wgmod/wg312-recovery/registration-reconciliation/elwynor/elwolt/ELWOLT.DLL`
- Built: `elwolt.DLL`, 163,840 bytes
- SHA-256 (both): `49e7524943049a5c84710d37c5e21ab5bbf32e09344fe5ce03fa0afaaf966e4a`
- `cmp -s`: identical. PE header, CODE, DATA, .idata, .edata, .reloc: 0 differences each.
  271 functions, 0 moved, 0 different. PE timestamp 0x53843451 from the faketime clock.
- No inline asm, no post-link patching. TLINK32 1.6.72: 0 errors, 0 warnings.
  `EXACT.LOG` also holds a Wine "division by zero" line from the faked-clock session; the mutants
  build has the same line and the link exits 0.

## How it is put together

- Compile: BC5 BCC32, `-c -3 -Od -k- -a4 -K -d -w-` (function-verifier flags plus `-d`).
- Link: **BC5** TLINK32 with its `C0D32.OBJ`, `CW32MTI.LIB`, `IMPORT32.LIB`, plus SDK `wgserver.lib`.
  `GALGSBL.LIB` is made here by Borland IMPLIB from the SDK's `galgsbl.def` with `LIBRARY galgsbl.dll`:
  the SDK library spells the module name `GALGSBL.dll`, the archived import table is lower case.
- `ELWOLT.DEF` is generated from the target's export table (157 names with ordinals).
- `make_sources.py` generates 8 units, one per original source (`OLTMAIN`, `OLTMAGIC`, `OLTMAP1-3`,
  `OLTMON1-3`), linked in that order. Each has typed tables, typed BSS, then the function sources.
  `port.h` is included with the unit's own object names renamed, because BCC32 places BSS in order
  of first declaration.
- Tables are regenerated from the reference image on each build, so the build needs that DLL. The
  generator stops if a declared type does not describe the bytes, or an object range has a gap.
- String literals stay inline; `-d` recreates both literal pools, including suffix sharing.
  Address-named pool text (`nt_main_literals+0x..`, `nt_demo_*`) is turned back into literals.
  The base-pointer trick planned earlier was unnecessary: BCC32 makes the pool base register itself.
- `host.h` and `port.h` here are generated from `src/` with the replacements in `HEADER_TYPES`
  (next section). The units find these copies before the ones in `src/`.

## Type cleanup (2026-12-22)

Audit of the 8 units, both headers they read, and the generators. The clean rebuild after it is identical.

| Item | Before | After |
|---|---:|---:|
| Runs of 3+ hex bytes or byte escapes | 0 | 0 |
| `unsigned char` arrays, `unk_*`/`bss_*` objects | 0 | 0 |
| Untyped `char` objects (table or BSS) | 2 | 0 |
| Opaque padding structs or members that code or layout can type | 3 | 0 |
| Casts that only work around a wrong type | 26 | 0 |
| Record tails no function touches, left as `char unk_0x..[n]` | 8 | 8 |

- `nt_license_recipe`: `char[35]` is now `struct license_recipe`, one member struct per letter of the
  code, named from how `nt_activation_prepare` uses each value.
- `oltmain_v3902`: `char[24]` is now `struct unreferenced_cells` (inferred, see below).
- `struct nt_usracc { char reserved[213]; char sex; }` and the `char unused[49]` in `struct usracc`
  are gone: `struct usracc` is the Worldgroup SDK layout, which puts `sex` at offset 213.
- `vda.unk_0x5AA`: `char[4]` is now `int`; it is 2 bytes in the 16-bit DLL and 4 here, among ints.
- `struct drink` has the 24-byte NT layout, so `struct nt_food_record` and its casts are gone.
- The 8 tails (`unk_0xA8`, `0x0C`, `0x0A`, `0x11D`, `0x12E`, `0x33`, `0x179`, `0x192`) are spare bytes of
  fixed-length records. The code gives their size only, so no type was made up for them.
- The other `char` BSS is text (`activation_code`, `screen_buf`, `text_buf`, `nt_registration_code`),
  single characters, or one-byte counters (`world_wait`).
- `build_exact.py` now stops on a byte dump of 3+, an `unsigned char` array, a new opaque `char`
  array, or any use of one of the 8 tails.

## Generated units differ from `src/` in these places (`ADJUSTED`, `VIEWS`)

`src/` used second names for one object (`player_fields_0`, `wall_vdaptr`, `oltmapN_port_*_view`).
A linked unit has one symbol, so these five functions get the same register choice another way:

- `oltprncha`: one more `(void)i;` in its existing never-evaluated hint block.
- `port_at_world_*` (3): an `if (0)` hint block naming `row` and `col` twice each.
- `cast_break_wall`: `} else {` becomes `} {`; the first branch returns, so behaviour is unchanged.

These are compiler-steering devices, not evidence of the original spelling.

## Inferred, not proven

- `oltmain_v3902`: nothing references it, so its type cannot be proven. It takes 20 bytes in the
  16-bit DLL and 24 here. Of int and long/pointer cells, only two ints and four longs give both sizes;
  their order is unknown, and it may be six separate variables. `char[20]` (`port.h`) does not fit the gap.
- `nt_license_recipe`: the functions use the first 33 of 35 values; the last two are the `unread` member.
  Member names are ours.

## Remaining

- Nothing required. `src/`, the reference DLL and sibling trees were not modified. No git commit was made.
