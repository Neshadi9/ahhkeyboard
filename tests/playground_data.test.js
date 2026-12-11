'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const ROOT = path.resolve(__dirname, '..');

test('playground/amharic_v1.data.js is in sync with spec and golden JSON', () => {
  const spec = JSON.parse(fs.readFileSync(path.join(ROOT, 'spec', 'amharic_v1.json'), 'utf8'));
  const golden = JSON.parse(fs.readFileSync(path.join(ROOT, 'tests', 'golden_cases.json'), 'utf8'));
  const src = fs.readFileSync(path.join(ROOT, 'playground', 'amharic_v1.data.js'), 'utf8');

  const sandbox = { window: {} };
  vm.runInNewContext(src, sandbox);

  assert.deepEqual(structuredClone(sandbox.window.AMHARIC_V1_SPEC), spec);
  assert.deepEqual(structuredClone(sandbox.window.AMHARIC_V1_GOLDEN), golden);
});
