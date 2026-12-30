# Oltima 2000 (`TTIOLT.DLL / DIAOLT.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Oltima 2000 |
| **DLL / Binary ID(s)** | `TTIOLT.DLL / DIAOLT.DLL` |
| **Version(s)** | 1.01 (DOS) / 1.11 Elwynor (NT) |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32) |
| **DOS Byte-Exact** | Whole-DLL Exact (`cmp -s` exit 0) |
| **NT Byte-Exact** | Whole-DLL Exact (`ELWOLT.DLL` & `diaolt.DLL`, `cmp -s` exit 0) |
| **Humanization** | Full (Paladine-polished) |
| **Source Unification** | Unified `src/` (`#ifdef GCWINNT`, 8 merged `OLT*.C` files) + DOS & NT whole-DLL byte-exact harnesses |
| **Support Utilities** | None |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Known Original Bugs & DOS/NT Divergences (For Future Light-Patch Pass)

> Kept verbatim in this repository to preserve byte-exactness (`cmp -s` exit 0). Planned for cleanup in a future light-patch branch.

- **Obsidian DOS vs. NT Audit Findings (P0/P1/P2):**
  - **P1 (NT `OLT-PORT-01`):** NT `jailent` is 16 B/cell (370 B record) vs shipped `ELWOLTJL.BCR` 15 B/cell (350 B) — jail cells 1–19 misread.
  - **NT R34 (`OLT-OB6`):** Pager covers Strength row during character creation and swallows a keystroke.
- **Preserved original bugs / `(sic)` quirks:**
  - `OLTMAGIC.C`: /* (sic) the wrong class is told but the item still works */
  - `OLTMAGIC.C`: /* The GREATCURE spell: the hit points (player.hit_points) of the one the caster fights are set to his top hit points (player.max_hit_points
  - `OLTMAIN.C`: /* activation file, never opened (sic) */
  - `OLTMAIN.C`: /* The start-up routine of the module, run once when the system loads it (exported as init__oltini). It reads the module's description from 
  - `OLTMAIN.C`: /* (sic) the number is read and then thrown away */
  - `OLTMAIN.C`: /* The shut-down routine of the module block (the finish routine). It closes the message file and the Btrieve files. The activation file is 
- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *NE comparison:*
    - The built DLL was not run in a BBS.
- **256-Line NT Testing (`node-cap-retest`):** Requires `CYCLE` (`240`) status-queue deferral in host harness to avoid 65,536-event watchdog loop on `ELWOLT.DLL`.

## Version History (Git Tags)

- **`v1.0-ttiolt`:** Oltima 2000 (TTIOLT.DLL DOS + NT byte-exact)
- **`v1.11-diaolt`:** Oltima 2000 v1.11 (DIAOLT.DLL unified DOS + NT byte-exact)

## Release Notes (Patched / Dual-Platform)

See [`RELEASE_NOTES.md`](./RELEASE_NOTES.md) for the full sysop changelog, bug fixes, and DOS/NT design choices.
- **NT Jail Record Stride Mismatch (`OLT-PORT-01`):** Added `#pragma pack(push, 1)` around `struct jailent` (15 B) and `struct jail` (350 B) in `nt/SRC/OLTIMA.H`, fixing the NT bug where 16-byte alignment opened `JL.DAT` at 370 B vs the shipped `ELWOLTJL.BCR` 350 B schema (which misread jail cells 1–19).
- **Uppercase `SHORT`/`LONG` String-Literal Corruptions:** Fixed 24 occurrences in `src/OLTMAGIC.C` and `src/OLTMAIN.C` (`"SHORT Sword"` → `"Short Sword"`, `"LONG Sword"` → `"Long Sword"`, `"for a SHORT/LONG time."`, `"Provides LONG lasting light."`).

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
