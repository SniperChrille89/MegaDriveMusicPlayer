# Sonic Soundtracker Desktop v0.51 – Sonic 2 audio experiment

This version routes Sonic 2 through its own original Saxman-decompressed Z80 bootstrap, its own queue byte `$1B88`, PAL byte `$1B97`, and music IDs `$81–$9F` from Sonic Retro's `s2disasm/s2.constants.asm`. It retains the existing shared Z80/YM2612/PSG streaming engine and Sonic 3/S3K code paths. Source ROMs are not distributed.

**Status: EXPERIMENTAL, not confirmed playable.** The original Sonic 2 Z80 sound driver is now given a live playback path, but original song-bank data handling, timing and DAC have NOT been validated via real Windows playback. The song titles come from disassembly, not embedded ROM strings. The source ROM used for exploration has a nonmatching checksum / `[b7]` dump label. Do not treat successful bootstrap extraction or a green CTest run as proof of audibly correct sound.

**First real test:** Import Sonic 2 and select Emerald Hill Zone `$82`. Compare sound and verify Chemical Plant `$8E`. If silent, capture diagnostics/log; do not assume audio is correct or tune arbitrary constants. Sonic 3/S3K baseline is v0.49.

**Note:** The original Sonic 2 fade command is `$F9`, with its countdown at `$1B84–$1B85`; the shared UI queues a 3/5-second native fade. The precise musical transition is not yet listener-verified.

Sources: https://github.com/sonicretro/s2disasm/blob/master/s2.sounddriver.asm ; https://github.com/sonicretro/s2disasm/blob/master/s2.constants.asm
