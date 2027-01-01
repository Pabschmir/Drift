# Local control protocol v1

The Drift UI owns preferences, display and process choice, confirmation, notifications, shortcuts and history. One dedicated worker launches one child for a confirmed session. See [CapturePipe.h](../source/CapturePipe.h), [Capture.h](../source/Capture.h), [controller.rs](src/controller.rs) and [config.rs](src/config.rs).

## Authority and lifetime

* Use the exact sibling name `DriftCapture.exe`. A full path goes to CreateProcessW. No shell, command-line data, discovery service, socket, shared settings watcher or persistent secret is involved. STARTUPINFOEX allows just the child's stdin read end, stdout write end and a NUL error handle. Parent endpoints are non-inheritable. The two private, inherited anonymous pipes are the capability. The child inherits the host's security context.
* Messages use UTF-8 with LF termination. The helper limits each input line to 8,192 bytes. The host additionally caps its launch body below 8,192 bytes. Send `DRIFT1 <nonce>` and expect `HELLO <nonce>` before sending any source choice. The nonce is a fresh GUID rendered as 32 hex digits. It correlates a private connection and is never stored. It is not a signature or a password.
* For DISPLAY, the two pipe servers must have one PID. The process behind an opened handle must resolve to the helper's sibling `Drift.exe`. Wait on that handle until exit. Only the independently confirmed microphone choice can set the MIC grant. The no-media `PROBE <nonce>` request uses the same host identity check and replies `DONE PROBE` on success. It exits before starting Media Foundation. [PipeTest.cpp](PipeTest.cpp) uses a console stub in its own temporary directory.
* The trust boundary is a controlled installation directory and the inherited local handles. A local attacker who can replace either executable or impersonate a sibling in a writable installation is outside this guarantee. Verify both signed artifacts and installation ACLs before distribution. A child nonce echo alone cannot authenticate its publisher.
* A command queue holds six host commands and eight helper commands. Overflow, bad framing or unknown input stops the session. Pipe EOF requests a drain. Loss of the authenticated host terminates the helper immediately and may leave a partial file. The shell never waits for encoding, media writes, driver cleanup or an IPC reply. Only an active worker checks replies at 50 ms intervals. Startup has a 15 s deadline, replies renew a 12 s deadline, and explicit stop allows 10 s to finalize. On an unresponsive child the worker closes only its own child using the retained process handle.
* Drift discards late replies from older sessions. Failure clears the session, leaves the shell running and requires another explicit start. Closing the flyout cancels a pending consent prompt. An already confirmed session continues until stopped, disabled, disconnected, limited or failed. Drift shutdown requests stop and the process monitor enforces parent lifetime. No auto-restart.

## Configuration

After HELLO send exactly 22 tab-separated fields on one line. Booleans are 0 or 1. Numeric values are decimal.

| Field, starting at 0 | Meaning |
| --- | --- |
| 0, 1 | START and either DISPLAY or PATTERN |
| 2 | Physical HMONITOR value as an unsigned integer, zero only for PATTERN |
| 3, 4 | Even video width 64–8192 and height 64–4320 |
| 5, 6, 7 | FPS 30 or 60, vendor auto/amd/intel/nvidia, video target 2–80 Mbit/s |
| 8, 9 | Replay history 1–300 s and disk flag |
| 10, 11 | Start in continuous recording mode and include cursor |
| 12, 13 | Audio 0 off, 1 render endpoint, 2 process tree. Nonzero PID only with 2 |
| 14, 15 | Microphone requested and separate tracks requested. Tracks require the microphone grant |
| 16, 17 | Computer and microphone levels 0–150 percent |
| 18, 19 | Folder quota 1–2048 GiB and local absolute output directory |
| 20, 21 | PATTERN run length and scheduled save time in seconds. Both must be zero for DISPLAY |

Then send `OUTPUT <id>` and `MIC <id>`. The space is required even for an empty ID. An empty ID means the default endpoint only for an enabled audio source. Game audio always targets the chosen process tree. A failed selected device or process must end the session. PATTERN requires monitor, audio mode, PID and microphone to be zero and uses a generated tone. It bypasses the host check only for device-free operation.

For DISPLAY only, send `GROUP <name>` with the space and either an empty name or an ASCII App- prefixed folder component of up to 80 bytes. Then send `CONSENT <nonce> MIC` or `CONSENT <nonce> NO_MIC` matching field 14. There is no command to widen a session's capture scope. Device, source, bitrate, layout, buffer size or storage changes take effect on the next start.

## Commands and observations

| Input | Result |
| --- | --- |
| SAVE | One snapshot of a nonempty ring. A concurrent snapshot returns BUSY. A pending request can wait for a keyframe |
| RECORD / END | Attach or close the bounded (96 event) continuous writer. When both modes are off the session closes |
| REPLAY / NO_REPLAY | Enable history at the next keyframe or discard its references immediately. Any snapshot in progress may finish |
| MUTE / UNMUTE | Effective only within a microphone-authorized session. A grant cannot be added later |
| STOP | End input, release the capture pool, join workers, drain the hardware transform, close the recording and finish pending writes |

Output is one event per line. ENCODER supplies the hardware MFT label. USED gives the preflight folder byte count. READY confirms a coded keyframe and format. RECORDING, FINALIZING, SAVING, WRITTEN, RING 0/1 and MIC 0/1 drive the UI. `CLIP<TAB>path` is emitted after successful finalization and publication. SAVE_MS covers snapshot through publication. LIMIT signals a folder check or quota stop. ERROR or an unexpected exit is a failure. NOT_READY and BUSY do not publish files.

```text
SPAN buffered_video_ms
STAT elapsed_ms memory_payload_bytes disk_payload_bytes ring_frames skipped refused ring_write_bytes
BACKPRESSURE demand_late pool_full recovered
DONE elapsed_frame_slots encoded_frames skipped refused p95_tick_gap_100ns encoded_video_bytes ring_write_bytes
```

BACKPRESSURE reports frames refused for missing input demand, frames refused for lack of a free texture, and frames rescued by one extra nonblocking poll after acquisition. It precedes DONE on normal shutdown. STAT runs about once per second while active. The UI separately checks for buffered frames before offering Save. DONE with a zero process exit completes the handshake. A process exit without DONE is an interrupted session. Avoid parsing stderr or treating partial file names as a saved clip.

In the 0.11.5 pair, SPAN precedes STAT. It measures the difference between the last and first video presentation timestamps in the retained keyframe-aligned buffer. It resets to zero on disarm. A single frame has zero span. The flyout rounds down to seconds and shows “<1 s” for short nonempty buffers. Encoding gaps and the final frame duration can make a saved file differ from this indication.

The helper can qualify ERROR with FOLDER, QUOTA, BUDGET, SOURCE, ENCODER or SESSION. These codes map to local recovery suggestions. No device ID, folder path or raw driver diagnostic is required for that mapping. A fresh start always goes through confirmation, including at sign-in.
