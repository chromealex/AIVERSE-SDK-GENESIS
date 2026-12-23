"""The three ships of Moynaq that lie apart, south of the line under the lighthouse (see moynaq.py)."""
from moynaq import SHIPS, fleet


def build(B):
    fleet(B, SHIPS[9:], 87., -502., 9)
