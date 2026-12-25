import re,sys,os,collections
def pid():
    for d in os.listdir('/proc'):
        if d.isdigit():
            try:
                if 'WebKitWebProcess' in open(f'/proc/{d}/cmdline').read().split('\0')[0]: return d
            except Exception: pass
p=pid(); regs=[]; cur=None
for l in open(f'/proc/{p}/smaps'):
    m=re.match(r'([0-9a-f]+)-([0-9a-f]+) (\S+) \S+ \S+ \S+\s*(.*)',l)
    if m: cur=[int(m[1],16),int(m[2],16),m[3],m[4].strip(),0,0]; regs.append(cur)
    elif l.startswith('Rss:'): cur[4]=int(l.split()[1])/1024
o=collections.Counter()
for a,b,pr,n,r,_ in regs:
    size=(b-a)/2**20
    if n=='[heap]': k='glibc heap'
    elif n: k='file '+os.path.basename(n)[:30] if r>8 else 'files small'
    elif 'x' in pr: k='anon exec %s'%pr
    elif a%(64*2**20)==0 and size<=64: k='glibc arena?'
    else: k='anon %s %s'%(pr,'>1G' if size>1024 else '>64M' if size>64 else '16-64M' if size>16 else '1-16M' if size>1 else '<1M')
    o[k]+=r
for k,v in o.most_common(16): print('%7.0f %s'%(v,k))
big=sorted(regs,key=lambda r:-r[4])[:14]
for a,b,pr,n,r,_ in big: print('   %x %6.0fM rss %6.0f %s %s'%(a,(b-a)/2**20,r,pr,n))
