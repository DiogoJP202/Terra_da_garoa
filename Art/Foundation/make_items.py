"""Desenha T_Items_D: a textura de todos os itens provisórios. Uso: python make_items.py [pasta]

Um arquivo só para todos: o que cabe em uma textura custa um material. ITEMS diz onde está cada
parte, em pixels, e o Foundation_Items.blend usa os mesmos retângulos."""
import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ITEMS = {"photo": (0, 0, 96, 64), "back": (96, 0, 192, 64), "tape": (192, 0, 208, 64), "steel": (208, 0, 240, 32), "rust": (208, 32, 240, 64),
         "tag": (0, 64, 48, 88), "tag_old": (48, 64, 96, 88), "gauze": (96, 64, 160, 104), "gauze_side": (160, 64, 192, 104), "gauze_top": (192, 64, 256, 84),
         "grip": (0, 88, 64, 120), "ring": (64, 88, 96, 120), "lens": (0, 120, 32, 152), "dark": (32, 120, 64, 152),
         "radio": (96, 104, 192, 168), "radio_side": (192, 104, 224, 168), "radio_back": (0, 152, 96, 216), "radio_top": (96, 168, 192, 184), "knob": (224, 104, 256, 136)}
TEAR = [(0, .50), (.16, .545), (.3, .465), (.45, .53), (.6, .455), (.78, .54), (1, .49)]  # Altura, de cima para baixo, e onde o rasgo passa.
CODE = "3816"  # Provisório. O cadeado da gaveta usa o mesmo número.
STROKES = {  # Algarismos à mão, em uma caixa de 8 x 11.
    "1": [[(2, 2), (4, 0), (4, 10)], [(2, 10), (7, 10)]],
    "3": [[(1, 1), (4, 0), (7, 2), (4, 5), (7, 7), (5, 10), (1, 9)]],
    "6": [[(6, 0), (2, 4), (1, 8), (4, 10), (7, 8), (5, 5), (2, 6)]],
    "8": [[(4, 5), (1, 3), (3, 0), (6, 1), (6, 3), (2, 7), (2, 9), (5, 10), (7, 8), (4, 5)]]}


def font(size=16):
    return ImageFont.truetype(os.path.join(HERE, "..", "Fonts", "VT323", "VT323-Regular.ttf"), size)


def noise(im, box, seed, amount):
    r, px = random.Random(seed), im.load()
    for y in range(box[1], box[3]):
        for x in range(box[0], box[2]):
            k = 1 + (r.random() - .5) * amount
            px[x, y] = tuple(max(0, min(255, int(c * k))) for c in px[x, y])


def photo(im, d):
    """Fachada de um prédio à noite, em preto e branco amarelado. Uma janela acesa."""
    x0, y0, x1, y1 = ITEMS["photo"]
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=(196, 184, 156))
    a, b, c, e = x0 + 4, y0 + 4, x1 - 5, y1 - 5
    d.rectangle([a, b, c, e], fill=(58, 54, 46))
    d.rectangle([a + 14, b + 3, c - 12, e - 8], fill=(98, 92, 78))
    d.rectangle([a + 12, b + 2, c - 10, b + 5], fill=(122, 114, 96))
    for row in range(3):
        for col in range(6):
            x, y = a + 19 + col * 9, b + 10 + row * 11
            lit = (row, col) == (1, 4)
            d.rectangle([x, y, x + 4, y + 6], fill=(214, 200, 160) if lit else (44, 41, 36))
            d.line([(x, y + 7), (x + 4, y + 7)], fill=(128, 120, 102))
    d.rectangle([a + 41, e - 17, a + 48, e - 8], fill=(26, 24, 21))
    d.rectangle([a, e - 7, c, e], fill=(74, 69, 58))
    for x in range(a + 3, c, 13):
        d.line([(x, e - 3), (x + 6, e - 3)], fill=(112, 105, 88))
    d.rectangle([a + 6, b + 14, a + 7, e - 7], fill=(30, 28, 24))  # Poste.
    d.rectangle([a + 5, b + 12, a + 10, b + 13], fill=(30, 28, 24))
    d.rectangle([a + 9, b + 14, a + 10, b + 15], fill=(230, 218, 180))
    noise(im, ITEMS["photo"], 1, .16)


def back(im, d):
    """Verso da foto. Os algarismos ficam em cima do rasgo: cada metade só tem meio número."""
    x0, y0, x1, y1 = ITEMS["back"]
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=(206, 194, 164))
    r = random.Random(4)
    for cx, cy, size in ((18, 46, 13), (80, 12, 9)):
        for a in range(0, 360, 6):
            d.point((x0 + cx + size * math.cos(math.radians(a)) + r.random(), y0 + cy + size * .8 * math.sin(math.radians(a))), fill=(176, 158, 122))
    noise(im, ITEMS["back"], 2, .07)
    width = x1 - x0
    for i, digit in enumerate(CODE):  # O verso é visto espelhado: o rasgo passa em 1 - x.
        v = (i + .5) / len(CODE)
        k = next(j for j in range(1, len(TEAR)) if TEAR[j][0] >= v)
        (v0, u0), (v1, u1) = TEAR[k - 1], TEAR[k]
        u = 1 - (u0 + (u1 - u0) * (v - v0) / (v1 - v0))
        ox, oy = round(x0 + u * width) - 4, y0 + 3 + i * 15
        for line in STROKES[digit]:
            d.line([(ox + x, oy + y) for x, y in line], fill=(44, 52, 78), width=2)


def main(out):
    im = Image.new("RGB", (256, 256), (90, 88, 82)); d = ImageDraw.Draw(im); d.fontmode = "1"
    photo(im, d); back(im, d)
    fill = lambda name, color, amount=.12, seed=5: (d.rectangle([ITEMS[name][0], ITEMS[name][1], ITEMS[name][2] - 1, ITEMS[name][3] - 1], fill=color), noise(im, ITEMS[name], seed, amount))
    fill("tape", (204, 186, 122), .08); fill("steel", (150, 148, 138)); fill("rust", (112, 78, 52), .5); fill("dark", (36, 36, 36))
    for name in ("steel", "rust"):  # Brilho no meio, para o metal não parecer plástico.
        x0, y0, x1, y1 = ITEMS[name]
        d.line([(x0, y0 + 10), (x1 - 1, y0 + 10)], fill=(206, 203, 190) if name == "steel" else (158, 116, 80))
        d.line([(x0, y1 - 6), (x1 - 1, y1 - 6)], fill=(88, 86, 80) if name == "steel" else (64, 44, 32))
    fill("tag", (64, 96, 78), .1); fill("tag_old", (150, 128, 92), .2)
    x0, y0, x1, y1 = ITEMS["tag"]
    d.rectangle([x0 + 1, y0 + 1, x1 - 2, y1 - 2], outline=(140, 170, 140)); d.text((x0 + 12, y0 + 4), "ARQ", font=font(), fill=(224, 220, 196))
    x0, y0, x1, y1 = ITEMS["tag_old"]
    for i in range(9):
        d.line([(x0 + 8 + i * 4, y0 + 9 + i % 3), (x0 + 11 + i * 4, y0 + 13 - i % 2)], fill=(112, 92, 62))
    for name in ("gauze", "gauze_side", "gauze_top"):
        fill(name, (222, 216, 198), .06); x0, y0, x1, y1 = ITEMS[name]
        d.rectangle([x0, y1 - 9, x1 - 1, y1 - 5], fill=(58, 104, 84))
    x0, y0, x1, y1 = ITEMS["gauze"]
    d.text((x0 + 16, y0 + 4), "GAZE", font=font(), fill=(40, 70, 58)); d.text((x0 + 11, y0 + 15), "10 cm x 4", font=font(), fill=(120, 60, 52))
    x0, y0, x1, y1 = ITEMS["grip"]
    for x in range(x0, x1):  # Punho canelado.
        d.line([(x, y0), (x, y1 - 1)], fill=(46, 66, 58) if x % 4 < 2 else (74, 100, 88))
    noise(im, ITEMS["grip"], 6, .12); fill("ring", (168, 164, 150)); x0, y0, x1, y1 = ITEMS["ring"]
    for y in range(y0, y1, 6):
        d.line([(x0, y), (x1 - 1, y)], fill=(112, 110, 100))
    x0, y0, x1, y1 = ITEMS["lens"]
    for size, color in ((15, (120, 118, 104)), (13, (206, 200, 168)), (9, (238, 232, 198)), (4, (255, 252, 232))):
        d.ellipse([x0 + 16 - size, y0 + 16 - size, x0 + 15 + size, y0 + 15 + size], fill=color)
    x0, y0, x1, y1 = ITEMS["knob"]
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=(48, 44, 40)); d.ellipse([x0 + 1, y0 + 1, x1 - 2, y1 - 2], fill=(76, 70, 62)); d.line([(x0 + 16, y0 + 16), (x0 + 16, y0 + 3)], fill=(220, 210, 180), width=2)
    for name in ("radio", "radio_side", "radio_back", "radio_top"):
        fill(name, (112, 62, 44), .14)
    x0, y0, x1, y1 = ITEMS["radio"]
    d.rectangle([x0 + 2, y0 + 2, x1 - 3, y1 - 3], outline=(170, 150, 112)); d.rectangle([x0 + 5, y0 + 6, x0 + 53, y1 - 7], fill=(44, 38, 33))
    for y in range(y0 + 8, y1 - 8, 4):
        for x in range(x0 + 7, x0 + 52, 4):
            d.rectangle([x, y, x + 1, y + 1], fill=(128, 116, 92))
    d.rectangle([x0 + 58, y0 + 8, x1 - 7, y0 + 24], fill=(214, 204, 168))
    for i in range(7):
        d.line([(x0 + 61 + i * 4, y0 + 11), (x0 + 61 + i * 4, y0 + (17 if i % 3 == 0 else 14))], fill=(60, 52, 44))
    d.line([(x0 + 75, y0 + 9), (x0 + 75, y0 + 23)], fill=(176, 52, 42))
    x0, y0, x1, y1 = ITEMS["radio_back"]
    d.rectangle([x0 + 24, y0 + 26, x1 - 25, y1 - 9], outline=(70, 36, 26)); d.rectangle([x0 + 44, y0 + 28, x0 + 51, y0 + 30], fill=(70, 36, 26)); d.text((x0 + 31, y0 + 36), "4 x AA", font=font(), fill=(196, 176, 140))
    for x in range(x0 + 14, x1 - 14, 6):
        d.line([(x, y0 + 8), (x + 3, y0 + 8)], fill=(56, 30, 22))
    im.save(os.path.join(out, "T_Items_D.png"))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else HERE)
