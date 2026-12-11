# Native keyboard acceptance checks

Run these after installing the package and selecting **Ahh Ethiopic Keyboard** with Win+Space. Start each sequence in an empty field with Caps OFF unless stated otherwise. Record the application's name/version and pass/fail result. These checks have not been marked passed by the automated test harness.

For a mixed-language acceptance check, reproduce the three lines in the [demonstration walkthrough](../DEMONSTRATION.md) in a single document while keeping Ahh Ethiopic Keyboard active.

Test a plain-text editor, a browser text field, a browser rich-text editor and a desktop rich-text application you use. Include both x64 and x86 applications where available.

| Action | Expected result |
|---|---|
| Type `quanqua` | `ቋንቋ` |
| Type `be`, Backspace, `e` | `በ` disappears completely, then `እ` appears |
| Type `bua`, Backspace repeatedly | `ቧ` disappears in one press; subsequent deletion follows the application's normal behavior |
| Caps ON, type `QanQa` | `ቋንቋ`; Shift+Q remains uppercase independently of Caps |
| Type `b`, toggle Caps, type `e` | The first character is committed; `e` starts fresh in the new layer |
| Type `3.14`, `1,000`, `10:30` | Latin separators remain literal after digits with Caps OFF |
| Type `3..`, then a third dot, then Backspace | `3.`, then `3…`, then `3` |
| Type `??`, then Backspace | One displayed question mark remains |
| Type backtick followed by `2018`, then Backspace, then `9` | `፳፻፲፰` becomes `፳፻፲`, then `፳፻፲9` |
| Enter 32 numeral digits, then a 33rd | The 33rd digit is blocked; length feedback is available in the layer tooltip; Backspace still deletes a displayed character |
| Type `be`, press Left once | Caret moves immediately before `በ` |
| Type `be`, Left, Delete, `a` | `አ`; no stale consonant survives |
| Type while holding Shift for a later uppercase trigger | Shift alone does not commit the existing composition |
| Shift+Left, Ctrl+Left, Home, End, Up, Down, Page Up/Down | Native movement/selection occurs once with no lost keypress |
| Select part of a word with the mouse and type | Selection is replaced; typing does not extend the old composition |
| Select text and press Backspace or Delete | Native selection deletion |
| Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V | Native clipboard operations; no duplicated composition text |
| Type a word, Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z | Application undo/redo works; typing afterward starts from the actual current caret |
| Ctrl+B/I/U in a rich-text editor, then type | Native formatting applies; the shortcut does not insert an Amharic character |
| Use toolbar buttons or a context-menu Paste | External edits do not leave a stale composition |
| Click another field halfway through a syllable, then type a vowel | Old preview stays committed; new field receives a standalone vowel |
| Switch applications or switch language with Win+Space while composing | Existing text remains intact; later typing starts fresh |
| Type next to emoji, a newline, or at the start/end of a document | No split surrogate pair, skipped caret movement or replaced neighboring text |
| Try a read-only field | Keyboard does not consume keys or modify text |
| Reopen the application after installation | Profile can activate without project files or a developer terminal |

If a check fails, capture the exact keystrokes, visible text, caret position, Caps state and application version. A failure in one application's TSF/undo behavior should not be generalized to every application.
