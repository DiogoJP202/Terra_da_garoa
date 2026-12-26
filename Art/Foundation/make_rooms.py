"""Desenha paredes, pisos, portas, placas e móveis do prédio de teste. Uso: python make_rooms.py [pasta]

A escala é de 64 px por metro. PARTS e DOORS dizem onde está cada parte, em pixels, e o Foundation_Rooms.blend usa
os mesmos retângulos. As placas usam a VT323, a fonte dos menus."""
import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = os.path.join(HERE, "..", "Fonts", "VT323", "VT323-Regular.ttf")
PARTS = {
    "wood_front": (0, 0, 64, 64), "wood_top": (64, 0, 128, 64), "formica": (128, 0, 176, 48), "box": (176, 0, 224, 48), "box_top": (224, 0, 256, 32), "wood": (224, 32, 256, 48),
    "binders": (0, 64, 96, 92), "papers": (0, 92, 96, 120), "rail": (0, 120, 96, 128), "steel": (96, 64, 128, 128), "tarp": (128, 48, 224, 128), "tarp_side": (224, 48, 256, 128),
    "fridge": (0, 128, 40, 232), "fridge_side": (40, 128, 72, 232), "sink": (72, 128, 200, 160), "laminate": (72, 160, 136, 208), "slats": (136, 160, 232, 184), "fountain_top": (200, 128, 232, 160),
    "tv": (72, 208, 120, 248), "clock": (120, 208, 152, 256), "clock_side": (152, 208, 168, 256), "fountain": (168, 192, 200, 256), "bin": (200, 192, 256, 256), "tube": (232, 128, 256, 136),
    "lamp": (232, 136, 256, 152), "board": (0, 232, 72, 256), "locker": (136, 184, 168, 208), "dark": (232, 152, 256, 184), "chrome": (104, 248, 120, 256), "pipe": (72, 248, 104, 256)}
DOORS = {"leaf": (0, 0, 64, 128), "trim": (64, 0, 80, 128), "edge": (80, 0, 88, 128), "window": (96, 0, 192, 88), "iron": (96, 96, 128, 128), "handle": (128, 96, 160, 112), "sill": (128, 112, 192, 128)}
SIGNS = ("RECEPÇÃO", "ESCRITÓRIO", "ARQUIVO", "CORREDOR", "COPA", "DEPÓSITO", "SAÍDA", "RUA")
INK, PAPER, STEEL, WOOD = (22, 24, 24), (206, 192, 160), (104, 112, 106), (104, 72, 46)


def shade(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c)


def mix(a, b, k):
    return tuple(int(x + (y - x) * k) for x, y in zip(a, b))


def clouds(w, h, cell, seed):
    """Manchas suaves de 0 a 1, que emendam nas bordas."""
    r = random.Random(seed); gw, gh = w // cell, h // cell; g = [[r.random() for _ in range(gw)] for _ in range(gh)]
    smooth = lambda t: t * t * (3 - 2 * t)
    def at(x, y):
        fx, fy = x / cell, y / cell; x0, y0 = int(fx), int(fy); u, v = smooth(fx - x0), smooth(fy - y0)
        a, b, c, d = g[y0 % gh][x0 % gw], g[y0 % gh][(x0 + 1) % gw], g[(y0 + 1) % gh][x0 % gw], g[(y0 + 1) % gh][(x0 + 1) % gw]
        return (a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v
    return at


def grain(im, box, seed, amount):
    r, px = random.Random(seed), im.load()
    for y in range(box[1], box[3]):
        for x in range(box[0], box[2]):
            px[x, y] = shade(px[x, y], 1 + (r.random() - .5) * amount)


def crack(d, x, y, n, seed, color, down=1):
    r = random.Random(seed)
    for _ in range(n):
        nx, ny = x + r.randint(-2, 2), y + r.randint(1, 3) * down; d.line([(x, y), (nx, ny)], fill=color); x, y = nx, ny


def wall_office():
    """Quatro metros. Tinta a óleo verde até 1,25 m e cal amarelada em cima, com infiltração."""
    im = Image.new("RGB", (256, 256)); px = im.load(); big, small, damp = clouds(256, 256, 64, 1), clouds(256, 256, 16, 2), clouds(256, 256, 32, 3); r = random.Random(4)
    for y in range(256):
        h = (255 - y) / 64
        for x in range(256):
            k = .84 + .2 * big(x, y) + .1 * small(x, y)
            if h < .12: c = (54, 42, 33)
            elif h < 1.25: c = mix((86, 102, 86), (58, 62, 50), max(0, .9 - h * 1.1) * damp(x, y))
            elif h < 1.3: c = (44, 50, 42)
            else: c = mix((164, 154, 126), (112, 92, 62), max(0, damp(x, y) - .55) * 1.5)
            px[x, y] = shade(c, k + (r.random() - .5) * .07)
    d = ImageDraw.Draw(im)
    d.line([(0, 247), (255, 247)], fill=(84, 66, 50))
    for x0, w, n in ((22, 10, 46), (150, 6, 60), (214, 14, 34)):  # Água que desceu do teto.
        for i in range(w):
            for y in range(82, 82 + n - abs(i - w // 2) * 4 + r.randint(0, 6)): px[x0 + i, y] = mix(px[x0 + i, y], (92, 72, 46), .38)
    for x0, y0, w, h in ((60, 196, 13, 8), (182, 214, 18, 10), (110, 150, 9, 6), (236, 188, 10, 14)):  # Tinta que soltou.
        for y in range(y0, y0 + h):
            for x in range(x0 + r.randint(0, 3), x0 + w - r.randint(0, 3)): px[x % 256, y] = shade((150, 140, 122), .85 + r.random() * .2)
            px[(x0 + 1) % 256, y] = (46, 52, 44)
    for i, (x, y) in enumerate(((48, 100), (196, 92), (128, 176))): crack(d, x, y, 14, 40 + i, (70, 62, 48))
    for i in range(18):  # Riscos de cadeira e de ombro.
        x, y = r.randrange(256), 255 - int(64 * r.uniform(.6, 1.15)); d.line([(x, y), (x + r.randint(4, 14), y + r.randint(-1, 1))], fill=(66, 78, 66))
    return im


def wall_tile():
    """Dois metros de azulejo até 1,75 m, com uma faixa decorada, e cal em cima."""
    im = Image.new("RGB", (128, 256)); px = im.load(); big, small = clouds(128, 256, 32, 11), clouds(128, 256, 16, 12); r = random.Random(13); tone = {}
    for y in range(256):
        for x in range(128):
            up = 255 - y; row, col = up // 16, x // 16
            if up < 112:
                t = tone.setdefault((row, col), r.uniform(.9, 1.06)); edge = up % 16 == 15 or x % 16 == 15
                c = (88, 90, 78) if edge else (166, 176, 160)
                if not edge and (up % 16 == 14 or x % 16 == 0): c = (190, 198, 180)
                if row == 6 and not edge:  # A faixa.
                    a, b = abs(x % 16 - 7), abs(up % 16 - 7); c = (62, 84, 108) if 4 <= a + b <= 6 else (150, 108, 62) if a + b < 2 else c
                k = t * (.84 + .2 * big(x, y)) - max(0, .22 - up / 200)
            else:
                c = mix((158, 150, 124), (104, 100, 70), max(0, small(x, y) - .6) * 1.6); k = .82 + .24 * big(x, y)
            px[x, y] = shade(c, k + (r.random() - .5) * .05)
    d = ImageDraw.Draw(im)
    for col, row in ((2, 1), (6, 3)):  # Azulejos que caíram.
        d.rectangle([col * 16, 256 - (row + 1) * 16, col * 16 + 14, 255 - row * 16], fill=(108, 102, 90)); grain(im, (col * 16, 256 - (row + 1) * 16, col * 16 + 15, 256 - row * 16), col, .35)
    crack(d, 70, 176, 16, 5, (96, 100, 88)); crack(d, 20, 214, 9, 6, (96, 100, 88))
    return im


def floor_taco():
    """Dois metros de taco: quadrados de quatro ripas, em sentidos alternados."""
    im = Image.new("RGB", (128, 128)); px = im.load(); big = clouds(128, 128, 32, 21); r = random.Random(22); tone = {}
    for y in range(128):
        for x in range(128):
            cx, cy = x // 16, y // 16; across = (cx + cy) % 2; n, along = ((y % 16) // 4, x % 16) if across else ((x % 16) // 4, y % 16)
            t = tone.setdefault((cx, cy, n), (r.uniform(.72, 1.12), r.random() < .02)); line = (y % 4 == 3) if across else (x % 4 == 3)
            c = (40, 30, 24) if t[1] else (52, 35, 24) if line or along == 15 else (112, 76, 47)
            px[x, y] = shade(c, t[0] * (.74 + .4 * big(x, y)) + (r.random() - .5) * .1)
    return im


def floor_granilite():
    """Dois metros de granilite: placas de 1 m com junta de latão e pedrinhas."""
    im = Image.new("RGB", (128, 128)); px = im.load(); big, small = clouds(128, 128, 32, 31), clouds(128, 128, 16, 32); r = random.Random(33)
    for y in range(128):
        for x in range(128):
            chip = r.random(); c = (112, 108, 98)
            if chip < .10: c = (62, 58, 54)
            elif chip < .18: c = (158, 152, 138)
            elif chip < .21: c = (120, 70, 54)
            k = .72 + .34 * big(x, y) + .1 * small(x, y)
            if x % 64 == 0 or y % 64 == 0: c, k = (74, 60, 38), 1
            px[x, y] = shade(c, k)
    crack(ImageDraw.Draw(im), 84, 70, 18, 34, (58, 54, 48))
    return im


def floor_caquinho():
    """Dois metros de caquinho: cacos de cerâmica vermelha, com alguns amarelos e pretos."""
    im = Image.new("RGB", (128, 128)); px = im.load(); r = random.Random(41); big = clouds(128, 128, 32, 42); seeds = []
    for gy in range(11):
        for gx in range(11):
            color = r.choices(((136, 54, 40), (118, 44, 34), (178, 138, 62), (42, 38, 38)), (46, 34, 13, 9))[0]
            seeds.append(((gx + r.uniform(.1, .9)) * 128 / 11, (gy + r.uniform(.1, .9)) * 128 / 11, shade(color, r.uniform(.86, 1.12))))
    for y in range(128):
        for x in range(128):
            near = sorted((math.hypot(min(abs(x - sx), 128 - abs(x - sx)), min(abs(y - sy), 128 - abs(y - sy))), c) for sx, sy, c in seeds)[:2]
            c = (126, 116, 100) if near[1][0] - near[0][0] < 1.5 else near[0][1]
            px[x, y] = shade(c, .72 + .36 * big(x, y) + (r.random() - .5) * .08)
    return im


def fill(im, d, parts, name, color, amount=.1, seed=5):
    x0, y0, x1, y1 = parts[name]; d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=color); grain(im, parts[name], seed, amount); return x0, y0, x1 - 1, y1 - 1


def bevel(d, box, color, inset=0):
    x0, y0, x1, y1 = box[0] + inset, box[1] + inset, box[2] - inset, box[3] - inset
    d.line([(x0, y1), (x0, y0), (x1, y0)], fill=shade(color, 1.35)); d.line([(x0, y1), (x1, y1), (x1, y0)], fill=shade(color, .5))


def planks(im, d, box, color, seed, vertical=True, step=8):
    """Veios de madeira."""
    r = random.Random(seed); x0, y0, x1, y1 = box
    for i in range(x0 if vertical else y0, (x1 if vertical else y1) + 1):
        k = r.uniform(.86, 1.1) * (.6 if (i - (x0 if vertical else y0)) % step == step - 1 else 1)
        d.line([(i, y0), (i, y1)] if vertical else [(x0, i), (x1, i)], fill=shade(color, k))


def doors():
    im = Image.new("RGB", (256, 128), (60, 58, 54)); d = ImageDraw.Draw(im); r = random.Random(51)
    x0, y0, x1, y1 = DOORS["leaf"]; x1 -= 1; y1 -= 1; planks(im, d, (x0, y0, x1, y1), (110, 74, 46), 52, True, 64); grain(im, DOORS["leaf"], 53, .12); bevel(d, (x0, y0, x1, y1), WOOD)
    d.rectangle([x0 + 10, y0 + 9, x1 - 10, y0 + 56], fill=(44, 30, 20)); glass = (x0 + 12, y0 + 11, x1 - 12, y0 + 54); d.rectangle(glass, fill=(96, 110, 100)); px = im.load(); fog = clouds(128, 128, 16, 54)
    for y in range(glass[1], glass[3] + 1):  # Vidro fosco com arame.
        for x in range(glass[0], glass[2] + 1):
            wire = (x + y) % 8 == 0 or (x - y) % 8 == 0; px[x, y] = shade((66, 78, 72) if wire else (98, 114, 104), .7 + .5 * fog(x, y))
    for top, bottom in ((y0 + 66, y0 + 110),): d.rectangle([x0 + 10, top, x1 - 10, bottom], outline=(48, 32, 22)); bevel(d, (x0 + 11, top + 1, x1 - 11, bottom - 1), WOOD); bevel(d, (x0 + 15, top + 5, x1 - 15, bottom - 5), shade(WOOD, 1.1))
    d.rectangle([x0 + 1, y1 - 12, x1 - 1, y1 - 1], fill=(108, 104, 92)); grain(im, (x0 + 1, y1 - 12, x1, y1), 55, .25); d.line([(x0 + 1, y1 - 12), (x1 - 1, y1 - 12)], fill=(150, 146, 130))  # Chapa contra chutes.
    for _ in range(9): x = r.randrange(x0 + 4, x1 - 8); y = r.randrange(y1 - 11, y1 - 2); d.line([(x, y), (x + r.randint(2, 7), y)], fill=(70, 66, 58))
    d.rectangle([x1 - 8, y0 + 58, x1 - 3, y0 + 72], fill=(158, 128, 70), outline=(82, 62, 34)); d.rectangle([x1 - 6, y0 + 67, x1 - 5, y0 + 69], fill=INK)  # Espelho da fechadura.
    for name, color in (("trim", (84, 56, 36)), ("edge", (96, 64, 40))): b = DOORS[name]; planks(im, d, (b[0], b[1], b[2] - 1, b[3] - 1), color, 56, True, 16); grain(im, b, 57, .1)
    x0, y0, x1, y1 = DOORS["window"]; x1 -= 1; y1 -= 1; iron = (58, 64, 62); d.rectangle([x0, y0, x1, y1], fill=iron)
    for i in range(3):  # Vitrô de ferro, com a noite do outro lado.
        for j in range(2):
            a, b = x0 + 4 + i * 30, y0 + 4 + j * 41; pane = (a, b, a + 27, b + 38); fog = clouds(256, 128, 16, 58 + i + j)
            for y in range(pane[1], pane[3] + 1):
                for x in range(pane[0], pane[2] + 1): px[x, y] = shade((40, 52, 60), .7 + .7 * fog(x, y) + (.35 if (x - y) % 23 < 3 else 0))
            bevel(d, pane, iron)
    for _ in range(26): x, y = r.randrange(x0 + 5, x1 - 5), r.randrange(y0 + 5, y1 - 12); d.line([(x, y), (x, y + r.randint(2, 7))], fill=(74, 90, 98))
    fill(im, d, DOORS, "iron", iron, .15, 59); b = fill(im, d, DOORS, "handle", (166, 138, 80), .1, 60); d.line([(b[0], b[1] + 4), (b[2], b[1] + 4)], fill=(214, 188, 122)); d.line([(b[0], b[3] - 3), (b[2], b[3] - 3)], fill=(94, 74, 40))
    fill(im, d, DOORS, "sill", (112, 108, 98), .2, 61)
    return im


def signs():
    """Placas de acrílico, oito linhas de 32 px. As letras vão uma a uma: as palavras longas ficam mais juntas, e nenhum acento sai da placa."""
    im = Image.new("RGB", (128, 256)); font = ImageFont.truetype(FONT, 32)
    for i, text in enumerate(SIGNS):
        ground = (112, 40, 34) if text == "SAÍDA" else (32, 52, 46); plate = Image.new("RGB", (128, 32), ground); d = ImageDraw.Draw(plate)
        d.rectangle([0, 0, 127, 31], outline=shade(ground, .5)); d.rectangle([1, 1, 126, 30], outline=shade(ground, 1.6))
        letters = Image.new("1", (192, 64)); w = ImageDraw.Draw(letters); step = min(13, 122 // len(text))
        for k, c in enumerate(text): w.text((8 + k * step, 12), c, fill=1, font=font)
        rows = [y for y in range(64) if letters.crop((0, y, 192, y + 1)).getbbox()]; rows = [y for y in range(rows[0], rows[-1] + 1) if y in rows or y + 1 in rows]  # Entre o acento e a letra fica uma linha só.
        tight = Image.new("1", (192, len(rows)))
        for k, y in enumerate(rows): tight.paste(letters.crop((0, y, 192, y + 1)), (0, k))
        letters = tight.crop(tight.getbbox()); plate.paste((222, 216, 194), ((128 - letters.width) // 2, (32 - letters.height) // 2), letters); im.paste(plate, (0, i * 32))
    grain(im, (0, 0, 128, 256), 71, .08)
    return im


def furniture():
    im = Image.new("RGB", (256, 256), (70, 70, 66)); d = ImageDraw.Draw(im); d.fontmode = "1"; r = random.Random(81); f = lambda name, color, amount=.1, seed=82: fill(im, d, PARTS, name, color, amount, seed)
    b = f("wood_front", WOOD); planks(im, d, b, WOOD, 83, False, 64); bevel(d, b, WOOD); d.rectangle([b[0] + 5, b[1] + 5, b[2] - 5, b[3] - 9], outline=shade(WOOD, .5)); bevel(d, b, WOOD, 6); bevel(d, (b[0], b[1], b[2], b[3] - 3), shade(WOOD, 1.1), 11); d.rectangle([b[0], b[3] - 4, b[2], b[3]], fill=(40, 30, 24))
    b = f("wood_top", shade(WOOD, 1.2)); planks(im, d, b, shade(WOOD, 1.22), 84, False, 16); bevel(d, b, WOOD); d.ellipse([b[0] + 38, b[1] + 34, b[0] + 50, b[1] + 46], outline=shade(WOOD, .8)); grain(im, PARTS["wood_top"], 85, .1)
    b = f("wood", WOOD); planks(im, d, b, WOOD, 86, False, 16)
    b = f("formica", (150, 156, 134), .07); d.rectangle(b, outline=(120, 122, 112)); bevel(d, b, (150, 156, 134), 1); d.line([(b[0] + 9, b[1] + 30), (b[0] + 21, b[1] + 27)], fill=(118, 122, 102)); d.ellipse([b[0] + 26, b[1] + 10, b[0] + 36, b[1] + 20], outline=(124, 118, 92))
    b = f("box", (150, 116, 76), .1, 87); bevel(d, b, (150, 116, 76)); d.rectangle([b[0] + 20, b[1], b[0] + 26, b[3]], fill=(176, 150, 104)); d.rectangle([b[0] + 4, b[1] + 27, b[0] + 17, b[1] + 39], fill=PAPER)
    for y in (30, 33, 36): d.line([(b[0] + 6, b[1] + y), (b[0] + 14, b[1] + y)], fill=(104, 94, 78))
    d.rectangle([b[0] + 34, b[1] + 8, b[0] + 42, b[1] + 11], fill=(66, 48, 32))
    b = f("box_top", (160, 124, 82), .1, 88); bevel(d, b, (160, 124, 82)); d.rectangle([b[0], b[1] + 13, b[2], b[1] + 18], fill=(180, 154, 108)); d.line([(b[0], b[1] + 16), (b[2], b[1] + 16)], fill=(112, 84, 54))
    for name, seed, messy in (("binders", 90, False), ("papers", 91, True)):  # Uma prateleira cheia de caixas-arquivo, e outra desarrumada.
        b = f(name, (20, 20, 20), .1, seed); q = random.Random(seed); x = b[0] + 1
        while x < b[2] - 7:
            w = q.choice((6, 7, 8, 8)); top = b[1] + (q.randint(2, 11) if messy else q.randint(2, 4)); c = shade(q.choice(((132, 104, 66), (124, 98, 62), (62, 78, 92), (92, 98, 82), (128, 56, 44))), q.uniform(.75, 1.1))
            if messy and q.random() < .18: x += q.randint(5, 12); continue
            w = min(w, b[2] - x); d.rectangle([x, top, x + w - 1, b[3]], fill=c); d.line([(x, top), (x, b[3])], fill=shade(c, 1.3)); d.line([(x + w - 1, top), (x + w - 1, b[3])], fill=shade(c, .55)); d.rectangle([x + 2, top + 4, x + w - 3, top + 10], fill=shade(PAPER, q.uniform(.8, 1)))
            x += w
        grain(im, PARTS[name], seed, .14)
    b = f("rail", STEEL, .1); d.line([(b[0], b[1]), (b[2], b[1])], fill=shade(STEEL, 1.4)); d.line([(b[0], b[3]), (b[2], b[3])], fill=shade(STEEL, .5))
    b = f("steel", STEEL, .12); bevel(d, b, STEEL)
    for y in range(b[1] + 5, b[3] - 3, 8): d.rectangle([b[0] + 3, y, b[0] + 4, y + 2], fill=(38, 40, 38)); d.rectangle([b[2] - 4, y, b[2] - 3, y + 2], fill=(38, 40, 38))
    for name, seed in (("tarp", 93), ("tarp_side", 94)):  # Lona que cobre o carro.
        x0, y0, x1, y1 = PARTS[name]; px = im.load(); folds, spots = clouds(256, 256, 32, seed), clouds(256, 256, 16, seed + 5)
        for y in range(y0, y1):
            for x in range(x0, x1): px[x, y] = shade((92, 100, 104), .62 + .3 * folds(x, y) + .22 * abs(math.sin(x * .31 + 3 * folds(x, y))) + (.1 if spots(x, y) > .7 else 0) + (r.random() - .5) * .06)
        for x in range(x0 + 6, x1, 16): d.rectangle([x, y1 - 4, x + 1, y1 - 3], fill=(30, 30, 30))
    white = (178, 176, 160); b = f("fridge", white, .05, 95); bevel(d, b, white); d.line([(b[0], b[1] + 28), (b[2], b[1] + 28)], fill=(82, 80, 72)); d.line([(b[0], b[1] + 29), (b[2], b[1] + 29)], fill=(204, 202, 188))
    d.rectangle([b[0] + 4, b[1] + 12, b[0] + 6, b[1] + 24], fill=(120, 122, 118), outline=(70, 70, 66)); d.rectangle([b[0] + 4, b[1] + 34, b[0] + 6, b[1] + 52], fill=(120, 122, 118), outline=(70, 70, 66)); d.rectangle([b[0] + 20, b[1] + 6, b[0] + 32, b[1] + 9], fill=(104, 44, 38))
    d.rectangle([b[0] + 18, b[1] + 40, b[0] + 30, b[1] + 55], fill=PAPER); d.rectangle([b[0] + 23, b[1] + 38, b[0] + 25, b[1] + 40], fill=(66, 92, 128))
    for y in (44, 47, 50): d.line([(b[0] + 20, b[1] + y), (b[0] + 28, b[1] + y)], fill=(96, 88, 74))
    s = f("fridge_side", shade(white, .92), .05, 96); bevel(d, s, white)
    for box in (b, s):
        for _ in range(26): x = r.randrange(box[0] + 1, box[2]); d.line([(x, box[3] - r.randint(1, 12)), (x, box[3] - 1)], fill=r.choice(((116, 78, 48), (138, 96, 60))))
    chrome = (148, 152, 150); b = f("sink", chrome, .08, 97); bevel(d, b, chrome); d.rectangle([b[0] + 70, b[1] + 6, b[0] + 104, b[1] + 25], fill=(78, 82, 82), outline=(52, 54, 54)); d.ellipse([b[0] + 85, b[1] + 13, b[0] + 90, b[1] + 18], fill=(24, 24, 24))
    for x in range(b[0] + 10, b[0] + 60, 6): d.line([(x, b[1] + 6), (x, b[1] + 25)], fill=(110, 114, 112))
    b = f("laminate", (102, 118, 120), .07, 98)
    for x in (b[0], b[0] + 32): bevel(d, (x, b[1], x + 31, b[3] - 5), (102, 118, 120)); d.rectangle([x + (24 if x == b[0] else 5), b[1] + 12, x + (26 if x == b[0] else 7), b[1] + 20], fill=(170, 170, 160))
    d.rectangle([b[0], b[3] - 4, b[2], b[3]], fill=(36, 36, 36))
    b = f("slats", WOOD, .1, 99); planks(im, d, b, (122, 84, 52), 100, False, 8); grain(im, PARTS["slats"], 101, .12)
    b = f("fountain_top", chrome, .08, 102); d.ellipse([b[0] + 6, b[1] + 6, b[2] - 6, b[3] - 6], fill=(84, 88, 88), outline=(56, 58, 58)); d.rectangle([b[0] + 15, b[1] + 8, b[0] + 17, b[1] + 13], fill=(196, 198, 190))
    b = f("tv", WOOD, .1, 103); planks(im, d, b, shade(WOOD, .85), 104, False, 64); bevel(d, b, WOOD); d.rectangle([b[0] + 4, b[1] + 5, b[0] + 34, b[1] + 33], fill=(34, 42, 38), outline=(18, 18, 18)); d.line([(b[0] + 8, b[1] + 9), (b[0] + 14, b[1] + 9)], fill=(92, 106, 98)); d.line([(b[0] + 7, b[1] + 11), (b[0] + 7, b[1] + 15)], fill=(72, 86, 78))
    for y in (8, 18): d.ellipse([b[0] + 38, b[1] + y, b[0] + 44, b[1] + y + 6], fill=(150, 144, 124), outline=INK)
    for y in range(27, 35, 2): d.line([(b[0] + 38, b[1] + y), (b[0] + 44, b[1] + y)], fill=(48, 34, 24))
    green = (84, 100, 88); b = f("clock", green, .08, 105); bevel(d, b, green); d.ellipse([b[0] + 5, b[1] + 3, b[0] + 26, b[1] + 24], fill=PAPER, outline=INK); c = (b[0] + 15, b[1] + 13)
    for i in range(12): a = math.radians(i * 30); d.point((c[0] + round(8 * math.sin(a)), c[1] - round(8 * math.cos(a))), fill=INK)
    d.line([c, (c[0] + 5, c[1] - 3)], fill=INK); d.line([c, (c[0] - 2, c[1] - 7)], fill=INK); d.rectangle([b[0] + 6, b[1] + 29, b[0] + 25, b[1] + 32], fill=INK); d.rectangle([b[0] + 9, b[1] + 31, b[0] + 22, b[1] + 43], fill=PAPER)
    for y in (34, 37, 40): d.line([(b[0] + 11, b[1] + y), (b[0] + 20, b[1] + y)], fill=(112, 60, 48))
    b = f("clock_side", shade(green, .85), .08, 106); bevel(d, b, green)
    b = f("fountain", chrome, .1, 107); bevel(d, b, chrome); d.rectangle([b[0] + 6, b[1] + 20, b[2] - 6, b[3] - 8], outline=(98, 102, 100))
    for y in range(b[1] + 40, b[3] - 12, 4): d.line([(b[0] + 9, y), (b[2] - 9, y)], fill=(70, 74, 72))
    lid = (54, 74, 62); b = f("bin", lid, .14, 108); bevel(d, b, lid)
    for x in range(b[0] + 9, b[2] - 4, 13): d.rectangle([x, b[1] + 5, x + 4, b[3] - 5], fill=shade(lid, .74)); d.line([(x, b[1] + 5), (x, b[3] - 5)], fill=shade(lid, 1.3))
    for _ in range(40): x = r.randrange(b[0] + 1, b[2]); y = b[3] - r.randint(1, 16); d.line([(x, y), (x, min(b[3], y + 5))], fill=(98, 68, 46))
    f("tube", (226, 236, 222), .03, 109); b = f("lamp", (150, 150, 140), .08, 110); bevel(d, b, (150, 150, 140)); f("dark", (30, 32, 32), .2, 111)
    b = f("board", (134, 100, 64), .16, 112); d.rectangle(b, outline=(74, 50, 32)); d.rectangle([b[0] + 1, b[1] + 1, b[2] - 1, b[3] - 1], outline=(104, 72, 46))
    for x, y, w, h, c in ((5, 4, 11, 15, PAPER), (19, 5, 13, 9, (170, 176, 160)), (35, 3, 10, 14, PAPER), (48, 6, 8, 12, (176, 148, 84)), (59, 4, 9, 12, PAPER), (21, 16, 10, 5, (140, 72, 58))):
        d.rectangle([b[0] + x, b[1] + y, b[0] + x + w, b[1] + y + h], fill=c); d.point((b[0] + x + w // 2, b[1] + y + 1), fill=(150, 40, 32))
        for k in range(y + 4, y + h - 1, 3): d.line([(b[0] + x + 2, b[1] + k), (b[0] + x + w - 2, b[1] + k)], fill=shade(c, .6))
    b = f("locker", STEEL, .1, 113); d.line([(b[0] + 15, b[1]), (b[0] + 15, b[3])], fill=shade(STEEL, .45)); bevel(d, b, STEEL)
    for x in (4, 20):
        for y in (3, 5, 7): d.line([(b[0] + x, b[1] + y), (b[0] + x + 7, b[1] + y)], fill=(44, 48, 46))
    for x in (12, 18): d.line([(b[0] + x, b[1] + 11), (b[0] + x, b[1] + 14)], fill=(196, 194, 180))
    b = f("chrome", chrome, .06, 114); d.line([(b[0], b[1] + 2), (b[2], b[1] + 2)], fill=(210, 212, 204)); b = f("pipe", (120, 108, 92), .1, 115); d.line([(b[0], b[1] + 2), (b[2], b[1] + 2)], fill=(156, 144, 124)); d.line([(b[0], b[3] - 1), (b[2], b[3] - 1)], fill=(64, 56, 46))
    return im


MAKE = {"T_WallOffice_D": wall_office, "T_WallTile_D": wall_tile, "T_FloorTaco_D": floor_taco, "T_FloorGranilite_D": floor_granilite, "T_FloorCaquinho_D": floor_caquinho,
        "T_Doors_D": doors, "T_RoomSigns_D": signs, "T_Rooms_D": furniture}

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else HERE
    for name, make in MAKE.items(): make().save(os.path.join(out, name + ".png"))
