"""make_dq_monster_html.py -- reference/dq_monsters/dq_monsters.html (a table) and dq_monster_sprites.html (a grid of
the sprites, shown from the wiki): the monster dictionary as pages that open
from disk (no server, nothing online). Categories (games, families, wiki kinds), filters (name, game, family, kind,
variant, number ranges), sortable columns, a monster's full record on a click. Sprites stay links to the wiki.

    python tools/reference/make_dq_monster_html.py      (fetch_dq_monsters.py runs it at its end)
"""
import glob
import json
import os
import re
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DIR = os.path.join(ROOT, "reference", "dq_monsters")


def f_Load():
    l_vOut = []
    for l_strF in sorted(glob.glob(os.path.join(DIR, "monsters", "*.json"))):
        with open(l_strF, encoding="utf-8") as l_oF:
            l_jM = json.load(l_oF)
        l_jM["file"] = "monsters/" + os.path.basename(l_strF)
        # wiki categories: "<game> bosses/characters/monsters" -> roles, maintenance lists dropped, the rest -> kinds
        l_vKinds, l_vRoles = [], []
        for l_strC in l_jM.get("categories", []):
            if re.match(r"(Articles|Pages) ", l_strC):
                continue
            l_m = re.match(r"(.+) (bosses|characters|monsters)$", l_strC)
            if l_m and re.match(r"(Dragon Quest|Slime|Torneko|Rocket|Itadaki|Fortune)", l_m.group(1)):
                l_vRoles.append({"bosses": "boss", "characters": "character", "monsters": "monster"}[l_m.group(2)] + " in " + l_m.group(1))
            else:
                l_vKinds.append(l_strC)
        l_jM["categories"] = l_vKinds
        l_jM["roles"] = l_vRoles
        l_vOut.append(l_jM)
    return l_vOut


PAGE = r"""<!DOCTYPE html>
<html lang="zh-Hant">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Dragon Quest monster dictionary (reference)</title>
<style>
:root { --bg:#f6f7f9; --panel:#fff; --line:#dde1e7; --text:#1d2330; --dim:#667085; --accent:#2f6fde; --accent-soft:#e8f0fd; --hi:#fff6d6; }
@media (prefers-color-scheme: dark) { :root { --bg:#14171c; --panel:#1c2027; --line:#2c323c; --text:#e6e9ef; --dim:#9aa3b2; --accent:#7aa7ff; --accent-soft:#22314d; --hi:#3a3420; } }
* { box-sizing: border-box; }
html, body { height:100%; }
body { display:flex; flex-direction:column; margin:0; font: 14px/1.45 system-ui, -apple-system, "Segoe UI", "Microsoft JhengHei", sans-serif; background:var(--bg); color:var(--text); }
header { padding:12px 18px; border-bottom:1px solid var(--line); background:var(--panel); display:flex; gap:16px; align-items:baseline; flex-wrap:wrap; }
header h1 { font-size:18px; margin:0; }
header .note { color:var(--dim); font-size:12px; }
.app { display:grid; grid-template-columns: 260px 1fr; flex:1; min-height:0; }
aside { border-right:1px solid var(--line); overflow:auto; background:var(--panel); padding:8px 0; }
aside h3 { font-size:12px; text-transform:uppercase; letter-spacing:.05em; color:var(--dim); margin:12px 14px 4px; display:flex; justify-content:space-between; cursor:pointer; user-select:none; }
aside ul { list-style:none; margin:0; padding:0; }
aside li { padding:3px 14px; cursor:pointer; display:flex; justify-content:space-between; gap:8px; }
aside li:hover { background:var(--accent-soft); }
aside li.on { background:var(--accent); color:#fff; }
aside li .n { color:var(--dim); font-variant-numeric:tabular-nums; }
aside li.on .n { color:#fff; }
aside .filterbox { margin:4px 14px; width:calc(100% - 28px); padding:4px 6px; border:1px solid var(--line); border-radius:4px; background:var(--bg); color:var(--text); }
main { display:flex; flex-direction:column; overflow:hidden; }
.filters { padding:10px 14px; border-bottom:1px solid var(--line); background:var(--panel); display:flex; flex-wrap:wrap; gap:8px 14px; align-items:center; }
.filters input[type=search] { width:260px; }
.filters select { max-width:210px; }
a { color:var(--accent); }
.filters input, .filters select { padding:4px 6px; border:1px solid var(--line); border-radius:4px; background:var(--bg); color:var(--text); font:inherit; }
.filters .rng input { width:64px; }
.filters label { color:var(--dim); font-size:12px; }
.filters .rng { display:flex; align-items:center; gap:3px; }
.chips { display:flex; gap:6px; flex-wrap:wrap; }
.chip { background:var(--accent-soft); border-radius:12px; padding:2px 8px; font-size:12px; cursor:pointer; }
.chip:hover { text-decoration:line-through; }
button { padding:4px 10px; border:1px solid var(--line); border-radius:4px; background:var(--panel); color:var(--text); cursor:pointer; font:inherit; }
button:hover { border-color:var(--accent); }
.count { color:var(--dim); font-size:12px; }
.body { display:grid; grid-template-columns: 1fr 440px; overflow:hidden; flex:1; }
.body.nodetail { grid-template-columns: 1fr 0; }
.tablewrap { overflow:auto; }
table { border-collapse:collapse; width:100%; font-variant-numeric:tabular-nums; }
th, td { padding:4px 8px; border-bottom:1px solid var(--line); text-align:left; white-space:nowrap; }
th { position:sticky; top:0; background:var(--panel); cursor:pointer; user-select:none; font-size:12px; color:var(--dim); z-index:1; }
th.num, td.num { text-align:right; }
th.sorted { color:var(--accent); }
tbody tr { cursor:pointer; }
tbody tr:hover { background:var(--accent-soft); }
tbody tr.sel { background:var(--hi); }
td.game, td.loc { max-width:260px; overflow:hidden; text-overflow:ellipsis; }
td .var { color:var(--dim); font-size:12px; }
.more { padding:10px; text-align:center; }
.detail { border-left:1px solid var(--line); overflow:auto; background:var(--panel); padding:14px 16px; }
.detail h2 { margin:0 0 2px; font-size:20px; }
.detail .sub { color:var(--dim); margin-bottom:8px; }
.detail .tags { display:flex; gap:6px; flex-wrap:wrap; margin:6px 0 10px; }
.detail .tag { background:var(--accent-soft); border-radius:10px; padding:1px 8px; font-size:12px; cursor:pointer; }
.detail section { border:1px solid var(--line); border-radius:6px; margin:10px 0; }
.detail section h4 { margin:0; padding:6px 10px; background:var(--accent-soft); border-radius:6px 6px 0 0; font-size:13px; }
.detail section h5 { margin:8px 10px 2px; font-size:12px; color:var(--dim); }
.detail dl { display:grid; grid-template-columns: 120px 1fr; margin:6px 10px; gap:2px 10px; font-size:13px; }
.detail dt { color:var(--dim); }
.detail dd { margin:0; word-break:break-word; }
.detail .stats { display:grid; grid-template-columns: repeat(4, 1fr); margin:6px 10px; gap:4px; text-align:center; }
.detail .stats div { background:var(--bg); border-radius:4px; padding:3px; }
.detail .stats b { display:block; font-size:11px; color:var(--dim); font-weight:normal; }
.detail a { color:var(--accent); }
.empty { color:var(--dim); padding:30px; text-align:center; }
header nav { display:flex; gap:4px; }
header nav a { padding:3px 10px; border-radius:4px; text-decoration:none; }
header nav a.on { background:var(--accent); color:#fff; }
#lang { margin-left:auto; }
.grid { display:grid; grid-template-columns: repeat(auto-fill, minmax(128px, 1fr)); gap:8px; padding:10px; }
.card { background:var(--panel); border:1px solid var(--line); border-radius:6px; padding:6px; cursor:pointer; text-align:center; display:flex; flex-direction:column; align-items:center; }
.card:hover { border-color:var(--accent); }
.card.sel { background:var(--hi); }
.card .pic { width:112px; height:112px; display:flex; align-items:center; justify-content:center; }
.card img { max-width:112px; max-height:112px; object-fit:contain; }
.card img.px, .detail img.px { image-rendering:pixelated; }
.card .nopic { color:var(--dim); font-size:11px; }
.card .nm { font-size:12px; margin-top:4px; line-height:1.25; word-break:break-word; }
.card .gm { font-size:11px; color:var(--dim); }
.detail .sprites { display:flex; flex-wrap:wrap; gap:8px; margin:6px 10px; }
.detail .sprites a { display:flex; align-items:center; justify-content:center; width:96px; height:96px; background:var(--bg); border-radius:4px; }
.detail .sprites img { max-width:96px; max-height:96px; object-fit:contain; }
.view-sprites table, .view-table .grid, .view-table #sortBy { display:none; }
</style>
</head>
<body>
<header>
  <h1 data-t="title">Dragon Quest monster dictionary</h1>
  <nav><a href="dq_monsters.html" class="__NAVT__" data-t="navTable">Table</a><a href="dq_monster_sprites.html" class="__NAVS__" data-t="navSprites">Sprites</a></nav>
  <span class="note"><span data-t="note1">Reference only (for balancing; never in the game). Data:</span> <a href="https://dragon-quest.org" target="_blank" rel="noopener">Dragon Quest Wiki</a>, CC BY-SA 3.0, <span data-t="fetched">fetched</span> __FETCHED__. <span data-t="note2">Sprites are shown from the wiki, never saved here.</span></span>
  <button id="lang" title="中文 / English"></button>
</header>
<div class="app">
  <aside id="side"></aside>
  <main>
    <div class="filters">
      <input type="search" id="q" data-tp="search" placeholder="">
      <select id="fGame"><option data-t="allGames" value="">All games</option></select>
      <select id="fFamily"><option data-t="allFamilies" value="">All families</option></select>
      <select id="fKind"><option data-t="allKinds" value="">All kinds</option></select>
      <select id="fRole"><option data-t="allRoles" value="">All roles</option></select>
      <select id="fVariant"><option data-t="allVariants" value="">All variants</option><option data-t="normalOnly" value="-">Normal only</option></select>
      <span class="rng"><label>HP</label><input id="hpMin" type="number" data-tp="min"><input id="hpMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="ATK">ATK</label><input id="atkMin" type="number" data-tp="min"><input id="atkMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="DEF">DEF</label><input id="defMin" type="number" data-tp="min"><input id="defMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="AGI">AGI</label><input id="agiMin" type="number" data-tp="min"><input id="agiMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="EXP">EXP</label><input id="expMin" type="number" data-tp="min"><input id="expMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="Gold">Gold</label><input id="goldMin" type="number" data-tp="min"><input id="goldMax" type="number" data-tp="max"></span>
      <label><input type="checkbox" id="fNoStats"> <span data-t="noStats">pages with no stats</span></label>
      <select id="sortBy"><option data-t="sortName" value="name,1">Sort: name</option><option value="hp,-1">HP</option><option value="attack,-1" data-t="ATK">ATK</option><option value="defense,-1" data-t="DEF">DEF</option><option value="agility,-1" data-t="AGI">AGI</option><option value="exp,-1" data-t="EXP">EXP</option><option value="gold,-1" data-t="Gold">Gold</option></select>
      <button id="reset" data-t="clear">Clear</button>
      <button id="csv" data-t="csv">Save as CSV</button>
      <span class="count" id="count"></span>
    </div>
    <div class="body nodetail view-__VIEW__" id="body">
      <div class="tablewrap" id="tw">
        <div class="grid" id="grid"></div>
        <table><thead><tr id="head"></tr></thead><tbody id="rows"></tbody></table>
        <div class="more" id="more"></div>
      </div>
      <div class="detail" id="detail"></div>
    </div>
  </main>
</div>
<script id="data" type="application/json">__DATA__</script>
<script>
"use strict";
const VIEW = "__VIEW__";
// ---- languages: the page's words; the wiki's data stays English (names, places, spells), its field names are translated
const UI = {
  en: { title: "Dragon Quest monster dictionary", navTable: "Table", navSprites: "Sprites", lang: "中文",
        note1: "Reference only (for balancing; never in the game). Data:", fetched: "fetched", note2: "Sprites are shown from the wiki, never saved here.",
        search: "Name, Japanese name, place, spell, item...", allGames: "All games", allFamilies: "All families", allKinds: "All kinds",
        allRoles: "All roles", allVariants: "All variants", normalOnly: "Normal only", sortName: "Sort: name", min: "min", max: "max",
        noStats: "pages with no stats", clear: "Clear", csv: "Save as CSV",
        Games: "Games", Families: "Families", Kinds: "Kinds (wiki categories)", Roles: "Roles (boss, character...)",
        find: { game: "find a game...", family: "find a family...", kind: "find a kind...", role: "find a role..." },
        rows: "rows", monsters: "monsters", none: "No monster matches. Clear a filter.", more: (n, left) => "Show " + n + " more (" + left + " left)",
        wiki: "Wiki page", artwork: "artwork", first: "first", old: "old", appears: "Appears in:", resist: "Resistances",
        spritesH: "Sprites (on the wiki)", noTable: "The wiki has no stats table for it.", noPic: "no picture", lostPic: "picture missing on the wiki",
        boss: "boss in ", character: "character in ", monster: "monster in ",
        Monster: "Monster", Game: "Game", HP: "HP", MP: "MP", ATK: "ATK", DEF: "DEF", AGI: "AGI", EVA: "EVA", EXP: "EXP", Gold: "Gold", Family: "Family", Where: "Where" },
  zh: { title: "勇者鬥惡龍怪物辭典", navTable: "表格", navSprites: "圖鑑", lang: "EN",
        note1: "僅供參考（平衡數值用，不放進遊戲）。資料：", fetched: "抓取於", note2: "精靈圖直接從 wiki 顯示，不存在本機。",
        search: "名字、日文名、地點、咒文、道具……", allGames: "全部遊戲", allFamilies: "全部科別", allKinds: "全部種類",
        allRoles: "全部角色", allVariants: "全部變體", normalOnly: "只看一般", sortName: "排序：名字", min: "最小", max: "最大",
        noStats: "沒有數值的頁面", clear: "清除", csv: "存成 CSV",
        Games: "遊戲", Families: "科別", Kinds: "種類（wiki 分類）", Roles: "角色（頭目、人物……）",
        find: { game: "找遊戲……", family: "找科別……", kind: "找種類……", role: "找角色……" },
        rows: "列", monsters: "隻怪物", none: "沒有符合的怪物，請清除篩選。", more: (n, left) => "再顯示 " + n + " 筆（還有 " + left + " 筆）",
        wiki: "Wiki 頁面", artwork: "美術圖", first: "首次登場", old: "舊名", appears: "出場作品：", resist: "抗性",
        spritesH: "精靈圖（在 wiki 上）", noTable: "wiki 上沒有牠的數值表。", noPic: "沒有圖", lostPic: "wiki 上的圖已遺失",
        boss: "頭目：", character: "人物：", monster: "怪物：",
        Monster: "怪物", Game: "遊戲", HP: "HP", MP: "MP", ATK: "攻擊", DEF: "防禦", AGI: "敏捷", EVA: "閃避", EXP: "經驗", Gold: "金錢", Family: "科別", Where: "出沒地點" } };
const ZH = {
  fam: { Beast: "野獸系", Demon: "惡魔系", Material: "物質系", Dragon: "龍系", Undead: "不死系", Slime: "史萊姆系", Nature: "自然系",
         Floating: "飄浮系", floating: "飄浮系", Humanoid: "人型系", Bird: "鳥系", Bug: "蟲系", Aquatic: "水棲系", Aquatics: "水棲系", Inorganic: "無機系",
         None: "無", Machine: "機械系", Zombie: "殭屍系", Elemental: "元素系", Plant: "植物系", Devil: "惡魔系", Water: "水系",
         Amorphous: "不定形系", Metal: "金屬系", Incarni: "化身系", beast: "野獸系", "Slime family": "史萊姆系", "Bird family": "鳥系",
         "Bug family": "蟲系", "Demon family": "惡魔系", "Water family": "水系", "??? family": "???系", "Q family": "Q 系" },
  kind: { Slimes: "史萊姆", "Plant monsters": "植物怪物", Dragons: "龍", Demons: "惡魔", Aquatics: "水棲", "Greek mythology": "希臘神話",
          "Zombie family": "殭屍系", Dinosaurs: "恐龍", "Rarefied monsters": "轉生怪物", Faeries: "妖精", Elementals: "元素",
          "Japanese mythology": "日本神話", Snakes: "蛇", Bats: "蝙蝠", Cephalopods: "頭足類", "Frogs and toads": "青蛙與蟾蜍",
          "Arabian mythology": "阿拉伯神話", Bugs: "蟲", Amphibians: "兩棲類", Crustaceans: "甲殼類", "Goetic demons": "所羅門魔神",
          Skeleton: "骷髏", Turtles: "烏龜", Ghosts: "幽靈", "Egyptian mythology": "埃及神話", "Norse mythology": "北歐神話",
          "Bejeweled monsters": "寶石怪物", "Butterflies and moths": "蝴蝶與蛾", "Fungus monsters": "蕈菇怪物", Salamanders: "蠑螈",
          "Metal slimes": "金屬史萊姆", Birds: "鳥", Golems: "魔像", Mimics: "寶箱怪", Fish: "魚", Wolves: "狼", Spiders: "蜘蛛",
          Cats: "貓", Mummies: "木乃伊", Vampires: "吸血鬼", Knights: "騎士", Giants: "巨人", Robots: "機器人", Trolls: "巨魔" },
  var: { Vicious: "凶暴", Malicious: "邪惡", "Vicious version": "凶暴版", "Rampaging Version": "狂暴版", "Rampaging version": "狂暴版" },
  ver: { nes: "紅白機版", remake: "重製版", snes: "超任版", gbc: "GBC 版", sfc: "超任版", mobile: "手機版" },
  field: { hp: "HP", mp: "MP", attack: "攻擊", defense: "防禦", defence: "防禦", agility: "敏捷", evasion: "閃避", exp: "經驗", experience: "經驗",
           gold: "金錢", family: "科別", spells: "咒文", skills: "特技", skill: "技能", locations: "出沒地點", location: "出沒地點",
           bestiaryNumber: "圖鑑編號", bestiary: "圖鑑", listNumber: "編號", items: "掉落道具", item: "掉落道具", drop: "掉落",
           droppedItem: "掉落道具", treasure: "寶物", steal: "偷取", description: "說明", "in-game-description": "遊戲內說明",
           fieldNotes: "觀察筆記", trivia: "小知識", wisdom: "智慧", habitat: "棲息地", habitats: "棲息地", rank: "等級階級", traits: "特性",
           tameRate: "收服率", lvl: "等級", level: "等級", resistances: "抗性", talents: "天賦", synthesis: "配合", weapons: "武器",
           "breeding chart": "配合表", breeding: "配合", abilities: "能力", move: "行動", weight: "重量", role: "職能", size: "體型",
           "remake-changes": "重製版改動", element: "屬性", target: "目標", fusions: "合成", safekeeping: "保管", console: "主機", romaji: "羅馬拼音" },
  res: { fire: "火", ice: "冰", wind: "風", dark: "暗", light: "光", earth: "土", water: "水", electricity: "電", lightning: "雷",
         frizz: "火焰", sizz: "閃熱", crack: "冰凍", woosh: "真空", bang: "爆炸", zap: "雷電", whack: "即死", kamikazee: "自爆",
         poof: "放逐", sap: "降防", kasap: "降防", fizzle: "封咒", dazzle: "幻惑", snooze: "睡眠", sleep: "睡眠", poison: "毒",
         paralysis: "麻痺", stun: "麻痺", fuddle: "混亂", confusion: "混亂", drain: "吸取 MP", "drain-magic": "吸取 MP",
         "mp-absorption": "吸取 MP", deceleratle: "減速", decelerate: "減速", charm: "魅惑", beguile: "魅惑", "fire-breath": "火焰吐息",
         "cool-breath": "冷氣吐息", "ice-breath": "冰冷吐息", "burning-breath": "灼熱吐息", strike: "打擊", blunt: "打擊",
         explosion: "爆炸", "ban-dance": "封舞", dance: "舞蹈", rock: "岩石", stumble: "絆倒", curse: "詛咒", elemental: "屬性",
         bedazzlement: "幻惑", antimagic: "魔封", "instant-death": "即死", death: "即死", army: "軍團", troop: "軍團", curse2: "詛咒",
         "spell-seal": "封咒", "physical-seal": "封體技", "martial-seal": "封武技", "breath-seal": "封吐息", blind: "目盲", laugh: "笑",
         divine: "神聖", gravity: "重力", slash: "斬擊", impact: "衝擊", piercing: "穿刺", flame: "火焰", shock: "衝擊", thwack: "即死",
         zam: "神聖", enthrall: "魅惑", hobble: "降速", grapple: "擒抱", status: "異常狀態", attack: "攻擊", debilitation: "弱化" } };
let LANG = localStorage.getItem("dqLang") || ((navigator.language || "").toLowerCase().startsWith("zh") ? "zh" : "en");
const T = k => UI[LANG][k] ?? UI.en[k] ?? k;
const TR = (group, v) => (LANG === "zh" && ZH[group][v]) || v;            // a data word in the language (English when unknown)
const famName = v => TR("fam", String(v).replace(/^Special \((.*)\)$/, "$1")) + (/^Special \(/.test(v) && LANG === "zh" ? "（特殊）" : "");
const roleName = v => { const m = /^(boss|character|monster) in (.+)$/.exec(v); return m ? T(m[1]) + SHORT(m[2]) : v; };
const resName = k => { const b = k.replace(/-resist$/, ""); return LANG === "zh" && ZH.res[b] ? ZH.res[b] + " " + b : b; };
function applyLang() {
  document.documentElement.lang = LANG === "zh" ? "zh-Hant" : "en";
  document.title = T("title");
  document.querySelectorAll("[data-t]").forEach(e => e.textContent = T(e.dataset.t));
  document.querySelectorAll("[data-tp]").forEach(e => e.placeholder = T(e.dataset.tp));
  document.getElementById("lang").textContent = T("lang");
}
const M = JSON.parse(document.getElementById("data").textContent);
const NUM = ["hp","mp","attack","defense","agility","exp","gold"];
const COLS = [
  {k:"name", t:"Monster"}, {k:"game", t:"Game", cls:"game"}, {k:"hp", t:"HP", num:1}, {k:"mp", t:"MP", num:1},
  {k:"attack", t:"ATK", num:1}, {k:"defense", t:"DEF", num:1}, {k:"agility", t:"AGI", num:1}, {k:"evasion", t:"EVA"},
  {k:"exp", t:"EXP", num:1}, {k:"gold", t:"Gold", num:1}, {k:"family", t:"Family"}, {k:"locations", t:"Where", cls:"loc"}];
const SHORT = s => String(s).replace(/^Dragon Quest\b:?\s*/, "DQ ").replace(/^DQ (Monsters)/, "DQM").trim();
const splitFam = s => String(s||"").split(/\s*(?:&|;|,|\/| and )\s*/).map(x => x.trim()).filter(x => x && x !== "?" );

// one row per monster x game x variant x version
const ROWS = [];
M.forEach((m, mi) => {
  const kinds = m.categories || [], roles = m.roles || [];
  (m.games || []).forEach((g, gi) => {
    const vers = g.versions ? Object.entries(g.versions) : [["", {}]];
    vers.forEach(([vk, v]) => {
      const r = Object.assign({}, g, v);
      delete r.versions;
      const row = {mi, gi, vk, name: m.name, game: g.game || "", variant: g.variant || "", version: vk, kinds, roles,
                   family: r.family || "", locations: r.locations || "", evasion: r.evasion ?? ""};
      NUM.forEach(k => row[k] = r[k]);
      row.text = [m.name, m.kanji, m.romanji, m.old, r.locations, r.spells, r.skills, r.item, r.steal, r.description, r.family].filter(Boolean).join(" ").toLowerCase();
      row.fams = splitFam(r.family);
      ROWS.push(row);
    });
  });
  if (!(m.games || []).length) {   // a page with no stats table: its games from the wiki's categories
    ROWS.push({mi, gi: -1, vk: "", name: m.name, game: (m.appears_in || []).join("; "), games: m.appears_in || [], variant: "", version: "", kinds, roles,
               family: "", locations: "", evasion: "", fams: [], nostats: true,
               text: [m.name, m.kanji, m.romanji, m.old].filter(Boolean).join(" ").toLowerCase()});
  }
});

const count = (f) => { const c = new Map(); ROWS.forEach(r => f(r).forEach(v => v && c.set(v, (c.get(v)||0) + 1))); return [...c.entries()]; };
const rowGames = r => r.nostats ? r.games : [r.game];
const CAT = {
  game: count(rowGames).sort((a, b) => a[0].localeCompare(b[0])),
  family: count(r => r.fams).sort((a, b) => b[1] - a[1]),
  kind: count(r => r.kinds).sort((a, b) => b[1] - a[1]),
  role: count(r => r.roles).sort((a, b) => a[0].localeCompare(b[0])),
  variant: count(r => [r.variant]).sort((a, b) => b[1] - a[1]),
};
const S = { q: "", game: "", family: "", kind: "", role: "", variant: "", nostats: false, sort: "name", dir: 1, shown: 300, sel: -1 };

function fillSelect(id, list, name) {
  const el = document.getElementById(id);
  [...el.options].filter(o => !o.dataset.t).forEach(o => o.remove());   // keep the "All ..." lines, redo the rest
  list.forEach(([v, n]) => { if (!v) return; const o = document.createElement("option"); o.value = v; o.textContent = name(v) + " (" + n + ")"; el.appendChild(o); });
}
const LABEL = { game: SHORT, family: famName, kind: v => TR("kind", v), role: roleName, variant: v => TR("var", v) };
function fillSelects() {
  fillSelect("fGame", CAT.game, LABEL.game); fillSelect("fFamily", CAT.family, LABEL.family); fillSelect("fKind", CAT.kind, LABEL.kind);
  fillSelect("fRole", CAT.role, LABEL.role); fillSelect("fVariant", CAT.variant, LABEL.variant);
}

function side() {
  const el = document.getElementById("side");
  el.innerHTML = "";
  [["game", "Games"], ["family", "Families"], ["kind", "Kinds"], ["role", "Roles"]].forEach(([key, title]) => {
    const h = document.createElement("h3"); h.textContent = T(title); el.appendChild(h);
    const box = document.createElement("input"); box.className = "filterbox"; box.placeholder = T("find")[key]; el.appendChild(box);
    const ul = document.createElement("ul"); el.appendChild(ul);
    const draw = () => {
      ul.innerHTML = "";
      const q = box.value.toLowerCase();
      CAT[key].filter(([v]) => !q || v.toLowerCase().includes(q) || LABEL[key](v).toLowerCase().includes(q)).forEach(([v, n]) => {
        const li = document.createElement("li"); if (S[key] === v) li.className = "on";
        li.innerHTML = "<span></span><span class=n></span>"; li.firstChild.textContent = LABEL[key](v); li.title = v; li.lastChild.textContent = n;
        li.onclick = () => { S[key] = S[key] === v ? "" : v; sync(); };
        ul.appendChild(li);
      });
    };
    box.oninput = draw; draw();
  });
}

const val = id => { const v = document.getElementById(id).value; return v === "" ? null : Number(v); };
function match(r) {
  if (S.nostats ? !r.nostats : r.nostats) return false;
  if (S.q && !S.q.split(/\s+/).every(w => r.text.includes(w))) return false;
  if (S.game && !rowGames(r).includes(S.game)) return false;
  if (S.family && !r.fams.includes(S.family)) return false;
  if (S.kind && !r.kinds.includes(S.kind)) return false;
  if (S.role && !r.roles.includes(S.role)) return false;
  if (S.variant === "-" ? r.variant : S.variant && r.variant !== S.variant) return false;
  for (const [k, id] of [["hp","hp"],["attack","atk"],["defense","def"],["agility","agi"],["exp","exp"],["gold","gold"]]) {
    const lo = val(id + "Min"), hi = val(id + "Max");
    if (lo === null && hi === null) continue;
    const x = r[k];
    if (typeof x !== "number") return false;
    if (lo !== null && x < lo) return false;
    if (hi !== null && x > hi) return false;
  }
  return true;
}
function cmp(a, b) {
  const x = a[S.sort], y = b[S.sort];
  const nx = typeof x === "number", ny = typeof y === "number";
  if (nx && ny) return (x - y) * S.dir;
  if (nx !== ny) return nx ? -1 : 1;   // numbers first, then the rest
  return String(x ?? "").localeCompare(String(y ?? "")) * S.dir || a.name.localeCompare(b.name);
}

let LIST = [];
function render() {
  LIST = ROWS.filter(match).sort(cmp);
  document.getElementById("count").textContent = LIST.length + " " + T("rows") + ", " + new Set(LIST.map(r => r.mi)).size + " " + T("monsters");
  if (VIEW === "sprites") return grid();
  const head = document.getElementById("head");
  head.innerHTML = "";
  COLS.forEach(c => {
    const th = document.createElement("th"); th.textContent = T(c.t) + (S.sort === c.k ? (S.dir > 0 ? " ▲" : " ▼") : "");
    if (c.num) th.className = "num"; if (S.sort === c.k) th.classList.add("sorted");
    th.onclick = () => { if (S.sort === c.k) S.dir = -S.dir; else { S.sort = c.k; S.dir = c.num ? -1 : 1; } render(); };
    head.appendChild(th);
  });
  const tb = document.getElementById("rows");
  const frag = document.createDocumentFragment();
  LIST.slice(0, S.shown).forEach((r, i) => {
    const tr = document.createElement("tr");
    if (r.mi === S.sel) tr.className = "sel";
    COLS.forEach(c => {
      const td = document.createElement("td");
      if (c.num) td.className = "num"; if (c.cls) td.classList.add(c.cls);
      let v = r[c.k];
      if (c.k === "game") { td.title = v; v = SHORT(v); }
      if (c.k === "locations") td.title = v;
      td.textContent = v ?? "";
      if (c.k === "name" && (r.variant || r.version)) { const s = document.createElement("span"); s.className = "var"; s.textContent = "  " + [TR("var", r.variant), TR("ver", r.version)].filter(Boolean).join(" / "); td.appendChild(s); }
      tr.appendChild(td);
    });
    tr.onclick = () => { S.sel = r.mi; detail(r.mi); document.querySelectorAll("tbody tr.sel").forEach(x => x.classList.remove("sel")); tr.classList.add("sel"); };
    frag.appendChild(tr);
  });
  tb.innerHTML = ""; tb.appendChild(frag);
  const more = document.getElementById("more");
  more.innerHTML = "";
  if (!LIST.length) more.innerHTML = "<div class=empty>" + T("none") + "</div>";
  else if (LIST.length > S.shown) { const b = document.createElement("button"); b.textContent = T("more")(Math.min(300, LIST.length - S.shown), LIST.length - S.shown); b.onclick = () => { S.shown += 300; render(); }; more.appendChild(b); }
}

const esc = s => String(s ?? "").replace(/[&<>"]/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
const link = (u, t) => '<a href="' + esc(u) + '" target="_blank" rel="noopener">' + esc(t) + "</a>";
const SKIP = new Set(["game","template","variant","versions","sprites","name","kanji","romanji"]);
function block(o) {
  const stats = ["hp","mp","attack","defense","agility","evasion","exp","gold"].filter(k => o[k] !== undefined);
  let h = stats.length ? '<div class="stats">' + stats.map(k => "<div><b>" + esc(T({hp:"HP",mp:"MP",attack:"ATK",defense:"DEF",agility:"AGI",evasion:"EVA",exp:"EXP",gold:"Gold"}[k])) + "</b>" + esc(o[k]) + "</div>").join("") + "</div>" : "";
  const rest = Object.entries(o).filter(([k]) => !SKIP.has(k) && !stats.includes(k) && !k.endsWith("resist"));
  if (rest.length) h += "<dl>" + rest.map(([k, v]) => "<dt title=\"" + esc(k) + "\">" + esc(TR("field", k)) + "</dt><dd>" + esc(v) + "</dd>").join("") + "</dl>";
  const res = Object.entries(o).filter(([k]) => k.endsWith("resist"));
  if (res.length) h += "<h5>" + T("resist") + "</h5><dl>" + res.map(([k, v]) => "<dt>" + esc(resName(k)) + "</dt><dd>" + esc(v) + "</dd>").join("") + "</dl>";
  if (o.sprites && VIEW === "sprites") h += '<h5>' + T("spritesH") + '</h5><div class="sprites">' + o.sprites.map(u => link(u, "").replace("></a>", ' title="' + esc(decodeURIComponent(u.split("/").pop())) + '"><img loading="lazy" src="' + esc(u) + '" onload="if(this.naturalWidth<=96)this.classList.add(\'px\')" alt=""></a>')).join("") + "</div>";
  else if (o.sprites) h += "<h5>" + T("spritesH") + "</h5><dl><dt></dt><dd>" + o.sprites.map((u, i) => link(u, decodeURIComponent(u.split("/").pop() || "sprite " + (i + 1)).replace(/_/g, " "))).join("<br>") + "</dd></dl>";
  return h;
}
function detail(mi) {
  const m = M[mi];
  document.getElementById("body").classList.remove("nodetail");
  let h = '<button style="float:right" id="close">×</button><h2>' + esc(m.name) + "</h2>";
  h += '<div class="sub">' + [m.kanji, m.romanji, m.old ? T("old") + ": " + m.old : ""].filter(Boolean).map(esc).join(" · ") + "</div>";
  h += "<div>" + link(m.source, T("wiki")) + (m.art ? " · " + m.art.map((u, i) => link(u, T("artwork") + (m.art.length > 1 ? " " + (i + 1) : ""))).join(" · ") : "") + (m.first_game ? " · " + T("first") + ": " + esc(m.first_game) : "") + "</div>";
  h += '<div class="tags">' + (m.categories || []).map(c => '<span class="tag" data-kind="' + esc(c) + '">' + esc(LABEL.kind(c)) + "</span>").join("") + (m.roles || []).map(c => '<span class="tag" data-role="' + esc(c) + '">' + esc(roleName(c)) + "</span>").join("") + "</div>";
  if (m.appears_in && m.appears_in.length) h += '<div class="sub">' + T("appears") + " " + m.appears_in.map(g => '<span class="tag" data-game="' + esc(g) + '">' + esc(SHORT(g)) + "</span>").join(" ") + "</div>";
  (m.games || []).forEach(g => {
    h += "<section><h4>" + esc(g.game) + (g.variant ? " — " + esc(TR("var", g.variant)) : "") + "</h4>";
    if (g.versions) { h += block(Object.fromEntries(Object.entries(g).filter(([k]) => k !== "versions"))); Object.entries(g.versions).forEach(([vk, v]) => { h += "<h5>" + esc(TR("ver", vk)) + "</h5>" + block(v); }); }
    else h += block(g);
    h += "</section>";
  });
  if (!(m.games || []).length) h += '<div class="empty">' + T("noTable") + '</div>';
  const d = document.getElementById("detail");
  d.innerHTML = h; d.scrollTop = 0;
  document.getElementById("close").onclick = () => { document.getElementById("body").classList.add("nodetail"); S.sel = -1; render(); };
  d.querySelectorAll("[data-kind]").forEach(t => t.onclick = () => { S.kind = t.dataset.kind; sync(); });
  d.querySelectorAll("[data-role]").forEach(t => t.onclick = () => { S.role = t.dataset.role; sync(); });
  d.querySelectorAll("[data-game]").forEach(t => t.onclick = () => { S.game = t.dataset.game; sync(); });
}

function sync() {   // the state to the controls, then draw
  document.getElementById("fGame").value = S.game; document.getElementById("fFamily").value = S.family;
  document.getElementById("fKind").value = S.kind; document.getElementById("fRole").value = S.role; document.getElementById("fVariant").value = S.variant;
  S.shown = 300; side(); render();
}
document.getElementById("q").oninput = e => { S.q = e.target.value.trim().toLowerCase(); S.shown = 300; render(); };
[["fGame","game"],["fFamily","family"],["fKind","kind"],["fRole","role"],["fVariant","variant"]].forEach(([id, k]) => document.getElementById(id).onchange = e => { S[k] = e.target.value; sync(); });
document.querySelectorAll(".rng input").forEach(i => i.oninput = () => { S.shown = 300; render(); });
document.getElementById("fNoStats").onchange = e => { S.nostats = e.target.checked; sync(); };
document.getElementById("reset").onclick = () => {
  Object.assign(S, { q: "", game: "", family: "", kind: "", role: "", variant: "", nostats: false });
  document.getElementById("q").value = ""; document.getElementById("fNoStats").checked = false;
  document.querySelectorAll(".rng input").forEach(i => i.value = ""); sync();
};
document.getElementById("csv").onclick = () => {
  const keys = ["name","game","variant","version","hp","mp","attack","defense","agility","evasion","exp","gold","family","locations"];
  const q = v => '"' + String(v ?? "").replace(/"/g, '""') + '"';
  const text = "﻿" + keys.join(",") + "\n" + LIST.map(r => keys.map(k => q(r[k])).join(",")).join("\n");
  const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob([text], {type: "text/csv"})); a.download = "dq_monsters_filtered.csv"; a.click();
};
document.getElementById("sortBy").onchange = e => { const [k, d] = e.target.value.split(","); S.sort = k; S.dir = Number(d); S.shown = 300; render(); };

document.getElementById("lang").onclick = () => {
  LANG = LANG === "zh" ? "en" : "zh";
  localStorage.setItem("dqLang", LANG);
  applyLang(); fillSelects(); sync();
  if (S.sel >= 0) detail(S.sel);
};

// the sprite page: one card per monster; the sprite of the game it is filtered to (else its first one)
function rowSprite(r) {
  const g = (M[r.mi].games || [])[r.gi];
  if (!g) return null;
  const v = r.vk && g.versions ? g.versions[r.vk] : null;
  return ((v && v.sprites) || g.sprites || [])[0] || null;
}
function anySprite(m) {
  for (const g of m.games || []) {
    if (g.sprites && g.sprites.length) return g.sprites[0];
    for (const v of Object.values(g.versions || {})) if (v.sprites && v.sprites.length) return v.sprites[0];
  }
  return (m.art || [])[0] || null;
}
function grid() {
  const seen = new Map();
  LIST.forEach(r => { const c = seen.get(r.mi); if (!c) seen.set(r.mi, {r, pic: rowSprite(r)}); else if (!c.pic) { const p = rowSprite(r); if (p) { c.pic = p; c.r = r; } } });
  const cards = [...seen.values()];
  const el = document.getElementById("grid");
  const frag = document.createDocumentFragment();
  cards.slice(0, S.shown).forEach(({r, pic}) => {
    const m = M[r.mi];
    pic = pic || anySprite(m);
    const d = document.createElement("div"); d.className = "card" + (r.mi === S.sel ? " sel" : "");
    d.title = m.name + (r.game ? " — " + r.game : "");
    const box = document.createElement("div"); box.className = "pic";
    if (pic) {
      const img = document.createElement("img"); img.loading = "lazy"; img.alt = m.name; img.src = pic;
      img.onload = () => { if (img.naturalWidth <= 96) img.classList.add("px"); };
      img.onerror = () => { box.innerHTML = '<span class="nopic">' + T("lostPic") + '</span>'; };
      box.appendChild(img);
    } else box.innerHTML = '<span class="nopic">' + T("noPic") + '</span>';
    d.appendChild(box);
    const nm = document.createElement("div"); nm.className = "nm"; nm.textContent = m.name; d.appendChild(nm);
    const sk = S.sort !== "name" && typeof r[S.sort] === "number" ? " · " + T({hp:"HP",attack:"ATK",defense:"DEF",agility:"AGI",exp:"EXP",gold:"Gold"}[S.sort] || S.sort) + " " + r[S.sort] : "";
    const gm = document.createElement("div"); gm.className = "gm"; gm.textContent = (r.game ? SHORT(r.game) : "") + sk; d.appendChild(gm);
    d.onclick = () => { S.sel = r.mi; detail(r.mi); el.querySelectorAll(".card.sel").forEach(x => x.classList.remove("sel")); d.classList.add("sel"); };
    frag.appendChild(d);
  });
  el.innerHTML = ""; el.appendChild(frag);
  document.getElementById("count").textContent = cards.length + " " + T("monsters");
  const more = document.getElementById("more");
  more.innerHTML = "";
  if (!cards.length) more.innerHTML = "<div class=empty>" + T("none") + "</div>";
  else if (cards.length > S.shown) { const b = document.createElement("button"); b.textContent = T("more")(Math.min(300, cards.length - S.shown), cards.length - S.shown); b.onclick = () => { S.shown += 300; render(); }; more.appendChild(b); }
}
applyLang(); fillSelects(); sync();
</script>
</body>
</html>
"""


def main():
    l_vM = f_Load()
    l_strData = json.dumps(l_vM, ensure_ascii=False, separators=(",", ":")).replace("</", "<\\/")
    l_strFetched = time.strftime("%Y-%m-%d")
    l_strIndex = os.path.join(DIR, "index.json")
    if os.path.exists(l_strIndex):
        with open(l_strIndex, encoding="utf-8") as l_oF:
            l_strFetched = json.load(l_oF).get("fetched", l_strFetched)
    for l_strName, l_strView in (("dq_monsters.html", "table"), ("dq_monster_sprites.html", "sprites")):
        l_strOut = os.path.join(DIR, l_strName)
        l_strPage = PAGE.replace("__VIEW__", l_strView).replace("__NAVT__", "on" if l_strView == "table" else "")
        l_strPage = l_strPage.replace("__NAVS__", "on" if l_strView == "sprites" else "")
        with open(l_strOut, "w", encoding="utf-8", newline="\n") as l_oF:
            l_oF.write(l_strPage.replace("__FETCHED__", l_strFetched).replace("__DATA__", l_strData))
        print(f"wrote {l_strOut} ({len(l_vM)} monsters, {os.path.getsize(l_strOut) / 1e6:.1f} MB)")


if __name__ == "__main__":
    main()
