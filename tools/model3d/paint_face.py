"""paint_face.py -- a monster's face from its painting, on its model (docs/engine/31_LOW_POLY_MONSTERS.md §5). Used by match_colours.py.

The AI that makes the model loses thin lines: a smile, a nostril, the light in an eye. Here the painting is laid over the model's head from
the front, moved and stretched until the two faces lie over each other, and what looks to the front takes the painting's colours.
Needs numpy and opencv-python.
"""
import cv2
import numpy as np

cv2.setNumThreads(1)   # (its own threads and make_actors_3d.py's wait for each other for ever)

HEIGHT = 900      # pixels: the front view
SMALL = 4         # the search works on a picture this many times smaller
FACING = (0.40, 0.65)   # how far a place must look to the front: nothing of the painting, all of it
ROUND = 45        # pixels: bumps smaller than this do not count for that

# Faces the search does not find, set by eye: painting x = a * model x + b, y = c * model y + d, on the front views HEIGHT tall
BY_HAND = {'pixie': (1.255, -108, 1.02, -22)}


def ramp(value, low, high):
    t = np.clip((value - low) / (high - low), 0, 1)
    return t * t * (3 - 2 * t)


def sample(picture, x, y):
    """The picture's values at places between its pixels."""
    x0, y0 = np.minimum(x.astype(int), picture.shape[1] - 2), np.minimum(y.astype(int), picture.shape[0] - 2)
    u, v = x - x0, y - y0
    if picture.ndim == 3:
        u, v = u[:, None], v[:, None]
    p = picture.astype(float)
    return (p[y0, x0] * (1 - u) + p[y0, x0 + 1] * u) * (1 - v) + (p[y0 + 1, x0] * (1 - u) + p[y0 + 1, x0 + 1] * u) * v


def features(picture):
    """What a face is recognized by: where it is lighter, darker or another colour than what is round it."""
    lab = cv2.cvtColor(picture, cv2.COLOR_RGB2LAB).astype(np.float32)
    return cv2.GaussianBlur(lab, (0, 0), 1.2) - cv2.GaussianBlur(lab, (0, 0), 14)


def lay_over(drawn, painted, box, most=0.24):
    """How the painting lies over the drawn model inside box (x0, y0, x1, y1): the affine matrix model -> painting, and how alike they are.
    most: how much it may be stretched."""
    size = (drawn.shape[1] // SMALL, drawn.shape[0] // SMALL)
    model = features(cv2.resize(drawn, size, interpolation=cv2.INTER_AREA))
    paint = cv2.resize(painted, size, interpolation=cv2.INTER_AREA)
    x0, y0, x1, y1 = (int(v / SMALL) for v in box)
    face = model[y0:y1, x0:x1]
    best = (-1, None)
    for sx in np.arange(1 - most, 1.01 + most, 0.04):
        for sy in np.arange(1 - min(most, 0.16), 1.01 + min(most, 0.2), 0.04):
            big = features(cv2.resize(paint, (int(size[0] * sx), int(size[1] * sy)), interpolation=cv2.INTER_AREA))
            edge = 40
            big = cv2.copyMakeBorder(big, edge, edge, edge, edge, cv2.BORDER_CONSTANT)
            # where the box would be if only stretched about its own middle, and a little round it
            mx, my = (x0 + x1) / 2 * sx - (x1 - x0) / 2 + edge, (y0 + y1) / 2 * sy - (y1 - y0) / 2 + edge
            r = 14
            ax, ay = max(0, int(mx) - r), max(0, int(my) - r)
            part = big[ay:ay + (y1 - y0) + 2 * r, ax:ax + (x1 - x0) + 2 * r]
            if part.shape[0] < face.shape[0] or part.shape[1] < face.shape[1]:
                continue
            _, like, _, at = cv2.minMaxLoc(cv2.matchTemplate(part, face, cv2.TM_CCOEFF_NORMED))
            like -= 0.15 * (abs(sx - 1) + abs(sy - 1))
            if like > best[0]:
                best = (like, (sx, sy, at[0] + ax - edge - x0, at[1] + ay - edge - y0))
    if best[1] is None:
        return None, 0.0
    sx, sy, dx, dy = best[1]   # model pixel (small) + d = place in the stretched painting; / s = in the painting
    return np.array([[1 / sx, 0, dx * SMALL / sx], [0, 1 / sy, dy * SMALL / sy]], np.float32), best[0]


def paint_face(name, texture, points, uv, faces, drawn, there, painted, figure, head, least=0.35):
    """The texture with the painting's face on it. drawn, there, painted, figure: the front views, HEIGHT tall; head: where it begins, up the model."""
    low, high = points.min(0), points.max(0)
    scale = (HEIGHT - 1) / (high[1] - low[1])
    x, y = (points[:, 0] - low[0]) * scale, (high[1] - points[:, 1]) * scale
    neck = int((1 - head) * HEIGHT)
    columns = np.where(there[:neck].sum(0) > 0.25 * neck)[0]
    middle, half = drawn.shape[1] / 2, max(30, (columns.max() - columns.min()) / 2 * 0.75)
    rows = np.where(there[:neck, int(middle - 0.3 * half):int(middle + 0.3 * half)].mean(1) > 0.6)[0]
    box = (max(0, middle - half), rows.min() + 0.18 * (neck - rows.min()), min(drawn.shape[1], middle + half), neck)
    fit, like = lay_over(drawn, painted, box)
    print('MATCH %s: the face lies over the painting\'s: %.2f %s' % (name, like, '' if fit is None else np.round(fit, 2).tolist()))
    if fit is None or like < least:   # the model's face is too poor to be recognized well: hardly stretched
        fit, like = lay_over(drawn, painted, box, 0.04)
        print('MATCH %s: poor; hardly stretched: %.2f %s' % (name, like, np.round(fit, 2).tolist()))
    if name in BY_HAND:
        a, b, c, d = BY_HAND[name]
        fit = np.array([[a, 0, b], [0, c, d]], np.float32)
    back = dict(flags=cv2.INTER_LINEAR | cv2.WARP_INVERSE_MAP, borderMode=cv2.BORDER_CONSTANT)
    size = (drawn.shape[1], drawn.shape[0])
    laid = cv2.warpAffine(painted, fit, size, **back)
    inside = cv2.warpAffine((figure * 255).astype(np.uint8), fit, size, **back) > 250
    room = cv2.distanceTransform((inside & there).astype(np.uint8), cv2.DIST_L2, 5)   # its light edge stays off
    allowed = ramp(room, 14, 45) * ramp(neck + 6 - np.arange(HEIGHT), 0, 22)[:, None]
    # every place of the texture: where it is on the front view, how far it looks to the front, and if it is the nearest there
    side_v, side_u = texture.shape[:2]
    depth = np.full(there.shape, -1e9)
    spots = []
    for a, b, c in faces:
        for flat, (px, py) in ((True, (x, y)), (False, (uv[:, 0] * side_u - 0.5, uv[:, 1] * side_v - 0.5))):
            area = (py[b] - py[c]) * (px[a] - px[c]) + (px[c] - px[b]) * (py[a] - py[c])
            if abs(area) < 1e-9:
                continue
            pad = 0 if flat else 2   # the texture's islands reach a little over their edge
            yy, xx = np.mgrid[int(min(py[a], py[b], py[c])) - pad:int(max(py[a], py[b], py[c])) + 2 + pad, int(min(px[a], px[b], px[c])) - pad:int(max(px[a], px[b], px[c])) + 2 + pad]
            wa = ((py[b] - py[c]) * (xx - px[c]) + (px[c] - px[b]) * (yy - py[c])) / area
            wb = ((py[c] - py[a]) * (xx - px[c]) + (px[a] - px[c]) * (yy - py[c])) / area
            wc = 1 - wa - wb
            if flat:
                on = (wa >= 0) & (wb >= 0) & (wc >= 0) & (yy >= 0) & (xx >= 0) & (yy < HEIGHT) & (xx < size[0])
                z = wa * points[a, 2] + wb * points[b, 2] + wc * points[c, 2]
                np.maximum.at(depth, (yy[on], xx[on]), z[on])
            else:
                tall = [abs(area) / max(1e-6, np.hypot(px[p] - px[q], py[p] - py[q])) for p, q in ((b, c), (c, a), (a, b))]   # the triangle's heights, in texels
                on = (wa * tall[0] >= -1.5) & (wb * tall[1] >= -1.5) & (wc * tall[2] >= -1.5) & (yy >= 0) & (xx >= 0) & (yy < side_v) & (xx < side_u)
                near = -np.minimum(np.minimum(wa, wb), wc)[on]
                w = np.stack([wa[on], wb[on], wc[on]], 1)
                at = w @ points[[a, b, c]]
                spots.append(np.c_[yy[on], xx[on], (at[:, 0] - low[0]) * scale, (high[1] - at[:, 1]) * scale, at[:, 2], near])
    spots = np.concatenate(spots)
    spots = spots[np.argsort(-spots[:, 5])]   # a place inside a triangle after one at its edge: the last one counts
    row, col = spots[:, 0].astype(int), spots[:, 1].astype(int)
    fx, fy = np.clip(spots[:, 2], 0, size[0] - 1), np.clip(spots[:, 3], 0, HEIGHT - 1)
    seen = depth[fy.astype(int), fx.astype(int)] - spots[:, 4] < 0.03 * (high[1] - low[1])
    # by the head's large shape: an eye that stands out a little has sides, and they belong to the face too
    solid = (depth > -1e8).astype(np.float64)
    shape = cv2.GaussianBlur(np.where(solid > 0, depth * scale, 0), (0, 0), ROUND) / np.maximum(cv2.GaussianBlur(solid, (0, 0), ROUND), 1e-3)
    down, across = np.gradient(shape)
    front = 1 / np.sqrt(1 + down ** 2 + across ** 2)
    share = ramp(sample(front, fx, fy), *FACING) * seen * sample(allowed, fx, fy)
    blur = cv2.GaussianBlur(laid, (0, 0), 0.7)
    new = sample(blur, fx, fy)
    out = texture.astype(float)
    out[row, col] = texture[row, col] * (1 - share[:, None]) + new * share[:, None]
    return (out + 0.5).astype(np.uint8)
