"""metal_parts.py -- a fighter's materials part by part (docs/gameplay/42_MODERN_BATTLE.md section 5.1), for make_metal.py.

A painted model has one skin for everything. Here its picture is taken apart by colour and by what TRELLIS.2 thought of it (its
roughness and metal), and each part gets a material: brass is metal, enamel is glossy paint, an eye is glass, cloth is dull. Where
the paint shows a shine or a shadow of its own, 'even' takes some of it away: the real light makes them now.

A part:  where   hue, sat, val: from, to of the painting's colour (hue in degrees, may pass 0: (340, 20)); metal, rough: of the AI's maps
         metal   0..1;  rough (at the brightest paint, at the darkest)
         even    0..1: how much of the painted light and shadow goes;  bright: the brightness (0..1) it goes towards
         tint    (r, g, b) 0..1 and how much of it
         glow    it shines by itself in its painted colour, this strong (1: as bright as white paint in the sun)
Later parts lie over earlier ones; the first one has no 'where': it is everything.
"""
import numpy as np

PARTS = {
    'boss_gearjaw': [
        {'metal': 1.0, 'rough': (0.20, 0.42), 'even': 0.45, 'bright': 0.72, 'tint': ((1.0, 0.76, 0.42), 0.45)},                        # brass
        {'where': {'val': (0.0, 0.26), 'sat': (0.0, 0.45)}, 'metal': 1.0, 'rough': (0.28, 0.45), 'even': 0.3, 'bright': 0.36},           # black iron
        {'where': {'hue': (178, 220), 'sat': (0.55, 1.0)}, 'metal': 0.0, 'rough': (0.08, 0.16), 'even': 0.3, 'bright': 0.80},             # blue enamel
        {'where': {'hue': (22, 58), 'sat': (0.60, 1.0), 'val': (0.45, 1.0)}, 'metal': 0.0, 'rough': (0.08, 0.16), 'even': 0.4, 'bright': 0.92},   # orange enamel
        {'where': {'hue': (345, 20), 'sat': (0.62, 1.0)}, 'metal': 0.0, 'rough': (0.03, 0.06), 'glow': 1.2},                              # glass eyes
    ],
    'boss_vorkath': [
        {'metal': 0.0, 'rough': (0.48, 0.70), 'even': 0.15, 'bright': 0.70},                                                              # skin
        {'where': {'hue': (335, 14), 'sat': (0.6, 1.0)}, 'metal': 0.0, 'rough': (0.58, 0.75), 'even': 0.25, 'bright': 0.72},              # cloth
        {'where': {'val': (0.0, 0.32), 'sat': (0.0, 0.5)}, 'metal': 0.0, 'rough': (0.27, 0.38)},                                          # horns, claws
        {'where': {'hue': (225, 275), 'sat': (0.45, 1.0)}, 'metal': 0.0, 'rough': (0.10, 0.20), 'glow': 1.0},                             # the crown's stones
        {'where': {'metal': (0.45, 1.0), 'hue': (8, 60), 'val': (0.4, 1.0)}, 'metal': 1.0, 'rough': (0.18, 0.36), 'even': 0.45, 'bright': 0.95,
         'tint': ((1.0, 0.78, 0.36), 0.35)},                                                                                              # gold
        {'where': {'rough': (0.0, 0.36), 'metal': (0.0, 0.3)}, 'metal': 0.0, 'rough': (0.03, 0.06)},                                      # eyes
    ],
}

def part(where=None, metal=0.0, rough=(0.5, 0.7), **more):
    """A short way to write one: part({'hue': (0, 20)}, rough=(0.1, 0.2), glow=1.5)."""
    out = {'metal': metal, 'rough': rough, **more}
    if where:
        out['where'] = where
    return out


def gold(hue=(22, 60), sat=0.28, metal=0.5, val=0.25, rough=(0.20, 0.40), **where):
    return part({'hue': hue, 'sat': (sat, 1.0), 'val': (val, 1.0), 'metal': (metal, 1.0), **where}, 1.0, rough, even=0.45, bright=0.88, tint=((1.0, 0.77, 0.38), 0.35))


def steel(sat=0.26, metal=0.55, val=0.18, rough=(0.22, 0.42), **where):
    return part({'sat': (0.0, sat), 'val': (val, 1.0), 'metal': (metal, 1.0), **where}, 1.0, rough, even=0.45, bright=0.70)


def glass(glow=0.0, **where):
    return part(where, 0.0, (0.03, 0.07), **({'glow': glow} if glow else {}))


PARTS.update({
    'boss_astrowl': [
        part(rough=(0.70, 0.90)),
        part({'hue': (232, 305), 'sat': (0.35, 1.0)}, rough=(0.30, 0.45)),                                       # silky feathers, the hat
        gold(hue=(16, 58), sat=0.45),
        glass(hue=(225, 320), rough=(0.0, 0.30), metal=(0.5, 1.0)),                                              # eyes
    ],
    'boss_bat_matron': [
        part(rough=(0.75, 0.95)),
        part({'hue': (250, 315), 'sat': (0.3, 1.0)}, rough=(0.32, 0.50)),                                        # the quilted coat
        part({'hue': (335, 12), 'sat': (0.4, 1.0), 'val': (0.08, 0.42)}, rough=(0.30, 0.45)),                    # boots
        glass(rough=(0.0, 0.36), metal=(0.4, 1.0)),
    ],
    'boss_bell_warden': [
        part(rough=(0.40, 0.60)),
        part({'hue': (95, 175), 'sat': (0.2, 1.0), 'metal': (0.72, 1.0)}, 1.0, (0.24, 0.42), even=0.4, bright=0.7),   # the bronze dress
        gold(),
        glass(1.6, hue=(150, 190), sat=(0.5, 1.0), val=(0.55, 1.0), rough=(0.0, 0.30)),                          # the stone, the shoulders
        glass(0.8, hue=(36, 62), sat=(0.80, 1.0), val=(0.7, 1.0), metal=(0.0, 0.7)),                             # eyes
    ],
    'boss_chronoknight': [
        part(rough=(0.70, 0.90)),
        part({'hue': (198, 235), 'sat': (0.5, 1.0), 'metal': (0.4, 1.0)}, rough=(0.10, 0.18), even=0.2, bright=0.7),  # enamel
        gold(),
        glass(1.2, hue=(185, 235), sat=(0.45, 1.0), val=(0.72, 1.0), rough=(0.0, 0.35)),
    ],
    'boss_chronoknight_shield': [part(rough=(0.10, 0.18), even=0.25, bright=0.8), gold(metal=0.3)],
    'boss_cragmaul': [
        part(rough=(0.48, 0.70)),
        part({'metal': (0.7, 1.0), 'rough': (0.0, 0.72), 'val': (0.12, 1.0), 'sat': (0.52, 1.0), 'hue': (8, 60)}, 1.0, (0.32, 0.50), even=0.35, bright=0.65),    # his bronze
        glass(2.2, hue=(8, 42), sat=(0.72, 1.0), val=(0.6, 1.0)),                                                # the fire stones
    ],
    'boss_cragtortle': [
        part(rough=(0.40, 0.62)),
        part({'hue': (285, 345), 'sat': (0.3, 1.0)}, rough=(0.05, 0.12), glow=0.9),                              # crystals
        glass(rough=(0.0, 0.22), val=(0.0, 0.4)),
    ],
    'boss_fungolem': [
        part(rough=(0.60, 0.80)),
        part({'hue': (8, 34), 'sat': (0.74, 1.0), 'val': (0.5, 1.0)}, rough=(0.22, 0.32)),                       # the wet cap
        glass(rough=(0.0, 0.40)),
    ],
    'boss_glacibear': [part(rough=(0.75, 0.95)), glass(rough=(0.0, 0.42))],
    'boss_golem': [part(rough=(0.55, 0.85)), part({'hue': (8, 52), 'sat': (0.68, 1.0), 'val': (0.62, 1.0)}, rough=(0.4, 0.5), glow=2.6)],
    'boss_gravewarden': [
        part(rough=(0.38, 0.60)),
        part({'hue': (172, 208), 'sat': (0.42, 1.0)}, 1.0, (0.22, 0.40), even=0.4, bright=0.8),                  # blue steel
        part({'hue': (298, 340), 'sat': (0.2, 1.0)}, rough=(0.20, 0.30)),
        glass(1.4, hue=(250, 300), sat=(0.4, 1.0)),                                                              # the light in its eyes
    ],
    'boss_gravewarden_torch': [
        part(None, 1.0, (0.35, 0.50), even=0.3, bright=0.4),
        glass(2.4, hue=(135, 185), sat=(0.4, 1.0), val=(0.4, 1.0)),
    ],
    'boss_grimoox': [
        part(rough=(0.65, 0.85)),
        part({'hue': (188, 218), 'sat': (0.4, 1.0)}, rough=(0.35, 0.50)),                                        # the book
        gold(sat=0.40),
        glass(rough=(0.0, 0.30), hue=(5, 30), metal=(0.0, 0.75)),
    ],
    'boss_hearthound': [
        part(rough=(0.70, 0.90)),
        part({'metal': (0.6, 1.0), 'rough': (0.0, 0.5), 'sat': (0.0, 0.4)}, 1.0, (0.30, 0.45), even=0.3, bright=0.42),   # the iron stove
        part({'metal': (0.0, 0.12), 'hue': (14, 52), 'sat': (0.35, 1.0), 'val': (0.6, 1.0), 'rough': (0.45, 0.75)}, rough=(0.6, 0.7), glow=2.0),   # its fire
        glass(rough=(0.0, 0.25), metal=(0.0, 0.45)),
    ],
    'boss_hexwhisker': [
        part(rough=(0.70, 0.90)),
        part({'hue': (170, 310), 'sat': (0.35, 1.0)}, rough=(0.45, 0.62)),                                       # silk
        glass(0.8, rough=(0.0, 0.62), hue=(275, 325), sat=(0.3, 1.0)),
        gold(rough=(0.22, 0.40), sat=0.5, metal=0.9),
        part({'hue': (30, 56), 'sat': (0.4, 1.0), 'rough': (0.70, 1.0)}, rough=(0.55, 0.75)),                    # yellow fur is no gold
    ],
    'boss_hexwhisker_staff': [part(rough=(0.60, 0.80)), glass(2.4, hue=(30, 62), sat=(0.55, 1.0), val=(0.75, 1.0))],
    'boss_hivebear': [part(rough=(0.70, 0.90)), glass(rough=(0.0, 0.42))],
    'boss_hoardmaw': [
        part(rough=(0.55, 0.80)),
        gold(hue=(14, 60), sat=0.35),
        glass(1.0, rough=(0.0, 0.20), hue=(38, 64), sat=(0.7, 1.0), val=(0.6, 1.0)),
    ],
    'boss_inner_qingxiao': [
        part(rough=(0.50, 0.68)),
        part({'sat': (0.0, 0.16), 'val': (0.5, 1.0)}, rough=(0.32, 0.46)),                                       # silver hair
        part({'metal': (0.6, 1.0), 'hue': (340, 14), 'sat': (0.55, 1.0), 'val': (0.4, 1.0), 'rough': (0.0, 0.8)}, rough=(0.16, 0.26)),   # horns
        gold(metal=0.7, sat=0.35, rough=(0.22, 0.4)),
        glass(1.8, hue=(120, 175), sat=(0.45, 1.0)),
    ],
    'boss_skeleton_scholar_boss': [
        part(rough=(0.42, 0.62)),
        part({'hue': (250, 305), 'sat': (0.35, 1.0)}, rough=(0.52, 0.72)),
        gold(sat=0.38, metal=0.6),
        glass(metal=(0.6, 1.0), val=(0.0, 0.25), rough=(0.0, 0.35)),                                             # the lenses
    ],
    'boss_slime_king': [
        part(rough=(0.70, 0.90)),
        part({'hue': (80, 155), 'sat': (0.45, 1.0)}, rough=(0.05, 0.11)),                                        # wet slime
        part({'hue': (340, 14), 'sat': (0.55, 1.0)}, rough=(0.45, 0.62)),
        gold(metal=0.25, sat=0.25, hue=(28, 58)),
        steel(val=0.08, metal=0.5),
        glass(0.5, hue=(340, 14), sat=(0.6, 1.0), rough=(0.0, 0.25)),
    ],
    'boss_sphinxie': [
        part(rough=(0.70, 0.90)),
        part({'hue': (165, 195), 'sat': (0.4, 1.0)}, rough=(0.45, 0.62)),
        gold(hue=(14, 60), metal=0.6),
        part({'hue': (165, 195), 'sat': (0.4, 1.0), 'rough': (0.0, 0.40)}, rough=(0.06, 0.12)),                  # turquoise
        glass(rough=(0.0, 0.38), hue=(140, 200), val=(0.0, 0.7)),
    ],
    'boss_thornveil': [
        part(rough=(0.48, 0.70)),
        part({'hue': (8, 44), 'sat': (0.12, 0.90), 'val': (0.52, 1.0), 'metal': (0.0, 0.3)}, rough=(0.50, 0.62), even=0.80, bright=0.93, tint=((1.0, 0.76, 0.58), 0.45)),   # the face: the helmet's painted shadow out of it
        steel(sat=0.30),
        part({'hue': (90, 170), 'sat': (0.28, 1.0), 'metal': (0.6, 1.0)}, 1.0, (0.20, 0.38), even=0.4, bright=0.62),  # green steel
        glass(0.9, hue=(95, 170), sat=(0.3, 1.0), rough=(0.0, 0.32), metal=(0.5, 1.0)),                          # eyes, not steel
    ],
    'boss_thornveil_spear': [
        part(rough=(0.50, 0.70)),
        part({'hue': (110, 178), 'sat': (0.35, 1.0)}, 0.8, (0.16, 0.30), even=0.4, bright=0.7),
        glass(2.0, hue=(110, 195), rough=(0.0, 0.16)),
    ],
    'boss_traitor_captain': [
        part(rough=(0.36, 0.55)),
        part({'hue': (340, 14), 'sat': (0.5, 1.0)}, rough=(0.60, 0.80)),                                         # the cape
        gold(val=0.22),
        glass(2.2, hue=(350, 24), sat=(0.7, 1.0), val=(0.62, 1.0)),                                              # burning eyes
    ],
    'boss_twin_golem': [
        part(rough=(0.40, 0.60)),
        gold(metal=0.6),
        glass(1.5, hue=(342, 24), sat=(0.65, 1.0), val=(0.4, 1.0)),                                              # rubies, eyes
    ],
    'boss_wraith_choir': [
        part(rough=(0.28, 0.45)),
        part({'hue': (200, 235), 'sat': (0.45, 1.0)}, rough=(0.50, 0.70)),
        part({'val': (0.0, 0.28)}, rough=(0.40, 0.55)),
        glass(1.4, hue=(150, 190), sat=(0.25, 1.0), val=(0.6, 1.0)),
        glass(rough=(0.62, 1.0), metal=(0.6, 1.0), hue=(205, 255)),
    ],
})


def inside(v, low, high, soft):
    return np.clip((v - low) / soft + 1, 0, 1) * np.clip((high - v) / soft + 1, 0, 1)


def mask_of(where, of):
    out = 1.0
    for what, (low, high) in where.items():
        if what == 'hue' and low > high:
            out = out * np.maximum(inside(of['hue'], low, 360, 6), inside(of['hue'], 0, high, 6))
        else:
            out = out * inside(of[what], low, high, 6 if what == 'hue' else 0.07)
    return out


def materials(name, colour, hsv, rough, metal):
    """colour (h, w, 3) 0..1; hsv: hue in degrees, sat, val; the AI's rough and metal. Returns the new colour, rough, metal and
    the glow (h, w, 3) with 1 for the strongest part, and how strong that is."""
    of = {'hue': hsv[0], 'sat': hsv[1], 'val': hsv[2], 'rough': rough, 'metal': metal}
    new, r, m = colour.copy(), np.zeros_like(rough), np.zeros_like(metal)
    lit, most = np.zeros_like(colour), max(p.get('glow', 0.0) for p in PARTS[name])
    light = np.maximum(colour.max(-1), 0.02)
    for part in PARTS[name]:
        k = mask_of(part.get('where', {}), of) * np.ones_like(rough)
        at = np.clip(light / max(part.get('bright', 0.8), 0.05), 0, 1)   # dark paint is a dirty corner: rougher
        low, high = part['rough']
        c = colour
        if 'even' in part:
            c = colour * (np.clip(part['bright'] / light, 0.5, 3.0) ** part['even'])[..., None]
        if 'tint' in part:
            t, much = part['tint']
            c = c * (1 - much) + np.asarray(t) * c.max(-1, keepdims=True) * much
        new = new * (1 - k[..., None]) + np.clip(c, 0, 1) * k[..., None]
        r = r * (1 - k) + (low + (high - low) * (1 - at)) * k
        m = m * (1 - k) + part['metal'] * k
        lit = lit * (1 - k[..., None]) + c * (part.get('glow', 0.0) / max(most, 1e-6)) ** (1 / 2.2) * k[..., None]
    return new, r, m, np.clip(lit, 0, 1), most
