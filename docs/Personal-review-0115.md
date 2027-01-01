# Drift 0.11.5 · Personal review for Windows x64

This unsigned archive is for local review. Extract all six files together in a new writable folder. The review host uses the normal per-user identity, settings and single-instance behavior. For a hands-on review, use a **separate test account or VM** with no active or registered copy of Drift. Keep your current installation, settings and backups in place. No installation or update is required.

## Review without capturing a display

1. Open Settings → Capture. Instant Replay is off. Check the Save clip shortcut, the Manual recording action, the video quality and the target display.
2. Select Instant Replay to inspect the confirmation. **Cancel**. Repeat for Manual recording. Neither prompt starts a recorder on its own. Leave “Ask for microphone” off.
3. Go to Settings → Widgets or type `>library` in Start. Press Ctrl+F and search for “replay”. Select the Capture result under Widgets. Choose a bar position, a Control Center page and a dock. A mirrored dock shares changes with the main dock. A “This display” dock keeps separate widget pins. Use `>capture` for the flyout and `>widgets` for the floating widget editor.
4. Open Capture from each location. Remove the dock pin and check that the other two still work. Restart the review copy in the same test account to check placements.
5. To inspect the recording flow using generated content only, run this in PowerShell in the extracted folder. It creates a temporary test directory and two short MP4 files with a generated tone. The harness has no display source or microphone input.

```powershell
$case = New-Item -ItemType Directory "$env:TEMP/Drift-Pattern-$([guid]::NewGuid())"
$null = New-Item -ItemType Directory "$case/build"
$env:DRIFT_REVIEW_PIPE = '1'
try {
    $p = Start-Process -FilePath "$PWD/Drift.exe" -ArgumentList '--dock-review 1' -WorkingDirectory $case.FullName -WindowStyle Hidden -Wait -PassThru
    Get-Content "$case/capture-check.txt"
    if ($p.ExitCode) { throw "Review check failed ($($p.ExitCode))" }
} finally { Remove-Item -LiteralPath Env:DRIFT_REVIEW_PIPE -ErrorAction SilentlyContinue }
```

## How Capture works

After explicit consent, Instant Replay starts buffering. Ready means video can be saved. Select **Save clip** or use **Ctrl+Alt+F10** if available. A custom shortcut or explicit removal takes priority. Busy means the key could not be registered. Choose a free combination under Capture → Shortcuts. Recording can run alongside replay. **Stop all** ends both, including when a single mode is still starting. Files already being written may take a moment to finish. The flyout lists the two most recent files in this run. Open recordings shows the saved files on disk.

The opt-in sign-in prompt requires Drift to start with Windows. It never grants consent. Audio and microphone are separate. Changing the display, folder or encoding options affects the next session.

## Limits and rollback

Capture needs a working Windows hardware H.264 encoder and the x64 Visual C++ runtime. Start with 1080p30. Sustained 1440p60 needs further testing. Web features use WebView2. The classic Record desktop tool remains separate and uses OBS Studio.

Close the review copy with **Ctrl+Alt+Shift+D** and keep any clips you want. Discard its extracted folder when finished. Continue using the existing installation in your regular account. Do not carry the test profile back to 0.11.4. An older Control Center reader cannot interpret newly added tile kinds. If testing a profile copy, restore the original copy before downgrading.

The archive includes Capture-notices.zip for Crust and the helper dependencies, and WebView2-LICENSE.txt for the loader. Keep them with the binaries.
