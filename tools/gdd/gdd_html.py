"""gdd_html.py -- the GDD wiki's HTML pieces (tools/gdd/make_gdd.py): bilingual text, the page shell (sidebar, language
switch, search), tables, pictures, formulas. Every shown text is given in both languages: T(en, zh)."""
import html
import json

# The pages, in the sidebar's order: (file, English title, Chinese title, one line about it, in English and Chinese)
PAGES = [
    ('index.html', 'Overview', '總覽', 'What the game is and how a play goes', '遊戲是什麼、怎麼玩'),
    ('story.html', 'Story', '故事', 'Leo, his parents, Liora, 7 chapters, 4 endings', '李奧、他的父母、莉歐拉、7 章、4 種結局'),
    ('tower.html', 'The tower', '高塔', 'Floors, camera and map, keys, fog, scenery, chests', '樓層、鏡頭與地圖、鑰匙、迷霧、景物、寶箱'),
    ('dungeon.html', 'The Dungeon Tower', '地城之塔', 'A second tower: mazes made anew in every climb', '第二座塔：每次攀登都重新產生的迷宮'),
    ('town.html', 'The town', '城鎮', 'The 3D town, the people rescued, gifts and requests', '3D 城鎮、救出的居民、謝禮與請託'),
    ('battle.html', 'Battle', '戰鬥', 'How a fight flows: commands, plays, guard, break, specials, bosses', '戰鬥流程：指令、操作、防禦、破防、絕招、頭目'),
    ('damage.html', 'Damage and formulas', '傷害與公式', 'Every number of a hit, step by step', '一次命中的每個數字，一步一步'),
    ('weapons.html', 'Weapons', '武器', 'Each weapon, how it is played, levels, ultimates', '每把武器、怎麼操作、等級、絕招'),
    ('magic.html', 'Magic', '魔法', 'Elements, spells, MP, resistances, poison', '元素、魔法、MP、抗性、中毒'),
    ('monsters.html', 'Monsters', '怪物', 'Every monster by strength, its floors, its moves', '依強度排列的所有怪物、樓層、招式'),
    ('items.html', 'Items, store, smith', '道具、商店、鐵匠', 'Items, keys, the store, upgrades, cards and skills', '道具、鑰匙、商店、強化、卡片和功法'),
    ('hero.html', 'Hero growth', '主角成長', 'Levels, attributes, EXP curve', '等級、屬性、經驗曲線'),
    ('events.html', 'Events', '事件', 'How events work, and every event of the tower', '事件如何運作，以及高塔的所有事件'),
    ('art.html', 'Art and presentation', '美術與呈現', 'How the art is made: sprites, rigs, 3D, effects, UI, sound', '美術怎麼做：圖片、骨架、3D、特效、介面、音效'),
    ('tools.html', 'Tools and tests', '工具與測試', 'Editors, auto-play, balance, scenarios', '編輯器、自動遊玩、平衡、情境測試'),
]


def esc(s):
    return html.escape(str(s), quote=True)


def T(en, zh=None):
    """A text in both languages (the page shows one: body.en / body.zh). zh None: the same text for both."""
    if zh is None:
        zh = en
    return '<span class="en">%s</span><span class="zh">%s</span>' % (en, zh)


def TE(en, zh=None):
    """As T, the texts escaped first (data, not markup)."""
    return T(esc(en), esc(en if zh is None else zh))


def h2(id_, en, zh):
    return '<h2 id="%s">%s</h2>\n' % (id_, T(en, zh))


def h3(id_, en, zh):
    return '<h3 id="%s">%s</h3>\n' % (id_, T(en, zh))


def p(en, zh):
    return '<p>%s</p>\n' % T(en, zh)


def ul(rows):
    """rows: [(en, zh), ...]"""
    return '<ul>\n' + ''.join('<li>%s</li>\n' % T(en, zh) for en, zh in rows) + '</ul>\n'


def ol(rows):
    return '<ol>\n' + ''.join('<li>%s</li>\n' % T(en, zh) for en, zh in rows) + '</ol>\n'


def table(head, rows, cls=''):
    """head: [(en, zh), ...]; rows: [[cell html, ...], ...] (cells already markup)."""
    s = '<div class="tw"><table class="%s">\n<thead><tr>%s</tr></thead>\n<tbody>\n' % (
        cls, ''.join('<th>%s</th>' % T(en, zh) for en, zh in head))
    for r in rows:
        s += '<tr>%s</tr>\n' % ''.join('<td>%s</td>' % c for c in r)
    return s + '</tbody></table></div>\n'


def formula(text):
    """A formula line (plain text, monospaced)."""
    return '<pre class="formula">%s</pre>\n' % esc(text)


def note(en, zh):
    return '<div class="note">%s</div>\n' % T(en, zh)


def img(src, alt='', cls='', title=''):
    return '<img src="%s" alt="%s" class="%s" title="%s" loading="lazy">' % (esc(src), esc(alt), cls, esc(title))


def figure(src, en, zh, cls='shot'):
    return '<figure>%s<figcaption>%s</figcaption></figure>\n' % (img(src, en, cls), T(en, zh))


def src_link(path, label=None):
    """A link to a repo file (from docs/gdd/)."""
    return '<a class="src" href="../../%s">%s</a>' % (esc(path), esc(label or path))


def doc_link(path, label):
    return '<a class="doc" href="../%s">%s</a>' % (esc(path), esc(label))


def see_also(links):
    """links: [(file, en, zh), ...]"""
    return '<div class="see">%s %s</div>\n' % (T('See also:', '另見：'), ' · '.join(
        '<a href="%s">%s</a>' % (f, T(en, zh)) for f, en, zh in links))


def page(file, body, toc, stamp):
    """The whole page: sidebar (every page, this page's sections), the language switch, the search box, the body."""
    me = next(x for x in PAGES if x[0] == file)
    nav = ''.join('<li%s><a href="%s">%s</a></li>\n' % (' class="here"' if f == file else '', f, T(en, zh))
                  for f, en, zh, _, _z in PAGES)
    sections = ''.join('<li><a href="#%s">%s</a></li>\n' % (i, T(en, zh)) for i, en, zh in toc)
    return '''<!DOCTYPE html>
<html lang="zh-Hant">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TOMS GDD - %s</title>
<link rel="stylesheet" href="style.css">
<script>document.documentElement.className = new URLSearchParams(location.search).get('lang') || localStorage.getItem('gddLang') || 'zh';</script>
</head>
<body>
<aside>
<div class="brand"><a href="index.html">TOMS <small>GDD</small></a></div>
<div class="lang"><button data-lang="zh">中文</button><button data-lang="en">English</button></div>
<input id="q" type="search" placeholder="Search / 搜尋" autocomplete="off">
<ul id="hits"></ul>
<nav><ul>%s</ul></nav>
<div class="toc"><b>%s</b><ul>%s</ul></div>
</aside>
<main>
<h1>%s</h1>
%s
<footer>%s %s</footer>
</main>
<script src="search.js"></script>
<script src="gdd.js"></script>
</body>
</html>
''' % (esc(me[1]), nav, T('On this page', '本頁'), sections, T(me[1], me[2]), body,
       T('Built from the game data by tools/gdd/make_gdd.py;', '由 tools/gdd/make_gdd.py 從遊戲資料產生；'), esc(stamp))


CSS = '''/* the GDD wiki (tools/gdd/make_gdd.py writes this file) */
:root { --bg: #f7f6f2; --side: #1f2430; --ink: #1d1d1f; --mute: #6b6b70; --line: #dcd9d0; --acc: #8a5a12; --card: #fff; }
* { box-sizing: border-box; }
html.en .zh, html.zh .en { display: none; }
body { margin: 0; font: 15px/1.6 "Segoe UI", "Microsoft JhengHei", "Noto Sans TC", sans-serif; color: var(--ink); background: var(--bg); }
aside { position: fixed; top: 0; left: 0; bottom: 0; width: 250px; overflow-y: auto; background: var(--side); color: #d9dbe2; padding: 14px; }
aside a { color: #d9dbe2; text-decoration: none; }
aside a:hover { color: #fff; }
.brand { font-size: 22px; font-weight: 700; margin-bottom: 8px; }
.brand small { font-size: 12px; color: #e0b260; }
.lang button { background: #343b4c; color: #d9dbe2; border: 0; padding: 4px 10px; margin-right: 4px; border-radius: 4px; cursor: pointer; }
html.zh .lang button[data-lang=zh], html.en .lang button[data-lang=en] { background: #e0b260; color: #1f2430; }
#q { width: 100%; margin: 10px 0 4px; padding: 6px 8px; border-radius: 4px; border: 0; }
#hits { list-style: none; padding: 0; margin: 0 0 8px; font-size: 13px; }
#hits li { padding: 2px 0; border-bottom: 1px solid #343b4c; }
#hits small { color: #9aa0ad; }
nav ul, .toc ul { list-style: none; padding: 0; margin: 0; }
nav li { padding: 3px 6px; border-radius: 4px; }
nav li.here { background: #343b4c; }
.toc { margin-top: 14px; font-size: 13px; }
.toc b { color: #e0b260; }
.toc li { padding: 1px 0 1px 8px; }
main { margin-left: 250px; padding: 24px 40px 60px; max-width: 1200px; }
h1 { border-bottom: 3px solid var(--acc); padding-bottom: 6px; }
h2 { border-bottom: 1px solid var(--line); padding-bottom: 4px; margin-top: 36px; }
h3 { margin-top: 24px; color: #4a3510; }
a { color: var(--acc); }
.tw { overflow-x: auto; margin: 10px 0 16px; }
table { border-collapse: collapse; background: var(--card); font-size: 14px; }
th, td { border: 1px solid var(--line); padding: 4px 8px; vertical-align: top; text-align: left; }
th { background: #efe9dc; position: sticky; top: 0; }
td.n, th.n { text-align: right; }
tr:hover td { background: #fbf6ea; }
pre.formula { background: #1f2430; color: #f3e4c2; padding: 10px 14px; border-radius: 6px; overflow-x: auto; font: 14px/1.5 Consolas, monospace; }
.note { background: #fff7e3; border-left: 4px solid #e0b260; padding: 8px 12px; margin: 12px 0; }
.see { margin-top: 30px; color: var(--mute); }
img.sprite { width: 48px; height: 48px; image-rendering: pixelated; vertical-align: middle; }
img.art { height: 120px; vertical-align: middle; }
img.thumb { height: 44px; width: auto; vertical-align: middle; }
img.icon { width: 32px; height: 32px; image-rendering: pixelated; vertical-align: middle; }
figure { display: inline-block; margin: 8px 12px 8px 0; vertical-align: top; }
figure img.shot { max-width: 560px; width: 100%; border: 1px solid var(--line); border-radius: 4px; }
figure img.tex { width: 160px; height: 160px; object-fit: cover; border-radius: 4px; }
figcaption { font-size: 13px; color: var(--mute); }
.cards { display: flex; flex-wrap: wrap; gap: 12px; }
.card { background: var(--card); border: 1px solid var(--line); border-radius: 8px; padding: 10px 14px; width: 270px; }
.card h4 { margin: 4px 0; }
.tag { display: inline-block; font-size: 12px; background: #efe9dc; border-radius: 3px; padding: 0 6px; margin: 1px 2px; }
.src, .doc { font-size: 12px; font-family: Consolas, monospace; }
footer { margin-top: 50px; color: var(--mute); font-size: 12px; }
.loop { display: flex; flex-wrap: wrap; gap: 6px; align-items: center; margin: 14px 0; }
.loop span.step { background: var(--side); color: #f3e4c2; border-radius: 6px; padding: 6px 12px; }
.loop span.arr { color: var(--acc); font-weight: 700; }
@media (max-width: 800px) { aside { position: static; width: auto; } main { margin-left: 0; padding: 16px; } }
'''

JS = '''// the GDD wiki: the language switch (kept in localStorage) and the search over every page's sections and names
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
'''
