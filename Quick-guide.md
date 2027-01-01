# Drift quick guide

**0.11.5** adds [Instant Replay](#drift-capture) and a [searchable widget library](#widgets-and-appearance). [Release notes and rollback](docs/Release-0.11.5.md)

## Desktop controls

[Install or update](INSTALL.md) · [Screenshot gallery](docs/Gallery.md) · [Command list](#commands)

## Docks on multiple displays

1. Open **Settings → Dock & taskbar** and select another display. Turn on **Enable dock on this display** to keep your main dock and add another one.
2. Choose **Mirror primary** to share edits, **This display** to show open windows on that screen, or **Independent** for separate pins, folders and icons.
3. Set **Hide during fullscreen** and **Reveal with Start** for that dock. With reveal enabled, opening Start brings the dock back temporarily.

Right-click **Tools** and choose **Remove folder** to remove it, even when it is the last folder. Confirm the change. Removing a folder affects all mirrors of that layout. An independent dock keeps its own folders. Apps and linked files stay on your PC.

## Where Start opens

Clicking a dock's Start button opens Start on that dock's monitor. The Windows key and the Start shortcut default to the primary monitor, even if another window has focus elsewhere. Keep **Windows key opens Drift** on if you want Drift to handle that key.

In **Settings → Start & search → Keyboard Start monitor**, choose the primary monitor, the monitor with the cursor, the active window's monitor or a specific monitor. For a specific monitor, choose the display from the second list. Drift uses the primary monitor while that display is offline and remembers your choice when it reconnects. **Search position** controls alignment within the selected screen.

## Health, privacy and recovery

- **General → Automatic gaming efficiency** pauses live glass and reduces background work for games and full-screen apps. Add an executable under **Efficiency exceptions** to opt it out.

- **General → Drift health** shows a snapshot of CPU time relative to one logical processor, current private memory and the highest sampled private memory since launch. CPU can exceed 100% across multiple cores. Reopen the panel to refresh it.
- Three consecutive samples at 35% CPU or 384 MiB private memory activate conservation. Drift samples about once per second. It reduces text and icon cache limits, slows idle device and tray scans, and under memory pressure releases file indexes idle for 30 seconds. Five consecutive samples below both 18% and 320 MiB restore normal behavior. These are soft thresholds. Drift does not terminate programs or impose a hard memory cap.
- **General → Block online lookups** stops new built-in data requests for weather, holidays, Wikipedia, translations, exchange rates, lyrics, speed tests and updates. Existing requests can finish. Browser and WebView content, terminal commands and external applications can still connect. Turn the setting off to check for updates.
- Review the command before sending it from the launcher to a shell. File actions ask before moving or renaming an item. Commands typed inside an open terminal run normally.
- **Safe startup** — Quit Drift with Ctrl+Alt+Shift+D. From the portable folder run `.\Start-Drift.cmd --safe`. This uses `Drift.ini.safe.ini`, blocks online lookups and skips taskbar replacement, custom keybinds, icon packs and reopening floating widgets at startup. Quit and launch normally to switch back. Safe mode shares local files and notes.
- **Recover preferences** — Normal startup copies an existing `Drift.ini` to `Drift.ini.bak` beside it when writable. Before another normal launch, quit Drift, preserve copies of both files and copy the backup over `Drift.ini`. This is a single startup snapshot. For a separate long-term copy use **Advanced → Back up layout**. Back up notes separately.

## Personalisation

New installs open **Set up Drift**. On an existing desktop, run it from General. Choose a look, launcher layout and motion style. Use Left and Right to select, Enter to continue, Backspace to go back or Escape to skip. Changes apply when you finish.

In **Settings → Appearance** you can mix finishes. Try a matte bar with a Liquid glass dock and frosted launcher. Each of the six material menus can follow the theme or use its own finish. Select **Follow theme** to clear an override. Backdrop blur depends on the Windows compositor. Floating widgets use a tinted surface. Quick Notes, Translate and terminal editors retain their own backgrounds.

### Comparing finishes on main

For a bar that hides the desktop behind it, choose **Matte** or **Satin**. Satin adds a soft highlight. Try **Smoked glass** for a darker tint, **Frosted** for a lighter tint or **Clear** to see more of the desktop. **Liquid glass** adds a brighter edge. Choose **Native · no capture** to avoid display capture and its border.

![Focus timer across six finishes](docs/images/materials.png)

### Icons, wallpaper and motion

- In **Appearance → Type & icons → macOSicons**, connect a personal key once. Drift reuses your Windows Credential Manager entry. Verifying a new key uses one Safari search. Open **App names** to review the list, then choose **Send names to macOSicons → Review → Allow current and future apps** to include future apps. Only app names are sent. Pinned apps go first. Matching and manual refresh share a budget of 45 searches per rolling 30 days.
- **Refresh icons** rechecks matches. **Individual icons** lets you choose a local PNG or ICO or return an app to its pack icon. Per-dock choices take priority. **Use system icons** turns off automatic matching and the pack, keeping your custom choices. Drift leaves Windows icons and shortcuts untouched.
- Downloaded icons work offline for up to 30 days. See **Artwork credits** for the source and creators. Icons from [macOSicons.com](https://macosicons.com/apps) remain the property of their creators. Keep attribution and do not resell them. See the [API terms](https://macosicons.com/developers/terms).
- **Icon pack** reads up to 256 local PNG or ICO files (4 MB each). Use executable stems such as `explorer.png` or app names such as `Visual Studio Code.png`. You can include both names when a shortcut differs from the running app. Choose Reload after editing files. Missing icons fall back to Windows. System icons restores the original set.
- **Wallpaper colours** samples a small copy of your main display's wallpaper locally when enabled and when Windows reports a wallpaper change. Use Wallpaper intensity to blend the colour into your accent and surface tints.
- **Morph from icons** expands panels from the bar or dock. Adjust **Spring bounce** for the opening overshoot or set it to zero for a smooth stop. Reduce motion takes precedence.

## Make the desktop yours

- In launcher settings, switch off **Show applications** and **Show suggestions**, then set **Launcher header** to Off for a single search field. Typing still searches your apps. You can also show the date and time, weather with time, current track, or CPU and memory.
- **Minimal top edge** puts the main bar at the top and leaves a small centered line. Hover to reveal the island. Moving the main bar to another edge turns this off.
- Media settings control compact artwork, hover preview and the album colour wash across the player. Click the title to open playback controls.
- In Appearance, try **Themes → Liquid glass**, change **Filled settings icons**, or pick an **Interface font**. Inter and DM Sans are embedded under the SIL Open Font License. Installed Windows fonts are available too. Editors and terminal content keep their own type settings.
- Reduced motion also applies to workspace movement, the island reveal and the play/pause transition.

## Desktop experience

- **Event expansions** appear at the desktop bar for volume, countdowns, transfers and device changes. Song changes are silent by default. Enable **Song change popups on island** under Media if desired. Switch them off under **Layouts & profiles → Island event expansions**. Quiet mode and gaming suppress interruptions.
- **Smart Drop** accepts local files on the primary bar. Drop one file to open the actions menu. Images and PDFs have a tools action for conversion or compression. Files over 16 MB need to be selected inside the tool. Drop two to twelve files together to add references to the session shelf.
- **Desktop widgets** are available through `>widgets` or Layouts & profiles. Add a widget, drag its header to align it on the 24 px grid and select Done. Hold Alt to move freely. Edit brings desktop widgets forward while arranging them. Right-click a widget header to switch between desktop and floating modes. Countdown timers are temporary.
- **Dock stacks** open from dock shortcut folders. Click the layout icon beside the pencil or right-click the header to choose Grid, Compact list or Fan. Link a folder to show its 12 most recently modified visible items each time the stack opens. Open folder shows everything in Explorer. Return to shortcuts restores the existing pins.
- **Notifications** opens from the bell or `>notifications`. Filter by app, use the clock on a card to snooze it for 5 minutes to 4 hours, or cancel it under Snoozed. Dismissing an alert clears it in Windows. Up to 100 removed alerts remain in History until you clear it, pause sync or quit Drift. Snoozes are also session-only.
- **Workspace sessions** are under `>workspace`. Use `>workspace save` to name a snapshot of the current Drift profile and up to 64 supported app and Explorer windows. `>workspace restore` lets you select a snapshot and review missing apps and folders before opening them. Other windows stay open. Sessions are stored locally in Workspaces.json beside Drift.ini. This saves local paths and positions, not application contents, browser tabs or unsaved edits. Some packaged apps, elevated windows and apps that merge multiple windows may need manual adjustment.

## Everyday tools

| Type in Start | What happens |
|---|---|
| `>remind me in 2h to eat` | Review the date and local time, then press Enter to save a Quick Notes deadline. |
| `>remind tomorrow at 9am to call Sam` | Schedule a reminder. Try `in 15 minutes`, `in 3 days`, `today at 17:30` or `at 8pm`. A time alone means its next occurrence. Tomorrow defaults to 9 AM. |
| `>resize`, `>compress`, `>convert image` | Choose or drop one PNG, JPEG or WebP. Change either dimension to preserve proportions. Choose format and quality, create a copy, check its size and save. JPEG uses white behind transparent pixels. |
| `>pdf` | Merge PDFs in the listed order, extract pages into a new file or repack a PDF without reducing image quality. |
| `>transfers`, `>recent downloads` | See incomplete downloads and recently modified files. Enter reveals a file in Explorer. Tab opens actions for completed files. |
| `>colour`, `>record` | Pick a screen colour or open the recorder controls. |
| `>clean`, `>updates` | Open Windows storage settings or Windows Update for review. Drift does not remove any files. |
| `>random 1-100`, `>dice 2d6` | Generate a number or roll two six-sided dice. The original commands also work. |

**Reminders** appear in the calendar. Edit or complete them in Quick Notes. Keep Drift running with banners enabled to receive alerts. Quiet mode defers alerts.

**File actions** are available with Tab or right-click on a file result. Pin to stash keeps a reference for the current session. Choose Remove from suggestions to hide a recommendation without deleting the file.

**Local copies** use the installed WebView2 runtime. Use Save copy to download the result. Image output is limited to 40 megapixels, with either side up to 16,384 pixels. Static image conversion can discard animation and metadata. For PDFs, use unencrypted files totalling up to 100 MB. For example, enter `1-3, 6` to extract four pages. Repeat for separate output files. Repacking only offers a copy if it saves space. Keep original forms and signed PDFs, as page copying can lose interactive features and signatures.

**Transfers** checks the Windows Downloads folder while the view is open. It prioritises .part, .crdownload and .download files and lists up to 50 items. Rates are estimated from changes in file size. App-reported percentages appear separately when dock progress is enabled. Your browser manages pause, resume and cancel. The `>downloads` shortcut still opens the folder.

PDF processing uses [pdf-lib 1.17.1](https://github.com/Hopding/pdf-lib) under its [MIT licence](source/pdf-lib/LICENSE.md).

## Search shortcuts

**Suggested** alternates recent local files and folders with websites. If Windows has no usable recent items, Drift tries Downloads and Documents. Select a local item to reveal it in Explorer. Change **Start suggestions** in Settings to choose another source or turn suggestions off.

Click a shortcut under the search field or type `>prefixes` for the full list. Use Tab on a command suggestion to complete it. Right-click a command in `>help` to pin or unpin it. Pinned commands appear first, followed by recently used commands. Drift stores the command examples you pin without the arguments you typed.

| Prefix | Example | Action |
| --- | --- | --- |
| `>` | `>focus 25m` | Run a command or widget |
| `> ` | `> ipconfig` | Use a space to run a terminal command |
| `?` | `?sunset today` | Search the web |
| `/` | `/ invoice *.pdf` | Find local files and folders |
| `=` | `=12 * 7` | Calculate or convert |
| `@` | `@ Steam` | Find running windows and installed apps |
| `#` | `# Bluetooth` | Open Windows settings. Six hex digits still convert colours |
| `:` | `:widgets` | Search Drift settings, actions and workflows. Use `>emoji` for symbols |
| `!` | `!sound` | Open Windows settings |
| `~` | `~invoice` | Search clipboard history or select a category |

## Terminal and shortcuts

Open `>terminal`. Use **Settings → Start & search → Default shell** or choose **Make default** in a session. PowerShell is the initial default. Command Prompt and Linux (WSL) are also available. Linux runs your default WSL distribution. Set one up first using [Microsoft’s WSL guide](https://learn.microsoft.com/windows/wsl/install). After choosing Linux try `> uname -a` or `> ls -la`. Keep the space after the prefix. Shell commands execute when you press Enter. Run only commands you trust.

Use the shell’s arrow-key history and Tab completion. **Expand** keeps the running session. Expand before switching apps, since closing the launcher ends an inline session. Switching shells ends the previous session. **Administrator** asks for confirmation and opens a separate elevated shell.

- Try `:theme Sage`, `:bar Pill`, `:opacity 80`, `:tray` or `:profile Work`. Drift can switch toggles directly. More complex settings open on the matching row.
- In **Start & search → Commands & workflows**, enter a named sequence and press Ctrl+S. For example, `play = profile Gaming | dnd on | hide Weather | open steam://open/main`. Enter `:play` to run it. The DND step quiets Drift banners. Use `output Speakers` to select the first matching Windows output name. A terminal step must come last. Use `linuxinfo = terminal uname -a` as a Linux alias, then enter `> linuxinfo`. Commands are plain text in Commands.txt beside Drift.ini. Keep secrets out of this file.
- Press Tab on a file for actions. Choose **Browse in Drift** on a folder to navigate inside the launcher. **Share** falls back to Explorer when the Windows share action is unavailable.
- Turn on **Searchable Alt + Tab** in **Start & search** to open live window previews outside the launcher. Hold Alt and tap Tab or Shift+Tab, then release Alt to switch. Ctrl+Alt+Tab keeps the window open for typing, arrows, clicking or Enter. With an empty filter use keys 1–9. Escape cancels. Leave this off to keep the Windows switcher.
- **Notifications → Preview sounds** plays a sample without changing your choices. Choose any of 12 **Drift Harmonic Glass** or 12 **Drift Classic** sounds, or **Silent**, for each event. Set **Drift chime volume** to zero to mute all sounds. **Quiet Drift banners** silences automatic alerts.
- **Harmonic Glass defaults** assigns Glint to app notifications, Refraction to note reminders, Daybreak to countdowns and Stillwater to focus and break endings. Applying it keeps your volume and app overrides. Under **App sound overrides**, choose **Use Other apps** to remove an override.

## AI usage

Choose a provider in **Settings → AI usage**. The ring shows the lower available percentage. Hover for Session and Week, click for reset times, sync and the provider link. Remaining usage turns yellow at 20%, orange at 10% and red at 5%. The timestamp reflects the source data.

ChatGPT uses local Codex plan readings. For Claude Code, choose **Copy setup** and merge the copied `statusLine` entry into your [Claude Code settings](https://code.claude.com/docs/en/statusline). Keep a copy of any existing status line first. Drift saves only the two usage percentages and reset times reported to that command. Update the command path if you move Drift.

For Gemini, Grok or a custom source, **Usage data** accepts a local JSON file updated by your own provider integration. No password or session cookie is needed. Example with synthetic values

```json
{"rate_limits":{"five_hour":{"used_percentage":24},"seven_day":{"used_percentage":60}}}
```

Each period may include `resets_at` in Unix seconds. Omit unknown periods. Missing or expired data shows as unavailable. Sync rereads the file. It does not connect directly to a Gemini or Grok subscription.

The terminal embeds [xterm.js](https://github.com/xtermjs/xterm.js) 5.5.0 under its [MIT licence](source/xterm/LICENSE). Provider marks include artwork adapted from [Simple Icons](https://simpleicons.org/).

## Personalize Drift

- **Appearance** offers Adaptive glass, Light, Dark, Obsidian, Frost, Graphite, Midnight, Sage, Rose, Lavender, Amber, Crystal and Custom. Choose a tint, glass or matte surface, text and icon colors, corner roundness, border and shadow strength. The backdrop slider blends the Windows blur layer on the dock and flyouts. Appearance-only exports use `.drifttheme` files.
- **Dock & taskbar** lets you move the main dock or [enable extra docks](#docks-on-multiple-displays). Each display remembers its size, icon spacing, padding, position and auto-hide settings. The page also controls size, spacing, end padding, indicators, icon color, transfer progress and auto-hide. Percentage bars depend on the title reported by the transferring app. Three dots mean a browser download is active with no known total. Paused and failed transfers use amber and red when identified.
- **Desktop bar** controls the main and secondary bar sizes independently. **Start & search** changes launcher size, placement and the optional file preview pane. The pane appears in wide layouts when Quick Look is enabled. Right-click a slider or click its value to reset it.
- **Layouts & profiles** switches between Work, Gaming, Focus, Minimal and Custom. Try `>profile gaming` and `>profile custom`. The first switch away from Custom saves the current bar layout, sizes, dock auto-hide and quiet setting. Save a different setup as Custom from Settings. You can link an application to a profile or switch automatically when a game opens. The game rule takes priority. Drift returns to the previous profile after the last matching window closes.
- **Notifications** has separate sounds for Quick Notes reminders, countdown timers, focus sessions and other apps. Keep **Other apps** on **Silent** to avoid duplicating Discord audio. Use **App sound overrides** to choose a sound for an app with a current Windows notification. Select **Use Other apps** to undo an override. The volume slider controls Drift only. Choosing a sound previews it even when the slider is off.
- **Control Center** combines speaker volume and mute with audio inputs, outputs, mic mute, Mixer, Focus and Gaming. Scroll down for Mixer. Use **+** to enter [edit mode](docs/Control-Center.md).
- **Floating widgets** have a dotted drag handle. Drag the lower-right corner to resize. Double-click the header to collapse or expand. Right-click the header for opacity, size reset or click-through. Reopen the widget or use **Quick tools → Disable widget click-through** to restore input. When snapping is on, hold Alt to move freely.

## Commands

Open Start and type **>** for commands. Select an example to edit it, then press Enter to run it. Use **?** before a phrase to search the web instead. Search ranks matching apps by local launch counts and keeps pinned pages in your chosen order.

| Try | What happens |
| --- | --- |
| >help | Browse two or three columns of commands. Try >help audio, arrow keys and Page Up or Page Down. |
| >capture | Open Instant Replay, Save clip and manual recording controls. |
| >library, >widgets library | Choose widgets for the bar, Control Center and dock. |
| >widgets | Arrange floating desktop widgets. |
| >shelf | Drop files, filter by type and drag copies out. The copy button copies the path. Removing a reference leaves the original in place. |
| >focus, >focus 25m, >break 5m | Start, pause or reset a timer. Focus sessions quiet Drift banners and dock bounces. Closing the widget keeps the timer running. |
| >gaming | Watch CPU, GPU, memory and drive usage. Toggle fullscreen gaming mode or the crosshair. |
| >visualizer | Watch output levels. Click the chart to switch between bars and a line. |
| >devices, >battery, >output | Change the default speakers or microphone, refresh battery levels and open Bluetooth controls. |
| >mixer, >sound, >display, >storage | Open the Drift app mixer or the corresponding Windows settings. |
| >restart, >shutdown, >sleep, >lock, >signout | Show a confirmation. Select Yes to continue. Esc or No cancels. |
| >power | Show the same compact menu as the power button in Start. |
| >settings, >dock, >keybinds, >controls | Open Drift settings, dock preferences, keyboard shortcuts or Control Center. |
| >downloads, >documents, >taskmgr | Open a Windows folder or Task Manager. |
| >mute, >playpause, >next, >prev | Toggle system mute or control the media player. |
| >ip, >dns, >gateway | Local adapter addresses, DNS servers and gateways. Enter copies a result. |
| >specs, >winver | CPU, graphics, RAM and Windows build. The last row of >specs opens System Information. |
| >ram, >drives, >monitors | Available memory, fixed drive space, display resolutions and refresh rates. |
| >uptime, >date, >uuid | Press Enter to copy the elapsed boot time, today’s date or a new identifier. |
| >flip, >roll 2d6, >random 1 100 | Flip a coin, roll dice or pick an integer. Press Enter to try again or right-click to copy. |
| >pick Pizza, Tacos, Sushi | Choose one item from a comma-separated list. |
| >8ball, >color, >joke | Get a playful answer, a hex color or a desktop joke. |
| >everything report | Search accessible local files by name. The first query builds an index. Try a drive letter or an extension to narrow it. |
| >emoji heart | Search emoji and symbols by English name or keyword. Select one to copy. |
| >qr Hello | Generate a QR image locally. Use **>qr** and choose Scan screen to read a code without opening its link. |
| >speedtest | Open a download and HTTP latency test. Start sends a request to Cloudflare and downloads about 10 MB. |
| >keepawake 30m | Prevent sleep and display timeout for 30 minutes. Use **>keepawake off** to cancel. |
| >lyrics | Open the pinnable lyrics window. |
| >island | Switch between a compact pill and the full bar on the primary horizontal display. |
| >clip | Search Windows clipboard history. Right-click to favorite an item or preview an image. Favorites store IDs locally and last while Windows retains the item. |
| stash | Add a file or drag a file out to copy it. Shift-drop files onto the dock to stash them. Stash entries are temporary references. |
| recent | Browse recent Windows files. |
| pin screenshot | Select a region. Drag the floating picture, scroll to resize or right-click to close. |
| wifi, bluetooth, audio | Open the corresponding panel. |
| spotify 30% | Set the volume of a matching audio session. |
| timer 15m, shutdown 30m | Set one timer while Drift is running. Shutdown asks again when time is up. Type cancel to stop it. |
| kill discord | Ask matching windows to close after confirmation. |
| uninstall | Open Bulk Crap Uninstaller if detected in Start, or go to Installed apps. |
| #ff5733 | Copy RGB or HSL values. |
| 10pm London | Show local time for today in London. Also supports Tokyo, New York, Los Angeles, Jakarta, Paris, Singapore and Sydney. |
| weather Tokyo | Request current conditions from Open-Meteo. |
| >translate hello to Japanese | Translate directly in Drift. The command sends the phrase to MyMemory when you run it. |
| >notes, >notes budget | Open or search the Quick Notes library. Use >notes 2 for an original numbered note. |
| >note, >note Buy milk | Create a new note, optionally with starting text. |
| >converter, >translate, >ocr | Convert values, open the translation widget or select a screen region for OCR. |
| >calendar, >player, >weather | Open a standalone widget. Weather needs a location in Settings. |
| >crosshair, >xhair | Toggle the overlay. Add **setting** or **settings** to open the editor. Compare **Standard** and **GPU** rendering in the same game to find the smoother option for your display. |
| >screenshot | Start your chosen screenshot tool. |
| >power | Open the same power menu as the desktop bar. |
| >gamemode | Press Enter to toggle Drift’s gaming mode. The result shows the current state. Press Enter again to switch back. |
| undo | Restore the most recently removed supported item. Ctrl+Z in Start also works. |

## Bar and shortcuts

- In **Appearance**, choose Bar, Pill, Notch or Multi-notch. The compact layouts use a fixed set of controls. Bar supports your full custom layout.
- In **Keybinds**, select an action and press Ctrl or Alt with a letter, number or F1–F11. Add Shift if needed. Delete removes a binding. Esc cancels editing. Search Settings with Ctrl+F to find an action.
- **>timer 10m** opens a countdown with a ring. Pin it or close its window and let the timer continue. **>cancel** stops it.
- **General → Detect games automatically** watches visible app windows in common game folders. Choose an additional executable for another game. Drift reduces background activity until the game closes.
- Dock progress follows transfer percentages reported in window titles. Three dots indicate a growing .part or .crdownload file in the local Downloads folder when only one matching browser is running. Some apps keep this information private.

## Lyrics

Click the microphone to expand the player. Use **Open LRC** to supply UTF-8 lyrics with timestamps for the current track. To look up synced text for matching tracks, enable **Settings → Media → Look up lyrics on LRCLIB**. This sends title and artist to [LRCLIB](https://lrclib.net/docs) while lyrics are displayed. Drift also recognizes music metadata on some YouTube videos. When no match appears, use **Search by artist & title** to correct the metadata or open a local file. Some recordings have no synced version. Lyrics follow the Windows playback timeline. Scroll to browse, or click a line to jump when the player supports seeking. Use the pop-out icon to open a pinnable window, or turn on **Lyrics on music widget** and click the lyrics on the bar.

Drag a corner or edge to resize the lyrics window. **+** brings the words forward by a quarter second, **−** delays them, and clicking the time resets the adjustment. Drift saves your adjustment for this track and player.

## Settings and audio

Drag the Settings header to move the window. Resize it from any edge or corner. Drift remembers its bounds separately for the primary and secondary bars. **Appearance → Accent color** controls highlights across Drift, including Control Center. Pick **Neutral** for monochrome controls.

Open **Volume mixer** and click the device beside an app to route its output. **System default** clears the preference. The row shows the active session’s device. Apps that keep their old audio stream may need to restart. If the Windows per-app interface is unavailable, Drift opens the Windows mixer.

## Currency

Choose **Currency** in Converter or type `100 SEK to EUR` or `100 Swedish kronor to USD` in Start. The picker lists 48 currencies by code and name. Drift uses Frankfurter reference rates and reuses them for up to an hour during the session.

## Drift Capture

1. Type `>capture` in Start or open **Settings → Capture**. Choose **Instant Replay** and confirm the display. Everything visible on it can appear in the file, including notifications. **Game only** limits the audio source. The video still covers the entire display.
2. Wait for **Ready**. The available time grows as Drift buffers video. Select **Save clip** or press **Ctrl+Alt+F10** if available. Check **Shortcuts** for conflicts or your existing assignment. A saved clip can extend to the preceding keyframe.
3. Choose **Start recording** to record from now on, with or without replay. Stop the recording or turn off replay separately. **Stop all** ends both. Removing a widget leaves the session running.

Capture and microphone access start off. The optional sign-in prompt requires Drift to start with Windows and asks for confirmation each time. Game detection never starts a recording. Use **Ctrl+Page Up** or **Ctrl+Page Down** to switch Settings sections.

- **Controls** sets replay duration, quality, recording display, audio choices and folder.
- **Video** sets resolution, frame rate and cursor visibility. Start with 1080p at 30 FPS. Hardware H.264 encoding is required.
- **Advanced** offers encoder selection, custom bitrate and temporary disk buffering. Replay normally uses memory. Turning it off drops the buffer. A save already in progress can finish.
- **Audio** controls computer sound and the separate microphone request. Start without microphone keeps it unavailable until the next session. Tab or use arrows in the flyout, then Enter or Space to choose. Escape cancels a pending prompt.
- **Storage** defaults to Videos\Drift. Use a dedicated local folder. Storage limits stop capture and keep existing files. Recent clips lists the last two saved during this run. Open recordings shows the folder.
- Stop and wait for saving to finish before quitting. A crash or forced shutdown may leave an incomplete recording. After an interruption, start a new session explicitly.

## Widgets and appearance

Open **Settings → Widgets** or type `>library`. Search with Ctrl+F, open a widget and choose its bar position, Control Center page or dock display. Use the order controls to move it. Disable a placement to remove just that copy. A mirrored dock follows the main dock. **This display** shows local windows and only the widgets you explicitly pin there. Use the standard bar for arbitrary layouts. The compact island and collapsed edge keep fixed slots.

**Translate** shows two matte text panes and stacks them in narrow windows. Select languages or use automatic detection. Press Ctrl+Enter to translate, Ctrl+Shift+C to copy the result and Ctrl+Shift+S to swap languages. Live mode sends text to MyMemory when you pause typing. It starts off each time you reopen the widget. Only language preferences, pin state and window placement are saved by the widget. If the online endpoint is unavailable, use the Google Translate link.

Drag a widget by its header. **Pin** keeps it above other apps. **Unpin** restores normal stacking. Each window remembers its position and pin state. Quick Notes imports the original text files once and leaves them intact. New edits save in the Quick Notes folder beside Drift.ini. Use the bottom toolbar for formatting, or type #, 1., - or [] followed by Space. Right-click a checklist row for its deadline. Due dates appear in Drift’s calendar. Banners require Drift to be running with banners enabled and catch up when quiet mode ends. Dates without times use 9 AM local time. Use the colour wheel to set a matte background, accent strip or new-note default. Use the top-right menu or right-click a note in the list to delete it. Right-click in Trash to restore it. More formatting options are in the bottom toolbar.

- **Start & search → Search position** offers the default placement, the center and each screen edge.
- **Weather → Show weather in dock** adds a live weather tile. Click it for the forecast.
- **Quick tools → Screenshot app** offers Snipping Tool, ShareX region capture or another local executable. ShareX uses your configured after-capture actions. Other executables launch without arguments. **Pin screenshot** stays built into Drift.
- Type **>xhair setting** for shape, position, length, outline, center dot and color. Keep custom images in place because Drift loads the local file by path.
- The player shows YouTube when the browser title matches the video. If Windows cannot provide a matching app meter, the labeled output meter reflects all audio on the default output.

## Desktop shortcuts

- In Settings, use Ctrl+F to find a control. Use the arrow keys and Enter to jump to it. Esc clears search.
- Under Desktop bar, switch a widget on to show its placement options. Switch it off to hide the options. Drift remembers placement separately for each bar.
- Use the arrows to select a file in Start, then press Space for a thumbnail, text preview or muted video playback. WebView2 handles video formats supported on your PC. Press **M** to mute or unmute, **Space** to pause or resume, **← / →** to seek 5 seconds and **↑ / ↓** to adjust preview volume by 5%. Backspace or Esc stops playback and returns to your results without editing the search text. Quick Look is optional under Start & search.
- Left-click a dock app to return to its window. Clicking the sole active window minimizes it. Middle-click to request a new instance, including a fresh This PC window for File Explorer. Some apps reuse their existing window.
- Drop a supported document onto a dock app to open it. Scroll over an app icon or its label to adjust its audio by 4 percentage points per wheel notch. Shift+scroll cycles grouped windows. Turn off **Dock & taskbar → Scroll to adjust app volume** to restore plain scrolling for window switching. Ctrl+scroll still controls volume. An app needs a Windows audio session.
- In **Dock & taskbar**, turn on **Show labels for open apps** to display names next to running apps. Closed pins stay compact. Labels shorten or collapse to icons when space runs out.
- Middle-click the sound widget to cycle outputs. Shift+middle-click on the primary bar toggles mute.
- Double-click empty bar space to show the desktop. Change **Double-click action** under **Desktop bar** or **Dock & taskbar**. Both menus control the same gesture on both bars and the empty dock area. **Double-click beside the dock** extends it across the rest of the dock row.
- Choose **Switch virtual desktop** for next or previous. **Virtual key press** accepts shortcuts like `Ctrl+Alt+K`, `Win+Shift+S`, `F8`, or a hexadecimal key such as `0xB3`. **Open app, path or URL** takes an existing file or folder, or a full HTTP or HTTPS address.
- **Taskbar alignment** switches the Windows 11 taskbar between left and center. While Drift replaces the Windows taskbar, auto-hide changes take effect when Drift releases it. Hold right Alt to reveal commonly hidden widgets.
- In Layouts & profiles, choose Screen layouts and a preset for each monitor. Hold Shift while dragging a window to snap it.
- **General** contains gaming mode, which reduces background activity during full-screen use. **Recently changed** lists up to ten switches, sliders, style and widget changes made in Settings during this session.
- **Appearance** offers adaptive, dark and light glass, accent presets and a color wheel, opacity, reduced motion and animation speed. Click a slider’s numeric value to restore its default.
- Under **Dock & taskbar**, **Bounce on new notifications** gives the matching app a short bounce when a new unread Windows notification arrives. Opening a window, refreshing the inbox and dismissing an alert leave the dock still. Turn off **Reveal dock for notifications** to keep the dock hidden. Quiet mode, reduced motion and full-screen use suppress both effects. Red badges still show unread notifications.
- **Replace Windows taskbar** applies to all displays. Quit Drift or switch replacement off to restore the Windows taskbars.
- Layouts & profiles lets you import and export presets. Presets contain local shortcut paths. Only import trusted files.
- In Wireless devices, choose **Battery source → Built-in only** to use Windows battery readings, supported XInput controllers and the 8K mouse receiver (373B:1278). A sleeping mouse can show its last known reading until it wakes. Optional sources remain available for other devices.
- Quick tools has shortcuts for clipboard history, file stash, screenshot pinning, crosshair settings and the volume mixer.
- Drift checks GitHub at startup up to once per day when enabled. Select **Settings → Updates → Check for updates** to install a newer signed GitHub release and restart Drift. Install the first updater-enabled version manually. Portable builds use the release page. Keep your existing installation type to retain settings and notes. Rollback needs a previous installer saved during an installed upgrade. The local preview uses a separate backup.
