# Grazer limbs and reference walk

`examples/fauna_legs.py` builds four skinned limbs for a single grazer using the
dimensions from the GENESIS fauna recipe. The animal faces +X with +Y up. The
rest pose puts the four feet on Y = 0 and staggers the near and far limbs to
make each visible in profile.

The shoulder attaches to `chest` and leads to the elbow, carpus, fetlock and
hoof. The hip attaches to `pelvis` and leads to the stifle, hock, fetlock and
hoof. In profile, the elbow bends backwards and the stifle forwards. Tapered
cross sections shape the thigh, forearm, tendon ridges and the swell around
each joint. The coat follows adjacent bones through blended weights.
`limbPermille` controls thickness. Increasing `webPermille` lengthens and spreads
the toes. Above 500 the model adds a third toe and a low web between the toes.
The surfaces overlap at joins. This mesh is intended for rendering, with no
guarantee that the surface is watertight.

## Using the clip

* `legs(mesh, traits)` appends the limb surfaces and returns 20 triples giving
  the joint name, parent and absolute rest pivot in metres. Call this once.
* `gait_clip(traits, joints)` uses those triples to bake one in-place cycle.
  It returns 97 time keys in seconds, an empty translation map and local XYZW
  rotations about +Z. The first and last poses coincide.
* `locomotion(traits, joints)` reports cycle time, stride, speed, phases,
  observed joint excursions relative to rest and numerical residuals at the
  sampled keys. The angles in `sampledLocalDegrees` describe this clip only.

The right hind foot touches down first, followed by the right forefoot and
the two left feet in the same order, a quarter cycle apart. Each stance lasts
three quarters of a cycle. During stance the hooves move back at constant
speed in body coordinates. To keep stance feet stationary on level ground,
advance the body in +X at `speedMmPerSecond / 1000` metres per second.
During swing the toe pitches down and the leg folds. A two-segment geometric
solve places the elbow or stifle while preserving the upper and lower bone
lengths. Unreachable targets raise an error.

Cycle time scales with the square root of leg length divided by local gravity.
Webbing slows the cycle and shortens the stride. `peakEqualShareNPerKg`
divides gravitational acceleration by the minimum number of feet in contact.
This estimates vertical support per planted foot per kilogram of body mass
assuming equal weight sharing. It does not account for inertia, balance,
tissue stresses, swimming or uneven terrain. The walk is an authored
illustration with a fixed torso. It has no feedback into evolution.

GPU-TWIN exemption applies to this bounded offline export of one specimen and
its optional animation. The exporter adds no runtime locomotion system.

## Verification

Run `python3 tests/fauna_legs.py` with NumPy. The test uses six reference
shapes, including the last living grazer in the locked scenario. It checks
surface triangles, normals, weights, loop closure, joint rotation ranges,
segment lengths, ground contact and stance travel using single-precision
rotation keys. At midpoints between keys, stance pivot positions must remain
within 0.01 mm of the linear track. The test exercises the mesh and animation
arrays before GLB packaging. Runtime playback depends on the viewer.
