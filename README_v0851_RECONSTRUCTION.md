# Sonic Soundtracker Desktop v0.85.1 — reconstruction from v0.84

This is **not the original lost v0.85.1 ZIP**. It is a reconstructed development candidate based on the user-supplied v0.84 source archive.

## Changes

- Tracklist shortened with a separately scrollable SFX list below it.
- SFX entries can be triggered with one mouse click (including repeatedly clicking the same row), without changing music selection or invoking a track transition.
- Commands are queued from the UI to the existing persistent ROM audio worker, which dispatches them through the original driver via `sendCommand`.
- A portable SFX catalog smoke test is added, explicitly compiled with C++17 (fixes the previous C7525 build-settings issue).

## Important limitations

- Raw **candidate command numbers**, not authenticated named effects. Candidate ranges are exploratory and may include invalid IDs or other driver commands for some ROM revisions. Do not treat this as a verified SFX mapping.
- The current `sendCommand` path queues a single request; rapid clicks before worker dispatch may coalesce.
- Sound effects require an already-active ROM playback session. If music is stopped or the ROM is scan-only, there is no running driver to receive the command.
- The original v0.85 SFX dispatch implementation and its labels are unavailable, so exact equivalence to the lost v0.85.1 cannot be claimed.
- Windows building and listening require GitHub Actions/user verification.

The v0.84 engine, mixer baseline, fade/stop behavior, and ROM support are otherwise intentionally unchanged.
