"""Bake the two V3 charts from the verified V1 cache, without engine changes."""
import argparse
import hashlib
from pathlib import Path
import numpy as np
from PIL import Image

R = 1737400.
LAT, LON = 9.62, -20.08
ARC = np.pi/180*R
EAST = ARC*np.cos(np.deg2rad(LAT))
Image.MAX_IMAGE_PIXELS = 400_000_000


def expected(path, sha):
    digest = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            digest.update(chunk)
    if digest.hexdigest() != sha:
        raise ValueError(f"{path.name} has an unexpected digest")


def mix(a, b, t):
    return a + t*(b-a)


def ease(a, b, t):
    s = np.clip((t-a)/(b-a), 0, 1)
    return s*s*(3-2*s)


def taps(u, n):
    x = np.clip(u, 0, n-1.001)
    a = x.astype(np.int32)
    return a, (x-a).astype(np.float32)


def sample(src, u, v):
    i, f = taps(u, src.shape[1])
    j, g = taps(v, src.shape[0])
    def row(y):
        a = src[y,i].astype(np.float32)
        return mix(a, src[y,i+1], f)
    return mix(row(j), row(j+1), g)


def slopes(dem, u, v, metres):
    # Tangent frame is east, north, radial. Row index increases south.
    hx = sample(dem, u+.5, v)-sample(dem, u-.5, v)
    hz = sample(dem, u, v+.5)-sample(dem, u, v-.5)
    return -hx/(metres*EAST/ARC), hz/metres


def fill(src, dest, edge_x, edge_y):
    w, h = src.size
    xs = [round(w*i/640) for i in [0,260,308,640]]
    ys = [round(h*j/320) for j in [0,119,167,320]]
    for i, (x, x2) in enumerate(zip(xs,xs[1:])):
        for j, (y, y2) in enumerate(zip(ys,ys[1:])):
            if (i,j) != (1,1):
                a, b = edge_x[i], edge_y[j]
                dest.paste(src.resize((edge_x[i+1]-a, edge_y[j+1]-b),
                                      Image.Resampling.LANCZOS, box=(x,y,x2,y2)), (a,b))


class Field:
    def __init__(self, data):
        path = data/"copernicus.f32"
        expected(path, "b3ca6aac6a84fc0d8439337b5a9d1d8840c929b99836e84ebf9a2a7362555024")
        self.z = np.memmap(path, mode="r", dtype="<f4", shape=(7168,8192))
        path = data/"ldem_64_uint.tif"
        expected(path, "0f40bce8b42864deddb6943a38474879e691d5b20647aa5e54c2612b23106499")
        with Image.open(path) as raw:
            self.lo = np.asarray(raw.crop((128*64,62*64,180*64,100*64))).astype(np.float32)*.5
        raw = Image.open(data/"albedo.jpg")
        if raw.size != (27360,13680):
            raise ValueError("use the full V1 colour map")
        self.base = raw
        self.rgb = np.asarray(raw.crop((128*76,62*76,180*76,100*76)))
        # A periodic multiscale sub-grid slope field with no position-dependent
        # draw calls. The same seed and physical coordinates apply to both maps.
        gen = np.random.default_rng(375327)
        n=1024
        raw=gen.normal(size=(n,n)).astype(np.float32)
        freq=np.hypot(np.fft.fftfreq(n)[:,None],np.fft.rfftfreq(n)[None,:])
        filt=np.exp(-((freq/.48)**6))/(.014**2+freq**2)**.80
        h=np.fft.irfft2(np.fft.rfft2(raw)*filt).astype(np.float32)
        h/=np.std(h)
        # Cosmetic microcrater depressions and rolled rims. Deposit across
        # wrapping edges before taking derivatives to keep periodic slopes.
        for cx,cy,r in zip(gen.uniform(0,n,2400),gen.uniform(0,n,2400),gen.uniform(2,14,2400)):
            r=17./r
            side=int(np.ceil(1.7*r))
            x,y=np.meshgrid(np.arange(-side,side+1)+int(cx),np.arange(-side,side+1)+int(cy))
            a=np.hypot(x-cx,y-cy)/r
            h[y%n,x%n]+=.33*r*(.30*np.exp(-((a-1)/.23)**2)-np.maximum(1-a*a,0))
        def diff(axis):
            v = np.roll(h,-1,axis)-np.roll(h,1,axis)
            return v / v.std()
        self.stone = tuple(np.pad(i,((0,1),(0,1)),mode='wrap') for i in (-diff(1),diff(0),h/h.std()))

    def terrain(self, x, z, step, regional):
        lon = LON + x/EAST
        lat = LAT - z/ARC
        radial = np.hypot(x,z)
        ax, az = slopes(self.z, (lon+28)*512-.5, (16-lat)*512-.5, ARC/512)
        if not regional:
            lx, lz = slopes(self.lo, (lon+52)*64-.5, (28-lat)*64-.5, ARC/64)
            weight = ease(130000,168000,radial)
            ax, az = mix(ax,lx,weight), mix(az,lz,weight)
        # Below the measured grid spacing add distinct slope bands. Physical
        # wavelengths overlap, while the chart step suppresses aliasing.
        # Coordinates stay anchored in metres at every level. The shared
        # 48 m component carries through to neighbouring material sheets.
        def at(scale):
            i = np.mod((.8*x+.6*z)/scale+132,1024)
            j = np.mod((.8*z-.6*x)/scale+383,1024)
            return [sample(m,i,j) for m in self.stone]
        # Central blends share three exact frequencies across each scale switch.
        octaves = [at(step*i) for i in [1,2,4,8]]
        dx,dz,tint=[.63*i+.60*j+.42*k+.21*l for i,j,k,l in zip(*octaves)]
        strength = (.143+.11*ease(.08,.47,np.hypot(ax,az))+.027*ease(300,10,radial))*(1-ease(114000,150000,radial))
        if np.max(step)<=1.5:
            strength *= .85+.15*ease(13,26,radial)
        else:
            strength *= .15+.85*ease(13,26,radial)
        # Convert the rotated slope field back to the east/north basis.
        fade = ease(10,110,radial)
        ax = ax*fade+strength*(.8*dx+.6*dz)
        az = az*fade+strength*(-.6*dx+.8*dz)
        inv = 1/np.sqrt(1+ax*ax+az*az)
        normal = np.stack((ax*inv,az*inv,inv),axis=-1)*127.5+127.5
        channels=[]
        for c in range(3):
            photo=sample(self.rgb[:,:,c],(lon+52)*76-.5,(28-lat)*76-.5)
            local=255*((.167-.011*c)*.70/.17)**(1/2.2)
            channels.append(mix(local,photo,ease(70,600,radial))*(1+.65*strength*np.clip(tint,-2,2)))
        rgb = np.stack(channels,axis=-1)
        return [np.rint(np.clip(i,0,255)).astype(np.uint8) for i in (rgb,normal)]


def wide(field,out):
    # The low-polygon globe under the crater has a 27 degree inset.
    # A full-frame intermediate chart reuses the crater's metric bands.
    # Use a 96 m grid and retain the same 48 m slope band as the adjoining chart.
    n=4096
    normal=Image.new("RGB",(n,n))
    colour=Image.new("RGB",(n,n))
    for start in range(0,n,128):
        u,v=np.meshgrid(np.arange(n)+.5,np.arange(start,start+128)+.5)
        x,z=(u-n*.5)*96,(v-n*.5)*96
        rgb,xyz=field.terrain(x,z,np.full_like(u,48.),True)
        normal.paste(Image.fromarray(xyz),(0,start))
        colour.paste(Image.fromarray(rgb),(0,start))
    for target,label in [(normal,"normal"),(colour,"color")]:
        target.save(out/f"basin-{label}.jpg",quality=90 if label=="normal" else 86,
                    subsampling=0 if label=="normal" else 2)


def bake(data, out):
    out.mkdir(exist_ok=True,parents=True)
    field = Field(data)
    wide(field,out)
    # A denser central height chart for the crest silhouette. Retain the
    # centre and a very fine axis around the decimetre-scale landing site.
    j=np.arange(-512,513)
    axis=np.sign(j)*np.where(abs(j)<=128,.15*np.expm1(abs(j)*.051),.15*np.expm1(128*.051)+(abs(j)-128)*39)
    fine=sample(field.z, (7.92+axis[None,:]/EAST)*512-.5, (6.38+axis[:,None]/ARC)*512-.5)
    np.rint(fine*2).astype("<i2").tofile(out/"summit.i16")
    for level in (3,2,1,0,4,5,6,7,8,9,10,11,12,13,-1):
        regional=level>=0
        label = f"field{level}" if regional else "disk"
        n = 4096 if level in (0,1) else 3072 if level in (2,3) else 2048
        dims = (n,n) if regional else (6144,4096)
        maps = [Image.new("RGB", dims) for _ in range(2)]
        if not regional:
            edges = ([0,1792,3840,6144],[0,896,2944,4096])
            fill(field.base,maps[0],*edges)
            with Image.open(data/"normal.png") as original:
                fill(original, maps[1], *edges)
        for start in range(0,n,128):
            u,v = np.meshgrid((np.arange(n)+.5)/n,(np.arange(start,start+128)+.5)/n)
            if regional:
                width=196608./2**level
                x,z = (u-.5)*width, (v-.5)*width
                step = np.full_like(u,width/(4096 if level<3 else 2048))
            else:
                x = ((260+48*u)*360/640-180-LON)*EAST
                z = (LAT-90+(119+48*v)*180/320)*ARC
                step = np.full_like(u,27*ARC/n)
            raw = field.terrain(x,z,step,regional)
            for image,strip in zip(maps,raw):
                image.paste(Image.fromarray(strip), (0,start) if regional else (1792,896+start))
        for image,key in zip(maps,("color","normal")):
            path=out/f"{label}-{key}.jpg"
            image.save(path, quality=86 if key=="color" else 90, subsampling=2 if key=="color" else 0)
            print(path.name,path.stat().st_size,hashlib.sha256(path.read_bytes()).hexdigest(),flush=True)
    field.base.close()


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--data",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    args=p.parse_args()
    bake(args.data,args.out)
