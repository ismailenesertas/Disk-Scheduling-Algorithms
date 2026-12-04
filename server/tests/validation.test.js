const test = require('node:test');
const assert = require('node:assert');

const { validateInput } = require('../src/validation');

const good = { min: 0, max: 199, head: 53, direction: 'RIGHT', requests: [98, 183, 37], algorithm: 'SCAN' };

function errorsFor(changes, needAlgorithm = true) {
  return validateInput({ ...good, ...changes }, needAlgorithm).errors;
}

test('geçerli girdi kabul edilir', () => {
  const { errors, value } = validateInput(good, true);
  assert.deepStrictEqual(errors, []);
  assert.strictEqual(value.algorithm, 'SCAN');
});

test('yön verilmezse RIGHT, küçük harf de kabul', () => {
  assert.strictEqual(validateInput({ ...good, direction: undefined }, true).value.direction, 'RIGHT');
  assert.strictEqual(validateInput({ ...good, direction: 'left' }, true).value.direction, 'LEFT');
});

test('algoritma adı büyük harfe çevrilir', () => {
  assert.strictEqual(validateInput({ ...good, algorithm: 'c-look' }, true).value.algorithm, 'C-LOOK');
});

test('boş kuyruk geçerli', () => {
  assert.deepStrictEqual(errorsFor({ requests: [] }), []);
});

test('sayılar metin olarak gelirse reddedilir', () => {
  assert.ok(errorsFor({ head: '53' }).length > 0);
  assert.ok(errorsFor({ requests: ['98'] }).length > 0);
  assert.ok(errorsFor({ min: 1.5 }).length > 0);
});

test('aralık hataları', () => {
  assert.ok(errorsFor({ min: -1 }).length > 0);
  assert.ok(errorsFor({ max: 1000001 }).length > 0);
  assert.ok(errorsFor({ min: 199, max: 199, head: 199 }).length > 0);
  assert.ok(errorsFor({ min: 200, max: 100 }).length > 0);
  assert.ok(errorsFor({ head: 200 }).length > 0);
  assert.ok(errorsFor({ requests: [10, 500] }).length > 0);
});

test('yön ve algoritma hataları', () => {
  assert.ok(errorsFor({ direction: 'UP' }).length > 0);
  assert.ok(errorsFor({ direction: 5 }).length > 0);
  assert.ok(errorsFor({ algorithm: 'RANDOM' }).length > 0);
  assert.ok(errorsFor({ algorithm: undefined }).length > 0);
  // compare için algoritma gerekmez
  assert.deepStrictEqual(errorsFor({ algorithm: undefined }, false), []);
});

test('requests dizi değilse veya çok uzunsa reddedilir', () => {
  assert.ok(errorsFor({ requests: '98,183' }).length > 0);
  assert.ok(errorsFor({ requests: new Array(1001).fill(1) }).length > 0);
  assert.deepStrictEqual(errorsFor({ requests: new Array(1000).fill(1) }), []);
});

test('gövde nesne değilse reddedilir', () => {
  assert.ok(validateInput(null, true).errors.length > 0);
  assert.ok(validateInput([1, 2], true).errors.length > 0);
});
