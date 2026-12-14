"""R2. Cut genuine root intersections on the local C7 work surface."""
from . import junctions as j


def _seams(faces):
    owners = {}
    for key, region in faces.items():
        if not region:
            raise ValueError("empty root assembly region")
        for tri in region:
            for edge in j._sides(tri):
                if edge in owners:
                    raise ValueError("duplicate root half-edge")
                owners[edge] = key
    result = {}
    for (a, b), key in owners.items():
        if (b, a) not in owners:
            raise ValueError("open root assembly")
        other = owners[b, a]
        if other != key:
            result[a, b] = (key, other)
    return result


def links(parts, faces):
    """Only oppositely paired, simple, closed contours between roots."""
    rims = {}
    for (a, b), (u, v) in _seams(faces).items():
        if parts[u]["parent"] is None and parts[v]["parent"] is None and u > v:
            row = rims.setdefault((u, v), {})
            if a in row:
                raise ValueError("forked root seam")
            row[a] = b
    result = []
    for (u, v), row in rims.items():
        while row:
            start = a = min(row)
            loop = []
            while a in row:
                loop.append(a)
                a = row.pop(a)
            if a != start or len(loop) < 3:
                raise ValueError("incomplete root seam")
            result.append(dict(child=u, parent=v, boundary=loop))
    return result


def _connected(roots, seams):
    seen = {roots[0]}
    for _ in roots:
        size = len(seen)
        seen.update(b for a, b in seams.values() if a in seen and b in roots)
        if len(seen) == size:
            break
    return len(seen) == len(roots)


def join(parts, faces, pos, colors):
    """Transactional C7 cut. Never grow a tool or invent an attachment."""
    roots = [k for k, p in parts.items() if p["parent"] is None]
    if len(roots) < 2:
        return faces
    if faces.keys() != parts.keys():
        raise ValueError("root roster mismatch")
    old = _seams(faces)
    if _connected(roots, old):
        return faces
    # Prefer broad support, ties resolved by original plan order.
    roots.sort(key=lambda k: max(max(r) for r in parts[k]["radii"]), reverse=True)
    xyz, rgb = list(pos), list(colors)
    regions, _ = j._arrange([parts[k] for k in roots],
                            [faces[k] for k in roots], xyz, rgb)
    output = dict(faces)
    output.update(zip(roots, regions, strict=True))
    seams = _seams(output)
    if not old.items() <= seams.items():
        raise ValueError("lost previous contact")
    if not _connected(roots, seams):
        raise ValueError("disconnected root intersection")
    links(parts, output)
    pos.extend(xyz[len(pos):])
    colors.extend(rgb[len(colors):])
    return output
