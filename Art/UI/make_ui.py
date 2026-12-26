"""Desenha as texturas das telas, pixel por pixel. Uso: python make_ui.py [pasta]

A tela tem 640x360 pixels virtuais, e um pixel daqui é um pixel de lá. Painéis são esticados pelo
meio (9 partes), então o desenho fica nos cantos, e o que tem textura no meio se repete em vez de esticar. Paleta em Docs/ART_PIPELINE.md."""
import math
import os
import random
import sys

from PIL import Image, ImageDraw

INK, GREEN, METAL, PAPER, PHOSPHOR, AMBER, RED = "#101212", "#283832", "#68665C", "#D6C9AA", "#8EB78A", "#CF9D58", "#913B35"
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def rgb(color, k=1.0, a=255):
    return tuple(min(255, int(int(color[i:i + 2], 16) * k)) for i in (1, 3, 5)) + (a,)


def grain(im, seed, amount, box=None):
    """Sujeira: cada pixel clareia ou escurece um pouco. Blocos de 1 e de 4 pixels, para não parecer chuvisco de TV."""
    r, px = random.Random(seed), im.load()
    x0, y0, x1, y1 = box or (0, 0, im.width, im.height)
    big = {}
    for y in range(y0, y1):
        for x in range(x0, x1):
            if px[x, y][3]:
                k = 1 + (r.random() - .5) * amount + (big.setdefault((x // 4, y // 4), r.random()) - .5) * amount
                px[x, y] = tuple(max(0, min(255, int(c * k))) for c in px[x, y][:3]) + (px[x, y][3],)
    return im


def bevel(d, box, light, dark, steps=1):
    x0, y0, x1, y1 = box
    for i in range(steps):
        d.line([(x0 + i, y1 - i), (x0 + i, y0 + i), (x1 - i, y0 + i)], fill=light)
        d.line([(x0 + i, y1 - i), (x1 - i, y1 - i), (x1 - i, y0 + i)], fill=dark)


def screw(d, x, y):
    d.rectangle([x, y, x + 4, y + 4], fill=rgb(METAL, .75))
    d.point([(x, y), (x + 4, y), (x, y + 4), (x + 4, y + 4)], fill=rgb(INK))
    d.line([(x + 1, y + 3), (x + 3, y + 1)], fill=rgb(INK))
    d.point([(x + 1, y + 1)], fill=rgb(METAL, 1.4))


def back():
    """Fundo que se repete: chapa pintada, com riscos."""
    im = grain(Image.new("RGBA", (128, 128), rgb(INK, 1.35)), 1, .22)
    d, r = ImageDraw.Draw(im), random.Random(2)
    for _ in range(14):
        x, y, n = r.randrange(128), r.randrange(128), r.randrange(4, 18)
        d.line([(x, y), (x + n, y + r.choice((-1, 0, 1)))], fill=rgb(INK, r.choice((.8, 1.8))))
    return im


def shade():
    """Escurece os cantos em degraus pontilhados, como em um console de 32 bits."""
    im = Image.new("RGBA", (256, 256)); px = im.load()
    for y in range(256):
        for x in range(256):
            k = max(0., ((x - 127.5) ** 2 + (y - 127.5) ** 2) ** .5 / 181 - .45) * 1.5
            level = int(k * 5 + BAYER[y % 4][x % 4] / 16.)
            px[x, y] = (6, 7, 7, min(5, level) * 42)
    return im


def steel():
    """Chapa verde de repartição. Repete."""
    im = grain(Image.new("RGBA", (64, 64), rgb(GREEN)), 3, .16)
    d, r = ImageDraw.Draw(im), random.Random(10)
    for _ in range(5):  # Tinta descascada.
        x, y = r.randrange(4, 56), r.randrange(4, 60)
        d.line([(x, y), (x + r.randrange(1, 5), y)], fill=rgb(GREEN, r.choice((.6, 1.45))))
    return im


def plate():
    """Moldura da gaveta, com parafusos nos cantos. O meio é transparente: a chapa fica por baixo."""
    im = Image.new("RGBA", (64, 64)); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 63, 63], outline=rgb(INK, .6))
    bevel(d, (1, 1, 62, 62), rgb(GREEN, 1.7), rgb(GREEN, .5))
    bevel(d, (2, 2, 61, 61), rgb(GREEN, 1.3), rgb(GREEN, .7))
    for x in (6, 53):
        for y in (6, 53):
            screw(d, x, y)
    return im


def recess():
    """Rebaixo escuro onde se põe algo."""
    im = Image.new("RGBA", (32, 32), rgb(INK, .8)); d = ImageDraw.Draw(im)
    bevel(d, (0, 0, 31, 31), rgb(INK, .3), rgb(GREEN, 1.5))
    bevel(d, (1, 1, 30, 30), rgb(INK, .3), rgb(GREEN, 1.1))
    bevel(d, (2, 2, 29, 29), rgb(INK, .45), rgb(INK, 1.1))
    return im


def bezel():
    """Moldura do monitor: plástico amarelado de hospital em volta de um vidro verde e fundo."""
    im = Image.new("RGBA", (64, 64), rgb(METAL, .95)); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 63, 63], outline=rgb(INK, .6))
    bevel(d, (1, 1, 62, 62), rgb(METAL, 1.55), rgb(METAL, .5))
    d.rectangle([7, 7, 56, 56], fill=rgb(INK, .3))
    d.rectangle([8, 8, 55, 55], fill=(13, 26, 20, 255))
    d.point([(8, 8), (55, 8), (8, 55), (55, 55)], fill=rgb(INK, .3))
    d.line([(8, 57), (56, 57), (56, 8)], fill=rgb(METAL, 1.4))
    return im


def scan():
    """Linhas do tubo, para pôr por cima do vidro. Repete."""
    im = Image.new("RGBA", (4, 4)); px = im.load()
    for x in range(4):
        px[x, 1] = px[x, 3] = (0, 0, 0, 70)
    return im


def paper():
    """Fibra e umidade de papel velho. Repete sem que se note onde: nenhuma mancha tem borda."""
    im = grain(Image.new("RGBA", (128, 128), rgb(PAPER, .93)), 5, .055); px, r = im.load(), random.Random(6)
    waves = [(r.randint(-2, 2), r.randint(-2, 2), r.random() * math.tau) for _ in range(6)]
    for y in range(128):
        for x in range(128):
            damp = sum(math.sin((a * x + b * y) * math.tau / 128 + c) for a, b, c in waves) / len(waves)
            k = 1 + .035 * damp
            px[x, y] = tuple(min(255, int(c * k)) for c in px[x, y][:3]) + (255,)
    return im


def sheet():
    """Borda de uma folha. O meio é transparente: a fibra do papel fica por baixo."""
    im = Image.new("RGBA", (32, 32)); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 31, 31], outline=rgb(PAPER, .5))
    d.rectangle([1, 1, 30, 30], outline=rgb(PAPER, .8, 150))
    for x, y in ((0, 0), (1, 0), (0, 1), (31, 0), (0, 31), (31, 31), (30, 31), (31, 30)):  # Cantos gastos.
        im.putpixel((x, y), rgb(INK))
    return im


def tab(on):
    """Orelha de pasta suspensa."""
    im = Image.new("RGBA", (64, 32)); d = ImageDraw.Draw(im); k = .92 if on else .6
    d.polygon([(0, 31), (0, 7), (5, 1), (58, 1), (63, 7), (63, 31)], fill=rgb(PAPER, k))
    grain(im, 8, .06)
    d.line([(0, 31), (0, 7), (5, 1), (58, 1), (63, 7), (63, 31)], fill=rgb(PAPER, k * .55))
    d.line([(6, 2), (57, 2)], fill=rgb(PAPER, min(1.12, k * 1.2)))
    if on:
        d.line([(7, 4), (56, 4)], fill=rgb(RED, 1.05))
    else:
        d.line([(0, 31), (63, 31)], fill=rgb(INK, .6))
    return im


def tag(on):
    """Etiqueta de patrimônio: chapinha de alumínio com um furo de cada lado."""
    base = AMBER if on else METAL
    im = Image.new("RGBA", (32, 16), rgb(base, .95 if on else .58)); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 31, 15], outline=rgb(INK, .5))
    bevel(d, (1, 1, 30, 14), rgb(base, 1.35 if on else 1.0), rgb(base, .55 if on else .32))
    for x in (3, 27):
        d.rectangle([x, 7, x + 1, 8], fill=rgb(INK, .5))
    for x, y in ((0, 0), (31, 0), (0, 15), (31, 15)):
        im.putpixel((x, y), (0, 0, 0, 0))
    return im


def corners(color):
    """Cantoneiras em volta do espaço escolhido."""
    im = Image.new("RGBA", (32, 32)); d = ImageDraw.Draw(im)
    for grow, c in ((0, rgb(INK, .4)), (1, rgb(color, 1.1)), (2, rgb(color, .8))):
        a, b, n = grow, 31 - grow, 9 - grow
        for x, sx in ((a, 1), (b, -1)):
            for y, sy in ((a, 1), (b, -1)):
                d.line([(x, y), (x + sx * n, y)], fill=c)
                d.line([(x, y), (x, y + sy * n)], fill=c)
    return im


def lamp():
    """Luzinha acesa: o item está em uso."""
    im = Image.new("RGBA", (8, 8)); d = ImageDraw.Draw(im)
    d.rectangle([1, 1, 6, 6], fill=rgb(INK, .5))
    d.rectangle([2, 2, 5, 5], fill=rgb(PHOSPHOR))
    d.point([(2, 2), (3, 2), (2, 3)], fill=rgb(PHOSPHOR, 1.45))
    return im


def key():
    """Tecla ao lado do que ela faz."""
    im = Image.new("RGBA", (16, 16), rgb(PAPER, .92)); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 15, 15], outline=rgb(INK, .6))
    d.rectangle([1, 13, 14, 14], fill=rgb(PAPER, .5))
    d.line([(1, 1), (14, 1)], fill=rgb(PAPER, 1.15))
    for x, y in ((0, 0), (15, 0), (0, 15), (15, 15)):
        im.putpixel((x, y), (0, 0, 0, 0))
    return im


def strip():
    """Faixa atrás das frases durante o jogo: some nas pontas em pontilhado."""
    im = Image.new("RGBA", (128, 16)); px = im.load()
    for y in range(16):
        for x in range(128):
            edge = min(x, 127 - x) / 40.
            if edge * 16 > BAYER[y % 4][x % 4]:
                px[x, y] = (8, 9, 9, 205)
    return im


def metal():
    """Chapa clara do cadeado. Repete."""
    im = grain(Image.new("RGBA", (64, 64), rgb(METAL, 1.18)), 12, .12)
    d, r = ImageDraw.Draw(im), random.Random(13)
    for _ in range(7):
        x, y, n = r.randrange(64), r.randrange(64), r.randrange(3, 12)
        d.line([(x, y), (x + n, y - n // 3)], fill=rgb(METAL, r.choice((.95, 1.45))))
    return im


def case():
    """Borda do corpo do cadeado. O meio é transparente: a chapa fica por baixo."""
    im = Image.new("RGBA", (64, 64)); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 63, 63], outline=rgb(INK, .5))
    bevel(d, (1, 1, 62, 62), rgb(METAL, 1.9), rgb(METAL, .45), 2)
    bevel(d, (3, 3, 60, 60), rgb(METAL, 1.5), rgb(METAL, .7))
    for x, y, sx, sy in ((0, 0, 1, 1), (63, 0, -1, 1), (0, 63, 1, -1), (63, 63, -1, -1)):  # Cantos chanfrados.
        for i in range(4):
            d.line([(x, y + sy * i), (x + sx * (3 - i), y + sy * i)], fill=(0, 0, 0, 0))
        d.line([(x + sx * 4, y), (x, y + sy * 4)], fill=rgb(INK, .5))
    return im


def shackle():
    """Arco do cadeado: aço redondo, claro no meio. As pernas entram no corpo."""
    im = Image.new("RGBA", (128, 64)); px = im.load()
    for y in range(64):
        for x in range(128):
            r = math.hypot(x - 63.5, y - 52) if y < 52 else abs(x - 63.5)
            k = (r - 31) / 17.  # De dentro (0) para fora (1).
            if 0 <= k <= 1:
                light = .55 + 1.25 * max(0., math.sin(math.pi * (k * .85 + .08))) ** 1.5 * (.75 + .25 * (63.5 - x) / 48.)
                level = int(light * 7 + BAYER[y % 4][x % 4] / 16.) / 7.
                px[x, y] = rgb(METAL, .5 if k < .06 or k > .94 else level)
    return im


def wheel():
    """Uma roda, vista de frente: clara no meio e escura em cima e embaixo, com serrilha dos lados."""
    im = Image.new("RGBA", (64, 128)); px = im.load()
    for y in range(128):
        turn = (y - 63.5) / 64.
        light = max(0., 1 - turn * turn) ** .5
        for x in range(64):
            level = int(light * 9 + BAYER[y % 4][x % 4] / 16.) / 9.
            k = .16 + .92 * level
            if x < 7 or x > 56:  # Os dentes ficam mais juntos perto das pontas, como em algo redondo.
                k *= .62 if int(math.asin(max(-1., min(1., turn))) * 14) % 2 else 1.05
            px[x, y] = rgb(PAPER, k)
    d = ImageDraw.Draw(im)
    d.line([(0, 0), (0, 127)], fill=rgb(INK, .4)); d.line([(63, 0), (63, 127)], fill=rgb(INK, .4))
    for y in (43, 84):  # Divisa entre um número e o outro.
        d.line([(9, y), (54, y)], fill=rgb(METAL, .7))
    return im


ALL = {"Back": back(), "Shade": shade(), "Steel": steel(), "Plate": plate(), "Recess": recess(), "Bezel": bezel(), "Scan": scan(), "Paper": paper(), "Sheet": sheet(),
       "Tab": tab(False), "TabOn": tab(True), "Tag": tag(False), "TagOn": tag(True), "Pick": corners(AMBER), "Held": corners(PHOSPHOR), "Key": key(), "Lamp": lamp(), "Strip": strip(), "Metal": metal(), "Case": case(),
       "Shackle": shackle(), "Wheel": wheel()}

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))
    for name, image in ALL.items():
        image.save(os.path.join(out, "T_UI_%s.png" % name))
    print(len(ALL), "texturas")
