"""The Golden Gate Bridge from the tower to the first pylons on land (goldengate.py)."""
from goldengate import *

FAR = True
S0, S1 = TOWER + 11, PYLON - 6


def build(B):
    at = Piece((S0 + S1) / 2); stiffening(B, at, S0, S1); hangers(B, at, S0, S1 + 9)
