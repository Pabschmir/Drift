# Drift changes

## [0.11.6](https://github.com/Pabschmir/Drift/releases/tag/v0.11.6)

- Settings keeps the sidebar visible as you move between pages. Related options are grouped in tabs.
- In Start & search, use Result order to move apps, files and other categories up or down.
- This release also refines icon packs, Capture controls and widget placement.

## [0.11.5](https://github.com/Pabschmir/Drift/releases/tag/v0.11.5)

- Added optional Instant Replay, manual recording and a Capture widget with shared controls, a separate microphone choice and visible recording status.
- Added a searchable library for 58 widgets across the desktop bar, Control Center and multiple docks.
- Improved Start and dock launches when shortcuts move or expire. Keyboard Start defaults to the primary display. Clicking Start on a dock uses its display.
- Added opt-in macOSicons matching, individual overrides and twelve Harmonic Glass sounds alongside Drift Classic.

See [system requirements, checks and rollback](docs/Release-0.11.5.md).

## [0.11.3](https://github.com/Pabschmir/Drift/releases/tag/v0.11.3)

- Added optional docks on additional monitors. Mirror the main layout, show windows from one display or keep a separate set of pins and folders.
- Fixed fullscreen handling when opening and dismissing Start. A game on one screen no longer determines dock visibility on every screen.
- Added per-display controls for appearance, placement, auto-hide and fullscreen behavior.
- Allowed removal of the last dock folder, including Tools. Empty layouts stay empty after restarting Drift.

See the [release guide](docs/Release-0.11.3.md) for setup, limitations and rollback.

## [0.11.2](https://github.com/Pabschmir/Drift/releases/tag/v0.11.2)

- Fixed a secondary taskbar reappearing after a delayed hide. Drift rechecks the current Explorer windows before retrying.
- Fixed garbled tray labels and icons, including Cloudflare WARP. Drift uses a verified app logo or a neutral fallback when the status is unreadable.
- Improved Settings readability, dock recognition of Settings and Weather placement. Reduced repeated work in Weather and the crosshair overlay.
- Added calendar account controls and an experimental iCloud dialog. New Google sign-ins are unavailable in this build. Provider tests were offline.

See the [release guide](docs/Release-0.11.2.md) for sync limitations and recovery steps.

## [0.11.0](https://github.com/Pabschmir/Drift/releases/tag/v0.11.0)

- Categorized launcher search, keyboard filters and configurable result order.
- Drift Default for new profiles, multicolour gradients, per-surface glass settings and independent bar layouts.
- Shelf on the bar, media exclusions, movable crosshair settings and calendar provider support.
- Improved sign-in and dock persistence, delayed Explorer restoration, tray handling and classic uninstallation.

See the [release guide](docs/Release-0.11.0.md) for installation, open issues and recovery.

## 0.10.3 stabilization preview

- Crosshair now reuses its window and uploaded artwork between toggles. Turning it off hides the overlay. Switching rendering paths or quitting releases it. Existing hotkeys and style preferences carry over.
- Automatic gaming efficiency recognizes foreground games and full-screen clients. Add executable exceptions in Settings. Background indexing, previews and live glass yield while efficiency is active.
- Settings keeps its independent window, resize edges and drag region. Removed the decorative dots and grip, added more specific row icons and delayed release of the hidden drawing surface.
- Native glass works without display capture. Optional live glass coalesces arriving frames and uses a stronger edge lens with neutral colour.
- Quick Notes adds swatch filtering and tints the whole card. Translate has matching controls, cancels outstanding work on close and keeps Google Translate an explicit browser action.
- Tray icons use the current Windows accessibility label and distinguish default actions from context menus. Unavailable actions no longer redirect to the app list.
- Calendar, existing timers, launcher commands and the Control Center layout format are unchanged. See [performance measurements](PERFORMANCE.md) and [test coverage](REGRESSION_TESTS.md) for limitations.

### Also included since 0.9.14

- Arrange Control Center tiles across pages, resize controls and edit horizontal sliders. The Windows builds include the Rust layout engine.

- See Drift’s CPU and private memory use under **General → Drift health**. Sustained load slows background scans and reduces cache sizes.
- Start with `--safe` to use a separate preferences file. Drift also makes a backup of the current preferences at normal startup.
- Block online data lookups under General. Review launcher shell commands, moves and renames before they run.
- Choose Satin or Smoked glass in Appearance. Settings has refreshed icons and spacing.
- Added an [installation guide](INSTALL.md), [screenshot gallery](docs/Gallery.md) and tools for maintainers.

## [0.9.14](https://github.com/Pabschmir/Drift/tree/v0.9.14)

- Added per-surface finishes, wallpaper colors, local icon packs and a first-run guide.
- Added desktop widgets, dock stacks, saved workspaces, reminders and file tools.
- Added notification filters and snooze controls. Song change popups are off by default.

## [0.9.11](https://github.com/Pabschmir/Drift/tree/v0.9.11)

- Added launcher terminal commands, workflows, usage meters and searchable window switching.
