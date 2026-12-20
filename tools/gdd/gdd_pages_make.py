"""gdd_pages_make.py -- the GDD pages about how the game is made: the art and presentation, and the tools and tests."""
import glob
import os

from gdd_html import T, TE, h2, h3, p, ul, ol, table, formula, note, figure, img, see_also, doc_link, src_link, esc
from gdd_data import ROOT, MEDIA


def f_Count(pattern):
    return len(glob.glob(os.path.join(ROOT, pattern), recursive=True))


def f_Art(d, w):
    toc = [('engine', 'The engine', '引擎'), ('sprites', 'Map sprites', '地圖圖片'), ('hero', 'The hero', '主角'),
           ('monsters', 'Monster art', '怪物美術'), ('floors3d', '3D floors', '3D 樓層'), ('battle3d', 'The 3D battle', '3D 戰鬥'),
           ('fx', 'Effects', '特效'), ('ui', 'The UI', '介面'), ('sound', 'Sound and music', '音效與音樂'), ('files', 'Files by key', '檔案以 key 命名')]
    b = h2('engine', 'The engine', '引擎')
    b += p('Our own C++ engine on <b>bgfx</b> (Direct3D 11 on Windows; Vulkan and OpenGL; WebGPU on the web). The game\'s '
           'screens are a tree of nodes; 2D sprites, rigs, particles and glTF models draw through one renderer, and the map '
           'and the battle stand in a 3D scene.',
           '我們自己的 C++ 引擎，建在 <b>bgfx</b> 上（Windows 用 Direct3D 11；也有 Vulkan、OpenGL；網頁用 WebGPU）。遊戲畫面是一棵'
           '節點樹；2D 圖片、骨架動畫、粒子和 glTF 模型都經過同一個渲染器，地圖和戰鬥都在 3D 場景裡。')
    b += h2('sprites', 'Map sprites', '地圖圖片')
    n = f_Count('art_raw/sprites/*.png')
    b += p('%d sprites, 32×32 pixel art, one file each in <code>art_raw/sprites/</code>, packed into <code>game.atlas</code> by the atlas '
           'tool. An art style (<code>assets/media/styles/</code>) can replace the whole set. They stand on the 3D floor as boards.' % n,
           '%d 張 32×32 像素圖，每張一個檔案在 <code>art_raw/sprites/</code>，由圖集工具打包成 <code>game.atlas</code>。'
           '美術風格（<code>assets/media/styles/</code>）可以替換整組。它們以看板的方式站在 3D 地面上。' % n)
    pics = ''
    for name in ['slime', 'bat', 'm_hexwhisker', 'm_sphinxie', 'door_yellow', 'key_yellow', 'potion_red', 'item_sword', 'coin', 'stairs_up', 'wall', 'floor']:
        f = d.f_SpriteFile(name)
        if f:
            pics += '<figure>%s<figcaption>%s</figcaption></figure>' % (img('../../' + f, name, 'sprite'), esc(name))
    b += '<div>' + pics + '</div>\n'
    b += h2('hero', 'The hero', '主角')
    b += p('One hero for every weapon (<code>atlas/hero.atlas</code>): painted parts on bones, with his moves by kind of weapon '
           '(<code>anim/hero_swing.anim</code>, <code>hero_cast</code>, <code>hero_shoot</code>; clips idle, charge, attack, '
           'attack_big, hurt, win...). Each weapon is its own picture and file (<code>anim/weapons/&lt;id&gt;.anim</code>), drawn '
           'in his hand; an animation set (<code>anim/sets/&lt;id&gt;.animset</code>) names the character and the weapon(s), and '
           'the anim editor opens it (File &gt; Animation Set). Made by <code>tools/art/make_hero_set.py</code>.',
           '所有武器同一個主角（<code>atlas/hero.atlas</code>）：繪製的部件掛在骨頭上，依武器種類有不同動作（<code>anim/hero_swing.anim</code>、'
           '<code>hero_cast</code>、<code>hero_shoot</code>；待機、蓄力、攻擊、大招、受傷、勝利…）。每把武器是自己的圖和檔案'
           '（<code>anim/weapons/&lt;id&gt;.anim</code>），畫在他手上；動畫組（<code>anim/sets/&lt;id&gt;.animset</code>）寫出角色和武器，'
           '動畫編輯器可以開（File &gt; Animation Set）。由 <code>tools/art/make_hero_set.py</code> 產生。')
    b += h2('monsters', 'Monster art', '怪物美術')
    b += p('A monster with its own art is two painted parts, a head (top) and a body, in its own atlas (<code>monster_&lt;name&gt;.atlas</code>), '
           'placed by its rig (<code>anim/monster_&lt;name&gt;.anim</code>): idle, attack, hurt and die clips. Monsters without art '
           '("draft") borrow another\'s, with their own tint and size (enemies.json "tint", "scale3d"). Every effect and sound a monster '
           'starts belongs to it, and is stopped, faded or kept when it dies (battle.json "onFoeDeath").',
           '有自己美術的怪物由兩個繪製部件組成：頭（top）和身體（body），放在自己的圖集（<code>monster_&lt;名稱&gt;.atlas</code>），'
           '由它的骨架（<code>anim/monster_&lt;名稱&gt;.anim</code>）擺放：待機、攻擊、受傷、死亡動作。沒有美術的怪物（"draft"）'
           '借用別的怪物的圖，加上自己的顏色和大小（enemies.json "tint"、"scale3d"）。怪物發出的每個特效和聲音都屬於牠，'
           '牠死時依 battle.json "onFoeDeath" 停止、淡出或保留。')
    figs = ''
    for k in ['hexwhisker', 'sphinxie', 'chronoknight', 'cragmaul', 'vorkath']:
        a = w.f_MonsterArt(k) if k in d.enemies else w.f_ArtFile(k)
        if a:
            figs += '<figure>%s<figcaption>%s</figcaption></figure>' % (img(a, k, 'art'), esc(k))
    b += '<div>' + figs + '</div>\n'
    b += h2('floors3d', '3D floors', '3D 樓層')
    b += p('Each floor is built in 3D at run time from its grid: walls with their top, the ground, door frames, the stairs. Each '
           'look has painted textures with normal maps (<code>assets/media/stage3d/looks/&lt;look&gt;/</code>, made with AI and touched up). '
           'Fog, culling, shadows and the first-person camera are settings in <code>stage3d.json</code> and Settings > Graphics.',
           '每一層在執行時依格子建成 3D：牆和牆頂、地面、門框、樓梯。每種外觀有繪製的貼圖和法線貼圖'
           '（<code>assets/media/stage3d/looks/&lt;外觀&gt;/</code>，用 AI 產生再修飾）。迷霧、剔除、陰影和第一人稱鏡頭是 '
           '<code>stage3d.json</code> 和設定 > 圖形 的設定。')
    b += h2('battle3d', 'The 3D battle', '3D 戰鬥')
    b += p('Battles stand on a 3D stage of glTF models (<code>assets/media/battle3d/</code>) with a sky, lights and shadows; the 2D '
           'fighters are boards in it, and the camera moves for attack moments and special-attack introductions.',
           '戰鬥在 glTF 模型組成的 3D 舞台上（<code>assets/media/battle3d/</code>），有天空、燈光和陰影；2D 角色是場景中的看板，'
           '攻擊時刻和絕招介紹時鏡頭會移動。')
    b += figure('../../tests/golden/battle_3d.png', 'The 3D battle stage', '3D 戰鬥舞台')
    b += h2('fx', 'Effects', '特效')
    b += p('Particles (<code>assets/media/fx/*.particle</code>, made by the particle editor and tools such as <code>tools/make_battle_fx.py</code>), '
           'node effects (glow, motion blur, trails), hit stop and screen shake (battle.json "feel"). Each weapon has its effects by level, each result its own.',
           '粒子（<code>assets/media/fx/*.particle</code>，用粒子編輯器和 <code>tools/make_battle_fx.py</code> 等工具製作）、節點特效（光暈、'
           '動態模糊、拖尾）、打擊停頓和畫面震動（battle.json "feel"）。每把武器依等級有自己的特效，每種結果也有。')
    b += h2('ui', 'The UI', '介面')
    b += p('Screens are RmlUi documents (<code>assets/media/ui/*.rml</code> and <code>.rcss</code>), in landscape and portrait, with a '
           'phone layout; text comes from <code>text.json</code> in 6 languages (Traditional Chinese first). Important news is a dialog '
           'at the bottom of the screen with OK.',
           '畫面是 RmlUi 文件（<code>assets/media/ui/*.rml</code> 和 <code>.rcss</code>），支援橫向和直向，以及手機版面；文字來自 '
           '<code>text.json</code>，6 種語言（繁體中文優先）。重要訊息是畫面下方要按「確定」的對話框。')
    b += h2('sound', 'Sound and music', '音效與音樂')
    b += p('All sound and music is OGG, named by key in <code>resources.json</code> (sfx.*, music.*); battle, boss and stage music. '
           'Some sounds and voices are generated with local AI tools. Every sound is silent in a background or test run.',
           '所有音效和音樂都是 OGG，在 <code>resources.json</code> 以 key 命名（sfx.*、music.*）；有戰鬥、頭目和樓層音樂。'
           '部分音效和語音用本機 AI 工具產生。在背景或測試執行時所有聲音都是靜音。')
    b += h2('files', 'Files by key', '檔案以 key 命名')
    b += p('Game code never names a file by path: every file has a key in <code>assets/media/resources.json</code>, and data can point '
           'to its own files (a weapon\'s clips, its particles).',
           '遊戲程式從不用路徑指定檔案：每個檔案在 <code>assets/media/resources.json</code> 有一個 key，資料也可以直接指向自己的檔案'
           '（武器的動作、粒子）。')
    b += see_also([('tools.html', 'Tools and tests', '工具與測試')])
    return b, toc


def f_Tools(d, w):
    toc = [('editors', 'Editors', '編輯器'), ('gen', 'Data tools', '資料工具'), ('auto', 'Auto-play and balance', '自動遊玩與平衡'),
           ('tests', 'Tests', '測試'), ('wiki', 'This wiki', '這份 wiki')]
    b = h2('editors', 'Editors', '編輯器')
    b += table([('Editor', '編輯器'), ('What it edits', '編輯內容'), ('Doc', '文件')], [
        [T('Stage and event editor', '樓層與事件編輯器'), T('floors (tiles, objects, their looks and events), event pools, NPC dialogue', '樓層（格子、物件、外觀和事件）、事件池、NPC 對話'), doc_link('gameplay/02_STAGE_EDITOR.md', '02')],
        [T('Battle editor', '戰鬥編輯器'), T('monsters, moves, weapon plays, effects; test battles; the Auto-play tab', '怪物、招式、武器操作、特效；測試戰鬥；自動遊玩分頁'), doc_link('gameplay/13_BATTLE_EDITOR.md', '13')],
        [T('UI editor', '介面編輯器'), T('the RmlUi screens', 'RmlUi 畫面'), doc_link('gameplay/10_UI_EDITOR.md', '10')],
        [T('Animation, particle, atlas, font tools', '動畫、粒子、圖集、字型工具'), T('rigs and clips, effects, packing, fonts', '骨架與動作、特效、打包、字型'), doc_link('engine/05_ANIMATION.md', 'engine 05')]])
    b += h2('gen', 'Data tools', '資料工具')
    rows = []
    for f in sorted(glob.glob(os.path.join(ROOT, 'tools', 'make_*.py'))):
        name = os.path.basename(f)
        first = ''
        with open(f, encoding='utf-8', errors='replace') as fh:
            for line in fh:
                line = line.strip().strip('"').strip("'")
                if line and not line.startswith('#!') and not line.startswith('#') and not line.startswith('import'):
                    first = line[:140]
                    break
        rows.append(['<code>%s</code>' % esc(name), esc(first)])
    b += p('Much of the data is written by scripts, so a change is made once and repeated: run the tool, never edit its output by hand.',
           '很多資料由腳本寫出，改一次就能重複產生：執行工具，不要手動改它的輸出。')
    b += table([('Tool', '工具'), ('About (its first line)', '說明（第一行）')], rows)
    b += h2('auto', 'Auto-play and balance', '自動遊玩與平衡')
    b += ul([('Auto-play plays the game by itself at x0.25–x32, with pause, continue and a target to stop at (tools\\quick_check.cmd).',
              '自動遊玩以 x0.25–x32 自己玩遊戲，可以暫停、繼續和設定停止目標（tools\\quick_check.cmd）。'),
             ('In the battle editor, "Take turns" switches between auto-play and playing by hand.', '在戰鬥編輯器裡，「輪流玩」在自動遊玩和手動之間切換。'),
             ('The balance tools fit monsters and the level curve to Dragon Quest III (tools/balance/, doc 34).', '平衡工具讓怪物和等級曲線貼近 DQ3（tools/balance/，文件 34）。')])
    b += h2('tests', 'Tests', '測試')
    n = f_Count('tests/scenarios/*/scenario.json')
    b += p('Unit tests for each system, %d scenarios (a scripted run of the real game with expectations and a screenshot) and '
           'reference-image tests. <code>tools\\test.cmd</code> runs only the tests a change can break.' % n,
           '每個系統有單元測試、%d 個情境測試（用腳本跑真正的遊戲，檢查結果並截圖）和參考圖片測試。'
           '<code>tools\\test.cmd</code> 只跑改動可能影響的測試。' % n)
    b += h2('wiki', 'This wiki', '這份 wiki')
    b += p('Built by <code>python tools/gdd/make_gdd.py</code> from the game data (run it after changing the data; '
           '<code>--check</code> says whether the pages are stale: test <code>data.gdd_up_to_date</code>). The explanations are in '
           '<code>tools/gdd/gdd_pages_*.py</code>.',
           '由 <code>python tools/gdd/make_gdd.py</code> 從遊戲資料產生（改資料後執行；<code>--check</code> 檢查頁面是否過期：測試 '
           '<code>data.gdd_up_to_date</code>）。說明文字在 <code>tools/gdd/gdd_pages_*.py</code>。')
    return b, toc
