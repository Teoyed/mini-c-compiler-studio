const $ = s => document.querySelector(s);
const source = $('#source'), output = $('#output'), statusEl = $('#status'), badge = $('#badge');
const compileButton = $('#compile'), hl = $('#highlight code'), hlPre = $('#highlight');
const gutter = $('#gutter'), pos = $('#pos'), tabs = $('#tabs'), conn = $('#conn');
let result = null, activeStage = 'diagnostics', lineCount = 0, stageIndex = 0;
let currentFileName = 'program.mc';
const stageOrder = ['tokens', 'ast', 'ast_dot', 'semantic', 'symbols', 'ir', 'assembly'];
const nextStageButton = $('#next-stage');

/* ---------- Syntax highlighting (Mini-C editor) ---------- */
const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const KEYWORDS = new Set(['if', 'else', 'while', 'for', 'do', 'return', 'break', 'continue', 'struct', 'const', 'static']);
const TYPES = new Set(['int', 'char', 'float', 'double', 'void', 'long', 'short', 'bool', 'unsigned']);
const LITERALS = new Set(['true', 'false', 'NULL']);
const C_TOKEN = /(\/\/[^\n]*|\/\*[\s\S]*?(?:\*\/|$))|("(?:\\.|[^"\\\n])*"?|'(?:\\.|[^'\\\n])*'?)|(\b(?:0x[\da-fA-F]+|\d+(?:\.\d+)?)\b)|([A-Za-z_]\w*)(\s*\()?|([+\-*\/%=<>!&|^~?:]+)|([{}()\[\];,])/g;

function highlightC(src) {
  let out = '', last = 0, m;
  C_TOKEN.lastIndex = 0;
  while ((m = C_TOKEN.exec(src))) {
    out += esc(src.slice(last, m.index));
    last = C_TOKEN.lastIndex;
    if (m[1]) out += `<span class="c">${esc(m[1])}</span>`;
    else if (m[2]) out += `<span class="s">${esc(m[2])}</span>`;
    else if (m[3]) out += `<span class="n">${m[3]}</span>`;
    else if (m[4]) {
      const w = m[4];
      const cls = KEYWORDS.has(w) ? 'k' : TYPES.has(w) ? 't' : LITERALS.has(w) ? 'n' : m[5] ? 'f' : '';
      out += (cls ? `<span class="${cls}">${w}</span>` : w) + esc(m[5] || '');
    }
    else if (m[6]) out += `<span class="o">${esc(m[6])}</span>`;
    else out += `<span class="p">${m[7]}</span>`;
  }
  return out + esc(src.slice(last));
}

/* ---------- Highlighting for stage output (JSON, IR, assembly, DOT) ---------- */
const OUT_TOKEN = /(;[^\n]*|\/\/[^\n]*)|("(?:\\.|[^"\\\n])*")(\s*:)?|(^[ \t]*[\w.$@]+:)|(%?\b[tr]\d+\b|%[a-z]\w*|\b[er]?[a-d]x\b)|(-?\b\d+(?:\.\d+)?\b)|\b(true|false|null)\b/gm;

function highlightOut(text) {
  let out = '', last = 0, m;
  OUT_TOKEN.lastIndex = 0;
  while ((m = OUT_TOKEN.exec(text))) {
    out += esc(text.slice(last, m.index));
    last = OUT_TOKEN.lastIndex;
    const cls = m[1] ? 'c' : m[2] ? (m[3] ? 'key' : 's') : m[4] ? 'l' : m[5] ? 'r' : m[6] ? 'n' : 'v';
    out += `<span class="${cls}">${esc(m[0])}</span>`;
  }
  return out + esc(text.slice(last));
}

/* ---------- Editor behaviour ---------- */
function syncScroll() {
  hlPre.scrollTop = gutter.scrollTop = source.scrollTop;
  hlPre.scrollLeft = source.scrollLeft;
}
function updatePos() {
  const lines = source.value.slice(0, source.selectionStart).split('\n');
  pos.textContent = `Ln ${lines.length}, Col ${lines[lines.length - 1].length + 1}`;
}
function syncEditor() {
  stageIndex = 0;
  result = null;
  nextStageButton.disabled = false;
  nextStageButton.textContent = 'Next stage →';
  hl.innerHTML = highlightC(source.value) + '\n';
  const n = source.value.split('\n').length;
  if (n !== lineCount) {
    lineCount = n;
    gutter.textContent = Array.from({length: n}, (_, i) => i + 1).join('\n');
  }
  syncScroll();
  updatePos();
}
function insert(text) {
  if (!document.execCommand('insertText', false, text)) {
    source.setRangeText(text, source.selectionStart, source.selectionEnd, 'end');
    syncEditor();
  }
}

source.addEventListener('input', syncEditor);
source.addEventListener('scroll', syncScroll);
['keyup', 'click', 'focus'].forEach(e => source.addEventListener(e, updatePos));
source.addEventListener('keydown', event => {
  if (event.key === 'Tab') {
    event.preventDefault();
    insert('    ');
  } else if (event.key === 'Enter' && !event.metaKey && !event.ctrlKey) {
    event.preventDefault();
    const line = source.value.slice(0, source.selectionStart).split('\n').pop();
    insert('\n' + line.match(/^\s*/)[0] + (/\{\s*$/.test(line) ? '    ' : ''));
  }
});

/* ---------- Pipeline output ---------- */
tabs.querySelectorAll('button').forEach((b, i) => b.style.setProperty('--i', i));

function renderStage() {
  if (!result) return;
  if (activeStage === 'diagnostics') {
    const items = result.diagnostics || [];
    output.replaceChildren();
    if (result.ok) {
      const message = document.createElement('div');
      message.className = 'diag ok';
      message.textContent = 'No diagnostics. All compiler stages completed.';
      output.append(message);
    } else {
      for (const diagnostic of items) {
        const location = String(diagnostic).match(/(?:at\s+)(\d+):(\d+)/);
        const message = document.createElement(location ? 'button' : 'div');
        message.className = location ? 'diag diag-link' : 'diag';
        message.textContent = String(diagnostic);
        if (location) {
          const [, line, column] = location;
          message.type = 'button';
          message.addEventListener('click', () => goToSource(Number(line), Number(column)));
        }
        output.append(message);
      }
    }
    return;
  }
  const value = result[activeStage];
  if (activeStage === 'ast' && value != null && typeof value === 'object') {
    output.replaceChildren(renderAstNode(value, 'root'));
    return;
  }
  if (value == null) {
    output.replaceChildren();
    const empty = document.createElement('span');
    empty.className = 'empty';
    empty.textContent = 'No output for this stage.';
    output.append(empty);
  } else {
    output.innerHTML = highlightOut(typeof value === 'string' ? value : JSON.stringify(value, null, 2));
  }
}

function goToSource(line, column) {
  const lines = source.value.split('\n');
  const targetLine = Math.max(1, Math.min(line, lines.length));
  const targetColumn = Math.max(1, Math.min(column, (lines[targetLine - 1] || '').length + 1));
  const offset = lines.slice(0, targetLine - 1).reduce((sum, item) => sum + item.length + 1, 0) + targetColumn - 1;
  source.focus();
  source.setSelectionRange(offset, offset);
  updatePos();
  const lineHeight = parseFloat(getComputedStyle(source).lineHeight) || 24;
  source.scrollTop = Math.max(0, (targetLine - 1) * lineHeight - source.clientHeight / 2);
  syncScroll();
}

function renderAstNode(value, key) {
  const details = document.createElement('details');
  details.className = 'ast-node';
  details.open = key === 'root';
  const summary = document.createElement('summary');
  const label = value && typeof value === 'object' && value.kind ? value.kind : key;
  summary.textContent = `${key}: ${label}`;
  details.append(summary);
  if (value && typeof value === 'object') {
    for (const [childKey, child] of Object.entries(value)) {
      if (childKey === 'kind') continue;
      if (Array.isArray(child)) {
        const group = document.createElement('div');
        group.className = 'ast-group';
        const heading = document.createElement('div');
        heading.className = 'ast-key';
        heading.textContent = `${childKey} (${child.length})`;
        group.append(heading);
        child.forEach((item, index) => group.append(renderAstNode(item, `[${index}]`)));
        details.append(group);
      } else if (child && typeof child === 'object') {
        details.append(renderAstNode(child, childKey));
      } else {
        const leaf = document.createElement('div');
        leaf.className = 'ast-leaf';
        leaf.textContent = `${childKey}: ${String(child)}`;
        details.append(leaf);
      }
    }
  }
  return details;
}

function markTabs() {
  tabs.querySelectorAll('button').forEach(b => {
    const isDiag = b.dataset.stage === 'diagnostics';
    b.classList.toggle('done', isDiag ? !!result.ok : result[b.dataset.stage] != null);
    b.classList.toggle('bad', isDiag && !result.ok);
  });
}
function setActiveTab(stage) {
  activeStage = stage;
  tabs.querySelectorAll('button').forEach(b => b.classList.toggle('active', b.dataset.stage === stage));
}

tabs.addEventListener('click', event => {
  const button = event.target.closest('button[data-stage]');
  if (!button) return;
  setActiveTab(button.dataset.stage);
  renderStage();
});

async function compile() {
  compileButton.disabled = true;
  statusEl.textContent = 'Compiling locally…';
  badge.textContent = 'RUNNING';
  document.body.classList.remove('error', 'success');
  document.body.classList.add('running');
  tabs.querySelectorAll('button').forEach(b => b.classList.remove('done', 'bad'));
  try {
    const response = await fetch('http://127.0.0.1:8765/api/compile', {
      method: 'POST', headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({source: source.value})
    });
    result = await response.json();
    if (!response.ok) throw new Error(result.error || `HTTP ${response.status}`);
    conn.classList.remove('off');
    badge.textContent = result.ok ? 'SUCCESS' : 'ERRORS';
    statusEl.textContent = result.ok ? 'Compilation completed' : 'Compilation failed';
    document.body.classList.add(result.ok ? 'success' : 'error');
    markTabs();
    renderStage();
  } catch (error) {
    result = {ok: false, diagnostics: [`Cannot reach local compiler: ${error.message}`]};
    conn.classList.add('off');
    badge.textContent = 'OFFLINE';
    statusEl.textContent = 'Local API unavailable';
    document.body.classList.add('error');
    markTabs();
    setActiveTab('diagnostics');
    renderStage();
  } finally {
    document.body.classList.remove('running');
    compileButton.disabled = false;
  }
}

$('#next-stage').addEventListener('click', async () => {
  const stage = stageOrder[stageIndex];
  if (!stage) { statusEl.textContent = 'All stages completed'; nextStageButton.disabled = true; return; }
  const button = $('#next-stage');
  button.disabled = true;
  button.textContent = `Stage ${stageIndex + 1}/${stageOrder.length}…`;
  statusEl.textContent = `Running ${stage}…`;
  try {
    const response = await fetch('http://127.0.0.1:8765/api/compile', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body:JSON.stringify({source:source.value,stage})
    });
    const payload = await response.json();
    if (!response.ok) throw new Error(payload.error || `HTTP ${response.status}`);
    if (!payload.ok) { result = {...(result || {}), ...payload, ok:false}; setActiveTab('diagnostics'); badge.textContent='ERRORS'; document.body.classList.add('error'); }
    else { result = {...(result || {}), ...payload}; setActiveTab(stage); badge.textContent=stage.toUpperCase(); document.body.classList.add('success'); stageIndex++; }
    statusEl.textContent = payload.ok ? `Completed ${stage}` : 'Compilation failed';
    markTabs(); renderStage();
    button.textContent = stageIndex >= stageOrder.length ? 'Stages complete' : payload.ok ? `Next: ${stageOrder[stageIndex]} →` : `Retry ${stage} →`;
    button.disabled = stageIndex >= stageOrder.length;
  } catch (error) {
    result = {...(result || {}), ok:false, diagnostics:[`Cannot reach local compiler: ${error.message}`]}; setActiveTab('diagnostics'); renderStage(); badge.textContent='OFFLINE';button.textContent=`Retry ${stage} →`;
  } finally { if(stageIndex < stageOrder.length)button.disabled=false; }
});

/* ---------- Files & shortcuts ---------- */
compileButton.addEventListener('click', compile);
$('#open-file').addEventListener('click', () => $('#file-input').click());
$('#file-input').addEventListener('change', async event => {
  const file = event.target.files[0];
  if (file) {
    source.value = await file.text();
    currentFileName = file.name;
    $('#filename').textContent = currentFileName;
    syncEditor();
    statusEl.textContent = `Loaded ${file.name}`;
  }
  event.target.value = '';
});
$('#save-source').addEventListener('click', () => download(currentFileName, source.value));
$('#copy-output').addEventListener('click', async () => {
  if (!result) return;
  const value = activeStage === 'diagnostics' ? (result.diagnostics || []).join('\n') : result[activeStage];
  if (value == null) return;
  const text = typeof value === 'string' ? value : JSON.stringify(value, null, 2);
  try { await navigator.clipboard.writeText(text); statusEl.textContent = 'Output copied'; }
  catch { statusEl.textContent = 'Clipboard access unavailable'; }
});
$('#download-output').addEventListener('click', () => {
  if (!result) return;
  const value = activeStage === 'diagnostics' ? (result.diagnostics || []).join('\n') : result[activeStage];
  if (value == null) return;
  const ext = {assembly: 'asm', ast_dot: 'dot', ir: 'ir'}[activeStage] || 'txt';
  download(`program.${ext}`, typeof value === 'string' ? value : JSON.stringify(value, null, 2));
});
function download(name, text) {
  let url;
  try {
    url = URL.createObjectURL(new Blob([text], {type: 'text/plain;charset=utf-8'}));
    const link = document.createElement('a');
    link.href = url;
    link.download = name;
    link.click();
    link.remove();
    statusEl.textContent = `Download started: ${name}`;
  } catch (error) {
    statusEl.textContent = `Download failed: ${error.message}`;
  } finally {
    if (url) setTimeout(() => URL.revokeObjectURL(url), 1000);
  }
}
document.addEventListener('keydown', event => {
  if ((event.metaKey || event.ctrlKey) && event.key === 'Enter') { event.preventDefault(); compile(); }
});

syncEditor();
