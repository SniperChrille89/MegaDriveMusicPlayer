# v0.63 — Fix CMake target-definition ordering

GitHub Actions configuration previously failed at CMakeLists.txt:163 because
`target_compile_definitions(MegaDriveAudio ...)` was called before
`add_executable(MegaDriveAudio ...)`.

This release moves `MDA_SONIC1_AUDIO_ENABLED=1` to after target creation,
conditionally enabled only when both `MDA_ENABLE_Z80` and `MDA_ENABLE_M68K` are ON.
No ROM audio timing, emulation, fade, or UI behavior is changed.

Run the normal **Build Windows Player** workflow with both CPUs enabled.
This only fixes the observed configure error; successful MSVC compilation and
actual Sonic 1 sound playback remain to be verified on Windows.

ROM files are not included.
