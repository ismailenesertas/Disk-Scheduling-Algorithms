// Sayfa yönetimi: sekmeler, form, simülasyon ve karşılaştırma ekranları.

import { getAlgorithms, simulate, compare } from './api.js';
import { drawHeadPath, drawCompareBars, formatNumber } from './charts.js';
import { BOOK_EXAMPLE, fillForm, fillRandom, readForm, restoreForm } from './form.js';
import { initLearn, redrawLearn } from './learn.js';
import { load, save } from './storage.js';
import { initTheme } from './theme.js';

const el = (id) => document.getElementById(id);

const state = {
  view: 'dashboard',
  algorithms: [],
  sim: null,       // { input, result }
  step: 0,
  cmp: null        // { input, results }
};

const ROUTES = { '#/simulate': 'simulate', '#/compare': 'compare', '#/learn': 'learn' };

// ---------- yardımcılar ----------

function escapeHtml(text) {
  return String(text).replace(/[&<>"']/g, (ch) => (
    { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[ch]
  ));
}

function showError(message) {
  const box = el('form-error');
  box.textContent = message;
  box.hidden = !message;
}

function directionText(input) {
  return input.direction === 'LEFT' ? '◀ LEFT' : 'RIGHT ▶';
}

function inputSummary(input) {
  return `Disk ${input.min_cylinder}–${input.max_cylinder} · kafa ${input.initial_head} · ` +
    `${directionText(input)} · ${input.requests.length} istek`;
}

// ---------- sekmeler ----------

function showView() {
  state.view = ROUTES[location.hash] || 'dashboard';

  el('view-dashboard').hidden = state.view !== 'dashboard';
  el('view-learn').hidden = state.view !== 'learn';
  el('workspace').hidden = state.view !== 'simulate' && state.view !== 'compare';
  el('view-simulate').hidden = state.view !== 'simulate';
  el('view-compare').hidden = state.view !== 'compare';

  document.querySelectorAll('.nav a').forEach((a) => {
    if (a.dataset.route === state.view) a.setAttribute('aria-current', 'page');
    else a.removeAttribute('aria-current');
  });

  // karşılaştırmada algoritma seçimi gerekmiyor
  el('algo-field').hidden = state.view === 'compare';
  el('btn-run').textContent = state.view === 'compare' ? 'Karşılaştır' : 'Simülasyonu çalıştır';
  showError('');

  // grafikler gizliyken boyut alamadığı için görünür olunca yeniden çiz
  if (state.view === 'simulate') renderSimulation();
  if (state.view === 'compare') renderComparison();
  if (state.view === 'learn') initLearn(state.algorithms);
  if (state.view === 'dashboard') renderLastRun();
}

// ---------- genel bakış ----------

function renderAlgorithmCards() {
  const box = el('algorithm-cards');
  box.innerHTML = state.algorithms.map((a) => `
    <article class="card algo-card">
      <h3><span class="mono">${escapeHtml(a.id)}</span> ${escapeHtml(a.name)}</h3>
      <p>${escapeHtml(a.summary)}</p>
      <div class="tags">
        <span class="tag">${a.usesDirection ? 'Yön kullanır' : 'Yön kullanmaz'}</span>
        <span class="tag">Zaman ${escapeHtml(a.time)}</span>
      </div>
    </article>`).join('');

  el('f-algorithm').innerHTML = state.algorithms
    .map((a) => `<option value="${escapeHtml(a.id)}">${escapeHtml(a.id)} — ${escapeHtml(a.name)}</option>`)
    .join('');
}

function renderLastRun() {
  const last = load('disksim-last-run');
  const box = el('last-run');
  if (!last) {
    box.innerHTML = '<p class="muted">Henüz simülasyon çalıştırılmadı.</p>' +
      '<a class="button small" href="#/simulate">İlk simülasyonu çalıştır</a>';
    return;
  }
  box.innerHTML = `
    <div class="last-run">
      <span class="eyebrow">${escapeHtml(last.algorithm)}</span>
      <span class="big">${escapeHtml(last.total)} <span class="muted small">silindir toplam hareket</span></span>
      <span class="muted small">Ortalama ${escapeHtml(last.average)} · ${escapeHtml(last.summary)}</span>
      <a class="button small" href="#/simulate">Simülasyona dön</a>
    </div>`;
}

// ---------- simülasyon ----------

function stepNote(step, toPoint) {
  if (step.jump) return '<span class="note-jump">Dairesel geçiş</span>';
  if (toPoint.type === 'BOUNDARY') return '<span class="note-bnd">Disk sınırı</span>';
  if (step.distance === 0) return 'Aynı silindir';
  return '';
}

function renderSimulation() {
  if (!state.sim) {
    el('sim-empty').hidden = false;
    el('sim-result').hidden = true;
    return;
  }
  el('sim-empty').hidden = true;
  el('sim-result').hidden = false;

  const { input, result } = state.sim;
  const info = state.algorithms.find((a) => a.id === result.algorithm);

  el('sim-subtitle').textContent = inputSummary(input);
  el('sim-title').textContent = info ? `${info.id} — ${info.name}` : result.algorithm;
  el('st-total').textContent = result.total_head_movement;
  el('st-avg').textContent = formatNumber(result.average_head_movement);
  el('st-count').textContent = result.service_count;
  el('st-path').textContent = result.path_count;

  // servis sırası
  const chips = [`<span class="chip start" title="Başlangıç">${input.initial_head}</span>`];
  for (const c of result.service_order) {
    chips.push('<span class="chip-sep">→</span>', `<span class="chip">${c}</span>`);
  }
  el('service-order').innerHTML = chips.join('');

  // adım tablosu
  let sum = 0;
  el('steps-body').innerHTML = result.steps.map((s, i) => {
    sum += s.distance;
    const cls = i + 1 > state.step ? 'future' : (i + 1 === state.step ? 'current' : '');
    return `<tr class="${cls}">
      <td>${i + 1}</td><td>${s.from}</td><td>${s.to}</td>
      <td class="num">${s.distance}</td><td class="num">${sum}</td>
      <td>${stepNote(s, result.head_path[i + 1])}</td></tr>`;
  }).join('') || '<tr><td colspan="6" class="muted">Kuyruk boş, kafa hareket etmedi.</td></tr>';

  // adım kaydırıcısı
  const range = el('step-range');
  range.max = result.path_count - 1;
  range.value = state.step;
  const moved = result.steps.slice(0, state.step).reduce((t, s) => t + s.distance, 0);
  el('step-label').textContent = `Adım ${state.step}/${result.path_count - 1} · ${moved} silindir`;

  drawHeadPath(el('path-chart'), result, input, { upTo: state.step });
}

function setStep(step) {
  if (!state.sim) return;
  const max = state.sim.result.path_count - 1;
  state.step = Math.min(max, Math.max(0, step));
  renderSimulation();
}

// ---------- karşılaştırma ----------

function renderComparison() {
  if (!state.cmp) {
    el('cmp-empty').hidden = false;
    el('cmp-result').hidden = true;
    return;
  }
  el('cmp-empty').hidden = true;
  el('cmp-result').hidden = false;

  const { input, results } = state.cmp;
  el('cmp-subtitle').textContent = inputSummary(input);

  const best = Math.min(...results.map((r) => r.total_head_movement));

  el('cmp-body').innerHTML = results.map((r) => {
    const boundary = r.head_path.filter((p) => p.type === 'BOUNDARY').length;
    const jumps = r.steps.filter((s) => s.jump).length;
    const diff = best === 0 ? 0 : Math.round(((r.total_head_movement - best) / best) * 100);
    const isBest = r.total_head_movement === best;
    return `<tr>
      <td><strong>${r.algorithm}</strong>${isBest ? '<span class="badge">en az</span>' : ''}</td>
      <td class="num">${r.total_head_movement}</td>
      <td class="num">${formatNumber(r.average_head_movement)}</td>
      <td class="num">${isBest ? '—' : `+${diff}%`}</td>
      <td class="num">${boundary}</td>
      <td class="num">${jumps}</td></tr>`;
  }).join('');

  const winners = results.filter((r) => r.total_head_movement === best).map((r) => r.algorithm);
  let note = `En az hareket: ${winners.join(', ')}.`;
  if (winners.includes('SSTF')) {
    note += ' SSTF en az hareketi yapsa bile starvation riski taşıdığını unutmayın.';
  }
  el('cmp-note').textContent = note;

  drawCompareBars(el('cmp-chart'), results);

  // küçük grafikler (her algoritmanın kafa yolu, aynı x ölçeği)
  const box = el('cmp-multiples');
  box.innerHTML = results.map((r, i) => `
    <section class="card">
      <div class="multiple-head"><strong>${r.algorithm}</strong><span>${r.total_head_movement} silindir</span></div>
      <div class="chart-box"><canvas id="mini-${i}" aria-label="${r.algorithm} kafa yolu"></canvas></div>
    </section>`).join('');
  results.forEach((r, i) => drawHeadPath(el(`mini-${i}`), r, input, { mini: true }));
}

// ---------- form gönderme ----------

async function onSubmit(event) {
  event.preventDefault();
  const { input, errors } = readForm();
  if (errors.length > 0) {
    showError(errors[0]);
    return;
  }
  showError('');

  const button = el('btn-run');
  button.disabled = true;
  try {
    if (state.view === 'compare') {
      const data = await compare(input);
      state.cmp = { input: data.input, results: data.results };
      renderComparison();
    } else {
      const data = await simulate(input, el('f-algorithm').value);
      state.sim = { input: data.input, result: data.result };
      state.step = data.result.path_count - 1;   // başta tüm yol görünsün
      save('disksim-last-run', {
        algorithm: data.result.algorithm,
        total: data.result.total_head_movement,
        average: formatNumber(data.result.average_head_movement),
        summary: inputSummary(data.input)
      });
      renderSimulation();
    }
  } catch (err) {
    showError(err.message);
  } finally {
    button.disabled = false;
  }
}

// ---------- başlangıç ----------

function redrawCharts() {
  if (state.view === 'simulate') renderSimulation();
  if (state.view === 'compare') renderComparison();
  if (state.view === 'learn') redrawLearn();
}

async function start() {
  initTheme(redrawCharts);
  restoreForm();

  el('params-form').addEventListener('submit', onSubmit);
  el('btn-example').addEventListener('click', () => { fillForm(BOOK_EXAMPLE); showError(''); });
  el('btn-random').addEventListener('click', () => showError(fillRandom() || ''));
  el('step-range').addEventListener('input', (e) => setStep(Number(e.target.value)));
  el('step-prev').addEventListener('click', () => setStep(state.step - 1));
  el('step-next').addEventListener('click', () => setStep(state.step + 1));
  window.addEventListener('hashchange', showView);

  try {
    const data = await getAlgorithms();
    state.algorithms = data.algorithms;
    renderAlgorithmCards();
  } catch (err) {
    el('algorithm-cards').innerHTML = `<div class="alert">${escapeHtml(err.message)}</div>`;
  }
  showView();
}

start();
