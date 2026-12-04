// Bütünleşik test: rastgele (ama her seferinde aynı) girdilerle gerçek C motorunu
// çalıştırıp sonuçların sağlaması gereken kuralları kontrol eder.
// Algoritmalar burada yeniden yazılmıyor; sadece sonucun özellikleri doğrulanıyor.

const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');

const { runEngine, buildArgs, DEFAULT_ENGINE } = require('../src/engine');

// Sabit tohumlu basit rastgele sayı üreteci (testler tekrarlanabilir olsun)
function makeRandom(seed) {
  let x = seed;
  return () => {
    x = (x * 1103515245 + 12345) % 2147483648;
    return x / 2147483648;
  };
}

function randomInput(rand) {
  const min = Math.floor(rand() * 50);
  const max = min + 1 + Math.floor(rand() * 500);
  const head = min + Math.floor(rand() * (max - min + 1));
  const count = Math.floor(rand() * 25);   // 0 da olabilir
  const requests = [];
  for (let i = 0; i < count; i++) {
    // bazen kafa konumu, sınırlar veya tekrarlar gelsin
    const r = rand();
    if (r < 0.08) requests.push(head);
    else if (r < 0.14) requests.push(min);
    else if (r < 0.2) requests.push(max);
    else if (r < 0.26 && requests.length > 0) requests.push(requests[0]);
    else requests.push(min + Math.floor(rand() * (max - min + 1)));
  }
  return { min, max, head, direction: rand() < 0.5 ? 'LEFT' : 'RIGHT', requests };
}

const sorted = (list) => [...list].sort((a, b) => a - b);
const count = (list, fn) => list.filter(fn).length;

function checkCommon(r, input) {
  const path = r.head_path;

  assert.strictEqual(r.service_count, input.requests.length, 'servis sayısı');
  assert.deepStrictEqual(sorted(r.service_order), sorted(input.requests), 'her istek bir kez servis edilmeli');

  assert.strictEqual(path.length, r.path_count);
  assert.deepStrictEqual(path[0], { cylinder: input.head, type: 'START', jump: false });
  assert.strictEqual(count(path, (p) => p.type === 'START'), 1);
  assert.deepStrictEqual(path.filter((p) => p.type === 'REQUEST').map((p) => p.cylinder), r.service_order,
    'yoldaki istek noktaları servis sırasıyla aynı olmalı');

  for (const p of path) {
    assert.ok(p.cylinder >= input.min && p.cylinder <= input.max, 'yol disk aralığında kalmalı');
    if (p.type === 'BOUNDARY') assert.ok(p.cylinder === input.min || p.cylinder === input.max);
  }

  // steps ve toplam tutarlı mı?
  assert.strictEqual(r.steps.length, path.length - 1);
  let total = 0;
  r.steps.forEach((s, i) => {
    assert.strictEqual(s.from, path[i].cylinder);
    assert.strictEqual(s.to, path[i + 1].cylinder);
    assert.strictEqual(s.distance, Math.abs(s.to - s.from));
    assert.strictEqual(s.jump, path[i + 1].jump);
    total += s.distance;
  });
  assert.strictEqual(r.total_head_movement, total);

  const avg = r.service_count === 0 ? 0 : total / r.service_count;
  assert.ok(Math.abs(r.average_head_movement - avg) < 1e-6, 'ortalama');

  // sınır noktası art arda tekrar etmemeli
  for (let i = 1; i < path.length; i++) {
    if (path[i].type === 'BOUNDARY' && !path[i].jump) {
      assert.notStrictEqual(path[i].cylinder, path[i - 1].cylinder, 'gereksiz tekrar eden sınır noktası');
    }
  }
}

// Yön değişim sayısı (0 mesafeli adımlar sayılmaz, jump adımları atlanır)
function turns(r) {
  let last = 0;
  let n = 0;
  for (const s of r.steps) {
    if (s.jump || s.distance === 0) continue;
    const dir = Math.sign(s.to - s.from);
    if (last !== 0 && dir !== last) n++;
    last = dir;
  }
  return n;
}

const CASES = 150;

test.before(() => {
  if (!fs.existsSync(DEFAULT_ENGINE)) {
    throw new Error(`Motor bulunamadı: ${DEFAULT_ENGINE}. Önce engine klasöründe derleyin.`);
  }
});

test(`${CASES} rastgele girdi ile altı algoritmanın değişmez kuralları`, async () => {
  const rand = makeRandom(2027);

  for (let c = 0; c < CASES; c++) {
    const input = randomInput(rand);
    const label = JSON.stringify(input);
    const data = await runEngine(buildArgs(input, 'ALL'));
    const byName = Object.fromEntries(data.results.map((r) => [r.algorithm, r]));

    for (const r of data.results) {
      try {
        checkCommon(r, input);
      } catch (e) {
        e.message = `${r.algorithm} ${label}: ${e.message}`;
        throw e;
      }
    }

    const { FCFS, SSTF, SCAN, LOOK } = byName;
    const CSCAN = byName['C-SCAN'];
    const CLOOK = byName['C-LOOK'];

    // FCFS geliş sırasını korur
    assert.deepStrictEqual(FCFS.service_order, input.requests, `FCFS ${label}`);

    // SSTF her adımda kalanlar arasında en yakını seçer (eşitlikte küçük olan)
    let remaining = [...input.requests];
    let head = input.head;
    for (const chosen of SSTF.service_order) {
      const best = Math.min(...remaining.map((x) => Math.abs(x - head)));
      const candidates = remaining.filter((x) => Math.abs(x - head) === best);
      assert.strictEqual(chosen, Math.min(...candidates), `SSTF açgözlü seçim ${label}`);
      remaining.splice(remaining.indexOf(chosen), 1);
      head = chosen;
    }

    // Jump ve sınır kuralları
    for (const r of [FCFS, SSTF, SCAN, LOOK]) {
      assert.strictEqual(count(r.steps, (s) => s.jump), 0, `${r.algorithm} jump yapmamalı ${label}`);
    }
    assert.ok(count(CSCAN.steps, (s) => s.jump) <= 1, `C-SCAN en fazla bir jump ${label}`);
    assert.ok(count(CLOOK.steps, (s) => s.jump) <= 1, `C-LOOK en fazla bir jump ${label}`);
    for (const r of [LOOK, CLOOK, FCFS, SSTF]) {
      assert.strictEqual(count(r.head_path, (p) => p.type === 'BOUNDARY'), 0, `${r.algorithm} sınıra gitmemeli ${label}`);
    }

    // SCAN ve LOOK en fazla bir kez yön değiştirir; C-SCAN ve C-LOOK hiç (jump hariç)
    assert.ok(turns(SCAN) <= 1, `SCAN yön ${label}`);
    assert.ok(turns(LOOK) <= 1, `LOOK yön ${label}`);
    assert.strictEqual(turns(CSCAN), 0, `C-SCAN yön ${label}`);
    assert.strictEqual(turns(CLOOK), 0, `C-LOOK yön ${label}`);

    // LOOK sınıra gitmediği için SCAN'den uzun olamaz; aynısı C-LOOK / C-SCAN için
    assert.ok(LOOK.total_head_movement <= SCAN.total_head_movement, `LOOK <= SCAN ${label}`);
    assert.ok(CLOOK.total_head_movement <= CSCAN.total_head_movement, `C-LOOK <= C-SCAN ${label}`);
  }
});

test('yön FCFS ve SSTF sonucunu değiştirmez', async () => {
  const rand = makeRandom(7);
  for (let c = 0; c < 20; c++) {
    const input = randomInput(rand);
    const left = await runEngine(buildArgs({ ...input, direction: 'LEFT' }, 'ALL'));
    const right = await runEngine(buildArgs({ ...input, direction: 'RIGHT' }, 'ALL'));
    for (const i of [0, 1]) {
      assert.deepStrictEqual(left.results[i].head_path, right.results[i].head_path);
    }
  }
});
