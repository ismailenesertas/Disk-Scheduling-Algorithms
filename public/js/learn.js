// Öğren sayfası: teori, motorla çözülmüş örnek, sıra tahmini alıştırması, mülakat soruları.
// Örnek ve alıştırma sonuçları her zaman C motorundan alınır.

import { simulate } from './api.js';
import { drawHeadPath, formatNumber } from './charts.js';
import { BOOK_EXAMPLE, randomRequests } from './form.js';

const el = (id) => document.getElementById(id);

let content = null;        // learn.json
let algorithms = [];       // /api/algorithms
let selected = null;       // seçili algoritma id
let example = null;        // { input, result } çözümlü örnek
const quiz = { input: null, picked: [], checked: false };
const INDUSTRY = 'SEKTOR';   // "Sektörde" sekmesinin kimliği

function escapeHtml(text) {
  return String(text).replace(/[&<>"']/g, (ch) => (
    { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[ch]
  ));
}

// "53 → 65 → [199] ⇢ 14" gibi yazı
function pathText(result) {
  return result.head_path.map((p, i) => {
    const label = p.type === 'BOUNDARY' ? `[${p.cylinder}]` : String(p.cylinder);
    if (i === 0) return label;
    return `${p.jump ? ' ⇢ ' : ' → '}${label}`;
  }).join('');
}

export async function initLearn(algorithmList) {
  algorithms = algorithmList;
  if (content === null) {
    try {
      const res = await fetch('data/learn.json');
      content = await res.json();
    } catch (e) {
      el('learn-content').innerHTML = '<div class="alert">Öğrenme içeriği yüklenemedi.</div>';
      return;
    }
    el('learn-intro-title').textContent = content.intro.title;
    el('learn-intro-body').innerHTML =
      content.intro.paragraphs.map((p) => `<p>${escapeHtml(p)}</p>`).join('') +
      `<p><strong>${escapeHtml(content.intro.metric)}</strong></p>`;

    el('learn-tabs').innerHTML = content.algorithms.map((a) =>
      `<button type="button" role="tab" data-id="${a.id}">${a.id}</button>`).join('') +
      `<button type="button" role="tab" data-id="${INDUSTRY}" class="tab-industry">Sektörde</button>`;
    el('learn-tabs').addEventListener('click', (e) => {
      const button = e.target.closest('button[data-id]');
      if (button) selectAlgorithm(button.dataset.id);
    });
  }
  selectAlgorithm(selected || content.algorithms[0].id);
}

function selectAlgorithm(id) {
  selected = id;
  example = null;
  document.querySelectorAll('#learn-tabs button').forEach((b) => {
    b.setAttribute('aria-selected', String(b.dataset.id === id));
  });
  if (id === INDUSTRY) {
    renderIndustry();
    return;
  }
  renderContent();
  newQuiz();
  loadExample();
}

function renderContent() {
  const a = content.algorithms.find((x) => x.id === selected);
  const p = a.properties;

  el('learn-content').innerHTML = `
    <h2>${escapeHtml(a.title)}</h2>
    <p class="idea">${escapeHtml(a.idea)}</p>

    <section class="card">
      <h3 class="card-title">Özellikler</h3>
      <dl class="props">
        <div><dt>Starvation</dt><dd>${escapeHtml(p.starvation)}</dd></div>
        <div><dt>Başlangıç yönü</dt><dd>${escapeHtml(p.direction)}</dd></div>
        <div><dt>Disk sınırına</dt><dd>${escapeHtml(p.boundary)}</dd></div>
        <div><dt>Karmaşıklık</dt><dd>${escapeHtml(p.complexity)}</dd></div>
      </dl>
    </section>

    <section class="card">
      <h3 class="card-title">Çalışma kuralı</h3>
      <ol>${a.rules.map((r) => `<li>${escapeHtml(r)}</li>`).join('')}</ol>
    </section>

    <div class="two-col" style="margin-top:16px">
      <section class="card"><h3 class="card-title">Artıları</h3>
        <ul>${a.pros.map((x) => `<li>${escapeHtml(x)}</li>`).join('')}</ul></section>
      <section class="card"><h3 class="card-title">Eksileri</h3>
        <ul>${a.cons.map((x) => `<li>${escapeHtml(x)}</li>`).join('')}</ul></section>
    </div>

    <section class="card" style="margin-top:16px">
      <h3 class="card-title">Çözümlü örnek <span class="muted small">(kitap örneği, RIGHT, C motorunun sonucu)</span></h3>
      <p class="path-line" id="ex-path">Yükleniyor…</p>
      <p class="muted small" id="ex-total"></p>
      <div class="chart-box"><canvas id="ex-chart" aria-label="Çözümlü örnek kafa yolu"></canvas></div>
    </section>

    <section class="card">
      <h3 class="card-title">Kendini dene: servis sırasını tahmin et</h3>
      <div id="quiz"></div>
    </section>

    <h3 class="section-title">Mülakat soruları</h3>
    ${a.questions.map((q, i) => `
      <details class="qa">
        <summary>${i + 1}. ${escapeHtml(q.q)}</summary>
        <p>${escapeHtml(q.a)}</p>
      </details>`).join('')}
  `;
}

// Gerçek sistemlerde kullanılan zamanlayıcılar (kaynaklı bilgi, hesaplama yok)
function renderIndustry() {
  const ind = content.industry;

  el('learn-content').innerHTML = `
    <h2>${escapeHtml(ind.title)}</h2>
    ${ind.intro.map((p) => `<p class="idea">${escapeHtml(p)}</p>`).join('')}

    <div class="industry-list">
      ${ind.items.map((it) => `
        <section class="card industry-item">
          <h3 class="card-title"><span class="mono">${escapeHtml(it.name)}</span></h3>
          <dl class="industry-facts">
            <dt>Nerede</dt><dd>${escapeHtml(it.where)}</dd>
            <dt>Nasıl çalışır</dt><dd>${escapeHtml(it.how)}</dd>
            <dt>Derste gördüğümüzle bağlantısı</dt><dd>${escapeHtml(it.link)}</dd>
          </dl>
          <a class="small" href="${escapeHtml(it.source)}" target="_blank" rel="noopener">Kaynak ↗</a>
        </section>`).join('')}
    </div>

    <section class="card">
      <h3 class="card-title">Simülatördeki algoritmalar gerçekte nerede?</h3>
      <div class="table-wrap">
        <table class="data">
          <thead><tr><th>Ders kitabı</th><th>Gerçek sistemdeki karşılığı</th></tr></thead>
          <tbody>${ind.mapping.map(([a, b]) =>
            `<tr><td><strong>${escapeHtml(a)}</strong></td><td>${escapeHtml(b)}</td></tr>`).join('')}</tbody>
        </table>
      </div>
    </section>

    <section class="card">
      <h3 class="card-title">${escapeHtml(ind.tryIt.title)}</h3>
      <pre class="terminal"><code>$ ${escapeHtml(ind.tryIt.command)}</code></pre>
      <p class="muted small">${escapeHtml(ind.tryIt.note)}</p>
    </section>

    <h3 class="section-title">Mülakat soruları</h3>
    ${ind.questions.map((q, i) => `
      <details class="qa">
        <summary>${i + 1}. ${escapeHtml(q.q)}</summary>
        <p>${escapeHtml(q.a)}</p>
      </details>`).join('')}

    <h3 class="section-title">Kaynaklar</h3>
    <ul class="sources">
      ${ind.sources.map(([title, url]) =>
        `<li><a href="${escapeHtml(url)}" target="_blank" rel="noopener">${escapeHtml(title)}</a></li>`).join('')}
    </ul>
  `;
}

async function loadExample() {
  const id = selected;
  try {
    const data = await simulate(BOOK_EXAMPLE, id);
    if (id !== selected) return;   // bu arada başka sekmeye geçildiyse çizme
    example = { input: data.input, result: data.result };
    el('ex-path').textContent = pathText(data.result);
    el('ex-total').textContent =
      `Toplam ${data.result.total_head_movement} silindir · ortalama ` +
      `${formatNumber(data.result.average_head_movement)} · [x] disk sınırı, ⇢ dairesel geçiş`;
    redrawLearn();
  } catch (err) {
    el('ex-path').textContent = err.message;
  }
}

export function redrawLearn() {
  if (example && el('ex-chart')) {
    drawHeadPath(el('ex-chart'), example.result, example.input, { mini: true });
  }
}

// ---------- tahmin alıştırması ----------

function newQuiz() {
  const info = algorithms.find((a) => a.id === selected);
  const usesDirection = info ? info.usesDirection : true;

  // 0-99 arası, kafadan ve birbirinden farklı 6 istek
  const head = 10 + Math.floor(Math.random() * 80);
  const requests = [];
  while (requests.length < 6) {
    const r = randomRequests(1, 0, 99)[0];
    if (r !== head && !requests.includes(r)) requests.push(r);
  }
  const direction = usesDirection && Math.random() < 0.5 ? 'LEFT' : 'RIGHT';

  quiz.input = { min: 0, max: 99, head, direction, requests };
  quiz.picked = [];
  quiz.checked = false;
  renderQuiz();
}

function renderQuiz(resultHtml = '', marks = null) {
  const q = quiz.input;
  const info = algorithms.find((a) => a.id === selected);
  const showDir = !info || info.usesDirection;

  const pool = q.requests.map((r, i) =>
    `<button type="button" class="chip" data-i="${i}" ${quiz.picked.includes(i) || quiz.checked ? 'disabled' : ''}>${r}</button>`
  ).join('');

  const answer = quiz.picked.map((i, k) => {
    const cls = marks ? (marks[k] ? 'ok' : 'bad') : '';
    return `<span class="chip ${cls}">${q.requests[i]}</span>`;
  }).join('<span class="chip-sep">→</span>');

  el('quiz').innerHTML = `
    <div class="quiz-problem">
      <span>Disk: <strong>0–99</strong></span>
      <span>Kafa: <strong>${q.head}</strong></span>
      ${showDir ? `<span>Yön: <strong>${q.direction}</strong></span>` : ''}
      <span>Algoritma: <strong>${selected}</strong></span>
    </div>
    <p class="muted small">İstekler geliş sırasıyla aşağıda. Servis edileceği sırayla tıklayın.</p>
    <div class="chips quiz-pool">${pool}</div>
    <div class="chips quiz-answer">${answer || '<span class="muted small">Tahmininiz burada görünecek</span>'}</div>
    <div class="quiz-actions">
      <button type="button" class="button small" id="quiz-undo" ${quiz.picked.length === 0 || quiz.checked ? 'disabled' : ''}>Geri al</button>
      <button type="button" class="button small primary" id="quiz-check" ${quiz.picked.length !== q.requests.length || quiz.checked ? 'disabled' : ''}>Kontrol et</button>
      <button type="button" class="button small ghost" id="quiz-new">Yeni soru</button>
    </div>
    <div class="quiz-result">${resultHtml}</div>`;

  el('quiz').querySelectorAll('.quiz-pool .chip').forEach((b) => {
    b.addEventListener('click', () => {
      quiz.picked.push(Number(b.dataset.i));
      renderQuiz();
    });
  });
  el('quiz-undo').addEventListener('click', () => { quiz.picked.pop(); renderQuiz(); });
  el('quiz-new').addEventListener('click', newQuiz);
  el('quiz-check').addEventListener('click', checkQuiz);
}

async function checkQuiz() {
  try {
    const data = await simulate(quiz.input, selected);
    const correct = data.result.service_order;
    const guess = quiz.picked.map((i) => quiz.input.requests[i]);
    const marks = guess.map((g, k) => g === correct[k]);
    const right = marks.filter(Boolean).length;
    quiz.checked = true;

    const html = `
      <p><strong>${right}/${correct.length}</strong> doğru.
      ${right === correct.length ? 'Tebrikler, sıra tamamen doğru!' : ''}</p>
      <p class="path-line">Doğru yol: ${escapeHtml(pathText(data.result))}</p>
      <p class="muted small">Toplam kafa hareketi: ${data.result.total_head_movement} silindir</p>`;
    renderQuiz(html, marks);
  } catch (err) {
    renderQuiz(`<div class="alert">${escapeHtml(err.message)}</div>`);
  }
}
