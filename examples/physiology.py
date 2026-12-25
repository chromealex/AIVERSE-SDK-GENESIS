"""Cross-section of a GENESIS consumer, with three investment-dependent systems."""
import argparse
import json
from pathlib import Path
import subprocess
import numpy as np
from bake import require, save_capture
from fauna_coat import png
from fauna_mesh import Mesh, encode, unit
from origin_body import build, bezier, circle, ribbon, X, Y, Z
from origins import WORLDS, materials, noise


TISSUES = {
    "lining": ([74, 39, 49], .64),
    "rim": ([220, 159, 121], .47),
    "digestion": ([233, 152, 49], .36),
    "exchange": ([33, 161, 161], .33),
    "transport": ([188, 41, 46], .29),
}


def section_materials(recipe):
    skin = materials(recipe)

    def material(name):
        if name not in TISSUES:
            return skin(name)
        tone, rough = TISSUES[name]
        rng = np.random.default_rng([recipe["seed"], list(TISSUES).index(name)])
        u, v = np.meshgrid(np.arange(256)/256, np.arange(256)/256)
        cells = noise(rng, u, v, 14)
        fine = noise(rng, u, v, 56)
        fibre = np.sin(2*np.pi*(36*u + .14*cells + .06*fine))
        h = .46*fine + .32*cells + .15*fibre
        dv, du = np.gradient(h)
        normal = unit(np.stack((-du, -dv, np.full_like(h, 1.15)), axis=2))
        textures = dict(baseColorTexture=png(tone + (15*h + 9*cells)[..., None]),
                        normalTexture=png(127.5*(1+normal)))
        pbr = dict(baseColorFactor=[1.]*4, metallicFactor=0., roughnessFactor=rough)
        return dict(name=name, doubleSided=True, pbrMetallicRoughness=pbr), textures
    return material


class Section:
    """Coordinates on the lateral opening. Local depth points to the viewer."""
    def __init__(self, mesh, rig, anatomy):
        self.mesh = mesh
        self.joint = "section0" if anatomy["bilateral"] else "core"
        self.up = unit(Y-.43*Z)
        self.front = np.cross(X, self.up)
        length, width, depth = (anatomy[k+"Mm"]*.001 for k in ("length", "width", "depth"))
        self.center = rig[0][2] + .034*depth*self.up
        self.a = length*(.347 if anatomy["bilateral"] else .339)
        self.b = depth*.317
        self.scale = min(self.a, self.b)
        self.depth = min(depth, width)

    def point(self, x, y, z):
        x, y, z = np.broadcast_arrays(x, y, z)
        return (self.center + x[..., None]*self.a*X + y[..., None]*self.b*self.up +
                z[..., None]*self.depth*self.front)

    def project(self, p):
        p = p-self.center
        return np.stack((p@X/self.a, p@self.up/self.b, p@self.front/self.depth), axis=-1)

    def cut(self):
        # Clip front-facing body tissues only. Retain the complete rig and each
        # appendage, the intake and the sensor stalks at their original anchors.
        edge, borders = [], []
        for material in list(self.mesh.parts):
            keep = []
            for part in self.mesh.parts[material]:
                p, n, uv, faces, joints, stride = part
                anchor = joints[0]
                if isinstance(anchor, str) and not anchor.startswith(("core", "section")):
                    keep.append(part)
                    continue
                q = self.project(p)
                center = q[faces].mean(axis=1)
                inside = (np.hypot(center[:, 0], center[:, 1]) < .987) & (center[:, 2] > 0)
                if material in ("body", "plate"):
                    r = np.hypot(q[:, 0], q[:, 1])
                    edge.append(q[(np.abs(r-1) < .13) & (q[:, 2] > 0)])
                if inside.any():
                    borders.append((p, q, np.unique(faces[~inside])))
                if not inside.all():
                    keep.append((p, n, uv, faces[~inside], joints, stride))
            if keep:
                self.mesh.parts[material] = keep
            else:
                del self.mesh.parts[material]

        # Estimate the height of the cut along the original, corrugated shell.
        # A continuous lip covers the clipped triangle boundaries.
        x, y, z = np.concatenate(edge).T
        a = circle(216)
        u, v = np.cos(a), np.sin(a)
        reach = np.hypot(x-u[:, None], y-v[:, None])
        rim = (z - .74*reach).max(axis=1)
        rim = (np.roll(rim, 1) + 2*rim + np.roll(rim, -1))*.25
        # Seat cut edges in the lip, preserving the original ring layout for
        # tangent generation. The inner fold extends under the uncut shell.
        for points, q, ids in borders:
            x, y, z = q[ids].T
            r = np.hypot(x, y)
            edge = (r < 1.09) & (r > .1) & (z > 0)
            x, y, z, r = x[edge], y[edge], z[edge], r[edge]
            level = np.interp(np.arctan2(y, x), a, rim, period=2*np.pi)
            stretch = np.maximum(1., .99/r)
            z = np.minimum(z, level - .013 + .36*np.maximum(0, r-1))
            points[ids[edge]] = self.point(x*stretch, y*stretch, z)
        t = np.linspace(.002, 1.106, 52)[:, None]
        bowl = -.074 + (rim+.074)*np.minimum(1, t)**4
        bowl += .007*np.sin(46*a+5*t)*t - 1.47*np.maximum(0, t-1)
        self.mesh.grid("lining", self.point(t*u, t*v, bowl), self.joint)
        loop = self.point(u, v, rim)
        loop = np.concatenate((loop, loop[:2]))
        self.mesh.tube("rim", loop, self.scale*.073, self.joint, sides=22)

    def tract(self, value, paired):
        # Connect the intake at the relevant body pole to an expandable chamber.
        start = (1.42, .02, -.03) if paired else (0., 1.48, .17)
        t = np.linspace(0, 1, 41)
        neck = bezier(self.point(*start), self.point(.53, .7, .27),
                      self.point(.43, .40, .245), self.point(.48, .19, .23), t)
        radius = self.scale*(.089+.085*value)
        self.mesh.tube("digestion", neck, radius*(.82+.14*t+.045*np.sin(53*t)), self.joint)
        t = np.linspace(0, 1, 110)
        path = bezier(neck[-1], self.point(.59, -.32, .195),
                      self.point(.39, -.54, .166), self.point(.128, -.355, .19), t)
        swell = np.sin(np.pi*t)**.66
        folds = 4+int(value*12)
        w = radius*(1+.067*np.sin(t*np.pi*2*folds)*swell) * (1+(1.04+value)*swell-.47*t)
        self.mesh.tube("digestion", path, w, self.joint, sides=32)
        # Repeated pleats on the return loop enlarge the visualized surface.
        t = np.linspace(0, 1, 160)
        x = .128-.158*t-.112*np.sin((2+int(5*value))*np.pi*t)*np.sin(np.pi*t)
        y = -.355+.86*t
        z = .19+.053*np.sin(4*np.pi*t)
        tail = self.point(x, y, z)
        self.mesh.tube("digestion", tail, radius*(.71-.19*t), self.joint)
        self.mesh.ellipsoid("digestion", tail[-1], [radius*.54]*3, self.joint)

    def lamellae(self, value):
        # Two ranks of folded plates converge on one longitudinal exchange duct.
        t = np.linspace(0, 1, 33)
        duct = self.point(-.43+.075*t+.04*np.cos(5.1*t), -.43+1.00*t, .173+.056*np.sin(np.pi*t))
        r = self.scale*(.048+.073*value)
        self.mesh.tube("exchange", duct, r*(1-.45*t), self.joint)
        count = 5+int(16*value)
        for i in range(count):
            u = i/(count-1)
            base = duct[round(u*32)]
            for side in (-1, 1):
                reach = (.198 + .197*value)*(.52+.48*np.sin(np.pi*u)**.76)
                delta = side*self.a*reach*X
                tip = base + delta + self.b*(.18-.11*u+.05*np.cos(5*u))*self.up
                arch = self.depth*(.068+.047*value)*self.front
                path = bezier(base, base+.51*delta+arch, tip-.32*delta+arch, tip, t)
                taper = .12+.92*np.sin(np.pi*(t*.90+.10))**.59
                width = self.b*.53*taper/count
                ribbon(self.mesh, "exchange", path, width, .44*width, self.up, self.joint, flutes=4)
                ridge = path+(.48*width)[:, None]*self.front
                self.mesh.tube("exchange", ridge, .20*width, self.joint, sides=8)

    def network(self, value):
        # Branches join the central pump, the exchange sheets and the body wall.
        pump = self.point(-.19, -.45, .279)
        r = self.scale*(.125+.12*value)
        axis = np.stack((X, self.up, self.front), axis=1)
        for side in (-1, 1):
            self.mesh.ellipsoid("transport", pump+side*(.56*X+.18*self.up)*r,
                                r*np.array([.88, 1.21, .94]), self.joint, axis)
        t = np.linspace(0, 1, 61)
        radius = self.scale*(.042+.041*value)
        for sign in (-1, 1):
            a = -.5*np.pi+sign*2.83*t
            x = (.65+.064*np.sin(11*t))*np.cos(a)-.19*(1-t)
            y = .652*np.sin(a)+.202*(1-t)+.058*np.sin(8*t)
            path = self.point(x, y, .279+.035*np.sin(5*t))
            self.mesh.tube("transport", path, radius*(1-.65*t), self.joint)
            for i in np.linspace(6, 55, 4+int(value*9), dtype=int):
                branch = self.point(x[i]*.48, y[i]*.47, .118)
                tangent = (path[i+1]-path[i-1])*1.7
                twig = bezier(path[i], path[i]+tangent, branch+tangent, branch, t[::3])
                size = radius*(1-.55*t[i])
                self.mesh.tube("transport", twig, size*(.61-.5*t[::3]), self.joint, sides=10)
                tip = self.point(x[i]*1.15, y[i]*1.18, -.063)
                vessel = bezier(path[i], path[i]-tangent, tip-tangent, tip, t[::3])
                self.mesh.tube("transport", vessel, size*(.49-.39*t[::3]), self.joint, sides=10)

# GPU-TWIN: exempt — static geometry derived once at export, outside the ECS tick.
def develop(bridge,planet,seed=17):
    request=json.dumps(planet,allow_nan=False,separators=(",",":"))
    recipe=json.loads(subprocess.check_output([Path(bridge).resolve(),request,"--physiology"]))
    require(recipe["schema"]==7 and recipe["experiment"]=="physiology","Expected GENESIS physiology schema 7")
    require(recipe["status"]=="living",f'Consumer extinct at generation {recipe["extinctAt"]}')
    require(0<=seed<2**32,"Expected an unsigned 32-bit pattern seed")
    recipe.update(input=planet,seed=seed)
    mesh=Mesh()
    skeleton=build(mesh,recipe["anatomy"])
    organ = recipe["organs"]
    view = Section(mesh, skeleton, recipe["anatomy"])
    view.cut()
    if organ["digestionMilli"]:
        view.tract(organ["digestionMilli"]*.001, recipe["anatomy"]["bilateral"])
    if organ["exchangeMilli"]:
        view.lamellae(organ["exchangeMilli"]*.001)
    if organ["transportMilli"]:
        view.network(organ["transportMilli"]*.001)
    blob,size=encode(mesh,skeleton,None,section_materials(recipe),recipe)
    return blob,size,recipe


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("output",type=Path)
    group=parser.add_mutually_exclusive_group()
    group.add_argument("--planet",type=json.loads,default={"preset":"earth"})
    group.add_argument("--all",action="store_true")
    parser.add_argument("--bench",type=Path)
    parser.add_argument("--seed",type=int,default=17)
    args=parser.parse_args()
    if args.all:
        args.output.mkdir(parents=True)
    for planet in ([{"preset":k} for k in WORLDS] if args.all else [args.planet]):
        blob,size,recipe=develop(args.bridge,planet,args.seed)
        dest=args.output
        if args.all:
            dest/=planet["preset"]+("" if args.bench else ".glb")
        if args.bench:
            save_capture(blob,size,recipe,args.bench,dest,yaw=.07,framing=[.95*max(size[0],size[1],size[2]*.74),size[1],0])
        else:
            require(dest.suffix.lower()==".glb","Expected a GLB filename")
            with dest.open("xb") as stream:
                stream.write(blob)
        print(recipe["preset"],recipe["generation"],len(blob),flush=True)


if __name__=="__main__":
    main()
