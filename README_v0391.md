# v0.39.1 – Windows build fix

- Fixes MSVC error C2065 at src/player.cpp in WM_EXPORT_PROGRESS: uses the main window procedure WPARAM `w` instead of undeclared `wp`.
- No changes to PAL audio timing, the YM2612 renderer, the seven-stem export or fade behavior.
- Full Windows build not executable in this Linux container; GitHub Actions required for confirmation.
