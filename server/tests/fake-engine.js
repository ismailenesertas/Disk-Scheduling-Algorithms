// Testlerde gerçek motor yerine çalıştırılan sahte program.
// İlk argüman nasıl davranacağını belirler.

const mode = process.argv[2];

const ok = { status: 'ok', input: {}, results: [{ algorithm: 'FCFS' }] };

switch (mode) {
  case 'ok':
    process.stdout.write(JSON.stringify(ok));
    break;
  case 'invalid':
    process.stdout.write(JSON.stringify({ status: 'error', code: 'INVALID_INPUT', message: 'sahte hata' }));
    process.exitCode = 1;
    break;
  case 'oom':
    process.stdout.write(JSON.stringify({ status: 'error', code: 'OUT_OF_MEMORY', message: 'x' }));
    process.exitCode = 2;
    break;
  case 'internal':
    process.stdout.write(JSON.stringify({ status: 'error', code: 'INTERNAL_ERROR', message: 'x' }));
    process.exitCode = 3;
    break;
  case 'garbage':
    process.stdout.write('bu JSON değil');
    break;
  case 'crash':
    process.stdout.write(JSON.stringify(ok));
    process.exitCode = 7;
    break;
  case 'slow':
    setTimeout(() => {}, 10000);
    break;
  case 'big':
    process.stdout.write('x'.repeat(5 * 1024 * 1024));
    break;
}
