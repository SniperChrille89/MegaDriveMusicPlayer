# v0.76 – Report the actual Sonic 1 backend error

Windows shows a misleading hardcoded Z80 error when the new Sonic 1 68000 backend fails. The motor selection itself is correct: `createRomMusicStream` dispatches Sonic 1 to `Sonic1MusicStream`.

This version displays the actual exception or ROM-rendering error (thread-safe) in the status bar; errors from the first audio chunk are no longer treated as valid output simply because a VGM header was allocated. ROM switching clears previous error. No changes were made to the original Sonic 2/3 Z80 synthesizer or timing code.

**IMPORTANT:** This is a functional error-reporting fix, not a claim that Sonic 1 plays yet. A passing build and populated song list do not verify music generation. Capture the precise new status text when Play is pressed.
