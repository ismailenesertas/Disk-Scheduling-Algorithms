// Bütün testleri sırayla çalıştırır:
//   1. C motoru: derleme + birim testleri + uçtan uca CLI testleri
//   2. Backend: API, motor eşleme, doğrulama ve değişmez kural testleri
//   3. Arayüz duman testi (tarayıcı yoksa atlanır)
//
// Kullanım (proje kökünde): node scripts/test-all.mjs

import { spawnSync } from 'node:child_process';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const windows = process.platform === 'win32';

const steps = [
  { name: 'C motoru (make test)', cmd: windows ? 'mingw32-make' : 'make', args: ['test'], cwd: join(root, 'engine') },
  { name: 'Backend (npm test)', cmd: windows ? 'npm.cmd' : 'npm', args: ['test'], cwd: join(root, 'server') },
  { name: 'Arayüz duman testi', cmd: process.execPath, args: [join(root, 'scripts', 'ui-smoke.mjs')], cwd: root }
];

const results = [];
for (const step of steps) {
  console.log(`\n========== ${step.name} ==========`);
  // npm.cmd Windows'ta shell olmadan çalışmıyor; argümanlar sabit olduğu için güvenli
  const r = spawnSync(step.cmd, step.args, { cwd: step.cwd, stdio: 'inherit', shell: windows && step.cmd.endsWith('.cmd') });
  const ok = r.status === 0;
  results.push({ name: step.name, ok });
  if (!ok) {
    console.log(`\n${step.name} BAŞARISIZ (çıkış kodu ${r.status ?? r.error?.message}). Sonraki adımlar çalıştırılmadı.`);
    break;
  }
}

console.log('\n========== ÖZET ==========');
for (const r of results) console.log(`${r.ok ? 'OK  ' : 'FAIL'}  ${r.name}`);
const allOk = results.length === steps.length && results.every((r) => r.ok);
console.log(allOk ? '\nTÜM TESTLER GEÇTİ' : '\nTESTLER BAŞARISIZ');
process.exit(allOk ? 0 : 1);
