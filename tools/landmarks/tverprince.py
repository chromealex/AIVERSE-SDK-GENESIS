"""Prince Michael of Tver and Anna of Kashin before the western porch of the cathedral: two bronze figures on a low stepped foot of dark granite. The figures are ours, not a cast of the monument."""
import math

from gothic import figure
from kit import ring, srgb

BRONZE, FOOT = srgb('#4a4238'), srgb('#5b4f4a')


def build(B):
    for r, a, b in ((3.2, -.5, .18), (2.7, .18, .36), (2.2, .36, .54), (1.75, .54, .95)):
        B.prism(ring(B.round(40, 8), r), a, b, 'ashlar', FOOT)
    B.prism(ring(B.round(32, 8), 1.6), .95, 1.03, 'copper', BRONZE); figure(B, 'prince', (.1, .62, 1.0), 2.75, math.pi, BRONZE, 'copper'); figure(B, 'princess', (-.1, -.62, 1.0), 2.5, math.pi, BRONZE, 'copper')
