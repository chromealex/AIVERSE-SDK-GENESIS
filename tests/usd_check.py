"""Open genesis_export USD files with OpenUSD (pip install usd-core) and check them.

usage: usd_check.py <asset.usdz|asset.usda> [...]

Per file: the stage opens with no composition errors; UsdUtils.ComplianceChecker (the checks
behind `usdchecker`, with the USDZ package rules) reports no errors; metersPerUnit 1, Y up;
the default prim has one Mesh with normals, st, triangles and a material bound on every face
(GeomSubset partition) whose UsdPreviewSurface reads existing textures; skinned assets have a
valid UsdSkel binding (4 influences, weights sum to 1) and every SkelAnimation; posing the
skeleton with the bound animation moves the skinned points; the rest pose stands on y = 0.
Prints one JSON line per file; exit 1 on the first failure.
"""
import json
import sys

from pxr import Gf, Usd, UsdGeom, UsdShade, UsdSkel, UsdUtils, Vt


def require(ok, message):
    if not ok:
        raise SystemExit("FAIL: " + message)


def validate(stage):
    """Every registered OpenUSD validator (what `usdchecker` runs: composition, stage metadata,
    UsdSkel and material bindings, subsets, shader compliance, USDZ package rules)."""
    try:
        from pxr import UsdValidation
    except ImportError:  # OpenUSD before 25.x: the Python compliance checker
        checker = UsdUtils.ComplianceChecker(arkit=False, skipARKitRootLayerCheck=False, rootPackageOnly=False)
        checker.CheckCompliance(stage.GetRootLayer().identifier)
        return checker.GetErrors() + checker.GetFailedChecks(), checker.GetWarnings()
    registry = UsdValidation.ValidationRegistry()
    context = UsdValidation.ValidationContext(registry.GetOrLoadAllValidators())
    errors, warnings = [], []
    for e in context.Validate(stage):
        kind = e.GetType()
        text = f"{e.GetName()}: {e.GetMessage()}"
        if kind == UsdValidation.ValidationErrorType.Error:
            errors.append(text)
        elif kind == UsdValidation.ValidationErrorType.Warn:
            warnings.append(text)
    return errors, warnings


def check(path):
    stage = Usd.Stage.Open(path)
    require(stage, f"{path}: does not open")
    errors, warnings = validate(stage)
    require(not errors, f"{path}: validation: {errors[:5]}")
    require(UsdGeom.GetStageMetersPerUnit(stage) == 1 and UsdGeom.GetStageUpAxis(stage) == "Y", f"{path}: units/axis")
    root = stage.GetDefaultPrim()
    require(root, f"{path}: no default prim")
    meshes = [p for p in Usd.PrimRange(root) if p.IsA(UsdGeom.Mesh)]
    require(len(meshes) == 1, f"{path}: {len(meshes)} meshes")
    mesh = UsdGeom.Mesh(meshes[0])
    points = mesh.GetPointsAttr().Get()
    counts = mesh.GetFaceVertexCountsAttr().Get()
    require(len(points) > 3 and set(counts) == {3}, f"{path}: mesh")
    api = UsdGeom.PrimvarsAPI(mesh)
    require(api.GetPrimvar("st") and len(api.GetPrimvar("st").Get()) == len(points), f"{path}: st")
    require(len(mesh.GetNormalsAttr().Get()) == len(points), f"{path}: normals")
    lowest = min(p[1] for p in points)
    require(abs(lowest) < 1e-6, f"{path}: rest pose lowest y {lowest}")
    subsets = UsdGeom.Subset.GetGeomSubsets(mesh, "face", "materialBind")
    covered = sorted(i for s in subsets for i in s.GetIndicesAttr().Get())
    require(covered == list(range(len(counts))), f"{path}: subsets do not partition the faces")
    textures = set()
    for s in subsets:
        mat, _ = UsdShade.MaterialBindingAPI(s.GetPrim()).ComputeBoundMaterial()
        require(mat, f"{path}: subset {s.GetPrim().GetName()} without material")
        surface = mat.ComputeSurfaceSource()[0]
        require(surface and surface.GetIdAttr().Get() == "UsdPreviewSurface", f"{path}: surface shader")
        for p in Usd.PrimRange(mat.GetPrim()):
            sh = UsdShade.Shader(p)
            if sh and sh.GetIdAttr().Get() == "UsdUVTexture":
                f = sh.GetInput("file").Get()
                require(f and f.resolvedPath, f"{path}: texture {f} does not resolve")
                textures.add(f.path)
    report = {"file": path, "points": len(points), "faces": len(counts), "subsets": len(subsets),
              "textures": len(textures), "warnings": warnings}
    skel_root = UsdSkel.Root(root)
    if skel_root:
        cache = UsdSkel.Cache()
        cache.Populate(skel_root, Usd.TraverseInstanceProxies())
        bindings = cache.ComputeSkelBindings(skel_root, Usd.TraverseInstanceProxies())
        require(len(bindings) == 1, f"{path}: skel bindings")
        b = bindings[0]
        skel = b.GetSkeleton()
        query = cache.GetSkelQuery(skel)
        require(query, f"{path}: skeleton query")
        joints = query.GetJointOrder()
        anims = [p for p in Usd.PrimRange(skel.GetPrim()) if p.IsA(UsdSkel.Animation)]
        require(anims, f"{path}: no SkelAnimation")
        for a in anims:
            anim = UsdSkel.Animation(a)
            require(len(anim.GetJointsAttr().Get()) == len(joints), f"{path}: {a.GetName()} joints")
            times = anim.GetRotationsAttr().GetTimeSamples()
            require(len(times) >= 2, f"{path}: {a.GetName()} keys")
            for t in (times[0], times[len(times)//2]):
                r = anim.GetRotationsAttr().Get(t)
                require(len(r) == len(joints) and all(abs(q.GetLength() - 1) < 1e-3 for q in r), f"{path}: rotations")
        target = b.GetSkinningTargets()[0]
        require(target.GetNumInfluencesPerComponent() == 4, f"{path}: influences")
        idx, w = target.ComputeJointInfluences()
        require(len(idx) == 4*len(points) and len(w) == len(idx), f"{path}: joint influences")
        for i in range(0, len(w), 4*97):
            require(abs(sum(w[i:i + 4]) - 1) < 1e-4, f"{path}: weights do not sum to 1")
        times = UsdSkel.Animation(anims[0]).GetRotationsAttr().GetTimeSamples()
        t = times[len(times)//3]
        xf = query.ComputeSkinningTransforms(t)
        posed = Vt.Vec3fArray(points)   # skinned in place
        require(target.ComputeSkinnedPoints(xf, posed, t), f"{path}: skinning")
        moved = max((Gf.Vec3f(a) - Gf.Vec3f(b)).GetLength() for a, b in zip(points, posed))
        rest = Vt.Vec3fArray(points)
        target.ComputeSkinnedPoints(query.ComputeSkinningTransforms(Usd.TimeCode.Default()), rest)
        drift = max((Gf.Vec3f(a) - Gf.Vec3f(b)).GetLength() for a, b in zip(points, rest))
        size = max(max(p[k] for p in points) - min(p[k] for p in points) for k in range(3))
        require(moved > 1e-3*size, f"{path}: {anims[0].GetName()} does not move the mesh")
        require(drift < 1e-4*max(size, 1), f"{path}: rest pose skins to a different shape ({drift})")
        report.update(joints=len(joints), animations=[a.GetName() for a in anims], moved=round(moved, 4))
    return report


def main(argv):
    require(argv, "usage: usd_check.py <asset.usdz|asset.usda> [...]")
    for path in argv:
        print(json.dumps(check(path)))
    print(f"usd {'.'.join(map(str, Usd.GetVersion()))}: {len(argv)} files OK")


if __name__ == "__main__":
    main(sys.argv[1:])
