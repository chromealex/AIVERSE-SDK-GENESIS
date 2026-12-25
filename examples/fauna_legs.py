"""Procedural ungulate limbs and a flat-ground reference walk for offline GLB export."""
import math
import numpy as np


# Order of successive footfalls. R faces the camera when viewing the +Z side.
_CHAINS = (("rearR", False, 1), ("frontR", True, 1),
           ("rearL", False, -1), ("frontL", True, -1))
_STANCE = .75
_FRAMES = 96


def _names(prefix, front):
    parts = ("shoulder", "elbow", "carpus") if front else ("hip", "stifle", "hock")
    return [prefix+"_"+part for part in (*parts, "fetlock", "hoof")]


def _joints(traits, front, side):
    length = traits["legMm"]/1000
    x = (.5 if front else -.5)*traits["trunkMm"]/1000
    z = side*.279*traits["widthMm"]/1000
    # In the rest pose the elbow points caudally and the stifle cranially.
    offsets = np.array([(0., 1.), (-.12, .695), (.008, .398), (-.019, .148), (.029, .063)]
                       if front else
                       [(0., 1.), (.150, .678), (-.149, .422), (-.108, .148), (-.06, .063)])
    offsets[:, 0] -= side*np.array([0., .004, .028, .071, .071])
    return np.column_stack((x+length*offsets[:, 0], length*offsets[:, 1], np.full(5, z)))


def _smooth_rows(keys, steps=4):
    """Cubic cross-section interpolation, with no overshoot at narrow joints."""
    a = np.array(keys)
    delta = np.diff(a, axis=0)
    slope = np.zeros_like(a)
    slope[0], slope[-1] = delta[0], delta[-1]
    d, e = delta[:-1], delta[1:]
    slope[1:-1] = np.where(d*e > 0, np.sign(d)*np.minimum(abs(d), abs(e)), 0.)
    t = np.arange(steps)[None, :, None]/steps
    q = a[:-1, None]+delta[:, None]*t*t*(3-2*t)
    q += t*(1-t)*((1-t)*slope[:-1, None]-t*slope[1:, None])
    return np.vstack((q.reshape(-1, a.shape[1]), a[-1]))


def _bind(parent, names, h, depth_ratio):
    # Blend only near pivots. Keep the whole rim inside the torso attached to it.
    for i, (pivot, span) in enumerate(((1.04, .20*depth_ratio), (.69, .092),
                                       (.412, .055), (.148, .037), (.063, .017))):
        if h >= pivot+span:
            return parent
        if h > pivot-span:
            t = (pivot+span-h)/(2*span)
            u = t*t*(3-2*t)
            return {parent:1-u, names[i]:u}
        parent = names[i]
    return parent


def _limb(mesh, traits, front, side, p, parent, names):
    length = p[0, 1]
    depth, width = traits["depthMm"]/1000, traits["widthMm"]/1000
    web = traits["webPermille"]/1000
    # The long bones carry a narrow cannon and a tapered pair of tendons.
    # Proximal mass follows the torso even in a short-legged phenotype.
    unit = (.66*length+.34*depth)*traits["limbPermille"]/1000
    ankle = unit*(1+.17*web)
    hip, bend, wrist, fetlock, hoof = p[:, 0]
    z = p[0, 2]
    # height, fore-aft centre, sagittal and lateral radii, offset toward the flank
    if front:
        keys = [
            (length+.35*depth, hip-.08*depth, .048*depth, .055*width, -.055*width),
            (length+.21*depth, hip-.07*depth, .167*depth, .157*width, -.008*width),
            (length+.05*depth, hip, .216*depth, .220*width, .009*width),
            (length-.085*depth, hip+.014*depth, .211*depth, .211*width, .018*width),
            (.80*length, .50*hip+.50*bend, .162*depth, .168*width, .013*width),
            (.72*length, bend+.038*length, .109*depth, .123*width, .005*width),
            (.672*length, bend+.008*length, .066*unit, .056*unit, .002*width),
            (.606*length, bend+.043*length, .063*unit, .048*unit, 0.),
            (.505*length, wrist-.051*length, .046*unit, .034*unit, 0.),
            (.442*length, wrist-.014*length, .033*unit, .025*unit, 0.),
            (.403*length, wrist-.007*length, .039*unit, .032*unit, 0.),
            (.37*length, wrist, .031*unit, .027*unit, 0.)]
    else:
        keys = [
            (length+.37*depth, hip, .064*depth, .055*width, -.066*width),
            (length+.24*depth, hip-.036*depth, .216*depth, .184*width, -.012*width),
            (length+.045*depth, hip-.014*depth, .307*depth, .231*width, .006*width),
            (length-.072*depth, hip+.014*depth, .309*depth, .227*width, .015*width),
            (.797*length, hip+.045*length, .275*depth, .215*width, .014*width),
            (.705*length, bend-.075*length, .205*depth, .161*width, .011*width),
            (.664*length, bend-.071*length, .131*depth+.057*unit, .124*width, .007*width),
            (.622*length, bend-.091*length, .065*depth+.092*unit, .073*unit, .003*width),
            (.566*length, hip-.009*length, .109*unit, .061*unit, 0.),
            (.492*length, wrist+.053*length, .068*unit, .041*unit, 0.),
            (.449*length, wrist+.006*length, .055*unit, .032*unit, 0.),
            (.418*length, wrist-.003*length, .045*unit, .034*unit, 0.),
            (.365*length, wrist+.011*length, .031*unit, .024*unit, 0.)]
    keys.extend([
        (.322*length, .74*wrist+.26*fetlock, .026*unit, .021*unit, 0.),
        (.217*length, .27*wrist+.73*fetlock, .023*unit, .018*unit, 0.),
        (.173*length, fetlock, .026*unit, .022*unit, 0.),
        (.148*length, fetlock-.006*length, .034*ankle, .028*ankle, 0.),
        (.124*length, fetlock+.005*length, .029*ankle, .023*ankle, 0.),
        (.095*length, .46*fetlock+.54*hoof, .024*ankle, .023*ankle, 0.),
        (.074*length, hoof-.009*length, .030*ankle, .031*ankle, 0.),
        (.058*length, hoof, .033*ankle, .033*ankle, 0.),
        (.036*length, hoof, .023*ankle, .017*ankle, 0.)])
    rows = _smooth_rows(keys)
    y, x, rx, rz, out = rows.T[:, :, None]
    if traits.get("predator"):
        # Fill out the forearm and hock down to the paw.
        bulk = 1+.68*np.clip((.7-y/length)*3,0,1)
        rx,rz = rx*bulk,rz*bulk
    a = np.arange(28)*np.pi/14
    # Asymmetric muscle lobes fade into the two shallow ridges of the cannon.
    flesh = np.clip((y/length-.45)*4, 0, 1)
    sculpt = 1+.067*flesh*np.cos(3*a+.65*y/length)+.044*(1-flesh)*np.cos(4*a)
    rings = np.stack((x+rx*sculpt*np.cos(a), np.broadcast_to(y, sculpt.shape),
                      z+side*(out+rz*sculpt*np.sin(a))), axis=2)
    joints = [_bind(parent, names, row[0]/length, depth/length) for row in rows]
    cuff = (len(keys)-8)*4
    mesh.grid("coat", rings[:cuff+1], joints[:cuff+1])
    lower = "coat" if traits.get("predator") else "cream" if web < .5 else "dark"
    mesh.grid(lower, rings[cuff:], joints[cuff:])


def _foot(mesh, traits, p, names):
    x, _, z = p[-1]
    l = p[0, 1]
    web = traits["webPermille"]/1000
    w = (.66*l+.34*traits["depthMm"]/1000)*traits["limbPermille"]/1000
    if traits.get("predator"):
        # A padded paw and four toes on the existing terminal foot joint.
        mesh.ellipsoid("coat",[x,.055*l,z],[.066*w,.054*l,.052*w],names[4])
        for digit in (-1.5,-.5,.5,1.5):
            forward=(.079-.014*abs(digit))*w
            mesh.ellipsoid("dark",[x+forward,.029*l,z+digit*.032*w],
                           [.037*w,.029*l,.018*w],names[4])
        return
    # Split, slightly flared toes with a bevel above the sole. Coastal feet
    # have a third digit and a low skin bridge joining the splayed toes.
    angles = np.arange(28)*np.pi/14
    f = np.cos(angles)
    g = np.sin(angles)
    digits = (-1, 0, 1) if web > .5 else (-1, 1)
    for sign in digits:
        shape = _smooth_rows([
            (.068, -.005, .012, .008), (.061, 0, .029, .015),
            (.047, .004, .039, .017), (.019, .013, .052, .019),
            (.005, .017, .054, .019), (0., .018, .050, .018),
            (0., .018, .034, .012), (.002, .018, .001, .0005)], 3)
        h, center, rx, rz = shape.T[:, :, None]
        along = center+rx*f
        toe = along*w*(1+.73*web)
        splay = .018+web*.019+(.004+.013*web)*f*rx/.054
        cross = sign*splay+rz*(1-.12*f)*g
        mesh.grid("hoof", np.stack((x+toe, np.broadcast_to(h*l, along.shape), z+w*cross), axis=2), names[4])
    if len(digits)==3:
        # Use a shallow web behind the tips. Its rim clears the sole plane.
        mesh.ellipsoid("dark", [x+.029*w,.025*l,z], [.059*w,.019*l,.052*w], names[4])
    # Small paired accessory claws at the rear of the fetlock.
    for sign in (-1, 1):
        mesh.ellipsoid("hoof", [p[3, 0]-.030*w,.126*l,z+sign*.012*w],
                       [.009*w,.017*l,.007*w], names[3])


# GPU-TWIN: exempt — bounded offline authoring of one skinned GLB.
def legs(mesh, traits):
    """Emit the legs and return bone, parent and absolute rest pivot triples in metres."""
    joints = []
    for prefix, front, side in _CHAINS:
        parent = "chest" if front else "pelvis"
        names = _names(prefix, front)
        positions = _joints(traits, front, side)
        joints.extend(zip(names, [parent]+names[:-1], positions))
        _limb(mesh, traits, front, side, positions, parent, names)
        _foot(mesh, traits, positions, names)
    return joints


def _rotate(vector, angle):
    x, y = vector
    co, si = np.cos(angle), np.sin(angle)
    return np.column_stack((x*co-y*si, x*si+y*co))


def _angles(p, offset, lift, front):
    """Solve elbow/stifle in the sagittal plane with the hoof on a prescribed track."""
    v = np.diff(p, axis=0)
    # Fold the carpus behind the elbow on pickup. The hock folds forwards.
    cannon = np.arctan2(offset[:, 0], .85*p[0, 1]) + (-.35 if front else .20)*lift
    target = p[3]-p[0]+offset-_rotate(v[2], cannon)
    d = np.linalg.norm(target, axis=1)
    a, b = np.linalg.norm(v[:2], axis=1)
    if np.any((d<=abs(a-b)) | (d>=a+b)):
        raise ValueError("Unreachable carpus or hock")
    axis = target/d[:, None]
    pole = np.column_stack((-axis[:, 1], axis[:, 0]))
    along = (a*a-b*b+d*d)/(2*d)
    height = np.sqrt(a*a-along*along)
    mid = axis*along[:, None]+pole*height[:, None]*(-1 if front else 1)
    upper = np.arctan2(mid[:, 1], mid[:, 0])-math.atan2(v[0, 1], v[0, 0])
    lower = np.arctan2(target[:, 1]-mid[:, 1], target[:, 0]-mid[:, 0])-math.atan2(v[1, 1], v[1, 0])
    # Cancel cannon tilt at the pastern, pitch the toe only in swing.
    return np.column_stack((upper, lower-upper, cannon-lower, -cannon, -.12*lift))


def _walk(traits, joints):
    length = traits["legMm"]/1000
    gravity = traits["gravityMilliG"]/1000
    web = traits["webPermille"]/1000
    period = 4*math.sqrt(length/(9.81*gravity))*(1+.18*web)
    travel = length*(.29-.055*web)
    cycle = np.arange(_FRAMES+1)/_FRAMES
    rest = {name:xyz[:2] for name, _, xyz in joints}
    contacts = np.zeros(len(cycle), dtype=int)
    max_length_error = max_stance_error = 0.
    rotations, limits = {}, {}
    for i, (prefix, front, _) in enumerate(_CHAINS):
        names = _names(prefix, front)
        p = np.array([rest[name] for name in names])
        phase = (cycle-i/4)%1
        stance = phase<=_STANCE
        contacts += stance
        t = np.clip((phase-_STANCE)/(1-_STANCE), 0, 1)
        # Match the rearward velocity at liftoff and landing for a smooth loop.
        swing = -.5+t*t*(3-2*t)-(1-_STANCE)/_STANCE*t*(1-t)*(1-2*t)
        dx = travel*np.where(stance, .5-phase/_STANCE, swing)
        lift = np.sin(np.pi*t)**2
        # Mirror the walking paths despite the staggered static presentation.
        other = _names(prefix[:-1]+("L" if prefix[-1]=="R" else "R"), front)[-1]
        dx += (rest[other][0]-p[-1, 0])/2
        offset = np.column_stack((dx, length*(.10+.025*web)*lift))
        local = _angles(p, offset, lift, front)
        for name, theta in zip(names, local.T):
            q = np.zeros((len(theta), 4))
            q[:, 2], q[:, 3] = np.sin(theta/2), np.cos(theta/2)
            rotations[name] = q
            limits[name] = np.round(np.degrees([theta.min(), theta.max()]), 2).tolist()

        # Forward check the baked keys against a floor moving at constant speed.
        end = p[0].copy()
        for v, theta in zip(np.diff(p, axis=0), np.cumsum(local, axis=1).T):
            nxt = end+_rotate(v, theta)
            error = abs(np.linalg.norm(nxt-end, axis=1)-np.linalg.norm(v))
            max_length_error = max(max_length_error, error.max())
            end = nxt
        slip = (end-p[-1]-offset)[stance]
        max_stance_error = max(max_stance_error, np.linalg.norm(slip, axis=1).max())

    stride = travel/_STANCE
    metrics = dict(cycleSeconds=period, strideMm=stride*1000,
                   speedMmPerSecond=1000*stride/period, stanceFraction=_STANCE,
                   footfallOrder=[prefix for prefix, _, _ in _CHAINS],
                   minContacts=int(contacts.min()), maxStanceErrorMm=float(1000*max_stance_error),
                   maxLengthErrorMm=float(1000*max_length_error),
                   peakEqualShareNPerKg=9.81*gravity/int(contacts.min()),
                   hingeAxis=[0, 0, 1], sampledLocalDegrees=limits)
    return cycle*period, rotations, metrics


def gait_clip(traits, joints):
    """One in-place walk. Return key times, no translations and local XYZW rotations."""
    times, rotations, _ = _walk(traits, joints)
    return times, {}, rotations


def locomotion(traits, joints):
    """Kinematics and equal-share vertical support estimate at the sampled keys."""
    return _walk(traits, joints)[2]
