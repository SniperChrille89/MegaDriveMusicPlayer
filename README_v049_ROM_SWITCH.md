# Sonic Soundtracker Desktop v0.49 — hot ROM switching

Based on v0.48.1. Fixes live ROM switching in the Windows desktop player.

## What changed
- Source replacement now explicitly requests a reset from the audio worker and waits for acknowledgment before updating the ROM, catalog and song list.
- The worker resets the Windows waveOut queue, synthesizer state, Z80 session, stale render jobs, queued fades, current/pending selection and playback position.
- Opening a VGM/VGZ while in ROM mode also uses the same reset.
- The regular Stop/Next/Previous song paths remain unchanged; original-driver fade-out behavior remains enabled.
- The old ROM remains loaded if the reset cannot complete.

## Test status
- Portable Linux CMake build: successful.
- ctest: 14/14 passed (portable tests; does not execute Win32 player).
- Windows / GitHub Actions build and interactive ROM switching: not yet verified.

## Manual test
1. Start Sonic 3 (E) ROM and play Angel Island Act 1.
2. While it is playing, Open ROM -> choose Sonic 3 & Knuckles ROM. No notes from Sonic 3 should continue, and new catalog should appear.
3. Play an S3K track, switch back to Sonic 3 without restarting the application.
4. Check Stop fade and selecting next track within each ROM, plus stereo/mono.
5. Optionally open a VGM file from ROM mode and confirm the new source plays.

ROM binaries are not included.
