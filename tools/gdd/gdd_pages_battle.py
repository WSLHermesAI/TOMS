"""gdd_pages_battle.py -- the GDD pages: the battle's flow, the damage formulas (with worked examples the game's own
code checks: docs/gdd/data/damage_examples.json, unit.damage_formula_test) and the hero's growth."""
from gdd_html import T, TE, h2, h3, p, ul, ol, table, formula, note, figure, img, see_also, doc_link, src_link, esc
from gdd_pages_play import f_ExpectedBase, f_AttackDamage, f_WeaponHit, f_DefenseDamage, f_LRound, f_Loop


# --------------------------------------------------------------------------------------------------------------- battle
def f_Battle(d, w):
    B = d.battle
    toc = [('loop', 'One fight', '一場戰鬥'), ('screen', 'The screen', '畫面'),
           ('commands', 'The four commands', '四個指令'), ('attack', 'Attacking', '攻擊'),
           ('defend', 'A monster attacks', '怪物攻擊'), ('break', 'Break and chain', '破防與連鎖'),
           ('special', 'Special attacks', '絕招'), ('boss', 'Bosses', '頭目'),
           ('places', 'Places, music, sounds', '場景、音樂、音效'),
           ('end', 'Winning and losing', '勝利與失敗'), ('grade', 'The grade', '評價'), ('numbers', 'The numbers', '數值')]
    b = h2('loop', 'One fight', '一場戰鬥')
    b += f_Loop([('Pick a command', '選指令'), ('Pick a monster', '選怪物'), ('Play your weapon', '操作武器'), ('Answer its attack', '回應攻擊'),
                 ('Break it', '破防'), ('Ultimate', '絕招'), ('Reward', '獎勵')])
    b += p('The hero chooses, then acts. Each monster has its own clock (its attack interval) and power bar, and the bars keep '
           'filling, but <b>no monster attacks until the hero\'s command is finished</b>; then each full one strikes, once at most between two commands. '
           'A normal fight takes 20–40 s; a boss 60–120 s.',
           '主角先選指令，再行動。每隻怪物有自己的時鐘（攻擊間隔）和力量條，力量條會一直累積，但<b>主角的指令完成之前怪物不會攻擊</b>；'
           '之後力量條滿的怪物才出手，兩個指令之間每隻最多一次。一般戰鬥 20–40 秒；頭目 60–120 秒。')
    b += figure('../gameplay/battle_modern/entrances.jpg', 'Bosses arriving in their places', '頭目在各自的場景登場')
    b += h2('screen', 'The screen', '畫面')
    b += ul([('The monsters stand on a 3D stage, each with its HP and its power bar; the next move shows over it.',
              '怪物站在 3D 舞台上，每隻都有 HP 和力量條；下一招顯示在牠頭上。'),
             ('The hero at the front, with his HP and MP; the four commands in a column at the bottom right, the open list to their left.',
              '主角在前方，有 HP 和 MP；右下角是一排四個指令，打開的清單在它們左邊。'),
             ('The menu disappears when the action starts. As a monster strikes, the GUARD button shows in its place.',
              '行動開始時選單消失。怪物出手時，那裡出現「防禦」按鈕。'),
             ('Weapons are changed between fights, not in one.', '武器在戰鬥之間更換，戰鬥中不能換。')])
    b += h2('commands', 'The four commands', '四個指令')
    C = B['commands']
    df = C['defend']
    b += table([('Command', '指令'), ('Asks', '要選'), ('Does', '效果')], [
        [T('Attack', '攻擊'), T('a monster; with the gauge full, first a normal attack or an ultimate', '一隻怪物；絕招量表滿時，先選普通攻擊或絕招'), T('the weapon\'s play', '武器的操作')],
        [T('Defend', '防守'), T('nothing', '不用選'), T('a guard for %g s, longer with the right equipment (%g s at most), while the hero goes on attacking: the damage he takes ×%s, the time for a parry ×%s; it cannot be chosen again until it is over' % (df['seconds'], df['maxSeconds'], df['damage'], df['parry']),
                                                  '防守持續 %g 秒，合適的裝備可以更久（最多 %g 秒），期間主角照常攻擊：受到的傷害 ×%s、招架時間 ×%s；結束前不能再選' % (df['seconds'], df['maxSeconds'], df['damage'], df['parry']))],
        [T('Magic', '魔法'), T('element, spell, then a monster (a spell on all skips this)', '元素、魔法，再選怪物（打全體的不用選）'), T('draw the sign, then the spell; see <a href="magic.html">Magic</a>', '畫出符號，然後施放；見<a href="magic.html">魔法</a>')],
        [T('Item', '道具'), T('a potion in the bag', '背包裡的藥水'), T('restores HP or MP; it uses the turn', '恢復 HP 或 MP；會用掉這一回合')]])
    b += ul([('A gold arrow marks the target. With one monster left there is nothing to choose.', '金色箭頭標出目標。只剩一隻怪物時不用選。'),
             ('A command that cannot be used is gray; tapping it says what is missing.', '不能用的指令是灰色的；點它會說明缺什麼。'),
             ('Attack\'s list also holds the power of worn gear, which uses no turn.', '攻擊的清單裡也有裝備的力量，不會用掉回合。'),
             ('<b>Close weapons</b> (swords, daggers, hammer, bare hands): the hero jumps to the monster, plays there and jumps back.',
              '<b>近身武器</b>（劍、短劍、戰鎚、空手）：主角跳到怪物面前，在那裡操作，再跳回來。'),
             ('<b>Shooting weapons</b> (bows, staff, wand) and spells: he stays, and the camera goes behind him.',
              '<b>射擊武器</b>（弓、法杖、魔杖）和魔法：他留在原地，鏡頭移到他身後。')])
    b += h2('attack', 'Attacking', '攻擊')
    b += p('After an attack the hero recovers for %g s. Waiting before an attack fills the '
           '<b>charge</b>; a full charge speeds the play and adds damage. Then the weapon\'s own play runs (see '
           '<a href="weapons.html">Weapons</a>): how well it is played gives its <b>result</b> (perfect, great, hit, miss) '
           'and the damage (see <a href="damage.html">Damage</a>).' % (B['bar_cooldown_ms'] / 1000),
           '攻擊後主角要恢復 %g 秒。攻擊前等待會累積<b>蓄力</b>；蓄滿讓操作更快、傷害更高。'
           '接著是武器自己的操作（見<a href="weapons.html">武器</a>）：操作得多好決定<b>結果</b>（完美、很好、命中、失誤）'
           '和傷害（見<a href="damage.html">傷害</a>）。' % (B['bar_cooldown_ms'] / 1000))
    b += h2('defend', 'A monster attacks', '怪物攻擊')
    gd = B.get('guard', {})
    b += p('Every monster attack is a short <b>attack moment</b>: the camera comes in, the move\'s instruction shows '
           '(guard, a dodge direction, taps, a shape, danger cells to leave), the player answers, then the result. While the '
           'camera is close the hero cannot attack.',
           '每次怪物攻擊都是一個短暫的<b>攻擊時刻</b>：鏡頭拉近、顯示這招的指示（防禦、閃避方向、點擊、圖形、要離開的危險格），'
           '玩家回應，然後是結果。鏡頭拉近時主角不能攻擊。')
    b += table([('Answer', '回應'), ('When', '時機'), ('Effect', '效果')], [
        [T('Guard (block)', '防禦（格擋）'), T('while its "!" shows (%s ms)' % gd.get('warnMs'), '在「!」出現時（%s 毫秒）' % gd.get('warnMs')),
         T('takes %s%% off' % gd.get('blockPower'), '減少 %s%% 傷害' % gd.get('blockPower'))],
        [T('Parry', '招架'), T('the last %s ms before the hit' % gd.get('parryMs'), '命中前最後 %s 毫秒' % gd.get('parryMs')),
         T('no damage; a heavy blow is turned back: the monster is stunned and takes more', '無傷害；重擊被彈回：怪物暈眩並受到更多傷害')],
        [T('Dodge', '閃避'), T('swipe the way shown, in its time', '在時間內往指示的方向滑'), T('no damage', '無傷害')],
        [T('Danger cells', '危險格'), T('a boss\'s special: tap out of the lit cells', '頭目必殺技：點離亮起的格子'), T('no damage when out', '離開就無傷害')],
        [T('Nothing', '沒有回應'), '-', T('the full hit', '受到全部傷害')]])
    b += p('A guard only halves a spell. Some attacks show "can\'t dodge": only a guard works.',
           '防禦對魔法只能減半。有些攻擊顯示「無法閃避」：只能防禦。')
    b += h2('break', 'Break and chain', '破防與連鎖')
    br = B.get('break', {})
    fe = B.get('feel', {})
    b += ul([('<b>Break:</b> hits and parries fill a monster\'s break gauge (%s points). Full: it is stunned for %s s and takes ×%s damage.' % (br.get('points'), br.get('brokenMs', 0) / 1000, br.get('brokenDamage')),
              '<b>破防：</b>命中和招架累積怪物的破防條（%s 點）。滿了：牠暈眩 %s 秒，受到 ×%s 傷害。' % (br.get('points'), br.get('brokenMs', 0) / 1000, br.get('brokenDamage'))),
             ('<b>Parry stun:</b> %s s, ×%s damage.' % (br.get('parryMs', 0) / 1000, br.get('parryDamage')),
              '<b>招架暈眩：</b>%s 秒，×%s 傷害。' % (br.get('parryMs', 0) / 1000, br.get('parryDamage'))),
             ('<b>Chain:</b> each perfect in a row adds %d%% damage (up to %s in a row); a miss resets it.' % (100 * fe.get('chainStep', 0.1), fe.get('chainMax')),
              '<b>連鎖：</b>每次連續完美增加 %d%% 傷害（最多連續 %s 次）；失誤歸零。' % (100 * fe.get('chainStep', 0.1), fe.get('chainMax')))])
    b += h2('special', 'Special attacks', '絕招')
    b += p('Each attack that does damage puts a point on the ultimate gauge; at %s the weapon\'s <b>ultimates</b> are ready in Attack\'s list. Four weapons have one more from weapon level 3 (<a href="weapons.html#ult">Ultimates</a>). Every special '
           'attack, the hero\'s and the monsters\', plays the same rundown:' % B.get('superPoints'),
           '每次造成傷害的攻擊讓絕招量表 +1；到 %s 點，攻擊清單裡就能選武器的<b>絕招</b>。四把武器在武器等級 3 再多一個（<a href="weapons.html#ult">絕招</a>）。每個絕招，不論主角或怪物的，都照同樣的流程：' % B.get('superPoints'))
    b += ol([('<b>The play:</b> the player\'s input, or the monster\'s power-up while the player dodges or guards.',
              '<b>操作：</b>玩家的輸入，或怪物蓄力時玩家閃避或防禦。'),
             ('<b>The introduction (1.7 s):</b> the whole fight waits; the camera comes low and close on the attacker; a banner slides in ("絕招發動！" for the hero, "必殺技！" for a monster) with the attack\'s name.',
              '<b>介紹（1.7 秒）：</b>整場戰鬥暫停；鏡頭低角度拉近攻擊者；橫幅滑入（主角「絕招發動！」，怪物「必殺技！」）並打出招式名稱。'),
             ('<b>The attack:</b> its animation, effects and hits.', '<b>攻擊：</b>動畫、特效和命中。')])
    b += p('An ultimate deals ×2 damage, ×4 on a broken monster.', '絕招造成 ×2 傷害，對破防的怪物 ×4。')
    b += h2('boss', 'Bosses', '頭目')
    b += ul([('<b>Entrance:</b> a boss drops from above, rises, walks in or floats down, and roars; its name is typed in. From the second meeting on it is short, and a tap ends it.',
              '<b>登場：</b>頭目從上方落下、從地面升起、走進來或飄下來，並且吼叫；名字一個字一個字出現。第二次見面起變短，點一下就結束。'),
             ('<b>Second phase:</b> the chapter bosses have a title, and at half HP (the Hollow God at 30%) change: a banner, a darker place, a glow, a faster clock and a new attack.',
              '<b>第二階段：</b>章節頭目有稱號，HP 剩一半時（空洞之神是 30%）會改變：橫幅、變暗的場景、發光、更快的時鐘和一個新攻擊。'),
             ('Each boss is listed on <a href="monsters.html#bosses">Monsters › Bosses</a>.', '每個頭目列在<a href="monsters.html#bosses">怪物 › 頭目</a>。')])
    b += figure('../gameplay/battle_modern/phases.jpg', 'Second phases', '第二階段')
    b += h2('places', 'Places, music, sounds', '場景、音樂、音效')
    b += p('The fight\'s place follows the floor\'s look; a chapter boss can name its own.', '戰鬥場景依樓層外觀決定；章節頭目可以指定自己的場景。')
    M = B['music']
    b += table([('Place', '場景'), ('Floor look', '樓層外觀'), ('Its battle music', '戰鬥音樂')],
               [['<code>%s</code>' % esc(s['id']), esc(', '.join(s.get('looks', []))),
                 '<code>%s</code>' % esc(next((M['byLook'][l] for l in s.get('looks', []) if l in M['byLook']), M['normal']))] for s in B['stages3d']])
    b += figure('../gameplay/battle_modern/places.jpg', 'The places (2026-12-25)', '各場景（2026-12-25）')
    mats = [k for k in B['materials'] if isinstance(B['materials'][k], dict) and 'sounds' in B['materials'][k]]
    b += ul([('A boss has its own track, and a chapter boss a second one at half HP. Under %d%% HP the music goes dull and the hero\'s heart beats. A win and a loss each have a short piece.' % (100 * M['lowHp']['below']),
              '頭目有自己的音樂，章節頭目在 HP 剩一半時換第二首。主角 HP 低於 %d%% 時音樂變悶，並聽到心跳。勝利和失敗各有一小段音樂。' % (100 * M['lowHp']['below'])),
             ('What a monster is made of (%s) gives its hits their own sound and pieces that fly off; each also has a voice for being hurt, falling and roaring.' % ', '.join(mats),
              '怪物的材質（%s）決定被打時的聲音和飛出的碎片；每隻也有受傷、倒下和吼叫的聲音。' % '、'.join(mats))])
    b += figure('../gameplay/battle_modern/materials.jpg', 'Hits on slime, bone, stone and metal', '打在黏液、骨頭、石頭和金屬上')
    b += h2('end', 'Winning and losing', '勝利與失敗')
    b += ul([('Win: gold, EXP, weapon EXP; a monster\'s card on its first win; its drops by chance.', '勝利：金幣、經驗、武器經驗；第一次打倒時得到怪物卡片；機率掉落物品。'),
             ('Lose: back to the floor\'s start, or out of the tower (the run\'s score).', '失敗：回到樓層起點，或離開高塔（結算分數）。'),
             ('A monster linked to an event fires it after the battle (a chest revealed, a weapon unlocked).', '連結事件的怪物在戰鬥後觸發事件（寶箱出現、武器解鎖）。')])
    b += h2('grade', 'The grade', '評價')
    gr = B.get('grade', {})
    b += p('Each win gets a grade from its time (par %s s), the damage taken, perfects and the chain: S from %s, A from %s, B '
           'from %s. An S pays %d%% more gold and a better chance of the card.' % (gr.get('parSeconds'), gr.get('s'), gr.get('a'), gr.get('b'), 100 * gr.get('sGold', 0)),
           '每場勝利依時間（標準 %s 秒）、受到的傷害、完美次數和連鎖給評價：S 從 %s、A 從 %s、B 從 %s。S 多給 %d%% 金幣，'
           '卡片機率更高。' % (gr.get('parSeconds'), gr.get('s'), gr.get('a'), gr.get('b'), 100 * gr.get('sGold', 0)))
    b += h2('numbers', 'The numbers', '數值')
    rows = []
    for k, v in B.items():
        if k.startswith('_') or isinstance(v, (dict, list)):
            continue
        rows.append(['<code>%s</code>' % esc(k), esc(v)])
    b += table([('battle.json', 'battle.json'), ('Value', '數值')], rows)
    b += see_also([('damage.html', 'Damage and formulas', '傷害與公式'), ('weapons.html', 'Weapons', '武器'), ('monsters.html', 'Monsters', '怪物')])
    return b, toc


# --------------------------------------------------------------------------------------------------------------- damage
def f_DamageExamples(d):
    """The worked examples (also written to docs/gdd/data/damage_examples.json for the C++ test)."""
    R = d.battle['damageFormula']
    lv1 = d.stats['levelUp']['table'][0]
    lv10 = d.stats['levelUp']['table'][9]
    sword = d.items['sword']
    slime = d.enemies['slime']
    ex = []
    for name, name_zh, atk, def_, power, maxm in [
            ('Lv 1 hero with the Sword (+%d) hits a Slime, full bar' % sword['stats']['atk'], 'Lv 1 主角拿鐵劍（+%d）打史萊姆，力量條全滿' % sword['stats']['atk'],
             lv1['atk'] + sword['stats']['atk'], slime['def'], 100, sword['bar']['maxMult']),
            ('the same, the bar at half', '同上，力量條一半', lv1['atk'] + sword['stats']['atk'], slime['def'], 50, sword['bar']['maxMult']),
            ('Lv 10 hero with the Sword, full bar', 'Lv 10 主角拿鐵劍，力量條全滿', lv10['atk'] + sword['stats']['atk'], slime['def'], 100, sword['bar']['maxMult'])]:
        base = f_ExpectedBase(R, atk, def_)
        ex.append({'what': name, 'what_zh': name_zh, 'atk': atk, 'def': def_, 'power': power, 'maxMult': maxm, 'base': base,
                   'attack': f_AttackDamage(base, power, maxm), 'weaponScale': R.get('weaponScale', 1.0),
                   'weapon': f_WeaponHit(R, f_AttackDamage(base, power, maxm))})
    return ex


def f_Damage(d, w):
    R = d.battle['damageFormula']
    toc = [('pipe', 'The pipeline', '流程'), ('roll', '1–4: the roll', '1–4：擲骰'), ('bar', '5: the power bar', '5：力量條'),
           ('play', '6: the play', '6：操作'), ('mult', '7: the multipliers', '7：倍率'), ('foe', 'A monster\'s hit', '怪物的攻擊'),
           ('spell', 'Spells', '魔法'), ('traits', 'The specials', '特性'), ('weapon-resist', 'Weapon resistances', '武器抗性'), ('ex', 'Worked examples', '計算範例'), ('code', 'Where it is', '程式位置')]
    b = h2('pipe', 'The pipeline', '流程')
    b += p('One hit, the hero\'s on a monster, goes through these steps in order (Dragon Quest style, the owner\'s choice of '
           '2026-12-08). The same roll serves a monster\'s hit on the hero.',
           '一次命中（主角打怪物）依序經過這些步驟（勇者鬥惡龍風格，2026-12-08 定案）。怪物打主角用同樣的擲骰。')
    b += f_Loop([('Dodge', '閃避'), ('Crit', '爆擊'), ('Base', '基礎'), ('Spread', '浮動'), ('Power bar', '力量條'),
                 ('Play result', '操作結果'), ('Multipliers', '倍率'), ('Metal cap', '金屬上限')])
    b += h2('roll', '1–4: the roll', '1–4：擲骰')
    b += formula('1. dodge:  random < target.eva                          -> 0 damage ("Miss")\n'
                 '2. crit:   random < critBase + DEX x critPerDex  (max critMax)\n'
                 '3. base:   ATK / %g - DEF / %g          (a crit: ATK x %g, DEF skipped)\n'
                 '           under 1 -> 0 or 1 (half and half)\n'
                 '4. spread: base x random(1 - %g, 1 + %g)' % (R['atkDiv'], R['defDiv'], R['critAtkMul'], R['spread'], R['spread']))
    b += table([('Setting', '設定'), ('Value', '數值'), ('Meaning', '意思')], [
        ['atkDiv', str(R['atkDiv']), T('every %g ATK is +1 damage' % R['atkDiv'], '每 %g 攻擊 +1 傷害' % R['atkDiv'])],
        ['defDiv', str(R['defDiv']), T('every %g DEF is −1 damage' % R['defDiv'], '每 %g 防禦 −1 傷害' % R['defDiv'])],
        ['spread', str(R['spread']), T('±%.1f%%' % (100 * R['spread']), '±%.1f%%' % (100 * R['spread']))],
        ['critBase', str(R['critBase']), T('%.1f%% crit with no DEX' % (100 * R['critBase']), '沒有敏捷時 %.1f%% 爆擊' % (100 * R['critBase']))],
        ['critPerDex', str(R['critPerDex']), T('+%g%% a DEX point' % (100 * R['critPerDex']), '每點敏捷 +%g%%' % (100 * R['critPerDex']))],
        ['critMax', str(R['critMax']), T('at most %d%%' % (100 * R['critMax']), '最多 %d%%' % (100 * R['critMax']))],
        ['foeCritBase', str(R['foeCritBase']), T('a monster\'s crit before its DEX', '怪物敏捷之前的爆擊率')]])
    b += p('Hero ATK = his level\'s ATK + equipment + skills + the attributes its weapon uses, above base (STR; wand and staff: INT only; daggers: half STR, half AGI; bows: half STR, half DEX). A play\'s many small hits (each swipe, each '
           'answer) use the base with no rolls, at least 1.',
           '主角攻擊 = 等級的攻擊 + 裝備 + 技能 + 武器所用能力超過基礎值的部分（力量；魔杖和法杖只看智力；匕首力量、敏捷各半；弓力量、靈巧各半）。操作中的許多小命中（每一滑、每個回應）用不擲骰的基礎值，至少 1。')
    b += h2('bar', '5: the power bar', '5：力量條')
    b += formula('mult   = 0.2 + (maxMult - 0.2) x power / 100\n'
                 'damage = ceil(base x mult)\n'
                 'power >= 97 (the top of the bar): damage = ceil(damage x 1.25)\n'
                 'damage = max(1, round(damage x weaponScale))      weaponScale = %g (battle.json damageFormula)' % R.get('weaponScale', 1.0))
    b += p('weaponScale lowers every weapon hit (a bar tap, a play, its small hits, an ultimate), not spells. The owner, '
           '2026-12-19: monsters died too easily; %g was measured with the auto-play (a median of 2 hero attacks a fight to F20, '
           'no deaths).' % R.get('weaponScale', 1.0),
           'weaponScale 降低每一次武器命中（力量條點擊、操作、操作中的小命中、絕招），魔法不受影響。擁有者 2026-12-19：怪物太容易被打死；'
           '%g 是用自動遊玩量出來的（到 F20 每場戰鬥主角攻擊次數中位數 2，沒有死亡）。' % R.get('weaponScale', 1.0))
    rows = []
    for k, v in sorted(d.items.items()):
        if v.get('type') == 'weapon' and 'bar' in v:
            en, zh = d.f_Name('item', k)
            rows.append([TE(en, zh), str(v['bar'].get('maxMult'))])
    b += p('maxMult is the weapon\'s (2.0 without one; the Berserker charm +0.15):', 'maxMult 是武器的（沒有武器 2.0；狂戰士護符 +0.15）：')
    b += table([('Weapon', '武器'), ('maxMult', 'maxMult')], rows)
    b += h2('play', '6: the play', '6：操作')
    b += formula('damage x (1 + chargeDamage x charge)        charge 0..1 (the wait before the attack)\n'
                 'damage x result.damage                      the result row reached (weapon_play.json "results")\n'
                 'damage x shot / cue multipliers             the long bow\'s rings; harder memory shapes')
    res = d.weapon_play.get('default', {}).get('results', [])
    b += table([('Result', '結果'), ('Points matched', '對到的點數'), ('Damage ×', '傷害 ×')],
               [[esc(r.get('name')), esc(r.get('hits')), esc(r.get('damage', 1.0))] for r in res])
    b += h2('mult', '7: the multipliers', '7：倍率')
    fe = d.battle.get('feel', {})
    br = d.battle.get('break', {})
    b += table([('When', '情況'), ('Damage', '傷害')], [
        [T('the monster guards (its guard move), not broken by a full charge', '怪物防禦中（防禦招式），沒有被蓄滿打破'), T('× the move\'s reduce', '× 招式的減傷')],
        [T('the monster is stunned (break)', '怪物暈眩（破防）'), '× %s' % br.get('brokenDamage')],
        [T('the monster is stunned (parry)', '怪物暈眩（招架）'), '× %s' % br.get('parryDamage')],
        [T('a perfect chain of n', '連續 n 次完美'), '× (1 + %g × (n − 1))' % fe.get('chainStep', 0.1)],
        [T('the ultimate', '絕招'), T('× 2, × 4 on a stunned monster', '× 2，暈眩時 × 4')],
        [T('Berserker charm and the play failed', '狂戰士護符且操作失敗'), '0'],
        [T('a metal monster, not a crit', '金屬怪物，非爆擊'), T('0 or 1', '0 或 1')],
        [T('a group attack (a row: whip)', '群體攻擊（一排：鞭）'), '100 / 80 / 65 / 50 %'],
        [T('a group attack (all: boomerang)', '群體攻擊（全體：迴旋鏢）'), '100 / 75 / 60 / 50 / 40 %']])
    b += h2('foe', 'A monster\'s hit', '怪物的攻擊')
    b += formula('ATK      = monster.atk x its event multiplier x the move\'s damage\n'
                 'incoming = the roll (steps 2-4, no dodge roll: the player\'s answer decides)\n'
                 'taken    = ceil(incoming x (1 - guardPower / 100))    guardPower >= 99: 0\n'
                 '           block: guardPower %s; parry: 100; nothing: 0; a spell: guardPower / 2\n'
                 'jabs     = that, for each of its hits' % d.battle.get('guard', {}).get('blockPower', 70))
    b += h2('spell', 'Spells', '魔法')
    mg = d.magic
    b += formula('hero:    random(power range) x (1 + INT magicPower %%) x share of the sign drawn, split over its bolts\n'
                 'target:  x its resistance for the element x (1 - INT guard)\n'
                 'INT guard: %s%% a point of INT above %s, at most %d%%; below it every spell does %d%% more a point (no INT given: %s)\n'
                 'weak at resistance >= %s, resisted at <= %s, 0 = no effect' % (
                     100 * mg['intGuard']['per'], mg['intGuard']['from'], 100 * mg['intGuard']['max'], round(100 * mg['intGuard']['lowPer']), mg['intGuard']['from'], mg['weakAt'], mg['resistAt']))
    b += p('A spell does not use ATK, the weapon or DEF. See <a href="magic.html">Magic</a>.',
           '魔法不使用攻擊力、武器或防禦。見<a href="magic.html">魔法</a>。')
    t = d.battle['traits']
    b += h2('traits', 'The monsters\' specials', '怪物的特性')
    b += table([('Special', '特性'), ('Does', '效果'), ('How to beat it', '怎麼打')], [
        [T('Thorns', '帶刺'), T('a close weapon\'s attack costs the hero %g %% of its plain blow' % (100 * t['thorns']['share']), '近身武器攻擊時，主角受到牠普通一擊的 %g %%' % (100 * t['thorns']['share'])), T('a spell, a shooting weapon, an ultimate, or Defend first', '魔法、射擊武器、絕招，或先防守')],
        [T('Regenerates', '會再生'), T('heals %g %% of its HP after each of its turns' % (100 * t['regen']['share']), '每次行動後恢復 %g %% HP' % (100 * t['regen']['share'])), T('poison it, or end it fast', '讓牠中毒，或快速打倒')],
        [T('Rages when hurt', '受傷會狂怒'), T('from %g %% HP on, ATK ×%g' % (100 * t['rage']['below'], t['rage']['atk']), 'HP 剩 %g %% 起，攻擊 ×%g' % (100 * t['rage']['below'], t['rage']['atk'])), T('Defend then, or keep an ultimate', '那時防守，或留著絕招')],
        [T('Hard shell', '硬殼'), T('weapon hits ×%g until it cracks' % t['shell']['damage'], '敲碎前武器傷害 ×%g' % t['shell']['damage']), T('a spell, an ultimate, a perfect guard or a break cracks it', '魔法、絕招、完美格擋或破防會敲碎')],
        [T('Drains life', '吸血'), T('heals by the damage it does ×%g' % t['drain']['share'], '恢復造成傷害的 ×%g' % t['drain']['share']), T('guard or dodge', '格擋或閃避')]])
    b += h2('weapon-resist', 'Weapon resistances (high floors)', '武器抗性（高樓層）')
    b += p('Some monsters of the high floors take less from one kind of weapon and more from another: melee (swords, daggers, hammer), ranged (bows), magic (staff, wand). Spells go by element instead.',
           '高樓層的部分怪物對某類武器受傷較少、對另一類較多：近戰（劍、短刀、戰鎚）、遠攻（弓）、魔法（法杖、魔杖）。魔法看元素。')
    k = {'melee': ('melee', '近戰'), 'ranged': ('ranged', '遠攻'), 'magic': ('magic', '魔法')}
    b += table([('Monster', '怪物'), ('A weapon does', '武器傷害')], [
        [T(e['name'].get('en', i), e['name'].get('zh_TW', i)), T(', '.join('%s ×%g' % (k[w][0], x) for w, x in e['weaponResist'].items()), '、'.join('%s ×%g' % (k[w][1], x) for w, x in e['weaponResist'].items()))]
        for i, e in d.enemies.items() if isinstance(e, dict) and e.get('weaponResist')])
    b += h2('ex', 'Worked examples', '計算範例')
    rows = []
    for e in f_DamageExamples(d):
        rows.append([TE(e['what'], e['what_zh']), str(e['atk']), str(e['def']), '%s / 2 − %s / 4 → <b>%s</b>' % (e['atk'], e['def'], e['base']),
                     str(e['power']), str(e['maxMult']), str(e['attack']), '<b>%s</b>' % e['weapon']])
    b += table([('Case', '情況'), ('ATK', '攻擊'), ('DEF', '防禦'), ('Base (no rolls)', '基礎（不擲骰）'), ('Power', '力量'),
                ('maxMult', 'maxMult'), ('After the bar', '力量條之後'), ('x weaponScale', 'x weaponScale')], rows)
    inc = f_ExpectedBase(R, d.enemies['slime']['atk'], d.stats['levelUp']['table'][0]['def'])
    b += p('A Slime (ATK %s) on a Lv 1 hero (DEF %s): base %s; blocked (70): %s; parried: 0.' % (
        d.enemies['slime']['atk'], d.stats['levelUp']['table'][0]['def'], inc, f_DefenseDamage(inc, 70)),
        '史萊姆（攻擊 %s）打 Lv 1 主角（防禦 %s）：基礎 %s；格擋（70）：%s；招架：0。' % (
        d.enemies['slime']['atk'], d.stats['levelUp']['table'][0]['def'], inc, f_DefenseDamage(inc, 70)))
    b += note('These examples are computed from the data by the same steps as the game; unit.damage_formula_test checks them against the C++ code.',
              '這些範例用和遊戲相同的步驟從資料算出；unit.damage_formula_test 會用 C++ 程式檢查它們。')
    b += h2('code', 'Where it is', '程式位置')
    b += ul([(src_link('src/core/game/systems/battle/damage_formula.h') + ': steps 1–4', src_link('src/core/game/systems/battle/damage_formula.h') + '：步驟 1–4'),
             (src_link('src/core/engine/power_bar.cpp') + ': step 5', src_link('src/core/engine/power_bar.cpp') + '：步驟 5'),
             (src_link('src/core/game/systems/battle/battle_system/battle_system_hero.cpp') + ': steps 6–7 (f_ResolveCombo)', src_link('src/core/game/systems/battle/battle_system/battle_system_hero.cpp') + '：步驟 6–7（f_ResolveCombo）'),
             (src_link('src/core/game/systems/battle/battle_system/battle_system_foes.cpp') + ': a monster\'s hit', src_link('src/core/game/systems/battle/battle_system/battle_system_foes.cpp') + '：怪物的攻擊'),
             (src_link('assets/data/battle.json') + ': "damageFormula", "break", "feel", "guard"', src_link('assets/data/battle.json') + '："damageFormula"、"break"、"feel"、"guard"')])
    return b, toc


# ----------------------------------------------------------------------------------------------------------------- hero
def f_Hero(d, w):
    toc = [('levels', 'Levels', '等級'), ('attrs', 'Attributes', '屬性'), ('table', 'The level table', '等級表'),
           ('weapon', 'Weapon levels', '武器等級')]
    lu = d.stats['levelUp']
    b = h2('levels', 'Levels', '等級')
    b += p('EXP from fights raises the hero\'s level (up to %s). The curve follows Dragon Quest III\'s: each level sets ATK, '
           'DEF and max HP, and gives %s attribute points to place by hand on the Status tab.' % (lu.get('maxLevel'), lu.get('points')),
           '戰鬥的經驗提升主角等級（最高 %s）。曲線依照 DQ3：每個等級決定攻擊、防禦和最大 HP，並給 %s 點屬性點，在狀態頁手動分配。'
           % (lu.get('maxLevel'), lu.get('points')))
    b += h2('attrs', 'Attributes', '屬性')
    rows = []
    for a in d.stats['attributes']:
        en, zh = d.f_Tr(a.get('name', a['id']))
        eff = ', '.join('%s %+g' % (e['stat'], e['per']) for e in a.get('effects', []))
        rows.append([a.get('short', a['id']), TE(en, zh), str(a.get('base')), esc(eff)])
    b += table([('', ''), ('Attribute', '屬性'), ('Base', '基礎'), ('Each point above base', '超過基礎的每一點')], rows)
    b += h2('table', 'The level table', '等級表')
    rows = []
    for r in lu['table']:
        if r['lv'] in (1, 2, 3, 5, 10, 15, 20, 25, 30, 40, 50, 60, 70, 80, 99):
            rows.append([str(r['lv']), str(r['next']), str(r['atk']), str(r['def']), str(r['maxhp'])])
    b += table([('Lv', 'Lv'), ('EXP to next', '升級所需經驗'), ('ATK', '攻擊'), ('DEF', '防禦'), ('Max HP', '最大 HP')], rows)
    b += p('Max MP: %s + %s a level (spells).' % (d.magic['hero']['startMaxMp'], d.magic['hero']['perLevel']),
           '最大 MP：%s + 每級 %s（魔法）。' % (d.magic['hero']['startMaxMp'], d.magic['hero']['perLevel']))
    b += h2('weapon', 'Weapon levels', '武器等級')
    b += p('Each weapon has its own level from the weapon EXP its fights give. A level adds points to its play and attribute '
           'bonuses; the smith raises the cap with materials (see <a href="weapons.html">Weapons</a> and '
           '<a href="items.html">Items</a>).',
           '每把武器有自己的等級，來自用它戰鬥得到的武器經驗。等級增加操作的點數和屬性加成；鐵匠用材料提高上限'
           '（見<a href="weapons.html">武器</a>和<a href="items.html">道具</a>）。')
    return b, toc
