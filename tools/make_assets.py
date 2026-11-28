#!/usr/bin/env python3
"""Genera ICON0.PNG (256x256) y PIC1.PNG (1920x1080) para el PKG."""
import os
import random
from PIL import Image, ImageDraw, ImageFont

FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "pkg")
LAMPS = [(255, 59, 59), (255, 204, 51), (59, 255, 102),
         (51, 213, 255), (180, 85, 255), (255, 102, 200)]


def font(size):
    try:
        return ImageFont.truetype(FONT, size)
    except OSError:
        return ImageFont.load_default()


def stars(draw, w, h, n, seed):
    rnd = random.Random(seed)
    for _ in range(n):
        x, y = rnd.randrange(w), rnd.randrange(h)
        c = (196, 220, 255) if rnd.random() < 0.3 else (78, 113, 158)
        r = 2 if rnd.random() < 0.15 else 1
        draw.ellipse((x, y, x + r, y + r), fill=c)


def ufo(draw, cx, cy, scale=1.0):
    def box(x0, y0, x1, y1):
        return (int(cx + x0 * scale), int(cy + y0 * scale),
                int(cx + x1 * scale), int(cy + y1 * scale))
    draw.ellipse(box(-120, -20, 120, 20), fill=(147, 170, 194))
    draw.ellipse(box(-118, 5, 118, 28), fill=(60, 82, 107))
    draw.ellipse(box(-62, -62, 62, -18), fill=(105, 221, 247))
    draw.ellipse(box(-36, -58, -8, -44), fill=(212, 250, 255))
    for i, color in enumerate(LAMPS):
        x = cx + int((i - 2.5) * 44 * scale)
        y = cy + int(8 * scale)
        r = max(2, int(7 * scale))
        draw.ellipse((x - r, y - r, x + r, y + r), fill=color)


def make_icon():
    im = Image.new("RGB", (256, 256), (3, 8, 22))
    d = ImageDraw.Draw(im)
    stars(d, 256, 256, 70, 1)
    ufo(d, 128, 120, 0.78)
    d.text((128, 218), "UFO TEST", font=font(27), fill=(255, 255, 255), anchor="mm")
    im.save(os.path.join(OUT, "ICON0.PNG"))


def make_pic1():
    w, h = 1920, 1080
    im = Image.new("RGB", (w, h), (3, 8, 22))
    d = ImageDraw.Draw(im)
    stars(d, w, h, 500, 2)
    ufo(d, w // 2, 660, 3.0)
    d.text((w // 2, 180), "UFO TEST", font=font(110), fill=(255, 255, 255), anchor="mm")
    d.text((w // 2, 310), "THE FIX OF THE DEAD PIXELS", font=font(52),
           fill=(105, 221, 247), anchor="mm")
    d.text((w // 2, 950), "L1 / R1 : CAMBIAR PAGINA   |   SELECT + START : SALIR",
           font=font(34), fill=(208, 230, 255), anchor="mm")
    im.save(os.path.join(OUT, "PIC1.PNG"))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    make_icon()
    make_pic1()
    print("Assets generados en", OUT)
