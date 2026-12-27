# Drift

A customizable desktop bar and dock for Windows 11. Organize apps into folders, keep media controls within reach, and give your second monitor its own layout.

## [Download Drift for Windows 11 ↓](https://github.com/Pabschmir/Drift/raw/refs/heads/main/Drift-0.7.0-Preview.zip)

**0.7.0 preview** · Portable ZIP · Intel, AMD and Windows on ARM

1. Extract the ZIP to a folder you can write to.
2. Open **Drift-x64.exe** on an Intel or AMD PC, or **Drift-arm64.exe** on Windows on ARM. Run just one.
3. Click the three strokes on the bar for Settings. Move to the bottom edge for the dock.

Press **Ctrl + Alt + Shift + D** to quit. Leave the Windows taskbar enabled while trying Drift for the first time.

### New in 0.7.0

- Open **Control Center → Pencil** to add, resize and rearrange controls. Small controls group together. Hover over icons to see their names.
- Enable **Virtual desktops** in Desktop bar settings to follow the Windows desktop name.
- Rename folders and shortcuts without closing the folder. Store Spotify pins now survive app updates.

### Record with OBS Studio

Start with OBS closed. Open **Control Center → Record desktop**, choose desktop audio and microphone independently, then select **Start recording**. Click the **red stop button beside the Drift logo** on either bar to finish and save in OBS. You can also stop directly in OBS.

Recording is optional. Drift creates its own collections from a standard OBS Untitled collection with one visible Display Capture and the selected audio inputs. The stop button uses a local Lua script in those Drift collections. No WebSocket server is needed. OBS may remember the last collection, so use its Scene Collection menu to switch back.

### Things to try

- Drag an app or folder along the dock and add separators with a right-click. Hold Ctrl while dragging an app onto a folder to add a shortcut.
- Click a song title to open the mini player. Playback controls depend on the music app.
- Turn on **Settings → Desktop bar → Second monitor bar**. Right-click the second bar to customize it independently.

### Preview notes

These builds are unsigned. Windows may show a warning. Only run software you trust. Windows notification sync requires a separately registered build and is unavailable in this portable preview. Night light and Do not disturb depend on the Windows version.

Drift saves settings next to the app. To remove it, turn off Launch at sign-in if enabled, quit Drift normally and delete the extracted folder.

### Feedback

[Report an issue](https://github.com/Pabschmir/Drift/issues) with your Windows version, display layout and steps to reproduce it. Issues are public. Please omit personal data and your Drift.ini file.

ZIP SHA-256 `ad9327322ba93fbf18abcb2b7a7aed8834b39f350eab7e63b86bcbadf498c42f`

