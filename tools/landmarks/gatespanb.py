"""The Golden Gate Bridge from there to the tower (goldengate.py)."""
from goldengate import *

FAR = True
S0, S1 = 42 * PANEL, TOWER - 11


def build(B):
    at = Piece((S0 + S1) / 2); stiffening(B, at, S0, S1); hangers(B, at, S0, S1)
