"""Plot the measured equal-area cell means without resampling the grid."""
import math


def scale(t,palette):
    pos=min(max(t,0.),1.)*(len(palette)-1)
    i=min(int(pos),len(palette)-2)
    a,b=palette[i:i+2]
    return "#"+"".join(f"{round(a[k]+(pos-i)*(b[k]-a[k])):02x}" for k in range(3))


def surface(samples):
    # All panels use 16 longitude columns and 16 bins in sine latitude.
    light=[(15,27,56),(28,83,115),(43,151,154),(135,206,170),(255,237,152)]
    heat=[(24,30,58),(90,53,112),(180,63,105),(239,116,75),(255,228,152)]
    out=['<svg xmlns="http://www.w3.org/2000/svg" width="1430" height="1000" viewBox="0 0 1430 1000" role="img">',
         '<title>Incident energy and photon maps from three rotating worlds</title>',
         '<desc>Annual average bolometric, ultraviolet and PAR values, and the strongest area-mean eclipse. North is up and each cell has equal area.</desc>',
         '<rect width="1430" height="1000" fill="#10182b"/>',
         '<g font-family="system-ui,sans-serif" fill="#eff4fa">']
    def text(x,y,value,size=14,color="#eff4fa",weight=400):
        out.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}">{value}</text>')
    def rect(x,y,w,h,color):
        out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{color}"/>')
    text(32,42,"Light on a rotating world",29,weight=650)
    text(32,73,"Light at the top of the atmosphere    /    192 steps per day    /    256 equal-area cells",16,"#adbed6")
    columns=[("First step","flux_w_m2",1450,"W/m²",light),
             ("All wavelengths","flux_w_m2",500,"W/m²",light),
             ("Ultraviolet","uv_w_m2",55,"W/m²",heat),
             ("PAR photons","par_m2_s",5e20,"× 10²⁰ / m² / s",light),
             ("Eclipse loss","eclipse_w_m2",1400,"W/m²",heat)]
    for j,(title,field,limit,unit,palette) in enumerate(columns):
        x=169+250*j
        text(x,121,title,18,weight=600)
        if j==4:
            text(x+113,133,"350",10,"#d4dfeb")
        for i in range(112):
            rect(x+i*2,139,2,9,scale(i/111,palette))
        text(x,169,0,13,"#b5cadb")
        text(x+65,169,f"{limit/(1e20 if j==3 else 1):g} {unit}",13,"#b5cadb")
    for row,(name,label) in enumerate((("solar","Solar"),("kepler16","Kepler-16"),("multi","Moon + giant"))):
        y=189+250*row
        text(22,y+96,label,18,weight=650)
        text(22,y+123,"North ↑",14,"#a4b9d1")
        text(22,y+147,"East →",14,"#a4b9d1")
        for j,(_,field,limit,_,palette) in enumerate(columns):
            x=169+250*j
            values=samples.get((name,192,"shadow" if j==4 else "first" if j==0 else "mean"))
            if not values:
                rect(x,y,224,224,"#192840")
                text(x+68,y+117,"No eclipse",16,"#c0d0e7")
                continue
            for i,r in enumerate(values):
                value=r[field]
                if not 0<=value<=limit or not math.isfinite(value):
                    raise ValueError("map outside legend")
                rect(x+(i%16)*14,y+(15-i//16)*14,14,14,scale(math.sqrt(value/limit) if j==4 else value/limit,palette))
            for line in (4,8,12):
                out.append(f'<path d="M{x+14*line} {y}v224 M{x} {y+14*line}h224" stroke="#edf9ff" opacity="0.15"/>')
    text(32,955,"Columns 2–4 show annual means. Last column shows blocked flux (square-root scale) at maximum mean shadow.",15,"#c6d9eb")
    text(32,979,"UV 100–400 nm    /    PAR 400–700 nm    /    longitude −180° to +180°    /    latitude spaced uniformly in sine",14,"#a4b9d1")
    return "\n".join(out+["</g>","</svg>",""])
