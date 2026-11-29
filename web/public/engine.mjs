const C = 299792458;
const ETA = 376.730313;
export const GHz = 1e9;
export const statuses = { propagating: 'Propagating', cutoff: 'At cutoff', evanescent: 'Evanescent' };

export function equalFrequency(a, b) {
  return Math.abs(a - b) <= 1e-12 * Math.max(a, b);
}

export function verifyInputs({ a, b, f, m, n }) {
  if (!Number.isFinite(a) || !Number.isFinite(b) || a < b || b < 1e-290) {
    throw new Error('Enter positive dimensions with a ≥ b.');
  }
  verifyFrequency(f);
  if (![m, n].every(index => Number.isInteger(index) && index >= 0 && index <= 100)) {
    throw new Error('Mode limits must be whole numbers from 0 to 100.');
  }
}

export function verifyFrequency(f, allowZero = false) {
  if (!Number.isFinite(f * GHz) || f < 0 || (!allowZero && f === 0)) {
    throw new Error(allowZero ? 'Enter a nonnegative frequency in GHz.' : 'Enter a positive frequency in GHz.');
  }
  return f * GHz;
}

function compare(a, b) {
  return a.fc - b.fc || (a.family === b.family ? 0 : a.family === 'TE' ? -1 : 1)
    || a.m - b.m || a.n - b.n;
}

function mergeSort(modes) {
  const buffer = new Array(modes.length);
  function sort(left, right) {
    if (right - left < 2) return;
    const mid = left + Math.floor((right - left) / 2);
    sort(left, mid);
    sort(mid, right);
    let i = left;
    let j = mid;
    for (let k = left; k < right; k++) {
      buffer[k] = j === right || (i < mid && compare(modes[i], modes[j]) <= 0)
        ? modes[i++] : modes[j++];
    }
    for (let k = left; k < right; k++) modes[k] = buffer[k];
  }
  sort(0, modes.length);
}

export function analyseMode(mode, f) {
  const { fc, family } = mode;
  if (equalFrequency(f, fc)) return { ...mode, status: 'cutoff' };
  if (f < fc) return { ...mode, status: 'evanescent' };
  const s = Math.sqrt(((f - fc) / f) * (1 + fc / f));
  return { ...mode, status: 'propagating', beta: ((2 * Math.PI) / C) * f * s,
    vp: C / s, vg: C * s, impedance: family === 'TE' ? ETA / s : ETA * s };
}

export function analyseGuide(input) {
  verifyInputs(input);
  const { a, b, f, m, n } = input;
  const modes = [];
  for (let i = 0; i <= m; i++) {
    for (let j = 0; j <= n; j++) {
      if (i === 0 && j === 0) continue;
      const fc = C / 2 * Math.hypot(i / (a / 1000), j / (b / 1000));
      const indices = i < 10 && j < 10 ? `${i}${j}` : `(${i},${j})`;
      modes.push({ family: 'TE', m: i, n: j, fc, name: 'TE' + indices });
      if (i && j) modes.push({ family: 'TM', m: i, n: j, fc, name: 'TM' + indices });
    }
  }
  mergeSort(modes);
  const rows = modes.map(mode => analyseMode(mode, f * GHz));
  const propagating = rows.filter(mode => mode.status === 'propagating');
  const highest = propagating.at(-1)?.fc;
  const first = rows[0]?.fc;
  const groups = [];
  for (let i = 0; i < rows.length;) {
    let end = i + 1;
    while (end < rows.length && rows[end].fc - rows[end - 1].fc <= 1e6) end++;
    if (end - i > 1) groups.push({ modes: rows.slice(i, end), identical: equalFrequency(rows[i].fc, rows[end - 1].fc) });
    i = end;
  }
  return { modes, rows, propagating, groups, dominant: rows.filter(mode => equalFrequency(mode.fc, first)),
    extreme: propagating.filter(mode => equalFrequency(mode.fc, highest)) };
}

export function cutoffBound(modes, target, upper = false) {
  let left = 0;
  let right = modes.length;
  while (left < right) {
    const mid = left + Math.floor((right - left) / 2);
    const fc = modes[mid].fc;
    const same = equalFrequency(fc, target);
    if (upper ? fc < target || same : fc < target && !same) left = mid + 1;
    else right = mid;
  }
  return left;
}
