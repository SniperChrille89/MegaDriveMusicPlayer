# v0.80 – Sonic 1 Stop → Play lifecycle correction

Sonic 1 now produces live Green Hill FM/PSG in v0.79, but pressing Stop and
then Play caused `Only one Musashi 68000 instance supported`. Direct song
changes worked because they reused the existing CPU session.

## Root cause

`player.cpp` ended playback with `activeRomStream=false` but retained the
`shared_ptr<RomMusicStream> romStream`. The old stream continued to own a
`M68KDriver`, which owns Musashi's global callback context. Creating a second
stream triggered the singleton safeguard.

## Fix

- After the original-driver Stop fade has completed and the audio has drained,
  finish any pending async ROM extension before releasing `romStream`.
- Before any new ROM session, release a stale inactive stream as a defensive
  cleanup, again joining pending async extension work.
- Keep an active ROM stream untouched so seamless song changes still work.
- Exercise two successive `M68KDriver` constructions and ROM/RTS cycles in
  the existing Windows startup regression test.

No change to YM2612/PSG synthesis, original music data, 50/60 Hz clock, or the
Z80 playback path for Sonic 2/3/S3&K. No copyrighted ROM is included.

**Validation**: source-level lifecycle fix; Windows manual Stop → Play and
Musashi regression test require GitHub Actions/Windows verification.
