# Sonic Soundtracker Desktop v0.85.6 — Sonic 1 silent SFX bootstrap fix

Based on v0.85.5. The Sonic 1 68000 original sound driver rejects ID $00 because Sonic 1 sound IDs begin at $80. v0.85.5 passed $00 from `createRomMusicStream(*rom, 0, hz)` during the first SFX click before any music. The error arose in `M68KDriver::queueSound` called by `Sonic1MusicStream::Impl` constructor.

Fix: `Sonic1MusicStream::Impl` does not enqueue a sound command for music ID $00. The existing 68000 and Z80 emulation still initializes and advances, and the clicked SFX command is subsequently queued by `player.cpp` after the silent initial audio buffer loads.

Other game engines, SFX lists, buffering, fade, channel mixer and music playback paths are unchanged.

Verification: code path checked, but Windows playback and full automated tests have **not** been run here. Local CMake configuration could not complete because an external FetchContent dependency was unavailable. Test on Windows: load Sonic 1 -> click SFX before any music; then play -> stop -> SFX -> new song. Confirm 2/3/S&K are unchanged.
