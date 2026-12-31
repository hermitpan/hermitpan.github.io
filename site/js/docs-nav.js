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
const currentArticle = groups.querySelector('[aria-current="page"]');
const desktopScrollKey = 'docs-nav-scroll';

function revealCurrentArticle() {
  if (!currentArticle || !groups.clientHeight || !currentArticle.getClientRects().length) return;

  const top = groups.getBoundingClientRect().top + groups.clientTop;
  const bottom = top + groups.clientHeight;
  const item = currentArticle.getBoundingClientRect();
  if (item.top >= top && item.bottom <= bottom) return;

  groups.scrollTop += item.top - top - (groups.clientHeight - item.height) / 2;
}

const compactLayout = () => getComputedStyle(toggle).display !== 'none';

groups.dataset.collapsed = '';
toggle.addEventListener('click', () => {
  const collapsed = groups.toggleAttribute('data-collapsed');
  toggle.setAttribute('aria-expanded', String(!collapsed));
  if (!collapsed) revealCurrentArticle();
});
toggle.hidden = false;

requestAnimationFrame(() => {
  if (currentArticle && !compactLayout()) {
    try {
      groups.scrollTop = Number(sessionStorage.getItem(desktopScrollKey)) || 0;
    } catch {}
  }
  revealCurrentArticle();
});

window.addEventListener('pagehide', () => {
  if (compactLayout()) return;
  try {
    sessionStorage.setItem(desktopScrollKey, String(groups.scrollTop));
  } catch {}
});

window.addEventListener('pageshow', (event) => {
  if (event.persisted) revealCurrentArticle();
});
