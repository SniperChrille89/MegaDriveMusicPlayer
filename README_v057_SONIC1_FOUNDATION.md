# Sonic Soundtracker Desktop v0.57 — Sonic 1 groundwork

## Verified architecture

Sonic the Hedgehog (1991) uses a Motorola 68000 SMPS music sequencer; its Z80 program plays DAC samples. Sonic 2 and Sonic 3 use their Z80 music sequencers. **Using the Sonic 2 Z80 bootstrap to play Sonic 1 would be incorrect.**

## Implemented

- ROM recognition and 19 original Sonic 1 BGM command IDs ($81–$93), including stage and non-stage music.
- Conservative ROM scan for a *19-entry absolute 68000 pointer table* with structurally plausible SMPS song headers. Unknown or hacked ROMs remain explicitly unverified.
- Driver-facing 68000 memory map (64 KiB mirrored work RAM, Z80 bus request/reset, YM2612 and PSG register ports) with synthetic hardware tests.
- Sonic 1 ROM can be opened in scan-only mode with labeled track entries and informative sound driver diagnostics.
- Portable `mda_sonic1_inspect` command-line ROM diagnostics tool (no audio playback); run it against a *user-provided* Sonic 1 ROM.
- A test fixture proves table recognition and rejection of corrupted pointers. No game ROM is included.
- Existing Sonic 2/Sonic 3/S3K playback and region behavior remain unchanged from v0.56.

## NOT YET WORKING

Sonic 1 live audio playback and the 68000-to-Z80 DAC synchronization. The project already contains an experimental Musashi 68000 bridge (`src/hardware/m68k_driver.*`), but it still requires a genuine sound-only SMPS execution harness, ROM-specific entry point discovery, bus coordination, and sample-accurate chip trace integration. The Musashi build remains opt-in via `MDA_ENABLE_M68K` and requires external source downloads; it is not part of the default GUI build. No claim is made that Sonic 1 plays in this version.

**Reference:** sonicretro/s1disasm `s1.sounddriver.asm` / `sonic.asm`. Unlike Sonic 2, the stock Sonic 1 PAL timing must remain audibly different at 50 Hz.
