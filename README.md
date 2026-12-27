# Drift

A customizable desktop bar and app dock for **Windows 11**. Group your apps, preview open windows and control music, audio and devices from the desktop.

**[Download Drift 0.7.0 for Windows 11](https://github.com/Pabschmir/Drift/raw/refs/heads/main/Drift-0.7.0-Preview.zip)** · Preview · Portable ZIP · 1.8 MB

[Features](#features) · [Requirements](#requirements) · [Quick start](#quick-start) · [OBS setup](#record-with-obs-studio) · [Feedback](#feedback)

## Features

| Feature | What you can do |
| --- | --- |
| **App dock** | Group apps with folders and separators. Hover to preview, switch or close windows. A divider separates unpinned apps while they run. |
| **Desktop bar** | Drag widgets into place. Choose a screen edge for the bar and dock independently. Click the virtual desktop name to open Task View. |
| **Second monitor** | Give the second bar its own size, position, clock and widget layout. |
| **System tray** | Pin frequently used icons, open native app menus and choose a compact scrolling tray or an expanded view. |
| **Control Center** | Add, resize and rearrange tiles. Check Ethernet or Wi-Fi, manage Bluetooth, change power modes, eject drives or pick a color from the screen and copy its HEX code. |
| **Audio mixer** | Adjust individual app volumes, mute apps and switch audio inputs and outputs. |
| **Mini player** | Click the current track for album art, playback controls and player volume. Seeking, shuffle and repeat depend on the player. |
| **Clocks & calendar** | Display up to three time zones, read events from a local `.ics` file and highlight Indonesian public holidays and joint leave dates. |
| **System widgets** | Track CPU, GPU, RAM, disk usage and network speed. See local weather and wireless device battery levels. |
| **Screen recording** | Choose desktop audio and microphone independently. Stop an OBS recording from either Drift bar. |

## Requirements

You need **Windows 11** and a writable folder. The ZIP includes both builds. Find your **System type** in **Settings → System → About**.

| Your PC | File to run |
| --- | --- |
| Intel or AMD, x64 | `Drift-x64.exe` |
| Windows on ARM, including Snapdragon | `Drift-arm64.exe` |

Drift runs without an installer, Windhawk or EarTrumpet. OBS Studio is only needed for recording.

- **Online features** use [Open-Meteo](https://open-meteo.com/) for weather and [APIHariLibur](https://github.com/guangrei/APIHariLibur_V2) for Indonesian holidays. Both are optional.
- **Device controls** depend on your hardware and drivers. Some wireless receivers need [BatteryHub](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) for battery readings. Support for Night light and Do not disturb varies by Windows version.

> [!IMPORTANT]
> This portable preview is unsigned, so Windows may display a warning. Windows notification sync and unread badges require a separately registered build and are unavailable in this ZIP.

## Quick start

1. Extract the entire ZIP to a new folder and run the executable for your PC.
2. Click the **three strokes** at the top left for Settings. Move the pointer to the bottom edge to reveal the dock.
3. Drag apps into your preferred order. Right-click for folders and separators. Hold **Ctrl** and drag an app onto a folder to add a shortcut.
4. Click the **sliders** on the bar to open Control Center. Click the **pencil** to add controls, drag to reorder or click a tile to resize or remove it.

**Quit anytime** with <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Shift</kbd> + <kbd>D</kbd>.

<details>
<summary><strong>Windows taskbar and live tray icons</strong></summary>

Keep the Windows taskbar visible for your first run. Some tray icons can show an older image in this mode. For live updates such as Discord voice status, try **Settings → Dock & taskbar → Replace Windows taskbar**.

This hides the primary Windows taskbar for the session and can affect auto-hide on other displays. Quit Drift normally to restore it.

</details>

## Record with OBS Studio

1. In [OBS Studio](https://obsproject.com/), set up the **Untitled** scene collection with one scene, one visible **Display Capture** source and the audio devices you plan to use. Close OBS.
2. In Drift, open **Control Center → Record desktop**. Choose desktop audio, microphone, both or neither. Select **Start recording**.
3. Click the **red stop icon** beside the Drift logo on either bar. OBS saves the recording to its configured location.

Drift creates separate OBS scene collections with a local Lua script for the stop button. Your original collection stays intact. Use **Scene Collection** in OBS to switch back. No WebSocket server is required.

## Maintenance

<details>
<summary><strong>Update, remove or verify Drift</strong></summary>

**To update**, disable **Launch at sign-in** if enabled and quit Drift. Extract the new ZIP into a fresh folder. Copy your old `Drift.ini` into it before launching to keep your layout, then re-enable sign-in if desired.

**To remove Drift**, disable **Launch at sign-in**, quit Drift and delete the extracted folder. If you used recording, remove the Drift scene collections in OBS, close OBS and delete `%APPDATA%\obs-studio\drift-record-v1.lua`.

**SHA-256 for Drift-0.7.0-Preview.zip**

```text
ad9327322ba93fbf18abcb2b7a7aed8834b39f350eab7e63b86bcbadf498c42f
```

</details>

## Feedback

[Report a bug or suggest a feature](https://github.com/Pabschmir/Drift/issues). For bugs, include your Windows version, monitor layout, what you expected and what happened. Issues are public. Leave out personal information and your `Drift.ini`.
