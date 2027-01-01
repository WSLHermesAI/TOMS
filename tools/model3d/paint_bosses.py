#!/usr/bin/env python3
"""paint_bosses.py -- repaints the bosses' concept art for their 3D models (docs/engine/29_3D_HERO.md section 10).

    python tools/model3d/paint_bosses.py [gearjaw] [vorkath] ... [--seeds 1 2]           (all of them without a name)

Each boss keeps its face, colours and clothes, and stands upright on two legs with its arms held out and its hands empty: the
skeleton needs gaps between the arms, the legs and the body, and a weapon is a file of its own. Qwen Image in ComfyUI does it,
as in paint_people.py. Writes Build/art_out/bosses/<name>_<seed>.png. The next step is make_model.py with the picture you like.
"""
import argparse

from PIL import Image

from paint_people import paint
from make_model import ROOT
from monster_designs import CONCEPTS as PAINTED, DESIGNS, SHAPE, STYLE

CONCEPTS = ROOT / 'Build' / 'art_out' / 'monster_concepts' / 'cut'
OUT = ROOT / 'Build' / 'art_out' / 'bosses'
POSE = ('Repaint exactly this same character, with the same face, colours, materials and painting style, as a character sheet front view for 3D '
        'modelling. It stands upright on two legs in an A-pose: both arms straight, held out sideways and slightly down, far from the body, with wide '
        'white gaps between each arm and the body; both hands empty. Legs apart with a clear white gap between them. ')
END = ' Symmetrical, facing the viewer. Nothing in the hands. No shadow, no ground, no sparks or floating pieces. Clean even light, full body in frame, plain white background.'
# the concept art, and what has to change besides the pose
BOSSES = {
    'gearjaw': ('gearjaw', 'The robot has its two arms with claw hands and its two legs.'),
    'thornveil': ('thornveil', 'Without the spear and without the loose leaves; both hands are closed into fists.'),
    'hexwhisker': ('hexwhisker', 'Without the staff and without the crystal ball; both hands are closed into fists. The robe ends at the knees and shows two legs with boots.'),
    'cragmaul': ('cragmaul', 'Both arms are held away from the hips.'),
    'hoardmaw': ('hoardmaw', 'Without the treasure chest: the big furry monster stands, and shows its purple belly with the golden chain round its neck.'),
    'vorkath': ('vorkath', 'The robe ends at the knees and shows two legs with boots; the sleeves are short: both dark brown clawed hands are bare from the wrists, open and clearly seen.'),
    'astrowl': ('star_3', 'Its two wings are its arms, held out to the sides.'),
    'gravewarden': ('ghost_3', 'Without the torch; both hands are closed into fists.'),
    'chronoknight': ('clock_3', 'Without the shield; both hands are closed into fists.'),
    'glacibear': ('frost_3', 'The polar bear stands up on its two hind legs like a person; its scarf is short and close to its neck.'),
    'sphinxie': ('sand_3', 'The little sphinx stands up on its two hind legs like a person, its front paws are its hands.'),
    'hearthound': ('ember_3', 'The fox wears the brick stove as its body; its two arms are held out from it.'),
    'grimoox': ('book_3', 'Without the open book in its hands: the book is closed and hangs flat on its chest like a breastplate.'),
    'cragtortle': ('stone_3', 'The turtle stands up on its two hind legs like a person, with its crystal shell on its back and its front legs as arms.'),
    'fungolem': ('shroom_3', 'Its two wooden arms are held out from the body.'),
    'hivebear': ('honey_3', 'Without the honeycomb in its hands and without the wings.'),
    # The nine that had no painting (Q257): the design taken of the two in docs/engine/models_3d/nine_bosses.jpg.
    'golem': ('golem_a_11', 'Its hands are big square stone fists.'),
    'slime_king': ('slime_king_a_11', 'It has two thick round green jelly arms with mitten hands and two short thick green jelly legs; the red cape hangs only behind its back and is short; broken iron shackles on both wrists. Its eyes are big, bright golden yellow, flat and solid, with a large round black pupil half as wide as the eye, a proud look under slightly lowered lids, no reflections.'),
    'bat_matron': ('bat_matron_a_33', 'Change her clothes: a thick heavy quilted purple velvet coat dress, closed all round, one smooth bell-shaped piece without layers, ending just above the knees with a wide solid dark red border, a plain thick white fur collar, no lace, no ruffles; under it thick dark grey trousers and dark red boots; two dark bat wings spread out on her back, higher than the arms. Her eyes are big, bright orange, flat and solid, with a large round black pupil half as wide as the eye, a proud look under slightly lowered lids, no reflections.'),
    'skeleton_scholar_boss': ('skeleton_scholar_boss_a_33', 'The coat ends at the knees and shows two bony legs; the sleeves are narrow, both bony hands are closed.'),
    'wraith_choir': ('wraith_choir_b_33', 'Its face is a white porcelain mask with an open singing mouth. Three small round pale blue singing ghost faces sit in a row on the front of the coat. The coat ends at the knees.'),
    'twin_golem': ('twin_golem_a_11', 'It has TWO heads of the same size side by side on its wide shoulders: the left head and the left half of the body are of purple stone with red crystals, the right head and the right half of the body are of dark blue iron ore with blue crystals, and a line of gold runs down the middle. Without the rocks under its feet.'),
    'traitor_captain': ('traitor_captain_b_11', 'The helmet has a golden wing on one side only, the other one is broken off. The cape hangs only behind its back and is torn.'),
    'bell_warden': ('bell_warden_b_33', 'Its whole body between the shoulders and the hips IS a big old bronze church bell with green patina and engraved runes; the head, the arms and the legs come out of the bell. Without the plate under its feet.'),
    'inner_qingxiao': ('inner_qingxiao_b_33', 'The long coat is black with crimson flame patterns and hangs only behind its legs; a cracked jade green jewel is on its chest; both hands are closed into fists.'),
}

# Common monsters with very few triangles (make_low_poly.py; docs/engine/31): big simple shapes, nothing thin
LOW_POLY = {
    'capling': ('shroom_2', 'Without the leaf on its head and without the stem in its hand: only its round orange mushroom cap with a few big pale dots. Both short thick arms are held out, both hands are round fists. Short thick legs. Its eyes are big, dark brown, flat, no reflections.'),
    'mittenpip': ('frost_2', 'Its two flippers are its arms, thick, held out to the sides. The thick red knitted scarf is one smooth ring around its neck with one short wide end on its chest. Two short thick orange legs with big feet. Smooth body without snow.'),
    'bonekit': ('ghost_2', 'The kitten stands up on its two short thick hind legs like a person, its front paws are its hands, held out. The helmet stays. Without the tail. Its eyes are big, bright green, flat and solid, with a large round black pupil, no reflections.'),
}
LOW_POLY.update(PAINTED)

# what some of them hold: a picture, and a model, of its own
THING = ('A product picture for 3D modelling, in the same painting style, of only this one object from the picture, whole, complete and larger: %s '
         'Nobody holds it: no character, no hand. Seen straight from the front, upright, in the middle of the picture. No shadow, no sparks, plain white background.')
THINGS = {
    'thornveil_spear': ('thornveil', 'the spear with its long dark wooden twisted shaft, standing vertically, and its green crystal leaf-shaped blade at the top.'),
    'hexwhisker_staff': ('hexwhisker', 'the crooked brown wooden staff, standing vertically, with the golden flower holding a small flame-shaped amber crystal at its top.'),
    'gravewarden_torch': ('ghost_3', 'the dark iron mace torch, standing vertically, with a big ball of solid opaque bright turquoise stone at its top, painted with a lighter swirl; the ball is not glass and nothing shows through it.'),
    'chronoknight_shield': ('clock_3', 'the round blue shield with the golden rim, golden spokes and golden middle, seen exactly from the front as a full circle.'),
}


# for the realistic look (docs/engine/34): the painting today's model was made from, in real materials. Its shape stays: refine_model.py starts from that model
REAL = {
    'mossling_real': ('mossling_1', 'Real materials as in a photograph of a film puppet: the round hood on its head is thick living forest moss, olive green, thousands of tiny soft fuzzy strands, a little uneven; '
                      'the face is smooth matte warm brown wood-like skin with soft pores and faint rosy cheeks, with big glossy dark brown eyes, a small nose and a calm mouth; the chest is brown coarse bark-fibre; '
                      'the arms, mitten hands, legs and feet are covered with short fuzzy olive moss; a belt of small moss leaves.'),
}
AS_REAL = ('Turn exactly this same character into a photorealistic one, with the same pose, the same proportions and the same outline, in front of the same plain white background. %s '
           'Soft even studio light, no strong shadows, no ground, macro photograph, sharp fine detail, natural colours.')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='*', metavar='name', help=', '.join([*BOSSES, *LOW_POLY, *DESIGNS, *THINGS, *REAL]))
    p.add_argument('--seeds', nargs='*', type=int, default=[1, 2])
    a = p.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    jobs = []
    for name in a.names or [*BOSSES, *THINGS]:
        if name in DESIGNS:   # nothing but a tiny sprite: Capling's painting gives the style, the words the rest
            jobs += [(OUT / ('%s_%d.png' % (name, seed)), OUT / 'capling_1.png', STYLE + DESIGNS[name] + SHAPE, seed) for seed in a.seeds]
            continue
        if name in REAL:
            jobs += [(OUT / ('%s_%d.png' % (name, seed)), OUT / (REAL[name][0] + '.png'), AS_REAL % REAL[name][1], seed) for seed in a.seeds]
            continue
        concept, more = BOSSES.get(name) or LOW_POLY.get(name) or THINGS[name]
        cut = CONCEPTS / (concept + '.png')
        cut = Image.open(cut if cut.is_file() else CONCEPTS.parent / cut.name).convert('RGBA')   # (one that was never cut out: with its background)
        white = Image.new('RGBA', cut.size, 'white')
        white.alpha_composite(cut)
        source = OUT / (name + '_concept.png')
        white.convert('RGB').save(source)
        jobs += [(OUT / ('%s_%d.png' % (name, seed)), source, THING % more if name in THINGS else POSE + more + END, seed) for seed in a.seeds]
    paint(jobs)


if __name__ == '__main__':
    main()
