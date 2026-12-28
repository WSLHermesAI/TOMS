#!/usr/bin/env python3
"""make_boss_concept.py -- a painted picture for a boss that has none yet, in the style of make_monster_concepts.py.

    python tools/art/make_boss_concept.py vorkath                 # paints seeds 11, 22, 33: Build/art_out/monster_concepts/vorkath_<seed>.png
    python tools/art/make_boss_concept.py vorkath --pick 22       # cuts that one out: .../cut/vorkath.png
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

import numpy as np
from PIL import Image
from scipy import ndimage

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
    # The nine bosses that had only a 32 px picture (the owner, 2026-12-24, Q257): two designs of each, _a and _b, to pick from.
    # All of them have two arms and two legs with room between them: they get 3D models with the bosses' shared skeleton.
    'golem_a': ('Stone Golem A', 'a hulking imposing chibi stone golem boss built of big square grey stone blocks, a square block head with two '
                                 'glowing square orange eyes, huge block fists, short thick block legs, orange glowing cracks between the stones, '
                                 'grey and orange colors, menacing but cute'),
    'golem_b': ('Stone Golem B', 'a hulking imposing chibi ancient temple golem boss of round weathered grey boulders, carved spiral runes glowing orange '
                                 'on its chest and arms, green moss and small ferns on its shoulders, a small round head sunk between huge shoulders, '
                                 'two glowing orange eyes, big round fists, short legs, grey, moss green and orange colors, menacing but cute'),
    'slime_king_a': ('Slime King A', 'a fat imposing chibi slime king boss of glossy green jelly, a big round jelly body with two thick jelly arms and two '
                                     'short jelly legs, a golden crown with red jewels on its head, a short red royal cape with white fur trim, broken iron '
                                     'chains on its wrists, a proud sulky face, green, gold and red colors, menacing but cute'),
    'slime_king_b': ('Slime King B', 'a tall imposing chibi armored slime king boss, a dark emerald jelly body with bubbles inside, two strong jelly arms and '
                                     'two legs, a crown made of its own hardened green jelly, golden shoulder plates and a golden breastplate with a drop '
                                     'emblem, a heavy iron chain around its waist, emerald and gold colors, menacing but cute'),
    'bat_matron_a': ('Bat Matron A', 'a stout imposing chibi vampire bat matriarch boss, grey purple fur, a big fluffy white collar, large bat ears, two big '
                                     'folded bat wings on her back, a dark red dress with a black lace apron, small curved horns, red eyes, two clawed hands, '
                                     'two feet, purple, grey and dark red colors, menacing but cute'),
    'bat_matron_b': ('Bat Matron B', 'a stout imposing chibi giant bat queen boss, a round furry dark violet body, a pink nose, huge pointed ears with golden '
                                     'earrings, a small silver tiara, a pearl necklace, wide open magenta bat wings on her back, short strong arms and legs, '
                                     'violet, magenta and silver colors, menacing but cute'),
    'skeleton_scholar_boss_a': ('Skeleton Scholar A', 'a stout imposing chibi skeleton scholar boss, a big round skull with round golden glasses, violet flames in '
                                     'the eye sockets, a purple scholar robe with golden trim that ends at the knees, a square black academic cap with a tassel, '
                                     'bony hands, bony legs in slippers, ink stains, purple, gold and bone white colors, menacing but cute'),
    'skeleton_scholar_boss_b': ('Skeleton Scholar B', 'a stout imposing chibi undead librarian mage boss, a big skull with a long white beard under a deep '
                                     'lavender hood, a coat made of old book pages and book covers, a big locked book on a chain at the belt, violet glowing '
                                     'eyes, bony hands, tall boots, lavender, parchment and dark red colors, menacing but cute'),
    'wraith_choir_a': ('Wraith Choir A', 'a stout imposing chibi ghost choir singer boss with pale blue skin and bobbed light blue hair, singing with an open round '
                                     'mouth, a dark blue choir robe with a white collar that ends at the knees, two small singing ghost faces as shoulder pieces, '
                                     'pale hands, blue boots, light blue, navy and white colors, eerie but cute'),
    'wraith_choir_b': ('Wraith Choir B', 'a stout imposing chibi phantom choir master boss, a white porcelain singing mask as its face, a tattered navy tailcoat '
                                     'with silver music notes, a high white ruffled collar, three small round ghost faces on the front of the coat, long icy blue '
                                     'hair, thin legs with boots, icy blue, navy and silver colors, eerie but cute'),
    'twin_golem_a': ('Twin Golem A', 'a hulking imposing chibi two-headed ore golem boss, two round stone heads side by side on one wide body, the left half of '
                                     'purple grey stone with red crystals, the right half of dark iron ore with blue crystals, a seam of molten gold down the '
                                     'middle, two huge fists, two thick legs, purple grey, red and blue colors, menacing but cute'),
    'twin_golem_b': ('Twin Golem B', 'a hulking imposing chibi ore golem boss, one round pale violet stone head, a red glowing crystal belly with a second '
                                     'angry face carved in it, red ore plates on the fists and the feet, cracked violet stone skin, short thick legs, pale '
                                     'violet and deep red colors, menacing but cute'),
    'traitor_captain_a': ('Traitor Captain A', 'a stout imposing chibi dark knight captain boss in steel grey plate armor with a dark red cloth skirt and a torn red '
                                     'cape, a closed helmet with a tall crest and glowing red eyes in the visor, a royal emblem scratched out on the breastplate, '
                                     'steel grey and dark red colors, menacing but cute'),
    'traitor_captain_b': ('Traitor Captain B', 'a stout imposing chibi fallen royal guard captain boss in black armor with golden edges, a helmet with a broken '
                                     'golden wing on one side, narrow glowing red eyes in a dark visor, one oversized spiked shoulder plate, a crimson sash '
                                     'and a half torn crimson cape, black, crimson and gold colors, menacing but cute'),
    'bell_warden_a': ('Bell Warden A', 'a stout imposing chibi stone gargoyle boss with grey brown stone skin, two dark red bat wings on its back, curved horns, '
                                     'a big cracked bronze bell hanging on its chest from a thick chain, clawed hands and feet, glowing amber eyes, grey, dark '
                                     'red and bronze colors, menacing but cute'),
    'bell_warden_b': ('Bell Warden B', 'a stout imposing chibi bell guardian boss whose body is a big old bronze church bell with engraved runes, a horned stone '
                                     'gargoyle head on top, small stone wings, two thick stone arms and two stone legs, green patina on the bronze, glowing '
                                     'amber eyes, bronze, stone grey and green colors, menacing but cute'),
    'inner_qingxiao_a': ('Qingxiao, the Inner Demon A', 'an imposing chibi sword spirit boss, a dark mirror spirit with very long white hair, a dark red and '
                                     'white eastern swordsman robe with wide trousers and long closed sleeves, a cracked white mask over one half of the face, '
                                     'red glowing eyes, dark red smoke marks on the robe, white and dark red colors, cold and menacing but cute'),
    'inner_qingxiao_b': ('Qingxiao, the Inner Demon B', 'an imposing chibi sword demon boss, long white hair in a high tail with a red cord, two small dark red '
                                     'horns, a black eastern battle coat with crimson flame patterns over full armor plates, high collar, black trousers '
                                     'and boots, a jade green cracked jewel on the chest, red eyes, black, crimson, white and jade colors, cold and menacing but cute'),
}


# the boss's 32 px picture on the floor map (art_raw/sprites/m_<enemy id>.png; game.atlas packs it: docs/engine/04)
MAP_SPRITE = {b: b for b in ('gearjaw', 'thornveil', 'hexwhisker', 'cragmaul', 'hoardmaw')}


STICKERS = ('hexwhisker',)   # (its picture has a white outline)


def strip_sticker(img):
    """Takes off the white outline around a cut-out, and the flat ground shadow under it: near-white pixels connected to the outside."""
    a = np.array(img.convert('RGBA')).astype(np.uint8)
    white = (a[..., :3].min(axis=2) > 205) | (a[..., 3] < 40)
    labels, _ = ndimage.label(white)
    outside = labels == labels[0, 0]
    a[..., 3][outside] = 0
    a[..., 3] = (ndimage.gaussian_filter((a[..., 3] > 128).astype(np.float32), 1.0).clip(0, 1) * 255).astype(np.uint8)
    return Image.fromarray(a, 'RGBA')


def map_sprite(cut, enemy_id):
    img = Image.open(cut).convert('RGBA')
    if enemy_id in STICKERS:
        img = strip_sticker(img)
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
    ap.add_argument('boss', metavar='boss', choices=sorted(BOSSES))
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
