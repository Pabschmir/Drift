# Drift Capture refinement • lead engineer handoff

> Historical review. See the [live testing follow-up](Capture-Live-Review.md) for the current activation policy, indicator, permission rules and CPU and GPU measurements.

Built from released 0.11.5 at `27567dc5a92a6583910d9d1ce4a79bc8d8b3cdc3` on a separate review worktree. The existing version number, shell registration and installed app are unchanged. This is an x64 engineering build. No installer, upload, signing or release changes. The [review guide](Capture-Review-Guide.md) is also in the archive.

## Feedback and behavior

I reviewed the full 6 min 20 s narration and sampled the visuals across the provided recording. The primary failure was the separation of an unsaved microphone preference, a one-time start button and a control that could only mute an already authorized session. A preferred input could be configured while the primary action still started without it. The previous helper could not add that input later.

| Area | Current behavior |
| --- | --- |
| Controls and input | Familiar Controls order. Include microphone and device persist. The primary action follows the preference. Off is still the initial state. Choice, grant and actual endpoint status are distinct. Remember or revoke under Audio. Add and mute work on a running session. A separate audio track requires a new MP4. |
| Audio checks | A confirmed audio-only helper runs the meters for up to 30 seconds or plays three seconds of mic data from memory through the default playback endpoint. Leaving Audio stops the check. During a recording only the visible Audio page requests 8 Hz meter events. No persistent monitor process. |
| Signal | 48 kHz stereo, independent 0–150% gain, peak and clip display, gate with a 2 ms attack, 120 ms hold and 20 ms release. Meter values reflect level before gating with gain applied. The gate operates on input before gain. The marker represents its raw threshold. The reviewed Crust code had timing, gain and mixing, with no lightweight suppression stage to reuse. No denoiser or model added. |
| Game replay | Manual by default. Confirm game rules or a specific full display at sign-in. Drift's existing one-second pulse considers a visible foreground game window regardless of fullscreen style. Explicit path exclusion wins over manual inclusions and the optional Drift game heuristic. No fullscreen-only shortcut. The remembered rule allows future sessions, with no profile-only grant. |
| Window isolation | Window video is bound to one [Windows capture item](https://learn.microsoft.com/en-us/windows/win32/api/windows.graphics.capture.interop/nf-windows-graphics-capture-interop-igraphicscaptureiteminterop-createforwindow) with PID checks. Switching tasks never retargets video. A source close or resize ends input. With replay alone, an optional 0–120 second grace period keeps the existing clip available without new input. An active recording finalizes immediately. System audio can still contain other apps. |
| Border and indicator | Drift requests [Windows border permission](https://learn.microsoft.com/en-us/uwp/api/windows.graphics.capture.graphicscapturesession.isborderrequired) only through the explicit switch. Denial or lack of registration keeps Windows defaults. The helper also attempts the supported session flag. The status window supports four corners and a normalized drag position per display. [Display affinity](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowdisplayaffinity) is best effort. |
| Manual actions | Native Record is the default. The Capture widget invokes shared controls. Shortcuts 16–20 retain their meanings. New actions 21 and 22 give idempotent start and stop. The optional OBS preference affects generic Record only. An active OBS session remains controllable. |
| Save feedback | The helper emits CLIP only after the final move succeeds. That single event updates history, plays Glint by default and requests a silent banner. No sound on an error, save request, busy reply or partial file. Choose any existing tone or Silent under Audio. The action cue works in fullscreen with banners off. Quiet, focus, silent app and volume preferences win. System loopback may capture this cue in subsequent footage. |
| Quality | Existing sizes and MP4, 15–120 whole FPS including exact input and six presets, 2–120 Mbit/s with automatic Custom selection, estimated buffer and per-minute storage. The session reports encoded throughput in tenths of FPS. A rate is a request. Encoder output can include repeated source frames. |

## Integrating alongside universal placement

1. Use a separate integration worktree of the lead branch. Check the supplied patch with `git apply --check Drift-Capture-Refinement.patch`. Apply it once on a matching base. If the lead branch diverged, merge the hunks by behavior. Do not restore complete snapshots over the placement work.
2. Preserve the lead's ownership, drag and drop, per-display layout, board routing and stable widget IDs. Keep `drift:capture` opening CAPTURE_VIEW and `drift:recorder` dispatching captureUI::recordRoute. Integrate the label, category, state and action changes in WidgetCatalog, WidgetActions, CenterLayout, Controls, Layout and Panels. Preserve the 58 existing identifiers on this base. Adjust the count check to the lead's registry if it has grown.
3. Merge Host hooks for indicator composition, shell pulse, normal close and authorized login. Preserve dock scope, shell recovery and Windows emergency exit paths. Keep the Settings slider, row, search and keyboard changes together with the PreferencesWindow preview stop hook. StartMenu only adds optional width for longer permission and device choices. Merge the optional sound arguments in Appearance and Notices with their existing defaults.
4. Keep both executables together. The existing [protocol](../capture/PROTOCOL.md) has new optional configuration and commands. Avoid pairing an older helper with this host. See [rebuild commands](../capture/README.md), [provenance](../capture/UPSTREAM.md) and [dependency inventory](../capture/notices/DEPENDENCIES.md). The inner refinement.patch is for regenerating Crust-derived modules only. Do not apply it again when integrating the full patch.
5. Run the native review suites, compare the gallery on the lead branch and retest native Record as well as Capture from every new placement. Use `tools/Pack-Review.ps1 -CaptureRefinement` in a fresh build directory for this review archive. Select a version and redo signing and packaging only at release time.

## Performance on the local AMD H.264 hardware transform

The comparison uses the previously verified 0.11.5 helper and the exact x64 review helper. Each child encoded a generated moving pattern with generated audio while maintaining five seconds of history, writing a continuous file and saving a replay. The Windows Media Foundation reader decoded H.264 to NV12 and AAC to PCM, checked monotonic timestamps and counted each frame. This measures the encoder and file path. It excludes WGC acquisition, a game's load, WASAPI and the host UI.

CPU is process time as a percentage of one logical processor. GPU is mean busiest engine use sampled about every 250 ms, here equal to the video engine. The memory columns are mean private commit, working set and dedicated GPU allocation in MiB. P95 is the helper's 95th percentile submission-loop interval, separate from the largest decoded recording frame interval. Save measures snapshot through file publication.

| Case and target | Frames sent to file / expected | Decoded FPS | CPU % | GPU % | Private / WS / VRAM | P95 / worst decoded gap ms | Save ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0.11.5 · 1080p30 · 10 Mbps | 360 / 360 | 30.00 | 8.3 | 8.82 | 74.3 / 70.7 / 28.9 | 33.72 / 33.33 | 45 |
| Review · 1080p30 · 10 Mbps | 360 / 360 | 30.00 | 7.5 | 8.85 | 75.7 / 71.7 / 28.9 | 33.72 / 33.33 | 43 |
| Review · 3440×1440 at 48 · 18 Mbps | 479 / 480 | 47.90 | 6.6 | 27.75 | 108.1 / 76.2 / 56.8 | 21.15 / 41.67 | 38 |
| Review · 1080p59 · 14 Mbps | 590 / 590 | 59.00 | 10.3 | 17.41 | 75.9 / 71.2 / 28.6 | 17.14 / 16.95 | 45 |
| Review · 1080p90 · 24 Mbps | 900 / 900 | 90.00 | 16.5 | 26.58 | 77.7 / 73.1 / 28.7 | 11.55 / 11.11 | 48 |
| Review · 1080p120 · 32 Mbps | 1200 / 1200 | 120.00 | 14.8 | 35.27 | 78.3 / 74.4 / 28.8 | 8.59 / 8.33 | 47 |
| 0.11.5 · 2560×1440 at 60 · 10 Mbps | 3593 / 3600 | 59.88 | 11.9 | 27.46 | 96.6 / 77.0 / 44.2 | 17.09 / 83.33 | 51 |
| Review · 2560×1440 at 60 · 10 Mbps | 3582 / 3600 | 59.70 | 14.9 | 28.05 | 96.3 / 77.6 / 44.2 | 17.11 / 50.00 | 89 |

All 16 files in the main comparison decoded, audio and video started at zero and their largest end-time difference was 20.7 ms. Each helper exited, and its GPU process memory counter disappeared after exit. The 59 FPS custom case encoded about 2.91 Mbps of video on the simple pattern. The encoder targets the specified bitrate. Actual file rates depend on the scene. The 1080p30 trials ran for 12 seconds, the 1440p60 trials for 60 seconds, and the rest for 10 seconds.

**Encoder finding.** The intermittent refusal occurred while the asynchronous hardware transform had no outstanding input request. No texture exhaustion appeared in these trials. The helper polls again after acquiring the picture and allows up to three high-resolution 1 ms waits, bounded by a quarter frame with a 2 ms reserve. It does not spin. In the main 1440p60 review run, 96 frames were accepted after waiting, nine were refused and nine scheduling slots were missed. In a separate earlier trial with the same video timing code, the change delivered 3595 vs 3554 baseline frames, while 90 and 120 FPS delivered only 80.70 and 84.47 FPS. These runs show substantial variability. Do not claim a universal fix, a reliable high-FPS mode or an FPS gain from one comparison.

**Reverse-order repeat.** Running the packaged review helper first gave 3592 / 3600 frames (59.87 FPS, 2 skipped, 6 refused, 125 recovered, 17.53 ms P95). The baseline then delivered 3577 / 3600 (59.62 FPS, 1 skipped, 22 refused, 81 recovered, 17.54 ms P95). Both recordings and both replays decoded. The review helper averaged 16.9% of one logical processor, 27.14% GPU and 44.9 MiB dedicated GPU memory, versus 15.7%, 27.11% and 44.0 MiB for the baseline. Neither process retained a GPU allocation in the post-exit sample.

Across both final 60-second trials, the review delivered **7174 / 7200** frames versus **7170 / 7200** on 0.11.5. The small difference changed direction between pairs. Refusals fell from 23 to 15, but missed scheduling slots rose from 7 to 11 and CPU was higher in both review trials. Keep 90 and 120 experimental and run a longer, controlled hardware matrix before claiming improvement.

### Host with Capture disabled

The hidden native profile ran twice per build in alternating order on synthetic one- and four-monitor desktops. No live Capture source was authorized. The one-second idle sample produced no measurable CPU time at the process counter's resolution in any of the eight runs. Longer samples are needed to resolve smaller costs. All 24 Settings surface release checks passed after forced expiry. The existing profile opens general Settings and the gallery independently exercises all Capture tabs.

| Monitors | Version | Ready range ms | Mean idle private / WS MiB | Mean private after third release MiB |
|---|---|---:|---:|---:|
| 1 | 0.11.5 | 397–1728 | 95.60 / 56.05 | 102.26 |
| 1 | Review | 362–824 | 95.45 / 55.94 | 102.42 |
| 4 | 0.11.5 | 419–511 | 97.46 / 57.82 | 104.27 |
| 4 | Review | 551–657 | 97.38 / 57.81 | 104.39 |

The four-monitor startup was slower in both review runs. The first baseline launch was also the slowest single-monitor run. These cold/warm samples are too few to establish a trend. The x64 host grew from 15,733,248 to 15,848,960 bytes.

### Reproduce

Use the same toolchain and commands as the [helper build guide](../capture/README.md). Run the following with the original 0.11.5 review executables in a separate clean directory. Set `$prior` to its absolute path, `$toolchain` to the Drift compiler folder and run from a PowerShell Windows SDK developer shell. The chime case plays short tones at low app gain. These tests do not require live capture.

```powershell
./tools/Pack-Review.ps1 -CaptureRefinement
./tools/Test-Review.ps1 -Unpacked -Cases gallery,pipe,chimes,widgets,launch,checks
./tools/Check-StartMonitors.ps1 -Toolchain $toolchain -Runner build/review-0115/verified/Drift.exe
python capture/tests/lifecycle.py build/review-0115/verified/DriftCapture.exe
New-Item -ItemType Directory -Force build/bench
./tools/Compare-CaptureHost.ps1 -Prior "$prior/Drift.exe" -Candidate build/review-0115/verified/Drift.exe
Push-Location build/bench
try {
    cl /std:c++20 /EHsc /O2 ../../capture/tests/DecodePattern.cpp ole32.lib mfplat.lib mfreadwrite.lib mfuuid.lib
    python ../../capture/tests/compare.py ../review-0115/verified/DriftCapture.exe DecodePattern.exe "$prior/DriftCapture.exe"
    python ../../capture/tests/compare.py ../review-0115/verified/DriftCapture.exe DecodePattern.exe "$prior/DriftCapture.exe" --repeat
} finally { Pop-Location }
```

## Verification and remaining work

* All 13 Rust tests passed offline with the live feature compiled. Tests use packet and endpoint-result fixtures. They cover a 5 ms mic offset, clipping, muted mixing, silence insertion, overlap trimming, reconnect timing, denied access, noise gate accuracy, permission transitions, rolling history and file collision protection. Malformed protocol, untrusted sibling, oversized line, 13 invalid synthetic requests, audio-only negative probe and quota preservation passed.
* The extracted ZIP passed native gallery, pipe, low-volume chimes, widgets, launch and general regression cases. Checks include configuration round trips, legacy FPS migration, approval scopes, game inclusion/exclusion, all three trigger decisions, simulated mic events, no stale reactivation after revoke, 45 indicator placements, 100 Start targeting cycles and 384 mixed-DPI placements. General checks reported synthetic OCR unavailable and skipped the opt-in routing round trip.
* Forced helper termination left the test shell running. A fresh synthetic child recorded with replay, disarmed, re-armed and shut down. Both final host-generated files decoded, with 64 and 34 frames respectively. The fullscreen save cue was accepted by PlaySoundW with banners off. Quiet, app mute, Silent and zero volume blocked it. The test checks playback API acceptance. No speaker output was recorded.
* Both compiled and extracted binaries passed the integration checks, including all 12 embedded WAV resources and all 58 widget IDs. The personal-path scan and archive file hashes passed. The notice bundle includes the Crust MIT attribution to kleo6647, Cargo inventory, Rust notices, Windows bindings and third-party texts. WebView2 licensing is included separately. No dependencies, external audio assets or AI models were added. The adaptation patch was checked forward on the original derived modules and in reverse against this candidate.
* The visual gallery contains 27 native renders plus two older reference images. The Audio examples show an inherited zero-volume profile. Selected Glint remains visible even when the effective output is muted.

### Limits for the next authorized session

1. Verify Windows privacy denial, remembered permission after a true relaunch, unplug/reconnect, mic mute during recording and audible local playback on test devices. The selected endpoint is retried after loss. Windows default follows OS choice when opening an endpoint. The test playback device is Windows default. The output selector targets loopback recording.
2. Test a real windowed, borderless and fullscreen game on multiple displays. Include a false-positive launcher, window recreation, switching away, moving to a second display and saving during exit grace. A resize ends the session. The same PID is suppressed after a stop to avoid restart loops. A game that replaces its window can require a manual restart. Exclusions affect automatic and game-window capture. Explicit entire-display recording can show any visible application.
3. Test the supported Windows border permission with the final registered identity. The portable build may keep the border. Verify the indicator visually and inspect saved display clips for exclusion. Exclusive fullscreen can obscure topmost overlays. The shell widget remains available.
4. Stress high-motion scenes and different encoders under game load. The benchmark does not establish real-game latency, content quality, perceptual lip sync or reliable 1440p60. Disk and RAM figures in Settings are estimates before variable compression and container overhead. Forced termination can leave a partial file. Normal Close requests a bounded asynchronous drain. Emergency shell recovery remains immediate.
5. This handoff is local. No release, installation or edits to the lead's production worktree were performed. Revalidate after merging the lead's latest widget changes. To roll back an isolated test, revoke the grants, choose Manual, stop capture and wait for finalization. Quit and remove the extracted review folder. Keep recordings. Revert only the review integration in source.
