import { analyseGuide, analyseMode, cutoffBound, GHz, statuses, verifyFrequency } from './engine.mjs';

const byId = id => document.getElementById(id);
const configForm = byId('configuration');
const searchForm = byId('search');
const view = byId('view');
const method = byId('method');
const query = byId('query');
const high = searchForm.elements.high;
const storageKey = 'ect307.waveguide.v1';
const pageSize = 12;

const presets = {
  wr10: { a: 22.86, b: 10.16, f: 10, m: 3, n: 3 },
  wr15: { a: 22.86, b: 10.16, f: 15, m: 3, n: 3 },
  square: { a: 20, b: 20, f: 16, m: 3, n: 3 },
};

let input;
let analysis;
let activeSearch = null;
let results = [];
let page = 0;

function loadState() {
  try {
    return JSON.parse(localStorage.getItem(storageKey)) ?? {};
  } catch {
    return {};
  }
}

function saveState() {
  try {
    localStorage.setItem(storageKey, JSON.stringify({ input, view: view.value, search: activeSearch }));
    byId('save-state').textContent = 'Saved on this device';
  } catch {
    byId('save-state').textContent = 'Browser storage unavailable';
  }
}

function error(id, message = '') {
  const element = byId(id);
  element.textContent = message;
  element.hidden = !message;
}

const names = rows => rows.map(row => row.name).join(', ') || '—';

function summary() {
  byId('total-value').textContent = analysis.rows.length;
  const teCount = analysis.rows.filter(row => row.family === 'TE').length;
  const atCutoff = analysis.rows.filter(row => row.status === 'cutoff').length;
  byId('total-detail').textContent = `${teCount} TE · ${analysis.rows.length - teCount} TM`;
  byId('prop-value').textContent = analysis.propagating.length;
  byId('prop-detail').textContent = `${input.f} GHz${atCutoff ? ` · ${atCutoff} at cutoff` : ''}`;
  byId('dom-value').textContent = names(analysis.dominant);
  byId('dom-detail').textContent = analysis.dominant.length
    ? `Cutoff ${format(analysis.dominant[0].fc / GHz, 4)} GHz` : 'No modes generated';
  byId('extreme-value').textContent = names(analysis.extreme);
  byId('extreme-detail').textContent = analysis.extreme.length ? 'Closest propagating cutoff' : 'No propagating modes';
  byId('first-five').textContent = 'First five by cutoff: ' + names(analysis.rows.slice(0, 5));
}

function setAnalysis(values) {
  const next = analyseGuide(values);
  input = values;
  analysis = next;
  for (const name of ['a', 'b', 'f', 'm', 'n']) configForm.elements[name].value = values[name];
  activeSearch = null;
  results = [];
  view.value = 'all';
  error('config-error');
  error('search-error');
  summary();
  resetPage();
  saveState();
}

function updateSearchFields() {
  const modeSearch = method.value === 'name';
  const isRange = method.value === 'range';
  query.type = modeSearch ? 'text' : 'number';
  query.step = 'any';
  query.placeholder = modeSearch ? 'e.g. TE10' : isRange ? 'e.g. 10' : 'e.g. 15';
  high.disabled = !isRange;
  high.required = isRange;
  byId('high-label').hidden = !isRange;
  byId('query-text').textContent = modeSearch ? 'Mode name' : isRange ? 'Lower limit (GHz)' : 'Frequency (GHz)';
}

function runSearch(search) {
  const { method: kind, query: value, high: upper } = search;
  const f = Number(value);
  switch (kind) {
    case 'name': {
      const name = value.replace(/\s+/g, '').toUpperCase();
      if (!name) throw new Error('Enter a mode name.');
      const row = analysis.rows.find(mode => mode.name === name);
      return row ? [row] : [];
    }
    case 'below':
      return analysis.rows.slice(0, cutoffBound(analysis.rows, verifyFrequency(f)));
    case 'range': {
      const lowerHz = verifyFrequency(f, true);
      const upperHz = verifyFrequency(Number(upper));
      if (lowerHz > upperHz) throw new Error('The upper limit must be at least the lower limit.');
      return analysis.rows.slice(cutoffBound(analysis.rows, lowerHz), cutoffBound(analysis.rows, upperHz, true));
    }
    case 'frequency': {
      const frequency = verifyFrequency(f);
      return analysis.modes.map(mode => analyseMode(mode, frequency))
        .filter(mode => mode.status === 'propagating');
    }
    default:
      throw new Error('Select a search method.');
  }
}

function searchLabel() {
  if (!activeSearch) return '';
  const { method: kind, query: value, high: upper } = activeSearch;
  if (kind === 'name') return `Mode lookup: ${value.toUpperCase()}`;
  if (kind === 'below') return `Cutoffs strictly below ${value} GHz`;
  if (kind === 'range') return `Cutoffs from ${value} to ${upper} GHz, inclusive`;
  return `Propagating at ${value} GHz · Main analysis remains at ${input.f} GHz`;
}

function format(value, digits) {
  if (!Number.isFinite(value)) return '—';
  if (value !== 0 && (Math.abs(value) < 10 ** -digits || Math.abs(value) >= 1e7)) return value.toExponential(3);
  return value.toFixed(digits);
}

const modeHeaders = ['Mode', 'Cutoff (GHz)', 'Status', 'β (rad/m)', 'vₚ (10⁸ m/s)', 'vɡ (10⁸ m/s)', 'Z TE (Ω)', 'Z TM (Ω)'];
const groupHeaders = ['First cutoff (GHz)', 'Modes', 'Group type'];

function modeRow(mode) {
  const frame = document.createElement('tr');
  const values = [
    mode.name, format(mode.fc / GHz, 4), statuses[mode.status],
    format(mode.beta, 2), format(mode.vp / 1e8, 4), format(mode.vg / 1e8, 4),
    format(mode.family === 'TE' ? mode.impedance : undefined, 2),
    format(mode.family === 'TM' ? mode.impedance : undefined, 2),
  ];
  for (const [index, value] of values.entries()) {
    const cell = frame.insertCell();
    if (index === 2) {
      const status = document.createElement('span');
      status.className = 'status ' + mode.status;
      status.textContent = value;
      cell.append(status);
    } else cell.textContent = value;
  }
  return frame;
}

function groupRow(group) {
  const row = document.createElement('tr');
  row.insertCell().textContent = format(group.modes[0].fc / GHz, 4);
  const modes = row.insertCell();
  modes.className = 'group-modes';
  modes.textContent = names(group.modes);
  row.insertCell().textContent = group.identical ? 'Identical' : 'Nearly identical';
  return row;
}

function renderTable() {
  const groups = !activeSearch && view.value === 'groups';
  const rows = activeSearch ? results : groups ? analysis.groups
    : view.value === 'propagating' ? analysis.propagating : analysis.rows;
  const headers = groups ? groupHeaders : modeHeaders;
  const heading = document.createElement('tr');
  for (const title of headers) {
    const th = document.createElement('th');
    th.scope = 'col';
    th.textContent = title;
    heading.append(th);
  }
  byId('table-head').replaceChildren(heading);
  const start = page * pageSize;
  const visible = rows.slice(start, start + pageSize).map(groups ? groupRow : modeRow);
  if (!visible.length) {
    const row = document.createElement('tr');
    const cell = row.insertCell();
    cell.colSpan = headers.length;
    cell.textContent = groups ? 'No identical or nearly identical cutoffs.' : 'No matching modes.';
    visible.push(row);
  }
  byId('table-body').replaceChildren(...visible);
  byId('view-description').textContent = activeSearch ? searchLabel() : groups
    ? 'Adjacent cutoffs are grouped when they differ by 1 MHz or less.'
    : `Sorted by cutoff frequency · Operating point ${input.f} GHz`;
  byId('page-label').textContent = rows.length
    ? `${start + 1}–${Math.min(start + pageSize, rows.length)} of ${rows.length} ${groups ? 'groups' : 'modes'}`
    : groups ? '0 groups' : '0 modes';
  byId('prev').disabled = page === 0;
  byId('next').disabled = start + pageSize >= rows.length;
  byId('clear-search').hidden = !activeSearch;
}

function resetPage() {
  page = 0;
  renderTable();
}

configForm.addEventListener('submit', event => {
  event.preventDefault();
  const values = Object.fromEntries([...new FormData(configForm)].map(([key, value]) => [key, Number(value)]));
  try {
    setAnalysis(values);
  } catch (problem) {
    error('config-error', problem.message);
  }
});

for (const button of document.querySelectorAll('[data-preset]')) {
  button.addEventListener('click', () => setAnalysis(presets[button.dataset.preset]));
}

method.addEventListener('change', () => {
  query.value = '';
  high.value = '';
  updateSearchFields();
  error('search-error');
});

searchForm.addEventListener('submit', event => {
  event.preventDefault();
  const search = { method: method.value, query: query.value.trim(), high: high.value };
  try {
    results = runSearch(search);
    activeSearch = search;
    error('search-error');
    resetPage();
    saveState();
  } catch (problem) {
    error('search-error', problem.message);
  }
});

function clearSearch() {
  activeSearch = null;
  error('search-error');
  resetPage();
  saveState();
}

byId('clear-search').addEventListener('click', () => {
  query.value = '';
  high.value = '';
  clearSearch();
  query.focus();
});
view.addEventListener('change', clearSearch);
byId('prev').addEventListener('click', () => { page--; renderTable(); });
byId('next').addEventListener('click', () => { page++; renderTable(); });

const saved = loadState();
try {
  setAnalysis(saved.input ?? presets.wr10);
} catch {
  setAnalysis(presets.wr10);
}
if (['all', 'propagating', 'groups'].includes(saved.view)) view.value = saved.view;
if (saved.search && Array.from(method.options).some(option => option.value === saved.search.method)) {
  try {
    results = runSearch(saved.search);
    activeSearch = saved.search;
    method.value = activeSearch.method;
    updateSearchFields();
    query.value = activeSearch.query;
    high.value = activeSearch.high;
  } catch {
    activeSearch = null;
  }
}
updateSearchFields();
resetPage();
saveState();
