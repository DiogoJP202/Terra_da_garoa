"""Gera os sons do cenário da fundação, até chegarem os do Felipe.

Uso: python make_sounds.py
Escreve um .wav por som nesta pasta. Usa os ingredientes de ../Creature/make_sounds.py.
"""
import importlib.util
import os

HERE = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location("creature_sounds", os.path.join(HERE, "..", "Creature", "make_sounds.py"))
S = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(S)


def wave(name, samples, peak, drive=0.0):
    S.save(name, samples, peak, drive, HERE)


def punch_clock():
    """Relógio de ponto: a alavanca desce, o carimbo bate e a campainha responde."""
    lever = S.struck(0.12, [(190, 1.0, 0.028), (420, 0.6, 0.018), (1180, 0.3, 0.008)])
    stamp = S.mix((0, S.struck(0.2, [(140, 1.0, 0.045), (310, 0.7, 0.030), (760, 0.4, 0.014)])), (0, S.gain(S.fade(S.low(S.noise(0.1, 21), 1600), 0.014), 1.5)))
    bell = S.struck(0.9, [(1870, 1.0, 0.24), (2790, 0.5, 0.17), (4630, 0.25, 0.08)])
    wave("S_PunchClock", S.mix((0, S.gain(lever, 0.6)), (0.16, stamp), (0.2, S.gain(bell, 0.45))), 0.5, 1.4)


def drawer():
    """Gaveta de aço: corre no trilho, com as pastas balançando, e bate no fim."""
    slide = S.shaped(S.band(S.noise(0.5, 31), lambda t: 520 + 500 * t, 1.6), [(0, 0.2), (0.12, 1.0), (0.42, 0.9), (0.5, 0.2)])
    balls = S.mix(*[(0.03 + i * 0.047, S.gain(S.struck(0.05, [(1240 + 90 * (i % 3), 1.0, 0.007), (2210, 0.5, 0.004)]), 0.16)) for i in range(9)])
    stop = S.struck(0.22, [(118, 1.0, 0.05), (236, 0.7, 0.035), (610, 0.45, 0.02), (1420, 0.2, 0.01)])
    wave("S_Drawer", S.mix((0, S.gain(slide, 1.5)), (0, balls), (0.47, S.gain(stop, 0.9))), 0.5, 1.3)


def lock_turn():
    """Chave ou trinco: raspa, gira e a lingueta recua."""
    scrape = S.shaped(S.band(S.noise(0.16, 33), 2600, 2.5), [(0, 0.2), (0.05, 1.0), (0.16, 0.0)])
    click = S.struck(0.08, [(1650, 1.0, 0.009), (2900, 0.6, 0.005), (420, 0.5, 0.018)])
    bolt = S.struck(0.16, [(205, 1.0, 0.035), (530, 0.6, 0.02), (1380, 0.35, 0.01)])
    wave("S_LockTurn", S.mix((0, S.gain(scrape, 0.8)), (0.17, S.gain(click, 0.7)), (0.27, bolt)), 0.45, 1.2)


def lock_rattle():
    """Alguém força uma porta trancada: três trancos, o último mais fraco."""
    knock = lambda k: S.mix((0, S.struck(0.1, [(165 * k, 1.0, 0.03), (392 * k, 0.7, 0.018), (980 * k, 0.4, 0.009)])), (0, S.gain(S.fade(S.low(S.noise(0.06, 35), 2200), 0.009), 0.8)))
    wave("S_LockRattle", S.mix((0, knock(1.0)), (0.11, S.gain(knock(1.06), 0.85)), (0.25, S.gain(knock(0.96), 0.6))), 0.5, 1.4)


def padlock():
    """O cadeado cede: a mola solta o arco, que balança no ferrolho."""
    snap = S.struck(0.14, [(880, 1.0, 0.02), (2130, 0.8, 0.012), (3420, 0.4, 0.007)])
    swing = S.struck(0.12, [(1520, 1.0, 0.016), (2680, 0.5, 0.009)])
    wave("S_Padlock", S.mix((0, snap), (0.02, S.gain(S.struck(0.12, [(240, 1.0, 0.03)]), 0.7)), (0.19, S.gain(swing, 0.4)), (0.31, S.gain(swing, 0.22))), 0.45, 1.2)


for make in (punch_clock, drawer, lock_turn, lock_rattle, padlock):
    make()
