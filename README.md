# Drift

A customizable desktop bar and app dock for **Windows 11**. Group your apps, preview open windows and control music, audio and devices from the desktop.

**[Download Drift Setup for Windows 11](https://github.com/Pabschmir/Drift/releases/download/v0.9.2/Drift-Setup.exe)** · [Release notes](https://github.com/Pabschmir/Drift/releases/tag/v0.9.2) · 0.9.2 preview · x64 and ARM64

**On main · 0.9.3 preview** — [Quick guide](Quick-guide.md) · [Build from source](CONTRIBUTING.md)

Press **Ctrl+F** in Settings to find a control. In **Desktop bar**, enable a widget to reveal its placement options. Each bar remembers the widget’s last position. Find the clipboard manager, file stash and screenshot pinning in **Quick tools**, or type **>** in Start to browse commands.

The download above is 0.9.2. In the 0.9.3 source build, launcher preferences have moved to **Start & search** and release notes are under **Updates**. Daily update checks contact GitHub and can be disabled there.

**Want to work on Drift?** [Build from source and open a pull request](CONTRIBUTING.md). See [source](source), [tests](tests) and [installer](installer).

## Install or update

Run **Drift-Setup.exe** to install Drift for your Windows account. The installer chooses the right version for your processor and adds Drift to Start. To update, use **Drift Settings → General → Get Drift updates**, download the current installer here and run it again. Updates restart Drift and keep the installed copy’s preferences and pins.

Moving from a portable ZIP? Turn off its sign-in option and quit that copy first. To migrate its layout, close the newly installed app, back up any existing preferences, then copy your old `Drift.ini` to `%LOCALAPPDATA%\Programs\Drift` and reopen Drift.

[Features](#features) · [Requirements](#requirements) · [Quick start](#quick-start) · [OBS setup](#record-with-obs-studio) · [Feedback](#feedback)

## Features

| Feature | What you can do |
| --- | --- |
| **App dock** | Group apps with folders and separators. Hover to preview, switch or close windows. A divider separates unpinned apps while they run. |
| **Start menu** | Right-click the dock and choose **Add Start menu**. Drag between tiles to reorder, drop an app onto another to group them, or drop on a page tab to move. Choose 4–10 columns in General settings. |
| **Launcher search** | Find apps and files, filter with `ext:mp4` or a drive letter, calculate and convert units, or open websites. |
| **Weather** | Hover for the next few hours or click for the five-day forecast. |
| **Desktop bar** | Drag widgets into place. Choose a screen edge for the bar and dock independently. Click the virtual desktop name to open Task View. |
| **Second monitor** | Give the second bar its own size, position, clock and widget layout. |
| **System tray** | Pin frequently used icons, open native app menus and choose a compact scrolling tray or an expanded view. |
| **Control Center** | Add, resize and rearrange tiles. Right-click Wi-Fi or Bluetooth to pin them to the bar. Check Ethernet or Wi-Fi, manage Bluetooth, change power modes, eject drives or pick a color from the screen and copy its HEX code. |
| **Audio mixer** | Adjust individual app volumes, mute apps and switch audio inputs and outputs. |
| **Crosshair** | Open Control Center → Edit → Add → Crosshair. Choose a cross, dot or ring and adjust color, size and opacity. The overlay starts off each session. |
| **Mini player** | The second monitor has compact playback controls. Click the current track for album art, playback controls and player volume. Seeking, shuffle and repeat depend on the player. |
| **Clocks & calendar** | Display up to three time zones, read events from a local `.ics` file and highlight Indonesian public holidays and joint leave dates. |
| **System widgets** | Track CPU, GPU, RAM, disk usage and network speed. See local weather and wireless device battery levels. |
| **Screen recording** | Choose desktop audio and microphone independently. Stop an OBS recording from either Drift bar. |

## Requirements

Windows 11 on Intel, AMD or ARM64. Embedded web results use Microsoft Edge WebView2. Screen text recognition uses installed Windows OCR languages. OBS Studio is optional for recording.

**Search and privacy**

- Suggested mixes recent and frequently visited Zen sites. Change or disable this in **Settings → General → Start suggestions**.
- Start with `/` for a local file search. Try `/ invoice *.pdf !draft`, `/ folder:projects`, `/ D: video:` or `/ ext:jpg;png`. Drift caches filenames in memory while searching and releases idle indexes after ten minutes. Press F5 to rebuild. Results are limited to 512. Hidden folders, system entries and network drives are excluded.
- Question-like searches and queries beginning with `?` can send text to Wikipedia for inline previews. Turn off **Web previews via Wikipedia** in General settings to disable these requests. Full web searches use Google. Currency conversions use Frankfurter reference rates.

- **Online features** use [Open-Meteo](https://open-meteo.com/) for weather and [APIHariLibur](https://github.com/guangrei/APIHariLibur_V2) for Indonesian holidays. Both are optional.
- **Device controls** depend on your hardware and drivers. Some wireless receivers need [BatteryHub](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) for battery readings. Support for Night light and Do not disturb varies by Windows version.

> [!IMPORTANT]
> This preview is unsigned. Windows may display a warning or block local package registration. Setup attempts per-user notification registration and checks the listener capability. Grant access in Windows to enable sync. To retry, open **Settings → Notifications → Set up access**. Some systems report inbox error `0x80040154` even after successful registration. Notification sync and duplicate banner suppression are experimental.

## Quick start

1. Run the installer above or launch Drift from Windows Start.
2. Click the **three strokes** at the top left for Settings. Enable **Launch at sign-in** and **Replace Windows taskbar** for automatic replacement at login. Move the pointer to the bottom edge to reveal the dock.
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

**To remove Drift**, use Windows Settings → Apps → Installed apps → Drift → Uninstall. Preferences remain in `%LOCALAPPDATA%\Programs\Drift`. If you used recording, remove the Drift scene collections in OBS, close OBS and delete `%APPDATA%\obs-studio\drift-record-v1.lua`.

**SHA-256 for Drift-Setup.exe**

```text
ea98a9297ae41dcadf4964eacf827ca48e7fbf1ffd9623f3fcf4e9fccf3f662d
```

</details>

## Feedback

[Report a bug or suggest a feature](https://github.com/Pabschmir/Drift/issues). For bugs, include your Windows version, monitor layout, what you expected and what happened. Issues are public. Leave out personal information and your `Drift.ini`.
