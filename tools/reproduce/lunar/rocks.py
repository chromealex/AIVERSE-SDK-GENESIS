"""Model the lunar stones in Blender and write them to LunarRocks.h.

    blender -b --factory-startup -P rocks.py -- LunarRocks.h [preview.png]

Each stone is a block of breccia: a hull of random corners, broken by a few
planes, with worn edges, chips and pits. The dense model is reduced to five
levels. Positions are in stone radii with the soil line at y = 0. The shape is
illustrative and does not reproduce a catalogued sample. Tested with 5.3.0.
"""
import math
import random
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector, noise
from mathutils.bvhtree import BVHTree

STONES = 8
LEVELS = (20, 44, 110, 270, 760)    # triangles
BURIED = -.30                       # open below this height
SHARP = (180, 75, 50, 50, 60)         # degrees between faces of a hard edge


def block(rng):
    """Hull of a flattened, elongated cloud of corners, cut by planes."""
    mesh = bmesh.new()
    size = Vector((1, rng.uniform(.62, .9), rng.uniform(.6, .85)))
    for _ in range(rng.randint(13, 20)):
        d = Vector((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1))).normalized()
        mesh.verts.new(Vector(d[i] * size[i] for i in range(3)) * rng.uniform(.86, 1.06))
    bmesh.ops.convex_hull(mesh, input=mesh.verts)
    for _ in range(rng.randint(2, 4)):
        n = Vector((rng.gauss(0, 1), rng.gauss(0, 1), rng.uniform(-.2, 1.2))).normalized()
        reach = max(v.co.dot(n) for v in mesh.verts)
        cut = bmesh.ops.bisect_plane(mesh, geom=mesh.verts[:] + mesh.edges[:] + mesh.faces[:],
                                     plane_co=n * reach * rng.uniform(.62, .84), plane_no=n, clear_outer=True)
        rim = [e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge)]
        bmesh.ops.contextual_create(mesh, geom=rim)
    loose = [v for v in mesh.verts if not v.link_faces]
    bmesh.ops.delete(mesh, geom=loose, context="VERTS")
    bmesh.ops.recalc_face_normals(mesh, faces=mesh.faces)
    return mesh


def modify(obj, kind, **settings):
    m = obj.modifiers.new(kind, kind)
    for key, value in settings.items():
        setattr(m, key, value)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=m.name)


def stone(index):
    rng = random.Random(7741 + index)
    mesh = bpy.data.meshes.new(f"stone{index}")
    source = block(rng)
    source.to_mesh(mesh)
    source.free()
    obj = bpy.data.objects.new(mesh.name, mesh)
    bpy.context.collection.objects.link(obj)
    modify(obj, "BEVEL", width=rng.uniform(.03, .075), segments=2, limit_method="ANGLE", angle_limit=math.radians(20))
    modify(obj, "REMESH", mode="VOXEL", voxel_size=.026)
    modify(obj, "SMOOTH", factor=.5, iterations=2)
    seed = Vector((rng.uniform(-50, 50), rng.uniform(-50, 50), rng.uniform(-50, 50)))
    pits = []
    points = [v.co.copy() for v in obj.data.vertices]
    for _ in range(rng.randint(7, 13)):
        pits.append((rng.choice(points), rng.uniform(.05, .17)))
    normals = [v.normal.copy() for v in obj.data.vertices]
    for v, n in zip(obj.data.vertices, normals):
        p = v.co.copy()
        # Broad undulation, stepped fracture and grain. Edges lose more.
        lift = .060 * noise.noise(p * 1.9 + seed)
        ledge = noise.noise(p * 3.1 - seed)
        lift += .034 * (round(ledge * 3) / 3 - .3 * ledge)
        lift += .020 * noise.fractal(p * 7 + seed, 1.0, 2.1, 4)
        for centre, r in pits:
            d = (p - centre).length / r
            if d < 1:
                lift -= .30 * r * (1 - d * d)
        v.co = p + n * lift
    modify(obj, "SMOOTH", factor=.35, iterations=1)
    # Rest on the broadest side with a third below the soil line, y up later.
    low = min(v.co.z for v in obj.data.vertices)
    high = max(v.co.z for v in obj.data.vertices)
    width = max(math.hypot(v.co.x, v.co.y) for v in obj.data.vertices)
    lift = -(low + rng.uniform(.26, .40) * (high - low))
    for v in obj.data.vertices:
        v.co = Vector((v.co.x, v.co.y, v.co.z + lift)) / width
    return obj


def openness(tree, p, n):
    """Share of the sky seen from the point, with the soil as an occluder."""
    side = n.orthogonal().normalized()
    other = n.cross(side)
    free = total = 0
    for i in range(48):
        z = math.sqrt((i + .5) / 48)
        a = i * 2.3999632
        d = (side * math.cos(a) + other * math.sin(a)) * math.sqrt(1 - z * z) + n * z
        total += 1
        if d.z > -.05 and tree.ray_cast(p + n * .012, d, .8)[0] is None:
            free += 1
    return free / total


def level(obj, triangles, sharp, tree):
    copy = obj.copy()
    copy.data = obj.data.copy()
    bpy.context.collection.objects.link(copy)
    mesh = bmesh.new()
    mesh.from_mesh(copy.data)
    bmesh.ops.bisect_plane(mesh, geom=mesh.verts[:] + mesh.edges[:] + mesh.faces[:],
                           plane_co=(0, 0, BURIED), plane_no=(0, 0, -1), clear_outer=True)
    bmesh.ops.triangulate(mesh, faces=mesh.faces)
    mesh.to_mesh(copy.data)
    mesh.free()
    modify(copy, "DECIMATE", ratio=triangles / len(copy.data.polygons), use_collapse_triangulate=True)
    mesh = bmesh.new()
    mesh.from_mesh(copy.data)
    bmesh.ops.triangulate(mesh, faces=mesh.faces)
    bmesh.ops.split_edges(mesh, edges=[e for e in mesh.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > math.radians(sharp)])
    mesh.normal_update()
    mesh.verts.index_update()
    rows = []
    for v in mesh.verts:
        n = v.normal
        shade = openness(tree, v.co, n)
        # Blender is z up. The chart is x east, y up, z south.
        rows.append((v.co.x, v.co.z, -v.co.y, n.x, n.z, -n.y, .45 + .55 * shade))
    faces = [tuple(v.index for v in f.verts) for f in mesh.faces]
    mesh.free()
    bpy.data.objects.remove(copy)
    return rows, faces


def write(path, stones):
    points, indices, table = [], [], []
    for levels in stones:
        for rows, faces in levels:
            table.append((len(points) // 7, len(rows), len(indices) // 3, len(faces)))
            for x, y, z, a, b, c, light in rows:
                points += [round(x * 20000), round(y * 20000), round(z * 20000), round(a * 127), round(b * 127), round(c * 127), round(light * 127)]
            for f in faces:
                indices += f
    def lines(values, width=24):
        return ",\n".join(",".join(map(str, values[i:i + width])) for i in range(0, len(values), width))
    with open(path, "w") as out:
        out.write("// GPU-TWIN: exempt — static presentation meshes, no simulation.\n"
                  "// Written by rocks.py with Blender. Do not edit.\n#pragma once\n#include <cstdint>\n\n"
                  "namespace lunar::flight {\nstruct LunarRocks {\n"
                  f"    static constexpr int stones={len(stones)},levels={len(stones[0])};\n"
                  "    static constexpr float unit=1.f/20000;   // stone radii per position step\n"
                  "    struct Part { uint32_t vertex,vertices,triangle,triangles; };\n"
                  "    static constexpr Part parts[stones][levels]={\n")
        width = len(stones[0])
        out.write(",\n".join("        {" + ",".join("{%d,%d,%d,%d}" % t for t in table[i:i + width]) + "}"
                             for i in range(0, len(table), width)))
        out.write("};\n    // Position, normal and openness to the sky.\n    static constexpr int16_t points[]={\n")
        out.write(lines(points, 28))
        out.write("};\n    static constexpr uint16_t indices[]={\n")
        out.write(lines(indices, 30))
        out.write("};\n};\n}\n")
    print("stones", len(stones), "vertices", len(points) // 7, "triangles", len(indices) // 3)


def preview(path, stones):
    """Contact sheet: one row per level under a low sun."""
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    grey = bpy.data.materials.new("dust")
    grey.use_nodes = True
    grey.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (.3, .3, .3, 1)
    grey.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 1
    for i, levels in enumerate(stones):
        for j, (rows, faces) in enumerate(reversed(levels)):
            mesh = bpy.data.meshes.new("part")
            mesh.from_pydata([(r[0] + 2.4 * i, -r[2] - 2.4 * j, r[1]) for r in rows], [], faces)
            mesh.shade_smooth()
            mesh.materials.append(grey)
            bpy.context.collection.objects.link(bpy.data.objects.new("part", mesh))
    bpy.ops.mesh.primitive_plane_add(size=80)
    bpy.context.object.data.materials.append(grey)
    sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
    sun.data.energy, sun.data.angle = 4, .009
    sun.rotation_euler = (math.radians(20), math.radians(58), 0)
    bpy.context.collection.objects.link(sun)
    eye = bpy.data.objects.new("eye", bpy.data.cameras.new("eye"))
    middle = Vector((1.2 * (len(stones) - 1), -1.2 * (len(stones[0]) - 1), 0))
    eye.location = middle + Vector((0, -13, 17))
    eye.rotation_euler = (middle - eye.location).to_track_quat("-Z", "Y").to_euler()
    eye.data.type, eye.data.ortho_scale = "ORTHO", 2.5 * len(stones)
    bpy.context.collection.objects.link(eye)
    scene = bpy.context.scene
    scene.camera = eye
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.render.resolution_x, scene.render.resolution_y = 2000, 1150
    scene.view_settings.view_transform = "Standard"
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    stones = []
    for i in range(STONES):
        obj = stone(i)
        tree = BVHTree.FromObject(obj, bpy.context.evaluated_depsgraph_get())
        stones.append([level(obj, n, a, tree) for n, a in zip(LEVELS, SHARP)])
    write(args[0], stones)
    if len(args) > 1:
        preview(args[1], stones)


main()
