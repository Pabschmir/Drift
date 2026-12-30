# Rust layout core

Drift 0.10.3 links a dependency-free Rust object. The C++ UI owns Windows resources, Unicode page names, configuration files and snapshots. [LayoutCore.h](../source/LayoutCore.h) declares the C ABI and provides the fallback. Both sides pass scalar values or fixed-size records by value. No pointers, callbacks or allocator cross this interface.

- drift_grid receives 32 words in one call. Each packs width and height into the low bytes, priority into bits 16–17 and a one-based cell starting at bit 20. Zero means unused. Locked controls reserve space first, then the selected control, then peers in page order. The search wraps within 512 start positions. Output keeps the original array order.
- drift_module normalizes sizes and packs type, width, height, cell and flags into 8, 4, 4, 9 and 2 bits respectively. The versioned Board envelope stores each stable ID alongside this word inside its page. Reject duplicate IDs, oversized counts and invalid page indices before replacing an active layout.
- drift_history advances a 33-slot snapshot ring. It returns the slot and both depths, one byte each. A new edit after undo discards the redo branch. One complete drag creates one checkpoint.
- drift_step integrates a critically damped spring with elapsed time, retaining velocity on retargeting. It takes an exponential decay factor from the host math library and returns position and velocity.
- drift_settings_hit and drift_place_tile preserve the original settings and legacy layout contracts.

The Rust module uses core only. It has no crates to download, runtime DLL, allocator, file access or callbacks. The final program can run on a machine without Rust.

## Build

The normal build selects Rust when rustc and the matching Windows target are present. Install the targets with rustup if needed. To require Rust in a release build, run the following in PowerShell from the checkout.

```powershell
rustup target add x86_64-pc-windows-msvc aarch64-pc-windows-msvc
$env:DRIFT_RUST = 'required'
./source/build.ps1 -Arch both
./tools/Check-Layout.ps1
```

The script links the COFF object into the existing LLVM-MinGW executable. A failed Rust compilation fails the build. The default fallback applies only when rustc or the target library is missing. Set DRIFT_RUST to off for an explicit C++ build. Remove the environment variable for automatic detection. The first line of check.txt identifies the selected backend for the host executable.

## Verification

Check-Layout.ps1 uses Drift's local LLVM installation after the first build. It links both implementations into a single host test and compares their outputs at seven window widths, in both column modes, plus row wrapping, mixed heights, all supported spans and invalid divisors. A second sweep compares 10,000 randomized batches including packing, history and spring results and checks the grid for overlap. The timing loop solves 30,000 dense pages per backend. The host run matched 13,739,712 cases. The hidden Drift tests separately exercise Settings navigation, pinned rows, gallery mode, resize and saved order.

Keep Windows resources and ownership in C++. Changes to the ABI need checks for each architecture before removing the fallback.
