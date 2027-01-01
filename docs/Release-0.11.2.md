# Drift 0.11.2 for Windows 11

[Downloads](https://github.com/Pabschmir/Drift/releases/tag/v0.11.2) · [Installation and signature checks](../INSTALL.md) · [Quick guide](../Quick-guide.md)

## Taskbar and tray

Drift checks the identity of each Explorer taskbar and handles delayed secondary hides separately. If recovery cannot proceed safely, use **Retry** after Windows navigation is available. Avoid forcing the guard to close or restarting Explorer to test recovery.

If a tray tooltip contains invalid text, Drift looks up the current icon registration. A unique match can supply the application name and logo. If the owner is unclear, **Tray app** appears temporarily and cannot be pinned. An app logo alone does not indicate VPN status. Check the app itself for connection details. Clicks still require the original live button.

## Calendar

New Google sign-ins are unavailable because this build has no Google desktop client ID. Users do not need to run scripts or supply keys. The iCloud dialog accepts an app-specific password from [Apple Account](https://account.apple.com/). Never enter a primary Apple password. Provider testing used simulated responses. Try a disposable account and calendar before relying on sync.

For linked calendars, Settings shows account details, connection status and the last successful sync. You can select calendars, change their local colors and visibility, choose a default writable calendar, reconnect or disconnect. Disconnect removes the local link. Revoke provider access separately if needed.

Writable calendars support creating a single all-day event, changing a supported event’s title and deleting supported events. Refresh after a conflict or an uncertain write. There is no automatic merge or offline write queue. Use the provider’s app for timed creation, rescheduling, recurring series, exceptions, meetings and invitations. Local `.ics` files are read-only.

## Release checks

- The malformed label fixture reproduced the old behavior. The new path passed 100 transitions between damaged and normal labels, multilingual names and identity checks. The passive Windows probe resolved WARP without clicking it.
- The two-monitor x64 check used the local build of this source. The public packages use a separate build with relative compiler paths. ARM64 runtime behavior, display hot-plug and sleep/resume need further hardware testing.
- Five shell simulations still flag unconfirmed state when Explorer disappears during shutdown, another program changes visibility or auto-hide, Windows refuses to release a work area, or reading back auto-hide fails.

## Roll back

1. Keep your earlier installer and a private backup of your settings and notes before upgrading. If classic Setup saved a copy under `%LOCALAPPDATA%\Programs\Drift\Previous`, copy it elsewhere before uninstalling.
2. Quit Drift with **Ctrl + Alt + Shift + D**. Check the native taskbars, Start menu and desktop work areas. If Windows navigation has not returned, stop and [report the issue](https://github.com/Pabschmir/Drift/issues/new). Do not start a second copy.
3. Use **Windows Settings → Apps → Installed apps** to uninstall Drift, then install the previous version using the same installer type. MSIX removal can remove app data. Keep the backup separate. [0.11.0](https://github.com/Pabschmir/Drift/releases/tag/v0.11.0) remains available and can exhibit the secondary taskbar issue fixed here.
