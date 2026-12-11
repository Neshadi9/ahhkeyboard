# C++20 engine

The `ethiopic_engine` static library loads `spec/amharic_v1.json` and exposes an independent composition engine for each editor context. Loaded profiles can be shared as immutable data between instances.

## Build and verify

With a C++20 compiler and CMake available in a developer terminal, run these commands from the project root.

```powershell
cmake -S . -B build/cpp
cmake --build build/cpp --config Release
ctest --test-dir build/cpp -C Release --output-on-failure
```

For a Visual Studio generator, add `-A x64` or `-A Win32` to the configure command and use a separate build directory for each architecture.

The C++ test runner reads the shared golden JSON at runtime. CTest also runs per-keystroke comparisons against the JavaScript engine when Node.js is available. These comparisons cover committed text, caret position, live composition, raw input, handling decisions, Caps state, and limit feedback.

## Integration contract

`load_spec(path)` and `parse_spec(json)` validate the profile before returning `std::shared_ptr<const Tables>`. The TSF DLL uses `parse_spec` for its embedded resource. Keep the profile alive through the engine's shared ownership. Create one `Engine` per input context. An individual instance requires serialized access.

The engine uses `char32_t` input and `std::u32string` output. The supplied strict UTF-8 conversion functions handle JSON and test I/O. A Windows TSF adapter can convert these Unicode scalar values to UTF-16 at its boundary.

- `key_char(character, preceding)` accepts one logical character after host modifier processing. Supply the preceding committed character at the actual insertion point.
- `Result.commit` is newly committed output. `Result.composition` replaces the previous live composition. The host must avoid inserting an already-displayed preview twice.
- When `Result.handled` is false, apply any returned commit, then let the host process the original input normally.
- `backspace()` deletes one displayed composition character, commits any remaining characters, and clears raw input. If it returns unhandled, the host deletes its selection or preceding character normally.
- For native selection deletion, clipboard actions, formatting, undo/redo, or navigation, call `boundary()` before the host performs its normal edit.
- `set_caps(enabled)` commits composition only when the layer changes. Physical Shift is resolved by the host independently of Caps.
- `state()` provides the active layer, composition kind, raw input, preview, and optional status message.

The host owns committed text, selection, caret movement, formatting, and undo history. The test runner includes a small text host for testing those boundaries.

Numeral conversion processes decimal groups directly, preserving the supported 32-digit range without floating-point arithmetic. The loader enforces the v1 invariant that every trigger prefix has a mapped display.
