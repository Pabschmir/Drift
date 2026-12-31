# Drift 0.11.0

**Stable release for Windows 11 · x64 and ARM64**

Find apps and settings in one search, give each display its own layout and tune the look of individual surfaces. This is the only release available for download. Before upgrading, save a copy of your current installer and data.

## What’s new

- **Search from Start.** Type `battery`, `remove app`, `wifi`, `drivers` or `glass`. Compare Windows Settings, Control Panel, commands and Drift controls in one list. Use **Ctrl + Tab** or **Ctrl + 1–6** to switch categories without losing your query. In **Settings → Start & search**, choose a default category, adjust application priority, hide sources or reorder groups. Web suggestions start off. Existing direct commands, calculations and folder shortcuts still work.
- **Make each display your own.** Select the display in Desktop bar settings. Follow the primary layout, copy it once or choose independent widgets, placement, thickness and clock options. There is still one dock.
- **Customize the look.** New profiles start with **Drift Default**. Adjust glass by surface, set opacity and readability separately, or build a linear or radial gradient with up to 12 stops. Existing users can explicitly restore the visual preset in Appearance. Capture remains a separate permission.
- **Use everyday tools.** Filter unwanted media apps, drag the crosshair settings panel, add Shelf to the desktop bar, and try the revised application menus. Retired Shazam controls drop out of older layouts. Existing icon customization and notification sounds carry over.
- **Explore Calendar carefully.** The unified view includes local calendars and experimental Google and iCloud support. Provider access requires separate credentials and setup. Try a throwaway calendar first. Simple writable events support changes. Edit recurring meetings and invitations in the provider’s app.
- **Check startup and recovery.** Drift now distinguishes registration from Windows startup approval, restores saved dock preferences earlier and checks its guard before activating the replacement tray. This release also addresses delayed taskbar restoration, avoids two simultaneous installers and fixes uninstall on a fresh classic install.

## Install or upgrade

1. **Back up first.** Quit Drift normally and confirm Windows navigation returns. Keep a private copy of your current data and the matching previous installer. Classic profiles live in `%LOCALAPPDATA%\Programs\Drift`. MSIX uses the app’s local Drift data, which Windows can redirect under its package folder. Keep settings, themes, pins and notes together. If you cannot identify your data or recovery path, wait to upgrade.
2. Download **one** installer from the [release assets](https://github.com/Pabschmir/Drift/releases/tag/v0.11.0). Compare its SHA-256 with `SHA256SUMS.txt` using `Get-FileHash` in PowerShell. The files use the existing self-signed Drift certificate. Windows may show an untrusted publisher. Stop if the file or signer is unexpected. Do not disable Windows security.
3. **Classic** — Run `Drift-Setup.exe` under your own account. Use this for a new classic install or an existing classic copy. Notification registration and packaged sign-in depend on Windows policy. **MSIX** — Open `Drift.msixbundle` in App Installer if the Drift publisher is already trusted. For certificate guidance, see the [installation guide](https://github.com/Pabschmir/Drift/blob/v0.11.0/INSTALL.md#msix-with-notification-support). Confirm the public certificate fingerprint independently before making any trust change. Never install it as a trusted root.
4. Keep the same installer type on upgrades. Leave the Windows taskbar visible for the first run. Do not install alongside a portable or registered developer preview. Leave `Drift-update.p7m` unopened. Open **Settings → Advanced** and confirm **0.11.0**. Windows package details show **0.11.0.0**.
5. Fresh installs start with sign-in off. Check **Windows Settings → Apps → Startup** if you opt in. If Drift reports a legacy entry, review it before turning on another startup route.

## Known limits

- File-level installation, upgrade, uninstall and rollback checks passed with synthetic profiles. Windows registration, real sign-in, ARM64 execution, Explorer failure and mixed-DPI hot-plug still need physical testing.
- Five synthetic recovery cases remain open. Explorer disappearing during shutdown, external visibility changes, auto-hide changes between checks, refused work-area release and failed auto-hide readback can leave state unconfirmed. A permanently unresponsive Explorer cannot guarantee restoration. Avoid deliberately restarting Explorer or forcing the guard closed.
- Some system links depend on hardware, Windows edition or policy. Calendar sync was tested with simulated providers only. An earlier automated WebView2 test missed the colour picker intermittently. Large file searches can take time on a cold cache. Please report blank controls, sustained CPU use or memory growth after returning to idle.

## Roll back

Press **Ctrl + Alt + Shift + D** to quit Drift. Verify the native taskbar, Start menu, display work areas and auto-hide preference. If navigation has not returned, stop and report what happened. Do not kill the guard or start a second copy.

Back up newer edits separately. Confirm that you have a verified previous installer and a private copy of your data **before uninstalling**. For a classic upgrade, check `%LOCALAPPDATA%\Programs\Drift\Previous\Drift-Setup.exe` and copy it elsewhere first if present. Uninstalling removes this copy. If you need an archived installer, contact the maintainer before proceeding.

Uninstall Drift in **Windows Settings → Apps → Installed apps** and reinstall the saved version using the same installer type. Windows may block an MSIX downgrade or remove app data during uninstall. Restore the earlier profile only if necessary, with Drift closed.

## Send feedback

Try one normal restart of Drift, a saved dock change, a search filter and a Settings change. If you use two screens, check each bar. [Report an issue](https://github.com/Pabschmir/Drift/issues/new) with the version, installer type, Windows build, display scaling, steps, expected result and what happened. For startup issues include whether Windows marked Drift enabled and whether the Windows taskbar came back. Crop private content. Never attach a raw profile, credentials, calendar content or full diagnostic logs.

## Release checks

The release uses the public Windows identity **Drift.Desktop**, the existing publisher pin and one disabled **DriftSignIn** task. A developer preview has a different identity. Its successful desktop trial does not establish that the installer handles every startup scenario.

| Area | Verified for 0.11.0 | Still to verify |
|---|---|---|
| Installers | x64 and ARM64 payload checks, signed package and feed, exact executable and loader comparisons, wrong tag and altered file rejection | Windows registration, sign-in policy, real upgrade and rollback |
| Profile | Empty directory, previous signed 0.10.3 payload, reinstall, locked-file reversal, file removal with and without an earlier installer, synthetic settings and notes retained | Use a private backup before upgrading a real profile |
| Desktop | 480 active paired dock deliveries, guard handoff, tray artwork and menu handling on an isolated desktop | Sleep, hot-plug, mixed scaling, gaming, accessibility and true shell recovery |
| Recovery | 85 clean fixtures of 90, 240 deterministic event permutations, seven injected errors detected. Five open cases listed above | Actual delayed Explorer dispatch and Windows update behavior |
| Rendering | Native x64 hidden tests for materials, theme round trips, 12-stop gradient reopening, synthetic calendar transports, layout and the notes editor | Hardware ARM64 runtime, long sessions and interactive picker behavior |

The slow restoration path is limited to the guard. It retains its ownership lease for up to ten seconds of visibility readback if Explorer is delayed. A pending hide cannot be confirmed by an already visible taskbar. A late hide is compensated only after an observed transition with an owner check. Permanently stalled delivery reports failure. The UI keeps its original wait limit. Simulated timing cannot establish physical Windows behavior.

**Release maintainers.** Keep the next stable package version higher than **0.11.0.0**, for example **0.11.1.0**. The signed feed uses the exact tag v0.11.0. The updater uses numeric version triples and the latest stable release API. Build full regression binaries first. For the installer payload set the process environment variables DRIFT_DISTRIBUTION=1 and DRIFT_RUST=required before rebuilding both architectures. For feed and note checks run the matching full test binary from an isolated folder with copies of the signed files. No private signing material is included.
