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
ui, style = info["entry"]["ui"], info["entry"]["style"]
assert set(files) == {module, ui, style}, files
for name in files:
    assert hashlib.sha256((folder / name).read_bytes()).hexdigest() == files[name], name
windows = info["contributes"]["windows"]
assert [w["id"] for w in windows] == ["planet", "exoplanet"] and all(w["titles"]["ru"] for w in windows), windows
# The UI module registers exactly the windows the manifest contributes.
source = (folder / ui).read_text()
assert "export function activate" in source and all(f"windows.register('{w['id']}'" in source for w in windows)
kind, _, _ = manager.verify(folder)  # what the loader and Plugin Manager check on disk
assert kind == "plugin", kind
print(f"studio package: {target} {module} {files[module][:12]}, ui {ui} {files[ui][:12]}")
