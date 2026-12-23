"""The Golden Gate Bridge from the middle of the main span to 45 panels off (goldengate.py)."""
from goldengate import *

FAR = True
S0, S1 = 0., 42 * PANEL


def build(B):
    at = Piece((S0 + S1) / 2); stiffening(B, at, S0, S1); hangers(B, at, S0, S1)
