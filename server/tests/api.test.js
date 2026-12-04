// Gerçek C motoru ile uçtan uca API testleri.
// Önce engine klasöründe "mingw32-make" ile disksim derlenmiş olmalı.

const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');

const { createApp } = require('../src/app');
const { DEFAULT_ENGINE } = require('../src/engine');

const STD = { min: 0, max: 199, head: 53, requests: [98, 183, 37, 122, 14, 124, 65, 67] };

let server;
let baseUrl;

test.before(() => {
  if (!fs.existsSync(DEFAULT_ENGINE)) {
    throw new Error(`Motor bulunamadı: ${DEFAULT_ENGINE}. Önce engine klasöründe derleyin.`);
  }
  return new Promise((resolve) => {
    server = createApp().listen(0, '127.0.0.1', () => {
      baseUrl = `http://127.0.0.1:${server.address().port}`;
      resolve();
    });
  });
});

test.after(() => server.close());

async function post(url, body) {
  const res = await fetch(baseUrl + url, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: typeof body === 'string' ? body : JSON.stringify(body)
  });
  return { status: res.status, body: await res.json() };
}

test('GET /api/algorithms altı algoritmayı listeler', async () => {
  const res = await fetch(baseUrl + '/api/algorithms');
  const body = await res.json();
  assert.strictEqual(res.status, 200);
  assert.deepStrictEqual(body.algorithms.map((a) => a.id),
    ['FCFS', 'SSTF', 'SCAN', 'C-SCAN', 'LOOK', 'C-LOOK']);
});

test('POST /api/simulate SCAN RIGHT', async () => {
  const { status, body } = await post('/api/simulate', { ...STD, direction: 'RIGHT', algorithm: 'SCAN' });
  assert.strictEqual(status, 200);
  assert.strictEqual(body.result.algorithm, 'SCAN');
  assert.deepStrictEqual(body.result.service_order, [65, 67, 98, 122, 124, 183, 37, 14]);
  assert.strictEqual(body.result.total_head_movement, 331);
  assert.strictEqual(body.result.average_head_movement, 41.375);
  assert.deepStrictEqual(body.result.head_path[7], { cylinder: 199, type: 'BOUNDARY', jump: false });
  assert.strictEqual(body.result.steps.length, body.result.path_count - 1);
  assert.deepStrictEqual(body.input.requests, STD.requests);
});

test('POST /api/simulate C-LOOK LEFT jump noktası', async () => {
  const { status, body } = await post('/api/simulate', { ...STD, direction: 'LEFT', algorithm: 'c-look' });
  assert.strictEqual(status, 200);
  assert.strictEqual(body.result.total_head_movement, 326);
  const jumps = body.result.steps.filter((s) => s.jump);
  assert.deepStrictEqual(jumps, [{ from: 14, to: 183, distance: 169, jump: true }]);
});

test('POST /api/simulate yön verilmezse RIGHT', async () => {
  const { body } = await post('/api/simulate', { ...STD, algorithm: 'LOOK' });
  assert.strictEqual(body.input.direction, 'RIGHT');
  assert.strictEqual(body.result.total_head_movement, 299);
});

test('POST /api/compare altı sonuç döner', async () => {
  const { status, body } = await post('/api/compare', { ...STD, direction: 'RIGHT' });
  assert.strictEqual(status, 200);
  const totals = Object.fromEntries(body.results.map((r) => [r.algorithm, r.total_head_movement]));
  assert.deepStrictEqual(totals, {
    'FCFS': 640, 'SSTF': 236, 'SCAN': 331, 'C-SCAN': 382, 'LOOK': 299, 'C-LOOK': 322
  });
});

test('POST /api/compare LEFT', async () => {
  const { body } = await post('/api/compare', { ...STD, direction: 'LEFT' });
  const totals = body.results.map((r) => r.total_head_movement);
  assert.deepStrictEqual(totals, [640, 236, 236, 386, 208, 326]);
});

test('boş kuyruk', async () => {
  const { status, body } = await post('/api/simulate', { ...STD, requests: [], algorithm: 'SSTF' });
  assert.strictEqual(status, 200);
  assert.strictEqual(body.result.total_head_movement, 0);
  assert.strictEqual(body.result.average_head_movement, 0);
  assert.deepStrictEqual(body.result.steps, []);
});

test('1000 istekle compare çalışır', async () => {
  const requests = Array.from({ length: 1000 }, (_, i) => (i * 7919) % 100001);
  const { status, body } = await post('/api/compare', { min: 0, max: 100000, head: 50000, requests });
  assert.strictEqual(status, 200);
  assert.strictEqual(body.results.length, 6);
  for (const r of body.results) assert.strictEqual(r.service_count, 1000);
});

test('doğrulama hatası -> 400 VALIDATION_ERROR (motor çalışmaz)', async () => {
  const { status, body } = await post('/api/simulate', { ...STD, head: 500, algorithm: 'SCAN' });
  assert.strictEqual(status, 400);
  assert.strictEqual(body.code, 'VALIDATION_ERROR');
  assert.ok(body.errors.length > 0);
});

test('bozuk JSON -> 400 INVALID_JSON', async () => {
  const { status, body } = await post('/api/simulate', '{"min": 0,');
  assert.strictEqual(status, 400);
  assert.strictEqual(body.code, 'INVALID_JSON');
});

test('shell karakterleri komut olarak çalışmaz', async () => {
  // dizi elemanı sayı olmadığı için doğrulamada reddedilir; motora hiç ulaşmaz
  const { status } = await post('/api/simulate', { ...STD, requests: ['1 & del *.*'], algorithm: 'FCFS' });
  assert.strictEqual(status, 400);
});

test('olmayan API adresi -> 404', async () => {
  const res = await fetch(baseUrl + '/api/yok');
  assert.strictEqual(res.status, 404);
});
