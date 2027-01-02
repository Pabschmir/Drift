# Drift Capture · Live testing follow-up

This unsigned Windows x64 candidate is based on Drift 0.11.5 at `27567dc5a92a6583910d9d1ce4a79bc8d8b3cdc3` plus the previous local Capture handoff. It retains the 0.11.5 resource version. The production checkout, installed files, preferences and GitHub are unchanged. Work is isolated in review/capture-refinement.

[Portable review archive](../build/live-review/Drift-Capture-Live-Review-x64.zip) · [Native gallery](../build/live-review/final-gallery/index.html) · [Testing procedure and rollback](Capture-Review-Guide.md) · [Payload hashes](../build/live-review/contents.sha256)

## Handoff for the visibility and popup engineer

The production tree had no pending global visibility or popup edits when checked. I could not identify an active lead engineering session for a direct handoff. Please keep the lead's global popup compositor, anchor policy, visibility palette and Settings geometry during integration. Capture uses the existing Settings row scroller, focus ring, typography, palette, application artwork cache and file chooser. Its game list expands inline. There is no second popup framework. The shared Settings hooks cover Capture actions, search aliases, tab navigation and drawing game rows. PreferencesWindow releases the list when Settings closes. Keep the main branch's shared styles and placement fixes when merging. Route captureChoice through the main engineer's choice component with its existing consent text and preferred width.

The HUD is a nonactivating, per-display Capture window. It uses the shared readable color roles, respects the work area and keeps explicit recording feedback separate from the optional ready state. Global window dismissal must not stop capture or treat this indicator as an interactive flyout.

Use the [delta](../build/live-review/Drift-Capture-Live-Delta.patch) on the previous Capture handoff, or use the [full patch](../build/live-review/Drift-Capture-Full.patch) on the clean base. Check with `git apply --check` first. Apply only one patch. Run the Capture, widget, launch, monitor and gallery suites after integration.

## What changed in this review

| Area | Behavior |
| --- | --- |
| Controls | Automatic game replay is a separate opt-in. A user can approve detected and added game windows in one choice. An explicit list works with detection off. The audio summary is shown before approval. Remembering a microphone requires a separate input-specific decision. Manual and sign-in display recording keep their own approval paths. |
| Upgrade | Earlier game grants covered focused game launches. An additional scope marker requires confirmation once before also considering visible background games. An imported profile alone never enables capture. Narrowing the list can keep a verified rule. Expanding it, changing audio scope or switching destinations requires review. |
| Eligibility | Added and excluded paths are exact executable paths, compared without case. Exclusions take priority. Detection uses the existing Drift game classifier, running windows and the local launcher catalog. The classifier is heuristic. It may match utilities in game directories or miss a launcher that starts a different executable. Use explicit paths for tighter control. Each explicit list holds 32 paths. |
| Lifecycle | The shell checks eligible foreground windows on its one-second pulse. With no eligible foreground window it also checks visible windows about every three seconds while waiting. No helper polls while waiting. Invalid, minimized, cloaked, tool or very small windows cannot start an automatic session. Alt+Tab keeps the same window. A different eligible game can replace a replay when no save or recording is in progress. A manual Stop all suppresses that process instance. Another process with the same PID and a new creation time can start. A failed instance waits 15 seconds before retry. |
| Video isolation | The host validates path, PID, process creation time and HWND. The helper checks owner PID before and after creating the Windows capture item and during frame acquisition. Window sessions never change to display capture. System audio can include other applications. Use Game only or Off where needed. Explicit full-display modes can show any visible window, including an excluded app. |
| Exit | Closing a source releases WGC, joins audio and disk workers and drains and drops the encoder and D3D resources before the replay grace period. The process retains the encoded buffer for 0–120 seconds, default 10. A save can finish. A replacement game ends the wait. A resize ends without a grace interval so a fresh item can bind at the new size. An active manual recording finalizes on source loss. Earlier history is not spliced into a different game. |
| Status | The 136 × 30 logical pixel indicator uses the shared color roles and a translucent card. Default and reset are bottom left in the work area. Drag from any preset. Custom coordinates are normalized and keyed to the captured display. Show replay ready hides only steady readiness. Active microphone, recording, buffering, saving, error and brief clip confirmation remain distinct. The bar retains the existing capture state. A finalized CLIP event still plays the selected save cue subject to mute settings. |
| Game list | Controls and Advanced open the same scrollable Settings panel. Added games, detected games and exclusions have path and eligibility labels. Real entries use application artwork or a game glyph. The shared Settings search, focus, wheel, Tab, Enter and Space paths apply. Refresh uses the existing launcher catalog and current windows. Closing the list drops its artwork and ignores stale worker results. |

## Border investigation

The installed review profile had Hide Windows border off. The installed package declared graphicsCaptureWithoutBorder. Drift and its recovery process were running during inspection. Neither DriftCapture nor OBS was running then. These observations cannot identify a session that already ended.

No persistent monitor-sized pink outline was found in Drift's recording or status drawing code. The earlier recording helper uses Windows Graphics Capture. With borderless mode off, Windows' normal capture indication is the leading explanation. Desktop glass also has a separate WGC path. Its quality starts disabled and that path aborts if it cannot turn the session border off. No desktop overlay was added to paint over a privacy cue.

Controls and Video now expose the request and current session response. The visible host uses [GraphicsCaptureAccess.RequestAccessAsync](https://learn.microsoft.com/en-us/uwp/api/windows.graphics.capture.graphicscaptureaccess.requestaccessasync) for Borderless only on user action. The helper performs a nonprompting capability check and changes [GraphicsCaptureSession.IsBorderRequired](https://learn.microsoft.com/en-us/uwp/api/windows.graphics.capture.graphicscapturesession.isborderrequired) for the active session. A revoked grant, missing package identity, denial or unsupported API keeps Windows in control. Requested means the helper read back its own flag. Windows may still draw a border when another client requires one for the same item. An OBS process alone would not establish that it is capturing the same item.

For an authorized registered-package check, isolate a generated window on a clean test profile. Observe it with Drift and other recorders stopped, with Drift alone using Windows default, with the explicit permission granted, with a second Windows capture client targeting that same item, and after each client stops. Compare the session status and visible result at every step. Repeat with access denied. Do not change global privacy policy. A portable ZIP cannot validate the installed identity's grant.

## Evidence from generated sources

The helper was built offline for Windows x64 with the locked dependency versions. All 14 live-feature Rust tests passed. The checks include border denial, endpoint loss, microphone authorization, mute, gate, format changes, buffer duration, disarm and protection of existing recordings. Lifecycle probes rejected malformed messages, unauthorized audio, invalid source requests and quota overflow. An existing media fixture remained unchanged. No microphone or system audio source was enabled.

During the generated 1080p30 test, Windows process counters sampled private memory and GPU allocations for the child PID. CPU is a short sample as a percentage of one logical processor. These are observations on one machine, not game benchmarks.

| Test | Active CPU | Active private | Save-window CPU | Save-window private | Dedicated GPU before → during wait | Release time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| RAM history | 2.84% | 66.76 MiB | 0.00% | 46.26 MiB | 29.27 → 0 MiB | 51 ms |
| Disk history | 4.25% | 66.65 MiB | 0.00% | 46.91 MiB | 29.27 → 0 MiB | 119 ms |
| Manual recording | 12.75% | 77.18 MiB | No wait | — | 29.27 MiB then process exit | 92 ms |

The RAM and disk cases each saved and decoded a clip during input and another after source end. The generated audio packets and video frames decoded in all five files including the separate manual recording. The RAM case expired automatically after 6.10 seconds using the test-only six-second timeout. The disk case stopped early on command. The manual case exited in 0.14 seconds including finalization. GPU counters were absent for all three PIDs after exit. See [raw samples](../build/live-review/game-exit.json). These runs use the same helper bytes as the review archive.

### Archived binaries

The WGC fixture generated its own opaque animated window on each of two connected displays. It sent its own window handle and owner, disabled the cursor, selected audio Off and sent NO_MIC. There was no desktop capture. An intentionally wrong owner produced ERROR SESSION before a capture session began. The two successful close trials reported BORDER DEFAULT, released the source and entered a four-second save window. The MP4 writes took 44 and 39 ms. Media Foundation decoded all 33 and 32 video frames at 640 × 360, plus the silent AAC streams. Resizing the fixture emitted RESIZED and ENDED 0. See the [window test log](../build/live-review/wgc/events.txt) and [decoder output](../build/live-review/wgc/decode.txt).

The native archive tests passed all six sections, game list navigation and release, duplicate and excluded paths, synthetic automatic activation and transition decisions, user stop, reused PID, retry, Alt+Tab, saving, microphone states, permission revocation, crash recovery, recording and replay. Placement checks covered 45 work area and scale combinations, a simulated drag, out-of-bounds clamping, two independent INI entries and reconnection. The 29 native renders include both palettes and show keyboard focus. The gallery uses synthetic names and placeholder artwork. The generic game glyph covers missing images.

Launcher inventory, 58 widget identities, both dock layouts, configuration migration, the general suite, 100 Start routing cycles and 384 monitor placements passed. The general suite skipped opt-in route modification and reported synthetic OCR unavailable. The extracted host contained all twelve WAV resources and the Capture integration strings. The archive script matched each payload hash after extraction and compared the packaged upstream and dependency notices. No new library was added. See [upstream attribution](../capture/UPSTREAM.md) and [dependency inventory](../capture/notices/DEPENDENCIES.md).

The 15-second [1440p60 generated pattern](../build/live-review/pattern-1440p60.json) on AMD H.264 delivered 900 of 900 scheduled frames. The helper recovered 14 delayed input opportunities. It reported zero skipped or refused frames in this run. The decoder counted 900 recording frames and 301 replay frames with a maximum interval of 16.67 ms. This brief run cannot establish throughput under game load. Separate 720p host-pipe files also decoded, with 66 recording frames and 34 replay frames.

### Disabled host comparison

Two alternating runs per mode compared the previous local review host with the extracted candidate. Private memory is the mean after a one-second settle. Both builds registered zero CPU time at the test counter's resolution during each short idle sample. Startup varied between runs, including a 1,807 ms first prior run. These samples do not establish a startup speed difference or sustained desktop idle CPU. [Raw results](../build/live-review/host-results.csv)

| Hidden review mode | Previous private | Candidate private | Candidate startup range | Settings surface release |
| --- | ---: | ---: | ---: | --- |
| 0 | 94.92 MiB | 95.28 MiB | 416–480 ms | 6 of 6 |
| 5 | 97.55 MiB | 97.44 MiB | 492–756 ms | 6 of 6 |

### Remaining validation

Actual game launch and restart policy was tested with simulated process identities. The separate WGC trials exercised real window creation, closure, resize, relaunch and saving on generated graphics. A commercial game, anti-cheat, exclusive fullscreen, actual hardware microphone input, manual mouse drag, the registered permission prompt and a concurrent OBS session remain untested. No personal media or real audio input was acquired. Exclusive fullscreen can obscure an overlay. Windows display-affinity exclusion is best effort. Run the [personal test sequence](Capture-Review-Guide.md) in an isolated account before considering an upgrade.
