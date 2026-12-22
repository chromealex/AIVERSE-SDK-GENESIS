# Procedural gait (`gait` method)

Status: contract for the vertical slice (plan stage 1, module 4). The gait solver is
rig-agnostic: it only needs bone rest positions and which bone chains are legs, so the
offline Python deer rig and the future C++ skeleton share it.

## Conventions

* Metres, +Y up, +X forward (body axis), +Z = creature's right side is `side=+1`
  (matches `examples/fauna_legs.py`). glTF nodes of GENESIS rigs carry only
  translations, so every bone's rest rotation is identity and a local rotation is
  expressed in the parent's (= world-aligned rest) frame.
* All numbers in requests and replies are integers (plugin JSON keeps exact text):
  lengths in micrometres (`Um`), quaternion components scaled by 1e6 (`xyzw1e6`),
  times in microseconds (`Us`), gravity in milli-g.

## Request

```json
{
  "gravityMilliG": 1000,
  "bones": [{"name":"root","parent":"","positionUm":[0,0,0]}, ...],
  "legs": [["rearR_hip","rearR_stifle","rearR_hock","rearR_fetlock","rearR_hoof"], ...],
  "body": "root",            // bone that carries body bob/sway (translation keys)
  "head": "head",            // optional, counter-nod
  "tail": "tail",            // optional, swing
  "frames": 48,              // optional keys per cycle, 16..240
  "froudePermille": 250,     // optional walking Froude number, 50..1000
  "gaits": true,             // optional: faster gaits and transitions (below)
  "massGrams": 300000,       // optional body mass for the gait ladder, 1..1e9
  "actions": true            // optional: Jump, Climb, Dig, Paddle (below)
}
```

Bones are listed parent-first with absolute rest positions. Each leg chain runs from the
hip/shoulder pivot to the last bone, whose rest position is the ground contact point.
Side (sign of z) and front-to-back order are derived from rest positions.
Request size limit: 256 KiB.

## Gait selection (by leg count)

| legs | pattern | duty (stance fraction) |
|------|---------|------------------------|
| 2 | biped walk, L/R at 0, 0.5 | 0.60 |
| 4 | lateral-sequence walk RH, RF, LH, LF at 0, .25, .5, .75 | 0.75 |
| 6 | alternating tripod (L1 R2 L3 / R1 L2 R3) | 0.55 |
| 8 | alternating tetrapod (L1 R2 L3 R4 / R1 L2 R3 L4) | 0.60 |
| other | metachronal wave, rear-to-front per side, sides half a cycle apart | 1-1/k |

## Speed from gravity and size

Hip height `L` = mean rest height of the leg roots. Walking speed follows dynamic
similarity: `v = sqrt(Fr * g * L)` with `Fr = froudePermille/1000` (default 0.25) and
`g = 9.81 * gravityMilliG/1000`. Stride length uses Alexander's relation
`stride = 2.3 * L * Fr^0.3`, period `T = stride / v`. Low gravity gives slower,
longer cycles; big animals walk faster with longer periods. `L` is measured above the
lowest leg tip.

For legs splayed outward by at least half the hip height, the solver reserves
room for the fore-aft part of stance before capping the stride. It brings
the foot toward its hip only when the desired stride needs more reach, by
at most 20 % of the lateral hip-to-tip offset. The foot stays on its side
of the hip. The walk, faster gaits and their transition clips all use the
same lateral track. The original skeleton and rest posture remain unchanged.

Stance targets use 97 % of chain length as the reach limit, including
the vertical and sideways movement of the hip. The walk lowers the body by up to
8 % of `L` (`crouchUm`) to lengthen the reach. If the stride is still too long it is
capped, `"reachLimited": true` is set and the cadence rises. Speed remains at the
Froude speed `v`, and `T = stride / v`. The earth deer crouches about 7 % and
steps faster (its front legs stand at 94 % extension at rest).

Plantigrade feet: on a sagittal chain of three or more segments whose last segment is
closer to horizontal than 45 degrees, the heel peels off over the last 45 % of stance
(the toe stays planted, the foot rolls up to 0.6 rad) and flattens again in mid-swing.
Hooves and splayed insect or spider tarsi are not affected.

`side` is +1 for a tip with z >= 0. `order` is the rank on its side, front (largest hip
x) first. `body` defaults to the root bone; `head` and `tail` may be omitted.

## Reply

```json
{
  "schema": 1, "method": "gait", "pattern": "lateral-walk", "legCount": 4,
  "cycleUs": 1234567, "strideUm": 123456, "speedUmPerSecond": 123456,
  "froudePermille": 250, "dutyPermille": 750, "crouchUm": 0, "reachLimited": false,
  "legs": [{"chain":0,"side":1,"order":0,"phasePermille":0}, ...],
  "clips": [
    {"name":"Walk", "loop":true, "timesUs":[...],
     "rotations":{"bone":[[x,y,z,w],...]}, "translations":{"bone":[[x,y,z],...]}},
    {"name":"WalkRootMotion", ...},   // same as Walk but body bone advances stride per cycle
    {"name":"Idle", ...}
  ],
  "checks": {"maxStanceSlipUm":..., "maxLengthErrorUm":..., "minContacts":..., "unreachable":0}
}
```

`timesUs` starts at 0 and the last key equals the first pose (seamless loop). Translation
keys are absolute local translations (rest offset + motion), rotations are local XYZW.

## Gait ladder (`gaits`)

With `"gaits": true` (C++ `Options::gaits`) the solver also returns every faster gait
the creature can use and the transitions between neighbouring gaits. The walk clips
stay byte-identical.

**Which gaits.** Load = `g * (M / 500 kg)^(1/3)` (peak bone stress grows about as
`g M^(1/3)`); `M` is `massGrams`, or `500 kg/m^3 * L^3` from the hip height.

| legs | load <= 1.6 | load <= 2.6 | heavier |
|------|-------------|-------------|---------|
| 4 | Walk, Trot, Gallop (M > 2 kg) or Bound (M <= 2 kg) | Walk, Amble | Walk |
| 2 | Walk, Run; Hop if M <= 1 kg or g < 0.4 | same | Walk |
| 6, 8, more | Walk, Run | same | Walk |

| gait | pattern | Froude | duty | body |
|------|---------|--------|------|------|
| Trot | diagonal pairs (RH+LF, LH+RF) | 0.9 | 0.45 | dips at mid-stance twice a cycle |
| Gallop | transverse: LH 0, RH .1, LF .4, RF .5 | 3.0 | 0.35 | one dip and +-0.06 rad pitch per cycle |
| Bound | half-bound: hind 0, fore .4/.5 | 2.5 | 0.40 | as gallop |
| Amble | walk footfall order | 0.6 | 0.50 | no flight phase |
| Run (biped) | L/R at 0, .5 | 1.0 | 0.35 | flight phases |
| Hop (biped) | both feet together | 1.0 | 0.40 | one dip and pitch per cycle |
| Run (6+ legs) | the walk's pattern | 0.9 | 0.40 / 0.45 / max(.5, walk-.15) | |

Speed `sqrt(Fr g L)` and stride `2.3 L Fr^0.3` as for the walk; the same reach limit
(with the pitch's hip travel) caps the stride and raises the cadence. Gallop and bound
pitch the body bone about the hips' centroid (its translation keys carry the offset).

**Transitions** `<From>To<To>` (both ways between neighbours, e.g. `WalkToTrot`,
`TrotToWalk`) are non-looping, in place like the other clips, `2*frames+1` keys. One pure
cycle of the old gait, then a blend over N >= 2 cycles (footfall phases slide the short
way round, duty, speed, swing height, bob, pitch and tail follow a smoothstep), then one
pure cycle of the new gait. The first key equals the old gait's first key and the last key
the new gait's first key, so a host plays old gait -> transition -> new gait at a cycle
boundary. Over the clip the host moves the creature at `v(t)`: the old speed for the first
cycle, the smoothstep blend, the new speed for the last cycle. Feet are planned step by step:
a stance foot keeps its floor point while the body moves on (it lifts early if it would
trail beyond either gait's reach); a swing foot follows the cubic Hermite curve that leaves
and meets the ground at ground speed (the steady swing is the same curve).

Reply additions: `"gaits":[{"name","pattern","froudePermille","speedUmPerSecond",
"strideUm","cycleUs","dutyPermille","reachLimited"}...]` (Walk first), `"massGrams"`,
`"loadPermille"`; `clips` gains one per faster gait, then the transitions. `checks` covers
every clip: stance slip of the gaits and transitions is the drift of a stance foot's floor
point (keyed tip plus distance travelled).

`morph export ... --gaits [--mass KG]` writes all of these into the GLB.

## Actions (`actions`)

With `"actions": true` (`Options::actions`, `morph export --actions`) four more clips
follow the others. All are in place; the reply gains
`"actions":{"jumpHeightUm","jumpDistanceUm","jumpAirUs","climbSpeedUmPerSecond","paddleSpeedUmPerSecond"}`.

* **Jump** (non-looping, `2*frames+1` keys): crouch 22 % of hip height, push off with
  constant acceleration, ballistic flight with the feet tucked, land, absorb, stand. Feet
  stay planted on the ground phases (checked). Height `H = min(0.5 m / g, 1.5 L)`: muscle
  work scales with mass, so animals of all sizes jump about the same absolute height, less
  on heavy planets. Air time `2 sqrt(2H/g)`; the host moves the creature `2H` forward
  while it is airborne. The body pitches nose-up at take-off and nose-down at landing,
  as much as the planted legs allow (front hips rise by `arm * sin(pitch)`).
* **Climb** (loop): the walk's footfall order on a surface whose normal the host aligns
  with the creature's up (a wall, a trunk). Body hugs the surface (15 % of hip height
  lower), duty at least 0.8, head up, Froude `0.05/g^2` (power-limited: slower on heavy
  planets). No foot slips (checked as for the walk).
* **Dig** (loop, `1.2 sqrt(L/g)`): the front pair rakes alternately: lift and reach
  forward, rake back 5 % of hip height into the soil, set the foot down where it stood.
  A biped scratches one foot at a time, as birds do, standing on the other. Other feet
  stay planted (checked); body lowered and pitched nose-down about the hips.
* **Paddle** (loop, 1.3 walk cycles): no ground. Each foot traces an oval below the body
  (power stroke back and low, recovery forward and higher), diagonal pairs for four legs,
  the walk's order otherwise; head up, tail sculls. Swim speed 0.4 of the walk.

## Crouch budget (`Options::maxCrouch`, C++ only)

A reach-limited walker first lowers its body up to `maxCrouch` hip heights (default 0.08) to
lengthen the stride, then raises the cadence. Upright walkers set less: the player figure uses 0.03,
which keeps the stance knee nearly straight. Allowed 0..0.25.

## Poses (`Options::poses`, C++ only)

Each `gait::Pose {name, drop, pitch, sway, tremble, trembleHz, period, frames}` adds a
looping clip after everything else: every foot stays at its rest point, the body bone
drops by `drop` hip heights (negative rises), pitches nose-down by `pitch` about the hips,
sways sideways `sway` hip heights once per period, trembles `tremble` hip heights at
`trembleHz` and breathes (2 % of the drop, twice per period). A rise and the pitch's hip
travel are scaled down together to the legs' spare reach (97 % of the chain length).
`src/MorphEmotion.h` uses these for Fear, Threat and Curious.

## Choosing clips by behaviour (`src/Animate.h`, C++ only)

`animate::update(Library, State, Input)` picks what one animal plays each frame from the clips of
its baked body. It is renderer-free (floats, no engine types) and deterministic: the same inputs
give the same samples.

- `Library::from(names, durations, gaitSpeeds, cruise)` reads clip names (the `Walk`, ladder,
  `<A>To<B>`, action, emotion and motion clips above) and the gait speeds the bake wrote
  (`genesis-bake/10` sidecar `gaits`). The version also enters the cache key
  to avoid replaying earlier clips after the reach correction.
- `Input`: `dt`, `speed` (m/s at the baked size), `turn` (rad/s, + = left), `climb` (m/s),
  `medium` (ground / water / air), `mood` (calm / fear / threat / curious), `cruise`,
  and optional `trackSpeed` (m/s in the unscaled rig, negative by default).
- Ground: below 0.15 x cruise the animal stands: `Fear` / `Threat` / `Curious` for a mood, else
  `Idle`. Moving, the rung of the gait ladder comes from speed, with 10 % hysteresis around the
  midpoints between rungs; a change goes one rung at a time and waits for the current cycle to
  end, then plays the baked transition whole and continues the next gait from where it ended.
  A missing transition falls back to a 0.25 s cross-fade. The default clip rate is
  speed / gait speed, clamped to 0.5–2. Native scene bodies select the gait
  using speed divided by the square root of the instance scale. They set
  `Input::trackSpeed` to ground speed divided by scale for steady clip playback.
  This rate can fall below 0.5 so a slowly moving animal covers one scaled
  stride per cycle. The 2× playback cap still applies.
- Broken ground: `Input::action` and `actionT` (`living::Instance::motion`, `motionT`) play `Jump` in step
  with the leap's crouch, flight and landing, `Climb` at the climbing speed and `Dig`.
  `Library::setActions(gravity, hip, walk speed)` finds the clip's take-off, touch-down and climbing speed.
- Water: `Paddle` for walkers; `SwimLeft` / `SwimRight` turning faster than 0.6 rad/s, `Jet` or
  `SwimFast` above 1.5 x cruise, else `Swim` (`Slither` for limbless bodies).
- Air: `Dive` sinking faster than 1 m/s, `BankLeft` / `BankRight` turning faster than 0.5 rad/s,
  `Hover` below 0.3 x cruise, `Soar` level at cruise or faster, else `Flap`; gliders `Glide`,
  `GlideLeft` / `GlideRight`.
- `Sample` gives one or two clips with times and the weight of the first.
- `moodOf(act)` maps `living::Act`: flee -> fear; alert, curious -> curious; stay, guard, stalk,
  display, defend, charge, attack -> threat.

The scenes use it through `Animator` (examples/scene/Creatures.h), which keeps one `State` per
animal and derives turn and climb from its heading and height between frames (smoothed over
0.2 s), with speeds divided by sqrt(scale) for animals larger or smaller than the bake. In
`genesis_wild` (Crowd.h) mood comes from `Instance::act`; the full LOD samples on the CPU and the
baked LODs pass the same clips and weight to the engine (`render::BakedSample`). In `genesis_scene`
grazers show `Fear` while their alarm runs and lie still asleep, hunters `Threat` while they stalk
or chase, fleeing crawlers `Fear`, flyers fly unless perched. CTest `animate`.
