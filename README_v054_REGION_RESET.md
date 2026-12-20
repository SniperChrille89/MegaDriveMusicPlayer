# v0.54 – Sonic 2 region-session reset and tempo diagnostics

- Switching PAL/NTSC for an imported ROM restarts the active Z80/audio session with the selected song and new region. This is intentionally an immediate hardware reset, not a musical fade. Ordinary song changes and Stop retain the existing original fade.
- Sonic 2 timing diagnostics now capture Z80 RAM $1B81 (tempo timeout), $1B82 (current tempo), and $1B97 (PAL flag). Numbers appear in decimal in the status bar alongside audio/wall/IRQ/silence.
- No changes to YM2612, PSG, DAC, original fade routine or song catalogue.
- A fresh session starts only if region actually changes.

Test: Start Sonic 2 at 60 Hz, switch to 50 Hz, press Stop, then start a different song. Compare tempo and tempo/PALflag fields. Switch back to 60 Hz and repeat.

Status: source patch, NOT Windows-build or end-to-end audio verified here.
