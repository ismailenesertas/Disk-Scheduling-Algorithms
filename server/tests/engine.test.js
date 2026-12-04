// Motor çıkış kodlarının ve hata durumlarının doğru eşlendiğini sahte motorla test eder.

const test = require('node:test');
const assert = require('node:assert');
const path = require('path');

const { runEngine, buildArgs } = require('../src/engine');

const fake = {
  command: process.execPath,   // node.exe
  prefixArgs: [path.join(__dirname, 'fake-engine.js')],
  timeout: 1000
};

async function expectError(mode, httpStatus, code) {
  await assert.rejects(runEngine([mode], fake), (err) => {
    assert.strictEqual(err.httpStatus, httpStatus);
    assert.strictEqual(err.code, code);
    return true;
  });
}

test('buildArgs argümanları doğru sırayla üretir', () => {
  const args = buildArgs({ min: 0, max: 199, head: 53, direction: 'LEFT', requests: [98, 183] }, 'SCAN');
  assert.deepStrictEqual(args, [
    '--algo', 'SCAN', '--min', '0', '--max', '199', '--head', '53',
    '--dir', 'LEFT', '--requests', '98,183'
  ]);
});

test('boş kuyruk boş metin olarak gider', () => {
  const args = buildArgs({ min: 0, max: 9, head: 1, direction: 'RIGHT', requests: [] }, 'FCFS');
  assert.strictEqual(args[args.length - 1], '');
});

test('exit 0 + geçerli JSON -> sonuç döner', async () => {
  const data = await runEngine(['ok'], fake);
  assert.strictEqual(data.status, 'ok');
});

test('exit 1 -> 400 INVALID_INPUT ve motorun mesajı', async () => {
  await assert.rejects(runEngine(['invalid'], fake), (err) => {
    assert.strictEqual(err.httpStatus, 400);
    assert.strictEqual(err.message, 'sahte hata');
    return true;
  });
});

test('exit 2 -> 500 OUT_OF_MEMORY', () => expectError('oom', 500, 'OUT_OF_MEMORY'));
test('exit 3 -> 500 ENGINE_INTERNAL_ERROR', () => expectError('internal', 500, 'ENGINE_INTERNAL_ERROR'));
test('JSON olmayan çıktı -> 502', () => expectError('garbage', 502, 'ENGINE_BAD_OUTPUT'));
test('beklenmeyen çıkış kodu -> 502', () => expectError('crash', 502, 'ENGINE_CRASHED'));
test('zaman aşımı -> 504', () => expectError('slow', 504, 'ENGINE_TIMEOUT'));
test('çok büyük çıktı -> 502', () => expectError('big', 502, 'ENGINE_OUTPUT_TOO_LARGE'));

test('motor dosyası yoksa -> 500 ENGINE_NOT_FOUND', async () => {
  await assert.rejects(
    runEngine([], { command: path.join(__dirname, 'yok', 'disksim.exe') }),
    (err) => err.code === 'ENGINE_NOT_FOUND' && err.httpStatus === 500
  );
});
