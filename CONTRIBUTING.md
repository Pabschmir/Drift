# Contributing to Drift

Fork the project on GitHub, clone your fork and make a branch for each change. Open a pull request against Pabschmir/Drift main. Include the Windows version, processor, monitor scaling and steps to reproduce any UI issue. Crop private content from screenshots.

## Build on Windows 11

Run these commands in PowerShell from the repository root. The first build downloads LLVM-MinGW and Microsoft C++/WinRT and WebView2 SDKs. The compiler stays in Drift-build. No Visual Studio installation is required.

```powershell
.\Start-Drift.cmd --build x64
.\Drift-x64.exe --test
```

Use arm64 on an ARM64 PC. The build runs native checks automatically on the host architecture. Check build.log and check.txt locally. The --test flag runs isolated checks even if the desktop app is running. To test the interactive build when a registered preview is installed, use a separate Windows test account.

## Refresh the screenshots

Run the x64 test above from the repository root. Check the exit code and read check.txt for skipped hardware checks. Inspect the generated Drift-*.png previews for clipping and personal data. Copy each approved capture to docs/images without the Drift- prefix. For example, Drift-materials.png becomes docs/images/materials.png. Keep drift.png as the app logo.

Update the [gallery](docs/Gallery.md) and [quick guide](Quick-guide.md) when controls change. Label features that are newer than the downloadable release. Keep local logs, installer binaries, settings and signing keys out of commits.

## Widget dependencies

The offline QR tools use [quirc](https://github.com/dlbeer/quirc/tree/92ebeb5430247769c13c7836e6855fd75b75c850) and [Nayuki QR Code generator](https://github.com/nayuki/QR-Code-generator/tree/9a217d443937f60cc56c1458c39a211d7f2d3af5). The emoji picker uses English annotations from [Unicode CLDR 47](https://github.com/unicode-org/cldr/blob/release-47/common/annotations/en.xml). Licenses are bundled in the Windows resources. The hidden test checks QR encoding and decoding, lyrics timestamps and key launcher commands. Set DRIFT_CHECK_SPEED to 1 to opt into a 10 MB Cloudflare speed check during testing.

## Package both architectures

```powershell
.\source\build.ps1 -Arch both
.\installer\Build-Setup.ps1
```

The installer build includes both architectures and checks fresh installs and upgrades in a temporary folder. Run Drift-Setup.exe /check to repeat the offline packaging checks. Windows notification permission and real taskbar replacement need a separate interactive test.

## Publish an updater-compatible release

Build both executables and Setup first. Run `./installer/Build-MSIX.ps1 -Thumbprint <signing-certificate-thumbprint>` using the Drift publisher certificate. This signs the bundle, the classic installer and the update manifest with hashes of the final files. Any further changes to the installers require generating the manifest again.

Set `DRIFT_CHECK_FEED=1` and `DRIFT_CHECK_NOTES=1` and run the matching Drift executable with `--test` from the repository root. Check the exit code and the reports in build. These checks exercise the signature, file digests, rejection cases and an isolated WebView2 note migration.

Publish the matching tag (for example `v0.9.11`) with **Drift-Setup.exe**, **build/Drift.msixbundle**, **build/Drift-update.p7m** and **build/Drift-Friends.cer** together. Include SHA256SUMS.txt for manual verification. Installed builds pin the signing certificate digest in source/Updater.h. Plan a signed transition before the current certificate expires or changes. The private key remains on the signing machine.

Keep generated binaries, settings, logs, private URLs and browser data out of commits. Run git diff --cached before submitting. Release binaries belong on GitHub Releases.
