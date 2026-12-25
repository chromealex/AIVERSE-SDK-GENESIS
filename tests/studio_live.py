"""Run a real Studio process with an isolated plugin and project. Requires a desktop."""
import argparse
from hashlib import sha256
import json
import os
from pathlib import Path
from queue import Queue
import shutil
import socket
import subprocess
import sys
import tempfile
from threading import Thread
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "examples"))
from world import locked


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def exercise(mcp, project):
    replies = Queue()

    def read():
        for line in mcp.stdout:
            replies.put(line)
        replies.put("")

    Thread(target=read, daemon=True).start()
    serial = 0

    def rpc(method, params):
        nonlocal serial
        serial += 1
        mcp.stdin.write(json.dumps(dict(jsonrpc="2.0", id=serial, method=method, params=params)) + "\n")
        mcp.stdin.flush()
        line = replies.get(timeout=60)
        require(line, "MCP stopped")
        reply = json.loads(line)
        require(reply.get("id") == serial and "result" in reply, "MCP request failed")
        return reply["result"]

    def tool(op, args):
        result = rpc("tools/call", dict(name=op, arguments=args))
        require(not result.get("isError"), op + " failed")
        return json.loads(result["content"][0]["text"])

    version = rpc("initialize", dict(protocolVersion="2025-06-18", capabilities={},
                                     clientInfo=dict(name="genesis-live", version="1")))["serverInfo"]["version"]
    names = {t["name"] for t in rpc("tools/list", {})["tools"]}
    require({"genesis_catalog", "genesis_world"} <= names, "GENESIS module unavailable")
    request = dict(preset="earth", seed=7, style="cute", creatures=[
        dict(role="producer"), dict(role="grazer", legs=4),
        dict(role="predator", legs=4, scary="low", maxSizeMm=1500)])
    preview = tool("genesis_world", request)
    require(len(preview["design"]["requests"]) == 3 and
            all(r["satisfied"] for r in preview["design"]["requests"]), "Unmet request")
    require(preview["creatures"][2]["scaryPermille"] <= 300 and
            preview["creatures"][2]["sizeMm"] <= 1500, "Invalid predator")
    lock = tool("genesis_catalog", dict(action="lock", name="forest", request=request))
    require(lock["species"] == ["producer-0", "grazer-0", "predator-0"], "Unexpected species")
    # Only Studio knows the project. A disconnected MCP process has no open
    # project and cannot satisfy this check by calling its local module.
    recipe = project / "genesis/species/forest/recipes.json"
    require(recipe.is_file(), "No file in the open Studio project")
    record = json.loads(recipe.read_bytes())
    require(lock["sha256"] == sha256(record["payload"].encode()).hexdigest() and
            locked(recipe) == (request, preview), "Recipe mismatch")
    return version


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("editor", type=Path, help="Studio executable with adjacent aiversemcp")
    parser.add_argument("package", type=Path, help="Directory holding the packaged genesis plugin")
    args = parser.parse_args()
    root = Path(os.environ["AIVERSE_ROOT"])
    sys.path.insert(0, str(root / "tools/pkg"))
    from fetch_templates import default_dir
    template = default_dir() / "showcase"
    require(template.is_dir(), "Install the AIVERSE showcase template first")
    editor = args.editor.resolve()
    mcp = editor.with_name("aiversemcp.exe" if os.name == "nt" else "aiversemcp")
    require(editor.is_file() and mcp.is_file(), "Missing Studio or aiversemcp")
    with tempfile.TemporaryDirectory(dir=os.environ["BUILD_ROOT"], prefix="studio-") as tmp:
        base = Path(tmp)
        project = base / "forest"
        shutil.copytree(template, project)
        require(not (project / "genesis/species/forest").exists(), "Template already has the recipe")
        plugins = base / "plugins"
        shutil.copytree(args.package / "genesis", plugins / "genesis")
        env = dict(os.environ, HOME=tmp, CFFIXED_USER_HOME=tmp, AIVERSE_STUDIO_PLUGIN_HOME=str(plugins),
                   AIVERSE_ENGINE_DIR=str(root), AIVERSE_AGENT_LINK_DIR=str(base / "link"),
                   AIVERSE_AUDIO="off")
        with socket.socket() as reserve:
            reserve.bind(("127.0.0.1", 0))
            port = reserve.getsockname()[1]
        with (base / "editor.log").open("w") as log:
            start = time.monotonic()
            gui = subprocess.Popen([editor, "--no-focus", "--project", project, "--listen", str(port)],
                                   env=env, stdout=log, stderr=log)
            client = None
            try:
                while True:
                    require(gui.poll() is None, "Studio exited before connecting")
                    try:
                        with socket.create_connection(("127.0.0.1", port), timeout=.5):
                            break
                    except OSError:
                        require(time.monotonic() - start < 90, "Studio connection timed out")
                        time.sleep(.2)
                client = subprocess.Popen([mcp, "--engine", root, "--port", str(port), "--no-editor"],
                                          env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                          stderr=log, text=True, encoding="utf-8")
                version = exercise(client, project)
                require(gui.poll() is None, "Studio exited")
                print(f"Studio {version} MCP OK producer-0 grazer-0 predator-0 in {time.monotonic()-start:.1f}s")
            finally:
                for process in (client, gui):
                    if process and process.poll() is None:
                        process.terminate()
                        try:
                            process.wait(timeout=10)
                        except subprocess.TimeoutExpired:
                            process.kill()
                            process.wait()


if __name__ == "__main__":
    main()
