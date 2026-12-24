#!/usr/bin/env python3
"""Packs the light SDK (docs/package.md) out of a checkout: the committed files that sdk.txt names, as one zip.
    python3 tools/package/pack.py [--rev HEAD] [--out genesis-sdk.zip]
The same commit gives the same bytes on every machine with the same zlib. A file that is not under Apache-2.0
(LICENSE.map) stops the packing."""
import argparse, hashlib, io, posixpath, re, subprocess, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WEB = "https://github.com/chromealex/AIVERSE-SDK-GENESIS"
PICTURES = (".gif", ".jpeg", ".jpg", ".png", ".svg", ".webp")
TOP = "genesis/"                                     # the folder in the zip: unpack it into plugins/


def git(*args):
    return subprocess.run(["git", "-C", str(ROOT), *args], capture_output=True, check=True).stdout


def patterns(text):
    return [line.strip() for line in text.splitlines() if line.strip() and not line.startswith("#")]


def matches(path, pattern):
    """The three kinds of pattern sdk.txt uses: /file, /folder/ and /folder/*.ext; with ! in front they take files out again."""
    p = pattern.lstrip("!/")
    if p.endswith("/"): return path.startswith(p)
    if "*" in p: return re.fullmatch(re.escape(p).replace(r"\*", "[^/]*"), path) is not None
    return path == p


def picks(path, chosen):
    """As git reads the list: the last pattern that matches decides."""
    last = [p for p in chosen if matches(path, p)]
    return bool(last) and last[-1][0] != "!"


def licences():
    out = subprocess.run([sys.executable, "-X", "utf8", "-B", str(ROOT / "tests/licences.py"), "list"], capture_output=True)
    if out.returncode: sys.exit(out.stderr.decode("utf-8"))
    return dict(reversed(line.split("\t", 1)) for line in out.stdout.decode("utf-8").splitlines() if "\t" in line)


def links(text, path, inside, everything, commit):
    """Links of a page to files that stay in the repository lead to GitHub, at the commit of the package."""
    folder = posixpath.dirname(path)

    def there(m):
        target, mark, anchor = m[2].partition("#")
        if not target or re.match(r"[a-z]+:", target): return m[0]
        full = posixpath.normpath(posixpath.join(folder, target))
        if full in inside or any(f.startswith(full + "/") for f in inside): return m[0]
        if full not in everything and not any(f.startswith(full + "/") for f in everything): return m[0]
        kind = "raw" if full.lower().endswith(PICTURES) else "blob" if full in everything else "tree"
        return f"{m[1]}{WEB}/{kind}/{commit}/{full}{mark}{anchor}{m[3]}"

    text = re.sub(r"(\]\()([^)\s]+)(\))", there, text)
    return re.sub(r"""((?:src|srcset|href)=")([^"]+)(")""", there, text)


def build_id(files):
    """The hash of src/ as cmake/GenesisBuild.cmake counts it, so a package and a checkout of one commit agree."""
    rows = "".join(f"{f[4:]} {hashlib.sha256(body.replace(bytes([13, 10]), bytes([10]))).hexdigest()}\n"
                   for f, body in sorted(files.items()) if re.fullmatch(r"src/[^/]+\.(h|cpp)", f) and f != "src/GenesisPackage.h")
    return hashlib.sha256(rows.encode()).hexdigest()[:12]


def pack(rev="HEAD"):
    """The bytes of the zip and what is in it: {path: bytes}."""
    commit = git("rev-parse", rev + "^{commit}").decode().strip()
    everything = [f for f in git("ls-tree", "-r", "-z", "--name-only", commit).decode("utf-8").split("\0") if f]
    chosen = patterns(git("show", f"{commit}:tools/package/sdk.txt").decode("utf-8"))
    inside = sorted(f for f in everything if picks(f, chosen))
    bad = [p for p in chosen if not any(matches(f, p) for f in everything)]
    if bad: sys.exit("sdk.txt names what is not there: " + ", ".join(bad))
    known = licences()
    bad = [f for f in inside if known.get(f, "Apache-2.0") != "Apache-2.0"]
    if bad: sys.exit("not the SDK's (LICENSE.map): " + ", ".join(bad))
    tar = io.BytesIO(git("archive", "--format=zip", "-0", commit, "--", *inside))
    names, all_names = set(inside), set(everything)
    files, modes = {}, {}
    with zipfile.ZipFile(tar) as source:
        for f in inside:
            files[f] = source.read(f)
            modes[f] = 0o755 if f.endswith(".sh") else 0o644
            if f.endswith(".md"): files[f] = links(files[f].decode("utf-8"), f, names, all_names, commit).encode("utf-8")
    engine = re.search(r'engineRevision="([0-9a-f]{40})"', files["src/Api.h"].decode("utf-8"))[1]
    files["src/GenesisPackage.h"] = f'#pragma once\n#define GENESIS_BUILD "{build_id(files)}"\n'.encode()
    modes["src/GenesisPackage.h"] = 0o644
    files["PACKAGE.txt"] = (f"AIVERSE GENESIS SDK, light package\ncommit {commit}\nbuild {build_id(files)}\nengine {engine}\n"
                            f"licence Apache-2.0 for every file here (LICENSE-APACHE.txt, NOTICE)\nhow to use it: docs/package.md\n").encode()
    modes["PACKAGE.txt"] = 0o644
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f in sorted(files):
            info = zipfile.ZipInfo(TOP + f, (1980, 1, 1, 0, 0, 0))
            info.compress_type, info.create_system, info.external_attr = zipfile.ZIP_DEFLATED, 3, (0o100000 | modes[f]) << 16
            z.writestr(info, files[f])
    return out.getvalue(), files


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    args.add_argument("--rev", default="HEAD"); args.add_argument("--out", default="genesis-sdk.zip")
    args = args.parse_args()
    data, files = pack(args.rev)
    Path(args.out).write_bytes(data)
    print(f"{args.out}: {len(files)} files, {sum(map(len, files.values())) / 1e6:.1f} MB, zip {len(data) / 1e6:.1f} MB")
