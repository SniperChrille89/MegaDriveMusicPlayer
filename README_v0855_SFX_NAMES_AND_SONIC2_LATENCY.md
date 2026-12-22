# Sonic Soundtracker Desktop v0.85.5 - SFX labels and Sonic 2 latency experiment

Based on v0.85.4 (SFX Without Music). This is an experimental source package, not a confirmed Windows runtime release.

## SFX labeling
- Sonic 1 names: Sonic Retro s1disasm sounddriver SFX table. Includes A0-D0 (unknown/reserved IDs clearly indicated).
- Sonic 2 names: Sonic Retro s2disasm s2.constants.asm. Includes A0-EF (unknown/reserved IDs clearly indicated).
- Sonic 3 and Sonic 3 & Knuckles: IDs 33-DB, partially named based on Sonic Origins S3&K audio tables and Sonic 3 A.I.R. identifiers. A few IDs may differ between standalone Sonic 3 and S&K ROMs; unverified entries are explicitly labeled.
- IDs are always displayed in hexadecimal for exact comparison with the ROM sound test.

## Sonic 2 experiment
The earlier Sonic 2 stream kept about 450 ms of traced audio ahead of the Windows renderer (initial 30 frames, refill 8). That adds unavoidable SFX response latency, since a click queues a ROM command for the next emulated frame beyond this already generated audio. This build reduces the refill horizon to about 160 ms, with 12 initial frames and 5 refill frames. Sonic 1 and Sonic 3 / S&K are unchanged.

IMPORTANT: Sonic 2 was previously given a longer buffer to prevent underruns and tempo drift. Test this build for SFX response time AND uninterrupted music speed; if underruns return, the next fix should optimize the ROM worker / separate command scheduling rather than decrease buffers further.

## Validation
The updated SFX catalog unit test builds and passes on Linux. Windows CI compilation, timing, actual ROM sound playback and uninterrupted Sonic 2 tempo have NOT been verified here.

## Sources for mapping
- https://github.com/sonicretro/s1disasm/blob/AS/s1.sounddriver.asm
- https://github.com/sonicretro/s2disasm/blob/master/s2.constants.asm
- https://rsdkmodding.com/Games/SonicOrigins/Documentation/Audio/
- https://github.com/Eukaryot/sonic3air/blob/main/Oxygen/sonic3air/_master_image_template/doc/modding/audio/audio_replacements.json
