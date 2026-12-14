"""Checks a staged GENESIS Studio plugin against the engine's Plugin Manager rules.

Usage: studio_package.py <AIVERSE_ROOT> <staged genesis folder> <host target>
"""
import hashlib
import json
from pathlib import Path
import sys

engine, folder, target = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
sys.path.insert(0, str(engine / "tools/studio-plugins"))
import manager  # noqa: E402

info = json.loads((folder / "plugin.json").read_text())
assert info["abi"] == "aiverse-studio-plugin-1" and info["id"] == folder.name == "genesis", info
assert info["trust"] == "trusted" and "ops:genesis_*" in info["permissions"], info
files = manager.plugin_files(info)
assert list(info["entry"]["native"]) == [target], info["entry"]
module = info["entry"]["native"][target]
assert set(files) == {module}, files
assert hashlib.sha256((folder / module).read_bytes()).hexdigest() == files[module]
print(f"studio package: {target} {module} {files[module][:12]}")
