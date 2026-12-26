"""Gera os sons das telas, até chegarem os do Felipe.

Uso: python make_ui_sounds.py
Escreve um .wav por som nesta pasta. Usa os ingredientes de ../Creature/make_sounds.py. São sons
da interface: a criatura não os ouve, e eles tocam com o jogo parado.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "Creature"))
from make_sounds import band, fade, gain, low, mix, noise, save, shaped, struck  # noqa: E402


def wave(name, samples, peak, drive=0.0):
    save(name, samples, peak, drive, HERE)


def thunk(seed, volume=1.0):
    """Gaveta de aço que encosta no fim do trilho."""
    body = struck(0.35, [(118, 1.0, 0.060), (205, 0.8, 0.045), (410, 0.5, 0.030), (930, 0.35, 0.016)])
    return gain(mix((0, body), (0, gain(fade(low(noise(0.12, seed), 1400), 0.018), 1.4))), volume)


def rail(seconds, seed, shape):
    """Rolamento da gaveta no trilho."""
    return shaped(mix((0, band(noise(seconds, seed), 620, 1.2)), (0, gain(band(noise(seconds, seed + 1), 2300, 2.0), 0.35))), shape)


def open_():
    wave("S_UI_Open", mix((0, rail(0.24, 1, [(0, 0.2), (0.05, 0.8), (0.2, 1.0), (0.24, 0)])), (0.2, thunk(3, 0.8))), 0.55, 1.4)


def close():
    wave("S_UI_Close", mix((0, rail(0.16, 5, [(0, 0.7), (0.1, 0.9), (0.16, 0)])), (0.13, thunk(7, 1.0))), 0.55, 1.6)


def move():
    """Ficha que passa pelo dedo."""
    wave("S_UI_Move", mix((0, struck(0.05, [(1450, 0.7, 0.006), (2600, 0.4, 0.003)])), (0, gain(fade(band(noise(0.04, 9), 2100, 1.4), 0.006), 1.2))), 0.28, 1.2)


def confirm():
    """Tecla de máquina de escrever."""
    key = struck(0.09, [(520, 0.6, 0.014), (1240, 1.0, 0.009), (2350, 0.7, 0.006), (4100, 0.3, 0.003)])
    wave("S_UI_Confirm", mix((0, gain(key, 0.35)), (0.028, key), (0.028, gain(fade(band(noise(0.06, 11), 1700, 1.0), 0.008), 1.6)), (0.03, struck(0.12, [(170, 0.8, 0.025)]))), 0.5, 1.8)


def refuse():
    """Fecho emperrado: duas batidas abafadas."""
    knock = struck(0.14, [(150, 1.0, 0.030), (265, 0.8, 0.022), (560, 0.25, 0.010)])
    wave("S_UI_Refuse", mix((0, knock), (0.09, gain(knock, 0.75)), (0, gain(fade(low(noise(0.08, 13), 700), 0.015), 1.2))), 0.5, 1.6)


def paper():
    """Folha que vira."""
    sweep = shaped(band(noise(0.26, 15), 3100, 0.8), [(0, 0), (0.03, 0.9), (0.09, 0.35), (0.16, 1.0), (0.26, 0)])
    wave("S_UI_Paper", mix((0, sweep), (0.02, gain(shaped(band(noise(0.2, 17), 1200, 0.9), [(0, 0), (0.05, 0.7), (0.2, 0)]), 0.6))), 0.4, 1.1)


for make in (open_, close, move, confirm, refuse, paper):
    make()
