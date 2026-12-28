# Drift 0.9.6 quick guide

Open Start and type **>** for commands. Select an example to edit it, then press Enter to run it. Use **?** before a phrase to search the web instead. Search ranks matching apps by local launch counts and keeps pinned pages in your chosen order.

| Try | What happens |
| --- | --- |
| clip | Search Windows clipboard history. Right-click to pin for this session, copy plain text or remove an entry from Windows history. |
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
| translate hello to Japanese, speedtest | Open Google Translate or Fast.com in your browser. |
| >notes, >notes 2 | Open a sticky note. Choose another from Notes or use a number from 1 to 8. Edits save locally. |
| >converter, >translate, >ocr | Convert values, prepare text for Google Translate or select a screen region for OCR. |
| >calendar, >player, >weather | Open a standalone widget. Weather needs a location in Settings. |
| >crosshair, >xhair | Toggle the overlay. Add **setting** or **settings** to open the editor. |
| >screenshot | Start your chosen screenshot tool. |
| >power | Open the same power menu as the desktop bar. |
| >gamemode | Press Enter to toggle Drift’s gaming mode. The result shows the current state. Press Enter again to switch back. |
| undo | Restore the most recently removed supported item. Ctrl+Z in Start also works. |

## Widgets and appearance

Drag a widget by its header. **Pin** keeps it above other apps. **Unpin** restores normal stacking. Each window remembers its position and pin state. The first note uses the existing Drift-notes.txt file.

- **Start & search → Search position** offers the default placement, the center and each screen edge.
- **Weather → Show weather in dock** adds a live weather tile. Click it for the forecast.
- **Quick tools → Screenshot app** offers Snipping Tool, ShareX region capture or another local executable. ShareX uses your configured after-capture actions. Other executables launch without arguments. **Pin screenshot** stays built into Drift.
- Type **>xhair setting** for shape, position, length, outline, center dot and color. Keep custom images in place because Drift loads the local file by path.
- The player shows YouTube when the browser title matches the video. If Windows cannot provide a matching app meter, the labeled output meter reflects all audio on the default output.

## Desktop shortcuts

- In Settings, use Ctrl+F to find a control. Use the arrow keys and Enter to jump to it. Esc clears search.
- Under Desktop bar, switch a widget on to show its placement options. Switch it off to hide the options. Drift remembers placement separately for each bar.
- Use the arrows to select a file in Start, then press Space for a Windows thumbnail or short text preview. Esc goes back. Quick Look is optional under Start & search.
- Click File Explorer for a fresh This PC window. Change this in Dock & taskbar. Middle-click another dock app to request a new instance. Some apps reuse their existing window.
- Drop a supported document onto a dock app to open it. Scroll a group to cycle windows. Ctrl+scroll adjusts that app’s volume.
- Middle-click the sound widget to cycle outputs. Shift+middle-click on the primary bar toggles mute.
- Double-click empty bar space to show the desktop. Hold right Alt to reveal commonly hidden widgets.
- In Layouts & profiles, choose Screen layouts and a preset for each monitor. Hold Shift while dragging a window to snap it.
- **General** contains gaming mode, which reduces background activity during full-screen use. **Recently changed** lists up to ten switches, sliders, style and widget changes made in Settings during this session.
- **Style & motion** offers adaptive, dark and light glass, accent presets and a color wheel, opacity, reduced motion and animation speed. Click a slider’s numeric value to restore its default.
- Under **Dock & taskbar**, **Bounce on new notifications** gives the matching app a short bounce when a new unread Windows notification arrives. Opening a window, refreshing the inbox and dismissing an alert leave the dock still. Turn off **Reveal dock for notifications** to keep the dock hidden. Quiet mode, reduced motion and full-screen use suppress both effects. Red badges still show unread notifications.
- **Replace Windows taskbar** applies to all displays. Quit Drift or switch replacement off to restore the Windows taskbars.
- Layouts & profiles lets you import and export presets. Presets contain local shortcut paths. Only import trusted files.
- Quick tools has shortcuts for clipboard history, file stash, screenshot pinning, crosshair settings and the volume mixer.
- Drift checks GitHub at startup up to once per day when enabled. Open Updates & changelog for release notes. Rollback needs a previous installer saved during an installed upgrade. The local preview uses a separate backup.
