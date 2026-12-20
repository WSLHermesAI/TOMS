// the GDD wiki: the language switch (kept in localStorage) and the search over every page's sections and names
(function () {
  const root = document.documentElement;
  document.querySelectorAll('.lang button').forEach(b => b.addEventListener('click', () => {
    root.className = b.dataset.lang; localStorage.setItem('gddLang', b.dataset.lang);
  }));
  const q = document.getElementById('q'), hits = document.getElementById('hits');
  q.addEventListener('input', () => {
    const s = q.value.trim().toLowerCase();
    hits.innerHTML = '';
    if (s.length < 1) return;
    let n = 0;
    for (const e of GDD_INDEX) {
      if ((e.en + ' ' + e.zh).toLowerCase().indexOf(s) < 0) continue;
      const li = document.createElement('li');
      li.innerHTML = '<a href="' + e.href + '"><span class="en">' + e.en + '</span><span class="zh">' + e.zh +
                     '</span></a> <small>' + e.page + '</small>';
      hits.appendChild(li);
      if (++n >= 30) break;
    }
  });
})();
