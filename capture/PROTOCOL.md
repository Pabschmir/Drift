# Local control protocol v1

The Drift UI owns preferences, display and process choice, confirmation, notifications, shortcuts and history. One dedicated worker launches one child for a confirmed session. See [CapturePipe.h](../source/CapturePipe.h), [Capture.h](../source/Capture.h), [controller.rs](src/controller.rs) and [config.rs](src/config.rs).

## Authority and lifetime

* Use the exact sibling name `DriftCapture.exe`. A full path goes to CreateProcessW. No shell, command-line data, discovery service, socket, shared settings watcher or persistent secret is involved. STARTUPINFOEX allows just the child's stdin read end, stdout write end and a NUL error handle. Parent endpoints are non-inheritable. The two private, inherited anonymous pipes are the capability. The child inherits the host's security context.
* Messages use UTF-8 with LF termination. The helper limits each input line to 8,192 bytes. The host additionally caps its launch body below 8,192 bytes. Send `DRIFT1 <nonce>` and expect `HELLO <nonce>` before sending any source choice. The nonce is a fresh GUID rendered as 32 hex digits. It correlates a private connection and is never stored. It is not a signature or a password.
* For DISPLAY and AUDIO, the two pipe servers must have one PID. The process behind an opened handle must resolve to the helper's sibling `Drift.exe`. Wait on that handle until exit. Only the independently confirmed microphone choice can set the MIC grant. The no-media `PROBE <nonce>` request uses the same host identity check and replies `DONE PROBE` on success. It exits before starting Media Foundation. [PipeTest.cpp](PipeTest.cpp) uses a console stub in its own temporary directory.
* The trust boundary is a controlled installation directory and the inherited local handles. A local attacker who can replace either executable or impersonate a sibling in a writable installation is outside this guarantee. Verify both signed artifacts and installation ACLs before distribution. A child nonce echo alone cannot authenticate its publisher.
* A command queue holds twelve host commands and eight helper commands. Overflow, bad framing or unknown input stops the session. Pipe EOF requests a drain. Loss of the authenticated host terminates the helper immediately and may leave a partial file. The shell never waits for encoding, media writes, driver cleanup or an IPC reply. Only an active worker checks replies at 50 ms intervals. Startup has a 15 s deadline, replies renew a 12 s deadline, and explicit stop allows 10 s to finalize. On an unresponsive child the worker closes only its own child using the retained process handle.
* Drift discards late replies from older sessions. Failure clears the session and leaves the shell running. Manual sessions need another explicit start. Closing the flyout cancels a pending consent prompt. An already confirmed session continues until stopped, disabled, disconnected, limited or failed. Drift shutdown requests stop and the process monitor enforces parent lifetime. An eligible game under a remembered grant can retry after 15 seconds on error. Stop all suppresses the stopped process instance. A changed creation time counts as a restart.

## Configuration

After HELLO send exactly 22 tab-separated fields on one line. Booleans are 0 or 1. Numeric values are decimal.

| Field, starting at 0 | Meaning |
| --- | --- |
| 0, 1 | START and DISPLAY, AUDIO or PATTERN |
| 2 | Physical HMONITOR value as an unsigned integer, zero for PATTERN and AUDIO |
| 3, 4 | Even video width 64–8192 and height 64–4320 |
| 5, 6, 7 | Integer FPS 15–120, vendor auto/amd/intel/nvidia, video target 2–120 Mbit/s |
| 8, 9 | Replay history 1–300 s and disk flag |
| 10, 11 | Start in continuous recording mode and include cursor |
| 12, 13 | Audio 0 off, 1 render endpoint, 2 process tree. Nonzero PID only with 2 |
| 14, 15 | Microphone requested and separate tracks requested. Tracks require the microphone grant |
| 16, 17 | Computer and microphone levels 0–150 percent |
| 18, 19 | Folder quota 1–2048 GiB and local absolute output directory |
| 20, 21 | PATTERN run length and scheduled save time in seconds. Both must be zero for DISPLAY and AUDIO |

Then send `OUTPUT <id>` and `MIC <id>`. The space is required even for an empty ID. An empty ID means the default endpoint only for an enabled audio source. Game audio always targets the chosen process tree. A lost endpoint inserts silence and retries the selected endpoint once a second. Access denial suspends retries until a new explicit action. A process failure never widens to system sound. PATTERN requires monitor, audio mode, PID and microphone to be zero and uses a generated tone. It bypasses the host check only for device-free operation.

For DISPLAY and AUDIO, send `GROUP <name>` with the space and either an empty name or an ASCII App- prefixed folder component of up to 80 bytes. Then send `OPTIONS <hwnd> <pid> <borderless> <gate> <preview> <grace>` before `CONSENT <nonce> MIC` or `CONSENT <nonce> NO_MIC` matching field 14. An older DISPLAY request with no OPTIONS retains the original display defaults.

* A nonzero window handle and owner PID must occur together. They select one WGC window with no display fallback. Grace is 0–120 s and only valid for a window. A closed or resized source stops input. During grace only a buffered replay can still be saved. Resize or an ongoing manual recording ends without a grace period. For process audio the PID must equal the selected window owner.
* Borderless is a Windows permission-dependent request, 0 or 1. Gate is 0 for bypass or a positive magnitude up to 60 for a negative threshold in dBFS.
* Preview is 0 for video, 1 for up to 30 s of metering, 2 for a microphone-only three-second test followed by local playback. AUDIO uses zero monitor and an unused absolute placeholder directory, skips Media Foundation, storage and video, and accepts only MIX or STOP. No preview data goes to disk.
* Device, video, track layout, buffer and storage changes apply on the next start. The host stores portable choices independently of Windows Credential Manager authorizations. Manual sessions confirm the source. A remembered automatic session must still match the display or game rule, audio and storage scope. A remembered microphone grant must match its own input.

## Commands and observations

| Input | Result |
| --- | --- |
| SAVE | One snapshot of a nonempty ring. A concurrent snapshot returns BUSY. A pending request can wait for a keyframe |
| RECORD / END | Attach or close the bounded (96 event) continuous writer. When both modes are off the session closes |
| REPLAY / NO_REPLAY | Enable history at the next keyframe or discard its references immediately. Any snapshot in progress may finish |
| MUTE / UNMUTE | Effective only within a microphone-authorized session. Muting closes the input |
| ALLOW_MIC / REVOKE_MIC | Add the session's specified input after an explicit user grant, or close it and clear the grant without closing the writer. A new track cannot be added to an open MP4 |
| MIX pc mic gate | Update gain percentages and gate, coalescing consecutive changes |
| METERS / QUIET | Start or stop peak reports during an active session |
| SOURCE_END | Window or generated fixture only. Release video, join audio, drain and release hardware, then accept SAVE, NO_REPLAY or STOP during the remaining grace interval |
| BORDERLESS 0 / 1 | Live video only. Restore the Windows default or request borderless mode after verifying the helper capability. The visible host owns the OS prompt |
| STOP | End input, release the capture pool, join workers, drain the hardware transform, close the recording and finish pending writes |

Output is one event per line. ENCODER supplies the hardware MFT label. USED gives the preflight folder byte count. READY confirms a coded keyframe and format. RECORDING, FINALIZING, SAVING, WRITTEN, RING 0/1 and MIC 0/1 drive the UI. `CLIP<TAB>path` is emitted after successful finalization and publication. SAVE_MS covers snapshot through publication. LIMIT signals a folder check or quota stop. ERROR or an unexpected exit is a failure. NOT_READY and BUSY do not publish files.

```text
MIC 1|0|OFF|DENIED|LOST
OUTPUT 1|DENIED|LOST
LEVEL pc_dBFS mic_dBFS pc_clip mic_clip
PLAYBACK
BORDER DEFAULT|REQUESTED|DENIED|UNAVAILABLE
RESIZED
RATE encoded_fps_in_tenths
ENDED grace_seconds
TAIL remaining_seconds
SPAN buffered_video_ms
STAT elapsed_ms memory_payload_bytes disk_payload_bytes ring_frames skipped refused ring_write_bytes
BACKPRESSURE demand_late pool_full recovered
DONE elapsed_frame_slots encoded_frames skipped refused p95_tick_gap_100ns encoded_video_bytes ring_write_bytes
```

BORDER REQUESTED means only that the helper has access and its own session flag reads false. Other capture clients or Windows may still require the border. RESIZED precedes ENDED 0 when the source size changes. The host rechecks eligibility and creates a new session. ENDED follows hardware release and precedes the optional TAIL countdown. The PATTERN-only SOURCE_END test uses a fixed six-second window.

BACKPRESSURE reports frames refused for missing input demand, frames refused for lack of a free texture, and frames rescued by a bounded retry after acquisition (at most three 1 ms waits, limited to a quarter-frame with 2 ms reserved). It precedes DONE on normal shutdown. STAT runs about once per second while active. The UI separately checks for buffered frames before offering Save. DONE with a zero process exit completes the handshake. A process exit without DONE is an interrupted session. Avoid parsing stderr or treating partial file names as a saved clip.

In the 0.11.5 pair, SPAN precedes STAT. It measures the difference between the last and first video presentation timestamps in the retained keyframe-aligned buffer. It resets to zero on disarm. A single frame has zero span. The flyout rounds down to seconds and shows “<1 s” for short nonempty buffers. Encoding gaps and the final frame duration can make a saved file differ from this indication.

The helper can qualify ERROR with FOLDER, QUOTA, BUDGET, SOURCE, ENCODER or SESSION. These codes map to local recovery suggestions. No device ID, folder path or raw driver diagnostic is required for that mapping. A saved sign-in grant applies only to the confirmed display. A legacy sign-in prompt still needs manual approval.
