"""The northern approach of the Golden Gate Bridge: pylons, the anchorage in the slope and the viaduct that bends to the hill (goldengate.py)."""
from goldengate import *

FAR = True
MID = -1190.
GROUND = lambda s: float(np.interp(s, [-1416, -1384, -1359, -1330, -1287, -1257, -1228, -1180, -1150, -1120, -1090, -1050, -985], [69, 57, 46, 35, 21, 19, 15.5, 15.5, 17, 21, 26, 36, 38]))


def build(B):
    at = Piece(MID); h = high(-PYLON)
    for s0, s1, x, top in ((-992, -983, 14.35, h + 8.6), (-1093, -1083, 19.2, high(-1088) + 6.)):
        for k in (-1, 1):
            a, b = sorted((k * x, k * (x + 4.4))); pylon(B, at, a, b, s0, s1, GROUND(s0) - 14, top)
    concrete(B, at, -14.35, 14.35, -992, -985, 24, h - 9.2); stiffening(B, at, -992, -979, lamps=False)
    concrete(B, at, -13., 13., -1013, -992, 22, h - 9.2); concrete(B, at, -19., 19., -1083, -1013, 12, high(-1050) - 9.2)
    if B.fine(.3):
        for v in np.arange(-1080, -1015, 7.):
            for k in (-1, 1):
                concrete(B, at, *sorted((k * 19, k * 19.6)), v, v + 1.8, 12, high(-1050) - 10.6)
    concrete(B, at, -19., 19., -1090, -1083, 10, high(-1088) - 9.2)
    stiffening(B, at, -1093, -992); stiffening(B, at, -1390, -1093)
    for v in (-1128, -1172, -1216, -1260, -1304, -1343):
        trestle(B, at, v, GROUND(v) - 1.5)
    concrete(B, at, -13.2, 13.2, -1418, -1389, 40, high(-1392) - .6, top=False); concrete(B, at, -14.4, -13.4, -1418, -1387, 40, high(-1392) + 1.2); concrete(B, at, 13.4, 14.4, -1418, -1387, 40, high(-1392) + 1.2)
