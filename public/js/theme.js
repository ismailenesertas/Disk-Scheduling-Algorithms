// Koyu / açık tema geçişi. İlk tema index.html içindeki küçük script'te ayarlanıyor.

const KEY = 'disksim-theme';

export function currentTheme() {
  return document.documentElement.getAttribute('data-theme');
}

export function initTheme(onChange) {
  const button = document.getElementById('theme-toggle');

  function updateLabel() {
    const next = currentTheme() === 'dark' ? 'açık' : 'koyu';
    button.setAttribute('aria-label', `${next} temaya geç`);
    button.title = `${next} temaya geç`;
  }

  button.addEventListener('click', () => {
    const next = currentTheme() === 'dark' ? 'light' : 'dark';
    document.documentElement.setAttribute('data-theme', next);
    try {
      localStorage.setItem(KEY, next);
    } catch (e) {
      // kaydedilemezse sadece bu oturumda geçerli olur
    }
    updateLabel();
    onChange(next);
  });

  updateLabel();
}

// CSS değişkeninden renk okur (grafikler temaya göre çizilsin diye)
export function cssColor(name) {
  return getComputedStyle(document.documentElement).getPropertyValue(name).trim();
}
