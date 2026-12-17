#!/usr/bin/env python3
"""Draw the pixel-art habitats: make_scenes.py <output dir> [preview.png]. Needs Pillow.

Original art, drawn by this script on a 233x156 grid and rasterised SCALE times
smaller, so that its pixels are as big as those of the Pokemon sprites on screen.
Each bgN.bin: "TPBG", u8 width, u8 height, u8 colours, then per colour u16 RGB565
and u8 class, then the pixels. 0xFF is sky, which the firmware paints. The class
tells the firmware how a colour reacts to night, season and snow.
"""

import math
import random
import struct
import sys
from pathlib import Path

from PIL import Image, ImageDraw

W, H, HOR = 233, 156, 116
PIXEL = 4  # screen pixels per art pixel
SCALE = 2 / PIXEL
OW, OH = -(-466 // PIXEL), 312 // PIXEL
SKY = 255
FIXED, LEAF, GROUND, GLOW = range(4)
NAMES = ["route", "beach", "forest", "volcano", "cave", "ice", "ghost", "power plant", "ruins"]


class Scaled:
    """ImageDraw that takes coordinates of the 233x156 grid."""

    def __init__(self, im):
        self.d = ImageDraw.Draw(im)

    @staticmethod
    def pts(p):
        flat = [v for q in p for v in q] if isinstance(p[0], (tuple, list)) else p
        return [math.floor(v * SCALE + 0.5) for v in flat]

    def line(self, p, fill, width=1):
        self.d.line(self.pts(p), fill=fill, width=max(1, round(width * SCALE)))

    def ellipse(self, p, fill=None, outline=None, width=1):
        self.d.ellipse(self.pts(p), fill=fill, outline=outline, width=max(1, round(width * SCALE)))

    def pieslice(self, p, a, b, fill):
        self.d.pieslice(self.pts(p), a, b, fill=fill)

    def polygon(self, p, fill):
        self.d.polygon(self.pts(p), fill=fill)


class Scene:
    def __init__(self, seed):
        self.im = Image.new("P", (OW, OH), SKY)
        self.d = Scaled(self.im)
        self.pal, self.rnd = [], random.Random(seed)

    def c(self, hexcol, cls=FIXED):
        key = (tuple(int(hexcol[i : i + 2], 16) for i in (0, 2, 4)), cls)
        if key not in self.pal:
            self.pal.append(key)
        return self.pal.index(key)

    def box(self, x, y, w, h, c):
        x0, y0 = math.floor(x * SCALE + 0.5), math.floor(y * SCALE + 0.5)
        x1, y1 = math.floor((x + w) * SCALE + 0.5) - 1, math.floor((y + h) * SCALE + 0.5) - 1
        self.d.d.rectangle([x0, y0, max(x0, x1), max(y0, y1)], fill=c)

    def poly(self, pts, c):
        self.d.polygon(pts, fill=c)

    def oval(self, x, y, rx, ry, c):
        self.d.ellipse([x - rx, y - ry, x + rx, y + ry], fill=c)

    def ridge(self, base, amp, step, c, light=None, rough=0.5):
        """Hills from base-amp to base; light paints a 2 px rim."""
        a, b = self.rnd.uniform(0, 6), self.rnd.uniform(0, 6)
        for x in range(W):
            y = (
                base
                - amp * (0.55 + 0.45 * math.sin(x / step + a))
                - amp * rough * 0.4 * math.sin(x / (step * 0.37) + b)
            )
            self.box(x, int(y), 1, H - int(y), c)
            if light is not None:
                self.box(x, int(y), 1, 2, light)

    def ground(self, base, *shades):
        """Flat ground with dithered bands getting darker towards the viewer."""
        self.box(0, HOR, W, H - HOR, shades[0])
        rows = (H - HOR) / len(shades)
        for i, c in enumerate(shades[1:], 1):
            y0 = int(HOR + i * rows)
            self.box(0, y0, W, H - y0, c)
            for x in range(0, W):
                if (x + y0) % 2:
                    self.box(x, y0 - 1, 1, 1, c)
                if x % 4 == 0:
                    self.box(x, y0 - 3, 1, 1, c)

    def speckle(self, n, colours, y0=HOR + 2, y1=H, w=2):
        for _ in range(n):
            self.box(self.rnd.randrange(W), self.rnd.randrange(y0, y1), w, 1, self.rnd.choice(colours))

    def tuft(self, x, y, dark, light, s=1):
        for i, h in enumerate((3, 6, 4, 7, 4, 5, 3)):
            self.box(x + i * 2, y - h * s, 1, h * s, dark)
            self.box(x + i * 2 + 1, y - (h - 2) * s, 1, (h - 2) * s, light)

    def tree(self, x, y, r, out, dark, mid, light, trunk, bark):
        self.box(x - r // 5, y - r // 2, 2 * (r // 5) + 1, r // 2 + 2, trunk)
        self.box(x - r // 5, y - r // 2, 2, r // 2 + 2, bark)
        cy = y - r
        blobs = [(-r * 0.5, 0.1, 0.62), (r * 0.5, 0.1, 0.62), (0, -0.5, 0.7), (0, 0.15, 0.7)]
        for k, c in ((2, out), (0, dark)):
            for dx, dy, q in blobs:
                self.oval(x + dx, cy + dy * r, r * q + k, r * q * 0.9 + k, c)
        for dx, dy, q in blobs:
            self.oval(x + dx - r * 0.1, cy + dy * r - r * 0.12, r * q * 0.78, r * q * 0.68, mid)
        for dx, dy, q in blobs[:3]:
            self.oval(x + dx - r * 0.2, cy + dy * r - r * 0.25, r * q * 0.42, r * q * 0.34, light)

    def pine(self, x, y, h, out, dark, mid, light, trunk):
        self.box(x - 2, y - 6, 4, 7, trunk)
        for i in range(3):
            w, top = h * (0.2 + 0.09 * i), y - h + i * h * 0.25
            base = top + h * 0.42
            self.poly([(x, top - 2), (x - w - 2, base + 1), (x + w + 2, base + 1)], out)
            self.poly([(x, top), (x - w, base), (x + w, base)], dark)
            self.poly([(x - 1, top + 2), (x - w + 2, base - 1), (x + w * 0.25, base - 1)], mid)
            self.poly([(x - 1, top + 3), (x - w * 0.6, base - 4), (x - w * 0.1, base - 4)], light)

    def rock(self, x, y, w, h, out, dark, mid, light):
        pts = [(-0.5, 0), (-0.42, -0.55), (-0.1, -1), (0.25, -0.85), (0.5, -0.3), (0.5, 0)]
        self.poly([(x + px * (w + 3), y + py * (h + 2)) for px, py in pts], out)
        self.poly([(x + px * w, y + py * h) for px, py in pts], dark)
        self.poly(
            [
                (x - 0.4 * w, y - 1),
                (x - 0.36 * w, y - 0.5 * h),
                (x - 0.1 * w, y - 0.9 * h),
                (x + 0.1 * w, y - 0.5 * h),
                (x, y - 1),
            ],
            mid,
        )
        self.poly([(x - 0.32 * w, y - 0.5 * h), (x - 0.1 * w, y - 0.88 * h), (x, y - 0.6 * h)], light)


def route(s):
    c = s.c
    s.ridge(HOR - 6, 34, 34, c("8fc4b0", LEAF), c("a6d6c0", LEAF))
    s.ridge(HOR - 2, 18, 22, c("62aa78", LEAF), c("7cc48a", LEAF))
    out, dk, md, lt = c("1f4a34", LEAF), c("2f7a48", LEAF), c("4aa45a", LEAF), c("86d070", LEAF)
    trunk, bark = c("5a3a26"), c("84583a")
    s.ground(HOR, c("8ad46e", GROUND), c("76c45e", GROUND), c("62b050", GROUND))
    # Pokemon Center
    k, wall, shade, red, dred, lred = (
        c("2a2a36"),
        c("f4f0e4"),
        c("cfc8b8"),
        c("e0463c"),
        c("a82c2c"),
        c("ff7a66"),
    )
    x, y = 22, HOR + 5
    s.box(x - 1, y - 33, 62, 34, k)
    s.box(x, y - 22, 60, 22, wall)
    s.box(x, y - 4, 60, 4, shade)
    s.poly([(x - 5, y - 20), (x + 3, y - 43), (x + 57, y - 43), (x + 65, y - 20)], k)
    s.poly([(x - 3, y - 21), (x + 4, y - 42), (x + 56, y - 42), (x + 63, y - 21)], red)
    s.poly([(x - 3, y - 21), (x - 1, y - 26), (x + 61, y - 26), (x + 63, y - 21)], dred)
    s.box(x + 5, y - 41, 50, 2, lred)
    s.oval(x + 30, y - 31, 8, 8, k)
    s.oval(x + 30, y - 31, 7, 7, wall)
    s.d.pieslice([x + 23, y - 38, x + 37, y - 24], 180, 360, fill=lred)
    s.box(x + 23, y - 32, 15, 2, k)
    s.oval(x + 30, y - 31, 2, 2, wall)
    glass, shine = c("7cc8ec", GLOW), c("d4f2fc", GLOW)
    s.box(x + 22, y - 16, 17, 16, k)
    s.box(x + 23, y - 15, 7, 15, glass)
    s.box(x + 31, y - 15, 7, 15, glass)
    s.box(x + 24, y - 14, 2, 8, shine)
    s.box(x + 32, y - 14, 2, 8, shine)
    for wx in (5, 46):
        s.box(x + wx, y - 16, 10, 8, k)
        s.box(x + wx + 1, y - 15, 8, 6, glass)
        s.box(x + wx + 1, y - 15, 3, 2, shine)
    # path from the door
    p1, p2 = c("e6cf94"), c("cfb274")
    s.poly([(x + 22, y), (x + 39, y), (150, H), (64, H)], p2)
    s.poly([(x + 24, y), (x + 37, y), (144, H), (70, H)], p1)
    for tx, r in ((158, 15), (186, 18), (214, 16)):
        s.tree(tx, HOR + 4, r, out, dk, md, lt, trunk, bark)
    f1, f2 = c("f6ead0"), c("b89c74")
    for fx in range(132, W, 13):  # fence
        s.box(fx, HOR + 2, 4, 12, f2)
        s.box(fx, HOR + 2, 3, 11, f1)
    s.box(128, HOR + 5, W, 2, f1)
    s.box(128, HOR + 7, W, 1, f2)
    g1, g2 = c("2f8a4a", LEAF), c("58bc58", LEAF)
    for gx, gy in (
        (160, 142),
        (176, 146),
        (192, 141),
        (204, 148),
        (168, 153),
        (186, 154),
        (26, 146),
        (10, 152),
        (40, 153),
    ):
        s.tuft(gx, gy, g1, g2)
    s.speckle(60, [c("a8e488", GROUND), c("58a84a", GROUND)])


def beach(s):
    c = s.c
    s.box(0, HOR - 26, W, 40, c("2f7fc0"))
    for i, col in enumerate(("2f7fc0", "3c94d0", "54acdc", "78c8e8")):
        s.box(0, HOR - 26 + i * 8, W, 12, c(col))
    s.box(0, HOR - 27, W, 1, c("b4e4f4"))
    k, d, m, hi = c("27405a"), c("4a6a80"), c("6e92a0"), c("9cc0c4")
    s.rock(44, HOR - 20, 50, 26, k, d, m, hi)
    s.rock(74, HOR - 18, 26, 14, k, d, m, hi)
    leaf = [c("2c6a48", LEAF), c("4aa45c", LEAF)]
    s.oval(42, HOR - 45, 12, 4, leaf[0])
    s.oval(39, HOR - 46, 8, 2, leaf[1])
    for _ in range(46):  # wave glints
        x, y = s.rnd.randrange(W), s.rnd.randrange(HOR - 22, HOR + 4)
        s.box(x, y, s.rnd.randrange(3, 12), 1, c("a8e0f4"))
    for x in range(W):  # foam line and wet sand
        y = HOR + 7 + int(3 * math.sin(x / 13) + 1.5 * math.sin(x / 5))
        s.box(x, y, 1, H - y, c("cbb07a", GROUND))
        s.box(x, y - 2, 1, 3, c("f4fcff"))
        s.box(x, y + 5, 1, H, c("f0dca4", GROUND))
    s.speckle(90, [c("fff0c4", GROUND), c("d8bc80", GROUND)], HOR + 15)
    tr, tl, out, dk, lt = c("6a4628"), c("a07444"), c("1c4c34", LEAF), c("2f8a4c", LEAF), c("74c45c", LEAF)
    for i in range(60):  # palm
        x = 196 - int(14 * math.sin(i / 60 * 1.5)) + 4
        s.box(x, HOR + 22 - i, 6, 1, tr)
        s.box(x, HOR + 22 - i, 3 if i % 6 else 6, 1, tl)
    for ang, ln in ((-170, 34), (-140, 34), (-105, 26), (-70, 28), (-35, 32), (-5, 30)):
        for k2 in range(ln):
            t = k2 / ln
            x = 189 + math.cos(math.radians(ang)) * k2
            y = HOR - 38 + math.sin(math.radians(ang)) * k2 * 0.8 + 26 * t * t
            h = int(7 * math.sin(math.pi * min(1, t + 0.15)) + 1)
            s.box(int(x), int(y) - 1, 2, h + 2, out)
            s.box(int(x), int(y), 2, h, dk)
            s.box(int(x), int(y), 2, max(1, h // 3), lt)
    s.oval(187, HOR - 35, 3, 3, tr)
    s.oval(193, HOR - 34, 3, 3, tl)
    sh, sl = c("e87a6a"), c("ffc0a8")
    for x, y in ((58, 146), (150, 150)):
        s.oval(x, y, 5, 4, sh)
        s.oval(x - 1, y - 1, 3, 2, sl)
        s.box(x - 5, y + 3, 11, 1, sh)
    s.poly(
        [
            (96, 140),
            (98, 144),
            (103, 144),
            (99, 147),
            (101, 151),
            (96, 148),
            (91, 151),
            (93, 147),
            (89, 144),
            (94, 144),
        ],
        c("f0a03c"),
    )


def forest(s):
    c = s.c
    s.box(0, 0, W, HOR, c("4c9a72", LEAF))
    for i in range(16):  # far trunks
        x = i * 15 + s.rnd.randrange(8)
        s.box(x, 20, 5 + i % 3, HOR, c("3c8064", LEAF))
    for poly in ([(70, 0), (96, 0), (70, HOR), (20, HOR)], [(140, 0), (158, 0), (150, HOR), (112, HOR)]):
        s.poly(poly, c("6cb884", LEAF))  # light shafts
    for x in range(0, W, 12):
        s.oval(x + s.rnd.randrange(8), HOR - 2, 12, 10 + s.rnd.randrange(8), c("2c6c4c", LEAF))
    out, dk, md, lt = c("12382c", LEAF), c("1f5c3c", LEAF), c("348a4c", LEAF), c("6cc060", LEAF)
    k, bark, bl = c("2e2018"), c("5e3e28"), c("8c6240")
    for x, w in ((8, 20), (54, 13), (182, 14), (206, 22)):  # near trunks
        s.box(x - 1, 0, w + 2, HOR + 8, k)
        s.box(x, 0, w, HOR + 8, bark)
        s.box(x + 2, 0, w // 3, HOR + 6, bl)
        s.poly([(x - 8, HOR + 10), (x, HOR - 6), (x + w, HOR - 6), (x + w + 8, HOR + 10)], k)
        s.poly([(x - 6, HOR + 9), (x + 1, HOR - 8), (x + w - 1, HOR - 8), (x + w + 6, HOR + 9)], bark)
        for _ in range(w):
            s.box(x + 2 + s.rnd.randrange(w - 4), s.rnd.randrange(30, HOR), 1, 7, k)
    for layer, col, dy in ((0, out, 0), (1, dk, -4), (2, md, -9), (3, lt, -15)):  # canopy
        s.rnd.seed(5)
        for x in range(-5, W + 10, 13):
            edge = 34 + 26 * abs(x - W / 2) / (W / 2)
            s.oval(x + s.rnd.randrange(7), edge + dy - 14, 13 - layer * 2, 15 - layer * 2, col)
        if layer < 3:
            s.box(0, 0, W, 22 + dy, col)
    s.ground(HOR, c("5aa452", GROUND), c("4a9248", GROUND), c("3c7e40", GROUND))
    for x in range(0, W, 9):
        s.tuft(x + s.rnd.randrange(5), HOR + 4, dk, md)
    s.poly([(96, HOR), (134, HOR), (168, H), (58, H)], c("b8945c"))
    s.poly([(100, HOR), (130, HOR), (158, H), (68, H)], c("cfae74"))
    for x, y, r in ((34, 136, 6), (46, 141, 4), (196, 139, 6), (186, 147, 4)):  # mushrooms
        s.box(x - 2, y, 4, r + 1, c("f4ead4"))
        s.oval(x, y, r + 1, r - 1, k)
        s.oval(x, y - 1, r, r - 2, c("e0503c"))
        s.box(x - 3, y - 2, 2, 2, c("fff4e8"))
        s.box(x + 1, y - 3, 2, 2, c("fff4e8"))
        s.box(x - r, y + 2, 2 * r + 1, 1, k)
    for x, y in ((14, 150), (28, 154), (200, 154), (214, 148), (176, 155)):
        s.tuft(x, y, dk, lt)
    s.speckle(50, [c("74c062", GROUND), c("2f6c38", GROUND)])


def volcano(s):
    c = s.c
    s.ridge(HOR, 30, 25, c("6a4450"), c("86586044"[:6]))
    k, d, m, hi = c("2a1820"), c("4c2c30"), c("74443e"), c("a0644c")
    top = 34
    s.poly([(44, HOR + 2), (98, top), (138, top), (196, HOR + 2)], k)
    s.poly([(47, HOR + 2), (99, top + 2), (137, top + 2), (193, HOR + 2)], d)
    s.poly([(47, HOR + 2), (99, top + 2), (112, top + 2), (102, HOR + 2)], m)
    s.poly([(58, HOR + 2), (99, top + 4), (104, top + 4), (76, HOR + 2)], hi)
    hot, org, yel = c("d83020", GLOW), c("ff7a20", GLOW), c("ffdc5c", GLOW)
    s.oval(118, top + 1, 20, 5, k)
    s.oval(118, top + 1, 17, 3, hot)
    s.oval(118, top + 1, 12, 2, yel)
    for x0, n, dx in ((112, 70, -0.30), (124, 82, 0.24), (119, 44, 0.05)):  # lava streams
        for i in range(n):
            x = x0 + dx * i + 3 * math.sin(i / 6)
            w = 3 + i // 16
            s.box(int(x) - w // 2 - 1, top + 2 + i, w + 2, 1, hot)
            s.box(int(x) - w // 2, top + 2 + i, w, 1, org)
            if w > 3:
                s.box(int(x), top + 2 + i, w - 3, 1, yel)
    for x, y, r in ((116, 22, 12), (102, 12, 14), (126, 8, 16), (90, 2, 12)):  # smoke
        s.oval(x, y, r, r * 0.7, c("58444c"))
        s.oval(x - 2, y - 2, r * 0.7, r * 0.45, c("78606a"))
    s.ground(HOR, c("7a4c40"), c("66403a"), c("523234"))
    for x in range(W):  # lava river
        y = HOR + 10 + int(4 * math.sin(x / 19) + 2 * math.sin(x / 7))
        s.box(x, y - 2, 1, 12, k)
        s.box(x, y, 1, 8, hot)
        s.box(x, y + 1, 1, 5, org)
        if (x // 5) % 3:
            s.box(x, y + 2, 1, 2, yel)
    for x, y, w, h in (
        (24, HOR + 12, 40, 30),
        (204, HOR + 14, 46, 36),
        (46, 146, 22, 13),
        (182, 150, 24, 14),
    ):
        s.rock(x, y, w, h, k, d, m, hi)
    s.speckle(60, [k, hi], HOR + 22)
    for _ in range(24):
        s.box(s.rnd.randrange(W), s.rnd.randrange(30, HOR), 2, 2, s.rnd.choice([org, yel]))


def cave(s):
    c = s.c
    s.box(0, 0, W, H, c("3e3852"))
    s.oval(W // 2, 84, 84, 56, c("544c6c"))
    s.oval(W // 2, 90, 60, 42, c("6c648a"))
    s.oval(W // 2, 98, 34, 32, c("9c98b8"))
    s.oval(W // 2, 102, 23, 27, c("cfe4ec", GLOW))  # exit
    k, d, m, hi = c("1c1828"), c("3a3048"), c("5c4e66"), c("84748c")
    for x in range(-4, W + 10, 14):  # stalactites
        ln = 24 + s.rnd.randrange(20) + int(34 * abs(x - W / 2) / (W / 2))
        w = 7 + s.rnd.randrange(5)
        s.poly([(x - w - 1, 0), (x + w + 1, 0), (x + 1, ln + 18)], k)
        s.poly([(x - w, 0), (x + w, 0), (x, ln + 15)], d)
        s.poly([(x - w + 1, 0), (x - 1, 0), (x - 1, ln + 8)], m)
        s.poly([(x - w + 2, 0), (x - w + 5, 0), (x - 2, ln - 4)], hi)
    s.ground(HOR, c("8c7a70"), c("786860"), c("645650"))
    for x, y, w, h in (
        (14, HOR + 8, 50, 58),
        (222, HOR + 8, 52, 64),
        (52, HOR + 4, 26, 24),
        (184, HOR + 4, 28, 28),
        (30, 148, 30, 16),
        (206, 150, 26, 14),
    ):
        s.rock(x, y, w, h, k, d, m, hi)
    sets = (("2c7cb4", "54c8ec", "c8f8ff"), ("8444b0", "c47cec", "f4d4ff"))
    for x, y, n, g in (
        (66, HOR + 14, 20, 0),
        (74, HOR + 15, 13, 0),
        (58, HOR + 15, 12, 0),
        (170, HOR + 16, 22, 1),
        (162, HOR + 17, 13, 1),
        (179, HOR + 17, 14, 1),
    ):
        a, b, e = (c(v, GLOW) for v in sets[g])
        s.poly([(x - 5, y), (x - 5, y - n + 5), (x, y - n - 1), (x + 5, y - n + 5), (x + 5, y)], k)
        s.poly([(x - 4, y), (x - 4, y - n + 5), (x, y - n), (x + 4, y - n + 5), (x + 4, y)], a)
        s.poly([(x - 4, y), (x - 4, y - n + 5), (x, y - n), (x, y)], b)
        s.box(x - 3, y - n + 6, 1, n - 8, e)
    s.speckle(80, [c("a8968a"), c("4c403e")])


def ice(s):
    c = s.c
    for pts, a, b, e in (
        ([(-10, HOR), (48, 34), (104, HOR)], "7c9cc4", "a4c0dc", "f4faff"),
        ([(70, HOR), (134, 22), (200, HOR)], "6c8cb8", "98b6d8", "ffffff"),
        ([(160, HOR), (212, 44), (262, HOR)], "7c9cc4", "a4c0dc", "f4faff"),
    ):
        (x0, y0), (x1, y1), (x2, y2) = pts
        s.poly(pts, c(a))
        s.poly([(x0, y0), (x1, y1), (x1 - 4, y0)], c(b))
        q = 0.38
        s.poly(
            [
                (x1, y1),
                (x1 + (x0 - x1) * q, y1 + (y0 - y1) * q),
                (x1 - 8, y1 + (y0 - y1) * 0.28),
                (x1 - 2, y1 + (y0 - y1) * 0.42),
                (x1 + 8, y1 + (y0 - y1) * 0.27),
                (x1 + (x2 - x1) * q, y1 + (y2 - y1) * q),
            ],
            c(e),
        )
    out, dk, md, lt, tr = c("24485c"), c("3c7080"), c("b8dce8"), c("ffffff"), c("4c3a34")
    for x, h in ((16, 46), (36, 34), (196, 38), (218, 52)):
        s.pine(x, HOR + 6, h, out, dk, md, lt, tr)
    s.ground(HOR, c("f4faff"), c("e0eefa"), c("c8def0"))
    s.oval(126, HOR + 22, 62, 11, c("6ca8d0"))
    s.oval(126, HOR + 22, 59, 9, c("9cd4f0"))
    s.oval(116, HOR + 19, 36, 3, c("d4f2fc"))  # frozen pond
    for x, y in ((92, HOR + 24), (138, HOR + 26), (156, HOR + 20)):
        s.box(x, y, 12, 1, c("f4fcff"))
        s.box(x + 5, y + 2, 8, 1, c("f4fcff"))
    a, b, e, k = c("5c9cd0"), c("98d0f0"), c("ecfcff"), c("2c5878")
    for x, y, n in (
        (44, HOR + 20, 24),
        (54, HOR + 22, 14),
        (34, HOR + 22, 13),
        (200, HOR + 24, 20),
        (210, HOR + 25, 12),
    ):
        s.poly([(x - 6, y), (x, y - n - 2), (x + 6, y)], k)
        s.poly([(x - 5, y), (x, y - n), (x + 5, y)], a)
        s.poly([(x - 5, y), (x, y - n), (x, y)], b)
        s.poly([(x - 3, y), (x - 1, y - n + 6), (x - 1, y)], e)
    s.speckle(70, [c("ffffff"), c("a8c8e4")])


def ghost(s):
    c = s.c
    s.ridge(HOR - 4, 26, 30, c("584880"), c("6c5a98"))
    k, d, m, hi = c("1c1430"), c("3c2c5c"), c("5c4484"), c("8468ac")
    win, wl = c("ffd85c", GLOW), c("fff4b4", GLOW)
    x = 150  # tower
    for _i, (w, y0, y1) in enumerate(((48, 84, HOR + 4), (40, 60, 86), (32, 38, 62), (24, 20, 40))):
        s.box(x - w // 2 - 1, y0, w + 2, y1 - y0, k)
        s.box(x - w // 2, y0, w, y1 - y0, d)
        s.box(x - w // 2 + 2, y0, w // 3, y1 - y0, m)
        s.poly(
            [
                (x - w // 2 - 7, y0 + 3),
                (x - w // 2 + 1, y0 - 7),
                (x + w // 2 - 1, y0 - 7),
                (x + w // 2 + 7, y0 + 3),
            ],
            k,
        )
        s.poly(
            [
                (x - w // 2 - 4, y0 + 1),
                (x - w // 2 + 2, y0 - 6),
                (x + w // 2 - 2, y0 - 6),
                (x + w // 2 + 4, y0 + 1),
            ],
            hi,
        )
        for wx in (-w // 4, w // 4 - 4):
            s.box(x + wx - 1, y0 + 7, 7, 10, k)
            s.box(x + wx, y0 + 8, 5, 8, win)
            s.box(x + wx, y0 + 8, 2, 3, wl)
    s.poly([(x - 10, 14), (x, -4), (x + 10, 14)], k)
    s.poly([(x - 8, 13), (x, -1), (x + 8, 13)], hi)
    s.box(x - 7, HOR - 14, 15, 18, k)
    s.box(x - 5, HOR - 12, 11, 16, win)
    s.box(x, HOR - 12, 1, 16, k)
    s.ground(HOR, c("6c6490", GROUND), c("5a5280", GROUND), c("48426c", GROUND))
    for tx, sc in ((34, 1), (214, -1)):  # dead trees
        s.poly([(tx - 5, HOR + 10), (tx - 2, 56), (tx + 2, 56), (tx + 6, HOR + 10)], k)
        for y, dx, dy in ((66, 24, -20), (78, -20, -18), (90, 17, -12), (58, -12, -16)):
            s.d.line([(tx, y), (tx + dx * sc * 0.6, y + dy * 0.5), (tx + dx * sc, y + dy)], fill=k, width=3)
            s.d.line(
                [(tx + dx * sc * 0.6, y + dy * 0.5), (tx + dx * sc * 1.1, y + dy * 0.4)], fill=k, width=2
            )
    g, gd, gl = c("9890ac"), c("6a6284"), c("c4bcd4")
    for gx, gy in ((66, HOR + 14), (92, HOR + 10), (196, HOR + 14), (44, 148), (188, 152)):  # graves
        s.box(gx - 8, gy - 13, 17, 14, k)
        s.oval(gx, gy - 13, 8, 7, k)
        s.box(gx - 7, gy - 13, 15, 13, g)
        s.oval(gx, gy - 13, 7, 6, g)
        s.box(gx + 4, gy - 13, 4, 13, gd)
        s.box(gx - 5, gy - 15, 2, 12, gl)
        s.box(gx - 3, gy - 9, 7, 1, k)
        s.box(gx - 3, gy - 6, 7, 1, k)
        s.box(gx - 10, gy, 21, 2, k)
    for fx, fy in ((112, 100), (84, 82), (186, 96)):  # will-o'-wisps
        s.oval(fx, fy, 5, 6, c("5c6cf0", GLOW))
        s.poly([(fx - 4, fy - 2), (fx + 1, fy - 13), (fx + 4, fy - 2)], c("5c6cf0", GLOW))
        s.oval(fx, fy + 1, 3, 4, c("b4dcff", GLOW))
    mist = c("9488b8")
    for _ in range(22):
        mx, my = s.rnd.randrange(-10, W), s.rnd.randrange(HOR + 3, H)
        s.box(mx, my, s.rnd.randrange(14, 44), 1, mist)


def power(s):
    c = s.c
    s.ridge(HOR - 4, 22, 28, c("8ca8a4", LEAF), c("a4c0b4", LEAF))
    k, d, m, hi = c("2c3040"), c("6c7488"), c("98a2b4"), c("ccd4e0")
    yel, yl = c("ffcc2c", GLOW), c("fff4a8", GLOW)
    for x, top in ((32, 34), (206, 26)):  # pylons
        for a, b in (((x - 14, HOR + 8), (x - 4, top)), ((x + 14, HOR + 8), (x + 4, top))):
            s.d.line([a, b], fill=k, width=4)
            s.d.line([a, b], fill=m, width=2)
        n = 6
        for i in range(n):
            y0, y1 = top + (HOR + 8 - top) * i / n, top + (HOR + 8 - top) * (i + 1) / n
            w0, w1 = 4 + 10 * i / n, 4 + 10 * (i + 1) / n
            s.d.line([(x - w0, y0), (x + w1, y1)], fill=d, width=1)
            s.d.line([(x + w0, y0), (x - w1, y1)], fill=d, width=1)
        for y in (top + 4, top + 18):
            s.box(x - 20, y - 1, 41, 4, k)
            s.box(x - 19, y, 39, 2, m)
            for ix in (-18, 16):
                s.box(x + ix, y + 3, 3, 5, yel)
    for y0 in (42, 56):  # cables
        for x in range(50, 190):
            t = (x - 50) / 140
            s.box(x, int(y0 - 8 * t + 60 * t * (1 - t) * 0.5), 1, 1, k)
    x, y = 84, HOR + 6  # plant
    s.box(x - 1, y - 43, 72, 44, k)
    s.box(x, y - 42, 70, 42, hi)
    s.box(x, y - 42, 70, 5, m)
    s.box(x + 52, y - 37, 18, 37, m)
    for cx, h in ((8, 66), (24, 58)):
        s.box(x + cx - 1, y - h - 1, 12, h - 40, k)
        s.box(x + cx, y - h, 10, h - 42, m)
        s.box(x + cx, y - h, 3, h - 42, hi)
        s.box(x + cx, y - h + 3, 10, 3, c("e0503c"))
    s.oval(x + 26, y - 23, 12, 12, k)
    s.oval(x + 26, y - 23, 11, 11, yel)
    s.poly(
        [
            (x + 29, y - 33),
            (x + 19, y - 21),
            (x + 25, y - 21),
            (x + 22, y - 12),
            (x + 33, y - 25),
            (x + 27, y - 25),
        ],
        k,
    )
    for wx in (44, 56):
        s.box(x + wx, y - 33, 9, 7, k)
        s.box(x + wx + 1, y - 32, 7, 5, yl)
    s.box(x + 46, y - 18, 18, 18, k)
    s.box(x + 47, y - 17, 16, 17, d)
    for sx in range(0, 16, 4):
        s.box(x + 47 + sx, y - 17, 2, 3, yel)
    s.ground(HOR, c("a8bc74", GROUND), c("98ac66", GROUND), c("869a58", GROUND))
    s.box(x - 1, y - 2, 72, 3, k)
    s.poly([(x + 44, y + 1), (x + 66, y + 1), (174, H), (96, H)], c("8890a0"))
    s.poly([(x + 48, y + 1), (x + 62, y + 1), (164, H), (108, H)], c("a8b0bc"))
    for bx, by in ((34, HOR + 26), (196, HOR + 28)):  # warning barriers
        s.box(bx - 17, by - 11, 35, 10, k)
        s.box(bx - 16, by - 10, 33, 8, yel)
        for i in range(0, 32, 8):
            s.poly(
                [(bx - 16 + i, by - 3), (bx - 12 + i, by - 10), (bx - 8 + i, by - 10), (bx - 12 + i, by - 3)],
                k,
            )
        s.box(bx - 13, by - 1, 4, 7, k)
        s.box(bx + 10, by - 1, 4, 7, k)
    for gx, gy in ((12, 148), (56, 152), (212, 152), (178, 154)):
        s.tuft(gx, gy, c("5c7c3c", LEAF), c("90b054", LEAF))
    s.speckle(50, [c("bcd084", GROUND), c("76884c", GROUND)])


def ruins(s):
    c = s.c
    for x, y, _r in (
        (40, 60, 1),
        (92, 40, 1),
        (70, 84, 1),
        (150, 34, 1),
        (176, 72, 1),
        (120, 66, 1),
        (200, 50, 1),
    ):
        s.box(x, y - 3, 1, 7, c("fff4ff", GLOW))
        s.box(x - 3, y, 7, 1, c("fff4ff", GLOW))
    s.ridge(HOR - 4, 24, 26, c("8c7cb8"), c("a898d0"))
    k, d, m, hi, w = c("3a3458"), c("8880a8"), c("b4aed0"), c("dcd8ec"), c("ffffff")
    s.oval(W // 2, HOR - 34, 33, 33, c("7c5cc8", GLOW))
    s.oval(W // 2, HOR - 34, 29, 29, c("b48cf0", GLOW))
    s.oval(W // 2, HOR - 34, 22, 22, c("e4ccff", GLOW))
    s.oval(W // 2, HOR - 34, 12, 12, c("fff8ff", GLOW))
    s.ground(HOR, c("cfc8e0"), c("b8b0d0"), c("a098c0"))
    for y in (HOR + 6, HOR + 14, HOR + 25):  # tiles
        s.box(0, y, W, 1, d)
    for i in range(-9, 10):
        s.d.line([(W // 2 + i * 14, HOR), (W // 2 + i * 34, H)], fill=d)
    for x, h, broken in ((30, 92, 0), (62, 70, 0), (172, 58, 1), (204, 92, 0)):  # columns
        cw, y = 9 + h // 18, HOR + h // 9
        top = y - h
        s.box(x - cw - 1, top, 2 * cw + 3, h, k)
        s.box(x - cw, top, 2 * cw + 1, h, m)
        s.box(x - cw + 2, top, 4, h, w)
        s.box(x - cw + 6, top, 3, h, hi)
        s.box(x + cw - 4, top, 5, h, d)
        for fx in range(x - cw + 5, x + cw - 3, 5):
            s.box(fx, top, 1, h, d)
        s.box(x - cw - 5, y - 6, 2 * cw + 11, 8, k)
        s.box(x - cw - 4, y - 5, 2 * cw + 9, 6, hi)
        s.box(x - cw - 4, y - 1, 2 * cw + 9, 2, d)
        if broken:
            s.poly(
                [
                    (x - cw - 2, top - 1),
                    (x + cw + 3, top - 1),
                    (x + cw + 3, top + 14),
                    (x + 3, top + 4),
                    (x - 2, top + 10),
                    (x - cw - 2, top + 2),
                ],
                c("b48cf0", GLOW) if abs(x - W // 2) < 33 else SKY,
            )
            s.box(x + cw + 10, y - 3, 16, 9, k)
            s.box(x + cw + 11, y - 2, 14, 7, m)
            s.box(x + cw + 11, y - 2, 14, 2, w)
        else:
            s.box(x - cw - 5, top - 7, 2 * cw + 11, 8, k)
            s.box(x - cw - 4, top - 6, 2 * cw + 9, 6, hi)
            s.box(x - cw - 4, top - 6, 2 * cw + 9, 2, w)
    s.d.ellipse([W // 2 - 52, HOR + 14, W // 2 + 52, HOR + 36], outline=c("8c5cd8", GLOW), width=2)
    s.d.ellipse([W // 2 - 40, HOR + 17, W // 2 + 40, HOR + 33], outline=c("c49cf8", GLOW), width=1)


def main(out, preview=None):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    sheet = Image.new("RGB", (3 * (2 * W + 8), 3 * (2 * H + 8)))
    for i, draw in enumerate((route, beach, forest, volcano, cave, ice, ghost, power, ruins)):
        s = Scene(i + 1)
        draw(s)
        data = s.im.tobytes()
        assert len(s.pal) < SKY and max(b for b in data if b != SKY) < len(s.pal)
        with open(out / f"bg{i}.bin", "wb") as f:
            f.write(b"TPBG" + struct.pack("<3B", OW, OH, len(s.pal)))
            for (r, g, b), cls in s.pal:
                f.write(struct.pack("<HB", (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3), cls))
            f.write(data)
        rgb = Image.new("RGB", (OW, OH))
        rgb.putdata(
            [
                s.pal[v][0] if v != SKY else (0x8F + y // OW // 2, 0xC8 + y // OW // 3, 0xEA)
                for y, v in enumerate(data)
            ]
        )
        sheet.paste(
            rgb.resize((2 * W, 2 * H), Image.NEAREST), ((i % 3) * (2 * W + 8), (i // 3) * (2 * H + 8))
        )
        print(f"bg{i} {NAMES[i]}: {len(s.pal)} colours")
    if preview:
        sheet.save(preview)


if __name__ == "__main__":
    main(*sys.argv[1:3])
