#!/usr/bin/env python3
"""pictures.py -- one picture as the web downloads it: WebP, or ASTC for a device whose graphics chip reads it
(docs/engine/32_SMALLER_DOWNLOADS.md §6; the owner, 2026-12-25, Q270).

ASTC is taken only where it is the smaller file. 8x8 blocks first; where 8x8 loses too much of the picture (its likeness to
the source, in dB, is under what the quality asks), 6x6; and where neither is smaller than the WebP, the WebP stays. An
ASTC picture is also 4 to 8 times smaller in the graphics memory: the chip reads it as it is.

Used by pack_glb.py (the models' pictures) and file_plan.py (the atlas pages). The slow encoder is bgfx's texturec; what it
made is kept in a cache folder by the picture's own content, so only a changed picture is encoded again. Needs Pillow, NumPy.
"""
import hashlib
import io
import json
import os
import struct
import subprocess
import threading
import zlib

# TOMSZ1: the KTX's size (8 bytes, little-endian), the KTX zlib-compressed (src/core/engine/resource_types.cpp unpacks it)
PACKED_KTX = b'TOMSZ1'
BLOCKS = {'8x8': 'ASTC8x8', '6x6': 'ASTC6x6'}


def pack_ktx(raw):
    return PACKED_KTX + struct.pack('<Q', len(raw)) + zlib.compress(raw, 9)


def webp(image, quality):
    out = io.BytesIO()
    image.save(out, 'WEBP', quality=quality, method=6, alpha_quality=100)
    return out.getvalue()


def likeness(a, b):
    """How like two pictures are, in dB (higher is better). What nobody sees (alpha 0 in the source) does not count."""
    import numpy as np
    x, y = (np.asarray(p.convert('RGBA'), np.float32) for p in (a, b))
    seen = x[..., 3] > 0
    if not seen.any():
        return 99.0
    d = x[seen] - y[seen]
    d[:, :3] *= x[seen][:, 3:] / 255.0
    return float(10 * np.log10(255.0 ** 2 / max(1e-6, float((d ** 2).mean()))))


class cPictures:
    """The encoders and what they made before. Safe to use from several threads."""

    def __init__(self, texturec, cache):
        self.texturec = os.path.abspath(texturec) if texturec and os.path.isfile(texturec) else None
        self.cache = cache
        self.used = set()
        self.made = 0
        self.lock = threading.Lock()

    def encode(self, image, block, mips):
        """(the KTX file, its likeness to the picture; None for 6x6, which texturec stretches to whole blocks), or None."""
        name = '%s.%s%s' % (hashlib.md5(('%s %s' % (image.mode, image.size)).encode() + image.tobytes()).hexdigest(), block, 'm' if mips else '')
        ktx, note = os.path.join(self.cache, name + '.ktx'), os.path.join(self.cache, name + '.json')
        with self.lock:
            self.used |= {name + '.ktx', name + '.json'}
        if os.path.isfile(ktx) and os.path.isfile(note):
            return open(ktx, 'rb').read(), json.load(open(note))['db']
        if not self.texturec:
            return None
        os.makedirs(self.cache, exist_ok=True)
        png, back = os.path.join(self.cache, name + '.png'), os.path.join(self.cache, name + '.back.png')
        image.save(png, compress_level=1)
        try:
            r = subprocess.run([self.texturec, '-f', png, '-o', ktx, '-t', BLOCKS[block], '-q', 'default'] + (['-m'] if mips else []),
                               capture_output=True, text=True)
            if r.returncode != 0 or not os.path.isfile(ktx):
                print('[pictures] texturec failed (%s): %s' % (block, (r.stdout + r.stderr).strip()[-300:]), flush=True)
                return None
            db = None
            if block == '8x8':
                from PIL import Image
                subprocess.run([self.texturec, '-f', ktx, '-o', back, '-t', 'RGBA8'], capture_output=True)
                with Image.open(back) as im:
                    db = likeness(image, im.crop((0, 0) + image.size))
        finally:
            for p in (png, back):
                if os.path.isfile(p):
                    os.remove(p)
        with open(note, 'w') as f:
            json.dump({'db': db}, f)
        with self.lock:
            self.made += 1
        return open(ktx, 'rb').read(), db

    def webp(self, image, quality):
        """webp(), kept in the cache."""
        name = '%s.q%d.webp' % (hashlib.md5(('%s %s' % (image.mode, image.size)).encode() + image.tobytes()).hexdigest(), quality)
        path = os.path.join(self.cache, name)
        with self.lock:
            self.used.add(name)
        if not os.path.isfile(path):
            os.makedirs(self.cache, exist_ok=True)
            with open(path + '.tmp', 'wb') as f:
                f.write(webp(image, quality))
            os.replace(path + '.tmp', path)
        return open(path, 'rb').read()

    def smaller(self, image, limit, least_db, mips=False):
        """(the packed KTX, its block size) when one is smaller than `limit` bytes and good enough, else None."""
        for block in BLOCKS:
            got = self.encode(image, block, mips)
            if not got:
                return None
            data = pack_ktx(got[0])
            if len(data) < limit and (got[1] is None or got[1] >= least_db):
                return data, block
        return None

    def forget_unused(self):
        """What no picture asked for in this run goes from the cache."""
        if os.path.isdir(self.cache):
            for n in os.listdir(self.cache):
                if n not in self.used:
                    os.remove(os.path.join(self.cache, n))
