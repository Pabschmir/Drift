# Contributing to Drift

Fork the project on GitHub, clone your fork and make a branch for each change. Open a pull request against Pabschmir/Drift main. Include the Windows version, processor, monitor scaling and steps to reproduce any UI issue. Crop private content from screenshots.

## Build on Windows 11

Drift uses [Rust layout helpers](docs/Rust-layout.md) when the matching Rust target is installed. The C++ fallback supports the same build command. Run `./tools/Check-Layout.ps1` after changes to either implementation.

Run these commands in PowerShell from the repository root. The first build downloads LLVM-MinGW and Microsoft C++/WinRT and WebView2 SDKs. The compiler stays in Drift-build. No Visual Studio installation is required.

```powershell
.\Start-Drift.cmd --build x64
.\Drift-x64.exe --test
```

Use arm64 on an ARM64 PC. The build runs native checks automatically on the host architecture. Check build.log and check.txt locally. The --test flag runs isolated checks even if the desktop app is running. To test the interactive build when a registered preview is installed, use a separate Windows test account.

## Refresh the screenshots

Run `./tools/Refresh-Screenshots.ps1` after building x64, or specify `-Arch arm64` on ARM64. It runs the test in a new build folder, checks all 13 PNGs and updates the gallery images. For a manual refresh, run the x64 test above from the repository root. Check the exit code and read check.txt for skipped hardware checks. Inspect the generated Drift-*.png previews for clipping and personal data. Copy each approved capture to docs/images without the Drift- prefix. For example, Drift-materials.png becomes docs/images/materials.png. Keep drift.png as the app logo.

Update the [gallery](docs/Gallery.md) and [quick guide](Quick-guide.md) when controls change. Label features that are newer than the downloadable release. Keep local logs, installer binaries, settings and signing keys out of commits.

## Widget dependencies

The offline QR tools use [quirc](https://github.com/dlbeer/quirc/tree/92ebeb5430247769c13c7836e6855fd75b75c850) and [Nayuki QR Code generator](https://github.com/nayuki/QR-Code-generator/tree/9a217d443937f60cc56c1458c39a211d7f2d3af5). The emoji picker uses English annotations from [Unicode CLDR 47](https://github.com/unicode-org/cldr/blob/release-47/common/annotations/en.xml). Licenses are bundled in the Windows resources. The hidden test checks QR encoding and decoding, lyrics timestamps and key launcher commands. Set DRIFT_CHECK_SPEED to 1 to opt into a 10 MB Cloudflare speed check during testing.

## Investigate resource spikes

With Drift open, run `./tools/Measure-Drift.ps1 -Seconds 600 -Interval 2`. Add `-ProcessId 1234` to select one Drift process. The CSV in build/health records elapsed time, CPU as a percentage of one logical processor, private memory, handles and threads. No window titles or command text are logged.

For a repeatable check, let Drift settle, open and close the same panels repeatedly, then leave it idle. Compare several cycles on the same build. A higher peak alone does not prove a leak. Look for continuing growth after each idle period. Use an interval of one second to capture shorter spikes.

## Release checks

Run `./tools/Set-Version.ps1` to verify the current version across the build, source and installer. Preview a future change with `./tools/Set-Version.ps1 -Version 0.11.1 -WhatIf`. Omit `-WhatIf` to apply it, then rebuild. Update release links only once the assets exist.

The native checks exercise the resource guard with simulated load. For the optional routing check, set `DRIFT_CHECK_ROUTE=1` in the test environment. It needs two outputs and no existing route for the test app. It temporarily changes the test app route and verifies restoration. Review check.txt for skipped hardware tests.

## Package both architectures

Read the [release checks](docs/Release-0.11.5.md#release-checks) and [Capture build instructions](capture/README.md) first. Use a full build for regression tests. Both installers require the matching Capture helper and notices for each CPU. Build these with the Windows Rust targets and linkers before packaging. Use v followed by the exact ProductVersion for the release tag. Use the numeric package version for Windows only.

```powershell
.\capture\Build.ps1 -Architectures x64,arm64
$env:DRIFT_DISTRIBUTION='1'
$env:DRIFT_RUST='required'
.\source\build.ps1 -Arch both
.\installer\Build-Setup.ps1
```

The installer build includes both architectures and checks fresh installs and upgrades in a temporary folder. Run Drift-Setup.exe /check to repeat the offline packaging checks. Windows notification permission and real taskbar replacement need a separate interactive test.

## Publish an updater-compatible release

Build both executables and Setup first. Run `./installer/Build-MSIX.ps1 -Thumbprint <signing-certificate-thumbprint>` using the Drift publisher certificate. This signs the bundle, the classic installer and the update manifest with hashes of the final files. Any further changes to the installers require generating the manifest again.

Set `DRIFT_CHECK_FEED=1` and `DRIFT_CHECK_NOTES=1` and run the matching full test build with `--test` from the repository root. Check the exit code and fresh reports in build. Distribution builds omit the test harness. These checks exercise the signature, file digests, rejection cases and an isolated WebView2 note migration.

Publish the matching tag (for example `v0.11.3`) with **Drift-Setup.exe**, **build/Drift.msixbundle**, **build/Drift-update.p7m** and **build/Drift-Friends.cer** together. Include SHA256SUMS.txt for manual verification. Installed builds pin the signing certificate digest in source/Updater.h. Plan a signed transition before the current certificate expires or changes. The private key remains on the signing machine.

Keep generated binaries, settings, logs, private URLs and browser data out of commits. Run git diff --cached before submitting. Release binaries belong on GitHub Releases.
