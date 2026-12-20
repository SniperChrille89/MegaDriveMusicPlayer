# v0.71 - Native Windows Musashi fault isolation

The previous ASan workflow successfully compiled the CPU but uploaded only PDB/EXE files; no error trace was captured. This update adds a native unsanitized test runner with a 16 MiB reserve stack hypothesis test and a Windows unhandled-exception reporter writing exception code, fault address, symbol/file/line if available, plus a .dmp minidump.

Run GitHub Actions > Sonic 1 Musashi native crash capture. The workflow uploads Sonic1-Musashi-Native-Crash. If the test passes, `m68k_init()` and `m68k_set_cpu_type` work in this isolated configuration; this alone does NOT prove Sonic 1 plays. If it fails, download `musashi_windows_crash.txt` and `.dmp` with the PDBs.

No ROMs included. Sonic 2/3/S3K playback code untouched. This is an investigated stack-size hypothesis, not a confirmed CPU fix.
