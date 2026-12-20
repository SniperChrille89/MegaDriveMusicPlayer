# v0.72 – Musashi stack reserve and exit validation

The v0.71 Windows artifact contains these lines:

```
[CORE] entering m68k_init
[CORE] m68k_init returned
[CORE] m68k_set_cpu_type returned
```

This means the direct test reached the end of both Musashi init calls with its enlarged 16 MiB stack; however the action did not include a definitive process exit status and did not report a full CTest pass.

This update:
- Applies `/STACK:16777216` to the Desktop EXE, 68000 startup test, standalone 68000 probe and engine selector test, when applicable. It remains enabled on the existing direct C test.
- Adds an explicit success marker to the direct test.
- Replaces native-shell redirection in GitHub Actions with `Start-Process`, separate stdout/stderr files and an explicit exit-code file.
- Runs CTest only after successful native process exit.

**Not a verified Sonic 1 audio fix.** The direct CPU test is still only a necessary prerequisite. Do not package any Sega ROM in the repository.
