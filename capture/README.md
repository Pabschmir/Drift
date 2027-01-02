# Drift Capture helper

The native Windows host is in ../source. Capture.h owns Settings and session state, CapturePanel.h draws the flyout and CapturePipe.h owns the worker's private child and pipe handles. DriftCapture.exe is an optional sibling of Drift.exe. Running the helper alone cannot opt a user into capture. See [the protocol](PROTOCOL.md), [Crust provenance](UPSTREAM.md) and [licenses](notices/DEPENDENCIES.md).

## Refinement review

See [the latest game replay and border review](../docs/Capture-Live-Review.md) and [prior measurements](../docs/Capture-Refinement.md). The matched pair adds source-specific automatic replay, opt-in audio checks and live input commands. The defaults are manual activation and no microphone. The helper has no desktop fallback for a window. Pair the binaries from this build whenever testing changes to the protocol.

## Rebuild from the repository root

Use PowerShell 7, the existing Drift compiler toolchain and Rust with the matching targets. The helper has its own locked cargo package. The ordinary standalone host build can run without a helper. Both installer payloads require the helper and notices from build/capture. Leave the shipping names intact. The authenticated launch contract checks the parent path ending in Drift.exe.

```powershell
cargo fmt --manifest-path capture/Cargo.toml --check
cargo test --manifest-path capture/Cargo.toml --offline --locked --features live
./capture/Build.ps1 -Offline -Architectures x64
./tools/Build-Review.ps1 -Mode candidate -Toolchain ./Drift-build
./tools/Check-Integration.ps1 build/review-0115/candidate/Drift.exe
./tools/Check-Launch.ps1 -Toolchain ./Drift-build
./tools/Test-Review.ps1
```

Build.ps1 uses the MSVC Rust targets by default. With aarch64-pc-windows-gnullvm installed, pass -ArmClang pointing at the LLVM-MinGW aarch64-w64-mingw32-clang.exe to build the ARM64 helper on the x64 review machine. Build-Review.ps1 -Mode arm64 uses the ARM64 Rust MSVC layout object and omits the host test code. Run the installer self-test using a separate -Work and -Output below build. Check-ReviewUpgrade.ps1 expects the prior 0.11.4 candidate in build/start-monitor/candidate and setup/ReviewSetup.exe in build/review-0115. No installer registration is required.

The optional host tests -Cases credential and -Cases chimes read local credential availability and play short sounds at low app volume. Neither is part of the default run. Pack-Review.ps1 produces one x64 personal archive, verifies hashes after extraction and refuses to overwrite an existing one. Use Test-Review.ps1 -Unpacked to check the extracted binaries.

## Synthetic media checks

From an empty scratch directory run the Python programs in capture/tests using an absolute path to the script and the following arguments.

| Program | Arguments after the script |
| --- | --- |
| lifecycle.py | DriftCapture.exe |
| game_exit.py | DriftCapture.exe and DecodePattern.exe. Checks memory and disk buffers, post-exit save, expiry, restart, manual finalization and GPU/process counters |
| verify_pattern.py | DriftCapture.exe, DecodePattern.exe, either 1080p30 or 1440p60, and an optional run time of 10–60 seconds |
| bench.py | DriftCapture.exe, ffmpeg.exe, ffprobe.exe and optionally a separately built control helper |
| repeat.py, soak.py | DriftCapture.exe, ffmpeg.exe, ffprobe.exe |
| stress.py | DriftCapture.exe, ffmpeg.exe, ffprobe.exe and either 1080p30 or 1440p60 |

Use separate PowerShell arguments and absolute executable paths. The decoder is only a test dependency. These programs send PATTERN with computer audio and microphone requests disabled. The generator provides the test tone. The 60-second tests fully decode the recording and replay, so allow extra time after the encoder exits. The old desktop, audio and mic tests from the upstream application are excluded. Do not use personal media to reproduce the synthetic runs.

To use the Windows SDK decoder, run these commands from the repository root in an x64 Developer PowerShell after unpacking the review archive through Pack-Review.ps1. The test writes a JSON summary in the build directory. It checks both streams of both files using Media Foundation without playing them. Compare the scheduled and encoded counts in DONE separately. Successful decoding alone does not establish the requested frame rate.

```powershell
Push-Location build/review-0115
try {
    cl /std:c++20 /EHsc /O2 ../../capture/tests/DecodePattern.cpp ole32.lib mfplat.lib mfreadwrite.lib mfuuid.lib
    if ($LASTEXITCODE) { throw "Decoder build failed" }
    python -B ../../capture/tests/verify_pattern.py verified/DriftCapture.exe DecodePattern.exe 1080p30 12
    if ($LASTEXITCODE) { throw "1080p check failed" }
    python -B ../../capture/tests/verify_pattern.py verified/DriftCapture.exe DecodePattern.exe 1440p60 60
    if ($LASTEXITCODE) { throw "1440p check failed" }
} finally { Pop-Location }
```

The reviewer should retain generated measurements, never user content or installer credentials. A successful synthetic run does not validate WGC display access, microphone permission, a real game, runtime registration or driver behavior on other adapters.

## Generated window lifecycle

Run the following only in an interactive test session. It creates a temporary test host named Drift.exe inside a fresh fixture directory. The host draws its own nonactivating animation and asks the paired helper to capture only that window. It never requests a display item, cursor, system audio, microphone or border exemption. It exercises a mismatched owner, closing the generated source, resizing it and restarting on the last connected display. A one-display system runs both successful trials on that display. Use a new output directory for each run.

```powershell
./capture/tests/Test-WindowReplay.ps1 -Toolchain ./Drift-build -Helper build/live-review/verified/DriftCapture.exe -Decoder build/bench/DecodePattern.exe
```
