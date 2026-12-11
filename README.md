# Ahh Ethiopic Keyboard

One Ethiopic input layout with shared Core mappings and a Caps Lock Extended layer. It can compose Amharic, Tigrinya, Geʽez, and selected forms used in Gurage and Blin writing in the same document. The Windows build registers under Amharic (Ethiopia), where its input profile is labeled **Ahh Ethiopic Keyboard**.

Open the [typing playground](playground/index.html) to try the multilingual examples, or use the [demonstration walkthrough](DEMONSTRATION.md) to reproduce them in the Windows build.

## Install on Windows

From the GitHub release, download and double-click `AhhEthiopicKeyboard-Setup-0.3.0-x64.exe`. Approve the administrator prompt. Setup installs both the 64-bit and 32-bit input service for desktop apps on x64 Windows. The release targets Windows 10 and Windows 11. See [release verification](windows-tsf/RELEASE.md) for the test status.

Add **Amharic (Ethiopia)** in Windows language settings if needed, then choose **Ahh Ethiopic Keyboard** with **Win+Space**. Reopen the editor and type `quanqua` with Caps Lock off. It should produce `ቋንቋ`. If the entry is missing after installation, sign out and back in.

To remove it, switch to another keyboard, close applications using Ahh, and uninstall **Ahh Ethiopic Keyboard** from Windows Apps settings. If you installed the earlier PowerShell development build, remove it with its original [uninstall instructions](windows-tsf/package/README.md) before running Setup.

## Project Structure

- [spec/amharic_v1.md](spec/amharic_v1.md) — Human-readable v1.0 keymap and composition specification.
- [spec/amharic_v1.json](spec/amharic_v1.json) — Machine-readable single source of truth.
- [engine-js/ethiopic_engine.js](engine-js/ethiopic_engine.js) — Platform-neutral JavaScript reference engine.
- [tests/golden_cases.json](tests/golden_cases.json) — Shared golden test cases for both engines.
- [engine-cpp/README.md](engine-cpp/README.md) — C++20 engine, build instructions, and host integration contract.
- [tests/engine.test.js](tests/engine.test.js) & [tests/playground_data.test.js](tests/playground_data.test.js) — `node:test` engine verification suite.
- [tests/playground.browser.js](tests/playground.browser.js) — Chromium regression checks for native editing, selection, clipboard, formatting, and character deletion.
- [tools/build_playground_data.js](tools/build_playground_data.js) — Regenerates `playground/amharic_v1.data.js` from the JSON files.
- [playground/index.html](playground/index.html) — Offline browser typing playground (works directly via `file://`).

## Usage & Verification

Run the test suite from the workspace root:

```powershell
node --test
```

Whenever you edit [spec/amharic_v1.json](spec/amharic_v1.json) or [tests/golden_cases.json](tests/golden_cases.json), regenerate the playground data bundle before running tests or opening the playground:

```powershell
node tools/build_playground_data.js
```

For browser editing checks, install the development dependency and Chromium once, then run the browser suite.

```powershell
npm install
npx playwright install chromium
npm run test:browser
```

Backspace deletes one displayed character, including an entire fidel. Deleting a numeral character commits the remaining display and clears the numeral buffer. The playground supports native caret movement, selection, Delete, clipboard shortcuts, undo/redo, and rich-text formatting. The **Run engine tests** button checks engine mappings. The browser suite exercises actual editor interactions.

To try the keyboard right now, double-click [playground/index.html](playground/index.html) to open it in any browser.

## C++ Engine

The Phase 2 C++20 engine, build instructions, and host integration contract are in [engine-cpp/README.md](engine-cpp/README.md). The C++ runner reads the shared golden cases, and CTest compares its state transitions with the JavaScript reference engine.

## Native Windows Keyboard

The [Phase 3 TSF adapter](windows-tsf/README.md) builds x64 and x86 Windows keyboard DLLs, native integration tests, and an installation package. Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\build_windows.ps1` to build, verify, and package both architectures. Installation is a separate administrator action described in the package README.
