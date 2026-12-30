# Drift 0.10.3 regression checks

## Verified on Windows x64

- Both x64 and ARM64 linked with the Rust layout backend. Only x64 executed on this PC. The layout differential check passed 10,000 generated cases and 13,739,712 comparisons.
- Hidden desktop checks passed for health guard, profile and theme round trips, dock ordering, bar positions, calendar, launcher commands, mixer, settings search and navigation, game detection, tray matching and filtering, saved Control Center sizes, ordering, drag, removal and gallery. Synthetic OCR was unavailable. Live audio routing was skipped.
- The stability fixture checks foreground efficiency with and without an exemption, changed tray labels and both crosshair rendering paths. Per path, 100 enable, repeat-sync and disable cycles must produce one window, one bitmap upload and 100 placements. Check the USER count returns to baseline on teardown.
- 51 Settings opens and closes, 6,000 editor gestures with undo, synthetic DPI and secondary bounds passed. Ten rounds of all twelve floating views verified window and visual release after each close. These tests suppress visible presentation and live subscriptions.
- With isolated sample data, Notes passed legacy import, editor, colour swatch and card, save, deadline, deletion and restore checks. Translate swapped sample languages and text, cleared both fields and released browser and host. No translation request was sent.
- Material lab checked a neutral grid, edge displacement and foreground preservation. Reviewed a rendered Settings page for the new chrome and row icons.

## Repeat locally

Run from the development root with the Windows build prerequisites. Use an empty temporary working directory for each run. The launcher timings append to existing files.

```powershell
$env:DRIFT_RUST = 'required'
./source/build.ps1 -Arch both
./tools/Check-Layout.ps1
$exe = (Resolve-Path ./Drift-x64.exe).Path
$dir = Join-Path $env:TEMP ([guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path "$dir/build" -Force | Out-Null
$env:DRIFT_STABILITY = $env:DRIFT_VIEW_CYCLES = '1'
$env:DRIFT_SOAK = $env:DRIFT_BENCH = '1'
$env:DRIFT_CHECK_NOTES = $env:DRIFT_LOCAL_TRANSLATE = '1'
$p = Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList '--test' -WindowStyle Hidden -Wait -PassThru
if ($p.ExitCode) { throw "Check failed in $dir" }
Get-Content "$dir/check.txt","$dir/stability.txt","$dir/editor-stability.txt","$dir/pacing.txt"
```

## Outstanding physical and long-running checks

1. Repeat each build with the same saved settings, display mode, wallpaper and workload after warm-up. Log several hours, including sleep and resume, and check private memory, browser exits, handles and GPU commitment for sustained growth.
2. Record comparable gameplay runs with the overlay off, on and re-enabled at least 50 times per backend. Compare frame times, average FPS and 1% lows. Check monitor switching, exclusive and borderless modes, focus changes, exceptions and recovery after exiting the game.
3. Check desktop and pinned views across physical displays at different DPI. Exercise fresh and resumed Settings after 12 seconds hidden. Verify custom pages, spacing, sliders and undo across restarts.
4. Test five real tray applications for hover, single, double and right click including hidden icons and Explorer restart. Check for taskbar flashing or wrong targets. Windows accessibility providers vary.
5. With explicit permission for live capture, compare static and animated wallpapers and video behind glass. Measure delivered frame cadence, idle callbacks, latency and dropped frames. Check the native profile separately with no capture.
6. With non-sensitive sample text, verify online translation, provider errors, opt-in browser handoff and cancellation. Repeat extended WebView sessions and confirm children exit after the last widget closes. Run on ARM64 hardware before declaring runtime parity.
