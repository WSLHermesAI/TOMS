#!/usr/bin/env python3
"""paint_buildings.py -- the pictures of the town's buildings, and the full 3D models made from them (docs/gameplay/39_TOWN_3D.md section 9.10).

    python tools/town/paint_buildings.py paint [inn mill ...] [--seeds 1 2]       Build/art_out/town_v4/<name>_<seed>.png
    python tools/town/paint_buildings.py model inn:2 mill:1 ...                   Build/art_out/town_v4/<name>.glb, from the picture you like

Each is one of the first three buildings' pictures (Build/art_out/town_v3) repainted as another one, so all have the same painter's hand.
Next: lighten.py twice (24000 triangles with 2048 pictures, 7000 with 1024), then make_buildings.py. ComfyUI is started when it is not running.
"""
import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/model3d'))

FROM, OUT = ROOT / 'Build/art_out/town_v3', ROOT / 'Build/art_out/town_v4'
STYLE = ('Repaint this picture as a completely different single building in exactly the same style, by the same painter: concept art for a 3D model of a modern '
         'high-budget stylised adventure game, hand-painted textures, chunky clear rounded shapes, slightly crooked friendly silhouette, thick wooden beams, fitted '
         'stone base, warm glowing golden yellow windows, a few thin straight glowing cyan light lines set in the beams. The same three-quarter view from slightly above, '
         'its front with the door to the lower right as in the picture. No thin loose parts, no grass, no plants on the ground, no loose stones: it stands on a clean low flat stone '
         'foundation. The new building: %s Evenly lit, no shadow on the ground, no people, no letters, the whole building in frame with a margin, plain white background.')
# for those that are no house: nothing here speaks of windows or a door
THING = ('Remove the building from this picture and paint something completely different in exactly the same style, by the same painter: concept art for a 3D model of a modern '
         'high-budget stylised adventure game, hand-painted textures, chunky clear rounded shapes. The same three-quarter view from slightly above. No grass, no plants on the ground. '
         '%s Evenly lit, no shadow on the ground, no people, no letters, all of it in frame with a margin, plain white background.')
# name: (the picture it starts from, the words[, THING])
BUILDINGS = {
    'castle': ('tall_1', 'a small royal castle: a strong square keep of pale warm grey stone blocks with four thick round corner towers, each with a pointed teal blue tile '
               'roof and a small golden ball on top, battlements between them, a big arched double wooden gate with iron bands in the middle of the front wall with wide '
               'steps, two long purple banners with a golden star beside the gate, glowing cyan lines round the gate arch.'),
    'tower': ('tall_1', 'a very tall ancient round sorcerer\'s tower, about three times as high as it is wide, wide at its foot and narrowing upward in four storeys, dark blue grey '
              'stone with big carved rune bands that glow cyan round each storey, thick stone ribs running up, a crown of curved stone claws on top holding one big glowing '
              'cyan crystal, a tall arched dark gate with a glowing cyan edge at the foot and short steps. Mysterious and grand, no wood, no yellow windows.'),
    'village_hall': ('tall_1', 'the village elder\'s hall: a wide long one-and-a-half-storey timbered house with a big mossy olive green shingle roof with a curved ridge and two '
                     'carved ridge ends, a deep front porch on four thick carved posts with a round-topped double door, round window in the gable, a small open bell turret on the roof with a bronze bell.'),
    'shop': ('tall_1', 'a cheerful general shop: a two-storey timbered house with a warm orange red tile roof, on the ground floor a wide open shop window with a thick wooden '
             'counter and a big red and cream striped cloth awning over it, solid crates and barrels stacked beside the door, a round hanging wooden sign with a golden coin.'),
    'inn': ('tall_1', 'a big cosy inn: three storeys, each a little wider than the one below, dark timber and cream plaster, a big plum red shingle roof with two dormer windows and two '
            'brick chimneys, a long wooden balcony with a thick railing across the first floor, a wide round-topped door with two big lanterns, three beer barrels against the wall, a hanging sign with a mug.'),
    'bakery': ('cottage_1', 'a village bakery: a round-cornered low house with a thick curved terracotta orange tile roof, a very big round domed brick oven built onto its side with a '
               'glowing orange mouth, a fat brick chimney, a wide window with a wooden shelf holding big round loaves of bread, a blue wooden door, a hanging sign shaped like a pretzel.'),
    'clinic': ('cottage_1', 'a healer\'s house: white plastered walls with pale timber, a smooth sage green shingle roof with a round skylight, a small half-round greenhouse of glass '
               'panes and brass ribs with green herbs inside built onto its side, a white round-topped door with a carved green leaf above it, flower boxes with lavender under the windows.'),
    'library': ('tall_1', 'a library with an observatory: a solid stone and timber two-storey hall with tall narrow arched yellow windows, a deep blue tile roof, and on top a big round '
                'brass dome with a thick short brass telescope looking out of its slit, a carved open stone book above the double door, two stone columns beside it.'),
    'mill': ('cottage_1', 'a round windmill: a thick round tower of whitewashed stone narrowing upward, a curved golden thatched cap, a round-topped brown door, small yellow windows, a '
             'wooden gallery with a thick railing half way up, grain sacks and a millstone leaning on the wall. The windmill has no sails and no blades: only a thick short wooden axle looks out of the cap at the front.'),
    'weavers': ('tall_1', 'a weavers\' and tailors\' house: a wide two-storey timbered house with a lilac purple shingle roof, an open loft under the gable from which three broad thick lengths '
                'of cloth hang down the wall, red, golden yellow and blue, big round dye tubs with coloured dye beside the green door, a hanging sign shaped like a spool of thread.'),
    'farmhouse': ('cottage_1', 'a family farmhouse: a broad low house with a big barn-shaped barn-red wooden plank upper part and a dark brown shingle roof, a fitted stone lower wall, a '
                  'wide wooden porch with a bench, a split green stable door, a round hay-loft window with golden hay, a stack of firewood against the wall, a small stone chimney.'),
    'house_blue': ('cottage_1', 'a small crooked village house: a steep slate blue shingle roof bent like a hat, honey-coloured timber and cream walls, a round-topped red door with '
                   'two steps, a little bay window with a flower box of red flowers, a fat round stone chimney.'),
    'ruin': ('smith_1', 'The burnt ruin of a small stone and timber workshop, abandoned for ten years: only the broken fitted stone walls stand, half as high as before and open to the sky, two charred '
             'thick posts with one fallen roof beam between them, a piece of the dark slate roof lying over one corner, a tall stone chimney broken off half way with a cold black hearth, an old rusty '
             'anvil in front, thick green moss on the stones, on a flat cracked stone foundation. Everything is dark, cold and grey: no fire, no light, no glow.', THING),
    # the town before it is built again (docs/gameplay/53): two more burnt houses, a heap, a house going up
    'ruin_tall': ('tall_1', 'The burnt ruin of a tall timbered town house, destroyed by raiders: the ground floor stands as broken fitted stone walls with an empty round-topped doorway, above it only '
                  'one corner of the upper floor is left with charred black thick beams sticking up, the roof is gone and open to the sky, a tall cracked brick chimney still stands, broken roof tiles and '
                  'fallen beams lie inside. Everything is dark, sooty, cold and grey: no fire, no light, no glow, no cyan lines.', THING),
    'ruin_low': ('cottage_1', 'The burnt ruin of a small low village cottage, destroyed by raiders: low broken plaster and stone walls with a gap where the door was, half of a collapsed shingle roof '
                 'hanging down on one side over charred thick rafters, the other half open to the sky, a fat stone chimney, a broken window frame, heaps of rubble against the walls. Everything is dark, sooty, '
                 'cold and grey: no fire, no light, no glow, no cyan lines.', THING),
    'rubble': ('smith_1', 'One low wide heap of rubble: broken grey stone blocks, cracked roof tiles, charred black thick wooden beams lying across each other and a broken wooden wheel. Only stone, tiles '
               'and burnt wood, dark and cold: no fire, no glow, no walls standing, no building.', THING),
    'site': ('cottage_1', 'A village house being built: a new clean stone foundation with half-high fitted stone walls, a fresh light yellow wooden frame of thick posts and beams for the walls and the open '
             'roof, no roof tiles yet, a sturdy wooden scaffold with a thick ladder at the front, a stack of fresh planks and a pile of cut stone blocks beside it. Fresh light wood and warm stone: no '
             'fire, no glow, no cyan lines, no windows.', THING),
    # things for the square
    'fountain': ('smith_1', 'A round village fountain: a low wide round basin of fitted warm grey stone filled with clear light blue water, in its middle a thick carved stone '
                 'column with a smaller round bowl, and on top one glowing cyan crystal held by a brass ring. Only grey stone, water, brass and the crystal.', THING),
    'stall': ('smith_1', 'a small open market stall, no house: a thick wooden counter on four thick posts under a sloping yellow and white striped cloth roof, on the counter boxes full of red apples, '
              'green cabbages, orange pumpkins and round breads, two solid barrels beside it. No walls, no chimney, no fire, no windows, no cyan lines.'),
    'cart': ('smith_1', 'A wooden two-wheeled farm cart: solid thick plank sides, two big chunky wooden wheels with iron rims, two thick shafts resting on a wooden block, loaded high with '
             'golden hay and two orange pumpkins. Only wood, iron, hay and pumpkins.', THING),
}


def paint(names, seeds):
    from paint_people import paint as run
    OUT.mkdir(parents=True, exist_ok=True)
    run([(OUT / ('%s_%d.png' % (n, s)), FROM / (BUILDINGS[n][0] + '.png'), (BUILDINGS[n][2:] or (STYLE,))[0] % BUILDINGS[n][1], s) for n in names or BUILDINGS for s in seeds])


def model(jobs):
    import make_model as tool
    tool.FULL = 150000
    if not tool.answering():
        tool.start_server()
    flow = tool.Workflow(json.loads(tool.ask('/object_info')))
    for job in jobs:
        name, seed = job.split(':')
        glb, seconds = tool.run(flow.graph(tool.upload(OUT / ('%s_%s.png' % (name, seed))), 'trellis', 1024, 7))
        (OUT / (name + '.glb')).write_bytes(glb)
        print('%s %.1f MB, %.0f s' % (name, len(glb) / 1e6, seconds), flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('what', choices=('paint', 'model'))
    p.add_argument('names', nargs='*')
    p.add_argument('--seeds', nargs='*', type=int, default=[1, 2])
    a = p.parse_args()
    paint(a.names, a.seeds) if a.what == 'paint' else model(a.names)


if __name__ == '__main__':
    main()
