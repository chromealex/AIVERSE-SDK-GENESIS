"""planet_murk with the file as the page unpacks it."""
import os, subprocess, sys, tempfile, zlib

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
with tempfile.TemporaryDirectory() as at:
    raw = os.path.join(at, 'silt.bin')
    with open(os.path.join(root, 'examples/world/silt/earth.bin'), 'rb') as f, open(raw, 'wb') as o:
        o.write(zlib.decompress(f.read()))
    sys.exit(subprocess.call([sys.argv[1], raw]))
