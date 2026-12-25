"""Gera os sons provisórios do mapa da criatura, até chegarem os do Felipe.

Uso: python make_sounds.py
Escreve um .wav por som nesta pasta. Só precisa do Python, sem instalar nada. Cada função no
fim do arquivo é a receita de um som. Depois de gerar, reimporte na Unreal pelo Content Browser.
"""
import array
import math
import os
import random
import wave

RATE = 22050  # Metade do CD, como em muitos jogos do PS1.


# ------------------------------------------------------------- Ingredientes

def tone(seconds, pitch, shape="sine"):
    """Uma nota. pitch(t) dá a frequência em cada instante."""
    samples, phase = [], 0.0
    for i in range(int(seconds * RATE)):
        phase = (phase + pitch(i / RATE) / RATE) % 1.0
        samples.append(math.sin(2 * math.pi * phase) if shape == "sine" else 2.0 * phase - 1.0)
    return samples


def noise(seconds, seed):
    """Chiado. A mesma semente dá sempre o mesmo."""
    rng = random.Random(seed)
    return [rng.uniform(-1.0, 1.0) for _ in range(int(seconds * RATE))]


def band(samples, center, q):
    """Deixa passar só o que está perto de center, em Hz. center pode ser um número ou uma função do tempo."""
    out, x1, x2, y1, y2 = [], 0.0, 0.0, 0.0, 0.0
    for i, x in enumerate(samples):
        if i % 32 == 0:
            w = 2 * math.pi * (center(i / RATE) if callable(center) else center) / RATE
            alpha = math.sin(w) / (2 * q)
            b, a0, a1, a2 = alpha, 1 + alpha, -2 * math.cos(w), 1 - alpha
        y = (b * (x - x2) - a1 * y1 - a2 * y2) / a0
        x2, x1, y2, y1 = x1, x, y1, y
        out.append(y)
    return out


def low(samples, hz):
    """Tira os agudos acima de hz."""
    k, y, out = 1 - math.exp(-2 * math.pi * hz / RATE), 0.0, []
    for x in samples:
        y += k * (x - y)
        out.append(y)
    return out


def high(samples, hz):
    """Tira os graves abaixo de hz."""
    return [x - y for x, y in zip(samples, low(samples, hz))]


def fade(samples, seconds):
    """Some aos poucos: cai para 37% a cada tantos segundos."""
    return [x * math.exp(-i / RATE / seconds) for i, x in enumerate(samples)]


def shaped(samples, points):
    """Volume ao longo do tempo, ligando os pontos (segundo, volume)."""
    out, k = [], 0
    for i, x in enumerate(samples):
        t = i / RATE
        while k < len(points) - 2 and t >= points[k + 1][0]:
            k += 1
        (t0, v0), (t1, v1) = points[k], points[k + 1]
        out.append(x * (v0 + (v1 - v0) * min(1.0, max(0.0, (t - t0) / (t1 - t0)))))
    return out


def gain(samples, amount):
    return [x * amount for x in samples]


def mix(*layers):
    """Soma camadas (segundo em que entra, amostras)."""
    out = [0.0] * max(int(at * RATE) + len(samples) for at, samples in layers)
    for at, samples in layers:
        start = int(at * RATE)
        for i, x in enumerate(samples):
            out[start + i] += x
    return out


def struck(seconds, partials):
    """Um objeto batido: cada parte (Hz, volume, segundos) vibra e some no seu tempo."""
    return mix(*((0.0, gain(fade(tone(seconds, lambda t, hz=hz: hz), decay), volume)) for hz, volume, decay in partials))


def voice(samples, formants):
    """Dá boca a um zumbido: cada formante é (Hz, volume, q)."""
    return mix(*((0.0, gain(band(samples, hz, q), volume)) for hz, volume, q in formants))


def rough(samples, hz, depth):
    """Treme o volume hz vezes por segundo. Entre 30 e 150, soa como perigo."""
    return [x * (1 - depth * (0.5 + 0.5 * math.sin(2 * math.pi * hz * i / RATE))) for i, x in enumerate(samples)]


def slide(*points):
    """Uma frequência que passa pelos pontos (segundo, Hz)."""
    def at(t):
        for (t0, f0), (t1, f1) in zip(points, points[1:]):
            if t < t1:
                return f0 + (f1 - f0) * max(0.0, (t - t0) / (t1 - t0))
        return points[-1][1]
    return at


def looped(samples, overlap):
    """Emenda o fim no começo: o fim vira aos poucos o começo que ficou de fora."""
    edge = int(overlap * RATE)
    loop = samples[edge:]
    for i in range(edge):
        k = i / edge
        loop[len(loop) - edge + i] = loop[len(loop) - edge + i] * math.sqrt(1 - k) + samples[i] * math.sqrt(k)
    return loop


def save(name, samples, peak=0.8, drive=0.0, folder=os.path.dirname(os.path.abspath(__file__))):
    """Ajusta o pico e grava. drive engrossa o som, como um alto-falante no limite.

    O pico de cada receita foi escolhido para todos parecerem ter volume próximo. No jogo, quem
    faz um ruído soar mais alto que outro é o alcance dele, e não o arquivo.
    """
    top = max(abs(x) for x in samples)
    samples = [x / top for x in samples]
    if drive:
        samples = [math.tanh(x * drive) / math.tanh(drive) for x in samples]
    data = array.array("h", (int(x * peak * 32767) for x in samples))
    path = os.path.join(folder, name + ".wav")
    with wave.open(path, "wb") as file:
        file.setnchannels(1)  # Mono: é a Unreal que põe o som à esquerda ou à direita.
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes(data.tobytes())


# ------------------------------------------------------------------ Receitas

def step_soft():
    sole = shaped(band(noise(0.22, 1), 480, 0.7), [(0, 0), (0.02, 1), (0.22, 0)])
    save("S_StepSoft", mix((0, sole), (0.01, gain(fade(tone(0.2, slide((0, 85), (0.1, 60))), 0.04), 0.25))), 0.5)


def step():
    heel = mix((0, gain(fade(tone(0.2, slide((0, 160), (0.06, 80))), 0.03), 0.35)), (0, gain(fade(band(noise(0.1, 2), 1500, 1.2), 0.012), 2.6)))
    toe = gain(fade(band(noise(0.15, 3), 900, 0.8), 0.025), 1.3)
    save("S_Step", mix((0, heel), (0.055, toe)), 0.8, 1.5)


def step_run():
    heel = mix((0, gain(fade(tone(0.2, slide((0, 150), (0.06, 60))), 0.045), 0.7)), (0, gain(fade(band(noise(0.1, 4), 2200, 1.0), 0.011), 2.6)))
    toe = gain(fade(band(noise(0.15, 5), 1100, 0.8), 0.028), 1.5)
    grit = gain(fade(high(noise(0.2, 6), 3000), 0.035), 0.25)
    save("S_StepRun", mix((0, heel), (0.035, toe), (0.02, grit)), 0.8, 1.5)


LATCH = [(1450, 0.8, 0.012), (2310, 0.6, 0.009), (3620, 0.4, 0.006), (5200, 0.2, 0.004)]


def door():
    wood = struck(0.3, [(165, 1.0, 0.045), (290, 0.6, 0.030), (520, 0.3, 0.018)])
    save("S_Door", mix((0, struck(0.1, LATCH)), (0.07, gain(struck(0.1, LATCH), 0.7)), (0.095, wood), (0.095, gain(fade(band(noise(0.1, 7), 800, 0.8), 0.012), 1.2))))


def door_slam():
    wood = struck(0.8, [(78, 1.0, 0.13), (142, 0.9, 0.09), (231, 0.6, 0.06), (388, 0.4, 0.035)])
    crack = gain(fade(low(noise(0.3, 8), 2500), 0.025), 2.0)
    rattle = [(at, gain(struck(0.1, LATCH), 0.3)) for at in (0.045, 0.08, 0.105)]
    hall = gain(fade(low(noise(0.8, 9), 900), 0.18), 0.35)
    save("S_DoorSlam", mix((0, wood), (0, crack), (0.01, hall), *rattle), 0.95, 1.8)


def tv():
    """Duas pessoas falando sem parar, sem dar para entender."""
    rng = random.Random(10)
    length, overlap = 6.0, 0.4
    vowels = [(320, 2100), (480, 1850), (700, 1250), (500, 950), (350, 800)]
    layers, t, pitch = [], 0.0, 120.0
    while t < length + overlap - 0.4:
        for _ in range(rng.randint(4, 9)):  # Uma frase.
            seconds = rng.uniform(0.10, 0.20)
            first, second = rng.choice(vowels)
            start = pitch * rng.uniform(0.92, 1.12)
            buzz = tone(seconds, slide((0, start), (seconds, start * 0.95)), "saw")
            layers.append((t, shaped(voice(buzz, [(first, 1.0, 5), (second, 0.6, 8), (2600, 0.25, 8)]), [(0, 0), (0.03, 1), (seconds - 0.04, 0.8), (seconds, 0)])))
            if rng.random() < 0.4:
                layers.append((t + seconds, gain(shaped(band(noise(0.06, rng.random()), 3000, 1.0), [(0, 0), (0.02, 1), (0.06, 0)]), 0.25)))
            t += seconds + rng.uniform(0.0, 0.05)
            if t > length + overlap - 0.4:
                break
        t += rng.uniform(0.15, 0.4)
        pitch = 190.0 if pitch < 150 else 120.0  # Troca de pessoa.
    layers.append((0, gain(high(noise(length + overlap, 11), 1500), 0.02)))
    speaker = low(high(mix(*layers), 350), 3200)
    save("S_TV", looped(speaker[:int((length + overlap) * RATE)], overlap), 0.38, 1.5)


def rain():
    """Chuva forte: um chiado cheio, o grave da água no chão e pingos soltos por cima."""
    rng = random.Random(17)
    length, overlap = 7.0, 0.8
    total = length + overlap
    hiss = band(noise(total, 18), 1700, 0.5)
    ground = band(noise(total, 19), 420, 0.6)
    drops = []
    for _ in range(int(total * 90)):
        hz, volume = rng.uniform(1200, 4200), rng.uniform(0.1, 0.8) ** 2
        drops.append((rng.uniform(0, total - 0.05), gain(fade(tone(0.04, lambda t, hz=hz: hz), rng.uniform(0.003, 0.008)), volume)))
    # Rajadas que dão a volta certa no laço: sem elas, o chiado parece um defeito do rádio.
    gusts = [1 + 0.22 * math.sin(2 * math.pi * 2 * i / RATE / length) + 0.12 * math.sin(2 * math.pi * 5 * i / RATE / length + 1) for i in range(int(total * RATE))]
    body = [x * g for x, g in zip(mix((0, hiss), (0, ground), *drops), gusts)]
    save("S_Rain", looped(body[:int(total * RATE)], overlap), 0.42, 1.2)


def thunder():
    """Estala, ronca alto por 2 s, que é quanto ele encobre, e some em mais 3."""
    rng = random.Random(20)
    crack = mix(*((at, gain(fade(low(high(noise(0.25, 21 + n), 300), 2600), 0.045), volume)) for n, (at, volume) in enumerate(((0, 1.0), (0.09, 0.7), (0.21, 0.5)))))
    rolls = [(0, 0.5), (0.12, 1.0)]
    while rolls[-1][0] < 1.8:
        rolls.append((rolls[-1][0] + rng.uniform(0.12, 0.3), rng.uniform(0.65, 1.0)))
    rolls += [(2.1, 0.7), (2.6, 0.4), (3.4, 0.16), (5.0, 0)]
    deep = shaped(low(low(noise(5.0, 24), 110), 160), rolls)
    # Caixas pequenas não tocam o grave fundo. Este meio garante que o trovão exista nelas.
    middle = shaped(band(noise(5.0, 25), 260, 0.7), rolls)
    top, half = max(map(abs, deep)), max(map(abs, middle))
    save("S_Thunder", mix((0, gain(crack, 0.8)), (0, gain(deep, 1.0 / top)), (0, gain(middle, 0.75 / half))), 0.95, 2.0)


def creature_step():
    thud = fade(tone(0.3, slide((0, 75), (0.1, 42))), 0.08)
    slap = gain(fade(low(noise(0.2, 12), 500), 0.035), 4.0)
    drag = rough(band(noise(0.32, 13), slide((0, 720), (0.3, 380)), 1.5), 23, 0.7)
    save("S_CreatureStep", mix((0, thud), (0, slap), (0.1, gain(shaped(drag, [(0, 0), (0.07, 1), (0.32, 0)]), 2.2))), 0.9, 1.5)


def creature_call():
    """Um chamado oco e comprido. Quase uma voz: duas, um pouco desafinadas entre si."""
    glide = slide((0, 290), (0.35, 430), (0.8, 400), (1.4, 250))
    trembling = lambda t: glide(t) * (1 + 0.012 * min(1.0, t) * math.sin(2 * math.pi * 5.5 * t))
    voices = mix((0, tone(1.4, trembling, "saw")), (0, tone(1.4, lambda t: trembling(t) * 1.013, "saw")))
    breath = gain(band(noise(1.4, 14), lambda t: 2 * glide(t), 3), 0.9)
    body = voice(mix((0, voices), (0, breath)), [(480, 1.0, 4), (900, 0.7, 6), (2300, 0.12, 6)])
    body = shaped(body, [(0, 0), (0.18, 0.8), (0.6, 1), (1.4, 0)])
    save("S_CreatureCall", mix((0, body), (0.21, gain(low(body, 900), 0.35)), (0.37, gain(low(body, 700), 0.2))), 0.67)


def creature_alert():
    """Ela ouviu. Sobe de repente e é áspero, para ninguém confundir com o chamado."""
    pitch = slide((0, 380), (0.09, 880), (0.35, 800), (0.8, 520))
    scream = mix((0, tone(0.8, pitch, "saw")), (0, gain(noise(0.8, 15), 0.6)))
    body = rough(voice(scream, [(1100, 1.0, 3), (1900, 0.8, 4), (3000, 0.5, 4)]), 70, 0.75)
    body = shaped(body, [(0, 0), (0.02, 1), (0.4, 0.8), (0.8, 0)])
    save("S_CreatureAlert", mix((0, body), (0.13, gain(low(body, 1200), 0.3))), 0.5, 2.0)


def creature_warning():
    """Rosna e puxa o ar. Acaba junto com o aviso, no instante do golpe."""
    growl = rough(tone(0.6, slide((0, 62), (0.6, 95)), "saw"), 27, 0.8)
    growl = shaped(voice(growl, [(350, 1.0, 2), (900, 0.7, 3), (1500, 0.4, 3)]), [(0, 0.3), (0.05, 0.8), (0.58, 1), (0.6, 0)])
    air = gain(shaped(band(noise(0.6, 16), slide((0, 600), (0.6, 2600)), 2), [(0, 0), (0.2, 0.2), (0.58, 1), (0.6, 0)]), 0.9)
    save("S_CreatureWarning", mix((0, growl), (0, air)), 0.57, 1.8)


if __name__ == "__main__":
    for recipe in (step_soft, step, step_run, door, door_slam, tv, rain, thunder, creature_step, creature_call, creature_alert, creature_warning):
        recipe()
        print(recipe.__name__)
