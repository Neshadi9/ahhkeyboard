'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { spawnSync } = require('node:child_process');
const root = path.resolve(__dirname, '..');
const api = require(path.join(root, 'engine-js/ethiopic_engine.js'));
const specPath = path.join(root, 'spec/amharic_v1.json');
const spec = JSON.parse(fs.readFileSync(specPath, 'utf8'));
const golden = JSON.parse(fs.readFileSync(path.join(root, 'tests/golden_cases.json'), 'utf8'));
const binary = process.argv[2];
assert.ok(binary, 'Pass the compiled ethiopic_tests executable');

function reference(tokens) {
  const engine = api.createEngine(spec);
  const document = [];
  let cursor = 0;
  function insert(value) {
    const characters = Array.from(value);
    document.splice(cursor, 0, ...characters);
    cursor += characters.length;
  }
  return tokens.map(token => {
    let result;
    if (token === '[Caps]') {
      result = engine.setCaps(!engine.state().caps);
      insert(result.commit);
    } else if (token === '[BS]') {
      result = engine.backspace();
      insert(result.commit);
      if (!result.handled && cursor > 0) document.splice(--cursor, 1);
    } else if (['[Enter]', '[Left]', '[Right]', '[Home]', '[End]', '[Delete]'].includes(token)) {
      result = engine.boundary();
      insert(result.commit);
      if (token === '[Enter]') insert('\n');
      if (token === '[Left]') cursor = Math.max(0, cursor - 1);
      if (token === '[Right]') cursor = Math.min(document.length, cursor + 1);
      if (token === '[Home]') while (cursor > 0 && document[cursor - 1] !== '\n') cursor--;
      if (token === '[End]') while (cursor < document.length && document[cursor] !== '\n') cursor++;
      if (token === '[Delete]') document.splice(cursor, 1);
    } else {
      result = engine.keyChar(token, document[cursor - 1] || null);
      insert(result.commit);
      if (!result.handled) insert(token);
    }
    return {
      text: document.slice(0, cursor).join('') + engine.state().composition + document.slice(cursor).join(''),
      committed: document.join(''), cursor, state: engine.state(), result
    };
  });
}

const scenarios = golden.map(entry => api.parseKeys(entry.keys));
const tables = api.buildTables(spec);
for (const [caps, map] of [[false, tables.core], [true, tables.caps], [false, tables.punct]]) {
  for (const key of map.keys()) {
    scenarios.push([...(caps ? ['[Caps]'] : []), ...key, '[BS]', 'e', '[Caps]', 'a']);
  }
}
for (const digits of ['0', '000', '0018', '9007199254740992', '9007199254740993',
  '10000000000000000000000000000000', '9'.repeat(32), '0'.repeat(32)]) {
  scenarios.push(['`', ...digits, '1', '[BS]', '9', '[Caps]', '.', '[Caps]']);
}
let seed = 0x5eed1234;
function random(size) {
  seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
  return seed % size;
}
const alphabet = [..."abeiuoAIEnskgqwHSTxX01239.,:;-?'`<>\\|_😀",
  '[Caps]', '[BS]', '[Enter]', '[Left]', '[Right]', '[Home]', '[End]', '[Delete]', ' '];
for (let index = 0; index < 500; index++) {
  scenarios.push(Array.from({ length: 80 }, () => alphabet[random(alphabet.length)]));
}
const child = spawnSync(binary, [specPath, '--trace'], {
  input: scenarios.map(value => JSON.stringify(value)).join('\n') + '\n',
  encoding: 'utf8', maxBuffer: 96 * 1024 * 1024
});
if (child.error) throw child.error;
assert.equal(child.status, 0, child.stderr);
const lines = child.stdout.trim().split(/\r?\n/);
assert.equal(lines.length, scenarios.length);
let events = 0;
for (let index = 0; index < scenarios.length; index++) {
  assert.deepEqual(JSON.parse(lines[index]), reference(scenarios[index]),
    'JS/C++ mismatch in scenario ' + index + ': ' + JSON.stringify(scenarios[index]));
  events += scenarios[index].length;
}
console.log(scenarios.length + ' scenarios and ' + events + ' per-key state comparisons passed.');
