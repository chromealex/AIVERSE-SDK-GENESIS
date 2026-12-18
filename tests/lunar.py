"""Exercise offline projections in both SDK modes without external data or image packages."""
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib


def globe(tile=False):
    w, h = 512, 256
    header = struct.pack("<6I", 0x314D4544, w, h, w, h, int(tile))
    height = struct.pack("<H", 20_000) * (w * h)
    # A red northern hemisphere and a blue southern hemisphere.
    albedo = (bytes((225, 95, 55)) * (w * h // 2)
              + bytes((55, 95, 225)) * (w * h // 2))
    return header + height + albedo


def samples(binary, work):
    atlas = work / "map.bin"
    ppm = work / "test.ppm"

    def run(data, view="near", width="160", aa="2", sun="0", gain="1", fail=False):
        atlas.write_bytes(data)
        r = subprocess.run([binary, atlas, view, ppm, width, aa, sun, gain], capture_output=True)
        if fail:
            assert r.returncode == 1 and r.stderr.startswith(b"Lunar projection failed")
            return
        assert r.returncode == 0
        prefix, size, maximum, rgb = ppm.read_bytes().split(b"\n", 3)
        assert (prefix, size, maximum) == (b"P6", b"160 160", b"255")
        assert len(rgb) == 160 * 160 * 3

        def pixel(x, y):
            k = 3 * (y * 160 + x)
            return tuple(rgb[k:k + 3])

        assert pixel(0, 0) == pixel(159, 159) == (0, 0, 0)
        assert pixel(80, 48)[0] > pixel(80, 48)[2] and pixel(80, 110)[2] > pixel(80, 110)[0]
        if view == "near":
            assert sum(pixel(138, 80)) > 150 and sum(pixel(8, 80)) == 0
        else:
            assert sum(pixel(18, 80)) > 150 and sum(pixel(147, 80)) == 0
        return rgb

    data = globe()
    for broken in (b"", data[:200], data + b"x", globe(True), b"X" + data[1:]):
        run(broken, fail=True)
    for kwargs in ({"view": "unknown"}, {"view": "copernicus"}, {"aa": "0"},
                   {"width": "160junk"}, {"gain": "-2"}, {"sun": "181"}):
        run(data, **kwargs, fail=True)
    return run(data), run(data, "far")


def asset(name, meta):
    path = Path(__file__).resolve().parents[1] / "docs" / "lunar" / name
    data = path.read_bytes()
    assert len(data) == meta["bytes"] and hashlib.sha256(data).hexdigest() == meta["sha256"]
    if path.suffix == ".png":
        assert data[:8] == b"\x89PNG\r\n\x1a\n"
        assert struct.unpack_from(">II", data, 16) == tuple(meta["pixels"])
        assert data[24] == 8
        offset, parts, labels = 8, [], []
        while offset < len(data):
            size, kind = struct.unpack_from(">I4s", data, offset)
            end = offset + size + 8
            assert zlib.crc32(data[offset+4:end]) == struct.unpack_from(">I", data, end)[0]
            labels.append(kind)
            if kind == b"IDAT":
                parts.append(data[offset+8:end])
            offset = end + 4
        assert offset == len(data) and set(labels) == {b"IHDR", b"IDAT", b"IEND"}
        if name.startswith("native-"):
            # Archived engine readbacks use PNG filter 0 on RGBA8 rows.
            w, h = meta["pixels"]
            pixels = zlib.decompress(b"".join(parts))
            stride = 4 * w + 1
            assert data[25] == 6 and len(pixels) == stride * h
            assert pixels[::stride] == bytes(h)
            assert hashlib.sha256(pixels).hexdigest() == meta["scanline_sha256"]
            red = b"".join(pixels[i+1:i+stride:4] for i in range(0, len(pixels), stride))
            assert min(red) < 10 and max(red) > 160
            assert .08 < sum(red) / (w * h * 255) < .75
        return
    if path.suffix == ".i16":
        # Little-endian int16 height grids, row-major.
        w, h = meta["pixels"]
        assert len(data) == 2 * w * h
        return
    if path.suffix == ".json":
        sites = json.loads(data)
        assert sites["sites"] and sites["frame"]
        return
    magic, version, length, n, kind = struct.unpack_from("<4sIII4s", data)
    assert (magic, version, length, kind) == (b"glTF", 2, len(data), b"JSON")
    doc = json.loads(data[20:20+n])
    total, chunk = struct.unpack_from("<I4s", data, 20+n)
    assert total + n + 28 == len(data) and chunk == b"BIN\0" and total < 25_000_000
    assert len(doc["buffers"]) == 1 and "uri" not in doc["buffers"][0]
    assert len(doc["images"]) == 2
    for image in doc["images"]:
        view = doc["bufferViews"][image["bufferView"]]
        assert "uri" not in image and view["byteOffset"] + view["byteLength"] <= total
        start = 28 + n + view["byteOffset"]
        assert data[start:start+2] in (b"\x89P", b"\xff\xd8")
    mat = doc["materials"][0]
    assert mat["normalTexture"]["index"] != mat["pbrMetallicRoughness"]["baseColorTexture"]["index"]
    mesh = doc["meshes"][0]
    assert mesh["extras"]["verticalScale"] == 1 and mesh["extras"]["referenceRadiusM"] == 1_737_400
    primitive = mesh["primitives"][0]
    assert {"POSITION", "TEXCOORD_0", "NORMAL", "TANGENT"} <= primitive["attributes"].keys()
    count = doc["accessors"][primitive["indices"]]["count"]
    assert count == 3 * meta["triangles"]


def main():
    with tempfile.TemporaryDirectory() as tmp:
        first, second = [samples(binary, Path(tmp)) for binary in sys.argv[1:]]
        assert first == second and first[0] != first[1]
    archive = Path(__file__).resolve().parents[1] / "docs" / "lunar"
    manifest = json.loads((archive / "assets.json").read_text())
    assert {"moon.glb", "copernicus.glb", "near.png", "far.png", "copernicus.png",
            "native-moon.png", "native-far.png", "native-copernicus.png"} <= manifest.keys()
    for name, metadata in manifest.items():
        asset(name, metadata)
    print("Both projections agree, all published assets present and intact.")


if __name__ == "__main__":
    main()
