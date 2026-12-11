
'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');
const http = require('node:http');
const fs = require('node:fs/promises');
const path = require('node:path');
const { chromium } = require('playwright');

const root = path.resolve(__dirname, '..');

async function text(editor) {
  return editor.evaluate(element => element.textContent === '' ? '' : element.innerText);
}

async function typeKeys(page, keys) {
  for (const key of keys) {
    if (/^[A-Z]$/.test(key)) {
      await page.keyboard.press('Shift+Key' + key);
    } else {
      await page.keyboard.type(key);
    }
  }
}

async function selectText(editor, start, end = start) {
  await editor.evaluate((element, offsets) => {
    const walker = document.createTreeWalker(element, NodeFilter.SHOW_TEXT);
    function point(offset) {
      walker.currentNode = element;
      let node;
      while ((node = walker.nextNode())) {
        if (offset <= node.length) return { node, offset };
        offset -= node.length;
      }
      throw new Error('Selection offset exceeds text');
    }
    const first = point(offsets.start);
    const last = point(offsets.end);
    const range = document.createRange();
    range.setStart(first.node, first.offset);
    range.setEnd(last.node, last.offset);
    const selection = window.getSelection();
    selection.removeAllRanges();
    selection.addRange(range);
  }, { start, end });
}

test('playground browser editing', async t => {
  const server = http.createServer(async (request, response) => {
    try {
      const pathname = decodeURIComponent(new URL(request.url, 'http://localhost').pathname);
      const file = path.resolve(root, '.' + pathname);
      if (!file.startsWith(root + path.sep)) {
        response.writeHead(403).end();
        return;
      }
      const content = await fs.readFile(file);
      response.setHeader('Content-Type', file.endsWith('.js') ? 'application/javascript' : 'text/html; charset=utf-8');
      response.end(content);
    } catch {
      response.writeHead(404).end();
    }
  });
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  let browser;
  let clipboardPage;
  let originalClipboard;
  try {
    browser = await chromium.launch({ headless: true });
    const origin = 'http://127.0.0.1:' + server.address().port;
    const context = await browser.newContext();
    await context.grantPermissions(['clipboard-read', 'clipboard-write'], { origin });
    clipboardPage = await context.newPage();
    await clipboardPage.goto(origin + '/playground/index.html');
    originalClipboard = await clipboardPage.evaluate(() => navigator.clipboard.readText());

    async function check(name, run) {
      await t.test(name, async () => {
        const page = await context.newPage();
        const errors = [];
        page.on('pageerror', error => errors.push(error.message));
        try {
          await page.goto(origin + '/playground/index.html');
          const editor = page.locator('#editor');
          await editor.focus();
          await run(page, editor);
          assert.deepEqual(errors, []);
        } finally {
          await page.close();
        }
      });
    }

    await check('letters, shifted input, and engine test button', async (page, editor) => {
      await typeKeys(page, 'yeegziabHier XeHey bIE');
      assert.equal(await text(editor), 'የእግዚአብሔር ፀሐይ ብዔ');
      await page.locator('#btn-golden').click();
      const summary = await page.locator('#golden-results').innerText();
      assert.match(summary, /^(\d+)\/\1 engine cases passed$/);
    });

    await check('multilingual demo and live typing agree in one editor', async (page, editor) => {
      const output = page.locator('#demo-output');
      const mixed = 'ቋንቋ። ከመይ ኣለኻ፧\nᎁ ሊጘር\nግዕዝ። 3.14 ፳፻፲፰';
      assert.equal(await output.textContent(), mixed);
      await page.getByRole('button', { name: 'Tigrinya', exact: true }).click();
      assert.equal(await output.textContent(), 'ከመይ ኣለኻ፧');
      assert.equal(await output.getAttribute('lang'), 'ti');
      assert.equal(await page.locator('#demo-keys').textContent(), 'kemey aaleKa???');

      await editor.focus();
      await typeKeys(page, 'quanqua. kemey aaleKa???');
      await page.keyboard.press('Enter');
      await editor.evaluate(element => {
        function key(key, code, caps) {
          const event = new KeyboardEvent('keydown', { key, code, bubbles: true, cancelable: true });
          Object.defineProperty(event, 'getModifierState', { value: modifier => modifier === 'CapsLock' && caps });
          element.dispatchEvent(event);
        }
        key('CapsLock', 'CapsLock', true);
        key('m', 'KeyM', true);
        key('i', 'KeyI', true);
        key('CapsLock', 'CapsLock', false);
        key(' ', 'Space', false);
        key('l', 'KeyL', false);
        key('i', 'KeyI', false);
        key('CapsLock', 'CapsLock', true);
        key('g', 'KeyG', true);
        key('n', 'KeyN', true);
        key('e', 'KeyE', true);
        key('CapsLock', 'CapsLock', false);
        key('r', 'KeyR', false);
      });
      await page.keyboard.press('Enter');
      await typeKeys(page, 'gEz. 3.14 `2018');
      assert.equal(await text(editor), mixed);
      await page.getByRole('button', { name: 'Mixed text', exact: true }).click();
      assert.equal(await output.textContent(), mixed);
      assert.equal(await text(editor), mixed);
    });

    await check('Backspace deletes the entire fidel and resets composition', async (page, editor) => {
      await typeKeys(page, 'bua');
      assert.equal(await text(editor), 'ቧ');
      await page.keyboard.press('Backspace');
      assert.equal(await text(editor), '');
      assert.equal(await page.locator('#state-kind').innerText(), 'none');
      await typeKeys(page, 'e');
      assert.equal(await text(editor), 'እ');
    });

    await check('numeral Backspace deletes displayed glyphs and ends composition', async (page, editor) => {
      await typeKeys(page, '`2018');
      await page.keyboard.press('Backspace');
      assert.equal(await text(editor), '፳፻፲');
      await page.keyboard.press('Backspace');
      assert.equal(await text(editor), '፳፻');
      await typeKeys(page, '9');
      assert.equal(await text(editor), '፳፻9');
    });

    await check('digit punctuation upgrades and character deletion', async (page, editor) => {
      await typeKeys(page, '3..');
      assert.equal(await text(editor), '3.');
      assert.equal(await page.locator('#state-raw').innerText(), '..');
      await typeKeys(page, '.');
      assert.equal(await text(editor), '3…');
      await page.keyboard.press('Backspace');
      assert.equal(await text(editor), '3');
      await page.keyboard.press('Backspace');
      assert.equal(await text(editor), '');
    });

    await check('Left moves one character before insertion', async (page, editor) => {
      await typeKeys(page, 'bi');
      await page.keyboard.press('ArrowLeft');
      await typeKeys(page, 'e');
      assert.equal(await text(editor), 'እቢ');
    });

    await check('Right, selection extension, and forward Delete', async (page, editor) => {
      await typeKeys(page, 'bele');
      await page.keyboard.press('Home');
      await page.keyboard.press('ArrowRight');
      await page.keyboard.press('Shift+ArrowRight');
      await page.keyboard.press('Delete');
      assert.equal(await text(editor), 'በ');
      await page.keyboard.press('Home');
      await page.keyboard.press('Delete');
      assert.equal(await text(editor), '');
    });

    await check('selection replacement and Backspace remove selected text', async (page, editor) => {
      await typeKeys(page, 'bele');
      await page.keyboard.press('Control+a');
      await typeKeys(page, 'a');
      assert.equal(await text(editor), 'አ');
      await page.keyboard.press('Control+a');
      await page.keyboard.press('Backspace');
      assert.equal(await text(editor), '');
    });

    await check('Enter, Home, End, Up, Down, and document movement', async (page, editor) => {
      await typeKeys(page, 'be');
      await page.keyboard.press('Enter');
      await typeKeys(page, 'le');
      await page.keyboard.press('ArrowUp');
      await page.keyboard.press('End');
      await typeKeys(page, 'a');
      assert.equal(await text(editor), 'በአ\nለ');
      await page.keyboard.press('ArrowDown');
      await page.keyboard.press('Home');
      await typeKeys(page, 'e');
      assert.equal(await text(editor), 'በአ\nእለ');
      await page.keyboard.press('Control+Home');
      await typeKeys(page, 'u');
      assert.equal(await text(editor), 'ኡበአ\nእለ');
      await page.keyboard.press('Control+End');
      await typeKeys(page, 'o');
      assert.equal(await text(editor), 'ኡበአ\nእለኦ');
    });

    await check('mouse click inside the editor commits pending text', async (page, editor) => {
      await typeKeys(page, 'bi');
      await editor.click({ position: { x: 350, y: 120 } });
      assert.equal(await page.locator('#state-kind').innerText(), 'none');
      await typeKeys(page, 'e');
      assert.equal(await text(editor), 'ቢእ');
    });

    await check('mouse selection and digit context follow the insertion point', async (page, editor) => {
      await page.keyboard.insertText('3x');
      await selectText(editor, 1);
      await typeKeys(page, '.');
      assert.equal(await text(editor), '3.x');
      await selectText(editor, 0, 2);
      await typeKeys(page, 'a');
      assert.equal(await text(editor), 'አx');
    });

    await check('a newline ends preceding digit context', async (page, editor) => {
      await typeKeys(page, '3');
      await page.keyboard.press('Enter');
      await typeKeys(page, '.');
      assert.equal(await text(editor), '3\n።');
    });

    await check('native clipboard copy, cut, and paste preserve text', async (page, editor) => {
      await page.evaluate(() => navigator.clipboard.writeText('3x'));
      await page.keyboard.press('Control+v');
      await page.waitForFunction(() => document.getElementById('editor').textContent === '3x');
      await selectText(editor, 1);
      await typeKeys(page, '.');
      assert.equal(await text(editor), '3.x');
      await page.keyboard.press('Control+a');
      await page.keyboard.press('Control+c');
      assert.equal(await page.evaluate(() => navigator.clipboard.readText()), '3.x');
      await page.keyboard.press('Control+x');
      assert.equal(await text(editor), '');
      await page.keyboard.press('Control+v');
      await page.waitForFunction(() => document.getElementById('editor').textContent === '3.x');
      assert.equal(await text(editor), '3.x');
    });

    await check('undo and redo restore composition edits without stale engine state', async (page, editor) => {
      await typeKeys(page, 'bua');
      await page.keyboard.press('Control+z');
      assert.notEqual(await text(editor), 'ቧ');
      assert.equal(await page.locator('#state-kind').innerText(), 'none');
      await page.keyboard.press('Control+y');
      assert.equal(await text(editor), 'ቧ');
      await typeKeys(page, 'e');
      assert.equal(await text(editor), 'ቧእ');
    });

    await check('native bold, italic, underline, and later typing preserve formatting', async (page, editor) => {
      await typeKeys(page, 'be');
      await page.keyboard.press('Control+a');
      await page.keyboard.press('Control+b');
      await page.keyboard.press('Control+i');
      await page.keyboard.press('Control+u');
      assert.equal(await editor.evaluate(element => {
        const walker = document.createTreeWalker(element, NodeFilter.SHOW_TEXT);
        const style = getComputedStyle(walker.nextNode().parentElement);
        return Number(style.fontWeight) >= 600 && style.fontStyle === 'italic';
      }), true);
      assert.ok(await editor.locator('u').count() > 0 ||
        await editor.locator('[style*="underline"]').count() > 0);
      await page.keyboard.press('ArrowRight');
      await typeKeys(page, 'le');
      assert.equal(await text(editor), 'በለ');
    });

    await check('clear is undoable and Copy copies the complete editor', async (page, editor) => {
      await typeKeys(page, 'be');
      await page.locator('#btn-copy').click();
      await page.waitForFunction(() => document.getElementById('status-msg').textContent === 'Copied to clipboard.');
      assert.equal(await page.evaluate(() => navigator.clipboard.readText()), 'በ');
      await page.locator('#btn-clear').click();
      assert.equal(await text(editor), '');
      await page.keyboard.press('Control+z');
      assert.equal(await text(editor), 'በ');
    });

    await check('focus changes isolate the composition from other fields', async (page, editor) => {
      await typeKeys(page, 'bi');
      await page.evaluate(() => {
        const input = document.createElement('input');
        input.id = 'other-field';
        document.body.appendChild(input);
      });
      await page.locator('#other-field').focus();
      await page.keyboard.type('e');
      assert.equal(await page.locator('#other-field').inputValue(), 'e');
      await editor.focus();
      await page.keyboard.press('End');
      await typeKeys(page, 'e');
      assert.equal(await text(editor), 'ቢእ');
    });

    await check('Caps overrides, fallback, and physical Shift remain independent', async (page, editor) => {
      await editor.evaluate(element => {
        function key(key, code, caps, shiftKey = false) {
          const event = new KeyboardEvent('keydown', { key, code, shiftKey, bubbles: true, cancelable: true });
          Object.defineProperty(event, 'getModifierState', { value: name => name === 'CapsLock' && caps });
          element.dispatchEvent(event);
        }
        key('CapsLock', 'CapsLock', true);
        key('Q', 'KeyQ', true, true);
        key('a', 'KeyA', true);
        key('n', 'KeyN', true);
        key('Q', 'KeyQ', true, true);
        key('a', 'KeyA', true);
        key('CapsLock', 'CapsLock', false);
      });
      assert.equal(await text(editor), 'ቋንቋ');
      assert.equal(await page.locator('#layer-badge').innerText(), 'Core');
    });

    await check('existing emoji survives cursor movement and deletes as a character', async (page, editor) => {
      await page.keyboard.insertText('😀');
      await page.keyboard.press('ArrowLeft');
      await typeKeys(page, 'be');
      await page.keyboard.press('End');
      await page.keyboard.press('Backspace');
      assert.equal(await text(editor), 'በ');
    });
  } finally {
    if (clipboardPage && originalClipboard !== undefined) {
      await clipboardPage.evaluate(value => navigator.clipboard.writeText(value), originalClipboard).catch(() => {});
    }
    if (browser) await browser.close();
    await new Promise(resolve => server.close(resolve));
  }
});
