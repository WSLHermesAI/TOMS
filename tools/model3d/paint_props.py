#!/usr/bin/env python3
"""paint_props.py -- paints the pictures the story scenes' things are made from (docs/gameplay/48_CINEMATIC_STORY.md section 9).

    python tools/model3d/paint_props.py [barrel] [stew] ... [--seeds 1 2]      (all of them without a name)

A house of the town repainted as one thing by Qwen Image in ComfyUI: the same painter's hand, light and white background.
Writes Build/art_out/props/<name>_<seed>.png. Next: make_model.py with the picture you like and --kind building; a thing has no
skeleton, so its light copy goes to assets/media/actors3d/prop_<name>.glb as it is.
"""
import argparse

from make_model import ROOT
from paint_people import paint

FROM = ROOT / 'Build' / 'art_out' / 'town_v4' / 'cart_1.png'
OUT = ROOT / 'Build' / 'art_out' / 'props'
WAY = ('A single object for 3D modelling, painted in the same realistic painterly style and the same clean even light as the picture, seen from the front corner '
       'and a little above. Replace the object by a completely different one: ')
END = ' Only this one object, all of it in the frame, nothing cut off. No people, no ground, no shadow, no glow, plain white background.'
PROPS = {
    'barrel': 'one big old wooden barrel standing upright, open at the top with no lid, empty and hollow inside, brown oak planks, three rusty dark iron bands.',
    'stew': 'a big round black iron cooking cauldron full of thick brown stew with carrots, standing on a low ring of grey stones with burnt logs under it.',
    'books': 'a tall messy heap of many old leather-bound books in red, blue, green and brown, thrown over each other like a small hill, a few open with cream pages.',
    'star': 'a huge crystal five-pointed star standing upright on one point pair, thick and solid, made of smooth faceted dull grey-blue crystal, dark, with one deep black crack through the middle.',
    'star_lit': 'a huge crystal five-pointed star standing upright on one point pair, thick and solid, made of smooth faceted warm golden yellow crystal with white edges, whole and perfect.',
    'cradle': 'a low open crystal cradle for a child, a long shallow boat-shaped bed made of pale blue faceted crystals, open and flat on top, with a plain dark blue blanket in it.',
    'feast': 'a long rustic wooden feast table with a white cloth, on it bowls of stew, plates, wooden cups, candles, roast vegetables and in the middle one enormous golden bread shaped like a castle with four towers.',
    'table': 'a small sturdy round wooden farmhouse dinner table with four wooden bowls of stew with spoons, a loaf of bread and a small clay jug on it.',
    'throne': 'a tall dark stone throne with sharp black crystal spikes on its high back, worn steps at its foot, cold and empty.',
    'oak': 'one big old oak tree with a thick black scorched trunk and bare burnt branches, with a few small fresh green leaves on one branch.',
    'sheep': 'one small cute fluffy white sheep standing upright on four short dark legs, its whole round body covered in smooth soft white curly wool like one solid cloud, no straw and no wood anywhere, a dark grey gentle face with open eyes, a white bandage round one front leg.',
    'bucket': 'one small old grey iron bucket standing upside down with its open end at the bottom, a few dents, two thin iron bands and a small handle.',
}

# the realistic floors' small things (docs/engine/34_REALISTIC_ART.md; make_real_things.py puts them into one kit)
REAL_WAY = ('A single real object photographed for 3D scanning, true to life materials with fine grain, scratches, wear and dirt, soft even light, seen from the front '
            'corner and a little above. Replace the object by a completely different one: ')
REAL = {
    'real_keg': 'one old closed wooden barrel standing upright with a flat round wooden lid, bulging oak staves with deep grain, four dark iron hoops with rivets and a little rust.',
    'real_mushroom': 'one big fly agaric mushroom, a wide round shiny red cap with raised white warts, a thick white stem with a ragged ring and a bulb at its foot, a small one beside it.',
    'real_whale': 'one whole humpback whale, dark blue-grey wet skin with scars and barnacles, pale grooved throat, long flippers spread to its sides and wide tail flukes, body stretched out straight.',
}


FROM_BARREL = ('books', 'table')   # repainted from the barrel: from the cart they stayed carts
FROM_KEG = ('real_mushroom',)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='*', metavar='name', help=', '.join([*PROPS, *REAL]))
    p.add_argument('--seeds', nargs='*', type=int, default=[1])
    a = p.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    paint([(OUT / ('%s_%d.png' % (n, s)), OUT / 'real_keg_1.png' if n in FROM_KEG else OUT / 'barrel_1.png' if n in FROM_BARREL else FROM, (REAL_WAY + REAL[n] if n in REAL else WAY + PROPS[n]) + END, s) for n in a.names or PROPS for s in a.seeds])


if __name__ == '__main__':
    main()
