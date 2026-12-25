"""Socket demo check (examples/netplay): two processes share one living world over TCP.

1. lockstep: host and client step 600 ticks and end with the same digest;
2. rollback: the same under rollback;
3. rejoin: the client drops out at tick 300, a new client process joins from the host's
   snapshot and both end with the same digest.

Usage: netplay.py <netplay executable>
"""
import subprocess
import sys
import threading

TICKS = "600"


def start(cmd):
    return subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


def finish(p, name):
    out, err = p.communicate(timeout=600)
    sys.stdout.write("".join(f"  {name}: {line}\n" for line in out.splitlines()))
    if p.returncode != 0:
        sys.exit(f"{name} failed ({p.returncode}): {err.strip()}")
    return out


def final(out):
    lines = [l for l in out.splitlines() if l.startswith("final ")]
    if len(lines) != 1:
        sys.exit("no final line in:\n" + out)
    return lines[0]


def host(exe, extra):
    h = start([exe, "host", "--ticks", TICKS] + extra)
    first = h.stdout.readline()
    if not first.startswith("port "):
        h.kill()
        sys.exit("host did not print its port: " + first + h.stderr.read())
    port = first.split()[1]
    rest = []
    reader = threading.Thread(target=lambda: rest.append(h.stdout.read()))
    reader.start()
    return h, port, reader, rest, first


def session(exe, name, extra, leave=None):
    h, port, reader, rest, first = host(exe, extra)
    if leave is None:
        c = finish(start([exe, "join", port, "--ticks", TICKS] + extra), f"{name} client")
    else:
        gone = finish(start([exe, "join", port, "--ticks", TICKS, "--leave", str(leave)] + extra), f"{name} client")
        if f"left {leave}" not in gone:
            sys.exit("client did not leave: " + gone)
        c = finish(start([exe, "join", port, "--ticks", TICKS] + extra), f"{name} rejoined client")
        if "joined at tick" not in c:
            sys.exit("client did not join from a snapshot: " + c)
    h.wait(timeout=600)
    reader.join()
    out = first + "".join(rest)
    sys.stdout.write("".join(f"  {name} host: {line}\n" for line in out.splitlines()))
    if h.returncode != 0:
        sys.exit(f"{name} host failed ({h.returncode}): {h.stderr.read().strip()}")
    if final(out) != final(c):
        sys.exit(f"{name}: host {final(out)} != client {final(c)}")
    if final(out).split()[1] != TICKS:
        sys.exit(f"{name}: ended at {final(out)}")
    return final(out)


def main():
    exe = sys.argv[1]
    session(exe, "lockstep", [])
    session(exe, "rollback", ["--rollback"])
    session(exe, "rejoin", [], leave=300)
    print("netplay ok")


if __name__ == "__main__":
    main()
