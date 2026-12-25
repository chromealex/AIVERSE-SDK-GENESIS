"""Reads vector tiles (MVT) of Overture Maps: tile(path, z, x, y) gives (layer, kind of shape, properties, rings of latitude and longitude)."""
import struct,math,gzip
def vi(b,p):
    v=s=0
    while 1:
        c=b[p];p+=1;v|=(c&127)<<s;s+=7
        if c<128:return v,p
def fields(b):
    p=0;n=len(b)
    while p<n:
        k,p=vi(b,p);f,w=k>>3,k&7
        if w==0:v,p=vi(b,p)
        elif w==2:l,p=vi(b,p);v=b[p:p+l];p+=l
        elif w==1:v=b[p:p+8];p+=8
        elif w==5:v=b[p:p+4];p+=4
        yield f,v
def packed(b):
    p=0;o=[]
    while p<len(b):v,p=vi(b,p);o.append(v)
    return o
def val(b):
    for f,v in fields(b):
        if f==1:return v.decode()
        if f==2:return struct.unpack('<f',v)[0]
        if f==3:return struct.unpack('<d',v)[0]
        if f==7:return bool(v)
        if f==6:return (v>>1)^-(v&1)
        return v
def tile(path,z,x,y):
    b=open(path,'rb').read()
    if b[:2]==b'\x1f\x8b':b=gzip.decompress(b)
    out=[];N=2**z
    for f,l in fields(b):
        if f!=3:continue
        name='';keys=[];vals=[];fs=[];ext=4096
        for g,v in fields(l):
            if g==1:name=v.decode()
            elif g==2:fs.append(v)
            elif g==3:keys.append(v.decode())
            elif g==4:vals.append(val(v))
            elif g==5:ext=v
        for q in fs:
            t=0;tags=[];geo=[]
            for g,v in fields(q):
                if g==2:tags=packed(v)
                elif g==3:t=v
                elif g==4:geo=packed(v)
            pr={keys[tags[i]]:vals[tags[i+1]] for i in range(0,len(tags),2)}
            rings=[];cx=cy=i=0;cur=[]
            while i<len(geo):
                c=geo[i];i+=1;cmd,cnt=c&7,c>>3
                if cmd==7:cur.append(cur[0]);continue
                for _ in range(cnt):
                    dx,dy=geo[i],geo[i+1];i+=2;cx+=(dx>>1)^-(dx&1);cy+=(dy>>1)^-(dy&1)
                    if cmd==1:cur=[];rings.append(cur)
                    lo=(x+cx/ext)/N*360-180;la=math.degrees(math.atan(math.sinh(math.pi*(1-2*(y+cy/ext)/N))));cur.append((la,lo))
            out.append((name,t,pr,rings))
    return out
