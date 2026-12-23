"""The ring of concrete that keeps ships off the south tower of the Golden Gate Bridge (goldengate.py)."""
from goldengate import *

FAR = True


def build(B):
    n = B.round(64, 20); q = lambda a, b: [(a * math.cos(t), b * math.sin(t)) for t in np.linspace(0, 2 * math.pi, n, endpoint=False)]; o, i = q(45.5, 23.6), q(39.5, 17.8)
    B.prism(o, -30, 4.2, 'concrete', STONE, False); B.moulding(o, [(0, 4.2), (.35, 4.3), (.35, 4.9), (0, 5.)], 'concrete', STONE); f = Frame((0, 0, 5.), (1, 0, 0), (0, 1, 0)); B.face(f, o, [i], 0, 'concrete', STONE); B.sides(Frame((0, 0, 0), (1, 0, 0), (0, 1, 0)), i, -30, 5., 'concrete', GREY, True)
