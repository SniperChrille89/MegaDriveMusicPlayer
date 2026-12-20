# v0.64 – Sonic 1 actual CPU startup regression and crash isolation

This version adds a Musashi-dependent *real CPU smoke test*, not just portable tests. It checks init, reset vectors, and an RTS trampoline. The test is registered with CTest only when MDA_ENABLE_M68K=ON.

Windows/MSVC Musashi init, reset, and execution now have guards against access violations and turn them into normal runtime errors. The guards are intended to prevent the experimental Sonic 1 backend from taking down the entire Windows UI; they are not proof that the original sound driver works, nor a substitute for diagnosing memory errors.

To save the startup stage trace when testing, set MDA_SONIC1_TRACE=1 before launching MegaDriveAudio.exe. The log Sonic1_68000_startup.log will appear in the program's current working directory. Do NOT upload or commit the proprietary ROM.

Sonic 1 music is still experimental; Sonic 2/3/S3K music routines remain unchanged. No claim is made of verified Sonic 1 audio.
