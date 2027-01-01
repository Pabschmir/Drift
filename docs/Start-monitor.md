# Drift Start display selection

## What changed

In the first 0.11.4 personal build, Host.h used the foreground window to choose the monitor for both keyboard Start and the main dock. Secondary dock invocations used the bound output. The previous Start monitor could override both routes while the panel was open. The companion bar had its own popup anchor, while other secondary monitors used a centered popup scaled from the primary display.

Windows key dispatch and the configured Start shortcut now use **Settings → Start & search → Keyboard Start monitor**. The existing Windows key toggle still determines whether Drift handles that key. The default monitor is independent of the active application, including during fullscreen use.

| Invocation | Destination |
| --- | --- |
| Primary monitor, default | The current Windows primary display |
| Monitor with cursor | The display under the cursor at dispatch |
| Active window monitor | The visible foreground application's display. Minimized, cloaked, missing and Drift-owned windows fall back to primary. Maximized and fullscreen apps qualify. |
| Specific monitor | The selected monitor's saved display identity. If it is missing or ambiguous, use primary until it returns. |
| Dock Start button or its Open Start command | The monitor of the invoking dock window, including a relocated main dock. A missing window falls back to that dock's bound monitor and then primary. |

The setting stores a mode and the same opaque device key as Drift's display profiles. No screen coordinates, window handles or temporary display numbers are persisted. Selecting another monitor while Start is open retargets it. Repeating Start on the same monitor toggles it closed. Dismissal clears the temporary monitor, popup geometry, scale and dock reveal state. The display-change path dismisses the existing panel when rebuilding the layout.

The popup uses the destination display's Windows work area, desktop bar reservations, dock edge and effective DPI. **Search position** still controls alignment. Small work areas can reduce the rendering scale to keep the controls reachable. Rendering, mouse hit testing, glass bounds, embedded web content and terminal padding use the popup scale. The existing per-monitor fullscreen and dock reveal policies are retained.

## Regression evidence

- The foreground fixture ran the production Start entry points with simulated Win32 inputs. It exercised 100 cycles of ordinary focus changes, unfocused secondary windows, minimized, hidden, cloaked, maximized and fullscreen applications, keyboard overrides, disconnected displays, toggles and secondary dock interactions.
- The x64 hidden host tested 384 combinations of four display rectangles, four dock edges, four launcher sizes and six placements. The topology includes negative X and Y coordinates, portrait orientation and 100%, 125% and 150% scaling. Additional cases covered a small 200% display, a returning monitor with a new handle at 175%, settings round trips, old preferences and duplicate identities.
- The multidock fixture passed 90 mode switches and 48 dock geometry combinations, with mirror and independent edits, local window filtering, fullscreen overrides and shell context restoration. Layout, recovery, isolated desktop, private queue, tray, application launch and host checks passed.
- ARM64 was cross-compiled and its resources checked. Real monitor unplugging, physical Windows key presses and live fullscreen games have not been tested on this PC. The running installation was not replaced.

## Reproduce

Use the existing LLVM and Rust toolchains. Run from the source root with the location of the Drift build tools. The monitor suite uses hidden test windows and synthetic display data.

```powershell
./tools/Build-Review.ps1 -Toolchain $toolchain -Work build/start-monitor -Mode candidate
./tools/Check-StartMonitors.ps1 -Toolchain $toolchain
```

For a physical check, focus an application on the secondary display and press the Windows key with Drift's key handling enabled. Start should open on primary. Dismiss it, click the secondary dock's Start button, then press the Windows key again. Start should move to primary. Repeat with a minimized and maximized window, then a fullscreen app. Check cursor, active and specific modes separately. Disconnect and reconnect the selected screen and confirm the same screen is used again after Windows finishes updating the desktop.
