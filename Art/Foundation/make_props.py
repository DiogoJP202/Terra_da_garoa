"""Desenha T_Props_D: a textura dos móveis provisórios. Uso: python make_props.py [pasta]

PARTS diz onde está cada parte, em pixels, e o Foundation_Props.blend usa os mesmos retângulos."""
import os
import random
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
PARTS = {"front": (0, 0, 96, 64), "panel": (96, 0, 160, 128), "metal_top": (160, 0, 224, 64), "inside": (224, 0, 256, 32), "steel": (224, 32, 256, 64),
         "folders": (160, 64, 256, 128), "handle": (0, 64, 48, 80), "brass": (48, 64, 80, 96), "lock": (0, 80, 48, 112), "edge": (48, 96, 80, 112)}
STEEL, INK, PAPER = (98, 110, 98), (22, 24, 24), (206, 192, 160)


def shade(color, k):
    return tuple(max(0, min(255, int(c * k))) for c in color)


def noise(im, name, seed, amount):
    r, px, box = random.Random(seed), im.load(), PARTS[name]
    for y in range(box[1], box[3]):
        for x in range(box[0], box[2]):
            k = 1 + (r.random() - .5) * amount
            px[x, y] = shade(px[x, y], k)


def fill(im, d, name, color, amount=.1, seed=5):
    x0, y0, x1, y1 = PARTS[name]
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=color)
    noise(im, name, seed, amount)
    return x0, y0, x1 - 1, y1 - 1


def rust(d, box, seed, count):
    """Ferrugem que desce das bordas."""
    r = random.Random(seed)
    for _ in range(count):
        x, y, n = r.randrange(box[0], box[2]), r.randrange(box[1], box[3]), r.randrange(2, 9)
        d.line([(x, y), (x, min(box[3], y + n))], fill=r.choice(((104, 74, 50), (84, 62, 46), (120, 88, 60))))


def main(out):
    im = Image.new("RGB", (256, 256), (90, 92, 88)); d = ImageDraw.Draw(im); d.fontmode = "1"
    # Frente de gaveta: chapa com friso, porta-etiqueta e puxador rebaixado.
    x0, y0, x1, y1 = fill(im, d, "front", STEEL)
    d.rectangle([x0, y0, x1, y1], outline=shade(STEEL, .45))
    d.line([(x0 + 1, y1 - 1), (x0 + 1, y0 + 1), (x1 - 1, y0 + 1)], fill=shade(STEEL, 1.4)); d.line([(x0 + 1, y1 - 1), (x1 - 1, y1 - 1), (x1 - 1, y0 + 1)], fill=shade(STEEL, .65))
    d.rectangle([x0 + 6, y0 + 6, x1 - 6, y1 - 6], outline=shade(STEEL, .78)); d.line([(x0 + 7, y1 - 6), (x1 - 6, y1 - 6), (x1 - 6, y0 + 7)], fill=shade(STEEL, 1.22))
    d.rectangle([x0 + 33, y0 + 12, x0 + 62, y0 + 26], fill=shade(PAPER, .95), outline=shade(STEEL, .5)); d.line([(x0 + 33, y0 + 27), (x0 + 62, y0 + 27)], fill=shade(STEEL, 1.4))
    for i, n in enumerate((20, 14)):
        d.line([(x0 + 37, y0 + 17 + i * 4), (x0 + 37 + n, y0 + 17 + i * 4)], fill=(96, 86, 72))
    rust(d, (x0 + 3, y1 - 9, x1 - 3, y1 - 2), 3, 16)
    x0, y0, x1, y1 = fill(im, d, "panel", shade(STEEL, .92), .09, 7)
    d.line([(x0, y0), (x0, y1)], fill=shade(STEEL, 1.35)); d.line([(x1, y0), (x1, y1)], fill=shade(STEEL, .55))
    for i in range(5):  # Riscos de anos encostando em outros móveis.
        d.line([(x0 + 8 + i * 9, y0 + 30 + i * 13), (x0 + 15 + i * 9, y0 + 28 + i * 13)], fill=shade(STEEL, 1.25 if i % 2 else .7))
    rust(d, (x0 + 1, y1 - 22, x1 - 1, y1 - 3), 9, 40)
    x0, y0, x1, y1 = fill(im, d, "metal_top", shade(STEEL, 1.05), .1, 8)
    d.rectangle([x0, y0, x1, y1], outline=shade(STEEL, .6)); d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], outline=shade(STEEL, 1.3))
    d.ellipse([x0 + 34, y0 + 14, x0 + 50, y0 + 30], outline=shade(STEEL, .78))  # Marca de copo.
    fill(im, d, "inside", (46, 50, 46), .2, 9); fill(im, d, "edge", shade(STEEL, .8), .1, 10)
    x0, y0, x1, y1 = fill(im, d, "steel", (152, 152, 144), .1, 11); d.line([(x0, y0 + 9), (x1, y0 + 9)], fill=(214, 212, 200)); d.line([(x0, y1 - 5), (x1, y1 - 5)], fill=(88, 88, 84))
    # Pastas suspensas, vistas de cima: a da frente fica à direita.
    x0, y0, x1, y1 = fill(im, d, "folders", (150, 124, 84), .12, 12); r = random.Random(13)
    for i, x in enumerate(range(x0, x1, 6)):
        k = r.uniform(.72, 1.12); d.rectangle([x, y0, x + 3, y1], fill=shade((164, 136, 92), k)); d.line([(x + 4, y0), (x + 4, y1)], fill=(52, 42, 32)); d.line([(x + 5, y0), (x + 5, y1)], fill=(78, 62, 44))
        t = y0 + 5 + (i * 17) % 44; d.rectangle([x, t, x + 3, t + 12], fill=shade(PAPER, r.uniform(.9, 1.1)))
    noise(im, "folders", 14, .12)
    x0, y0, x1, y1 = fill(im, d, "handle", (150, 150, 142), .08, 15); d.line([(x0, y0 + 4), (x1, y0 + 4)], fill=(212, 210, 198)); d.line([(x0, y1 - 3), (x1, y1 - 3)], fill=(84, 84, 80))
    x0, y0, x1, y1 = fill(im, d, "brass", (176, 136, 66), .14, 16); d.line([(x0, y0 + 6), (x1, y0 + 6)], fill=(226, 190, 112)); d.line([(x0, y1 - 5), (x1, y1 - 5)], fill=(104, 78, 38))
    x0, y0, x1, y1 = fill(im, d, "lock", (182, 142, 70), .12, 17); d.rectangle([x0, y0, x1, y1], outline=(104, 78, 38)); d.rectangle([x0 + 4, y0 + 8, x1 - 4, y0 + 23], fill=INK)
    for i in range(4):  # As quatro rodas.
        d.rectangle([x0 + 6 + i * 9, y0 + 9, x0 + 13 + i * 9, y0 + 22], fill=PAPER); d.line([(x0 + 6 + i * 9, y0 + 9), (x0 + 13 + i * 9, y0 + 9)], fill=(120, 108, 88)); d.rectangle([x0 + 9 + i * 9, y0 + 13, x0 + 10 + i * 9, y0 + 18], fill=INK)
    im.save(os.path.join(out, "T_Props_D.png"))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else HERE)
