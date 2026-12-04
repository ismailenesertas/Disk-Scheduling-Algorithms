// Parametre formu: okuma, doldurma, rastgele istek üretme.
// Buradaki kontroller sadece kullanıcıya hızlı geri bildirim için;
// asıl doğrulama sunucuda ve C motorunda yapılıyor.

import { load, save } from './storage.js';

export const BOOK_EXAMPLE = {
  min: 0,
  max: 199,
  head: 53,
  direction: 'RIGHT',
  requests: [98, 183, 37, 122, 14, 124, 65, 67]
};

const KEY = 'disksim-last-input';

const el = (id) => document.getElementById(id);

export function fillForm(input) {
  el('f-min').value = input.min;
  el('f-max').value = input.max;
  el('f-head').value = input.head;
  el('f-requests').value = input.requests.join(', ');
  document.querySelector(`input[name="direction"][value="${input.direction}"]`).checked = true;
}

export function restoreForm() {
  const saved = load(KEY);
  fillForm(saved && Array.isArray(saved.requests) ? saved : BOOK_EXAMPLE);
}

function readInt(id, name, errors) {
  const text = el(id).value.trim();
  if (!/^-?\d+$/.test(text)) {
    errors.push(`${name} tam sayı olmalı.`);
    return null;
  }
  return Number(text);
}

// Formdaki değerleri { min, max, head, direction, requests } nesnesine çevirir
export function readForm() {
  const errors = [];
  const min = readInt('f-min', 'Min', errors);
  const max = readInt('f-max', 'Max', errors);
  const head = readInt('f-head', 'Başlangıç kafa konumu', errors);
  const direction = document.querySelector('input[name="direction"]:checked').value;

  const tokens = el('f-requests').value.split(/[\s,;]+/).filter((t) => t !== '');
  const requests = [];
  for (const t of tokens) {
    if (!/^-?\d+$/.test(t)) {
      errors.push(`"${t}" geçerli bir silindir numarası değil.`);
      break;
    }
    requests.push(Number(t));
  }

  if (errors.length === 0) {
    if (min < 0) errors.push('Min negatif olamaz.');
    if (max > 1000000) errors.push('Max en fazla 1000000 olabilir.');
    if (min >= max) errors.push('Min, Max değerinden küçük olmalı.');
    else if (head < min || head > max) errors.push(`Kafa konumu ${min}–${max} aralığında olmalı.`);
    if (requests.length > 1000) errors.push('En fazla 1000 istek girilebilir.');
    const outside = requests.find((r) => r < min || r > max);
    if (outside !== undefined && min < max) errors.push(`${outside} disk aralığının dışında.`);
  }

  const input = { min, max, head, direction, requests };
  if (errors.length === 0) save(KEY, input);
  return { input, errors };
}

// Rastgele istek kuyruğu (sadece girdi üretir, hesaplama yapmaz)
export function randomRequests(count, min, max) {
  const list = [];
  for (let i = 0; i < count; i++) {
    list.push(min + Math.floor(Math.random() * (max - min + 1)));
  }
  return list;
}

export function fillRandom() {
  const errors = [];
  const min = readInt('f-min', 'Min', errors);
  const max = readInt('f-max', 'Max', errors);
  let count = Number(el('f-random-count').value);
  if (errors.length > 0 || min >= max) {
    return 'Önce geçerli bir disk aralığı girin.';
  }
  if (!Number.isInteger(count) || count < 1) count = 10;
  if (count > 1000) count = 1000;
  el('f-requests').value = randomRequests(count, min, max).join(', ');
  return null;
}
