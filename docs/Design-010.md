# Drift 0.10 implementation checklist

The registered preview was upgraded after a separate rollback copy of its executable and INI was made. The installation uses native glass with display capture off. The rollback source archive and x64 binary are in Archive/LiveGlass-before-010. Reports/010/before retains the older application renders, Quick Notes source and baseline telemetry.

## Baseline audit

| Surface | Observed issue | Reference and acceptance check |
| --- | --- | --- |
| Settings, onboarding and profiles | Compressed sidebar, repeated pale controls, hidden style preview | Screens 1, 2, 6, 7, 9–13. Grouped navigation, readable controls, selectable preview, wide layout and search |
| Control Center, devices and power | Flat horizontal sound controls, thin glyphs, connectivity lacks emphasis | Screens 3, 4 and 8. Modular rectangles, bold states, expandable audio, radio and device actions |
| Bar, dock and notifications | Fixed center cluster, rectangular hit masks, abrupt notch joins | Screens 14–15. Edge shoulders, hit-test geometry, lines and reveal timing |
| Notes and editors | Heavy chrome and strong card contrast | Screen 5. Matte-black library, visible focus and comfortable writing |
| Launcher, clipboard, calculator, calendar, mixer, weather and floating tools | Repeated text, icon and control styles | Use shared roles, inspect native sheets and verify actions |
| Motion and materials | Repeated easing, surface-specific transitions | Interruptible motion, reduced-motion parity, retained optical pass and no permanent animation timers |

## Verification ledger

- [x] Preserve local build, preferences and source. Collect baseline application renders and perf.csv.
- [x] Shared type, vector glyph roles, override registry and contact sheet
- [x] Settings navigation, grouping, preview and responsive hit testing
- [ ] Control Center modules, drag, resize, detail transitions and hardware checks
- [ ] Independent notch visibility, geometry and timing
- [ ] Notes, utility styling, small-size light and dark review
- [ ] Native visual checks, benchmark comparison and remaining physical-device checks

All screenshots for verification must use generated fixtures. Never save live desktop imagery. No input automation. The two YouTube Shorts were inaccessible. Use the uploaded stills for visual direction until the clips are available.
## What changed in the preview

- Appearance now exposes Corner roundness and Glass rendering near the top. Native keeps the Windows backdrop, uses the original surface curves and starts no capture. The optional live radius slider caps the surface radius. The old 46 px laboratory preset can no longer force every panel into that shape.
- The shared native paint path includes 100 Phosphor symbols and 15 fallback-key aliases. Adaptive mode uses filled Control Center symbols and compact outlines on the bar. Type & symbols includes per-symbol substitutions and tracking, line height and heading weight. Unmapped keys retain system glyphs.
- Onest is the default for new profiles. Existing font choices survive. Onest, Inter and DM Sans are private resources. [Geist](https://raw.githubusercontent.com/google/fonts/main/ofl/geist/OFL.txt), [Manrope](https://raw.githubusercontent.com/google/fonts/main/ofl/manrope/OFL.txt) and [Albert Sans](https://raw.githubusercontent.com/google/fonts/main/ofl/albertsans/OFL.txt) have OFL distributions. The initial bundle avoids three extra families. Switzer, General Sans and Satoshi were left out pending verification of binary redistribution rights.
- In Control Center the full layout pairs media with vertical level controls. The short layout retains the compact horizontal controls. Brightness remains removable. Edit mode exposes its original position. Opening a radio, recording, mixer or media detail anchors the panel transition to the selected point. Escape returns to the grid. The shared spring preserves velocity through a change in target.
- Multi-notch mode supports independent Always, Auto hide and Hidden choices and a shared delay. Below 610 logical pixels, the three parts collapse into one. The activation lines and shoulder masks use the same geometry as the foreground. The older Minimal top edge option hides the whole group.
- Quick Notes uses matte surfaces, an outlined focus state and compact color markers. Existing note colors remain intact. The HTML editors retain their own text rendering. Legacy Windows controls still use system fonts.
- [Rust layout integration](Rust-layout.md) covers grid placement and Settings hit testing in 0.10.1. The host checks print the active backend.

## Evidence and remaining work

Reports/010 contains generated fixtures outside the repository. The baseline, type, controls, island and after stages include per-process counters and native screenshots. The final contact sheets cover light and dark type at 100–175%, 100 named symbols, compact and wide Settings, Control Center, bar, media, weather, mixer, launcher, calendar and floating tools. The notes comparison uses hidden Edge on the actual page with a simulated message bridge and synthetic data. The older pads sheet is a compatibility fixture.

| Hidden check stage | CPU seconds | Working set at checkpoint (MiB) | Private commit at checkpoint (MiB) | Last sampled handles | Peak sampled engine % |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.9.14 initial | 2.83 | 85.8 | 122.7 | 1421 | 11 |
| Typography and Settings | 2.95 | 87.1 | 116.5 | 1416 | 7 |
| Control Center and motion | 2.89 | 86.7 | 116.8 | 1425 | 61 |
| Island | 2.89 | 86.5 | 116.7 | 1419 | 6 |
| 0.10.0 initial | 3.08 | 86.4 | 116.4 | 1407 | 34 |
| 0.9.14 repeat | 3.39 | 84.4 | 124.2 | 1432 | 51 |
| 0.10.0 repeat | 3.05 | 87.2 | 116.7 | 1417 | 7 |
| 0.10.1 Rust | 3.36 | 86.5 | 116.5 | 1419 | 12 |

The installed 0.10.1 executable matched the tested x64 binary. The Rust build recorded 0.815–0.997 ms p95 per launcher batch. Both builds linked Rust. ARM64 was cross-compiled only.

The first final run overlapped a cross-build. Repeated both versions consecutively afterward. Four launcher batches averaged 0.978 and 0.731 ms per submitted frame respectively. The newer run recorded p95 frame submission times between 0.886 and 1.135 ms. These are synthetic Direct2D flush timings. GPU samples are sparse and volatile. Memory checkpoints precede sheet generation. The runs include different numbers of contact sheets. They do not establish a speedup or rule out leaks.

The standalone Material Lab passed the original foreground tolerance after caching one rasterization per scale. At 1120 × 448 the test measured 6 px of rim displacement, 1/255 maximum foreground deviation and 0.194 ms per Full shader frame on the test GPU. This is a generated pattern test, independent of the installed native backdrop.

- [x] Confirm controller drag and resize, saved order, Settings geometry, hidden mask points, slider endpoints, spring response at 60 and 144 Hz and isolated audio changes.
- [x] Compare the native and Rust placement paths on the host.
- [ ] Exercise physical Wi-Fi and Bluetooth changes, real brightness hardware, multi-monitor hover and return animations. No input automation was used.
- [ ] Verify long-running resource lifetimes and gaming load, ARM64 on hardware and full editor/WebView interaction. The hidden run reported OCR unavailable and skipped the opt-in audio routing change.
- [ ] Check timing against the original videos if accessible and complete a separate visual pass on legacy controls.
