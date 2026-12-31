# Install Drift on Windows 11

**Upgrading?** Save a private copy of your data and previous installer first. Older installers are no longer public. Read the [rollback instructions](docs/Release-0.11.0.md#roll-back) before removing an existing copy.

[Drift 0.11.0](https://github.com/Pabschmir/Drift/releases/tag/v0.11.0) supports x64 and ARM64. Each installer includes both builds. Choose one method per PC. If you already have Drift, jump to [updating](#update-drift).

## Classic installer

1. Download [Drift-Setup.exe](https://github.com/Pabschmir/Drift/releases/download/v0.11.0/Drift-Setup.exe). [Check the file](#check-a-download) before opening it.
2. Run the installer under your Windows account. When it finishes, open **Drift** from Windows Start.
3. [Set up your desktop](#first-launch). Windows may restrict notification registration for classic installs. If syncing other apps’ alerts is important, consider the MSIX option before installing.

## MSIX with notification support

Download [Drift.msixbundle](https://github.com/Pabschmir/Drift/releases/download/v0.11.0/Drift.msixbundle) and [Drift-Friends.cer](https://github.com/Pabschmir/Drift/releases/download/v0.11.0/Drift-Friends.cer). [Check both downloads](#check-a-download).

> [!IMPORTANT]
> This package is self-signed. Trusting its certificate affects every account on this PC and requires administrator access. Confirm the certificate file’s SHA-256 with the developer through a separate trusted channel. Stop if you cannot verify it. On a managed PC, ask your administrator.

1. If the same certificate is already trusted, skip to step 3. Otherwise open **Drift-Friends.cer → Install Certificate → Local Machine**.
2. Select **Place all certificates in the following store → Browse → Trusted People**. Confirm the store and finish. Never put this certificate in **Trusted Root Certification Authorities**.
3. Open **Drift.msixbundle** in App Installer and select **Install**. Open **Drift** from Windows Start.
4. To bring alerts into Drift, open **Settings → Notifications → Set up access**. Approve the Windows prompt only if you want Drift to read other apps’ notifications. You can revoke access in Windows privacy settings.

See [Microsoft’s MSIX signing guide](https://learn.microsoft.com/windows/msix/package/sign-msix-package-guide) for details on self-signed packages.

## Check a download

Open PowerShell in your download folder. Run the line for each file you downloaded.

```powershell
Get-FileHash .\Drift-Setup.exe -Algorithm SHA256
Get-FileHash .\Drift.msixbundle -Algorithm SHA256
Get-FileHash .\Drift-Friends.cer -Algorithm SHA256
```

Compare the full hash for each filename with [SHA256SUMS.txt](https://github.com/Pabschmir/Drift/releases/download/v0.11.0/SHA256SUMS.txt). Stop if any value differs. Matching the release list checks file integrity. Verify the certificate independently before trusting it.

## First launch

For a capture-free desktop, open **Settings → Appearance** and choose **Native · no capture**. If you upgrade with Balanced or Full enabled, check this setting after installation.

Choose a look, launcher layout and motion style in **Set up Drift**. Press Enter to continue, Backspace to go back or Esc to skip. Reopen the wizard under **Settings → General**.

Keep the Windows taskbar visible while you try Drift. Open Drift Start and type `>help`. Use **Ctrl+F** in Settings to find **Launch at sign-in** or **Replace Windows taskbar**. Taskbar replacement affects every monitor. Quit with **Ctrl+Alt+Shift+D** to restore the Windows taskbar.

[Explore the controls](docs/Gallery.md) · [Learn the commands](Quick-guide.md)

## Update Drift

- **Installed 0.9.10 or later** — Choose **Settings → Updates → Check for updates** and confirm. Drift handles the signed update file automatically. Leave `Drift-update.p7m` unopened.
- **Installed 0.9.9 or earlier** — Back up settings and notes, then run the matching installer over the existing version. Choose **Update** in App Installer for MSIX.
- **Portable copy** — Update manually. Disable its sign-in option and quit before moving to an installed copy. See [migration and removal](README.md#maintenance).
- **Changing installer types** — Back up notes and preferences, quit Drift and uninstall the previous copy before installing the other type.

## Troubleshooting and removal

| Symptom | What to check |
| --- | --- |
| Windows reports an untrusted publisher for the bundle | Verify the certificate and the Local Machine → Trusted People store. Check that both files came from the same release. |
| No alerts appear | Check Windows notification access and retry **Notifications → Set up access**. Sync is experimental. |
| The Windows taskbar disappeared | Turn off **Replace Windows taskbar** or quit Drift with **Ctrl+Alt+Shift+D**. |
| The app looks different from the gallery | The gallery follows the main branch. [Release screenshots](https://github.com/Pabschmir/Drift/tree/v0.11.0/docs/images) show the packaged version. |

Back up your notes and settings, then open **Windows Settings → Apps → Installed apps → Drift → Uninstall**. If you added the certificate and no longer need it, open `certlm.msc` and find **Trusted People → Certificates**. For 0.11.0, remove only the Drift entry with thumbprint `B303BC50DA5401CA44FA2F163B3379FC9E726832`. Future MSIX installs using that certificate will require trust again.
