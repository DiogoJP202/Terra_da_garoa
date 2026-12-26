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


for make in (punch_clock,):
    make()
