<p align="center">
  <img src="docs/images/drift.png" width="76" alt="">
</p>

<h1 align="center">Drift</h1>

> **1.0 Preview · testing branch**
>
> This source snapshot includes the fixed Settings sidebar, tabbed preferences, search result ordering, icon packs, Capture refinements and runtime fixes. Existing download links below point to the stable release. The classic preview keeps the 0.11.5 registration identity. Live provider matching, gaming performance and ARM64 execution still need validation.

<p align="center">
  A customizable desktop bar, app dock and launcher for Windows 11.<br>
  Keep your apps, music and widgets close across multiple displays.
</p>

<p align="center">
  <strong><a href="https://github.com/Pabschmir/Drift/releases/tag/v0.11.5">Download 0.11.5</a></strong>
  &nbsp; · &nbsp; <a href="INSTALL.md">Installation</a>
  &nbsp; · &nbsp; <a href="docs/Gallery.md">Screenshots</a>
  &nbsp; · &nbsp; <a href="Quick-guide.md">Quick guide</a>
  &nbsp; · &nbsp; <a href="CONTRIBUTING.md">Build from source</a>
</p>

![Drift bar layouts, glass Control Center, lyrics, weather, timer and dock with open app labels](docs/images/islands.png)

<p align="center"><sub>Windows 11 &nbsp; · &nbsp; x64 and ARM64 &nbsp; · &nbsp; Stable 0.11.5 &nbsp; · &nbsp; Screenshots use sample data</sub></p>

## What’s new in 0.11.5

[Release notes](https://github.com/Pabschmir/Drift/releases/tag/v0.11.5) · [Checks and rollback](docs/Release-0.11.5.md)

**Save the last few seconds** with [Drift Capture](Quick-guide.md#drift-capture). Type `>capture` in Start, turn on Instant Replay and confirm the display. When you see **Ready**, select **Save clip** or press **Ctrl+Alt+F10**. You can also start a manual recording. Capture starts off and microphone access requires separate consent.

**Choose where your widgets live** in Settings → Widgets or type `>library`. Search 58 widgets, preview each one and add it to the desktop bar, Control Center or a specific dock. Mirrored docks share a layout. Independent docks keep their own pins.

[![The same Capture session on the bar, in Control Center and on a dock](docs/images/capture-surfaces.png)](docs/Gallery.md)

Start now opens on the primary screen by default when invoked from the keyboard. A dock button opens Start on its own screen. Drift also checks for equivalent shortcuts when a saved app target stops working. Explore [Start settings, optional macOSicons matching and Harmonic Glass sounds](Quick-guide.md).

## Install or update the stable version

Choose one installer for Windows 11. Both include x64 and ARM64.

| I want to… | Download | First step |
| --- | --- | --- |
| Install Drift for my Windows account | [Drift-Setup.exe](https://github.com/Pabschmir/Drift/releases/download/v0.11.5/Drift-Setup.exe) | [Check the file](INSTALL.md#check-a-download), run Setup and open Drift from Start. Notification registration may be limited. |
| Sync Windows notifications using MSIX | [Drift.msixbundle](https://github.com/Pabschmir/Drift/releases/download/v0.11.5/Drift.msixbundle) | Follow the [certificate and installation guide](INSTALL.md#msix-with-notification-support) first. This self-signed package requires administrator access to establish trust. |

**Already installed?** Save your previous installer and data before upgrading. From 0.9.10 onward use **Settings → Updates → Check for updates**. For earlier versions, portable copies or a change of installer, follow the [upgrade steps](INSTALL.md#update-drift).

## Quick start

1. Open Drift from Windows Start. Choose a look, launcher layout and motion style in **Set up Drift**. Reopen it anytime under **Settings → General**.
2. Click the **three strokes** at the top left for Settings. Keep the Windows taskbar visible while you try Drift. Later, enable **Launch at sign-in** and **Replace Windows taskbar** for automatic replacement at login. Move the pointer to the bottom edge to reveal the dock.
3. Drag apps into your preferred order. Right-click for folders and separators. Hold **Ctrl** and drag an app onto a folder to add a shortcut.
4. Click the **sliders** on the bar to open Control Center. Choose **+** to edit, drag controls into place, or pull a lower-right handle to resize. [Learn about pages, profiles and sliders](docs/Control-Center.md).

**Quit anytime** with <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Shift</kbd> + <kbd>D</kbd>.

<details>
<summary><strong>Windows taskbar and live tray icons</strong></summary>

Keep the Windows taskbar visible for your first run. Some tray icons can show an older image in this mode. For live updates such as Discord voice status, try **Settings → Dock & taskbar → Replace Windows taskbar**.

This hides Explorer taskbars on all connected displays. Turn replacement off or quit Drift to restore them.

</details>

## Control Center and performance

**Build your own Control Center.** Drag controls onto custom pages, resize them from the corner and adjust sound or brightness anywhere along a slider. [See the editing guide](docs/Control-Center.md).

![Control Center editing with gallery and placement preview](docs/images/editor.png)

**Reduce background work.** Open **Settings → General → Automatic gaming efficiency** to pause background scans and live glass during games. Add an app under **Efficiency exceptions** to keep normal behavior. Crosshair reuses its window and artwork between toggles.

**Check resource use.** Open **General → Drift health** for CPU and private memory. See the [before and after measurements](PERFORMANCE.md), [test coverage](REGRESSION_TESTS.md) and [health and recovery guide](Quick-guide.md#health-privacy-and-recovery). Gameplay FPS and long sessions still need testing.

**Find tools faster.** Settings has clearer row icons. Quick Notes lets you filter by color, Translate keeps Google as an explicit browser action, and tray icons use Windows accessibility actions.

## Choose a finish

![Matte, Satin, Smoked glass, Frosted, Liquid glass and Clear on the same controls](docs/images/materials.png)

For glass without screen capture, choose **Liquid glass** in **Settings → Appearance** and select **Native · no capture**. Balanced and Full use Windows Graphics Capture for refraction. Windows may display a capture border and omit affected surfaces from screenshots. Drift does not save the frames. [How glass works](docs/MaterialLab.md)

[Browse the gallery](docs/Gallery.md) · [Full changelog](CHANGELOG.md) · [Build from source](CONTRIBUTING.md#build-on-windows-11)

## Launcher and desktop shortcuts

- **Terminal in the launcher.** Type `>terminal` or `> ipconfig`. Choose PowerShell, CMD or Linux in **Settings → Start & search → Default shell**. Linux uses your existing WSL distribution. Expand the terminal to keep the session when you switch apps.
- **Search and workflows.** Try `@ Steam`, `# Bluetooth`, `:theme Sage` or `:widgets`. Press Tab on a file for actions. Build your own shortcuts in **Commands & workflows**.
- **Window switching and clipboard.** Enable searchable Alt+Tab in Start & search. Type `~` to filter clipboard history by category.
- **AI usage.** Hover for Session and Week or click for reset times. ChatGPT uses local Codex readings. Claude Code has an optional status-line connection. Gemini and Grok require a linked usage file.
- **Appearance and sound.** Choose a motion style, adjust animation speed and pick from six notification sounds.

### Desktop customisation

![The same Focus widget in Obsidian, Sage, Rose, Midnight, Graphite and Lavender](docs/images/themes.png)

- Choose a preset under **Settings → Appearance**, adjust the glass tint or switch to matte, then share your colors as a `.drifttheme` file.
- Move the dock between displays and customize its spacing, indicators and auto-hide timing. The blur layer now disappears as the dock slides away.
- Drag a floating widget by its dotted header, resize it from the lower-right corner or double-click the header to collapse it.
- Type `>prefixes` for search shortcuts, or try `>profile work` and `>profile gaming` to switch desktops. Right-click commands in `>help` to pin favorites.

### Everyday shortcuts

Open Start and type `>help` to browse commands by name or description. Pin a **file shelf**, **focus timer**, **gaming dashboard**, **audio visualizer** or **device hub** above your apps. Select a video in search and press **Space** to play it muted in Quick View. Press **Backspace** or **Esc** to return to your results.

Left-click File Explorer on the dock to reuse its window. Middle-click for a new one. See the [quick guide](Quick-guide.md) for shortcuts and battery compatibility.

## A tour of Drift

### Arrange your desktop

Drag apps into folders, hover over an icon to preview its windows and give each monitor its own bar layout. Open the mixer to adjust an individual app or switch audio devices. New notifications can briefly reveal the dock and bounce the matching icon.

Under **Settings → Dock & taskbar**, turn on **Show labels for open apps** to see app names beside running icons. Scroll over an icon or label to adjust that app’s volume. Shift+scroll cycles grouped windows. Turn off **Scroll to adjust app volume** for the previous behavior, with Ctrl+scroll for volume.

![Desktop bar with the volume mixer, notification inbox, grouped apps, dock and Control Center](docs/images/preview.png)

### Pin a widget above your apps

Type `>` in Drift Start to browse commands. Open a widget, drag it by its header and choose **Pin** to keep it on top. Each window remembers where you left it.

![Pinned quick note, miles-to-kilometers converter and media player with a live level display](docs/images/pads.png)

| In Start | What opens |
| --- | --- |
| `>lyrics` | Resizable synchronized lyrics with per-track timing controls |
| `>timer 10m`, `>keepawake` | A countdown or a temporary sleep override |
| `>everything`, `>emoji` | Search local files or find emoji and symbols |
| `>qr`, `>speedtest` | QR tools or a network speed test |
| `>notes` or `>notes 2` | Open the searchable library or a numbered note. Use `>note` to start a new one. |
| `>converter` or `>translate` | Unit and currency conversions or a translation window |
| `>player`, `>calendar`, `>weather` | A standalone player, calendar or forecast |
| `>xhair` or `>xhair setting` | Toggle the crosshair or customize its shape, position, color and image |
| `>screenshot` | Your preferred capture app, including ShareX |
| `>shelf`, `>focus 25m`, `>devices` | Collect files, start a focus session or manage audio and batteries |
| `>gamemode` | Toggle gaming mode to reduce background activity in full screen |

### Choose your theme and dock behavior

| Appearance | Dock & taskbar |
| --- | --- |
| ![Appearance controls for glass, tint, edges and color](docs/images/appearance.png) | ![Dark theme with dock sizing, auto-hide, notifications and hover controls](docs/images/dock.png) |

Drag the Settings header to move the window or any edge to resize it. Under **Desktop bar**, choose one of 14 double-click actions. **Show desktop** is the default. Press <kbd>Ctrl</kbd> + <kbd>F</kbd> in Settings to jump to any control. Try **Search position** to move the launcher to the center or a screen edge, or **Show weather in dock** for a compact forecast.

## Features

<details>
<summary><strong>Explore all features</strong></summary>

| Feature | What you can do |
| --- | --- |
| **App dock** | Group apps with folders and separators. Hover to preview, switch or close windows. A divider separates unpinned apps while they run. |
| **Start menu** | Right-click the dock and choose **Add Start menu**. Drag between tiles to reorder, drop an app onto another to group them, or drop on a page tab to move. Choose 4–10 columns in **Start & search**. |
| **Launcher search** | Find apps and files, filter with `ext:mp4` or a drive letter, calculate and convert units, or open websites. |
| **Weather** | Enable **Show weather in dock** under Weather. Hover on the bar for the next few hours or click for the five-day forecast. |
| **Desktop bar** | Drag widgets into place. Choose a screen edge for the bar and dock independently. Click the virtual desktop name to open Task View. |
| **Second monitor** | Give the second bar its own size, position, clock and widget layout. |
| **System tray** | Pin frequently used icons, open native app menus and choose a compact scrolling tray or an expanded view. |
| **Control Center** | Add, resize and rearrange tiles. Right-click Wi-Fi or Bluetooth to pin them to the bar. Check Ethernet or Wi-Fi, manage Bluetooth, change power modes, eject drives or pick a color from the screen and copy its HEX code. |
| **Audio mixer** | Adjust app volumes, route apps to different outputs and switch default devices. |
| **Floating widgets** | Type **>notes**, **>converter**, **>translate**, **>calendar**, **>weather** or **>player** in Start. Use Pin to keep a window above other apps. |
| **Crosshair** | Toggle with **>xhair**. Open **>xhair setting** to choose a shape or local image and adjust position, color, size and opacity. The overlay starts off each session. |
| **Screenshots** | Choose Snipping Tool, ShareX region capture or a local app under **Quick tools → Screenshot app**. |
| **Mini player** | The second monitor has compact playback controls. Click the current track for album art, playback controls and player volume. Seeking, shuffle and repeat depend on the player. |
| **Clocks & calendar** | Display up to three time zones, read events from a local `.ics` file and highlight Indonesian public holidays and joint leave dates. New Google sign-ins are unavailable in 0.11.5. iCloud is experimental and has only been tested offline. See [calendar limits](docs/Release-0.11.5.md#calendar). |
| **System widgets** | Track CPU, GPU, RAM, disk usage and network speed. See local weather and wireless device battery levels. |
| **Screen recording** | Save replays or record a display with Drift Capture. The separate OBS integration remains available. |

</details>

## Requirements

Windows 11 on Intel, AMD or ARM64. Embedded web results use Microsoft Edge WebView2. Screen text recognition uses installed Windows OCR languages. OBS Studio is optional for recording.

<details>
<summary><strong>Search, privacy and device support</strong></summary>

You can disable daily GitHub update checks in **Settings → Updates**.

- **Capture** records the entire selected display, including visible alerts. Keep sensitive content off that screen. The microphone requires an additional choice. An optional sign-in prompt asks again before replay starts.
- **macOSicons** can look up app names with your permission. Review the list before enabling automatic matching. You can also keep Windows icons or select local artwork.

- Start suggestions mix recent and frequently visited Zen sites. Change or disable this in **Settings → Start & search → Start suggestions**.
- Start with `/` for a local file search. Try `/ invoice *.pdf !draft`, `/ folder:projects`, `/ D: video:` or `/ ext:jpg;png`. Drift caches filenames in memory while searching and releases idle indexes after ten minutes. Press F5 to rebuild. Results are limited to 512. Hidden folders, system entries and network drives are excluded.
- Translate sends text to MyMemory when you run a translation. Live mode sends edits after a short pause and starts off each time you open the window. The optional Google Translate link sends the text to Google in your browser.
- Question-like searches and queries beginning with `?` can send text to Wikipedia for inline previews. Turn off **Web previews via Wikipedia** in **Start & search** to disable these requests. Full web searches use Google. Currency conversions use Frankfurter reference rates.

- **Lyrics** can use local LRC files. Optional LRCLIB lookup sends the artist and title to the service. **Speed test** contacts Cloudflare when started.
- **Online features** use [Open-Meteo](https://open-meteo.com/) for weather and [APIHariLibur](https://github.com/guangrei/APIHariLibur_V2) for Indonesian holidays. Both are optional.
- **Device controls** depend on your hardware and drivers. Drift reads Windows-reported batteries, supported XInput controllers and the 373B:1278 wireless mouse receiver directly. [BatteryHub](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) remains optional for other receivers. Support for Night light and Do not disturb varies by Windows version.

Notification sync is optional. To retry, open **Settings → Notifications → Set up access**. Some systems report inbox error `0x80040154` even after successful registration. Notification sync and duplicate banner suppression are experimental.

</details>

## Record with OBS Studio

1. In [OBS Studio](https://obsproject.com/), set up the **Untitled** scene collection with one scene, one visible **Display Capture** source and the audio devices you plan to use. Close OBS.
2. In Drift, open **Control Center → Record desktop**. Choose desktop audio, microphone, both or neither. Select **Start recording**.
3. Click the **red stop icon** beside the Drift logo on either bar. OBS saves the recording to its configured location.

Drift creates separate OBS scene collections with a local Lua script for the stop button. Your original collection stays intact. Use **Scene Collection** in OBS to switch back. No WebSocket server is required.

## Maintenance

<details>
<summary><strong>Updates, migration and removal</strong></summary>

Check **Settings → Updates → Updates & changelog** for new versions.

Moving from a portable ZIP? Turn off its sign-in option and quit that copy first. To migrate its layout, close the newly installed app, back up any existing preferences, then copy your old `Drift.ini` to `%LOCALAPPDATA%\Programs\Drift` and reopen Drift.

**To remove Drift**, use Windows Settings → Apps → Installed apps → Drift → Uninstall. Back up your notes and preferences before uninstalling the MSIX. Classic preferences remain in `%LOCALAPPDATA%\Programs\Drift`. If you used recording, remove the Drift scene collections in OBS, close OBS and delete `%APPDATA%\obs-studio\drift-record-v1.lua`.

</details>

## Contributors

- **[Pabschmir](https://github.com/Pabschmir)** created Drift and leads its design, testing and releases.
- **[ChatGPT](https://chatgpt.com/) (OpenAI)** contributed code, UI refinements, automated tests, Windows packaging and documentation as an AI coding assistant.

## Feedback

[Report a bug or suggest a feature](https://github.com/Pabschmir/Drift/issues). For bugs, include your Windows version, monitor layout, what you expected and what happened. Issues are public. Leave out personal information and your `Drift.ini`.

[Contributing](CONTRIBUTING.md) · [Source](source) · [Tests](tests) · [Installer](installer)
