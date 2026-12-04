// localStorage bazı durumlarda (gizli pencere vb.) hata verebilir,
// bu yüzden hepsini try/catch ile sarıyoruz. Sadece kolaylık için kullanılıyor.

export function load(key) {
  try {
    const text = localStorage.getItem(key);
    return text ? JSON.parse(text) : null;
  } catch (e) {
    return null;
  }
}

export function save(key, value) {
  try {
    localStorage.setItem(key, JSON.stringify(value));
  } catch (e) {
    // kaydedilemezse sorun değil
  }
}
