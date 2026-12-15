const sidebar = document.querySelector('[data-docs-sidebar]');
const search = sidebar.querySelector('[data-docs-search]');
const query = search.querySelector('input');
const panel = search.querySelector('[data-docs-search-panel]');
const status = search.querySelector('[role="status"]');
const normalize = (value) => value.normalize('NFKC').toLowerCase();
const articles = Array.from(search.querySelectorAll('[data-keywords]'), (element) => ({
  element,
  keywords: normalize(element.textContent + ' ' + element.dataset.keywords),
}));

query.addEventListener('input', () => {
  const words = normalize(query.value).trim().split(/\s+/).filter(Boolean);
  panel.hidden = words.length === 0;
  if (panel.hidden) return;

  let count = 0;
  for (const { element, keywords } of articles) {
    element.hidden = !words.every((word) => keywords.includes(word));
    if (!element.hidden) count += 1;
  }
  status.textContent = count ? ('找到 ' + count + ' 篇文章') : '没有匹配的文章';
});
search.hidden = false;

const toggle = sidebar.querySelector('[data-docs-toggle]');
const groups = sidebar.querySelector('[data-docs-groups]');
groups.dataset.collapsed = '';
toggle.addEventListener('click', () => {
  const collapsed = groups.toggleAttribute('data-collapsed');
  toggle.setAttribute('aria-expanded', String(!collapsed));
});
toggle.hidden = false;
