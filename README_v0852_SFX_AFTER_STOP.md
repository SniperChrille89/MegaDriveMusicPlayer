# Sonic Soundtracker Desktop v0.85.2 — SFX after Stop

Based on the user-tested reconstructed v0.85.1 project.

## Fix

After the original five-second Stop fade finishes, the existing ROM CPU + audio-chip session now remains active and its VGM trace continues to advance in silence. This allows standalone effects after music is stopped, with correct channel ownership and music/SFX state in the original sound driver. Do not unload the ROM driver on ordinary Stop; only release it on a ROM/source reset or shutdown.

- During the Stop fade, effects remain temporarily blocked to avoid clobbering fade commands (unchanged behavior).
- After fade completion, SFX clicks are accepted without a new music track.
- Play on the stopped selection sends its music command to the same live driver.
- Double-clicking a song in the list after Stop resumes music in the same session.
- Repeated Stop when already idle does not start another fade.
- Opening another ROM still tears down the old driver to preserve Sonic 1's singleton Musashi safety constraint.

## Verification

The Windows/MSVC executable and actual ROM playback have NOT been tested in this environment. Test on GitHub Actions and check especially Sonic 1: song -> Stop fade -> SFX -> SFX -> Play -> song, and switch ROM afterward. Sonic 2/3/S&K should also be checked. All raw SFX candidate IDs from v0.85.1 are still provisional.
