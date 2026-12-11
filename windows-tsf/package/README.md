# Ahh Ethiopic Keyboard for Windows (development build)

This package contains native x64 and x86 TSF keyboard DLLs with the shared Ethiopic v1 keymap embedded. It targets desktop applications on 64-bit Windows 10 and Windows 11. The DLLs are an unsigned development build.

## Install

Open **64-bit PowerShell as administrator**, change to this package directory, then run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1
```

The installer verifies the DLL hashes, copies them to `C:\Program Files\Ahh Keyboard`, and registers both architectures. It does not replace your default keyboard or force a language switch. Keep your existing keyboard available.

Add Amharic (Ethiopia) in Windows language settings, then select **Ahh Ethiopic Keyboard** with **Win+Space**. Keep that keyboard active when typing across languages. Reopen the application you want to type into. Sign out and sign back in if the input list needs to refresh.

## Try it

- With Caps OFF, `quanqua` produces `ቋንቋ`.
- In the same document, with Caps OFF, `kemey aaleKa???` produces `ከመይ ኣለኻ፧`. Use physical Shift for uppercase `K`.
- With Caps ON, `mi` produces the older Sebat Bet Gurage letter `ᎁ`. With Caps OFF, `gEz` produces `ግዕዝ`.
- `be` produces `በ`. Backspace removes it completely. A subsequent `e` produces `እ`.
- Caps ON selects the extended layer. Physical Shift controls uppercase triggers independently.
- Use a US QWERTY base keyboard. Ctrl, Alt, AltGr and Windows shortcuts are passed through to the application.
- The language bar label shows **Core** or **Caps / Extended** where the application displays TSF language bar items.

Navigation, selection, Delete, clipboard actions, formatting and undo/redo remain application operations. Finish testing in your actual editors before depending on this development build. Packaged/Store applications and password fields are not part of this build's compatibility claim.

Known development limitation: on the tested Windows build, an application that rejects a composition can cause Windows to keep the keyboard DLL loaded until that application exits. Text and key handling recover, but close the application before updating or removing this build. Installed activation and behavior in individual applications still require manual acceptance testing.

## Remove

Switch to another keyboard and close applications using Ahh. In an administrator PowerShell window:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "C:\Program Files\Ahh Keyboard\Uninstall.ps1"
```

If a DLL is still loaded, the script retains the remaining files and explains how to retry after signing out. For an update, uninstall the previous development build first, then install the new package.
