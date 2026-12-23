"""Writes the models of the Landmarks layer; the format is told in pack.py."""
import struct
import zlib

import numpy as np

from kit import STUFFS
from stuffs import SIZE

PERIOD = np.array([SIZE[n] for n in STUFFS])


def parts(k, f):
    """For each point the first point of the piece it hangs together with."""
    par = np.arange(k)
    while True:
        q = par.copy(); lo = par[f].min(1)
        for i in range(3):
            np.minimum.at(q, f[:, i], lo)
        q = q[q]
        if (q == par).all():
            return par
        par = q


def write(path, p, n, uv, c, m, f, coarse=False):
    # what one face lies on begins near zero, so that sixteen bits reach
    par = parts(len(p), f); hi, lo = np.full((len(p), 2), -np.inf), np.full((len(p), 2), np.inf); np.maximum.at(hi, par, uv); np.minimum.at(lo, par, uv); long = (hi - lo)[par].max(1) > 110
    if long.any():      # a wall of a hundred metres and more is cut into pieces, each with its own points
        big = long[f[:, 0]]; t = f[big]; V = np.concatenate([p, n, uv, c], 1)[t]; M = m[t[:, 0]]
        while (cut := np.ptp(V[:, :, 6:8], axis=1).max(1) > 100).any():
            W, w = V[cut], M[cut]; e = np.stack([np.abs(W[:, (k + 1) % 3, 6:8] - W[:, k, 6:8]).max(1) for k in range(3)], 1).argmax(1); r = np.arange(len(W)); A, B, C = W[r, e], W[r, (e + 1) % 3], W[r, (e + 2) % 3]; H = (A + B) / 2; V = np.concatenate([V[~cut], np.stack([A, H, C], 1), np.stack([H, B, C], 1)]); M = np.concatenate([M[~cut], w, w])
        V = V.reshape(-1, V.shape[2]); f = np.concatenate([f[~big], len(p) + np.arange(len(V)).reshape(-1, 3)]); p, n, uv, c = (np.concatenate([x, y]) for x, y in ((p, V[:, :3]), (n, V[:, 3:6]), (uv, V[:, 6:8]), (c, V[:, 8:]))); m = np.concatenate([m, np.repeat(M, 3)]); used = np.unique(f); at = np.zeros(len(p), int); at[used] = np.arange(len(used)); f = at[f]; p, n, uv, c, m = (x[used] for x in (p, n, uv, c, m)); par = parts(len(p), f)
    period = PERIOD[m]; first = np.full((len(p), 2), np.inf)
    np.minimum.at(first, par, uv); uv = uv - np.floor(first[par] / period[:, None]) * period[:, None]; assert uv.max() < 127, (path, uv.max())
    lo, hi = p.min(0), p.max(0); mid, half = (lo + hi) / 2, np.maximum((hi - lo) / 2, 1e-3); q = np.clip(np.rint(((p - mid) / half + 1) * 32767.5), 0, 65535).astype('<u2')
    a = np.zeros((len(p), 20), np.uint8); a[:, 0:6] = q.view(np.uint8).reshape(-1, 6); a[:, 6] = m; a[:, 7] = np.clip(c[:, 3] * 255, 0, 255); a[:, 8:11] = np.clip(np.rint(n * 127 + 128), 0, 255); a[:, 12:15] = np.rint(np.sqrt(np.clip(c[:, :3], 0, 1)) * 255); a[:, 16:20] = np.rint(uv * 512).astype('<u2').view(np.uint8).reshape(-1, 4)
    if coarse:      # numbers no finer than half a centimetre and the eye need: a sixth of the file less
        k = np.maximum(np.rint(.005 / (half / 32767.5)), 1).astype(int); q = np.minimum((q.astype(int) + k // 2) // k * k, 65535).astype('<u2'); a[:, 0:6] = q.view(np.uint8).reshape(-1, 6); a[:, 7] &= 0xf0
        a[:, 8:11] = np.minimum((a[:, 8:11].astype(int) + 4) // 8 * 8, 255); a[:, 12:15] = np.minimum((a[:, 12:15].astype(int) + 2) // 4 * 4, 255); a[:, 16:20] = (np.rint(uv * 64).astype(int) * 8).astype('<u2').view(np.uint8).reshape(-1, 4)
    a, back = np.unique(a, axis=0, return_inverse=True); f = back.reshape(-1)[f]; f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    order = np.full(len(a), -1); seen, at = np.unique(f.ravel(), return_index=True); order[seen[np.argsort(at)]] = np.arange(len(seen)); b = np.empty((len(seen), 20), np.uint8); b[order[seen]] = a[seen]; f = order[f]      # points in the order they are met
    raw = b'GLMK' + struct.pack('<II7f', len(b), f.size, *mid, *half, float(hi[2])) + b''.join(b[:, i:j].tobytes() for i, j in ((0, 8), (8, 12), (12, 16), (16, 20))) + f.astype('<u4').tobytes(); z = zlib.compress(raw, 9); open(path, 'wb').write(z); return len(b), len(f), len(z)
