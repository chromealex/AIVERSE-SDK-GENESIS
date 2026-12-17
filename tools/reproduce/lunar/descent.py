"""Audit the V3 descent, the original pose at frame 215 and a translated sightline."""
import argparse
import csv
import hashlib
import math
from pathlib import Path
import numpy as np
from PIL import Image,ImageFilter
from check_flight import levels,require,reject


def read(path):
    with path.open(newline="",encoding="ascii") as f:
        return list(csv.DictReader(f))


def bright(path):
    with Image.open(path) as src:
        require(src.size==(1280,720),"unexpected comparison frame size")
        return src.convert("L")


def highpass(frame):
    return np.asarray(frame,dtype=float)-np.asarray(frame.filter(ImageFilter.GaussianBlur(2)))


def windows(a,size=32):
    return np.lib.stride_tricks.sliding_window_view(a,(size,size))


def track(frame,east):
    # Compare small pieces of the high-frequency signal. Permit parallax
    # and foreshortening around the nominal horizontal displacement.
    a,b=highpass(frame),highpass(east)
    scores=[]
    for y in (178,344,520):
        for x in (357,624,910):
            template=a[y:y+32,x:x+32]
            template=template-template.mean()
            candidate=windows(b[y-42:y+74,x-305:x-100])
            flat=candidate.reshape((-1,1024))
            flat-=flat.mean(axis=1,keepdims=True)
            strength=np.sqrt(np.sum(template**2)*np.sum(flat**2,axis=1))
            require(strength.max()>0,"no measurable texture")
            corr=np.sum(flat*template.ravel(),axis=1)/np.maximum(1e-8,strength)
            i,j=np.unravel_index(corr.argmax(),candidate.shape[:2])
            scores.append((305-j,i-42,corr.max()))
    d,_,r=np.array(scores).T
    require(160<np.median(d)<245 and np.median(r)>.50,"translated detail does not follow terrain")
    print(f"8 km, median shift left {np.median(d)} px, high-pass correlation {np.median(r):.3f}")


def tone(frame):
    a=np.asarray(frame,dtype=float)
    y,x=np.indices(a.shape)
    r=np.hypot((x-640),(y-360)/.8)
    centre=a[r<66].mean()
    ring=a[(98<r)&(r<128)].mean()
    detail=np.abs(np.diff(a[55:],axis=1))
    areas=[b.mean() for row in np.array_split(detail,3) for b in np.array_split(row,3,axis=1)]
    print(f"Centre {centre:.2f}, outer ring {ring:.2f}, change {centre-ring:+.2f}, "
          f"nine mean absolute horizontal differences {np.round(areas,2)}")
    return np.asarray(areas)


def trace(v2,v3):
    require(len(v2)==len(v3)==828,"tour count")
    changes=[]
    for i,(before,after) in enumerate(zip(v2,v3)):
        for k in ("frame","distanceM","width","height","yaw","fovY","units"):
            require(float(before[k])==float(after[k]),"unmatched trajectory")
        levels(after)
        for k in after:
            require(math.isfinite(float(after[k])),"non-finite trace")
        d=float(after["distanceM"])
        if 950<d<38600:
            changes.append(i)
        else:
            require(before["pitch"]==after["pitch"],"unexpected flight angle")
        require(int(after["frame"])==i,"frame order")
        if d<=4:
            require(int(after["granular3"])>0,"missing granular response")
    require(int(v3[-1]["granular3"])>=2,"missing close rock profile")
    print(f"828 samples. Raised orbit from frame {changes[0]} to {changes[-1]}")


def zones(frame):
    # Nine fixed zones, row major. The caption and fully unlit areas cannot
    # supply a high score. A tile with insufficient lit area remains empty.
    a=np.asarray(frame,dtype=np.int16)
    keep=(a>=24)&(a<250)
    keep[:48,:420]=False
    valid=keep[:,:-9]&keep[:,1:-8]&keep[:,9:]
    fine=abs(a[:,:-9]-a[:,1:-8])
    wide=abs(a[:,:-9]-a[:,9:])
    values=[]
    for y in range(0,720,240):
        for x in range(0,1271,424):
            tile=np.s_[y:y+240,x:x+424]
            ok=valid[tile]
            if ok.mean()<.20:
                values.append("")
            else:
                values.append(f"{fine[tile][ok].sum()/max(1,wide[tile][ok].sum()):.6f}")
    return values


def compare(before,after,output):
    with output.open("w",encoding="ascii",newline="") as file:
        w=csv.writer(file,lineterminator="\n")
        w.writerow(["frame"]+[f"{v}_{i}" for v in ("v2","v3") for i in range(9)])
        for i in range(828):
            w.writerow([i]+zones(bright(before/f"{i:05}.png"))+zones(bright(after/f"{i:05}.png")))


def verify(path):
    frame=bright(path/"215.png")
    before=bright(path/"215-v2.png")
    track(frame,bright(path/"215-east.png"))
    reject(lambda: track(frame,frame))
    old=tone(before)
    new=tone(frame)
    require(min(new/old)>1,"not all nine areas improved in the matched pose")
    trace(read(path.parent/"lunar-v2/tour.csv"),read(path/"tour.csv"))
    data=path.parent/"lunar/v3"
    entries=read(path/"maps.csv")
    require(len(entries)==33 and sorted(x["file"] for x in entries)==sorted(p.name for p in data.iterdir()),
            "incomplete map archive")
    for row in entries:
        blob=(data/row["file"]).read_bytes()
        require(hashlib.sha256(blob).hexdigest()==row["sha256"],"map checksum")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--archive",type=Path,default=Path("docs/lunar-v3"))
    p.add_argument("--compare",nargs=3,type=Path,metavar=("BEFORE","AFTER","CSV"))
    args=p.parse_args()
    if args.compare:
        compare(*args.compare)
    else:
        verify(args.archive)
