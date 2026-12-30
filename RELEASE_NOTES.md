# Release Notes — Oltima 2000 v1.11-fixed (DOS + NT)

## What's Fixed / New in This Release

- **Uppercase `SHORT`/`LONG` String-Literal Corruptions:** Fixed 24 occurrences in `src/OLTMAGIC.C` and `src/OLTMAIN.C` (`"SHORT Sword"` → `"Short Sword"`, `"LONG Sword"` → `"Long Sword"`, `"for a SHORT/LONG time."`, `"Provides LONG lasting light."`).
- **NT Jail Record Stride Mismatch (`OLT-PORT-01`):** Added `#pragma pack(push, 1)` around `struct jailent` (15 B) and `struct jail` (350 B) in `nt/SRC/OLTIMA.H`, fixing the NT bug where 16-byte alignment opened `JL.DAT` at 370 B vs the shipped `ELWOLTJL.BCR` 350 B schema (which misread jail cells 1–19).

## DOS vs NT Behavioral & Compatibility Choices

- Aligned NT `JL.DAT` record layout to the 350-byte DOS / shipped `ELWOLTJL.BCR` layout so DOS and NT jail databases match cleanly.

## Sysop Installation

1. Back up your existing module `.DLL`, `.MSG`/`.MCV`, and `.DAT` files.
2. Unzip the matching release package (`*-dos.zip` for MajorBBS 6.2 / Worldgroup 2 DOS, or `*-nt.zip` for Worldgroup 3.x NT) into your BBS server directory.
3. Run `CNF` / Worldgroup Configuration to verify module options and restart the BBS.
4. To reproduce the original unmodified shipping binary, check out the frozen `byte-exact` tag/branch in this Git repository.
