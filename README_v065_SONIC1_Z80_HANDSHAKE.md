# v0.65 – Sonic 1 Z80 handshake prerequisite

Inspected the user's original 512 KiB Sonic the Hedgehog ROM at $071B4C.
The 68000 UpdateMusic prologue reads bit 7 at $A01FFD, immediately after
requesting the Z80 bus. In earlier builds the shared Z80 RAM was all zeros,
so the sound routine could not advance to SMPS playback. Audio-only bootstrap
now seeds $A01FFD = $80, alongside the existing sound-queue idle byte
$FFF009 = $80. Added portable regression assertions for both buses.

This change is necessary for the ROM's update code to proceed, but it does
NOT prove the 68000 CPU no longer crashes or that audible music plays. It
does not execute the game's Z80 DAC loader or emulate DAC samples. Keep v0.56
as the known-good playback fallback for Sonic 2/3/S3&K.

Source ROM not bundled. You must import your own ROM.
