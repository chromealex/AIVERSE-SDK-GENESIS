"""macOS Safari smoke test. Start safaridriver separately and pass its port.
Only the newly created WebDriver session is ever addressed or closed.
"""
import argparse
import ctypes
from ctypes.util import find_library
import json
import subprocess
import threading
import time
from urllib.parse import quote
from urllib.request import Request, urlopen


def footprints(lib):
    """Darwin sys/resource.h, RUSAGE_INFO_V0, values in bytes."""
    processes = subprocess.check_output(["ps", "-axo", "pid=,comm="], text=True)
    result = {}
    for line in processes.splitlines():
        if line.endswith("com.apple.WebKit.WebContent"):
            pid = int(line.split()[0])
            # 16-byte UUID followed by ten uint64 fields. Key by start time
            # as well as pid so that a replacement process has no old credit.
            data = (ctypes.c_uint64*12)()
            if not lib.proc_pid_rusage(pid, 0, ctypes.byref(data)):
                result[pid, data[10]] = data[9]  # ri_phys_footprint
    return result


def command(endpoint, method="POST", **body):
    req = Request(endpoint, json.dumps(body).encode() if method == "POST" else None,
                  {"Content-Type": "application/json"}, method=method)
    with urlopen(req, timeout=15) as response:
        return json.load(response)["value"]


def run(url, port, cycles=1):
    # Existing processes keep their starting allowance, new processes start
    # at zero. No process is killed, even if an unrelated tab trips the guard.
    lib = ctypes.CDLL(find_library("proc") or "libproc.dylib")
    baseline = footprints(lib)
    base = f"http://127.0.0.1:{port}/session"
    created = command(base, capabilities={"alwaysMatch": {"browserName": "safari"}})
    session = base+"/"+quote(created["sessionId"], safe="")
    done = threading.Event()
    failures = []
    memory = (0, 0)  # latest per-process maximum and peak over the session

    def monitor():
        nonlocal memory
        try:
            last_read = time.monotonic()
            while not done.is_set():
                current = footprints(lib)
                if not current:
                    if time.monotonic()-last_read > 3:
                        raise RuntimeError("No readable WebContent footprint")
                    done.wait(.25)
                    continue
                last_read = time.monotonic()
                growth = max(v-baseline.get(key, 0) for key, v in current.items())
                memory = growth, max(memory[1], growth)
                if growth > 2400*1024**2:
                    raise RuntimeError("WebContent footprint growth exceeded 2400 MiB")
                done.wait(.35)
        except Exception as exc:
            failures.append(exc)
            done.set()
        finally:
            # Independent of the potentially blocked navigation/actions call.
            try:
                command(session, "DELETE")
            except Exception:
                failures.append(RuntimeError("Could not confirm session shutdown"))

    def send(path, **body):
        if done.is_set():
            raise RuntimeError("Memory monitor stopped")
        return command(session+"/"+path, **body)

    def js(script):
        return send("execute/sync", script=script, args=[])

    def key(value):
        send("actions", actions=[dict(type="key", id="kb", actions=[
            dict(type="keyDown", value=value), dict(type="pause", duration=260),
            dict(type="keyUp", value=value)])])

    def sample():
        return js("""
            const d=document.querySelector('canvas')?.dataset;
            if (!d?.pose) return null;
            return [JSON.parse(d.pose)[2], Number(d.macro), d.strata,
                    Number(d.wasmBytes||0), JSON.parse(d.renderStats||'{}').rendered||0];
        """)

    def wait_for(metres, macro, stage, hold=0, after=-1):
        deadline = time.monotonic()+60
        stable = None
        while time.monotonic() < deadline:
            row = sample()
            if row and abs(row[0]/metres-1) < 1e-5 and row[1] == macro and row[4] > after:
                stable = stable or time.monotonic()
                if time.monotonic()-stable >= hold:
                    current, peak = memory
                    print("cycle", cycle, stage, row,
                          "current_growth_MiB", round(current/1024**2),
                          "peak_growth_MiB", round(peak/1024**2), flush=True)
                    return row
            else:
                stable = None
            done.wait(.25)
        raise RuntimeError("No stable camera at "+stage)

    worker = threading.Thread(target=monitor)
    worker.start()
    try:
        send("url", url=url)
        for cycle in range(1, cycles+1):
            if cycle > 1:
                key("\ue011")  # WebDriver Home resets the previous tilt
            wait_for(4200000, 0, "orbit")
            key("0")
            close = wait_for(.02, 3, "macro")
            x, y = js("return [Math.floor(innerWidth/2),Math.floor(innerHeight*.8)]")
            if y < 230:
                raise RuntimeError("Enlarge Safari for a 220 px drag")
            send("actions", actions=[dict(type="pointer", id="mouse", parameters={"pointerType":"mouse"},
                                          actions=[dict(type="pointerMove", x=x, y=y, duration=100),
                                                   dict(type="pointerDown", button=0),
                                                   dict(type="pointerMove", x=x, y=y-220, duration=700),
                                                   dict(type="pointerUp", button=0)])])
            wait_for(.02, 3, "tilted", hold=8, after=close[4])
            key("1")
            wait_for(4200000, 0, "return", hold=3)
    finally:
        done.set()
        worker.join()
        if failures:
            raise failures[0]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("url")
    parser.add_argument("--port", type=int, default=4444)
    parser.add_argument("--cycles", type=int, default=1, help="round trips in one Safari session")
    args = parser.parse_args()
    if args.cycles < 1:
        parser.error("--cycles must be positive")
    try:
        run(args.url, args.port, args.cycles)
    except Exception as error:
        detail = str(error) if isinstance(error, RuntimeError) else type(error).__name__
        raise SystemExit("Safari check failed: "+detail) from None
