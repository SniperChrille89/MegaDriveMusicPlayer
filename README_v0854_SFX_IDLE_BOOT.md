# Sonic Soundtracker Desktop v0.85.4 — SFX without music

Based on v0.85.3. Preserves ROM channel mixer and original game audio engines.

## Fixes

- **Before first music track:** clicking an SFX bootstraps the ROM's original sound driver in silence (music command 0), using the existing asynchronous trace pipeline; the SFX is dispatched once the sound engine is initialized. No music track needs to be started first.
- **After Stop:** `fadeFinished` is a sticky native-driver state. v0.85.3 reset `romFadeEnd` to each *new* chunk's end, so the playback cursor could chase an endlessly moving target and never mark Stop complete. The first completed fade horizon is now latched once.
- **SFX during Stop fade:** the last requested SFX is deferred until the fade's audio has completed, instead of being silently dropped.
- **New music after silent boot:** a music selection while the initial SFX boot is still in progress dispatches to the same live driver after bootstrap.

## Verification

- Full Linux CMake build succeeds.
- `ctest`: 25/25 tests pass.
- Windows GUI build, real ROM SFX playback, and Stop-to-idle timing are not yet verified in this environment.

## Suggested checks on Windows

1. Open a ROM; WITHOUT starting music, click an SFX three times.
2. Start a music track; verify SFX priority and music recovery.
3. Press Stop; allow its fade to finish, then trigger SFX.
4. Select another track after Stop; check music starts and remains synchronized.
5. Play Sonic 1 Drowning to its natural end; check SFX still works.
6. Repeat for Sonic 2, Sonic 3 and Sonic 3 & Knuckles.
