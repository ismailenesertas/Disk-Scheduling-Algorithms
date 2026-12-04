// Backend ile konuşan fonksiyonlar. Hesaplama yok, sadece istek/cevap.

async function request(url, options) {
  let res;
  try {
    res = await fetch(url, options);
  } catch (e) {
    throw new Error('Sunucuya ulaşılamadı. Sunucu çalışıyor mu? (server klasöründe npm start)');
  }

  let body;
  try {
    body = await res.json();
  } catch (e) {
    throw new Error(`Sunucudan beklenmeyen cevap geldi (HTTP ${res.status}).`);
  }

  if (!res.ok || body.status !== 'ok') {
    throw new Error(body.message || `İstek başarısız (HTTP ${res.status}).`);
  }
  return body;
}

function postJson(data) {
  return {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(data)
  };
}

export function getAlgorithms() {
  return request('/api/algorithms');
}

export function simulate(input, algorithm) {
  return request('/api/simulate', postJson({ ...input, algorithm }));
}

export function compare(input) {
  return request('/api/compare', postJson(input));
}
