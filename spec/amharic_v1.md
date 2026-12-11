# Ahh Ethiopic Keyboard Keymap Specification (v1.0)

> **Character mappings:** Machine-readable table in [amharic_v1.json](amharic_v1.json).  
> **Composition behavior:** Sections 2–5 of this document define precedence, layer transitions, punctuation states, and numeral boundaries. These behaviors are synchronized with `engine_rules`, `punctuation_sequences`, and `numerals` in the JSON.  
> **Layout:** Shared Ethiopic Core and Extended layers. Windows lists the profile under Amharic (Ethiopia), `am-ET`.

---

## Changelog from Draft PDF

- **Zero Core Digraphs & Zero Double-Taps:** Replaced `hh` → **`H`** (`ሕ`), `ts` → **`x`** (`ጽ`), `tss` → **`X`** (`ፅ`), and moved **`ሥ` (`ss`)** → **`Caps Lock + s`** and **`ኅ` (`hhh`)** → **`Caps Lock + h`** (while labialized **`ኈ–ኍ`** moves to **`Caps Lock + hw`**). Every one of the 30 Core consonants is now a single keystroke, eliminating `t+s` verb collisions (`ትሰራለህ`), `s+s` (`ስስት`), and `h+h`.
- **5th Order (`ie` Only, Dropped `ee`):** Only `ie` triggers 5th order (`ቤ`, `ሴ`, `ኤ`), so prepositions followed by `እ` (`በእርግጥ`, `ለእኔ`, `ከእርሱ`, `የእግዚአብሔር`) auto-commit cleanly with zero apostrophes.
- **Explicit 15-Entry Standalone Vowel Table:** `a`=`አ`, `aa`=`ኣ`, `ea`=`ኧ` (only `ea`, no optional trigger), plus `A`=`ዐ`, `Aa`=`ዓ`, `Ie`/`IE`=`ዔ` (uppercase vowels auto-commit any active consonant first).
- **Caps Lock Layer with Core Fallback:** Extended triggers take precedence, with shared prefixes resolved by Section 2D. Unmapped keys inherit Core mappings. A Caps toggle commits the active composition before switching layers, and physical Shift stays independent.
- **Soft-Pending Punctuation Upgrades, Digit Context & Escapes:** Punctuation hard-commits any preceding fidel first, then uses an editable punctuation sequence for upgrades (`..`→`.`, `...`→`…`, `;;`→`፥`, `:-`→`፦`, `<<`→`«`, `>>`→`»`, `???`→`፧`) and escapes (`\\`, `::`, `;;;`, `||`, `__`, `<<<`, `>>>`), while keeping `.` `,` `:` literal immediately after digits when Caps Lock is OFF (`3.14`, `1,000`, `10:30`).
- **Live Positional Ethiopic Numerals:** Backtick `` ` `` starts a live multi-digit Ethiopic numeral composer (`` `2018 `` → `፳፻፲፰`) instead of requiring isolated glyph lookups, with ` ` `emitting literal` ` ``.

---

## Section 1: Core Amharic Consonants (30 Single-Key Series)

All 30 Core consonants map 1:1 to a single key (lowercase or `Shift`), with **zero digraphs** and **zero double-taps**.  
Vowel modifiers: `e` (1st) · `u` (2nd) · `i` (3rd) · `a` (4th) · `ie` (5th) · _bare_ (6th) · `o` (7th) · `ua` (Hybrid).

| Base (6th) | Series Unicode | Category      | Trigger | 1st (`e`) | 2nd (`u`) | 3rd (`i`) | 4th (`a`) | 5th (`ie`) | 6th (bare) | 7th (`o`) | Hybrid (`-ua`) | Notes                                        |
| :--------: | :------------: | :------------ | :-----: | :-------: | :-------: | :-------: | :-------: | :--------: | :--------: | :-------: | :------------: | :------------------------------------------- |
|     ህ      |    `U+1200`    | Homophone-H   |   `h`   |     ሀ     |     ሁ     |     ሂ     |     ሃ     |     ሄ      |     ህ      |     ሆ     |       ኋ        | Primary `h`; `-ua` aliases `U+128B` (`ኋ`)    |
|     ል      |    `U+1208`    | Standard      |   `l`   |     ለ     |     ሉ     |     ሊ     |     ላ     |     ሌ      |     ል      |     ሎ     |       ሏ        |                                              |
|     ሕ      |    `U+1210`    | Homophone-H   |   `H`   |     ሐ     |     ሑ     |     ሒ     |     ሓ     |     ሔ      |     ሕ      |     ሖ     |       ሗ        | Hameru-ha (`Shift+h`); replaces `hh`         |
|     ም      |    `U+1218`    | Standard      |   `m`   |     መ     |     ሙ     |     ሚ     |     ማ     |     ሜ      |     ም      |     ሞ     |       ሟ        |                                              |
|     ር      |    `U+1228`    | Standard      |   `r`   |     ረ     |     ሩ     |     ሪ     |     ራ     |     ሬ      |     ር      |     ሮ     |       ሯ        |                                              |
|     ስ      |    `U+1230`    | Homophone-S   |   `s`   |     ሰ     |     ሱ     |     ሲ     |     ሳ     |     ሴ      |     ስ      |     ሶ     |       ሷ        | Esat-sa                                      |
|     ሽ      |    `U+1238`    | Palatal       |   `S`   |     ሸ     |     ሹ     |     ሺ     |     ሻ     |     ሼ      |     ሽ      |     ሾ     |       ሿ        | Single-key `Shift` palatal                   |
|     ቅ      |    `U+1240`    | Ejective      |   `q`   |     ቀ     |     ቁ     |     ቂ     |     ቃ     |     ቄ      |     ቅ      |     ቆ     |       ቋ        | 5-order labialized on `Caps Lock + Q`        |
|     ብ      |    `U+1260`    | Standard      |   `b`   |     በ     |     ቡ     |     ቢ     |     ባ     |     ቤ      |     ብ      |     ቦ     |       ቧ        |                                              |
|     ቭ      |    `U+1268`    | Standard      |   `v`   |     ቨ     |     ቩ     |     ቪ     |     ቫ     |     ቬ      |     ቭ      |     ቮ     |       ቯ        | Modern Amharic                               |
|     ት      |    `U+1270`    | Standard      |   `t`   |     ተ     |     ቱ     |     ቲ     |     ታ     |     ቴ      |     ት      |     ቶ     |       ቷ        | Hard punctuation commit prevents `ት+.` → `ጥ` |
|     ች      |    `U+1278`    | Palatal       |   `c`   |     ቸ     |     ቹ     |     ቺ     |     ቻ     |     ቼ      |     ች      |     ቾ     |       ቿ        | Single-key palatal                           |
|     ን      |    `U+1290`    | Standard      |   `n`   |     ነ     |     ኑ     |     ኒ     |     ና     |     ኔ      |     ን      |     ኖ     |       ኗ        |                                              |
|     ኝ      |    `U+1298`    | Palatal       |   `N`   |     ኘ     |     ኙ     |     ኚ     |     ኛ     |     ኜ      |     ኝ      |     ኞ     |       ኟ        | Single-key `Shift` palatal                   |
|     ክ      |    `U+12A8`    | Standard      |   `k`   |     ከ     |     ኩ     |     ኪ     |     ካ     |     ኬ      |     ክ      |     ኮ     |       ኳ        | 5-order labialized on `Caps Lock + k`        |
|     ኽ      |    `U+12B8`    | Homophone-H   |   `K`   |     ኸ     |     ኹ     |     ኺ     |     ኻ     |     ኼ      |     ኽ      |     ኾ     |       ዃ        | 5-order labialized on `Caps Lock + kw`       |
|     ው      |    `U+12C8`    | Standard      |   `w`   |     ወ     |     ዉ     |     ዊ     |     ዋ     |     ዌ      |     ው      |     ዎ     |       —        |                                              |
|     ዝ      |    `U+12D8`    | Standard      |   `z`   |     ዘ     |     ዙ     |     ዚ     |     ዛ     |     ዜ      |     ዝ      |     ዞ     |       ዟ        |                                              |
|     ዥ      |    `U+12E0`    | Palatal       |   `Z`   |     ዠ     |     ዡ     |     ዢ     |     ዣ     |     ዤ      |     ዥ      |     ዦ     |       ዧ        | Single-key `Shift` palatal                   |
|     ይ      |    `U+12E8`    | Standard      |   `y`   |     የ     |     ዩ     |     ዪ     |     ያ     |     ዬ      |     ይ      |     ዮ     |       —        |                                              |
|     ድ      |    `U+12F0`    | Standard      |   `d`   |     ደ     |     ዱ     |     ዲ     |     ዳ     |     ዴ      |     ድ      |     ዶ     |       ዷ        |                                              |
|     ጅ      |    `U+1300`    | Standard      |   `j`   |     ጀ     |     ጁ     |     ጂ     |     ጃ     |     ጄ      |     ጅ      |     ጆ     |       ጇ        |                                              |
|     ግ      |    `U+1308`    | Standard      |   `g`   |     ገ     |     ጉ     |     ጊ     |     ጋ     |     ጌ      |     ግ      |     ጎ     |       ጓ        | 5-order labialized on `Caps Lock + g`        |
|     ጥ      |    `U+1320`    | Ejective      |   `T`   |     ጠ     |     ጡ     |     ጢ     |     ጣ     |     ጤ      |     ጥ      |     ጦ     |       ጧ        | `Shift` only; never `.`                      |
|     ጭ      |    `U+1328`    | Ejective      |   `C`   |     ጨ     |     ጩ     |     ጪ     |     ጫ     |     ጬ      |     ጭ      |     ጮ     |       ጯ        |                                              |
|     ጵ      |    `U+1330`    | Ejective      |   `P`   |     ጰ     |     ጱ     |     ጲ     |     ጳ     |     ጴ      |     ጵ      |     ጶ     |       ጷ        |                                              |
|     ጽ      |    `U+1338`    | Ejective / TS |   `x`   |     ጸ     |     ጹ     |     ጺ     |     ጻ     |     ጼ      |     ጽ      |     ጾ     |       ጿ        | Tselot-tsa; replaces `ts`                    |
|     ፅ      |    `U+1340`    | Ejective / TS |   `X`   |     ፀ     |     ፁ     |     ፂ     |     ፃ     |     ፄ      |     ፅ      |     ፆ     |       —        | Tsehay-tsa; replaces `tss`                   |
|     ፍ      |    `U+1348`    | Standard      |   `f`   |     ፈ     |     ፉ     |     ፊ     |     ፋ     |     ፌ      |     ፍ      |     ፎ     |       ፏ        |                                              |
|     ፕ      |    `U+1350`    | Standard      |   `p`   |     ፐ     |     ፑ     |     ፒ     |     ፓ     |     ፔ      |     ፕ      |     ፖ     |       ፗ        |                                              |

---

## Section 2: Standalone Vowels & Core Engine Rules

### 2A. Standalone `አ` (Alf-a) Series (`U+12A0–U+12A7`)

| Trigger | Output | Unicode  | Order  | Notes                                                                            |
| :-----: | :----: | :------: | :----- | :------------------------------------------------------------------------------- |
|   `a`   |   አ    | `U+12A0` | 1st    | Auto-commits when the preceding syllable cannot extend with `a` (`beal` → `በአል`) |
|   `u`   |   ኡ    | `U+12A1` | 2nd    |                                                                                  |
|   `i`   |   ኢ    | `U+12A2` | 3rd    |                                                                                  |
|  `aa`   |   ኣ    | `U+12A3` | 4th    | Extending `አ` with a second `a` produces `ኣ`                                     |
|  `ie`   |   ኤ    | `U+12A4` | 5th    | Only `ie` (`ee` dropped)                                                         |
|   `e`   |   እ    | `U+12A5` | 6th    | `beergT` → `በእርግጥ` automatically                                                 |
|   `o`   |   ኦ    | `U+12A6` | 7th    |                                                                                  |
|  `ea`   |   ኧ    | `U+12A7` | Hybrid | Only `ea`; no optional trigger                                                   |

### 2B. Standalone `ዐ` (Ayn-a) Series (`U+12D0–U+12D6`)

Typing an uppercase vowel (`A`, `U`, `I`, `E`, `O`) **automatically commits any active consonant** and starts the `ዐ` series (`bAl` → `ብዐል`, `bAal` → `ብዓል`):

|   Trigger   | Output | Unicode  | Order | Notes                                  |
| :---------: | :----: | :------: | :---- | :------------------------------------- |
|     `A`     |   ዐ    | `U+12D0` | 1st   |                                        |
|     `U`     |   ዑ    | `U+12D1` | 2nd   |                                        |
|     `I`     |   ዒ    | `U+12D2` | 3rd   |                                        |
|    `Aa`     |   ዓ    | `U+12D3` | 4th   |                                        |
| `Ie` / `IE` |   ዔ    | `U+12D4` | 5th   | Tolerates keeping `Shift` held for `E` |
|     `E`     |   ዕ    | `U+12D5` | 6th   |                                        |
|     `O`     |   ዖ    | `U+12D6` | 7th   |                                        |

### 2C. Core Engine Rules

| Rule                                |                             Trigger                             | Engine Behavior                                                                                                                                                                                        |
| :---------------------------------- | :-------------------------------------------------------------: | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **5th Order (`ie` only)**           |                              `ie`                               | Active 6th-order consonant → 5th order (`b+ie` → `ቤ`). Since `e` already produces 1st order (`በ`), `e+e` is invalid on a voweled syllable and auto-commits `በ` + `እ` (`beergT` → `በእርግጥ`).             |
| **Non-Extending Vowel Auto-Commit** |         A vowel that cannot extend the active sequence          | Checks explicit extensions first, including `ie`, `ua`, and rare Caps forms. Otherwise commits the active syllable and processes the vowel as fresh standalone input (`beal` → `በአል`, `seat` → `ሰአት`). |
| **Syllable Breaker (`'`)**          |                  `'` during active composition                  | Calls `EndComposition` silently (no space, no glyph), allowing 6th-order + vowel (`b'al` → `ብአል`, `lu'a` → `ሉአ`) or breaking punctuation upgrades (`>'>>` → `›»`).                                     |
| **Literal Apostrophe Escape**       |                 `''` or `'` outside composition                 | Emits literal `'` when no composition is active, or when `'` is pressed twice in a row.                                                                                                                |
| **Character Backspace** | `Backspace` | Deletes the selected text, or the displayed character immediately before the caret. A whole fidel such as `ቧ` is removed in one press. For a multi-character composition, commits the remaining display and clears its raw input history. |
| **Hard Punctuation Commit**         | Punctuation other than the apostrophe breaker or numeral prefix | Commits active fidel, then processes punctuation using Section 4 (`t+.` → `ት።`). Existing punctuation composition checks extensions first.                                                             |
| **Shift-Independent Caps Lock**     |                       `Caps Lock` toggle                        | Commits the active composition, switches lookup layer, and updates the visible layer indicator. Physical Shift independently selects lowercase or uppercase triggers.                                  |

### 2D. Composition Precedence and Keystroke History

The engine retains the raw input keys, selected layer, and displayed output for each active composition. Letter compositions remain editable until a boundary or a key that cannot extend them.

1. Resolve explicit sequences in the selected layer first. Caps mappings override the corresponding Core series, and unmapped keys inherit Core mappings. Rare forms in Section 3C are explicit extensions.
2. Append the incoming key when the resulting sequence is a valid mapped sequence or a prefix of one. Replace the active display with the mapped output when available. A prefix with no output yet retains the preceding display until resolved.
3. If the key cannot extend the sequence, commit the active output and process that same key again as fresh input. Any buffered prefix keys without mapped output are reprocessed before the incoming key. A fresh key with no mapping or special engine action passes through to the application normally.
4. Uppercase vowels commit an active consonant and start the Ayn series. The explicit standalone extension `I` + `E` takes precedence and produces `ዔ`.
5. Backspace deletes one displayed character and clears the active composition history. Any remaining displayed characters are committed. The next key begins fresh input.
6. Apostrophe commits the active composition silently. Space, Enter, cursor movement, focus changes, and language switching commit it before their normal action. Caps toggles follow Section 3.

| Active input         | Next key | Result                           |
| :------------------- | :------: | :------------------------------- |
| `bi` → `ቢ`           |   `e`    | Extend to `bie` → `ቤ`            |
| `bu` → `ቡ`           |   `a`    | Extend to `bua` → `ቧ`            |
| `be` → `በ`           |   `a`    | Commit `በ`, start standalone `አ` |
| `be` → `በ`           |   `e`    | Commit `በ`, start standalone `እ` |
| Caps `g` → `ጕ`       |   `n`    | Extend to `gn` → `ጝ`             |
| Caps `g` → `ጕ`       |   `w`    | Extend to `gw` → `ⶖ`             |
| Caps `mi` → `ᎁ`      |   `a`    | Extend to rare `mia` → `ፙ`       |
| Standalone `I` → `ዒ` |   `E`    | Extend to `IE` → `ዔ`             |

The same extension rule applies to `k/kw`, `q/qw`, `h/hw`, `aa`, `ea`, `Aa`, `ria`, and `fia`. An apostrophe explicitly separates a prefix from a following letter when separate outputs are intended.

### 2E. Editor Controls

The host editor keeps an actual caret and selection. A control action first commits active composition, then performs the normal editor operation at that caret or selection.

- Left and Right move one character position. Up, Down, Home, End, Page Up, and Page Down use the editor's normal navigation. Shift extends selection, and Ctrl navigation retains its normal word or document behavior.
- Backspace deletes the selection or the preceding displayed character. Delete removes the selection or the following displayed character. Remaining text becomes committed after either operation.
- Mouse clicks, selection changes, and focus changes end composition before subsequent typing.
- Copy, cut, paste, select all, undo, and redo use native editor behavior. Pasted text is inserted as supplied at the caret or replaces the selection.
- Bold, italic, and underline apply through normal shortcuts in rich-text editors. Formatting changes end the active composition.
- The playground uses an editable rich-text field. Its browser regression tests cover editing and selection separately from the engine golden cases.

---

## Section 3: Caps Lock Layer (Extended, Labialized & Multi-Language)

When `Caps Lock` is **ON**, physical Shift controls lowercase and uppercase triggers independently. The engine first checks the Caps layer, then inherits Core mappings for keys with no Caps override. An overridden series uses the orders listed in this section. Shared prefixes follow Section 2D, and every listed `w` is required.

A Caps toggle commits the active letter, punctuation, or numeral composition before changing the layer. Subsequent vowels start new compositions in the new layer. The interface displays **Core** or **Caps / Extended** and updates the indicator immediately.

For example, `[Caps]QanQa` produces `ቋንቋ` because `n` inherits its Core mapping. In `[Caps]s[Caps]rAat`, toggling Caps OFF commits `ሥ` before Core `rAat` produces `ርዓት`. Examples containing `[Caps]` assume Caps is initially OFF, and each marker denotes one toggle.

### 3A. 7-Order Consonant Series (`e`, `u`, `i`, `a`, `ie`, bare, `o` + `-ua`)

| Base (6th) | Series Unicode | Languages                | Trigger | 1st (`e`) | 2nd (`u`) | 3rd (`i`) | 4th (`a`) | 5th (`ie`) | 6th (bare) | 7th (`o`) | Hybrid (`-ua`) | Notes                                          |
| :--------: | :------------: | :----------------------- | :-----: | :-------: | :-------: | :-------: | :-------: | :--------: | :--------: | :-------: | :------------: | :--------------------------------------------- |
|     ሥ      |    `U+1220`    | Amharic, Ge'ez           |   `s`   |     ሠ     |     ሡ     |     ሢ     |     ሣ     |     ሤ      |     ሥ      |     ሦ     |       ሧ        | Moved from Core `ss`                           |
|     ኅ      |    `U+1280`    | Amharic, Ge'ez, Tigrinya |   `h`   |     ኀ     |     ኁ     |     ኂ     |     ኃ     |     ኄ      |     ኅ      |     ኆ     |       ኋ        | Moved from Core `hhh`; 5-order lab is `hw`     |
|     ቕ      |    `U+1250`    | Tigrinya, Bilin, Tigre   |   `q`   |     ቐ     |     ቑ     |     ቒ     |     ቓ     |     ቔ      |     ቕ      |     ቖ     |       —        | Pharyngealized/uvular `q`; 5-order lab is `qw` |
|     ዽ      |    `U+12F8`    | Bilin, Oromo-Ethiopic    |   `d`   |     ዸ     |     ዹ     |     ዺ     |     ዻ     |     ዼ      |     ዽ      |     ዾ     |       ዿ        | Retroflex `d`                                  |
|     ጝ      |    `U+1318`    | Bilin, Awngi             |  `gn`   |     ጘ     |     ጙ     |     ጚ     |     ጛ     |     ጜ      |     ጝ      |     ጞ     |       ጟ        | Velar nasal `ng`; 5-order lab is `gw`          |

### 3B. 5-Order Labialized Series (`e`, `i`, `a`, `ie`, bare / `u`)

| Trigger | Languages                               | 1st (`e`) | 3rd (`i`) | 4th (`a`) | 5th (`ie`) | 6th (bare / `u`) |       Unicode Range       | Notes                                                 |
| :-----: | :-------------------------------------- | :-------: | :-------: | :-------: | :--------: | :--------------: | :-----------------------: | :---------------------------------------------------- |
|   `Q`   | Amharic, Tigrinya, Ge'ez, Gurage, Bilin |     ቈ     |     ቊ     |     ቋ     |     ቌ      |        ቍ         |      `U+1248–U+124D`      | `Shift+q` (direct, no optional `w`)                   |
|  `qw`   | Tigrinya, Bilin, Tigre                  |     ቘ     |     ቚ     |     ቛ     |     ቜ      |        ቝ         |      `U+1258–U+125D`      | Extends Caps Lock `q`                                 |
|  `hw`   | Amharic, Ge'ez, Tigrinya                |     ኈ     |     ኊ     |     ኋ     |     ኌ      |        ኍ         |      `U+1288–U+128D`      | Extends Caps Lock `h` cleanly                         |
|   `k`   | Amharic, Tigrinya, Ge'ez, Gurage, Bilin |     ኰ     |     ኲ     |     ኳ     |     ኴ      |        ኵ         |      `U+12B0–U+12B5`      | Direct (no optional `w`)                              |
|  `kw`   | Tigrinya, Bilin, Amharic                |     ዀ     |     ዂ     |     ዃ     |     ዄ      |        ዅ         |      `U+12C0–U+12C5`      | Extends Caps Lock `k` cleanly                         |
|   `g`   | Amharic, Tigrinya, Ge'ez, Gurage, Bilin |     ጐ     |     ጒ     |     ጓ     |     ጔ      |        ጕ         |      `U+1310–U+1315`      | Direct (no optional `w`)                              |
|   `m`   | Sebat Bet Gurage                        |     ᎀ     |     ᎁ     |     ሟ     |     ᎂ      |        ᎃ         | `U+1380–U+1383`, `U+121F` | 4th order `ሟ` is Core Ethiopic                        |
|   `b`   | Sebat Bet Gurage                        |     ᎄ     |     ᎅ     |     ቧ     |     ᎆ      |        ᎇ         | `U+1384–U+1387`, `U+1267` | 4th order `ቧ` is Core Ethiopic                        |
|   `f`   | Sebat Bet Gurage                        |     ᎈ     |     ᎉ     |     ፏ     |     ᎊ      |        ᎋ         | `U+1388–U+138B`, `U+134F` | 4th order `ፏ` is Core Ethiopic                        |
|   `p`   | Sebat Bet Gurage                        |     ᎌ     |     ᎍ     |     ፗ     |     ᎎ      |        ᎏ         | `U+138C–U+138F`, `U+1357` | 4th order `ፗ` is Core Ethiopic                        |
|  `gw`   | Bilin, Awngi                            |     ⶓ     |     ⶔ     |     ጟ     |     ⶕ      |        ⶖ         | `U+2D93–U+2D96`, `U+131F` | Requires Ebrima / Abyssinica SIL / Noto Sans Ethiopic |

### 3C. Rare & Legacy `-ya` Combined Forms (Caps Lock ON)

| Trigger | Character | Unicode  | Reading | Languages                |
| :-----: | :-------: | :------: | :-----: | :----------------------- |
|  `ria`  |     ፘ     | `U+1358` |  `rya`  | Amharic, Ge'ez (archaic) |
|  `mia`  |     ፙ     | `U+1359` |  `mya`  | Amharic, Ge'ez (archaic) |
|  `fia`  |     ፚ     | `U+135A` |  `fya`  | Amharic, Ge'ez (archaic) |

---

## Section 4: Punctuation (16 Marks + Upgrades, Digit Context & Escapes)

Punctuation **hard-commits** any active fidel first, then starts an editable punctuation sequence. A valid follow-up key upgrades or escapes the current sequence. Sections 4A and 4B define completion, Backspace, digit context, and Caps overrides.

| Character | Unicode  | Name                    |     Trigger      | Upgrades / Escapes                       | Digit Context (Caps OFF, `0–9` before) |
| :-------: | :------: | :---------------------- | :--------------: | :--------------------------------------- | :------------------------------------- |
|     ፠     | `U+1360` | Section Mark            |       `\`        | `\\` → `\`                               | `፠`                                    |
|     ፡     | `U+1361` | Wordspace               | `:` (`Shift+;`)  | `:-` → `፦` · `::` → `:`                  | `:` (stays literal, e.g. `10:30`)      |
|     ።     | `U+1362` | Full Stop (Arat Netib)  |       `.`        | `..` → `.` · `...` → `…` (`U+2026`)      | `.` (stays literal, e.g. `3.14`)       |
|     ፣     | `U+1363` | Comma (Netela Serez)    |       `,`        | `,,` → `,`                               | `,` (stays literal, e.g. `1,000`)      |
|     ፤     | `U+1364` | Semicolon (Dirib Serez) |       `;`        | `;;` → `፥` · `;;;` → `;`                 | `፤`                                    |
|     ፥     | `U+1365` | Colon                   |       `;;`       | `;;;` → `;`                              | `፥`                                    |
|     ፦     | `U+1366` | Preface Colon           |       `:-`       | —                                        | `፦`                                    |
|     ፧     | `U+1367` | Question Mark (Legacy)  |      `???`       | `?` → `?` · `??` → `??` · `???` → `፧`    | Same sequence                          |
|     ፨     | `U+1368` | Paragraph Separator     | `\|` (`Shift+\`) | `\|\|` → `\|`                            | `፨`                                    |
|    `-`    | `U+002D` | Hyphen (ንዑስ ሠረዝ)        |       `-`        | —                                        | `-`                                    |
|    `—`    | `U+2014` | Em Dash (ዐቢይ ሠረዝ)       | `_` (`Shift+-`)  | `__` → `_`                               | `—`                                    |
|    `‹`    | `U+2039` | Single Left Quote       |       `<`        | `<<` → `«` · `<<<` → `<`                 | `‹`                                    |
|    `›`    | `U+203A` | Single Right Quote      |       `>`        | `>>` → `»` · `>>>` → `>`                 | `›`                                    |
|    `«`    | `U+00AB` | Double Left Guillemet   |       `<<`       | `<<<` → `<`                              | `«`                                    |
|    `»`    | `U+00BB` | Double Right Guillemet  |       `>>`       | `>>>` → `>` (use `>'>>` for nested `›»`) | `»`                                    |
|    `/`    | `U+002F` | Slash (ሕዝባር)            |       `/`        | —                                        | `/`                                    |

### 4A. Punctuation Sequence Lifecycle

The engine retains the raw punctuation sequence for upgrades. A sequence is complete when it has no longer mapped extension. Backspace deletes its last displayed character and commits any remainder.

| Raw sequence | Display | Further mapped extension |
| :----------- | :-----: | :----------------------- |
| `.`          |   `።`   | `.` → `..`               |
| `..`         |   `.`   | `.` → `...`              |
| `...`        |   `…`   | Complete                 |
| `;`          |   `፤`   | `;` → `;;`               |
| `;;`         |   `፥`   | `;` → `;;;`              |
| `;;;`        |   `;`   | Complete                 |
| `?`          |   `?`   | `?` → `??`               |
| `??`         |  `??`   | `?` → `???`              |
| `???`        |   `፧`   | Complete                 |

All upgrades and escapes in the main table use this lifecycle. The display examples above assume ordinary punctuation context. Section 4B defines the initial display after digits.

- A key with no mapped extension commits the current display and is processed again as fresh input. A fourth period therefore produces committed `…` followed by a new pending `።`.
- Backspace deletes the last displayed character and ends the punctuation composition. One press removes `…`, `.`, or `።` completely. For `??`, it leaves one committed `?`. A following `?` starts a fresh sequence.
- Apostrophe silently commits pending punctuation, including a complete sequence. Thus `>'>>` produces `›»`.
- Space, Enter, cursor movement, focus changes, language switching, and Caps toggles commit punctuation before their normal action.
- Upgrades operate only on the active punctuation composition. Previously committed punctuation begins a new sequence when another punctuation key is typed.

### 4B. Digit Context and Caps Override

Capture digit context when a new punctuation sequence starts, using the character immediately before the insertion point. With Caps OFF, a preceding Latin digit `0–9` makes the initial `.`, `,`, or `:` literal. This applies at a sentence ending as well as within a number.

The context stays fixed while the punctuation sequence is active. Upgrades remain available after digits, so `3...` produces `3…` and `10:-` produces `10፦`. A following digit commits the punctuation and is processed normally, preserving `3.14`, `1,000`, and `10:30`.

Digit context changes only the first punctuation output. Every later upgrade or escape follows the main table, and Backspace deletes one displayed character.

| Input (Caps OFF)      | Display |
| :-------------------- | :------ |
| `3.`                  | `3.`    |
| `3..`                 | `3.`    |
| `3...`                | `3…`    |
| `3...` then Backspace | `3` |
| Another Backspace | Empty |
| `1,`                  | `1,`    |
| `1,,`                 | `1,`    |
| `10:`                 | `10:`   |
| `10::`                | `10:`   |
| `10:-`                | `10፦`   |

With Caps ON, `.`, `,`, and `:` initially produce `።`, `፣`, and `፡` even after a digit. Their ordinary upgrades and literal escapes remain available. Other punctuation follows the main table.

| Input, starting with Caps OFF | Output  |
| :---------------------------- | :------ |
| `2018.`                       | `2018.` |
| `2018[Caps].[Caps]`           | `2018።` |
| `2018[Caps],[Caps]`           | `2018፣` |
| `2018[Caps]:[Caps]`           | `2018፡` |

---

## Section 5: Ethiopic Numerals (20 Glyphs + Live Positional Composition)

Normal `0–9` keys emit standard Latin digits. Prefixing with a backtick starts a live Ethiopic numeral buffer that converts multi-digit integers dynamically. Backspace deletes one displayed character. Two consecutive backticks emit one literal backtick.

| Example Input | Live Composition Steps       | Final Output |
| :------------ | :--------------------------- | :----------: |
| `` `1 ``      | `፩`                          |    **፩**     |
| `` `25 ``     | `፪` → `፳፭`                   |    **፳፭**    |
| `` `100 ``    | `፩` → `፲` → `፻`              |    **፻**     |
| `` `2018 ``   | `፪` → `፳` → `፪፻፩` → `፳፻፲፰`   |   **፳፻፲፰**   |
| `` `10000 ``  | `፩` → `፲` → `፻` → `፲፻` → `፼` |    **፼**     |
| ` ` ``        | literal backtick             |    **`**     |

### 5A. Numeral Buffer and Boundaries

- The numeral prefix commits any active composition and starts an empty digit buffer. Display the pending backtick until the first digit replaces it with a numeral. A second backtick with an empty buffer emits one literal backtick and ends the composition.
- Retain every entered digit in the raw buffer. Convert positive values using exact integer arithmetic. Leading zeros are ignored for display, while an all-zero buffer displays a single Latin `0`.
- Accept up to **32 raw digits**, including leading zeros. An additional digit is rejected with a visible length-limit message. Backspace deletes the last displayed character, clears the message, and ends numeral composition.
- Backspace removes the last displayed numeral character, commits any remaining characters, and discards the raw digit buffer. Deleting `፩` or an all-zero display `0` leaves empty text. Deleting an empty numeral prefix removes its displayed backtick. A subsequent digit is entered as a normal Latin digit until a new backtick starts numeral composition.
- A non-digit commits the current numeral and is processed again as normal input. Apostrophe commits silently. Space, Enter, cursor movement, focus changes, language switching, and Caps toggles commit before their normal action.
- If the buffer is empty when a boundary occurs, commit a literal backtick. Apostrophe is consumed as the composition breaker.
- A backtick after a nonempty digit buffer commits the number and begins a new empty numeral composition. Decimal points and signs are handled as ordinary non-digit input.

| Input or action            | Display                  |
| :------------------------- | :----------------------- |
| `` `0 `` or `` `000 ``     | `0`                      |
| `` `0018 ``                | `፲፰`                     |
| `` `2018 `` then Backspace | `፳፻፲` |
| Another Backspace | `፳፻` |
| `` `1 `` then Backspace | Empty |
| `` `000 `` then Backspace | Empty |

**Reference Glyphs (`U+1369–U+137C`):**  
`፩` (1) · `፪` (2) · `፫` (3) · `፬` (4) · `፭` (5) · `፮` (6) · `፯` (7) · `፰` (8) · `፱` (9) · `፲` (10) · `፳` (20) · `፴` (30) · `፵` (40) · `፶` (50) · `፷` (60) · `፸` (70) · `፹` (80) · `፺` (90) · `፻` (100) · `፼` (10,000)

---

## Section 6: Real-World Translator Verification Table

| Target Output | Exact Keystrokes             | Why It Works Cleanly                                                                      |
| :------------ | :--------------------------- | :---------------------------------------------------------------------------------------- |
| **ብአል**       | `b'al`                       | `'` silently commits `ብ`, then `a` → `አ`, `l` → `ል`                                       |
| **ብዐል**       | `bAl`                        | Uppercase `A` auto-commits `ብ` + emits `ዐ`, `l` → `ል`                                     |
| **ብዓል**       | `bAal`                       | Uppercase `A` → `ዐ`, second `a` → `ዓ`, `l` → `ል`                                          |
| **በአል**       | `beal`                       | `e+a` cannot extend `በ`, auto-commits `በ` + emits `አ` (zero `'`)                          |
| **በእርግጥ**     | `beergT`                     | `ee` dropped → `be` auto-commits before `e` (`እ`)                                         |
| **ለእኔ**       | `leenie`                     | `le` auto-commits before `e` (`እ`), `nie` → `ኔ`                                           |
| **ትሰራለህ**     | `tseraleh`                   | `ts` digraph removed (`ጸ` is `x`), so `t+s` → `ትሰ`                                        |
| **ስስት**       | `sst`                        | `ss` double-tap removed (`ሥ` is `Caps+s`), so `s+s` → `ስስ`                                |
| **ኧረ**        | `eare`                       | `ea` (only) → `ኧ`, `re` → `ረ`                                                             |
| **አእምሮ**      | `aemro`                      | `a` → `አ`, `e` auto-commits `አ` + emits `እ` (no `ae` rule to collide!)                    |
| **ኋላ**        | `huala`                      | `h+ua` aliases `ኋ` (`U+128B`), `la` → `ላ`                                                 |
| **ሥርዓት**      | `[Caps]s[Caps]rAat`          | `Caps+s` → `ሥ`, `r` → `ር`, `Aa` → `ዓ`, `t` → `ት`                                          |
| **ኅብረት**      | `[Caps]h[Caps]bret`          | `Caps+h` → `ኅ` (`ኀ–ኆ`), `b` → `ብ`, `re` → `ረ`, `t` → `ት`                                  |
| **ቋንቋ**       | `quanqua` (or `[Caps]QanQa`) | Both Core `q+ua` and `Caps+Q+a` produce `ቋ`                                               |
| **ኈልቍ**       | `[Caps]hwe[Caps]l[Caps]Q`    | `Caps+hw+e` → `ኈ`, `l` → `ል`, `Caps+Q` (bare) → `ቍ`                                       |
| **ዓ.ም.**      | `Aa..m..`                    | `Aa` → `ዓ`, `..` reverts `።` to `.`, `m` → `ም`, `..` → `.`                                |
| **3.14**      | `3.14`                       | `.` immediately after digit `3` stays literal `.`                                         |
| **10:30**     | `10:30`                      | `:` immediately after digit `0` stays literal `:`                                         |
| **«‹›»**      | `<<'<>'>>`                   | Apostrophes commit `«` and `›` silently, preserving adjacent nested quotes without spaces |
| **፳፻፲፰**      | `` `2018 ``                  | Backtick starts live positional numeral composer                                          |
