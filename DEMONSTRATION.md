# Ahh Ethiopic Keyboard demonstration

Ahh Ethiopic Keyboard uses a single input layout for writing across the Ethiopic script. The same physical keys and composition rules handle shared letters, with a Caps Lock layer for forms that specific orthographies need. The demonstration shows how that works when a writer moves between languages in one document.

## Type the three lines

Open the [typing playground](playground/index.html) and select **Mixed text**. To repeat the demonstration on Windows, select **Ahh Ethiopic Keyboard** under Amharic (Ethiopia), open a desktop editor, and keep it active throughout. Start with Caps Lock off. Uppercase letters in the sequences use Shift. Each `[Caps]` means press Caps Lock once, and `[Enter]` means press Enter.

~~~text
quanqua. kemey aaleKa???[Enter]
[Caps]mi[Caps] li[Caps]gne[Caps]r[Enter]
gEz. 3.14 `2018
~~~

Expected text

```text
ቋንቋ። ከመይ ኣለኻ፧
ᎁ ሊጘር
ግዕዝ። 3.14 ፳፻፲፰
```

## What the same layout handles

| Writing task | Keys and output | What to observe |
| --- | --- | --- |
| Amharic consonants and labialization | `gn, quanqua.` → `ግን፣ ቋንቋ።` | Core keeps the two consonants in `ግን` distinct. The `ua` sequence gives `ቋ`, and the period completes the text with `።`. |
| Tigrinya vowels and consonants | `kemey aaleKa???` → `ከመይ ኣለኻ፧` | The Core layout supplies `ኣ` and `ኻ` in a greeting. The explicit `???` sequence supplies the Ethiopic question mark. |
| Selected forms in revised Gurage spelling | `[Caps]gne[Caps] ea Ke` → `ጘ ኧ ኸ` | The Extended layer supplies `ጘ`. Core supplies the other two letters. |
| Older Sebat Bet Gurage text | `[Caps]mi bi fi pi[Caps]` → `ᎁ ᎅ ᎉ ᎍ` | The Extended layer gives direct access to four labialized forms in Ethiopic Supplement. |
| Blin text in Ethiopic | `li[Caps]gne[Caps]r` → `ሊጘር` | Extended `ጘ` combines with Core letters in the same attested word. |
| Geʽez and traditional numerals | `gEz;` followed by a space and a backtick-prefixed `2018` → `ግዕዝ፤ ፳፻፲፰` | The same input keeps `ዕ`, emits `፤`, and composes a whole Ethiopic numeral from digit keys. |
| Decimal notation | `3.14` → `3.14` | After a digit, the period remains an ASCII decimal point with Caps Lock off. |

To show editing behavior, type `quanqua` in a fresh field and press Backspace once. The result is `ቋን`. Type `qua` to restore `ቋንቋ`, then press Left and Delete. The result is `ቋን` again. Copy, paste, undo, redo and formatting use the editor's own shortcuts.

## Coverage and references

These examples demonstrate the current keymap, including selected forms used in Gurage and Blin. Full orthographic coverage would also require a repertoire audit, including the modern Gurage characters in Ethiopic Extended-B. The existing Windows package uses one OS profile under Amharic (Ethiopia). The engine and browser tests verify the example sequences. Installed-profile acceptance in specific Windows applications remains a manual check.

- Script repertoire and the modern Gurage extension. [Unicode Standard, Ethiopic](https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-19/)
- Revised Gurage forms and changes from older practice. [Unicode Technical Note #49](https://www.unicode.org/notes/tn49/)
- Older Sebat Bet labialized letters. [Unicode Ethiopic Supplement chart](https://www.unicode.org/charts/nameslist/n_1380.html)
- Tigrinya letter series and greeting. [Harvard ELIAS Tigrinya outline](https://elias.unix.fas.harvard.edu/languages/Tigrinya) and [Tigrinya phrase list](https://www.omniglot.com/language/phrases/tigrinya.php)
- Example `ሊጘር` in a published Blin text. [Tekie Alibekit, Language Planning](https://daberi.org/Daberi-filer/Language-filer/Tekie%20Alibekit%202019.%20Language%20Planning%20%28Blin%29.pdf#page=40)
