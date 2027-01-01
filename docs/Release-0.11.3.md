# Drift 0.11.3 for Windows 11

[Downloads](https://github.com/Pabschmir/Drift/releases/tag/v0.11.3) · [Install and verify](../INSTALL.md) · [Quick guide](../Quick-guide.md#docks-on-multiple-displays)

## Docks and fullscreen apps

To add a dock, go to **Settings → Dock & taskbar**, select another monitor and turn on **Enable dock on this display**. Existing layouts stay in place. Use **Move main dock** if you only want to relocate your current dock.

| Mode | What appears | Where edits apply |
| --- | --- | --- |
| [Mirror primary](images/dock-mirror.png) | The main dock layout | Main dock and all mirrors |
| [This display](images/dock-local.png) | Open windows on this monitor, including minimized windows | The list follows windows automatically |
| [Independent](images/dock-independent.png) | Separate pins, folders, icons and a choice of running apps | Only this display |

Right-click **Tools** and choose **Remove folder**. Confirm to remove the folder, even if it is the last one. Apps and linked files stay on the PC. Right-click empty dock space and choose **New app folder** to create a folder later.

Drift checks fullscreen windows separately on each monitor. Enable **Reveal with Start** to bring the dock back when you open Start on that screen. Dismissing Start restores normal fullscreen and auto-hide behavior.

## Known limits

- Exclusive fullscreen and protected games may block overlays and previews. Windows can report an unexpected monitor for a window that was already minimized when Drift started.
- Extra docks and the desktop bar have separate settings. The bar supports one companion display. Taskbar replacement still affects all displays.
- If Windows or another program changes taskbar visibility or auto-hide, Drift may be unable to confirm recovery. Check that Windows navigation works before choosing **Retry**.

## Calendar

New Google sign-ins remain unavailable. iCloud setup is experimental and uses an app-specific password. Calendar provider tests used offline fixtures only. [Supported edits and calendar limitations](Release-0.11.2.md#calendar) are unchanged.

## Release checks

- The x64 desktop check covered two monitors and removal of the last folder on an independent dock while preserving the main layout. Isolated tests covered switching layouts, fullscreen transitions, application launches and delayed guard responses.
- Both installers contain the tested x64 executable and the same ARM64 build. The signed updater test accepted both downloads and rejected mismatched versions and altered data. ARM64 still needs runtime testing on hardware.
- Five shell simulations still report unresolved states involving lost ownership during shutdown, external visibility and auto-hide changes, work-area removal and preference readback. See the [test results and remaining hardware checks](0.11.3-review.md#validation-record).

## Roll back

1. Back up your current settings, appearance and notes outside Drift’s installation and data folders. Keep the previous installer. Uninstalling MSIX can remove app data.
2. For a classic install, use **Settings → Updates → Roll back Drift** if a previous copy is available. For manual rollback, quit with **Ctrl + Alt + Shift + D** and confirm that the Windows taskbars, Start and desktop work areas return. If navigation fails to return, stop and [report the issue](https://github.com/Pabschmir/Drift/issues/new) before running another copy.
3. For manual rollback, uninstall Drift through Windows Settings and reinstall [0.11.2](https://github.com/Pabschmir/Drift/releases/tag/v0.11.2) with the same installer type. Check your sign-in preference. The older version ignores the new per-display dock settings.
