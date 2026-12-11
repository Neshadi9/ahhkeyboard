# Ahh Ethiopic Keyboard for Windows

The native COM DLL wraps the C++20 engine in Windows Text Services Framework. Both x64 and x86 builds embed the same JSON keymap as a resource. MSVC's static runtime avoids an additional Visual C++ runtime installation requirement.

Windows currently lists the profile under Amharic (Ethiopia). Its display name is **Ahh Ethiopic Keyboard**. The enabled profile uses the complete Core and Extended mappings in the build, so typing the [multilingual demonstration](../DEMONSTRATION.md) requires only one OS input profile.

## Build, test and package

From the repository root, with Visual Studio Build Tools and its C++ CMake tools installed:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\build_windows.ps1
```

This locates the installed compiler, builds Release DLLs for both architectures, runs CTest for each, and creates `dist/AhhKeyboard`. It does not register or activate a Windows keyboard. The [release instructions](RELEASE.md) explain how to turn this package into a standalone installer. The [script-based instructions](package/README.md) cover the development package.

For an individual build in a Developer PowerShell terminal:

```powershell
cmake -S . -B build/msvc-x64 -G "Visual Studio 18 2026" -A x64 -DAHH_BUILD_TSF=ON
cmake --build build/msvc-x64 --config Release
ctest --test-dir build/msvc-x64 -C Release --output-on-failure
```

Use `-A Win32` and `build/msvc-win32` for x86. CMake enables the TSF target by default on Windows with MSVC. Use `-DAHH_BUILD_TSF=OFF` for an engine-only build.

## Editing behavior

The adapter holds the currently focused TSF context and its engine state. It replaces only the active composition range. Committed text, caret movement, selections, clipboard actions, formatting and undo history belong to the application.

- Input is based on US virtual keys. Caps Lock selects the extended layer. Physical Shift selects uppercase triggers independently. Ctrl, Alt/AltGr and Windows combinations pass through.
- Backspace in a valid composition removes one displayed Unicode character and commits any remainder. With a selection or no composition, native Backspace handles deletion.
- Before a navigation key, Delete, shortcut, space, Enter or other boundary, the adapter ends the composition and leaves the original key unconsumed. It never synthesizes or replays keystrokes.
- TSF does not call `OnKeyDown` for a rejected `OnTestKeyDown`. The test callback therefore ends a composition synchronously for a native boundary before returning FALSE. Repeated test callbacks are safe.
- Mouse selection changes and external document edits discard raw input and request asynchronous composition termination. A subsequent key also checks that the caret still follows the composition.
- Focus and language changes finish the old composition. Queued work retains the old context and composition identity so it cannot terminate a newer composition.
- A failed write leaves the key available to the host. After a successful write, later selection/composition failures consume that key to prevent duplicate insertion.
- Read-only, disabled, empty and secure contexts pass through. No secure-mode or Store-app capability is advertised.

The language bar offers a **Core** / **Caps / Extended** label. Numeral-length feedback appears in its tooltip. Whether the label is visible depends on Windows and the host's language-bar settings.

## Verification and scope

`windows_tsf` loads the actual DLL through its COM exports without registering it. It connects to real Windows TSF contexts backed by a test application's `ITextStoreACP`. Windows supplies locking, ranges and composition lifecycle. A thread-manager proxy substitutes foreground key registration, which Windows rejects for an uninstalled profile; the test driver dispatches keys and focus notifications directly in the headless host. The harness exercises native boundaries and application edits in addition to the engine's shared golden cases and JavaScript parity suite. Installed profile activation, window-focus notification delivery and system key delivery remain manual acceptance checks.

The normal native suite checks that every COM reference is released and the DLL can unload. A separate rejection test verifies that a host-rejected composition changes no text, consumes no key and allows subsequent input to recover. On the tested Windows build, TSF retains the supplied composition callback after returning a null composition, even after apartment shutdown. The rejection test explicitly reports this limitation and lets process exit release the DLL. The adapter does not forcibly release a reference owned by Windows. Applications that reject compositions can therefore retain the DLL until they exit; close them before updating/removing the keyboard. This rejection-path lifetime limitation remains open for further Windows compatibility work.

The x64 and x86 development builds are verified with shared golden cases, including the multilingual demonstration, plus mapping and deletion checks, JavaScript/C++ per-key comparisons, native TSF scenarios and the separate rejection-recovery scenario. The installer scripts are syntax-checked. Registration, installation, removal and acceptance in end-user applications are manual checks.

The test host is not a substitute for testing in actual applications. Follow [MANUAL_TESTS.md](MANUAL_TESTS.md) after installation. Rich-text formatting, clipboard contents and undo grouping remain host-specific and require those checks.

The development release targets desktop applications on x64 Windows 10 and Windows 11, including 32-bit applications. ARM64, 32-bit Windows, Store-app capability and secure fields are outside its scope. The current binaries and installer are unsigned. Registration requires administrator rights and uses a fixed CLSID. It refuses to redirect a registration pointing at a different installation path.

## Windows API references

- [TSF edit-session locking](https://learn.microsoft.com/en-us/windows/win32/api/msctf/nf-msctf-itfcontext-requesteditsession)
- [Key-test contract](https://learn.microsoft.com/en-us/windows/win32/api/msctf/nf-msctf-itfkeyeventsink-ontestkeydown)
- [Input-profile registration](https://learn.microsoft.com/en-us/windows/win32/api/msctf/nf-msctf-itfinputprocessorprofilemgr-registerprofile)
- [TSF categories and advertised capabilities](https://learn.microsoft.com/en-us/windows/win32/tsf/predefined-category-values)
