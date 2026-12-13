"""Check requests and awards in packet rounds (no SDK code)."""
from hashlib import sha256


def request(balance,bias,light,chemical):
    loss = 2+2*bias+4*(balance<25)
    count = 0
    for credit,dose in ((8,light),(6,chemical)):
        for _ in range(dose//10):
            if count==4 or balance+credit>100 or loss<10-credit:
                break
            loss -= 10-credit
            balance += credit
            count += 1
    return count


def verify(s):
    fair = s["variant"] in ("joint","competition")
    local = fair or s["variant"]=="environment"
    available = [x//10 for x in s["patches_J"]] if local else [s["light_J"]//10]
    fuel = s["chemical_J"]//10
    rows = s["rows"]
    received = [[0,0] for _ in rows]
    balance = [n["energy_J"]-r["paid_J"] for n,r in zip(s["nodes"],rows)]
    ranks = []
    for j,r in enumerate(rows):
        demand = 0
        if not (r["sleep"] or r["dead"]):
            demand = request(balance[j],s["nodes"][j]["bits"]["bias"],
                             s["patches_J"][r["patch"]],s["chemical_J"]) if fair else 1
        if demand!=r["demand"]:
            raise ValueError("packet demand")
        key = f'C21/{s["pairId"]}/{s["index"]}/{r["id"]}/allocation'
        ranks.append((sha256(key.encode()).digest() if fair else j,j))
    order = sorted(ranks)
    for channel,credit in enumerate((8,6)):
        for level in range(4 if fair else 1):
            for _,j in order:
                r = rows[j]
                if sum(received[j])!=level or r["demand"]<=level or balance[j]+credit>100:
                    continue
                patch = r["patch"] if local else 0
                if channel==0 and available[patch]>0:
                    available[patch] -= 1
                elif channel==1 and fuel>0:
                    fuel -= 1
                else:
                    continue
                received[j][channel] += 1
                balance[j] += credit
    if received!=[[r["light"],r["chemical"]] for r in rows]:
        raise ValueError("packet priority")


def geography(s):
    i = s["index"]
    local = s["variant"] in ("environment","joint")
    phase = (i%16)//2
    stress = min(phase,8-phase) if local else 0
    if s["stress"]!=stress:
        raise ValueError("stress")
    n = s["light_J"]//10
    sign = -1 if sha256(f'C21/{s["pairId"]}/{i}/0/environment'.encode()).digest()[0]<128 else 1
    right = n//2 + sign*(n*stress//16)
    light = [n-right,right]
    occupied = set()
    for a,r in zip(s["life"],s["rows"]):
        p = a["patch"]
        if local and not light[p] and light[1-p]:
            p = 1-p
        if p!=r["patch"]:
            raise ValueError("assignment")
        occupied.add(p)
    if s["variant"] in ("joint","competition") and len(occupied)==1:
        dest, = occupied
        transfer = max(0,light[1-dest]-1)
        light[dest] += transfer
        light[1-dest] -= transfer
    if [10*x for x in light]!=s["patches_J"]:
        raise ValueError("transport")
