# v0.74 – Fix Windows diagnostic collection (not a Sonic 1 playback fix)

- GitHub Actions ASan now invokes the native executable with `Start-Process`, with explicit and separately saved stdout/stderr/exit code, instead of piping native stderr through PowerShell.
- Diagnostics are uploaded even when the process fails, including musashi_asan_exit.txt and musashi_asan_stderr.txt.
- The three Sonic 1 diagnostic workflows now run manually (`workflow_dispatch`) instead of on every push. Normal Windows and Z80 CI are retained.
- The Windows Release core test now emits verbose output.

**Known:** The RelWithDebInfo /Od native smoke test passes (exit_code=0). The Windows Release test fails; the ASan run reports exit 1 with no captured diagnostic output in v0.73. This package fixes evidence collection, not the underlying optimized-build defect.
