'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');

const {
  buildTables,
  createEngine,
  toEthiopicNumeral,
  simulate
} = require('../engine-js/ethiopic_engine.js');

const ROOT = path.resolve(__dirname, '..');
const spec = JSON.parse(fs.readFileSync(path.join(ROOT, 'spec', 'amharic_v1.json'), 'utf8'));
const goldenCases = JSON.parse(fs.readFileSync(path.join(ROOT, 'tests', 'golden_cases.json'), 'utf8'));

function checkCodePoint(ch, cpStr, label) {
  const expected = parseInt(cpStr.replace('U+', ''), 16);
  const actual = ch.codePointAt(0);
  assert.equal(
    actual,
    expected,
    `${label}: ${ch} is U+${actual.toString(16).toUpperCase()}, expected ${cpStr}`
  );
}

test('spec integrity: counts and Unicode code points match', () => {
  const core = spec.core_consonants;
  const alf = spec.vowels.standalone_alf;
  const ayn = spec.vowels.standalone_ayn;
  const caps7 = spec.capslock_layer.seven_order_series;
  const caps5 = spec.capslock_layer.five_order_labialized;
  const rare = spec.capslock_layer.rare_ya_forms;
  const punct = spec.punctuation;
  const glyphs = spec.numerals.glyphs;
  const punctSeqs = spec.punctuation_sequences;

  assert.equal(core.length, 30);
  assert.equal(alf.length, 8);
  assert.equal(ayn.length, 7);
  assert.equal(caps7.length, 5);
  assert.equal(caps5.length, 11);
  assert.equal(rare.length, 3);
  assert.equal(punct.length, 16);
  assert.equal(glyphs.length, 20);
  assert.equal(Object.keys(punctSeqs).length, 28);

  for (const c of core) {
    const base = parseInt(c.base_unicode.replace('U+', ''), 16);
    assert.equal(c.forms.length, 7);
    c.forms.forEach((ch, idx) => {
      assert.equal(
        ch.codePointAt(0),
        base + idx,
        `core ${c.key} form ${idx}`
      );
    });
    if (c.hybrid) {
      checkCodePoint(c.hybrid, c.hybrid_unicode, `core ${c.key} hybrid`);
    }
  }

  for (const v of [...alf, ...ayn]) {
    checkCodePoint(v.char, v.unicode, `vowel ${v.trigger}`);
  }

  for (const c of caps7) {
    const base = parseInt(c.base_unicode.replace('U+', ''), 16);
    assert.equal(c.forms.length, 7);
    c.forms.forEach((ch, idx) => {
      assert.equal(
        ch.codePointAt(0),
        base + idx,
        `caps7 ${c.key} form ${idx}`
      );
    });
    if (c.hybrid) {
      checkCodePoint(c.hybrid, c.hybrid_unicode, `caps7 ${c.key} hybrid`);
    }
  }

  for (const c of caps5) {
    assert.equal(c.forms.length, 5);
    assert.equal(c.unicodes.length, 5);
    for (let i = 0; i < 5; i++) {
      checkCodePoint(c.forms[i], c.unicodes[i], `caps5 ${c.key} [${i}]`);
    }
  }

  for (const r of rare) {
    checkCodePoint(r.char, r.unicode, `rare ${r.trigger}`);
  }

  for (const p of punct) {
    checkCodePoint(p.char, p.unicode, `punct ${p.name}`);
    for (const u of p.upgrades) {
      checkCodePoint(u.char, u.unicode, `punct upgrade ${u.sequence}`);
    }
  }

  for (const g of glyphs) {
    checkCodePoint(g.char, g.unicode, `numeral ${g.value}`);
  }
});

test('buildTables succeeds, zero vowel overlap, and prefix invariant holds', () => {
  const tables = buildTables(spec);

  const vowelStarts = new Set(['a', 'e', 'i', 'o', 'u', 'A', 'E', 'I', 'O', 'U']);
  for (const c of spec.core_consonants) {
    assert.equal(c.key.length, 1);
    assert.equal(vowelStarts.has(c.key), false, `core key ${c.key} overlaps vowel start`);
  }

  for (const [label, map] of [
    ['core', tables.core],
    ['caps', tables.caps],
    ['punct', tables.punct]
  ]) {
    for (const key of map.keys()) {
      for (let len = 1; len < key.length; len++) {
        const pref = key.slice(0, len);
        assert.equal(
          map.has(pref),
          true,
          `${label}: prefix "${pref}" of "${key}" must itself be a mapped key`
        );
      }
    }
  }
});

test('generated matrix: all 30 core consonants and all Caps 7-order & 5-order series', () => {
  const sevenSuffixes = ['e', 'u', 'i', 'a', 'ie', '', 'o'];
  for (const c of spec.core_consonants) {
    for (let i = 0; i < sevenSuffixes.length; i++) {
      const seq = c.key + sevenSuffixes[i];
      assert.equal(simulate(spec, seq).text, c.forms[i], `core ${seq}`);
    }
    if (c.hybrid) {
      const seq = c.key + 'ua';
      assert.equal(simulate(spec, seq).text, c.hybrid, `core ${seq}`);
    }
  }

  for (const c of spec.capslock_layer.seven_order_series) {
    for (let i = 0; i < sevenSuffixes.length; i++) {
      const seq = '[Caps]' + c.key + sevenSuffixes[i];
      assert.equal(simulate(spec, seq).text, c.forms[i], `caps7 ${seq}`);
    }
    if (c.hybrid) {
      const seq = '[Caps]' + c.key + 'ua';
      assert.equal(simulate(spec, seq).text, c.hybrid, `caps7 ${seq}`);
    }
  }

  const fiveSuffixes = ['e', 'i', 'a', 'ie', ''];
  for (const c of spec.capslock_layer.five_order_labialized) {
    for (let i = 0; i < fiveSuffixes.length; i++) {
      const seq = '[Caps]' + c.key + fiveSuffixes[i];
      assert.equal(simulate(spec, seq).text, c.forms[i], `caps5 ${seq}`);
    }
    const seqU = '[Caps]' + c.key + 'u';
    assert.equal(simulate(spec, seqU).text, c.forms[4], `caps5 ${seqU}`);
  }
});

for (const gc of goldenCases) {
  const title = gc.note ? `${gc.note} (${gc.keys})` : gc.keys;
  test(`golden: ${title}`, () => {
    assert.equal(simulate(spec, gc.keys).text, gc.expected);
  });
}

test('numeral 32-digit limit and backspace recovery', () => {
  const tables = buildTables(spec);
  const engine = createEngine(spec);
  const digits32 = '1'.repeat(32);

  let res = engine.keyChar('`', null);
  assert.equal(res.composition, '`');

  for (let i = 0; i < 32; i++) {
    res = engine.keyChar('1', null);
    assert.equal(res.message, null);
  }
  assert.equal(engine.state().raw.length, 32);
  assert.equal(res.composition, toEthiopicNumeral(digits32, tables.glyphs));

  res = engine.keyChar('1', null);
  assert.equal(engine.state().raw.length, 32);
  assert.equal(res.message, spec.numerals.length_limit_message);
  assert.equal(res.composition, toEthiopicNumeral(digits32, tables.glyphs));

  res = engine.backspace();
  assert.equal(engine.state().raw, '');
  assert.equal(engine.state().kind, null);
  assert.equal(res.composition, '');
  assert.equal(res.commit, Array.from(toEthiopicNumeral(digits32, tables.glyphs)).slice(0, -1).join(''));
  assert.equal(engine.keyChar('1', null).handled, false);
  assert.equal(res.message, null);
});

test('setCaps commits active composition and updates layerLabel', () => {
  const engine = createEngine(spec);
  engine.keyChar('b', null);
  assert.equal(engine.state().composition, 'ብ');
  assert.equal(engine.state().layerLabel, 'Core');

  const res = engine.setCaps(true);
  assert.equal(res.commit, 'ብ');
  assert.equal(res.composition, '');
  assert.equal(engine.state().caps, true);
  assert.equal(engine.state().layerLabel, 'Caps / Extended');
});

test('Backspace clears every mapped fidel and its raw input history', () => {
  const tables = buildTables(spec);
  for (const [caps, map] of [[false, tables.core], [true, tables.caps]]) {
    for (const sequence of map.keys()) {
      const engine = createEngine(spec);
      engine.setCaps(caps);
      for (const key of sequence) engine.keyChar(key, null);
      const result = engine.backspace();
      assert.equal(result.commit, '', sequence);
      assert.equal(result.composition, '', sequence);
      assert.equal(engine.state().raw, '', sequence);
      assert.equal(engine.state().kind, null, sequence);
    }
  }
});
