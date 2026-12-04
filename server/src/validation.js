// Kullanıcıdan gelen JSON'un biçim kontrolü.
// C motoru da kendi doğrulamasını yapıyor; burada amaç hatalı isteği
// motoru hiç çalıştırmadan, anlaşılır bir mesajla geri çevirmek.

const ALGORITHMS = ['FCFS', 'SSTF', 'SCAN', 'C-SCAN', 'LOOK', 'C-LOOK'];
const MAX_CYLINDER = 1000000;
const MAX_REQUESTS = 1000;

function validateInput(body, needAlgorithm) {
  const errors = [];

  if (body === null || typeof body !== 'object' || Array.isArray(body)) {
    return { errors: ['İstek gövdesi bir JSON nesnesi olmalı.'], value: null };
  }

  const { min, max, head, requests } = body;

  if (!Number.isInteger(min)) errors.push('min tam sayı olmalı.');
  if (!Number.isInteger(max)) errors.push('max tam sayı olmalı.');
  if (!Number.isInteger(head)) errors.push('head tam sayı olmalı.');

  const rangeOk = Number.isInteger(min) && Number.isInteger(max) &&
    min >= 0 && max <= MAX_CYLINDER && min < max;

  if (Number.isInteger(min) && min < 0) errors.push('min negatif olamaz.');
  if (Number.isInteger(max) && max > MAX_CYLINDER) errors.push(`max en fazla ${MAX_CYLINDER} olabilir.`);
  if (Number.isInteger(min) && Number.isInteger(max) && min >= max) errors.push('min, max değerinden küçük olmalı.');

  if (rangeOk && Number.isInteger(head) && (head < min || head > max)) {
    errors.push('head disk aralığının içinde olmalı.');
  }

  // yön verilmezse RIGHT, küçük harf de kabul
  let direction = 'RIGHT';
  if (body.direction !== undefined) {
    if (typeof body.direction === 'string' &&
        ['LEFT', 'RIGHT'].includes(body.direction.toUpperCase())) {
      direction = body.direction.toUpperCase();
    } else {
      errors.push('direction LEFT veya RIGHT olmalı.');
    }
  }

  if (!Array.isArray(requests)) {
    errors.push('requests bir dizi olmalı.');
  } else if (requests.length > MAX_REQUESTS) {
    errors.push(`En fazla ${MAX_REQUESTS} istek girilebilir.`);
  } else {
    // yüzlerce hata mesajı üretmemek için ilk hatalı elemanda dur
    for (let i = 0; i < requests.length; i++) {
      const r = requests[i];
      if (!Number.isInteger(r)) {
        errors.push(`requests[${i}] tam sayı olmalı.`);
        break;
      }
      if (rangeOk && (r < min || r > max)) {
        errors.push(`requests[${i}] = ${r} disk aralığının dışında.`);
        break;
      }
    }
  }

  let algorithm = null;
  if (needAlgorithm) {
    const name = typeof body.algorithm === 'string' ? body.algorithm.toUpperCase() : '';
    if (ALGORITHMS.includes(name)) {
      algorithm = name;
    } else {
      errors.push(`algorithm şunlardan biri olmalı: ${ALGORITHMS.join(', ')}.`);
    }
  }

  return {
    errors,
    value: errors.length > 0 ? null : { min, max, head, direction, requests, algorithm }
  };
}

module.exports = { validateInput, ALGORITHMS, MAX_CYLINDER, MAX_REQUESTS };
