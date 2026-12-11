
(function () {
  'use strict';

  const spec = window.AMHARIC_V1_SPEC;
  const golden = window.AMHARIC_V1_GOLDEN || [];
  const engine = window.EthiopicEngine.createEngine(spec);
  const editor = document.getElementById('editor');
  const layerBadge = document.getElementById('layer-badge');
  const stateLayer = document.getElementById('state-layer');
  const stateKind = document.getElementById('state-kind');
  const stateRaw = document.getElementById('state-raw');
  const stateComp = document.getElementById('state-comp');
  const statusMsg = document.getElementById('status-msg');
  const goldenResults = document.getElementById('golden-results');
  const btnCopy = document.getElementById('btn-copy');
  const btnClear = document.getElementById('btn-clear');
  const btnGolden = document.getElementById('btn-golden');
  const demoOptions = document.getElementById('demo-options');
  const demoKeys = document.getElementById('demo-keys');
  const demoOutput = document.getElementById('demo-output');
  const demoDetail = document.getElementById('demo-detail');
  const demoSource = document.getElementById('demo-source');

  let compositionRange = null;
  let applyingEdit = false;

  function renderState() {
    const state = engine.state();
    layerBadge.textContent = state.layerLabel;
    layerBadge.classList.toggle('caps', state.caps);
    stateLayer.textContent = state.layerLabel;
    stateKind.textContent = state.kind || 'none';
    stateRaw.textContent = state.raw || '(empty)';
    stateComp.textContent = state.composition || '(empty)';
    statusMsg.textContent = state.message || '';

    // Highlighting the live range leaves the editable DOM and undo history intact.
    if (window.Highlight && window.CSS && CSS.highlights) {
      CSS.highlights.delete('ethiopic-composition');
      if (compositionRange) {
        CSS.highlights.set('ethiopic-composition', new Highlight(compositionRange));
      }
    }
  }

  function finishComposition() {
    // The preview is already in the document. Committing only clears engine state.
    engine.boundary();
    compositionRange = null;
    renderState();
  }

  function selectedRange() {
    const selection = window.getSelection();
    if (!selection || selection.rangeCount === 0) return null;
    const range = selection.getRangeAt(0);
    if (!editor.contains(range.startContainer) || !editor.contains(range.endContainer)) {
      return null;
    }
    return range;
  }

  function isAtCompositionEnd(range) {
    if (!range || !range.collapsed || !compositionRange) return false;
    const end = compositionRange.cloneRange();
    end.collapse(false);
    return range.compareBoundaryPoints(Range.START_TO_START, end) === 0;
  }

  function selectRange(range) {
    const selection = window.getSelection();
    selection.removeAllRanges();
    selection.addRange(range);
  }

  function isLineBoundary(node) {
    return node.nodeType === Node.ELEMENT_NODE &&
      /^(BR|DIV|P|LI|UL|OL|BLOCKQUOTE|PRE|H[1-6])$/.test(node.tagName);
  }

  // Walk locally through inline formatting without reading the entire document.
  function previousText(node, offset) {
    while (node && editor.contains(node)) {
      if (node.nodeType === Node.TEXT_NODE && offset > 0) {
        return { node, offset };
      }
      if (node.nodeType === Node.ELEMENT_NODE && offset > 0) {
        node = node.childNodes[offset - 1];
        if (isLineBoundary(node)) return null;
        offset = node.nodeType === Node.TEXT_NODE ? node.data.length : node.childNodes.length;
      } else {
        if (node === editor || isLineBoundary(node)) return null;
        const parent = node.parentNode;
        offset = Array.prototype.indexOf.call(parent.childNodes, node);
        node = parent;
      }
    }
    return null;
  }

  function precedingCharacter(range) {
    const point = previousText(range.startContainer, range.startOffset);
    if (!point) return null;
    const text = point.node.data.slice(Math.max(0, point.offset - 2), point.offset);
    return Array.from(text).pop() || null;
  }

  function compositionTail(length) {
    const selection = selectedRange();
    if (!selection || !selection.collapsed || length === 0) return null;
    const range = selection.cloneRange();
    let node = range.endContainer;
    let offset = range.endOffset;
    let remaining = length;
    while (remaining > 0) {
      const point = previousText(node, offset);
      if (!point) return null;
      const count = Math.min(remaining, point.offset);
      node = point.node;
      offset = point.offset - count;
      remaining -= count;
    }
    range.setStart(node, offset);
    return range;
  }

  function replaceSelection(range, text) {
    applyingEdit = true;
    try {
      selectRange(range);
      // Browser editing commands preserve native undo, formatting, and selection.
      // Keep this isolated because execCommand is a legacy browser editing API.
      document.execCommand('insertText', false, text);
    } finally {
      applyingEdit = false;
    }
  }

  function typeCharacter(character) {
    let range = selectedRange();
    if (!range) return;
    if (compositionRange && !isAtCompositionEnd(range)) finishComposition();
    range = compositionRange ? compositionRange.cloneRange() : range.cloneRange();
    const oldText = range.toString();
    const result = engine.keyChar(character, precedingCharacter(range));
    const newText = result.commit + result.composition + (result.handled ? '' : character);

    if (newText !== oldText) {
      replaceSelection(range, newText);
    } else if (!range.collapsed) {
      range.collapse(false);
      selectRange(range);
    }

    compositionRange = compositionTail(result.composition.length);
    renderState();
  }

  function syncCaps(event) {
    if (typeof event.getModifierState !== 'function') return;
    const caps = event.getModifierState('CapsLock');
    if (caps !== engine.state().caps) {
      finishComposition();
      engine.setCaps(caps);
      renderState();
    }
  }

  editor.addEventListener('keydown', function (event) {
    if (event.isComposing || event.keyCode === 229) return;
    syncCaps(event);

    if (event.ctrlKey || event.metaKey || event.altKey) {
      finishComposition();
      return;
    }
    if (event.key === 'CapsLock') return;

    // Native editing handles movement, selection, grapheme deletion, and shortcuts.
    if (['Backspace', 'Delete', 'Enter', 'ArrowLeft', 'ArrowRight', 'ArrowUp',
      'ArrowDown', 'Home', 'End', 'PageUp', 'PageDown', 'Tab', 'Escape'].includes(event.key)) {
      finishComposition();
      return;
    }

    let character = null;
    if (/^Key[A-Z]$/.test(event.code)) {
      character = event.shiftKey ? event.code[3] : event.code[3].toLowerCase();
    } else if (event.key && Array.from(event.key).length === 1) {
      character = event.key;
    }
    if (character !== null) {
      event.preventDefault();
      typeCharacter(character);
    }
  });

  editor.addEventListener('keyup', function (event) {
    if (event.key === 'CapsLock') syncCaps(event);
  });

  // Native paste, cut, undo, redo, formatting, drag/drop, and other IMEs form boundaries.
  editor.addEventListener('beforeinput', function () {
    if (!applyingEdit) finishComposition();
  });
  editor.addEventListener('input', function () {
    if (!applyingEdit) finishComposition();
  });
  editor.addEventListener('pointerdown', finishComposition);
  editor.addEventListener('blur', finishComposition);
  editor.addEventListener('compositionstart', finishComposition);
  editor.addEventListener('paste', finishComposition);
  editor.addEventListener('cut', finishComposition);
  editor.addEventListener('drop', finishComposition);
  document.addEventListener('selectionchange', function () {
    if (!applyingEdit && compositionRange && !isAtCompositionEnd(selectedRange())) {
      finishComposition();
    }
  });

  btnCopy.addEventListener('click', async function () {
    finishComposition();
    try {
      await navigator.clipboard.writeText(editor.innerText);
      statusMsg.textContent = 'Copied to clipboard.';
    } catch {
      statusMsg.textContent = 'Copy failed. Select the text and use your browser’s Copy command.';
    }
  });

  btnClear.addEventListener('click', function () {
    finishComposition();
    editor.focus();
    const range = document.createRange();
    range.selectNodeContents(editor);
    replaceSelection(range, '');
  });

  btnGolden.addEventListener('click', function () {
    const failures = [];
    for (const testCase of golden) {
      const actual = window.EthiopicEngine.simulate(spec, testCase.keys).text;
      if (actual !== testCase.expected) failures.push({ testCase, actual });
    }
    goldenResults.replaceChildren();
    const summary = document.createElement('div');
    summary.className = failures.length ? 'fail' : 'pass';
    summary.textContent = (golden.length - failures.length) + '/' + golden.length + ' engine cases passed';
    goldenResults.appendChild(summary);
    if (failures.length) {
      const list = document.createElement('ul');
      list.className = 'fail-list';
      for (const failure of failures) {
        const item = document.createElement('li');
        item.textContent = failure.testCase.keys + ': expected "' +
          failure.testCase.expected + '", got "' + failure.actual + '"';
        list.appendChild(item);
      }
      goldenResults.appendChild(list);
    }
  });

  for (const { keys, demo } of golden) {
    if (!demo) continue;
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = demo.label;
    button.setAttribute('aria-pressed', 'false');
    button.addEventListener('click', function () {
      demoOptions.querySelector('[aria-pressed="true"]')?.setAttribute('aria-pressed', 'false');
      button.setAttribute('aria-pressed', 'true');
      demoKeys.textContent = keys;
      demoOutput.lang = demo.lang;
      demoOutput.textContent = window.EthiopicEngine.simulate(spec, keys).text;
      demoDetail.textContent = demo.detail;
      demoSource.hidden = !demo.source;
      if (demo.source) demoSource.href = demo.source;
    });
    demoOptions.appendChild(button);
  }
  demoOptions.firstElementChild?.click();
  renderState();
})();
