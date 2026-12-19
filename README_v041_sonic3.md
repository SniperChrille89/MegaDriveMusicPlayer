# Sonic Soundtracker desktop — v0.41 first Sonic 3 standalone integration

This is the **first experimental milestone**, not a claim that Sonic 3 standalone playback is already verified. It preserves the v0.40 Sonic 3 & Knuckles code and seven-stem export path.

## Included

- ROM recognition now distinguishes Sonic 3 standalone, Sonic 3 & Knuckles, Sonic 2, and Sonic 1.
- Sonic 3 standalone gets a *candidate* song list with clearly S&K-only stage songs excluded.
- When importing a Sonic 3 standalone cartridge, the app attempts to locate and decompress its **own original Z80 sound program** using the existing extractor. If it cannot find compatible driver pointers, it shows a detailed compatibility message **without replacing the currently loaded ROM**.
- When extraction passes, the experimental Sonic 3 ROM is routed through the existing Z80 session and sound-test commands; correct titles, song IDs, original driver compatibility, fade and sound must still be verified with a legally obtained Sonic 3 cartridge.
- S3K behavior remains untouched. Portable ROM catalog unit tests cover four distinct ROM families.

## Next validation

1. Compile with GitHub Actions (Windows, Z80 enabled).
2. Load an original Sonic 3 standalone binary ROM. Record whether the driver bootstrap succeeds.
3. If successful, listen to Angel Island 1, Hydrocity 1, IceCap 1 and the original miniboss/credits; compare to the cartridge in a trusted emulator.
4. If bootstrap fails, do **not** substitute S3K sound data: adjust the extraction pattern based on a validated Sonic 3 ROM revision.
5. Verify the standalone song command table before calling this playable/stable.

No Sega ROMs or original sound-driver binary blobs are included in this archive.
