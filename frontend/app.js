const source = document.querySelector('#source');
const output = document.querySelector('#output');
const status = document.querySelector('#status');
const badge = document.querySelector('#badge');
const compileButton = document.querySelector('#compile');
let result = null;
let activeStage = 'diagnostics';

function renderStage() {
  if (!result) return;
  if (activeStage === 'diagnostics') output.textContent = result.ok ? 'No diagnostics. All compiler stages completed.' : result.diagnostics.join('\n');
  else {
    const value = result[activeStage];
    output.textContent = value == null ? 'No output for this stage.' : typeof value === 'string' ? value : JSON.stringify(value, null, 2);
  }
}

document.querySelector('#tabs').addEventListener('click', event => {
  const button = event.target.closest('button[data-stage]');
  if (!button) return;
  activeStage = button.dataset.stage;
  document.querySelectorAll('#tabs button').forEach(item => item.classList.toggle('active', item === button));
  renderStage();
});

async function compile() {
  compileButton.disabled = true;
  status.textContent = 'Compiling locally…';
  badge.textContent = 'RUNNING';
  document.body.classList.remove('error', 'success');
  try {
    const response = await fetch('http://127.0.0.1:8765/api/compile', {
      method: 'POST', headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({source: source.value})
    });
    result = await response.json();
    if (!response.ok) throw new Error(result.error || `HTTP ${response.status}`);
    badge.textContent = result.ok ? 'SUCCESS' : 'ERRORS';
    status.textContent = result.ok ? 'Compilation completed' : 'Compilation failed';
    document.body.classList.add(result.ok ? 'success' : 'error');
    renderStage();
  } catch (error) {
    result = {ok: false, diagnostics: [`Cannot reach local compiler: ${error.message}`]};
    badge.textContent = 'OFFLINE';
    status.textContent = 'Local API unavailable';
    document.body.classList.add('error');
    activeStage = 'diagnostics';
    document.querySelectorAll('#tabs button').forEach(item => item.classList.toggle('active', item.dataset.stage === activeStage));
    renderStage();
  } finally {
    compileButton.disabled = false;
  }
}

compileButton.addEventListener('click', compile);
document.querySelector('#open-file').addEventListener('click', () => document.querySelector('#file-input').click());
document.querySelector('#file-input').addEventListener('change', async event => {
  const file = event.target.files[0];
  if (file) { source.value = await file.text(); status.textContent = `Loaded ${file.name}`; }
  event.target.value = '';
});
document.querySelector('#save-source').addEventListener('click', () => download('program.mc', source.value));
document.querySelector('#download-output').addEventListener('click', () => {
  if (!result) return;
  const value = activeStage === 'diagnostics' ? result.diagnostics.join('\n') : result[activeStage];
  if (value != null) download(`program.${activeStage === 'assembly' ? 'asm' : activeStage === 'ast_dot' ? 'dot' : activeStage === 'ir' ? 'ir' : 'txt'}`, typeof value === 'string' ? value : JSON.stringify(value, null, 2));
});
function download(name, text) {
  const url = URL.createObjectURL(new Blob([text], {type: 'text/plain;charset=utf-8'}));
  const link = document.createElement('a'); link.href = url; link.download = name; link.click(); URL.revokeObjectURL(url);
}
document.addEventListener('keydown', event => {
  if ((event.metaKey || event.ctrlKey) && event.key === 'Enter') compile();
});
