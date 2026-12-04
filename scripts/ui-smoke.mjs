// Arayüz duman testi: sunucuyu başlatır, headless Chrome/Edge ile sayfaları
// gerçekten kullanır ve ekrandaki değerleri kontrol eder.
// Tarayıcı bulunamazsa test atlanır (çıkış kodu 0).
//
// Kullanım: node scripts/ui-smoke.mjs

import { spawn } from 'node:child_process';
import { existsSync, mkdtempSync, rmSync } from 'node:fs';
import { createRequire } from 'node:module';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const require = createRequire(import.meta.url);
const { createApp } = require(join(root, 'server', 'src', 'app.js'));

const BROWSERS = [
  process.env.CHROME_PATH,
  'C:/Program Files/Google/Chrome/Application/chrome.exe',
  'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
  'C:/Program Files/Microsoft/Edge/Application/msedge.exe',
  '/usr/bin/google-chrome',
  '/usr/bin/chromium',
  '/usr/bin/chromium-browser',
  '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
].filter(Boolean);

const browserPath = BROWSERS.find((p) => existsSync(p));
if (!browserPath) {
  console.log('UI duman testi ATLANDI: Chrome veya Edge bulunamadı (CHROME_PATH ile belirtebilirsiniz).');
  process.exit(0);
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// ---------- sunucu ----------
const server = await new Promise((resolve) => {
  const s = createApp().listen(0, '127.0.0.1', () => resolve(s));
});
const BASE = `http://127.0.0.1:${server.address().port}/`;

// ---------- tarayıcı ----------
const profile = mkdtempSync(join(tmpdir(), 'disksim-ui-'));
const port = 9300 + Math.floor(Math.random() * 500);
const browser = spawn(browserPath, [
  '--headless=new', `--remote-debugging-port=${port}`, `--user-data-dir=${profile}`,
  '--no-first-run', '--disable-gpu', 'about:blank'
], { stdio: 'ignore' });

let passed = 0;
let failed = 0;
const pageErrors = [];

function cleanup() {
  browser.kill();
  server.close();
  // tarayıcı dosyaları bırakana kadar biraz bekleyip profili sil
  setTimeout(() => {
    try { rmSync(profile, { recursive: true, force: true }); } catch (e) { /* önemli değil */ }
  }, 500);
}

let targets = [];
for (let i = 0; i < 60 && targets.length === 0; i++) {
  try {
    targets = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).filter((t) => t.type === 'page');
  } catch (e) { /* tarayıcı henüz hazır değil */ }
  if (targets.length === 0) await sleep(250);
}
if (targets.length === 0) {
  console.log('UI duman testi BAŞARISIZ: tarayıcıya bağlanılamadı.');
  cleanup();
  process.exit(1);
}

const ws = new WebSocket(targets[0].webSocketDebuggerUrl);
await new Promise((r) => ws.addEventListener('open', r));

let nextId = 0;
const waiting = new Map();
ws.addEventListener('message', (e) => {
  const msg = JSON.parse(e.data);
  if (msg.id && waiting.has(msg.id)) {
    waiting.get(msg.id)(msg);
    waiting.delete(msg.id);
  }
  if (msg.method === 'Runtime.exceptionThrown') {
    pageErrors.push(msg.params.exceptionDetails.exception?.description || 'exception');
  }
  if (msg.method === 'Runtime.consoleAPICalled' && msg.params.type === 'error') {
    pageErrors.push(msg.params.args.map((a) => a.value ?? a.description).join(' '));
  }
});

function send(method, params = {}) {
  return new Promise((resolve) => {
    const id = ++nextId;
    waiting.set(id, resolve);
    ws.send(JSON.stringify({ id, method, params }));
  });
}

async function evaluate(expression) {
  const res = await send('Runtime.evaluate', { expression, awaitPromise: true, returnByValue: true });
  return res.result?.result?.value;
}

// koşul doğru olana kadar bekle
async function waitFor(expression, timeout = 5000) {
  const end = Date.now() + timeout;
  while (Date.now() < end) {
    if (await evaluate(`Boolean(${expression})`)) return true;
    await sleep(100);
  }
  return false;
}

async function open(hash, theme = 'dark') {
  await send('Page.navigate', { url: BASE });
  await waitFor('document.readyState === "complete"');
  await evaluate(`localStorage.setItem('disksim-theme', '${theme}')`);
  await send('Page.navigate', { url: `${BASE}?r=${Math.random()}${hash}` });
  await waitFor('document.readyState === "complete"');
  await waitFor('document.querySelectorAll("#f-algorithm option").length === 6');
}

async function check(name, expression, timeout) {
  const ok = await waitFor(expression, timeout);
  if (ok) {
    passed++;
    console.log(`  OK    ${name}`);
  } else {
    failed++;
    console.log(`  FAIL  ${name}`);
  }
}

const text = (id) => `document.getElementById('${id}').textContent.trim()`;
const runExample = (alg) => `(() => {
  document.getElementById('btn-example').click();
  document.getElementById('f-algorithm').value = '${alg}';
  document.getElementById('btn-run').click();
  return true; })()`;

await send('Runtime.enable');
await send('Page.enable');
await send('Emulation.setDeviceMetricsOverride', { width: 1440, height: 900, deviceScaleFactor: 1, mobile: false });

console.log('\n[UI DUMAN TESTİ]');

// Genel bakış
await open('#/');
await check('genel bakış: 6 algoritma kartı', 'document.querySelectorAll("#algorithm-cards .algo-card").length === 6');
await check('koyu tema uygulandı', 'document.documentElement.dataset.theme === "dark"');

// Simülasyon
await open('#/simulate');
await evaluate(runExample('C-SCAN'));
await check('C-SCAN toplam 382', `${text('st-total')} === "382"`);
await check('C-SCAN ortalama 47.75', `${text('st-avg')} === "47.75"`);
await check('adım tablosu 10 satır', 'document.querySelectorAll("#steps-body tr").length === 10');
await check('dairesel geçiş notu var', 'document.getElementById("steps-body").textContent.includes("Dairesel geçiş")');
await check('grafik çizildi', 'document.getElementById("path-chart").width > 0');
await evaluate(`(() => { const r = document.getElementById('step-range'); r.value = 4; r.dispatchEvent(new Event('input')); return true; })()`);
await check('adım kaydırıcısı: adım 4 = 69 silindir', `${text('step-label')} === "Adım 4/10 · 69 silindir"`);

// İstemci tarafı doğrulama
await evaluate(`(() => { document.getElementById('f-head').value = '500'; document.getElementById('btn-run').click(); return true; })()`);
await check('geçersiz kafa konumu hata gösterir', '!document.getElementById("form-error").hidden');

// Karşılaştırma
await open('#/compare');
await evaluate(`(() => { document.getElementById('btn-example').click(); document.getElementById('btn-run').click(); return true; })()`);
await check('karşılaştırma tablosu 6 satır', 'document.querySelectorAll("#cmp-body tr").length === 6');
await check('toplamlar 640/236/331/382/299/322',
  '[...document.querySelectorAll("#cmp-body tr td:nth-child(2)")].map((t) => t.textContent).join() === "640,236,331,382,299,322"');
await check('6 küçük grafik', 'document.querySelectorAll("#cmp-multiples canvas").length === 6');

// Öğren
await open('#/learn', 'light');
await check('öğren: 6 algoritma + Sektörde sekmesi', 'document.querySelectorAll("#learn-tabs button").length === 7');
await check('FCFS çözümlü örnek 640', 'document.getElementById("ex-total")?.textContent.includes("640")');
await evaluate(`document.querySelector('#learn-tabs button[data-id="C-LOOK"]').click()`);
await check('C-LOOK çözümlü örnek 322', 'document.getElementById("ex-total")?.textContent.includes("322")');
await evaluate(`(() => { for (let k = 0; k < 6; k++) document.querySelector('.quiz-pool .chip:not([disabled])').click(); document.getElementById('quiz-check').click(); return true; })()`);
await check('tahmin alıştırması sonuç verdi', '/\\d\\/6/.test(document.querySelector(".quiz-result").textContent)');

await evaluate(`document.querySelector('#learn-tabs button[data-id="SEKTOR"]').click()`);
await check('Sektörde: 5 zamanlayıcı kartı ve kaynaklar',
  'document.querySelectorAll(".industry-item").length === 5 && document.querySelectorAll(".sources a").length > 0');

// Tema değiştirme
await evaluate(`document.getElementById('theme-toggle').click()`);
await check('tema düğmesi koyuya geçirir', 'document.documentElement.dataset.theme === "dark"');

// Telefon genişliğinde yatay taşma olmamalı
await send('Emulation.setDeviceMetricsOverride', { width: 390, height: 844, deviceScaleFactor: 1, mobile: true });
await open('#/simulate');
await evaluate(runExample('LOOK'));
await check('390px: LOOK toplam 299', `${text('st-total')} === "299"`);
await check('390px: yatay taşma yok', 'document.documentElement.scrollWidth <= window.innerWidth');

if (pageErrors.length > 0) {
  failed++;
  console.log('  FAIL  sayfa hataları:', pageErrors);
} else {
  passed++;
  console.log('  OK    konsolda hata yok');
}

console.log(`\n${passed + failed} kontrol, ${passed} başarılı, ${failed} başarısız`);
ws.close();
cleanup();
setTimeout(() => process.exit(failed === 0 ? 0 : 1), 700);
