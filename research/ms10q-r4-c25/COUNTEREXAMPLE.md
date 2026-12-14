# C1 / C2 / C23 · closed lattice bounds

Reproduction cancellation() in audit.py, with genuine field, union, tree and
refine. Depth 18, step .01/16, i=131072 and h=16. Origin on x equals
−(i+h) step, on y,z equals −.005. Primitive is a z cylinder with flat
ends ±.125, radius .0625 and x offset .0625−4e−15. The lattice right
face lies at 0. Its reconstruction from center plus expanded half-size
is below −9e−15. The support starts near −4e−15. A point at x=−1e−15,
y=z=0 lies inside. All corner values are positive. The observed tree
omits the cell. This is a synthetic C1/C2 API witness, not a package
measurement. The nominal physical gap is tiny but the strict skip
guarantee fails.

Pass actual closed world bounds evaluated with the same lattice
expressions as the samples, or conservatively enlarge by an error
bound that includes the original product and addition. A fixed number
of ulps at the final coordinate cannot bound cancellation. Preserve
the local radius test on the original cell size.
