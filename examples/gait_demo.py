"""Synthetic biped, hexapod and octopod animated by the native `gait` method.

Each creature is a few ellipsoid body segments and tube legs skinned to a plain
skeleton (root, body, optional head, legs) with flat PBR colours. The rigs are
illustrative: proportions are chosen for readable motion, not measured anatomy.
"""
import argparse
import json
from pathlib import Path
import numpy as np
from bake import require
from fauna_mesh import Mesh, encode
import gait


COLOURS = dict(skin=[196, 150, 118], cloth=[64, 86, 120], shell=[46, 92, 52], chitin=[58, 44, 30],
               spider=[88, 70, 58], leg=[40, 32, 28], eye=[16, 12, 10])


def material(name):
    base = ((np.asarray(COLOURS[name], float)/255)**2.2).tolist()
    pbr = dict(baseColorFactor=base+[1.], metallicFactor=0., roughnessFactor=.3 if name=="eye" else .7)
    return dict(name=name, pbrMetallicRoughness=pbr, doubleSided=True), {}


def limb(mesh, kind, parent, names, points, radius):
    """A tube through the chain. Each segment follows its proximal bone, blended at joints."""
    p = np.asarray(points, float)
    centers, rings, radii = [], [], []
    for i in range(len(p)-1):
        last = i==len(p)-2
        for t in np.linspace(0, 1, 9 if last else 8, endpoint=last):
            centers.append(p[i]+(p[i+1]-p[i])*t)
            near = names[i-1] if i else parent
            w = np.clip((t+.2)/.4, 0, 1)
            rings.append({near: 1-w, names[i]: w} if w<1 else names[i])
            radii.append(radius[i]+(radius[i+1]-radius[i])*t)
    # A closed tip, then a knuckle on every inner joint to hide the crease.
    radii[-1] *= .3
    mesh.tube(kind, centers, np.asarray(radii), rings)
    for i in range(1, len(p)-1):
        mesh.ellipsoid(kind, p[i], [radius[i]*1.08]*3, names[i])


def biped():
    """Two legs of thigh, shank and foot. The toe tip is the ground contact."""
    mesh = Mesh()
    hip = .92
    rig = [("root", None, [0, 0, 0]), ("body", "root", [0, hip, 0]),
           ("chest", "body", [0, hip+.32, 0]), ("head", "chest", [.02, hip+.68, 0])]
    mesh.ellipsoid("cloth", [0, hip+.05, 0], [.13, .14, .19], "body", np.eye(3)[[1, 0, 2]])
    mesh.ellipsoid("skin", [0, hip+.36, 0], [.27, .15, .2], {"body": .3, "chest": .7}, np.eye(3)[[1, 0, 2]])
    mesh.ellipsoid("skin", [.02, hip+.68, 0], [.11, .13, .1], "head")
    mesh.ellipsoid("eye", [.115, hip+.71, .04], [.015]*3, "head")
    mesh.ellipsoid("eye", [.115, hip+.71, -.04], [.015]*3, "head")
    legs = []
    for side, tag in ((1, "R"), (-1, "L")):
        names = [f"leg{tag}_{part}" for part in ("hip", "knee", "ankle", "toe")]
        z = side*.11
        points = [[0, hip, z], [.05, .5, z], [-.02, .085, z], [.15, 0, z]]
        rig += list(zip(names, ["body"]+names[:-1], points))
        limb(mesh, "cloth", "body", names, points, [.075, .055, .04, .03])
        mesh.ellipsoid("cloth", [.05, .035, z], [.11, .035, .045], {names[2]: 1.})
        legs.append(names)
    return mesh, rig, legs, dict(head="head")


def splayed(mesh, rig, width, parts, mount, reach, heights, kind, radius):
    """Lateral legs: pivots on the body edge, knee high, tips far out on the ground."""
    legs = []
    for side, tag in ((-1, "L"), (1, "R")):
        for k, (x, angle) in enumerate(mount):
            names = [f"{tag}{k+1}_{part}" for part in parts]
            along = np.array([np.cos(angle), 0, side*np.sin(angle)])
            base = np.array([x, 0, side*width/2])
            points = [base+along*d+[0, y, 0] for d, y in zip(np.cumsum([0, *reach]), heights)]
            rig += list(zip(names, ["body"]+names[:-1], points))
            limb(mesh, kind, "body", names, points, radius)
            legs.append(names)
    return legs


def hexapod():
    """An insect: head, thorax and abdomen, three coxa-femur-tibia legs a side."""
    mesh = Mesh()
    h = .1
    rig = [("root", None, [0, 0, 0]), ("body", "root", [0, h, 0]),
           ("head", "body", [.11, h+.01, 0]), ("abdomen", "body", [-.07, h+.01, 0])]
    mesh.ellipsoid("shell", [0, h, 0], [.075, .04, .05], "body")
    mesh.ellipsoid("shell", [.12, h+.012, 0], [.035, .03, .034], "head")
    mesh.ellipsoid("shell", [-.15, h+.02, 0], [.1, .05, .065], "abdomen")
    for z in (-.022, .022):
        mesh.ellipsoid("eye", [.145, h+.025, z], [.012]*3, "head")
    mount = [(.045, np.radians(55)), (0., np.radians(90)), (-.045, np.radians(125))]
    legs = splayed(mesh, rig, .09, ("coxa", "femur", "tibia", "tip"), mount, [.03, .09, .13],
                   [h, h+.01, h+.06, 0], "chitin", [.014, .011, .008, .005])
    return mesh, rig, legs, dict(head="head", tail="abdomen")


def octopod():
    """A spider: cephalothorax and abdomen, four legs a side of four segments."""
    mesh = Mesh()
    h = .09
    rig = [("root", None, [0, 0, 0]), ("body", "root", [0, h, 0]),
           ("abdomen", "body", [-.08, h+.01, 0])]
    mesh.ellipsoid("spider", [0, h, 0], [.07, .04, .06], "body")
    mesh.ellipsoid("spider", [-.15, h+.03, 0], [.1, .075, .085], "abdomen")
    for x, z in ((.06, .015), (.06, -.015), (.055, .035), (.055, -.035)):
        mesh.ellipsoid("eye", [x, h+.03, z], [.008]*3, "body")
    mount = [(.04, np.radians(35)), (.015, np.radians(70)), (-.015, np.radians(110)), (-.04, np.radians(145))]
    legs = splayed(mesh, rig, .12, ("coxa", "femur", "tibia", "metatarsus", "tip"), mount,
                   [.025, .1, .08, .09], [h, h+.012, h+.075, h+.025, 0], "leg", [.012, .01, .008, .006, .004])
    return mesh, rig, legs, dict(tail="abdomen")


CREATURES = dict(biped=biped, hexapod=hexapod, octopod=octopod)


def make(name, bridge, gravity, requests=None):
    mesh, rig, legs, extra = CREATURES[name]()
    rig = [(bone, parent, np.asarray(p, float)) for bone, parent, p in rig]
    request = gait.rig_request(rig, legs, gravity, **extra)
    if requests is not None:
        (requests/f"{name}.request.json").write_text(json.dumps(request, indent=1))
    reply = gait.solve(bridge, request)
    recipe = dict(lineage=name, experiment="gait-demo", gravityMilliG=gravity, gait=gait.summary(reply))
    blob, size = encode(mesh, rig, gait.clips(reply), material, recipe)
    return blob, size, recipe


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path, help="Native specimens0 or specimens1 harness")
    parser.add_argument("output", type=Path, help="Directory for biped.glb, hexapod.glb and octopod.glb")
    parser.add_argument("--gravity", type=int, default=1000, help="Surface gravity in milli-g")
    parser.add_argument("--requests", type=Path, help="Also write the gait request JSON sent for each creature")
    parser.add_argument("--only", choices=sorted(CREATURES), action="append")
    args = parser.parse_args()
    require(50<=args.gravity<=10000, "Expected gravity between 50 and 10000 milli-g")
    args.output.mkdir(parents=True, exist_ok=True)
    if args.requests:
        args.requests.mkdir(parents=True, exist_ok=True)
    for name in args.only or CREATURES:
        blob, size, recipe = make(name, args.bridge, args.gravity, args.requests)
        (args.output/f"{name}.glb").write_bytes(blob)
        info = recipe["gait"]
        print(name, info["pattern"], f'{info["cycleUs"]/1e6:.3f} s', f'{info["speedUmPerSecond"]/1e6:.3f} m/s',
              len(blob), flush=True)


if __name__=="__main__":
    main()
