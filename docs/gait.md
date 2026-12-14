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
  "froudePermille": 250      // optional walking Froude number, 50..1000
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

Reach limit: every stance target must stay within 97 % of its chain length from the
hip (hip raised by the bob, shifted by the sway). The walk first lowers the body by up to
8 % of `L` (`crouchUm`) to lengthen the reach. If the stride is still too long it is
capped, `"reachLimited": true` is set and the cadence rises instead: the speed always
stays the Froude speed `v`, and `T = stride / v`. The earth deer crouches about 7 % and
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
