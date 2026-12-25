"""Gera os sons provisórios do telefone, até chegarem os do Felipe.

Uso: python make_phone_sounds.py
Escreve um .wav por som nesta pasta. Usa os ingredientes de ../Creature/make_sounds.py. Depois de
gerar, reimporte na Unreal pelo Content Browser.
"""
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "Creature"))
from make_sounds import band, fade, gain, high, looped, low, mix, noise, save, shaped, struck, tone  # noqa: E402

LINE = 425  # Hz. No Brasil, os três tons são a mesma nota e só mudam de ritmo.


def wave(name, samples, peak, drive=0.0):
    save(name, samples, peak, drive, HERE)


def dial_turn():
    """Um dente da catraca, com o disco indo. São uns quinze por segundo."""
    tick = gain(fade(band(noise(0.05, 40), 1500, 1.5), 0.007), 1.6)
    wave("S_DialTurn", mix((0, tick), (0, struck(0.05, [(760, 0.5, 0.008), (1900, 0.3, 0.004)]))), 0.8, 2.0)


def dial_click():
    """Um pulso, com o disco voltando. São dez por segundo, e o zumbido do freio emenda um no outro."""
    snap = struck(0.06, [(980, 0.6, 0.010), (2150, 1.0, 0.005), (3400, 0.6, 0.003)])
    governor = shaped(band(noise(0.13, 41), 1300, 2.0), [(0, 0.5), (0.05, 1), (0.13, 0)])
    wave("S_DialClick", mix((0, snap), (0, gain(governor, 0.7))), 0.9, 2.2)


def phone_hook():
    """Dois estalos do gancho e o plástico assentando."""
    clack = [(820, 0.8, 0.012), (1750, 1.0, 0.007), (2900, 0.5, 0.005)]
    plastic = struck(0.15, [(240, 1.0, 0.030), (410, 0.7, 0.020)])
    wave("S_PhoneHook", mix((0, struck(0.1, clack)), (0.07, gain(struck(0.1, clack), 0.7)), (0.075, plastic), (0.075, gain(fade(band(noise(0.1, 42), 1100, 1.0), 0.010), 1.2))), 0.7, 1.3)


def phone_ring():
    """Um segundo de campainha: um badalo entre dois sinos, vinte e cinco idas e voltas por segundo."""
    rng = random.Random(43)
    bells = [struck(0.9, [(hz, 1.0, 0.30), (hz * 2.35, 0.55, 0.16), (hz * 4.1, 0.30, 0.07), (hz * 6.2, 0.15, 0.03)]) for hz in (1080, 1360)]
    strikes = [(n * 0.02 + rng.uniform(0, 0.002), gain(bells[n % 2], rng.uniform(0.7, 1.0))) for n in range(50)]
    taps = [(at, gain(fade(band(noise(0.02, 44 + n), 3200, 1.0), 0.003), 2.5)) for n, (at, _) in enumerate(strikes)]
    wave("S_PhoneRing", mix(*strikes, *taps), 0.75, 1.3)


def handset_drop():
    """Sai do gancho com um tranco e bate na parede cada vez mais fraco, balançando no fio."""
    def knock(seed):
        body = struck(0.3, [(210, 0.7, 0.045), (390, 1.0, 0.035), (640, 0.8, 0.025), (1150, 0.6, 0.014)])
        return mix((0, body), (0, gain(fade(band(noise(0.1, seed), 1600, 0.9), 0.010), 2.2)))
    hits = [(0.0, 0.6), (0.24, 1.0), (0.31, 0.45), (0.62, 0.7), (0.92, 0.42), (1.16, 0.25), (1.36, 0.14), (1.52, 0.07)]
    cord = gain(shaped(band(noise(1.6, 60), 2400, 1.5), [(0, 0), (0.1, 0.8), (0.3, 0.3), (1.6, 0)]), 0.10)
    wave("S_HandsetDrop", mix((0, cord), *((at, gain(knock(50 + n), volume)) for n, (at, volume) in enumerate(hits))), 0.85, 1.5)


def line_tone(name, seconds, on, cycle, peak):
    """Um tom que fica on segundos ligado a cada cycle. O chiado baixo da linha não para nunca."""
    note = tone(seconds, lambda t: LINE)
    if on < cycle:
        points, edge = [], 0.008  # Sem esta rampa, cada corte seria um estalo.
        for n in range(round(seconds / cycle)):
            at = n * cycle
            points += [(at, 0), (at + edge, 1), (at + on - edge, 1), (at + on, 0)]
        note = shaped(note, points + [(seconds, 0)])
    hiss = looped(noise(seconds + 0.25, 70), 0.25)
    # O bocal só deixa passar o meio da voz, de 300 a 3400 Hz.
    wave(name, mix((0, note), (0, gain(low(high(hiss, 300), 3400), 0.03))), peak)


def dial_tone():
    line_tone("S_DialTone", 2.0, 2.0, 2.0, 0.4)


def ringback_tone():
    line_tone("S_RingbackTone", 5.0, 1.0, 5.0, 0.45)


def busy_tone():
    line_tone("S_BusyTone", 2.0, 0.25, 0.5, 0.45)


if __name__ == "__main__":
    for recipe in (dial_turn, dial_click, phone_hook, phone_ring, handset_drop, dial_tone, ringback_tone, busy_tone):
        recipe()
        print(recipe.__name__)
