#!/usr/bin/env python3
"""make_boss_concept.py -- a painted picture for a boss that has none yet, in the style of make_monster_concepts.py.

    python tools/art/make_boss_concept.py vorkath                 # paints seeds 11, 22, 33: Build/art_out/monster_concepts/vorkath_<seed>.png
    python tools/art/make_boss_concept.py vorkath --pick 22       # cuts that one out: .../cut/vorkath.png (make_monster_rig.py reads it)
    python tools/art/make_boss_concept.py gearjaw                 # the chapter bosses of floors 5-25: gearjaw, thornveil, hexwhisker,
                                                                  # cragmaul, hoardmaw (2026-12-09)

Vorkath, the demon lord of floor 10, was a 32 px pixel picture; the owner (2026-11-13) asked for painted art like the
other bosses. The look follows the pixel one: a crimson hooded figure with glowing yellow eyes. Needs the ComfyUI
server (AIGamestyle/_pipeline/tools/start_comfyui_with_flags.bat) at 127.0.0.1:8188.
"""
import argparse
import sys
import time
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_monster_concepts as mc   # noqa: E402

BOSSES = {
    'vorkath': ('Vorkath', 'a stout imposing chibi demon lord sorcerer in a deep crimson hooded robe with a high collar, two '
                           'glowing yellow eyes shining in the shadow of the hood, small curved black horns through the hood, '
                           'a golden crown band and golden trim, dark purple magic swirling between its clawed hands, '
                           'maroon, crimson and black colors, menacing but cute'),
    # The five chapter bosses of floors 5, 10, 15, 20, 25 (the owner, 2026-12-09: "each 5 stages should have a boss ... more
    # hard to defeat"). The owner gave five reference pictures for the kind of boss each is (a war machine, a dark knight, a
    # robed sorcerer, a horned brute, a treasure mimic); these are our own designs of those kinds, painted from text alone
    # like every monster here (no reference picture goes in): own names, shapes and colours.
    'gearjaw': ('Gearjaw Sentinel', 'a stout imposing chibi clockwork siege automaton boss, a round riveted barrel body of '
                                    'bronze and teal enamel, one big round glowing amber glass eye in the middle of its body, '
                                    'four short jointed mechanical arms: two hold short broad cleaver blades, two carry small '
                                    'bolt launchers, little steam vents puffing on its shoulders, two thick stubby piston legs, '
                                    'bronze, teal and amber colors, menacing but cute'),
    'thornveil': ('Thornveil Knight', 'a stout imposing chibi forest knight boss in dark emerald green and silver plate armor, '
                                      'a helmet crowned with two branching wooden antlers, a long tattered cloak of dark leaves and '
                                      'thorny vines, two glowing pale green eyes in the visor, holding a tall glaive whose blade is '
                                      'a curved thorn, emerald, silver and moss colors, menacing but cute'),
    'hexwhisker': ('Hexwhisker', 'a plump imposing chibi mole sorcerer boss with a long pointed snout, long white whiskers, small '
                                 'narrow glowing violet eyes and a sly crooked grin, dark plum fur, a deep teal hooded robe with gold '
                                 'moon embroidery, a cracked smiling white theater mask held on a stick in one claw, a crooked wand '
                                 'with a violet flame in the other, magic playing cards floating around it, teal, gold and plum '
                                 'colors, sly and menacing villain but cute'),
    'cragmaul': ('Cragmaul', 'a hulking imposing chibi cave ogre boss with grey violet stone skin, huge fists, glowing amber '
                             'crystal shards growing from its shoulders and back, one big curved tusk, a heavy iron band of '
                             'mining chains around its round belly, short thick legs, a little miner lamp on its brow, '
                             'grey violet, amber and iron colors, menacing but cute'),
    'hoardmaw': ('Hoardmaw', 'a living treasure chest monster boss, the creature IS a big wooden treasure chest with no head and '
                             'no body besides the chest, dark violet wood planks with gold bands and gold corner studs, the lid '
                             'open like a wide grinning mouth with rows of gold teeth, a hoard of gold coins and jewels inside, '
                             'one glowing yellow eye in a big golden keyhole on the front of the chest, two iron chain arms with '
                             'hooks coming out of its sides, four short stubby clawed feet under the chest, violet, gold and '
                             'iron colors, menacing but cute'),
}


# the boss's 32 px picture on the floor map (art_raw/sprites/m_<enemy id>.png; game.atlas packs it: docs/engine/04)
MAP_SPRITE = {b: b for b in ('gearjaw', 'thornveil', 'hexwhisker', 'cragmaul', 'hoardmaw')}


def map_sprite(cut, enemy_id):
    import make_monster_rig as rig   # (its sticker outline taken off, as in battle)
    img = Image.open(cut).convert('RGBA')
    if rig.MONSTERS.get(enemy_id, {}).get('sticker'):
        img = rig.strip_sticker(img)
    img = img.crop(img.getchannel('A').getbbox())
    k = 32 / max(img.size)
    img = img.resize((max(1, round(img.width * k)), max(1, round(img.height * k))), Image.LANCZOS)
    a = img.getchannel('A').point(lambda v: 255 if v >= 110 else 0)   # hard edges, as the other map sprites
    img.putalpha(a)
    out = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    out.paste(img, ((32 - img.width) // 2, 32 - img.height))   # the feet at the bottom
    path = Path(__file__).resolve().parents[2] / 'art_raw' / 'sprites' / f'm_{enemy_id}.png'
    out.save(path)
    return path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('boss', choices=sorted(BOSSES))
    ap.add_argument('--seeds', default='11,22,33')
    ap.add_argument('--pick', type=int, default=0, help='the seed to cut out (after looking at the paintings)')
    a = ap.parse_args()
    name, prompt = BOSSES[a.boss]
    mc.WORK.mkdir(parents=True, exist_ok=True)
    if a.pick:
        src = Image.open(mc.WORK / f'{a.boss}_{a.pick}.png').convert('RGB')
        (mc.WORK / 'cut').mkdir(exist_ok=True)
        out = mc.WORK / 'cut' / f'{a.boss}.png'
        mc.run(mc.cut_workflow(mc.upload(src, f'concept_{a.boss}.png'), 'monster_cut_' + a.boss))[0].save(out)
        print(out)
        if a.boss in MAP_SPRITE:
            print(map_sprite(out, MAP_SPRITE[a.boss]))
        return
    for seed in (int(s) for s in a.seeds.split(',')):
        t0 = time.time()
        mc.run(mc.workflow(prompt, seed, 'monster_' + a.boss))[0].convert('RGB').save(mc.WORK / f'{a.boss}_{seed}.png')
        print(f'{a.boss} {name} seed {seed}: {time.time() - t0:.0f} s', flush=True)


if __name__ == '__main__':
    main()
