# Drift 0.11.5 for Windows 11

[Downloads](https://github.com/Pabschmir/Drift/releases/tag/v0.11.5) · [Install and verify](../INSTALL.md) · [Quick guide](../Quick-guide.md) · [Screenshots](Gallery.md)

## Save a clip

Open `>capture` in Drift Start. Turn on **Instant Replay**, check the selected display and confirm. When **Ready** appears, select **Save clip** or use **Ctrl+Alt+F10** if available. Current shortcut assignments take priority. **Manual recording** works independently. **Stop all** ends both. Removing an icon leaves the active session running.

Capture defaults off and runs in a separate helper. A recording includes the whole display, including visible notifications. Game-only audio changes the sound source. The microphone requires separate consent. The sign-in preference asks before starting each time. Review your recording folder under **Settings → Capture → Storage**.

Start with **1080p at 30 FPS**. Capture requires a working hardware H.264 encoder and the appropriate Visual C++ runtime on x64. Driver load, protected content and display changes can affect recording. If recording fails, check free space, use automatic encoder selection and try a lower frame rate. The OBS Studio integration remains separate.

## Place widgets and launch apps

- Choose **Settings → Widgets** or type `>library`. Search 58 widgets and choose positions on the standard desktop bar, a Control Center page and a dock. Mirrored docks share the main layout. **This display** keeps local windows and explicitly pinned widgets. [Placement and compact layout limits](Widgets-0115.md)
- Open **Settings → Start & search → Keyboard Start monitor** for primary, cursor, active window or a particular display. Clicking a Start button uses that button's display. [Monitor behavior](Start-monitor.md)
- Drift checks equivalent launch targets when shortcuts become stale. Different arguments can represent different launch modes. If the app cannot be identified reliably, choose **Locate replacement** and verify the file. [Launch resolution](Launch-reliability.md)
- macOSicons matching is optional. Review app names before granting permission. Drift limits lookups to 45 per rolling 30 days across automatic and manual searches. Your provider's own limits still apply. Use **System icons** to restore Windows artwork.
- Preview twelve Harmonic Glass sounds in Notifications or keep Drift Classic. Volume and mute choices remain available.

## Release checks

Both installers include x64 and ARM64 hosts, the corresponding optional recorder, WebView2 loader and licensing notices. Package checks compared both sets of files, verified all twelve WAV resources and 58 widget identifiers, and verified the updater signatures and hashes. Negative tests rejected changed data, a wrong tag and an invalid signature.

An x64 classic upgrade from 0.11.4 preserved preferences, appearance and notes. The app and shell recovery process restarted with Capture off. ARM64 was cross-built and checked at the package level. ARM64 hardware and an in-place MSIX upgrade remain untested.

Synthetic tests on one AMD H.264 encoder decoded 360 of 360 frames at 1080p30 and 3,600 of 3,600 frames in each of two 60-second 1440p60 trials. Earlier trials missed frames. Live games, display acquisition and microphone recording were outside these tests. See the [Capture implementation and test instructions](../capture/README.md) and [Crust attribution](../capture/UPSTREAM.md).

## Calendar

New Google sign-ins remain unavailable. iCloud setup remains experimental. See [calendar limitations](Release-0.11.2.md#calendar).

## Roll back

1. Before updating, save the old installer and a private copy of settings, themes, notes and any recordings you need. A previous version cannot read the new Control Center tile types.
2. Stop recording and wait for pending saves. For a classic installation, use **Settings → Updates → Roll back Drift** if available. Otherwise quit with **Ctrl+Alt+Shift+D** and confirm that the Windows taskbars return.
3. For manual rollback, uninstall Drift through Windows Settings and reinstall [0.11.3](https://github.com/Pabschmir/Drift/releases/tag/v0.11.3) through the same channel. Removing an MSIX can remove its data. Restore your pre-upgrade profile while Drift is closed. Check your sign-in preference after restarting.
