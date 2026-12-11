(function (root, factory) {
  if (typeof module === 'object' && module.exports) {
    module.exports = factory();
  } else {
    root.EthiopicEngine = factory();
  }
})(typeof self !== 'undefined' ? self : this, function () {
  'use strict';

  const SEVEN_ORDER_SUFFIXES = ['e', 'u', 'i', 'a', 'ie', '', 'o'];
  const FIVE_ORDER_SUFFIXES = ['e', 'i', 'a', 'ie', ''];

  function addEntry(map, seq, output) {
    if (map.has(seq)) {
      const existing = map.get(seq);
      if (existing !== output) {
        throw new Error(`Conflict: ${seq} (${existing} vs ${output})`);
      }
      return;
    }
    map.set(seq, output);
  }

  function addSevenOrderSeries(map, series) {
    for (let i = 0; i < SEVEN_ORDER_SUFFIXES.length; i++) {
      addEntry(map, series.key + SEVEN_ORDER_SUFFIXES[i], series.forms[i]);
    }
    if (series.hybrid) {
      addEntry(map, series.key + 'ua', series.hybrid);
    }
  }

  function addFiveOrderSeries(map, series) {
    for (let i = 0; i < FIVE_ORDER_SUFFIXES.length; i++) {
      addEntry(map, series.key + FIVE_ORDER_SUFFIXES[i], series.forms[i]);
    }
    addEntry(map, series.key + 'u', series.forms[4]);
  }

  function addStandaloneVowels(map, vowels) {
    const groups = [vowels.standalone_alf, vowels.standalone_ayn];
    for (const group of groups) {
      for (const entry of group) {
        addEntry(map, entry.trigger, entry.char);
        if (Array.isArray(entry.alt_triggers)) {
          for (const alt of entry.alt_triggers) {
            addEntry(map, alt, entry.char);
          }
        }
      }
    }
  }

  function collectPrefixes(map) {
    const prefixes = new Set();
    for (const key of map.keys()) {
      for (let len = 1; len < key.length; len++) {
        prefixes.add(key.slice(0, len));
      }
    }
    return prefixes;
  }

  function buildTables(spec) {
    const core = new Map();
    const caps = new Map();

    for (const series of spec.core_consonants) {
      addSevenOrderSeries(core, series);
    }
    addStandaloneVowels(core, spec.vowels);

    const overridden = new Set();
    for (const series of spec.capslock_layer.seven_order_series) {
      overridden.add(series.key[0]);
    }
    for (const series of spec.capslock_layer.five_order_labialized) {
      overridden.add(series.key[0]);
    }

    for (const series of spec.core_consonants) {
      if (!overridden.has(series.key)) {
        addSevenOrderSeries(caps, series);
      }
    }
    addStandaloneVowels(caps, spec.vowels);
    for (const series of spec.capslock_layer.seven_order_series) {
      addSevenOrderSeries(caps, series);
    }
    for (const series of spec.capslock_layer.five_order_labialized) {
      addFiveOrderSeries(caps, series);
    }
    for (const rare of spec.capslock_layer.rare_ya_forms) {
      addEntry(caps, rare.trigger, rare.char);
    }

    const punct = new Map(Object.entries(spec.punctuation_sequences));
    const punctStarts = new Set();
    for (const key of punct.keys()) {
      if (key.length > 0) {
        punctStarts.add(key[0]);
      }
    }

    const glyphs = new Map();
    for (const g of spec.numerals.glyphs) {
      glyphs.set(g.value, g.char);
    }

    return {
      core,
      caps,
      corePrefixes: collectPrefixes(core),
      capsPrefixes: collectPrefixes(caps),
      punct,
      punctPrefixes: collectPrefixes(punct),
      punctStarts,
      glyphs
    };
  }

  function getGlyph(glyphs, val) {
    return glyphs instanceof Map ? glyphs.get(val) : glyphs[val];
  }

  function toEthiopicNumeral(digitString, glyphs) {
    const trimmed = String(digitString).replace(/^0+/, '');
    if (trimmed === '') {
      return '0';
    }

    const hundred = getGlyph(glyphs, 100);
    const myriad = getGlyph(glyphs, 10000);

    function pair(v) {
      if (v === 0) return '';
      const tens = Math.floor(v / 10) * 10;
      const ones = v % 10;
      return (tens > 0 ? getGlyph(glyphs, tens) : '') + (ones > 0 ? getGlyph(glyphs, ones) : '');
    }

    function chunk(c) {
      if (c === 0) return '';
      const h = Math.floor(c / 100);
      const l = c % 100;
      return (h > 0 ? (h === 1 ? '' : pair(h)) + hundred : '') + pair(l);
    }

    function toEth(n) {
      if (n < 10000n) {
        return chunk(Number(n));
      }
      const q = n / 10000n;
      const r = Number(n % 10000n);
      return (q === 1n ? '' : toEth(q)) + myriad + chunk(r);
    }

    return toEth(BigInt(trimmed));
  }

  function lastCodePoint(str) {
    if (!str) return null;
    const cps = Array.from(str);
    return cps.length ? cps[cps.length - 1] : null;
  }

  function createEngine(spec) {
    const tables = buildTables(spec);
    const digitCtxAppliesTo = new Set(spec.engine_rules.punctuation_digit_context.applies_to);
    const maxRawDigits = spec.numerals.max_raw_digits;
    const lengthLimitMessage = spec.numerals.length_limit_message;
    const labels = spec.engine_rules.caps_layer.indicator_labels;

    let caps = false;
    let comp = null;
    let message = null;

    function activeLetterMap() {
      return caps ? tables.caps : tables.core;
    }

    function activeLetterPrefixes() {
      return caps ? tables.capsPrefixes : tables.corePrefixes;
    }

    function displayOf(c) {
      if (!c) return '';
      if (c.kind === 'letter') {
        const map = activeLetterMap();
        if (map.has(c.raw)) return map.get(c.raw);
        for (let len = c.raw.length - 1; len >= 1; len--) {
          const pref = c.raw.slice(0, len);
          if (map.has(pref)) return map.get(pref);
        }
        return '';
      }
      if (c.kind === 'punct') {
        if (c.digitCtx && c.raw.length === 1 && digitCtxAppliesTo.has(c.raw)) {
          return c.raw;
        }
        return tables.punct.get(c.raw) || '';
      }
      if (c.kind === 'numeral') {
        return c.digits === '' ? spec.numerals.empty_buffer_display : toEthiopicNumeral(c.digits, tables.glyphs);
      }
      return '';
    }

    function result(commit, handled) {
      return {
        commit,
        composition: displayOf(comp),
        handled,
        message
      };
    }

    function keyChar(ch, precedingChar) {
      let out = '';
      let ctx = precedingChar || null;
      let handled = true;

      function commitActive() {
        if (!comp) return;
        const d = displayOf(comp);
        if (d) {
          out += d;
          ctx = lastCodePoint(d);
        }
        comp = null;
        message = null;
      }

      function fresh(c) {
        const map = activeLetterMap();
        const prefixes = activeLetterPrefixes();

        if (c === "'") {
          handled = false;
          return;
        }
        if (c === spec.numerals.prefix) {
          comp = { kind: 'numeral', digits: '' };
          return;
        }
        if (tables.punctStarts.has(c)) {
          comp = {
            kind: 'punct',
            raw: c,
            digitCtx: !caps && /^[0-9]$/.test(ctx || '')
          };
          return;
        }
        if (/^[0-9]$/.test(c)) {
          handled = false;
          return;
        }
        if (map.has(c) || prefixes.has(c)) {
          comp = { kind: 'letter', raw: c };
          return;
        }
        handled = false;
      }

      if (!comp) {
        fresh(ch);
      } else if (comp.kind === 'letter') {
        if (ch === "'") {
          commitActive();
        } else {
          const map = activeLetterMap();
          const prefixes = activeLetterPrefixes();
          const cand = comp.raw + ch;
          if (map.has(cand) || prefixes.has(cand)) {
            comp.raw = cand;
          } else {
            commitActive();
            fresh(ch);
          }
        }
      } else if (comp.kind === 'punct') {
        if (ch === "'") {
          commitActive();
        } else if (tables.punct.has(comp.raw + ch)) {
          comp.raw += ch;
        } else {
          commitActive();
          fresh(ch);
        }
      } else if (comp.kind === 'numeral') {
        if (/^[0-9]$/.test(ch)) {
          if (comp.digits.length >= maxRawDigits) {
            message = lengthLimitMessage;
          } else {
            comp.digits += ch;
            message = null;
          }
        } else if (ch === spec.numerals.prefix) {
          if (comp.digits === '') {
            out += spec.numerals.prefix;
            ctx = spec.numerals.prefix;
            comp = null;
            message = null;
          } else {
            commitActive();
            comp = { kind: 'numeral', digits: '' };
          }
        } else if (ch === "'") {
          commitActive();
        } else {
          commitActive();
          fresh(ch);
        }
      }

      return result(out, handled);
    }

    function backspace() {
      if (!comp) {
        return result('', false);
      }
      const characters = Array.from(displayOf(comp));
      characters.pop();
      comp = null;
      message = null;
      return result(characters.join(''), true);
    }

    function boundary() {
      let out = '';
      if (comp) {
        out = displayOf(comp);
        comp = null;
        message = null;
      }
      return result(out, false);
    }

    function setCaps(on) {
      const next = Boolean(on);
      let out = '';
      if (next !== caps) {
        if (comp) {
          out = displayOf(comp);
          comp = null;
          message = null;
        }
        caps = next;
      }
      return result(out, true);
    }

    function state() {
      return {
        caps,
        layerLabel: caps ? labels.on : labels.off,
        kind: comp ? comp.kind : null,
        raw: comp ? (comp.kind === 'numeral' ? comp.digits : comp.raw) : '',
        composition: displayOf(comp),
        message
      };
    }

    return {
      keyChar,
      backspace,
      boundary,
      setCaps,
      state
    };
  }

  function parseKeys(str) {
    return str.match(/\[(?:Caps|BS|Enter|Left|Right|Home|End|Delete)\]|[\s\S]/gu) || [];
  }

  function simulate(spec, keys) {
    const engine = createEngine(spec);
    const tokens = Array.isArray(keys) ? keys : parseKeys(keys);
    const doc = [];
    let cursor = 0;
    let lastResult = null;

    function insert(text) {
      const characters = Array.from(text);
      doc.splice(cursor, 0, ...characters);
      cursor += characters.length;
    }

    function commitBoundary() {
      lastResult = engine.boundary();
      insert(lastResult.commit);
    }

    for (const token of tokens) {
      switch (token) {
        case '[Caps]':
          lastResult = engine.setCaps(!engine.state().caps);
          insert(lastResult.commit);
          break;
        case '[BS]':
          lastResult = engine.backspace();
          insert(lastResult.commit);
          if (!lastResult.handled && cursor > 0) {
            doc.splice(--cursor, 1);
          }
          break;
        case '[Enter]':
          commitBoundary();
          insert('\n');
          break;
        case '[Left]':
          commitBoundary();
          cursor = Math.max(0, cursor - 1);
          break;
        case '[Right]':
          commitBoundary();
          cursor = Math.min(doc.length, cursor + 1);
          break;
        case '[Home]':
          commitBoundary();
          while (cursor > 0 && doc[cursor - 1] !== '\n') cursor--;
          break;
        case '[End]':
          commitBoundary();
          while (cursor < doc.length && doc[cursor] !== '\n') cursor++;
          break;
        case '[Delete]':
          commitBoundary();
          doc.splice(cursor, 1);
          break;
        default:
          lastResult = engine.keyChar(token, doc[cursor - 1] || null);
          insert(lastResult.commit);
          if (!lastResult.handled) insert(token);
      }
    }

    const state = engine.state();
    return {
      text: doc.slice(0, cursor).join('') + state.composition + doc.slice(cursor).join(''),
      committed: doc.join(''),
      composition: state.composition,
      cursor,
      state,
      lastResult
    };
  }

  return {
    buildTables,
    createEngine,
    toEthiopicNumeral,
    parseKeys,
    simulate
  };
});
