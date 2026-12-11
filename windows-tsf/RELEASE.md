# Windows installer and release checks

## Build the release assets

From the repository root, with Visual Studio Build Tools and Inno Setup 6.4.3 or a later 6.x compiler installed, run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\build_windows.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\build_windows_installer.ps1 -Compiler "C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
```

Use your actual `ISCC.exe` path or omit `-Compiler` if it is on PATH. The second command checks both DLL hashes, versions and PE architectures before compiling setup. The end user only needs the setup executable.

Attach the following files from `dist/release` to the GitHub release. Build outputs and local proposal files are excluded by `.gitignore`.

- `AhhEthiopicKeyboard-Setup-0.3.0-x64.exe`
- `SHA256SUMS.txt`

Setup and the DLLs are unsigned. Windows may show an unknown publisher or a SmartScreen prompt. If you sign a release, sign the DLLs before packaging, update the native manifest, and calculate the release checksum after signing the setup executable.

## Verification status

| Check | Status |
|---|---|
| Native x64 and x86 builds on Windows build 26300 | Passed all four CTest checks per architecture |
| Standalone Setup compilation | Passed with Inno Setup 6.4.3 |
| Installer file deployment and removal on build 26300 | Both DLL hashes matched and uninstall removed both files in an isolated packaging test with COM registration disabled |
| Windows 10 22H2 x64, build 19045 | Installed-profile and editor acceptance pending |
| Setup installation and removal on a clean Windows desktop | Pending |

## Installed-profile acceptance

On a clean x64 Windows 10 22H2 machine or VM, use `winver` to record the OS build. Repeat the checks on Windows 11 x64. Use the exact setup executable and checksum intended for the release.

1. Install with Setup and add Amharic (Ethiopia) if it is missing. Confirm that **Ahh Ethiopic Keyboard** is available via **Win+Space** after reopening the editor or signing back in.
2. In Notepad, confirm `quanqua` produces `ቋንቋ`, `meTac.` produces `መጣች።`, backtick followed by `2018` produces `፳፻፲፰`, Backslash produces `፠`, and Shift+Backslash produces `፨`. Check Backspace, Left and Delete with `be`.
3. Repeat the checks in a 32-bit desktop application if available. Record the results for Word and Google Docs separately when testing [editor behavior](MANUAL_TESTS.md).
4. Switch to a different keyboard and close editors. Uninstall Ahh from **Apps & features** on Windows 10 or **Installed apps** on Windows 11. Confirm that the Ahh entry disappears after signing out and back in, and that the built-in input method remains available. Reinstall the same executable and confirm that Ahh activates again.

For migration from the PowerShell development build, run its [uninstaller](package/README.md) first. The setup wizard detects a script-based installation and gives the removal command.
