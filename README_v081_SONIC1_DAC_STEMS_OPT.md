# v0.81 — Original Sonic 1 DAC / stems / optimization

- Extracts Sonic 1's original compressed Z80 DAC driver from the user's ROM using its M68K LEA source pointer and Kosinski decoder. No game code or sample bytes bundled.
- Runs the original Z80 driver continuously between 68000 music updates on the shared SoundBus. Banked ROM PCM writes to YM2612 DAC port $2A become ordinary VGM commands. No synthetic drum sounds.
- Sonic 1 STEM export now chooses the ROM's actual engine rather than always constructing Sonic3KStream. Export releases active Sonic 1 playback first to respect Musashi's single global CPU context.
- RelWithDebInfo uses /O2 for the player, synthesizer, Z80 and WAV exporter; only mda_m68k keeps /Od due to the Windows optimization-sensitive initialization failure.
- No changes to Sonic 2/3/S3K music-driver logic. Source-only build: Windows GitHub Actions / real listening verification still required. Test original DAC sound, Stop→Play, PAL↔NTSC, exported separated DAC stem.
