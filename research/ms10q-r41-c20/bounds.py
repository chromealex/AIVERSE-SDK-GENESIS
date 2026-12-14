"""Conservative lower bound for the preregistered axis-aligned short case."""
from fractions import Fraction as F
from math import ceil

# Millimetres. The inscribed square avoids relying on approximations of pi.
length = F(1,4)
radius = 8
side = 11
assert 2*F(side,2)**2 < radius**2
# R4 config encloses the axial extent plus outward-rounded radius padding.
# At depth 9 even the lower span bound still exceeds length/4.
assert 2*(2*radius+length)/512 > length/4
# At depth >=10 the dyadic width is below 0.032 mm, including rounding.
maximum = F(32,1000)
assert F(32501,1000)/1024 < maximum
lower = ceil(side**2*length/maximum**3)
assert lower > 250000
print("minimum interior-covering leaves",lower)

# At phase 1/4, half-grid probes stay outside both short flat caps.
h = F(325,10)/32
assert h/4 > length/2
print("quarter-phase clearance mm",float(h/4-length/2))
