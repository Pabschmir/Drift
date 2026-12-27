# Contributing to Drift

Fork the project on GitHub, clone your fork and make a branch for each change. Open a pull request against Pabschmir/Drift main. Include the Windows version, processor, monitor scaling and steps to reproduce any UI issue. Crop private content from screenshots.

## Build on Windows 11

Run these commands in PowerShell from the repository root. The first build downloads LLVM-MinGW and Microsoft C++/WinRT and WebView2 SDKs. The compiler stays in Drift-build. No Visual Studio installation is required.

```powershell
.\Start-Drift.cmd --build x64
.\Drift-x64.exe --test
```

Use arm64 on an ARM64 PC. The build runs native checks automatically on the host architecture. Check build.log and check.txt locally. The --test flag runs isolated checks even if the desktop app is running. To test the interactive build when a registered preview is installed, use a separate Windows test account.

## Package both architectures

```powershell
.\source\build.ps1 -Arch both
.\installer\Build-Setup.ps1
```

The installer build includes both architectures and checks fresh installs and upgrades in a temporary folder. Run Drift-Setup.exe /check to repeat the offline packaging checks. Windows notification permission and real taskbar replacement need a separate interactive test.

Keep generated binaries, settings, logs, private URLs and browser data out of commits. Run git diff --cached before submitting. Release binaries belong on GitHub Releases.
