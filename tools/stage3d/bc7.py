"""bc7.py -- a picture as a BC7 .ktx with every smaller size, in a second or two (texturec takes minutes). Only BC7's mode 6: one line of
colours a block, 16 steps on it, which is right for photographed surfaces. For pack_surfaces.py and the realistic look's models."""
import struct

import numpy as np
from PIL import Image

WEIGHTS = np.array([0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64], np.int32)


def blocks(pixels):
    """(h, w, 4) -> (n, 16, 4), the sides filled up to whole blocks"""
    h, w = pixels.shape[:2]
    pixels = np.pad(pixels, ((0, -h % 4), (0, -w % 4), (0, 0)), mode='edge')
    h, w = pixels.shape[:2]
    return pixels.reshape(h // 4, 4, w // 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 4)


def ends(b, lo, hi):
    """The two ends as 7 bits a channel and one shared lowest bit each; the colours they give"""
    out = []
    for e in (lo, hi):
        best = None
        for p in (0, 1):
            q = np.clip(np.round((e - p) / 2), 0, 127).astype(np.int32)
            err = ((q * 2 + p - e) ** 2).sum(1)
            best = (q, np.full(len(b), p), err) if best is None else tuple(np.where((err < best[2])[:, None] if x.ndim == 2 else err < best[2], x, y)
                                                                         for x, y in zip((q, np.full(len(b), p), err), best))
        out.append(best[:2])
    (q0, p0), (q1, p1) = out
    return q0, p0, q1, p1, q0 * 2 + p0[:, None], q1 * 2 + p1[:, None]


def choose(b, e0, e1):
    steps = ((64 - WEIGHTS)[None, :, None] * e0[:, None] + WEIGHTS[None, :, None] * e1[:, None] + 32) >> 6
    way = (e1 - e0).astype(np.float32)
    at = ((b - e0[:, None]) * way[:, None]).sum(2) / np.maximum((way ** 2).sum(1), 1e-6)[:, None]
    near = np.clip(np.round(at * 15), 0, 15).astype(np.int32)
    return near, steps


def encode(pixels):
    b = blocks(pixels).astype(np.float32)
    mid = b.mean(1, keepdims=True)
    d = b - mid
    way = d[np.arange(len(b)), (d ** 2).sum(2).argmax(1)]   # the line through its colours: a few steps of the power method
    for _ in range(4):
        way = ((d * way[:, None]).sum(2)[..., None] * d).sum(1)
        way /= np.maximum(np.linalg.norm(way, axis=1, keepdims=True), 1e-6)
    at = (d * way[:, None]).sum(2)
    lo, hi = mid[:, 0] + way * at.min(1)[:, None], mid[:, 0] + way * at.max(1)[:, None]
    for _ in range(2):   # the ends moved to what fits the chosen steps best
        q0, p0, q1, p1, e0, e1 = ends(b, np.clip(lo, 0, 255), np.clip(hi, 0, 255))
        near, _ = choose(b, e0, e1)
        t = WEIGHTS[near] / 64.0
        aa, ab, bb = ((1 - t) ** 2).sum(1), ((1 - t) * t).sum(1), (t ** 2).sum(1)
        x, y = ((1 - t)[..., None] * b).sum(1), (t[..., None] * b).sum(1)
        det = aa * bb - ab * ab
        ok = det > 1e-3
        det = np.where(ok, det, 1)[:, None]
        lo, hi = (np.where(ok[:, None], (x * bb[:, None] - y * ab[:, None]) / det, e0), np.where(ok[:, None], (y * aa[:, None] - x * ab[:, None]) / det, e1))
    q0, p0, q1, p1, e0, e1 = ends(b, np.clip(lo, 0, 255), np.clip(hi, 0, 255))
    near, _ = choose(b, e0, e1)
    turn = near[:, 0] > 7   # the first step's highest bit is not written: it must be 0
    q0, q1 = np.where(turn[:, None], q1, q0), np.where(turn[:, None], q0, q1)
    p0, p1 = np.where(turn, p1, p0), np.where(turn, p0, p1)
    near = np.where(turn[:, None], 15 - near, near)
    words = np.zeros((len(b), 2), np.uint64)
    place = [0]

    def put(v, bits):
        v, n = v.astype(np.uint64), place[0]
        if n < 64:
            words[:, 0] |= v << np.uint64(n)
            if n + bits > 64:
                words[:, 1] |= v >> np.uint64(64 - n)
        else:
            words[:, 1] |= v << np.uint64(n - 64)
        place[0] += bits

    put(np.full(len(b), 64), 7)
    for c in range(4):
        put(q0[:, c], 7)
        put(q1[:, c], 7)
    put(p0, 1)
    put(p1, 1)
    put(near[:, 0], 3)
    for k in range(1, 16):
        put(near[:, k], 4)
    return words.astype('<u8').tobytes()


def save(path, pixels, srgb=False, normal=False):
    """pixels: (h, w, 3 or 4) bytes, sides powers of two. srgb: a colour, shrunk as light; normal: kept one long as it shrinks"""
    a = pixels if pixels.shape[2] == 4 else np.dstack([pixels, np.full(pixels.shape[:2], 255, np.uint8)])
    levels, now = [], a.astype(np.float32) / 255
    if srgb:
        now[..., :3] = now[..., :3] ** 2.2
    while True:
        out = now.copy()
        if srgb:
            out[..., :3] = out[..., :3] ** (1 / 2.2)
        levels.append(encode(np.round(np.clip(out, 0, 1) * 255).astype(np.uint8)))
        h, w = now.shape[:2]
        if h == 1 and w == 1:
            break
        now = now[:max(1, h // 2) * 2 if h > 1 else 1, :max(1, w // 2) * 2 if w > 1 else 1]
        if h > 1:
            now = (now[0::2] + now[1::2]) / 2
        if w > 1:
            now = (now[:, 0::2] + now[:, 1::2]) / 2
        if normal:
            n = now[..., :3] * 2 - 1
            now[..., :3] = n / np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-6) / 2 + 0.5
    head = b'\xabKTX 11\xbb\r\n\x1a\n' + struct.pack('<13I', 0x04030201, 0, 1, 0, 0x8E8C, 0x1908, a.shape[1], a.shape[0], 0, 0, 1, len(levels), 0)
    with open(path, 'wb') as f:
        f.write(head + b''.join(struct.pack('<I', len(l)) + l for l in levels))
