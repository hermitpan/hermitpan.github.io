(() => {
  const root = document.documentElement;
  const preferenceKey = 'hermitpan-color-theme';

  try {
    if (localStorage.getItem(preferenceKey) === 'dark') root.dataset.theme = 'dark';
  } catch {}

  document.addEventListener('DOMContentLoaded', () => {
    const toggle = document.querySelector('[data-theme-toggle]');
    if (!toggle) return;

    const updateToggle = () => {
      const isDark = root.dataset.theme === 'dark';
      toggle.setAttribute('aria-pressed', String(isDark));
      toggle.title = isDark ? '切换到白天模式' : '切换到夜间模式';
    };

    toggle.addEventListener('click', () => {
      const theme = root.dataset.theme === 'dark' ? 'light' : 'dark';
      root.dataset.theme = theme;
      updateToggle();
      try {
        localStorage.setItem(preferenceKey, theme);
      } catch {}
    });

    updateToggle();
    toggle.hidden = false;
  });
})();
